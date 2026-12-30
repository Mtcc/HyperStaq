#include "Params.h"

namespace hb
{
using Range = juce::NormalisableRange<float>;
using Attr  = juce::AudioParameterFloatAttributes;
using Text  = std::function<juce::String (float, int)>;

static float number (const juce::String& s) { return s.retainCharacters ("-0123456789.").getFloatValue(); }

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout out;
    auto flt = [&] (const juce::String& id, const juce::String& name, Range r, float def, Text show, float scale = 1.0f) {
        out.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, r, def,
            Attr{}.withStringFromValueFunction (show).withValueFromStringFunction ([scale] (const juce::String& s) { return number (s) * scale; }))); };
    auto pct = [&] (const juce::String& id, const juce::String& name, float def, float lo = 0.0f, float hi = 1.0f) {
        flt (id, name, Range (lo, hi), def, [] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; }, 0.01f); };
    auto num = [&] (const juce::String& id, const juce::String& name, float lo, float hi, float step, float def, const char* unit, int dp) {
        const juce::String u (unit); flt (id, name, Range (lo, hi, step), def, [u, dp] (float v, int) { return (dp == 0 ? juce::String (juce::roundToInt (v)) : juce::String (v, dp)) + u; }); };
    auto ms = [&] (const juce::String& id, const juce::String& name, float lo, float hi, float def) {
        out.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, Range (lo, hi, 0.0f, 0.3f), def,
            Attr{}.withStringFromValueFunction ([] (float v, int) { return v >= 1000 ? juce::String (v / 1000, 2) + " s" : juce::String (v, v < 10 ? 1 : 0) + " ms"; })
                  .withValueFromStringFunction ([] (const juce::String& s) { return number (s) * (s.containsIgnoreCase ("ms") || ! s.containsIgnoreCase ("s") ? 1.0f : 1000.0f); }))); };
    auto choice = [&] (const juce::String& id, const juce::String& name, const juce::StringArray& c, int def) { out.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, c, def)); };
    auto toggle = [&] (const juce::String& id, const juce::String& name, bool def) { out.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def)); };

    pct ("bloom", "Bloom", 0); pct ("talk", "Talk", 0); pct ("wreck", "Wreck", 0); pct ("melt", "Melt", 0);

    for (int o = 0; o < 2; ++o)
    {
        const juce::String p (o == 0 ? "a" : "b"), n (o == 0 ? "A " : "B ");
        choice (p + "Type", n + "Type", kOscTypes, 0);
        num (p + "Oct", n + "Octave", -3, 3, 1, 0, " oct", 0); num (p + "Semi", n + "Semitone", -12, 12, 1, 0, " st", 0); num (p + "Fine", n + "Fine", -100, 100, 0.1f, 0, " ct", 0);
        pct (p + "Shape", n + "Shape", 0); pct (p + "Tone", n + "Tone", 0);
        num (p + "Uni", n + "Unison", 1, 7, 1, o == 0 ? 7.0f : 1.0f, "", 0); pct (p + "Detune", n + "Detune", 0.3f); pct (p + "Level", n + "Level", o == 0 ? 0.8f : 0.0f);
    }
    pct ("sub", "Sub", 0); pct ("noise", "Noise", 0);
    choice ("fType", "Filter Type", kFilters, 0);
    flt ("cutoff", "Cutoff", Range (20.0f, 20000.0f, 0.0f, 0.25f), 20000.0f, [] (float v, int) { return v >= 1000 ? juce::String (v / 1000, 2) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz"; });
    pct ("reso", "Resonance", 0.1f); pct ("fDrive", "Filter Drive", 0); pct ("fEnv", "Filter Env", 0, -1, 1); pct ("fKey", "Key Track", 0.3f);
    ms ("aA", "Amp Attack", 0.5f, 8000, 2); ms ("aD", "Amp Decay", 5, 10000, 400); pct ("aS", "Amp Sustain", 0.8f); ms ("aR", "Amp Release", 5, 10000, 180); pct ("velAmt", "Velocity", 0.5f);
    ms ("mA", "Mod Attack", 0.5f, 8000, 1); ms ("mD", "Mod Decay", 5, 10000, 300); pct ("mS", "Mod Sustain", 0); ms ("mR", "Mod Release", 5, 10000, 200);

    choice ("mode", "Voice Mode", kVoiceModes, 0); ms ("glide", "Glide", 0, 2000, 0);
    num ("pitch", "Pitch", -24, 24, 0.01f, 0, " st", 1); num ("pEnv", "Pitch Env", -48, 48, 0.1f, 0, " st", 1); ms ("pDecay", "Pitch Decay", 2, 2000, 60);
    pct ("vib", "Vibrato", 0); num ("vibRate", "Vibrato Rate", 1, 12, 0.1f, 5.5f, " Hz", 1); num ("bend", "Bend Range", 0, 24, 1, 2, " st", 0); pct ("pan", "Pan", 0, -1, 1);
    choice ("chord", "Chord", kChords, 0); choice ("key", "Key", kKeys, 0); choice ("scale", "Scale", kScales, 1);

    toggle ("arpOn", "Arp On", false); choice ("arpMode", "Arp Mode", kArpModes, 0); choice ("arpRate", "Arp Rate", kArpRates, 3); num ("arpOct", "Arp Octaves", 1, 4, 1, 1, " oct", 0);
    pct ("arpGate", "Arp Gate", 0.6f, 0.05f, 1.0f); pct ("arpSwing", "Arp Swing", 0); toggle ("arpHold", "Arp Hold", false);
    for (int i = 0; i < kNumSteps; ++i) choice (arpStepId (i), "Arp Step " + juce::String (i + 1), kStepTypes, 0);
    toggle ("glitchOn", "Glitch On", false); pct ("glitchAmt", "Glitch Amount", 1); pct ("glitchChance", "Glitch Chance", 1); choice ("glitchRate", "Glitch Rate", kStepRates, 1); pct ("eventAmt", "Event Level", 0.6f);
    choice ("chipArp", "Chip Chord", kChipArps, 0);
    for (int i = 0; i < kNumSteps; ++i) choice (stepId (i), "Glitch Step " + juce::String (i + 1), kActions, 0);

    num ("drive", "Smash", 0, 40, 0.1f, 0, " dB", 1); choice ("driveMode", "Smash Mode", kDriveModes, 1);
    num ("bits", "Crunch", 1, 16, 0.01f, 16, " bit", 1); num ("down", "Mangle", 1, 32, 0.01f, 1, "x", 1);
    pct ("hyper", "Hyper", 0); pct ("hyperDetune", "Hyper Detune", 0.35f);
    pct ("echoMix", "Echo", 0); pct ("echoFb", "Echo Repeat", 0.4f); choice ("echoTime", "Echo Time", kEchoTimes, 7);
    pct ("haloMix", "Halo", 0); pct ("haloSize", "Halo Size", 0.5f); pct ("haloShimmer", "Halo Shimmer", 0.2f);
    pct ("gloss", "Gloss", 0); pct ("width", "Width", 1, 0, 2); toggle ("limiter", "Limiter", true); num ("outGain", "Output", -24, 12, 0.1f, 0, " dB", 1);

    choice ("lfo1Rate", "LFO 1 Rate", kLfoRates, 5); choice ("lfo1Shape", "LFO 1 Shape", kLfoShapes, 0); choice ("lfo2Rate", "LFO 2 Rate", kLfoRates, 7); choice ("lfo2Shape", "LFO 2 Shape", kLfoShapes, 5);
    for (int i = 0; i < kNumSlots; ++i)
    {
        const auto n = "Mod " + juce::String (i + 1);
        choice (modId (i, "Src"), n + " Source", kSources, 0); choice (modId (i, "Dst"), n + " Target", destNames(), dCut); pct (modId (i, "Amt"), n + " Amount", 0, -1, 1);
    }
    return out;
}

PatchReader::PatchReader (juce::AudioProcessorValueTreeState& s)
{
    auto raw = [&] (const juce::String& id) { auto* p = s.getRawParameterValue (id); jassert (p != nullptr); return p; };
    static const Patch ref {};
    auto add = [&] (const juce::String& id, const float& field) { links.push_back ({ raw (id), (size_t) (reinterpret_cast<const char*> (&field) - reinterpret_cast<const char*> (&ref)) }); };
    for (int o = 0; o < 2; ++o)
    {
        const juce::String p (o == 0 ? "a" : "b"); auto& q = ref.osc[o];
        add (p + "Type", q.type); add (p + "Oct", q.oct); add (p + "Semi", q.semi); add (p + "Fine", q.fine); add (p + "Shape", q.shape); add (p + "Tone", q.tone); add (p + "Uni", q.uni); add (p + "Detune", q.detune); add (p + "Level", q.level);
    }
   #define P(x) add (#x, ref.x);
    P (sub) P (noise) P (fType) P (cutoff) P (reso) P (fDrive) P (fEnv) P (fKey) P (aA) P (aD) P (aS) P (aR) P (mA) P (mD) P (mS) P (mR) P (velAmt)
    P (mode) P (glide) P (pitch) P (pEnv) P (pDecay) P (vib) P (vibRate) P (bend) P (pan) P (chord) P (key) P (scale)
    P (arpOn) P (arpMode) P (arpRate) P (arpOct) P (arpGate) P (arpSwing) P (arpHold) P (glitchOn) P (glitchAmt) P (glitchChance) P (glitchRate) P (eventAmt) P (chipArp)
    P (drive) P (driveMode) P (bits) P (down) P (hyper) P (hyperDetune) P (echoMix) P (echoFb) P (echoTime) P (haloMix) P (haloSize) P (haloShimmer) P (gloss) P (width) P (limiter) P (outGain)
    P (bloom) P (talk) P (wreck) P (melt)
   #undef P
    for (int i = 0; i < kNumSteps; ++i) { add (arpStepId (i), ref.arpStep[i]); add (stepId (i), ref.step[i]); }
    for (int i = 0; i < 2; ++i) { const auto n = "lfo" + juce::String (i + 1); add (n + "Rate", ref.lfoRate[i]); add (n + "Shape", ref.lfoShape[i]); }
    for (int i = 0; i < kNumSlots; ++i) { add (modId (i, "Src"), ref.src[i]); add (modId (i, "Dst"), ref.dst[i]); add (modId (i, "Amt"), ref.amt[i]); }
    for (int d = 0; d < kNumDests; ++d) { dest[d] = raw (kDests[d].id); range[d] = &s.getParameter (kDests[d].id)->getNormalisableRange(); }
}
void PatchReader::read (Patch& p) const
{
    for (auto& l : links) *reinterpret_cast<float*> (reinterpret_cast<char*> (&p) + l.offset) = l.from->load (std::memory_order_relaxed);
    for (int d = 0; d < kNumDests; ++d) { p.base[d] = dest[d]->load (std::memory_order_relaxed); p.range[d] = range[d]; }
}
} // namespace hb
