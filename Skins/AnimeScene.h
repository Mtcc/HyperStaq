#pragma once
#include "Skin.h"
#include "Scope.h"

// The stage: an original singer who performs whatever the plugin plays, with an arcade HUD.
namespace ui
{
class Scene : public juce::Component, public juce::SettableTooltipClient
{
public:
    Scope& scope; std::function<double()> rate; juce::String message; float messageAge = 99; juce::Colour accent = pink;
    std::function<void (float, float, bool)> onXY; std::function<juce::Point<float>()> xy; float wreck = 0;      // drag on the stage to play two macros at once
    explicit Scene (Scope& s, std::function<double()> r) : scope (s), rate (std::move (r)) {}
    void say (const juce::String& m) { message = m; messageAge = 0; }

    void tick (float dt)
    {
        rd.tick (scope, rate(), dt); messageAge += dt; sway += (rd.level * 1.0f - sway) * 0.2f; mouth += (juce::jlimit (0.0f, 1.0f, rd.level * 1.5f) - mouth) * 0.45f;
        blink -= dt; if (blink < -0.14f) blink = 1.6f + rng.nextFloat() * 3.2f; fx = scope.uiFx.load();
        if (rd.newHits > 0) { combo += rd.newHits; comboAge = 0; score += rd.newHits * 100; for (int i = 0; i < juce::jmin (4, rd.newHits * 2); ++i) for (auto& s : sparks) if (s.life <= 0) { const float a = -hc::kPi * (0.15f + 0.7f * rng.nextFloat()); s = { rng.nextFloat() * 260 - 130, 20, std::cos (a) * 150, std::sin (a) * (110 + 90 * rng.nextFloat()), 1.0f, fx >= 9 ? 1 : rng.nextInt (4) }; break; } }
        comboAge += dt; if (comboAge > 1.6f) combo = 0;
        for (auto& s : sparks) if (s.life > 0) { s.x += s.vx * dt; s.y += s.vy * dt; s.vy += 220 * dt; s.life -= dt * 0.9f; }
        repaint();
    }
    void mouseDown (const juce::MouseEvent& e) override { drag (e); }
    void mouseDrag (const juce::MouseEvent& e) override { drag (e); }
    void mouseUp (const juce::MouseEvent&) override { dragging = false; if (onXY) onXY (0, 0, false); }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.5f); juce::Path clip; clip.addRoundedRectangle (r, kRound); g.setColour (ink); g.fillPath (clip, juce::AffineTransform::translation (1.2f, 1.6f)); const float W = r.getWidth(), H = r.getHeight(), t = rd.t;
        {
            juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (clip); juce::ColourGradient sky (juce::Colour (0xff4457e8), 0, 0, juce::Colour (0xffffe0a6), 0, H, false); sky.addColour (0.35, juce::Colour (0xffa078ff)); sky.addColour (0.68, juce::Colour (0xffff93c8)); g.setGradientFill (sky); g.fillAll();
            // sun and rays
            const float cx = W * 0.5f, cy = H * 0.56f; juce::Path rays; for (int i = 0; i < 18; ++i) { const float a = (float) i * hc::kTau / 18 + t * 0.05f; rays.addTriangle (cx, cy, cx + std::cos (a) * W, cy + std::sin (a) * W, cx + std::cos (a + 0.17f) * W, cy + std::sin (a + 0.17f) * W); } g.setColour (juce::Colours::white.withAlpha (0.10f + 0.16f * rd.level)); g.fillPath (rays);
            const float sr = H * (0.44f + 0.05f * rd.level); g.setColour (juce::Colour (0xffffb3d6)); g.fillEllipse (cx - sr - 6, cy - sr - 6, sr * 2 + 12, sr * 2 + 12); g.setColour (juce::Colour (0xfffff3c9)); g.fillEllipse (cx - sr, cy - sr, sr * 2, sr * 2);
            for (int i = 0; i < 5; ++i) { const float sp = 5.0f + (float) i * 2.2f, w = 46.0f + (float) i * 15, x = std::fmod ((float) i * 173 + t * sp, W + w * 2.4f) - w * 1.2f; paintCloud (g, x, H * (0.16f + 0.11f * (float) ((i * 3) % 5)), w, i + 12, 0.95f); }
            // city
            juce::Random k (5); for (int layer = 0; layer < 2; ++layer) { g.setColour (layer == 0 ? juce::Colour (0xffb06be0) : juce::Colour (0xff6e42c4)); float x = -10; while (x < W) { const float bw = 18 + k.nextFloat() * 26, bh = H * (layer == 0 ? 0.24f : 0.15f) * (0.5f + k.nextFloat()); g.setColour (layer == 0 ? juce::Colour (0xffc286ea) : juce::Colour (0xff7a4bd0)); g.fillRect (x, H - bh - 26, bw, bh + 30); g.setColour (juce::Colour (0xffffe88a).withAlpha (0.85f)); for (float wy = H - bh - 20; wy < H - 30; wy += 9) for (float wx = x + 4; wx < x + bw - 5; wx += 7) if (k.nextFloat() < 0.35f) g.fillRect (wx, wy, 3.0f, 4.0f); x += bw + (layer == 0 ? 2.0f : 9.0f); } }
            blocks (g, W, H);
            { juce::Graphics::ScopedSaveState s2 (g); const float sc = H / 200.0f * 1.02f; g.addTransform (juce::AffineTransform::scale (sc).translated (cx - 100 * sc, H - 196 * sc + std::sin (t * 2.2f) * 2.0f - sway * 9)); singer (g); }
            if (wreck > 0.3f || (fx > 0 && fx < 9)) { juce::Random q ((int) (t * 14)); for (int i = 0; i < 5; ++i) { const float y = q.nextFloat() * H, h = 2 + q.nextFloat() * 9; g.setColour ((i % 2 == 0 ? cyan : pink).withAlpha (0.42f)); g.fillRect (q.nextFloat() * W * 0.7f, y, W * (0.1f + 0.4f * q.nextFloat()), h); } }
            for (auto& q : sparks) if (q.life > 0) pixel (g, q.kind, cx + q.x, H * 0.72f + q.y, 2.3f, juce::jmin (1.0f, q.life * 2));
            juce::Random pr (31); for (int i = 0; i < 16; ++i) { const float sp = 14 + pr.nextFloat() * 20, x0 = pr.nextFloat() * W, y = std::fmod (pr.nextFloat() * H + t * sp, H + 20) - 10, x = std::fmod (x0 + t * sp * 0.7f + std::sin (t + (float) i) * 12, W + 20) - 10; auto pt = petal (x, y, 4.5f + pr.nextFloat() * 3, t * (0.6f + pr.nextFloat()) + (float) i); g.setColour (juce::Colour (0xffffd2e6)); g.fillPath (pt); g.setColour (pink.withAlpha (0.6f)); g.strokePath (pt, juce::PathStrokeType (0.8f)); }
            hud (g, W, H);
            if (xy) { const auto p = xy(); const float px = 14 + p.x * (W - 28), py = H - 14 - p.y * (H - 28); if (dragging) { g.setColour (juce::Colours::white.withAlpha (0.6f)); g.fillRect (0.0f, py - 0.75f, W, 1.5f); g.fillRect (px - 0.75f, 0.0f, 1.5f, H); } if (dragging || p.x > 0.004f || p.y > 0.004f || isMouseOver()) { auto st = sparkle (px, py, 11 + 2 * std::sin (t * 5), 0.3f); g.setColour (ink); g.strokePath (st, juce::PathStrokeType (3)); g.setColour (juce::Colour (0xffffe14d)); g.fillPath (st); } }
        }
        g.setColour (ink); g.strokePath (clip, juce::PathStrokeType (2.4f));
    }

