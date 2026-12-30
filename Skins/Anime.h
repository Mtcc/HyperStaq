#pragma once
#include <JuceHeader.h>
#include "../Source/dsp/Util.h"

// ANIME: cel shading. Ink outlines, flat two-tone colour, hard shadows, halftone dots.
namespace ui
{
inline const juce::Colour ink { 0xff2b1a52 }, dim { 0xff8478ad }, line { 0xffcfc4ea }, card { 0xfffffbf4 }, deep { 0xff251747 }, onDeep { 0xfff6f0ff };
inline const juce::Colour pink { 0xffff4f9b }, cyan { 0xff19bdf0 }, violet { 0xff8f63f5 }, lime { 0xff4fc46a }, peach { 0xffff8b3d }, blue { 0xff4d7bff };
inline constexpr float kRound = 14.0f;

inline juce::Font display (float h) { static auto tf = juce::Typeface::createSystemTypefaceFor (BinaryData::MochiyPopOneRegular_ttf, BinaryData::MochiyPopOneRegular_ttfSize); return juce::Font (juce::FontOptions (tf).withHeight (h)); }
inline juce::Font label (float h, bool = true) { static auto tf = juce::Typeface::createSystemTypefaceFor (BinaryData::FredokaSemiBold_ttf, BinaryData::FredokaSemiBold_ttfSize); return juce::Font (juce::FontOptions (tf).withHeight (h * 1.06f)); }

inline juce::Colour tintOf (juce::Colour c, float a) { return juce::Colours::white.interpolatedWith (c, a); }
inline juce::Colour shadeOf (juce::Colour c) { return c.interpolatedWith (juce::Colour (0xff5a2fb0), 0.38f); }       // cel shadows lean violet, never grey

inline juce::Path sparkle (float cx, float cy, float r, float pinch = 0.16f)
{
    juce::Path p; p.startNewSubPath (cx, cy - r); const float k = r * pinch;
    p.quadraticTo (cx + k, cy - k, cx + r, cy); p.quadraticTo (cx + k, cy + k, cx, cy + r); p.quadraticTo (cx - k, cy + k, cx - r, cy); p.quadraticTo (cx - k, cy - k, cx, cy - r); p.closeSubPath(); return p;
}
inline juce::Path petal (float x, float y, float r, float ang)
{
    juce::Path p; p.startNewSubPath (0, r); p.cubicTo (-r * 0.95f, r * 0.2f, -r * 0.7f, -r * 0.95f, -r * 0.16f, -r); p.lineTo (0, -r * 0.7f); p.lineTo (r * 0.16f, -r); p.cubicTo (r * 0.7f, -r * 0.95f, r * 0.95f, r * 0.2f, 0, r); p.closeSubPath();
    p.applyTransform (juce::AffineTransform::rotation (ang).translated (x, y)); return p;
}
inline juce::Path blossom (float x, float y, float r, float ang) { juce::Path p; for (int i = 0; i < 5; ++i) { const float a = ang + (float) i * hc::kTau / 5; p.addPath (petal (x + std::sin (a) * r * 0.58f, y - std::cos (a) * r * 0.58f, r * 0.5f, a)); } return p; }
inline juce::Path cloud (float x, float y, float s, int seed)
{
    juce::Random r (seed); juce::Path p; p.addRoundedRectangle (x - s, y - s * 0.16f, s * 2, s * 0.32f, s * 0.16f);
    for (int i = 0; i < 6; ++i) { const float u = ((float) i + 0.5f) / 6.0f, q = s * (0.20f + 0.26f * std::sin (u * hc::kPi) + 0.08f * r.nextFloat()); p.addEllipse (x - s * 0.8f + u * s * 1.6f - q, y - q * 1.15f - s * 0.02f, q * 2, q * 2); } return p;
}
inline void paintCloud (juce::Graphics& g, float x, float y, float s, int seed, float alpha = 1)
{
    const auto c = cloud (x, y, s, seed); juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (c); g.setColour (juce::Colour (0xffc9b6ff).withAlpha (alpha)); g.fillPath (c); g.setColour (juce::Colours::white.withAlpha (alpha)); g.fillPath (c, juce::AffineTransform::translation (-s * 0.03f, -s * 0.12f));
}
inline void halftone (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float step, bool fromRight)
{
    juce::Path p; int row = 0; for (float y = r.getY(); y < r.getBottom() + step; y += step * 0.87f, ++row) for (float x = r.getX() + ((row & 1) != 0 ? step * 0.5f : 0); x < r.getRight() + step; x += step) { float u = (x - r.getX()) / r.getWidth(); if (! fromRight) u = 1 - u; const float q = step * 0.52f * juce::jlimit (0.0f, 1.0f, u * 1.7f - 0.75f); if (q > 0.35f) p.addEllipse (x - q, y - q, q * 2, q * 2); }
    g.setColour (c); g.fillPath (p);
}

inline void backdrop (juce::Graphics& g, juce::Rectangle<float> r)
{
    juce::ColourGradient s (juce::Colour (0xff5b6cf5), 0, 0, juce::Colour (0xffffd3a6), 0, r.getBottom(), false); s.addColour (0.30, juce::Colour (0xff9f86ff)); s.addColour (0.60, juce::Colour (0xffff9bd2)); g.setGradientFill (s); g.fillRect (r);
    const float W = r.getWidth(), H = r.getHeight(); paintCloud (g, W * 0.09f, H * 0.12f, 120, 3, 0.85f); paintCloud (g, W * 0.60f, H * 0.075f, 150, 5, 0.75f); paintCloud (g, W * 0.93f, H * 0.09f, 90, 9, 0.8f); paintCloud (g, W * 0.4f, H * 0.47f, 210, 8, 0.7f); paintCloud (g, W * 0.86f, H * 0.95f, 200, 2, 0.8f); paintCloud (g, W * 0.12f, H * 0.93f, 170, 4, 0.7f);
    juce::Random k (21); for (int i = 0; i < 44; ++i) { const float x = k.nextFloat() * W, y = k.nextFloat() * H, a = k.nextFloat() * 6.3f; if (i % 3 != 0) { g.setColour (juce::Colour (0xffffe3f1)); g.fillPath (petal (x, y, 4 + k.nextFloat() * 5, a)); } else { g.setColour (juce::Colours::white.withAlpha (0.9f)); g.fillPath (sparkle (x, y, 3 + k.nextFloat() * 6)); } }
}

inline void panel (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, const juce::String& title, float headH = 25.0f)
{
    r = r.reduced (1); juce::Path p; p.addRoundedRectangle (r, kRound); g.setColour (ink.withAlpha (0.9f)); g.fillPath (p, juce::AffineTransform::translation (2.5f, 3.5f));
    { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (p); g.setColour (card.interpolatedWith (c, 0.055f)); g.fillRect (r); halftone (g, r.withTop (r.getBottom() - r.getHeight() * 0.5f), c.withAlpha (0.085f), 8, true);
      auto h = r.withHeight (headH); g.setColour (c); g.fillRect (h); halftone (g, h, shadeOf (c).withAlpha (0.38f), 6, true); g.setColour (juce::Colours::white.withAlpha (0.35f)); g.fillRect (h.withHeight (3.5f)); g.setColour (ink); g.fillRect (h.getX(), h.getBottom() - 1.0f, h.getWidth(), 2.0f); }
    g.setColour (ink); g.strokePath (p, juce::PathStrokeType (2.2f));
    if (title.isNotEmpty())
    {
        g.setColour (juce::Colours::white); g.fillPath (blossom (r.getX() + 15, r.getY() + headH * 0.5f, 7.5f, 0)); g.setColour (juce::Colour (0xffffd84a)); g.fillEllipse (r.getX() + 13.2f, r.getY() + headH * 0.5f - 1.8f, 3.6f, 3.6f);
        juce::GlyphArrangement ga; ga.addLineOfText (display (12.0f), title, r.getX() + 27, r.getY() + headH * 0.5f + 4.6f); juce::Path t; ga.createPath (t); g.setColour (ink); g.strokePath (t, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved)); g.setColour (juce::Colours::white); g.fillPath (t);
    }
}

