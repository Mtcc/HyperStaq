#pragma once
#include <JuceHeader.h>
#include "../Source/dsp/Util.h"

// PAPER: a papier-mache forest. Torn edges, pulp texture, paint, pencil lines and handwriting.
namespace ui
{
inline const juce::Colour ink { 0xff3a2a1c }, dim { 0xff8d7a60 }, line { 0xffcdb994 }, card { 0xfff3e8cd }, deep { 0xffe4d3ac }, onDeep { 0xff3a2a1c };
inline const juce::Colour pink { 0xffc4603f }, cyan { 0xff4f8a86 }, violet { 0xff8a5f7f }, lime { 0xff7a9440 }, peach { 0xffd6962f }, blue { 0xff5b7896 };      // clay, lichen, foxglove, moss, ochre, slate
inline constexpr float kRound = 13.0f;

inline juce::Font display (float h) { static auto tf = juce::Typeface::createSystemTypefaceFor (BinaryData::AmaticSCBold_ttf, BinaryData::AmaticSCBold_ttfSize); return juce::Font (juce::FontOptions (tf).withHeight (h * 1.85f)); }
inline juce::Font label (float h, bool = true) { static auto tf = juce::Typeface::createSystemTypefaceFor (BinaryData::PatrickHandRegular_ttf, BinaryData::PatrickHandRegular_ttfSize); return juce::Font (juce::FontOptions (tf).withHeight (h * 1.26f)); }
inline juce::Colour tintOf (juce::Colour c, float a) { return card.interpolatedWith (c, a); }
inline juce::Colour shadeOf (juce::Colour c) { return c.interpolatedWith (juce::Colour (0xff2c1f14), 0.32f); }

inline float vnoise (float x, int seed) { const float f = std::floor (x); return hc::lerp (hc::hash01 ((int64_t) f, seed), hc::hash01 ((int64_t) f + 1, seed), hc::smoothstep (x - f)) * 2 - 1; }

// Pulp surface, lit from the top left. Tiles without seams.
inline const juce::Image& pulp()
{
    static const juce::Image img = []
    {
        constexpr int N = 320; std::vector<float> h ((size_t) N * N, 0.0f); auto at = [&] (int x, int y) -> float& { return h[(size_t) (((y % N) + N) % N * N + ((x % N) + N) % N)]; };
        auto layer = [&] (int cells, float amp, int seed) { const float s = (float) cells / N; for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) { const float u = (float) x * s, v = (float) y * s; const int i = (int) u, j = (int) v; const float a = hc::smoothstep (u - (float) i), b = hc::smoothstep (v - (float) j); auto q = [&] (int p, int r) { return hc::hash01 ((p % cells) + (r % cells) * 4096, seed); }; at (x, y) += amp * hc::lerp (hc::lerp (q (i, j), q (i + 1, j), a), hc::lerp (q (i, j + 1), q (i + 1, j + 1), a), b); } };
        layer (10, 2.2f, 1); layer (26, 1.5f, 2); layer (64, 0.9f, 3); layer (160, 0.6f, 4); juce::Random r (5);
        for (int k = 0; k < 300; ++k) { float x = r.nextFloat() * N, y = r.nextFloat() * N, a = r.nextFloat() * 6.28f; const float am = r.nextBool() ? 0.7f : -0.5f; for (int i = 0; i < 26; ++i) { at ((int) x, (int) y) += am; x += std::cos (a); y += std::sin (a); a += (r.nextFloat() - 0.5f) * 0.4f; } }       // fibres
        juce::Image im (juce::Image::ARGB, N, N, true); juce::Image::BitmapData d (im, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) { const float l = (at (x + 1, y + 1) - at (x - 1, y - 1)) * 0.33f; d.setPixelColour (x, y, (l > 0 ? juce::Colours::white : juce::Colour (0xff2a1a0c)).withAlpha (juce::jlimit (0.0f, 0.55f, std::abs (l)))); }
        return im;
    }(); return img;
}
inline void pulpOn (juce::Graphics& g, const juce::Path& p, float amount = 0.6f) { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (p); g.setTiledImageFill (pulp(), 0, 0, amount); g.fillRect (p.getBounds()); }