private:
    struct Spark { float x = 0, y = 0, vx = 0, vy = 0, life = 0; int kind = 0; };
    void drag (const juce::MouseEvent& e) { dragging = true; if (onXY) onXY (juce::jlimit (0.0f, 1.0f, (e.position.x - 14) / ((float) getWidth() - 28)), juce::jlimit (0.0f, 1.0f, ((float) getHeight() - 14 - e.position.y) / ((float) getHeight() - 28)), true); }

    void blocks (juce::Graphics& g, float W, float H)
    {
        const int n = 40; const float bw = W / (float) n; for (int i = 0; i < n; ++i) { const int k = i < n / 2 ? n / 2 - 1 - i : i - n / 2; const float v = rd.bands[juce::jmin (39, k * 2)]; const int c = 1 + (int) (v * 9); for (int j = 0; j < c; ++j) { const float y = H - 9 - (float) j * 9; g.setColour (ink); g.fillRect ((float) i * bw, y - 0.5f, bw, 9.5f); const auto col = j < 3 ? cyan : j < 6 ? violet : pink; g.setColour (col.interpolatedWith (juce::Colours::white, 0.12f)); g.fillRect ((float) i * bw + 1.2f, y + 0.7f, bw - 2.4f, 7.0f); g.setColour (juce::Colours::white.withAlpha (0.5f)); g.fillRect ((float) i * bw + 2.2f, y + 1.6f, bw * 0.4f, 1.6f); } }
    }
    static void pixel (juce::Graphics& g, int kind, float x, float y, float s, float al)
    {
        static const char* const heart[7] = { "0110110", "1221221", "1222221", "1222221", "0122210", "0012100", "0001000" }; static const char* const coin[7] = { "0011100", "0122210", "1223221", "1223221", "1223221", "0122210", "0011100" }; static const char* const star[7] = { "0001000", "0012100", "1122211", "0122210", "0122210", "1210121", "1100011" }; static const char* const note[7] = { "0011111", "0012221", "0012111", "0012100", "0112100", "1222100", "0111000" };
        const char* const* m = kind == 0 ? heart : kind == 1 ? coin : kind == 2 ? star : note; const juce::Colour f = kind == 0 ? pink : kind == 1 ? juce::Colour (0xffffd23c) : kind == 2 ? juce::Colour (0xfffff06a) : cyan;
        for (int j = 0; j < 7; ++j) for (int i = 0; i < 7; ++i) if (const char c = m[j][i]; c != '0') { g.setColour ((c == '1' ? ink : c == '3' ? peach : f).withMultipliedAlpha (al)); g.fillRect (x + ((float) i - 3.5f) * s, y + ((float) j - 3.5f) * s, s + 0.15f, s + 0.15f); }
    }
    static void outlined (juce::Graphics& g, const juce::String& s, float x, float y, float h, juce::Colour c, bool right = false) { juce::GlyphArrangement ga; ga.addLineOfText (display (h), s, 0, 0); juce::Path p; ga.createPath (p); p.applyTransform (juce::AffineTransform::translation (right ? x - p.getBounds().getRight() : x, y)); g.setColour (ink); g.strokePath (p, juce::PathStrokeType (4, juce::PathStrokeType::curved)); g.setColour (c); g.fillPath (p); }
    void hud (juce::Graphics& g, float W, float H)
    {
        outlined (g, juce::String (score % 1000000).paddedLeft ('0', 6), W - 14, 22, 13, juce::Colours::white, true); for (int i = 0; i < 3; ++i) pixel (g, 0, 20 + (float) i * 19, 18 + (rd.hit && i == combo % 3 ? -2.0f : 0.0f), 2.0f, 1);
        if (combo > 2) outlined (g, juce::String (combo) + " COMBO!", W - 14, 44, 15 + 4 * std::max (0.0f, 0.25f - comboAge) * 4, juce::Colour (0xffffe14d), true);
        static const char* const fxNames[] = { "", "CHOP", "ROLL", "REVERSE", "TAPE STOP", "OCT UP", "OCT DOWN", "CRUSH", "MUTE", "COIN!", "JUMP!", "POWER UP!", "LASER!", "BOOM!", "WARP!" }; if (fx > 0 && fx < 15) outlined (g, fxNames[fx], 14, 52, 17, fx >= 9 ? juce::Colour (0xffffe14d) : juce::Colours::white);
        if (messageAge < 6.0f) { const float a = juce::jlimit (0.0f, 1.0f, 6.0f - messageAge); auto m = juce::Rectangle<float> (W * 0.08f, H - 33, W * 0.84f, 23); g.setColour (card.withAlpha (a)); g.fillRoundedRectangle (m, 11); g.setColour (ink.withAlpha (a)); g.drawRoundedRectangle (m, 11, 2); g.setFont (label (13)); g.drawFittedText (message, m.reduced (10, 0).toNearestInt(), juce::Justification::centred, 1, 0.7f); }
    }

    static void shape (juce::Graphics& g, const juce::Path& p, juce::Colour c, float w = 2.4f) { g.setColour (c); g.fillPath (p); g.setColour (ink); g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    // Drawn on a 200 x 200 board. Face centre is about (100, 92).
    void singer (juce::Graphics& g)
    {
        const float t = rd.t, sw = std::sin (t * 1.7f) * 3 + sway * 6, look = xy && dragging ? (xy().x - 0.5f) * 5 : std::sin (t * 0.6f) * 1.2f; const juce::Colour hair (0xffff86bd), hairD (0xffe0559c), hairL (0xffffc6df), skin (0xffffe9dc), skinD (0xffffbfae);
        // long back hair, two tails
        for (int s = -1; s <= 1; s += 2) { auto X = [s] (float x) { return 100 + (float) s * x; }; juce::Path p; const float q = sw * (float) s; p.startNewSubPath (X (34), 58); p.cubicTo (X (70), 40, X (96) + q, 84, X (88) + q, 132); p.cubicTo (X (86) + q, 160, X (102) + q, 178, X (112) + q, 188); p.cubicTo (X (88) + q, 192, X (66), 182, X (60), 160); p.cubicTo (X (54), 138, X (58), 110, X (34), 96); p.closeSubPath(); shape (g, p, hair); juce::Path d; d.startNewSubPath (X (60), 84); d.cubicTo (X (76) + q, 110, X (64) + q, 146, X (86) + q, 180); g.setColour (hairD); g.strokePath (d, juce::PathStrokeType (3.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
        { juce::Path p; p.addEllipse (47, 28, 106, 118); shape (g, p, hairD); }
        // neck, sailor top
        { juce::Path p; p.addRoundedRectangle (90, 128, 20, 28, 6); shape (g, p, skinD); }
        { juce::Path p; p.startNewSubPath (40, 206); p.cubicTo (44, 168, 66, 154, 88, 150); p.lineTo (100, 164); p.lineTo (112, 150); p.cubicTo (134, 154, 156, 168, 160, 206); p.closeSubPath(); shape (g, p, juce::Colours::white); juce::Path c; c.startNewSubPath (86, 148); c.lineTo (100, 174); c.lineTo (114, 148); c.lineTo (138, 158); c.lineTo (118, 186); c.lineTo (100, 180); c.lineTo (82, 186); c.lineTo (62, 158); c.closeSubPath(); shape (g, c, violet); g.setColour (juce::Colours::white); juce::Path ln; ln.startNewSubPath (69, 160); ln.lineTo (84, 181); ln.lineTo (100, 175); ln.lineTo (116, 181); ln.lineTo (131, 160); g.strokePath (ln, juce::PathStrokeType (1.6f));
          juce::Path b; b.addTriangle (100, 178, 80, 168, 82, 194); b.addTriangle (100, 178, 120, 168, 118, 194); shape (g, b, juce::Colour (0xffffd23c)); juce::Path k; k.addEllipse (94.5f, 172.5f, 11, 11); shape (g, k, juce::Colour (0xffffe88a)); }
        // face
        juce::Path f; f.startNewSubPath (58, 82); f.cubicTo (56, 112, 72, 130, 100, 142); f.cubicTo (128, 130, 144, 112, 142, 82); f.cubicTo (142, 50, 58, 50, 58, 82); f.closeSubPath(); shape (g, f, skin);
        { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (f); g.setColour (skinD.withAlpha (0.65f)); juce::Path sh; sh.startNewSubPath (50, 50); sh.lineTo (150, 50); sh.lineTo (150, 80); sh.cubicTo (128, 70, 118, 86, 104, 72); sh.cubicTo (90, 88, 74, 72, 50, 84); sh.closeSubPath(); g.fillPath (sh); }
        // eyes
        const bool shut = blink < 0; const bool happy = mouth > 0.75f && fx == 0;
        for (int s = -1; s <= 1; s += 2)
        {
            const float ex = 100 + (float) s * 21.5f, ey = 96;
            g.setColour (pink.withAlpha (0.42f)); g.fillEllipse (ex + (float) s * 5 - 9, 113, 18, 8); g.setColour (pink.withAlpha (0.8f)); for (int i = -1; i <= 1; ++i) g.drawLine (ex + (float) s * 5 + (float) i * 4.5f + 1.5f, 114.5f, ex + (float) s * 5 + (float) i * 4.5f - 1.5f, 119, 1.3f);
            const juce::PathStrokeType lash (3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); g.setColour (ink);
            if (wreck > 0.6f) { g.drawLine (ex - 9, ey - 8, ex + 9, ey + 8, 4); g.drawLine (ex + 9, ey - 8, ex - 9, ey + 8, 4); continue; }
            if (shut || happy) { juce::Path p; if (happy) { p.startNewSubPath (ex - 11, ey + 5); p.quadraticTo (ex, ey - 13, ex + 11, ey + 5); } else { p.startNewSubPath (ex - 11, ey + 2); p.quadraticTo (ex, ey + 10, ex + 11, ey + 2); } g.strokePath (p, lash); continue; }
            juce::Path white; white.addEllipse (ex - 11, ey - 14, 22, 29); g.setColour (juce::Colours::white); g.fillPath (white);
            { juce::Graphics::ScopedSaveState cs (g); g.reduceClipRegion (white); const float ix = ex + look; juce::ColourGradient ig (juce::Colour (0xff3a1a8c), 0, ey - 13, juce::Colour (0xff36d7ff), 0, ey + 14, false); ig.addColour (0.5, juce::Colour (0xff7a4dff)); g.setGradientFill (ig); g.fillEllipse (ix - 9.5f, ey - 13, 19, 27); g.setColour (juce::Colour (0xff1e0d4a)); g.fillEllipse (ix - 4.5f, ey - 6, 9, 12); g.setColour (juce::Colour (0xffb7f4ff)); g.fillEllipse (ix - 5.5f, ey + 6, 11, 6); g.setColour (juce::Colours::white); g.fillEllipse (ix - 7.5f, ey - 11.5f, 8.5f, 9.5f); g.fillEllipse (ix + 2.5f, ey + 1, 4.4f, 4.8f); g.setColour (ink.withAlpha (0.25f)); g.fillRect (ex - 12, ey - 15, 24.0f, 5.0f); }
            g.setColour (ink); juce::Path up; up.startNewSubPath (ex - (float) s * 10.5f, ey - 7); up.cubicTo (ex - (float) s * 6, ey - 18, ex + (float) s * 8, ey - 18, ex + (float) s * 12, ey - 6); up.lineTo (ex + (float) s * 15.5f, ey - 9.5f); g.strokePath (up, lash); juce::Path lo; lo.startNewSubPath (ex - (float) s * 4, ey + 15.5f); lo.quadraticTo (ex + (float) s * 5, ey + 17, ex + (float) s * 10, ey + 10); g.strokePath (lo, juce::PathStrokeType (1.6f));
        }
        for (int s = -1; s <= 1; s += 2) { juce::Path b; const float ex = 100 + (float) s * 22, up = mouth * 3; b.startNewSubPath (ex - (float) s * 9, 74 - up + wreck * 4); b.quadraticTo (ex + (float) s * 1, 69.5f - up, ex + (float) s * 10, 74 - up - wreck * 5); g.setColour (hairD.darker (0.3f)); g.strokePath (b, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
        g.setColour (skinD.darker (0.25f)); g.fillEllipse (99, 111.5f, 2.6f, 2.0f);
        // mouth follows the level
        if (mouth < 0.09f) { juce::Path m; m.startNewSubPath (92, 122); m.quadraticTo (96, 126.5f, 100, 122.8f); m.quadraticTo (104, 126.5f, 108, 122); g.setColour (ink); g.strokePath (m, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
        else { const float h = 4 + 12 * mouth, w = 8 + 3 * mouth; juce::Path m; m.startNewSubPath (100 - w, 119.5f); m.quadraticTo (100, 117.5f, 100 + w, 119.5f); m.cubicTo (100 + w, 119.5f + h * 1.25f, 100 - w, 119.5f + h * 1.25f, 100 - w, 119.5f); m.closeSubPath(); g.setColour (juce::Colour (0xffa82058)); g.fillPath (m); { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (m); g.setColour (juce::Colour (0xffff8fa8)); g.fillEllipse (100 - w * 0.75f, 119.5f + h * 0.55f, w * 1.5f, h); g.setColour (juce::Colours::white); g.fillRect (100 - w * 0.7f, 117.0f, w * 1.4f, 4.0f); } g.setColour (ink); g.strokePath (m, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved)); }
        // fringe
        juce::Path h; h.startNewSubPath (49, 104); h.cubicTo (40, 58, 62, 22, 102, 22); h.cubicTo (142, 22, 160, 58, 151, 104); h.cubicTo (149, 112, 144, 114, 143, 108); h.cubicTo (145, 92, 141, 80, 132, 68); h.cubicTo (132, 78, 129, 84, 124, 89); h.cubicTo (124, 78, 120, 70, 113, 63); h.cubicTo (112, 76, 107, 85, 98, 92); h.cubicTo (100, 80, 97, 71, 92, 64); h.cubicTo (88, 76, 82, 83, 74, 88); h.cubicTo (76, 80, 75, 74, 73, 69); h.cubicTo (62, 80, 56, 92, 57, 108); h.cubicTo (56, 114, 51, 112, 49, 104); h.closeSubPath(); shape (g, h, hair);
        { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (h); juce::Path band; for (int i = 0; i < 9; ++i) { const float a = -1.05f + (float) i * 0.26f, x = 100 + std::sin (a) * 50, y = 78 - std::cos (a) * 40; band.addTriangle (x - 7, y - 3, x + 7, y - 3, x, y + 9 + (float) (i % 2) * 4); } g.setColour (hairL); g.fillPath (band); g.setColour (hairD.withAlpha (0.7f)); juce::Path st; for (float x : { 66.0f, 84.0f, 118.0f, 136.0f }) { st.startNewSubPath (100 + (x - 100) * 0.5f, 28); st.quadraticTo (x, 40, x + (x < 100 ? -3.0f : 3.0f), 62); } g.strokePath (st, juce::PathStrokeType (1.6f)); }
        { juce::Path a; a.startNewSubPath (98, 24); a.cubicTo (90, 6, 106, 0, 120, 6 + sw * 0.4f); a.cubicTo (108, 6, 104, 14, 106, 24); a.closeSubPath(); shape (g, a, hair); }
        // headphones and flower
        { juce::Path a; a.addCentredArc (100, 82, 57, 62, 0, -1.48f, 1.48f, true); g.setColour (ink); g.strokePath (a, juce::PathStrokeType (9.4f)); g.setColour (juce::Colours::white); g.strokePath (a, juce::PathStrokeType (5)); g.setColour (cyan); juce::Path a2; a2.addCentredArc (100, 82, 57, 62, 0, -0.5f, 0.5f, true); g.strokePath (a2, juce::PathStrokeType (5)); }
        for (int s = -1; s <= 1; s += 2) { const float x = 100 + (float) s * 57, puls = rd.level * 3; juce::Path e; e.addRoundedRectangle (x - 10 - puls * 0.5f, 74 - puls, 20 + puls, 34 + puls * 2, 9); shape (g, e, cyan); juce::Path in; in.addRoundedRectangle (x - 4.5f, 81, 9, 20, 4.5f); shape (g, in, juce::Colours::white, 1.8f); }
        { auto fl = blossom (138, 40, 17, std::sin (t) * 0.15f); shape (g, fl, juce::Colours::white, 2.2f); g.setColour (juce::Colour (0xffffb7d5)); g.fillPath (blossom (138, 40, 10, std::sin (t) * 0.15f)); g.setColour (juce::Colour (0xffffd23c)); g.fillEllipse (133.5f, 35.5f, 9, 9); g.setColour (ink); g.drawEllipse (133.5f, 35.5f, 9, 9, 1.5f); }
    }

    ScopeReader rd; Spark sparks[24]; juce::Random rng { 7 }; float sway = 0, mouth = 0, blink = 2, comboAge = 9; int combo = 0, score = 0, fx = 0; bool dragging = false;
};
} // namespace ui
