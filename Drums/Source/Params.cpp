#include "Params.h"

namespace db
{
juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using F = juce::AudioParameterFloat; using R = juce::NormalisableRange<float>; using At = juce::AudioParameterFloatAttributes; juce::AudioProcessorValueTreeState::ParameterLayout out;
    auto num = [&] (const juce::String& id, const juce::String& name, R r, float def, std::function<juce::String (float, int)> show, float scale = 1) { out.add (std::make_unique<F> (juce::ParameterID { id, 1 }, name, r, def, At().withStringFromValueFunction (show).withValueFromStringFunction ([scale] (const juce::String& s) { return s.retainCharacters ("-0123456789.").getFloatValue() * scale; }))); };
    auto pct = [&] (const juce::String& id, const juce::String& name, float def, float lo = 0) { num (id, name, R (lo, 1), def, [] (float v, int) { return juce::String (juce::roundToInt (v * 100)) + "%"; }, 0.01f); };
    auto pick = [&] (const juce::String& id, const juce::String& name, const juce::StringArray& c, int def) { out.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, c, def)); };
    for (int p = 0; p < kPads; ++p)
    {
        const auto n = "Pad " + juce::String (p + 1) + " "; pick (padId (p, "Model"), n + "Sound", kModelNames, p); num (padId (p, "Tune"), n + "Tune", R (-24, 24, 0.1f), 0, [] (float v, int) { return juce::String (v, 1) + " st"; });
        pct (padId (p, "Decay"), n + "Decay", 0.4f); pct (padId (p, "Tone"), n + "Tone", 0.5f); pct (padId (p, "Snap"), n + "Snap", 0.5f); pct (padId (p, "Drive"), n + "Drive", 0); pct (padId (p, "Pan"), n + "Pan", 0, -1); pct (padId (p, "Level"), n + "Level", 0.8f); pct (padId (p, "Send"), n + "Send", 0.1f);
        out.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { padId (p, "Choke"), 1 }, n + "Choke", p == 3 || p == 4)); num (padId (p, "Length"), n + "Length", R (1, 16, 1), 16, [] (float v, int) { return juce::String (juce::roundToInt (v)) + " steps"; });
    }
    pct ("punch", "Punch", 0.2f); pct ("crunch", "Crunch", 0); pct ("space", "Space", 0.3f); pct ("chaos", "Chaos", 0); pct ("size", "Room Size", 0.35f); pct ("gloss", "Gloss", 0.15f); pct ("swing", "Swing", 0); pct ("human", "Human", 0.1f);
    pick ("pattern", "Pattern", { "A", "B", "C", "D" }, 0); pick ("chain", "Chain", kChains, 0); pick ("rate", "Step Rate", kRates, 1); num ("outGain", "Output", R (-24, 12, 0.1f), 0, [] (float v, int) { return juce::String (v, 1) + " dB"; }); out.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "limiter", 1 }, "Limiter", true));
    return out;
}
PatchReader::PatchReader (juce::AudioProcessorValueTreeState& s)
{
    static const Patch ref {}; auto add = [&] (const juce::String& id, const float& f) { auto* a = s.getRawParameterValue (id); jassert (a != nullptr); links.push_back ({ a, (size_t) (reinterpret_cast<const char*> (&f) - reinterpret_cast<const char*> (&ref)) }); };
    for (int p = 0; p < kPads; ++p) { auto& q = ref.pad[p]; const float* f[] = { &q.model, &q.tune, &q.decay, &q.tone, &q.snap, &q.drive, &q.pan, &q.level, &q.send, &q.choke, &q.length }; for (int i = 0; i < 11; ++i) add (padId (p, kPadFields[i]), *f[i]); }
   #define P(x) add (#x, ref.x);
    P (punch) P (crunch) P (space) P (chaos) P (size) P (gloss) P (swing) P (human) P (pattern) P (chain) P (rate) P (outGain) P (limiter)
   #undef P
}
void PatchReader::read (Patch& p) const { for (auto& l : links) *reinterpret_cast<float*> (reinterpret_cast<char*> (&p) + l.second) = l.first->load (std::memory_order_relaxed); }
} // namespace db