// Hand-cut version of any single closed shape
inline juce::Path rough (const juce::Path& p, float amp, int seed, float step = 6.0f)
{
    const float len = p.getLength(); const int n = juce::jlimit (10, 420, (int) (len / step)); std::vector<juce::Point<float>> v; for (int i = 0; i < n; ++i) { const float u = (float) i / (float) n; auto q = p.getPointAlongPath (u * len); const float fade = juce::jmin (1.0f, juce::jmin (u, 1 - u) * 12); q.x += vnoise ((float) i * 0.55f, seed) * amp * fade; q.y += vnoise ((float) i * 0.55f, seed + 9) * amp * fade; v.push_back (q); }
    juce::Path o; o.startNewSubPath ((v[0] + v[(size_t) n - 1]) * 0.5f); for (int i = 0; i < n; ++i) o.quadraticTo (v[(size_t) i], (v[(size_t) i] + v[(size_t) ((i + 1) % n)]) * 0.5f); o.closeSubPath(); return o;
}
inline juce::Path roughRect (juce::Rectangle<float> r, float rad, float amp, int seed) { juce::Path p; p.addRoundedRectangle (r, rad); return rough (p, amp, seed); }
inline int seedOf (juce::Rectangle<float> r) { return (int) (r.getWidth() * 7 + r.getHeight() * 31 + r.getX() * 3) & 0xffff; }
inline void dropped (juce::Graphics& g, const juce::Path& p, float d) { for (int i = 3; i >= 1; --i) { g.setColour (juce::Colour (0xff20140a).withAlpha (0.13f)); g.fillPath (p, juce::AffineTransform::translation (d * 0.35f * (float) i, d * 0.6f * (float) i)); } }
// A piece of painted paper: shadow, torn pale edge, colour, texture
inline void piece (juce::Graphics& g, const juce::Path& p, juce::Colour c, float lift = 2, float edge = 1.4f, float tex = 0.6f) { if (lift > 0) dropped (g, p, lift); g.setColour (c); g.fillPath (p); pulpOn (g, p, tex); if (edge > 0) { g.setColour (juce::Colour (0xfffff6e0).withAlpha (0.75f)); g.strokePath (p, juce::PathStrokeType (edge)); } }

