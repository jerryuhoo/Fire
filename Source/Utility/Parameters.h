/*
  ==============================================================================

    Parameters.h
    Created: 15 Sep 2025 12:06:38am
    Author:  Yifeng Yu

  ==============================================================================
*/

#pragma once
#include "../GUI/InterfaceDefines.h"
#include "InsertParameters.h"
#include "CloudsParameters.h"
#include "ModulationEffectParameters.h"
#include "ResonatorParameters.h"
#include "DriveCompensationParameters.h"
#include "EqParameters.h"
#include "ModuleOrder.h"
#include "CoreModuleParameters.h"
#include "AnalogShapeParameters.h"
#include "ReverbModelParameters.h"
#include "DynamicEqParameters.h"
#include "ParallelChainParameters.h"
#include "juce_audio_processors/juce_audio_processors.h"
#include "juce_core/juce_core.h"
#include <array>
#include <cstdint>
#include <vector>

// =============================================================================
// SHARED ENUMS
// =============================================================================

// Enum for LFO editing tool/mode.
enum class LfoEditMode
{
    PointEdit, // Mode for editing points and curvatures
    BrushPaint // Mode for painting preset shapes
};

// Enum for LFO preset shapes, used as "brushes" in BrushPaint mode.
enum class LfoPresetShape
{
    SawUp = 1,
    SawDown,
    SineConvex,
    SineConcave,
    SquareHigh,
    SquareLow,
    UserDraw
};

// Enum for filter slope steepness.
enum Slope
{
    Slope_12,
    Slope_24,
    Slope_36,
    Slope_48
};

// =============================================================================
// DATA STRUCTURES
// =============================================================================

// A struct to hold all necessary info for a modulatable parameter.
struct ModulatableParameterInfo
{
    juce::String name; // The UI-facing name, e.g., "Drive"
    juce::String idBase; // The processor-facing ID base, e.g., "drive"
};

// A struct representing a final modulation target for UI lists.
struct ModulationTarget
{
    juce::String displayText; // e.g., "Drive (Band 1)"
    juce::String parameterID; // e.g., "drive_0"
};

struct MeterValues
{
    float inputRMS_L { 0.0f }, inputRMS_R { 0.0f };
    float inputPeak_L { 0.0f }, inputPeak_R { 0.0f };
    float outputRMS_L { 0.0f }, outputRMS_R { 0.0f };
    float outputPeak_L { 0.0f }, outputPeak_R { 0.0f };

    std::array<float, 4> bandInputRMS_L { 0.0f }, bandInputRMS_R { 0.0f };
    std::array<float, 4> bandInputPeak_L { 0.0f }, bandInputPeak_R { 0.0f };
    std::array<float, 4> bandOutputRMS_L { 0.0f }, bandOutputRMS_R { 0.0f };
    std::array<float, 4> bandOutputPeak_L { 0.0f }, bandOutputPeak_R { 0.0f };
    std::array<float, 4> ottInputLevelDb { -120.0f, -120.0f, -120.0f, -120.0f };
    std::array<float, 4> ottGainChangeDb {};
    std::array<float, 4> ottDynamicsActivityDb {};

    // Global-only packets retain the last band payload for lock-free copying,
    // but consumers must not treat those historical values as a new reading.
    bool bandLevelsAreFresh { true };
};

struct DistortionGraphValues
{
    // The band index and its publication generation are encoded in one token.
    // Keeping this value indivisible lets the audio thread select the source
    // and label the packet from the same atomic snapshot.
    std::uint64_t sourceToken { 0 };
    int mode = 0;
    float rec = 0.0f;
    float mix = 1.0f;
    float bias = 0.0f;
    float drive = 1.0f; // This will be the final value AFTER safe mode
    float rateDivide = 1.0f;
};

struct ModulatedFilterValues
{
    // Identifies the editor presentation session which requested this packet.
    // A newly shown FilterControl accepts only packets published after it
    // advanced the processor-owned epoch, so FIFO backlog from a hidden or
    // destroyed editor can never become the first displayed frame.
    std::uint64_t captureEpoch { 0 };
    float lowCutFreq { 20.0f };
    float lowCutGain { 0.0f };
    float lowCutQ { 1.0f };
    float highCutFreq { 20000.0f };
    float highCutGain { 0.0f };
    float highCutQ { 1.0f };
    float peakFreq { 1000.0f };
    float peakGain { 0.0f };
    float peakQ { 1.0f };
    std::array<fire::eq::NodeState, fire::eq::maxNodes> eqNodes {};
};

// =============================================================================
// PARAMETER DEFINITIONS
// =============================================================================

