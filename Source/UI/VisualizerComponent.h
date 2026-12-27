/*
  ==============================================================================

    Boomulator - UI/VisualizerComponent.h
    Triggered kick waveform oscilloscope with live Pitch, Amp, and Sub
    envelope curves overlay. Click anywhere to audition a kick!

  ==============================================================================
*/

#pragma once

#include "../PluginProcessor.h"
#include "LookAndFeel.h"
#include <array>
#include <cmath>

namespace BoomulatorUI
{
    class VisualizerComponent : public juce::Component
    {
    public:
        explicit VisualizerComponent (BoomulatorAudioProcessor& proc)
            : processor (proc)
        {
            scopeData.fill (0.0f);
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
        }

        void refreshFromProcessor()
        {
            const uint32_t ver = processor.getScopeVersion();
            if (ver != lastScopeVersion)
            {
                processor.copyScopeData (scopeData);
                lastScopeVersion = ver;
                repaint();
                return;
            }
            // Repaint smoothly whenever parameters are tweaked
            repaint();
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            // Vertical position maps to velocity (top = loud, bottom = softer)
            const float normY = 1.0f - juce::jlimit (0.0f, 1.0f,
                static_cast<float> (e.y) / std::max (1.0f, static_cast<float> (getHeight())));
            const float velocity = 0.25f + normY * 0.75f;
            processor.triggerManualNote (36, velocity);
        }

