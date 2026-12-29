/*
  ==============================================================================

    Boomulator - UI/SampleSlotComponent.h
    Drag & Drop + Browse audio sample slot with cached waveform preview
    and visual Start / Length playback window overlay (0% idle CPU).

  ==============================================================================
*/

#pragma once

#include "../PluginProcessor.h"
#include "LookAndFeel.h"
#include <cmath>

namespace BoomulatorUI
{
    class SampleSlotComponent : public juce::Component,
                                public juce::FileDragAndDropTarget
    {
    public:
        explicit SampleSlotComponent (BoomulatorAudioProcessor& proc)
            : processor (proc)
        {
            setOpaque (true);

            loadBtn.setButtonText ("LOAD");
            loadBtn.onClick = [this] { openFileBrowser(); };
            addAndMakeVisible (loadBtn);

            clearBtn.setButtonText ("X");
            clearBtn.onClick = [this]
            {
                processor.clearSample();
                cachedSampleGen = 0;
                cachedWavePath.clear();
                repaint();
            };
            addAndMakeVisible (clearBtn);
        }

        /** Repaints only when the loaded sample or Start/Length/Pitch overlay actually changed. */
        void refreshIfNeeded()
        {
            const uint32_t gen = processor.getSampleGeneration();
            const auto params = processor.readCurrentParams();
            const bool changed = (gen != lastPolledGen)
                              || std::abs (params.sampleStart    - lastStart) > 1.0e-4f
                              || std::abs (params.sampleLengthMs - lastLenMs) > 0.05f
                              || std::abs (params.samplePitchSt  - lastPitch) > 0.01f;

            if (changed)
            {
                lastPolledGen = gen;
                lastStart     = params.sampleStart;
                lastLenMs     = params.sampleLengthMs;
                lastPitch     = params.samplePitchSt;
                repaint();
            }
        }

        bool isInterestedInFileDrag (const juce::StringArray& files) override
        {
            for (const auto& f : files)
            {
                const auto ext = juce::File (f).getFileExtension().toLowerCase();
                if (ext == ".wav" || ext == ".aif" || ext == ".aiff" || ext == ".flac" || ext == ".ogg")
                    return true;
            }
            return false;
        }

        void fileDragEnter (const juce::StringArray&, int, int) override
        {
            dragHover = true;
            repaint();
        }

        void fileDragExit (const juce::StringArray&) override
        {
            dragHover = false;
            repaint();
        }

        void filesDropped (const juce::StringArray& files, int, int) override
        {
            dragHover = false;
            if (! files.isEmpty())
                processor.loadSampleFromFile (juce::File (files[0]));
            repaint();
        }

        void resized() override
        {
            auto r = getLocalBounds().reduced (5);
            auto topRight = r.removeFromTop (22);
            clearBtn.setBounds (topRight.removeFromRight (24));
            topRight.removeFromRight (4);
            loadBtn.setBounds (topRight.removeFromRight (48));
            cachedWaveBounds = {};
        }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (Palette::cardBg);

            const auto bounds = getLocalBounds().toFloat();
            g.setColour (dragHover ? Palette::accentSample.withAlpha (0.20f) : Palette::cardBgDeep);
            g.fillRoundedRectangle (bounds, 6.0f);

            g.setColour (dragHover ? Palette::accentSample : Palette::cardBorder);
            g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.0f);

            const auto waveArea = getLocalBounds().reduced (6, 5).withTrimmedTop (22);
            const auto titleArea = getLocalBounds().reduced (8, 5).removeFromTop (20).withTrimmedRight (80);
            const auto sample = processor.getLoadedSampleSnapshot();