// Little dark screens for anything that shows a signal
inline void well (juce::Graphics& g, juce::Rectangle<float> r, float rad = 7) { g.setColour (deep); g.fillRoundedRectangle (r, rad); g.setColour (juce::Colours::white.withAlpha (0.05f)); for (float y = r.getY() + 3; y < r.getBottom() - 2; y += 4) g.fillRect (r.getX() + 3, y, r.getWidth() - 6, 1.0f); g.setColour (ink); g.drawRoundedRectangle (r, rad, 1.8f); }
inline void trace (juce::Graphics& g, const juce::Path& p, juce::Colour c, float al = 1, float w = 2.0f) { g.setColour (c.withAlpha (0.28f * al)); g.strokePath (p, juce::PathStrokeType (w * 2.8f, juce::PathStrokeType::curved)); g.setColour (tintOf (c, 0.62f).withMultipliedAlpha (al)); g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved)); }
inline void traceFill (juce::Graphics& g, const juce::Path& p, juce::Colour c, juce::Rectangle<float>) { g.setColour (c.withAlpha (0.42f)); g.fillPath (p); }

struct KnobArt { float cx, cy, R, a0, a1, from, ang; float hot = 0, mod = -1; juce::Colour colour, modColour; bool on = true, big = false; };
inline void knob (juce::Graphics& g, const KnobArt& k)
{
    const float al = k.on ? 1.0f : 0.3f, th = k.big ? 7.0f : 4.6f, ar = k.R - th * 0.5f - 0.6f, body = k.R - th - (k.big ? 5.0f : 3.2f); const auto round = juce::PathStrokeType::rounded; const auto curved = juce::PathStrokeType::curved;
    juce::Path tr; tr.addCentredArc (k.cx, k.cy, ar, ar, 0, k.a0, k.a1, true); g.setColour (ink.withAlpha (al)); g.strokePath (tr, { th + 2.6f, curved, round }); g.setColour (juce::Colour (0xffe7ddf8).withMultipliedAlpha (al)); g.strokePath (tr, { th, curved, round });
    if (std::abs (k.ang - k.from) > 0.01f) { juce::Path v; v.addCentredArc (k.cx, k.cy, ar, ar, 0, juce::jmin (k.from, k.ang), juce::jmax (k.from, k.ang), true); g.setColour (k.colour.withMultipliedAlpha (al)); g.strokePath (v, { th, curved, round }); g.setColour (juce::Colours::white.withAlpha (0.5f * al)); juce::Path w; w.addCentredArc (k.cx, k.cy, ar + th * 0.18f, ar + th * 0.18f, 0, juce::jmin (k.from, k.ang), juce::jmax (k.from, k.ang), true); g.strokePath (w, { th * 0.22f, curved, round }); }
    juce::Rectangle<float> b (k.cx - body, k.cy - body, body * 2, body * 2); g.setColour (ink.withAlpha (al)); g.fillEllipse (b.expanded (1.9f).translated (0, 1.4f)); juce::Path disc; disc.addEllipse (b);
    { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (disc); g.setColour (shadeOf (k.colour).interpolatedWith (juce::Colours::white, 0.12f).withMultipliedAlpha (al)); g.fillEllipse (b); g.setColour (k.colour.interpolatedWith (juce::Colours::white, 0.22f + 0.2f * k.hot).withMultipliedAlpha (al)); g.fillEllipse (b.translated (-body * 0.10f, -body * 0.24f)); }
    juce::Path gl; gl.addCentredArc (k.cx, k.cy, body * 0.74f, body * 0.74f, 0, -1.25f, -0.45f, true); g.setColour (juce::Colours::white.withAlpha (0.95f * al)); g.strokePath (gl, { body * 0.15f, curved, round }); g.fillEllipse (k.cx - body * 0.06f - body * 0.075f, k.cy - body * 0.74f - body * 0.075f, body * 0.15f, body * 0.15f);
    const float sn = std::sin (k.ang), cs = -std::cos (k.ang); g.setColour (ink.withAlpha (al)); g.drawLine (k.cx + sn * body * 0.25f, k.cy + cs * body * 0.25f, k.cx + sn * body * 0.88f, k.cy + cs * body * 0.88f, k.big ? 8.0f : 5.4f); g.setColour (juce::Colours::white.withAlpha (al)); g.drawLine (k.cx + sn * body * 0.32f, k.cy + cs * body * 0.32f, k.cx + sn * body * 0.82f, k.cy + cs * body * 0.82f, k.big ? 4.2f : 2.6f);
    if (k.mod >= 0 && k.on) { const float ma = juce::jmap (k.mod, k.a0, k.a1), mx = k.cx + std::sin (ma) * ar, my = k.cy - std::cos (ma) * ar, q = k.big ? 7.5f : 5.8f; const auto st = sparkle (mx, my, q * 1.25f, 0.3f); g.setColour (ink); g.strokePath (st, juce::PathStrokeType (2.6f)); g.setColour (tintOf (k.modColour, 0.55f)); g.fillPath (st); }
}

