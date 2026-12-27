/*
  ==============================================================================

    Boomulator - DSP/KickSynth.h
    Dual-voice choke manager, Stereo Mono-Maker, Output Gain + Limiter/Clipper,
    real-time Peak/RMS metering, and triggered waveform snapshot capture.

  ==============================================================================
*/

#pragma once

#include "KickVoice.h"
#include <array>
#include <atomic>

namespace BoomulatorDSP
{
    class KickSynth
    {
    public:
        static constexpr int kScopeSize = 512;

        void prepare (double sr) noexcept
        {
            sampleRate = std::max (8000.0, sr);
            for (auto& v : voices)
                v.prepare (sampleRate);

            monoMaker.prepare (sampleRate);
            limiterEnv = 1.0f;
            limiterReleaseCoeff = std::exp (-1.0f / (0.045f * static_cast<float> (sampleRate)));

            rmsDecayCoeff = std::exp (-1.0f / (0.12f * static_cast<float> (sampleRate)));
            rmsSqL = 0.0f;
            rmsSqR = 0.0f;
            scopeCapturing = false;
            scopeWriteIdx = 0;
            scopeSampleCounter = 0;
            scopeDecim = std::max (1, static_cast<int> (std::round (sampleRate * 0.35 / static_cast<double> (kScopeSize))));
        }

        void reset() noexcept
        {
            for (auto& v : voices)
                v.reset();
            monoMaker.reset();
            limiterEnv = 1.0f;
        }

        void trigger (int midiNote, float velocity, const KickParams& p,
                      std::shared_ptr<const SampleData> sample) noexcept
        {
            // Choke currently active voice so fast kicks never click or muddy the sub
            voices[activeVoiceIdx].startChoke();

            activeVoiceIdx = 1 - activeVoiceIdx;
            ++triggerCounter;
            voices[activeVoiceIdx].trigger (midiNote, velocity, p, std::move (sample), triggerCounter * 2654435761u);

            // Start a fresh triggered oscilloscope capture covering the visible window
            const float windowSec = std::clamp ((std::max (p.ampDecayMs + p.ampHoldMs, p.subDecayMs) + p.clickPosMs) * 0.00115f,
                                                0.12f, 1.5f);
            scopeDecim = std::max (1, static_cast<int> (std::round (sampleRate * static_cast<double> (windowSec) / static_cast<double> (kScopeSize))));
            scopeWriteIdx = 0;
            scopeSampleCounter = 0;
            scopePeakAccum = 0.0f;
            scopeCapturing = true;
        }

        inline void processSample (const KickParams& p, float& outL, float& outR) noexcept
        {
            float sumL = 0.0f;
            float sumR = 0.0f;

            for (auto& v : voices)
            {
                if (v.isActive())
                {
                    float vl = 0.0f, vr = 0.0f;
                    v.renderSample (p, vl, vr);
                    sumL += vl;
                    sumR += vr;
                }
            }

            // Mono-maker below configurable crossover frequency
            monoMaker.process (sumL, sumR, p.monoFreq);

            // Output gain
            const float outGain = std::pow (10.0f, p.outputGainDb * 0.05f);
            sumL *= outGain;
            sumR *= outGain;

            // Output protection: Off / Soft Clip / Brickwall Limiter (-0.3 dBFS)
            constexpr float ceiling = 0.96605f; // -0.3 dBFS
            bool didClipOrLimit = false;

            if (p.outputLimiter == 1) // Soft Clip
            {
                const float peak = std::max (std::abs (sumL), std::abs (sumR));
                if (peak > ceiling * 0.85f)
                    didClipOrLimit = true;
                sumL = ceiling * std::tanh (sumL / ceiling);
                sumR = ceiling * std::tanh (sumR / ceiling);
            }
            else if (p.outputLimiter == 2) // Brickwall Limiter + Safety Clip
            {
                const float peak = std::max (std::abs (sumL), std::abs (sumR));
                const float desiredGain = (peak > ceiling) ? (ceiling / peak) : 1.0f;

                if (desiredGain < limiterEnv)
                {
                    limiterEnv = desiredGain; // instant attack for brickwall protection
                    didClipOrLimit = true;
                }
                else
                {
                    limiterEnv = desiredGain + (limiterEnv - desiredGain) * limiterReleaseCoeff;
                }

                sumL = std::clamp (sumL * limiterEnv, -ceiling, ceiling);
                sumR = std::clamp (sumR * limiterEnv, -ceiling, ceiling);
            }
            else
            {
                if (std::abs (sumL) > 1.0f || std::abs (sumR) > 1.0f)
                    didClipOrLimit = true;
            }

            // Update Peak / RMS accumulators
            const float absL = std::abs (sumL);
            const float absR = std::abs (sumR);
            blockPeakL = std::max (blockPeakL, absL);
            blockPeakR = std::max (blockPeakR, absR);
            rmsSqL = rmsSqL * rmsDecayCoeff + (sumL * sumL) * (1.0f - rmsDecayCoeff);
            rmsSqR = rmsSqR * rmsDecayCoeff + (sumR * sumR) * (1.0f - rmsDecayCoeff);
            if (didClipOrLimit)
                blockClipped = true;

            // Update triggered waveform visualizer snapshot
            if (scopeCapturing)
            {
                const float mono = 0.5f * (sumL + sumR);
                if (std::abs (mono) > std::abs (scopePeakAccum))
                    scopePeakAccum = mono;

                ++scopeSampleCounter;
                if (scopeSampleCounter >= scopeDecim)
                {
                    scopeWorkBuffer[static_cast<size_t> (scopeWriteIdx)] = scopePeakAccum;
                    scopePeakAccum = 0.0f;
                    scopeSampleCounter = 0;
                    ++scopeWriteIdx;

                    if (scopeWriteIdx >= kScopeSize)
                    {
                        publishScope();
                        scopeCapturing = false;
                    }
                    else if ((scopeWriteIdx & 31) == 0)
                    {
                        // Progressive publish so long decays animate live
                        for (int i = scopeWriteIdx; i < kScopeSize; ++i)
                            scopeWorkBuffer[static_cast<size_t> (i)] = 0.0f;
                        publishScope();
                    }
                }
            }

            outL = sumL;
            outR = sumR;
        }

