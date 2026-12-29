#pragma once
#include "Util.h"

namespace hc
{
// Pitch + formant + hard-tune.
// VOICE mode is pitch-synchronous overlap-add: grains are spaced by the target
// period and read at the formant rate, so pitch and formant move independently.
// POLY mode is correlation-aligned granular shifting for chords and full mixes.
struct Vox
{
    static constexpr double kLatencySec = 0.025;
    static constexpr int kMaxGrains = 24;

    struct Grain { bool on = false; double pos = 0, rate = 1; float ph = 0, inc = 0, gain = 1; };

    double fs = 48000; int latency = 0;
    Ring buf[2];
    int64_t n = 0;
    Grain grains[kMaxGrains];
    double nextSpawn = 0, lastCentre = 0;

    // pitch detector
    Ring det; OnePole aa1, aa2; int decim = 3, decimCount = 0, hop = 0;
    std::vector<float> diff;
    float period = 0, detectedMidi = 0; bool voiced = false;
    float corr = 0; int heldNote = -1;

    void prepare (double sampleRate)
    {
        fs = sampleRate; latency = (int) std::lround (fs * kLatencySec);
        for (auto& b : buf) b.prepare ((int) (fs * 0.35));
        decim = std::max (1, (int) std::lround (fs / 16000.0));
        det.prepare (2048); diff.assign (400, 0.0f);
        aa1.setCutoff (fs, 2200.0f); aa2.setCutoff (fs, 2200.0f);
        reset();
    }
    void reset()
    {
        for (auto& b : buf) { b.clear(); b.w = 0; }
        det.clear(); n = 0; nextSpawn = 0; lastCentre = -latency;
        for (auto& g : grains) g.on = false;
        voiced = false; period = 0; corr = 0; heldNote = -1; aa1.z = aa2.z = 0;
    }

    static int scaleMask (int scale)
    {
        switch (scale)
        {
            case 1: return 0b101010110101; // major
            case 2: return 0b010110101101; // minor
            case 3: return 0b001010010101; // major pentatonic
            case 4: return 0b010010101001; // minor pentatonic
            case 5: return 0b100110101101; // harmonic minor
            default: return 0b111111111111;
        }
    }

    void detect()
    {
        const double dfs = fs / decim;
        const int maxLag = std::min ((int) (dfs / 75.0), (int) diff.size() - 1);
        const int minLag = std::max (4, (int) (dfs / 1000.0));
        const int win = maxLag + 40;

        float energy = 0;
        for (int i = 0; i < win; ++i) { const float v = det.tap (i); energy += v * v; }
        if (energy < win * 1.0e-6f) { voiced = false; return; }

        // YIN: cumulative-mean-normalised difference
        float running = 0; int best = -1;
        diff[0] = 1;
        for (int lag = 1; lag <= maxLag; ++lag)
        {
            float s = 0;
            for (int i = 0; i < win; ++i) { const float e = det.tap (i) - det.tap (i + lag); s += e * e; }
            running += s;
            diff[(size_t) lag] = running > 0 ? s * (float) lag / running : 1.0f;
        }
        for (int lag = minLag; lag < maxLag; ++lag)
            if (diff[(size_t) lag] < 0.16f)
            {
                while (lag + 1 < maxLag && diff[(size_t) lag + 1] < diff[(size_t) lag]) ++lag;
                best = lag; break;
            }
        if (best < 0) { voiced = false; return; }

        const float a = diff[(size_t) best - 1], b = diff[(size_t) best], c = diff[(size_t) best + 1];
        const float den = a - 2 * b + c;
        const float frac = std::abs (den) > 1.0e-9f ? juce::jlimit (-0.5f, 0.5f, 0.5f * (a - c) / den) : 0.0f;
        const float p = ((float) best + frac) * (float) decim;
        period = voiced && std::abs (p / period - 1.0f) < 0.12f ? lerp (period, p, 0.6f) : p;
        voiced = true;
        detectedMidi = 69.0f + 12.0f * std::log2 ((float) fs / period / 440.0f);
    }

    float correction (int key, int scale)
    {
        const int mask = scaleMask (scale);
        auto ok = [&] (int note) { return ((mask >> (((note - key) % 12 + 12) % 12)) & 1) != 0; };
        int bestNote = (int) std::lround (detectedMidi); float bestD = 99;
        for (int c = (int) std::floor (detectedMidi) - 6; c <= (int) detectedMidi + 7; ++c)
            if (ok (c) && std::abs ((float) c - detectedMidi) < bestD) { bestD = std::abs ((float) c - detectedMidi); bestNote = c; }
        // hysteresis stops the note flickering between two scale steps
        if (heldNote >= 0 && ok (heldNote) && std::abs ((float) heldNote - detectedMidi) < bestD + 0.25f) bestNote = heldNote;
        heldNote = bestNote;
        return (float) bestNote - detectedMidi;
    }

