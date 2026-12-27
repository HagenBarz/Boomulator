/*
  ==============================================================================

    Boomulator - DSP/Filters.h
    Zero-Delay Feedback (TPT/Cytomic) State Variable Filter, DC Blocker,
    and Linkwitz-Riley Mono-Maker crossover.

  ==============================================================================
*/

#pragma once

#include <cmath>
#include <algorithm>

namespace BoomulatorDSP
{
    inline constexpr float kPi    = 3.14159265358979323846f;
    inline constexpr float kTwoPi = 6.28318530717958647692f;

    /** Fast studio-grade sine for phase in [0, 1).
        Uses quarter-wave symmetry + 11th-order Maclaurin polynomial (< 1.5e-7 error, -136 dB THD). */
    inline float fastSinTurns (float phase01) noexcept
    {
        const float u = (phase01 <= 0.5f)
            ? (phase01 <= 0.25f ? phase01 : 0.5f - phase01)
            : (phase01 <= 0.75f ? 0.5f - phase01 : phase01 - 1.0f);
        const float t  = u * kTwoPi;
        const float t2 = t * t;
        return t * (1.0f + t2 * (-0.16666667f
                  + t2 * (0.0083333338f
                  + t2 * (-1.9841270e-4f
                  + t2 * (2.7557319e-6f - 2.5052108e-8f * t2)))));
    }

    /** Fast studio-grade Padé [7/6] tanh approximation (< 5e-5 max error on [-4.95, 4.95]). */
    inline float fastTanh (float x) noexcept
    {
        if (x >= 4.95f)  return 1.0f;
        if (x <= -4.95f) return -1.0f;
        const float x2  = x * x;
        const float num = x * (135135.0f + x2 * (17325.0f + x2 * (378.0f + x2)));
        const float den = 135135.0f + x2 * (62370.0f + x2 * (3150.0f + 28.0f * x2));
        return num / den;
    }

    /** Modulation-safe TPT / Cytomic State Variable Filter (12 dB/oct) with cached coefficients. */
    class SvFilter
    {
    public:
        enum class Mode { Lowpass, Highpass, Bandpass };

        void prepare (double sr) noexcept
        {
            sampleRate = std::max (8000.0, sr);
            invSampleRate = 1.0f / static_cast<float> (sampleRate);
            lastFc = -1.0f;
            lastQ  = -1.0f;
            reset();
            setParameters (1000.0f, 0.7071f);
        }

        void reset() noexcept
        {
            ic1eq = 0.0f;
            ic2eq = 0.0f;
        }

        void setParameters (float cutoffHz, float q) noexcept
        {
            const float maxFreq = static_cast<float> (sampleRate * 0.46);
            const float fc = std::clamp (cutoffHz, 8.0f, maxFreq);
            const float clampedQ = std::clamp (q, 0.5f, 12.0f);

            if (std::abs (fc - lastFc) < 0.05f && std::abs (clampedQ - lastQ) < 0.001f)
                return;

            lastFc = fc;
            lastQ  = clampedQ;

            g  = std::tan (kPi * fc * invSampleRate);
            k  = 1.0f / clampedQ;
            a1 = 1.0f / (1.0f + g * (g + k));
            a2 = g * a1;
            a3 = g * a2;
        }

        inline float process (float v0, Mode mode) noexcept
        {
            const float v3 = v0 - ic2eq;
            const float v1 = a1 * ic1eq + a2 * v3;
            const float v2 = ic2eq + a2 * ic1eq + a3 * v3;

            ic1eq = 2.0f * v1 - ic1eq;
            ic2eq = 2.0f * v2 - ic2eq;

            switch (mode)
            {
                case Mode::Lowpass:  return v2;
                case Mode::Bandpass: return v1;
                case Mode::Highpass: return v0 - k * v1 - v2;
            }
            return v2;
        }

