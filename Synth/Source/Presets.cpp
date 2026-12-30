#include "Presets.h"
#if BOTANICA
 #include "ForestBank.h"
#endif

namespace hb
{
#if ! BOTANICA
static constexpr juce::uint32 P = 0xffff2d95, C = 0xff00f0ff, V = 0xffa56bff, L = 0xffc6ff3d, O = 0xffff9a6b;

const std::vector<Preset>& factoryPresets()
{
    // aType: 0 supersaw 1 pulse 2 fm 3 vox 4 pluck 5 chip 6 sine
    // mod sources: 1 lfo1 2 lfo2 3 mod env 4 velocity 5 wheel 6 key 7 random 8 drift
    // mod targets: 0 pitch 1 aShape 2 aTone 5 bShape 6 bTone 9 noise 10 cutoff 12 pan
    static const std::vector<Preset> list {
        { "INIT", "START", C, "" },

        { "CANDY SAW", "LEAD", P, "outGain=5.5 aDetune=.42 aShape=.3 bType=1 bLevel=.35 bShape=.4 bOct=1 sub=.2 cutoff=13000 fEnv=.15 mD=500 aR=260 hyper=.3 haloMix=.18 haloShimmer=.4 gloss=.45 width=1.25" },
        { "SUGAR LASER", "LEAD", P, "outGain=3.9 mode=2 glide=70 aDetune=.25 aUni=5 aTone=.35 bType=5 bLevel=.4 bShape=.3 bOct=1 pEnv=12 pDecay=35 vib=.35 drive=10 echoMix=.2 echoTime=7 haloMix=.15 gloss=.5" },
        { "GLASS WHISTLE", "LEAD", C, "outGain=1.9 mode=2 glide=90 aType=6 aUni=1 aShape=.05 aTone=.2 bType=2 bLevel=.3 bShape=.25 bTone=.3 bOct=1 noise=.12 vib=.5 aA=12 aR=300 haloMix=.3 haloSize=.6 echoMix=.22" },
        { "BRATTY PULSE", "LEAD", L, "outGain=2.4 mode=1 aType=1 aUni=3 aShape=.45 aTone=.5 aDetune=.3 bType=1 bLevel=.5 bOct=-1 cutoff=4200 reso=.4 fEnv=.35 mD=260 drive=16 driveMode=0 gloss=.4" },
        { "ANGEL SYNC", "LEAD", V, "outGain=5 aShape=.8 aTone=.6 aDetune=.3 aUni=5 bType=3 bLevel=.55 bShape=.5 bUni=3 bTone=.4 cutoff=11000 haloMix=.32 haloShimmer=.8 hyper=.25 gloss=.35 vib=.2" },
        { "RAGE LEAD", "LEAD", P, "outGain=3.9 aDetune=.22 aUni=5 aTone=.2 bType=0 bLevel=.6 bOct=1 bUni=5 bDetune=.35 fDrive=.4 cutoff=9000 reso=.25 aD=900 aS=.6 bits=10 drive=12 driveMode=1 echoMix=.12 haloMix=.2 gloss=.5" },

        { "BUBBLE PLUCK", "PLUCK", P, "outGain=5.7 aType=6 aUni=1 aShape=.18 bType=1 bLevel=.35 bShape=.3 bOct=1 aD=240 aS=0 aR=200 pEnv=14 pDecay=18 cutoff=2600 fEnv=.45 mD=130 reso=.3 echoMix=.2 echoTime=5 haloMix=.16" },
        { "KAWAII HARP", "PLUCK", C, "outGain=10.5 aType=4 aLevel=.95 aShape=.6 aTone=.55 bType=2 bLevel=.35 bShape=.3 bTone=.62 bOct=1 aS=1 aR=900 haloMix=.35 haloShimmer=.6 haloSize=.6 hyper=.2" },
        { "SUPER STAB", "PLUCK", V, "outGain=4.8 aDetune=.45 bLevel=.6 bUni=7 bOct=1 bDetune=.4 aD=320 aS=0 aR=240 cutoff=1400 fEnv=.6 mD=220 reso=.2 chord=4 gloss=.5 haloMix=.22 hyper=.3 sub=.15" },
        { "WIRE STRING", "PLUCK", L, "outGain=8.7 aType=4 aLevel=1 aShape=.85 aTone=.35 aDetune=.5 bType=4 bLevel=.7 bShape=.7 bTone=.4 bOct=1 aS=1 aR=500 drive=9 driveMode=2 echoMix=.18 gloss=.4 haloMix=.12" },
        { "PIXEL POP", "PLUCK", L, "outGain=9.1 aType=5 aUni=1 aShape=.3 aTone=.2 bType=5 bLevel=.4 bShape=.7 bOct=1 aD=180 aS=0 aR=80 pEnv=24 pDecay=10 echoMix=.25 echoTime=2 echoFb=.5 width=1.3" },

        { "HEAVEN.EXE", "PAD", C, "outGain=-6.2 aDetune=.5 aShape=.2 bType=3 bLevel=.7 bShape=.5 bUni=5 bDetune=.35 aA=700 aR=2200 aS=1 cutoff=5200 haloMix=.5 haloSize=.8 haloShimmer=.7 hyper=.4 mod1Src=8 mod1Dst=5 mod1Amt=.3 mod2Src=1 mod2Dst=10 mod2Amt=.08 lfo1Rate=1 width=1.3" },
        { "PINK FOG", "PAD", P, "outGain=-4 aType=1 aUni=5 aTone=.7 aShape=.2 aDetune=.5 bType=0 bLevel=.5 bOct=-1 noise=.2 aA=1200 aR=3000 cutoff=1800 reso=.25 mod1Src=1 mod1Dst=10 mod1Amt=.12 lfo1Rate=0 lfo1Shape=0 haloMix=.45 haloSize=.75 echoMix=.2 echoTime=9 melt=.15" },
        { "CRYOSLEEP", "PAD", C, "outGain=-4.8 aType=2 aUni=4 aDetune=.35 aShape=.25 aTone=.3 bType=2 bLevel=.5 bUni=3 bShape=.35 bTone=.62 bOct=1 aA=900 aR=3500 haloMix=.55 haloSize=.9 haloShimmer=.6 mod1Src=2 mod1Dst=1 mod1Amt=.18 lfo2Rate=2 lfo2Shape=6 hyper=.35" },
        { "CLOUD CHOIR", "PAD", V, "outGain=-11.5 aType=3 aUni=7 aDetune=.4 aShape=.45 aTone=.3 bType=3 bLevel=.7 bUni=5 bShape=.2 bTone=.45 bOct=1 aA=350 aR=1600 vib=.35 chord=3 haloMix=.45 haloSize=.75 haloShimmer=.35 mod1Src=1 mod1Dst=1 mod1Amt=.2 lfo1Rate=2" },

        { "AH MACHINE", "VOCAL", V, "outGain=3.8 aType=3 aUni=3 aDetune=.2 aShape=.5 aTone=.35 bLevel=0 aA=15 aR=180 vib=.3 haloMix=.2 gloss=.45 echoMix=.12" },
        { "TALKING ROBOT", "VOCAL", L, "outGain=-0.7 mode=1 aType=3 aUni=1 aLevel=.95 aTone=.3 bType=1 bLevel=.25 bOct=-1 mod1Src=2 mod1Dst=1 mod1Amt=.9 lfo2Rate=7 lfo2Shape=5 drive=14 driveMode=1 bits=9 gloss=.6 glide=40" },
        { "VOCAL CHOPS", "VOCAL", P, "outGain=1.5 aType=3 aUni=3 aDetune=.25 aShape=.55 aTone=.55 arpOn=1 arpRate=3 arpGate=.55 arpMode=3 arpStep3=1 arpStep4=3 arpStep6=1 arpStep8=4 arpStep11=2 arpStep12=1 arpStep15=3 arpStep16=4 mod1Src=2 mod1Dst=1 mod1Amt=.6 lfo2Rate=9 lfo2Shape=5 pEnv=-5 pDecay=30 haloMix=.25 echoMix=.2 gloss=.5" },
        { "BABY ALIEN", "VOCAL", C, "outGain=0.2 mode=2 glide=110 aType=3 aUni=2 aShape=.75 aTone=.95 aOct=1 bType=6 bLevel=.3 vib=.6 vibRate=7 mod1Src=1 mod1Dst=1 mod1Amt=.35 lfo1Rate=5 hyper=.4 haloMix=.25 echoMix=.2 gloss=.4" },
        { "DEMON CHOIR", "VOCAL", P, "outGain=-1.7 aType=3 aUni=7 aDetune=.5 aShape=.4 aTone=0 aOct=-1 bType=3 bLevel=.8 bUni=5 bShape=.15 bTone=.1 sub=.35 aA=120 aR=900 drive=12 driveMode=1 haloMix=.35 haloSize=.8 gloss=.4" },

        { "808 CUTIE", "BASS", P, "outGain=-3.2 mode=2 glide=60 aType=6 aUni=1 aLevel=1 aShape=.12 aOct=-1 aD=2600 aS=0 aR=220 pEnv=24 pDecay=22 fKey=0 drive=9 driveMode=1 velAmt=.3" },
        { "808 MELTDOWN", "BASS", P, "outGain=-1.9 mode=2 glide=70 aType=6 aUni=1 aLevel=1 aShape=.3 aTone=.3 aOct=-1 aD=3200 aS=.1 aR=200 pEnv=30 pDecay=20 drive=30 driveMode=3 gloss=.45 fKey=0 velAmt=.2" },
        { "GUMMY BASS", "BASS", L, "outGain=-1.5 mode=1 aType=1 aUni=1 aShape=.2 aOct=-1 bLevel=.6 bUni=3 bOct=-1 bDetune=.15 sub=.5 cutoff=260 fEnv=.55 mD=230 reso=.55 fDrive=.45 glide=30 drive=6" },
        { "DUBBLEGUM GROWL", "BASS", V, "outGain=0 mode=1 aType=2 aUni=1 aLevel=.9 aShape=.6 aTone=.1 aOct=-1 bType=3 bLevel=.8 bUni=3 bOct=-1 bTone=.2 sub=.45 mod1Src=1 mod1Dst=1 mod1Amt=.3 mod2Src=1 mod2Dst=5 mod2Amt=.6 lfo1Rate=7 lfo1Shape=0 drive=20 driveMode=2 gloss=.6" },
        { "REESE PIECES", "BASS", O, "outGain=0.7 mode=1 aUni=3 aDetune=.4 aOct=-1 bLevel=.7 bUni=2 bDetune=.5 bOct=-2 sub=.4 cutoff=900 reso=.3 fDrive=.4 mod1Src=1 mod1Dst=10 mod1Amt=.12 lfo1Rate=3 drive=8 driveMode=1 width=1.1" },

        { "ICE BELL", "KEYS", C, "outGain=0.1 aType=2 aUni=2 aShape=.4 aTone=.45 aDetune=.15 bType=2 bLevel=.4 bShape=.3 bTone=.8 bOct=1 aD=1800 aS=0 aR=1400 mod1Src=3 mod1Dst=1 mod1Amt=.3 mD=500 haloMix=.32 haloShimmer=.5 echoMix=.12" },
        { "PLASTIC PIANO", "KEYS", O, "outGain=3.7 aType=2 aUni=2 aDetune=.12 aLevel=.9 aShape=.22 aTone=.1 bType=2 bLevel=.35 bShape=.2 bTone=.92 aD=1500 aS=.15 aR=300 mod1Src=4 mod1Dst=1 mod1Amt=.25 mod2Src=3 mod2Dst=1 mod2Amt=.2 hyper=.35 haloMix=.14 velAmt=.8" },
        { "TOY ORGAN", "KEYS", L, "outGain=2.8 aType=5 aUni=2 aDetune=.2 aShape=.95 bType=6 bLevel=.5 bOct=1 aA=3 aR=60 vib=.25 hyper=.3 bits=9 haloMix=.12" },
        { "DREAM RHODES", "KEYS", V, "outGain=-8.3 aType=2 aUni=1 aLevel=.95 aShape=.25 aTone=.1 bType=6 bLevel=.35 aD=2200 aS=.1 aR=500 mod1Src=3 mod1Dst=1 mod1Amt=.22 mD=700 mod2Src=1 mod2Dst=12 mod2Amt=.25 lfo1Rate=5 melt=.15 haloMix=.25 drive=5 chord=4" },

        { "DOPAMINE LOOP", "ARP", P, "outGain=9.3 aDetune=.35 bType=1 bLevel=.4 bOct=1 arpOn=1 arpMode=2 arpOct=2 arpRate=3 arpGate=.5 aD=200 aS=.2 aR=160 cutoff=2400 fEnv=.45 mD=160 mod1Src=8 mod1Dst=10 mod1Amt=.2 echoMix=.25 haloMix=.2 gloss=.45 arpStep5=2 arpStep11=4 arpStep13=2" },
        { "SPARKLE ENGINE", "ARP", C, "outGain=7.3 aType=2 aUni=2 aShape=.35 aTone=.45 aOct=1 bType=4 bLevel=.6 bShape=.7 bOct=1 arpOn=1 arpMode=4 arpOct=3 arpRate=3 arpGate=.4 aD=320 aS=0 aR=400 mod1Src=7 mod1Dst=12 mod1Amt=.45 echoMix=.3 echoFb=.55 haloMix=.35 haloShimmer=.7 arpStep4=1 arpStep7=4 arpStep10=1 arpStep15=1" },
        { "CHIP RUNNER", "ARP", L, "outGain=4.2 aType=5 aUni=1 aShape=.25 bType=5 bLevel=.4 bShape=.7 bOct=-1 arpOn=1 arpMode=0 arpOct=2 arpRate=5 arpGate=.8 aR=30 aS=1 echoMix=.2 echoTime=7 width=1.3 bits=11" },
        { "ANTHEM GATE", "ARP", V, "outGain=0 aDetune=.5 aShape=.35 bLevel=.6 bUni=7 bOct=-1 chord=4 arpOn=1 arpMode=5 arpRate=3 arpGate=.6 arpStep2=1 arpStep4=2 arpStep6=1 arpStep8=2 arpStep10=1 arpStep12=1 arpStep13=2 arpStep15=4 aR=120 gloss=.55 haloMix=.25 hyper=.35 width=1.3" },

        { "BROKEN IPOD", "GLITCH", C, "outGain=1.7 aType=5 aUni=3 aShape=.6 bLevel=.5 bUni=5 glitchOn=1 step3=1 step4=1 step7=3 step8=3 step10=5 step12=2 step14=7 step15=4 step16=4 bits=8 down=2.5 echoMix=.15 haloMix=.2 gloss=.4" },
        { "SYSTEM CRASH", "GLITCH", P, "outGain=-1.1 aType=2 aUni=3 aShape=.7 aTone=.6 bLevel=.6 bUni=7 glitchOn=1 glitchRate=2 glitchChance=.7 step1=2 step2=2 step5=1 step6=5 step8=3 step9=3 step11=6 step13=2 step14=7 step16=1 mod1Src=2 mod1Dst=0 mod1Amt=.25 lfo2Rate=9 lfo2Shape=5 wreck=.45 haloMix=.15" },
        { "TAPE ANGEL", "GLITCH", V, "outGain=-1.3 aType=3 aUni=5 aShape=.5 aDetune=.4 bLevel=.4 bUni=5 aA=30 aR=600 glitchOn=1 step7=3 step8=3 step13=4 step14=4 step15=4 step16=4 melt=.3 haloMix=.35 haloShimmer=.6" },
        // 9 coin 10 jump 11 power up 12 laser 13 boom 14 warp
        { "INSERT COIN", "GAME", L, "outGain=3.5 aType=5 aUni=1 aShape=.25 bType=5 bLevel=.35 bShape=.7 bOct=-1 aD=300 aS=.4 aR=90 glitchOn=1 step1=9 step7=9 step11=1 step12=2 step15=9 eventAmt=.75 echoMix=.18 echoTime=5 haloMix=.1 gloss=.35 width=1.2" },
        { "PLATFORM HERO", "GAME", P, "outGain=3.6 mode=1 aType=5 aUni=1 aShape=.3 bType=5 bLevel=.3 bShape=.05 bOct=1 vib=.35 glide=25 glitchOn=1 step4=10 step8=10 step12=10 step16=11 eventAmt=.6 echoMix=.2 echoTime=7 bits=10 gloss=.4" },
        { "CHIP CHORDS", "GAME", C, "outGain=5.1 aType=5 aUni=1 aShape=.3 aTone=.1 chipArp=3 bType=5 bLevel=.35 bShape=.7 bOct=-1 aD=700 aS=.5 aR=120 haloMix=.12 echoMix=.15 gloss=.35 width=1.25" },
        { "BOSS FIGHT", "GAME", P, "outGain=-0.0 mode=1 aType=5 aUni=3 aDetune=.3 aShape=.05 aOct=-1 bLevel=.6 bUni=5 bOct=-1 bDetune=.35 sub=.35 cutoff=5200 fEnv=.3 drive=16 driveMode=0 glitchOn=1 step1=13 step5=1 step6=2 step9=13 step13=12 step14=12 step15=6 step16=4 eventAmt=.8 gloss=.55 bits=9" },
        { "STAR SHOOTER", "GAME", V, "outGain=3.9 aDetune=.4 aShape=.4 aUni=5 bType=5 bLevel=.4 bOct=1 aR=240 glitchOn=1 glitchRate=2 step3=12 step4=12 step7=12 step10=13 step11=12 step14=12 step15=1 step16=2 eventAmt=.65 echoMix=.25 haloMix=.22 hyper=.3 gloss=.5" },
        { "MENU MUSIC", "GAME", C, "outGain=5.4 aType=5 aUni=2 aDetune=.15 aShape=.7 bType=2 bLevel=.4 bShape=.25 bTone=.45 bOct=1 aA=4 aD=900 aS=.2 aR=500 chord=4 arpOn=1 arpMode=2 arpOct=2 arpRate=3 arpGate=.6 arpStep4=1 arpStep8=2 arpStep12=1 glitchOn=1 step16=9 eventAmt=.45 haloMix=.32 haloShimmer=.5 echoMix=.25" },
        { "GAME OVER", "GAME", O, "outGain=-1.8 aType=5 aUni=2 aShape=.6 bType=3 bLevel=.5 bShape=.3 bUni=3 aA=20 aR=700 glitchOn=1 step1=14 step5=14 step9=8 step10=6 step11=6 step13=4 step14=4 step15=4 step16=4 eventAmt=.6 melt=.35 bits=8 haloMix=.3 echoMix=.2" },
        { "WARP ZONE", "GAME", V, "outGain=2.8 aType=2 aUni=3 aShape=.5 aTone=.4 bType=5 bLevel=.5 bShape=.5 chipArp=6 aD=900 aS=.4 aR=400 glitchOn=1 step1=14 step4=3 step6=5 step9=14 step10=14 step13=11 step15=3 step16=3 eventAmt=.6 mod1Src=2 mod1Dst=12 mod1Amt=.7 lfo2Rate=7 lfo2Shape=5 echoMix=.3 echoFb=.55 haloMix=.3 hyper=.35" },

        { "RISER 9000", "FX", O, "outGain=6.1 aDetune=.9 aShape=.6 bType=0 bLevel=.6 bUni=7 bOct=1 bDetune=.8 noise=.45 aA=3500 aS=1 aR=900 pEnv=-24 pDecay=2000 cutoff=500 fEnv=.8 mA=4000 mS=1 fType=1 reso=.35 hyper=.6 haloMix=.4 haloSize=.8 gloss=.5" },
        { "LASER KISS", "FX", P, "outGain=8.3 mode=1 aType=6 aUni=1 aShape=.4 aD=500 aS=0 aR=300 pEnv=48 pDecay=160 echoMix=.4 echoFb=.65 echoTime=2 haloMix=.3 drive=12 driveMode=2" },
    };
    return list;
}

#endif

void applyPatch (juce::AudioProcessorValueTreeState& s, const juce::String& values, bool fromInit)
{
    std::map<juce::String, float> v;
    for (auto& t : juce::StringArray::fromTokens (values, " ", "")) if (t.containsChar ('=')) v[t.upToFirstOccurrenceOf ("=", false, false)] = t.fromFirstOccurrenceOf ("=", false, false).getFloatValue();
    for (auto* p : s.processor.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p))
        {
            const auto it = v.find (r->paramID); if (it == v.end() && (! fromInit || r->paramID == "key" || r->paramID == "scale")) continue;      // browsing keeps the song key
            const float n = it == v.end() ? r->getDefaultValue() : r->convertTo0to1 (it->second); if (std::abs (n - r->getValue()) > 1.0e-6f) { r->beginChangeGesture(); r->setValueNotifyingHost (n); r->endChangeGesture(); }
        }
}