        void paint (juce::Graphics& g) override
        {
            const auto bounds = getLocalBounds().toFloat();

            // Deep oscilloscope screen background
            g.setColour (Palette::cardBgDeep);
            g.fillRoundedRectangle (bounds, 7.0f);
            g.setColour (Palette::cardBorder);
            g.drawRoundedRectangle (bounds.reduced (0.5f), 7.0f, 1.0f);

            const auto plot = bounds.reduced (10.0f, 22.0f).withTrimmedTop (4.0f);
            const float w = plot.getWidth();
            const float h = plot.getHeight();
            const float midY = plot.getCentreY();

            // Subtle grid lines
            g.setColour (Palette::cardBorder.withAlpha (0.45f));
            for (int i = 1; i < 8; ++i)
            {
                const float gx = plot.getX() + w * (static_cast<float> (i) / 8.0f);
                g.drawVerticalLine (juce::roundToInt (gx), plot.getY(), plot.getBottom());
            }
            g.drawHorizontalLine (juce::roundToInt (midY), plot.getX(), plot.getRight());
            g.setColour (Palette::cardBorder.withAlpha (0.25f));
            g.drawHorizontalLine (juce::roundToInt (plot.getY() + h * 0.25f), plot.getX(), plot.getRight());
            g.drawHorizontalLine (juce::roundToInt (plot.getY() + h * 0.75f), plot.getX(), plot.getRight());

            const auto params = processor.readCurrentParams();
            const float windowMs = std::clamp ((std::max (params.ampDecayMs + params.ampHoldMs, params.subDecayMs) + params.clickPosMs) * 1.15f,
                                               120.0f, 1500.0f);

            // -----------------------------------------------------------------
            // 1. Live Captured Audio Waveform
            // -----------------------------------------------------------------
            {
                juce::Path wavePath;
                juce::Path waveFill;
                const int N = BoomulatorDSP::KickSynth::kScopeSize;

                waveFill.startNewSubPath (plot.getX(), midY);
                for (int i = 0; i < N; ++i)
                {
                    const float x = plot.getX() + (static_cast<float> (i) / static_cast<float> (N - 1)) * w;
                    const float v = std::clamp (scopeData[static_cast<size_t> (i)], -1.0f, 1.0f);
                    const float y = midY - v * (h * 0.46f);
                    if (i == 0)
                        wavePath.startNewSubPath (x, y);
                    else
                        wavePath.lineTo (x, y);
                    waveFill.lineTo (x, y);
                }
                waveFill.lineTo (plot.getRight(), midY);
                waveFill.closeSubPath();

                g.setColour (Palette::textPrimary.withAlpha (0.09f));
                g.fillPath (waveFill);

                g.setColour (Palette::textPrimary.withAlpha (0.72f));
                g.strokePath (wavePath, juce::PathStrokeType (1.35f));
            }

            // -----------------------------------------------------------------
            // 2. Envelope Curves Overlay (1 Click, 2 Punch Pitch+Amp, 3 Tail) + Base Line
            // -----------------------------------------------------------------
            constexpr int numPts = 160;
            juce::Path clickPath, clickFill, tailPath, tailFill, ampPath, pitchPath;

            const float effectiveEnd = params.snapToNote
                ? BoomulatorParams::snapFrequencyToMidiNote (params.pitchEnd)
                : params.pitchEnd;

            // Subtle horizontal BASE pitch reference line
            const float basePitchNorm = std::clamp (
                std::log2 (std::max (20.0f, effectiveEnd) / 25.0f) / std::log2 (1200.0f / 25.0f), 0.0f, 1.0f);
            const float baseLineY = plot.getBottom() - basePitchNorm * h;
            {
                const float dashLengths[2] = { 4.0f, 4.0f };
                g.setColour (Palette::accentBody.withAlpha (0.28f));
                g.drawDashedLine (juce::Line<float> (plot.getX(), baseLineY, plot.getRight(), baseLineY),
                                  dashLengths, 2, 1.0f);
            }

            clickFill.startNewSubPath (plot.getX(), plot.getBottom());
            tailFill.startNewSubPath  (plot.getX(), plot.getBottom());

            for (int i = 0; i <= numPts; ++i)
            {
                const float normX = static_cast<float> (i) / static_cast<float> (numPts);
                const float x = plot.getX() + normX * w;
                const float tMs = normX * windowMs;
                const float bodyT = tMs - params.clickPosMs;

                // 1. Click Transient Envelope
                float clickVal = 0.0f;
                if (params.clickLevel > 0.001f && tMs < params.clickDecayMs)
                    clickVal = BoomulatorParams::evalDecayCurve (tMs / std::max (0.5f, params.clickDecayMs), -0.78f) * params.clickLevel;

                // 2. Punch Amp Envelope
                float ampVal = 0.0f;
                if (bodyT >= 0.0f)
                {
                    if (bodyT < params.ampAttackMs && params.ampAttackMs > 0.01f)
                        ampVal = bodyT / params.ampAttackMs;
                    else if (bodyT < params.ampAttackMs + params.ampHoldMs)
                        ampVal = 1.0f;
                    else
                    {
                        const float dT = bodyT - (params.ampAttackMs + params.ampHoldMs);
                        if (dT < params.ampDecayMs)
                            ampVal = BoomulatorParams::evalDecayCurve (dT / std::max (1.0f, params.ampDecayMs), params.ampCurve);
                    }
                }

                // 3. Clean Tail Envelope
                float tailVal = 0.0f;
                if (bodyT >= 0.0f && params.subLevel > 0.001f)
                {
                    const float sAtt = std::max (1.5f, params.ampAttackMs);
                    if (bodyT < sAtt)
                        tailVal = (bodyT / sAtt) * params.subLevel;
                    else
                    {
                        const float sT = bodyT - sAtt;
                        if (sT < params.subDecayMs)
                            tailVal = BoomulatorParams::evalDecayCurve (sT / std::max (1.0f, params.subDecayMs), -0.55f) * params.subLevel;
                    }
                }

                // 2. Punch Pitch Envelope (mapped logarithmically across 25 Hz .. 1200 Hz)
                float pitchVal = 0.0f;
                if (bodyT >= 0.0f)
                {
                    const float pT = std::clamp (bodyT / std::max (1.0f, params.pitchDecayMs), 0.0f, 1.0f);
                    const float pEnv = BoomulatorParams::evalDecayCurve (pT, params.pitchCurve);
                    const float hz = effectiveEnd + (params.pitchStart - effectiveEnd) * pEnv;
                    pitchVal = std::clamp (std::log2 (std::max (20.0f, hz) / 25.0f) / std::log2 (1200.0f / 25.0f), 0.0f, 1.0f);
                }
                else
                {
                    pitchVal = std::clamp (std::log2 (std::max (20.0f, params.pitchStart) / 25.0f) / std::log2 (1200.0f / 25.0f), 0.0f, 1.0f);
                }

                const float yClick = plot.getBottom() - clickVal * h;
                const float yAmp   = plot.getBottom() - ampVal   * h;
                const float yTail  = plot.getBottom() - tailVal  * h;
                const float yPitch = plot.getBottom() - pitchVal * h;

                if (i == 0)
                {
                    clickPath.startNewSubPath (x, yClick);
                    ampPath.startNewSubPath   (x, yAmp);
                    tailPath.startNewSubPath  (x, yTail);
                    pitchPath.startNewSubPath (x, yPitch);
                }
                else
                {
                    clickPath.lineTo (x, yClick);
                    ampPath.lineTo   (x, yAmp);
                    tailPath.lineTo  (x, yTail);
                    pitchPath.lineTo (x, yPitch);
                }
                clickFill.lineTo (x, yClick);
                tailFill.lineTo  (x, yTail);
            }

            clickFill.lineTo (plot.getRight(), plot.getBottom());
            clickFill.closeSubPath();
            tailFill.lineTo  (plot.getRight(), plot.getBottom());
            tailFill.closeSubPath();

            if (params.subLevel > 0.005f)
            {
                juce::ColourGradient tailGrad (Palette::accentSub.withAlpha (0.24f), plot.getX(), plot.getY(),
                                               Palette::accentSub.withAlpha (0.03f), plot.getX(), plot.getBottom(), false);
                g.setGradientFill (tailGrad);
                g.fillPath (tailFill);

                g.setColour (Palette::accentSub.withAlpha (0.82f));
                g.strokePath (tailPath, juce::PathStrokeType (1.5f));
            }

            if (params.clickLevel > 0.005f)
            {
                g.setColour (Palette::accentClick.withAlpha (0.18f));
                g.fillPath (clickFill);
                g.setColour (Palette::accentClick.withAlpha (0.90f));
                g.strokePath (clickPath, juce::PathStrokeType (1.5f));
            }

            g.setColour (Palette::accentAmp.withAlpha (0.9f));
            g.strokePath (ampPath, juce::PathStrokeType (1.8f));

            g.setColour (Palette::accentBody.withAlpha (0.95f));
            g.strokePath (pitchPath, juce::PathStrokeType (1.9f));

            // -----------------------------------------------------------------
            // 3. Header Overlay: Legend & Pitch / Time Readout
            // -----------------------------------------------------------------
            auto headerArea = getLocalBounds().reduced (10, 4).removeFromTop (16);
            g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));

