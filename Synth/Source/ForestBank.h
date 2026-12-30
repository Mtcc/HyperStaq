#pragma once
#include "Presets.h"

// Understory's factory sounds
namespace hb
{
static constexpr juce::uint32 Clay = 0xffc4603f, Lichen = 0xff4f8a86, Fox = 0xff8a5f7f, Moss = 0xff7a9440, Ochre = 0xffd6962f, Slate = 0xff5b7896;

const std::vector<Preset>& factoryPresets()
{
    // aType: 0 bow 1 reed 2 chime 3 whisper 4 root string 5 seeds 6 hollow
    // steps: 9 drip 10 chirp 11 crackle 12 gust 13 cricket 14 knock
    static const std::vector<Preset> list {
        { "INIT", "START", Lichen, "" },

        { "MOSS QUARTET", "BOWED", Moss, "outGain=-7.1 aUni=5 aDetune=.35 aShape=.35 aTone=.45 bType=0 bLevel=.5 bUni=3 bOct=-1 bShape=.25 bDetune=.3 aA=180 aR=520 aS=.9 vib=.3 haloMix=.3 haloSize=.55 haloShimmer=.05 cutoff=9000" },
        { "OLD FIDDLE", "BOWED", Clay, "outGain=0.4 mode=2 glide=60 aUni=1 aShape=.6 aTone=.7 bLevel=.0 aA=45 aR=160 vib=.55 vibRate=5.2 noise=.08 mod1Src=8 mod1Dst=1 mod1Amt=.2 haloMix=.18 haloShimmer=0" },
        { "CEDAR CELLO", "BOWED", Ochre, "outGain=1.3 mode=1 aUni=2 aDetune=.12 aOct=-1 aShape=.4 aTone=.25 sub=.18 aA=90 aR=260 vib=.35 vibRate=4.6 cutoff=5200 haloMix=.2 haloShimmer=0 glide=40" },
        { "FOG HORN CHOIR", "BOWED", Slate, "outGain=-5.5 aUni=7 aDetune=.5 aShape=.15 aTone=.1 aOct=-1 bType=3 bLevel=.55 bUni=5 bShape=.2 bTone=.3 aA=600 aR=1800 cutoff=2400 haloMix=.42 haloSize=.8 haloShimmer=.1" },

        { "WILLOW REED", "BLOWN", Moss, "outGain=-0.0 mode=2 glide=35 aType=1 aUni=1 aShape=.25 aTone=.4 aA=30 aR=140 vib=.4 vibRate=5 haloMix=.22 haloShimmer=0 echoMix=.1 echoTime=8" },
        { "HOLLOW LOG", "BLOWN", Ochre, "outGain=1.3 mode=2 glide=45 aType=6 aUni=1 aShape=.4 aTone=.15 aA=25 aR=220 vib=.3 vibRate=4.4 haloMix=.3 haloSize=.6 haloShimmer=0" },
        { "BIRD BONE FLUTE", "BLOWN", Lichen, "outGain=2.3 aType=6 aUni=1 aOct=1 aShape=.55 aTone=.35 aA=12 aD=700 aS=.6 aR=180 vib=.25 pEnv=-2 pDecay=40 haloMix=.26 echoMix=.2 echoTime=7 glitchOn=1 step8=10 step15=10 eventAmt=.35" },
        { "PAN PIPES", "BLOWN", Moss, "outGain=1.8 aType=6 aUni=3 aDetune=.2 aShape=.65 aTone=.1 bType=6 bLevel=.35 bOct=1 bShape=.8 aA=8 aD=500 aS=.45 aR=200 haloMix=.24 haloShimmer=.1" },
        { "SQUEEZE BOX", "BLOWN", Clay, "outGain=-6.1 aType=1 aUni=3 aDetune=.32 aShape=.55 aTone=.15 bType=1 bLevel=.45 bOct=1 bShape=.4 aA=40 aR=110 chord=3 haloMix=.14 haloShimmer=0" },

        { "RAIN BELLS", "STRUCK", Slate, "outGain=-6.6 aType=2 aUni=2 aShape=.5 aTone=.62 aD=2600 aS=0 aR=1800 bType=5 bLevel=.4 bShape=.6 bTone=.35 bOct=1 haloMix=.4 haloSize=.7 haloShimmer=.2 echoMix=.12" },
        { "ACORN MARIMBA", "STRUCK", Ochre, "outGain=2.0 aType=2 aUni=1 aShape=.45 aTone=0 aD=900 aS=0 aR=400 haloMix=.16 haloShimmer=0 velAmt=.8 mod1Src=4 mod1Dst=1 mod1Amt=.3" },
        { "THUMB PIANO", "STRUCK", Clay, "outGain=4.1 aType=4 aLevel=.8 aShape=.5 aTone=.35 bType=2 bLevel=.5 bShape=.3 bTone=.15 aS=1 aR=500 bits=12 haloMix=.18 haloShimmer=0 velAmt=.7" },
        { "GLASS DEW", "STRUCK", Lichen, "outGain=-7.1 aType=2 aUni=3 aDetune=.25 aOct=1 aShape=.35 aTone=1 aA=3 aD=4000 aS=0 aR=3000 haloMix=.48 haloSize=.8 haloShimmer=.35 echoMix=.2 echoFb=.5" },
        { "TEMPLE STONE", "STRUCK", Slate, "outGain=-8.2 aType=2 aUni=2 aOct=-1 aShape=.7 aTone=.5 aD=6000 aS=0 aR=3500 sub=.2 haloMix=.45 haloSize=.85 haloShimmer=.05 mod1Src=8 mod1Dst=2 mod1Amt=.05" },

        { "ROOT HARP", "PLUCKED", Moss, "outGain=7.0 aType=4 aLevel=.95 aShape=.45 aTone=.6 aS=1 aR=1200 bType=4 bLevel=.4 bOct=1 bShape=.6 bTone=.4 haloMix=.26 haloShimmer=.05" },
        { "TWIG GUITAR", "PLUCKED", Clay, "outGain=4.6 aType=4 aLevel=1 aShape=.75 aTone=.45 aDetune=.35 aS=1 aR=350 bType=2 bLevel=.25 bTone=0 bShape=.6 drive=5 driveMode=1 haloMix=.12 haloShimmer=0" },
        { "SPIDER SILK", "PLUCKED", Fox, "outGain=5.4 aType=4 aLevel=.9 aShape=.9 aTone=.8 aDetune=.7 aOct=1 bType=4 bLevel=.6 bShape=.5 bTone=.9 aS=1 aR=2500 haloMix=.42 haloSize=.75 haloShimmer=.25 echoMix=.25 echoTime=7" },

        { "MIST OVER FERNS", "PAD", Moss, "outGain=-6.3 aType=6 aUni=5 aDetune=.4 aShape=.6 aTone=.1 bUni=5 bLevel=.45 bShape=.2 bTone=.3 bDetune=.45 aA=1100 aR=2800 aS=1 cutoff=4200 mod1Src=8 mod1Dst=10 mod1Amt=.12 mod2Src=1 mod2Dst=1 mod2Amt=.2 lfo1Rate=1 haloMix=.48 haloSize=.8 haloShimmer=.12" },
        { "SEED STORM", "PAD", Ochre, "outGain=-7.3 aType=5 aShape=.8 aTone=.85 bType=5 bLevel=.7 bOct=1 bShape=.5 bTone=.6 aA=500 aR=2200 aS=1 haloMix=.42 haloSize=.75 haloShimmer=.2 mod1Src=8 mod1Dst=2 mod1Amt=.35" },
        { "WHISPERING PINES", "PAD", Lichen, "outGain=-6.1 aType=3 aUni=7 aDetune=.4 aShape=.3 aTone=.4 bType=3 bLevel=.6 bUni=5 bOct=1 bShape=.6 bTone=.5 noise=.12 aA=900 aR=2600 aS=1 mod1Src=1 mod1Dst=1 mod1Amt=.3 lfo1Rate=1 haloMix=.45 haloSize=.75 haloShimmer=.05" },
        { "MYCELIUM", "PAD", Fox, "outGain=-5.7 aUni=7 aDetune=.55 aShape=.3 aOct=-1 bType=5 bLevel=.6 bOct=1 bShape=.9 bTone=.5 aA=1500 aR=3500 aS=1 cutoff=2600 reso=.25 mod1Src=8 mod1Dst=10 mod1Amt=.2 mod2Src=8 mod2Dst=6 mod2Amt=.4 melt=.18 haloMix=.42 haloSize=.85 haloShimmer=.1 echoMix=.18 echoTime=9" },
        { "FIRST LIGHT", "PAD", Ochre, "outGain=-8.4 aUni=7 aDetune=.4 aShape=.45 aTone=.5 bType=2 bLevel=.4 bOct=1 bTone=.9 bShape=.3 bUni=3 aA=1800 aR=3000 aS=1 fEnv=.4 cutoff=1200 mA=2500 mS=.8 mR=2500 chord=4 haloMix=.45 haloSize=.8 haloShimmer=.4" },

        { "BURROW BASS", "BASS", Clay, "outGain=-3.6 mode=1 aType=1 aUni=1 aOct=-1 aShape=.3 aTone=.1 sub=.55 cutoff=520 fEnv=.35 mD=240 fDrive=.3 aA=4 aR=120 glide=30 haloShimmer=0" },
        { "LOG DRUM", "BASS", Ochre, "outGain=-6.3 mode=1 aType=2 aUni=1 aOct=-1 aLevel=1 aShape=.35 aTone=0 bType=6 bLevel=.7 bOct=-1 bShape=.05 sub=.3 pEnv=9 pDecay=30 aD=700 aS=0 aR=200 drive=7 driveMode=1 velAmt=.4" },
        { "UPRIGHT ROOT", "BASS", Moss, "outGain=1.1 mode=1 aType=4 aLevel=1 aOct=-1 aShape=.3 aTone=.45 sub=.25 aS=1 aR=130 cutoff=3200 drive=4 driveMode=1 velAmt=.6 glide=15" },
        { "BEAR", "BASS", Fox, "outGain=-1.8 mode=2 glide=60 aUni=2 aDetune=.2 aOct=-2 aShape=.6 aTone=.1 bType=3 bLevel=.7 bOct=-1 bShape=.3 bTone=.05 sub=.4 aA=25 aR=250 cutoff=1500 fDrive=.5 mod1Src=1 mod1Dst=5 mod1Amt=.35 lfo1Rate=4 drive=9 driveMode=1" },

        { "CLIMBING VINE", "ARP", Moss, "outGain=6.6 aType=4 aLevel=.9 aShape=.6 aTone=.35 bType=2 bLevel=.4 bTone=.1 bShape=.4 bOct=1 aS=1 aR=500 arpOn=1 arpMode=2 arpOct=2 arpRate=3 arpGate=.7 arpStep4=1 arpStep7=3 arpStep10=1 arpStep13=2 echoMix=.22 echoTime=7 haloMix=.24 haloShimmer=.05" },
        { "STREAM STONES", "ARP", Slate, "outGain=-0.8 aType=2 aUni=2 aShape=.4 aTone=.3 aD=700 aS=0 aR=600 arpOn=1 arpMode=4 arpOct=3 arpRate=3 arpGate=.5 arpStep3=1 arpStep6=4 arpStep8=1 arpStep11=1 arpStep14=4 mod1Src=7 mod1Dst=12 mod1Amt=.5 mod2Src=7 mod2Dst=1 mod2Amt=.3 glitchOn=1 step6=9 step13=9 eventAmt=.4 echoMix=.25 haloMix=.32 haloShimmer=.08" },
        { "WOODPECKER", "ARP", Clay, "outGain=4.3 aType=2 aUni=1 aShape=.7 aTone=.02 aD=160 aS=0 aR=100 bType=1 bLevel=.25 bShape=.6 arpOn=1 arpRate=5 arpMode=3 arpGate=.4 arpStep5=1 arpStep6=1 arpStep7=1 arpStep8=1 arpStep12=2 arpStep14=1 arpStep15=1 glitchOn=1 step5=14 step13=14 eventAmt=.5 haloMix=.2 haloShimmer=0" },

        { "NIGHT CHORUS", "FIELD", Slate, "outGain=-4.4 aType=6 aUni=5 aShape=.45 aDetune=.35 aA=700 aR=2000 aS=1 bType=0 bLevel=.35 bUni=5 bOct=-1 cutoff=3800 glitchOn=1 glitchRate=0 step1=13 step3=13 step5=13 step7=13 step9=13 step12=10 step13=13 step15=13 eventAmt=.6 haloMix=.42 haloSize=.75 haloShimmer=.05" },
        { "CAMPFIRE", "FIELD", Ochre, "outGain=6.4 aType=4 aLevel=.9 aShape=.5 aTone=.5 aS=1 aR=700 chord=3 glitchOn=1 step1=11 step3=11 step4=11 step6=11 step8=11 step10=11 step11=11 step14=11 step16=11 eventAmt=.7 haloMix=.18 haloShimmer=0 drive=4 driveMode=1" },
        { "SUMMER STORM", "FIELD", Slate, "outGain=-6.6 aUni=7 aDetune=.5 aShape=.3 aOct=-1 bType=5 bLevel=.7 bTone=1 bShape=.7 bOct=1 noise=.25 aA=900 aR=2600 aS=1 cutoff=3000 glitchOn=1 glitchRate=0 step1=12 step5=12 step7=9 step9=12 step11=9 step12=9 step14=4 step15=4 step16=4 eventAmt=.8 wreck=.2 haloMix=.42 haloSize=.8" },
        { "DAWN PATROL", "FIELD", Clay, "outGain=-6.2 aType=2 aUni=3 aShape=.3 aTone=.8 aD=3000 aS=0 aR=2200 bType=6 bLevel=.5 bShape=.5 glitchOn=1 step3=10 step4=10 step8=10 step11=10 step13=10 step14=10 eventAmt=.7 echoMix=.25 echoTime=7 haloMix=.4 haloShimmer=.15" },
        { "ROTTING TAPE", "FIELD", Fox, "outGain=-6.6 aUni=3 aShape=.5 aTone=.4 bType=4 bLevel=.6 bShape=.4 aA=60 aR=900 glitchOn=1 step4=3 step7=5 step8=2 step12=11 step13=4 step14=4 step15=4 step16=4 melt=.45 bits=9 down=2 haloMix=.3 haloShimmer=0" },
    };
    return list;
}
} // namespace hb
