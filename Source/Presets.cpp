#include "Presets.h"

namespace hc
{
static constexpr juce::uint32 P = 0xffff2d95, C = 0xff00f0ff, V = 0xffa56bff, L = 0xffc6ff3d;

const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> list {
        { "INIT", "START", C, "" },
        { "SUGAR RUSH", "HYPERPOP", P, "outGain=2.5 hyperAmt=.55 hyperDetune=.4 glossAmt=.6 drive=7 driveMode=1 haloMix=.14 haloShimmer=.4 hpfCutoff=90 width=1.3" },
        { "GLITTER BOMB", "HYPERPOP", P, "outGain=4.5 neonAmt=.35 neonChord=2 neonFb=.75 hyperAmt=.4 haloMix=.3 haloShimmer=.8 glossAmt=.5 glitchOn=1 step4=1 step8=2 step12=5 step15=2 step16=2 hpfCutoff=160" },
        { "PIXEL PRINCESS", "HYPERPOP", P, "bitDepth=6 downsample=3.5 hyperAmt=.35 echoMix=.22 echoTime=7 echoFb=.45 glossAmt=.4 mod1Src=1 mod1Dst=3 mod1Amt=.18 lfo1Rate=7 lfo1Shape=5" },
        { "CHROME HEART", "HYPERPOP", C, "neonAmt=.6 neonChord=1 neonFb=.85 drive=12 driveMode=2 glossAmt=.5 haloMix=.2 width=1.25 mod1Src=2 mod1Dst=8 mod1Amt=.12 lfo2Rate=3 lfo2Shape=5" },
        { "808 DESTROYER", "HYPERPOP", P, "drive=22 driveMode=3 glossAmt=.45 lpfCutoff=9000 bitDepth=9 width=.8" },
        { "FIZZY POP", "HYPERPOP", L, "outGain=3 drive=14 driveMode=4 hyperAmt=.3 glossAmt=.65 stutterDepth=.5 stutterRate=1 hpfCutoff=120 echoMix=.1" },

        { "ROBO ANGEL", "VOCAL", V, "outGain=4.5 voxOn=1 tune=1 scale=2 pitch=0 formant=2 hyperAmt=.3 haloMix=.26 haloShimmer=.65 glossAmt=.5 hpfCutoff=110" },
        { "CHIPMUNK CRUSH", "VOCAL", P, "outGain=4.5 voxOn=1 tune=1 scale=1 pitch=7 formant=4 bitDepth=8 downsample=2.4 glossAmt=.6 hyperAmt=.25 hpfCutoff=140" },
        { "DEMON DADDY", "VOCAL", V, "voxOn=1 tune=.6 pitch=-7 formant=-5 drive=9 driveMode=1 haloMix=.18 haloSize=.6 glossAmt=.4" },
        { "TELEPHONE GF", "VOCAL", C, "outGain=3 hpfCutoff=480 lpfCutoff=3600 filterReso=1.6 drive=14 driveMode=1 bitDepth=9 echoMix=.18 echoTime=5 glossAmt=.4" },
        { "CHOPPED CHOIR", "VOCAL", V, "outGain=2 voxOn=1 voxMode=1 pitch=12 hyperAmt=.5 haloMix=.45 haloSize=.7 haloShimmer=.6 glitchOn=1 step3=1 step7=1 step11=1 step14=2 step15=2 step16=2 dryWet=.75" },

        { "STUTTER QUEEN", "GLITCH", P, "glitchOn=1 step3=1 step4=1 step7=2 step8=2 step11=3 step12=3 step15=4 step16=4 glossAmt=.4 hyperAmt=.25" },
        { "BUFFER UNDERRUN", "GLITCH", C, "glitchOn=1 glitchChance=.6 step1=1 step2=2 step3=7 step5=1 step6=6 step8=2 step9=3 step10=3 step12=5 step13=1 step14=7 step16=2 bitDepth=8 jitter=.5 downsample=2" },
        { "TAPE STOPPER", "GLITCH", V, "glitchOn=1 step13=4 step14=4 step15=4 step16=4 drive=5 driveMode=1 haloMix=.15 glossAmt=.3" },
        { "AI HALLUCINATION", "GLITCH", L, "evolve=.9 evolveRate=1 macroGlitch=.45 hyperAmt=.2 haloMix=.15 haloShimmer=.4 neonAmt=.15 glossAmt=.4 drive=5 driveMode=1" },
        { "DATAMOSH", "GLITCH", C, "bitDepth=5 downsample=6 jitter=.8 mod1Src=2 mod1Dst=3 mod1Amt=.35 lfo2Rate=7 lfo2Shape=5 glossAmt=.5 echoMix=.2 echoTime=2 echoFb=.6" },

        { "MELTED PLASTIC", "DREAM", V, "macroMelt=.55 hyperAmt=.35 haloMix=.3 haloShimmer=.3 drive=4 driveMode=1" },
        { "CLOUD SAVE", "DREAM", C, "outGain=3.5 haloMix=.55 haloSize=.85 haloShimmer=.7 hyperAmt=.45 echoMix=.25 echoTime=9 echoFb=.55 hpfCutoff=120 evolve=.4 evolveRate=3" },
        { "UNDERWATER RAVE", "DREAM", V, "lpfCutoff=900 filterReso=2.6 mod1Src=1 mod1Dst=6 mod1Amt=.22 lfo1Rate=5 lfo1Shape=0 haloMix=.35 haloSize=.6 hyperAmt=.5 hyperDetune=.7 stutterDepth=.35 stutterRate=2" },
        { "LIVING PATCH", "DREAM", L, "evolve=.7 evolveRate=3 hyperAmt=.3 haloMix=.25 haloShimmer=.3 echoMix=.12 glossAmt=.35 mod1Src=4 mod1Dst=6 mod1Amt=-.18 lpfCutoff=12000" },

        // v2 presets on the original engine, unchanged
        { "TUTORIAL", "CLASSIC V2", C, "engine=0 bitDepth=10 drive=2 clipPre=0 lpfCutoff=5000 stutterDepth=.4 dryWet=.6" },
        { "GECKO", "CLASSIC V2", P, "engine=0 bitDepth=3 downsample=7.2 drive=8 hpfCutoff=1800 filterReso=7.8 stutterRate=1 stutterDepth=1" },
        { "BRAT", "CLASSIC V2", C, "engine=0 bitDepth=8 drive=5 clipPre=0 lpfCutoff=4000 filterReso=4.4 stutterRate=2 stutterDepth=.7 dryWet=.8" },
        { "OIL", "CLASSIC V2", V, "engine=0 bitDepth=6 downsample=16.5 drive=3 clipPre=0 lpfCutoff=1200 filterReso=8.85 dryWet=.9" },
        { "DRAIN", "CLASSIC V2", V, "engine=0 bitDepth=12 downsample=25.8 drive=1.5 clipPre=0 lpfCutoff=2500 filterReso=2.18 stutterRate=4 stutterDepth=.3 dryWet=.5" },
        { "PC", "CLASSIC V2", C, "engine=0 bitDepth=7 drive=4 hpfCutoff=800 lpfCutoff=6000 filterReso=5.13 stutterRate=2 stutterDepth=.5 dryWet=.75" },
        { "NOIDED", "CLASSIC V2", P, "engine=0 bitDepth=2 downsample=5.65 drive=9 hpfCutoff=500 filterReso=.97 stutterRate=0 stutterDepth=1" },
        { "SLAYY", "CLASSIC V2", C, "engine=0 bitDepth=9 drive=4.5 clipPre=0 lpfCutoff=3500 filterReso=5.94 stutterDepth=.6 dryWet=.7" },
        { "GLASSBREAK", "CLASSIC V2", C, "engine=0 bitDepth=5 downsample=10.3 drive=6 clipPre=0 lpfCutoff=900 filterReso=6.83 stutterRate=2 stutterDepth=.8 dryWet=.85" },
        { "NIGHTCORE", "CLASSIC V2", C, "engine=0 bitDepth=10 downsample=28.9 drive=2 hpfCutoff=500 stutterRate=0 stutterDepth=.6 dryWet=.5" },
        { "TAPE MELT", "CLASSIC V2", V, "engine=0 bitDepth=12 downsample=19.6 drive=2 clipPre=0 lpfCutoff=3000 filterReso=1.46 dryWet=.6" },
        { "CIRCUIT BENT", "CLASSIC V2", P, "engine=0 bitDepth=2 downsample=4.1" },
        { "RADIO", "CLASSIC V2", C, "engine=0 bitDepth=8 downsample=13.4 hpfCutoff=300 lpfCutoff=4500 dryWet=.8" },
        { "STATIC", "CLASSIC V2", C, "engine=0 bitDepth=1 downsample=2.55 drive=1 clipPre=0 dryWet=.3" },
    };
    return list;
}

