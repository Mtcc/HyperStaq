#pragma once
#include <JuceHeader.h>
#include <cmath>
#include <cstdint>
#include <vector>

namespace hc
{
constexpr float kPi  = 3.14159265358979f;
constexpr float kTau = 6.28318530717959f;

inline float dbToGain (float db)          { return std::pow (10.0f, db * 0.05f); }
inline float gainToDb (float g)           { return 20.0f * std::log10 (std::max (g, 1.0e-7f)); }
inline float lerp (float a, float b, float t) { return a + (b - a) * t; }
inline float clamp01 (float x)            { return juce::jlimit (0.0f, 1.0f, x); }
inline float smoothstep (float t)         { t = clamp01 (t); return t * t * (3.0f - 2.0f * t); }

// Stateless hash -> 0..1. Song-position driven randomness uses this so that a
// bounce always matches what was heard during playback.
inline float hash01 (int64_t a, int b)
{
    uint64_t x = (uint64_t) a * 0x9E3779B97F4A7C15ull + (uint64_t) (uint32_t) b * 0xC2B2AE3D27D4EB4Full + 0x165667B19E3779F9ull;
    x ^= x >> 30; x *= 0xBF58476D1CE4E5B9ull;
    x ^= x >> 27; x *= 0x94D049BB133111EBull;
    x ^= x >> 31;
    return (float) ((double) (x >> 11) * (1.0 / 9007199254740992.0));
}

// One-pole parameter smoother
struct Smooth
{
    float v = 0.0f, target = 0.0f, k = 1.0f;
    void prepare (double fs, float ms)  { k = 1.0f - std::exp (-1.0f / (float) (fs * ms * 0.001)); }
    void snap (float x)                 { v = target = x; }
    void set (float x)                  { target = x; }
    float next()
    {
        v += (target - v) * k;
        if (std::abs (target - v) < 1.0e-6f) v = target;
        return v;
    }
    bool isZero() const { return v == 0.0f && target == 0.0f; }
};

// Power-of-two ring buffer with cubic interpolation
struct Ring
{
    std::vector<float> d;
    int mask = 0, w = 0;

    void prepare (int minSize)
    {
        int n = 16;
        while (n < minSize) n <<= 1;
        d.assign ((size_t) n, 0.0f);
        mask = n - 1; w = 0;
    }
    void clear()              { std::fill (d.begin(), d.end(), 0.0f); }
    void push (float x)       { d[(size_t) w] = x; w = (w + 1) & mask; }
    int  size() const         { return mask + 1; }

    // delay 0 == most recently pushed sample
    float tap (int delay) const { return d[(size_t) ((w - 1 - delay) & mask)]; }
    float tapFrac (float delay) const
    {
        delay = juce::jlimit (1.0f, (float) (mask - 3), delay);
        const int   i = (int) delay;
        const float f = delay - (float) i;
        return cubic (tap (i - 1), tap (i), tap (i + 1), tap (i + 2), f);
    }
    float at (int64_t absIndex) const { return d[(size_t) (absIndex & mask)]; }
    float atFrac (double pos) const
    {
        const auto  i = (int64_t) std::floor (pos);
        const float f = (float) (pos - (double) i);
        if (f == 0.0f) return at (i);
        return cubic (at (i - 1), at (i), at (i + 1), at (i + 2), f);
    }
    static float cubic (float a, float b, float c, float e, float t)
    {
        const float c1 = 0.5f * (c - a);
        const float c2 = a - 2.5f * b + 2.0f * c - 0.5f * e;
        const float c3 = 0.5f * (e - a) + 1.5f * (b - c);
        return ((c3 * t + c2) * t + c1) * t + b;
    }
};

struct DcBlock
{
    float x1 = 0, y1 = 0, r = 0.9985f;
    void prepare (double fs) { r = 1.0f - (float) (kTau * 8.0 / fs); x1 = y1 = 0; }
    float process (float x)  { const float y = x - x1 + r * y1; x1 = x; y1 = y; return y; }
};

struct OnePole
{
    float z = 0, k = 1;
    void setCutoff (double fs, float hz) { k = 1.0f - std::exp (-kTau * std::min (hz, (float) fs * 0.49f) / (float) fs); }
    float lp (float x) { z += (x - z) * k; return z; }
    float hp (float x) { return x - lp (x); }
};

// Topology-preserving SVF: stays stable under fast cutoff modulation
struct Svf
{
    float s1 = 0, s2 = 0, a1 = 0, a2 = 0, a3 = 0, k = 1;
    void reset() { s1 = s2 = 0; }
    void set (double fs, float hz, float q)
    {
        const float g = std::tan (kPi * juce::jlimit (10.0f, (float) fs * 0.47f, hz) / (float) fs);
        k = 1.0f / q; a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    void tick (float x, float& lp, float& hp)
    {
        const float v3 = x - s2;
        const float v1 = a1 * s1 + a2 * v3;
        const float v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2.0f * v1 - s1; s2 = 2.0f * v2 - s2;
        lp = v2; hp = x - k * v1 - v2;
    }
};

// Two crossfading read heads = constant pitch offset, used by HYPER and HALO
struct TwoHead
{
    float ph = 0;
    float process (const Ring& r, float ratio, float windowSamples, float base)
    {
        ph += (1.0f - ratio) / windowSamples;
        ph -= std::floor (ph);
        const float p2 = ph >= 0.5f ? ph - 0.5f : ph + 0.5f;
        const float w1 = std::sin (kPi * ph);
        const float g1 = w1 * w1;
        return r.tapFrac (base + ph * windowSamples) * g1
             + r.tapFrac (base + p2 * windowSamples) * (1.0f - g1);
    }
};
} // namespace hc
