#pragma once
#include "Params.h"

namespace hc
{
struct Preset { const char* name; const char* category; juce::uint32 colour; const char* values; };   // values: "id=v id=v", on top of INIT
const std::vector<Preset>& factoryPresets();

struct PromptResult { juce::String values, understood, unknown; };
PromptResult promptToPatch (const juce::String& text);                          // offline keyword -> patch
juce::String mutatePatch (juce::AudioProcessorValueTreeState&, float weirdness, juce::Random&);
void applyPatch (juce::AudioProcessorValueTreeState&, const juce::String& values, bool fromInit);
} // namespace hc
