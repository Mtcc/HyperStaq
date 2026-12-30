#pragma once
#include <JuceHeader.h>
#include "Processor.h"

class HyperBloomEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::Timer
{
public:
    explicit HyperBloomEditor (HyperBloomProcessor&);
    ~HyperBloomEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff07060f)); }
    static constexpr int kW = 1240, kH = 800;
    void refresh();                 // one UI frame; the tests call this directly
    void showPage (int);            // 0 sound, 1 rhythm, 2 fx
private:
    void timerCallback() override { refresh(); }
    struct Content; HyperBloomProcessor& proc; std::unique_ptr<juce::LookAndFeel> look; std::unique_ptr<Content> content; std::unique_ptr<juce::TooltipWindow> tips;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HyperBloomEditor)
};