inline juce::Path leaf (float x, float y, float len, float ang, float fat = 0.42f) { juce::Path p; p.startNewSubPath (0, 0); p.cubicTo (len * 0.25f, -len * fat, len * 0.75f, -len * fat * 0.8f, len, 0); p.cubicTo (len * 0.75f, len * fat * 0.8f, len * 0.25f, len * fat, 0, 0); p.closeSubPath(); p.applyTransform (juce::AffineTransform::rotation (ang).translated (x, y)); return p; }
inline juce::Path sparkle (float cx, float cy, float r, float = 0.2f) { return leaf (cx - r * 0.72f, cy + r * 0.72f, r * 2.1f, -0.785f, 0.48f); }          // leaves stand in for sparkles
inline void sprig (juce::Graphics& g, float x, float y, float len, float ang, juce::Colour c, int leaves = 5)
{
    juce::Path st; st.startNewSubPath (x, y); const float ex = x + std::cos (ang) * len, ey = y + std::sin (ang) * len, mx = (x + ex) * 0.5f + std::cos (ang + 1.57f) * len * 0.12f, my = (y + ey) * 0.5f + std::sin (ang + 1.57f) * len * 0.12f; st.quadraticTo (mx, my, ex, ey); g.setColour (c); g.strokePath (st, juce::PathStrokeType (1.5f)); const float L = st.getLength();
    for (int i = 1; i <= leaves; ++i) { const auto q = st.getPointAlongPath (L * (float) i / (float) leaves); const float s = len * 0.24f * (1.15f - 0.55f * (float) i / (float) leaves); for (int k = -1; k <= 1; k += 2) g.fillPath (leaf (q.x, q.y, s, ang + (float) k * 0.85f)); }
}
inline juce::Path treePath (float x, float base, float h, int kind, int seed)
{
    juce::Path p; if (kind == 0) { p.startNewSubPath (x, base - h); for (int i = 1; i <= 4; ++i) { const float y = base - h + h * 0.23f * (float) i, w = h * 0.10f * (float) i; p.lineTo (x + w, y); p.lineTo (x + w * 0.55f, y - h * 0.01f); } p.lineTo (x + h * 0.03f, base - h * 0.08f); p.lineTo (x + h * 0.03f, base); p.lineTo (x - h * 0.03f, base); p.lineTo (x - h * 0.03f, base - h * 0.08f); for (int i = 4; i >= 1; --i) { const float y = base - h + h * 0.23f * (float) i, w = h * 0.10f * (float) i; p.lineTo (x - w * 0.55f, y - h * 0.01f); p.lineTo (x - w, y); } p.closeSubPath(); return rough (p, 1.2f, seed, 5); }
    p.startNewSubPath (x - h * 0.035f, base); p.lineTo (x - h * 0.025f, base - h * 0.45f); p.cubicTo (x - h * 0.42f, base - h * 0.40f, x - h * 0.40f, base - h * 0.88f, x - h * 0.12f, base - h * 0.90f); p.cubicTo (x - h * 0.02f, base - h * 1.06f, x + h * 0.26f, base - h * 1.0f, x + h * 0.27f, base - h * 0.78f); p.cubicTo (x + h * 0.44f, base - h * 0.60f, x + h * 0.26f, base - h * 0.40f, x + h * 0.03f, base - h * 0.45f); p.lineTo (x + h * 0.045f, base); p.closeSubPath(); return rough (p, 1.8f, seed, 6);
}
inline juce::Path hill (float w, float h, float y, float amp, int seed) { juce::Path p; p.startNewSubPath (-10, h + 10); for (float x = -10; x <= w + 10; x += 8) p.lineTo (x, y + vnoise (x * 0.008f, seed) * amp + vnoise (x * 0.13f, seed + 3) * 1.6f); p.lineTo (w + 10, h + 10); p.closeSubPath(); return p; }
inline void mushroom (juce::Graphics& g, float x, float base, float h, float cap, juce::Colour c, int seed)
{
    juce::Path st; st.startNewSubPath (x - cap * 0.20f, base); st.quadraticTo (x - cap * 0.10f + vnoise ((float) seed, 4) * 3, base - h * 0.5f, x - cap * 0.13f, base - h); st.lineTo (x + cap * 0.13f, base - h); st.quadraticTo (x + cap * 0.16f, base - h * 0.5f, x + cap * 0.22f, base); st.closeSubPath(); g.setColour (juce::Colour (0xff20140a).withAlpha (0.22f)); g.fillPath (st, juce::AffineTransform::translation (2, 2)); g.setColour (juce::Colour (0xfff0e2c0)); g.fillPath (st);
    juce::Path k; k.startNewSubPath (x - cap * 0.62f, base - h + cap * 0.06f); k.cubicTo (x - cap * 0.6f, base - h - cap * 0.68f, x + cap * 0.6f, base - h - cap * 0.68f, x + cap * 0.62f, base - h + cap * 0.06f); k.quadraticTo (x, base - h + cap * 0.22f, x - cap * 0.62f, base - h + cap * 0.06f); k.closeSubPath(); g.setColour (juce::Colour (0xff20140a).withAlpha (0.25f)); g.fillPath (k, juce::AffineTransform::translation (2, 2.5f)); g.setColour (c); g.fillPath (k); pulpOn (g, k, 0.5f); g.setColour (juce::Colour (0xfffff2d6)); g.fillEllipse (x - cap * 0.32f, base - h - cap * 0.28f, cap * 0.2f, cap * 0.15f); g.fillEllipse (x + cap * 0.05f, base - h - cap * 0.38f, cap * 0.17f, cap * 0.13f); g.fillEllipse (x + cap * 0.28f, base - h - cap * 0.15f, cap * 0.13f, cap * 0.1f);
}