//==============================================================================
// Offline word list. The first group picks the instrument, the second shapes it.
struct Word { const char* words; const char* values; const char* off; };      // off: what "no <word>" sets
#if ! BOTANICA
static const Word kWords[] = {
    { "lead saw supersaw trance synth", "aDetune=.4 aShape=.25 bType=1 bLevel=.3 bOct=1", "aType=1" },
    { "pluck plucky stab short", "aD=260 aS=0 aR=220 cutoff=2200 fEnv=.45 mD=170", "aS=.9" },
    { "harp string guitar koto", "aType=4 aLevel=.95 aShape=.65 aTone=.55 aS=1 aR=800", "aType=0" },
    { "pad ambient drone", "aA=700 aR=2200 aS=1 cutoff=5000 aDetune=.5 bLevel=.5 bUni=7", "aA=2 aR=200" },
    { "bass reese", "mode=1 aOct=-1 aUni=3 sub=.5 cutoff=700 fEnv=.4 fDrive=.35 glide=30", "sub=0" },
    { "808 sub", "mode=2 glide=60 aType=6 aUni=1 aLevel=1 aShape=.15 aOct=-1 aD=2600 aS=0 pEnv=24 pDecay=22 fKey=0 drive=10 driveMode=1", "sub=0" },
    { "bell bells chime chimes fm", "aType=2 aUni=2 aShape=.4 aTone=.45 aD=1600 aS=0 aR=1200 mod1Src=3 mod1Dst=1 mod1Amt=.3", "aType=0" },
    { "piano keys rhodes electric", "aType=2 aUni=2 aLevel=.9 aShape=.22 aTone=.1 aD=1500 aS=.15 aR=300", "aType=0" },
    { "choir vocal vocals voice voices singer singing vox human", "aType=3 aUni=5 aShape=.5 aTone=.35 vib=.3 aA=30 aR=400", "aType=0 talk=0" },
    { "chiptune chip gameboy 8bit 8-bit pixel retro", "aType=5 aUni=1 aShape=.3 bType=5 bLevel=.35 bShape=.7 bOct=1", "bits=16 down=1" },
    { "game games videogame arcade coin coins level quest console", "aType=5 aUni=1 aShape=.3 glitchOn=1 step3=9 step7=10 step11=9 step14=12 step16=11 eventAmt=.65 bits=10", "glitchOn=0" },
    { "chipchord fakechord", "aType=5 aUni=1 chipArp=3", "chipArp=0" },
    { "arp arpeggio arpeggiated sequence sequenced", "arpOn=1 arpOct=2 arpMode=2 arpRate=3", "arpOn=0" },
    { "chord chords", "chord=4", "chord=0" },
    { "riser rise sweep uplifter", "aA=3000 aS=1 pEnv=-24 pDecay=2000 noise=.4 fEnv=.7 mA=3500 mS=1 cutoff=600", "pEnv=0" },
    { "bubble bubbly bouncy boing", "pEnv=14 pDecay=20", "pEnv=0" },

    { "talking speaking chops talkbox robot robotic", "talk=.7", "talk=0" },
    { "detuned wide huge massive stereo lush thick big", "aDetune=.55 aUni=7 hyper=.4 width=1.35", "aDetune=.05 hyper=0 width=1" },
    { "glitch glitchy glitched broken stutter stuttery chopped choppy", "glitchOn=1 step3=1 step4=1 step7=2 step8=2 step11=3 step14=1 step15=2 step16=2", "glitchOn=0 wreck=0" },
    { "distorted distortion dirty gritty angry aggressive hard heavy rage loud", "drive=20 driveMode=0 gloss=.45", "drive=0 fDrive=0 wreck=0" },
    { "fuzz fuzzy destroyed blown shred", "drive=28 driveMode=3 gloss=.4", "drive=0 wreck=0" },
    { "crushed crunchy crunch bitcrushed lofi lo-fi digital", "bits=6 down=3", "bits=16 down=1" },
    { "warm soft gentle mellow round", "cutoff=2200 drive=4 driveMode=1", "cutoff=16000" },
    { "bright crisp sharp glossy shiny", "cutoff=17000 gloss=.55", "cutoff=2500 gloss=0" },
    { "dark deep muffled underwater", "cutoff=600 reso=.3", "cutoff=16000" },
    { "acid squelchy resonant", "reso=.75 cutoff=500 fEnv=.6 mD=220 fDrive=.5", "reso=.05" },
    { "glitter glittery sparkle sparkly shimmer shimmery angel angelic heavenly", "haloMix=.35 haloShimmer=.8 haloSize=.6 gloss=.35", "haloShimmer=0" },
    { "dreamy dream ethereal floaty airy space spacey cloud cloudy", "haloMix=.48 haloSize=.8 haloShimmer=.4 echoMix=.15 hyper=.3", "haloMix=0 echoMix=0" },
    { "reverb wet hall room cathedral", "haloMix=.42 haloSize=.65", "haloMix=0" },
    { "echo delay echoes dub", "echoMix=.35 echoFb=.55", "echoMix=0" },
    { "wobble wobbly wub lfo", "cutoff=900 reso=.35 mod2Src=1 mod2Dst=10 mod2Amt=.3 lfo1Rate=7 lfo1Shape=0", "mod2Src=0" },
    { "melted melting tape vaporwave drunk nostalgic", "melt=.4", "melt=0" },
    { "slidey slide glide portamento", "mode=2 glide=110", "glide=0" },
    { "evolving moving alive morphing", "mod3Src=8 mod3Dst=1 mod3Amt=.4 mod4Src=8 mod4Dst=10 mod4Amt=.2", "mod3Src=0 mod4Src=0" },
    { "random chaotic chaos crazy insane alien weird", "mod5Src=2 mod5Dst=2 mod5Amt=.6 lfo2Rate=9 lfo2Shape=5 wreck=.3", "mod5Src=0 wreck=0" },
    { "hyperpop cute kawaii candy sugar sugary bubblegum sweet y2k", "gloss=.5 hyper=.35 bloom=.25", "bloom=0 hyper=0" },
    { "vibrato singing-ish", "vib=.6", "vib=0" },
    { "fast", "arpRate=5", "arpRate=1" }, { "slow", "aA=900 arpRate=1", "aA=2" }, { "long", "aR=2500", "aR=120" },
    { "clean dry simple plain", "haloMix=0 echoMix=0 drive=0", "drive=8" },
};

