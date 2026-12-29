/*
  ==============================================================================

    Boomulator - UI/DriveCurveComponent.h
    Live saturation transfer-curve display for the dedicated DRIVE tab.
    Reflects Soft Clip, Tube, Tape, and Hard Clip modes with Drive & Mix.
    Change-gated opaque repaints (0% idle CPU).

  ==============================================================================
*/

#pragma once

#include "../PluginProcessor.h"
#include "../DSP/Filters.h"
#include "LookAndFeel.h"
#include <cmath>

namespace BoomulatorUI
{
    class DriveCurveComponent : public juce::Component
    {
    public:
        explicit DriveCurveComponent (BoomulatorAudioProcessor& proc)
            : processor (proc)
        {
            setOpaque (true);
        }

        void refreshIfNeeded()
        {
            const auto p = processor.readCurrentParams();
            const bool changed = ! hasInit
                              || p.driveType != lastType
                              || std::abs (p.drive    - lastDrive) > 1.0e-4f
                              || std::abs (p.driveMix - lastMix)   > 1.0e-4f;

            if (changed)
            {
                hasInit   = true;
                lastType  = p.driveType;
                lastDrive = p.drive;
                lastMix   = p.driveMix;
                repaint();
            }
        }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (Palette::cardBg);

            const auto bounds = getLocalBounds().toFloat();
            g.setColour (Palette::cardBgDeep);
            g.fillRoundedRectangle (bounds, 6.0f);
            g.setColour (Palette::cardBorder);
            g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.0f);

            const auto plot = bounds.reduced (10.0f, 9.0f);
            const float cx = plot.getCentreX();
            const float cy = plot.getCentreY();
            const float halfW = plot.getWidth() * 0.5f;
            const float halfH = plot.getHeight() * 0.48f;

            // Subtle axes
            g.setColour (Palette::cardBorder.withAlpha (0.45f));
            g.drawHorizontalLine (juce::roundToInt (cy), plot.getX(), plot.getRight());
            g.drawVerticalLine   (juce::roundToInt (cx), plot.getY(), plot.getBottom());

            // Dashed unity diagonal (linear bypass reference y = x)
            {
                const float dash[2] = { 3.0f, 3.0f };
                g.setColour (Palette::textDim.withAlpha (0.55f));
                g.drawDashedLine (juce::Line<float> (cx - halfW, cy + halfH, cx + halfW, cy - halfH),
                                  dash, 2, 1.0f);
            }

            const auto p = processor.readCurrentParams();
            const int   mode = std::clamp (p.driveType, 0, 3);
            const float d    = std::clamp (p.drive, 0.0f, 1.0f);
            const float m    = std::clamp (p.driveMix, 0.0f, 1.0f);
            const bool  bypassed = (d <= 0.0005f || m <= 0.0005f);

            const float gain = 1.0f + d * d * 14.0f + d * 1.5f;
            const float comp = 1.0f / (1.0f + d * 0.45f);

            auto evalWet = [mode, gain, comp] (float x) noexcept -> float
            {
                const float in = x * gain;
                float y = 0.0f;
                switch (mode)
                {
                    case 0: // Soft Clip
                        y = BoomulatorDSP::fastTanh (in);
                        break;
                    case 1: // Tube (asymmetric triode)
                    {
                        const float biased = in + 0.18f * in * in;
                        y = (biased >= 0.0f)
                            ? BoomulatorDSP::fastTanh (biased * 1.15f)
                            : BoomulatorDSP::fastTanh (biased * 0.85f) * 1.12f;
                        break;
                    }
                    case 2: // Tape
                    {
                        const float u = in * 0.9f;
                        y = (in / std::sqrt (1.0f + u * u)) * 1.08f;
                        break;
                    }
                    case 3: // Hard Clip
                    {
                        constexpr float thr = 0.85f;
                        constexpr float invKnee = 1.0f / 0.15f;
                        if (in > thr)       y = thr + 0.15f * BoomulatorDSP::fastTanh ((in - thr) * invKnee);
                        else if (in < -thr) y = -thr + 0.15f * BoomulatorDSP::fastTanh ((in + thr) * invKnee);
                        else                y = in;
                        break;
                    }
                }
                return y * comp;
            };

            constexpr int numPts = 96;
            juce::Path wetPath;
            juce::Path mixPath;

            for (int i = 0; i <= numPts; ++i)
            {
                const float norm = static_cast<float> (i) / static_cast<float> (numPts);
                const float x    = -1.0f + 2.0f * norm;
                const float yWet = bypassed ? x : std::clamp (evalWet (x), -1.15f, 1.15f);
                const float yMix = bypassed ? x : std::clamp (x + (yWet - x) * m, -1.15f, 1.15f);

                const float px    = cx + x * halfW;
                const float pyWet = cy - yWet * (halfH / 1.12f);
                const float pyMix = cy - yMix * (halfH / 1.12f);

                if (i == 0)
                {
                    wetPath.startNewSubPath (px, pyWet);
                    mixPath.startNewSubPath (px, pyMix);
                }
                else
                {
                    wetPath.lineTo (px, pyWet);
                    mixPath.lineTo (px, pyMix);
                }
            }

            if (! bypassed && m < 0.98f)
            {
                g.setColour (Palette::accentSat.withAlpha (0.28f));
                g.strokePath (wetPath, juce::PathStrokeType (1.2f));
            }

            g.setColour (bypassed ? Palette::textDim : Palette::accentSat);
            g.strokePath (mixPath, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved,
                                                         juce::PathStrokeType::rounded));

            // Compact top-left gain badge
            g.setFont (juce::Font (juce::FontOptions (10.6f, juce::Font::bold)));
            g.setColour (bypassed ? Palette::textDim : Palette::accentSat.withAlpha (0.92f));
            const juce::String badge = bypassed
                ? "BYPASS"
                : ("+" + juce::String (20.0f * std::log10 (gain), 1) + " dB");
            g.drawText (badge, getLocalBounds().reduced (8, 5), juce::Justification::topLeft, false);
        }

    private:
        BoomulatorAudioProcessor& processor;
        bool  hasInit   = false;
        int   lastType  = -1;
        float lastDrive = -1.0f;
        float lastMix   = -1.0f;
    };
}
