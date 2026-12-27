/*
  ==============================================================================

    Boomulator - Presets/PresetManager.h
    External XML Preset Manager matching Haba the Jut studio plugin conventions.

    Storage location (XDG-compliant via JUCE userApplicationDataDirectory):
      Linux:   ~/.config/Haba the Jut/Boomulator/Presets/
      macOS:   ~/Library/Application Support/Haba the Jut/Boomulator/Presets/
      Windows: %APPDATA%\Haba the Jut\Boomulator\Presets\

  ==============================================================================
*/

#pragma once

#include "../Parameters.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace BoomulatorPresets
{

struct FactoryPreset
{
    const char* category;
    const char* name;
    std::unordered_map<std::string, float> values;
};

class PresetManager
{
public:
    static constexpr const char* kXmlRootTag  = "BoomulatorPreset";
    static constexpr const char* kPluginTitle = "Boomulator";
    static constexpr const char* kCompanyDir  = "Haba the Jut";
    static constexpr const char* kPluginDir   = "Boomulator";
    static constexpr const char* kPresetsDir  = "Presets";
    static constexpr int kFormatVersion       = 1;

    struct PresetEntry
    {
        juce::File file;
        juce::String name;         // Filename without ".xml"
        juce::String relativePath; // e.g. "Club & House/Modern Punch"
    };

    struct FolderNode
    {
        juce::String name;
        std::vector<FolderNode> subFolders;
        std::vector<int> presetIndices;
    };

    static juce::File getPluginDataDirectory()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
            .getChildFile (kCompanyDir)
            .getChildFile (kPluginDir);
    }

    static juce::File getPresetsRootDirectory()
    {
        return getPluginDataDirectory().getChildFile (kPresetsDir);
    }

    static juce::File getUserPresetsDirectory()
    {
        return getPresetsRootDirectory().getChildFile ("User");
    }

    static const std::vector<FactoryPreset>& getFactoryPresets()
    {
        using namespace BoomulatorParams;

        static const std::vector<FactoryPreset> presets = {
            // =================================================================
            // 1. Club & House (6)
            // =================================================================
            {
                "Club & House", "Modern Punch",
                {
                    { pitchStart, 260.0f }, { pitchEnd, 50.0f }, { pitchDecay, 48.0f }, { pitchCurve, -0.68f },
                    { snapToNote, 0.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 0.0f }, { osc2Mix, 0.12f },
                    { ampAttack, 0.4f }, { ampHold, 8.0f }, { ampDecay, 300.0f }, { ampCurve, -0.45f },
                    { clickType, 2.0f }, { clickLevel, 0.38f }, { clickDecay, 11.0f }, { clickFreq, 2400.0f },
                    { clickFilter, 7500.0f }, { clickPosition, 0.0f }, { clickPreSat, 1.0f },
                    { driveType, 0.0f }, { drive, 0.25f }, { satLowpass, 11000.0f }, { driveMix, 1.0f },
                    { lpCutoff, 18000.0f }, { lpReso, 0.05f }, { hpCutoff, 22.0f }, { filterEnvAmt, 0.0f }, { filterEnvDec, 85.0f },
                    { subLevel, 0.35f }, { subDecay, 420.0f }, { monoFreq, 120.0f },
                    { velToLevel, 0.65f }, { velToPitch, 0.20f }, { velToClick, 0.40f }, { humanize, 0.0f },
                    { outputGain, 0.0f }, { outputLimiter, 2.0f }
                }
            },
            {
                "Club & House", "909 Club House",
                {
                    { pitchStart, 360.0f }, { pitchEnd, 55.0f }, { pitchDecay, 56.0f }, { pitchCurve, -0.62f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 0.0f }, { osc2Mix, 0.22f },
                    { ampAttack, 0.2f }, { ampHold, 12.0f }, { ampDecay, 260.0f }, { ampCurve, -0.35f },
                    { clickType, 0.0f }, { clickLevel, 0.48f }, { clickDecay, 9.0f }, { clickFreq, 2800.0f },
                    { clickFilter, 8500.0f }, { clickPosition, 1.2f }, { clickPreSat, 1.0f },
                    { driveType, 1.0f }, { drive, 0.36f }, { satLowpass, 9500.0f }, { driveMix, 1.0f },
                    { lpCutoff, 14000.0f }, { lpReso, 0.12f }, { hpCutoff, 28.0f }, { filterEnvAmt, 0.15f }, { filterEnvDec, 55.0f },
                    { subLevel, 0.28f }, { subDecay, 310.0f }, { monoFreq, 120.0f },
                    { velToLevel, 0.60f }, { velToPitch, 0.25f }, { velToClick, 0.45f }, { humanize, 0.08f },
                    { outputGain, 0.5f }, { outputLimiter, 1.0f }
                }
            },
            {
                "Club & House", "Deep House Warm",
                {
                    { pitchStart, 210.0f }, { pitchEnd, 49.0f }, { pitchDecay, 44.0f }, { pitchCurve, -0.70f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 0.0f }, { osc2Mix, 0.10f },
                    { ampAttack, 0.7f }, { ampHold, 10.0f }, { ampDecay, 330.0f }, { ampCurve, -0.52f },
                    { clickType, 2.0f }, { clickLevel, 0.26f }, { clickDecay, 7.5f }, { clickFreq, 1850.0f },
                    { clickFilter, 4600.0f }, { clickPosition, 0.4f }, { clickPreSat, 1.0f },
                    { driveType, 2.0f }, { drive, 0.30f }, { satLowpass, 4200.0f }, { driveMix, 0.85f },
                    { lpCutoff, 5800.0f }, { lpReso, 0.08f }, { hpCutoff, 24.0f }, { filterEnvAmt, 0.12f }, { filterEnvDec, 65.0f },
                    { subLevel, 0.44f }, { subDecay, 440.0f }, { monoFreq, 130.0f },
                    { velToLevel, 0.60f }, { velToPitch, 0.15f }, { velToClick, 0.35f }, { humanize, 0.08f },
                    { outputGain, 0.0f }, { outputLimiter, 2.0f }
                }
            },
            {
                "Club & House", "Tech House Tight",
                {
                    { pitchStart, 310.0f }, { pitchEnd, 51.9f }, { pitchDecay, 38.0f }, { pitchCurve, -0.74f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 0.0f }, { osc2Mix, 0.16f },
                    { ampAttack, 0.2f }, { ampHold, 6.0f }, { ampDecay, 205.0f }, { ampCurve, -0.42f },
                    { clickType, 0.0f }, { clickLevel, 0.46f }, { clickDecay, 7.0f }, { clickFreq, 3400.0f },
                    { clickFilter, 9800.0f }, { clickPosition, 0.8f }, { clickPreSat, 0.0f },
                    { driveType, 0.0f }, { drive, 0.32f }, { satLowpass, 8200.0f }, { driveMix, 0.90f },
                    { lpCutoff, 11000.0f }, { lpReso, 0.10f }, { hpCutoff, 30.0f }, { filterEnvAmt, 0.10f }, { filterEnvDec, 45.0f },
                    { subLevel, 0.24f }, { subDecay, 235.0f }, { monoFreq, 125.0f },
                    { velToLevel, 0.50f }, { velToPitch, 0.20f }, { velToClick, 0.40f }, { humanize, 0.03f },
                    { outputGain, 0.5f }, { outputLimiter, 2.0f }
                }
            },
            {
                "Club & House", "French House Pump",
                {
                    { pitchStart, 290.0f }, { pitchEnd, 55.0f }, { pitchDecay, 52.0f }, { pitchCurve, -0.58f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 1.0f }, { osc2Mix, 0.18f },
                    { ampAttack, 0.3f }, { ampHold, 16.0f }, { ampDecay, 275.0f }, { ampCurve, -0.28f },
                    { clickType, 2.0f }, { clickLevel, 0.42f }, { clickDecay, 10.0f }, { clickFreq, 2600.0f },
                    { clickFilter, 6800.0f }, { clickPosition, 0.6f }, { clickPreSat, 1.0f },
                    { driveType, 1.0f }, { drive, 0.44f }, { satLowpass, 5800.0f }, { driveMix, 0.95f },
                    { lpCutoff, 2400.0f }, { lpReso, 0.22f }, { hpCutoff, 28.0f }, { filterEnvAmt, 0.42f }, { filterEnvDec, 70.0f },
                    { subLevel, 0.32f }, { subDecay, 330.0f }, { monoFreq, 120.0f },
                    { velToLevel, 0.55f }, { velToPitch, 0.22f }, { velToClick, 0.38f }, { humanize, 0.06f },
                    { outputGain, 0.4f }, { outputLimiter, 1.0f }
                }
            },
            {
                "Club & House", "UK Garage Thump",
                {
                    { pitchStart, 240.0f }, { pitchEnd, 58.3f }, { pitchDecay, 34.0f }, { pitchCurve, -0.64f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 0.0f }, { osc2Mix, 0.14f },
                    { ampAttack, 0.4f }, { ampHold, 5.0f }, { ampDecay, 185.0f }, { ampCurve, -0.48f },
                    { clickType, 1.0f }, { clickLevel, 0.36f }, { clickDecay, 6.5f }, { clickFreq, 2100.0f },
                    { clickFilter, 5400.0f }, { clickPosition, 0.3f }, { clickPreSat, 1.0f },
                    { driveType, 2.0f }, { drive, 0.34f }, { satLowpass, 5200.0f }, { driveMix, 0.85f },
                    { lpCutoff, 4200.0f }, { lpReso, 0.14f }, { hpCutoff, 34.0f }, { filterEnvAmt, 0.18f }, { filterEnvDec, 50.0f },
                    { subLevel, 0.22f }, { subDecay, 220.0f }, { monoFreq, 130.0f },
                    { velToLevel, 0.65f }, { velToPitch, 0.18f }, { velToClick, 0.45f }, { humanize, 0.10f },
                    { outputGain, 0.2f }, { outputLimiter, 2.0f }
                }
            },

            // =================================================================
            // 2. 808 & Sub (6)
            // =================================================================
            {
                "808 & Sub", "Classic 808 Sub",
                {
                    { pitchStart, 145.0f }, { pitchEnd, 41.2f }, { pitchDecay, 32.0f }, { pitchCurve, -0.78f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 0.0f }, { osc2Mix, 0.0f },
                    { ampAttack, 0.6f }, { ampHold, 14.0f }, { ampDecay, 820.0f }, { ampCurve, -0.58f },
                    { clickType, 1.0f }, { clickLevel, 0.22f }, { clickDecay, 4.5f }, { clickFreq, 1650.0f },
                    { clickFilter, 4200.0f }, { clickPosition, 0.0f }, { clickPreSat, 1.0f },
                    { driveType, 2.0f }, { drive, 0.28f }, { satLowpass, 3800.0f }, { driveMix, 0.85f },
                    { lpCutoff, 6500.0f }, { lpReso, 0.0f }, { hpCutoff, 18.0f }, { filterEnvAmt, 0.0f }, { filterEnvDec, 90.0f },
                    { subLevel, 0.62f }, { subDecay, 1350.0f }, { monoFreq, 140.0f },
                    { velToLevel, 0.55f }, { velToPitch, 0.10f }, { velToClick, 0.25f }, { humanize, 0.05f },
                    { outputGain, 0.0f }, { outputLimiter, 2.0f }
                }
            },
            {
                "808 & Sub", "Trap 808 Bassline",
                {
                    { pitchStart, 180.0f }, { pitchEnd, 49.0f }, { pitchDecay, 38.0f }, { pitchCurve, -0.75f },
                    { snapToNote, 1.0f }, { keytrack, 1.0f }, { phaseReset, 1.0f }, { osc2Shape, 0.0f }, { osc2Mix, 0.20f },
                    { ampAttack, 0.5f }, { ampHold, 25.0f }, { ampDecay, 1200.0f }, { ampCurve, -0.50f },
                    { clickType, 1.0f }, { clickLevel, 0.18f }, { clickDecay, 5.0f }, { clickFreq, 1800.0f },
                    { clickFilter, 4800.0f }, { clickPosition, 0.0f }, { clickPreSat, 1.0f },
                    { driveType, 1.0f }, { drive, 0.46f }, { satLowpass, 2600.0f }, { driveMix, 0.90f },
                    { lpCutoff, 3200.0f }, { lpReso, 0.08f }, { hpCutoff, 20.0f }, { filterEnvAmt, 0.20f }, { filterEnvDec, 110.0f },
                    { subLevel, 0.58f }, { subDecay, 1650.0f }, { monoFreq, 150.0f },
                    { velToLevel, 0.50f }, { velToPitch, 0.12f }, { velToClick, 0.30f }, { humanize, 0.0f },
                    { outputGain, 0.5f }, { outputLimiter, 2.0f }
                }
            },
            {
                "808 & Sub", "Minimal Deep Sub",
                {
                    { pitchStart, 175.0f }, { pitchEnd, 44.0f }, { pitchDecay, 40.0f }, { pitchCurve, -0.76f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 0.0f }, { osc2Mix, 0.0f },
                    { ampAttack, 0.8f }, { ampHold, 10.0f }, { ampDecay, 360.0f }, { ampCurve, -0.60f },
                    { clickType, 1.0f }, { clickLevel, 0.24f }, { clickDecay, 6.0f }, { clickFreq, 1900.0f },
                    { clickFilter, 4500.0f }, { clickPosition, 0.0f }, { clickPreSat, 0.0f },
                    { driveType, 0.0f }, { drive, 0.14f }, { satLowpass, 6000.0f }, { driveMix, 0.70f },
                    { lpCutoff, 8000.0f }, { lpReso, 0.0f }, { hpCutoff, 22.0f }, { filterEnvAmt, 0.0f }, { filterEnvDec, 70.0f },
                    { subLevel, 0.50f }, { subDecay, 520.0f }, { monoFreq, 120.0f },
                    { velToLevel, 0.65f }, { velToPitch, 0.15f }, { velToClick, 0.35f }, { humanize, 0.04f },
                    { outputGain, 0.0f }, { outputLimiter, 2.0f }
                }
            },
            {
                "808 & Sub", "Boomy 808 Long",
                {
                    { pitchStart, 130.0f }, { pitchEnd, 38.9f }, { pitchDecay, 42.0f }, { pitchCurve, -0.72f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 0.0f }, { osc2Mix, 0.06f },
                    { ampAttack, 0.8f }, { ampHold, 30.0f }, { ampDecay, 1450.0f }, { ampCurve, -0.46f },
                    { clickType, 1.0f }, { clickLevel, 0.16f }, { clickDecay, 4.0f }, { clickFreq, 1400.0f },
                    { clickFilter, 3200.0f }, { clickPosition, 0.0f }, { clickPreSat, 1.0f },
                    { driveType, 2.0f }, { drive, 0.24f }, { satLowpass, 2200.0f }, { driveMix, 0.80f },
                    { lpCutoff, 4500.0f }, { lpReso, 0.0f }, { hpCutoff, 16.0f }, { filterEnvAmt, 0.0f }, { filterEnvDec, 100.0f },
                    { subLevel, 0.74f }, { subDecay, 2200.0f }, { monoFreq, 160.0f },
                    { velToLevel, 0.50f }, { velToPitch, 0.10f }, { velToClick, 0.20f }, { humanize, 0.02f },
                    { outputGain, 0.0f }, { outputLimiter, 2.0f }
                }
            },
            {
                "808 & Sub", "Distorted 808 Growl",
                {
                    { pitchStart, 190.0f }, { pitchEnd, 46.2f }, { pitchDecay, 36.0f }, { pitchCurve, -0.74f },
                    { snapToNote, 1.0f }, { keytrack, 1.0f }, { phaseReset, 1.0f }, { osc2Shape, 1.0f }, { osc2Mix, 0.34f },
                    { ampAttack, 0.3f }, { ampHold, 28.0f }, { ampDecay, 1050.0f }, { ampCurve, -0.40f },
                    { clickType, 2.0f }, { clickLevel, 0.26f }, { clickDecay, 6.0f }, { clickFreq, 2200.0f },
                    { clickFilter, 5500.0f }, { clickPosition, 0.0f }, { clickPreSat, 1.0f },
                    { driveType, 1.0f }, { drive, 0.68f }, { satLowpass, 1900.0f }, { driveMix, 0.92f },
                    { lpCutoff, 1600.0f }, { lpReso, 0.18f }, { hpCutoff, 22.0f }, { filterEnvAmt, 0.30f }, { filterEnvDec, 120.0f },
                    { subLevel, 0.64f }, { subDecay, 1400.0f }, { monoFreq, 150.0f },
                    { velToLevel, 0.45f }, { velToPitch, 0.15f }, { velToClick, 0.30f }, { humanize, 0.0f },
                    { outputGain, 0.4f }, { outputLimiter, 2.0f }
                }
            },
            {
                "808 & Sub", "Sub Drop Cinematic",
                {
                    { pitchStart, 115.0f }, { pitchEnd, 32.7f }, { pitchDecay, 260.0f }, { pitchCurve, -0.45f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 0.0f }, { osc2Mix, 0.08f },
                    { ampAttack, 2.2f }, { ampHold, 60.0f }, { ampDecay, 2100.0f }, { ampCurve, -0.48f },
                    { clickType, 0.0f }, { clickLevel, 0.14f }, { clickDecay, 18.0f }, { clickFreq, 900.0f },
                    { clickFilter, 1800.0f }, { clickPosition, 0.0f }, { clickPreSat, 1.0f },
                    { driveType, 0.0f }, { drive, 0.22f }, { satLowpass, 1400.0f }, { driveMix, 0.75f },
                    { lpCutoff, 2800.0f }, { lpReso, 0.0f }, { hpCutoff, 14.0f }, { filterEnvAmt, 0.0f }, { filterEnvDec, 200.0f },
                    { subLevel, 0.80f }, { subDecay, 2800.0f }, { monoFreq, 180.0f },
                    { velToLevel, 0.60f }, { velToPitch, 0.10f }, { velToClick, 0.25f }, { humanize, 0.0f },
                    { outputGain, 0.0f }, { outputLimiter, 2.0f }
                }
            },

            // =================================================================
            // 3. Techno & Heavy (6)
            // =================================================================
            {
                "Techno & Heavy", "Techno Warehouse",
                {
                    { pitchStart, 420.0f }, { pitchEnd, 46.2f }, { pitchDecay, 68.0f }, { pitchCurve, -0.52f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 1.0f }, { osc2Mix, 0.38f },
                    { ampAttack, 0.1f }, { ampHold, 18.0f }, { ampDecay, 340.0f }, { ampCurve, -0.25f },
                    { clickType, 2.0f }, { clickLevel, 0.52f }, { clickDecay, 14.0f }, { clickFreq, 3100.0f },
                    { clickFilter, 9200.0f }, { clickPosition, 0.8f }, { clickPreSat, 1.0f },
                    { driveType, 1.0f }, { drive, 0.62f }, { satLowpass, 5200.0f }, { driveMix, 1.0f },
                    { lpCutoff, 1800.0f }, { lpReso, 0.28f }, { hpCutoff, 26.0f }, { filterEnvAmt, 0.55f }, { filterEnvDec, 95.0f },
                    { subLevel, 0.45f }, { subDecay, 460.0f }, { monoFreq, 130.0f },
                    { velToLevel, 0.45f }, { velToPitch, 0.30f }, { velToClick, 0.50f }, { humanize, 0.10f },
                    { outputGain, 1.0f }, { outputLimiter, 2.0f }
                }
            },
            {
                "Techno & Heavy", "Industrial Hardclip",
                {
                    { pitchStart, 620.0f }, { pitchEnd, 52.0f }, { pitchDecay, 75.0f }, { pitchCurve, -0.42f },
                    { snapToNote, 0.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 1.0f }, { osc2Mix, 0.55f },
                    { ampAttack, 0.0f }, { ampHold, 24.0f }, { ampDecay, 380.0f }, { ampCurve, -0.15f },
                    { clickType, 0.0f }, { clickLevel, 0.65f }, { clickDecay, 16.0f }, { clickFreq, 3800.0f },
                    { clickFilter, 12000.0f }, { clickPosition, 1.8f }, { clickPreSat, 1.0f },
                    { driveType, 3.0f }, { drive, 0.80f }, { satLowpass, 4800.0f }, { driveMix, 1.0f },
                    { lpCutoff, 1100.0f }, { lpReso, 0.42f }, { hpCutoff, 30.0f }, { filterEnvAmt, 0.65f }, { filterEnvDec, 120.0f },
                    { subLevel, 0.40f }, { subDecay, 440.0f }, { monoFreq, 140.0f },
                    { velToLevel, 0.40f }, { velToPitch, 0.35f }, { velToClick, 0.55f }, { humanize, 0.12f },
                    { outputGain, 0.0f }, { outputLimiter, 2.0f }
                }
            },
            {
                "Techno & Heavy", "Acid Rumble",
                {
                    { pitchStart, 510.0f }, { pitchEnd, 43.7f }, { pitchDecay, 82.0f }, { pitchCurve, -0.46f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 1.0f }, { osc2Mix, 0.45f },
                    { ampAttack, 0.0f }, { ampHold, 22.0f }, { ampDecay, 460.0f }, { ampCurve, -0.32f },
                    { clickType, 2.0f }, { clickLevel, 0.42f }, { clickDecay, 12.0f }, { clickFreq, 2700.0f },
                    { clickFilter, 7200.0f }, { clickPosition, 0.6f }, { clickPreSat, 1.0f },
                    { driveType, 0.0f }, { drive, 0.68f }, { satLowpass, 3600.0f }, { driveMix, 1.0f },
                    { lpCutoff, 680.0f }, { lpReso, 0.52f }, { hpCutoff, 24.0f }, { filterEnvAmt, 0.72f }, { filterEnvDec, 140.0f },
                    { subLevel, 0.54f }, { subDecay, 580.0f }, { monoFreq, 140.0f },
                    { velToLevel, 0.45f }, { velToPitch, 0.25f }, { velToClick, 0.40f }, { humanize, 0.08f },
                    { outputGain, 0.5f }, { outputLimiter, 2.0f }
                }
            },
            {
                "Techno & Heavy", "Berlin Peaktime",
                {
                    { pitchStart, 380.0f }, { pitchEnd, 49.0f }, { pitchDecay, 54.0f }, { pitchCurve, -0.62f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 0.0f }, { osc2Mix, 0.28f },
                    { ampAttack, 0.1f }, { ampHold, 14.0f }, { ampDecay, 290.0f }, { ampCurve, -0.30f },
                    { clickType, 2.0f }, { clickLevel, 0.46f }, { clickDecay, 10.0f }, { clickFreq, 3000.0f },
                    { clickFilter, 8400.0f }, { clickPosition, 0.5f }, { clickPreSat, 1.0f },
                    { driveType, 1.0f }, { drive, 0.50f }, { satLowpass, 6200.0f }, { driveMix, 0.90f },
                    { lpCutoff, 4200.0f }, { lpReso, 0.18f }, { hpCutoff, 26.0f }, { filterEnvAmt, 0.35f }, { filterEnvDec, 75.0f },
                    { subLevel, 0.56f }, { subDecay, 510.0f }, { monoFreq, 135.0f },
                    { velToLevel, 0.45f }, { velToPitch, 0.22f }, { velToClick, 0.45f }, { humanize, 0.05f },
                    { outputGain, 0.8f }, { outputLimiter, 2.0f }
                }
            },
            {
                "Techno & Heavy", "Gabber Crunch",
                {
                    { pitchStart, 760.0f }, { pitchEnd, 55.0f }, { pitchDecay, 95.0f }, { pitchCurve, -0.35f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 1.0f }, { osc2Mix, 0.72f },
                    { ampAttack, 0.0f }, { ampHold, 38.0f }, { ampDecay, 320.0f }, { ampCurve, -0.05f },
                    { clickType, 1.0f }, { clickLevel, 0.58f }, { clickDecay, 12.0f }, { clickFreq, 4600.0f },
                    { clickFilter, 14000.0f }, { clickPosition, 0.0f }, { clickPreSat, 1.0f },
                    { driveType, 3.0f }, { drive, 0.92f }, { satLowpass, 6800.0f }, { driveMix, 1.0f },
                    { lpCutoff, 2400.0f }, { lpReso, 0.35f }, { hpCutoff, 32.0f }, { filterEnvAmt, 0.48f }, { filterEnvDec, 95.0f },
                    { subLevel, 0.25f }, { subDecay, 340.0f }, { monoFreq, 150.0f },
                    { velToLevel, 0.30f }, { velToPitch, 0.35f }, { velToClick, 0.40f }, { humanize, 0.04f },
                    { outputGain, 0.0f }, { outputLimiter, 2.0f }
                }
            },
            {
                "Techno & Heavy", "Dark Minimal Thud",
                {
                    { pitchStart, 220.0f }, { pitchEnd, 41.2f }, { pitchDecay, 46.0f }, { pitchCurve, -0.68f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 0.0f }, { osc2Mix, 0.16f },
                    { ampAttack, 0.6f }, { ampHold, 12.0f }, { ampDecay, 350.0f }, { ampCurve, -0.45f },
                    { clickType, 0.0f }, { clickLevel, 0.28f }, { clickDecay, 8.0f }, { clickFreq, 1100.0f },
                    { clickFilter, 2200.0f }, { clickPosition, 0.0f }, { clickPreSat, 1.0f },
                    { driveType, 2.0f }, { drive, 0.42f }, { satLowpass, 1800.0f }, { driveMix, 0.90f },
                    { lpCutoff, 950.0f }, { lpReso, 0.14f }, { hpCutoff, 22.0f }, { filterEnvAmt, 0.22f }, { filterEnvDec, 65.0f },
                    { subLevel, 0.52f }, { subDecay, 490.0f }, { monoFreq, 130.0f },
                    { velToLevel, 0.55f }, { velToPitch, 0.15f }, { velToClick, 0.30f }, { humanize, 0.06f },
                    { outputGain, 0.5f }, { outputLimiter, 2.0f }
                }
            },

            // =================================================================
            // 4. Hip-Hop & Lo-Fi (5)
            // =================================================================
            {
                "Hip-Hop & Lo-Fi", "Boom Bap Dusty",
                {
                    { pitchStart, 215.0f }, { pitchEnd, 55.0f }, { pitchDecay, 42.0f }, { pitchCurve, -0.60f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 0.0f }, { osc2Mix, 0.22f },
                    { ampAttack, 0.5f }, { ampHold, 8.0f }, { ampDecay, 210.0f }, { ampCurve, -0.42f },
                    { clickType, 0.0f }, { clickLevel, 0.38f }, { clickDecay, 13.0f }, { clickFreq, 1600.0f },
                    { clickFilter, 3600.0f }, { clickPosition, 1.4f }, { clickPreSat, 1.0f },
                    { driveType, 2.0f }, { drive, 0.48f }, { satLowpass, 3200.0f }, { driveMix, 0.90f },
                    { lpCutoff, 2800.0f }, { lpReso, 0.16f }, { hpCutoff, 34.0f }, { filterEnvAmt, 0.15f }, { filterEnvDec, 60.0f },
                    { subLevel, 0.20f }, { subDecay, 240.0f }, { monoFreq, 120.0f },
                    { velToLevel, 0.72f }, { velToPitch, 0.22f }, { velToClick, 0.48f }, { humanize, 0.28f },
                    { outputGain, 0.4f }, { outputLimiter, 1.0f }
                }
            },
            {
                "Hip-Hop & Lo-Fi", "Lo-Fi Vinyl Thump",
                {
                    { pitchStart, 165.0f }, { pitchEnd, 51.9f }, { pitchDecay, 36.0f }, { pitchCurve, -0.66f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 0.0f }, { osc2Shape, 0.0f }, { osc2Mix, 0.15f },
                    { ampAttack, 1.4f }, { ampHold, 6.0f }, { ampDecay, 195.0f }, { ampCurve, -0.52f },
                    { clickType, 0.0f }, { clickLevel, 0.24f }, { clickDecay, 14.0f }, { clickFreq, 1200.0f },
                    { clickFilter, 2100.0f }, { clickPosition, 0.5f }, { clickPreSat, 1.0f },
                    { driveType, 2.0f }, { drive, 0.36f }, { satLowpass, 2000.0f }, { driveMix, 0.85f },
                    { lpCutoff, 1400.0f }, { lpReso, 0.08f }, { hpCutoff, 36.0f }, { filterEnvAmt, 0.08f }, { filterEnvDec, 55.0f },
                    { subLevel, 0.18f }, { subDecay, 215.0f }, { monoFreq, 140.0f },
                    { velToLevel, 0.75f }, { velToPitch, 0.18f }, { velToClick, 0.40f }, { humanize, 0.36f },
                    { outputGain, 0.2f }, { outputLimiter, 1.0f }
                }
            },
            {
                "Hip-Hop & Lo-Fi", "West Coast Knock",
                {
                    { pitchStart, 310.0f }, { pitchEnd, 49.0f }, { pitchDecay, 46.0f }, { pitchCurve, -0.65f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 0.0f }, { osc2Mix, 0.18f },
                    { ampAttack, 0.2f }, { ampHold, 10.0f }, { ampDecay, 240.0f }, { ampCurve, -0.38f },
                    { clickType, 2.0f }, { clickLevel, 0.44f }, { clickDecay, 8.5f }, { clickFreq, 2600.0f },
                    { clickFilter, 7400.0f }, { clickPosition, 0.8f }, { clickPreSat, 1.0f },
                    { driveType, 1.0f }, { drive, 0.42f }, { satLowpass, 6800.0f }, { driveMix, 0.90f },
                    { lpCutoff, 9500.0f }, { lpReso, 0.12f }, { hpCutoff, 28.0f }, { filterEnvAmt, 0.18f }, { filterEnvDec, 60.0f },
                    { subLevel, 0.36f }, { subDecay, 310.0f }, { monoFreq, 120.0f },
                    { velToLevel, 0.62f }, { velToPitch, 0.24f }, { velToClick, 0.46f }, { humanize, 0.10f },
                    { outputGain, 0.5f }, { outputLimiter, 2.0f }
                }
            },
            {
                "Hip-Hop & Lo-Fi", "Drill Glide 808",
                {
                    { pitchStart, 220.0f }, { pitchEnd, 43.7f }, { pitchDecay, 28.0f }, { pitchCurve, -0.80f },
                    { snapToNote, 1.0f }, { keytrack, 1.0f }, { phaseReset, 1.0f }, { osc2Shape, 1.0f }, { osc2Mix, 0.24f },
                    { ampAttack, 0.2f }, { ampHold, 22.0f }, { ampDecay, 960.0f }, { ampCurve, -0.45f },
                    { clickType, 1.0f }, { clickLevel, 0.28f }, { clickDecay, 4.5f }, { clickFreq, 2400.0f },
                    { clickFilter, 6200.0f }, { clickPosition, 0.0f }, { clickPreSat, 1.0f },
                    { driveType, 1.0f }, { drive, 0.56f }, { satLowpass, 2400.0f }, { driveMix, 0.88f },
                    { lpCutoff, 2200.0f }, { lpReso, 0.14f }, { hpCutoff, 20.0f }, { filterEnvAmt, 0.24f }, { filterEnvDec, 85.0f },
                    { subLevel, 0.62f }, { subDecay, 1300.0f }, { monoFreq, 150.0f },
                    { velToLevel, 0.48f }, { velToPitch, 0.14f }, { velToClick, 0.35f }, { humanize, 0.0f },
                    { outputGain, 0.5f }, { outputLimiter, 2.0f }
                }
            },
            {
                "Hip-Hop & Lo-Fi", "Neo-Soul Soft",
                {
                    { pitchStart, 160.0f }, { pitchEnd, 55.0f }, { pitchDecay, 30.0f }, { pitchCurve, -0.72f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 0.0f }, { osc2Mix, 0.05f },
                    { ampAttack, 1.1f }, { ampHold, 4.0f }, { ampDecay, 175.0f }, { ampCurve, -0.58f },
                    { clickType, 0.0f }, { clickLevel, 0.22f }, { clickDecay, 9.0f }, { clickFreq, 1450.0f },
                    { clickFilter, 3200.0f }, { clickPosition, 0.4f }, { clickPreSat, 0.0f },
                    { driveType, 2.0f }, { drive, 0.18f }, { satLowpass, 4500.0f }, { driveMix, 0.65f },
                    { lpCutoff, 5200.0f }, { lpReso, 0.0f }, { hpCutoff, 32.0f }, { filterEnvAmt, 0.0f }, { filterEnvDec, 50.0f },
                    { subLevel, 0.22f }, { subDecay, 220.0f }, { monoFreq, 110.0f },
                    { velToLevel, 0.86f }, { velToPitch, 0.25f }, { velToClick, 0.60f }, { humanize, 0.26f },
                    { outputGain, 0.0f }, { outputLimiter, 1.0f }
                }
            },

            // =================================================================
            // 5. Pop, Funk & Acoustic (5)
            // =================================================================
            {
                "Pop, Funk & Acoustic", "Tight Pop Funk",
                {
                    { pitchStart, 220.0f }, { pitchEnd, 58.3f }, { pitchDecay, 35.0f }, { pitchCurve, -0.72f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 0.0f }, { osc2Mix, 0.08f },
                    { ampAttack, 0.3f }, { ampHold, 4.0f }, { ampDecay, 165.0f }, { ampCurve, -0.52f },
                    { clickType, 2.0f }, { clickLevel, 0.44f }, { clickDecay, 8.0f }, { clickFreq, 3200.0f },
                    { clickFilter, 9500.0f }, { clickPosition, 0.5f }, { clickPreSat, 0.0f },
                    { driveType, 2.0f }, { drive, 0.22f }, { satLowpass, 10000.0f }, { driveMix, 0.80f },
                    { lpCutoff, 15000.0f }, { lpReso, 0.05f }, { hpCutoff, 34.0f }, { filterEnvAmt, 0.0f }, { filterEnvDec, 60.0f },
                    { subLevel, 0.18f }, { subDecay, 190.0f }, { monoFreq, 110.0f },
                    { velToLevel, 0.78f }, { velToPitch, 0.22f }, { velToClick, 0.52f }, { humanize, 0.18f },
                    { outputGain, 0.0f }, { outputLimiter, 1.0f }
                }
            },
            {
                "Pop, Funk & Acoustic", "Acoustic Dry Punch",
                {
                    { pitchStart, 195.0f }, { pitchEnd, 61.7f }, { pitchDecay, 28.0f }, { pitchCurve, -0.66f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 0.0f }, { osc2Mix, 0.14f },
                    { ampAttack, 0.6f }, { ampHold, 2.0f }, { ampDecay, 140.0f }, { ampCurve, -0.55f },
                    { clickType, 0.0f }, { clickLevel, 0.42f }, { clickDecay, 10.0f }, { clickFreq, 2100.0f },
                    { clickFilter, 6200.0f }, { clickPosition, 1.0f }, { clickPreSat, 0.0f },
                    { driveType, 2.0f }, { drive, 0.18f }, { satLowpass, 8000.0f }, { driveMix, 0.70f },
                    { lpCutoff, 10500.0f }, { lpReso, 0.06f }, { hpCutoff, 38.0f }, { filterEnvAmt, 0.08f }, { filterEnvDec, 45.0f },
                    { subLevel, 0.12f }, { subDecay, 160.0f }, { monoFreq, 100.0f },
                    { velToLevel, 0.85f }, { velToPitch, 0.28f }, { velToClick, 0.60f }, { humanize, 0.24f },
                    { outputGain, 0.0f }, { outputLimiter, 1.0f }
                }
            },
            {
                "Pop, Funk & Acoustic", "Disco Four-on-Floor",
                {
                    { pitchStart, 245.0f }, { pitchEnd, 55.0f }, { pitchDecay, 44.0f }, { pitchCurve, -0.64f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 0.0f }, { osc2Mix, 0.12f },
                    { ampAttack, 0.4f }, { ampHold, 8.0f }, { ampDecay, 225.0f }, { ampCurve, -0.44f },
                    { clickType, 2.0f }, { clickLevel, 0.36f }, { clickDecay, 8.5f }, { clickFreq, 2700.0f },
                    { clickFilter, 7200.0f }, { clickPosition, 0.6f }, { clickPreSat, 1.0f },
                    { driveType, 2.0f }, { drive, 0.28f }, { satLowpass, 7500.0f }, { driveMix, 0.82f },
                    { lpCutoff, 11000.0f }, { lpReso, 0.08f }, { hpCutoff, 32.0f }, { filterEnvAmt, 0.10f }, { filterEnvDec, 55.0f },
                    { subLevel, 0.24f }, { subDecay, 260.0f }, { monoFreq, 115.0f },
                    { velToLevel, 0.70f }, { velToPitch, 0.20f }, { velToClick, 0.44f }, { humanize, 0.14f },
                    { outputGain, 0.2f }, { outputLimiter, 1.0f }
                }
            },
            {
                "Pop, Funk & Acoustic", "Rock Beater Click",
                {
                    { pitchStart, 230.0f }, { pitchEnd, 61.7f }, { pitchDecay, 26.0f }, { pitchCurve, -0.74f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 1.0f }, { osc2Mix, 0.16f },
                    { ampAttack, 0.2f }, { ampHold, 4.0f }, { ampDecay, 155.0f }, { ampCurve, -0.48f },
                    { clickType, 2.0f }, { clickLevel, 0.62f }, { clickDecay, 7.5f }, { clickFreq, 3900.0f },
                    { clickFilter, 11500.0f }, { clickPosition, 1.6f }, { clickPreSat, 0.0f },
                    { driveType, 1.0f }, { drive, 0.34f }, { satLowpass, 8800.0f }, { driveMix, 0.85f },
                    { lpCutoff, 12000.0f }, { lpReso, 0.10f }, { hpCutoff, 36.0f }, { filterEnvAmt, 0.14f }, { filterEnvDec, 42.0f },
                    { subLevel, 0.16f }, { subDecay, 170.0f }, { monoFreq, 110.0f },
                    { velToLevel, 0.82f }, { velToPitch, 0.26f }, { velToClick, 0.64f }, { humanize, 0.20f },
                    { outputGain, 0.3f }, { outputLimiter, 2.0f }
                }
            },
            {
                "Pop, Funk & Acoustic", "Indie Muffled Felt",
                {
                    { pitchStart, 170.0f }, { pitchEnd, 58.3f }, { pitchDecay, 32.0f }, { pitchCurve, -0.62f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 0.0f }, { osc2Mix, 0.10f },
                    { ampAttack, 1.3f }, { ampHold, 3.0f }, { ampDecay, 150.0f }, { ampCurve, -0.56f },
                    { clickType, 0.0f }, { clickLevel, 0.22f }, { clickDecay, 12.0f }, { clickFreq, 1150.0f },
                    { clickFilter, 2400.0f }, { clickPosition, 0.8f }, { clickPreSat, 1.0f },
                    { driveType, 2.0f }, { drive, 0.24f }, { satLowpass, 2800.0f }, { driveMix, 0.75f },
                    { lpCutoff, 2200.0f }, { lpReso, 0.05f }, { hpCutoff, 38.0f }, { filterEnvAmt, 0.06f }, { filterEnvDec, 45.0f },
                    { subLevel, 0.14f }, { subDecay, 175.0f }, { monoFreq, 100.0f },
                    { velToLevel, 0.88f }, { velToPitch, 0.22f }, { velToClick, 0.55f }, { humanize, 0.30f },
                    { outputGain, 0.0f }, { outputLimiter, 1.0f }
                }
            },

            // =================================================================
            // 6. Electro & FX (4)
            // =================================================================
            {
                "Electro & FX", "Electro Laser Zap",
                {
                    { pitchStart, 980.0f }, { pitchEnd, 48.0f }, { pitchDecay, 88.0f }, { pitchCurve, -0.82f },
                    { snapToNote, 0.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 1.0f }, { osc2Mix, 0.25f },
                    { ampAttack, 0.0f }, { ampHold, 10.0f }, { ampDecay, 280.0f }, { ampCurve, -0.40f },
                    { clickType, 1.0f }, { clickLevel, 0.35f }, { clickDecay, 15.0f }, { clickFreq, 4200.0f },
                    { clickFilter, 14000.0f }, { clickPosition, 0.0f }, { clickPreSat, 1.0f },
                    { driveType, 0.0f }, { drive, 0.32f }, { satLowpass, 15000.0f }, { driveMix, 1.0f },
                    { lpCutoff, 18000.0f }, { lpReso, 0.18f }, { hpCutoff, 24.0f }, { filterEnvAmt, 0.25f }, { filterEnvDec, 90.0f },
                    { subLevel, 0.30f }, { subDecay, 360.0f }, { monoFreq, 120.0f },
                    { velToLevel, 0.55f }, { velToPitch, 0.35f }, { velToClick, 0.35f }, { humanize, 0.0f },
                    { outputGain, 0.0f }, { outputLimiter, 2.0f }
                }
            },
            {
                "Electro & FX", "Synthwave 80s Punch",
                {
                    { pitchStart, 340.0f }, { pitchEnd, 55.0f }, { pitchDecay, 50.0f }, { pitchCurve, -0.60f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 0.0f }, { osc2Mix, 0.20f },
                    { ampAttack, 0.2f }, { ampHold, 12.0f }, { ampDecay, 250.0f }, { ampCurve, -0.34f },
                    { clickType, 0.0f }, { clickLevel, 0.50f }, { clickDecay, 11.0f }, { clickFreq, 2900.0f },
                    { clickFilter, 7800.0f }, { clickPosition, 1.0f }, { clickPreSat, 1.0f },
                    { driveType, 2.0f }, { drive, 0.38f }, { satLowpass, 7200.0f }, { driveMix, 0.90f },
                    { lpCutoff, 9000.0f }, { lpReso, 0.12f }, { hpCutoff, 28.0f }, { filterEnvAmt, 0.16f }, { filterEnvDec, 65.0f },
                    { subLevel, 0.28f }, { subDecay, 290.0f }, { monoFreq, 120.0f },
                    { velToLevel, 0.58f }, { velToPitch, 0.22f }, { velToClick, 0.45f }, { humanize, 0.08f },
                    { outputGain, 0.4f }, { outputLimiter, 1.0f }
                }
            },
            {
                "Electro & FX", "DnB Neuro Punch",
                {
                    { pitchStart, 460.0f }, { pitchEnd, 65.4f }, { pitchDecay, 28.0f }, { pitchCurve, -0.78f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 1.0f }, { osc2Mix, 0.24f },
                    { ampAttack, 0.0f }, { ampHold, 5.0f }, { ampDecay, 130.0f }, { ampCurve, -0.46f },
                    { clickType, 2.0f }, { clickLevel, 0.58f }, { clickDecay, 6.0f }, { clickFreq, 4100.0f },
                    { clickFilter, 13500.0f }, { clickPosition, 0.6f }, { clickPreSat, 0.0f },
                    { driveType, 0.0f }, { drive, 0.44f }, { satLowpass, 11500.0f }, { driveMix, 0.95f },
                    { lpCutoff, 14500.0f }, { lpReso, 0.10f }, { hpCutoff, 42.0f }, { filterEnvAmt, 0.18f }, { filterEnvDec, 38.0f },
                    { subLevel, 0.12f }, { subDecay, 145.0f }, { monoFreq, 130.0f },
                    { velToLevel, 0.50f }, { velToPitch, 0.25f }, { velToClick, 0.50f }, { humanize, 0.0f },
                    { outputGain, 0.6f }, { outputLimiter, 2.0f }
                }
            },
            {
                "Electro & FX", "Psytrance Rolling",
                {
                    { pitchStart, 840.0f }, { pitchEnd, 49.0f }, { pitchDecay, 36.0f }, { pitchCurve, -0.86f },
                    { snapToNote, 1.0f }, { keytrack, 0.0f }, { phaseReset, 1.0f }, { osc2Shape, 0.0f }, { osc2Mix, 0.06f },
                    { ampAttack, 0.0f }, { ampHold, 6.0f }, { ampDecay, 155.0f }, { ampCurve, -0.52f },
                    { clickType, 1.0f }, { clickLevel, 0.42f }, { clickDecay, 5.0f }, { clickFreq, 3800.0f },
                    { clickFilter, 12000.0f }, { clickPosition, 0.0f }, { clickPreSat, 0.0f },
                    { driveType, 0.0f }, { drive, 0.24f }, { satLowpass, 10500.0f }, { driveMix, 0.85f },
                    { lpCutoff, 16000.0f }, { lpReso, 0.06f }, { hpCutoff, 30.0f }, { filterEnvAmt, 0.0f }, { filterEnvDec, 45.0f },
                    { subLevel, 0.22f }, { subDecay, 170.0f }, { monoFreq, 140.0f },
                    { velToLevel, 0.35f }, { velToPitch, 0.15f }, { velToClick, 0.30f }, { humanize, 0.0f },
                    { outputGain, 0.5f }, { outputLimiter, 2.0f }
                }
            }
        };

        return presets;
    }

    /** Initializes external preset directory, auto-seeding any missing factory XMLs
        without overwriting existing user-edited presets.
    */
    void initialize()
    {
        std::lock_guard<std::mutex> lock (mutex_);

        const auto rootDir = getPresetsRootDirectory();
        rootDir.createDirectory();
        getUserPresetsDirectory().createDirectory();

        writeMissingFactoryPresetsLocked();
        rescanLocked();

        if (! presets_.empty())
        {
            int defIdx = findIndexByRelativePathLocked ("Club & House/Modern Punch");
            if (defIdx < 0)
                defIdx = 0;
            currentIndex_ = defIdx;
            currentRelativePath_ = presets_[static_cast<size_t> (defIdx)].relativePath;
        }
    }

    /** Restores all factory XML presets without touching user files or folders. */
    void restoreFactoryPresets()
    {
        std::lock_guard<std::mutex> lock (mutex_);
        getPresetsRootDirectory().createDirectory();
        getUserPresetsDirectory().createDirectory();
        writeFactoryPresetsLocked (true);
        rescanLocked();
    }

    void rescan()
    {
        std::lock_guard<std::mutex> lock (mutex_);
        rescanLocked();
    }

    int getNumPresets() const
    {
        std::lock_guard<std::mutex> lock (mutex_);
        return static_cast<int> (presets_.size());
    }

    int getCurrentPresetIndex() const
    {
        std::lock_guard<std::mutex> lock (mutex_);
        return currentIndex_;
    }

    juce::String getCurrentPresetName() const
    {
        std::lock_guard<std::mutex> lock (mutex_);
        if (currentIndex_ >= 0 && currentIndex_ < static_cast<int> (presets_.size()))
            return presets_[static_cast<size_t> (currentIndex_)].name;
        if (currentRelativePath_.isNotEmpty())
            return currentRelativePath_.fromLastOccurrenceOf ("/", false, false);
        return "Init";
    }

    juce::String getCurrentPresetRelativePath() const
    {
        std::lock_guard<std::mutex> lock (mutex_);
        return currentRelativePath_;
    }

    juce::String getPresetDisplayPath (int index) const
    {
        std::lock_guard<std::mutex> lock (mutex_);
        if (index < 0 || index >= static_cast<int> (presets_.size()))
            return "Init";
        return presets_[static_cast<size_t> (index)].relativePath.replace ("/", " / ");
    }

    void setCurrentPresetByRelativePath (const juce::String& relPath, int fallbackIndex = 0)
    {
        std::lock_guard<std::mutex> lock (mutex_);
        if (relPath.isNotEmpty())
        {
            const int found = findIndexByRelativePathLocked (relPath);
            if (found >= 0)
            {
                currentIndex_ = found;
                currentRelativePath_ = presets_[static_cast<size_t> (found)].relativePath;
                return;
            }
            currentIndex_ = -1;
            currentRelativePath_ = relPath;
            return;
        }

        if (! presets_.empty())
        {
            const int clamped = std::clamp (fallbackIndex, 0, static_cast<int> (presets_.size()) - 1);
            currentIndex_ = clamped;
            currentRelativePath_ = presets_[static_cast<size_t> (clamped)].relativePath;
        }
    }

    bool loadPresetByIndex (juce::AudioProcessorValueTreeState& apvts, int index,
                            bool lockOutput = false, juce::String* outSamplePath = nullptr)
    {
        juce::File file;
        {
            std::lock_guard<std::mutex> lock (mutex_);
            if (presets_.empty())
                return false;
            const int clamped = std::clamp (index, 0, static_cast<int> (presets_.size()) - 1);
            file = presets_[static_cast<size_t> (clamped)].file;
            currentIndex_ = clamped;
            currentRelativePath_ = presets_[static_cast<size_t> (clamped)].relativePath;
        }
        return loadPresetFromFile (apvts, file, lockOutput, outSamplePath);
    }

    bool loadPresetFromFile (juce::AudioProcessorValueTreeState& apvts,
                             const juce::File& file,
                             bool lockOutput = false,
                             juce::String* outSamplePath = nullptr)
    {
        auto xml = juce::XmlDocument::parse (file);
        if (xml == nullptr || ! xml->hasTagName (kXmlRootTag))
            return false;

        std::map<juce::String, float> loadedValues;
        for (auto* child : xml->getChildWithTagNameIterator ("PARAM"))
        {
            const auto id = child->getStringAttribute ("id");
            if (id.isNotEmpty() && child->hasAttribute ("value"))
                loadedValues[id] = static_cast<float> (child->getDoubleAttribute ("value"));
        }

        for (const char* paramID : BoomulatorParams::kAllPresetParams)
        {
            if (lockOutput && std::strcmp (paramID, BoomulatorParams::outputGain) == 0)
                continue;

            auto* param = apvts.getParameter (paramID);
            if (param == nullptr)
                continue;

            const auto it = loadedValues.find (juce::String (paramID));
            if (it != loadedValues.end())
                param->setValueNotifyingHost (param->convertTo0to1 (it->second));
            else
                param->setValueNotifyingHost (param->getDefaultValue());
        }

        if (outSamplePath != nullptr)
        {
            if (auto* sampleElem = xml->getChildByName ("SAMPLE"))
                *outSamplePath = sampleElem->getStringAttribute ("path");
            else
                outSamplePath->clear();
        }

        {
            std::lock_guard<std::mutex> lock (mutex_);
            const int idx = findIndexByFileLocked (file);
            if (idx >= 0)
            {
                currentIndex_ = idx;
                currentRelativePath_ = presets_[static_cast<size_t> (idx)].relativePath;
            }
            else
            {
                currentIndex_ = -1;
                currentRelativePath_ = makeRelativePath (file);
            }
        }
        return true;
    }

    bool savePresetToFile (const juce::AudioProcessorValueTreeState& apvts,
                           const juce::File& targetFile,
                           const juce::String& samplePath = {})
    {
        auto file = targetFile;
        if (! file.hasFileExtension (".xml"))
            file = file.withFileExtension (".xml");

        file.getParentDirectory().createDirectory();

        auto xml = std::make_unique<juce::XmlElement> (kXmlRootTag);
        xml->setAttribute ("formatVersion", kFormatVersion);
        xml->setAttribute ("plugin", kPluginTitle);

        for (const char* paramID : BoomulatorParams::kAllPresetParams)
        {
            if (auto* rawPtr = apvts.getRawParameterValue (paramID))
            {
                const float rawVal = rawPtr->load (std::memory_order_relaxed);
                auto* pElem = xml->createNewChildElement ("PARAM");
                pElem->setAttribute ("id", paramID);
                pElem->setAttribute ("value", formatFloat (rawVal));
            }
        }

        if (samplePath.isNotEmpty())
        {
            auto* sElem = xml->createNewChildElement ("SAMPLE");
            sElem->setAttribute ("path", samplePath);
        }

        if (! xml->writeTo (file))
            return false;

        std::lock_guard<std::mutex> lock (mutex_);
        rescanLocked();
        const int idx = findIndexByFileLocked (file);
        if (idx >= 0)
        {
            currentIndex_ = idx;
            currentRelativePath_ = presets_[static_cast<size_t> (idx)].relativePath;
        }
        else
        {
            currentIndex_ = -1;
            currentRelativePath_ = file.getFileNameWithoutExtension();
        }
        return true;
    }

    void populatePopupMenu (juce::PopupMenu& menu, int presetIdBase = 100) const
    {
        std::lock_guard<std::mutex> lock (mutex_);
        populateMenuRecursive (menu, rootNode_, presetIdBase);
    }

    juce::File getSuggestedSaveDirectory() const
    {
        const auto userDir = getUserPresetsDirectory();
        userDir.createDirectory();

        std::lock_guard<std::mutex> lock (mutex_);
        if (currentIndex_ >= 0 && currentIndex_ < static_cast<int> (presets_.size()))
        {
            const auto parent = presets_[static_cast<size_t> (currentIndex_)].file.getParentDirectory();
            if (parent.isDirectory() && ! isFactoryCategoryName (parent.getFileName()))
                return parent;
        }
        return userDir;
    }

private:
    static bool isFactoryCategoryName (const juce::String& folderName)
    {
        for (const auto& fp : getFactoryPresets())
        {
            if (folderName.equalsIgnoreCase (fp.category))
                return true;
        }
        return folderName.equalsIgnoreCase ("Factory");
    }

    static juce::String formatFloat (float v)
    {
        if (std::abs (v - std::round (v)) < 1.0e-4f)
            return juce::String (v, 1);
        return juce::String (v, 3).trimCharactersAtEnd ("0");
    }

    static juce::String makeRelativePath (const juce::File& file)
    {
        const auto root = getPresetsRootDirectory();
        if (file.isAChildOf (root))
        {
            auto rel = file.getRelativePathFrom (root).replaceCharacter ('\\', '/');
            if (rel.endsWithIgnoreCase (".xml"))
                rel = rel.dropLastCharacters (4);
            return rel;
        }
        return file.getFileNameWithoutExtension();
    }

    static bool isValidPresetXmlFile (const juce::File& file)
    {
        if (! file.existsAsFile() || ! file.hasFileExtension (".xml"))
            return false;

        juce::FileInputStream in (file);
        if (! in.openedOk())
            return false;

        char header[256] {};
        const int bytesRead = in.read (header, static_cast<int> (sizeof (header) - 1));
        if (bytesRead <= 0)
            return false;

        return juce::String::fromUTF8 (header, bytesRead).contains (kXmlRootTag);
    }

    static std::unique_ptr<juce::XmlElement> buildXmlFromFactoryPreset (const FactoryPreset& p)
    {
        auto xml = std::make_unique<juce::XmlElement> (kXmlRootTag);
        xml->setAttribute ("formatVersion", kFormatVersion);
        xml->setAttribute ("plugin", kPluginTitle);

        for (const char* paramID : BoomulatorParams::kAllPresetParams)
        {
            const auto it = p.values.find (paramID);
            if (it != p.values.end())
            {
                auto* e = xml->createNewChildElement ("PARAM");
                e->setAttribute ("id", paramID);
                e->setAttribute ("value", formatFloat (it->second));
            }
        }
        return xml;
    }

    void writeMissingFactoryPresetsLocked()
    {
        writeFactoryPresetsLocked (false);
    }

    void writeFactoryPresetsLocked (bool overwriteExisting)
    {
        const auto root = getPresetsRootDirectory();
        for (const auto& fp : getFactoryPresets())
        {
            const auto catDir = (fp.category != nullptr && fp.category[0] != '\0')
                              ? root.getChildFile (fp.category)
                              : root;
            catDir.createDirectory();
            const auto file = catDir.getChildFile (juce::String (fp.name) + ".xml");
            if (! overwriteExisting && file.existsAsFile())
                continue;
            if (auto xml = buildXmlFromFactoryPreset (fp))
                xml->writeTo (file);
        }
    }

    void rescanLocked()
    {
        const juce::String prevRelPath = currentRelativePath_;

        presets_.clear();
        rootNode_ = FolderNode {};
        rootNode_.name = kPresetsDir;

        const auto root = getPresetsRootDirectory();
        if (root.isDirectory())
            scanDirectoryRecursiveLocked (root, rootNode_, 0);

        if (prevRelPath.isNotEmpty())
            currentIndex_ = findIndexByRelativePathLocked (prevRelPath);
        else
            currentIndex_ = presets_.empty() ? -1 : 0;
    }

    void scanDirectoryRecursiveLocked (const juce::File& dir, FolderNode& node, int depth)
    {
        if (depth > 8)
            return;

        auto childDirs = dir.findChildFiles (juce::File::findDirectories, false);
        std::sort (childDirs.begin(), childDirs.end(),
                   [] (const juce::File& a, const juce::File& b)
                   {
                       return a.getFileName().compareNatural (b.getFileName()) < 0;
                   });

        for (const auto& subDir : childDirs)
        {
            if (subDir.isSymbolicLink() || subDir.getFileName().startsWithChar ('.'))
                continue;

            FolderNode subNode;
            subNode.name = subDir.getFileName();
            scanDirectoryRecursiveLocked (subDir, subNode, depth + 1);

            if (! subNode.presetIndices.empty() || ! subNode.subFolders.empty())
                node.subFolders.push_back (std::move (subNode));
        }

        auto childFiles = dir.findChildFiles (juce::File::findFiles, false, "*.xml");
        std::sort (childFiles.begin(), childFiles.end(),
                   [] (const juce::File& a, const juce::File& b)
                   {
                       return a.getFileNameWithoutExtension().compareNatural (b.getFileNameWithoutExtension()) < 0;
                   });

        for (const auto& f : childFiles)
        {
            if (! isValidPresetXmlFile (f))
                continue;

            const int idx = static_cast<int> (presets_.size());
            PresetEntry entry;
            entry.file = f;
            entry.name = f.getFileNameWithoutExtension();
            entry.relativePath = makeRelativePath (f);
            presets_.push_back (std::move (entry));
            node.presetIndices.push_back (idx);
        }
    }

    void populateMenuRecursive (juce::PopupMenu& menu, const FolderNode& node, int presetIdBase) const
    {
        for (const auto& sub : node.subFolders)
        {
            juce::PopupMenu subMenu;
            populateMenuRecursive (subMenu, sub, presetIdBase);
            menu.addSubMenu (sub.name, subMenu);
        }

        if (! node.subFolders.empty() && ! node.presetIndices.empty())
            menu.addSeparator();

        for (int idx : node.presetIndices)
        {
            const bool isCurrent = (idx == currentIndex_);
            menu.addItem (presetIdBase + idx,
                          presets_[static_cast<size_t> (idx)].name,
                          true,
                          isCurrent);
        }
    }

    int findIndexByRelativePathLocked (const juce::String& relPath) const
    {
        for (size_t i = 0; i < presets_.size(); ++i)
        {
            if (presets_[i].relativePath.equalsIgnoreCase (relPath))
                return static_cast<int> (i);
        }
        return -1;
    }

    int findIndexByFileLocked (const juce::File& file) const
    {
        for (size_t i = 0; i < presets_.size(); ++i)
        {
            if (presets_[i].file == file)
                return static_cast<int> (i);
        }
        return -1;
    }

    mutable std::mutex mutex_;
    std::vector<PresetEntry> presets_;
    FolderNode rootNode_;
    int currentIndex_ = -1;
    juce::String currentRelativePath_;
};

} // namespace BoomulatorPresets