inline void backdrop (juce::Graphics& g, juce::Rectangle<float> r)
{
    const float W = r.getWidth(), H = r.getHeight(); juce::Path all; all.addRectangle (r); g.setGradientFill ({ juce::Colour (0xffdfd9b4), 0, 0, juce::Colour (0xff42563a), 0, H, false }); g.fillRect (r); pulpOn (g, all, 0.6f); juce::Random k (4);
    { juce::Path sun; sun.addEllipse (W * 0.29f, -34, 100, 100); piece (g, rough (sun, 1.5f, 2), juce::Colour (0xffe9b54c), 2); }
    const juce::Colour lay[] = { juce::Colour (0xffb7c096), juce::Colour (0xff8fa473), juce::Colour (0xff6c8654), juce::Colour (0xff4f6b43), juce::Colour (0xff3c5437) }; const float ys[] = { 46, 60, H * 0.40f, H * 0.62f, H * 0.90f };
    for (int l = 0; l < 5; ++l) { for (int i = 0; i < (l < 2 ? 20 : 12); ++i) { const float h = (l < 2 ? 34.0f : 80.0f) + k.nextFloat() * (l < 2 ? 22.0f : 60.0f); const auto t = treePath (k.nextFloat() * W, ys[l] + 12, h, k.nextFloat() < 0.6f ? 0 : 1, i + l * 40); piece (g, t, lay[l].interpolatedWith (juce::Colour (0xff2c4028), 0.10f * k.nextFloat()), 1.3f, 0.8f, 0.45f); } piece (g, hill (W, H, ys[l], 9, 20 + l), lay[l], 2, 1.2f, 0.5f); }
}

inline void panel (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, const juce::String& title, float headH = 25.0f)
{
    r = r.reduced (1.5f); const int sd = seedOf (r); const auto back = roughRect (r, kRound, 2.0f, sd); dropped (g, back, 3.0f); g.setColour (juce::Colour (0xfffff8e6)); g.fillPath (back); pulpOn (g, back, 0.7f); const auto body = roughRect (r.reduced (2.6f), kRound - 2, 1.6f, sd + 1); g.setColour (card.interpolatedWith (c, 0.10f)); g.fillPath (body); pulpOn (g, body, 0.62f);
    { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (body); juce::Path h; h.startNewSubPath (r.getX() - 4, r.getY() - 4); h.lineTo (r.getRight() + 4, r.getY() - 4); for (float x = r.getRight() + 4; x >= r.getX() - 4; x -= 7) h.lineTo (x, r.getY() + headH + vnoise (x * 0.12f, sd + 5) * 1.7f); h.closeSubPath(); g.setColour (juce::Colour (0xff20140a).withAlpha (0.2f)); g.fillPath (h, juce::AffineTransform::translation (0, 2.4f)); g.setColour (c); g.fillPath (h); pulpOn (g, h, 0.75f); g.setColour (juce::Colour (0xfffff6e0).withAlpha (0.8f)); juce::Path e; for (float x = r.getX(); x <= r.getRight(); x += 7) { const float y = r.getY() + headH + vnoise (x * 0.12f, sd + 5) * 1.7f; x == r.getX() ? e.startNewSubPath (x, y) : e.lineTo (x, y); } g.strokePath (e, juce::PathStrokeType (1.5f));
      if (r.getHeight() > 100) { sprig (g, r.getRight() - 8, r.getBottom() + 4, 58, -2.15f, c.withAlpha (0.16f)); sprig (g, r.getRight() - 40, r.getBottom() + 6, 38, -1.8f, c.withAlpha (0.13f)); } }
    if (title.isNotEmpty()) { g.setColour (juce::Colour (0xfffff2d6)); g.fillPath (leaf (r.getX() + 9, r.getY() + headH * 0.5f + 5, 15, -0.75f, 0.5f)); g.setColour (c); g.drawLine (r.getX() + 11, r.getY() + headH * 0.5f + 3.4f, r.getX() + 18, r.getY() + headH * 0.5f - 3.6f, 1.0f); g.setFont (display (12.5f)); auto t = r.withHeight (headH).withTrimmedLeft (28).translated (0, 0.5f); g.setColour (ink.withAlpha (0.45f)); g.drawText (title, t.translated (0.8f, 1.2f), juce::Justification::centredLeft); g.setColour (juce::Colour (0xfffff8e6)); g.drawText (title, t, juce::Justification::centredLeft); }
}

