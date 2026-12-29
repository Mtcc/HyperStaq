#pragma once
#include "Widgets.h"

namespace ui
{
inline juce::Colour actionColour (int a)
{
    static const juce::Colour c[] = { line, pink, juce::Colour (0xffff66c4), cyan, violet, lime, blue, peach, juce::Colour (0xff8a83a3) };
    return c[juce::jlimit (0, 8, a)];
}

inline void actionIcon (juce::Graphics& g, int a, juce::Rectangle<float> r, juce::Colour c)
{
    g.setColour (c); const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight(), cx = r.getCentreX(), cy = r.getCentreY(); juce::Path p;
    switch (a)
    {
        case 1: for (int i = 0; i < 2; ++i) g.fillRoundedRectangle (x + (float) i * w * 0.55f, y, w * 0.42f, h, 2); break;
        case 2: for (int i = 0; i < 4; ++i) g.fillRoundedRectangle (x + (float) i * w * 0.27f, y + h * 0.1f * (float) i, w * 0.18f, h * (1.0f - 0.1f * (float) i), 1.5f); break;
        case 3: for (int i = 0; i < 2; ++i) p.addTriangle (x + (float) i * w * 0.5f, cy, x + (float) i * w * 0.5f + w * 0.5f, y, x + (float) i * w * 0.5f + w * 0.5f, y + h); g.fillPath (p); break;
        case 4: p.startNewSubPath (x, y); p.quadraticTo (x + w * 0.7f, y + h * 0.05f, x + w, y + h); g.strokePath (p, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.fillEllipse (x + w - 3, y + h - 3, 6, 6); break;
        case 5: p.addTriangle (cx, y, x + w, cy, x, cy); p.addTriangle (cx, cy, x + w, y + h, x, y + h); g.fillPath (p); break;
        case 6: p.addTriangle (x, y, x + w, y, cx, cy); p.addTriangle (x, cy, x + w, cy, cx, y + h); g.fillPath (p); break;
        case 7: { static constexpr float k[8] = { .35f, .7f, 1, .55f, .8f, .3f, .6f, .9f }; for (int i = 0; i < 5; ++i) g.fillRect (x + (float) i * w * 0.2f, y + h * (1 - k[i]), w * 0.17f, h * k[i]); break; }
        case 8: g.drawLine (x, y, x + w, y + h, 2.4f); g.drawLine (x + w, y, x, y + h, 2.4f); break;
        default: break;
    }
}

// Pick a brush, then click or drag across the steps. Painting the same action again erases.
class StepGrid : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit StepGrid (HyperCrushProcessor& p) : proc (p) { for (int i = 0; i < 16; ++i) par[i] = p.apvts.getParameter (hc::stepId (i)); setTooltip ("Pick an effect on the left, then click or drag across the steps. Right-click erases."); setTitle ("Glitch steps"); }
    int brush = 1;
    void tick()
    {
        const bool on = proc.apvts.getRawParameterValue ("glitchOn")->load() > 0.5f; const int s = on ? proc.hd.seq.uiStep.load() : -1; juce::uint32 h = on ? 1u : 0u; for (int i = 0; i < 16; ++i) h = h * 31u + (juce::uint32) val (i);
        if (s != step || h != hash) { step = s; hash = h; repaint(); }
    }
    void paint (juce::Graphics& g) override
    {
        const bool on = isEnabled() && proc.apvts.getRawParameterValue ("glitchOn")->load() > 0.5f; const float al = on ? 1.0f : 0.4f;
        for (int i = 0; i < 16; ++i)
        {
            auto r = cell (i); const int a = val (i); const auto c = actionColour (a);
            if (a > 0)
            {
                g.setColour (c.withAlpha (0.18f * al)); g.fillRoundedRectangle (r.expanded (2), 9);
                g.setGradientFill ({ c.interpolatedWith (juce::Colours::white, 0.35f).withMultipliedAlpha (al), 0, r.getY(), c.darker (0.45f).withMultipliedAlpha (al), 0, r.getBottom(), false }); g.fillRoundedRectangle (r, 7);
                g.setColour (juce::Colours::white.withAlpha (0.38f * al)); g.fillRoundedRectangle (r.reduced (4, 3).withHeight (r.getHeight() * 0.24f), 4);
                actionIcon (g, a, juce::Rectangle<float> (17, 17).withCentre (r.getCentre().translated (0, 3)), juce::Colour (0xff0b0616).withAlpha (al));
            }
            else { g.setColour (juce::Colour ((i / 4) % 2 == 0 ? 0xff1b1230 : 0xff130c23)); g.fillRoundedRectangle (r, 7); g.setColour (line.withAlpha (0.8f)); g.drawRoundedRectangle (r.reduced (0.5f), 7, 1); if (i % 4 == 0) { g.setColour (dim.withAlpha (0.5f)); g.fillPath (sparkle (r.getCentreX(), r.getCentreY(), 4)); } }
            if (i == step) { g.setColour (juce::Colours::white); g.drawRoundedRectangle (r.reduced (0.5f), 7, 2.0f); g.fillRoundedRectangle (r.getX() + 6, r.getBottom() + 3, r.getWidth() - 12, 2.5f, 1.2f); }
        }
    }
    void mouseDown (const juce::MouseEvent& e) override { const int i = at (e.position); if (i < 0) return; paintVal = e.mods.isPopupMenu() || val (i) == brush ? 0 : brush; set (i); }
    void mouseDrag (const juce::MouseEvent& e) override { if (const int i = at (e.position); i >= 0) set (i); }
    std::function<void()> onPaint;
private:
    int val (int i) const { return juce::roundToInt (par[i]->convertFrom0to1 (par[i]->getValue())); }
    void set (int i) { if (val (i) == paintVal) return; par[i]->beginChangeGesture(); par[i]->setValueNotifyingHost (par[i]->convertTo0to1 ((float) paintVal)); par[i]->endChangeGesture(); if (paintVal > 0 && onPaint) onPaint(); repaint(); }
    juce::Rectangle<float> cell (int i) const { const float gap = 5, grp = 7, w = ((float) getWidth() - 15 * gap - 3 * grp - 6) / 16.0f; return { 3 + (float) i * (w + gap) + (float) (i / 4) * grp, 3, w, (float) getHeight() - 11 }; }
    int at (juce::Point<float> p) const { for (int i = 0; i < 16; ++i) if (cell (i).expanded (3, 20).contains (p)) return i; return -1; }
    HyperCrushProcessor& proc; juce::RangedAudioParameter* par[16]; int step = -1, paintVal = 1; juce::uint32 hash = 0;
};

class BrushPalette : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit BrushPalette (StepGrid& g) : grid (g) { setTitle ("Glitch brush"); }
    void paint (juce::Graphics& g) override
    {
        for (int i = 1; i <= 8; ++i)
        {
            auto r = cell (i); const auto c = actionColour (i); const bool sel = grid.brush == i; const float al = isEnabled() ? 1.0f : 0.35f;
            g.setColour (sel ? c.withAlpha (0.32f * al) : juce::Colour (0xff120c20)); g.fillRoundedRectangle (r, 7); g.setColour (c.withAlpha ((sel ? 1.0f : 0.35f) * al)); g.drawRoundedRectangle (r.reduced (0.5f), 7, sel ? 1.8f : 1.0f);
            actionIcon (g, i, juce::Rectangle<float> (12, 11).withCentre ({ r.getX() + 14, r.getCentreY() }), c.withMultipliedAlpha (al));
            g.setFont (label (11.0f)); g.setColour (ink.withMultipliedAlpha (al)); g.drawFittedText (hc::kActions[i], r.withTrimmedLeft (25).withTrimmedRight (2).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
        }
    }
    void mouseDown (const juce::MouseEvent& e) override { for (int i = 1; i <= 8; ++i) if (cell (i).contains (e.position)) { grid.brush = i; repaint(); } }
private:
    juce::Rectangle<float> cell (int i) const { const float w = ((float) getWidth() - 12) / 4.0f, h = ((float) getHeight() - 4) / 2.0f; return { (float) ((i - 1) % 4) * (w + 4), (float) ((i - 1) / 4) * (h + 4), w, h }; }
    StepGrid& grid;
};
} // namespace ui
