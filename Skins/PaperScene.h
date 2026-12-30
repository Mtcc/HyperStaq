#pragma once
#include "Skin.h"
#include "Scope.h"

// A paper theatre: layered woods, mushrooms that grow with the spectrum, and a bird that sings what you play.
namespace ui
{
class Scene : public juce::Component, public juce::SettableTooltipClient
{
public:
    Scope& scope; std::function<double()> rate; juce::String message; float messageAge = 99; juce::Colour accent = pink;
    std::function<void (float, float, bool)> onXY; std::function<juce::Point<float>()> xy; float wreck = 0;
    explicit Scene (Scope& s, std::function<double()> r) : scope (s), rate (std::move (r)) {}
    void say (const juce::String& m) { message = m; messageAge = 0; }
    void resized() override { far = near = {}; }
    void tick (float dt)
    {
        rd.tick (scope, rate(), dt); messageAge += dt; beak += (juce::jlimit (0.0f, 1.0f, rd.level * 1.7f) - beak) * 0.5f; blink -= dt; if (blink < -0.12f) blink = 1.5f + rng.nextFloat() * 4; hop *= 0.86f; fx = scope.uiFx.load();
        if (rd.newHits > 0) { hop = 1; side = -side; for (int i = 0; i < juce::jmin (4, rd.newHits * 2); ++i) for (auto& l : bits) if (l.life <= 0) { l = { 0.5f + side * 0.03f, 0.42f, (rng.nextFloat() - 0.5f) * 0.4f, -0.25f - rng.nextFloat() * 0.3f, 1.0f, rng.nextInt (5), rng.nextFloat() * 6 }; break; } }
        for (auto& l : bits) if (l.life > 0) { l.x += l.vx * dt; l.y += l.vy * dt; l.vy += 0.45f * dt; l.life -= dt * 0.55f; }
        for (int i = 0; i < kShrooms; ++i) { const float v = rd.bands[i * 2]; grow[i] += (v - grow[i]) * (v > grow[i] ? 0.5f : 0.14f); } repaint();
    }
    void mouseDown (const juce::MouseEvent& e) override { drag (e); }
    void mouseDrag (const juce::MouseEvent& e) override { drag (e); }
    void mouseUp (const juce::MouseEvent&) override { dragging = false; if (onXY) onXY (0, 0, false); }

