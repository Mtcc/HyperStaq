#pragma once
#include "Util.h"

namespace hc
{
// 16-step buffer mangler. Neighbouring steps with the same action tie together.
struct GlitchSeq
{
    enum Action { Off, Chop, Roll, Reverse, TapeStop, OctUp, OctDown, Crush, Mute, NumActions };

    double fs = 48000;
    Ring buf[2];
    int64_t n = 0, start = 0, stepAbs = std::numeric_limits<int64_t>::min();
    int action = Off, run = 1; double stepSamples = 6000, k = 0;
    float last[2] = {}, offs[2] = {}, declick = 0.99f, held[2] = {};
    Smooth amt; int slice = 0;
    std::atomic<int> uiStep { -1 };

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        for (auto& b : buf) b.prepare ((int) (fs * 9.0));
        declick = std::exp (-1.0f / (float) (fs * 0.0012));
        amt.prepare (fs, 5.0f); reset();
    }
    void reset()
    {
        for (auto& b : buf) { b.clear(); b.w = 0; }
        n = 0; action = Off; stepAbs = std::numeric_limits<int64_t>::min();
        for (int c = 0; c < 2; ++c) last[c] = offs[c] = held[c] = 0;
        amt.snap (0);
    }

    static int actionFor (int64_t s, const int* steps, float chance, float autoGlitch)
    {
        const int a = steps[(int) (((s % 16) + 16) % 16)];
        if (a != Off) return hash01 (s, 11) < chance ? a : (int) Off;
        if (autoGlitch > 0.001f && hash01 (s, 23) < autoGlitch * 0.6f)
        {
            static constexpr int pool[] = { Chop, Roll, Reverse, Chop, OctUp, Roll, OctDown, Crush };
            return pool[(int) (hash01 (s, 37) * 7.999f)];
        }
        return Off;
    }

    // ppq is the song position in beats for this exact sample
    void process (float& l, float& r, double ppq, double stepBeats, double beatSamples,
                  const int* steps, bool seqOn, float amount, float chance, float autoGlitch)
    {
        static constexpr int none[16] = {};
        if (! seqOn) steps = none;
        buf[0].push (l); buf[1].push (r);
        amt.set (seqOn ? std::max (amount, clamp01 (autoGlitch * 2.0f)) : clamp01 (autoGlitch * 2.0f));
        const float mix = amt.next();

        const auto s = (int64_t) std::floor (ppq / stepBeats + 1.0e-7);
        bool jump = false;
        if (s != stepAbs)
        {
            const int a = actionFor (s, steps, chance, autoGlitch);
            const bool tie = a == action && a != Off && s == stepAbs + 1 && (((s % 16) + 16) % 16) != 0;
            stepAbs = s; uiStep.store ((int) (((s % 16) + 16) % 16), std::memory_order_relaxed);
            if (! tie)
            {
                action = a; start = n; k = 0; slice = 0; jump = true;
                stepSamples = stepBeats * beatSamples;
                run = 1;
                while (run < 16 && (((s + run) % 16) + 16) % 16 != 0 && actionFor (s + run, steps, chance, autoGlitch) == a) ++run;
            }
        }

        if (mix <= 0.00001f && action == Off) { last[0] = l; last[1] = r; offs[0] = offs[1] = 0; ++n; k += 1; return; }

        const double total = std::min (stepSamples * run, (double) buf[0].size() * 0.45);
        double pos = (double) n; float g = 1.0f; bool crush = false;
        switch (action)
        {
            case Chop: case Roll:
            {
                const double len = std::max (32.0, stepSamples * (action == Chop ? 0.5 : 0.25));
                const int sl = (int) (k / len);
                if (sl != slice) { slice = sl; jump = true; }
                pos = (double) start + (k - sl * len);
                break;
            }
            case Reverse:  pos = (double) start - k; break;
            case TapeStop:
            {
                const double t = std::min (1.0, k / total);
                pos = (double) start + total * (t - 0.5 * t * t);
                g = (float) std::min (1.0, (1.0 - t) * 8.0);
                break;
            }
            case OctUp:    pos = (double) start - total + 2.0 * k; break;
            case OctDown:  pos = (double) start + 0.5 * k; break;
            case Crush:    crush = true; break;
            case Mute:     g = 0.0f; break;
            default: break;
        }
        pos = std::min (pos, (double) n);

        float in[2] = { l, r }, *out[2] = { &l, &r };
        const int hold = std::max (1, (int) (fs / 4000.0));
        for (int c = 0; c < 2; ++c)
        {
            float w;
            if (crush)
            {
                if (((int64_t) k) % hold == 0) held[c] = std::round (in[c] * 7.0f) / 7.0f;
                w = held[c];
            }
            else w = (pos >= (double) n - 2.0 ? buf[c].at ((int64_t) std::llround (pos)) : buf[c].atFrac (pos)) * g;
            if (jump) offs[c] = last[c] - w;      // carry the discontinuity, then decay it
            w += offs[c]; offs[c] *= declick;
            if (std::abs (offs[c]) < 1.0e-6f) offs[c] = 0;
            last[c] = w;
            *out[c] = action == Off && offs[c] == 0 ? in[c] : lerp (in[c], w, mix);
        }
        ++n; k += 1;
    }
};
} // namespace hc
