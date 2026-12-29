/*
  ==============================================================================

    Boomulator - PluginEditor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace BoomulatorParams;
using namespace BoomulatorUI;

//==============================================================================
BoomulatorAudioProcessorEditor::ScaledContentView::ScaledContentView (BoomulatorAudioProcessorEditor& ownerRef)
    : owner (ownerRef)
{
}

void BoomulatorAudioProcessorEditor::ScaledContentView::paint (juce::Graphics& g)
{
    juce::ColourGradient bgGrad (Palette::bgDark.brighter (0.04f), 0.0f, 0.0f,
                                 Palette::bgDark.darker (0.22f),   0.0f, static_cast<float> (getHeight()),
                                 false);
    g.setGradientFill (bgGrad);
    g.fillAll();

    // --- Header Branding (Title + Description beside it, HABA THE JUT underneath) ---
    {
        g.setColour (Palette::accentBody);
        g.fillRoundedRectangle (14.0f, 11.0f, 3.5f, 29.0f, 1.75f);

        const auto titleFont = juce::Font (juce::FontOptions (20.5f, juce::Font::bold));
        g.setFont (titleFont);
        const juce::String titleStr ("BOOMULATOR");
        const int titleW = juce::roundToInt (juce::GlyphArrangement::getStringWidth (titleFont, titleStr)) + 4;

        g.setColour (Palette::textPrimary);
        g.drawText (titleStr, 25, 7, titleW, 23, juce::Justification::centredLeft, false);

        g.setColour (Palette::accentBody.withAlpha (0.90f));
        g.setFont (juce::Font (juce::FontOptions (11.2f, juce::Font::bold)));
        g.drawText ("KICK DRUM SYNTHESIZER", 25 + titleW + 6, 11, 180, 18, juce::Justification::centredLeft, false);

        g.setColour (Palette::textSecondary.withAlpha (0.85f));
        g.setFont (juce::Font (juce::FontOptions (9.8f, juce::Font::bold)));
        g.drawText ("HABA THE JUT", 26, 30, 140, 13, juce::Justification::centredLeft, false);
    }

    // --- Top Band: Unified MASTER & Stereo Meter Card (beside Visualizer) ---
    {
        const auto mf = owner.masterCardRect.toFloat();
        g.setColour (Palette::cardBg);
        g.fillRoundedRectangle (mf, 8.0f);

        g.setColour (Palette::accentMaster.withAlpha (0.88f));
        g.fillRoundedRectangle (mf.getX() + 12.0f, mf.getY() + 1.0f, 34.0f, 2.5f, 1.25f);

        g.setColour (Palette::cardBorder);
        g.drawRoundedRectangle (mf.reduced (0.5f), 8.0f, 1.0f);

        g.setColour (Palette::accentMaster.withAlpha (0.95f));
        g.setFont (juce::Font (juce::FontOptions (12.4f, juce::Font::bold)));
        g.drawText ("MASTER", owner.masterCardRect.getX() + 10, owner.masterCardRect.getY() + 6,
                    64, 18, juce::Justification::centredLeft, false);

        g.setColour (Palette::cardBorder.withAlpha (0.55f));
        g.drawHorizontalLine (owner.masterCardRect.getY() + 29, mf.getX() + 10.0f, mf.getRight() - 10.0f);

        // Subtle vertical divider between OUTPUT knob and integrated Stereo Meter
        const int divX = owner.masterCardRect.getRight() - 80;
        g.setColour (Palette::cardBorder.withAlpha (0.45f));
        g.drawVerticalLine (divX, mf.getY() + 34.0f, mf.getBottom() - 8.0f);
    }

    // --- Core Sound Stage Card (Full-Width 7-Col 1 CLICK | 2 PUNCH | 3 TAIL) ---
    const int stageHeaderLineY = owner.generatorCardRect.getY() + 53;
    drawGeneratorStageCard (g, owner.generatorCardRect, stageHeaderLineY);

    // Subtle horizontal separator between Hero row and Compact row inside Core card
    const int sepY = stageHeaderLineY + 115;
    g.setColour (Palette::cardBorder.withAlpha (0.35f));
    g.drawHorizontalLine (sepY,
                          static_cast<float> (owner.generatorCardRect.getX() + 12),
                          static_cast<float> (owner.generatorCardRect.getRight() - 12));

    // --- 7-Tab Detail Bay Card ---
    {
        const auto df = owner.detailCardRect.toFloat();
        g.setColour (Palette::cardBg);
        g.fillRoundedRectangle (df, 8.0f);
        g.setColour (Palette::cardBorder);
        g.drawRoundedRectangle (df.reduced (0.5f), 8.0f, 1.0f);

        const int tabBarBottom = owner.detailCardRect.getY() + 35;
        g.setColour (Palette::cardBorder.withAlpha (0.65f));
        g.drawHorizontalLine (tabBarBottom, df.getX() + 10.0f, df.getRight() - 10.0f);

        // Right-side indicator: active Single-Note MIDI filter and/or loaded Sample name
        const auto params = owner.audioProcessor.readCurrentParams();
        const juce::String sampleName = owner.audioProcessor.getLoadedSampleName();
        const bool singleNote = owner.midiNoteModeBox.getSelectedItemIndex() == 1;
        const int  trigNote   = std::max (0, owner.midiTriggerNoteBox.getSelectedItemIndex());

        juce::String rightBadge;
        if (singleNote)
            rightBadge = "MIDI: " + midiNoteToDisplayString (trigNote);
        if (sampleName.isNotEmpty())
        {
            if (rightBadge.isNotEmpty())
                rightBadge += "  |  ";
            rightBadge += "SAMPLE: " + sampleName;
        }

        if (rightBadge.isNotEmpty())
        {
            g.setColour (sampleName.isNotEmpty() ? Palette::accentSample.withAlpha (0.90f)
                                                 : Palette::accentBody.withAlpha (0.90f));
            g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
            g.drawText (rightBadge,
                        owner.detailCardRect.getX() + 592, owner.detailCardRect.getY() + 6,
                        owner.detailCardRect.getWidth() - 604, 23,
                        juce::Justification::centredRight, true);
        }

        const int contentTop    = tabBarBottom + 7;
        const int contentBottom = owner.detailCardRect.getBottom() - 8;

        auto drawSubHeader = [&] (int x, int w, const juce::String& label, juce::Colour accent)
        {
            g.setColour (accent.withAlpha (0.92f));
            g.setFont (juce::Font (juce::FontOptions (11.4f, juce::Font::bold)));
            g.drawText (label, x, contentTop, w, 16, juce::Justification::centredLeft, false);
        };

        auto drawVertSep = [&] (int x)
        {
            g.setColour (Palette::cardBorder.withAlpha (0.55f));
            g.drawVerticalLine (x, static_cast<float> (contentTop), static_cast<float> (contentBottom));
        };

        if (owner.activeTab == 0) // CLICK
        {
            const int clickLeft = owner.detailCardRect.getCentreX() - 310;
            drawSubHeader (clickLeft, 200, "CLICK TRANSIENT SHAPER", Palette::accentClick);
        }
        else if (owner.activeTab == 1) // FILTER
        {
            const int fltLeft = owner.detailCardRect.getCentreX() - 390;
            drawSubHeader (fltLeft, 114, "PUNCH FILTER", Palette::accentFilter);
            g.setColour (Palette::textDim.brighter (0.22f));
            g.setFont (juce::Font (juce::FontOptions (10.2f, juce::Font::bold)));
            g.drawText ("PRE-DRIVE", fltLeft + 106, contentTop + 1, 100, 15, juce::Justification::centredLeft, false);
        }
        else if (owner.activeTab == 2) // DRIVE
        {
            const int dx = owner.detailCardRect.getX() + 16;
            drawSubHeader (dx, 188, "TRANSFER CURVE", Palette::accentSat);
            drawVertSep (dx + 204);
            drawSubHeader (dx + 218, 168, "SATURATION MODE", Palette::accentSat);
            drawVertSep (dx + 392);
            drawSubHeader (dx + 408, 220, "DRIVE CONTROLS", Palette::accentSat);

            static const char* modeDescriptions[4] = {
                "Smooth symmetric tanh warmth and gentle harmonic density.",
                "Warm asymmetric triode curve adding even and odd harmonics.",
                "Soft magnetic tape compression with musical rounded peaks.",
                "Aggressive clipper with a crisp micro-knee for hard punch."
            };
            const int modeIdx = std::clamp (params.driveType, 0, 3);
            g.setFont (juce::Font (juce::FontOptions (10.6f, juce::Font::plain)));
            g.setColour (Palette::textSecondary);
            g.drawFittedText (modeDescriptions[modeIdx],
                              dx + 218, contentTop + 56, 162, 46,
                              juce::Justification::topLeft, 3);
        }
        else if (owner.activeTab == 3) // SAMPLE
        {
            const int smpLeft = owner.detailCardRect.getX() + 16;
            drawSubHeader (smpLeft, 130, "SAMPLE LAYER", Palette::accentSample);
            drawVertSep (smpLeft + 282);
            drawSubHeader (smpLeft + 294, 220, "SAMPLE CONTROLS", Palette::accentSample);
        }
        else if (owner.activeTab == 4) // DYNAMICS
        {
            const int dynLeft = owner.detailCardRect.getCentreX() - 335;
            drawSubHeader (dynLeft, 220, "VELOCITY RESPONSE", Palette::accentSample);
            drawVertSep (dynLeft + 462);
            drawSubHeader (dynLeft + 482, 180, "HUMANIZE", Palette::accentBody);
        }
        else if (owner.activeTab == 5) // MIDI
        {
            const int leftX  = owner.detailCardRect.getX() + 16;
            const int trackX = leftX + 412;
            const int monX   = trackX + 190;
            const int monW   = owner.detailCardRect.getRight() - monX - 16;

            drawSubHeader (leftX,  220, "MIDI TRIGGER FILTER", Palette::accentBody);
            drawVertSep (trackX - 12);
            drawSubHeader (trackX, 174, "PITCH TRACKING", Palette::accentAmp);
            drawVertSep (monX - 12);
            drawSubHeader (monX,   monW, "MIDI MONITOR", Palette::accentMaster);

            // Micro-labels above Trigger Filter controls
            g.setFont (juce::Font (juce::FontOptions (10.2f, juce::Font::bold)));
            g.setColour (Palette::textSecondary);
            const int lblY = contentTop + 20;
            g.drawText ("NOTE MODE",    leftX,       lblY, 114, 14, juce::Justification::centredLeft, false);
            g.drawText ("TRIGGER NOTE", leftX + 122, lblY, 100, 14, juce::Justification::centredLeft, false);
            g.drawText ("CHANNEL",      leftX + 306, lblY, 84,  14, juce::Justification::centredLeft, false);

            g.setFont (juce::Font (juce::FontOptions (10.4f, juce::Font::plain)));
            g.setColour (Palette::textDim.brighter (0.24f));
            g.drawText ("MIDI filter settings stay intact when switching presets.",
                        leftX, contentTop + 70, 392, 18, juce::Justification::centredLeft, false);

            // Pitch Tracking helper text (wrapped cleanly across 2 lines, zero ellipsis truncation)
            const bool singleMode = (owner.midiNoteModeBox.getSelectedItemIndex() == 1);
            if (params.keytrack && singleMode)
            {
                g.setColour (Palette::accentClick.withAlpha (0.9f));
                g.drawFittedText ("Single Note filter active: only trigger note sounds.",
                                  trackX, contentTop + 67, 170, 32,
                                  juce::Justification::topLeft, 2);
            }
            else
            {
                g.setColour (Palette::textDim.brighter (0.24f));
                g.drawFittedText ("Play kick chromatically via MIDI notes (808 basslines).",
                                  trackX, contentTop + 67, 170, 32,
                                  juce::Justification::topLeft, 2);
            }

            // Live MIDI Monitor box
            const auto monBox = juce::Rectangle<int> (monX, contentTop + 22, monW, 70);
            g.setColour (Palette::cardBgDeep);
            g.fillRoundedRectangle (monBox.toFloat(), 6.0f);
            g.setColour (Palette::cardBorder.withAlpha (0.85f));
            g.drawRoundedRectangle (monBox.toFloat().reduced (0.5f), 6.0f, 1.0f);

            const auto snap = owner.audioProcessor.getMidiMonitorSnapshot();
            const bool learning = owner.audioProcessor.isMidiLearnActive();
            const bool ledLit = (owner.midiLedHoldFrames > 0);

            juce::Colour ledCol = Palette::cardBorder.brighter (0.15f);
            if (learning)
                ledCol = Palette::accentBody;
            else if (ledLit)
                ledCol = snap.triggered ? Palette::accentFilter : Palette::accentSat;

            g.setColour (ledCol);
            g.fillEllipse (static_cast<float> (monBox.getX() + 12),
                           static_cast<float> (monBox.getY() + 16), 9.0f, 9.0f);

            auto mr = monBox.reduced (10, 9).withTrimmedLeft (18);
            if (learning)
            {
                g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
                g.setColour (Palette::accentBody);
                g.drawText ("PRESS ANY MIDI KEY...", mr.removeFromTop (22), juce::Justification::centredLeft, true);
                g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::plain)));
                g.setColour (Palette::textSecondary);
                g.drawFittedText ("Next Note-On sets Trigger Note & Single Note mode.",
                                  mr, juce::Justification::topLeft, 2);
            }
            else if (snap.note >= 0)
            {
                g.setFont (juce::Font (juce::FontOptions (12.5f, juce::Font::bold)));
                g.setColour (Palette::textPrimary);
                const juce::String noteLine = midiNoteToDisplayString (snap.note)
                                            + "  |  Ch " + juce::String (snap.channel)
                                            + "  |  Vel " + juce::String (snap.velocity);
                g.drawText (noteLine, mr.removeFromTop (24), juce::Justification::centredLeft, true);

                g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
                g.setColour (snap.triggered ? Palette::accentFilter : Palette::accentSat);
                g.drawText (snap.triggered ? "TRIGGERED" : "FILTERED OUT",
                            mr.removeFromTop (19), juce::Justification::centredLeft, false);
            }
            else
            {
                g.setFont (juce::Font (juce::FontOptions (11.6f, juce::Font::plain)));
                g.setColour (Palette::textSecondary);
                g.drawText ("Waiting for MIDI Note-On...", mr.removeFromTop (23), juce::Justification::centredLeft, false);
                g.setFont (juce::Font (juce::FontOptions (10.4f, juce::Font::plain)));
                g.setColour (Palette::textDim.brighter (0.20f));
                g.drawText ("Play MIDI keyboard or drum track.", mr, juce::Justification::centredLeft, true);
            }
        }
        else // Tab 6: SIGNAL (Live Block Diagram + Tuning Info)
        {
            const auto area = juce::Rectangle<int> (owner.detailCardRect.getX() + 16, contentTop,
                                                    owner.detailCardRect.getWidth() - 32,
                                                    contentBottom - contentTop);

            drawSubHeader (area.getX(), 200, "LIVE SIGNAL FLOW", Palette::accentMaster);

            const int row1Y = contentTop + 22;
            const int row2Y = contentTop + 60;
            const int boxH  = 27;

            auto drawNode = [&] (int x, int y, int w, const juce::String& label, juce::Colour accent, bool active)
            {
                const auto r = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                                       static_cast<float> (w), static_cast<float> (boxH));
                g.setColour (active ? accent.withAlpha (0.14f) : Palette::cardBgDeep);
                g.fillRoundedRectangle (r, 5.0f);
                g.setColour (active ? accent.withAlpha (0.80f) : Palette::cardBorder);
                g.drawRoundedRectangle (r, 5.0f, 1.1f);
                g.setColour (active ? Palette::textPrimary : Palette::textDim);
                g.setFont (juce::Font (juce::FontOptions (10.6f, juce::Font::bold)));
                g.drawText (label, r.toNearestInt(), juce::Justification::centred, true);
            };

            auto drawArrow = [&] (float x1, float y1, float x2, float y2, juce::Colour col)
            {
                g.setColour (col);
                g.drawLine (x1, y1, x2 - 4.0f, y2, 1.4f);
                juce::Path head;
                head.addTriangle (x2, y2, x2 - 5.5f, y2 - 3.2f, x2 - 5.5f, y2 + 3.2f);
                g.fillPath (head);
            };

            const int bx = area.getX();
            const int mid1 = row1Y + boxH / 2;

            const bool hasClick  = (params.clickLevel > 0.005f);
            const bool hasOsc2   = (params.osc2Mix > 0.005f);
            const bool hasDrive  = (params.drive > 0.005f && params.driveMix > 0.005f);
            const bool hasTail   = (params.subLevel > 0.005f);
            const bool hasSample = sampleName.isNotEmpty() && (params.sampleLevel > 0.005f);

            const int xPunch  = bx;          const int wPunch  = 138;
            const int xFilter = bx + 156;    const int wFilter = 84;
            const int xDrive  = bx + 258;    const int wDrive  = 126;
            const int xSum    = bx + 402;    const int wSum    = 122;
            const int xMaster = bx + 542;    const int wMaster = 142;

            drawNode (xPunch,  row1Y, wPunch,  hasOsc2 ? "2 PUNCH + OSC 2" : "2 PUNCH (SINE)", Palette::accentBody, true);
            drawArrow (static_cast<float> (xPunch + wPunch), static_cast<float> (mid1),
                       static_cast<float> (xFilter), static_cast<float> (mid1), Palette::textSecondary);

            drawNode (xFilter, row1Y, wFilter, "FILTER", Palette::accentFilter, true);
            drawArrow (static_cast<float> (xFilter + wFilter), static_cast<float> (mid1),
                       static_cast<float> (xDrive), static_cast<float> (mid1), Palette::textSecondary);

            static const char* driveNames[4] = { "SOFT CLIP", "TUBE", "TAPE", "HARD CLIP" };
            drawNode (xDrive,  row1Y, wDrive,
                      hasDrive ? juce::String ("DRIVE: ") + driveNames[std::clamp (params.driveType, 0, 3)] : "DRIVE (BYPASS)",
                      Palette::accentSat, hasDrive);
            drawArrow (static_cast<float> (xDrive + wDrive), static_cast<float> (mid1),
                       static_cast<float> (xSum), static_cast<float> (mid1), Palette::textSecondary);

            drawNode (xSum,    row1Y, wSum,    "MIX + 3 TAIL", Palette::accentSub, hasTail);
            drawArrow (static_cast<float> (xSum + wSum), static_cast<float> (mid1),
                       static_cast<float> (xMaster), static_cast<float> (mid1), Palette::textSecondary);

            static const char* limNames[3] = { "OFF", "CLIP", "LIM" };
            drawNode (xMaster, row1Y, wMaster,
                      "MASTER (" + juce::String (limNames[std::clamp (params.outputLimiter, 0, 2)]) + ")",
                      Palette::accentMaster, true);

            const int xClk = bx;       const int wClk = 138;
            const int xSmp = bx + 156; const int wSmp = 152;
            const int xTl  = bx + 402; const int wTl  = 122;

            drawNode (xClk, row2Y, wClk,
                      params.clickPreSat ? "1 CLICK (PRE-DRIVE)" : "1 CLICK (POST-DRIVE)",
                      Palette::accentClick, hasClick);

            drawNode (xSmp, row2Y, wSmp,
                      params.samplePreSat ? "SAMPLE (PRE-DRIVE)" : "SAMPLE (POST-DRIVE)",
                      Palette::accentSample, hasSample);

            drawNode (xTl, row2Y, wTl, "3 CLEAN TAIL", Palette::accentSub, hasTail);

            auto routeUp = [&] (int fromX, int toX, juce::Colour col)
            {
                const float fx = static_cast<float> (fromX);
                const float tx = static_cast<float> (toX);
                const float fy = static_cast<float> (row2Y);
                const float ty = static_cast<float> (row1Y + boxH);
                const float midY = 0.5f * (fy + ty);
                g.setColour (col);
                g.drawLine (fx, fy, fx, midY, 1.3f);
                g.drawLine (fx, midY, tx, midY, 1.3f);
                g.drawLine (tx, midY, tx, ty + 4.0f, 1.3f);
                juce::Path up;
                up.addTriangle (tx, ty, tx - 3.2f, ty + 5.0f, tx + 3.2f, ty + 5.0f);
                g.fillPath (up);
            };

            routeUp (xClk + wClk / 2, params.clickPreSat  ? (xDrive + 24) : (xSum + 22),
                     hasClick ? Palette::accentClick.withAlpha (0.8f) : Palette::cardBorder);
            routeUp (xSmp + wSmp / 2, params.samplePreSat ? (xDrive + wDrive - 24) : (xSum + wSum - 22),
                     hasSample ? Palette::accentSample.withAlpha (0.8f) : Palette::cardBorder);
            routeUp (xTl + wTl / 2, xSum + wSum / 2,
                     hasTail ? Palette::accentSub.withAlpha (0.85f) : Palette::cardBorder);

            // Right tuning summary panel inside Signal tab
            const auto tuneBox = juce::Rectangle<int> (xMaster + wMaster + 14, row1Y,
                                                       area.getRight() - (xMaster + wMaster + 14),
                                                       (row2Y + boxH) - row1Y);
            g.setColour (Palette::cardBgDeep);
            g.fillRoundedRectangle (tuneBox.toFloat(), 5.0f);
            g.setColour (Palette::cardBorder.withAlpha (0.8f));
            g.drawRoundedRectangle (tuneBox.toFloat(), 5.0f, 1.0f);

            const float effEnd = params.snapToNote ? snapFrequencyToMidiNote (params.pitchEnd) : params.pitchEnd;
            auto tr = tuneBox.reduced (8, 5);
            g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
            g.setColour (Palette::accentBody);
            g.drawText (frequencyToNoteName (effEnd) + "  (" + juce::String (effEnd, 1) + " Hz)",
                        tr.removeFromTop (19), juce::Justification::centredLeft, true);

            g.setFont (juce::Font (juce::FontOptions (10.6f, juce::Font::plain)));
            g.setColour (Palette::textSecondary);
            g.drawText ("Keytrack: " + juce::String (params.keytrack ? "ON" : "OFF"),
                        tr.removeFromTop (16), juce::Justification::centredLeft, true);
            g.drawText ("Phase: " + juce::String (params.phaseReset ? "Reset" : "Free"),
                        tr.removeFromTop (16), juce::Justification::centredLeft, true);
        }
    }
}

void BoomulatorAudioProcessorEditor::ScaledContentView::resized()
{
    constexpr int padX = 14;
    constexpr int gap  = 10;
    const int contentW = getWidth() - 2 * padX; // 892

    // --- Band 1: Header Bar (y = 8 .. 46) ---
    {
        auto hdr = juce::Rectangle<int> (padX + 340, 12, contentW - 340, 28);

        owner.tooltipsBtn.setBounds (hdr.removeFromRight (26));
        hdr.removeFromRight (6);

        owner.triggerBtn.setBounds (hdr.removeFromRight (78));
        hdr.removeFromRight (8);

        owner.copyABBtn.setBounds (hdr.removeFromRight (38));
        hdr.removeFromRight (3);
        owner.slotBBtn.setBounds (hdr.removeFromRight (26));
        hdr.removeFromRight (3);
        owner.slotABtn.setBounds (hdr.removeFromRight (26));
        hdr.removeFromRight (10);

        // External XML Preset Bar: < [Preset Selector ▼] > [SAVE]
        owner.savePresetBtn.setBounds (hdr.removeFromRight (48));
        hdr.removeFromRight (4);
        owner.nextPresetBtn.setBounds (hdr.removeFromRight (24));
        hdr.removeFromRight (3);
        owner.presetMenuBtn.setBounds (hdr.removeFromRight (192));
        hdr.removeFromRight (3);
        owner.prevPresetBtn.setBounds (hdr.removeFromRight (24));
    }

    // --- Band 2: Compact Visualizer | Unified MASTER + Stereo Meter Card (y = 52 .. 180, h = 128) ---
    {
        const int y = 52;
        const int h = 128;
        const int masterW = 240;
        const int visW    = contentW - masterW - gap; // 642

        owner.visualizer.setBounds (padX, y, visW, h);

        owner.masterCardRect = juce::Rectangle<int> (padX + visW + gap, y, masterW, h);
        owner.limiterBox.setBounds    (owner.masterCardRect.getX() + 76,     y + 5, 128, 20);
        owner.outputLockBtn.setBounds (owner.masterCardRect.getRight() - 26, y + 5, 20,  20);

        const int meterW = 74;
        const int knobAreaW = masterW - meterW - 14;
        owner.outputGainKnob.setBounds (owner.masterCardRect.getX() + 6, y + 32, knobAreaW, h - 36);
        owner.meter.setBounds (owner.masterCardRect.getRight() - meterW - 4, y + 32, meterW, h - 36);
    }

    // --- Band 3: Full-Width 3-Phase Kick Generator (y = 188 .. 438, h = 250, 7 cols à ~126 px) ---
    {
        const int y = 188;
        const int h = 250;

        owner.generatorCardRect = juce::Rectangle<int> (padX, y, contentW, h);

        const int ctrlRowY = y + 26;
        const int ctrlRowH = 22;
        const int heroY    = y + 57;
        const int heroH    = 108;
        const int subY     = y + 171;
        const int subH     = 73;

        const int innerX = owner.generatorCardRect.getX() + 6;
        const float colW = static_cast<float> (owner.generatorCardRect.getWidth() - 12) / 7.0f;

        auto colRect = [&] (int col, int rowY, int rowH)
        {
            const int cx = innerX + juce::roundToInt (static_cast<float> (col) * colW);
            const int cw = juce::roundToInt (colW);
            return juce::Rectangle<int> (cx, rowY, cw, rowH);
        };

        // Col 0: 1 CLICK
        owner.clickTypeBox.setBounds   (colRect (0, ctrlRowY, ctrlRowH).reduced (6, 0));
        owner.clickLevelKnob.setBounds (colRect (0, heroY, heroH));
        owner.clickDecayKnob.setBounds (colRect (0, subY,  subH));

        // Cols 1 & 2: 2 PUNCH · PITCH
        {
            const int px = innerX + juce::roundToInt (colW) + 8;
            const int availW = juce::roundToInt (colW * 2.0f) - 16;
            const int bGap = 8;
            const int wSnap  = (availW - bGap) / 2 - 8;
            const int wPhase = availW - wSnap - bGap;

            owner.snapToNoteBtn.setBounds (px, ctrlRowY, wSnap, ctrlRowH);
            owner.phaseResetBtn.setBounds (px + wSnap + bGap, ctrlRowY, wPhase, ctrlRowH);
        }

        owner.pitchStartKnob.setBounds (colRect (1, heroY, heroH));
        owner.pitchEndKnob.setBounds   (colRect (2, heroY, heroH));
        owner.pitchDecayKnob.setBounds (colRect (1, subY,  subH));
        owner.pitchCurveKnob.setBounds (colRect (2, subY,  subH));

        // Cols 3 & 4: 2 PUNCH · AMP
        owner.ampDecayKnob.setBounds   (colRect (3, heroY, heroH));
        owner.ampCurveKnob.setBounds   (colRect (4, heroY, heroH));
        owner.ampAttackKnob.setBounds  (colRect (3, subY,  subH));
        owner.ampHoldKnob.setBounds    (colRect (4, subY,  subH));

        // Col 5: 2 PUNCH · OSC 2
        owner.osc2WaveSelector.setBounds (colRect (5, heroY, heroH));
        owner.osc2MixKnob.setBounds      (colRect (5, subY,  subH));

        // Col 6: 3 TAIL (POST-DRIVE)
        owner.tailLevelKnob.setBounds (colRect (6, heroY, heroH));
        owner.tailDecayKnob.setBounds (colRect (6, subY,  subH));
    }

    // --- Band 4: 7-Tab Detail Bay (y = 448 .. 604, h = 156) ---
    {
        owner.detailCardRect = juce::Rectangle<int> (padX, 448, contentW, 156);

        int tx = owner.detailCardRect.getX() + 10;
        const int ty = owner.detailCardRect.getY() + 6;
        owner.tabClickBtn.setBounds    (tx, ty, 70,  23); tx += 75;
        owner.tabFilterBtn.setBounds   (tx, ty, 76,  23); tx += 81;
        owner.tabDriveBtn.setBounds    (tx, ty, 72,  23); tx += 77;
        owner.tabSampleBtn.setBounds   (tx, ty, 78,  23); tx += 83;
        owner.tabDynamicsBtn.setBounds (tx, ty, 114, 23); tx += 119;
        owner.tabMidiBtn.setBounds     (tx, ty, 62,  23); tx += 67;
        owner.tabSignalBtn.setBounds   (tx, ty, 74,  23);

        const int contentTop = owner.detailCardRect.getY() + 59;
        const int contentH   = owner.detailCardRect.getBottom() - contentTop - 6; // 91

        // Tab 0: DRIVE (Live Transfer Curve | Mode Selector | 3 separate Medium knobs)
        {
            const int dx = owner.detailCardRect.getX() + 16;
            owner.driveCurve.setBounds      (dx, contentTop + 2, 190, contentH - 4);
            owner.driveTypeBox.setBounds    (dx + 218, contentTop + 3, 156, 26);

            const int dkX = dx + 408;
            const int dkW = (owner.detailCardRect.getRight() - dkX - 16) / 3;
            owner.driveAmountKnob.setBounds (dkX + 0 * dkW, contentTop, dkW, contentH);
            owner.driveMixKnob.setBounds    (dkX + 1 * dkW, contentTop, dkW, contentH);
            owner.satLpKnob.setBounds       (dkX + 2 * dkW, contentTop, dkW, contentH);
        }

        // Tab 1: FILTER (5 centered Medium knobs)
        {
            const int fltLeft = owner.detailCardRect.getCentreX() - 390;
            const int fkW = 156;
            owner.lpCutKnob.setBounds      (fltLeft + 0 * fkW, contentTop, fkW, contentH);
            owner.lpResoKnob.setBounds     (fltLeft + 1 * fkW, contentTop, fkW, contentH);
            owner.hpCutKnob.setBounds      (fltLeft + 2 * fkW, contentTop, fkW, contentH);
            owner.filtEnvAmtKnob.setBounds (fltLeft + 3 * fkW, contentTop, fkW, contentH);
            owner.filtEnvDecKnob.setBounds (fltLeft + 4 * fkW, contentTop, fkW, contentH);
        }

        // Tab 2: CLICK (Pre-Drive + 3 roomy knobs)
        {
            const int clickLeft = owner.detailCardRect.getCentreX() - 310;
            owner.clickPreSatBtn.setBounds (clickLeft, contentTop + 29, 114, 29);

            const int ckX = clickLeft + 140;
            const int ckW = 160;
            owner.clickFreqKnob.setBounds   (ckX + 0 * ckW, contentTop, ckW, contentH);
            owner.clickFilterKnob.setBounds (ckX + 1 * ckW, contentTop, ckW, contentH);
            owner.clickPosKnob.setBounds    (ckX + 2 * ckW, contentTop, ckW, contentH);
        }

        // Tab 3: SAMPLE (Waveform Slot + 6 Medium knobs incl. MONO BELOW for stereo samples)
        {
            const int smpLeft = owner.detailCardRect.getX() + 16;
            owner.samplePreSatBtn.setBounds (smpLeft + 184, owner.detailCardRect.getY() + 40, 88, 19);
            owner.sampleSlot.setBounds      (smpLeft, contentTop + 2, 272, contentH - 4);

            const int skX = smpLeft + 292;
            const int skW = (owner.detailCardRect.getRight() - skX - 10) / 6;
            owner.sampleLvlKnob.setBounds   (skX + 0 * skW, contentTop, skW, contentH);
            owner.sampleStartKnob.setBounds (skX + 1 * skW, contentTop, skW, contentH);
            owner.sampleLenKnob.setBounds   (skX + 2 * skW, contentTop, skW, contentH);
            owner.sampleDecKnob.setBounds   (skX + 3 * skW, contentTop, skW, contentH);
            owner.samplePtcKnob.setBounds   (skX + 4 * skW, contentTop, skW, contentH);
            owner.monoFreqKnob.setBounds    (skX + 5 * skW, contentTop, skW, contentH);
        }

        // Tab 4: DYNAMICS (Velocity Response + Humanize)
        {
            const int dynLeft = owner.detailCardRect.getCentreX() - 335;
            const int vkW = 148;
            owner.velLevelKnob.setBounds (dynLeft + 0 * vkW, contentTop, vkW, contentH);
            owner.velPitchKnob.setBounds (dynLeft + 1 * vkW, contentTop, vkW, contentH);
            owner.velClickKnob.setBounds (dynLeft + 2 * vkW, contentTop, vkW, contentH);

            owner.humanizeKnob.setBounds (dynLeft + 492, contentTop, 166, contentH);
        }

        // Tab 5: MIDI (Trigger Filter + Keytrack + Live Monitor)
        {
            const int leftX = owner.detailCardRect.getX() + 16;
            const int rowY  = owner.detailCardRect.getY() + 78;
            const int ctrlH = 26;

            owner.midiNoteModeBox.setBounds    (leftX,       rowY, 114, ctrlH);
            owner.midiTriggerNoteBox.setBounds (leftX + 122, rowY, 100, ctrlH);
            owner.midiLearnBtn.setBounds       (leftX + 228, rowY, 70,  ctrlH);
            owner.midiChannelBox.setBounds     (leftX + 306, rowY, 84,  ctrlH);

            const int trackX = leftX + 412;
            owner.keytrackBtn.setBounds        (trackX,      rowY, 166, ctrlH);
        }
    }
}

//==============================================================================
BoomulatorAudioProcessorEditor::BoomulatorAudioProcessorEditor (BoomulatorAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p),
      content (*this),
      visualizer (p),
      meter (p),
      driveCurve (p),
      sampleSlot (p)
{
    setLookAndFeel (&lookAndFeel);
    setWantsKeyboardFocus (true);

    auto& apvts = audioProcessor.getAPVTS();

    auto configureToggle = [] (juce::TextButton& btn, juce::Colour accent, float fontSize = 9.5f)
    {
        btn.setClickingTogglesState (true);
        btn.setColour (juce::TextButton::buttonOnColourId, accent);
        btn.setColour (juce::TextButton::textColourOnId, Palette::bgDark);
        btn.getProperties().set ("fontSize", fontSize);
    };

    // --- Header: External XML Preset Bar ---
    updatePresetLabel();
    presetMenuBtn.setTooltip ("Browse XML presets (" + BoomulatorPresets::PresetManager::getPresetsRootDirectory().getFullPathName() + ")");
    presetMenuBtn.onClick = [this] { showPresetMenu(); };

    prevPresetBtn.setTooltip ("Previous preset");
    prevPresetBtn.onClick = [this]
    {
        auto& pm = audioProcessor.getPresetManager();
        const int count = pm.getNumPresets();
        if (count <= 0)
            return;
        const int cur = std::max (0, pm.getCurrentPresetIndex());
        selectPreset ((cur - 1 + count) % count);
    };

    nextPresetBtn.setTooltip ("Next preset");
    nextPresetBtn.onClick = [this]
    {
        auto& pm = audioProcessor.getPresetManager();
        const int count = pm.getNumPresets();
        if (count <= 0)
            return;
        const int cur = std::max (0, pm.getCurrentPresetIndex());
        selectPreset ((cur + 1) % count);
    };

    savePresetBtn.setTooltip ("Save current settings as XML preset");
    savePresetBtn.onClick = [this] { showSavePresetDialog(); };

    // A/B & Trigger
    slotABtn.setClickingTogglesState (false);
    slotBBtn.setClickingTogglesState (false);
    slotABtn.setTooltip ("Switch to A/B comparison slot A");
    slotBBtn.setTooltip ("Switch to A/B comparison slot B");
    slotABtn.onClick = [this] { audioProcessor.setActiveABSlot (0); updateABButtons(); };
    slotBBtn.onClick = [this] { audioProcessor.setActiveABSlot (1); updateABButtons(); };
    copyABBtn.onClick = [this] { audioProcessor.copyActiveSlotToOther(); };

    triggerBtn.setColour (juce::TextButton::buttonColourId, Palette::accentBody);
    triggerBtn.setColour (juce::TextButton::textColourOffId, Palette::bgDark);
    triggerBtn.setTooltip ("Audition kick drum (Spacebar)");
    triggerBtn.onClick = [this] { audioProcessor.triggerManualNote (36, 0.92f); };

    configureToggle (tooltipsBtn, Palette::accentMaster, 12.2f);
    tooltipsBtn.setTooltip ("Show/hide hover tooltips");
    const bool tipsOn = audioProcessor.areTooltipsEnabled();
    tooltipsBtn.setToggleState (tipsOn, juce::dontSendNotification);
    if (tipsOn)
        tooltipWindow = std::make_unique<juce::TooltipWindow> (this, 550);
    tooltipsBtn.onClick = [this]
    {
        const bool enabled = tooltipsBtn.getToggleState();
        audioProcessor.setTooltipsEnabled (enabled);
        if (enabled)
            tooltipWindow = std::make_unique<juce::TooltipWindow> (this, 550);
        else
            tooltipWindow.reset();
    };

    content.addAndMakeVisible (prevPresetBtn);
    content.addAndMakeVisible (presetMenuBtn);
    content.addAndMakeVisible (nextPresetBtn);
    content.addAndMakeVisible (savePresetBtn);
    content.addAndMakeVisible (slotABtn);
    content.addAndMakeVisible (slotBBtn);
    content.addAndMakeVisible (copyABBtn);
    content.addAndMakeVisible (triggerBtn);
    content.addAndMakeVisible (tooltipsBtn);

    // --- Band 2: Visualizer, MASTER & Stereo Meter ---
    limiterBox.addItemList ({ "Off", "Soft Clip", "Limiter" }, 1);
    limiterBox.setTooltip ("Output protection: Off, Soft Clip, or Brickwall Limiter (-0.3 dBFS)");
    limiterAtt = std::make_unique<ComboAttachment> (apvts, outputLimiter, limiterBox);

    outputLockBtn.setToggleState (audioProcessor.isOutputLocked(), juce::dontSendNotification);
    auto updateLockTooltip = [this]
    {
        outputLockBtn.setTooltip (outputLockBtn.getToggleState()
            ? "Output Locked: preset changes keep current Output Gain (click to unlock)"
            : "Output Unlocked: preset changes also load Output Gain (click to lock)");
    };
    updateLockTooltip();
    outputLockBtn.onClick = [this, updateLockTooltip]
    {
        audioProcessor.setOutputLocked (outputLockBtn.getToggleState());
        updateLockTooltip();
    };

    outputGainKnob.attach (apvts, outputGain);

    content.addAndMakeVisible (visualizer);
    content.addAndMakeVisible (limiterBox);
    content.addAndMakeVisible (outputLockBtn);
    content.addAndMakeVisible (outputGainKnob);
    content.addAndMakeVisible (meter);

    // --- Band 3: Full-Width 3-Phase Kick Generator (1 CLICK | 2 PUNCH | 3 TAIL) ---
    clickTypeBox.addItemList ({ "Noise Burst", "Sine Ping", "Hybrid" }, 1);
    clickTypeBox.setTooltip ("Transient Click generator mode");
    clickTypeAtt = std::make_unique<ComboAttachment> (apvts, clickType, clickTypeBox);
    clickLevelKnob.attach (apvts, clickLevel);
    clickDecayKnob.attach (apvts, clickDecay);

    pitchStartKnob.attach (apvts, pitchStart);
    pitchStartKnob.setArcStyle (ArcStyle::PointerOnly);
    pitchEndKnob.attach (apvts, pitchEnd);
    pitchEndKnob.setArcStyle (ArcStyle::PointerOnly);
    pitchEndKnob.setCustomValueFormatter ([this] (double rawHz) -> juce::String
    {
        const auto params = audioProcessor.readCurrentParams();
        const float hz = params.snapToNote
            ? snapFrequencyToMidiNote (static_cast<float> (rawHz))
            : static_cast<float> (rawHz);
        if (params.snapToNote)
            return frequencyToNoteName (hz) + " " + juce::String (hz, 1);
        return juce::String (hz, 1) + " Hz";
    });
    pitchDecayKnob.attach (apvts, pitchDecay);
    pitchCurveKnob.attach (apvts, pitchCurve);

    configureToggle (snapToNoteBtn, Palette::accentBody, 10.6f);
    configureToggle (keytrackBtn,   Palette::accentAmp,  11.2f);
    configureToggle (phaseResetBtn, Palette::accentBody, 10.6f);
    snapToNoteBtn.setTooltip ("Snap Base Pitch to nearest musical note");
    keytrackBtn.setTooltip   ("Track incoming MIDI notes chromatically for 808 basslines");
    phaseResetBtn.setTooltip ("Reset oscillator phase on every trigger");

    snapToNoteAtt = std::make_unique<ButtonAttachment> (apvts, snapToNote, snapToNoteBtn);
    keytrackAtt   = std::make_unique<ButtonAttachment> (apvts, keytrack,   keytrackBtn);
    phaseResetAtt = std::make_unique<ButtonAttachment> (apvts, phaseReset, phaseResetBtn);

    ampDecayKnob.attach  (apvts, ampDecay);
    ampCurveKnob.attach  (apvts, ampCurve);
    ampAttackKnob.attach (apvts, ampAttack);
    ampHoldKnob.attach   (apvts, ampHold);

    osc2WaveSelector.attach (apvts, osc2Shape);
    osc2MixKnob.attach (apvts, osc2Mix);

    tailLevelKnob.attach (apvts, subLevel);
    tailDecayKnob.attach (apvts, subDecay);

    content.addAndMakeVisible (clickTypeBox);
    content.addAndMakeVisible (clickLevelKnob);
    content.addAndMakeVisible (clickDecayKnob);

    content.addAndMakeVisible (pitchStartKnob);
    content.addAndMakeVisible (pitchEndKnob);
    content.addAndMakeVisible (pitchDecayKnob);
    content.addAndMakeVisible (pitchCurveKnob);
    content.addAndMakeVisible (snapToNoteBtn);
    content.addAndMakeVisible (phaseResetBtn);

    content.addAndMakeVisible (ampDecayKnob);
    content.addAndMakeVisible (ampCurveKnob);
    content.addAndMakeVisible (ampAttackKnob);
    content.addAndMakeVisible (ampHoldKnob);

    content.addAndMakeVisible (osc2WaveSelector);
    content.addAndMakeVisible (osc2MixKnob);

    content.addAndMakeVisible (tailLevelKnob);
    content.addAndMakeVisible (tailDecayKnob);

    // --- Band 4: 7 Detail Tabs ---
    auto styleTab = [] (juce::TextButton& btn, juce::Colour accent)
    {
        btn.setClickingTogglesState (false);
        btn.setColour (juce::TextButton::buttonOnColourId, accent);
        btn.setColour (juce::TextButton::textColourOnId, Palette::bgDark);
        btn.getProperties().set ("fontSize", 11.0f);
    };
    styleTab (tabDriveBtn,    Palette::accentSat);
    styleTab (tabFilterBtn,   Palette::accentFilter);
    styleTab (tabClickBtn,    Palette::accentClick);
    styleTab (tabSampleBtn,   Palette::accentSample);
    styleTab (tabDynamicsBtn, Palette::accentBody);
    styleTab (tabMidiBtn,     Palette::accentAmp);
    styleTab (tabSignalBtn,   Palette::accentMaster);

    tabClickBtn.onClick    = [this] { setActiveTab (0); };
    tabFilterBtn.onClick   = [this] { setActiveTab (1); };
    tabDriveBtn.onClick    = [this] { setActiveTab (2); };
    tabSampleBtn.onClick   = [this] { setActiveTab (3); };
    tabDynamicsBtn.onClick = [this] { setActiveTab (4); };
    tabMidiBtn.onClick     = [this] { setActiveTab (5); };
    tabSignalBtn.onClick   = [this] { setActiveTab (6); };

    content.addAndMakeVisible (tabDriveBtn);
    content.addAndMakeVisible (tabFilterBtn);
    content.addAndMakeVisible (tabClickBtn);
    content.addAndMakeVisible (tabSampleBtn);
    content.addAndMakeVisible (tabDynamicsBtn);
    content.addAndMakeVisible (tabMidiBtn);
    content.addAndMakeVisible (tabSignalBtn);

    // Tab 0: Drive (Live Transfer Curve + Mode + separate DRIVE / MIX / LOWPASS knobs)
    driveTypeBox.addItemList ({ "Soft Clip", "Tube", "Tape", "Hard Clip" }, 1);
    driveTypeBox.setTooltip ("Saturation waveshaping mode");
    driveTypeAtt = std::make_unique<ComboAttachment> (apvts, driveType, driveTypeBox);
    driveAmountKnob.attach (apvts, drive);
    driveMixKnob.attach    (apvts, driveMix);
    satLpKnob.attach       (apvts, satLowpass);
    satLpKnob.setArcStyle  (ArcStyle::Inverted);

    content.addChildComponent (driveCurve);
    content.addChildComponent (driveTypeBox);
    content.addChildComponent (driveAmountKnob);
    content.addChildComponent (driveMixKnob);
    content.addChildComponent (satLpKnob);

    // Tab 1: Filter
    lpCutKnob.attach      (apvts, lpCutoff);
    lpCutKnob.setArcStyle (ArcStyle::Inverted);
    lpResoKnob.attach     (apvts, lpReso);
    hpCutKnob.attach      (apvts, hpCutoff);
    filtEnvAmtKnob.attach (apvts, filterEnvAmt);
    filtEnvDecKnob.attach (apvts, filterEnvDec);

    content.addChildComponent (lpCutKnob);
    content.addChildComponent (lpResoKnob);
    content.addChildComponent (hpCutKnob);
    content.addChildComponent (filtEnvAmtKnob);
    content.addChildComponent (filtEnvDecKnob);

    // Tab 2: Click Shaper
    configureToggle (clickPreSatBtn, Palette::accentClick, 11.0f);
    clickPreSatBtn.setTooltip ("Route Click through Drive stage (ON) or mix clean post-drive (OFF)");
    clickPreSatAtt = std::make_unique<ButtonAttachment> (apvts, clickPreSat, clickPreSatBtn);

    clickFreqKnob.attach    (apvts, clickFreq);
    clickFreqKnob.setArcStyle (ArcStyle::PointerOnly);
    clickFilterKnob.attach  (apvts, clickFilter);
    clickFilterKnob.setArcStyle (ArcStyle::Inverted);
    clickPosKnob.attach     (apvts, clickPosition);

    content.addChildComponent (clickPreSatBtn);
    content.addChildComponent (clickFreqKnob);
    content.addChildComponent (clickFilterKnob);
    content.addChildComponent (clickPosKnob);

    // Tab 3: Sample Layer
    configureToggle (samplePreSatBtn, Palette::accentSample, 10.4f);
    samplePreSatBtn.setTooltip ("Route Sample Layer through Drive stage (ON) or mix clean post-drive (OFF)");
    samplePreSatAtt = std::make_unique<ButtonAttachment> (apvts, samplePreSat, samplePreSatBtn);

    sampleLvlKnob.attach   (apvts, sampleLevel);
    sampleStartKnob.attach (apvts, sampleStart);
    sampleLenKnob.attach   (apvts, sampleLength);
    sampleDecKnob.attach   (apvts, sampleDecay);
    samplePtcKnob.attach   (apvts, samplePitch);
    monoFreqKnob.attach    (apvts, monoFreq);

    content.addChildComponent (sampleSlot);
    content.addChildComponent (samplePreSatBtn);
    content.addChildComponent (sampleLvlKnob);
    content.addChildComponent (sampleStartKnob);
    content.addChildComponent (sampleLenKnob);
    content.addChildComponent (sampleDecKnob);
    content.addChildComponent (samplePtcKnob);
    content.addChildComponent (monoFreqKnob);

    // Tab 4: Dynamics
    velLevelKnob.attach (apvts, velToLevel);
    velPitchKnob.attach (apvts, velToPitch);
    velClickKnob.attach (apvts, velToClick);
    humanizeKnob.attach (apvts, humanize);

    content.addChildComponent (velLevelKnob);
    content.addChildComponent (velPitchKnob);
    content.addChildComponent (velClickKnob);
    content.addChildComponent (humanizeKnob);

    // Tab 5: MIDI
    midiNoteModeBox.addItemList ({ "All Notes", "Single Note" }, 1);
    midiNoteModeBox.setTooltip ("Trigger on any incoming MIDI note, or restrict to one specific Trigger Note");
    midiNoteModeAtt = std::make_unique<ComboAttachment> (apvts, midiNoteMode, midiNoteModeBox);

    for (int n = 0; n <= 127; ++n)
        midiTriggerNoteBox.addItem (midiNoteToDisplayString (n), n + 1);
    midiTriggerNoteBox.setTooltip ("MIDI note that triggers Boomulator when Single Note mode is selected");
    midiTriggerNoteAtt = std::make_unique<ComboAttachment> (apvts, midiTriggerNote, midiTriggerNoteBox);

    configureToggle (midiLearnBtn, Palette::accentBody, 10.8f);
    midiLearnBtn.setTooltip ("Click then press a MIDI key or drum pad to assign Trigger Note");
    midiLearnBtn.onClick = [this]
    {
        const bool armed = midiLearnBtn.getToggleState();
        audioProcessor.setMidiLearnActive (armed);
        midiLearnBtn.setButtonText (armed ? "WAIT..." : "LEARN");
        content.repaint (detailCardRect);
    };

    midiChannelBox.addItem ("Omni", 1);
    for (int ch = 1; ch <= 16; ++ch)
        midiChannelBox.addItem ("Ch " + juce::String (ch), ch + 1);
    midiChannelBox.setTooltip ("Listen on all MIDI channels (Omni) or a single channel (1-16)");
    midiChannelAtt = std::make_unique<ComboAttachment> (apvts, midiChannel, midiChannelBox);

    content.addChildComponent (midiNoteModeBox);
    content.addChildComponent (midiTriggerNoteBox);
    content.addChildComponent (midiLearnBtn);
    content.addChildComponent (midiChannelBox);
    content.addChildComponent (keytrackBtn);

    updateABButtons();
    setActiveTab (0);

    content.setBounds (0, 0, kBaseWidth, kBaseHeight);
    addAndMakeVisible (content);

    // Proportional scaling (80% .. 200%, locked aspect ratio)
    setSize (kBaseWidth, kBaseHeight);
    setResizable (true, true);
    setResizeLimits (736, 493, 1840, 1232);
    if (auto* boundsConstrainer = getConstrainer())
        boundsConstrainer->setFixedAspectRatio (static_cast<double> (kBaseWidth) / static_cast<double> (kBaseHeight));

    startTimerHz (30);
}

BoomulatorAudioProcessorEditor::~BoomulatorAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

//==============================================================================
void BoomulatorAudioProcessorEditor::setActiveTab (int tabIndex)
{
    activeTab = juce::jlimit (0, 6, tabIndex);

    tabClickBtn.setToggleState    (activeTab == 0, juce::dontSendNotification);
    tabFilterBtn.setToggleState   (activeTab == 1, juce::dontSendNotification);
    tabDriveBtn.setToggleState    (activeTab == 2, juce::dontSendNotification);
    tabSampleBtn.setToggleState   (activeTab == 3, juce::dontSendNotification);
    tabDynamicsBtn.setToggleState (activeTab == 4, juce::dontSendNotification);
    tabMidiBtn.setToggleState     (activeTab == 5, juce::dontSendNotification);
    tabSignalBtn.setToggleState   (activeTab == 6, juce::dontSendNotification);

    const bool t0 = (activeTab == 0);
    clickPreSatBtn.setVisible (t0);
    clickFreqKnob.setVisible (t0);
    clickFilterKnob.setVisible (t0);
    clickPosKnob.setVisible (t0);

    const bool t1 = (activeTab == 1);
    lpCutKnob.setVisible (t1);
    lpResoKnob.setVisible (t1);
    hpCutKnob.setVisible (t1);
    filtEnvAmtKnob.setVisible (t1);
    filtEnvDecKnob.setVisible (t1);

    const bool t2 = (activeTab == 2);
    driveCurve.setVisible (t2);
    driveTypeBox.setVisible (t2);
    driveAmountKnob.setVisible (t2);
    driveMixKnob.setVisible (t2);
    satLpKnob.setVisible (t2);

    const bool t3 = (activeTab == 3);
    sampleSlot.setVisible (t3);
    samplePreSatBtn.setVisible (t3);
    sampleLvlKnob.setVisible (t3);
    sampleStartKnob.setVisible (t3);
    sampleLenKnob.setVisible (t3);
    sampleDecKnob.setVisible (t3);
    samplePtcKnob.setVisible (t3);
    monoFreqKnob.setVisible (t3);

    const bool t4 = (activeTab == 4);
    velLevelKnob.setVisible (t4);
    velPitchKnob.setVisible (t4);
    velClickKnob.setVisible (t4);
    humanizeKnob.setVisible (t4);

    const bool t5 = (activeTab == 5);
    midiNoteModeBox.setVisible (t5);
    midiTriggerNoteBox.setVisible (t5);
    midiLearnBtn.setVisible (t5);
    midiChannelBox.setVisible (t5);
    keytrackBtn.setVisible (t5);

    content.repaint (detailCardRect);
}

void BoomulatorAudioProcessorEditor::updateABButtons()
{
    const int active = audioProcessor.getActiveABSlot();
    slotABtn.setToggleState (active == 0, juce::dontSendNotification);
    slotBBtn.setToggleState (active == 1, juce::dontSendNotification);
    copyABBtn.setButtonText (active == 0 ? "A>B" : "B>A");
    copyABBtn.setTooltip (active == 0
        ? "Copy current Slot A settings into Slot B for A/B comparison"
        : "Copy current Slot B settings into Slot A for A/B comparison");
}

void BoomulatorAudioProcessorEditor::updatePresetLabel()
{
    presetMenuBtn.setButtonText (audioProcessor.getPresetManager().getCurrentPresetName());
}

void BoomulatorAudioProcessorEditor::selectPreset (int index)
{
    audioProcessor.loadPresetByIndex (index);
    updatePresetLabel();
    driveCurve.repaint();
    sampleSlot.repaint();
    content.repaint (detailCardRect);
}

void BoomulatorAudioProcessorEditor::openPresetFolder()
{
    const auto dir = BoomulatorPresets::PresetManager::getPresetsRootDirectory();
    dir.createDirectory();
   #if JUCE_LINUX
    dir.startAsProcess();
   #else
    dir.revealToUser();
   #endif
}

void BoomulatorAudioProcessorEditor::showSavePresetDialog()
{
    auto& pm = audioProcessor.getPresetManager();
    const auto defaultDir  = pm.getSuggestedSaveDirectory();
    const auto currentName = pm.getCurrentPresetName();
    const auto suggestedFile = defaultDir.getChildFile (
        (currentName.isNotEmpty() ? currentName : juce::String ("New Kick")) + ".xml");

    presetFileChooser = std::make_unique<juce::FileChooser> (
        "Save Boomulator Preset",
        suggestedFile,
        "*.xml");

    constexpr int chooserFlags = juce::FileBrowserComponent::saveMode
                               | juce::FileBrowserComponent::canSelectFiles
                               | juce::FileBrowserComponent::warnAboutOverwriting;

    juce::Component::SafePointer<BoomulatorAudioProcessorEditor> safeThis (this);
    presetFileChooser->launchAsync (chooserFlags, [safeThis] (const juce::FileChooser& fc)
    {
        if (safeThis == nullptr)
            return;

        const auto chosen = fc.getResult();
        if (chosen != juce::File())
        {
            safeThis->audioProcessor.saveCurrentPresetToFile (chosen);
            safeThis->updatePresetLabel();
        }
    });
}

void BoomulatorAudioProcessorEditor::showPresetMenu()
{
    auto& pm = audioProcessor.getPresetManager();
    pm.rescan();

    static constexpr int kActionSaveAs         = 1;
    static constexpr int kActionOpenFolder     = 2;
    static constexpr int kActionRescan         = 3;
    static constexpr int kActionRestoreFactory = 4;
    static constexpr int kPresetIdBase         = 100;

    juce::PopupMenu menu;
    pm.populatePopupMenu (menu, kPresetIdBase);

    if (pm.getNumPresets() == 0)
        menu.addItem (-1, "(No XML presets found)", false, false);

    menu.addSeparator();
    menu.addItem (kActionSaveAs,         "Save Preset As...");
    menu.addItem (kActionOpenFolder,     "Open Preset Folder");
    menu.addItem (kActionRescan,         "Rescan Presets");
    menu.addItem (kActionRestoreFactory, "Restore Factory Presets");

    juce::Component::SafePointer<BoomulatorAudioProcessorEditor> safeThis (this);
    auto options = juce::PopupMenu::Options()
        .withTargetComponent (&presetMenuBtn)
        .withMinimumWidth (std::max (200, presetMenuBtn.getWidth()));

    menu.showMenuAsync (options, [safeThis] (int result)
    {
        if (safeThis == nullptr || result <= 0)
            return;

        if (result >= kPresetIdBase)
        {
            safeThis->selectPreset (result - kPresetIdBase);
        }
        else if (result == kActionSaveAs)
        {
            safeThis->showSavePresetDialog();
        }
        else if (result == kActionOpenFolder)
        {
            safeThis->openPresetFolder();
        }
        else if (result == kActionRescan)
        {
            safeThis->audioProcessor.getPresetManager().rescan();
            safeThis->updatePresetLabel();
        }
        else if (result == kActionRestoreFactory)
        {
            safeThis->audioProcessor.getPresetManager().restoreFactoryPresets();
            safeThis->updatePresetLabel();
        }
    });
}

bool BoomulatorAudioProcessorEditor::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::spaceKey)
    {
        audioProcessor.triggerManualNote (36, 0.92f);
        return true;
    }
    return false;
}

void BoomulatorAudioProcessorEditor::timerCallback()
{
    visualizer.refreshFromProcessor();
    meter.refreshFromProcessor();

    // Periodically reap retired sample buffers on the message thread (every ~0.5 s)
    if (++reapTickCounter >= 15)
    {
        reapTickCounter = 0;
        audioProcessor.reapRetiredSamples();
    }

    const auto params = audioProcessor.readCurrentParams();

    // Only refresh BASE pitch readout when pitchEnd or snapToNote actually changed
    if (! hasInitUiCache || std::abs (params.pitchEnd - lastPitchEndForText) > 1.0e-4f
        || params.snapToNote != lastSnapForText)
    {
        lastPitchEndForText = params.pitchEnd;
        lastSnapForText     = params.snapToNote;
        pitchEndKnob.refreshValueText();
    }

    const bool procLocked = audioProcessor.isOutputLocked();
    if (outputLockBtn.getToggleState() != procLocked)
        outputLockBtn.setToggleState (procLocked, juce::dontSendNotification);

    // Handle completed MIDI Learn on message thread (real-time safe)
    const int learnedNote = audioProcessor.consumeLearnedMidiNote();
    if (learnedNote >= 0)
    {
        auto& apvts = audioProcessor.getAPVTS();
        if (auto* noteParam = apvts.getParameter (midiTriggerNote))
            noteParam->setValueNotifyingHost (noteParam->convertTo0to1 (static_cast<float> (learnedNote)));
        if (auto* modeParam = apvts.getParameter (midiNoteMode))
            modeParam->setValueNotifyingHost (1.0f);

        midiLearnBtn.setToggleState (false, juce::dontSendNotification);
        midiLearnBtn.setButtonText ("LEARN");
        content.repaint (detailCardRect);
    }
    else if (midiLearnBtn.getToggleState() && ! audioProcessor.isMidiLearnActive())
    {
        midiLearnBtn.setToggleState (false, juce::dontSendNotification);
        midiLearnBtn.setButtonText ("LEARN");
        if (activeTab == 5)
            content.repaint (detailCardRect);
    }

    // Dim Trigger Note box gently when All Notes mode is active (only touch alpha on change)
    const bool singleNote = (midiNoteModeBox.getSelectedItemIndex() == 1);
    if (! hasInitUiCache || singleNote != lastSingleNoteAlpha)
    {
        lastSingleNoteAlpha = singleNote;
        midiTriggerNoteBox.setAlpha (singleNote ? 1.0f : 0.52f);
    }

    // Live MIDI activity LED hold (only repaint Tab 5 on state change)
    const auto midiSnap = audioProcessor.getMidiMonitorSnapshot();
    if (midiSnap.sequence != lastMidiMonitorSeq)
    {
        lastMidiMonitorSeq = midiSnap.sequence;
        midiLedHoldFrames = 14;
        if (activeTab == 5)
            content.repaint (detailCardRect);
    }
    else if (midiLedHoldFrames > 0)
    {
        --midiLedHoldFrames;
        if (midiLedHoldFrames == 0 && activeTab == 5)
            content.repaint (detailCardRect);
    }

    // Update top-right detail header when Sample or Single-Note MIDI filter changes
    const int filterKey = singleNote ? (1000 + std::max (0, midiTriggerNoteBox.getSelectedItemIndex())) : 0;
    const auto smpName = audioProcessor.getLoadedSampleName();
    if (smpName != lastDisplayedSampleName || filterKey != lastDisplayedMidiFilterKey)
    {
        lastDisplayedSampleName = smpName;
        lastDisplayedMidiFilterKey = filterKey;
        content.repaint (detailCardRect.withHeight (34));
    }

    // Change-gated repaints for active detail tabs (0% idle UI CPU!)
    if (activeTab == 2)
    {
        driveCurve.refreshIfNeeded();
        if (! hasInitUiCache || params.driveType != lastDriveTabType)
        {
            lastDriveTabType = params.driveType;
            content.repaint (detailCardRect);
        }
    }
    else if (activeTab == 3)
    {
        sampleSlot.refreshIfNeeded();
    }
    else if (activeTab == 5)
    {
        if (! hasInitUiCache || params.keytrack != lastMidiTabKeytrack || singleNote != lastMidiTabSingle)
        {
            lastMidiTabKeytrack = params.keytrack;
            lastMidiTabSingle   = singleNote;
            content.repaint (detailCardRect);
        }
    }
    else if (activeTab == 6)
    {
        uint32_t h = 2166136261u;
        auto mix = [&h] (uint32_t v) noexcept { h ^= v; h *= 16777619u; };
        mix (static_cast<uint32_t> (params.clickLevel > 0.005f));
        mix (static_cast<uint32_t> (params.osc2Mix > 0.005f));
        mix (static_cast<uint32_t> (params.drive > 0.005f && params.driveMix > 0.005f));
        mix (static_cast<uint32_t> (params.driveType));
        mix (static_cast<uint32_t> (params.subLevel > 0.005f));
        mix (static_cast<uint32_t> (params.sampleLevel > 0.005f));
        mix (static_cast<uint32_t> (params.clickPreSat));
        mix (static_cast<uint32_t> (params.samplePreSat));
        mix (static_cast<uint32_t> (params.outputLimiter));
        mix (static_cast<uint32_t> (juce::roundToInt (params.pitchEnd * 10.0f)));
        mix (static_cast<uint32_t> (params.snapToNote));
        mix (static_cast<uint32_t> (params.keytrack));
        mix (static_cast<uint32_t> (params.phaseReset));
        mix (audioProcessor.getSampleGeneration());

        if (! hasInitUiCache || h != lastSignalTabHash)
        {
            lastSignalTabHash = h;
            content.repaint (detailCardRect);
        }
    }

    hasInitUiCache = true;
}

//==============================================================================
void BoomulatorAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (Palette::bgDark);
}

void BoomulatorAudioProcessorEditor::resized()
{
    const float sx = static_cast<float> (getWidth())  / static_cast<float> (kBaseWidth);
    const float sy = static_cast<float> (getHeight()) / static_cast<float> (kBaseHeight);
    content.setTransform (juce::AffineTransform::scale (sx, sy));
}