void applyPatch (juce::AudioProcessorValueTreeState& s, const juce::String& values, bool fromInit)
{
    std::map<juce::String, float> v;
    for (auto& t : juce::StringArray::fromTokens (values, " ", ""))
        if (t.containsChar ('=')) v[t.upToFirstOccurrenceOf ("=", false, false)] = t.fromFirstOccurrenceOf ("=", false, false).getFloatValue();
    for (auto* p : s.processor.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p))
        {
            const auto it = v.find (r->paramID);
            if (it == v.end() && (! fromInit || r->paramID == "key" || r->paramID == "scale")) continue;   // keep the song key when browsing
            const float n = it == v.end() ? r->getDefaultValue() : r->convertTo0to1 (it->second);
            if (std::abs (n - r->getValue()) > 1.0e-6f) { r->beginChangeGesture(); r->setValueNotifyingHost (n); r->endChangeGesture(); }
        }
}

//==============================================================================
struct Word { const char* words; const char* values; };
static const Word kWords[] = {
    { "crush crushed crunchy crunch bitcrush bitcrushed pixel pixelated 8bit 8-bit lofi lo-fi retro gameboy chiptune", "bitDepth=6 downsample=3.5 glossAmt=.3" },
    { "digital glassy icy cold crystal glass metallic metal chrome robotic", "neonAmt=.4 neonFb=.8 neonChord=1 hpfCutoff=120" },
    { "distorted distortion dirty gritty angry aggressive hard heavy harsh loud blown", "drive=20 driveMode=0 glossAmt=.6" },
    { "warm tube saturated analog fat thick cozy", "drive=8 driveMode=1 glossAmt=.25" },
    { "fold folded weird alien acid", "drive=14 driveMode=2 neonAmt=.25 neonChord=5" },
    { "shred fuzz fuzzy rage 808 destroyed destroy", "drive=24 driveMode=3 glossAmt=.5" },
    { "glitch glitchy glitched broken stutter stuttery stuttering chopped chop chops choppy", "glitchOn=1 step3=1 step4=1 step7=2 step8=2 step11=3 step14=1 step15=2 step16=2 glitchChance=.85" },
    { "tape stop tapestop rewind", "glitchOn=1 step13=4 step14=4 step15=4 step16=4" },
    { "reverse reversed backwards", "glitchOn=1 step5=3 step6=3 step13=3 step14=3" },
    { "chaos chaotic random insane crazy unhinged", "macroGlitch=.5 evolve=.8 evolveRate=1" },
    { "gate gated trance pulsing rhythmic", "stutterDepth=.85 stutterRate=1" },
    { "glitter glittery sparkle sparkly shiny shimmer shimmering shimmery bright angelic angel heavenly", "haloMix=.3 haloShimmer=.8 haloSize=.6 glossAmt=.45 hpfCutoff=140" },
    { "dreamy dream ethereal ambient cloud cloudy floaty airy space spacey huge massive", "haloMix=.48 haloSize=.85 haloShimmer=.45 hyperAmt=.4 echoMix=.18" },
    { "reverb wet room hall cathedral", "haloMix=.4 haloSize=.65" },
    { "echo delay echoes dub", "echoMix=.35 echoFb=.55 echoTime=7" },
    { "underwater muffled dark deep submerged sad", "lpfCutoff=900 filterReso=2 haloMix=.25" },
    { "melt melted melting liquid gooey slime slimy wobbly drunk vaporwave", "macroMelt=.5" },
    { "phone telephone radio tinny thin", "hpfCutoff=480 lpfCutoff=3600 filterReso=1.5 drive=12 driveMode=1" },
    { "wide stereo super supersaw detuned lush", "hyperAmt=.6 hyperDetune=.5 width=1.4" },
    { "hyperpop hyper pop bubblegum candy sugar sugary cute kawaii y2k sweet", "hyperAmt=.45 glossAmt=.6 drive=6 driveMode=1 haloMix=.14 haloShimmer=.4 width=1.25" },
    { "autotune autotuned tuned tune robot vocal vocals voice singer", "voxOn=1 tune=1" },
    { "chipmunk nightcore high helium baby fairy", "voxOn=1 pitch=7 formant=4" },
    { "demon low monster evil giant", "voxOn=1 pitch=-7 formant=-5 drive=7 driveMode=1" },
    { "evolving moving alive living morphing breathing modulated", "evolve=.65 evolveRate=2 mod1Src=4 mod1Dst=6 mod1Amt=-.2" },
    { "wobble wub lfo sweeping sweep", "lpfCutoff=1800 filterReso=3 mod1Src=1 mod1Dst=6 mod1Amt=.28 lfo1Rate=7 lfo1Shape=0" },
    { "punchy clean polished glossy crisp", "glossAmt=.55" },
    { "subtle gentle soft light", "dryWet=.5" },
};

