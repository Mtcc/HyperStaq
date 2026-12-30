#pragma once
#include "Processor.h"

class DrumEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::Timer
{
public:
    explicit DrumEditor (DrumProcessor&); ~DrumEditor() override; void resized() override; void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff2b1a52)); }
    static constexpr int kW = 1240, kH = 820; void refresh(); void pick (int pad);
private:
    void timerCallback() override { refresh(); } struct Content; DrumProcessor& proc; std::unique_ptr<juce::LookAndFeel> look; std::unique_ptr<Content> content; std::unique_ptr<juce::TooltipWindow> tips;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumEditor)
};
