/*
  ==============================================================================

    Boomulator - PluginProcessor.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "Parameters.h"
#include "Presets/PresetManager.h"
#include "DSP/KickSynth.h"
#include <atomic>
#include <memory>

class BoomulatorAudioProcessor  : public juce::AudioProcessor
{
public:
    BoomulatorAudioProcessor();
    ~BoomulatorAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // --- Public UI Interface ---
    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    const juce::AudioProcessorValueTreeState& getAPVTS() const noexcept { return apvts; }

    BoomulatorDSP::KickParams readCurrentParams() const noexcept;

    /** Triggers a kick from the UI (thread-safe). */
    void triggerManualNote (int midiNote = 36, float velocity = 0.9f) noexcept;

    /** A/B Comparison */
    int  getActiveABSlot() const noexcept { return activeSlot; } // 0 = A, 1 = B
    void setActiveABSlot (int slotIndex);
    void copyActiveSlotToOther();

    /** External XML Preset Manager */
    BoomulatorPresets::PresetManager& getPresetManager() noexcept { return presetManager; }
    const BoomulatorPresets::PresetManager& getPresetManager() const noexcept { return presetManager; }
    bool loadPresetByIndex (int index);
    bool saveCurrentPresetToFile (const juce::File& file);

    /** Output Gain Lock (keeps current Output Gain across preset changes) */
    bool isOutputLocked() const noexcept { return outputLocked.load (std::memory_order_relaxed); }
    void setOutputLocked (bool shouldLock) noexcept { outputLocked.store (shouldLock, std::memory_order_relaxed); }

    /** UI Hover Tooltips toggle (persisted across editor reopen) */
    bool areTooltipsEnabled() const noexcept { return tooltipsEnabled.load (std::memory_order_relaxed); }
    void setTooltipsEnabled (bool enabled) noexcept { tooltipsEnabled.store (enabled, std::memory_order_relaxed); }

    /** MIDI Learn & Live MIDI Monitor */
    struct MidiMonitorSnapshot
    {
        int      note = -1;
        int      velocity = 0;
        int      channel = 0;
        bool     triggered = false;
        uint32_t sequence = 0;
    };

    void setMidiLearnActive (bool active) noexcept { midiLearnActive.store (active, std::memory_order_release); }
    bool isMidiLearnActive() const noexcept        { return midiLearnActive.load (std::memory_order_acquire); }
    int  consumeLearnedMidiNote() noexcept         { return midiLearnedNote.exchange (-1, std::memory_order_acq_rel); }

    MidiMonitorSnapshot getMidiMonitorSnapshot() const noexcept
    {
        MidiMonitorSnapshot snap;
        snap.note      = lastMidiNote.load (std::memory_order_relaxed);
        snap.velocity  = lastMidiVelocity.load (std::memory_order_relaxed);
        snap.channel   = lastMidiChannel.load (std::memory_order_relaxed);
        snap.triggered = lastMidiTriggered.load (std::memory_order_relaxed);
        snap.sequence  = midiActivitySeq.load (std::memory_order_acquire);
        return snap;
    }

    /** Sample Layer */
    bool loadSampleFromFile (const juce::File& file);
    void clearSample();
    void reapRetiredSamples();
    juce::String getLoadedSampleName() const;
    juce::String getLoadedSamplePath() const;
    std::shared_ptr<const BoomulatorDSP::SampleData> getLoadedSampleSnapshot() const;
    uint32_t getSampleGeneration() const noexcept { return publishedSampleGen.load (std::memory_order_acquire); }

    /** Metering & Scope access for UI */
    float getPeakL() const noexcept { return synth.getPeakL(); }
    float getPeakR() const noexcept { return synth.getPeakR(); }
    float getRmsL()  const noexcept { return synth.getRmsL(); }
    float getRmsR()  const noexcept { return synth.getRmsR(); }
    bool  consumeClipped() noexcept { return synth.consumeClipped(); }

    uint32_t getScopeVersion() const noexcept { return synth.getScopeVersion(); }
    void copyScopeData (std::array<float, BoomulatorDSP::KickSynth::kScopeSize>& dest) const noexcept
    {
        synth.copyScopeData (dest);
    }