#else
 #include "ForestWords.h"
#endif

PromptResult promptToPatch (const juce::String& text)
{
    static const juce::StringArray filler { "a","an","the","and","with","of","in","on","like","but","that","this","my","make","it","sound","sounds","some","more","kinda","is","for","to","so","i","want","me","from","sounding","very","really","extremely" };
    static const juce::StringArray scalable { "drive","haloMix","haloShimmer","echoMix","gloss","hyper","talk","melt","wreck","bloom","reso","vib","fDrive","noise" };
    PromptResult out; std::map<juce::String, float> v; juce::StringArray denied;
    auto tokens = juce::StringArray::fromTokens (text.toLowerCase(), " ,.;:!?/\t\n", "\""); tokens.removeEmptyStrings(); float strength = 1; bool negate = false;
    auto each = [] (const char* s, auto&& f) { for (auto& kv : juce::StringArray::fromTokens (s, " ", "")) f (kv.upToFirstOccurrenceOf ("=", false, false), kv.fromFirstOccurrenceOf ("=", false, false).getFloatValue()); };
    for (auto& t : tokens)
    {
        if (t == "very" || t == "extremely" || t == "super" || t == "insanely") { strength = 1.4f; continue; }
        if (t == "slightly" || t == "little" || t == "less" || t == "subtle") { strength = 0.5f; continue; }
        if (t == "no" || t == "not" || t == "without") { negate = true; continue; }
        const Word* hit = nullptr; for (auto& w : kWords) if (juce::StringArray::fromTokens (w.words, " ", "").contains (t)) { hit = &w; break; }
        if (hit == nullptr) { if (! filler.contains (t)) out.unknown << (out.unknown.isEmpty() ? "" : ", ") << t; continue; }
        out.understood << (out.understood.isEmpty() ? "" : " + ") << (negate ? "no " : "") << t;
        if (negate) denied.add (hit->off);
        else each (hit->values, [&] (const juce::String& id, float x) { if (scalable.contains (id)) { x *= strength; if (const auto it = v.find (id); it != v.end()) x = std::max (x, it->second); } v[id] = x; });
        strength = 1; negate = false;
    }
    for (auto& d : denied) each (d.toRawUTF8(), [&] (const juce::String& id, float x) { v[id] = x; });       // "no reverb" wins wherever it is in the sentence
    for (auto& [id, x] : v) out.values << id << "=" << juce::String (x, 4) << " ";
    return out;
}

