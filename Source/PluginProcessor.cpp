/*
  ==============================================================================

    Boomulator - PluginProcessor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
BoomulatorAudioProcessor::BoomulatorAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", BoomulatorParams::createParameterLayout())
{
    formatManager.registerBasicFormats();
    cacheParameterPointers();
    presetManager.initialize();

    // Initialize both A & B slots with initial state
    slotStates[0] = apvts.copyState();
    slotStates[1] = apvts.copyState();
}

BoomulatorAudioProcessor::~BoomulatorAudioProcessor()
{
}

void BoomulatorAudioProcessor::cacheParameterPointers()
{
    using namespace BoomulatorParams;

    pPitchStart    = apvts.getRawParameterValue (pitchStart);
    pPitchEnd      = apvts.getRawParameterValue (pitchEnd);
    pPitchDecay    = apvts.getRawParameterValue (pitchDecay);
    pPitchCurve    = apvts.getRawParameterValue (pitchCurve);
    pSnapToNote    = apvts.getRawParameterValue (snapToNote);
    pKeytrack      = apvts.getRawParameterValue (keytrack);
    pPhaseReset    = apvts.getRawParameterValue (phaseReset);
    pOsc2Shape     = apvts.getRawParameterValue (osc2Shape);
    pOsc2Mix       = apvts.getRawParameterValue (osc2Mix);

    pAmpAttack     = apvts.getRawParameterValue (ampAttack);
    pAmpHold       = apvts.getRawParameterValue (ampHold);
    pAmpDecay      = apvts.getRawParameterValue (ampDecay);
    pAmpCurve      = apvts.getRawParameterValue (ampCurve);

    pClickType     = apvts.getRawParameterValue (clickType);
    pClickLevel    = apvts.getRawParameterValue (clickLevel);
    pClickDecay    = apvts.getRawParameterValue (clickDecay);
    pClickFreq     = apvts.getRawParameterValue (clickFreq);
    pClickFilter   = apvts.getRawParameterValue (clickFilter);
    pClickPosition = apvts.getRawParameterValue (clickPosition);
    pClickPreSat   = apvts.getRawParameterValue (clickPreSat);

    pDriveType     = apvts.getRawParameterValue (driveType);
    pDrive         = apvts.getRawParameterValue (drive);
    pSatLowpass    = apvts.getRawParameterValue (satLowpass);
    pDriveMix      = apvts.getRawParameterValue (driveMix);

    pLpCutoff      = apvts.getRawParameterValue (lpCutoff);
    pLpReso        = apvts.getRawParameterValue (lpReso);
    pHpCutoff      = apvts.getRawParameterValue (hpCutoff);
    pFilterEnvAmt  = apvts.getRawParameterValue (filterEnvAmt);
    pFilterEnvDec  = apvts.getRawParameterValue (filterEnvDec);

    pSubLevel      = apvts.getRawParameterValue (subLevel);
    pSubDecay      = apvts.getRawParameterValue (subDecay);
    pMonoFreq      = apvts.getRawParameterValue (monoFreq);

    pVelToLevel    = apvts.getRawParameterValue (velToLevel);
    pVelToPitch    = apvts.getRawParameterValue (velToPitch);
    pVelToClick    = apvts.getRawParameterValue (velToClick);
    pHumanize      = apvts.getRawParameterValue (humanize);
    pOutputGain    = apvts.getRawParameterValue (outputGain);
    pOutputLimiter = apvts.getRawParameterValue (outputLimiter);

    pSampleLevel   = apvts.getRawParameterValue (sampleLevel);
    pSampleStart   = apvts.getRawParameterValue (sampleStart);
    pSampleLength  = apvts.getRawParameterValue (sampleLength);
    pSampleDecay   = apvts.getRawParameterValue (sampleDecay);
    pSamplePitch   = apvts.getRawParameterValue (samplePitch);
    pSamplePreSat  = apvts.getRawParameterValue (samplePreSat);

    pMidiNoteMode    = apvts.getRawParameterValue (midiNoteMode);
    pMidiTriggerNote = apvts.getRawParameterValue (midiTriggerNote);
    pMidiChannel     = apvts.getRawParameterValue (midiChannel);
}

BoomulatorDSP::KickParams BoomulatorAudioProcessor::readCurrentParams() const noexcept
{
    BoomulatorDSP::KickParams p;
    p.pitchStart    = pPitchStart->load (std::memory_order_relaxed);
    p.pitchEnd      = pPitchEnd->load (std::memory_order_relaxed);
    p.pitchDecayMs  = pPitchDecay->load (std::memory_order_relaxed);
    p.pitchCurve    = pPitchCurve->load (std::memory_order_relaxed);
    p.snapToNote    = pSnapToNote->load (std::memory_order_relaxed) >= 0.5f;
    p.keytrack      = pKeytrack->load (std::memory_order_relaxed) >= 0.5f;
    p.phaseReset    = pPhaseReset->load (std::memory_order_relaxed) >= 0.5f;
    p.osc2Shape     = juce::roundToInt (pOsc2Shape->load (std::memory_order_relaxed));
    p.osc2Mix       = pOsc2Mix->load (std::memory_order_relaxed);

    p.ampAttackMs   = pAmpAttack->load (std::memory_order_relaxed);
    p.ampHoldMs     = pAmpHold->load (std::memory_order_relaxed);
    p.ampDecayMs    = pAmpDecay->load (std::memory_order_relaxed);
    p.ampCurve      = pAmpCurve->load (std::memory_order_relaxed);

    p.clickType     = juce::roundToInt (pClickType->load (std::memory_order_relaxed));
    p.clickLevel    = pClickLevel->load (std::memory_order_relaxed);
    p.clickDecayMs  = pClickDecay->load (std::memory_order_relaxed);
    p.clickFreq     = pClickFreq->load (std::memory_order_relaxed);
    p.clickFilter   = pClickFilter->load (std::memory_order_relaxed);
    p.clickPosMs    = pClickPosition->load (std::memory_order_relaxed);
    p.clickPreSat   = pClickPreSat->load (std::memory_order_relaxed) >= 0.5f;

    p.driveType     = juce::roundToInt (pDriveType->load (std::memory_order_relaxed));
    p.drive         = pDrive->load (std::memory_order_relaxed);
    p.satLowpass    = pSatLowpass->load (std::memory_order_relaxed);
    p.driveMix      = pDriveMix->load (std::memory_order_relaxed);

    p.lpCutoff      = pLpCutoff->load (std::memory_order_relaxed);
    p.lpReso        = pLpReso->load (std::memory_order_relaxed);
    p.hpCutoff      = pHpCutoff->load (std::memory_order_relaxed);
    p.filterEnvAmt  = pFilterEnvAmt->load (std::memory_order_relaxed);
    p.filterEnvMs   = pFilterEnvDec->load (std::memory_order_relaxed);

    p.subLevel      = pSubLevel->load (std::memory_order_relaxed);
    p.subDecayMs    = pSubDecay->load (std::memory_order_relaxed);
    p.monoFreq      = pMonoFreq->load (std::memory_order_relaxed);

    p.velToLevel    = pVelToLevel->load (std::memory_order_relaxed);
    p.velToPitch    = pVelToPitch->load (std::memory_order_relaxed);
    p.velToClick    = pVelToClick->load (std::memory_order_relaxed);
    p.humanize      = pHumanize->load (std::memory_order_relaxed);
    p.outputGainDb  = pOutputGain->load (std::memory_order_relaxed);
    p.outputLimiter = juce::roundToInt (pOutputLimiter->load (std::memory_order_relaxed));

    p.sampleLevel    = pSampleLevel->load (std::memory_order_relaxed);
    p.sampleStart    = pSampleStart->load (std::memory_order_relaxed);
    p.sampleLengthMs = pSampleLength->load (std::memory_order_relaxed);
    p.sampleDecayMs  = pSampleDecay->load (std::memory_order_relaxed);
    p.samplePitchSt  = pSamplePitch->load (std::memory_order_relaxed);
    p.samplePreSat   = pSamplePreSat->load (std::memory_order_relaxed) >= 0.5f;

    return p;
}

//==============================================================================
const juce::String BoomulatorAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool BoomulatorAudioProcessor::acceptsMidi() const
{
    return true;
}

bool BoomulatorAudioProcessor::producesMidi() const
{
    return false;
}

bool BoomulatorAudioProcessor::isMidiEffect() const
{
    return false;
}

double BoomulatorAudioProcessor::getTailLengthSeconds() const
{
    return 3.5;
}

int BoomulatorAudioProcessor::getNumPrograms()
{
    return std::max (1, presetManager.getNumPresets());
}

int BoomulatorAudioProcessor::getCurrentProgram()
{
    return std::max (0, presetManager.getCurrentPresetIndex());
}

void BoomulatorAudioProcessor::setCurrentProgram (int index)
{
    loadPresetByIndex (index);
}

const juce::String BoomulatorAudioProcessor::getProgramName (int index)
{
    return presetManager.getPresetDisplayPath (index);
}

void BoomulatorAudioProcessor::changeProgramName (int, const juce::String&)
{
}

bool BoomulatorAudioProcessor::loadPresetByIndex (int index)
{
    juce::String presetSamplePath;
    if (! presetManager.loadPresetByIndex (apvts, index, isOutputLocked(), &presetSamplePath))
        return false;

    if (presetSamplePath.isNotEmpty())
        loadSampleFromFile (juce::File (presetSamplePath));
    else
        clearSample();

    slotStates[activeSlot] = apvts.copyState();
    return true;
}

bool BoomulatorAudioProcessor::saveCurrentPresetToFile (const juce::File& file)
{
    return presetManager.savePresetToFile (apvts, file, getLoadedSamplePath());
}

void BoomulatorAudioProcessor::setActiveABSlot (int slotIndex)
{
    const int target = juce::jlimit (0, 1, slotIndex);
    if (target == activeSlot)
        return;

    slotStates[activeSlot] = apvts.copyState();
    activeSlot = target;

    if (slotStates[activeSlot].isValid())
        apvts.replaceState (slotStates[activeSlot].createCopy());
}

void BoomulatorAudioProcessor::copyActiveSlotToOther()
{
    slotStates[activeSlot] = apvts.copyState();
    slotStates[1 - activeSlot] = slotStates[activeSlot].createCopy();
}

void BoomulatorAudioProcessor::triggerManualNote (int midiNote, float velocity) noexcept
{
    manualTriggerNote.store (midiNote, std::memory_order_relaxed);
    manualTriggerVel.store (juce::jlimit (0.05f, 1.0f, velocity), std::memory_order_relaxed);
    manualTriggerPending.store (true, std::memory_order_release);
}

//==============================================================================
bool BoomulatorAudioProcessor::loadSampleFromFile (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr)
        return false;

    // Limit kick sample length to 3.0 seconds max to keep memory crisp and snappy
    const int maxSamples = static_cast<int> (std::min<juce::int64> (
        reader->lengthInSamples,
        static_cast<juce::int64> (reader->sampleRate * 3.0)));

    if (maxSamples <= 0)
        return false;

    auto newSample = std::make_shared<BoomulatorDSP::SampleData>();
    const int numChannels = juce::jlimit (1, 2, static_cast<int> (reader->numChannels));
    newSample->buffer.setSize (numChannels, maxSamples);
    reader->read (&newSample->buffer, 0, maxSamples, 0, true, numChannels > 1);

    // Normalize peak gently if extremely quiet or above 0 dBFS
    const float peak = newSample->buffer.getMagnitude (0, maxSamples);
    if (peak > 1.0e-4f)
        newSample->buffer.applyGain (0.95f / peak);

    newSample->sampleRate = reader->sampleRate;
    newSample->name       = file.getFileNameWithoutExtension();
    newSample->filePath   = file.getFullPathName();

    {
        const juce::ScopedLock lock (sampleUiLock);
        newSample->generation = nextSampleGen++;
        if (sharedSample != nullptr)
            retiredSamples.push_back (std::move (sharedSample));
        sharedSample = std::move (newSample);
        publishedSamplePtr.store (sharedSample.get(), std::memory_order_release);
        publishedSampleGen.store (sharedSample->generation, std::memory_order_release);
    }

    reapRetiredSamples();
    return true;
}

void BoomulatorAudioProcessor::clearSample()
{
    {
        const juce::ScopedLock lock (sampleUiLock);
        const uint32_t clearGen = nextSampleGen++;
        if (sharedSample != nullptr)
            retiredSamples.push_back (std::move (sharedSample));
        publishedSamplePtr.store (nullptr, std::memory_order_release);
        publishedSampleGen.store (clearGen, std::memory_order_release);
    }

    reapRetiredSamples();
}

void BoomulatorAudioProcessor::reapRetiredSamples()
{
    const juce::ScopedLock lock (sampleUiLock);
    if (retiredSamples.empty())
        return;

    // Only destroy retired SampleData buffers once the audio thread confirms no voice references them
    const uint32_t safeGen = audioMinActiveSampleGen.load (std::memory_order_acquire);
    retiredSamples.erase (
        std::remove_if (retiredSamples.begin(), retiredSamples.end(),
                        [safeGen] (const std::shared_ptr<const BoomulatorDSP::SampleData>& ptr)
                        {
                            return ptr == nullptr || ptr->generation < safeGen;
                        }),
        retiredSamples.end());
}

juce::String BoomulatorAudioProcessor::getLoadedSampleName() const
{
    const juce::ScopedLock lock (sampleUiLock);
    return sharedSample != nullptr ? sharedSample->name : juce::String();
}

juce::String BoomulatorAudioProcessor::getLoadedSamplePath() const
{
    const juce::ScopedLock lock (sampleUiLock);
    return sharedSample != nullptr ? sharedSample->filePath : juce::String();
}

std::shared_ptr<const BoomulatorDSP::SampleData> BoomulatorAudioProcessor::getLoadedSampleSnapshot() const
{
    const juce::ScopedLock lock (sampleUiLock);
    return sharedSample;
}

//==============================================================================
void BoomulatorAudioProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    synth.prepare (sampleRate);
}

void BoomulatorAudioProcessor::releaseResources()
{
    synth.reset();
    // All voices stopped -> allow any retired samples to be reclaimed safely on message thread
    const uint32_t curGen = publishedSampleGen.load (std::memory_order_acquire);
    audioMinActiveSampleGen.store (curGen + 1u, std::memory_order_release);
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool BoomulatorAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return true;
}
#endif

void BoomulatorAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples  = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    buffer.clear();

    if (numSamples <= 0 || numChannels <= 0)
        return;

    // Lock-free, allocation-free sample pointer read (zero locks, zero refcounting, zero audio-thread free!)
    const auto* activeSamplePtr = publishedSamplePtr.load (std::memory_order_acquire);
    const uint32_t curSampleGen = publishedSampleGen.load (std::memory_order_acquire);

    const auto params = readCurrentParams();

    // Handle UI manual trigger at sample 0
    if (manualTriggerPending.exchange (false, std::memory_order_acquire))
    {
        synth.trigger (manualTriggerNote.load (std::memory_order_relaxed),
                       manualTriggerVel.load (std::memory_order_relaxed),
                       params,
                       activeSamplePtr);
    }

    float* outL = buffer.getWritePointer (0);
    float* outR = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;

    const bool singleNoteMode = pMidiNoteMode->load (std::memory_order_relaxed) >= 0.5f;
    const int  triggerNote    = juce::roundToInt (pMidiTriggerNote->load (std::memory_order_relaxed));
    const int  channelFilter  = juce::roundToInt (pMidiChannel->load (std::memory_order_relaxed));

    // Process block in sample-accurate segments split around incoming MIDI Note-On events
    int samplePos = 0;

    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        if (! msg.isNoteOn())
            continue;

        const int eventPos = juce::jlimit (0, numSamples - 1, metadata.samplePosition);

        if (eventPos > samplePos)
        {
            const int segLen = eventPos - samplePos;
            synth.processBlock (params, outL + samplePos, outR != nullptr ? (outR + samplePos) : nullptr, segLen);
            samplePos = eventPos;
        }

        const int   note = msg.getNoteNumber();
        const int   chan = msg.getChannel();
        const float vel  = msg.getFloatVelocity();

        bool shouldTrigger = false;

        if (midiLearnActive.exchange (false, std::memory_order_acq_rel))
        {
            midiLearnedNote.store (note, std::memory_order_release);
            shouldTrigger = true;
        }
        else
        {
            const bool chanOk = (channelFilter == 0 || chan == channelFilter);
            const bool noteOk = (! singleNoteMode || note == triggerNote);
            shouldTrigger = chanOk && noteOk;
        }

        if (shouldTrigger)
            synth.trigger (note, vel, params, activeSamplePtr);

        lastMidiNote.store (note, std::memory_order_relaxed);
        lastMidiVelocity.store (juce::jlimit (0, 127, static_cast<int> (msg.getVelocity())), std::memory_order_relaxed);
        lastMidiChannel.store (chan, std::memory_order_relaxed);
        lastMidiTriggered.store (shouldTrigger, std::memory_order_relaxed);
        midiActivitySeq.fetch_add (1, std::memory_order_release);
    }

    if (samplePos < numSamples)
    {
        const int remLen = numSamples - samplePos;
        synth.processBlock (params, outL + samplePos, outR != nullptr ? (outR + samplePos) : nullptr, remLen);
    }

    // Publish oldest sample generation still in use by any active voice so message thread can safely free older ones
    const uint32_t oldestActiveGen = synth.getOldestActiveSampleGen();
    audioMinActiveSampleGen.store (oldestActiveGen != 0u ? oldestActiveGen : (curSampleGen + 1u),
                                   std::memory_order_release);

    synth.flushMetersToAtomics (numSamples);
}

//==============================================================================
bool BoomulatorAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* BoomulatorAudioProcessor::createEditor()
{
    return new BoomulatorAudioProcessorEditor (*this);
}

//==============================================================================
void BoomulatorAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    slotStates[activeSlot] = apvts.copyState();

    juce::ValueTree root ("BoomulatorState");
    root.setProperty ("activeSlot", activeSlot, nullptr);
    root.setProperty ("outputLocked", isOutputLocked(), nullptr);
    root.setProperty ("presetRelativePath", presetManager.getCurrentPresetRelativePath(), nullptr);
    root.setProperty ("presetIndex", presetManager.getCurrentPresetIndex(), nullptr);

    {
        const juce::ScopedLock lock (sampleUiLock);
        if (sharedSample != nullptr)
            root.setProperty ("samplePath", sharedSample->filePath, nullptr);
    }

    auto stateA = slotStates[0].createCopy();
    auto stateB = slotStates[1].createCopy();

    juce::ValueTree slotAWrap ("SlotA");
    slotAWrap.addChild (stateA, -1, nullptr);
    juce::ValueTree slotBWrap ("SlotB");
    slotBWrap.addChild (stateB, -1, nullptr);

    root.addChild (slotAWrap, -1, nullptr);
    root.addChild (slotBWrap, -1, nullptr);

    if (auto xml = root.createXml())
        copyXmlToBinary (*xml, destData);
}

void BoomulatorAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState == nullptr)
        return;

    const auto root = juce::ValueTree::fromXml (*xmlState);
    if (! root.isValid())
        return;

    if (root.hasType ("BoomulatorState"))
    {
        activeSlot = juce::jlimit (0, 1, static_cast<int> (root.getProperty ("activeSlot", 0)));
        setOutputLocked (static_cast<bool> (root.getProperty ("outputLocked", true)));
        const juce::String relPath = root.getProperty ("presetRelativePath", "").toString();
        const int fallbackIdx = static_cast<int> (root.getProperty ("presetIndex", 0));
        presetManager.setCurrentPresetByRelativePath (relPath, fallbackIdx);

        if (auto slotAWrap = root.getChildWithName ("SlotA"); slotAWrap.isValid() && slotAWrap.getNumChildren() > 0)
            slotStates[0] = slotAWrap.getChild (0).createCopy();
        if (auto slotBWrap = root.getChildWithName ("SlotB"); slotBWrap.isValid() && slotBWrap.getNumChildren() > 0)
            slotStates[1] = slotBWrap.getChild (0).createCopy();

        if (slotStates[activeSlot].isValid())
            apvts.replaceState (slotStates[activeSlot].createCopy());

        const juce::String samplePath = root.getProperty ("samplePath", "").toString();
        if (samplePath.isNotEmpty())
            loadSampleFromFile (juce::File (samplePath));
        else
            clearSample();
    }
    else if (root.hasType (apvts.state.getType()))
    {
        apvts.replaceState (root);
        slotStates[0] = apvts.copyState();
        slotStates[1] = apvts.copyState();
    }
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BoomulatorAudioProcessor();
}