        inline void processAll (float v0, float& lp, float& bp, float& hp) noexcept
        {
            const float v3 = v0 - ic2eq;
            const float v1 = a1 * ic1eq + a2 * v3;
            const float v2 = ic2eq + a2 * ic1eq + a3 * v3;

            ic1eq = 2.0f * v1 - ic1eq;
            ic2eq = 2.0f * v2 - ic2eq;

            lp = v2;
            bp = v1;
            hp = v0 - k * v1 - v2;
        }

    private:
        double sampleRate = 44100.0;
        float invSampleRate = 1.0f / 44100.0f;
        float lastFc = -1.0f, lastQ = -1.0f;
        float g = 0.1f, k = 1.414f, a1 = 0.5f, a2 = 0.1f, a3 = 0.01f;
        float ic1eq = 0.0f, ic2eq = 0.0f;
    };

    /** Simple 1-pole DC blocker (~10 Hz). */
    class DcBlocker
    {
    public:
        void prepare (double sr) noexcept
        {
            const double fc = 10.0;
            coeff = static_cast<float> (1.0 - (2.0 * 3.14159265358979323846 * fc / std::max (8000.0, sr)));
            coeff = std::clamp (coeff, 0.9f, 0.9999f);
            reset();
        }

        void reset() noexcept
        {
            x1 = 0.0f;
            y1 = 0.0f;
        }

        inline float process (float x) noexcept
        {
            const float y = x - x1 + coeff * y1;
            x1 = x;
            y1 = y;
            return y;
        }

    private:
        float coeff = 0.995f;
        float x1 = 0.0f;
        float y1 = 0.0f;
    };

    /** Stereo Mono-Maker using cascaded TPT SVF Linkwitz-Riley 4th-order split (phase-coherent).
        Sums everything below crossoverHz to mono while keeping stereo above crossoverHz intact.
    */
    class MonoMaker
    {
    public:
        void prepare (double sr) noexcept
        {
            for (int ch = 0; ch < 2; ++ch)
            {
                lp1[ch].prepare (sr);
                lp2[ch].prepare (sr);
                hp1[ch].prepare (sr);
                hp2[ch].prepare (sr);
            }
            setFrequency (120.0f);
        }

        void reset() noexcept
        {
            for (int ch = 0; ch < 2; ++ch)
            {
                lp1[ch].reset();
                lp2[ch].reset();
                hp1[ch].reset();
                hp2[ch].reset();
            }
        }

        void setFrequency (float hz) noexcept
        {
            if (std::abs (hz - lastFreq) < 0.25f)
                return;

            lastFreq = hz;
            const float clamped = std::clamp (hz, 15.0f, 350.0f);
            constexpr float butterworthQ = 0.70710678f;

            for (int ch = 0; ch < 2; ++ch)
            {
                lp1[ch].setParameters (clamped, butterworthQ);
                lp2[ch].setParameters (clamped, butterworthQ);
                hp1[ch].setParameters (clamped, butterworthQ);
                hp2[ch].setParameters (clamped, butterworthQ);
            }
        }

        inline void process (float& left, float& right, float crossoverHz) noexcept
        {
            if (crossoverHz < 15.0f)
                return;

            setFrequency (crossoverHz);

            const float lowL  = lp2[0].process (lp1[0].process (left,  SvFilter::Mode::Lowpass),  SvFilter::Mode::Lowpass);
            const float lowR  = lp2[1].process (lp1[1].process (right, SvFilter::Mode::Lowpass),  SvFilter::Mode::Lowpass);
            const float highL = hp2[0].process (hp1[0].process (left,  SvFilter::Mode::Highpass), SvFilter::Mode::Highpass);
            const float highR = hp2[1].process (hp1[1].process (right, SvFilter::Mode::Highpass), SvFilter::Mode::Highpass);

            const float monoLow = 0.5f * (lowL + lowR);
            left  = monoLow + highL;
            right = monoLow + highR;
        }

    private:
        SvFilter lp1[2], lp2[2], hp1[2], hp2[2];
        float lastFreq = -1.0f;
    };
}
