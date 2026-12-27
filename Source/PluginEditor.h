/*
  ==============================================================================

    Boomulator - PluginEditor.h
    Proportional-scaling Studio UI (1040 x 648):
      - Unified 3-Phase Kick Generator Card (7 cols):
          1 CLICK | 2 PUNCH (PITCH 2x2 · AMP 2x2 · OSC 2) | 3 TAIL
      - Right Processing & Output Card (2 cols):
          DRIVE (API-550 Tandem DRIVE/MIX) | MASTER
      - Bottom 5-Tab Detail Bay:
          FILTER | CLICK | SAMPLE | DYNAMICS | SIGNAL
      - External XML Preset Manager bar matching Room HH-N16 / Studio Spring Reverb

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/LookAndFeel.h"
#include "UI/VisualizerComponent.h"
#include "UI/MeterComponent.h"
#include "UI/SampleSlotComponent.h"
#include <memory>

class BoomulatorAudioProcessorEditor  : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    static constexpr int kBaseWidth  = 1040;
    static constexpr int kBaseHeight = 648;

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

    // Header: External XML Preset Bar (< [Preset Menu] > [SAVE]), A/B, Trigger
    juce::TextButton                   prevPresetBtn { "<" };
    BoomulatorUI::PresetSelectorButton presetMenuBtn;
    juce::TextButton                   nextPresetBtn { ">" };
    juce::TextButton                   savePresetBtn { "SAVE" };
    std::unique_ptr<juce::FileChooser> presetFileChooser;

    juce::TextButton slotABtn   { "A" };
    juce::TextButton slotBBtn   { "B" };
    juce::TextButton copyABBtn  { "A>B" };
    juce::TextButton triggerBtn { "TRIGGER" };

    // Band 2: Visualizer & Dedicated Stereo Meter
    BoomulatorUI::VisualizerComponent visualizer;
    BoomulatorUI::MeterComponent      meter;

    // Band 3 — Left Unified 3-Phase Kick Generator (7 columns):
    //   Col  0:   1 CLICK (Type menu + LEVEL / DECAY)
    //   Cols 1-2: 2 PUNCH · PITCH (SNAP/KEYTRACK/PHASE RESET + START/BASE / DECAY/CURVE)
    //   Cols 3-4: 2 PUNCH · AMP (DECAY/CURVE / ATTACK/HOLD)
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

    // Band 3 — Right Stage (2 columns: DRIVE | MASTER)
    juce::ComboBox                   driveTypeBox;
    BoomulatorUI::ConcentricDualKnob driveTandemKnob { "DRIVE", BoomulatorUI::Palette::accentSat,
                                                       "MIX",   BoomulatorUI::Palette::accentClick };
    BoomulatorUI::LabeledKnob        satLpKnob       { "LOWPASS",    BoomulatorUI::Palette::accentSat,    BoomulatorUI::KnobTier::Compact };

    juce::ComboBox                   limiterBox;
    BoomulatorUI::PadlockButton      outputLockBtn;
    BoomulatorUI::LabeledKnob        outputGainKnob  { "OUTPUT",     BoomulatorUI::Palette::accentMaster, BoomulatorUI::KnobTier::Hero };
    BoomulatorUI::LabeledKnob        monoFreqKnob    { "MONO BELOW", BoomulatorUI::Palette::accentSub,    BoomulatorUI::KnobTier::Compact };

    // Band 4: 6-Tab Detail Bay
    int activeTab = 0; // 0 = Filter, 1 = Click, 2 = Sample, 3 = Dynamics, 4 = MIDI, 5 = Signal
    juce::TextButton tabFilterBtn   { "FILTER" };
    juce::TextButton tabClickBtn    { "CLICK" };
    juce::TextButton tabSampleBtn   { "SAMPLE" };
    juce::TextButton tabDynamicsBtn { "DYNAMICS" };
    juce::TextButton tabMidiBtn     { "MIDI" };
    juce::TextButton tabSignalBtn   { "SIGNAL" };

    // Tab 0: Filter (5 centered Medium knobs)
    BoomulatorUI::LabeledKnob lpCutKnob      { "LOWPASS",    BoomulatorUI::Palette::accentFilter, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob lpResoKnob     { "RESONANCE",  BoomulatorUI::Palette::accentFilter, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob hpCutKnob      { "HIGHPASS",   BoomulatorUI::Palette::accentFilter, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob filtEnvAmtKnob { "ENV AMOUNT", BoomulatorUI::Palette::accentFilter, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob filtEnvDecKnob { "ENV DECAY",  BoomulatorUI::Palette::accentFilter, BoomulatorUI::KnobTier::Medium };

    // Tab 1: Click Shaper
    juce::TextButton          clickPreSatBtn  { "PRE-DRIVE" };
    BoomulatorUI::LabeledKnob clickFreqKnob   { "FREQUENCY",  BoomulatorUI::Palette::accentClick,  BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob clickFilterKnob { "LOWPASS",    BoomulatorUI::Palette::accentClick,  BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob clickPosKnob    { "POSITION",   BoomulatorUI::Palette::accentClick,  BoomulatorUI::KnobTier::Medium };

    // Tab 2: Sample Layer (Waveform Slot + 5 knobs: Level, Start, Length, Decay, Pitch + Pre-Drive)
    BoomulatorUI::SampleSlotComponent sampleSlot;
    juce::TextButton          samplePreSatBtn { "PRE-DRIVE" };
    BoomulatorUI::LabeledKnob sampleLvlKnob   { "LEVEL",      BoomulatorUI::Palette::accentSample, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob sampleStartKnob { "START",      BoomulatorUI::Palette::accentSample, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob sampleLenKnob   { "LENGTH",     BoomulatorUI::Palette::accentSample, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob sampleDecKnob   { "DECAY",      BoomulatorUI::Palette::accentSample, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob samplePtcKnob   { "PITCH",      BoomulatorUI::Palette::accentSample, BoomulatorUI::KnobTier::Medium };

    // Tab 3: Dynamics
    BoomulatorUI::LabeledKnob velLevelKnob   { "TO LEVEL",   BoomulatorUI::Palette::accentSample, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob velPitchKnob   { "TO PITCH",   BoomulatorUI::Palette::accentSample, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob velClickKnob   { "TO CLICK",   BoomulatorUI::Palette::accentSample, BoomulatorUI::KnobTier::Medium };
    BoomulatorUI::LabeledKnob humanizeKnob   { "VARIATION",  BoomulatorUI::Palette::accentBody,   BoomulatorUI::KnobTier::Medium };

    // Tab 4: MIDI (Note Filter, Trigger Note, MIDI Learn, Channel, Keytrack + Live Monitor)
    juce::ComboBox   midiNoteModeBox;
    juce::ComboBox   midiTriggerNoteBox;
    juce::TextButton midiLearnBtn { "LEARN" };
    juce::ComboBox   midiChannelBox;

    // Cached card rects inside ScaledContentView
    juce::Rectangle<int> meterCardRect;
    juce::Rectangle<int> generatorCardRect;
    juce::Rectangle<int> rightStageCardRect;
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