    void spawn (double centre, double srcHalf, double rate, float gain)
    {
        for (auto& g : grains)
            if (! g.on)
            {
                g.on = true; g.pos = centre - srcHalf; g.rate = rate; g.ph = 0;
                g.inc = (float) (rate / (2.0 * srcHalf)); g.gain = gain;
                return;
            }
    }

    // Finds the start offset whose waveform best continues the previous grain
    double alignPoly (double start, double ref, double rate, double newest) const
    {
        const int range = (int) (fs * 0.008); const int pts = 64; const double hopS = fs * 0.006 / pts;
        auto score = [&] (double s)
        {
            float xy = 0, xx = 1.0e-9f;
            for (int j = 0; j < pts; ++j)
            {
                const double o = j * hopS * rate;
                const float x = buf[0].at ((int64_t) (s + o)) + buf[1].at ((int64_t) (s + o));
                const float y = buf[0].at ((int64_t) (ref + o)) + buf[1].at ((int64_t) (ref + o));
                xy += x * y; xx += x * x;
            }
            return xy / std::sqrt (xx);
        };
        double best = start; float bs = -1.0e9f;
        const int step = std::max (2, (int) (fs / 12000.0));
        for (int o = -range; o <= range; o += step)
            if (start + o + fs * 0.006 * rate < newest) { const float sc = score (start + o); if (sc > bs) { bs = sc; best = start + o; } }
        const double coarse = best;
        for (int o = -step + 1; o < step; ++o) { const float sc = score (coarse + o); if (sc > bs) { bs = sc; best = coarse + o; } }
        return best;
    }

    void process (float& l, float& r, bool poly, float semis, float formantSt, float tune, int key, int scale)
    {
        buf[0].push (l); buf[1].push (r);        // sample index n
        const float lp = aa2.lp (aa1.lp (0.5f * (l + r)));
        if (++decimCount >= decim) { decimCount = 0; det.push (lp); }
        if (! poly && ++hop >= (int) (fs * 0.005))
        {
            hop = 0; detect();
            const float target = voiced ? correction (key, scale) * clamp01 (tune * 1.25f) : 0.0f;
            corr += (target - corr) * (voiced ? 0.12f + 0.88f * tune * tune : 0.2f);
            if (! voiced) heldNote = -1;
        }

        if ((double) n >= nextSpawn)
        {
            const double now = (double) n;
            if (poly)
            {
                const double half = fs * 0.024, rate = std::pow (2.0, semis / 12.0), srcHalf = half * rate;
                double centre = now + half - latency;
                centre = std::min (centre, now + 2.0 * half - srcHalf - 4.0 - fs * 0.008 * (std::abs (rate - 1.0) > 1.0e-6 ? 1.0 : 0.0));
                if (std::abs (rate - 1.0) < 1.0e-6) centre = std::floor (centre);
                else centre = alignPoly (centre - srcHalf, lastCentre, rate, now) + srcHalf;
                spawn (centre, srcHalf, rate, 1.0f);
                lastCentre = centre; nextSpawn = now + std::floor (half);
            }
            else
            {
                const double T = voiced ? juce::jlimit (fs / 1100.0, fs / 72.0, (double) period) : std::floor (fs * 0.006);
                const double ratio = voiced ? std::pow (2.0, (semis + corr) / 12.0) : 1.0;
                const double f = std::pow (2.0, formantSt / 12.0);
                const double srcHalf = T * juce::jlimit (1.0, 2.0, f / ratio);
                const double outHalf = srcHalf / f, spacing = T / ratio;
                const double want = now + outHalf - latency;
                double centre = lastCentre + T * std::round ((want - lastCentre) / T);
                const double limit = std::min (now + srcHalf, now + 2.0 * outHalf - srcHalf) - 3.0;
                while (centre > limit) centre -= T;
                // keep the sub-sample spawn time so high notes stay in tune
                const double late = now - nextSpawn;
                spawn (centre + (late < 1.0 ? late * f : 0.0), srcHalf, f, (float) std::sqrt (std::min (1.0, spacing / outHalf)));
                lastCentre = centre;
                nextSpawn = (late < 1.0 ? nextSpawn : now) + spacing;
            }
        }

        float ol = 0, orr = 0;
        for (auto& g : grains)
        {
            if (! g.on) continue;
            const float s = std::sin (kPi * g.ph), w = s * s * g.gain;
            ol += buf[0].atFrac (g.pos) * w; orr += buf[1].atFrac (g.pos) * w;
            g.pos += g.rate; g.ph += g.inc;
            if (g.ph >= 1.0f) g.on = false;
        }
        l = ol; r = orr;
        ++n;
    }
};
} // namespace hc