            if (sample != nullptr && sample->buffer.getNumSamples() > 0)
            {
                const auto params = processor.readCurrentParams();
                const int numSamples = sample->buffer.getNumSamples();
                const double totalMs = (static_cast<double> (numSamples) / std::max (8000.0, sample->sampleRate)) * 1000.0;

                // Filename + total duration
                g.setColour (Palette::textPrimary);
                g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
                g.drawText (sample->name + "  (" + juce::String (juce::roundToInt (totalMs)) + " ms)",
                            titleArea, juce::Justification::centredLeft, true);

                // Rebuild cached waveform path only when sample or geometry changes
                if (cachedSampleGen != sample->generation || cachedWaveBounds != waveArea)
                    rebuildWaveCache (*sample, waveArea);

                const int w = std::max (1, waveArea.getWidth());
                const float midY = static_cast<float> (waveArea.getCentreY());

                g.setColour (Palette::cardBorder.withAlpha (0.35f));
                g.drawHorizontalLine (juce::roundToInt (midY),
                                      static_cast<float> (waveArea.getX()),
                                      static_cast<float> (waveArea.getRight()));

                g.setColour (Palette::accentSample.withAlpha (0.78f));
                g.strokePath (cachedWavePath, juce::PathStrokeType (1.0f));

                // Visual Start / Length active region overlay
                const float startNorm = std::clamp (params.sampleStart, 0.0f, 0.95f);
                const double pitchRatio = std::pow (2.0, static_cast<double> (params.samplePitchSt) / 12.0);
                const float lenNorm = (totalMs > 0.1)
                    ? static_cast<float> ((static_cast<double> (params.sampleLengthMs) * pitchRatio) / totalMs)
                    : 1.0f;
                const float endNorm = std::clamp (startNorm + lenNorm, startNorm, 1.0f);

                const float xStart = static_cast<float> (waveArea.getX()) + startNorm * static_cast<float> (w);
                const float xEnd   = static_cast<float> (waveArea.getX()) + endNorm   * static_cast<float> (w);
                const float wy     = static_cast<float> (waveArea.getY());
                const float wh     = static_cast<float> (waveArea.getHeight());

                // Dim trimmed-off regions
                g.setColour (Palette::bgDark.withAlpha (0.62f));
                if (xStart > static_cast<float> (waveArea.getX()) + 0.5f)
                    g.fillRect (static_cast<float> (waveArea.getX()), wy, xStart - static_cast<float> (waveArea.getX()), wh);
                if (xEnd < static_cast<float> (waveArea.getRight()) - 0.5f)
                    g.fillRect (xEnd, wy, static_cast<float> (waveArea.getRight()) - xEnd, wh);

                // Crisp Start & End markers
                g.setColour (Palette::accentSample.brighter (0.35f));
                g.drawLine (xStart, wy, xStart, wy + wh, 1.6f);
                g.setColour (Palette::accentClick.withAlpha (0.85f));
                g.drawLine (xEnd, wy, xEnd, wy + wh, 1.4f);
            }
            else
            {
                g.setColour (Palette::textSecondary);
                g.setFont (juce::Font (juce::FontOptions (11.6f, juce::Font::bold)));
                g.drawText ("SAMPLE SLOT", titleArea, juce::Justification::centredLeft, true);

                g.setColour (Palette::textDim);
                g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::plain)));
                g.drawFittedText ("Drop WAV / AIFF / FLAC / OGG here or click LOAD",
                                  waveArea.reduced (4, 0), juce::Justification::centred, 2);
            }
        }

    private:
        void rebuildWaveCache (const BoomulatorDSP::SampleData& sample, juce::Rectangle<int> waveArea)
        {
            cachedWavePath.clear();
            cachedSampleGen = sample.generation;
            cachedWaveBounds = waveArea;

            const auto* data = sample.buffer.getReadPointer (0);
            const int numSamples = sample.buffer.getNumSamples();
            const int w = std::max (1, waveArea.getWidth());
            const float midY = static_cast<float> (waveArea.getCentreY());
            const float halfH = static_cast<float> (waveArea.getHeight()) * 0.46f;

            for (int x = 0; x < w; ++x)
            {
                const int s0 = (x * numSamples) / w;
                const int s1 = std::min (numSamples, ((x + 1) * numSamples) / w + 1);
                float peak = 0.0f;
                for (int s = s0; s < s1; ++s)
                    peak = std::max (peak, std::abs (data[s]));

                const float fx = static_cast<float> (waveArea.getX() + x);
                cachedWavePath.startNewSubPath (fx, midY - peak * halfH);
                cachedWavePath.lineTo (fx, midY + peak * halfH);
            }
        }

        void openFileBrowser()
        {
            fileChooser = std::make_unique<juce::FileChooser> (
                "Load Kick / Click Sample",
                juce::File(),
                "*.wav;*.aif;*.aiff;*.flac;*.ogg");

            constexpr auto chooserFlags = juce::FileBrowserComponent::openMode
                                        | juce::FileBrowserComponent::canSelectFiles;

            fileChooser->launchAsync (chooserFlags, [this] (const juce::FileChooser& fc)
            {
                const auto file = fc.getResult();
                if (file.existsAsFile())
                {
                    processor.loadSampleFromFile (file);
                    repaint();
                }
            });
        }

        BoomulatorAudioProcessor& processor;
        juce::TextButton loadBtn;
        juce::TextButton clearBtn;
        bool dragHover = false;
        std::unique_ptr<juce::FileChooser> fileChooser;

        juce::Path cachedWavePath;
        juce::Rectangle<int> cachedWaveBounds;
        uint32_t cachedSampleGen = 0;

        uint32_t lastPolledGen = 0;
        float    lastStart = -1.0f;
        float    lastLenMs = -1.0f;
        float    lastPitch = -999.0f;
    };
}