juce::String mutatePatch (juce::AudioProcessorValueTreeState& s, float weird, juce::Random& rng)
{
    struct M { const char* id; float range, chance, hi; };                 // reach at full weirdness, chance, ceiling (normalised)
    static constexpr M ms[] = { { "aShape", .6f, .7f, 1 }, { "aTone", .6f, .6f, 1 }, { "aDetune", .4f, .5f, .9f }, { "bShape", .6f, .6f, 1 }, { "bTone", .6f, .6f, 1 }, { "bLevel", .6f, .5f, .85f }, { "sub", .3f, .2f, .5f }, { "noise", .25f, .25f, .4f },
        { "cutoff", .35f, .6f, 1 }, { "reso", .4f, .5f, .8f }, { "fEnv", .25f, .5f, .95f }, { "fDrive", .5f, .3f, .8f }, { "aD", .3f, .4f, .8f }, { "aR", .25f, .4f, .75f }, { "mD", .3f, .5f, .8f }, { "pEnv", .1f, .2f, .75f }, { "vib", .4f, .2f, .6f },
        { "drive", .4f, .4f, .7f }, { "down", .12f, .2f, .25f }, { "hyper", .5f, .5f, .8f }, { "echoMix", .3f, .4f, .4f }, { "echoFb", .4f, .4f, .7f }, { "haloMix", .4f, .5f, .55f }, { "haloSize", .5f, .5f, .9f }, { "haloShimmer", .6f, .5f, 1 }, { "gloss", .4f, .4f, .7f }, { "talk", .5f, .12f, .8f } };
    juce::String out; auto set = [&] (const juce::String& id, float n) { auto* p = s.getParameter (id); out << id << "=" << juce::String (p->convertFrom0to1 (hc::clamp01 (n)), 4) << " "; };
    for (auto& m : ms) if (rng.nextFloat() < m.chance * (0.4f + 0.6f * weird) + 0.1f)
    {
        const float cur = s.getParameter (m.id)->getValue(); float n = cur + (rng.nextFloat() * 2 - 1) * m.range * (0.15f + 0.85f * weird); if (n < 0) n = -n * 0.5f; set (m.id, std::min (n, std::max (m.hi, cur)));
    }
    auto pick = [&] (const char* id, int count, float chance) { if (rng.nextFloat() < chance * weird) out << id << "=" << rng.nextInt (count) << " "; };
    pick ("aType", kNumOscTypes, .35f); pick ("bType", kNumOscTypes, .5f); pick ("driveMode", 5, .5f); pick ("echoTime", kEchoTimes.size(), .4f); pick ("lfo1Shape", 7, .4f); pick ("lfo2Rate", 11, .4f);
    if (rng.nextFloat() < 0.7f * weird)
    {
        static constexpr int dests[] = { dAShape, dATone, dBShape, dBTone, dCut, dPan, dReso, dHyper }; const int slot = rng.nextInt (3), src[] = { sLfo1, sLfo2, sModEnv, sRandom, sDrift };
        out << modId (slot, "Src") << "=" << src[rng.nextInt (5)] << " " << modId (slot, "Dst") << "=" << dests[rng.nextInt (8)] << " " << modId (slot, "Amt") << "=" << juce::String ((rng.nextFloat() - 0.5f) * weird, 3) << " ";
    }
    if (s.getRawParameterValue ("arpOn")->load() > 0.5f) for (int i = 0; i < kNumSteps; ++i) if (rng.nextFloat() < 0.35f * weird) out << arpStepId (i) << "=" << (i == 0 ? 0 : rng.nextInt (kNumStepTypes)) << " ";
    if (s.getRawParameterValue ("glitchOn")->load() > 0.5f) for (int i = 0; i < kNumSteps; ++i) if (rng.nextFloat() < 0.35f * weird) out << stepId (i) << "=" << (i % 4 == 0 ? 0 : rng.nextFloat() < 0.3f ? kFirstEvent + rng.nextInt (6) : rng.nextInt (8)) << " ";
    return out;
}
} // namespace hb
