#pragma once
#include "Widgets.h"

namespace ui
{
class Visualiser : public juce::Component
{
public:
    explicit Visualiser (HyperBloomProcessor& p) : proc (p), fft (11) { setInterceptsMouseClicks (false, false); setOpaque (false); for (auto& s : stars) s = { rng.nextFloat(), rng.nextFloat(), 0.4f + rng.nextFloat() }; }
    juce::String message; float messageAge = 99; juce::Colour accent = pink;

    void say (const juce::String& m) { message = m; messageAge = 0; }

    void tick (float dt)
    {
        t += dt; messageAge += dt;
        const int n = HyperBloomProcessor::kVisSize, w = proc.visPos.load (std::memory_order_acquire); std::array<float, 4096> f {};
        float pk = 0;
        for (int i = 0; i < 2048; ++i) { const float v = proc.vis[(w - 2048 + i) & (n - 1)].load (std::memory_order_relaxed); f[(size_t) i] = v * (0.5f - 0.5f * std::cos (hc::kTau * (float) i / 2047.0f)); if (i >= 1536) wave[i - 1536] = v; pk = juce::jmax (pk, std::abs (v)); }
        fft.performFrequencyOnlyForwardTransform (f.data());
        const float sr = (float) juce::jmax (8000.0, proc.getSampleRate());
        for (int b = 0; b < kBands; ++b)
        {
            const float lo = 45.0f * std::pow (300.0f, (float) b / kBands), hi = 45.0f * std::pow (300.0f, (float) (b + 1) / kBands); int i0 = juce::jlimit (1, 1022, (int) (lo * 2048 / sr)), i1 = juce::jlimit (i0 + 1, 1023, (int) (hi * 2048 / sr) + 1);
            float m = 0; for (int i = i0; i < i1; ++i) m = juce::jmax (m, f[(size_t) i]);
            const float v = juce::jlimit (0.0f, 1.0f, (hc::gainToDb (m / 512.0f) + 62.0f + 9.0f * (float) b / kBands) / 58.0f); bands[b] = v > bands[b] ? hc::lerp (bands[b], v, 0.7f) : bands[b] * 0.86f;
        }
        const bool hit = pk > level * 1.35f + 0.05f; level = pk > level ? hc::lerp (level, pk, 0.6f) : level * 0.93f;
        if (hit) for (auto& s : sparks) if (s.life <= 0 && rng.nextFloat() < 0.5f) { const float a = rng.nextFloat() * hc::kTau, sp = 60 + rng.nextFloat() * 170; s = { 0, 0, std::cos (a) * sp * 1.5f, std::sin (a) * sp, 1.0f, 3 + rng.nextFloat() * 7, rng.nextInt (3) }; }
        for (auto& s : sparks) if (s.life > 0) { s.x += s.vx * dt; s.y += s.vy * dt; s.life -= dt * 1.3f; }
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat(); juce::Path clip; clip.addRoundedRectangle (r.reduced (1), 13); g.reduceClipRegion (clip);
        const float W = r.getWidth(), H = r.getHeight(), cx = W * 0.5f, cy = H * 0.47f, hz = H * 0.66f;
        juce::ColourGradient sky (juce::Colour (0xff0a0618), 0, 0, juce::Colour (0xff3a0f4e), 0, hz, false); sky.addColour (0.6, juce::Colour (0xff1b0b38)); g.setGradientFill (sky); g.fillRect (0.0f, 0.0f, W, hz);
        for (auto& s : stars) { const float tw = 0.35f + 0.65f * std::abs (std::sin (t * s.z + s.x * 40)); g.setColour (juce::Colours::white.withAlpha (0.5f * tw)); const float q = 0.7f + s.z; g.fillEllipse (s.x * W, s.y * hz, q, q); }
        // grid floor
        g.setGradientFill ({ juce::Colour (0xff2a0a40), 0, hz, juce::Colour (0xff07040f), 0, H, false }); g.fillRect (0.0f, hz, W, H - hz);
        g.setColour (pink.withAlpha (0.38f)); for (int i = -14; i <= 14; ++i) g.drawLine (cx + (float) i * 16, hz, cx + (float) i * 95, H, 1.0f);
        const double beat = proc.uiBeats.load(); const float scroll = (float) (beat - std::floor (beat)); for (int i = 0; i < 9; ++i) { const float z = ((float) i + scroll) / 9.0f, y = hz + (H - hz) * z * z; g.setColour (cyan.withAlpha (0.10f + 0.4f * z)); g.drawLine (0, y, W, y, 1.0f); }
        g.setGradientFill ({ accent.withAlpha (0.35f + 0.4f * level), cx, hz, accent.withAlpha (0.0f), cx + W * 0.5f, hz, true }); g.fillEllipse (cx - W * 0.5f, hz - 10, W, 20);

        // spectrum halo
        const float R = H * 0.235f * (1.0f + 0.10f * level);
        g.setGradientFill ({ accent.withAlpha (0.20f + 0.35f * level), cx, cy, accent.withAlpha (0.0f), cx + R * 2.6f, cy, true }); g.fillEllipse (cx - R * 2.6f, cy - R * 2.6f, R * 5.2f, R * 5.2f);
        for (int side = -1; side <= 1; side += 2)
            for (int b = 0; b < kBands; ++b)
            {
                const float a = ((float) b + 0.5f) / kBands * hc::kPi, sn = std::sin (a) * (float) side, cs = std::cos (a), r0 = R * 1.24f, r1 = r0 + 2.5f + bands[b] * H * 0.25f;
                const auto c = cyan.interpolatedWith (violet, juce::jlimit (0.0f, 1.0f, (float) b / kBands * 2)).interpolatedWith (pink, juce::jlimit (0.0f, 1.0f, (float) b / kBands * 2 - 1));
                g.setColour (c.withAlpha (0.18f)); g.drawLine (cx + sn * r0, cy + cs * r0, cx + sn * r1, cy + cs * r1, 7.0f); g.setColour (c.interpolatedWith (juce::Colours::white, bands[b] * 0.4f)); g.drawLine (cx + sn * r0, cy + cs * r0, cx + sn * r1, cy + cs * r1, 2.6f);
            }

        // waveform ring, split into colour channels
        auto ring = [&] (float dx, float gain) { juce::Path p; for (int i = 0; i <= 256; ++i) { const float u = (float) i / 256.0f, win = juce::jmin (1.0f, juce::jmin (u, 1 - u) * 10), a = u * hc::kTau - hc::kPi, v = juce::jlimit (-1.0f, 1.0f, wave[juce::jmin (511, i * 2)]) * win, idle = 0.02f * std::sin (a * 5 + t * 2.2f), q = R * (1.0f + (v * 0.42f + idle) * gain); i == 0 ? p.startNewSubPath (cx + dx + std::sin (a) * q, cy + std::cos (a) * q) : p.lineTo (cx + dx + std::sin (a) * q, cy + std::cos (a) * q); } return p; };
        const float split = 2.0f + 7.0f * level;
        g.setColour (juce::Colour (0xff0a0618).withAlpha (0.78f)); g.fillPath (ring (0, 1));
        g.setColour (pink.withAlpha (0.75f)); g.strokePath (ring (-split, 1.1f), juce::PathStrokeType (2.2f)); g.setColour (cyan.withAlpha (0.75f)); g.strokePath (ring (split, 1.1f), juce::PathStrokeType (2.2f));
        const auto main = ring (0, 1); g.setColour (juce::Colours::white.withAlpha (0.18f)); g.strokePath (main, juce::PathStrokeType (7)); g.setColour (juce::Colours::white); g.strokePath (main, juce::PathStrokeType (1.8f));

        // liquid chrome star
        const float sr = R * (0.60f + 0.34f * level); auto star = sparkle (cx, cy, sr, 0.17f); star.applyTransform (juce::AffineTransform::rotation (std::sin (t * 0.5f) * 0.14f, cx, cy));
        g.setColour (accent.withAlpha (0.35f)); g.strokePath (star, juce::PathStrokeType (8, juce::PathStrokeType::curved)); g.setGradientFill (chrome ({ cx - sr, cy - sr, sr * 2, sr * 2 }, accent)); g.fillPath (star); g.setColour (juce::Colours::white.withAlpha (0.9f)); g.strokePath (star, juce::PathStrokeType (1.1f));
        for (auto& s : sparks) if (s.life > 0) { g.setColour ((s.c == 0 ? pink : s.c == 1 ? cyan : juce::Colours::white).withAlpha (juce::jmin (1.0f, s.life * 1.4f))); g.fillPath (sparkle (cx + s.x, cy + s.y, s.r * s.life + 1)); }

        g.setGradientFill ({ juce::Colours::white.withAlpha (0.10f), 0, 0, juce::Colours::white.withAlpha (0.0f), 0, H * 0.32f, false }); g.fillEllipse (-W * 0.1f, -H * 0.45f, W * 1.2f, H * 0.75f);
        if (messageAge < 7.0f) { const float a = juce::jlimit (0.0f, 1.0f, 7.0f - messageAge); g.setFont (label (13)); auto m = juce::Rectangle<float> (12, H - 25, W - 24, 18); g.setColour (juce::Colour (0xff07040f).withAlpha (0.72f * a)); g.fillRoundedRectangle (m, 9); g.setColour (ink.withAlpha (a)); g.drawFittedText (message, m.reduced (8, 0).toNearestInt(), juce::Justification::centred, 1, 0.75f); }
        g.setColour (accent.withAlpha (0.6f)); g.drawRoundedRectangle (r.reduced (1.2f), 13, 1.4f);
    }
private:
    static constexpr int kBands = 40; struct Spark { float x = 0, y = 0, vx = 0, vy = 0, life = 0, r = 0; int c = 0; }; struct Star { float x, y, z; };
    HyperBloomProcessor& proc; juce::dsp::FFT fft; float wave[512] = {}, bands[kBands] = {}, level = 0, t = 0; Spark sparks[26]; Star stars[70]; juce::Random rng { 7 };
};
} // namespace ui