inline void pill (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, bool lit, bool over, bool down, float al)
{
    r = r.withTrimmedBottom (2.0f); const float rad = juce::jmin (r.getHeight() * 0.5f, 12.0f); g.setColour (ink.withAlpha (al)); g.fillRoundedRectangle (r.translated (0.8f, 2.2f), rad); if (down) r = r.translated (0.6f, 1.4f);
    g.setColour ((lit ? c : over ? tintOf (c, 0.24f) : juce::Colours::white).withMultipliedAlpha (al)); g.fillRoundedRectangle (r, rad);
    if (lit) { g.setColour (juce::Colours::white.withAlpha (0.42f * al)); g.fillRoundedRectangle (r.reduced (rad * 0.55f, 2.4f).withHeight (r.getHeight() * 0.2f), 2); }
    g.setColour (ink.withAlpha (al)); g.drawRoundedRectangle (r, rad, 1.7f);
}
inline juce::Colour pillText (bool lit) { return lit ? juce::Colours::white : ink; }
inline void field (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, bool hot) { g.setColour (hot ? tintOf (c, 0.2f) : juce::Colours::white); g.fillRoundedRectangle (r, juce::jmin (9.0f, r.getHeight() * 0.4f)); g.setColour (hot ? c : ink); g.drawRoundedRectangle (r, juce::jmin (9.0f, r.getHeight() * 0.4f), 1.6f); }

