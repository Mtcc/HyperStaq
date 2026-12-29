#pragma once
#include "Util.h"

namespace hc
{
//==============================================================================
struct Shaper
{
    enum Mode { Hard, Tube, Fold, Shred, Digi };
    static float shape (int mode, float x)
    {
        switch (mode)
        {
            case Tube:  return (std::tanh (x + 0.22f) - 0.21652f) * 1.02f;
            case Fold:  return std::sin (x * 1.35f);
            case Shred: { const float t = std::tanh (2.2f * x); return 0.72f * t + 0.5f * (std::abs (t) - 0.35f) * std::min (1.0f, std::abs (x) * 3.0f); }
            case Digi:  { float w = (x + 1.0f) * 0.5f; w -= std::floor (w); const float saw = w * 2.0f - 1.0f; return std::abs (x) < 1.0f ? x : 0.8f * saw; }
            default:    return juce::jlimit (-1.0f, 1.0f, x);
        }
    }
};

//==============================================================================
// Bit + rate reduction with continuous controls and a real 1-bit mode
struct Crusher
{
    float held[2] = {}, env[2] = {}, phase = 0, jit = 1, envK = 0.001f;
    uint32_t rng = 0x1234567;
    void prepare (double fs) { held[0] = held[1] = env[0] = env[1] = 0; phase = 0; jit = 1; envK = 1.0f - std::exp (-1.0f / (float) (fs * 0.012)); rng = 0x1234567; }
    float rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float) (rng & 0xffffff) / 16777216.0f; }

    static float quantise (float x, float bits, float env)
    {
        if (bits >= 15.99f) return x;
        const float step = std::pow (2.0f, 1.0f - std::max (bits, 1.0f));
        const float q = std::round (x / step) * step;
        const float top = juce::jlimit (0.0f, 1.0f, (16.0f - bits) * 4.0f);   // glide in from 16 bit
        float y = lerp (x, q, top);
        if (bits < 2.0f)                                                      // below 2 bits: square that follows level
            y = lerp (y, (x >= 0 ? 1.0f : -1.0f) * std::min (1.0f, env * 1.2f), 2.0f - bits);
        return y;
    }
    void process (float& l, float& r, float bits, float ds, float jitter)
    {
        float io[2] = { l, r };
        for (int c = 0; c < 2; ++c) { const float a = std::abs (io[c]); env[c] += (a - env[c]) * (a > env[c] ? envK * 6.0f : envK); }
        if (ds > 1.001f)
        {
            phase += 1.0f;
            const float len = ds * jit;
            if (phase >= len)
            {
                // sub-sample hold position: non-integer rates glide instead of stepping
                phase = std::min (phase - len, 1.0f);
                for (int c = 0; c < 2; ++c) held[c] = io[c];
                jit = 1.0f + (rnd() - 0.5f) * 1.6f * jitter;
            }
            const float in = juce::jlimit (0.0f, 1.0f, (ds - 1.0f) * 2.0f);
            for (int c = 0; c < 2; ++c) io[c] = lerp (io[c], held[c], in);
        }
        l = quantise (io[0], bits, env[0]); r = quantise (io[1], bits, env[1]);
    }
};

//==============================================================================
// NEON: chord-tuned comb resonators (metallic / glassy hyperpop tone)
struct Neon
{
    double fs = 48000; Ring ring[2][4]; OnePole damp[2][4]; DcBlock dc[2]; Smooth amt, fbS, len[4];
    void prepare (double sr)
    {
        fs = sr;
        for (int c = 0; c < 2; ++c) { dc[c].prepare (fs); for (int v = 0; v < 4; ++v) { ring[c][v].prepare ((int) (fs / 16.0)); damp[c][v].z = 0; damp[c][v].setCutoff (fs, 9000.0f); } }
        amt.prepare (fs, 12); fbS.prepare (fs, 20); for (auto& s : len) { s.prepare (fs, 12); s.snap ((float) fs / 220.0f); }
        amt.snap (0); fbS.snap (0.8f);
    }
    void set (float amount, float semis, float fb, int chord, int key)
    {
        static constexpr float chords[6][4] = { { 0, 12, 0, 12 }, { 0, 7, 12, 19 }, { 0, 4, 7, 11 }, { 0, 3, 7, 10 }, { 0, 5, 7, 14 }, { 0, 6, 13, 18 } };
        amt.set (amount); fbS.set (0.55f + 0.44f * fb);
        for (int v = 0; v < 4; ++v)
            len[v].set ((float) fs / (440.0f * std::pow (2.0f, ((float) (48 + key) + semis + chords[juce::jlimit (0, 5, chord)][v] - 69.0f) / 12.0f)));
    }
    void process (float& l, float& r)
    {
        const float a = amt.next(); const float fb = fbS.next();
        float ln[4]; for (int v = 0; v < 4; ++v) ln[v] = len[v].next();
        if (a <= 0.00001f) { for (int c = 0; c < 2; ++c) for (auto& q : ring[c]) q.push (0); return; }
        float* io[2] = { &l, &r };
        for (int c = 0; c < 2; ++c)
        {
            float sum = 0; const float x = *io[c];
            for (int v = 0; v < 4; ++v)
            {
                const float d = ln[v] * (c == 0 ? 0.9985f + 0.0006f * (float) v : 1.0015f - 0.0006f * (float) v);
                const float y = ring[c][v].tapFrac (d - 1.5f);
                ring[c][v].push (std::tanh (x * 0.5f + damp[c][v].lp (y) * fb));
                sum += y;
            }
            sum = dc[c].process (sum) * std::sqrt (1.0f - fb * fb) * 1.5f;
            *io[c] = x * (1.0f - 0.65f * a) + sum * a;
        }
    }
};

