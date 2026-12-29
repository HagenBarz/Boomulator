/*
  ==============================================================================

    Boomulator - UI/VisualizerComponent.h
    Triggered kick waveform oscilloscope with live Pitch, Amp, and Tail
    envelope curves overlay. Click anywhere to audition a kick!
    Optimized with dirty-checking and cached envelope paths (0% idle CPU).

  ==============================================================================
*/

#pragma once

#include "../PluginProcessor.h"
#include "LookAndFeel.h"
#include <array>
#include <cmath>

namespace BoomulatorUI
{
    class VisualizerComponent : public juce::Component,
                                public juce::SettableTooltipClient
    {
    public:
        explicit VisualizerComponent (BoomulatorAudioProcessor& proc)
            : processor (proc)
        {
            scopeData.fill (0.0f);
            setOpaque (true);
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
            setTooltip ("Click anywhere to audition kick (vertical position = velocity)");
        }

        void refreshFromProcessor()
        {
            bool needsRepaint = false;

            const uint32_t ver = processor.getScopeVersion();
            if (ver != lastScopeVersion)
            {
                processor.copyScopeData (scopeData);
                lastScopeVersion = ver;
                needsRepaint = true;
            }

            const auto params = processor.readCurrentParams();
            if (hasVisualParamsChanged (params))
            {
                cachedParams = params;
                paramsDirty = true;
                needsRepaint = true;
            }

            if (needsRepaint)
                repaint();
        }

        void resized() override
        {
            paramsDirty = true;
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
            // Opaque fill prevents parent ScaledContentView from repainting underneath
            g.fillAll (Palette::bgDark);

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

            if (paramsDirty)
                rebuildEnvelopeCache (plot);

            // -----------------------------------------------------------------
            // 1. Live Captured Audio Waveform
            // -----------------------------------------------------------------
            {
                juce::Path wavePath;
                juce::Path waveFill;
                const int N = BoomulatorDSP::KickSynth::kScopeSize;
                const float invNm1 = 1.0f / static_cast<float> (N - 1);
                const float scaleY = h * 0.46f;

                waveFill.startNewSubPath (plot.getX(), midY);
                for (int i = 0; i < N; ++i)
                {
                    const float x = plot.getX() + (static_cast<float> (i) * invNm1) * w;
                    const float v = std::clamp (scopeData[static_cast<size_t> (i)], -1.0f, 1.0f);
                    const float y = midY - v * scaleY;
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
            // 2. Cached Envelope Curves Overlay
            // -----------------------------------------------------------------
            {
                const float dashLengths[2] = { 4.0f, 4.0f };
                g.setColour (Palette::accentBody.withAlpha (0.28f));
                g.drawDashedLine (juce::Line<float> (plot.getX(), cachedBaseLineY, plot.getRight(), cachedBaseLineY),
                                  dashLengths, 2, 1.0f);
            }

            if (cachedParams.subLevel > 0.005f)
            {
                juce::ColourGradient tailGrad (Palette::accentSub.withAlpha (0.24f), plot.getX(), plot.getY(),
                                               Palette::accentSub.withAlpha (0.03f), plot.getX(), plot.getBottom(), false);
                g.setGradientFill (tailGrad);
                g.fillPath (cachedTailFill);

                g.setColour (Palette::accentSub.withAlpha (0.82f));
                g.strokePath (cachedTailPath, juce::PathStrokeType (1.5f));
            }

            if (cachedParams.clickLevel > 0.005f)
            {
                g.setColour (Palette::accentClick.withAlpha (0.18f));
                g.fillPath (cachedClickFill);
                g.setColour (Palette::accentClick.withAlpha (0.90f));
                g.strokePath (cachedClickPath, juce::PathStrokeType (1.5f));
            }

            g.setColour (Palette::accentAmp.withAlpha (0.9f));
            g.strokePath (cachedAmpPath, juce::PathStrokeType (1.8f));

            g.setColour (Palette::accentBody.withAlpha (0.95f));
            g.strokePath (cachedPitchPath, juce::PathStrokeType (1.9f));

            // -----------------------------------------------------------------
            // 3. Header Overlay: Legend & Pitch / Time Readout
            // -----------------------------------------------------------------
            auto headerArea = getLocalBounds().reduced (10, 4).removeFromTop (17);
            g.setFont (juce::Font (juce::FontOptions (11.2f, juce::Font::bold)));

            auto drawLegend = [&] (int x, const juce::String& label, juce::Colour col)
            {
                g.setColour (col);
                g.fillEllipse (static_cast<float> (x), static_cast<float> (headerArea.getY() + 5), 6.0f, 6.0f);
                g.setColour (Palette::textSecondary);
                g.drawText (label, x + 9, headerArea.getY(), 46, 16, juce::Justification::centredLeft, false);
            };

            drawLegend (headerArea.getX(),       "CLICK", Palette::accentClick);
            drawLegend (headerArea.getX() + 52,  "PITCH", Palette::accentBody);
            drawLegend (headerArea.getX() + 104, "AMP",   Palette::accentAmp);
            drawLegend (headerArea.getX() + 148, "TAIL",  Palette::accentSub);
            drawLegend (headerArea.getX() + 190, "WAVE",  Palette::textPrimary);

            g.setColour (Palette::textSecondary);
            g.drawText (cachedInfoText, headerArea.withTrimmedLeft (242), juce::Justification::centredRight, true);
        }

    private:
        bool hasVisualParamsChanged (const BoomulatorDSP::KickParams& p) const noexcept
        {
            if (! hasInitializedParams)
                return true;

            auto diff = [] (float a, float b) noexcept { return std::abs (a - b) > 1.0e-4f; };
            return diff (p.pitchStart,   cachedParams.pitchStart)
                || diff (p.pitchEnd,     cachedParams.pitchEnd)
                || diff (p.pitchDecayMs, cachedParams.pitchDecayMs)
                || diff (p.pitchCurve,   cachedParams.pitchCurve)
                || p.snapToNote != cachedParams.snapToNote
                || p.keytrack   != cachedParams.keytrack
                || diff (p.ampAttackMs,  cachedParams.ampAttackMs)
                || diff (p.ampHoldMs,    cachedParams.ampHoldMs)
                || diff (p.ampDecayMs,   cachedParams.ampDecayMs)
                || diff (p.ampCurve,     cachedParams.ampCurve)
                || diff (p.subLevel,     cachedParams.subLevel)
                || diff (p.subDecayMs,   cachedParams.subDecayMs)
                || diff (p.clickLevel,   cachedParams.clickLevel)
                || diff (p.clickDecayMs, cachedParams.clickDecayMs)
                || diff (p.clickPosMs,   cachedParams.clickPosMs);
        }

        void rebuildEnvelopeCache (juce::Rectangle<float> plot)
        {
            if (! hasInitializedParams)
            {
                cachedParams = processor.readCurrentParams();
                hasInitializedParams = true;
            }
            paramsDirty = false;

            const auto& params = cachedParams;
            const float w = plot.getWidth();
            const float h = plot.getHeight();
            const float windowMs = std::clamp ((std::max (params.ampDecayMs + params.ampHoldMs, params.subDecayMs) + params.clickPosMs) * 1.15f,
                                               120.0f, 1500.0f);

            const float effectiveEnd = params.snapToNote
                ? BoomulatorParams::snapFrequencyToMidiNote (params.pitchEnd)
                : params.pitchEnd;

            const float invLogRange = 1.0f / std::log2 (1200.0f / 25.0f);
            const float basePitchNorm = std::clamp (
                std::log2 (std::max (20.0f, effectiveEnd) / 25.0f) * invLogRange, 0.0f, 1.0f);
            cachedBaseLineY = plot.getBottom() - basePitchNorm * h;

            cachedClickPath.clear();
            cachedClickFill.clear();
            cachedTailPath.clear();
            cachedTailFill.clear();
            cachedAmpPath.clear();
            cachedPitchPath.clear();

            cachedClickFill.startNewSubPath (plot.getX(), plot.getBottom());
            cachedTailFill.startNewSubPath  (plot.getX(), plot.getBottom());

            constexpr int numPts = 160;
            const float startPitchNorm = std::clamp (
                std::log2 (std::max (20.0f, params.pitchStart) / 25.0f) * invLogRange, 0.0f, 1.0f);

            for (int i = 0; i <= numPts; ++i)
            {
                const float normX = static_cast<float> (i) / static_cast<float> (numPts);
                const float x = plot.getX() + normX * w;
                const float tMs = normX * windowMs;
                const float bodyT = tMs - params.clickPosMs;

                float clickVal = 0.0f;
                if (params.clickLevel > 0.001f && tMs < params.clickDecayMs)
                    clickVal = BoomulatorParams::evalDecayCurve (tMs / std::max (0.5f, params.clickDecayMs), -0.78f) * params.clickLevel;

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

                float pitchVal = startPitchNorm;
                if (bodyT >= 0.0f)
                {
                    const float pT = std::clamp (bodyT / std::max (1.0f, params.pitchDecayMs), 0.0f, 1.0f);
                    const float pEnv = BoomulatorParams::evalDecayCurve (pT, params.pitchCurve);
                    const float hz = effectiveEnd + (params.pitchStart - effectiveEnd) * pEnv;
                    pitchVal = std::clamp (std::log2 (std::max (20.0f, hz) / 25.0f) * invLogRange, 0.0f, 1.0f);
                }

                const float yClick = plot.getBottom() - clickVal * h;
                const float yAmp   = plot.getBottom() - ampVal   * h;
                const float yTail  = plot.getBottom() - tailVal  * h;
                const float yPitch = plot.getBottom() - pitchVal * h;

                if (i == 0)
                {
                    cachedClickPath.startNewSubPath (x, yClick);
                    cachedAmpPath.startNewSubPath   (x, yAmp);
                    cachedTailPath.startNewSubPath  (x, yTail);
                    cachedPitchPath.startNewSubPath (x, yPitch);
                }
                else
                {
                    cachedClickPath.lineTo (x, yClick);
                    cachedAmpPath.lineTo   (x, yAmp);
                    cachedTailPath.lineTo  (x, yTail);
                    cachedPitchPath.lineTo (x, yPitch);
                }
                cachedClickFill.lineTo (x, yClick);
                cachedTailFill.lineTo  (x, yTail);
            }

            cachedClickFill.lineTo (plot.getRight(), plot.getBottom());
            cachedClickFill.closeSubPath();
            cachedTailFill.lineTo  (plot.getRight(), plot.getBottom());
            cachedTailFill.closeSubPath();

            const juce::String noteStr = BoomulatorParams::frequencyToNoteName (effectiveEnd);
            cachedInfoText = noteStr + " (" + juce::String (effectiveEnd, 1) + " Hz)";
            if (params.keytrack)
                cachedInfoText += " [KT]";
            cachedInfoText += "  |  " + juce::String (juce::roundToInt (windowMs)) + " ms";
        }

        BoomulatorAudioProcessor& processor;
        std::array<float, BoomulatorDSP::KickSynth::kScopeSize> scopeData {};
        uint32_t lastScopeVersion = 0;

        BoomulatorDSP::KickParams cachedParams {};
        bool hasInitializedParams = false;
        bool paramsDirty = true;

        juce::Path cachedClickPath, cachedClickFill;
        juce::Path cachedTailPath,  cachedTailFill;
        juce::Path cachedAmpPath,   cachedPitchPath;
        float cachedBaseLineY = 0.0f;
        juce::String cachedInfoText;
    };
}