namespace ParameterIDAndName
{
    inline constexpr std::array<const char*, 6> ottControlIDs {
        OTT_DEPTH_ID, OTT_TIME_ID, OTT_UPWARD_ID, OTT_DOWNWARD_ID, OTT_OUTPUT_ID, OTT_MIX_ID
    };
    inline constexpr std::array<const char*, 6> ottControlNames {
        OTT_DEPTH_NAME, OTT_TIME_NAME, OTT_UPWARD_NAME, OTT_DOWNWARD_NAME, OTT_OUTPUT_NAME, OTT_MIX_NAME
    };
    inline bool isOttParameterID(const juce::String& id)
    {
        for (int band = 1; band <= 4; ++band)
        {
            if (id == juce::String(OTT_ENABLED_ID) + juce::String(band)) return true;
            for (auto* base : ottControlIDs)
                if (id == juce::String(base) + juce::String(band)) return true;
        }
        return false;
    }
    // Namespace for all raw parameter ID strings.
    inline constexpr int versionNum = 1;

    // Todo: Replace InterfaceDefines.h
    // const juce::String DRIVE_ID = "drive";
    // const juce::String DRIVE_NAME = "Drive";

    // --- Part 1: Functions that return juce::String ---

    /**
     * @brief [String] Creates the raw string ID for an indexed parameter.
     * @param base      The base part of the parameter ID (e.g., DRIVE_ID).
     * @param index     The zero-based index of the band or channel.
     * @return juce::String Returns the final string ID (e.g., "drive1").
     */
    inline juce::String getIDString(const juce::String& base, int index)
    {
        return base + juce::String(index + 1);
    }

    // Older sparse states and factory recipes implicitly used Cubic.
    // Fresh instances use Hard, which has unity gain below the clipping threshold.
    inline bool isBandShapeMode(const juce::String& id) noexcept
    {
        return id == "mode1" || id == "mode2" || id == "mode3" || id == "mode4";
    }

    inline float presetDefault(const juce::AudioProcessorParameterWithID& parameter)
    {
        return isBandShapeMode(parameter.paramID) ? 3.0f / 11.0f : parameter.getDefaultValue();
    }

    /**
     * @brief [String] Gets the raw string ID for a global (non-indexed) parameter.
     * @param base      The parameter ID (e.g., HQ_ID).
     * @return juce::String Returns the base string itself.
     */
    inline juce::String getIDString(const juce::String& base)
    {
        return base;
    }

    /**
     * @brief [String] Creates the display name for an indexed parameter.
     * @param base      The base part of the parameter name (e.g., "Drive").
     * @param index     The zero-based index of the band or channel.
     * @return juce::String Returns the final display name (e.g., "Drive 1").
     */
    inline juce::String getName(const juce::String& base, int index)
    {
        return base + " " + juce::String(index + 1);
    }

    // --- Part 2: Functions that return juce::ParameterID ---

    /**
     * @brief [ParameterID] Creates a full juce::ParameterID object for an indexed parameter.
     * @param base      The base part of the parameter ID (e.g., DRIVE_ID).
     * @param index     The zero-based index of the band or channel.
     * @return juce::ParameterID Returns the complete ParameterID object (e.g., {"drive1", 1}).
     */
    inline juce::ParameterID getID(const juce::String& base, int index)
    {
        return { getIDString(base, index), versionNum };
    }

    /**
     * @brief [ParameterID] Creates a full juce::ParameterID object for a global parameter.
     * @param base      The parameter ID (e.g., HQ_ID).
     * @return juce::ParameterID Returns the complete ParameterID object (e.g., {"hq", 1}).
     */
    inline juce::ParameterID getID(const juce::String& base)
    {
        return { base, versionNum };
    }

    /** * @brief Returns a definitive list of parameter names that are eligible for modulation.
     *
     * This static function provides a single source of truth for all parts of the plugin
     * that need to know which parameters can be targeted by an LFO. This includes:
     * - The BandPanel, for creating the ModulatableSlider components.
     * - The PluginEditor, for updating the modulation arcs on the sliders.
     * - The ModulationMatrixPanel, for populating the target selection dropdown menu.
     *
     * @return A constant reference to a vector of juce::String objects.
     */
    inline const std::vector<juce::String>& getModulatableParameterNames()
    {
        // This static vector is initialized only once, the first time this function is called.
        static const std::vector<juce::String> modulatableNames = {
            DRIVE_NAME,
            COMP_RATIO_NAME,
            COMP_THRESH_NAME,
            COMP_ATTACK_NAME,
            COMP_RELEASE_NAME,
            COMP_MIX_NAME,
            WIDTH_NAME,
            PAN_NAME,
            WIDTH_MIX_NAME,
            OUTPUT_NAME,
            MIX_NAME,
            BIAS_NAME,
            REC_NAME,
            SHAPE_MIX_NAME,
            OTT_DEPTH_NAME, OTT_TIME_NAME, OTT_UPWARD_NAME, OTT_DOWNWARD_NAME, OTT_OUTPUT_NAME, OTT_MIX_NAME,
        };
        return modulatableNames;
    }

