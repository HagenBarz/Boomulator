/*
  ==============================================================================

    Boomulator - DSP/KickVoice.h
    Single kick drum voice:
      - Sine body oscillator + optional PolyBLEP Tri/Saw harmonic oscillator
      - Pitch envelope (start, end, decay, exp/lin/log curve) + Snap-to-Note & Keytrack
      - Amp envelope (attack, hold, decay, curve)
      - Transient / Click generator (Noise / Sine Ping / Hybrid) with timing offset
      - Dedicated phase-locked Sub oscillator with independent decay
      - Optional stereo Sample Layer (pitch-shifted with decay envelope)
      - Body Lowpass (with resonance & filter envelope) + Sub Highpass
      - Multi-mode 2x-oversampled Saturation + Post-Sat Lowpass
      - Velocity sensitivity + subtle per-trigger humanization

  ==============================================================================
*/

#pragma once

#include "../Parameters.h"
#include "Filters.h"
#include "Saturator.h"
#include <memory>
#include <cmath>
#include <cstdint>

namespace BoomulatorDSP
{
    struct SampleData
    {
        juce::AudioBuffer<float> buffer;
        double sampleRate = 44100.0;
        juce::String name;
        juce::String filePath;
    };

    struct KickParams
    {
        // Body & Pitch
        float pitchStart    = 260.0f;
        float pitchEnd      = 50.0f;
        float pitchDecayMs  = 48.0f;
        float pitchCurve    = -0.68f;
        bool  snapToNote    = false;
        bool  keytrack      = false;
        bool  phaseReset    = true;
        int   osc2Shape     = 0;     // 0 = Triangle, 1 = Saw
        float osc2Mix       = 0.12f;

        // Amp
        float ampAttackMs   = 0.4f;
        float ampHoldMs     = 8.0f;
        float ampDecayMs    = 300.0f;
        float ampCurve      = -0.45f;

        // Click
        int   clickType     = 2;     // 0 = Noise, 1 = Sine Ping, 2 = Hybrid
        float clickLevel    = 0.38f;
        float clickDecayMs  = 11.0f;
        float clickFreq     = 2400.0f;
        float clickFilter   = 7500.0f;
        float clickPosMs    = 0.0f;  // 0 = in body, >0 = click precedes body
        bool  clickPreSat   = true;

        // Saturation
        int   driveType     = 0;
        float drive         = 0.25f;
        float satLowpass    = 11000.0f;
        float driveMix      = 1.0f;

        // Filter
        float lpCutoff      = 18000.0f;
        float lpReso        = 0.05f;
        float hpCutoff      = 22.0f;
        float filterEnvAmt  = 0.0f;
        float filterEnvMs   = 85.0f;

        // Sub & Mono
        float subLevel      = 0.35f;
        float subDecayMs    = 420.0f;
        float monoFreq      = 120.0f;

        // Dynamics
        float velToLevel    = 0.65f;
        float velToPitch    = 0.20f;
        float velToClick    = 0.40f;
        float humanize      = 0.0f;
        float outputGainDb  = 0.0f;
        int   outputLimiter = 2;

        // Sample Layer
        float sampleLevel    = 0.60f;
        float sampleStart    = 0.0f;    // normalized [0 .. 0.95]
        float sampleLengthMs = 1000.0f; // playback length trim in ms
        float sampleDecayMs  = 350.0f;
        float samplePitchSt  = 0.0f;
        bool  samplePreSat   = false;
    };

    class KickVoice
    {
    public:
        void prepare (double sr) noexcept
        {
            sampleRate = std::max (8000.0, sr);
            invSampleRate = 1.0f / static_cast<float> (sampleRate);

            bodyLp.prepare (sampleRate);
            bodyHp.prepare (sampleRate);
            clickLp.prepare (sampleRate);
            clickHp.prepare (sampleRate);
            saturator.prepare (sampleRate);
            reset();
        }

        void reset() noexcept
        {
            active = false;
            choking = false;
            chokeGain = 1.0f;
            ageSamples = 0;
            bodyPhase = 0.0;
            subPhase = 0.0;
            clickPhase = 0.0;
            sampleReadPos = 0.0;
            sampleActive = false;
            bodyLp.reset();
            bodyHp.reset();
            clickLp.reset();
            clickHp.reset();
            saturator.reset();
        }