//==============================================================================
// HYPER: constant-detune unison (supersaw-style width on any source)
struct Hyper
{
    double fs = 48000; Ring ring[2]; TwoHead h[2][3]; Smooth amt, det; OnePole low[2];
    void prepare (double sr)
    {
        fs = sr; for (int c = 0; c < 2; ++c) { ring[c].prepare ((int) (fs * 0.12)); low[c].z = 0; low[c].setCutoff (fs, 140.0f); for (int v = 0; v < 3; ++v) h[c][v].ph = 0.17f * (float) (v + 1) + 0.09f * (float) c; }
        amt.prepare (fs, 15); det.prepare (fs, 30); amt.snap (0); det.snap (0.3f);
    }
    void set (float a, float d) { amt.set (a); det.set (d); }
    void process (float& l, float& r)
    {
        const float a = amt.next(), cents = 3.0f + 45.0f * det.next();
        ring[0].push (low[0].hp (l)); ring[1].push (low[1].hp (r));
        if (a <= 0.00001f) return;
        static constexpr float spread[2][3] = { { 1.0f, -0.62f, 0.31f }, { -1.0f, 0.62f, -0.31f } };
        const float win = (float) (fs * 0.038);
        float out[2];
        for (int c = 0; c < 2; ++c)
        {
            float s = 0;
            for (int v = 0; v < 3; ++v)
            {
                const float ratio = 1.0f + spread[c][v] * cents * 0.00057779f;
                s += h[c][v].process (ring[(c + v) & 1], ratio, win, (float) (fs * (0.0018 + 0.0023 * v)));
            }
            out[c] = s * 0.62f;
        }
        const float dry = 1.0f - 0.35f * a;
        l = l * dry + out[0] * a; r = r * dry + out[1] * a;
    }
};

//==============================================================================
struct Echo
{
    double fs = 48000; Ring ring[2]; Smooth mix, fb, time; OnePole hp[2], lp[2]; float duck = 0;
    void prepare (double sr)
    {
        fs = sr; for (int c = 0; c < 2; ++c) { ring[c].prepare ((int) (fs * 6.2)); hp[c].z = lp[c].z = 0; hp[c].setCutoff (fs, 260.0f); lp[c].setCutoff (fs, 6500.0f); }
        mix.prepare (fs, 15); fb.prepare (fs, 20); time.prepare (fs, 90); mix.snap (0); fb.snap (0.4f); time.snap ((float) fs * 0.25f); duck = 0;
    }
    void set (float m, float f, float samples) { mix.set (m); fb.set (f * 0.96f); if (mix.isZero()) time.snap (samples); else time.set (samples); }
    void process (float& l, float& r)
    {
        const float m = mix.next(), f = fb.next(), t = juce::jlimit (8.0f, (float) ring[0].size() - 8.0f, time.next());
        const float a = ring[0].tapFrac (t), b = ring[1].tapFrac (t);
        const float in = m > 0.00001f ? 0.5f * (l + r) : 0.0f;
        // ping-pong, filtered and gently saturated every pass
        ring[0].push (std::tanh (hp[0].hp (lp[0].lp (in * 1.2f + b * f))));
        ring[1].push (std::tanh (hp[1].hp (lp[1].lp (a * f * 1.02f))));
        const float e = std::abs (in); duck += (e - duck) * (e > duck ? 0.004f : 0.00015f);
        const float g = m * (1.0f - 0.45f * std::min (1.0f, duck * 2.0f));   // ducks under the source
        l += a * g; r += b * g;
    }
};