inline void well (juce::Graphics& g, juce::Rectangle<float> r, float rad = 7) { const auto p = roughRect (r.reduced (0.8f), rad, 1.0f, seedOf (r)); g.setColour (juce::Colour (0xfffbf3dd)); g.fillPath (p); pulpOn (g, p, 0.45f); g.setColour (dim.withAlpha (0.16f)); for (float y = r.getY() + 9; y < r.getBottom() - 4; y += 9) g.fillRect (r.getX() + 4, y, r.getWidth() - 8, 0.8f); g.setColour (ink.withAlpha (0.65f)); g.strokePath (p, juce::PathStrokeType (1.2f)); }
inline void trace (juce::Graphics& g, const juce::Path& p, juce::Colour c, float al = 1, float w = 2.0f) { g.setColour (c.withAlpha (0.9f * al)); g.strokePath (p, juce::PathStrokeType (w * 1.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setColour (ink.withAlpha (0.55f * al)); g.strokePath (p, juce::PathStrokeType (0.9f), juce::AffineTransform::translation (0.6f, -1.1f)); }
inline void traceFill (juce::Graphics& g, const juce::Path& p, juce::Colour c, juce::Rectangle<float> r) { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (p); g.setColour (c.withAlpha (0.20f)); g.fillRect (r); g.setColour (c.withAlpha (0.5f)); for (float x = r.getX() - r.getHeight(); x < r.getRight(); x += 6) g.drawLine (x, r.getBottom(), x + r.getHeight(), r.getY(), 1.1f); }      // pencil hatching

struct KnobArt { float cx, cy, R, a0, a1, from, ang; float hot = 0, mod = -1; juce::Colour colour, modColour; bool on = true, big = false; };
// A pebble in a wreath. The vine grows leaves as the value goes up.
inline void knob (juce::Graphics& g, const KnobArt& k)
{
    const float al = k.on ? 1.0f : 0.35f, ar = k.R * 0.87f, body = k.R * (k.big ? 0.66f : 0.64f); const int sd = (int) (k.cx * 13 + k.R * 7) + k.colour.getRed(); const auto cv = juce::PathStrokeType::curved; const auto rd = juce::PathStrokeType::rounded;
    juce::Path tr; for (int i = 0; i <= 26; ++i) { const float a = juce::jmap ((float) i / 26.0f, k.a0, k.a1), q = ar + vnoise ((float) i * 0.8f, sd) * k.R * 0.025f; const float x = k.cx + std::sin (a) * q, y = k.cy - std::cos (a) * q; i == 0 ? tr.startNewSubPath (x, y) : tr.lineTo (x, y); } g.setColour (ink.withAlpha (0.28f * al)); { juce::Path ds; const float dash[] = { 2.5f, 3.5f }; juce::PathStrokeType (1.5f, cv, rd).createDashedStroke (ds, tr, dash, 2); g.fillPath (ds); }
    const float lo = juce::jmin (k.from, k.ang), hi = juce::jmax (k.from, k.ang);
    if (hi - lo > 0.02f)
    {
        juce::Path v; const int n = juce::jmax (2, (int) ((hi - lo) * 9)); for (int i = 0; i <= n; ++i) { const float a = juce::jmap ((float) i / (float) n, lo, hi), q = ar + vnoise (a * 3.4f, sd) * k.R * 0.03f, x = k.cx + std::sin (a) * q, y = k.cy - std::cos (a) * q; i == 0 ? v.startNewSubPath (x, y) : v.lineTo (x, y); }
        g.setColour (shadeOf (k.colour).withMultipliedAlpha (al)); g.strokePath (v, { k.big ? 3.4f : 2.5f, cv, rd }); const float gap = k.big ? 0.30f : 0.42f, len = k.R * (k.big ? 0.27f : 0.33f); int i = 0;
        for (float a = lo + gap * 0.5f; a < hi; a += gap, ++i) { const float grow = juce::jmin (1.0f, (hi - a) / gap + 0.25f), x = k.cx + std::sin (a) * ar, y = k.cy - std::cos (a) * ar, dir = a + ((i & 1) != 0 ? -0.95f : 0.62f) * (k.ang >= k.from ? 1.0f : 1.0f); auto lf = leaf (x, y, len * grow * (1 + 0.12f * k.hot), dir + ((i & 1) != 0 ? 0.1f : 0.0f), 0.46f); g.setColour (((i & 1) != 0 ? k.colour : k.colour.interpolatedWith (juce::Colour (0xfffff0c0), 0.28f)).withMultipliedAlpha (al)); g.fillPath (lf); g.setColour (shadeOf (k.colour).withAlpha (0.75f * al)); g.strokePath (lf, juce::PathStrokeType (0.7f)); }
    }
    juce::Path disc; disc.addEllipse (k.cx - body, k.cy - body, body * 2, body * 2); const auto d = rough (disc, k.R * 0.035f, sd, juce::jmax (4.0f, k.R * 0.2f)); dropped (g, d, 1.6f); g.setColour (juce::Colour (0xfffff6e0).withMultipliedAlpha (al)); g.fillPath (d); const auto in = juce::AffineTransform::scale (0.90f, 0.90f, k.cx, k.cy); juce::Path e = d; e.applyTransform (in); g.setColour (k.colour.interpolatedWith (juce::Colour (0xfffff0d0), 0.12f + 0.15f * k.hot).withMultipliedAlpha (al)); g.fillPath (e);
    { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (e); g.setColour (shadeOf (k.colour).withAlpha (0.45f * al)); g.strokePath (e, juce::PathStrokeType (body * 0.5f), juce::AffineTransform::translation (-body * 0.14f, -body * 0.18f)); g.setColour (k.colour.interpolatedWith (juce::Colour (0xfffff0d0), 0.18f + 0.15f * k.hot).withMultipliedAlpha (al)); g.fillEllipse (k.cx - body * 0.82f, k.cy - body * 0.86f, body * 1.5f, body * 1.5f); if (k.big) { g.setColour (juce::Colour (0xfffff0d0).withAlpha (0.16f)); for (float q : { 0.6f, 0.4f }) g.drawEllipse (k.cx - body * q, k.cy - body * q, body * q * 2, body * q * 2, 1.4f); } }
    pulpOn (g, e, 0.75f * al); const float sn = std::sin (k.ang), cs = -std::cos (k.ang); g.setColour (ink.withAlpha (0.4f * al)); g.drawLine (k.cx + sn * body * 0.12f + 0.8f, k.cy + cs * body * 0.12f + 1.2f, k.cx + sn * body * 0.8f + 0.8f, k.cy + cs * body * 0.8f + 1.2f, k.big ? 4.4f : 3.0f); g.setColour (juce::Colour (0xfffff8e6).withAlpha (al)); juce::Path tick; tick.startNewSubPath (k.cx + sn * body * 0.12f, k.cy + cs * body * 0.12f); tick.lineTo (k.cx + sn * body * 0.78f, k.cy + cs * body * 0.78f); g.strokePath (tick, { k.big ? 4.0f : 2.7f, cv, rd });
    if (k.mod >= 0 && k.on) { const float ma = juce::jmap (k.mod, k.a0, k.a1), mx = k.cx + std::sin (ma) * ar, my = k.cy - std::cos (ma) * ar, q = k.big ? 5.5f : 4.4f; g.setColour (ink); g.fillEllipse (mx - q - 1, my - q - 1, q * 2 + 2, q * 2 + 2); g.setColour (k.modColour.interpolatedWith (juce::Colour (0xfffff0d0), 0.25f)); g.fillEllipse (mx - q, my - q, q * 2, q * 2); g.setColour (ink); g.fillEllipse (mx - 1.2f, my - 1.2f, 2.4f, 2.4f); }      // a ladybird crawling the vine
}

inline void pill (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, bool lit, bool over, bool down, float al)
{
    r = r.withTrimmedBottom (2); const auto p = roughRect (r, juce::jmin (r.getHeight() * 0.42f, 9.0f), 1.1f, seedOf (r)); if (! down) { g.setColour (juce::Colour (0xff20140a).withAlpha (0.3f * al)); g.fillPath (p, juce::AffineTransform::translation (1.0f, 2.2f)); }
    g.setColour ((lit ? c : over ? tintOf (c, 0.3f) : juce::Colour (0xfffaf0d8)).withMultipliedAlpha (al)); g.fillPath (p); pulpOn (g, p, 0.6f * al); g.setColour ((lit ? juce::Colour (0xfffff6e0).withAlpha (0.8f) : ink.withAlpha (0.55f)).withMultipliedAlpha (al)); g.strokePath (p, juce::PathStrokeType (1.2f));
}
inline juce::Colour pillText (bool lit) { return lit ? juce::Colour (0xfffff8e6) : ink; }
inline void field (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, bool hot) { const auto p = roughRect (r, 6, 0.9f, seedOf (r)); g.setColour (hot ? tintOf (c, 0.28f) : juce::Colour (0xfffaf0d8)); g.fillPath (p); pulpOn (g, p, 0.35f); g.setColour (hot ? c : ink.withAlpha (0.6f)); g.strokePath (p, juce::PathStrokeType (1.1f)); }
inline void cell (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, bool filled, bool alt, float al = 1, float rad = 9)
{
    const auto p = roughRect (r, rad, 1.4f, seedOf (r) + (int) r.getX());
    if (filled) { piece (g, p, c.withMultipliedAlpha (0.4f + 0.6f * al), 1.8f, 1.5f, 0.75f); g.setColour (shadeOf (c).withAlpha (0.35f * al)); juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (p); g.fillRect (r.withTop (r.getBottom() - r.getHeight() * 0.13f)); }
    else { g.setColour ((alt ? juce::Colour (0xffdfcda2) : juce::Colour (0xffeee0bf)).withAlpha (0.55f + 0.45f * al)); g.fillPath (p); pulpOn (g, p, 0.35f); g.setColour (ink.withAlpha (0.28f)); g.strokePath (p, juce::PathStrokeType (1)); }
}
inline juce::Colour cellInk() { return juce::Colour (0xfffff8e6); }

inline void logo (juce::Graphics& g, const juce::String& text, float x, float y, float h)
{
    juce::Path p; float pen = 0; int i = 0; for (auto ch : text) { juce::GlyphArrangement ga; ga.addLineOfText (display (h * 0.98f), juce::String::charToString (ch), 0, 0); juce::Path q; ga.createPath (q); const auto b = q.getBounds(); q.applyTransform (juce::AffineTransform::translation (pen - b.getX(), 0).rotated (vnoise ((float) i * 1.7f, 3) * 0.07f, pen + b.getWidth() / 2, -10)); p.addPath (q); pen += b.getWidth() + 5.5f; ++i; }
    p.applyTransform (juce::AffineTransform::translation (x - p.getBounds().getX(), y - p.getBounds().getY() - 5)); const auto b = p.getBounds(); const juce::PathStrokeType st (10, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); juce::Path o; st.createStrokedPath (o, p); o.addPath (p); o.setUsingNonZeroWinding (true); dropped (g, o, 2.4f); g.setColour (juce::Colour (0xfffbf1d8)); g.fillPath (o); pulpOn (g, o, 0.7f); g.setColour (juce::Colour (0xff4b6636)); g.fillPath (p); g.setColour (juce::Colour (0xff4b6636)); g.strokePath (p, juce::PathStrokeType (1.3f)); pulpOn (g, p, 0.8f);
    for (auto q : { std::tuple<float, float, float, juce::Colour> { b.getRight() + 4, b.getY() + 6, -0.6f, lime }, { b.getRight() + 5, b.getY() + 10, 0.25f, peach }, { b.getX() - 4, b.getBottom() - 2, 2.6f, pink } }) piece (g, leaf (std::get<0> (q), std::get<1> (q), 24, std::get<2> (q), 0.45f), std::get<3> (q), 1.4f, 1.0f, 0.7f);
}
inline void keyFace (juce::Graphics& g, juce::Rectangle<float> r, bool black, bool on, juce::Colour c, int n)
{
    juce::Path p; p.addRoundedRectangle (r.getX() + 0.6f, r.getY(), r.getWidth() - 1.2f, r.getHeight() - 1.5f, 5, 5, false, false, true, true); g.setColour (juce::Colour (0xff20140a).withAlpha (0.35f)); g.fillPath (p, juce::AffineTransform::translation (1, 2)); g.setColour (on ? c : black ? juce::Colour (0xff4a3524) : juce::Colour (0xfff4ead0)); g.fillPath (p); pulpOn (g, p, black ? 0.8f : 0.6f);
    if (! on) { g.setColour ((black ? juce::Colour (0xff8a6a4a) : juce::Colour (0xff6b5a44)).withAlpha (0.55f)); for (int i = 0; i < (black ? 3 : 4); ++i) { const float y = r.getY() + r.getHeight() * (0.12f + 0.62f * hc::hash01 (n * 8 + i, 6)), w = r.getWidth() * (0.18f + 0.25f * hc::hash01 (n * 8 + i, 7)); g.fillRoundedRectangle (hc::hash01 (n * 8 + i, 8) < 0.5f ? r.getX() + 1 : r.getRight() - w - 1, y, w, 1.6f, 0.8f); } }        // birch bark
    else { g.setColour (juce::Colour (0xfffff6e0)); g.fillPath (sparkle (r.getCentreX(), r.getBottom() - 14, 6)); }
    g.setColour (ink.withAlpha (0.6f)); g.strokePath (p, juce::PathStrokeType (1.0f));
}

struct Look : juce::LookAndFeel_V4
{
    Look()
    {
        setColour (juce::PopupMenu::backgroundColourId, card); setColour (juce::PopupMenu::textColourId, ink); setColour (juce::PopupMenu::headerTextColourId, pink); setColour (juce::PopupMenu::highlightedBackgroundColourId, lime); setColour (juce::PopupMenu::highlightedTextColourId, juce::Colour (0xfffff8e6)); setColour (juce::ComboBox::textColourId, ink);
        setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack); setColour (juce::TextEditor::textColourId, ink); setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack); setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack); setColour (juce::TextEditor::highlightColourId, peach.withAlpha (0.4f)); setColour (juce::CaretComponent::caretColourId, pink);
        setColour (juce::TooltipWindow::backgroundColourId, card); setColour (juce::TooltipWindow::textColourId, ink); setColour (juce::TooltipWindow::outlineColourId, dim); setColour (juce::AlertWindow::backgroundColourId, card); setColour (juce::AlertWindow::textColourId, ink); setColour (juce::AlertWindow::outlineColourId, dim);
    }
    juce::Font getPopupMenuFont() override { return label (14.0f); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return label (12.0f); }
    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b) override { const auto c = b.findColour (juce::ComboBox::outlineColourId); field (g, juce::Rectangle<int> (w, h).toFloat().reduced (1.0f), c, b.isMouseOver (true) && b.isEnabled()); const float x = (float) w - 11, y = (float) h * 0.5f; juce::Path t; t.startNewSubPath (x - 4, y - 2); t.lineTo (x, y + 2.5f); t.lineTo (x + 4, y - 2.4f); g.setColour (c); g.strokePath (t, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    void positionComboBoxText (juce::ComboBox& b, juce::Label& l) override { l.setBounds (5, 0, b.getWidth() - 18, b.getHeight()); l.setFont (getComboBoxFont (b)); l.setMinimumHorizontalScale (0.7f); }
};
} // namespace ui
