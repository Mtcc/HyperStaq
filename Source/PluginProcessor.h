#pragma once

#include <JuceHeader.h>
#include "Params.h"
#include "dsp/ClassicEngine.h"
#include "dsp/HdEngine.h"

class HyperCrushProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    HyperCrushProcessor();
    ~HyperCrushProcessor() override { stopTimer(); }

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override { isPrepared.store (false, std::memory_order_release); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi()  const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;

    int getNumPrograms()    override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    // Fills in anything a pre-v3 state lacks and pins those sessions to the Classic engine
    void loadState (juce::ValueTree);

    juce::AudioProcessorValueTreeState apvts;

    // audio -> UI (lock free)
    static constexpr int kVisSize = 4096;
    std::atomic<float> vis[kVisSize] = {};
    std::atomic<int>   visPos { 0 };
    std::atomic<float> peak[2] = {};
    std::atomic<double> uiBeats { 0 };
    hc::HdEngine hd;

    // last chosen preset / prompt, saved with the session
    juce::String presetName { "INIT" };

private:
    void timerCallback() override;
    int  wantedLatency() const;
    void readParams (hc::HdIn&) const;

    hc::ClassicEngine classic;
    hc::Ring bypass[2];
    juce::AudioBuffer<float> scratch;
    std::atomic<bool> isPrepared { false };
    double sampleRateHz = 44100.0, freeBeats = 0;
    bool wasHd = true; float engineFade = 1.0f;

    struct Raw
    {
        std::atomic<float> *dest[hc::kNumDests], *steps[hc::kNumSteps], *src[hc::kNumSlots], *dst[hc::kNumSlots], *amt[hc::kNumSlots];
        std::atomic<float> *engine, *autoGain, *limiter, *outGain, *driveMode, *jitter, *clipPre, *stutterRate, *voxOn, *voxMode, *tune, *key, *scale,
            *glitchOn, *glitchChance, *glitchRate, *neonFb, *neonChord, *hyperDetune, *echoTime, *haloSize, *lfo1Rate, *lfo1Shape, *lfo2Rate, *lfo2Shape,
            *evolve, *evolveRate, *glitch, *melt, *rekt, *vibe;
    } raw {};
    const juce::NormalisableRange<float>* ranges[hc::kNumDests] = {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HyperCrushProcessor)
};