//==============================================================================
// HALO: 8-line feedback network with an octave-up shimmer path
struct Halo
{
    double fs = 48000; Ring line[8], ap[2][3], shimBuf; TwoHead oct, fifth; OnePole damp[8], inHp[2], shLp; DcBlock shDc;
    Smooth mix, decay, shim; float lens[8] = {}, lfo = 0, shimOut = 0; float gains[8] = {}; float lastRt = -1;
    void prepare (double sr)
    {
        fs = sr; static constexpr float ms[8] = { 31.7f, 37.9f, 43.3f, 48.1f, 56.9f, 64.3f, 71.9f, 83.3f }, am[2][3] = { { 5.3f, 8.9f, 13.1f }, { 5.9f, 9.7f, 12.3f } };
        for (int i = 0; i < 8; ++i) { lens[i] = (float) (fs * ms[i] * 0.001); line[i].prepare ((int) lens[i] + 128); damp[i].z = 0; damp[i].setCutoff (fs, 6200.0f); }
        for (int c = 0; c < 2; ++c) { for (int j = 0; j < 3; ++j) ap[c][j].prepare ((int) (fs * am[c][j] * 0.001) + 8); inHp[c].z = 0; inHp[c].setCutoff (fs, 180.0f); }
        for (int c = 0; c < 2; ++c) for (int j = 0; j < 3; ++j) apLen[c][j] = (int) (fs * am[c][j] * 0.001);
        shimBuf.prepare ((int) (fs * 0.25)); shLp.z = 0; shLp.setCutoff (fs, 7500.0f); shDc.prepare (fs);
        mix.prepare (fs, 15); decay.prepare (fs, 60); shim.prepare (fs, 30); mix.snap (0); decay.snap (0.5f); shim.snap (0); shimOut = 0; lfo = 0; lastRt = -1;
    }
    int apLen[2][3] = {};
    void set (float m, float size, float shimmer) { mix.set (m); decay.set (size); shim.set (shimmer); updateGains(); }
    void updateGains()
    {
        const float rt = 0.35f * std::pow (32.0f, decay.v);
        if (std::abs (rt - lastRt) < 1.0e-4f) return;
        lastRt = rt; for (int i = 0; i < 8; ++i) gains[i] = std::pow (10.0f, -3.0f * lens[i] / (float) fs / rt);
    }
    void process (float& l, float& r)
    {
        const float m = mix.next(), sh = shim.next(); decay.next();
        const bool feed = m > 0.00001f;
        float in[2] = { feed ? inHp[0].hp (l) : 0.0f, feed ? inHp[1].hp (r) : 0.0f };
        for (int c = 0; c < 2; ++c)
        {
            in[c] += shimOut * sh * 0.55f;
            for (int j = 0; j < 3; ++j) { const float d = ap[c][j].tap (apLen[c][j] - 1), v = in[c] - 0.62f * d; ap[c][j].push (v); in[c] = d + 0.62f * v; }
        }
        lfo += (float) (0.31 / fs); lfo -= std::floor (lfo);
        float y[8], sum = 0;
        for (int i = 0; i < 8; ++i)
        {
            const float mod = i < 4 ? 14.0f * std::sin (kTau * (lfo + 0.25f * (float) i)) + 16.0f : 1.0f;
            y[i] = damp[i].lp (i < 4 ? line[i].tapFrac (lens[i] + mod) : line[i].tap ((int) lens[i])) * gains[i];
            sum += y[i];
        }
        sum *= 0.25f;
        for (int i = 0; i < 8; ++i) line[i].push (y[i] - sum + in[i & 1] * 0.42f);
        const float wl = y[0] - y[2] + y[4] - y[6], wr = y[1] - y[3] + y[5] - y[7];
        shimBuf.push (shDc.process (0.5f * (wl + wr)));
        if (sh > 0.0001f)
        {
            const float win = (float) (fs * 0.085);
            shimOut = std::tanh (shLp.lp (0.85f * oct.process (shimBuf, 2.0f, win, 4.0f) + 0.3f * fifth.process (shimBuf, 1.49831f, win, 4.0f)));
        }
        else shimOut = 0;
        const float dry = 1.0f - 0.4f * m * m;
        l = l * dry + wl * m * 0.9f; r = r * dry + wr * m * 0.9f;
    }
};

