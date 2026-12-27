/*
  ==============================================================================

    Boomulator - Parameters.h
    Central parameter definitions, IDs, ranges, and musical note helpers.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <cmath>

namespace BoomulatorParams
{
    // Body & Pitch
    inline constexpr const char* pitchStart    = "pitchStart";
    inline constexpr const char* pitchEnd      = "pitchEnd";
    inline constexpr const char* pitchDecay    = "pitchDecay";
    inline constexpr const char* pitchCurve    = "pitchCurve";
    inline constexpr const char* snapToNote    = "snapToNote";
    inline constexpr const char* keytrack      = "keytrack";
    inline constexpr const char* phaseReset    = "phaseReset";
    inline constexpr const char* osc2Shape     = "osc2Shape";
    inline constexpr const char* osc2Mix       = "osc2Mix";

    // Amp Envelope
    inline constexpr const char* ampAttack     = "ampAttack";
    inline constexpr const char* ampHold       = "ampHold";
    inline constexpr const char* ampDecay      = "ampDecay";
    inline constexpr const char* ampCurve      = "ampCurve";

    // Transient / Click
    inline constexpr const char* clickType     = "clickType";
    inline constexpr const char* clickLevel    = "clickLevel";
    inline constexpr const char* clickDecay    = "clickDecay";
    inline constexpr const char* clickFreq     = "clickFreq";
    inline constexpr const char* clickFilter   = "clickFilter";
    inline constexpr const char* clickPosition = "clickPosition";
    inline constexpr const char* clickPreSat   = "clickPreSat";

    // Saturation / Distortion
    inline constexpr const char* driveType     = "driveType";
    inline constexpr const char* drive         = "drive";
    inline constexpr const char* satLowpass    = "satLowpass";
    inline constexpr const char* driveMix      = "driveMix";

    // Filter
    inline constexpr const char* lpCutoff      = "lpCutoff";
    inline constexpr const char* lpReso        = "lpReso";
    inline constexpr const char* hpCutoff      = "hpCutoff";
    inline constexpr const char* filterEnvAmt  = "filterEnvAmt";
    inline constexpr const char* filterEnvDec  = "filterEnvDec";

    // Sub & Mono
    inline constexpr const char* subLevel      = "subLevel";
    inline constexpr const char* subDecay      = "subDecay";
    inline constexpr const char* monoFreq      = "monoFreq";

    // Dynamics & Output
    inline constexpr const char* velToLevel    = "velToLevel";
    inline constexpr const char* velToPitch    = "velToPitch";
    inline constexpr const char* velToClick    = "velToClick";
    inline constexpr const char* humanize      = "humanize";
    inline constexpr const char* outputGain    = "outputGain";
    inline constexpr const char* outputLimiter = "outputLimiter";

    // Sample Layer
    inline constexpr const char* sampleLevel   = "sampleLevel";
    inline constexpr const char* sampleStart   = "sampleStart";
    inline constexpr const char* sampleLength  = "sampleLength";
    inline constexpr const char* sampleDecay   = "sampleDecay";
    inline constexpr const char* samplePitch   = "samplePitch";
    inline constexpr const char* samplePreSat  = "samplePreSat";

    // MIDI Input Filter (persisted in DAW state, intentionally excluded from XML presets)
    inline constexpr const char* midiNoteMode    = "midiNoteMode";
    inline constexpr const char* midiTriggerNote = "midiTriggerNote";
    inline constexpr const char* midiChannel     = "midiChannel";

    inline juce::String midiNoteToDisplayString (int noteNumber)
    {
        static const char* noteNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        const int n = juce::jlimit (0, 127, noteNumber);
        const int octave = (n / 12) - 1;
        return juce::String (noteNames[n % 12]) + juce::String (octave) + " (" + juce::String (n) + ")";
    }

    inline constexpr std::array<const char*, 44> kAllPresetParams = {
        pitchStart, pitchEnd, pitchDecay, pitchCurve,
        snapToNote, keytrack, phaseReset, osc2Shape, osc2Mix,
        ampAttack, ampHold, ampDecay, ampCurve,
        clickType, clickLevel, clickDecay, clickFreq, clickFilter, clickPosition, clickPreSat,
        driveType, drive, satLowpass, driveMix,
        lpCutoff, lpReso, hpCutoff, filterEnvAmt, filterEnvDec,
        subLevel, subDecay, monoFreq,
        velToLevel, velToPitch, velToClick, humanize, outputGain, outputLimiter,
        sampleLevel, sampleStart, sampleLength, sampleDecay, samplePitch, samplePreSat
    };

    inline float snapFrequencyToMidiNote (float hz) noexcept
    {
        if (hz <= 1.0f)
            return hz;
        const float midiNote = 69.0f + 12.0f * std::log2 (hz / 440.0f);
        const float rounded  = std::round (midiNote);
        return 440.0f * std::pow (2.0f, (rounded - 69.0f) / 12.0f);
    }

    inline juce::String frequencyToNoteName (float hz)
    {
        static const char* noteNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        if (hz <= 1.0f)
            return "--";
        const int midiNote = static_cast<int> (std::round (69.0f + 12.0f * std::log2 (hz / 440.0f)));
        const int noteIdx  = ((midiNote % 12) + 12) % 12;
        const int octave   = (midiNote / 12) - 1;
        return juce::String (noteNames[noteIdx]) + juce::String (octave);
    }

    /** Evaluates a decay envelope shape for normalized progress t in [0, 1].
        Returns 1.0 at t=0 and 0.0 at t=1.
        curve in [-1, +1]:
          -1.0 = steep exponential decay
           0.0 = linear decay
          +1.0 = convex / punchy hold-like decay
    */
    inline float evalDecayCurve (float t, float curve) noexcept
    {
        const float clampedT = juce::jlimit (0.0f, 1.0f, t);
        if (std::abs (curve) < 1.0e-4f)
            return 1.0f - clampedT;

        if (curve < 0.0f)
        {
            // Exponential decay (k > 0)
            const float k = -curve * 6.5f;
            const float eMin = std::exp (-k);
            return (std::exp (-k * clampedT) - eMin) / (1.0f - eMin);
        }
        else
        {
            // Convex decay: stays fuller longer, then drops
            const float k = curve * 4.5f;
            const float eMin = std::exp (-k);
            return (1.0f - std::exp (-k * (1.0f - clampedT))) / (1.0f - eMin);
        }
    }

    /** Zero-exp-per-sample incremental evaluator for evalDecayCurve() over a small block.
        Anchored at tStart once per sub-block, then advances by 1 multiply per sample! */
    struct DecayCurveStepper
    {
        void prepare (float tStart, float dtPerSample, float curve) noexcept
        {
            tCur = tStart;
            dt   = dtPerSample;

            if (std::abs (curve) < 1.0e-4f)
            {
                isLinear = true;
                return;
            }

            isLinear = false;
            const float clampedT = juce::jlimit (0.0f, 1.0f, tStart);
            if (curve < 0.0f)
            {
                const float k        = -curve * 6.5f;
                const float eMin     = std::exp (-k);
                const float invDenom = 1.0f / (1.0f - eMin);
                offset = -eMin * invDenom;
                scale  =  invDenom;
                expCur = std::exp (-k * clampedT);
                expMul = std::exp (-k * dtPerSample);
            }
            else
            {
                const float k        = curve * 4.5f;
                const float eMin     = std::exp (-k);
                const float invDenom = 1.0f / (1.0f - eMin);
                offset =  invDenom;
                scale  = -invDenom;
                expCur = std::exp (-k * (1.0f - clampedT));
                expMul = std::exp ( k * dtPerSample);
            }
        }

        /** Evaluates current value and advances by one sample. */
        inline float next() noexcept
        {
            float val = 0.0f;
            if (tCur <= 0.0f)
            {
                val = 1.0f;
                tCur += dt;
                // Re-anchor expCur at tCur if we just crossed 0 from negative tStart
                if (! isLinear && tCur > 0.0f)
                    expCur *= expMul;
                return val;
            }

            if (tCur >= 1.0f)
            {
                tCur += dt;
                return 0.0f;
            }

            if (isLinear)
            {
                val = 1.0f - tCur;
            }
            else
            {
                val = std::clamp (offset + scale * expCur, 0.0f, 1.0f);
                expCur *= expMul;
            }

            tCur += dt;
            return val;
        }

        float tCur   = 0.0f;
        float dt     = 0.0f;
        float offset = 0.0f;
        float scale  = 1.0f;
        float expCur = 1.0f;
        float expMul = 1.0f;
        bool  isLinear = true;
    };

    inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

        auto hzFormat = [] (float v, int) -> juce::String
        {
            if (v >= 1000.0f)
                return juce::String (v / 1000.0f, 2) + " kHz";
            if (v >= 100.0f)
                return juce::String (v, 0) + " Hz";
            return juce::String (v, 1) + " Hz";
        };

        auto msFormat = [] (float v, int) -> juce::String
        {
            if (v >= 1000.0f)
                return juce::String (v / 1000.0f, 2) + " s";
            if (v >= 100.0f)
                return juce::String (v, 0) + " ms";
            return juce::String (v, 1) + " ms";
        };

        auto pctFormat = [] (float v, int) -> juce::String
        {
            return juce::String (juce::roundToInt (v * 100.0f)) + "%";
        };

        auto curveFormat = [] (float v, int) -> juce::String
        {
            if (std::abs (v) < 0.03f)
                return "Lin";
            if (v < 0.0f)
                return "Exp " + juce::String (juce::roundToInt (-v * 100.0f)) + "%";
            return "Log " + juce::String (juce::roundToInt (v * 100.0f)) + "%";
        };

        auto dbFormat = [] (float v, int) -> juce::String
        {
            return (v > 0.0f ? "+" : "") + juce::String (v, 1) + " dB";
        };

        // --- Body & Pitch ---
        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { pitchStart, 1 }, "Pitch Start",
            juce::NormalisableRange<float> (50.0f, 1200.0f, 0.1f, 0.35f), 260.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (hzFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { pitchEnd, 1 }, "Pitch End",
            juce::NormalisableRange<float> (25.0f, 160.0f, 0.1f, 0.45f), 50.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (hzFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { pitchDecay, 1 }, "Pitch Decay",
            juce::NormalisableRange<float> (4.0f, 450.0f, 0.1f, 0.35f), 48.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (msFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { pitchCurve, 1 }, "Pitch Curve",
            juce::NormalisableRange<float> (-1.0f, 1.0f, 0.01f), -0.68f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (curveFormat)));

        params.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { snapToNote, 1 }, "Snap to Note", false));

        params.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { keytrack, 1 }, "Keytrack", false));

        params.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { phaseReset, 1 }, "Phase Reset", true));

        params.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { osc2Shape, 1 }, "Osc 2 Shape",
            juce::StringArray { "Triangle", "Saw" }, 0));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { osc2Mix, 1 }, "Osc 2 Mix",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.12f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (pctFormat)));

        // --- Amp Envelope ---
        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { ampAttack, 1 }, "Amp Attack",
            juce::NormalisableRange<float> (0.0f, 5.0f, 0.05f, 0.6f), 0.4f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (msFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { ampHold, 1 }, "Amp Hold",
            juce::NormalisableRange<float> (0.0f, 250.0f, 0.1f, 0.4f), 8.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (msFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { ampDecay, 1 }, "Amp Decay",
            juce::NormalisableRange<float> (25.0f, 2500.0f, 0.5f, 0.35f), 300.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (msFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { ampCurve, 1 }, "Amp Curve",
            juce::NormalisableRange<float> (-1.0f, 1.0f, 0.01f), -0.45f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (curveFormat)));

        // --- Transient / Click ---
        params.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { clickType, 1 }, "Click Type",
            juce::StringArray { "Noise", "Sine Ping", "Hybrid" }, 2));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { clickLevel, 1 }, "Click Level",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.38f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (pctFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { clickDecay, 1 }, "Click Decay",
            juce::NormalisableRange<float> (1.0f, 60.0f, 0.1f, 0.4f), 11.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (msFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { clickFreq, 1 }, "Click Freq",
            juce::NormalisableRange<float> (600.0f, 6000.0f, 1.0f, 0.45f), 2400.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (hzFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { clickFilter, 1 }, "Click Filter",
            juce::NormalisableRange<float> (400.0f, 16000.0f, 1.0f, 0.35f), 7500.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (hzFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { clickPosition, 1 }, "Click Pos",
            juce::NormalisableRange<float> (0.0f, 12.0f, 0.1f, 0.7f), 0.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) -> juce::String
            {
                if (v < 0.05f)
                    return "In Body";
                return "Pre " + juce::String (v, 1) + " ms";
            })));

        params.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { clickPreSat, 1 }, "Click Pre-Sat", true));

        // --- Saturation ---
        params.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { driveType, 1 }, "Drive Type",
            juce::StringArray { "Soft Clip", "Tube", "Tape", "Hard Clip" }, 0));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { drive, 1 }, "Drive",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.25f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (pctFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { satLowpass, 1 }, "Post-Sat LP",
            juce::NormalisableRange<float> (300.0f, 20000.0f, 1.0f, 0.3f), 11000.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (hzFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { driveMix, 1 }, "Drive Mix",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (pctFormat)));

        // --- Filter ---
        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { lpCutoff, 1 }, "Body LP",
            juce::NormalisableRange<float> (80.0f, 20000.0f, 1.0f, 0.3f), 18000.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (hzFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { lpReso, 1 }, "LP Reso",
            juce::NormalisableRange<float> (0.0f, 0.85f, 0.001f), 0.05f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (pctFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { hpCutoff, 1 }, "Sub HP",
            juce::NormalisableRange<float> (10.0f, 150.0f, 0.5f, 0.5f), 22.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (hzFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { filterEnvAmt, 1 }, "Filter Env",
            juce::NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) -> juce::String
            {
                const int pct = juce::roundToInt (v * 100.0f);
                return (pct > 0 ? "+" : "") + juce::String (pct) + "%";
            })));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { filterEnvDec, 1 }, "Filter Decay",
            juce::NormalisableRange<float> (8.0f, 600.0f, 0.5f, 0.35f), 85.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (msFormat)));

        // --- Sub & Mono ---
        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { subLevel, 1 }, "Sub Level",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.35f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (pctFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { subDecay, 1 }, "Sub Decay",
            juce::NormalisableRange<float> (40.0f, 3500.0f, 1.0f, 0.35f), 420.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (msFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { monoFreq, 1 }, "Mono Below",
            juce::NormalisableRange<float> (0.0f, 300.0f, 1.0f, 0.65f), 120.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) -> juce::String
            {
                if (v < 15.0f)
                    return "Off";
                return juce::String (juce::roundToInt (v)) + " Hz";
            })));

        // --- Dynamics & Output ---
        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { velToLevel, 1 }, "Vel -> Level",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.65f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (pctFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { velToPitch, 1 }, "Vel -> Pitch",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.20f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (pctFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { velToClick, 1 }, "Vel -> Click",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.40f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (pctFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { humanize, 1 }, "Variation",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (pctFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { outputGain, 1 }, "Output Gain",
            juce::NormalisableRange<float> (-24.0f, 6.0f, 0.1f), 0.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (dbFormat)));

        params.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { outputLimiter, 1 }, "Output Protect",
            juce::StringArray { "Off", "Soft Clip", "Limiter" }, 2));

        // --- Sample Layer ---
        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { sampleLevel, 1 }, "Sample Level",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.60f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (pctFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { sampleStart, 1 }, "Sample Start",
            juce::NormalisableRange<float> (0.0f, 0.95f, 0.001f), 0.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (pctFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { sampleLength, 1 }, "Sample Length",
            juce::NormalisableRange<float> (5.0f, 2000.0f, 0.5f, 0.35f), 1000.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (msFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { sampleDecay, 1 }, "Sample Decay",
            juce::NormalisableRange<float> (10.0f, 2000.0f, 1.0f, 0.35f), 350.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (msFormat)));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { samplePitch, 1 }, "Sample Pitch",
            juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) -> juce::String
            {
                return (v > 0.0f ? "+" : "") + juce::String (v, 1) + " st";
            })));

        params.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { samplePreSat, 1 }, "Sample Pre-Sat", false));

        // --- MIDI Input Filter (preserved across preset changes) ---
        params.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { midiNoteMode, 1 }, "MIDI Note Mode",
            juce::StringArray { "All Notes", "Single Note" }, 0));

        params.push_back (std::make_unique<juce::AudioParameterInt> (
            juce::ParameterID { midiTriggerNote, 1 }, "MIDI Trigger Note",
            0, 127, 36,
            juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int)
            {
                return midiNoteToDisplayString (v);
            })));

        juce::StringArray channels;
        channels.add ("Omni");
        for (int ch = 1; ch <= 16; ++ch)
            channels.add ("Ch " + juce::String (ch));

        params.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { midiChannel, 1 }, "MIDI Channel",
            channels, 0));

        return { params.begin(), params.end() };
    }
}