        void trigger (int midiNote, float vel, const KickParams& p,
                      std::shared_ptr<const SampleData> sample, uint32_t seed) noexcept
        {
            active = true;
            choking = false;
            chokeGain = 1.0f;
            ageSamples = 0;
            velocity = std::clamp (vel, 0.01f, 1.0f);
            rngState = seed ^ 0x9E3779B9u;
            if (rngState == 0)
                rngState = 0x12345678u;

            // Subtle humanization offsets per trigger
            const float h = p.humanize;
            varPitchScale = 1.0f + nextBipolarRand() * 0.018f * h;
            varDecayScale = 1.0f + nextBipolarRand() * 0.045f * h;
            varClickGain  = 1.0f + nextBipolarRand() * 0.16f  * h;
            varClickTone  = 1.0f + nextBipolarRand() * 0.12f  * h;

            // Compute target pitchEnd (with optional keytrack & snap-to-note)
            float targetEnd = p.pitchEnd;
            if (p.keytrack)
            {
                const float noteHz = 440.0f * std::pow (2.0f, (static_cast<float> (midiNote) - 69.0f) / 12.0f);
                targetEnd = std::clamp (noteHz, 24.0f, 260.0f);
            }
            else if (p.snapToNote)
            {
                targetEnd = BoomulatorParams::snapFrequencyToMidiNote (targetEnd);
            }

            // Velocity to pitch boosts start pitch for harder hits
            const float velPitchBoost = 1.0f + p.velToPitch * (velocity - 0.5f) * 0.9f;
            const float startScale = p.keytrack ? (targetEnd / std::max (20.0f, p.pitchEnd)) : 1.0f;

            trigPitchEnd   = std::clamp (targetEnd * varPitchScale, 20.0f, 300.0f);
            trigPitchStart = std::clamp (p.pitchStart * startScale * velPitchBoost * varPitchScale,
                                         trigPitchEnd, 2000.0f);

            // Velocity to level & click
            trigLevelGain = (1.0f - p.velToLevel) + p.velToLevel * velocity;
            trigClickGain = ((1.0f - p.velToClick) + p.velToClick * velocity) * varClickGain;

            // Phase reset for consistent punch on rapid hits
            if (p.phaseReset)
            {
                bodyPhase = 0.0;
                subPhase  = 0.0;
            }
            clickPhase = 0.0;

            // Reset filters & saturator state cleanly on fresh trigger
            bodyLp.reset();
            bodyHp.reset();
            clickLp.reset();
            clickHp.reset();
            saturator.reset();

            // Click filters
            clickHp.setParameters (std::clamp (p.clickFreq * 0.35f * varClickTone, 120.0f, 4000.0f), 0.7071f);
            clickLp.setParameters (std::clamp (p.clickFilter * varClickTone, 300.0f, 18000.0f), 0.85f);

            // Sample layer setup (apply Start offset)
            currentSample = std::move (sample);
            if (currentSample != nullptr && currentSample->buffer.getNumSamples() > 1)
            {
                const int totalFrames = currentSample->buffer.getNumSamples();
                sampleReadPos = std::clamp (static_cast<double> (p.sampleStart), 0.0, 0.95)
                              * static_cast<double> (totalFrames - 1);
                sampleActive = true;
            }
            else
            {
                sampleReadPos = 0.0;
                sampleActive = false;
            }
        }

        void startChoke() noexcept
        {
            if (active && ! choking)
                choking = true;
        }

        bool isActive() const noexcept { return active; }