    /** * @brief Returns a definitive list of all modulatable parameters,
     * including their UI Name and their ID base.
     * This is the single source of truth for the entire application.
     */
    inline const std::vector<ModulatableParameterInfo>& getModulatableParameterInfo()
    {
        // This static vector is initialized only once.
        static const auto parameters = [] {
            std::vector<ModulatableParameterInfo> result {
            { OTT_DEPTH_NAME, OTT_DEPTH_ID }, { OTT_TIME_NAME, OTT_TIME_ID },
            { OTT_UPWARD_NAME, OTT_UPWARD_ID }, { OTT_DOWNWARD_NAME, OTT_DOWNWARD_ID },
            { OTT_OUTPUT_NAME, OTT_OUTPUT_ID }, { OTT_MIX_NAME, OTT_MIX_ID },
            { DRIVE_NAME, DRIVE_ID },
            { SHAPE_MIX_NAME, SHAPE_MIX_ID },
            { COMP_RATIO_NAME, COMP_RATIO_ID },
            { COMP_THRESH_NAME, COMP_THRESH_ID },
            { COMP_ATTACK_NAME, COMP_ATTACK_ID },
            { COMP_RELEASE_NAME, COMP_RELEASE_ID },
            { COMP_MIX_NAME, COMP_MIX_ID },
            { WIDTH_NAME, WIDTH_ID },
            { PAN_NAME, PAN_ID },
            { WIDTH_MIX_NAME, WIDTH_MIX_ID },
            { OUTPUT_NAME, OUTPUT_ID },
            { MIX_NAME, MIX_ID },
            { BIAS_NAME, BIAS_ID },
            { REC_NAME, REC_ID }
            };
            for (int slot = 0; slot < fire::effects::slotCount; ++slot)
                for (int control = 0; control < static_cast<int>(fire::effects::controlCount); ++control)
                    result.push_back({fire::effects::controlName(slot, control), fire::effects::parameterBase(slot, control, false)});
            for (int slot = 0; slot < fire::clouds_params::slotCount; ++slot)
                for (int field = fire::clouds_params::spreadField; field < fire::clouds_params::fieldCount; ++field)
                    result.push_back({"FX " + juce::String(slot + 1) + " Clouds "
                                          + fire::clouds_params::fieldNames[static_cast<size_t>(field)],
                                      fire::clouds_params::parameterBase(slot, field, false)});
            result.push_back({"Parallel Blend","bandParallelBlend"});
            return result;
        }();
        return parameters;
    }

    inline const std::vector<ModulatableParameterInfo>& getGlobalParameterInfo()
    {
        static const auto params = [] {
            std::vector<ModulatableParameterInfo> result {
            { LOWCUT_FREQ_NAME, LOWCUT_FREQ_ID },
            { LOWCUT_Q_NAME, LOWCUT_Q_ID },
            { LOWCUT_GAIN_NAME, LOWCUT_GAIN_ID },
            { HIGHCUT_FREQ_NAME, HIGHCUT_FREQ_ID },
            { HIGHCUT_Q_NAME, HIGHCUT_Q_ID },
            { HIGHCUT_GAIN_NAME, HIGHCUT_GAIN_ID },
            { PEAK_FREQ_NAME, PEAK_FREQ_ID },
            { PEAK_Q_NAME, PEAK_Q_ID },
            { PEAK_GAIN_NAME, PEAK_GAIN_ID },
            { DOWNSAMPLE_NAME, DOWNSAMPLE_ID },
            { BIT_DEPTH_NAME, BIT_DEPTH_ID },
            { JITTER_NAME, JITTER_ID },
            { DOWNSAMPLE_MIX_NAME, DOWNSAMPLE_MIX_ID },
            { GLOBAL_OUTPUT_NAME, OUTPUT_ID },
            { GLOBAL_MIX_NAME, MIX_ID }
            };
            for (size_t i = 0; i < fire::effects::tapeIDs.size(); ++i)
                result.push_back({fire::effects::tapeNames[i], fire::effects::tapeIDs[i]});
            for (int slot = 0; slot < fire::effects::slotCount; ++slot)
                for (int control = 0; control < static_cast<int>(fire::effects::controlCount); ++control)
                    result.push_back({"Master " + fire::effects::controlName(slot, control), fire::effects::parameterBase(slot, control, true)});
            for (int slot = 0; slot < fire::clouds_params::slotCount; ++slot)
                for (int field = fire::clouds_params::spreadField; field < fire::clouds_params::fieldCount; ++field)
                    result.push_back({"Master FX " + juce::String(slot + 1) + " Clouds "
                                          + fire::clouds_params::fieldNames[static_cast<size_t>(field)],
                                      fire::clouds_params::parameterBase(slot, field, true)});
            for (int slot = 3; slot < fire::eq::maxNodes; ++slot)
                for (auto field : {fire::eq::Field::frequency, fire::eq::Field::gain, fire::eq::Field::q})
                    result.push_back({"EQ " + juce::String(slot + 1)
                                          + (field == fire::eq::Field::frequency ? " Frequency"
                                             : field == fire::eq::Field::gain ? " Gain" : " Q"),
                                      fire::eq::parameterID(slot, field)});
            result.push_back({"Master Parallel Blend","masterParallelBlend"});
            return result;
        }();
        return params;
    }

