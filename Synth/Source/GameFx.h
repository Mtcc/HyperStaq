#pragma once
#include "Voice.h"

namespace hb
{
// Glitch steps that add their own sound, tuned to the note being played.
// HyperBloom gets an arcade cabinet, the botanical build gets a forest.
struct EventFx
{
    enum Kind { Coin, Jump, PowerUp, Laser, Boom, Warp };          // Drip, Chirp, Crackle, Gust, Cricket, Knock in the forest
    double fs = 48000; int64_t last = std::numeric_limits<int64_t>::min(); int kind = -1; int64_t n = 0; double len = 6000; float root = 72, ph = 0, ph2 = 0, hz = 440, duty = 0.5f, env = 0, lfsr = 0, z1 = 0, z2 = 0, duckNow = 1, panL = 0.7f, panR = 0.7f; uint32_t reg = 0x7fff; Noise rng; int frame = -1, bits = 0; int64_t stepKey = 0; hc::Smooth level;
    void prepare (double rate) { fs = rate; reset(); level.prepare (fs, 8); level.snap (0); }
    void reset() { last = std::numeric_limits<int64_t>::min(); kind = -1; env = 0; duckNow = 1; z1 = z2 = 0; }

    // Returns the step effect playing now, for the screen
    int process (float& l, float& r, double beat, double stepBeats, double beatSamples, const int* steps, bool on, float chance, float amount, float note, bool playing)
    {
        const auto s = (int64_t) std::floor (beat / stepBeats + 1.0e-7);
        if (s != last)
        {
            last = s; const int a = on ? hc::GlitchSeq::actionFor (s, steps, chance, 0) : 0;
            if (a >= kFirstEvent && playing) { kind = a - kFirstEvent; n = 0; len = stepBeats * beatSamples; root = note; while (root < 66) root += 12; while (root >= 78) root -= 12; ph = ph2 = 0; frame = -1; reg = 0x7fff; stepKey = s; rng.s = 0x1234567u + (uint32_t) (s & 0xffff) * 2654435u; const float p = 0.5f + 0.35f * (hc::hash01 (s, 71) * 2 - 1); panL = std::sqrt (1 - p); panR = std::sqrt (p); }
        }
        level.set (amount); const float lv = level.next(); float y = 0; if (kind >= 0) { y = voice(); ++n; if (n > (int64_t) (fs * 1.2)) kind = -1; }
        const float duck = kind >= 0 && n < (int64_t) len ? 1.0f - 0.55f * std::min (1.0f, lv * 1.5f) : 1.0f; duckNow += (duck - duckNow) * (float) (1.0 / (fs * 0.004)); if (std::abs (duckNow - 1) < 1.0e-5f && duck == 1.0f) duckNow = 1;
        if (duckNow != 1) { l *= duckNow; r *= duckNow; } l += y * lv * panL; r += y * lv * panR; return kind >= 0 && n < (int64_t) len ? kind + kFirstEvent : 0;
    }

private:
    static float midiHz (float m) { return 440.0f * std::exp2 ((m - 69.0f) / 12.0f); }
   #if ! BOTANICA
    float voice()
    {
        // Old consoles changed pitch and volume once per screen frame, so this does too
        const float t = (float) ((double) n / fs); const int f = (int) (t * 60.0f); if (f != frame) { frame = f; update (f); }
        if (kind == Boom) { const float dt = hz / (float) fs; ph += dt; while (ph >= 1) { ph -= 1; const uint32_t b = (reg ^ (reg >> 1)) & 1u; reg = (reg >> 1) | (b << 14); } z1 += (((reg & 1u) != 0 ? 1.0f : -1.0f) - z1) * std::min (1.0f, dt * 6 + 0.05f); return smooth (z1 * env * 0.75f); }
        const float dt = std::min (0.4f, hz / (float) fs), y = (ph < duty ? 1.0f : -1.0f) + blep (ph, dt) - blep (wrap (ph + 1.0f - duty), dt) - (2 * duty - 1); ph += dt; if (ph >= 1) ph -= 1; return smooth (y * env * 0.5f);
    }
    float smooth (float x) { z2 += (x - z2) * 0.75f; return z2; }
    void update (int f)
    {
        const float four = 15.0f; auto vol = [&] (float v) { env = std::floor (juce::jlimit (0.0f, 1.0f, v) * four + 0.5f) / four; };
        switch (kind)
        {
            case Coin:    duty = 0.5f; hz = midiHz (root + (f < 5 ? 12.0f : 19.0f)); vol (f < 5 ? 0.9f : 1.0f - (float) (f - 5) / 22.0f); break;
            case Jump:    duty = 0.25f; hz = midiHz (root - 5 + 24.0f * std::pow (std::min (1.0f, (float) f / 11.0f), 1.6f)); vol (1.0f - (float) f / 13.0f); break;
            case PowerUp: { static constexpr int up[8] = { 0, 4, 7, 12, 7, 12, 16, 24 }; const int i = f / 2; duty = (f & 1) != 0 ? 0.25f : 0.5f; hz = midiHz (root + (float) up[std::min (7, i)]); vol (i < 8 ? 0.9f : 0.9f - (float) (f - 16) / 9.0f); break; }
            case Laser:   duty = 0.125f; hz = midiHz (root + 31 - 48.0f * std::sqrt (std::min (1.0f, (float) f / 13.0f))); vol (1.1f - (float) f / 13.0f); break;
            case Boom:    hz = 9000.0f * std::pow (0.86f, (float) f); vol (1.05f - (float) f / 26.0f); break;
            default:      duty = 0.5f; hz = midiHz (root + ((f / 2) % 2 == 0 ? 12.0f : 0.0f) - (float) (f / 4) * 2.0f); vol (1.0f - (float) f / 24.0f); break;
        }
    }
   #else
    float voice()
    {
        const float t = (float) ((double) n / fs), dt = 1.0f / (float) fs; auto osc = [&] (float f) { ph += f * dt; if (ph >= 1) ph -= 1; return std::sin (kTau * ph); }; const float v = hc::hash01 (stepKey, 5);
        switch (kind)
        {
            case Coin:    { const float f = midiHz (root + 7 + 5 * std::floor (v * 3)) * (1.0f + 1.1f * std::min (1.0f, t * 16.0f)); return osc (f) * std::exp (-t * 26.0f) * std::min (1.0f, t * 900.0f) * 0.9f; }                                      // drip: a bubble closing, so the pitch rises
            case Jump:    { const int k = (int) (t / 0.075f); const float u = t / 0.075f - (float) k; if (k > 2 + (int) (v * 2)) return 0; const float h = hc::hash01 (stepKey * 8 + k, 3), f = midiHz (root + 24 + 7 * h) * (1.0f + (h > 0.5f ? 0.35f : -0.28f) * u + 0.03f * std::sin (kTau * 38 * t)); return osc (std::min (f, 9000.0f)) * std::pow (std::sin (kPi * std::min (1.0f, u * 1.25f)), 2.0f) * 0.45f * (u < 0.8f ? 1.0f : 0.0f); }
            case PowerUp: { if ((rng.next() * 0.5f + 0.5f) < 42.0f * dt * std::exp (-t * 5.0f)) { env = 0.4f + 0.6f * std::abs (rng.next()); hz = 900 + 2600 * std::abs (rng.next()); } env *= 1.0f - 520.0f * dt; return resonate (rng.next() * env, hz, 5) * 2.6f; }      // twigs
            case Laser:   { const float e = std::sin (kPi * std::min (1.0f, t / 0.9f)); return resonate (rng.next() * e * e, midiHz (root) * (0.8f + 0.9f * e), 9) * 0.55f; }
            case Boom:    { const float p = std::fmod (t, 0.13f), chirp = p < 0.055f && t < 0.62f ? std::pow (std::sin (kPi * std::fmod (p, 0.0183f) / 0.0183f), 2.0f) : 0.0f; return osc (4100.0f + 500 * v) * chirp * 0.28f; }
            default:      { const float f = midiHz (root - 12), a = osc (f), b = std::sin (kTau * (ph2 += f * 2.41f * dt)); return (a * std::exp (-t * 30.0f) + 0.55f * b * std::exp (-t * 55.0f) + rng.next() * 0.35f * std::exp (-t * 400.0f)) * 0.9f; }
        }
    }
    float resonate (float x, float f, float q) { const float g = std::tan (kPi * std::min (f, (float) fs * 0.4f) / (float) fs), k = 1.0f / q, a1 = 1.0f / (1.0f + g * (g + k)), v3 = x - z2, v1 = a1 * (z1 + g * v3), v2 = z2 + g * v1; z1 = 2 * v1 - z1; z2 = 2 * v2 - z2; return v1 * k * 3.0f; }
   #endif
};
} // namespace hb
