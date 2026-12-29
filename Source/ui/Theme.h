#pragma once
#include <JuceHeader.h>

namespace ui
{
inline const juce::Colour bg0 { 0xff07060f }, bg1 { 0xff150a26 }, ink { 0xfff4efff }, dim { 0xff9088b0 }, line { 0xff32284f };
inline const juce::Colour pink { 0xffff2d95 }, cyan { 0xff00f0ff }, violet { 0xffa56bff }, lime { 0xffc6ff3d }, peach { 0xffff9a6b }, blue { 0xff5b8cff };

inline juce::Font display (float h)
{
    static auto tf = juce::Typeface::createSystemTypefaceFor (BinaryData::UnboundedExtraBold_ttf, BinaryData::UnboundedExtraBold_ttfSize);
    return juce::Font (juce::FontOptions (tf).withHeight (h));
}
inline juce::Font label (float h, bool strong = true)
{
    static auto a = juce::Typeface::createSystemTypefaceFor (BinaryData::ChakraPetchSemiBold_ttf, BinaryData::ChakraPetchSemiBold_ttfSize);
    static auto b = juce::Typeface::createSystemTypefaceFor (BinaryData::ChakraPetchMedium_ttf, BinaryData::ChakraPetchMedium_ttfSize);
    return juce::Font (juce::FontOptions (strong ? a : b).withHeight (h));
}

// Liquid-chrome gradient: bright sky, hard horizon, tinted ground
inline juce::ColourGradient chrome (juce::Rectangle<float> r, juce::Colour tint)
{
    juce::ColourGradient g (juce::Colours::white, r.getX(), r.getY(), juce::Colours::white, r.getX(), r.getBottom(), false);
    g.addColour (0.30, juce::Colour (0xffcfd6ff).interpolatedWith (tint, 0.18f));
    g.addColour (0.50, juce::Colour (0xff8f8fc4).interpolatedWith (tint, 0.40f));
    g.addColour (0.54, juce::Colour (0xff2b1c4d).interpolatedWith (tint, 0.45f));
    g.addColour (0.74, tint.interpolatedWith (juce::Colours::white, 0.25f));
    g.addColour (0.92, juce::Colour (0xfffff0fb));
    return g;
}

inline juce::Path sparkle (float cx, float cy, float r, float pinch = 0.12f)
{
    juce::Path p; p.startNewSubPath (cx, cy - r);
    const float k = r * pinch;
    p.quadraticTo (cx + k, cy - k, cx + r, cy); p.quadraticTo (cx + k, cy + k, cx, cy + r);
    p.quadraticTo (cx - k, cy + k, cx - r, cy); p.quadraticTo (cx - k, cy - k, cx, cy - r);
    p.closeSubPath(); return p;
}

inline void glassPanel (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, const juce::String& title, float headH = 25.0f)
{
    const float rad = 13.0f;
    juce::Path shape; shape.addRoundedRectangle (r, rad);
    juce::DropShadow (juce::Colours::black.withAlpha (0.55f), 12, { 0, 4 }).drawForPath (g, shape);
    juce::ColourGradient body (juce::Colour (0xff1d1433).interpolatedWith (c, 0.10f), r.getX(), r.getY(), juce::Colour (0xff0b0816), r.getX(), r.getBottom(), false);
    body.addColour (0.45, juce::Colour (0xff120c22).interpolatedWith (c, 0.035f));
    g.setGradientFill (body); g.fillPath (shape);
    {
        juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (shape);
        auto h = r.withHeight (headH);
        g.setGradientFill ({ c.withAlpha (0.42f), h.getX(), h.getY(), c.withAlpha (0.02f), h.getRight(), h.getY(), false }); g.fillRect (h);
        g.setGradientFill ({ juce::Colours::white.withAlpha (0.20f), 0, h.getY(), juce::Colours::white.withAlpha (0.0f), 0, h.getY() + 12, false }); g.fillRect (h.withHeight (12));
        g.setColour (c.withAlpha (0.28f)); g.fillRect (h.getX(), h.getBottom() - 1, h.getWidth(), 1.0f);
    }
    juce::ColourGradient rim (c.brighter (0.6f).withAlpha (0.85f), r.getX(), r.getY(), c.withAlpha (0.12f), r.getRight(), r.getBottom(), false);
    g.setGradientFill (rim); g.drawRoundedRectangle (r.reduced (0.6f), rad, 1.2f);
    if (title.isNotEmpty())
    {
        g.setColour (juce::Colours::white); g.fillPath (sparkle (r.getX() + 15, r.getY() + headH * 0.5f, 5.5f));
        g.setFont (display (11.5f)); g.setColour (ink); g.drawText (title, r.withHeight (headH).withTrimmedLeft (26), juce::Justification::centredLeft);
    }
}

struct Look : juce::LookAndFeel_V4
{
    Look()
    {
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff140d26)); setColour (juce::PopupMenu::textColourId, ink);
        setColour (juce::PopupMenu::headerTextColourId, pink); setColour (juce::PopupMenu::highlightedBackgroundColourId, pink.withAlpha (0.85f)); setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour (juce::ComboBox::textColourId, ink);
        setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack); setColour (juce::TextEditor::textColourId, ink); setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
        setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack); setColour (juce::TextEditor::highlightColourId, pink.withAlpha (0.5f)); setColour (juce::CaretComponent::caretColourId, cyan);
        setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff140d26)); setColour (juce::TooltipWindow::textColourId, ink); setColour (juce::TooltipWindow::outlineColourId, pink.withAlpha (0.5f));
        setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff140d26)); setColour (juce::AlertWindow::textColourId, ink); setColour (juce::AlertWindow::outlineColourId, pink);
    }
    juce::Font getPopupMenuFont() override { return label (15.0f, false); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return label (12.5f); }
    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b) override
    {
        auto r = juce::Rectangle<int> (w, h).toFloat().reduced (0.5f); const auto c = b.findColour (juce::ComboBox::outlineColourId); const bool hot = b.isMouseOver (true) && b.isEnabled();
        g.setColour (juce::Colour (0xff0a0714)); g.fillRoundedRectangle (r, h * 0.36f);
        g.setColour (c.withAlpha (hot ? 0.95f : 0.45f)); g.drawRoundedRectangle (r, h * 0.36f, 1.0f);
        juce::Path t; const float x = w - 10.0f, y = h * 0.5f; t.addTriangle (x - 3.2f, y - 1.8f, x + 3.2f, y - 1.8f, x, y + 2.4f); g.setColour (c); g.fillPath (t);
    }
    void positionComboBoxText (juce::ComboBox& b, juce::Label& l) override { l.setBounds (5, 0, b.getWidth() - 18, b.getHeight()); l.setFont (getComboBoxFont (b)); l.setMinimumHorizontalScale (0.75f); }
};
} // namespace ui
