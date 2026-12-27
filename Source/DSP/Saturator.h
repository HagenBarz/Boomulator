/*
  ==============================================================================

    Boomulator - DSP/Saturator.h
    2x-oversampled multi-mode saturator (Soft Clip, Tube, Tape, Hard Clip)
    with gain compensation, DC blocking, and post-saturation lowpass filter.

  ==============================================================================
*/

#pragma once

#include "Filters.h"
#include <cmath>
#include <algorithm>

namespace BoomulatorDSP
{
    class Saturator
    {
    public:
        enum class Mode
        {
            SoftClip = 0,
            Tube     = 1,
            Tape     = 2,
            HardClip = 3
        };

        void prepare (double sr) noexcept
        {
            sampleRate = std::max (8000.0, sr);
            for (int ch = 0; ch < 2; ++ch)
            {
                dc[ch].prepare (sampleRate);
                postLp[ch].prepare (sampleRate);
                aaFilter[ch].prepare (sampleRate * 2.0);
                aaFilter[ch].setParameters (static_cast<float> (sampleRate * 0.42), 0.7071f);
                prevIn[ch] = 0.0f;
            }
        }

        void reset() noexcept
        {
            for (int ch = 0; ch < 2; ++ch)
            {
                dc[ch].reset();
                postLp[ch].reset();
                aaFilter[ch].reset();
                prevIn[ch] = 0.0f;
            }
        }

        void setPostLowpass (float cutoffHz) noexcept
        {
            if (std::abs (cutoffHz - lastLpFreq) < 1.0f)
                return;
            lastLpFreq = cutoffHz;
            for (int ch = 0; ch < 2; ++ch)
                postLp[ch].setParameters (cutoffHz, 0.7071f);
        }

        inline float processSample (float in, int channel, Mode mode, float driveNorm, float mix) noexcept
        {
            const float d = std::clamp (driveNorm, 0.0f, 1.0f);
            const float m = std::clamp (mix, 0.0f, 1.0f);

            if (d <= 0.0005f || m <= 0.0005f)
            {
                prevIn[channel] = in;
                return in;
            }

            // Input gain: 1x up to ~16x (+24 dB) with musical taper
            const float gain = 1.0f + d * d * 14.0f + d * 1.5f;

            // 2x oversampling: midpoint interpolation + waveshape + anti-alias lowpass + decimate
            const float mid = 0.5f * (prevIn[channel] + in);
            prevIn[channel] = in;

            const float s0 = shape (mid * gain, mode);
            const float s1 = shape (in  * gain, mode);

            (void) aaFilter[channel].process (s0, SvFilter::Mode::Lowpass);
            float wet = aaFilter[channel].process (s1, SvFilter::Mode::Lowpass);

            // Remove any asymmetric DC offset (especially for Tube mode)
            wet = dc[channel].process (wet);

            // Auto-gain compensation so saturation adds perceived punch & density without jumping +12 dB
            const float comp = 1.0f / (1.0f + d * 0.45f);
            wet *= comp;

            // Post-saturation lowpass to tame harsh upper harmonics
            if (lastLpFreq < 19500.0f)
                wet = postLp[channel].process (wet, SvFilter::Mode::Lowpass);

            return in + (wet - in) * m;
        }

    private:
        static inline float shape (float x, Mode mode) noexcept
        {
            switch (mode)
            {
                case Mode::SoftClip:
                    return std::tanh (x);

                case Mode::Tube:
                {
                    // Warm asymmetric triode-style curve (even + odd harmonics)
                    const float biased = x + 0.18f * x * x;
                    if (biased >= 0.0f)
                        return std::tanh (biased * 1.15f);
                    return std::tanh (biased * 0.85f) * 1.12f;
                }

                case Mode::Tape:
                {
                    // Smooth magnetic saturation with softer knee and gentle compression
                    const float ax = std::abs (x);
                    const float compressed = x / std::pow (1.0f + std::pow (ax * 0.9f, 2.2f), 1.0f / 2.2f);
                    return compressed * 1.08f;
                }

                case Mode::HardClip:
                {
                    // Aggressive clipper with tiny micro-knee to reduce harshness
                    constexpr float threshold = 0.85f;
                    if (x > threshold)
                        return threshold + 0.15f * std::tanh ((x - threshold) / 0.15f);
                    if (x < -threshold)
                        return -threshold + 0.15f * std::tanh ((x + threshold) / 0.15f);
                    return x;
                }
            }
            return std::tanh (x);
        }

        double sampleRate = 44100.0;
        DcBlocker dc[2];
        SvFilter postLp[2];
        SvFilter aaFilter[2];
        float prevIn[2] = { 0.0f, 0.0f };
        float lastLpFreq = 12000.0f;
    };
}
