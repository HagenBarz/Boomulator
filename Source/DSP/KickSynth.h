/*
  ==============================================================================

    Boomulator - DSP/KickSynth.h
    4-voice choke manager, block-based DSP engine with idle fast-path,
    smart Stereo Mono-Maker, smoothed Output Gain + Limiter/Clipper,
    block-size-independent Peak/RMS metering, and 4-slot ring oscilloscope capture.

  ==============================================================================
*/

#pragma once

#include "KickVoice.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>

namespace BoomulatorDSP
{
    class KickSynth
    {
    public:
        static constexpr int kScopeSize    = 512;
        static constexpr int kNumVoices    = 4;
        static constexpr int kSubBlockSize = 32;

        void prepare (double sr) noexcept
        {
            sampleRate = std::max (8000.0, sr);
            for (auto& v : voices)
                v.prepare (sampleRate);

            monoMaker.prepare (sampleRate);
            monoMakerTailMax = static_cast<int> (sampleRate * 0.12);
            monoMakerTailSamples = 0;

            limiterEnv = 1.0f;
            limiterReleaseCoeff = std::exp (-1.0f / (0.045f * static_cast<float> (sampleRate)));

            outGainSmoothCoeff = 1.0f - std::exp (-1.0f / (0.005f * static_cast<float> (sampleRate)));
            smoothedOutGain = 1.0f;
            outGainInitialized = false;

            rmsDecayCoeff = std::exp (-1.0f / (0.12f * static_cast<float> (sampleRate)));
            rmsSqL = 0.0f;
            rmsSqR = 0.0f;
            scopeCapturing = false;
            scopeWriteIdx = 0;
            scopeSampleCounter = 0;
            scopeDecim = std::max (1, static_cast<int> (std::round (sampleRate * 0.35 / static_cast<double> (kScopeSize))));
            scopeWorkBuffer.fill (0.0f);
            for (auto& slot : scopeRing)
                slot.fill (0.0f);
        }

        void reset() noexcept
        {
            for (auto& v : voices)
                v.reset();
            monoMaker.reset();
            monoMakerTailSamples = 0;
            limiterEnv = 1.0f;
            outGainInitialized = false;
            rmsSqL = 0.0f;
            rmsSqR = 0.0f;
        }

        void trigger (int midiNote, float velocity, const KickParams& p,
                      const SampleData* sample) noexcept
        {
            // Choke all currently active voices cleanly (4-voice pool prevents stealing mid-choke voices)
            int chosenIdx = -1;
            for (int i = 0; i < kNumVoices; ++i)
            {
                if (voices[i].isActive())
                    voices[i].startChoke();
                else if (chosenIdx < 0)
                    chosenIdx = i;
            }

            // Fallback if all 4 voices are simultaneously choking: pick the quietest / oldest voice
            if (chosenIdx < 0)
            {
                chosenIdx = 0;
                float lowestGain = voices[0].getChokeGain();
                for (int i = 1; i < kNumVoices; ++i)
                {
                    if (voices[i].getChokeGain() < lowestGain)
                    {
                        lowestGain = voices[i].getChokeGain();
                        chosenIdx = i;
                    }
                }
            }

            ++triggerCounter;
            voices[chosenIdx].trigger (midiNote, velocity, p, sample, triggerCounter * 2654435761u);

            // Start a fresh triggered oscilloscope capture covering the visible window
            const float windowSec = std::clamp ((std::max (p.ampDecayMs + p.ampHoldMs, p.subDecayMs) + p.clickPosMs) * 0.00115f,
                                                0.12f, 1.5f);
            scopeDecim = std::max (1, static_cast<int> (std::round (sampleRate * static_cast<double> (windowSec) / static_cast<double> (kScopeSize))));
            scopeWriteIdx = 0;
            scopeSampleCounter = 0;
            scopePeakAccum = 0.0f;
            scopeWorkBuffer.fill (0.0f); // zero once on trigger instead of repeatedly inside audio loop
            scopeCapturing = true;
        }

        /** Returns the smallest non-zero sample generation currently referenced by any active voice (0 if none). */
        uint32_t getOldestActiveSampleGen() const noexcept
        {
            uint32_t oldest = 0;
            for (const auto& v : voices)
            {
                const uint32_t g = v.getActiveSampleGen();
                if (g != 0u && (oldest == 0u || g < oldest))
                    oldest = g;
            }
            return oldest;
        }

