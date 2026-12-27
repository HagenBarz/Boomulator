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
        g.fillRoundedRectangle (14.0f, 13.0f, 3.5f, 27.0f, 1.75f);

        const auto titleFont = juce::Font (juce::FontOptions (19.5f, juce::Font::bold));
        g.setFont (titleFont);
        const juce::String titleStr ("BOOMULATOR");
        const int titleW = juce::roundToInt (juce::GlyphArrangement::getStringWidth (titleFont, titleStr)) + 4;

        g.setColour (Palette::textPrimary);
        g.drawText (titleStr, 25, 9, titleW, 22, juce::Justification::centredLeft, false);

        g.setColour (Palette::accentBody.withAlpha (0.90f));
        g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
        g.drawText ("KICK DRUM SYNTHESIZER", 25 + titleW + 8, 13, 180, 17, juce::Justification::centredLeft, false);

        g.setColour (Palette::textSecondary.withAlpha (0.85f));
        g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
        g.drawText ("HABA THE JUT", 26, 31, 140, 12, juce::Justification::centredLeft, false);
    }

    // --- Dedicated Meter Card ---
    {
        const auto mf = owner.meterCardRect.toFloat();
        g.setColour (Palette::cardBg);
        g.fillRoundedRectangle (mf, 8.0f);
        g.setColour (Palette::cardBorder);
        g.drawRoundedRectangle (mf.reduced (0.5f), 8.0f, 1.0f);
    }

    // --- Core Sound Stage Cards (7-Col 1 CLICK | 2 PUNCH | 3 TAIL   +   2-Col DRIVE | MASTER) ---
    const int stageHeaderLineY = owner.generatorCardRect.getY() + 52;
    drawGeneratorStageCard (g, owner.generatorCardRect,  stageHeaderLineY);
    drawRightStageCard     (g, owner.rightStageCardRect, stageHeaderLineY);

    // Subtle horizontal separator between Hero row and Compact row inside both Core cards
    const int sepY = stageHeaderLineY + 114;
    g.setColour (Palette::cardBorder.withAlpha (0.35f));
    g.drawHorizontalLine (sepY, static_cast<float> (owner.generatorCardRect.getX() + 12),  static_cast<float> (owner.generatorCardRect.getRight() - 12));
    g.drawHorizontalLine (sepY, static_cast<float> (owner.rightStageCardRect.getX() + 12), static_cast<float> (owner.rightStageCardRect.getRight() - 12));

    // --- Tabbed Detail Bay Card ---
    {
        const auto df = owner.detailCardRect.toFloat();
        g.setColour (Palette::cardBg);
        g.fillRoundedRectangle (df, 8.0f);
        g.setColour (Palette::cardBorder);
        g.drawRoundedRectangle (df.reduced (0.5f), 8.0f, 1.0f);

        const int tabBarBottom = owner.detailCardRect.getY() + 34;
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
                rightBadge += "   |   ";
            rightBadge += "SAMPLE: " + sampleName;
        }

        if (rightBadge.isNotEmpty())
        {
            g.setColour (sampleName.isNotEmpty() ? Palette::accentSample.withAlpha (0.90f)
                                                 : Palette::accentBody.withAlpha (0.90f));
            g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
            g.drawText (rightBadge,
                        owner.detailCardRect.getX() + 585, owner.detailCardRect.getY() + 6,
                        owner.detailCardRect.getWidth() - 599, 22,
                        juce::Justification::centredRight, true);
        }

        const int contentTop    = tabBarBottom + 8;
        const int contentBottom = owner.detailCardRect.getBottom() - 10;

        auto drawSubHeader = [&] (int x, int w, const juce::String& label, juce::Colour accent)
        {
            g.setColour (accent.withAlpha (0.90f));
            g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
            g.drawText (label, x, contentTop, w, 14, juce::Justification::centredLeft, false);
        };

        auto drawVertSep = [&] (int x)
        {
            g.setColour (Palette::cardBorder.withAlpha (0.55f));
            g.drawVerticalLine (x, static_cast<float> (contentTop), static_cast<float> (contentBottom));
        };

        if (owner.activeTab == 0) // FILTER
        {
            const int fltLeft = owner.detailCardRect.getCentreX() - 360;
            drawSubHeader (fltLeft, 100, "PUNCH FILTER", Palette::accentFilter);
            g.setColour (Palette::textDim.brighter (0.18f));
            g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
            g.drawText ("PRE-DRIVE", fltLeft + 92, contentTop, 100, 14, juce::Justification::centredLeft, false);
        }
        else if (owner.activeTab == 1) // CLICK
        {
            const int clickLeft = owner.detailCardRect.getCentreX() - 280;
            drawSubHeader (clickLeft, 160, "CLICK TRANSIENT SHAPER", Palette::accentClick);
        }
        else if (owner.activeTab == 2) // SAMPLE
        {
            const int smpLeft = owner.detailCardRect.getX() + 16;
            drawSubHeader (smpLeft, 140, "SAMPLE LAYER", Palette::accentSample);
            drawVertSep (smpLeft + 344);
            drawSubHeader (smpLeft + 358, 200, "SAMPLE CONTROLS", Palette::accentSample);
        }
        else if (owner.activeTab == 3) // DYNAMICS
        {
            const int dynLeft = owner.detailCardRect.getCentreX() - 320;
            drawSubHeader (dynLeft, 200, "VELOCITY RESPONSE", Palette::accentSample);
            drawVertSep (dynLeft + 440);
            drawSubHeader (dynLeft + 460, 180, "HUMANIZE", Palette::accentBody);
        }
        else if (owner.activeTab == 4) // MIDI
        {
            const int leftX = owner.detailCardRect.getX() + 18;
            const int trackX = leftX + 458;
            const int monX   = trackX + 206;
            const int monW   = owner.detailCardRect.getRight() - monX - 18;

            drawSubHeader (leftX,  220, "MIDI TRIGGER FILTER", Palette::accentBody);
            drawVertSep (trackX - 12);
            drawSubHeader (trackX, 180, "PITCH TRACKING", Palette::accentAmp);
            drawVertSep (monX - 12);
            drawSubHeader (monX,   monW, "MIDI MONITOR", Palette::accentMaster);

            // Micro-labels above Trigger Filter controls
            g.setFont (juce::Font (juce::FontOptions (9.2f, juce::Font::bold)));
            g.setColour (Palette::textSecondary);
            const int lblY = contentTop + 20;
            g.drawText ("NOTE MODE",    leftX,       lblY, 126, 13, juce::Justification::centredLeft, false);
            g.drawText ("TRIGGER NOTE", leftX + 134, lblY, 110, 13, juce::Justification::centredLeft, false);
            g.drawText ("CHANNEL",      leftX + 340, lblY, 92,  13, juce::Justification::centredLeft, false);

            g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::plain)));
            g.setColour (Palette::textDim.brighter (0.2f));
            g.drawText ("MIDI filter settings stay intact when switching presets.",
                        leftX, contentTop + 72, 430, 16, juce::Justification::centredLeft, false);

            // Pitch Tracking helper text
            const bool singleMode = (owner.midiNoteModeBox.getSelectedItemIndex() == 1);
            if (params.keytrack && singleMode)
            {
                g.setColour (Palette::accentClick.withAlpha (0.9f));
                g.drawText ("Single Note filter active: only trigger note sounds.",
                            trackX, contentTop + 68, 188, 28, juce::Justification::topLeft, true);
            }
            else
            {
                g.setColour (Palette::textDim.brighter (0.2f));
                g.drawText ("Play kick chromatically via MIDI notes (808 basslines).",
                            trackX, contentTop + 68, 188, 28, juce::Justification::topLeft, true);
            }

            // Live MIDI Monitor box
            const auto monBox = juce::Rectangle<int> (monX, contentTop + 22, monW, 68);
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
            g.fillEllipse (static_cast<float> (monBox.getX() + 14),
                           static_cast<float> (monBox.getY() + 16), 9.0f, 9.0f);

            auto mr = monBox.reduced (12, 10).withTrimmedLeft (20);
            if (learning)
            {
                g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
                g.setColour (Palette::accentBody);
                g.drawText ("PRESS ANY MIDI KEY TO LEARN...", mr.removeFromTop (22), juce::Justification::centredLeft, true);
                g.setFont (juce::Font (juce::FontOptions (9.8f, juce::Font::plain)));
                g.setColour (Palette::textSecondary);
                g.drawText ("Next incoming Note-On sets Trigger Note & Single Note mode.", mr, juce::Justification::centredLeft, true);
            }
            else if (snap.note >= 0)
            {
                g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
                g.setColour (Palette::textPrimary);
                const juce::String noteLine = midiNoteToDisplayString (snap.note)
                                            + "   |   Ch " + juce::String (snap.channel)
                                            + "   |   Vel " + juce::String (snap.velocity);
                g.drawText (noteLine, mr.removeFromTop (24), juce::Justification::centredLeft, true);

                g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
                g.setColour (snap.triggered ? Palette::accentFilter : Palette::accentSat);
                g.drawText (snap.triggered ? "TRIGGERED" : "FILTERED OUT",
                            mr.removeFromTop (18), juce::Justification::centredLeft, false);
            }
            else
            {
                g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::plain)));
                g.setColour (Palette::textSecondary);
                g.drawText ("Waiting for MIDI Note-On...", mr.removeFromTop (24), juce::Justification::centredLeft, false);
                g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::plain)));
                g.setColour (Palette::textDim.brighter (0.15f));
                g.drawText ("Play your MIDI keyboard or DAW drum track.", mr, juce::Justification::centredLeft, false);
            }
        }
        else // Tab 5: SIGNAL (Live Block Diagram + Tuning Info)
        {
            const auto area = juce::Rectangle<int> (owner.detailCardRect.getX() + 18, contentTop,
                                                    owner.detailCardRect.getWidth() - 36,
                                                    contentBottom - contentTop);

            drawSubHeader (area.getX(), 200, "LIVE SIGNAL FLOW", Palette::accentMaster);

            // Draw clean vector block diagram
            const int row1Y = contentTop + 22;
            const int row2Y = contentTop + 62;
            const int boxH  = 28;

            auto drawNode = [&] (int x, int y, int w, const juce::String& label, juce::Colour accent, bool active)
            {
                const auto r = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                                       static_cast<float> (w), static_cast<float> (boxH));
                g.setColour (active ? accent.withAlpha (0.14f) : Palette::cardBgDeep);
                g.fillRoundedRectangle (r, 5.0f);
                g.setColour (active ? accent.withAlpha (0.80f) : Palette::cardBorder);
                g.drawRoundedRectangle (r, 5.0f, 1.1f);
                g.setColour (active ? Palette::textPrimary : Palette::textDim);
                g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
                g.drawText (label, r.toNearestInt(), juce::Justification::centred, false);
            };

            auto drawArrow = [&] (float x1, float y1, float x2, float y2, juce::Colour col)
            {
                g.setColour (col);
                g.drawLine (x1, y1, x2 - 4.0f, y2, 1.4f);
                juce::Path head;
                head.addTriangle (x2, y2, x2 - 6.0f, y2 - 3.5f, x2 - 6.0f, y2 + 3.5f);
                g.fillPath (head);
            };

            const int bx = area.getX();
            const int mid1 = row1Y + boxH / 2;

            const bool hasClick  = (params.clickLevel > 0.005f);
            const bool hasOsc2   = (params.osc2Mix > 0.005f);
            const bool hasDrive  = (params.drive > 0.005f && params.driveMix > 0.005f);
            const bool hasTail   = (params.subLevel > 0.005f);
            const bool hasSample = sampleName.isNotEmpty() && (params.sampleLevel > 0.005f);

            // Row 1: [2 PUNCH + OSC2] -> [FILTER] -> [DRIVE] -> [SUM + 3 TAIL] -> [MONO / MASTER]
            const int xPunch  = bx;          const int wPunch  = 168;
            const int xFilter = bx + 194;    const int wFilter = 112;
            const int xDrive  = bx + 332;    const int wDrive  = 130;
            const int xSum    = bx + 488;    const int wSum    = 148;
            const int xMaster = bx + 662;    const int wMaster = 158;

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
                      "MONO + MASTER (" + juce::String (limNames[std::clamp (params.outputLimiter, 0, 2)]) + ")",
                      Palette::accentMaster, true);

            // Row 2: [1 CLICK (Pre/Post Drive)] and [SAMPLE (Pre/Post Drive)] + [3 TAIL]
            const int xClk = bx;       const int wClk = 168;
            const int xSmp = bx + 194; const int wSmp = 168;
            const int xTl  = bx + 488; const int wTl  = 148;

            drawNode (xClk, row2Y, wClk,
                      params.clickPreSat ? "1 CLICK (PRE-DRIVE)" : "1 CLICK (POST-DRIVE)",
                      Palette::accentClick, hasClick);

            drawNode (xSmp, row2Y, wSmp,
                      params.samplePreSat ? "SAMPLE (PRE-DRIVE)" : "SAMPLE (POST-DRIVE)",
                      Palette::accentSample, hasSample);

            drawNode (xTl, row2Y, wTl, "3 CLEAN TAIL", Palette::accentSub, hasTail);

            // Routing lines from Row 2 up into Row 1 (Drive or Mix+Tail)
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
                up.addTriangle (tx, ty, tx - 3.5f, ty + 5.5f, tx + 3.5f, ty + 5.5f);
                g.fillPath (up);
            };

            routeUp (xClk + wClk / 2, params.clickPreSat  ? (xDrive + 26) : (xSum + 24),
                     hasClick ? Palette::accentClick.withAlpha (0.8f) : Palette::cardBorder);
            routeUp (xSmp + wSmp / 2, params.samplePreSat ? (xDrive + wDrive - 26) : (xSum + wSum - 24),
                     hasSample ? Palette::accentSample.withAlpha (0.8f) : Palette::cardBorder);
            routeUp (xTl + wTl / 2, xSum + wSum / 2,
                     hasTail ? Palette::accentSub.withAlpha (0.85f) : Palette::cardBorder);

            // Right tuning summary panel inside Signal tab
            const auto tuneBox = juce::Rectangle<int> (xMaster + wMaster + 16, row1Y,
                                                       area.getRight() - (xMaster + wMaster + 16),
                                                       (row2Y + boxH) - row1Y);
            g.setColour (Palette::cardBgDeep);
            g.fillRoundedRectangle (tuneBox.toFloat(), 5.0f);
            g.setColour (Palette::cardBorder.withAlpha (0.8f));
            g.drawRoundedRectangle (tuneBox.toFloat(), 5.0f, 1.0f);

            const float effEnd = params.snapToNote ? snapFrequencyToMidiNote (params.pitchEnd) : params.pitchEnd;
            auto tr = tuneBox.reduced (8, 5);
            g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
            g.setColour (Palette::accentBody);
            g.drawText (frequencyToNoteName (effEnd) + "  (" + juce::String (effEnd, 1) + " Hz)",
                        tr.removeFromTop (18), juce::Justification::centredLeft, true);

            g.setFont (juce::Font (juce::FontOptions (9.6f, juce::Font::plain)));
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
    const int contentW = getWidth() - 2 * padX; // 1012

    // --- Band 1: Header Bar (y = 10 .. 46) ---
    {
        auto hdr = juce::Rectangle<int> (padX + 360, 14, contentW - 360, 28);

        owner.triggerBtn.setBounds (hdr.removeFromRight (80));
        hdr.removeFromRight (10);

        owner.copyABBtn.setBounds (hdr.removeFromRight (38));
        hdr.removeFromRight (3);
        owner.slotBBtn.setBounds (hdr.removeFromRight (26));
        hdr.removeFromRight (3);
        owner.slotABtn.setBounds (hdr.removeFromRight (26));
        hdr.removeFromRight (14);

        // External XML Preset Bar: < [Preset Selector ▼] > [SAVE]
        owner.savePresetBtn.setBounds (hdr.removeFromRight (48));
        hdr.removeFromRight (4);
        owner.nextPresetBtn.setBounds (hdr.removeFromRight (24));
        hdr.removeFromRight (3);
        owner.presetMenuBtn.setBounds (hdr.removeFromRight (224));
        hdr.removeFromRight (3);
        owner.prevPresetBtn.setBounds (hdr.removeFromRight (24));
    }

    // --- Band 2: Visualizer + Dedicated Stereo Meter (y = 54 .. 198) ---
    {
        const int y = 54;
        const int h = 144;
        const int meterW = 76;
        const int visW = contentW - meterW - gap;

        owner.visualizer.setBounds (padX, y, visW, h);
        owner.meterCardRect = juce::Rectangle<int> (padX + visW + gap, y, meterW, h);
        owner.meter.setBounds (owner.meterCardRect.reduced (6, 6));
    }

    // --- Band 3: Core Sound Stage (y = 208 .. 456, h = 248) ---
    // Left 3-Phase Generator Card: 7 cols (768 px -> 108 px/col)
    // Right Drive & Master Card:   2 cols (234 px -> 111 px/col)
    {
        const int y = 208;
        const int h = 248;
        const int genW   = 768;
        const int rightW = contentW - genW - gap; // 234

        owner.generatorCardRect  = juce::Rectangle<int> (padX, y, genW, h);
        owner.rightStageCardRect = juce::Rectangle<int> (owner.generatorCardRect.getRight() + gap, y, rightW, h);

        const int ctrlRowY = y + 25;
        const int ctrlRowH = 21;
        const int heroY    = y + 56;
        const int heroH    = 108;
        const int subY     = y + 172;
        const int subH     = 70;

        // Left Unified 3-Phase Generator (7 equal columns: 108 px each)
        {
            const int innerX = owner.generatorCardRect.getX() + 6;
            const float colW = static_cast<float> (owner.generatorCardRect.getWidth() - 12) / 7.0f;

            auto colRect = [&] (int col, int rowY, int rowH)
            {
                const int cx = innerX + juce::roundToInt (static_cast<float> (col) * colW);
                const int cw = juce::roundToInt (colW);
                return juce::Rectangle<int> (cx, rowY, cw, rowH);
            };

            // Col 0: 1 CLICK
            owner.clickTypeBox.setBounds   (colRect (0, ctrlRowY, ctrlRowH).reduced (4, 0));
            owner.clickLevelKnob.setBounds (colRect (0, heroY, heroH));
            owner.clickDecayKnob.setBounds (colRect (0, subY,  subH));

            // Cols 1 & 2: 2 PUNCH · PITCH (cleanly just SNAP & PHASE RESET; Keytrack lives in MIDI tab)
            {
                const int px = innerX + juce::roundToInt (colW) + 6;
                const int availW = juce::roundToInt (colW * 2.0f) - 12;
                const int bGap = 8;
                const int wSnap  = (availW - bGap) / 2 - 6;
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

        // Right Stage: DRIVE | MASTER (2 equal columns: 111 px each)
        {
            const int innerX = owner.rightStageCardRect.getX() + 6;
            const float colW = static_cast<float> (owner.rightStageCardRect.getWidth() - 12) / 2.0f;

            auto colRect = [&] (int col, int rowY, int rowH)
            {
                const int cx = innerX + juce::roundToInt (static_cast<float> (col) * colW);
                const int cw = juce::roundToInt (colW);
                return juce::Rectangle<int> (cx, rowY, cw, rowH);
            };

            owner.driveTypeBox.setBounds    (colRect (0, ctrlRowY, ctrlRowH).reduced (5, 0));
            owner.limiterBox.setBounds      (colRect (1, ctrlRowY, ctrlRowH).reduced (5, 0));
            owner.outputLockBtn.setBounds   (owner.rightStageCardRect.getRight() - 28,
                                             owner.rightStageCardRect.getY() + 4, 20, 18);

            owner.driveTandemKnob.setBounds (colRect (0, heroY, heroH));
            owner.satLpKnob.setBounds       (colRect (0, subY,  subH));

            owner.outputGainKnob.setBounds  (colRect (1, heroY, heroH));
            owner.monoFreqKnob.setBounds    (colRect (1, subY,  subH));
        }
    }

    // --- Band 4: 6-Tab Detail Bay (y = 466 .. 636, h = 170) ---
    {
        owner.detailCardRect = juce::Rectangle<int> (padX, 466, contentW, 170);

        int tx = owner.detailCardRect.getX() + 10;
        const int ty = owner.detailCardRect.getY() + 6;
        owner.tabFilterBtn.setBounds   (tx, ty, 88,  22); tx += 94;
        owner.tabClickBtn.setBounds    (tx, ty, 84,  22); tx += 90;
        owner.tabSampleBtn.setBounds   (tx, ty, 88,  22); tx += 94;
        owner.tabDynamicsBtn.setBounds (tx, ty, 98,  22); tx += 104;
        owner.tabMidiBtn.setBounds     (tx, ty, 76,  22); tx += 82;
        owner.tabSignalBtn.setBounds   (tx, ty, 84,  22);

        const int contentTop = owner.detailCardRect.getY() + 58;
        const int contentH   = owner.detailCardRect.getBottom() - contentTop - 8;

        // Tab 0: FILTER (5 generously spaced centered Medium knobs)
        {
            const int fltLeft = owner.detailCardRect.getCentreX() - 360;
            const int fkW = 144;
            owner.lpCutKnob.setBounds      (fltLeft + 0 * fkW, contentTop + 4, fkW, contentH - 4);
            owner.lpResoKnob.setBounds     (fltLeft + 1 * fkW, contentTop + 4, fkW, contentH - 4);
            owner.hpCutKnob.setBounds      (fltLeft + 2 * fkW, contentTop + 4, fkW, contentH - 4);
            owner.filtEnvAmtKnob.setBounds (fltLeft + 3 * fkW, contentTop + 4, fkW, contentH - 4);
            owner.filtEnvDecKnob.setBounds (fltLeft + 4 * fkW, contentTop + 4, fkW, contentH - 4);
        }

        // Tab 1: CLICK (dedicated centered shaper: Pre-Drive + 3 roomy knobs)
        {
            const int clickLeft = owner.detailCardRect.getCentreX() - 280;
            owner.clickPreSatBtn.setBounds (clickLeft, contentTop + 34, 108, 28);

            const int ckX = clickLeft + 132;
            const int ckW = 142;
            owner.clickFreqKnob.setBounds   (ckX + 0 * ckW, contentTop + 4, ckW, contentH - 4);
            owner.clickFilterKnob.setBounds (ckX + 1 * ckW, contentTop + 4, ckW, contentH - 4);
            owner.clickPosKnob.setBounds    (ckX + 2 * ckW, contentTop + 4, ckW, contentH - 4);
        }

        // Tab 2: SAMPLE (large Waveform Slot with Start/Length window + 5 spacious knobs)
        {
            const int smpLeft = owner.detailCardRect.getX() + 16;
            owner.samplePreSatBtn.setBounds (smpLeft + 240, owner.detailCardRect.getY() + 40, 92, 18);
            owner.sampleSlot.setBounds      (smpLeft, contentTop + 6, 332, contentH - 10);

            const int skX = smpLeft + 356;
            const int skW = (owner.detailCardRect.getRight() - skX - 16) / 5;
            owner.sampleLvlKnob.setBounds   (skX + 0 * skW, contentTop + 4, skW, contentH - 4);
            owner.sampleStartKnob.setBounds (skX + 1 * skW, contentTop + 4, skW, contentH - 4);
            owner.sampleLenKnob.setBounds   (skX + 2 * skW, contentTop + 4, skW, contentH - 4);
            owner.sampleDecKnob.setBounds   (skX + 3 * skW, contentTop + 4, skW, contentH - 4);
            owner.samplePtcKnob.setBounds   (skX + 4 * skW, contentTop + 4, skW, contentH - 4);
        }

        // Tab 3: DYNAMICS (centered Velocity Response + Humanize)
        {
            const int dynLeft = owner.detailCardRect.getCentreX() - 320;
            const int vkW = 140;
            owner.velLevelKnob.setBounds (dynLeft + 0 * vkW, contentTop + 4, vkW, contentH - 4);
            owner.velPitchKnob.setBounds (dynLeft + 1 * vkW, contentTop + 4, vkW, contentH - 4);
            owner.velClickKnob.setBounds (dynLeft + 2 * vkW, contentTop + 4, vkW, contentH - 4);

            owner.humanizeKnob.setBounds (dynLeft + 470, contentTop + 4, 150, contentH - 4);
        }

        // Tab 4: MIDI (Trigger Filter + Keytrack + Live Monitor)
        {
            const int leftX = owner.detailCardRect.getX() + 18;
            const int rowY  = owner.detailCardRect.getY() + 78;
            const int ctrlH = 26;

            owner.midiNoteModeBox.setBounds    (leftX,       rowY, 126, ctrlH);
            owner.midiTriggerNoteBox.setBounds (leftX + 134, rowY, 110, ctrlH);
            owner.midiLearnBtn.setBounds       (leftX + 250, rowY, 82,  ctrlH);
            owner.midiChannelBox.setBounds     (leftX + 340, rowY, 92,  ctrlH);

            const int trackX = leftX + 458;
            owner.keytrackBtn.setBounds        (trackX,      rowY, 156, ctrlH);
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
    slotABtn.onClick = [this] { audioProcessor.setActiveABSlot (0); updateABButtons(); };
    slotBBtn.onClick = [this] { audioProcessor.setActiveABSlot (1); updateABButtons(); };
    copyABBtn.onClick = [this] { audioProcessor.copyActiveSlotToOther(); };

    triggerBtn.setColour (juce::TextButton::buttonColourId, Palette::accentBody);
    triggerBtn.setColour (juce::TextButton::textColourOffId, Palette::bgDark);
    triggerBtn.onClick = [this] { audioProcessor.triggerManualNote (36, 0.92f); };

    content.addAndMakeVisible (prevPresetBtn);
    content.addAndMakeVisible (presetMenuBtn);
    content.addAndMakeVisible (nextPresetBtn);
    content.addAndMakeVisible (savePresetBtn);
    content.addAndMakeVisible (slotABtn);
    content.addAndMakeVisible (slotBBtn);
    content.addAndMakeVisible (copyABBtn);
    content.addAndMakeVisible (triggerBtn);

    // --- Band 2: Visualizer & Meter ---
    content.addAndMakeVisible (visualizer);
    content.addAndMakeVisible (meter);

    // --- Band 3: Unified 3-Phase Kick Generator (1 CLICK | 2 PUNCH | 3 TAIL) ---
    clickTypeBox.addItemList ({ "Noise Burst", "Sine Ping", "Hybrid" }, 1);
    clickTypeBox.setTooltip ("Transient Click generator mode");
    clickTypeAtt = std::make_unique<ComboAttachment> (apvts, clickType, clickTypeBox);
    clickLevelKnob.attach (apvts, clickLevel);
    clickDecayKnob.attach (apvts, clickDecay);

    pitchStartKnob.attach (apvts, pitchStart);
    pitchEndKnob.attach (apvts, pitchEnd);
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

    configureToggle (snapToNoteBtn, Palette::accentBody, 9.2f);
    configureToggle (keytrackBtn,   Palette::accentAmp,  10.0f);
    configureToggle (phaseResetBtn, Palette::accentBody, 9.2f);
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

    // --- Band 3: Right Stage (DRIVE | MASTER) ---
    driveTypeBox.addItemList ({ "Soft Clip", "Tube", "Tape", "Hard Clip" }, 1);
    driveTypeBox.setTooltip ("Saturation waveshaping mode");
    driveTypeAtt = std::make_unique<ComboAttachment> (apvts, driveType, driveTypeBox);
    driveTandemKnob.attach (apvts, drive, driveMix);
    satLpKnob.attach (apvts, satLowpass);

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
    monoFreqKnob.attach (apvts, monoFreq);

    content.addAndMakeVisible (driveTypeBox);
    content.addAndMakeVisible (driveTandemKnob);
    content.addAndMakeVisible (satLpKnob);
    content.addAndMakeVisible (limiterBox);
    content.addAndMakeVisible (outputLockBtn);
    content.addAndMakeVisible (outputGainKnob);
    content.addAndMakeVisible (monoFreqKnob);

    // --- Band 4: 6 Detail Tabs ---
    auto styleTab = [] (juce::TextButton& btn, juce::Colour accent)
    {
        btn.setClickingTogglesState (false);
        btn.setColour (juce::TextButton::buttonOnColourId, accent);
        btn.setColour (juce::TextButton::textColourOnId, Palette::bgDark);
        btn.getProperties().set ("fontSize", 10.2f);
    };
    styleTab (tabFilterBtn,   Palette::accentFilter);
    styleTab (tabClickBtn,    Palette::accentClick);
    styleTab (tabSampleBtn,   Palette::accentSample);
    styleTab (tabDynamicsBtn, Palette::accentBody);
    styleTab (tabMidiBtn,     Palette::accentAmp);
    styleTab (tabSignalBtn,   Palette::accentMaster);

    tabFilterBtn.onClick   = [this] { setActiveTab (0); };
    tabClickBtn.onClick    = [this] { setActiveTab (1); };
    tabSampleBtn.onClick   = [this] { setActiveTab (2); };
    tabDynamicsBtn.onClick = [this] { setActiveTab (3); };
    tabMidiBtn.onClick     = [this] { setActiveTab (4); };
    tabSignalBtn.onClick   = [this] { setActiveTab (5); };

    content.addAndMakeVisible (tabFilterBtn);
    content.addAndMakeVisible (tabClickBtn);
    content.addAndMakeVisible (tabSampleBtn);
    content.addAndMakeVisible (tabDynamicsBtn);
    content.addAndMakeVisible (tabMidiBtn);
    content.addAndMakeVisible (tabSignalBtn);

    // Tab 0: Filter
    lpCutKnob.attach      (apvts, lpCutoff);
    lpResoKnob.attach     (apvts, lpReso);
    hpCutKnob.attach      (apvts, hpCutoff);
    filtEnvAmtKnob.attach (apvts, filterEnvAmt);
    filtEnvDecKnob.attach (apvts, filterEnvDec);

    content.addChildComponent (lpCutKnob);
    content.addChildComponent (lpResoKnob);
    content.addChildComponent (hpCutKnob);
    content.addChildComponent (filtEnvAmtKnob);
    content.addChildComponent (filtEnvDecKnob);

    // Tab 1: Click Shaper
    configureToggle (clickPreSatBtn, Palette::accentClick, 9.8f);
    clickPreSatBtn.setTooltip ("Route Click through Drive stage (ON) or mix clean post-drive (OFF)");
    clickPreSatAtt = std::make_unique<ButtonAttachment> (apvts, clickPreSat, clickPreSatBtn);

    clickFreqKnob.attach (apvts, clickFreq);
    clickFilterKnob.attach (apvts, clickFilter);
    clickPosKnob.attach (apvts, clickPosition);

    content.addChildComponent (clickPreSatBtn);
    content.addChildComponent (clickFreqKnob);
    content.addChildComponent (clickFilterKnob);
    content.addChildComponent (clickPosKnob);

    // Tab 2: Sample Layer
    configureToggle (samplePreSatBtn, Palette::accentSample, 9.2f);
    samplePreSatBtn.setTooltip ("Route Sample Layer through Drive stage (ON) or mix clean post-drive (OFF)");
    samplePreSatAtt = std::make_unique<ButtonAttachment> (apvts, samplePreSat, samplePreSatBtn);

    sampleLvlKnob.attach   (apvts, sampleLevel);
    sampleStartKnob.attach (apvts, sampleStart);
    sampleLenKnob.attach   (apvts, sampleLength);
    sampleDecKnob.attach   (apvts, sampleDecay);
    samplePtcKnob.attach   (apvts, samplePitch);

    content.addChildComponent (sampleSlot);
    content.addChildComponent (samplePreSatBtn);
    content.addChildComponent (sampleLvlKnob);
    content.addChildComponent (sampleStartKnob);
    content.addChildComponent (sampleLenKnob);
    content.addChildComponent (sampleDecKnob);
    content.addChildComponent (samplePtcKnob);

    // Tab 3: Dynamics
    velLevelKnob.attach (apvts, velToLevel);
    velPitchKnob.attach (apvts, velToPitch);
    velClickKnob.attach (apvts, velToClick);
    humanizeKnob.attach (apvts, humanize);

    content.addChildComponent (velLevelKnob);
    content.addChildComponent (velPitchKnob);
    content.addChildComponent (velClickKnob);
    content.addChildComponent (humanizeKnob);

    // Tab 4: MIDI
    midiNoteModeBox.addItemList ({ "All Notes", "Single Note" }, 1);
    midiNoteModeBox.setTooltip ("Trigger on any incoming MIDI note, or restrict to one specific Trigger Note");
    midiNoteModeAtt = std::make_unique<ComboAttachment> (apvts, midiNoteMode, midiNoteModeBox);

    for (int n = 0; n <= 127; ++n)
        midiTriggerNoteBox.addItem (midiNoteToDisplayString (n), n + 1);
    midiTriggerNoteBox.setTooltip ("MIDI note that triggers Boomulator when Single Note mode is selected");
    midiTriggerNoteAtt = std::make_unique<ComboAttachment> (apvts, midiTriggerNote, midiTriggerNoteBox);

    configureToggle (midiLearnBtn, Palette::accentBody, 9.8f);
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
    setResizeLimits (832, 518, 2080, 1296);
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
    activeTab = juce::jlimit (0, 5, tabIndex);

    tabFilterBtn.setToggleState   (activeTab == 0, juce::dontSendNotification);
    tabClickBtn.setToggleState    (activeTab == 1, juce::dontSendNotification);
    tabSampleBtn.setToggleState   (activeTab == 2, juce::dontSendNotification);
    tabDynamicsBtn.setToggleState (activeTab == 3, juce::dontSendNotification);
    tabMidiBtn.setToggleState     (activeTab == 4, juce::dontSendNotification);
    tabSignalBtn.setToggleState   (activeTab == 5, juce::dontSendNotification);

    const bool t0 = (activeTab == 0);
    lpCutKnob.setVisible (t0);
    lpResoKnob.setVisible (t0);
    hpCutKnob.setVisible (t0);
    filtEnvAmtKnob.setVisible (t0);
    filtEnvDecKnob.setVisible (t0);

    const bool t1 = (activeTab == 1);
    clickPreSatBtn.setVisible (t1);
    clickFreqKnob.setVisible (t1);
    clickFilterKnob.setVisible (t1);
    clickPosKnob.setVisible (t1);

    const bool t2 = (activeTab == 2);
    sampleSlot.setVisible (t2);
    samplePreSatBtn.setVisible (t2);
    sampleLvlKnob.setVisible (t2);
    sampleStartKnob.setVisible (t2);
    sampleLenKnob.setVisible (t2);
    sampleDecKnob.setVisible (t2);
    samplePtcKnob.setVisible (t2);

    const bool t3 = (activeTab == 3);
    velLevelKnob.setVisible (t3);
    velPitchKnob.setVisible (t3);
    velClickKnob.setVisible (t3);
    humanizeKnob.setVisible (t3);

    const bool t4 = (activeTab == 4);
    midiNoteModeBox.setVisible (t4);
    midiTriggerNoteBox.setVisible (t4);
    midiLearnBtn.setVisible (t4);
    midiChannelBox.setVisible (t4);
    keytrackBtn.setVisible (t4);

    content.repaint (detailCardRect);
}

void BoomulatorAudioProcessorEditor::updateABButtons()
{
    const int active = audioProcessor.getActiveABSlot();
    slotABtn.setToggleState (active == 0, juce::dontSendNotification);
    slotBBtn.setToggleState (active == 1, juce::dontSendNotification);
    copyABBtn.setButtonText (active == 0 ? "A>B" : "B>A");
}

void BoomulatorAudioProcessorEditor::updatePresetLabel()
{
    presetMenuBtn.setButtonText (audioProcessor.getPresetManager().getCurrentPresetName());
}

void BoomulatorAudioProcessorEditor::selectPreset (int index)
{
    audioProcessor.loadPresetByIndex (index);
    updatePresetLabel();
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
            modeParam->setValueNotifyingHost (1.0f); // Switch to Single Note automatically

        midiLearnBtn.setToggleState (false, juce::dontSendNotification);
        midiLearnBtn.setButtonText ("LEARN");
        content.repaint (detailCardRect);
    }
    else if (midiLearnBtn.getToggleState() && ! audioProcessor.isMidiLearnActive())
    {
        midiLearnBtn.setToggleState (false, juce::dontSendNotification);
        midiLearnBtn.setButtonText ("LEARN");
        if (activeTab == 4)
            content.repaint (detailCardRect);
    }

    // Dim Trigger Note box gently when All Notes mode is active (only touch alpha on change)
    const bool singleNote = (midiNoteModeBox.getSelectedItemIndex() == 1);
    if (! hasInitUiCache || singleNote != lastSingleNoteAlpha)
    {
        lastSingleNoteAlpha = singleNote;
        midiTriggerNoteBox.setAlpha (singleNote ? 1.0f : 0.52f);
    }

    // Live MIDI activity LED hold (only repaint Tab 4 on state change)
    const auto midiSnap = audioProcessor.getMidiMonitorSnapshot();
    if (midiSnap.sequence != lastMidiMonitorSeq)
    {
        lastMidiMonitorSeq = midiSnap.sequence;
        midiLedHoldFrames = 14;
        if (activeTab == 4)
            content.repaint (detailCardRect);
    }
    else if (midiLedHoldFrames > 0)
    {
        --midiLedHoldFrames;
        if (midiLedHoldFrames == 0 && activeTab == 4)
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
        sampleSlot.refreshIfNeeded();
    }
    else if (activeTab == 4)
    {
        if (! hasInitUiCache || params.keytrack != lastMidiTabKeytrack || singleNote != lastMidiTabSingle)
        {
            lastMidiTabKeytrack = params.keytrack;
            lastMidiTabSingle   = singleNote;
            content.repaint (detailCardRect);
        }
    }
    else if (activeTab == 5)
    {
        // Compact FNV-1a hash of the exact fields drawn on the SIGNAL flow diagram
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
