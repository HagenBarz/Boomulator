/*
  ==============================================================================

    Boomulator - UI/MeterComponent.h
    Real-time stereo Peak + RMS output meter with Peak Hold and Clip/Lim LED.
    Optimized with change-gated repaints and opaque fill (0% idle CPU).

  ==============================================================================
*/

#pragma once

#include "../PluginProcessor.h"
#include "LookAndFeel.h"
#include <cmath>

namespace BoomulatorUI
{
    class MeterComponent : public juce::Component
    {
    public:
        explicit MeterComponent (BoomulatorAudioProcessor& proc)
            : processor (proc)
        {
            setOpaque (true);
        }

        void refreshFromProcessor()
        {
            const float pL = processor.getPeakL();
            const float pR = processor.getPeakR();
            const float rL = processor.getRmsL();
            const float rR = processor.getRmsR();

            const float prevPeakL = displayPeakL;
            const float prevPeakR = displayPeakR;
            const float prevRmsL  = displayRmsL;
            const float prevRmsR  = displayRmsR;
            const float prevHoldL = holdPeakL;
            const float prevHoldR = holdPeakR;
            const bool  prevClip  = (clipHoldFrames > 0);

            displayPeakL = std::max (pL, displayPeakL * 0.86f);
            displayPeakR = std::max (pR, displayPeakR * 0.86f);
            displayRmsL  = displayRmsL * 0.72f + rL * 0.28f;
            displayRmsR  = displayRmsR * 0.72f + rR * 0.28f;

            // Snap below -100 dB cleanly to 0 so idle meters stop repainting
            if (displayPeakL < 1.0e-5f) displayPeakL = 0.0f;
            if (displayPeakR < 1.0e-5f) displayPeakR = 0.0f;
            if (displayRmsL  < 1.0e-5f) displayRmsL  = 0.0f;
            if (displayRmsR  < 1.0e-5f) displayRmsR  = 0.0f;

            if (pL >= holdPeakL && pL > 1.0e-5f) { holdPeakL = pL; holdTimerL = 36; }
            else if (holdTimerL > 0) { --holdTimerL; }
            else { holdPeakL *= 0.94f; if (holdPeakL < 1.0e-5f) holdPeakL = 0.0f; }

            if (pR >= holdPeakR && pR > 1.0e-5f) { holdPeakR = pR; holdTimerR = 36; }
            else if (holdTimerR > 0) { --holdTimerR; }
            else { holdPeakR *= 0.94f; if (holdPeakR < 1.0e-5f) holdPeakR = 0.0f; }

            if (processor.consumeClipped())
                clipHoldFrames = 24;
            else if (clipHoldFrames > 0)
                --clipHoldFrames;

            const bool curClip = (clipHoldFrames > 0);
            const bool changed = (curClip != prevClip)
                              || std::abs (displayPeakL - prevPeakL) > 5.0e-5f
                              || std::abs (displayPeakR - prevPeakR) > 5.0e-5f
                              || std::abs (displayRmsL  - prevRmsL)  > 5.0e-5f
                              || std::abs (displayRmsR  - prevRmsR)  > 5.0e-5f
                              || std::abs (holdPeakL    - prevHoldL) > 5.0e-5f
                              || std::abs (holdPeakR    - prevHoldR) > 5.0e-5f;

            if (changed)
                repaint();
        }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (Palette::cardBg);

            auto bounds = getLocalBounds();

            // Clip / Limiter LED at top
            auto ledRect = bounds.removeFromTop (15).reduced (2, 1);
            const bool clipped = (clipHoldFrames > 0);
            g.setColour (clipped ? Palette::accentSat : Palette::controlBg);
            g.fillRoundedRectangle (ledRect.toFloat(), 3.0f);
            g.setColour (clipped ? Palette::bgDark : Palette::textDim);
            g.setFont (juce::Font (juce::FontOptions (9.8f, juce::Font::bold)));
            g.drawText ("LIM", ledRect, juce::Justification::centred, false);

            bounds.removeFromTop (4);

            // Bottom peak dB numeric readout
            auto dbArea = bounds.removeFromBottom (15);
            const float maxHold = std::max (holdPeakL, holdPeakR);
            const float maxDb = (maxHold > 1.0e-5f) ? (20.0f * std::log10 (maxHold)) : -60.0f;
            const juce::String dbStr = (maxDb <= -59.5f) ? "-inf" : juce::String (maxDb, 1);
            g.setColour (maxDb > -0.8f ? Palette::accentSat : Palette::textSecondary);
            g.setFont (juce::Font (juce::FontOptions (10.8f, juce::Font::bold)));
            g.drawText (dbStr, dbArea, juce::Justification::centred, false);