        /** Block-based stereo/mono audio rendering (splits internally into 32-sample sub-blocks). */
        void processBlock (const KickParams& p, float* outL, float* outR, int numSamples) noexcept
        {
            if (numSamples <= 0)
                return;

            // Compute target output gain ONCE per block (not per sample!)
            const float targetOutGain = std::pow (10.0f, p.outputGainDb * 0.05f);
            if (! outGainInitialized)
            {
                smoothedOutGain = targetOutGain;
                outGainInitialized = true;
            }

            // Idle fast-path: skip all DSP when silent and settled
            bool anyVoiceActive = false;
            for (const auto& v : voices)
            {
                if (v.isActive())
                {
                    anyVoiceActive = true;
                    break;
                }
            }

            if (! anyVoiceActive && monoMakerTailSamples <= 0 && ! scopeCapturing
                && std::abs (limiterEnv - 1.0f) < 1.0e-4f
                && rmsSqL < 1.0e-12f && rmsSqR < 1.0e-12f)
            {
                smoothedOutGain = targetOutGain;
                rmsSqL = 0.0f;
                rmsSqR = 0.0f;
                limiterEnv = 1.0f;
                std::fill_n (outL, numSamples, 0.0f);
                if (outR != nullptr)
                    std::fill_n (outR, numSamples, 0.0f);
                return;
            }

            constexpr float ceiling    = 0.96605f; // -0.3 dBFS
            constexpr float invCeiling = 1.0f / ceiling;
            const float oneMinusRmsDecay = 1.0f - rmsDecayCoeff;

            int offset = 0;
            while (offset < numSamples)
            {
                const int chunk = std::min (kSubBlockSize, numSamples - offset);

                float sumL[kSubBlockSize];
                float sumR[kSubBlockSize];
                std::fill_n (sumL, chunk, 0.0f);
                std::fill_n (sumR, chunk, 0.0f);

                bool anyStereo = false;
                for (auto& v : voices)
                {
                    if (v.isActive())
                        v.renderBlock (p, sumL, sumR, chunk, anyStereo);
                }

                // Smart Mono-Maker: only run 8-SVF crossover when stereo content is active or settling
                bool runMonoMaker = false;
                if (p.monoFreq >= 15.0f)
                {
                    if (anyStereo)
                    {
                        monoMakerTailSamples = monoMakerTailMax;
                        runMonoMaker = true;
                    }
                    else if (monoMakerTailSamples > 0)
                    {
                        runMonoMaker = true;
                        monoMakerTailSamples -= chunk;
                        if (monoMakerTailSamples <= 0)
                        {
                            monoMakerTailSamples = 0;
                            monoMaker.reset();
                            runMonoMaker = false;
                        }
                    }
                }
                else if (monoMakerTailSamples > 0)
                {
                    monoMakerTailSamples = 0;
                    monoMaker.reset();
                }

                if (runMonoMaker)
                {
                    monoMaker.setFrequency (p.monoFreq);
                    for (int i = 0; i < chunk; ++i)
                        monoMaker.process (sumL[i], sumR[i], p.monoFreq);
                }

                // Smoothed Output Gain + Limiter/SoftClip + Metering + Scope
                const bool stereoOut = (outR != nullptr);
                float* dstL = outL + offset;
                float* dstR = stereoOut ? (outR + offset) : nullptr;

                for (int i = 0; i < chunk; ++i)
                {
                    smoothedOutGain += (targetOutGain - smoothedOutGain) * outGainSmoothCoeff;
                    float sL = sumL[i] * smoothedOutGain;
                    float sR = sumR[i] * smoothedOutGain;

                    bool didClipOrLimit = false;
                    if (p.outputLimiter == 1) // Soft Clip
                    {
                        const float peak = std::max (std::abs (sL), std::abs (sR));
                        if (peak > ceiling * 0.85f)
                            didClipOrLimit = true;
                        sL = ceiling * fastTanh (sL * invCeiling);
                        sR = anyStereo || runMonoMaker ? (ceiling * fastTanh (sR * invCeiling)) : sL;
                    }
                    else if (p.outputLimiter == 2) // Brickwall Limiter + Safety Clip
                    {
                        const float peak = std::max (std::abs (sL), std::abs (sR));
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

                        sL = std::clamp (sL * limiterEnv, -ceiling, ceiling);
                        sR = std::clamp (sR * limiterEnv, -ceiling, ceiling);
                    }
                    else
                    {
                        if (std::abs (sL) > 1.0f || std::abs (sR) > 1.0f)
                            didClipOrLimit = true;
                    }

                    // Update Peak / RMS accumulators
                    const float absL = std::abs (sL);
                    const float absR = std::abs (sR);
                    if (absL > blockPeakL) blockPeakL = absL;
                    if (absR > blockPeakR) blockPeakR = absR;
                    rmsSqL = rmsSqL * rmsDecayCoeff + (sL * sL) * oneMinusRmsDecay;
                    rmsSqR = rmsSqR * rmsDecayCoeff + (sR * sR) * oneMinusRmsDecay;
                    if (didClipOrLimit)
                        blockClipped = true;

                    // Update triggered waveform visualizer snapshot
                    if (scopeCapturing)
                    {
                        const float mono = 0.5f * (sL + sR);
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
                                // Tail of scopeWorkBuffer was already zeroed on trigger()
                                publishScope();
                            }
                        }
                    }

                    if (stereoOut)
                    {
                        dstL[i] = sL;
                        dstR[i] = sR;
                    }
                    else
                    {
                        dstL[i] = 0.5f * (sL + sR);
                    }
                }