    /**
     * @brief Returns a list of all modulation targets.
     *
     * This function generates a list of all possible modulation targets
     * by combining each modulatable parameter with each band.
     *
     * @return A vector of ModulationTarget objects.
     */
    inline std::vector<ModulationTarget> getAllModulatableTargets()
    {
        std::vector<ModulationTarget> targets;
        const auto& modulatableParams = getModulatableParameterInfo();
        const auto& globalParams = getGlobalParameterInfo();

        for (int i = 0; i < 4; ++i)
        {
            for (const auto& paramInfo : modulatableParams)
            {
                targets.push_back({ paramInfo.name + " (Band " + juce::String(i + 1) + ")",
                                    getIDString(paramInfo.idBase, i) });
            }
        }

        for (const auto& paramInfo : globalParams)
        {
            // For global parameters, the name is the display text and the ID is the parameter ID
            targets.push_back({ paramInfo.name, getIDString(paramInfo.idBase) });
        }
        for (int scope = 0; scope < fire::effects::scopeCount; ++scope)
            for (int slot = 0; slot < fire::effects::slotCount; ++slot)
            {
                const auto context = scope == 0 ? juce::String("Master") : "Band " + juce::String(scope);
                const auto fx = context + " FX " + juce::String(slot + 1);
                targets.push_back({fx + " Analog Drive", fire::analog_params::driveID(scope, slot)});
                targets.push_back({fx + " Jitter", fire::core_modules::parameterID(scope, slot, fire::core_modules::jitterField)});
                for (int node = 0; node < fire::eq::maxNodes; ++node)
                    for (int control = 0; control < 3; ++control)
                        targets.push_back({fx + " EQ " + juce::String(node + 1) + (control == 0 ? " Frequency" : control == 1 ? " Gain" : " Q"),
                            fire::core_modules::eqParameterID(scope, slot, node, static_cast<fire::eq::Field>(control))});
            }
        return targets;
    }