            bounds.removeFromBottom (2);

            // Stereo meter bars (Left & Right) + tiny dB scale ticks
            const int barGap = 4;
            const int barW = std::max (8, (bounds.getWidth() - barGap - 18) / 2);
            auto leftBar  = juce::Rectangle<int> (bounds.getX() + 2, bounds.getY(), barW, bounds.getHeight());
            auto rightBar = juce::Rectangle<int> (leftBar.getRight() + barGap, bounds.getY(), barW, bounds.getHeight());

            drawChannelBar (g, leftBar,  displayPeakL, displayRmsL, holdPeakL);
            drawChannelBar (g, rightBar, displayPeakR, displayRmsR, holdPeakR);

            // Subtle scale ticks on right margin
            g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::plain)));
            g.setColour (Palette::textDim);
            const float marks[] = { 0.0f, -6.0f, -12.0f, -24.0f, -48.0f };
            for (float db : marks)
            {
                const float norm = dbToNorm (db);
                const int y = bounds.getBottom() - juce::roundToInt (norm * static_cast<float> (bounds.getHeight()));
                g.drawText (juce::String (juce::roundToInt (std::abs (db))),
                            rightBar.getRight() + 2, y - 5, 18, 11, juce::Justification::centredLeft, false);
            }
        }

    private:
        static float linToNorm (float lin) noexcept
        {
            const float db = (lin > 1.0e-5f) ? (20.0f * std::log10 (lin)) : -60.0f;
            return dbToNorm (db);
        }

        static float dbToNorm (float db) noexcept
        {
            return std::clamp ((db + 60.0f) / 60.0f, 0.0f, 1.0f);
        }

        void drawChannelBar (juce::Graphics& g, juce::Rectangle<int> bar,
                             float peakLin, float rmsLin, float holdLin) const
        {
            const auto fb = bar.toFloat();
            g.setColour (Palette::cardBgDeep);
            g.fillRoundedRectangle (fb, 2.5f);

            const float peakNorm = linToNorm (peakLin);
            const float rmsNorm  = linToNorm (rmsLin);
            const float holdNorm = linToNorm (holdLin);

            // Peak bar with studio green -> gold -> coral gradient
            if (peakNorm > 0.005f)
            {
                const float ph = fb.getHeight() * peakNorm;
                const auto peakRect = juce::Rectangle<float> (fb.getX(), fb.getBottom() - ph, fb.getWidth(), ph);

                juce::ColourGradient grad (Palette::accentSat, fb.getX(), fb.getY(),
                                           Palette::accentFilter, fb.getX(), fb.getBottom(), false);
                grad.addColour (0.22, Palette::accentClick);
                g.setGradientFill (grad);
                g.fillRoundedRectangle (peakRect, 2.0f);
            }

            // RMS inner brighter core overlay
            if (rmsNorm > 0.005f)
            {
                const float rh = fb.getHeight() * rmsNorm;
                const auto rmsRect = juce::Rectangle<float> (fb.getX() + 2.0f, fb.getBottom() - rh,
                                                             std::max (2.0f, fb.getWidth() - 4.0f), rh);
                g.setColour (juce::Colours::white.withAlpha (0.28f));
                g.fillRoundedRectangle (rmsRect, 1.5f);
            }

            // Floating Peak Hold line
            if (holdNorm > 0.01f)
            {
                const float hy = fb.getBottom() - fb.getHeight() * holdNorm;
                g.setColour (holdNorm > 0.94f ? Palette::accentSat : Palette::textPrimary);
                g.fillRect (fb.getX(), hy - 1.0f, fb.getWidth(), 2.0f);
            }

            g.setColour (Palette::cardBorder);
            g.drawRoundedRectangle (fb, 2.5f, 0.8f);
        }

        BoomulatorAudioProcessor& processor;
        float displayPeakL = 0.0f, displayPeakR = 0.0f;
        float displayRmsL  = 0.0f, displayRmsR  = 0.0f;
        float holdPeakL    = 0.0f, holdPeakR    = 0.0f;
        int   holdTimerL   = 0,    holdTimerR   = 0;
        int   clipHoldFrames = 0;
    };
}