    void paint (juce::Graphics& g) override
    {
        const float W = (float) getWidth(), H = (float) getHeight(), t = rd.t; auto r = getLocalBounds().toFloat(); if (far.isNull()) build(); const auto frame = roughRect (r.reduced (5), 12, 2.2f, 77);
        dropped (g, roughRect (r.reduced (2, 1.5f), 13, 1.8f, 5), 1.0f);
        {
            juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (frame); g.setOpacity (1); g.drawImage (far, r);
            // paper strips of light
            juce::Path rays; for (int i = 0; i < 9; ++i) { const float a = 0.35f + (float) i * 0.29f + 0.03f * std::sin (t * 0.5f + (float) i), q = W * (0.35f + 0.5f * rd.bands[i * 4]); rays.addTriangle (W * 0.76f, H * 0.22f, W * 0.76f + std::cos (a) * q, H * 0.22f + std::sin (a) * q, W * 0.76f + std::cos (a + 0.10f) * q, H * 0.22f + std::sin (a + 0.10f) * q); } g.setColour (juce::Colour (0xffffe9a8).withAlpha (0.20f + 0.25f * rd.level)); g.fillPath (rays);
            g.setOpacity (1); g.drawImage (near, r.translated (std::sin (t * 0.3f) * 1.5f, 0));
            static const juce::Colour caps[] = { pink, peach, violet, pink, cyan }; for (int i = 0; i < kShrooms; ++i) { const float x = W * (0.03f + 0.94f * ((float) i + 0.5f) / kShrooms) + vnoise ((float) i * 3.1f, 6) * 6, cap = 20 + 9 * hc::hash01 (i, 4) + grow[i] * 7; mushroom (g, x, H - 6, 8 + 12 * hc::hash01 (i, 5) + grow[i] * H * 0.42f, cap, caps[(i * 3) % 5], i); }
            piece (g, hill (W, H, H - 11, 3, 91), juce::Colour (0xff4b6237), 1.5f, 1, 0.6f); bird (g, W, H);
            for (int i = 0; i < 9; ++i) { const float a = t * (0.3f + 0.05f * (float) i) + (float) i * 2.4f, x = W * (0.5f + 0.46f * std::sin (a * 0.7f + (float) i)), y = H * (0.45f + 0.3f * std::sin (a)), gl = 0.35f + 0.65f * std::abs (std::sin (a * 2.3f)); g.setColour (juce::Colour (0xfffff0a0).withAlpha (0.22f * gl)); g.fillEllipse (x - 8, y - 8, 16, 16); g.setColour (juce::Colour (0xfffff7c8).withAlpha (gl)); g.fillEllipse (x - 2, y - 2, 4, 4); }
            for (auto& l : bits) if (l.life > 0) { const float x = l.x * W, y = l.y * H; if (l.kind < 2) note (g, x, y, juce::jmin (1.0f, l.life * 2)); else { auto lf = leaf (x, y, 14, l.spin + t * 3, 0.45f); g.setColour ((l.kind == 2 ? peach : l.kind == 3 ? pink : lime).withAlpha (juce::jmin (1.0f, l.life * 2))); g.fillPath (lf); g.setColour (ink.withAlpha (0.3f * juce::jmin (1.0f, l.life * 2))); g.strokePath (lf, juce::PathStrokeType (0.8f)); } }
            if (wreck > 0.3f) { juce::Random q ((int) (t * 9)); g.setColour (juce::Colour (0xffe8dcc0).withAlpha (0.8f)); for (int i = 0; i < 30; ++i) { const float x = q.nextFloat() * W, y = q.nextFloat() * H; g.drawLine (x, y, x - 3, y + 11, 1.2f); } }       // rain
            static const char* const names[] = { "", "chop", "roll", "backwards", "slowing...", "up high", "down low", "crumble", "hush", "drip", "chirp!", "crackle", "whoosh", "cricket", "knock" }; if (fx > 0 && fx < 15) { g.setFont (display (17)); g.setColour (ink.withAlpha (0.35f)); g.drawText (names[fx], juce::Rectangle<float> (19, 13, 180, 34), juce::Justification::topLeft); g.setColour (juce::Colour (0xff5d3a22)); g.drawText (names[fx], juce::Rectangle<float> (18, 12, 180, 34), juce::Justification::topLeft); }
            if (xy) { const auto p = xy(); const float px = 16 + p.x * (W - 32), py = H - 16 - p.y * (H - 32); if (dragging) { g.setColour (juce::Colour (0xfffff6e0).withAlpha (0.7f)); juce::Path c; c.startNewSubPath (px, 0); c.lineTo (px, H); c.startNewSubPath (0, py); c.lineTo (W, py); juce::Path d; const float da[] = { 5, 5 }; juce::PathStrokeType (1.4f).createDashedStroke (d, c, da, 2); g.fillPath (d); } if (dragging || isMouseOver() || p.x > 0.004f || p.y > 0.004f) acorn (g, px, py); }
            if (messageAge < 6.0f) { const float a = juce::jlimit (0.0f, 1.0f, 6.0f - messageAge); g.setOpacity (a); auto m = juce::Rectangle<float> (W * 0.1f, H - 38, W * 0.8f, 25); auto p = roughRect (m, 6, 1.5f, 8); g.setColour (juce::Colour (0xfffaf0d8).withAlpha (a)); g.fillPath (p); g.setColour (ink.withAlpha (0.6f * a)); g.strokePath (p, juce::PathStrokeType (1.1f)); g.setFont (label (12.5f)); g.setColour (ink.withAlpha (a)); g.drawFittedText (message, m.reduced (10, 0).toNearestInt(), juce::Justification::centred, 1, 0.7f); }
        }
        // torn frame
        g.setColour (juce::Colour (0xfffff8e6)); g.strokePath (frame, juce::PathStrokeType (6.5f)); g.setColour (ink.withAlpha (0.25f)); g.strokePath (frame, juce::PathStrokeType (1.0f), juce::AffineTransform::scale (0.988f, 0.972f, W / 2, H / 2));
    }

private:
    static constexpr int kShrooms = 18; struct Bit { float x = 0, y = 0, vx = 0, vy = 0, life = 0; int kind = 0; float spin = 0; };
    void drag (const juce::MouseEvent& e) { dragging = true; if (onXY) onXY (juce::jlimit (0.0f, 1.0f, (e.position.x - 16) / ((float) getWidth() - 32)), juce::jlimit (0.0f, 1.0f, ((float) getHeight() - 16 - e.position.y) / ((float) getHeight() - 32)), true); }
    void build()
    {
        const float W = (float) getWidth(), H = (float) getHeight(); auto canvas = [&] (bool alpha) { return juce::Image (alpha ? juce::Image::ARGB : juce::Image::RGB, getWidth() * 2, getHeight() * 2, true); };
        far = canvas (false); { juce::Graphics g (far); g.addTransform (juce::AffineTransform::scale (2)); g.setGradientFill ({ juce::Colour (0xffe8d9a6), 0, 0, juce::Colour (0xffb9c59a), 0, H, false }); g.fillAll(); juce::Path a; a.addRectangle (0.0f, 0.0f, W, H); pulpOn (g, a, 0.7f); juce::Path s2; s2.addEllipse (W * 0.76f - 41, H * 0.22f - 41, 82, 82); piece (g, rough (s2, 2, 2), juce::Colour (0xfff2cf74), 1.5f); juce::Path s; s.addEllipse (W * 0.76f - 29, H * 0.22f - 29, 58, 58); piece (g, rough (s, 1.6f, 3), juce::Colour (0xffe8a83a), 1.5f);
            for (int i = 0; i < 3; ++i) { juce::Path c; const float x = W * (0.10f + 0.22f * (float) i), y = H * (0.17f + 0.09f * (float) (i % 2)); c.startNewSubPath (x, y); c.cubicTo (x + 4, y - 22, x + 28, y - 24, x + 34, y - 10); c.cubicTo (x + 52, y - 22, x + 74, y - 8, x + 66, y); c.closeSubPath(); piece (g, rough (c, 1.2f, i + 4), juce::Colour (0xfffaf2dc), 1.6f); }
            const juce::Colour l[] = { juce::Colour (0xffa9b888), juce::Colour (0xff86a06c) }; juce::Random k (8); for (int j = 0; j < 2; ++j) { const float y = H * (0.50f + 0.11f * (float) j); for (int i = 0; i < 13; ++i) piece (g, treePath (k.nextFloat() * W, y + 10, 38 + k.nextFloat() * 34, k.nextFloat() < 0.6f ? 0 : 1, i + j * 30), l[j].darker (0.08f + 0.1f * k.nextFloat()), 1.2f, 0.8f, 0.5f); piece (g, hill (W, H, y, 9, 40 + j), l[j], 1.6f, 1.2f, 0.6f); } }
        near = canvas (true); { juce::Graphics g (near); g.addTransform (juce::AffineTransform::scale (2)); juce::Random k (3); const float xs[] = { 0.03f, 0.12f, 0.24f, 0.70f, 0.85f, 0.95f }; for (int i = 0; i < 6; ++i) piece (g, treePath (W * xs[i], H * 0.86f, H * (0.42f + 0.26f * k.nextFloat()), i % 2, i + 90), juce::Colour (0xff5f8049).interpolatedWith (juce::Colour (0xffb5823a), i == 2 || i == 4 ? 0.65f : 0.08f * (float) i), 2.2f, 1.3f, 0.75f); piece (g, hill (W, H, H * 0.78f, 7, 60), juce::Colour (0xff6a8850), 2, 1.3f, 0.7f); 
            // branch for the singer
            juce::Path b; b.startNewSubPath (W * 0.30f, H * 0.80f); b.cubicTo (W * 0.38f, H * 0.66f, W * 0.52f, H * 0.70f, W * 0.67f, H * 0.62f); b.lineTo (W * 0.672f, H * 0.65f); b.cubicTo (W * 0.54f, H * 0.745f, W * 0.42f, H * 0.72f, W * 0.345f, H * 0.84f); b.closeSubPath(); piece (g, rough (b, 1.2f, 7, 6), juce::Colour (0xff7a5436), 2.2f, 1.2f, 0.9f); for (auto q : { std::tuple<float, float, float> { 0.655f, 0.625f, -0.5f }, { 0.60f, 0.655f, -1.9f }, { 0.625f, 0.67f, 0.9f }, { 0.40f, 0.71f, -2.2f }, { 0.67f, 0.63f, 0.4f } }) piece (g, leaf (W * std::get<0> (q), H * std::get<1> (q), 24, std::get<2> (q)), lime, 1.2f, 0.9f, 0.7f); }
    }
    void bird (juce::Graphics& g, float W, float H)
    {
        const float t = rd.t; juce::Graphics::ScopedSaveState s (g); const float sc = H / 222.0f; g.addTransform (juce::AffineTransform::scale (sc).translated (W * 0.5f, H * 0.705f - hop * 9 * sc)); const float puff = 1 + 0.05f * beak + 0.015f * std::sin (t * 2.5f); g.addTransform (juce::AffineTransform::rotation (side * 0.05f * hop + 0.03f * std::sin (t)).scaled (puff, puff));
        const juce::Colour coat (0xff5f7f8c), coatD (0xff44606e), breast (0xffd9743f), cream (0xfff7ead0);
        g.setColour (ink); for (int k = 0; k < 2; ++k) { const float x = -7.0f + 13 * (float) k; g.drawLine (x, -8, x - 1, 3 + hop * 6, 2.2f); g.drawLine (x - 1, 3 + hop * 6, x + 5, 5 + hop * 6, 1.8f); g.drawLine (x - 1, 3 + hop * 6, x - 5, 5 + hop * 6, 1.8f); }
        { juce::Path p; p.startNewSubPath (-26, -26); p.lineTo (-66, -6 - beak * 8); p.lineTo (-60, 4 - beak * 8); p.lineTo (-20, -12); p.closeSubPath(); piece (g, rough (p, 1, 3, 5), coatD, 1.4f, 1.1f, 0.7f); }
        { juce::Path p; p.startNewSubPath (-34, -30); p.cubicTo (-34, -62, -14, -86, 14, -88); p.cubicTo (40, -88, 48, -66, 40, -48); p.cubicTo (40, -20, 22, -4, 0, -4); p.cubicTo (-20, -4, -34, -14, -34, -30); p.closeSubPath(); piece (g, rough (p, 0.9f, 4, 6), coat, 1.8f, 1.4f, 0.8f); }
        { juce::Path p; p.startNewSubPath (32, -66); p.cubicTo (46, -40, 32, -8, 4, -6); p.cubicTo (-8, -8, -6, -28, 6, -44); p.cubicTo (12, -54, 20, -64, 32, -66); p.closeSubPath(); piece (g, rough (p, 0.9f, 5, 5), breast, 0, 1.1f, 0.8f); juce::Path q; q.startNewSubPath (24, -34); q.cubicTo (28, -20, 18, -8, 4, -7); q.cubicTo (0, -16, 8, -30, 24, -34); q.closeSubPath(); piece (g, rough (q, 0.8f, 6, 5), cream, 0, 0.8f, 0.7f); }
        { juce::Path p; const float fl = hop * 14; p.startNewSubPath (-6, -52); p.cubicTo (6, -36, -4, -16, -30, -12 - fl); p.cubicTo (-34, -14 - fl, -38, -20 - fl, -40, -26 - fl); p.cubicTo (-30, -44, -20, -52, -6, -52); p.closeSubPath(); piece (g, rough (p, 0.9f, 7, 5), coatD, 1.4f, 1.2f, 0.8f); g.setColour (cream.withAlpha (0.7f)); for (int i = 0; i < 3; ++i) { juce::Path f; f.startNewSubPath (-10 - 6 * (float) i, -40 + 3 * (float) i); f.quadraticTo (-14 - 6 * (float) i, -26, -26 - 3 * (float) i, -20 - fl * 0.7f); g.strokePath (f, juce::PathStrokeType (1.3f)); } }
        // beak
        { const float o = 0.10f + beak * 0.55f; juce::Path up; up.startNewSubPath (38, -72); up.lineTo (38 + 21 * std::cos (o * 0.8f), -66 - 21 * std::sin (o * 0.8f)); up.lineTo (39, -63); up.closeSubPath(); juce::Path lo; lo.startNewSubPath (39, -64); lo.lineTo (38 + 17 * std::cos (o), -63 + 17 * std::sin (o)); lo.lineTo (37, -57); lo.closeSubPath(); g.setColour (juce::Colour (0xff9c3d2a)); if (beak > 0.05f) { juce::Path m; m.addTriangle (38, -66, 49, -66, 38, -60); g.fillPath (m); } piece (g, lo, juce::Colour (0xffd98a2c), 0, 0.8f, 0.6f); piece (g, up, juce::Colour (0xffeaa63c), 0.8f, 0.8f, 0.6f); }
        g.setColour (cream); g.fillEllipse (16, -76, 15, 15); g.setColour (ink); if (blink < 0) g.drawLine (18, -68, 29, -68, 2.2f); else { g.fillEllipse (19, -73.5f, 10, 10.5f); g.setColour (juce::Colours::white); g.fillEllipse (24, -72, 3.4f, 3.4f); } g.setColour (pink.withAlpha (0.45f)); g.fillEllipse (17, -60, 11, 6);
        // acorn hat
        { juce::Path p; p.startNewSubPath (-7, -82); p.cubicTo (-4, -103, 28, -106, 33, -86); p.cubicTo (22, -92, 6, -90, -7, -82); p.closeSubPath(); piece (g, rough (p, 0.8f, 8, 4), juce::Colour (0xff8a5a32), 1.2f, 1.1f, 0.9f); g.setColour (juce::Colour (0xff5a3a20)); g.drawLine (14, -100, 17, -108, 3); g.setColour (juce::Colour (0xff5a3a20).withAlpha (0.5f)); for (int i = 0; i < 4; ++i) g.drawLine (-1 + 8 * (float) i, -88, 3 + 7 * (float) i, -97, 1); }
    }
    static void note (juce::Graphics& g, float x, float y, float a) { g.setColour (juce::Colour (0xff4a3320).withAlpha (a)); juce::Path p; p.addEllipse (x - 5, y - 3, 8, 6); g.fillPath (p); juce::Path q; q.startNewSubPath (x + 2.4f, y); q.lineTo (x + 2.4f, y - 16); q.quadraticTo (x + 5, y - 11, x + 9, y - 10); g.strokePath (q, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    static void acorn (juce::Graphics& g, float x, float y) { juce::Path n; n.startNewSubPath (x - 7, y - 2); n.cubicTo (x - 7, y + 8, x - 2, y + 11, x, y + 14); n.cubicTo (x + 2, y + 11, x + 7, y + 8, x + 7, y - 2); n.closeSubPath(); piece (g, n, peach, 1.4f, 1.2f, 0.7f); juce::Path c; c.addPieSegment (x - 9, y - 10, 18, 16, -1.57f, 1.57f, 0); piece (g, c, juce::Colour (0xff7a4f2c), 1, 1.2f, 0.8f); g.setColour (juce::Colour (0xff5a3a20)); g.drawLine (x, y - 9, x + 2, y - 14, 2.4f); }

    ScopeReader rd; juce::Image far, near; Bit bits[20]; float grow[kShrooms] = {}; juce::Random rng { 3 }; float beak = 0, blink = 2, hop = 0, side = 1; int fx = 0; bool dragging = false;
};
} // namespace ui
