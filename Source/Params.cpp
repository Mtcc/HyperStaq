#include "Params.h"

namespace hc
{
using Range = juce::NormalisableRange<float>;
using Attr  = juce::AudioParameterFloatAttributes;

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout out;

    // ---- v1/v2 parameters: IDs, ranges, defaults and version hints are frozen ----
    auto old = [&] (const char* id, const char* name, Range r, float def, const char* unit) {
        out.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, r, def, Attr{}.withLabel (unit))); };
    old ("bitDepth",   "Bit Depth",   Range (1.0f, 16.0f, 0.01f), 16.0f, "bits");
    old ("downsample", "Sample Rate", Range (1.0f, 32.0f, 0.01f), 1.0f,  "x");
    old ("drive",      "Drive",       Range (0.0f, 40.0f, 0.1f),  0.0f,  "dB");
    out.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "clipPre", 1 }, "Clip Pre", true));
    old ("hpfCutoff",  "HPF Cutoff",  Range (20.0f, 20000.0f, 0.1f, 0.25f), 20.0f,    "Hz");
    old ("lpfCutoff",  "LPF Cutoff",  Range (20.0f, 20000.0f, 0.1f, 0.25f), 20000.0f, "Hz");
    old ("filterReso", "Filter Reso", Range (0.5f, 10.0f, 0.01f, 0.4f),     0.707f,   "Q");
    out.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "stutterRate", 1 }, "Stutter Rate",
        Range (0.0f, 7.0f, 1.0f), 3.0f, Attr{}.withLabel ("div")
            .withStringFromValueFunction ([] (float v, int) { return kGateRates[juce::jlimit (0, 7, (int) v)]; })
            .withValueFromStringFunction ([] (const juce::String& s) { const int i = kGateRates.indexOf (s); return i >= 0 ? (float) i : 3.0f; })));
    old ("stutterDepth", "Stutter Depth", Range (0.0f, 1.0f, 0.01f), 0.0f, "");
    old ("dryWet",       "Dry/Wet",       Range (0.0f, 1.0f, 0.01f), 1.0f, "%");
    old ("macroGlitch",  "Glitch",        Range (0.0f, 1.0f, 0.01f), 0.0f, "");
    old ("macroMelt",    "Melt",          Range (0.0f, 1.0f, 0.01f), 0.0f, "");
    old ("macroRekt",    "Rekt",          Range (0.0f, 1.0f, 0.01f), 0.0f, "");
    old ("macroVibe",    "Vibe",          Range (0.0f, 1.0f, 0.01f), 0.0f, "");

    // ---- v3 parameters ----
    auto pct = [&] (const char* id, const char* name, float def) {
        out.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 3 }, name, Range (0.0f, 1.0f), def,
            Attr{}.withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; })
                  .withValueFromStringFunction ([] (const juce::String& s) { return s.retainCharacters ("-0123456789.").getFloatValue() * 0.01f; }))); };
    auto num = [&] (const char* id, const char* name, float lo, float hi, float step, float def, const char* unit, int dp) {
        const juce::String u (unit);
        out.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 3 }, name, Range (lo, hi, step), def,
            Attr{}.withStringFromValueFunction ([u, dp] (float v, int) { return (v > 0 ? "+" : "") + juce::String (v, dp) + " " + u; })
                  .withValueFromStringFunction ([] (const juce::String& s) { return s.retainCharacters ("-0123456789.").getFloatValue(); }))); };
    auto choice = [&] (const juce::String& id, const juce::String& name, const juce::StringArray& c, int def) {
        out.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 3 }, name, c, def)); };
    auto toggle = [&] (const char* id, const char* name, bool def) {
        out.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 3 }, name, def)); };

    choice ("engine", "Engine", kEngines, 1);
    toggle ("autoGain", "Auto Gain", true);
    toggle ("limiter", "Limiter", true);
    num    ("outGain", "Output", -24.0f, 12.0f, 0.1f, 0.0f, "dB", 1);
    choice ("driveMode", "Drive Mode", kDriveModes, 0);
    pct    ("jitter", "Crush Jitter", 0.0f);

    toggle ("voxOn", "Vox On", false);
    choice ("voxMode", "Vox Mode", kVoxModes, 0);
    num    ("pitch", "Pitch", -24.0f, 24.0f, 0.01f, 0.0f, "st", 1);
    num    ("formant", "Formant", -12.0f, 12.0f, 0.01f, 0.0f, "st", 1);
    pct    ("tune", "Hard Tune", 0.0f);
    choice ("key", "Key", kKeys, 0);
    choice ("scale", "Scale", kScales, 2);

    toggle ("glitchOn", "Glitch Seq On", false);
    pct    ("glitchAmt", "Glitch Seq Amount", 1.0f);
    pct    ("glitchChance", "Glitch Seq Chance", 1.0f);
    choice ("glitchRate", "Glitch Seq Rate", kStepRates, 1);
    for (int i = 0; i < kNumSteps; ++i) choice (stepId (i), "Step " + juce::String (i + 1), kActions, 0);

    pct    ("neonAmt", "Neon Amount", 0.0f);
    num    ("neonTune", "Neon Tune", -24.0f, 24.0f, 0.01f, 0.0f, "st", 1);
    pct    ("neonFb", "Neon Ring", 0.7f);
    choice ("neonChord", "Neon Chord", kChords, 2);
    pct    ("hyperAmt", "Hyper Amount", 0.0f);
    pct    ("hyperDetune", "Hyper Detune", 0.35f);
    pct    ("echoMix", "Echo Mix", 0.0f);
    pct    ("echoFb", "Echo Feedback", 0.4f);
    choice ("echoTime", "Echo Time", kEchoTimes, 7);
    pct    ("haloMix", "Halo Mix", 0.0f);
    pct    ("haloSize", "Halo Size", 0.5f);
    pct    ("haloShimmer", "Halo Shimmer", 0.3f);
    pct    ("glossAmt", "Gloss Amount", 0.0f);
    out.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "width", 3 }, "Width", Range (0.0f, 2.0f), 1.0f,
        Attr{}.withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; })
              .withValueFromStringFunction ([] (const juce::String& s) { return s.retainCharacters ("0123456789.").getFloatValue() * 0.01f; })));

    choice ("lfo1Rate", "LFO 1 Rate", kLfoRates, 5);  choice ("lfo1Shape", "LFO 1 Shape", kLfoShapes, 0);
    choice ("lfo2Rate", "LFO 2 Rate", kLfoRates, 3);  choice ("lfo2Shape", "LFO 2 Shape", kLfoShapes, 5);
    pct    ("evolve", "Evolve", 0.0f);
    choice ("evolveRate", "Evolve Rate", kEvolveRates, 2);
    for (int i = 0; i < kNumSlots; ++i)
    {
        choice (modId (i, "Src"), "Mod " + juce::String (i + 1) + " Source", kSources, 0);
        choice (modId (i, "Dst"), "Mod " + juce::String (i + 1) + " Target", destNames(), dLpf);
        out.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { modId (i, "Amt"), 3 }, "Mod " + juce::String (i + 1) + " Amount",
            Range (-1.0f, 1.0f), 0.0f, Attr{}.withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; })
                .withValueFromStringFunction ([] (const juce::String& s) { return s.retainCharacters ("-0123456789.").getFloatValue() * 0.01f; })));
    }
    return out;
}
} // namespace hc
