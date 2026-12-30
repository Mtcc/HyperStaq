#pragma once
#include "Params.h"

namespace hb
{
using hc::kPi; using hc::kTau; using hc::lerp; using hc::clamp01;

struct Noise { uint32_t s = 0x9d2c5680u; float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (int32_t) s * (1.0f / 2147483648.0f); } };

// Analogue-style ADSR: rounded attack, exponential decay and release
struct Env
{
    enum Stage { Idle, Attack, Decay, Release }; Stage st = Idle; float v = 0, kA = 1, kD = 1, kR = 1, sus = 1;
    void set (double fs, float a, float d, float s, float r)
    {
        auto k = [fs] (float ms, float shape) { return 1.0f - std::exp (-shape / (float) std::max (1.0, fs * ms * 0.001)); };
        kA = k (a, 1.47f); kD = k (d, 4.0f); kR = k (r, 5.0f); sus = s;     // attack aims at 1.3, so it reaches 1 in exactly the shown time
    }
    void on()  { st = Attack; }
    void off() { if (st != Idle) st = Release; }
    float next()
    {
        switch (st)
        {
            case Attack:  v += (1.3f - v) * kA; if (v >= 1.0f) { v = 1.0f; st = Decay; } break;
            case Decay:   v += (sus - v) * kD; break;
            case Release: v += (-0.0005f - v) * kR; if (v <= 0.0f) { v = 0; st = Idle; } break;
            case Idle: default: break;
        }
        return v;
    }
};