    /**
     * @brief Returns a definitive list of all per-band parameters,
     * including their UI Name and their ID base.
     * This is the single source of truth for band parameter copying logic.
     */
    inline const std::vector<ModulatableParameterInfo>& getBandParameterInfo()
    {
        // This static vector is initialized only once.
        static const auto params = [] {
            std::vector<ModulatableParameterInfo> result {
            { "Chain Routing", "bandChainRouting" }, { "Parallel Blend", "bandParallelBlend" },
            { OTT_DEPTH_NAME, OTT_DEPTH_ID }, { OTT_TIME_NAME, OTT_TIME_ID },
            { OTT_UPWARD_NAME, OTT_UPWARD_ID }, { OTT_DOWNWARD_NAME, OTT_DOWNWARD_ID },
            { OTT_OUTPUT_NAME, OTT_OUTPUT_ID }, { OTT_MIX_NAME, OTT_MIX_ID },
            { OTT_ENABLED_NAME, OTT_ENABLED_ID },
            { MODE_NAME, MODE_ID },
            { LINKED_NAME, LINKED_ID },
            { SAFE_NAME, SAFE_ID },
            { EXTREME_NAME, EXTREME_ID },
            { DRIVE_NAME, DRIVE_ID },
            { COMP_RATIO_NAME, COMP_RATIO_ID },
            { COMP_THRESH_NAME, COMP_THRESH_ID },
            { COMP_ATTACK_NAME, COMP_ATTACK_ID },
            { COMP_RELEASE_NAME, COMP_RELEASE_ID },
            { COMP_MIX_NAME, COMP_MIX_ID },
            { WIDTH_NAME, WIDTH_ID },
            { PAN_NAME, PAN_ID },
            { WIDTH_MIX_NAME, WIDTH_MIX_ID },
            { OUTPUT_NAME, OUTPUT_ID },
            { MIX_NAME, MIX_ID },
            { BIAS_NAME, BIAS_ID },
            { REC_NAME, REC_ID },
            { SHAPE_MIX_NAME, SHAPE_MIX_ID },
            { BAND_ENABLE_NAME, BAND_ENABLE_ID },
            { BAND_SOLO_NAME, BAND_SOLO_ID },
            { DRIVE_BYPASS_NAME, DRIVE_BYPASS_ID },
            { COMP_BYPASS_NAME, COMP_BYPASS_ID },
            { WIDTH_BYPASS_NAME, WIDTH_BYPASS_ID },
            { SHAPE_BYPASS_NAME, SHAPE_BYPASS_ID },
            { DC_FILTER_NAME, DC_FILTER_ID },
            { "Channel Mode", "bandChannelMode" }
            };
            for (int slot = 0; slot < fire::effects::slotCount; ++slot)
                for (int field = 0; field < fire::effects::fieldCount; ++field)
                    result.push_back({"FX " + juce::String(slot + 1) + " Field " + juce::String(field + 1),
                                      fire::effects::parameterBase(slot, field, false)});
            for (int node = 0; node < fire::module_order::capacity; ++node)
                result.push_back({"Module Order " + juce::String(node), fire::module_order::parameterBase(node, false)});
            for (int slot = 0; slot < fire::clouds_params::slotCount; ++slot)
                for (int field = 0; field < fire::clouds_params::fieldCount; ++field)
                    result.push_back({"FX " + juce::String(slot + 1) + " Clouds "
                                          + fire::clouds_params::fieldNames[static_cast<size_t>(field)],
                                      fire::clouds_params::parameterBase(slot, field, false)});
            for (int slot = 0; slot < fire::modulation_fx::slotCount; ++slot)
                result.push_back({"FX " + juce::String(slot + 1) + " Modulation Type",
                                  fire::modulation_fx::parameterBase(slot, false)});
            for (int slot = 0; slot < fire::resonator_params::slotCount; ++slot)
                result.push_back({"FX " + juce::String(slot + 1) + " Chord Resonator",
                                  fire::resonator_params::parameterBase(slot, false)});
            for (int node = 0; node < 5; ++node)
                result.push_back({"Module " + juce::String(node) + " Present", fire::core_modules::presenceID(1, node).dropLastCharacters(1)});
            for (int slot = 0; slot < fire::effects::slotCount; ++slot)
                for (int field = 0; field < fire::core_modules::slotFieldCount; ++field)
                    result.push_back({"FX " + juce::String(slot + 1) + " Core Field " + juce::String(field), fire::core_modules::parameterID(1, slot, field).dropLastCharacters(1)});
            for (int slot = 0; slot < fire::effects::slotCount; ++slot)
                result.push_back({"FX " + juce::String(slot + 1) + " Analog Drive", fire::analog_params::driveID(1, slot).dropLastCharacters(1)});
            for (int slot = 0; slot < fire::effects::slotCount; ++slot)
                result.push_back({"FX " + juce::String(slot + 1) + " Reverb Model", fire::reverb_params::parameterID(1, slot).dropLastCharacters(1)});
            result.push_back({"Shape Model", "shapeModel"});
            for (int slot = 0; slot < fire::effects::slotCount; ++slot)
                result.push_back({"FX " + juce::String(slot + 1) + " Shape Model", fire::analog_params::parameterID(1, slot).dropLastCharacters(1)});
            result.push_back({"Modern Drive Compensation", fire::drive_comp::parameterBase});
            for(int node=0;node<fire::module_order::capacity;++node)
                result.push_back({"Module "+juce::String(node)+" Branch",fire::parallel_chain::branchBase(node,false)});
            for(int slot=0;slot<fire::dynamic_eq::slotsPerScope;++slot)
                for(int node=0;node<fire::dynamic_eq::nodesPerModule;++node)
                    for(int field=0;field<fire::dynamic_eq::fieldCount;++field)
                        result.push_back({"FX "+juce::String(slot+1)+" EQ "+juce::String(node+1)+" Dynamic "
                            +fire::dynamic_eq::suffixes[static_cast<size_t>(field)],
                            fire::dynamic_eq::parameterBase(slot,node,field)});
            return result;
        }();
        return params;
    }
} // namespace ParameterIDAndName
