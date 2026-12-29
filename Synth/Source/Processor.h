#pragma once
#include "Engine.h"
#include "Presets.h"

class HyperBloomProcessor : public juce::AudioProcessor
{
public:
    HyperBloomProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "HyperBloom"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    void loadState (juce::ValueTree);

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboard;          // notes clicked on the on-screen keys
    hb::Engine engine;
    juce::String presetName { "INIT" };

    static constexpr int kVisSize = 4096;      // audio -> UI, lock free
    std::atomic<float> vis[kVisSize] = {}, peak[2] = {}; std::atomic<int> visPos { 0 }; std::atomic<double> uiBeats { 0 };
private:
    hb::PatchReader reader; juce::AudioBuffer<float> scratch; double rate = 44100, freeBeats = 0; std::atomic<bool> ready { false };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HyperBloomProcessor)
};