            auto drawLegend = [&] (int x, const juce::String& label, juce::Colour col)
            {
                g.setColour (col);
                g.fillEllipse (static_cast<float> (x), static_cast<float> (headerArea.getY() + 4), 6.0f, 6.0f);
                g.setColour (Palette::textSecondary);
                g.drawText (label, x + 9, headerArea.getY(), 50, 15, juce::Justification::centredLeft, false);
            };

            drawLegend (headerArea.getX(),       "CLICK", Palette::accentClick);
            drawLegend (headerArea.getX() + 56,  "PITCH", Palette::accentBody);
            drawLegend (headerArea.getX() + 112, "AMP",   Palette::accentAmp);
            drawLegend (headerArea.getX() + 158, "TAIL",  Palette::accentSub);
            drawLegend (headerArea.getX() + 206, "WAVE",  Palette::textPrimary);

            const juce::String noteStr = BoomulatorParams::frequencyToNoteName (effectiveEnd);
            juce::String infoText = "BASE " + noteStr + " (" + juce::String (effectiveEnd, 1) + " Hz)";
            if (params.keytrack)
                infoText += "  [KEYTRACK]";
            infoText += "   |   " + juce::String (juce::roundToInt (windowMs)) + " ms   |   CLICK TO TRIGGER";
            g.setColour (Palette::textSecondary);
            g.drawText (infoText, headerArea, juce::Justification::centredRight, false);
        }

    private:
        BoomulatorAudioProcessor& processor;
        std::array<float, BoomulatorDSP::KickSynth::kScopeSize> scopeData {};
        uint32_t lastScopeVersion = 0;
    };
}
