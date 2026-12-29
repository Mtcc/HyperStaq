#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class HyperCrushEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit HyperCrushEditor (HyperCrushProcessor&);
    ~HyperCrushEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff07060f)); }

    static constexpr int kW = 1240, kH = 800;
    void refresh();                                   // one UI frame; the tests call this directly

private:
    void timerCallback() override { refresh(); }
    struct Content;
    HyperCrushProcessor& proc;
    std::unique_ptr<juce::LookAndFeel> look;
    std::unique_ptr<Content> content;
    std::unique_ptr<juce::TooltipWindow> tips;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HyperCrushEditor)
};
