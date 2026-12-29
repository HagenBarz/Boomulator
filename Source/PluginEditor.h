/*
  ==============================================================================

    Boomulator - PluginEditor.h
    Compact Proportional-Scaling Studio UI (920 x 602):
      - Top Band: Compact Waveform Display | MASTER (Limiter, Lock, Output, Mono) | Stereo Meter
      - Core Stage (Full Width, 7 cols):
          1 CLICK | 2 PUNCH (PITCH 2x2 · AMP 2x2 · OSC 2) | 3 TAIL
      - Bottom 7-Tab Detail Bay:
          DRIVE | FILTER | CLICK | SAMPLE | DYNAMICS | MIDI | SIGNAL
      - External XML Preset Manager bar

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/LookAndFeel.h"
#include "UI/VisualizerComponent.h"
#include "UI/MeterComponent.h"
#include "UI/SampleSlotComponent.h"
#include "UI/DriveCurveComponent.h"
#include <memory>

class BoomulatorAudioProcessorEditor  : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    static constexpr int kBaseWidth  = 920;
    static constexpr int kBaseHeight = 616;

    explicit BoomulatorAudioProcessorEditor (BoomulatorAudioProcessor&);
    ~BoomulatorAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress& key) override;

private:
    struct ScaledContentView : public juce::Component
    {
        explicit ScaledContentView (BoomulatorAudioProcessorEditor& ownerRef);
        void paint (juce::Graphics& g) override;
        void resized() override;

        BoomulatorAudioProcessorEditor& owner;
    };

    void timerCallback() override;
    void updateABButtons();
    void updatePresetLabel();
    void selectPreset (int index);
    void showPresetMenu();
    void showSavePresetDialog();
    void openPresetFolder();
    void setActiveTab (int tabIndex);

    BoomulatorAudioProcessor& audioProcessor;
    BoomulatorUI::StudioLookAndFeel lookAndFeel;
    ScaledContentView content;
    std::unique_ptr<juce::TooltipWindow> tooltipWindow;

    // Header: External XML Preset Bar (< [Preset Menu] > [SAVE]), A/B, Trigger
    juce::TextButton                   prevPresetBtn { "<" };
    BoomulatorUI::PresetSelectorButton presetMenuBtn;
    juce::TextButton                   nextPresetBtn { ">" };
    juce::TextButton                   savePresetBtn { "SAVE" };
    std::unique_ptr<juce::FileChooser> presetFileChooser;

    juce::TextButton slotABtn    { "A" };
    juce::TextButton slotBBtn    { "B" };
    juce::TextButton copyABBtn   { "A>B" };
    juce::TextButton triggerBtn  { "TRIGGER" };
    juce::TextButton tooltipsBtn { "?" };

    // Band 2: Compact Visualizer | MASTER (Limiter, Lock, Output) | Stereo Meter
    BoomulatorUI::VisualizerComponent visualizer;
    juce::ComboBox                    limiterBox;
    BoomulatorUI::PadlockButton       outputLockBtn;
    BoomulatorUI::LabeledKnob         outputGainKnob  { "OUTPUT", BoomulatorUI::Palette::accentMaster, BoomulatorUI::KnobTier::Hero };
    BoomulatorUI::MeterComponent      meter;

    // Band 3 — Full-Width 3-Phase Kick Generator (7 columns):
    //   Col  0:   1 CLICK (Type menu + LEVEL / DECAY)
    //   Cols 1-2: 2 PUNCH · PITCH (SNAP / PHASE RESET + START / BASE / DECAY / CURVE)
    //   Cols 3-4: 2 PUNCH · AMP (DECAY / CURVE / ATTACK / HOLD)
    //   Col  5:   2 PUNCH · OSC 2 (Vector Waveform Selector over MIX)
    //   Col  6:   3 TAIL (POST-DRIVE + LEVEL / DECAY)
    juce::ComboBox                 clickTypeBox;
    BoomulatorUI::LabeledKnob      clickLevelKnob  { "LEVEL",       BoomulatorUI::Palette::accentClick, BoomulatorUI::KnobTier::Hero };
    BoomulatorUI::LabeledKnob      clickDecayKnob  { "DECAY",       BoomulatorUI::Palette::accentClick, BoomulatorUI::KnobTier::Compact };

    BoomulatorUI::LabeledKnob      pitchStartKnob  { "START",       BoomulatorUI::Palette::accentBody,  BoomulatorUI::KnobTier::Hero };
    BoomulatorUI::LabeledKnob      pitchEndKnob    { "BASE",        BoomulatorUI::Palette::accentBody,  BoomulatorUI::KnobTier::Hero };
    BoomulatorUI::LabeledKnob      pitchDecayKnob  { "DECAY",       BoomulatorUI::Palette::accentBody,  BoomulatorUI::KnobTier::Compact };
    BoomulatorUI::LabeledKnob      pitchCurveKnob  { "CURVE",       BoomulatorUI::Palette::accentBody,  BoomulatorUI::KnobTier::Compact };

    juce::TextButton               snapToNoteBtn   { "SNAP" };
    juce::TextButton               keytrackBtn     { "KEYTRACK" };
    juce::TextButton               phaseResetBtn   { "PHASE RESET" };

    BoomulatorUI::LabeledKnob      ampDecayKnob    { "DECAY",       BoomulatorUI::Palette::accentAmp,   BoomulatorUI::KnobTier::Hero };
    BoomulatorUI::LabeledKnob      ampCurveKnob    { "CURVE",       BoomulatorUI::Palette::accentAmp,   BoomulatorUI::KnobTier::Hero };
    BoomulatorUI::LabeledKnob      ampAttackKnob   { "ATTACK",      BoomulatorUI::Palette::accentAmp,   BoomulatorUI::KnobTier::Compact };
    BoomulatorUI::LabeledKnob      ampHoldKnob     { "HOLD",        BoomulatorUI::Palette::accentAmp,   BoomulatorUI::KnobTier::Compact };

    BoomulatorUI::WaveformSelector osc2WaveSelector { BoomulatorUI::Palette::accentBody };
    BoomulatorUI::LabeledKnob      osc2MixKnob     { "MIX",         BoomulatorUI::Palette::accentBody,  BoomulatorUI::KnobTier::Compact };

    BoomulatorUI::LabeledKnob      tailLevelKnob   { "LEVEL",       BoomulatorUI::Palette::accentSub,   BoomulatorUI::KnobTier::Hero };
    BoomulatorUI::LabeledKnob      tailDecayKnob   { "DECAY",       BoomulatorUI::Palette::accentSub,   BoomulatorUI::KnobTier::Compact };

    // Band 4: 7-Tab Detail Bay
    int activeTab = 0; // 0 = Click, 1 = Filter, 2 = Drive, 3 = Sample, 4 = Performance, 5 = MIDI, 6 = Signal
    juce::TextButton tabClickBtn    { "CLICK" };
    juce::TextButton tabFilterBtn   { "FILTER" };
    juce::TextButton tabDriveBtn    { "DRIVE" };
    juce::TextButton tabSampleBtn   { "SAMPLE" };
    juce::TextButton tabDynamicsBtn { "PERFORMANCE" };
    juce::TextButton tabMidiBtn     { "MIDI" };
    juce::TextButton tabSignalBtn   { "SIGNAL" };

    // Tab 0: Drive (Live Transfer Curve + Mode Selector + separate DRIVE, MIX, POST-SAT LP knobs)
    BoomulatorUI::DriveCurveComponent driveCurve;
    juce::ComboBox                    driveTypeBox;
    BoomulatorUI::LabeledKnob         driveAmountKnob { "DRIVE",   BoomulatorUI::Palette::accentSat,   BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob         driveMixKnob    { "MIX",     BoomulatorUI::Palette::accentClick, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob         satLpKnob       { "LOWPASS", BoomulatorUI::Palette::accentSat,   BoomulatorUI::KnobTier::Medium };

    // Tab 1: Filter (5 centered Medium knobs)
    BoomulatorUI::LabeledKnob lpCutKnob      { "LOWPASS",    BoomulatorUI::Palette::accentFilter, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob lpResoKnob     { "RESONANCE",  BoomulatorUI::Palette::accentFilter, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob hpCutKnob      { "HIGHPASS",   BoomulatorUI::Palette::accentFilter, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob filtEnvAmtKnob { "ENV AMOUNT", BoomulatorUI::Palette::accentFilter, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob filtEnvDecKnob { "ENV DECAY",  BoomulatorUI::Palette::accentFilter, BoomulatorUI::KnobTier::Medium };

    // Tab 2: Click Shaper
    juce::TextButton          clickPreSatBtn  { "PRE-DRIVE" };
    BoomulatorUI::LabeledKnob clickFreqKnob   { "FREQUENCY",  BoomulatorUI::Palette::accentClick,  BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob clickFilterKnob { "LOWPASS",    BoomulatorUI::Palette::accentClick,  BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob clickPosKnob    { "POSITION",   BoomulatorUI::Palette::accentClick,  BoomulatorUI::KnobTier::Medium };

    // Tab 3: Sample Layer (Waveform Slot + 6 knobs: Level, Start, Length, Decay, Pitch, Mono Below + Pre-Drive)
    BoomulatorUI::SampleSlotComponent sampleSlot;
    juce::TextButton          samplePreSatBtn { "PRE-DRIVE" };
    BoomulatorUI::LabeledKnob sampleLvlKnob   { "LEVEL",      BoomulatorUI::Palette::accentSample, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob sampleStartKnob { "START",      BoomulatorUI::Palette::accentSample, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob sampleLenKnob   { "LENGTH",     BoomulatorUI::Palette::accentSample, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob sampleDecKnob   { "DECAY",      BoomulatorUI::Palette::accentSample, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob samplePtcKnob   { "PITCH",      BoomulatorUI::Palette::accentSample, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob monoFreqKnob    { "MONO BELOW", BoomulatorUI::Palette::accentSub,    BoomulatorUI::KnobTier::Medium };

    // Tab 4: Dynamics
    BoomulatorUI::LabeledKnob velLevelKnob   { "TO LEVEL",   BoomulatorUI::Palette::accentSample, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob velPitchKnob   { "TO PITCH",   BoomulatorUI::Palette::accentSample, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob velClickKnob   { "TO CLICK",   BoomulatorUI::Palette::accentSample, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob humanizeKnob   { "VARIATION",  BoomulatorUI::Palette::accentBody,   BoomulatorUI::KnobTier::Medium };

    // Tab 5: MIDI (Note Filter, Trigger Note, MIDI Learn, Channel, Keytrack + Live Monitor)
    juce::ComboBox   midiNoteModeBox;
    juce::ComboBox   midiTriggerNoteBox;
    juce::TextButton midiLearnBtn { "LEARN" };
    juce::ComboBox   midiChannelBox;

    // Cached card rects inside ScaledContentView
    juce::Rectangle<int> masterCardRect;
    juce::Rectangle<int> generatorCardRect;
    juce::Rectangle<int> detailCardRect;

    juce::String lastDisplayedSampleName;
    int          lastDisplayedMidiFilterKey = -1;
    uint32_t     lastMidiMonitorSeq = 0;
    int          midiLedHoldFrames  = 0;

    // UI change-tracking caches (avoid unnecessary 30 Hz repaints when idle)
    float    lastPitchEndForText = -1.0f;
    bool     lastSnapForText     = false;
    bool     lastSingleNoteAlpha = false;
    bool     hasInitUiCache      = false;
    bool     lastMidiTabKeytrack = false;
    bool     lastMidiTabSingle   = false;
    int      lastDriveTabType    = -1;
    uint32_t lastSignalTabHash   = 0;
    int      reapTickCounter     = 0;

    // APVTS attachments for ComboBoxes & ToggleButtons
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<ComboAttachment>  clickTypeAtt;
    std::unique_ptr<ComboAttachment>  driveTypeAtt;
    std::unique_ptr<ComboAttachment>  limiterAtt;
    std::unique_ptr<ComboAttachment>  midiNoteModeAtt;
    std::unique_ptr<ComboAttachment>  midiTriggerNoteAtt;
    std::unique_ptr<ComboAttachment>  midiChannelAtt;

    std::unique_ptr<ButtonAttachment> snapToNoteAtt;
    std::unique_ptr<ButtonAttachment> keytrackAtt;
    std::unique_ptr<ButtonAttachment> phaseResetAtt;
    std::unique_ptr<ButtonAttachment> clickPreSatAtt;
    std::unique_ptr<ButtonAttachment> samplePreSatAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomulatorAudioProcessorEditor)
};
