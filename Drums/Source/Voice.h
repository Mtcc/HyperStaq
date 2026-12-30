#pragma once
#include "Params.h"

namespace db
{
using hc::kTau; using hc::kPi; using hc::clamp01; using hc::lerp;

// One drum, made from scratch on every hit. No samples.
struct Voice
{
    double fs = 48000; float dt = 1 / 48000.0f, t = 9, ph[6] = {}, env[6] = {}, s1[3] = {}, s2[3] = {}, vel = 0, f0 = 100, tau = 0.2f, tone = 0.5f, snap = 0.5f, drive = 0, dg = 1, tail = 0, tailK = 0.99f, last = 0, lfsr = 0, burst = 0; int model = 0, frame = -1; uint32_t rng = 1, reg = 0x7fff; bool on = false; hc::DcBlock dc; float g[3] = {}, k[3] = {}, life = 1, choke = 1, chokeK = 1;

    void prepare (double rate) { fs = rate; dt = (float) (1.0 / fs); on = false; tail = last = 0; t = 9; tailK = std::exp (-1.0f / (float) (fs * 0.0012)); dc.prepare (fs); }
    float noise() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float) (int32_t) rng * (1.0f / 2147483648.0f); }
    void filt (int i, float hz, float q) { g[i] = std::tan (kPi * juce::jlimit (20.0f, (float) fs * 0.45f, hz) * dt); k[i] = 1 / q; }
    struct Tap { float lp, bp, hp; };
    Tap run (int i, float x) { const float a1 = 1 / (1 + g[i] * (g[i] + k[i])), v3 = x - s2[i], v1 = a1 * (s1[i] + g[i] * v3), v2 = s2[i] + g[i] * v1; s1[i] = 2 * v1 - s1[i]; s2[i] = 2 * v2 - s2[i]; return { v2, v1 * k[i], x - k[i] * v1 - v2 }; }
    float sine (int i, float hz) { ph[i] += hz * dt; ph[i] -= std::floor (ph[i]); return std::sin (kTau * ph[i]); }
    static float blep (float p, float d) { if (p < d) { p /= d; return p + p - p * p - 1; } if (p > 1 - d) { p = (p - 1) / d; return p * p + p + p + 1; } return 0; }
    float square (int i, float hz, float w = 0.5f) { const float d = std::min (0.4f, hz * dt), p = ph[i]; float q = p + 1 - w; q -= std::floor (q); const float y = (p < w ? 1.0f : -1.0f) + blep (p, d) - blep (q, d) - (2 * w - 1); ph[i] += d; if (ph[i] >= 1) ph[i] -= 1; return y; }
    static float ex (float t, float tc) { return std::exp (-t / tc); }

    void hit (const Pad& p, float velocity, float semis, float punch, uint32_t seed)
    {
        tail += last; t = 0; on = true; model = (int) p.model; vel = velocity; tone = p.tone; snap = clamp01 (p.snap + punch * 0.35f); drive = clamp01 (p.drive + punch * 0.12f); dg = 1 + 11 * drive * drive + 2 * drive; rng = 0x2545f491u ^ (seed * 2654435761u); if (rng == 0) rng = 1; reg = 0x7fff; frame = -1; burst = 0; lfsr = 0; choke = chokeK = 1;
        for (auto& q : ph) q = 0; for (auto& q : s1) q = 0; for (auto& q : s2) q = 0; for (auto& q : env) q = 0; const float tr = std::exp2 ((p.tune + semis) / 12); auto dec = [&] (float lo, float hi) { return lo * std::pow (hi / lo, p.decay) * (0.75f + 0.25f * vel); };
       #if BOTANICA
        switch (model)
        {
            case 0: f0 = 58 * tr; tau = dec (0.07f, 0.9f); filt (0, 700 + 2600 * tone, 0.8f); break;                          // log
            case 1: f0 = 98 * tr; tau = dec (0.06f, 0.8f); filt (0, 900 + 3000 * tone, 0.9f); break;                          // hide
            case 2: f0 = 1900 * tr; tau = dec (0.006f, 0.08f); filt (0, f0, 3 + 5 * tone); filt (1, f0 * 0.42f, 5); break;       // twig
            case 3: f0 = (4200 + 4200 * tone) * tr; tau = dec (0.02f, 0.35f); filt (0, f0, 1.6f); break;                       // shaker
            case 4: f0 = (1800 + 5000 * tone) * tr; tau = dec (0.05f, 0.9f); filt (0, f0, 0.7f); break;                        // leaves
            case 5: f0 = 176 * tr; tau = dec (0.04f, 0.5f); filt (0, f0 * 5, 2); break;                                      // gourd
            case 6: f0 = (430 + 500 * tone) * tr; tau = dec (0.02f, 0.25f); break;                                           // drop
            case 7: f0 = (820 + 900 * tone) * tr; tau = dec (0.012f, 0.22f); break;                                          // stone
            case 8: f0 = (1900 + 2600 * tone) * tr; tau = dec (0.05f, 0.7f); filt (0, f0, 4); filt (1, f0 * 1.62f, 5); break;    // husk
            default: f0 = 262 * tr; tau = dec (0.3f, 4.5f); break;                                                          // bowl
        }
        life = tau * (model == 4 || model == 8 ? 8 : 9) + 0.12f;
       #else
        switch (model)
        {
            case 0: f0 = 47 * tr; tau = dec (0.07f, 1.1f); break;                                                           // kick
            case 1: f0 = 182 * tr; tau = dec (0.04f, 0.45f); filt (0, 1400 + 3600 * tone, 0.7f); break;                        // snare
            case 2: f0 = (900 + 900 * tone) * tr; tau = dec (0.04f, 0.5f); filt (0, f0, 1.5f); filt (1, 600, 0.7f); break;        // clap
            case 3: f0 = 205 * tr; tau = dec (0.012f, 0.35f); filt (0, 6500 + 2500 * tone, 0.8f); filt (1, 9500, 1.2f); break;      // hat
            case 4: f0 = 176 * tr; tau = dec (0.12f, 2.6f); filt (0, 3600 + 3400 * tone, 0.7f); filt (1, 6800, 0.9f); break;         // cymbal
            case 5: f0 = 112 * tr; tau = dec (0.06f, 0.8f); break;                                                          // tom
            case 6: f0 = 130 * tr; tau = dec (0.04f, 0.6f); break;                                                          // zap
            case 7: f0 = 440 * tr; tau = dec (0.05f, 0.7f); break;                                                          // chip
            case 8: f0 = 7000 * tr; tau = dec (0.06f, 0.9f); break;                                                         // boom
            default: f0 = 540 * tr; tau = dec (0.03f, 0.5f); filt (0, 1100 * tr + 1500 * tone, 1.3f); break;                   // cowbell
        }
        life = tau * 9 + 0.12f;
       #endif
    }
    void cut() { if (on) chokeK = std::exp (-1.0f / (float) (fs * 0.006)); }
    bool active() const { return on || std::abs (tail) > 1.0e-5f; }

    float next()
    {
        float y = 0;
        if (on)
        {
            y = body(); if (drive > 0.001f) y = std::tanh (y * dg) * (0.55f + 0.45f / std::sqrt (dg)); y = dc.process (y) * vel * choke; choke *= chokeK; t += dt; const float fade = clamp01 ((life - t) * 60); y *= fade; if (t >= life || choke < 1.0e-4f) { on = false; y = 0; }
        }
        last = y; if (tail != 0) { y += tail; tail *= tailK; if (std::abs (tail) < 1.0e-6f) tail = 0; } return y;            // carries the old hit's level so retriggers never click
    }