inline float blep (float t, float dt)
{
    if (t < dt)        { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}
inline float wrap (float p) { return p - std::floor (p); }
inline float saw (float p, float dt) { return 2.0f * p - 1.0f - blep (p, dt); }

// Vowels in the order they morph most naturally: oo, oh, ah, eh, ee
struct Vowel { float f[4], g[4]; };
inline Vowel vowelAt (float pos)
{
    static constexpr float F[5][4] = { { 325, 700, 2700, 3800 }, { 450, 800, 2830, 3800 }, { 800, 1150, 2900, 3900 }, { 420, 1750, 2700, 3500 }, { 300, 2250, 3000, 3700 } };
    static constexpr float G[5][4] = { { 1, .30f, .05f, .03f }, { 1, .50f, .08f, .05f }, { 1, .65f, .22f, .12f }, { 1, .50f, .32f, .16f }, { 1, .36f, .30f, .18f } };
    const float x = clamp01 (pos) * 4.0f; const int i = std::min (3, (int) x); const float t = x - (float) i; Vowel v;
    for (int k = 0; k < 4; ++k) { v.f[k] = F[i][k] * std::pow (F[i + 1][k] / F[i][k], t); v.g[k] = lerp (G[i][k], G[i + 1][k], t); }
    return v;
}

struct Formants
{
    float s1[4] = {}, s2[4] = {};
    struct Coef { float a1[4], a2[4], a3[4], g[4]; };
    void reset() { for (int i = 0; i < 4; ++i) s1[i] = s2[i] = 0; }
    static Coef make (double fs, Vowel v, float throat, float f0)
    {
        static constexpr float Q[4] = { 7, 9, 11, 12 }; Coef c;
        for (int i = 0; i < 4; ++i)
        {
            float f = v.f[i] * throat; if (i == 0) f = std::max (f, f0);             // singers open up so the first formant never falls below the note
            if (i == 1) f = std::max (f, f0 * 1.5f);
            const float g = std::tan (kPi * std::min (f, (float) fs * 0.45f) / (float) fs), k = 1.0f / Q[i]; c.a1[i] = 1.0f / (1.0f + g * (g + k)); c.a2[i] = g * c.a1[i]; c.a3[i] = g * c.a2[i]; c.g[i] = v.g[i] * k;
        }
        return c;
    }
    float process (float x, const Coef& c)
    {
        float y = 0;
        for (int i = 0; i < 4; ++i) { const float v3 = x - s2[i], v1 = c.a1[i] * s1[i] + c.a2[i] * v3, v2 = s2[i] + c.a2[i] * s1[i] + c.a3[i] * v3; s1[i] = 2 * v1 - s1[i]; s2[i] = 2 * v2 - s2[i]; y += v1 * c.g[i]; }
        return y;
    }
};

//==============================================================================
struct Oscillator
{
    static constexpr int kUni = 7;
   #if BOTANICA
    float cph[kUni][4] = {}, camp[4] = {}, age = 0, lag[2] = {}, sv1[2] = {}, sv2[2] = {}, wob = 0; struct Seed { float ph = 0, dt = 0, amp = 0, k = 0, pan = 0; } seeds[8]; Noise dice;
   #endif
    double fs = 96000; float ph[kUni] = {}, mph[kUni] = {}, fb[kUni] = {}, pwm = 0, lastLev = 0; Formants form[2]; hc::Ring string[2]; float damp[2] = {}; Noise rng; bool fresh = false;

    void prepare (double rate, int seed) { fs = rate; for (auto& s : string) s.prepare ((int) (fs / 14.0)); rng.s = 0x9d2c5680u + (uint32_t) seed * 7919u; }
    void start()
    {
        for (int i = 0; i < kUni; ++i) { ph[i] = 0.5f + 0.5f * rng.next(); mph[i] = 0; fb[i] = 0; }
        pwm = 0.5f + 0.5f * rng.next(); for (auto& f : form) f.reset(); lastLev = -1; fresh = true;
       #if BOTANICA
        age = 0; wob = rng.next(); for (auto& a : camp) a = 1; for (auto& u : cph) for (auto& q : u) q = 0; for (int c = 0; c < 2; ++c) lag[c] = sv1[c] = sv2[c] = 0; for (auto& q : seeds) q.amp = 0; dice = rng;
       #endif
    }

    // Adds n samples (n <= 64) to l and r
    void render (const Patch::Osc& p, float shape, float tone, float detune, float level, float hz, float* l, float* r, int n)
    {
        const float lev0 = lastLev < 0 ? level : lastLev; lastLev = level;
        const int type = (int) p.type;
        if (level <= 0.0001f && lev0 <= 0.0001f) return;
        hz = std::min (hz, (float) fs * 0.2f);
        float bl[64] = {}, br[64] = {};
        if (type == oPluck) pluck (shape, tone, detune, hz, bl, br, n);
       #if BOTANICA
        else if (type != oVox) grown (type, p, shape, tone, detune, hz, bl, br, n);
       #endif
        else
        {
            const int u = type == oSine && p.uni < 2 ? 1 : juce::jlimit (1, kUni, (int) p.uni);
            if (u == 1 && fresh && (type == oSine || type == oFm)) ph[0] = 0;      // basses and bells start clean every time
            static constexpr float spread[kUni] = { 0.0f, -0.36f, 0.41f, -0.68f, 0.72f, -1.0f, 1.0f }, pans[kUni] = { 0, -0.7f, 0.7f, 0.45f, -0.45f, -1, 1 };
            const float cents = 2.0f + 78.0f * detune * detune + 10.0f * detune, norm = 1.0f / std::sqrt ((float) u);
            const Formants::Coef fc = type == oVox ? Formants::make (fs, vowelAt (shape), std::exp2 (tone * 1.2f - 0.3f), hz) : Formants::Coef {};
            for (int v = 0; v < u; ++v)
            {
                const float dt = hz * (u == 1 ? 1.0f : std::exp2 ((u == 2 ? (v == 0 ? -0.5f : 0.5f) : spread[v]) * cents / 1200.0f)) / (float) fs;
                const float pan = u == 1 ? 0.0f : u == 2 ? (v == 0 ? -0.8f : 0.8f) : pans[v], gl = norm * std::sqrt (0.5f * (1 - pan)) * 1.414f, gr = norm * std::sqrt (0.5f * (1 + pan)) * 1.414f;
                float t[64]; wave (type, v, dt, shape, tone, t, n);
                for (int i = 0; i < n; ++i) { bl[i] += t[i] * gl; br[i] += t[i] * gr; }
            }
            if (type == oVox) for (int i = 0; i < n; ++i) { const float breath = rng.next() * (BOTANICA ? 0.55f : 0.05f); bl[i] = 3.6f * form[0].process (bl[i] + breath, fc) + bl[i] * 0.03f; br[i] = 3.6f * form[1].process (br[i] + breath, fc) + br[i] * 0.03f; }
        }
        fresh = false;
        for (int i = 0; i < n; ++i) { const float g = lerp (lev0, level, (float) (i + 1) / (float) n); l[i] += bl[i] * g; r[i] += br[i] * g; }
    }

private:
   #if BOTANICA
    // Acoustic-style sources: bowed string, reed, struck wood and glass, falling seeds, blown hollow log
    void grown (int type, const Patch::Osc& p, float shape, float tone, float detune, float hz, float* l, float* r, int n)
    {
        static constexpr float spread[kUni] = { 0, -0.36f, 0.41f, -0.68f, 0.72f, -1, 1 }, pans[kUni] = { 0, -0.7f, 0.7f, 0.45f, -0.45f, -1, 1 }; const int u = type == 5 ? 1 : juce::jlimit (1, type == 2 ? 3 : kUni, (int) p.uni); const float cents = 2 + 40 * detune * detune + 8 * detune, norm = 1 / std::sqrt ((float) u), T = (float) n / (float) fs; age += T;
        wob += (dice.next() - wob) * std::min (1.0f, T * 9.0f);                                                     // hands and lungs are never perfectly steady
        if (type == 2)
        {
            // Struck bar. MATERIAL morphs wood, bell and glass partials; BRIGHT is how hard the beater is.
            static constexpr float R[3][4] = { { 1, 3.93f, 9.55f, 13.3f }, { 1, 2.756f, 5.404f, 8.933f }, { 1, 2.32f, 4.25f, 6.63f } }, D[3][4] = { { 3.2f, 11, 26, 44 }, { 0.7f, 1.5f, 3.2f, 6 }, { 0.5f, 0.9f, 1.4f, 2.4f } }; const float x = clamp01 (tone) * 1.9999f; const int m = (int) x; const float f = x - (float) m;
            for (int k = 0; k < 4; ++k)
            {
                const float ratio = lerp (R[m][k], R[std::min (2, m + 1)][k], f), a0 = camp[k], room = juce::jlimit (0.0f, 1.0f, (0.42f - hz * ratio / (float) fs) * 12); camp[k] *= std::exp (-T * lerp (D[m][k], D[std::min (2, m + 1)][k], f) * std::sqrt (std::max (hz, 60.0f) / 330.0f)); const float w = (k == 0 ? 1.0f : std::pow (shape, 0.7f + 0.5f * (float) k) * (k == 1 ? 0.75f : k == 2 ? 0.5f : 0.35f)) * room;
                for (int v = 0; v < u; ++v) { const float dt = hz * ratio * std::exp2 (spread[v] * cents / 1200) / (float) fs, gl = norm * std::sqrt (0.5f * (1 - pans[v])) * 1.2f * w, gr = norm * std::sqrt (0.5f * (1 + pans[v])) * 1.2f * w; float q = cph[v][k]; for (int i = 0; i < n; ++i) { const float y = std::sin (kTau * q) * lerp (a0, camp[k], (float) i / (float) n); l[i] += y * gl; r[i] += y * gr; q += dt; q -= std::floor (q); } cph[v][k] = q; }
            }
            if (age < 0.03f) for (int i = 0; i < n; ++i) { const float c = dice.next() * 0.35f * shape * std::exp (-(age - T + (float) i / (float) fs) * 500.0f); l[i] += c; r[i] += c; }
            return;
        }
        if (type == 5)
        {
            // Seeds falling on tuned wood. SPREAD opens the octaves, RAIN is how many fall.
            static constexpr float notes[6] = { 1, 2, 1.5f, 4, 3, 6 }; const float per = 5.0f * std::pow (13.0f, tone) / (float) fs; const bool first = fresh;
            for (int i = 0; i < n; ++i)
            {
                if ((first && i == 0) || dice.next() * 0.5f + 0.5f < per) { Seed* q = &seeds[0]; for (auto& z : seeds) if (z.amp < q->amp) q = &z; if (q->amp < 0.12f) { const float f = std::min (hz * notes[first && i == 0 ? 0 : std::min (5, (int) ((dice.next() * 0.5f + 0.5f) * (1 + shape * 4.99f)))], (float) fs * 0.3f); q->ph = 0; q->dt = f / (float) fs; q->amp = 0.45f + 0.5f * std::abs (dice.next()); q->k = std::exp (-(9.0f + 7.0f * f / 1000.0f) / (float) fs); q->pan = dice.next() * 0.8f; } }
                for (auto& q : seeds) if (q.amp > 0.0004f) { const float y = (std::sin (kTau * q.ph) + 0.22f * std::sin (kTau * q.ph * 3.93f) * q.amp) * q.amp; q.amp *= q.k; q.ph += q.dt; if (q.ph >= 64) q.ph -= 64; l[i] += y * (1 - q.pan) * 0.8f; r[i] += y * (1 + q.pan) * 0.8f; } else q.amp = 0;
            }
            return;
        }
        const float steady = std::min (1.0f, age * 9), chiff = std::exp (-age * 22.0f);
        for (int v = 0; v < u; ++v)
        {
            const float dt = hz * std::exp2 ((spread[v] * cents + wob * (type == 0 ? 5.0f : 3.0f)) / 1200) / (float) fs, gl = norm * std::sqrt (0.5f * (1 - pans[v])) * 1.414f, gr = norm * std::sqrt (0.5f * (1 + pans[v])) * 1.414f; float q = ph[v];
            for (int i = 0; i < n; ++i)
            {
                float y;
                if (type == 0) { const float w = 0.5f - 0.28f * shape; y = 0.5f * (saw (q, dt) - 0.75f * saw (wrap (q + w), dt)); }                                                    // bow: stick, then slip
                else if (type == 1) { const float w = 0.5f - 0.20f * shape; y = 0.5f * ((q < w ? 1.0f : -1.0f) + blep (q, dt) - blep (wrap (q + 1 - w), dt) - (2 * w - 1)); }            // reed: mostly odd harmonics
                else { const float a = std::sin (kTau * q); y = 0.8f * a + (0.10f + 0.5f * tone) * std::sin (kTau * 2 * q) * steady + 0.16f * tone * std::sin (kTau * 3 * q); }            // hollow log
                l[i] += y * gl; r[i] += y * gr; q += dt; if (q >= 1) q -= 1;
            }
            ph[v] = q;
        }
        // Body: follows the instrument, not the note, so every key has its own colour
        float* io[2] = { l, r };
        if (type < 2)
        {
            const float cut = type == 0 ? 900 + 9000 * shape * shape + hz * 2 : hz * (2.5f + 7 * shape) + 500, k = 1 - std::exp (-kTau * std::min (cut, (float) fs * 0.4f) / (float) fs), res = type == 0 ? 280 * std::exp2 (tone * 1.6f) : hz, g = std::tan (kPi * res / (float) fs), d = 0.4f, a1 = 1 / (1 + g * (g + d)), air = type == 0 ? 0.03f + 0.05f * shape : 0.02f + 0.30f * tone * tone;
            for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) { const float x = io[c][i] + dice.next() * air * (0.35f + std::abs (io[c][i])) ; lag[c] += (x - lag[c]) * k; const float v3 = lag[c] - sv2[c], v1 = a1 * (sv1[c] + g * v3), v2 = sv2[c] + g * v1; sv1[c] = 2 * v1 - sv1[c]; sv2[c] = 2 * v2 - sv2[c]; io[c][i] = lag[c] * 0.85f + v1 * d * (type == 0 ? 1.3f : 0.4f); }
        }
        else
        {
            const float g = std::tan (kPi * std::min (hz * 2.0f, (float) fs * 0.4f) / (float) fs), d = 0.16f, a1 = 1 / (1 + g * (g + d)), air = 0.05f + 1.5f * shape * shape + chiff * (0.5f + shape);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) { const float x = dice.next() * air, v3 = x - sv2[c], v1 = a1 * (sv1[c] + g * v3), v2 = sv2[c] + g * v1; sv1[c] = 2 * v1 - sv1[c]; sv2[c] = 2 * v2 - sv2[c]; io[c][i] = io[c][i] * (1 - 0.45f * shape) + v1 * d * 2.4f + x * 0.03f; }
        }
    }
   #endif

    void wave (int type, int v, float dt, float shape, float tone, float* t, int n)
    {
        float p = ph[v];
        switch (type)
        {
            case oPulse:
            {
                const float w = juce::jlimit (0.04f, 0.5f, 0.5f - 0.44f * shape); if (v == 0) pwm = wrap (pwm + (float) n * 0.45f / (float) fs);
                const float width = juce::jlimit (0.04f, 0.96f, w + 0.22f * tone * std::sin (kTau * (pwm + 0.17f * (float) v))), dcOff = 2.0f * width - 1.0f;
                for (int i = 0; i < n; ++i) { t[i] = 0.6f * ((p < width ? 1.0f : -1.0f) + blep (p, dt) - blep (wrap (p + 1.0f - width), dt) - dcOff); p += dt; if (p >= 1) p -= 1; }
                break;
            }
            case oFm:
            {
                static constexpr float ratios[12] = { 0.5f, 1, 1.4142f, 2, 2.7566f, 3, 3.5f, 4, 5, 7, 9, 11 }; const float ratio = ratios[juce::jlimit (0, 11, (int) (tone * 11.99f))];
                const float room = juce::jlimit (0.0f, 1.0f, (0.42f / std::max (dt, 1.0e-6f) - ratio) / (ratio * 9.0f)), idx = shape * shape * 9.0f * room; float m = mph[v], f = fb[v];
                for (int i = 0; i < n; ++i) { const float mod = std::sin (kTau * m + f * 0.35f); f = mod; t[i] = 0.75f * std::sin (kTau * p + mod * idx); p += dt; if (p >= 1) p -= 1; m += dt * ratio; m -= std::floor (m); }
                mph[v] = m; fb[v] = f; break;
            }
            case oChip:
            {
                // 32-step console waves; each step edge is band-limited
                const int w = juce::jlimit (0, 4, (int) (shape * 4.99f)), steps = dt * 32 < 0.45f ? 32 : dt * 16 < 0.45f ? 16 : 8; const float lv = std::max (2.0f, std::round (16.0f - 14.0f * tone)) - 1.0f;
                auto at = [&] (int s) { const float x = ((float) ((s + steps) % steps) + 0.5f) / (float) steps; float y; switch (w) { case 0: y = x < 0.5f ? 1.0f : -1.0f; break; case 1: y = x < 0.25f ? 1.0f : -1.0f; break; case 2: y = x < 0.125f ? 1.0f : -1.0f; break; case 3: y = 1.0f - 4.0f * std::abs (x - 0.5f); break; default: y = 0.62f * (std::sin (kTau * x) + 0.6f * std::sin (kTau * 3 * x)); } return std::round ((y * 0.5f + 0.5f) * lv) / lv * 2.0f - 1.0f; };
                const float mean = w == 1 ? -0.5f : w == 2 ? -0.75f : 0.0f, ds = dt * (float) steps;
                for (int i = 0; i < n; ++i) { const float q = p * (float) steps; const int s = (int) q; const float f = q - (float) s, a = at (s); float y = a; if (f < ds) y += 0.5f * (a - at (s - 1)) * blep (f, ds); else if (f > 1 - ds) y += 0.5f * (at (s + 1) - a) * blep (f, ds); t[i] = 0.55f * (y - mean); p += dt; if (p >= 1) p -= 1; }
                break;
            }
            case oSine:
            {
                const float d = 1.0f + shape * 5.0f, skew = tone * 0.9f, comp = 0.85f / (shape < 0.114f ? std::sin (d) : 1.0f) * 0.9f, off = std::sin (skew);
                for (int i = 0; i < n; ++i) { t[i] = (std::sin (d * std::sin (kTau * p) + skew) - off) * comp; p += dt; if (p >= 1) p -= 1; }
                break;
            }
            default:   // SUPERSAW, and the raw buzz behind VOX
            {
                const float oct = type == oVox ? 0.0f : shape, sq = type == oVox ? 0.0f : tone, g = 0.62f / (1.0f + 0.35f * oct);
                for (int i = 0; i < n; ++i) { float y = saw (p, dt); if (sq > 0) y -= sq * saw (wrap (p + 0.5f), dt); if (oct > 0) y += oct * 0.8f * saw (wrap (p * 2), dt * 2); t[i] = y * g; p += dt; if (p >= 1) p -= 1; }
            }
        }
        ph[v] = p;
    }

    // Plucked string: a noise burst circulating in a tuned, damped delay
    void pluck (float bright, float sustain, float detune, float hz, float* l, float* r, int n)
    {
        hz = std::max (hz, (float) fs / (0.9f * (float) string[0].size()));      // longest note the string buffer can hold, with room for detune
        float* out[2] = { l, r }; const float cut = std::min ((float) fs * 0.4f, 900.0f * std::pow (18.0f, bright) + hz * (4.0f + 18.0f * bright)), k = 1.0f - std::exp (-kTau * cut / (float) fs), lag = (1.0f - k) / k;
        for (int c = 0; c < 2; ++c)
        {
            const float f = hz * std::exp2 ((c == 0 ? -1.0f : 1.0f) * detune * 9.0f / 1200.0f), len = (float) fs / f, d = std::max (1.0f, len - 1.0f - lag), t60 = 0.25f * std::pow (32.0f, sustain) * std::pow (220.0f / std::max (hz, 40.0f), 0.35f), g = std::pow (10.0f, -3.0f * len / (float) fs / t60);
            if (fresh)
            {
                const int m = (int) len + 8; float z = 0, mean = 0; std::vector<float>& b = string[c].d; string[c].w = 0;
                std::fill (b.begin(), b.end(), 0.0f); for (int i = 0; i < m; ++i) { z += (rng.next() - z) * std::min (1.0f, k * 1.5f); b[(size_t) i] = z; mean += z; }
                float e = 1.0e-6f; for (int i = 0; i < m; ++i) { b[(size_t) i] -= mean / (float) m; e += b[(size_t) i] * b[(size_t) i]; } e = 0.42f / std::sqrt (e / (float) m); for (int i = 0; i < m; ++i) b[(size_t) i] *= e; string[c].w = m; damp[c] = 0;
            }
            for (int i = 0; i < n; ++i) { damp[c] += (string[c].tapFrac (d) - damp[c]) * k; string[c].push (damp[c] * g); out[c][i] += damp[c] * 1.5f; }
        }
    }
};