        inline void renderSample (const KickParams& p, float& outL, float& outR) noexcept
        {
            if (! active)
            {
                outL = 0.0f;
                outR = 0.0f;
                return;
            }

            const float tMs = static_cast<float> (ageSamples) * invSampleRate * 1000.0f;

            // Timing offset: if clickPosMs > 0, the body starts after clickPosMs so the click leads cleanly
            const float bodyTimeMs = tMs - p.clickPosMs;

            // -----------------------------------------------------------------
            // 1. Body & Osc 2 + Pitch Envelope + Amp Envelope
            // -----------------------------------------------------------------
            float bodySample = 0.0f;
            float subSample  = 0.0f;
            bool  bodyAlive  = false;
            bool  subAlive   = false;

            const float ampAttack = std::max (0.0f, p.ampAttackMs);
            const float ampHold   = std::max (0.0f, p.ampHoldMs);
            const float ampDecay  = std::max (5.0f, p.ampDecayMs * varDecayScale);
            const float subDecay  = std::max (10.0f, p.subDecayMs * varDecayScale);

            if (bodyTimeMs >= 0.0f)
            {
                // Pitch envelope
                const float pitchNormT = std::clamp (bodyTimeMs / std::max (1.0f, p.pitchDecayMs), 0.0f, 1.0f);
                const float pitchEnv   = BoomulatorParams::evalDecayCurve (pitchNormT, p.pitchCurve);
                const float bodyFreq   = trigPitchEnd + (trigPitchStart - trigPitchEnd) * pitchEnv;

                // Body Amp envelope
                float ampEnv = 0.0f;
                if (bodyTimeMs < ampAttack && ampAttack > 0.01f)
                {
                    ampEnv = bodyTimeMs / ampAttack;
                    bodyAlive = true;
                }
                else if (bodyTimeMs < ampAttack + ampHold)
                {
                    ampEnv = 1.0f;
                    bodyAlive = true;
                }
                else
                {
                    const float decTime = bodyTimeMs - (ampAttack + ampHold);
                    if (decTime < ampDecay)
                    {
                        ampEnv = BoomulatorParams::evalDecayCurve (decTime / ampDecay, p.ampCurve);
                        bodyAlive = (ampEnv > 1.0e-5f);
                    }
                }

                // Oscillator 1 (Sine) + Oscillator 2 (Triangle / PolyBLEP Saw)
                const double phaseInc = static_cast<double> (bodyFreq) * static_cast<double> (invSampleRate);
                const float sineVal = std::sin (static_cast<float> (bodyPhase) * kTwoPi);

                float osc2Val = 0.0f;
                if (p.osc2Mix > 0.001f)
                {
                    const float ph = static_cast<float> (bodyPhase); // [0, 1)
                    if (p.osc2Shape == 0)
                    {
                        // Triangle wave phase-aligned to Sine peak/zero crossing
                        const float shifted = ph + 0.25f - std::floor (ph + 0.25f);
                        osc2Val = 4.0f * std::abs (shifted - 0.5f) - 1.0f;
                    }
                    else
                    {
                        // Bandlimited PolyBLEP Sawtooth
                        const float dt = static_cast<float> (phaseInc);
                        osc2Val = 2.0f * ph - 1.0f - polyBlep (ph, dt);
                    }
                }

                bodyPhase += phaseInc;
                if (bodyPhase >= 1.0)
                    bodyPhase -= std::floor (bodyPhase);

                const float mixedOsc = sineVal * (1.0f - p.osc2Mix * 0.45f) + osc2Val * p.osc2Mix * 0.65f;
                bodySample = mixedOsc * ampEnv;

                // -------------------------------------------------------------
                // 2. Body Filter (LP with resonance & envelope + Sub HP)
                // -------------------------------------------------------------
                float lpFreq = p.lpCutoff;
                if (std::abs (p.filterEnvAmt) > 0.005f)
                {
                    const float fT = std::clamp (bodyTimeMs / std::max (5.0f, p.filterEnvMs), 0.0f, 1.0f);
                    const float fEnv = BoomulatorParams::evalDecayCurve (fT, -0.6f);
                    const float octaves = p.filterEnvAmt * 5.0f * fEnv;
                    lpFreq = std::clamp (lpFreq * std::pow (2.0f, octaves), 40.0f, 20000.0f);
                }

                const float lpQ = 0.7071f + p.lpReso * p.lpReso * 7.5f;
                bodyLp.setParameters (lpFreq, lpQ);
                bodyHp.setParameters (p.hpCutoff, 0.7071f);

                bodySample = bodyLp.process (bodySample, SvFilter::Mode::Lowpass);
                bodySample = bodyHp.process (bodySample, SvFilter::Mode::Highpass);

                // -------------------------------------------------------------
                // 3. Dedicated Sub Oscillator (pure phase-locked sine, independent decay)
                // -------------------------------------------------------------
                if (p.subLevel > 0.001f)
                {
                    float subEnv = 0.0f;
                    const float subAtt = std::max (1.5f, ampAttack); // smooth sub onset prevents sub click
                    if (bodyTimeMs < subAtt)
                    {
                        subEnv = bodyTimeMs / subAtt;
                        subAlive = true;
                    }
                    else
                    {
                        const float sDecT = bodyTimeMs - subAtt;
                        if (sDecT < subDecay)
                        {
                            subEnv = BoomulatorParams::evalDecayCurve (sDecT / subDecay, -0.55f);
                            subAlive = (subEnv > 1.0e-5f);
                        }
                    }

                    // Sub gently follows lower portion of pitch sweep for tight phase lock
                    const float subFreq = trigPitchEnd + (trigPitchStart - trigPitchEnd) * pitchEnv * 0.18f;
                    subSample = std::sin (static_cast<float> (subPhase) * kTwoPi) * subEnv * p.subLevel * 0.85f;

                    subPhase += static_cast<double> (subFreq) * static_cast<double> (invSampleRate);
                    if (subPhase >= 1.0)
                        subPhase -= std::floor (subPhase);
                }
            }
            else
            {
                // Still inside click pre-delay window -> body will start soon
                bodyAlive = true;
            }

            // -----------------------------------------------------------------
            // 4. Transient / Click Generator
            // -----------------------------------------------------------------
            float clickSample = 0.0f;
            bool clickAlive = false;

            if (p.clickLevel > 0.001f && tMs < p.clickDecayMs)
            {
                const float cT = tMs / std::max (0.5f, p.clickDecayMs);
                const float clickEnv = BoomulatorParams::evalDecayCurve (cT, -0.78f);
                clickAlive = (clickEnv > 1.0e-5f);

                float rawClick = 0.0f;
                const float noise = nextBipolarRand();

                // High-frequency Sine Ping with rapid downward chirp
                const float pingFreq = p.clickFreq * varClickTone * (0.65f + 0.85f * clickEnv);
                const float ping = std::sin (static_cast<float> (clickPhase) * kTwoPi);
                clickPhase += static_cast<double> (pingFreq) * static_cast<double> (invSampleRate);
                if (clickPhase >= 1.0)
                    clickPhase -= std::floor (clickPhase);

                if (p.clickType == 0)
                    rawClick = noise;
                else if (p.clickType == 1)
                    rawClick = ping;
                else
                    rawClick = 0.55f * noise + 0.65f * ping;

                // Filter click (HP removes mud, LP tames harshness)
                rawClick = clickHp.process (rawClick, SvFilter::Mode::Highpass);
                rawClick = clickLp.process (rawClick, SvFilter::Mode::Lowpass);
                clickSample = rawClick * clickEnv * p.clickLevel * trigClickGain * 0.9f;
            }

            // -----------------------------------------------------------------
            // 5. Optional Sample Layer (stereo-capable)
            // -----------------------------------------------------------------
            float sampL = 0.0f;
            float sampR = 0.0f;

            if (sampleActive && currentSample != nullptr && p.sampleLevel > 0.001f)
            {
                const auto& buf = currentSample->buffer;
                const int numFrames = buf.getNumSamples();
                const int idx0 = static_cast<int> (sampleReadPos);
                const float maxTimeMs = std::min (p.sampleLengthMs, p.sampleDecayMs);

                if (idx0 >= 0 && idx0 < numFrames - 1 && tMs < maxTimeMs)
                {
                    const float frac = static_cast<float> (sampleReadPos - static_cast<double> (idx0));
                    float sEnv = BoomulatorParams::evalDecayCurve (tMs / std::max (5.0f, p.sampleDecayMs), -0.35f);

                    // Smooth micro fade-in (0.5 ms when start > 0) and fade-out (3 ms at length end) to prevent clicks
                    if (p.sampleStart > 0.001f && tMs < 0.5f)
                        sEnv *= (tMs / 0.5f);

                    const float remainingLenMs = p.sampleLengthMs - tMs;
                    if (remainingLenMs < 3.0f)
                        sEnv *= std::clamp (remainingLenMs / 3.0f, 0.0f, 1.0f);

                    const float* ch0 = buf.getReadPointer (0);
                    const float* ch1 = buf.getNumChannels() > 1 ? buf.getReadPointer (1) : ch0;

                    sampL = (ch0[idx0] + (ch0[idx0 + 1] - ch0[idx0]) * frac) * sEnv * p.sampleLevel;
                    sampR = (ch1[idx0] + (ch1[idx0 + 1] - ch1[idx0]) * frac) * sEnv * p.sampleLevel;

                    const double pitchRatio = std::pow (2.0, static_cast<double> (p.samplePitchSt) / 12.0);
                    const double rateRatio  = (currentSample->sampleRate / sampleRate) * pitchRatio;
                    sampleReadPos += rateRatio;
                }
                else
                {
                    sampleActive = false;
                }
            }

            // -----------------------------------------------------------------
            // 6. Routing into Saturation & Mixing
            // -----------------------------------------------------------------
            float preSatL = bodySample;
            float preSatR = bodySample;

            if (p.clickPreSat)
            {
                preSatL += clickSample;
                preSatR += clickSample;
            }
            if (p.samplePreSat)
            {
                preSatL += sampL;
                preSatR += sampR;
            }

            saturator.setPostLowpass (p.satLowpass);
            const auto satMode = static_cast<Saturator::Mode> (std::clamp (p.driveType, 0, 3));

            float satL = saturator.processSample (preSatL, 0, satMode, p.drive, p.driveMix);
            float satR = saturator.processSample (preSatR, 1, satMode, p.drive, p.driveMix);

            // Add sub (kept clean & phase-coherent below saturation) and post-sat layers
            float mixL = satL + subSample;
            float mixR = satR + subSample;

            if (! p.clickPreSat)
            {
                mixL += clickSample;
                mixR += clickSample;
            }
            if (! p.samplePreSat)
            {
                mixL += sampL;
                mixR += sampR;
            }

            // Apply velocity level scaling
            mixL *= trigLevelGain;
            mixR *= trigLevelGain;

            // Fast micro-choke fadeout (3 ms) when stolen by a new hit
            if (choking)
            {
                const float chokeStep = invSampleRate / 0.003f;
                chokeGain -= chokeStep;
                if (chokeGain <= 0.0f)
                {
                    chokeGain = 0.0f;
                    active = false;
                }
                mixL *= chokeGain;
                mixR *= chokeGain;
            }

            outL = mixL;
            outR = mixR;

            ++ageSamples;

            if (! bodyAlive && ! subAlive && ! clickAlive && ! sampleActive)
                active = false;
        }

