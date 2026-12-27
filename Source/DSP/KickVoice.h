/*
  ==============================================================================

    Boomulator - DSP/KickVoice.h
    Single kick drum voice (block-optimized & real-time safe):
      - Sine body oscillator + optional PolyBLEP Tri/Saw harmonic oscillator
      - Pitch envelope (start, end, decay, exp/lin/log curve) + Snap-to-Note & Keytrack
      - Amp envelope (attack, hold, decay, curve)
      - Transient / Click generator (Noise / Sine Ping / Hybrid) with timing offset
      - Dedicated phase-locked Tail/Sub oscillator with independent decay
      - Optional stereo Sample Layer (lock-free raw pointer, pitch-shifted)
      - Body Lowpass (with resonance & control-rate filter envelope) + Sub Highpass
      - Multi-mode 2x-oversampled Saturation (mono fast-path) + Post-Sat Lowpass
      - Velocity sensitivity + subtle per-trigger humanization
      - Smooth parameter interpolation & resonant filter tail-settle (zero clicks)

  ==============================================================================
*/

#pragma once

#include "../Parameters.h"
#include "Filters.h"
#include "Saturator.h"
#include <algorithm>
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
        uint32_t generation = 0;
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
            msPerSample = invSampleRate * 1000.0f;
            chokeStep = invSampleRate / 0.004f; // smooth 4 ms choke fadeout
            invSmoothSamples = invSampleRate / 0.006f; // ~6 ms anti-zipper smoothing
            maxTailSamples = static_cast<int> (sampleRate * 0.25);
            tailFadeSamples = std::max (32, static_cast<int> (sampleRate * 0.004));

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
            tailSamples = 0;
            silentRun = 0;
            bodyPhase = 0.0;
            subPhase = 0.0;
            clickPhase = 0.0;
            sampleReadPos = 0.0;
            sampleActive = false;
            voiceHasStereoSample = false;
            voiceUsesStereoPreSat = false;
            currentSample = nullptr;
            currentSampleGen = 0;
            lastSamplePitchSt = -999.0f;
            lastSampleRate = -1.0;
            cachedSampleRateRatio = 1.0;
            bodyLp.reset();
            bodyHp.reset();
            clickLp.reset();
            clickHp.reset();
            saturator.reset();
        }

        void trigger (int midiNote, float vel, const KickParams& p,
                      const SampleData* sample, uint32_t seed) noexcept
        {
            active = true;
            choking = false;
            chokeGain = 1.0f;
            ageSamples = 0;
            tailSamples = 0;
            silentRun = 0;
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

            // Snap smoothed parameters immediately on fresh trigger
            sDrive      = p.drive;
            sDriveMix   = p.driveMix;
            sSubLevel   = p.subLevel;
            sOsc2Mix    = p.osc2Mix;
            sLpCutoff   = p.lpCutoff;
            sLpReso     = p.lpReso;
            sHpCutoff   = p.hpCutoff;
            sSatLowpass = p.satLowpass;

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

            // Sample layer setup (non-owning raw pointer, real-time safe)
            currentSample = sample;
            currentSampleGen = (sample != nullptr) ? sample->generation : 0u;
            if (currentSample != nullptr && currentSample->buffer.getNumSamples() > 1)
            {
                const int totalFrames = currentSample->buffer.getNumSamples();
                sampleReadPos = std::clamp (static_cast<double> (p.sampleStart), 0.0, 0.95)
                              * static_cast<double> (totalFrames - 1);
                sampleActive = true;
                voiceHasStereoSample = (currentSample->buffer.getNumChannels() > 1);
                voiceUsesStereoPreSat = voiceHasStereoSample && p.samplePreSat;
                lastSamplePitchSt = p.samplePitchSt;
                lastSampleRate = currentSample->sampleRate;
                cachedSampleRateRatio = (currentSample->sampleRate / sampleRate)
                                      * std::pow (2.0, static_cast<double> (p.samplePitchSt) / 12.0);
            }
            else
            {
                sampleReadPos = 0.0;
                sampleActive = false;
                voiceHasStereoSample = false;
                voiceUsesStereoPreSat = false;
            }
        }

        void startChoke() noexcept
        {
            if (active && ! choking)
                choking = true;
        }

        bool  isActive() const noexcept     { return active; }
        bool  isChoking() const noexcept    { return choking; }
        float getChokeGain() const noexcept { return chokeGain; }
        int   getAgeSamples() const noexcept { return ageSamples; }

        /** Returns the sample generation actively being read by this voice (0 if none). */
        uint32_t getActiveSampleGen() const noexcept
        {
            return (active && sampleActive && currentSample != nullptr) ? currentSampleGen : 0u;
        }

        /** Renders and accumulates a small sub-block (typically <= 32 samples) into outL/outR. */
        void renderBlock (const KickParams& p, float* outL, float* outR, int numSamples, bool& anyStereoOut) noexcept
        {
            if (! active || numSamples <= 0)
                return;

            const float blockAlpha = std::min (1.0f, static_cast<float> (numSamples) * invSmoothSamples);
            const float invN = 1.0f / static_cast<float> (numSamples);

            // Smooth continuous parameters across the sub-block to eliminate zipper noise
            const float prevDrive    = sDrive;
            const float prevDriveMix = sDriveMix;
            const float prevSubLevel = sSubLevel;
            const float prevOsc2Mix  = sOsc2Mix;

            sDrive      += (p.drive      - sDrive)      * blockAlpha;
            sDriveMix   += (p.driveMix   - sDriveMix)   * blockAlpha;
            sSubLevel   += (p.subLevel   - sSubLevel)   * blockAlpha;
            sOsc2Mix    += (p.osc2Mix    - sOsc2Mix)    * blockAlpha;
            sLpCutoff   += (p.lpCutoff   - sLpCutoff)   * blockAlpha;
            sLpReso     += (p.lpReso     - sLpReso)     * blockAlpha;
            sHpCutoff   += (p.hpCutoff   - sHpCutoff)   * blockAlpha;
            sSatLowpass += (p.satLowpass - sSatLowpass) * blockAlpha;

            const float dDrive    = (sDrive    - prevDrive)    * invN;
            const float dDriveMix = (sDriveMix - prevDriveMix) * invN;
            const float dSubLevel = (sSubLevel - prevSubLevel) * invN;
            const float dOsc2Mix  = (sOsc2Mix  - prevOsc2Mix)  * invN;

            float curDrive    = prevDrive;
            float curDriveMix = prevDriveMix;
            float curSubLevel = prevSubLevel;
            float curOsc2Mix  = prevOsc2Mix;

            // Control-rate filter setup (cached inside SvFilter; zero std::tan when static)
            bodyHp.setParameters (sHpCutoff, 0.7071f);
            saturator.setPostLowpass (sSatLowpass);
            const auto satMode = static_cast<Saturator::Mode> (std::clamp (p.driveType, 0, 3));
            const float lpQ = 0.7071f + sLpReso * sLpReso * 7.5f;

            const float tMsStart    = static_cast<float> (ageSamples) * msPerSample;
            const float tMsEnd      = tMsStart + static_cast<float> (numSamples) * msPerSample;
            const float bodyTStart  = tMsStart - p.clickPosMs;
            const float bodyTEnd    = tMsEnd   - p.clickPosMs;

            // Enforce tiny 0.2 ms ramp when free-phase + 0 ms attack to prevent start step clicks
            const float rawAttack = std::max (0.0f, p.ampAttackMs);
            const float ampAttack = (! p.phaseReset && rawAttack < 0.2f) ? 0.2f : rawAttack;
            const float ampHold   = std::max (0.0f, p.ampHoldMs);
            const float ampDecay  = std::max (5.0f, p.ampDecayMs * varDecayScale);
            const float subDecay  = std::max (10.0f, p.subDecayMs * varDecayScale);
            const float pitchDec  = std::max (1.0f, p.pitchDecayMs);
            const float subAtt    = std::max (1.5f, ampAttack);

            const float fEnvDec = std::max (5.0f, p.filterEnvMs);
            const bool  filterEnvActive = (std::abs (p.filterEnvAmt) > 0.005f)
                                       && (bodyTEnd >= 0.0f)
                                       && (bodyTStart < fEnvDec);
            if (! filterEnvActive)
                bodyLp.setParameters (sLpCutoff, lpQ);

            // Prepare incremental zero-exp-per-sample decay steppers ONLY for currently active curves
            const bool needPitchStep = (bodyTEnd >= 0.0f && bodyTStart < pitchDec);
            BoomulatorParams::DecayCurveStepper pitchStepper;
            if (needPitchStep)
                pitchStepper.prepare (bodyTStart / pitchDec, msPerSample / pitchDec, p.pitchCurve);

            const float ampDecStartMs = ampAttack + ampHold;
            const bool needAmpStep = (bodyTEnd >= ampDecStartMs && bodyTStart < ampDecStartMs + ampDecay);
            BoomulatorParams::DecayCurveStepper ampStepper;
            if (needAmpStep)
                ampStepper.prepare ((bodyTStart - ampDecStartMs) / ampDecay, msPerSample / ampDecay, p.ampCurve);

            const bool subEnabled = (curSubLevel > 0.001f || sSubLevel > 0.001f);
            const bool needSubStep = subEnabled && (bodyTEnd >= subAtt && bodyTStart < subAtt + subDecay);
            BoomulatorParams::DecayCurveStepper subStepper;
            if (needSubStep)
                subStepper.prepare ((bodyTStart - subAtt) / subDecay, msPerSample / subDecay, -0.55f);

            const float clickDec = std::max (0.5f, p.clickDecayMs);
            const bool needClick = (p.clickLevel > 0.001f && tMsStart < p.clickDecayMs);
            BoomulatorParams::DecayCurveStepper clickStepper;
            if (needClick)
                clickStepper.prepare (tMsStart / clickDec, msPerSample / clickDec, -0.78f);

            const bool needSample = sampleActive && (currentSample != nullptr) && (p.sampleLevel > 0.001f);
            BoomulatorParams::DecayCurveStepper sampleStepper;
            const float* smpCh0 = nullptr;
            const float* smpCh1 = nullptr;
            int smpNumFrames = 0;
            if (needSample)
            {
                const auto& buf = currentSample->buffer;
                smpNumFrames = buf.getNumSamples();
                smpCh0 = buf.getReadPointer (0);
                smpCh1 = buf.getNumChannels() > 1 ? buf.getReadPointer (1) : smpCh0;

                const float smpDec = std::max (5.0f, p.sampleDecayMs);
                sampleStepper.prepare (tMsStart / smpDec, msPerSample / smpDec, -0.35f);

                if (std::abs (p.samplePitchSt - lastSamplePitchSt) > 1.0e-4f
                    || std::abs (currentSample->sampleRate - lastSampleRate) > 0.5)
                {
                    lastSamplePitchSt = p.samplePitchSt;
                    lastSampleRate = currentSample->sampleRate;
                    cachedSampleRateRatio = (currentSample->sampleRate / sampleRate)
                                          * std::pow (2.0, static_cast<double> (p.samplePitchSt) / 12.0);
                }

                if (voiceHasStereoSample)
                {
                    anyStereoOut = true;
                    if (p.samplePreSat)
                        voiceUsesStereoPreSat = true;
                }
            }
            else if (voiceUsesStereoPreSat)
            {
                // Keep stereo output flag alive while stereo pre-sat filter tail decays
                anyStereoOut = true;
            }

            const bool doStereoSat = voiceUsesStereoPreSat;
            const float pitchDelta = trigPitchStart - trigPitchEnd;
            const float invAmpAttack = (ampAttack > 0.01f) ? (1.0f / ampAttack) : 0.0f;
            const float invSubAtt = 1.0f / subAtt;
            const float sampleMaxTimeMs = std::min (p.sampleLengthMs, p.sampleDecayMs);
            const bool  hasSampleStartFade = (p.sampleStart > 0.001f);
            const float clickPingBase = p.clickFreq * varClickTone;
            const float clickOutScale = p.clickLevel * trigClickGain * 0.9f;

            for (int i = 0; i < numSamples; ++i)
            {
                curDrive    += dDrive;
                curDriveMix += dDriveMix;
                curSubLevel += dSubLevel;
                curOsc2Mix  += dOsc2Mix;

                const float tMs = tMsStart + static_cast<float> (i) * msPerSample;
                const float bodyTimeMs = tMs - p.clickPosMs;

                // -------------------------------------------------------------
                // 1. Body & Osc 2 + Pitch Envelope + Amp Envelope
                // -------------------------------------------------------------
                float bodySample = 0.0f;
                float subSample  = 0.0f;
                bool  bodyAlive  = false;
                bool  subAlive   = false;

                if (bodyTimeMs >= 0.0f)
                {
                    const float pitchEnv = needPitchStep ? pitchStepper.next() : 0.0f;
                    const float bodyFreq = trigPitchEnd + pitchDelta * pitchEnv;

                    float ampEnv = 0.0f;
                    if (bodyTimeMs < ampAttack && ampAttack > 0.01f)
                    {
                        ampEnv = bodyTimeMs * invAmpAttack;
                        bodyAlive = true;
                        if (needAmpStep) (void) ampStepper.next();
                    }
                    else if (bodyTimeMs < ampDecStartMs)
                    {
                        ampEnv = 1.0f;
                        bodyAlive = true;
                        if (needAmpStep) (void) ampStepper.next();
                    }
                    else if (needAmpStep)
                    {
                        ampEnv = ampStepper.next();
                        bodyAlive = (ampEnv > 1.0e-5f);
                    }

                    if (bodyAlive)
                    {
                        const double phaseInc = static_cast<double> (bodyFreq) * static_cast<double> (invSampleRate);
                        const float ph = static_cast<float> (bodyPhase);
                        const float sineVal = fastSinTurns (ph);

                        float mixedOsc = sineVal;
                        if (curOsc2Mix > 0.001f)
                        {
                            float osc2Val = 0.0f;
                            if (p.osc2Shape == 0)
                            {
                                float shifted = ph + 0.25f;
                                if (shifted >= 1.0f) shifted -= 1.0f;
                                osc2Val = 4.0f * std::abs (shifted - 0.5f) - 1.0f;
                            }
                            else
                            {
                                const float dt = static_cast<float> (phaseInc);
                                osc2Val = 2.0f * ph - 1.0f - polyBlep (ph, dt);
                            }
                            mixedOsc = sineVal * (1.0f - curOsc2Mix * 0.45f) + osc2Val * curOsc2Mix * 0.65f;
                        }

                        bodyPhase += phaseInc;
                        if (bodyPhase >= 1.0)
                        {
                            bodyPhase -= 1.0;
                            if (bodyPhase >= 1.0)
                                bodyPhase -= std::floor (bodyPhase);
                        }

                        bodySample = mixedOsc * ampEnv;
                    }

                    // ---------------------------------------------------------
                    // 2. Body Filter (control-rate LP envelope every 16 samples + HP)
                    // ---------------------------------------------------------
                    if (filterEnvActive && (i & 15) == 0)
                    {
                        const float fT = std::clamp (bodyTimeMs / fEnvDec, 0.0f, 1.0f);
                        const float fEnv = BoomulatorParams::evalDecayCurve (fT, -0.6f);
                        const float octaves = p.filterEnvAmt * 5.0f * fEnv;
                        const float lpFreq = std::clamp (sLpCutoff * std::exp2 (octaves), 40.0f, 20000.0f);
                        bodyLp.setParameters (lpFreq, lpQ);
                    }

                    bodySample = bodyLp.process (bodySample, SvFilter::Mode::Lowpass);
                    bodySample = bodyHp.process (bodySample, SvFilter::Mode::Highpass);

                    // ---------------------------------------------------------
                    // 3. Dedicated Tail / Sub Oscillator (phase-locked clean sine)
                    // ---------------------------------------------------------
                    if (subEnabled)
                    {
                        float subEnv = 0.0f;
                        if (bodyTimeMs < subAtt)
                        {
                            subEnv = bodyTimeMs * invSubAtt;
                            subAlive = true;
                            if (needSubStep) (void) subStepper.next();
                        }
                        else if (needSubStep)
                        {
                            subEnv = subStepper.next();
                            subAlive = (subEnv > 1.0e-5f);
                        }

                        if (subAlive)
                        {
                            const float subFreq = trigPitchEnd + pitchDelta * pitchEnv * 0.18f;
                            subSample = fastSinTurns (static_cast<float> (subPhase)) * subEnv * curSubLevel * 0.85f;

                            subPhase += static_cast<double> (subFreq) * static_cast<double> (invSampleRate);
                            if (subPhase >= 1.0)
                            {
                                subPhase -= 1.0;
                                if (subPhase >= 1.0)
                                    subPhase -= std::floor (subPhase);
                            }
                        }
                    }
                }
                else
                {
                    // Inside click pre-delay window -> body will start soon
                    bodyAlive = true;
                    if (needPitchStep) (void) pitchStepper.next();
                    if (needAmpStep)   (void) ampStepper.next();
                    if (needSubStep)   (void) subStepper.next();
                }

                // -------------------------------------------------------------
                // 4. Transient / Click Generator
                // -------------------------------------------------------------
                float clickSample = 0.0f;
                bool  clickAlive  = false;

                if (needClick && tMs < p.clickDecayMs)
                {
                    const float clickEnv = clickStepper.next();
                    clickAlive = (clickEnv > 1.0e-5f);

                    float rawClick = 0.0f;
                    if (p.clickType == 0)
                    {
                        rawClick = nextBipolarRand();
                    }
                    else if (p.clickType == 1)
                    {
                        const float pingFreq = clickPingBase * (0.65f + 0.85f * clickEnv);
                        rawClick = fastSinTurns (static_cast<float> (clickPhase));
                        clickPhase += static_cast<double> (pingFreq) * static_cast<double> (invSampleRate);
                        if (clickPhase >= 1.0)
                        {
                            clickPhase -= 1.0;
                            if (clickPhase >= 1.0)
                                clickPhase -= std::floor (clickPhase);
                        }
                    }
                    else
                    {
                        const float noise = nextBipolarRand();
                        const float pingFreq = clickPingBase * (0.65f + 0.85f * clickEnv);
                        const float ping = fastSinTurns (static_cast<float> (clickPhase));
                        clickPhase += static_cast<double> (pingFreq) * static_cast<double> (invSampleRate);
                        if (clickPhase >= 1.0)
                        {
                            clickPhase -= 1.0;
                            if (clickPhase >= 1.0)
                                clickPhase -= std::floor (clickPhase);
                        }
                        rawClick = 0.55f * noise + 0.65f * ping;
                    }

                    rawClick = clickHp.process (rawClick, SvFilter::Mode::Highpass);
                    rawClick = clickLp.process (rawClick, SvFilter::Mode::Lowpass);
                    clickSample = rawClick * clickEnv * clickOutScale;
                }
                else if (needClick)
                {
                    (void) clickStepper.next();
                }

                // -------------------------------------------------------------
                // 5. Optional Sample Layer (stereo-capable)
                // -------------------------------------------------------------
                float sampL = 0.0f;
                float sampR = 0.0f;

                if (sampleActive && needSample)
                {
                    const int idx0 = static_cast<int> (sampleReadPos);
                    if (idx0 >= 0 && idx0 < smpNumFrames - 1 && tMs < sampleMaxTimeMs)
                    {
                        const float frac = static_cast<float> (sampleReadPos - static_cast<double> (idx0));
                        float sEnv = sampleStepper.next();

                        if (hasSampleStartFade && tMs < 0.5f)
                            sEnv *= (tMs * 2.0f);

                        const float remainingLenMs = p.sampleLengthMs - tMs;
                        if (remainingLenMs < 3.0f)
                            sEnv *= std::clamp (remainingLenMs * (1.0f / 3.0f), 0.0f, 1.0f);

                        const float gain = sEnv * p.sampleLevel;
                        sampL = (smpCh0[idx0] + (smpCh0[idx0 + 1] - smpCh0[idx0]) * frac) * gain;
                        sampR = (smpCh1 == smpCh0)
                            ? sampL
                            : (smpCh1[idx0] + (smpCh1[idx0 + 1] - smpCh1[idx0]) * frac) * gain;

                        sampleReadPos += cachedSampleRateRatio;
                    }
                    else
                    {
                        sampleActive = false;
                    }
                }

                // -------------------------------------------------------------
                // 6. Routing into Saturation (mono fast-path when possible) & Mix
                // -------------------------------------------------------------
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

                float satL = 0.0f;
                float satR = 0.0f;
                if (doStereoSat)
                {
                    satL = saturator.processSample (preSatL, 0, satMode, curDrive, curDriveMix);
                    satR = saturator.processSample (preSatR, 1, satMode, curDrive, curDriveMix);
                }
                else
                {
                    satL = saturator.processMonoSample (preSatL, satMode, curDrive, curDriveMix);
                    satR = satL;
                }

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

                mixL *= trigLevelGain;
                mixR *= trigLevelGain;

                // Fast micro-choke fadeout (4 ms) when stolen by a new hit
                if (choking)
                {
                    chokeGain -= chokeStep;
                    if (chokeGain <= 0.0f)
                    {
                        chokeGain = 0.0f;
                        active = false;
                        sampleActive = false;
                        ++ageSamples;
                        break;
                    }
                    mixL *= chokeGain;
                    mixR *= chokeGain;
                }

                // Let resonant bodyLp / bodyHp / saturator filter tails decay cleanly below -120 dB
                const bool envAlive = bodyAlive || subAlive || clickAlive || sampleActive;
                if (! envAlive)
                {
                    ++tailSamples;
                    if (std::abs (mixL) < 1.0e-6f && std::abs (mixR) < 1.0e-6f)
                    {
                        if (++silentRun >= 64)
                        {
                            active = false;
                            ++ageSamples;
                            break;
                        }
                    }
                    else
                    {
                        silentRun = 0;
                    }

                    // Safety fade-out cap at 250 ms post-envelope so high-Q resonance never lingers indefinitely
                    if (tailSamples > maxTailSamples)
                    {
                        const int over = tailSamples - maxTailSamples;
                        if (over >= tailFadeSamples)
                        {
                            active = false;
                            ++ageSamples;
                            break;
                        }
                        const float fade = 1.0f - static_cast<float> (over) / static_cast<float> (tailFadeSamples);
                        mixL *= fade;
                        mixR *= fade;
                    }
                }
                else
                {
                    tailSamples = 0;
                    silentRun = 0;
                }

                outL[i] += mixL;
                outR[i] += mixR;
                ++ageSamples;
            }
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
        float msPerSample = 1000.0f / 44100.0f;
        float chokeStep = 1.0f / (0.004f * 44100.0f);
        float invSmoothSamples = 1.0f / (0.006f * 44100.0f);
        int   maxTailSamples = 11025;
        int   tailFadeSamples = 176;

        bool  active = false;
        bool  choking = false;
        float chokeGain = 1.0f;
        int   ageSamples = 0;
        int   tailSamples = 0;
        int   silentRun = 0;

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

        // Smoothed per-voice parameters (anti-zipper)
        float sDrive      = 0.25f;
        float sDriveMix   = 1.0f;
        float sSubLevel   = 0.35f;
        float sOsc2Mix    = 0.12f;
        float sLpCutoff   = 18000.0f;
        float sLpReso     = 0.05f;
        float sHpCutoff   = 22.0f;
        float sSatLowpass = 11000.0f;

        uint32_t rngState = 0x12345678u;

        SvFilter bodyLp;
        SvFilter bodyHp;
        SvFilter clickLp;
        SvFilter clickHp;
        Saturator saturator;

        const SampleData* currentSample = nullptr;
        uint32_t currentSampleGen = 0;
        double sampleReadPos = 0.0;
        double cachedSampleRateRatio = 1.0;
        double lastSampleRate = -1.0;
        float  lastSamplePitchSt = -999.0f;
        bool   sampleActive = false;
        bool   voiceHasStereoSample = false;
        bool   voiceUsesStereoPreSat = false;
    };
}
