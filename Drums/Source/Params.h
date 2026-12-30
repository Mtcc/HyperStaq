#pragma once
#include "../../Source/dsp/Colour.h"
#include "../../Source/dsp/GlitchSeq.h"

namespace db
{
constexpr int kPads = 8, kLanes = 9, kSteps = 16, kPatterns = 4, kModels = 10;       // lane 9 is the glitch lane
enum StepType { Off, Hit, Accent, Ghost, Roll2, Roll3, Roll4, Maybe, Fourth, kStepTypes };
inline const juce::StringArray kStepNames { "Off", "Hit", "Accent", "Ghost", "x2", "x3", "x4", "50%", "1 in 4" };
inline const juce::StringArray kGlitchNames { "Off", "Chop", "Roll", "Reverse", "Tape Stop", "Oct Up", "Oct Down", "Crush", "Mute" };
inline const juce::StringArray kRates { "1/8", "1/16", "1/16T", "1/32" }; inline constexpr double kRateBeats[] = { 0.5, 0.25, 1.0 / 6, 0.125 };
inline const juce::StringArray kChains { "LOOP", "A B", "A A A B", "A B C D" };
#if BOTANICA
inline const juce::StringArray kModelNames { "LOG", "HIDE", "TWIG", "SHAKER", "LEAVES", "GOURD", "DROP", "STONE", "HUSK", "BOWL" };
#else
inline const juce::StringArray kModelNames { "KICK", "SNARE", "CLAP", "HAT", "CYMBAL", "TOM", "ZAP", "CHIP", "BOOM", "COWBELL" };
#endif
struct Pad { float model, tune, decay, tone, snap, drive, pan, level, send, choke, length; };
struct Patch { Pad pad[kPads]; float punch, crunch, space, chaos, size, gloss, swing, human, pattern, chain, rate, outGain, limiter; };
inline constexpr const char* kPadFields[] = { "Model", "Tune", "Decay", "Tone", "Snap", "Drive", "Pan", "Level", "Send", "Choke", "Length" };
inline juce::String padId (int p, const char* f) { return "p" + juce::String (p + 1) + f; }
juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
struct PatchReader { explicit PatchReader (juce::AudioProcessorValueTreeState&); void read (Patch&) const; std::vector<std::pair<std::atomic<float>*, size_t>> links; };

// The pattern bank. The screen writes it, the audio thread reads it.
struct Bank
{
    std::atomic<uint8_t> s[kPatterns][kLanes][kSteps] = {};
    int get (int p, int l, int i) const { return s[p][l][i].load (std::memory_order_relaxed); }
    void set (int p, int l, int i, int v) { s[p][l][i].store ((uint8_t) juce::jlimit (0, 8, v), std::memory_order_relaxed); }
    juce::String save() const { juce::String o; for (auto& p : s) for (auto& l : p) for (auto& v : l) o << (int) v.load(); return o; }
    void load (const juce::String& t) { int k = 0; for (auto& p : s) for (auto& l : p) for (auto& v : l) { const auto c = k < t.length() ? (int) (t[k] - '0') : 0; v.store ((uint8_t) (c >= 0 && c <= 8 ? c : 0)); ++k; } }
};
} // namespace db
