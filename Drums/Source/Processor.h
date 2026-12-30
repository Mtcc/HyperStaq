#pragma once
#include "Engine.h"
#include "Beats.h"
#include "../../Skins/Scope.h"

#if BOTANICA
 #define DRUM_NAME "Seedpod"
 #define DRUM_FOLDER "Anthesis/Seedpod/Kits"
 #define DRUM_EXT ".podkit"
#else
 #define DRUM_NAME "HyperBeat"
 #define DRUM_FOLDER "HyperStaq/HyperBeat/Kits"
 #define DRUM_EXT ".hbkit"
#endif

class DrumProcessor : public juce::AudioProcessor, public Scope
{
public:
    DrumProcessor(); void prepareToPlay (double, int) override; void releaseResources() override {} bool isBusesLayoutSupported (const BusesLayout&) const override; void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override; using juce::AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return DRUM_NAME; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 8; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override; juce::ValueTree saveState(); void loadState (juce::ValueTree); void loadKit (int, bool withGroove); juce::MidiFile toMidi (int bars) const;
    juce::AudioProcessorValueTreeState apvts; db::Engine engine; db::Bank bank; juce::String kitName; std::atomic<bool> play { false }, hostPlaying { false }, follow { true };      // follow: run the pattern when the DAW plays
private:
    db::PatchReader reader; juce::AudioBuffer<float> scratch; double rate = 44100, freeBeats = 0; bool wasPlay = false; std::atomic<bool> ready { false };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumProcessor)
};