private:
    void cacheParameterPointers();
    void updateABSlotState (int slotIndex);

    juce::AudioProcessorValueTreeState apvts;
    BoomulatorDSP::KickSynth synth;

    // Cached atomic parameter pointers (lock-free audio thread reads)
    std::atomic<float>* pPitchStart    = nullptr;
    std::atomic<float>* pPitchEnd      = nullptr;
    std::atomic<float>* pPitchDecay    = nullptr;
    std::atomic<float>* pPitchCurve    = nullptr;
    std::atomic<float>* pSnapToNote    = nullptr;
    std::atomic<float>* pKeytrack      = nullptr;
    std::atomic<float>* pPhaseReset    = nullptr;
    std::atomic<float>* pOsc2Shape     = nullptr;
    std::atomic<float>* pOsc2Mix       = nullptr;

    std::atomic<float>* pAmpAttack     = nullptr;
    std::atomic<float>* pAmpHold       = nullptr;
    std::atomic<float>* pAmpDecay      = nullptr;
    std::atomic<float>* pAmpCurve      = nullptr;

    std::atomic<float>* pClickType     = nullptr;
    std::atomic<float>* pClickLevel    = nullptr;
    std::atomic<float>* pClickDecay    = nullptr;
    std::atomic<float>* pClickFreq     = nullptr;
    std::atomic<float>* pClickFilter   = nullptr;
    std::atomic<float>* pClickPosition = nullptr;
    std::atomic<float>* pClickPreSat   = nullptr;

    std::atomic<float>* pDriveType     = nullptr;
    std::atomic<float>* pDrive         = nullptr;
    std::atomic<float>* pSatLowpass    = nullptr;
    std::atomic<float>* pDriveMix      = nullptr;

    std::atomic<float>* pLpCutoff      = nullptr;
    std::atomic<float>* pLpReso        = nullptr;
    std::atomic<float>* pHpCutoff      = nullptr;
    std::atomic<float>* pFilterEnvAmt  = nullptr;
    std::atomic<float>* pFilterEnvDec  = nullptr;

    std::atomic<float>* pSubLevel      = nullptr;
    std::atomic<float>* pSubDecay      = nullptr;
    std::atomic<float>* pMonoFreq      = nullptr;

    std::atomic<float>* pVelToLevel    = nullptr;
    std::atomic<float>* pVelToPitch    = nullptr;
    std::atomic<float>* pVelToClick    = nullptr;
    std::atomic<float>* pHumanize      = nullptr;
    std::atomic<float>* pOutputGain    = nullptr;
    std::atomic<float>* pOutputLimiter = nullptr;

    std::atomic<float>* pSampleLevel   = nullptr;
    std::atomic<float>* pSampleStart   = nullptr;
    std::atomic<float>* pSampleLength  = nullptr;
    std::atomic<float>* pSampleDecay   = nullptr;
    std::atomic<float>* pSamplePitch   = nullptr;
    std::atomic<float>* pSamplePreSat  = nullptr;

    std::atomic<float>* pMidiNoteMode    = nullptr;
    std::atomic<float>* pMidiTriggerNote = nullptr;
    std::atomic<float>* pMidiChannel     = nullptr;

    // UI manual trigger queue (lock-free)
    std::atomic<bool>  manualTriggerPending { false };
    std::atomic<int>   manualTriggerNote    { 36 };
    std::atomic<float> manualTriggerVel     { 0.9f };

    // Lock-free MIDI Learn & Monitor state
    std::atomic<bool>     midiLearnActive   { false };
    std::atomic<int>      midiLearnedNote   { -1 };
    std::atomic<int>      lastMidiNote      { -1 };
    std::atomic<int>      lastMidiVelocity  { 0 };
    std::atomic<int>      lastMidiChannel   { 0 };
    std::atomic<bool>     lastMidiTriggered { false };
    std::atomic<uint32_t> midiActivitySeq   { 0 };

    // A/B state storage & external XML Preset Manager (message thread)
    int activeSlot = 0;
    juce::ValueTree slotStates[2];
    BoomulatorPresets::PresetManager presetManager;
    std::atomic<bool> outputLocked    { true };
    std::atomic<bool> tooltipsEnabled { true };

    // Sample layer state (lock-free audio handoff: audio thread never locks or frees memory!)
    juce::AudioFormatManager formatManager;
    mutable juce::CriticalSection sampleUiLock; // UI / state threads ONLY (never acquired in processBlock)
    std::shared_ptr<const BoomulatorDSP::SampleData> sharedSample;
    std::vector<std::shared_ptr<const BoomulatorDSP::SampleData>> retiredSamples;
    uint32_t nextSampleGen = 1;

    std::atomic<const BoomulatorDSP::SampleData*> publishedSamplePtr { nullptr };
    std::atomic<uint32_t> publishedSampleGen      { 0 };
    std::atomic<uint32_t> audioMinActiveSampleGen { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoomulatorAudioProcessor)
};