    private:
        static inline float polyBlep (float t, float dt) noexcept
        {
            if (dt <= 0.0f)
                return 0.0f;
            if (t < dt)
            {
                const float x = t / dt;
                return x + x - x * x - 1.0f;
            }
            if (t > 1.0f - dt)
            {
                const float x = (t - 1.0f) / dt;
                return x * x + x + x + 1.0f;
            }
            return 0.0f;
        }

        inline float nextBipolarRand() noexcept
        {
            // Fast xorshift32 PRNG (allocation-free, real-time safe)
            uint32_t x = rngState;
            x ^= x << 13;
            x ^= x >> 17;
            x ^= x << 5;
            rngState = x;
            return static_cast<float> (static_cast<int32_t> (x)) * 4.65661287e-10f;
        }

        double sampleRate = 44100.0;
        float invSampleRate = 1.0f / 44100.0f;

        bool active = false;
        bool choking = false;
        float chokeGain = 1.0f;
        int ageSamples = 0;

        double bodyPhase = 0.0;
        double subPhase = 0.0;
        double clickPhase = 0.0;

        float velocity = 1.0f;
        float trigPitchStart = 260.0f;
        float trigPitchEnd   = 50.0f;
        float trigLevelGain  = 1.0f;
        float trigClickGain  = 1.0f;

        float varPitchScale = 1.0f;
        float varDecayScale = 1.0f;
        float varClickGain  = 1.0f;
        float varClickTone  = 1.0f;

        uint32_t rngState = 0x12345678u;

        SvFilter bodyLp;
        SvFilter bodyHp;
        SvFilter clickLp;
        SvFilter clickHp;
        Saturator saturator;

        std::shared_ptr<const SampleData> currentSample;
        double sampleReadPos = 0.0;
        bool sampleActive = false;
    };
}