// One step or pad cell
inline void cell (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, bool filled, bool alt, float al = 1, float rad = 8)
{
    if (filled) { g.setColour (ink.withAlpha (al)); g.fillRoundedRectangle (r.translated (0.8f, 2.4f), rad); g.setColour (shadeOf (c).withMultipliedAlpha (al)); g.fillRoundedRectangle (r, rad); g.setColour (c.interpolatedWith (juce::Colours::white, 0.14f).withMultipliedAlpha (al)); g.fillRoundedRectangle (r.withTrimmedBottom (r.getHeight() * 0.2f), rad); g.setColour (juce::Colours::white.withAlpha (0.75f * al)); g.fillRoundedRectangle (r.reduced (r.getWidth() * 0.16f, 4).withHeight (juce::jmax (2.0f, r.getHeight() * 0.09f)), 2); g.setColour (ink.withAlpha (al)); g.drawRoundedRectangle (r, rad, 1.7f); }
    else { g.setColour ((alt ? juce::Colour (0xffeee6fb) : juce::Colours::white).withMultipliedAlpha (0.5f + 0.5f * al)); g.fillRoundedRectangle (r, rad); g.setColour (juce::Colour (0xffb4a5dc)); g.drawRoundedRectangle (r, rad, 1.2f); }
}
inline juce::Colour cellInk() { return juce::Colours::white; }