private:
   #if ! BOTANICA
    float metal (float f) { static constexpr float r[6] = { 2, 3, 4.16f, 5.43f, 6.79f, 8.21f }; float y = 0; for (int i = 0; i < 6; ++i) y += square (i, f * r[i]); return y * 0.24f; }
    float body()
    {
        switch (model)
        {
            case 0: { const float f = f0 * (1 + (2 + 8 * snap) * ex (t, 0.011f) + 1.1f * ex (t, 0.045f)); float y = sine (0, f) * ex (t, tau) * std::min (1.0f, t * 1500 + 0.2f); const float w = 1 + 3.5f * tone * tone; y = std::tanh (y * w * 1.2f) / std::tanh (w * 1.2f); return (y + noise() * 0.4f * snap * ex (t, 0.0016f)) * 1.0f; }
            case 1: { const float b = sine (0, f0 * (1 + 0.6f * ex (t, 0.012f))) * ex (t, tau * 0.55f) + 0.55f * sine (1, f0 * 1.79f) * ex (t, tau * 0.32f), n = run (0, noise()).hp * ex (t, tau) * (0.5f + 1.1f * snap); return b * (1.0f - 0.55f * tone) * 0.9f + n * 0.75f; }
            case 2: { float e = 0; for (int i = 0; i < 4; ++i) { const float u = t - 0.0105f * (float) i * (1.3f - 0.5f * snap); if (u >= 0) e = std::max (e, ex (u, i == 3 ? tau : 0.0042f)); } const auto a = run (0, noise()); return run (1, a.bp + a.lp * 0.12f).hp * e * 2.6f; }
            case 3: case 4: { const float m = lerp (metal (f0), noise() * 0.8f, 0.25f + 0.5f * (1 - tone)), e = ex (t, tau) + (model == 3 ? 0.9f : 0.45f) * snap * ex (t, model == 3 ? 0.004f : 0.02f), x = run (0, m).hp; return (x * 0.8f + run (1, x).bp * 0.8f) * e * (model == 3 ? 1.15f : 0.8f); }
            case 5: { const float f = f0 * (1 + 0.9f * snap * ex (t, 0.03f) + 0.12f * ex (t, 0.18f)); return (sine (0, f) + 0.35f * tone * sine (1, f * 1.5f) * ex (t, tau * 0.4f)) * ex (t, tau) * 0.95f + noise() * 0.12f * snap * ex (t, 0.004f); }
            case 6: { const float f = std::min (f0 * std::exp2 ((3 + 3.5f * snap) * ex (t, tau * 0.28f)), 14000.0f); return lerp (sine (0, f), 0.6f * square (1, f, 0.3f), tone) * ex (t, tau) * 0.8f; }
            case 7: { const int fr = (int) (t * 60); if (fr != frame) { frame = fr; static constexpr float up[4] = { 0, 7, 12, 19 }; burst = std::exp2 (up[std::min (3, (int) ((float) fr * (0.15f + 0.6f * snap)))] / 12); env[0] = std::floor (ex (t, tau) * 15 + 0.5f) / 15; } return square (0, std::min (f0 * burst, 12000.0f), tone < 0.33f ? 0.5f : tone < 0.66f ? 0.25f : 0.125f) * env[0] * 0.5f; }
            case 8: { const int fr = (int) (t * 60); if (fr != frame) { frame = fr; burst = f0 * std::pow (0.80f + 0.16f * (1 - snap), (float) fr) + 180; env[0] = std::floor (ex (t, tau) * 15 + 0.5f) / 15; } ph[0] += burst * dt; const bool shortLoop = tone > 0.7f; while (ph[0] >= 1) { ph[0] -= 1; const uint32_t b = (reg ^ (reg >> (shortLoop ? 6 : 1))) & 1u; reg = (reg >> 1) | (b << 14); } lfsr += (((reg & 1u) != 0 ? 1.0f : -1.0f) - lfsr) * 0.6f; return lfsr * env[0] * 0.7f; }
            default: { const float x = square (0, f0) + square (1, f0 * 1.482f); return run (0, x).bp * (ex (t, tau) * 0.75f + 0.9f * snap * ex (t, 0.012f)) * 0.95f; }
        }
    }
   #else
    float modes (const float* r, const float* d, const float* a, int n) { float y = 0; for (int i = 0; i < n; ++i) if (f0 * r[i] < fs * 0.42) y += sine (i, f0 * r[i]) * a[i] * ex (t, tau * d[i]); return y; }
    float body()
    {
        switch (model)
        {
            case 0: { static constexpr float r[3] = { 1, 2.41f, 4.1f }, d[3] = { 1, 0.28f, 0.12f }; const float a[3] = { 1, 0.35f * tone + 0.1f, 0.3f * tone }; const float keep = f0; f0 *= 1 + 0.7f * snap * ex (t, 0.014f); const float y = modes (r, d, a, 3); f0 = keep; return y * std::min (1.0f, t * 700) * 1.0f + run (0, noise()).lp * snap * 0.9f * ex (t, 0.006f); }
            case 1: { static constexpr float r[5] = { 1, 1.593f, 2.135f, 2.295f, 2.653f }, d[5] = { 1, 0.6f, 0.42f, 0.38f, 0.3f }; const float a[5] = { 0.75f, 0.42f, 0.25f * tone + 0.08f, 0.22f, 0.22f * tone }; const float keep = f0; f0 *= 1 + 0.14f * ex (t, 0.05f); const float y = modes (r, d, a, 5); f0 = keep; return y * 0.85f + run (0, noise()).bp * snap * 1.3f * ex (t, 0.012f); }
            case 2: { if (t < 0.02f + 0.05f * snap && noise() * 0.5f + 0.5f < (260 + 900 * snap) * dt) burst = 0.5f + 0.5f * std::abs (noise()); if (t < dt * 1.5f) burst = 1; burst *= 1 - 900 * dt; const float x = noise() * burst; return (run (0, x).bp * 3.2f + run (1, x).bp * 2.2f) * std::min (1.0f, 0.35f + ex (t, tau * 3)) * 1.6f; }
            case 3: { const float a = std::min (1.0f, t / (0.004f + 0.03f * (1 - snap))), e = a * ex (std::max (0.0f, t - 0.012f), tau); if (noise() * 0.5f + 0.5f < 5200 * dt) burst = noise(); burst *= 1 - 2600 * dt; return run (0, burst + 0.25f * noise()).bp * e * 3.4f; }
            case 4: { const float a = std::min (1.0f, t / (0.01f + 0.09f * (1 - snap))); if (noise() * 0.5f + 0.5f < 90 * dt) burst = 1; burst *= 1 - 60 * dt; const auto x = run (0, noise()); return (x.bp + 0.2f * x.hp) * a * ex (t, tau) * (0.55f + 0.7f * burst) * 1.1f; }
            case 5: { static constexpr float r[3] = { 1, 2.756f, 5.1f }, d[3] = { 1, 0.35f, 0.15f }; const float a[3] = { 0.9f, 0.4f * tone, 0.25f * tone }; return modes (r, d, a, 3) + run (0, noise()).bp * snap * 0.8f * ex (t, 0.008f); }
            case 6: { const float f = f0 * (1 + (0.6f + 2.2f * snap) * std::min (1.0f, t / (tau * 2.2f))); return sine (0, std::min (f, 9000.0f)) * ex (t, tau) * std::min (1.0f, t * 1200) + 0.25f * sine (1, f0 * 0.48f) * ex (t, 0.008f); }
            case 7: { static constexpr float r[3] = { 1, 2.32f, 4.25f }, d[3] = { 1, 0.6f, 0.3f }; const float a[3] = { 0.7f, 0.4f, 0.3f * snap }; return modes (r, d, a, 3) + noise() * 0.5f * snap * ex (t, 0.0012f); }
            case 8: { if (noise() * 0.5f + 0.5f < (50 + 240 * snap) * dt * (0.3f + ex (t, tau))) burst = 0.4f + 0.6f * std::abs (noise()); if (t < dt * 1.5f) burst = 1; burst *= 1 - 700 * dt; const float x = noise() * burst; return (run (0, x).bp + 0.7f * run (1, x).bp) * 3.4f * ex (t, tau); }
            default: { static constexpr float r[6] = { 1, 1.004f, 2.32f, 2.327f, 4.25f, 6.63f }, d[6] = { 1, 0.95f, 0.55f, 0.5f, 0.28f, 0.14f }; const float a[6] = { 0.42f, 0.38f, 0.30f * tone + 0.06f, 0.24f * tone, 0.2f * tone, 0.16f * snap }; return modes (r, d, a, 6) * std::min (1.0f, t * (90 + 1500 * snap)); }
        }
    }
   #endif
};
} // namespace db