//==============================================================================
struct VoiceFilter
{
    float s[2][4] = {}, g = 0.1f, k = 1; bool primed = false;
    void reset() { for (auto& c : s) for (auto& x : c) x = 0; primed = false; }
    void process (float* l, float* r, int n, int type, double fs, float hz, float reso, float drive)
    {
        const float gt = std::tan (kPi * juce::jlimit (16.0f, (float) fs * 0.42f, hz) / (float) fs), kt = 2.0f - 1.94f * std::pow (clamp01 (reso), 0.6f); if (! primed) { g = gt; k = kt; primed = true; }
        const float dg = (gt - g) / (float) n, dk = (kt - k) / (float) n, in = 1.0f + 7.0f * drive * drive + drive, out = 1.0f / std::sqrt (in); float* io[2] = { l, r };
        for (int i = 0; i < n; ++i)
        {
            g += dg; k += dk; const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2, b1 = 1.0f / (1.0f + g * (g + 1.5f)), b2 = g * b1, b3 = g * b2;
            for (int c = 0; c < 2; ++c)
            {
                float x = io[c][i]; if (drive > 0.001f) x = std::tanh (x * in) * out;
                float* z = s[c]; const float v3 = x - z[1], v1 = a1 * z[0] + a2 * v3, v2 = z[1] + a2 * z[0] + a3 * v3;
                z[0] = 2 * v1 - z[0]; z[1] = 2 * v2 - z[1];
                z[0] = z[0] > 3 || z[0] < -3 ? 3 * std::tanh (z[0] / 3) : z[0];          // keeps screaming resonance from running away
                if (type == 1) x = v2; else if (type == 2) x = v1 * std::max (k, 0.35f); else if (type == 3) x = x - k * v1 - v2;
                else { const float w3 = v2 - z[3], w1 = b1 * z[2] + b2 * w3, w2 = z[3] + b2 * z[2] + b3 * w3; z[2] = 2 * w1 - z[2]; z[3] = 2 * w2 - z[3]; x = w2; }
                io[c][i] = x;
            }
        }
        g = gt; k = kt;
    }
};