PromptResult promptToPatch (const juce::String& text)
{
    static const juce::StringArray filler { "a","an","the","and","with","of","in","on","like","but","that","this","my","make","it","sound","sounds","some","more","bit","kinda","really","is","for","to","very","extremely","so","slightly","little","no","not","without","less","i","want","me","from","beat","synth","drums","guitar","lead","pad","song","sounding","effect","vibe","vibes" };
    PromptResult out; std::map<juce::String, float> v;
    auto tokens = juce::StringArray::fromTokens (text.toLowerCase(), " ,.;:!?/\t\n", "\""); tokens.removeEmptyStrings();
    float strength = 1.0f; bool negate = false;
    for (auto& t : tokens)
    {
        if (t == "very" || t == "extremely" || t == "really" || t == "insanely") { strength = 1.4f; continue; }
        if (t == "slightly" || t == "little" || t == "less") { strength = 0.5f; continue; }
        if (t == "no" || t == "not" || t == "without") { negate = true; continue; }
        const Word* hit = nullptr;
        for (auto& w : kWords) if (juce::StringArray::fromTokens (w.words, " ", "").contains (t)) { hit = &w; break; }
        if (hit == nullptr) { if (! filler.contains (t)) out.unknown << (out.unknown.isEmpty() ? "" : ", ") << t; continue; }
        if (! negate)
        {
            out.understood << (out.understood.isEmpty() ? "" : " + ") << t;
            for (auto& kv : juce::StringArray::fromTokens (hit->values, " ", ""))
            {
                const auto id = kv.upToFirstOccurrenceOf ("=", false, false); float x = kv.fromFirstOccurrenceOf ("=", false, false).getFloatValue();
                // only continuous "amount" style values scale with very / slightly
                static const juce::StringArray scalable { "drive","neonAmt","hyperAmt","haloMix","haloShimmer","glossAmt","echoMix","evolve","macroGlitch","macroMelt","pitch","formant","stutterDepth","mod1Amt" };
                if (scalable.contains (id)) x *= strength;
                if (id == "bitDepth") x = juce::jlimit (1.0f, 16.0f, 16.0f - (16.0f - x) * strength);
                const auto it = v.find (id);
                const bool blend = it != v.end() && scalable.contains (id);
                v[id] = blend ? (std::abs (x) > std::abs (it->second) ? x : it->second) : x;
            }
        }
        strength = 1.0f; negate = false;
    }
    for (auto& [id, x] : v) out.values << id << "=" << juce::String (x, 4) << " ";
    return out;
}

