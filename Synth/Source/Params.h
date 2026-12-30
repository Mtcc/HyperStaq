#pragma once
#include "../../Source/dsp/Colour.h"
#include "../../Source/dsp/GlitchSeq.h"

namespace hb
{
// Everything the mod matrix can move. The first group is per voice, the rest is shared by all voices.
enum Dest { dPitch, dAShape, dATone, dADet, dALev, dBShape, dBTone, dBDet, dBLev, dNoise, dCut, dReso, dPan, kVoiceDests,
            dDrive = kVoiceDests, dBits, dDown, dHyper, dEcho, dHalo, dShim, dGlitch, dWidth, kNumDests };
struct DestInfo { const char* id; const char* label; };
inline constexpr DestInfo kDests[kNumDests] = {
    { "pitch", "Pitch" }, { "aShape", "A Shape" }, { "aTone", "A Tone" }, { "aDetune", "A Detune" }, { "aLevel", "A Level" },
    { "bShape", "B Shape" }, { "bTone", "B Tone" }, { "bDetune", "B Detune" }, { "bLevel", "B Level" }, { "noise", "Noise" },
    { "cutoff", "Cutoff" }, { "reso", "Reso" }, { "pan", "Pan" },
    { "drive", "Smash" }, { "bits", "Crunch" }, { "down", "Mangle" }, { "hyper", "Hyper" }, { "echoMix", "Echo" }, { "haloMix", "Halo" },
    { "haloShimmer", "Shimmer" }, { "glitchAmt", "Glitch" }, { "width", "Width" } };

enum Source { sOff, sLfo1, sLfo2, sModEnv, sVel, sWheel, sKey, sRandom, sDrift, sTouch, kNumSources };
enum OscType { oSuper, oPulse, oFm, oVox, oPluck, oChip, oSine, kNumOscTypes };
enum Step { tPlay, tRest, tAccent, tOctUp, tRatchet, tTie, kNumStepTypes };
constexpr int kFirstEvent = 9;            // glitch steps from here on add a sound of their own
constexpr int kNumSlots = 6, kNumSteps = 16;

inline const juce::StringArray kSources    { "Off", "LFO 1", "LFO 2", "Mod Env", "Velocity", "Mod Wheel", "Key", "Random", "Drift", "Pressure" };
#if BOTANICA
inline const juce::StringArray kOscTypes   { "BOW", "REED", "CHIME", "WHISPER", "ROOT STRING", "SEEDS", "HOLLOW" };
inline const juce::StringArray kShapeNames { "Pressure", "Bite", "Bright", "Vowel", "Bright", "Spread", "Breath" };
inline const juce::StringArray kToneNames  { "Body", "Breath", "Material", "Throat", "Sustain", "Rain", "Overblow" };
#else
inline const juce::StringArray kOscTypes   { "SUPERSAW", "PULSE", "FM", "VOX", "PLUCK", "CHIP", "SINE" };
inline const juce::StringArray kShapeNames { "Sparkle", "Width", "Depth", "Vowel", "Bright", "Wave", "Fold" };
inline const juce::StringArray kToneNames  { "Square", "PWM", "Ratio", "Throat", "Sustain", "Crunch", "Skew" };
#endif
inline const juce::StringArray kFilters    { "LOW 24", "LOW 12", "BAND", "HIGH" };
inline const juce::StringArray kVoiceModes { "POLY", "MONO", "LEGATO" };
inline const juce::StringArray kChords     { "OFF", "OCTAVE", "FIFTH", "TRIAD", "SEVENTH", "NINTH", "WIDE" };
inline const juce::StringArray kKeys       { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
inline const juce::StringArray kScales     { "Major", "Minor", "Harm Minor", "Dorian", "Phrygian" };
inline const juce::StringArray kArpModes   { "UP", "DOWN", "UP DOWN", "PLAYED", "RANDOM", "CHORD" };
inline const juce::StringArray kArpRates   { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
inline constexpr double kArpBeats[] = { 1.0, 0.5, 1.0 / 3, 0.25, 1.0 / 6, 0.125 };
inline const juce::StringArray kLfoRates   { "8 bar","4 bar","2 bar","1 bar","1/2","1/4","1/4T","1/8","1/8T","1/16","1/32" };
inline constexpr float kLfoBeats[] = { 32, 16, 8, 4, 2, 1, 2.0f / 3, 0.5f, 1.0f / 3, 0.25f, 0.125f };
inline const juce::StringArray kLfoShapes  { "Sine", "Tri", "Saw Up", "Saw Dn", "Square", "S+H", "Drift" };
inline const juce::StringArray kDriveModes { "HARD", "TUBE", "FOLD", "SHRED", "DIGI" };
inline const juce::StringArray kEchoTimes  { "1/32","1/16T","1/16","1/8T","1/16D","1/8","1/4T","1/8D","1/4","1/4D","1/2" };
inline constexpr float kEchoBeats[] = { 0.125f, 1.0f / 6, 0.25f, 1.0f / 3, 0.375f, 0.5f, 2.0f / 3, 0.75f, 1.0f, 1.5f, 2.0f };
inline const juce::StringArray kStepRates  { "1/8", "1/16", "1/32" };
inline constexpr float kStepBeats[] = { 0.5f, 0.25f, 0.125f };
inline const juce::StringArray kActions    { "-", "Chop", "Roll", "Reverse", "Tape Stop", "Oct Up", "Oct Down", "Crush", "Mute",
   #if BOTANICA
    "Drip", "Chirp", "Crackle", "Gust", "Cricket", "Knock" };
   #else
    "Coin", "Jump", "Power Up", "Laser", "Boom", "Warp" };
   #endif
inline const juce::StringArray kChipArps { "OFF", "OCTAVE", "FIFTH", "MAJOR", "MINOR", "SEVENTH", "SUS" };
inline constexpr int kChipSteps[7][4] = { { 0, 0, 0, 0 }, { 0, 12, 0, 12 }, { 0, 7, 12, 7 }, { 0, 4, 7, 12 }, { 0, 3, 7, 12 }, { 0, 4, 7, 10 }, { 0, 5, 7, 12 } };
inline const juce::StringArray kStepTypes  { "Play", "Rest", "Accent", "Oct Up", "Ratchet", "Tie" };

// One block's worth of plain parameter values
struct Patch
{
    struct Osc { float type, oct, semi, fine, shape, tone, uni, detune, level; } osc[2];
    float sub, noise, fType, cutoff, reso, fDrive, fEnv, fKey;
    float aA, aD, aS, aR, mA, mD, mS, mR, velAmt;
    float mode, glide, pitch, pEnv, pDecay, vib, vibRate, bend, pan, chord, key, scale;
    float arpOn, arpMode, arpRate, arpOct, arpGate, arpSwing, arpHold, arpStep[kNumSteps];
    float glitchOn, glitchAmt, glitchChance, glitchRate, eventAmt, chipArp, step[kNumSteps];
    float drive, driveMode, bits, down, hyper, hyperDetune, echoMix, echoFb, echoTime, haloMix, haloSize, haloShimmer, gloss, width, limiter, outGain;
    float bloom, talk, wreck, melt;
    float lfoRate[2], lfoShape[2], src[kNumSlots], dst[kNumSlots], amt[kNumSlots];
    float base[kNumDests]; const juce::NormalisableRange<float>* range[kNumDests];
};

// Copies the host-visible parameters into a Patch without locking
struct PatchReader
{
    explicit PatchReader (juce::AudioProcessorValueTreeState&);
    void read (Patch&) const;
    struct Link { std::atomic<float>* from; size_t offset; };
    std::vector<Link> links; std::atomic<float>* dest[kNumDests]; const juce::NormalisableRange<float>* range[kNumDests];
};

inline juce::StringArray destNames() { juce::StringArray a; for (auto& d : kDests) a.add (d.label); return a; }
inline juce::String stepId (int i)    { return "step" + juce::String (i + 1); }
inline juce::String arpStepId (int i) { return "arpStep" + juce::String (i + 1); }
inline juce::String modId (int i, const char* part) { return "mod" + juce::String (i + 1) + part; }
juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

inline float lfoValue (int shape, double beats, float period, int salt)
{
    const double c = beats / period; const auto cyc = (int64_t) std::floor (c); const float p = (float) (c - (double) cyc);
    switch (shape)
    {
        case 1:  return 1.0f - 4.0f * std::abs (p - 0.5f);
        case 2:  return p * 2.0f - 1.0f;
        case 3:  return 1.0f - p * 2.0f;
        case 4:  return p < 0.5f ? 1.0f : -1.0f;
        case 5:  return hc::hash01 (cyc, salt) * 2.0f - 1.0f;
        case 6:  return hc::lerp (hc::hash01 (cyc, salt), hc::hash01 (cyc + 1, salt), hc::smoothstep (p)) * 2.0f - 1.0f;
        default: return std::sin (hc::kTau * p);
    }
}
} // namespace hb
