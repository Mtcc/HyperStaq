#pragma once
#include "Params.h"

namespace db
{
// Kits: one line per pad, "model tune decay tone snap drive pan level send". Extra holds the shared controls.
struct Kit { const char* name; const char* pads[kPads]; const char* extra; const char* groove; };
// Grooves: 0-9 is the chance in tenths that a step plays. A = accent, g = ghost, 2 3 roll as "r" "t", o = one in four.
struct Groove { const char* name; const char* lane[kLanes]; float swing; int rate; };

#if BOTANICA
inline const std::vector<Groove>& grooves()
{
    static const std::vector<Groove> g {
        { "FOREST WALK", { "A000000090000000", "0000A0000000A003", "0020003000200050", "9g9g9g9g9g9g9g9r", "0000000000000000", "0000002000400200", "0000000300000030", "0050000000500000", "" }, 0.2f, 1 },
        { "HEARTBEAT",   { "A00g00000000A00g", "0000000050000000", "0000000000000020", "g000g000g000g000", "9000000000000000", "0000000000300000", "0000000200000000", "0000300000003000", "" }, 0, 1 },
        { "RAIN DANCE",  { "A00090A000900000", "0000A00g0000A0g0", "0300030003000300", "9999999999999999", "0000000000000000", "0030009000300090", "0405040504050405", "0020000000200020", "" }, 0.1f, 1 },
        { "FIRE CIRCLE", { "A0090090A0090050", "00A000g000A00g0g", "0050500050500050", "9g99g99g9g99g99g", "0000000000000000", "0000900900090090", "0000000000000000", "9000900090009000", "" }, 0, 1 },
        { "MOSS DUB",    { "A000000000500000", "00000000A0000000", "0000003000000300", "0090009000900090", "0000000000000005", "0002000000020000", "0000000000003000", "0009000000090003", "0000000000000005" }, 0.25f, 1 },
        { "NIGHT WALTZ", { "A00000000000", "0000900090000", "000020000020", "9g9g9g9g9g9g", "000000000000", "000000500000", "003000000300", "0000A000A000", "" }, 0, 1 },
        { "UNDERGROWTH", { "A000000000A00000", "0000A00g0g00A00g", "0020000000300000", "9g9g9g9g9g9g9g9g", "0000000000000000", "0000000400000050", "0000000000200000", "0060003000600030", "" }, 0, 3 },
        { "STILL POND",  { "9000000000000000", "0000000000000000", "0000000000000000", "0000g0000000g000", "9000000000000000", "0000000020000000", "0030020000300200", "0000000040000000", "" }, 0, 0 } };
    return g;
}
inline const std::vector<db::Kit>& kits()
{
    static const std::vector<db::Kit> k {
        { "HOLLOW OAK",   { "0 0 .5 .4 .5 .1 0 .95 .05", "1 0 .45 .5 .6 0 0 .8 .15", "2 0 .4 .5 .6 0 .15 .6 .2", "3 0 .3 .5 .7 0 -.2 .55 .08", "4 0 .5 .4 .3 0 .25 .5 .25", "5 0 .4 .5 .4 0 -.3 .7 .2", "6 0 .5 .4 .5 0 .35 .55 .4", "7 0 .4 .3 .5 0 -.4 .5 .3" }, "punch=.15 space=.35 size=.4", "FOREST WALK" },
        { "DEER HIDE",    { "1 -9 .7 .3 .5 .15 0 .95 .1", "1 0 .5 .6 .7 0 .1 .8 .2", "1 7 .35 .7 .8 0 -.2 .65 .2", "8 0 .3 .4 .4 0 .25 .5 .1", "3 -3 .5 .4 .3 0 -.3 .5 .15", "5 -5 .5 .4 .4 0 -.35 .7 .2", "5 2 .4 .5 .4 0 .35 .65 .2", "7 -5 .3 .3 .6 0 0 .5 .2" }, "punch=.25 space=.3 size=.35", "FIRE CIRCLE" },
        { "RAIN BARREL",  { "0 -2 .55 .3 .3 0 0 .9 .1", "6 -5 .7 .5 .6 0 0 .75 .4", "6 3 .5 .6 .7 0 -.3 .6 .45", "3 2 .2 .7 .8 0 .2 .4 .15", "4 0 .7 .7 .1 0 0 .45 .35", "5 5 .35 .6 .3 0 .3 .55 .3", "6 9 .4 .6 .8 0 .45 .5 .5", "9 7 .5 .5 .5 0 -.35 .4 .5" }, "punch=.1 space=.6 size=.6", "RAIN DANCE" },
        { "RIVER STONES", { "0 3 .35 .6 .6 .1 0 .9 .1", "7 -7 .5 .3 .7 .1 0 .75 .25", "7 0 .4 .5 .6 0 -.25 .6 .25", "8 5 .15 .6 .6 0 .2 .5 .1", "8 0 .5 .5 .5 0 -.2 .45 .2", "7 -12 .6 .2 .5 0 .3 .65 .3", "7 7 .3 .7 .4 0 .4 .5 .35", "9 0 .4 .6 .7 0 -.4 .45 .4" }, "punch=.2 space=.4 size=.45", "UNDERGROWTH" },
        { "BIRCH BRUSHES",{ "0 1 .4 .2 .25 0 0 .85 .08", "4 -3 .25 .5 .85 0 0 .85 .15", "2 -4 .5 .4 .5 0 .15 .6 .15", "3 3 .15 .7 .9 0 -.2 .5 .05", "4 4 .6 .7 .2 0 .2 .45 .2", "5 -2 .45 .3 .3 0 -.3 .6 .2", "7 2 .25 .4 .4 0 .35 .5 .2", "9 -5 .3 .3 .4 0 0 .4 .3" }, "punch=.05 space=.28 size=.35 human=.35", "NIGHT WALTZ" },
        { "TEMPLE MOSS",  { "1 -12 .85 .2 .4 .1 0 .95 .2", "9 -12 .5 .6 .7 0 0 .6 .5", "7 -3 .5 .5 .5 0 -.2 .55 .45", "8 -2 .4 .3 .4 0 .3 .5 .3", "9 0 .7 .6 .4 0 0 .5 .55", "5 -7 .6 .3 .3 0 -.35 .65 .4", "6 0 .6 .4 .5 0 .35 .5 .55", "9 12 .5 .7 .6 0 .2 .4 .6" }, "punch=.1 space=.75 size=.75", "STILL POND" },
        { "ROOT CELLAR",  { "0 -4 .75 .5 .7 .55 0 .95 .05", "1 3 .35 .7 .9 .5 0 .8 .15", "2 -7 .7 .6 .9 .4 .1 .7 .15", "3 -4 .2 .4 .8 .3 -.15 .6 .05", "8 -5 .6 .4 .7 .3 .2 .55 .15", "5 -9 .5 .6 .6 .5 -.3 .7 .15", "7 -9 .4 .6 .7 .4 .3 .6 .2", "6 -9 .7 .3 .7 .3 0 .6 .3" }, "punch=.45 crunch=.25 gloss=.35 space=.25 size=.3", "MOSS DUB" },
        { "LEAF LITTER",  { "0 5 .3 .3 .4 .1 0 .85 .05", "4 0 .3 .6 .95 .2 0 .8 .2", "2 4 .6 .6 .9 0 -.3 .6 .2", "4 9 .1 .8 1 0 .25 .5 .05", "8 7 .5 .7 .3 0 -.2 .45 .2", "2 -12 .8 .5 .9 0 .3 .65 .2", "8 0 .25 .5 .9 0 .4 .5 .2", "6 5 .4 .6 .6 0 -.4 .5 .35" }, "punch=.2 space=.3 size=.35 human=.2", "HEARTBEAT" } };
    return k;
}
#else
inline const std::vector<Groove>& grooves()
{
    static const std::vector<Groove> g {
        { "HYPERPOP", { "A0050090A0003090", "0000A00g0000A00r", "0000900000009003", "99r999t999r99999", "0000000000000090", "0000000000000350", "0000003000000050", "9009009090090090", "0000000000000056" }, 0, 1 },
        { "JERSEY",   { "A000A00090090090", "0000000000000000", "0000A000000A0000", "0090009000900090", "0000000000000050", "0000000000003000", "0050000005000050", "0000000900000090", "0000000000000005" }, 0, 1 },
        { "DNB",      { "A000000000A00000", "0000A00g0g00A00g", "0000000000000020", "90g090g090g090r0", "9000000000000000", "0000000000000003", "0000000000000200", "0000000000000000", "0000000000000004" }, 0, 1 },
        { "TRAP",     { "A00000050090000g", "00000000A0000000", "0000000090000020", "9g9r9g9t9g9r9t99", "0000000000000050", "0000000000003040", "0000000200000000", "0000500000000050", "" }, 0, 1 },
        { "HOUSE",    { "A000A000A000A003", "0000000000000000", "0000A0000000A000", "009g009g009g009r", "0000000000000040", "0002000000020050", "0000000300000000", "9009009000900900", "" }, 0.15f, 1 },
        { "CHIPTUNE", { "A000900090009000", "0000A0000000A0r0", "0000000000000000", "9090909090909090", "0000000000000000", "0000000000300050", "0000000500000050", "9099099090990990", "0000000000000000" }, 0, 1 },
        { "BREAK",    { "A0900000009A0000", "0000A00g0g00A00g", "0000000000000000", "9090909090909090", "0000000000000050", "0000000000000040", "0000000000000000", "0000000200000000", "0000002000050043" }, 0.12f, 1 },
        { "LOFI",     { "A00000g090500000", "0000A0000000A00g", "0000300000003000", "9g9g9g9g9g9g9g9g", "0000000000000020", "0000000000000200", "0000000000000000", "0005000000050000", "" }, 0.45f, 1 } };
    return g;
}
inline const std::vector<db::Kit>& kits()
{
    static const std::vector<db::Kit> k {
        { "CANDY CRUSHER", { "0 0 .55 .45 .7 .35 0 .95 0", "1 2 .4 .65 .8 .3 0 .8 .15", "2 0 .4 .6 .6 .2 0 .75 .2", "3 0 .25 .6 .7 0 .12 .55 .03", "4 0 .4 .6 .5 0 -.2 .5 .12", "5 3 .4 .5 .7 .2 -.3 .7 .15", "6 5 .4 .4 .7 .2 .3 .6 .2", "7 0 .35 .5 .6 0 -.15 .5 .2" }, "punch=.4 gloss=.4 space=.3", "HYPERPOP" },
        { "8-BIT ARCADE",  { "6 -10 .4 .1 .5 .2 0 .9 0", "8 5 .35 .3 .4 0 0 .75 .05", "8 12 .2 .2 .2 0 0 .6 .05", "8 24 .05 .1 .1 0 .1 .5 0", "8 9 .5 .1 .9 0 -.1 .5 .05", "7 -12 .35 .1 .2 0 -.3 .6 .05", "6 7 .5 1 .9 0 .3 .5 .1", "7 0 .3 .5 .9 0 0 .5 .1" }, "punch=.1 crunch=.12 space=.12 size=.2", "CHIPTUNE" },
        { "808 PRINCESS",  { "0 -3 .9 .55 .5 .3 0 .95 0", "1 -1 .35 .5 .5 0 0 .75 .1", "2 -2 .5 .5 .4 0 0 .8 .2", "3 1 .12 .7 .5 0 .1 .5 .02", "4 0 .35 .7 .3 0 -.1 .45 .1", "5 -5 .6 .3 .4 0 -.25 .7 .12", "9 0 .4 .4 .6 0 .3 .5 .1", "7 7 .3 .2 .5 0 .2 .45 .25" }, "punch=.3 gloss=.3 space=.3 size=.4", "TRAP" },
        { "BUBBLEGUM CLUB",{ "0 1 .4 .35 .8 .25 0 .95 0", "2 3 .3 .7 .8 .2 0 .75 .15", "2 -1 .45 .5 .5 .15 0 .8 .2", "3 2 .3 .5 .8 0 .1 .55 .03", "4 2 .3 .7 .6 0 -.2 .5 .1", "5 7 .3 .6 .8 .1 .3 .65 .15", "6 12 .25 .2 .9 0 -.3 .55 .2", "9 5 .3 .6 .7 0 .25 .5 .15" }, "punch=.45 gloss=.45 space=.25", "JERSEY" },
        { "NEON BREAKER",  { "0 4 .35 .5 .9 .4 0 .9 .02", "1 4 .45 .7 1 .4 0 .85 .1", "1 9 .25 .8 .9 .2 .1 .6 .1", "3 -2 .3 .4 .8 .1 .1 .55 .04", "4 -3 .45 .5 .7 .1 -.15 .55 .1", "5 0 .35 .5 .8 .3 -.3 .7 .1", "8 0 .4 .4 .6 .2 .2 .5 .15", "6 0 .3 .7 .8 .2 0 .5 .2" }, "punch=.5 crunch=.12 gloss=.4 space=.2 size=.3", "DNB" },
        { "BOSS BATTLE",   { "0 0 .6 .9 1 .8 0 .95 0", "8 2 .5 .4 .5 .5 0 .8 .15", "1 -4 .5 .6 1 .7 0 .8 .1", "3 -5 .2 .2 .9 .5 .1 .6 .02", "8 -8 .8 .2 .3 .3 -.1 .6 .2", "5 -7 .5 .7 .9 .6 -.3 .75 .1", "6 -5 .7 .9 1 .5 .3 .6 .2", "7 -5 .4 .9 1 .3 0 .55 .15" }, "punch=.5 crunch=.35 gloss=.5 space=.2 size=.3", "BREAK" },
        { "CLOUD KIT",     { "0 -1 .6 .2 .3 .05 0 .9 .05", "1 -3 .5 .4 .4 0 0 .7 .4", "2 -5 .7 .3 .3 0 0 .65 .5", "3 3 .3 .7 .3 0 .2 .45 .2", "4 4 .6 .7 .2 0 -.2 .4 .4", "5 0 .6 .3 .3 0 -.3 .6 .4", "6 12 .6 0 .4 0 .35 .45 .6", "7 12 .5 .1 .5 0 -.2 .4 .6" }, "punch=.1 space=.7 size=.7 gloss=.2", "LOFI" },
        { "STARLIGHT 909", { "0 2 .45 .6 .75 .3 0 .95 0", "1 3 .4 .7 .8 .2 0 .8 .1", "2 1 .4 .6 .6 .1 0 .8 .15", "3 3 .2 .5 .8 0 .1 .55 .02", "4 3 .35 .5 .7 0 -.1 .5 .06", "5 4 .45 .4 .6 .1 -.3 .65 .12", "5 11 .4 .4 .6 .1 .3 .6 .12", "9 2 .35 .5 .7 0 .2 .5 .1" }, "punch=.4 gloss=.35 space=.25", "HOUSE" } };
    return k;
}
#endif

inline juce::String kitValues (const db::Kit& k)
{
    juce::String o; for (int p = 0; p < kPads; ++p) { auto t = juce::StringArray::fromTokens (k.pads[p], " ", ""); for (int i = 0; i < 9; ++i) o << padId (p, kPadFields[i]) << "=" << t[i] << " "; } return o + k.extra;
}
inline void apply (juce::AudioProcessorValueTreeState& s, const juce::String& values, bool fromInit)
{
    std::map<juce::String, float> v; for (auto& t : juce::StringArray::fromTokens (values, " ", "")) if (t.containsChar ('=')) v[t.upToFirstOccurrenceOf ("=", false, false)] = t.fromFirstOccurrenceOf ("=", false, false).getFloatValue();
    for (auto* p : s.processor.getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p))
    {
        const auto it = v.find (r->paramID); const bool groove = r->paramID == "swing" || r->paramID == "rate" || r->paramID == "pattern" || r->paramID == "chain" || r->paramID.endsWith ("Length"); if (it == v.end() && (! fromInit || groove)) continue;
        const float n = it == v.end() ? r->getDefaultValue() : r->convertTo0to1 (it->second); if (std::abs (n - r->getValue()) > 1.0e-6f) { r->beginChangeGesture(); r->setValueNotifyingHost (n); r->endChangeGesture(); }
    }
}
// Writes a fresh take on a groove into one pattern. wild 0 follows it closely, 1 bends every rule but the downbeat.
inline void growGroove (Bank& b, int pat, const Groove& g, float wild, juce::Random& r)
{
    for (int l = 0; l < kLanes; ++l)
    {
        const juce::String s (g.lane[l]); const int n = s.length(); for (int i = 0; i < kSteps; ++i)
        {
            if (n == 0) { b.set (pat, l, i, wild > 0.6f && l == 8 && i > 10 && r.nextFloat() < 0.25f * wild ? 1 + r.nextInt (7) : 0); continue; } const auto c = s[i % n]; int v = Off;
            if (l == 8) v = c == '0' ? 0 : r.nextFloat() < 0.4f + 0.5f * wild ? (r.nextFloat() < wild ? 1 + r.nextInt (7) : (int) (c - '0')) : 0;
            else if (c == 'A') v = Accent; else if (c == 'g') v = Ghost; else if (c == 'r') v = r.nextFloat() < 0.6f ? Roll2 : Hit; else if (c == 't') v = r.nextFloat() < 0.6f ? Roll3 : Hit; else if (c == 'o') v = Fourth; else if (r.nextFloat() * 10 < (float) (c - '0') + 0.5f * (c != '0' ? 1.0f : 0.0f)) v = c == '9' ? Hit : r.nextFloat() < 0.3f ? Maybe : Hit;
            if (l < 8 && i != 0 && r.nextFloat() < wild * wild * 0.22f) { static constexpr int pool[] = { Off, Hit, Ghost, Ghost, Roll2, Maybe, Accent, Roll3 }; v = pool[r.nextInt (8)]; } b.set (pat, l, i, v);
        }
    }
}
// Turns pattern "from" into a fill in "to": same beat, busier ending
inline void makeFill (Bank& b, int from, int to, juce::Random& r)
{
    for (int l = 0; l < kLanes; ++l) for (int i = 0; i < kSteps; ++i) { int v = b.get (from, l, i); if (i >= 12 && l < 8) { if (l == 1 || l == 5) v = i == 15 ? Roll4 : r.nextFloat() < 0.75f ? (i == 14 ? Roll3 : r.nextBool() ? Roll2 : Hit) : v; else if (l == 0) v = i == 12 ? Accent : Off; } b.set (to, l, i, v); }
}
} // namespace db