struct Common      // shared by all voices for one tick
{
    const Patch* p; double fs, beats; float lfo[2], wheel, touch, bendSt, drift, vibPh, cutMul;
};

struct Voice
{
    int note = -1; bool held = false, sustained = false, pending = false; uint32_t age = 0;
    Oscillator osc[2]; Env amp, mod; VoiceFilter filt; float vel = 1, rnd = 0, pitchNow = 60, pEnv = 0, subPh = 0, killGain = 1, panL = 1, panR = 1, vibIn = 0, chipT = 0; Noise noise;
    int nextNote = 0; float nextVel = 1, nextFrom = 60; double fs = 96000; float live[kNumDests] = {}; bool modded[kNumDests] = {}; float srcs[kNumSources] = {};

    void prepare (double rate, int i) { fs = rate; osc[0].prepare (rate, i * 2 + 1); osc[1].prepare (rate, i * 2 + 2); noise.s = 77773u * (uint32_t) (i + 1); reset(); }
    void reset() { amp = {}; mod = {}; filt.reset(); note = -1; held = sustained = pending = false; killGain = 1; }
    bool active() const { return amp.st != Env::Idle || pending; }

    void start (int n, float v, float from, uint32_t a)
    {
        age = a; held = true; sustained = false;
        if (amp.st != Env::Idle && amp.v > 0.0005f) { pending = true; nextNote = n; nextVel = v; nextFrom = from; note = n; return; }
        begin (n, v, from);
    }
    void begin (int n, float v, float from)
    {
        note = n; vel = v; pitchNow = from; pending = false; killGain = 1; rnd = noise.next(); pEnv = 1; vibIn = 0; subPh = 0; chipT = 0;
        osc[0].start(); osc[1].start(); filt.reset(); amp.v = 0; mod.v = 0; amp.on(); mod.on(); primedPan = false;
    }
    void legato (int n) { note = n; held = true; sustained = false; if (pending) nextNote = n; }
    void retrigger (int n, float v) { legato (n); if (! pending) { vel = v; pEnv = 1; amp.on(); mod.on(); } }
    void release() { held = sustained = false; amp.off(); mod.off(); }