        void flushMetersToAtomics() noexcept
        {
            const float prevPeakL = meterPeakL.load (std::memory_order_relaxed);
            const float prevPeakR = meterPeakR.load (std::memory_order_relaxed);

            meterPeakL.store (std::max (blockPeakL, prevPeakL * 0.85f), std::memory_order_relaxed);
            meterPeakR.store (std::max (blockPeakR, prevPeakR * 0.85f), std::memory_order_relaxed);
            meterRmsL.store  (std::sqrt (std::max (0.0f, rmsSqL)),     std::memory_order_relaxed);
            meterRmsR.store  (std::sqrt (std::max (0.0f, rmsSqR)),     std::memory_order_relaxed);
            if (blockClipped)
                meterClipped.store (true, std::memory_order_relaxed);

            blockPeakL = 0.0f;
            blockPeakR = 0.0f;
            blockClipped = false;
        }

        // Thread-safe reads for UI
        float getPeakL() const noexcept { return meterPeakL.load (std::memory_order_relaxed); }
        float getPeakR() const noexcept { return meterPeakR.load (std::memory_order_relaxed); }
        float getRmsL()  const noexcept { return meterRmsL.load  (std::memory_order_relaxed); }
        float getRmsR()  const noexcept { return meterRmsR.load  (std::memory_order_relaxed); }
        bool  consumeClipped() noexcept { return meterClipped.exchange (false, std::memory_order_relaxed); }

        uint32_t getScopeVersion() const noexcept { return scopeVersion.load (std::memory_order_acquire); }

        void copyScopeData (std::array<float, kScopeSize>& dest) const noexcept
        {
            const int idx = publishedScopeIdx.load (std::memory_order_acquire);
            dest = scopeDoubleBuffer[static_cast<size_t> (idx)];
        }

    private:
        void publishScope() noexcept
        {
            const int nextIdx = 1 - publishedScopeIdx.load (std::memory_order_relaxed);
            scopeDoubleBuffer[static_cast<size_t> (nextIdx)] = scopeWorkBuffer;
            publishedScopeIdx.store (nextIdx, std::memory_order_release);
            scopeVersion.fetch_add (1, std::memory_order_release);
        }

        double sampleRate = 44100.0;
        KickVoice voices[2];
        int activeVoiceIdx = 0;
        uint32_t triggerCounter = 0;

        MonoMaker monoMaker;

        float limiterEnv = 1.0f;
        float limiterReleaseCoeff = 0.999f;

        float rmsDecayCoeff = 0.999f;
        float rmsSqL = 0.0f, rmsSqR = 0.0f;
        float blockPeakL = 0.0f, blockPeakR = 0.0f;
        bool  blockClipped = false;

        std::atomic<float> meterPeakL { 0.0f };
        std::atomic<float> meterPeakR { 0.0f };
        std::atomic<float> meterRmsL  { 0.0f };
        std::atomic<float> meterRmsR  { 0.0f };
        std::atomic<bool>  meterClipped { false };

        std::array<float, kScopeSize> scopeWorkBuffer {};
        std::array<std::array<float, kScopeSize>, 2> scopeDoubleBuffer {};
        std::atomic<int> publishedScopeIdx { 0 };
        std::atomic<uint32_t> scopeVersion { 0 };

        bool scopeCapturing = false;
        int scopeWriteIdx = 0;
        int scopeSampleCounter = 0;
        int scopeDecim = 32;
        float scopePeakAccum = 0.0f;
    };
}