//==============================================================================
juce::String mutatePatch (juce::AudioProcessorValueTreeState& s, float weird, juce::Random& rng)
{
    // id, how far it may move at full weirdness, chance of moving, value ceiling (normalised)
    struct M { const char* id; float range, chance, hi; };
    static constexpr M ms[] = { { "bitDepth", .5f, .4f, 1 }, { "downsample", .2f, .3f, .4f }, { "drive", .5f, .6f, .75f }, { "hpfCutoff", .35f, .4f, .55f }, { "lpfCutoff", .4f, .4f, 1 }, { "filterReso", .4f, .4f, .75f },
        { "jitter", .7f, .3f, 1 }, { "formant", .25f, .4f, 1 }, { "neonAmt", .6f, .45f, .8f }, { "neonFb", .5f, .5f, 1 }, { "hyperAmt", .7f, .6f, .9f }, { "hyperDetune", .6f, .5f, 1 }, { "echoMix", .4f, .4f, .5f },
        { "echoFb", .5f, .5f, .8f }, { "haloMix", .5f, .5f, .6f }, { "haloSize", .6f, .5f, 1 }, { "haloShimmer", .8f, .5f, 1 }, { "glossAmt", .5f, .5f, .85f }, { "width", .25f, .4f, .8f }, { "stutterDepth", .6f, .2f, 1 }, { "evolve", .6f, .3f, 1 } };
    juce::String out;
    auto set = [&] (const juce::String& id, float n) { if (auto* p = s.getParameter (id)) out << id << "=" << juce::String (p->convertFrom0to1 (juce::jlimit (0.0f, 1.0f, n)), 4) << " "; };
    for (auto& m : ms)
        if (rng.nextFloat() < m.chance * (0.4f + 0.6f * weird) + 0.1f)
        {
            const float cur = s.getParameter (m.id)->getValue(), d = (rng.nextFloat() * 2.0f - 1.0f) * m.range * (0.15f + 0.85f * weird);
            float n = cur + d; if (n < 0) n = -n * 0.5f;
            set (m.id, juce::jlimit (0.0f, std::max (m.hi, juce::jmin (cur, 1.0f)), n));
        }
    auto pick = [&] (const char* id, int count, float chance) { if (rng.nextFloat() < chance * weird) out << id << "=" << rng.nextInt (count) << " "; };
    pick ("driveMode", kDriveModes.size(), .7f); pick ("neonChord", kChords.size(), .6f); pick ("echoTime", kEchoTimes.size(), .5f); pick ("lfo1Shape", kLfoShapes.size(), .6f); pick ("lfo2Rate", kLfoRates.size(), .5f);
    if (rng.nextFloat() < 0.5f * weird)
    {
        const int slot = rng.nextInt (3);
        static constexpr int dests[] = { dLpf, dHyper, dNeon, dDown, dHalo, dReso, dFormant, dShimmer };
        out << modId (slot, "Src") << "=" << (1 + rng.nextInt (4)) << " " << modId (slot, "Dst") << "=" << dests[rng.nextInt (8)] << " " << modId (slot, "Amt") << "=" << juce::String ((rng.nextFloat() - 0.5f) * 0.8f * weird, 3) << " ";
    }
    if (rng.nextFloat() < weird * 0.8f)
    {
        out << "glitchOn=1 ";
        for (int i = 0; i < kNumSteps; ++i)
            if (rng.nextFloat() < 0.5f) out << stepId (i) << "=" << (rng.nextFloat() < 0.3f + 0.35f * weird && i % 4 != 0 ? 1 + rng.nextInt (7) : 0) << " ";
    }
    return out;
}
} // namespace hc
