#pragma once
#include <JuceHeader.h>

namespace hc
{
// Targets the mod matrix, EVOLVE and the UI mod rings all share
enum Dest { dPitch, dFormant, dBits, dDown, dDrive, dHpf, dLpf, dReso, dNeonTune, dNeon, dHyper, dEcho, dEchoFb,
            dHalo, dShimmer, dGloss, dWidth, dGate, dGlitch, dBlend, kNumDests };

struct DestInfo { const char* id; const char* label; float evolve; };
inline constexpr DestInfo kDests[kNumDests] = {
    { "pitch", "Pitch", 0 },           { "formant", "Formant", 0.22f },   { "bitDepth", "Crunch", -0.18f }, { "downsample", "Mangle", 0.10f },
    { "drive", "Smash", 0.16f },       { "hpfCutoff", "Slice", 0.22f },   { "lpfCutoff", "Scream", -0.30f },{ "filterReso", "Reso", 0.25f },
    { "neonTune", "Neon Tune", 0 },    { "neonAmt", "Neon", 0.35f },      { "hyperAmt", "Hyper", 0.45f },   { "echoMix", "Echo", 0.30f },
    { "echoFb", "Echo Fb", 0.25f },    { "haloMix", "Halo", 0.35f },      { "haloShimmer", "Shimmer", 0.5f },{ "glossAmt", "Gloss", 0.2f },
    { "width", "Width", 0.12f },       { "stutterDepth", "Chop", 0.25f }, { "glitchAmt", "Glitch", 0 },     { "dryWet", "Blend", 0 } };

enum ModSource { sOff, sLfo1, sLfo2, sEnv, sDrift, kNumSources };
constexpr int kNumSlots = 6;
constexpr int kNumSteps = 16;

inline const juce::StringArray kGateRates   { "1/32","1/16","1/8","1/4","1/2","1","2","4" };
inline const juce::StringArray kDriveModes  { "HARD", "TUBE", "FOLD", "SHRED", "DIGI" };
inline const juce::StringArray kKeys        { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
inline const juce::StringArray kScales      { "Chromatic", "Major", "Minor", "Maj Penta", "Min Penta", "Harm Minor" };
inline const juce::StringArray kVoxModes    { "VOICE", "POLY" };
inline const juce::StringArray kChords      { "Octave", "Fifth", "Maj7", "Min7", "Sus", "Alien" };
inline const juce::StringArray kEchoTimes   { "1/32","1/16T","1/16","1/8T","1/16D","1/8","1/4T","1/8D","1/4","1/4D","1/2" };
inline constexpr float kEchoBeats[] = { 0.125f, 1.0f/6, 0.25f, 1.0f/3, 0.375f, 0.5f, 2.0f/3, 0.75f, 1.0f, 1.5f, 2.0f };
inline const juce::StringArray kLfoRates    { "8 bar","4 bar","2 bar","1 bar","1/2","1/4","1/4T","1/8","1/8T","1/16","1/32" };
inline constexpr float kLfoBeats[] = { 32, 16, 8, 4, 2, 1, 2.0f/3, 0.5f, 1.0f/3, 0.25f, 0.125f };
inline const juce::StringArray kLfoShapes   { "Sine", "Tri", "Saw Up", "Saw Dn", "Square", "S+H", "Drift" };
inline const juce::StringArray kEvolveRates { "1 beat", "1/2 bar", "1 bar", "2 bar", "4 bar" };
inline constexpr float kEvolveBeats[] = { 1, 2, 4, 8, 16 };
inline const juce::StringArray kStepRates   { "1/8", "1/16", "1/32" };
inline constexpr float kStepBeats[] = { 0.5f, 0.25f, 0.125f };
inline const juce::StringArray kActions     { "-", "Chop", "Roll", "Reverse", "Tape Stop", "Oct Up", "Oct Down", "Crush", "Mute" };
inline const juce::StringArray kSources     { "Off", "LFO 1", "LFO 2", "Env", "Drift" };
inline const juce::StringArray kEngines     { "CLASSIC", "HD" };

inline juce::StringArray destNames() { juce::StringArray a; for (auto& d : kDests) a.add (d.label); return a; }
inline juce::String stepId (int i)   { return "step" + juce::String (i + 1); }
inline juce::String modId (int i, const char* part) { return "mod" + juce::String (i + 1) + part; }

juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
} // namespace hc