    void modulate (const Common& c)
    {
        const Patch& p = *c.p; float* s = srcs;
        s[sLfo1] = c.lfo[0]; s[sLfo2] = c.lfo[1]; s[sModEnv] = mod.v; s[sVel] = vel; s[sWheel] = c.wheel; s[sKey] = juce::jlimit (-1.0f, 1.0f, ((float) note - 60.0f) / 36.0f); s[sRandom] = rnd; s[sDrift] = c.drift; s[sTouch] = c.touch;
        float off[kNumDests] = {}; for (int i = 0; i < kNumSlots; ++i) if (const int k = (int) p.src[i]; k != sOff) off[(int) p.dst[i]] += s[k] * p.amt[i];
        for (int d = 0; d < kNumDests; ++d) { modded[d] = off[d] != 0; live[d] = modded[d] ? p.range[d]->convertFrom0to1 (clamp01 (p.range[d]->convertTo0to1 (p.base[d]) + off[d])) : p.base[d]; }
    }

    // Renders n samples (n <= 64) at the internal rate and adds them to l and r
    void render (const Common& c, float* l, float* r, int n)
    {
        const Patch& p = *c.p; const float dtick = (float) (n / fs);
        amp.set (fs, p.aA, p.aD, p.aS, p.aR); mod.set (fs, p.mA, p.mD, p.mS, p.mR);
        modulate (c);
        if (p.glide > 0.5f) pitchNow += ((float) note - pitchNow) * (1.0f - std::exp (-dtick * 4000.0f / p.glide)); else pitchNow = (float) note;
        vibIn = std::min (1.0f, vibIn + dtick * 2.2f); const float vib = (p.vib * vibIn * vibIn + c.wheel * 0.35f) * 0.6f * std::sin (kTau * (c.vibPh + rnd * 0.06f));
        const int chip = kChipSteps[juce::jlimit (0, 6, (int) p.chipArp)][((int) (chipT * 50.0f)) & 3]; chipT += dtick;      // three-note chords from one voice, the way consoles faked them
        const float pitch = pitchNow + (float) chip + c.bendSt + live[dPitch] + p.pEnv * pEnv + vib; pEnv *= std::exp (-dtick * 4000.0f / std::max (2.0f, p.pDecay));

        float bl[64] = {}, br[64] = {}; auto hz = [] (float m) { return 440.0f * std::exp2 ((m - 69.0f) / 12.0f); };
        for (int o = 0; o < 2; ++o)
        {
            auto& q = p.osc[o]; const int b = o == 0 ? dAShape : dBShape; const float lv = live[b + 3];
            osc[o].render (q, live[b], live[b + 1], live[b + 2], lv * lv, hz (pitch + q.oct * 12 + q.semi + q.fine * 0.01f), bl, br, n);
        }
        if (p.sub > 0.0005f) { const float dt = hz (pitch - 12) / (float) fs; for (int i = 0; i < n; ++i) { const float s = std::sin (kTau * subPh) * p.sub * 0.9f; bl[i] += s; br[i] += s; subPh += dt; if (subPh >= 1) subPh -= 1; } }
        if (live[dNoise] > 0.0005f) { const float a = live[dNoise] * live[dNoise] * 0.5f; for (int i = 0; i < n; ++i) { bl[i] += noise.next() * a; br[i] += noise.next() * a; } }

        const float oct = p.fEnv * mod.v * 6.5f + p.fKey * (pitch - 60.0f) / 12.0f, cut = live[dCut] * std::exp2 (oct) * c.cutMul; for (int i = 0; i < n; ++i) mod.next();
        const int type = (int) p.fType;
        if (type >= 2 || cut < 19000.0f || p.fDrive > 0.001f) filt.process (bl, br, n, type, fs, cut, live[dReso], p.fDrive); else filt.primed = false;

        const float pan = live[dPan], tl = std::min (1.0f, 1.0f - pan), tr = std::min (1.0f, 1.0f + pan); if (! primedPan) { panL = tl; panR = tr; primedPan = true; }
        const float gain = lerp (1.0f, vel * vel, p.velAmt) * 0.45f, killStep = (float) (1.0 / (fs * 0.003));
        for (int i = 0; i < n; ++i)
        {
            if (pending) { killGain -= killStep; if (killGain <= 0) { begin (nextNote, nextVel, nextFrom); if (! held) release(); return; } }
            const float g = amp.next() * gain * killGain, t = (float) (i + 1) / (float) n; l[i] += bl[i] * g * lerp (panL, tl, t); r[i] += br[i] * g * lerp (panR, tr, t);
        }
        panL = tl; panR = tr;
    }
    bool primedPan = false;
};
} // namespace hb
