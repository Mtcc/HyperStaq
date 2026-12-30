#pragma once
#include "../Source/dsp/Util.h"
#include <atomic>

// Audio to screen, lock free. Every plugin with a scene inherits this.
struct Scope
{
    static constexpr int kVisSize = 4096;
    std::atomic<float> vis[kVisSize] = {}, peak[2] = {}; std::atomic<int> visPos { 0 }; std::atomic<double> uiBeats { 0 };
    std::atomic<int> uiHits { 0 }, uiFx { 0 };        // notes started so far, step effect playing now
    // Returns false if the audio went bad
    bool feed (const float* L, const float* R, int n)
    {
        float pk[2] = {}; int w = visPos.load (std::memory_order_relaxed);
        for (int i = 0; i < n; ++i) { if (! std::isfinite (L[i]) || ! std::isfinite (R[i])) return false; pk[0] = std::max (pk[0], std::abs (L[i])); pk[1] = std::max (pk[1], std::abs (R[i])); vis[w].store (0.5f * (L[i] + R[i]), std::memory_order_relaxed); w = (w + 1) & (kVisSize - 1); }
        visPos.store (w, std::memory_order_release); for (int c = 0; c < 2; ++c) peak[c].store (std::max (peak[c].load (std::memory_order_relaxed) * 0.9f, pk[c]), std::memory_order_relaxed);
        return true;
    }
};

// Turns the scope into smooth levels for drawing
struct ScopeReader
{
    static constexpr int kBands = 40; juce::dsp::FFT fft { 11 }; float wave[512] = {}, bands[kBands] = {}, level = 0, t = 0; bool hit = false; int hits = -1, newHits = 0;
    void tick (Scope& s, double rate, float dt)
    {
        t += dt; const int n = Scope::kVisSize, w = s.visPos.load (std::memory_order_acquire); std::array<float, 4096> f {}; float pk = 0;
        for (int i = 0; i < 2048; ++i) { const float v = s.vis[(w - 2048 + i) & (n - 1)].load (std::memory_order_relaxed); f[(size_t) i] = v * (0.5f - 0.5f * std::cos (hc::kTau * (float) i / 2047.0f)); if (i >= 1536) wave[i - 1536] = v; pk = juce::jmax (pk, std::abs (v)); }
        fft.performFrequencyOnlyForwardTransform (f.data()); const float sr = (float) juce::jmax (8000.0, rate);
        for (int b = 0; b < kBands; ++b)
        {
            const float lo = 45.0f * std::pow (300.0f, (float) b / kBands), hi = 45.0f * std::pow (300.0f, (float) (b + 1) / kBands); const int i0 = juce::jlimit (1, 1022, (int) (lo * 2048 / sr)), i1 = juce::jlimit (i0 + 1, 1023, (int) (hi * 2048 / sr) + 1);
            float m = 0; for (int i = i0; i < i1; ++i) m = juce::jmax (m, f[(size_t) i]);
            const float v = juce::jlimit (0.0f, 1.0f, (hc::gainToDb (m / 512.0f) + 62.0f + 9.0f * (float) b / kBands) / 58.0f); bands[b] = v > bands[b] ? hc::lerp (bands[b], v, 0.7f) : bands[b] * 0.86f;
        }
        hit = pk > level * 1.35f + 0.05f; level = pk > level ? hc::lerp (level, pk, 0.6f) : level * 0.93f;
        const int h = s.uiHits.load(); newHits = hits < 0 ? 0 : h - hits; hits = h;
    }
};