//==============================================================================
// GLOSS: three-band upward + downward compression
struct Gloss
{
    double fs = 48000; Smooth amt; float env[3] = {}, gain[3] = { 1, 1, 1 }, att[3] = {}, rel[3] = {}; int tickN = 0;
    juce::dsp::LinkwitzRileyFilter<float> x1, x2, a2; float wet = 0;
    void prepare (double sr)
    {
        fs = sr; juce::dsp::ProcessSpec sp { fs, 64, 2 };
        for (auto* f : { &x1, &x2, &a2 }) { f->prepare (sp); f->reset(); }
        x1.setCutoffFrequency (130.0f); x2.setCutoffFrequency (2600.0f); a2.setCutoffFrequency (2600.0f); a2.setType (juce::dsp::LinkwitzRileyFilterType::allpass);
        static constexpr float A[3] = { 18, 7, 3 }, R[3] = { 180, 130, 90 };
        for (int b = 0; b < 3; ++b) { env[b] = 0; gain[b] = 1; att[b] = 1 - std::exp (-1.0f / (float) (fs * A[b] * 0.001)); rel[b] = 1 - std::exp (-1.0f / (float) (fs * R[b] * 0.001)); }
        amt.prepare (fs, 20); amt.snap (0); tickN = 0;
    }
    void process (float& l, float& r)
    {
        const float a = amt.next();
        if (a <= 0.00001f) { if (amt.isZero()) return; }
        float io[2] = { l, r }, b[3][2];
        for (int c = 0; c < 2; ++c)
        {
            float lo, rest; x1.processSample (c, io[c], lo, rest);
            b[0][c] = a2.processSample (c, lo);
            x2.processSample (c, rest, b[1][c], b[2][c]);
        }
        const bool update = (tickN++ & 7) == 0;
        static constexpr float makeup[3] = { 3.0f, 2.0f, 5.0f }, downT[3] = { -20, -24, -28 }, upT[3] = { -34, -36, -40 };
        l = r = 0;
        for (int k = 0; k < 3; ++k)
        {
            const float e = std::max (std::abs (b[k][0]), std::abs (b[k][1]));
            env[k] += (e - env[k]) * (e > env[k] ? att[k] : rel[k]);
            if (update)
            {
                const float db = gainToDb (env[k]); float g = makeup[k];
                if (db > downT[k]) g -= (db - downT[k]) * 0.72f;
                if (db < upT[k])   g += std::min (20.0f, (upT[k] - db) * 0.6f) * clamp01 ((db + 78.0f) / 22.0f);  // fades out near silence
                const float t = dbToGain (g * a); gain[k] += (t - gain[k]) * 0.25f;
            }
            l += b[k][0] * gain[k]; r += b[k][1] * gain[k];
        }
        // the crossover shifts phase: fade it in over the first few percent so on/off never clicks
        const float x = std::min (1.0f, a * 25.0f);
        l = lerp (io[0], l, x); r = lerp (io[1], r, x);
    }
};

//==============================================================================
// Look-ahead brickwall. Untouched below 0 dBFS, never above it.
struct Limiter
{
    int look = 64; Ring d[2]; std::vector<float> win; int wp = 0; float rel = 1, relK = 0.001f; std::vector<float> box; int bp = 0; double boxSum = 0; float reduction = 0;
    void prepare (double fs)
    {
        look = std::max (16, (int) (fs * 0.0015)); for (auto& x : d) x.prepare (look + 8);
        win.assign ((size_t) look, 1.0f); box.assign ((size_t) look, 1.0f); boxSum = look; wp = bp = 0; rel = 1; relK = 1.0f - std::exp (-1.0f / (float) (fs * 0.08)); reduction = 0;
    }
    int latency() const { return look - 1; }
    void process (float& l, float& r, bool on)
    {
        const float pk = std::max (std::abs (l), std::abs (r));
        win[(size_t) wp] = on && pk > 1.0f ? 1.0f / pk : 1.0f; wp = (wp + 1) % look;
        float mn = 1.0f; for (float v : win) mn = std::min (mn, v);
        rel = mn < rel ? mn : std::min (mn, rel + (1.0f - rel) * relK + 1.0e-7f);
        boxSum += (double) rel - (double) box[(size_t) bp]; box[(size_t) bp] = rel; bp = (bp + 1) % look;
        if (bp == 0) { boxSum = 0; for (float v : box) boxSum += v; }
        d[0].push (l); d[1].push (r);
        const float g = rel == 1.0f && boxSum >= look - 1.0e-4 ? 1.0f : (float) std::min (1.0, boxSum / look);
        reduction = 1.0f - g;
        l = d[0].tap (look - 1) * g; r = d[1].tap (look - 1) * g;
        if (on) { l = juce::jlimit (-1.0f, 1.0f, l); r = juce::jlimit (-1.0f, 1.0f, r); }
    }
};
} // namespace hc