                offset += chunk;
            }
        }

        void flushMetersToAtomics (int numSamples) noexcept
        {
            const float prevPeakL = meterPeakL.load (std::memory_order_relaxed);
            const float prevPeakR = meterPeakR.load (std::memory_order_relaxed);

            // Time-based peak decay (~90 ms tau), independent of host audio buffer size
            const float decay = (numSamples > 0)
                ? std::exp (-static_cast<float> (numSamples) / (0.09f * static_cast<float> (sampleRate)))
                : 0.85f;

            float newPeakL = std::max (blockPeakL, prevPeakL * decay);
            float newPeakR = std::max (blockPeakR, prevPeakR * decay);
            if (newPeakL < 1.0e-6f) newPeakL = 0.0f;
            if (newPeakR < 1.0e-6f) newPeakR = 0.0f;

            const float newRmsL = (rmsSqL > 1.0e-12f) ? std::sqrt (rmsSqL) : 0.0f;
            const float newRmsR = (rmsSqR > 1.0e-12f) ? std::sqrt (rmsSqR) : 0.0f;

            meterPeakL.store (newPeakL, std::memory_order_relaxed);
            meterPeakR.store (newPeakR, std::memory_order_relaxed);
            meterRmsL.store  (newRmsL,  std::memory_order_relaxed);
            meterRmsR.store  (newRmsR,  std::memory_order_relaxed);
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
            const int idx = publishedScopeIdx.load (std::memory_order_acquire) & 3;
            dest = scopeRing[static_cast<size_t> (idx)];
        }

    private:
        void publishScope() noexcept
        {
            const int nextIdx = (publishedScopeIdx.load (std::memory_order_relaxed) + 1) & 3;
            scopeRing[static_cast<size_t> (nextIdx)] = scopeWorkBuffer;
            publishedScopeIdx.store (nextIdx, std::memory_order_release);
            scopeVersion.fetch_add (1, std::memory_order_release);
        }

        double sampleRate = 44100.0;
        KickVoice voices[kNumVoices];
        uint32_t triggerCounter = 0;

        MonoMaker monoMaker;
        int monoMakerTailMax = 5292;
        int monoMakerTailSamples = 0;

        float limiterEnv = 1.0f;
        float limiterReleaseCoeff = 0.999f;

        float smoothedOutGain = 1.0f;
        float outGainSmoothCoeff = 0.005f;
        bool  outGainInitialized = false;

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
        std::array<std::array<float, kScopeSize>, 4> scopeRing {};
        std::atomic<int> publishedScopeIdx { 0 };
        std::atomic<uint32_t> scopeVersion { 0 };

        bool scopeCapturing = false;
        int scopeWriteIdx = 0;
        int scopeSampleCounter = 0;
        int scopeDecim = 32;
        float scopePeakAccum = 0.0f;
    };
}
