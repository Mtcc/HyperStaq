#pragma once
#include "Params.h"

namespace hb
{
struct Preset { const char* name; const char* category; juce::uint32 colour; const char* values; };   // values: "id=v id=v", on top of INIT
const std::vector<Preset>& factoryPresets();
struct PromptResult { juce::String values, understood, unknown; };
PromptResult promptToPatch (const juce::String& text);
juce::String mutatePatch (juce::AudioProcessorValueTreeState&, float weird, juce::Random&);
void applyPatch (juce::AudioProcessorValueTreeState&, const juce::String& values, bool fromInit);
} // namespace hb
