#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <string>
#include <vector>

namespace lumina::presets
{
struct ParamSetting
{
    const char* id;
    float rawValue; // real-world value (converted via param range when applying)
};

struct FactoryPreset
{
    const char* name;
    const char* description;
    std::vector<ParamSetting> values;
};

const std::vector<FactoryPreset>& getFactoryPresets();
void applyPreset (juce::AudioProcessorValueTreeState& apvts, int presetIndex);

} // namespace lumina::presets