inline void logo (juce::Graphics& g, const juce::String& text, float x, float y, float h)
{
    juce::GlyphArrangement ga; ga.addLineOfText (display (h), text, 0, 0); juce::Path p; ga.createPath (p); p.applyTransform (juce::AffineTransform::translation (-p.getBounds().getX(), -p.getBounds().getY()).followedBy (juce::AffineTransform::shear (-0.10f, 0)).translated (x, y)); const auto b = p.getBounds(); const auto cv = juce::PathStrokeType::curved;
    g.setColour (ink); g.strokePath (p, juce::PathStrokeType (12, cv), juce::AffineTransform::translation (2.0f, 3.0f)); g.strokePath (p, juce::PathStrokeType (11, cv)); g.setColour (juce::Colours::white); g.strokePath (p, juce::PathStrokeType (7, cv));
    juce::ColourGradient f (juce::Colour (0xffff5fa8), 0, b.getY(), juce::Colour (0xff7a58ff), 0, b.getBottom(), false); f.addColour (0.49, juce::Colour (0xffff7cb8)); f.addColour (0.51, juce::Colour (0xffb35cf0)); g.setGradientFill (f); g.fillPath (p); g.setColour (ink); g.strokePath (p, juce::PathStrokeType (1.3f));
    for (auto q : { std::pair<juce::Point<float>, float> { { b.getRight() + 8, b.getY() + 1 }, 11.0f }, { { b.getX() - 6, b.getBottom() - 2 }, 9.0f } }) { auto f1 = blossom (q.first.x, q.first.y, q.second, 0.3f); g.setColour (ink); g.strokePath (f1, juce::PathStrokeType (3)); g.setColour (juce::Colour (0xffffc2de)); g.fillPath (f1); g.setColour (juce::Colour (0xffffd84a)); g.fillEllipse (juce::Rectangle<float> (5, 5).withCentre (q.first)); }
}

inline void keyFace (juce::Graphics& g, juce::Rectangle<float> r, bool black, bool on, juce::Colour c, int)
{
    juce::Path p; p.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(), 5, 5, false, false, true, true); g.setColour (on ? c : black ? juce::Colour (0xff3b2670) : juce::Colours::white); g.fillPath (p);
    if (! on) { g.setColour (black ? juce::Colour (0xff6d51b8) : juce::Colour (0xffe3d8f7)); g.fillRoundedRectangle (black ? r.reduced (3, 0).withTrimmedBottom (6).withTop (r.getBottom() - 13) : r.reduced (1.5f).withTop (r.getBottom() - 7), 2.5f); } else { g.setColour (juce::Colours::white.withAlpha (0.8f)); g.fillPath (sparkle (r.getCentreX(), r.getBottom() - 12, 6)); }
    g.setColour (ink); g.strokePath (p, juce::PathStrokeType (1.6f));
}

struct Look : juce::LookAndFeel_V4
{
    Look()
    {
        setColour (juce::PopupMenu::backgroundColourId, card); setColour (juce::PopupMenu::textColourId, ink); setColour (juce::PopupMenu::headerTextColourId, pink); setColour (juce::PopupMenu::highlightedBackgroundColourId, pink); setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour (juce::ComboBox::textColourId, ink); setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack); setColour (juce::TextEditor::textColourId, ink); setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack); setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack); setColour (juce::TextEditor::highlightColourId, pink.withAlpha (0.35f)); setColour (juce::CaretComponent::caretColourId, pink);
        setColour (juce::TooltipWindow::backgroundColourId, card); setColour (juce::TooltipWindow::textColourId, ink); setColour (juce::TooltipWindow::outlineColourId, ink); setColour (juce::AlertWindow::backgroundColourId, card); setColour (juce::AlertWindow::textColourId, ink); setColour (juce::AlertWindow::outlineColourId, ink);
    }
    juce::Font getPopupMenuFont() override { return label (15.0f); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return label (12.5f); }
    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b) override
    { const auto c = b.findColour (juce::ComboBox::outlineColourId); field (g, juce::Rectangle<int> (w, h).toFloat().reduced (1.0f), c, b.isMouseOver (true) && b.isEnabled()); juce::Path t; const float x = (float) w - 11, y = (float) h * 0.5f; t.addTriangle (x - 3.8f, y - 2.0f, x + 3.8f, y - 2.0f, x, y + 3.0f); g.setColour (c); g.fillPath (t); }
    void positionComboBoxText (juce::ComboBox& b, juce::Label& l) override { l.setBounds (5, 0, b.getWidth() - 18, b.getHeight()); l.setFont (getComboBoxFont (b)); l.setMinimumHorizontalScale (0.7f); }
};
} // namespace ui
