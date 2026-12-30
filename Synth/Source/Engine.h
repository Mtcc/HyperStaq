#pragma once
#include "GameFx.h"

namespace hb
{
// Halves the internal rate with a 63-tap half-band filter
struct Decimator
{
    static constexpr int N = 63; float h[N] = {}, z[2][N * 2] = {}; int w = 0;
    Decimator()
    {
        double sum = 0; auto bess = [] (double x) { double s = 1, t = 1; for (int k = 1; k < 24; ++k) { t *= (x / 2 / k) * (x / 2 / k); s += t; } return s; };
        for (int i = 0; i < N; ++i) { const int m = i - N / 2; const double sinc = m == 0 ? 0.5 : std::sin (juce::MathConstants<double>::pi * m / 2) / (juce::MathConstants<double>::pi * m), q = (double) m / (N / 2 + 1); h[i] = (float) (sinc * bess (7.5 * std::sqrt (1 - q * q)) / bess (7.5)); sum += h[i]; }
        for (auto& x : h) x /= (float) sum;
    }
    void reset() { for (auto& c : z) std::fill (std::begin (c), std::end (c), 0.0f); w = 0; }
    void push (float l, float r) { w = (w + N - 1) % N; z[0][w] = z[0][w + N] = l; z[1][w] = z[1][w + N] = r; }
    float read (int c) const { const float* x = z[c] + w; float s = h[N / 2] * x[N / 2]; for (int i = 0; i < N / 2; i += 2) s += h[i] * (x[i] + x[N - 1 - i]); return s; }
};

struct Engine
{
    static constexpr int kVoices = 16, kTick = 32;
    double fs = 48000, vfs = 96000; int over = 2, osLat = 0;
    Voice voices[kVoices]; uint32_t clock = 0; float lastPitch = 60;
    Decimator dec; std::unique_ptr<juce::dsp::Oversampling<float>> os; hc::Crusher crusher; hc::GlitchSeq seq; EventFx events; hc::Hyper hyper; hc::Echo echo; hc::Halo halo; hc::Gloss gloss; hc::Limiter lim; hc::DcBlock dc[2], dcOut[2]; hc::Ring wow[2], osDelay[2];
    hc::Smooth sDrive, sDriveOn, sBits, sDown, sWidth, sOut, sWow, sTalk; Formants talk[2]; float talkPos = 0.5f, wowPh = 0, vibPh = 0;
    float rmsIn = 0, rmsOut = 0, agc = 1, rmsK = 0;

    // keyboard state
    struct Key { int note; float vel; }; Key keys[64]; int numKeys = 0; bool physical[128] = {}; int played[128][6]; int numPlayed[128] = {}; bool pedal = false; float bendPos = 0, wheel = 0, touch = 0; int lastMode = 0; bool lastArp = false;
    // arp state
    int64_t arpStep = std::numeric_limits<int64_t>::min(); int arpCount = 0, arpNotes[12] = {}, arpNum = 0, ratchet = 0; double arpOff = 0, ratAt = 0, ratLen = 0; float arpVel = 1; bool arpSounding = false, arpFresh = false;

    std::atomic<float> uiMod[kNumDests] = {}, uiGr { 0 }; std::atomic<int> uiArp { -1 }, uiVoices { 0 }, uiFx { 0 }, uiHits { 0 }; std::atomic<uint32_t> uiKeys[4] = {};

    void prepare (double rate)
    {
        fs = rate; over = fs < 80000 ? 2 : 1; vfs = fs * over;
        for (int i = 0; i < kVoices; ++i) voices[i].prepare (vfs, i);
        os = std::make_unique<juce::dsp::Oversampling<float>> (2, 2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true); os->initProcessing (kTick); osLat = (int) std::lround (os->getLatencyInSamples());
        crusher.prepare (fs); seq.prepare (fs); events.prepare (fs); hyper.prepare (fs); echo.prepare (fs); halo.prepare (fs); gloss.prepare (fs); lim.prepare (fs); dec.reset();
        for (int c = 0; c < 2; ++c) { dc[c].prepare (fs); dcOut[c].prepare (fs); wow[c].prepare ((int) (fs * 0.03)); osDelay[c].prepare (osLat + kTick + 8); talk[c].reset(); }
        for (auto* s : { &sDrive, &sDriveOn, &sBits, &sDown, &sWidth, &sOut, &sWow, &sTalk }) s->prepare (fs, 12);
        sDrive.snap (0); sDriveOn.snap (0); sBits.snap (16); sDown.snap (1); sWidth.snap (1); sOut.snap (1); sWow.snap (0); sTalk.snap (0);
        rmsK = 1 - std::exp (-1.0f / (float) (fs * 0.12)); rmsIn = rmsOut = 0; agc = 1; wowPh = vibPh = 0; clock = 0;
        numKeys = 0; pedal = false; std::fill (std::begin (physical), std::end (physical), false); std::fill (std::begin (numPlayed), std::end (numPlayed), 0); bendPos = wheel = touch = 0; stopArp(); arpStep = std::numeric_limits<int64_t>::min();
        for (auto& m : uiMod) m.store (-1.0f);
        lastArp = false; lastMode = 0; arpFresh = false; talkPos = 0.5f;
    }
    int latency() const { return osLat + lim.latency() + (over == 2 ? 15 : 0); }

    //============================================================================== voices
    Voice& allocate()
    {
        Voice* best = nullptr; for (auto& v : voices) if (! v.active()) return v;
        for (auto& v : voices) if (! v.held && ! v.sustained && ! v.pending && (best == nullptr || v.amp.v < best->amp.v)) best = &v;
        if (best == nullptr) for (auto& v : voices) if (best == nullptr || (int32_t) (v.age - best->age) < 0) best = &v;
        return *best;
    }
    void voiceOn (int n, float vel, const Patch& p)
    {
        n = juce::jlimit (0, 127, n);
        if (p.mode > 0.5f)
        {
            auto& v = voices[0]; const bool sounding = v.active() && v.held;
            if (sounding && p.mode > 1.5f) v.legato (n);
            else if (sounding) v.retrigger (n, vel);
            else v.start (n, vel, p.glide > 0.5f ? lastPitch : (float) n, ++clock);
        }
        else
        {
            for (auto& v : voices) if (v.active() && v.note == n) v.release();       // same key twice: let the old one ring out
            allocate().start (n, vel, p.glide > 0.5f ? lastPitch : (float) n, ++clock);
        }
        lastPitch = (float) n; uiHits.fetch_add (1, std::memory_order_relaxed);
    }
    void voiceOff (int n) { for (auto& v : voices) if (v.held && v.note == n) { if (pedal) { v.held = false; v.sustained = true; } else v.release(); } }

    static int scaleMask (int s) { static constexpr int m[5] = { 0b101010110101, 0b010110101101, 0b100110101101, 0b011010101101, 0b010110101011 }; return m[juce::jlimit (0, 4, s)]; }
    // One finger in, a chord that fits the key out
    static int buildChord (int root, const Patch& p, int* out)
    {
        const int mode = (int) p.chord; int n = 0; out[n++] = root; if (mode == 0) return n;
        if (mode == 1) { out[n++] = root + 12; return n; }
        const int key = (int) p.key, mask = scaleMask ((int) p.scale); auto in = [&] (int x) { return ((mask >> (((x - key) % 12 + 12) % 12)) & 1) != 0; };
        auto third = [&] (int from) { const int a = from + 3, b = from + 4; return in (a) || ! in (b) ? a : b; };       // stack of in-key thirds
        const int t = third (root), f = in (t + 3) && ! in (root + 7) ? t + 3 : root + 7, s = third (f), ni = third (s);
        switch (mode)
        {
            case 2: out[n++] = f; out[n++] = root + 12; break;
            case 3: out[n++] = t; out[n++] = f; break;
            case 4: out[n++] = t; out[n++] = f; out[n++] = s; break;
            case 5: out[n++] = t; out[n++] = f; out[n++] = s; out[n++] = ni; break;
            default: out[n++] = f; out[n++] = t + 12; out[n++] = s + 12; out[n++] = root - 12; break;
        }
        return n;
    }

    void keyOn (int note, float vel, const Patch& p)
    {
        const bool first = numKeys == 0;
        if (p.arpHold > 0.5f && p.arpOn > 0.5f) { bool any = false; for (bool b : physical) any |= b; if (! any) clearKeys(); }     // a new chord replaces the held one
        if (physical[note]) keyOff (note, p, true);
        physical[note] = true; numPlayed[note] = p.mode > 0.5f && p.arpOn < 0.5f ? (played[note][0] = note, 1) : buildChord (note, p, played[note]);
        for (int i = 0; i < numPlayed[note]; ++i)
        {
            const int n = played[note][i] = juce::jlimit (0, 127, played[note][i]); bool dup = false; for (int k = 0; k < numKeys; ++k) dup |= keys[k].note == n; if (dup && p.arpOn > 0.5f) continue;
            if (numKeys < 64) keys[numKeys++] = { n, vel };
            if (p.arpOn < 0.5f) voiceOn (n, vel, p);
        }
        if (first || numKeys == numPlayed[note]) arpFresh = true;
    }
    void keyOff (int note, const Patch& p, bool force = false)
    {
        if (! physical[note]) return; physical[note] = false;
        if (p.arpOn > 0.5f && (p.arpHold > 0.5f || pedal) && ! force) return;
        dropKey (note);
        if (p.arpOn > 0.5f) return;
        if (p.mode > 0.5f && numKeys > 0) { const auto& k = keys[numKeys - 1]; if (voices[0].note != k.note) { if (p.mode > 1.5f) voices[0].legato (k.note); else voices[0].retrigger (k.note, k.vel); lastPitch = (float) k.note; } }
        else if (p.mode > 0.5f) { if (pedal) { voices[0].sustained = true; voices[0].held = false; } else voices[0].release(); }
        else for (int i = 0; i < numPlayed[note]; ++i) { bool still = false; for (int k = 0; k < numKeys; ++k) still |= keys[k].note == played[note][i]; if (! still) voiceOff (played[note][i]); }
    }
    void dropKey (int note)
    {
        for (int i = 0; i < numPlayed[note]; ++i) for (int k = numKeys; --k >= 0;) if (keys[k].note == played[note][i]) { bool shared = false; for (int o = 0; o < 128; ++o) if (o != note && physical[o]) for (int q = 0; q < numPlayed[o]; ++q) shared |= played[o][q] == keys[k].note; int same = 0; for (int q = 0; q < numKeys; ++q) same += keys[q].note == keys[k].note; if (! shared || same > 1) { for (int q = k; q < numKeys - 1; ++q) keys[q] = keys[q + 1]; --numKeys; } break; }
    }
    void clearKeys() { numKeys = 0; }
    void allOff (bool hard) { std::fill (std::begin (physical), std::end (physical), false); clearKeys(); stopArp(); pedal = false; for (auto& v : voices) { if (hard) v.reset(); else if (v.active()) v.release(); } }

    void midi (const juce::MidiMessage& m, const Patch& p)
    {
        if (m.isNoteOn()) keyOn (m.getNoteNumber(), m.getFloatVelocity(), p);
        else if (m.isNoteOff()) keyOff (m.getNoteNumber(), p);
        else if (m.isPitchWheel()) bendPos = (float) (m.getPitchWheelValue() - 8192) / 8192.0f;
        else if (m.isChannelPressure()) touch = (float) m.getChannelPressureValue() / 127.0f;
        else if (m.isAftertouch()) touch = (float) m.getAfterTouchValue() / 127.0f;
        else if (m.isController() && m.getControllerNumber() == 1) wheel = (float) m.getControllerValue() / 127.0f;
        else if (m.isSustainPedalOn()) pedal = true;
        else if (m.isSustainPedalOff()) { pedal = false; for (auto& v : voices) if (v.sustained) v.release(); if (p.arpOn > 0.5f && p.arpHold < 0.5f) for (int n = 0; n < 128; ++n) if (! physical[n] && numPlayed[n] > 0) dropKey (n); }
        else if (m.isAllNotesOff()) allOff (false);
        else if (m.isAllSoundOff()) allOff (true);
    }

    //============================================================================== arp
    void stopArp() { if (arpSounding) for (int i = 0; i < arpNum; ++i) for (auto& v : voices) if (v.held && v.note == arpNotes[i]) v.release(); arpSounding = false; arpNum = 0; ratchet = 0; }
    static double stepStart (int64_t s, double len, float swing) { return (double) s * len + ((s & 1) != 0 ? swing * 0.66 * len : 0.0); }
    void arpFire (const Patch& p, int octave, float vel)
    {
        int sorted[64]; for (int i = 0; i < numKeys; ++i) sorted[i] = keys[i].note; const int mode = (int) p.arpMode, octs = juce::jlimit (1, 4, (int) p.arpOct), total = numKeys * octs; if (mode != 3) std::sort (sorted, sorted + numKeys);
        const int c = arpCount++; int idx = 0; float kv = 0.8f; for (int i = 0; i < numKeys; ++i) kv = i == 0 ? keys[0].vel : std::max (kv, keys[i].vel);
        auto at = [&] (int i) { return sorted[i % numKeys] + 12 * (i / numKeys) + octave * 12; };
        arpNum = 0;
        if (mode == 5) { const int o = c % octs; for (int i = 0; i < std::min (numKeys, 12); ++i) arpNotes[arpNum++] = juce::jlimit (0, 127, sorted[i] + 12 * (o + octave)); }
        else
        {
            if (mode == 1) idx = total - 1 - c % total; else if (mode == 2) { const int span = std::max (1, total * 2 - 2), q = c % span; idx = q < total ? q : span - q; } else if (mode == 4) idx = std::min (total - 1, (int) (hc::hash01 (arpStep * 8 + ratchet, 91) * (float) total)); else idx = c % total;
            arpNotes[arpNum++] = juce::jlimit (0, 127, at (idx));
        }
        for (int i = 0; i < arpNum; ++i) voiceOn (arpNotes[i], std::min (1.0f, kv * vel), p);
        arpSounding = true; arpVel = vel;
    }
    // Handles everything due at this beat, then returns the beat of the next thing to do
    double arp (const Patch& p, double beat)
    {
        const bool on = p.arpOn > 0.5f;
        if (! on) { uiArp.store (-1, std::memory_order_relaxed); return 1.0e12; }
        const double len = kArpBeats[juce::jlimit (0, 5, (int) p.arpRate)], eps = 1.0e-7; auto s = (int64_t) std::floor (beat / len + eps); if (beat + eps < stepStart (s, len, p.arpSwing)) --s;
        const double begin = stepStart (s, len, p.arpSwing), next = stepStart (s + 1, len, p.arpSwing); auto type = [&] (int64_t k) { return (int) p.arpStep[(int) (((k % 16) + 16) % 16)]; };
        if (numKeys == 0) { stopArp(); arpStep = s; uiArp.store (-1, std::memory_order_relaxed); return next; }
        bool fire = s != arpStep;
        if (arpFresh) { arpFresh = false; arpCount = 0; fire = beat - begin < 0.55 * (next - begin); arpStep = s; }      // a slightly late chord still catches this step
        if (arpSounding && (beat + eps >= arpOff || beat < arpOff - 20 * len) && ! (fire && type (s) == tTie)) stopArpNotes (p);
        if (fire)
        {
            if (s != arpStep + 1 && arpStep != s) ratchet = 0;
            arpStep = s; uiArp.store ((int) (((s % 16) + 16) % 16), std::memory_order_relaxed); const int t = type (s); ratchet = 0;
            auto offFor = [&] { return type (s + 1) == tTie ? next + 0.01 * len : begin + std::max (0.05f, p.arpGate) * (next - begin) - (p.arpGate > 0.99f ? -0.01 * len : 0.0); };
            if (t == tTie) arpOff = offFor();
            else if (t == tRest) stopArpNotes (p);
            else { if (p.mode < 1.5f || p.arpGate < 0.99f) stopArpNotes (p); arpFire (p, t == tOctUp ? 1 : 0, t == tAccent ? 1.3f : 0.85f); arpOff = offFor(); if (t == tRatchet) { ratchet = 2; ratLen = (next - begin) / 3; ratAt = begin + ratLen; arpOff = begin + ratLen * 0.7; } }
        }
        else if (ratchet > 0 && beat + eps >= ratAt) { --ratchet; stopArpNotes (p); --arpCount; arpFire (p, 0, 0.75f); arpOff = ratAt + ratLen * 0.7; ratAt += ratLen; }
        double due = next; if (arpSounding && arpOff > beat) due = std::min (due, arpOff); if (ratchet > 0) due = std::min (due, ratAt); return due;
    }
    void stopArpNotes (const Patch&) { if (arpSounding) for (int i = 0; i < arpNum; ++i) for (auto& v : voices) if (v.held && v.note == arpNotes[i]) v.release(); arpSounding = false; }

    //============================================================================== audio
    void process (float* L, float* R, int total, const juce::MidiBuffer& mid, const Patch& p, double bpm, double beats)
    {
        if ((int) p.mode != lastMode) { lastMode = (int) p.mode; for (auto& v : voices) if (v.active()) v.release(); stopArp(); if (p.arpOn < 0.5f) clearKeys(); }
        if (const bool on = p.arpOn > 0.5f; on != lastArp) { lastArp = on; stopArp(); clearKeys(); std::fill (std::begin (physical), std::end (physical), false); for (auto& v : voices) if (v.active()) v.release(); arpStep = std::numeric_limits<int64_t>::min(); }     // before any MIDI, so keys in this block count
        const double perSample = bpm / 60.0 / fs; auto it = mid.begin(); const auto end = mid.end();
        for (int o = 0; o < total;)
        {
            while (it != end && (*it).samplePosition <= o) { midi ((*it).getMessage(), p); ++it; }
            const double now = beats + o * perSample, due = arp (p, now); int n = std::min (kTick, total - o);
            if (it != end) n = std::min (n, std::max (1, (*it).samplePosition - o));
            if (due < now + n * perSample) n = juce::jlimit (1, n, (int) std::ceil ((due - now) / perSample));
            tick (L + o, R + o, n, p, bpm, now); o += n;
        }
        while (it != end) { midi ((*it).getMessage(), p); ++it; }
        int cnt = 0; uint32_t bits[4] = {}; for (auto& v : voices) if (v.active()) { ++cnt; if (v.held || v.sustained) bits[(v.note >> 5) & 3] |= 1u << (v.note & 31); } uiVoices.store (cnt, std::memory_order_relaxed); for (int i = 0; i < 4; ++i) uiKeys[i].store (bits[i], std::memory_order_relaxed);
    }

    void tick (float* L, float* R, int n, const Patch& p, double bpm, double beats)
    {
        const double beatSamples = fs * 60.0 / bpm; Common c {}; c.p = &p; c.fs = vfs; c.beats = beats;
        for (int i = 0; i < 2; ++i) c.lfo[i] = lfoValue ((int) p.lfoShape[i], beats, kLfoBeats[juce::jlimit (0, 10, (int) p.lfoRate[i])], 101 + i);
        c.wheel = wheel; c.touch = touch; c.bendSt = bendPos * p.bend; c.drift = lfoValue (6, beats, 4, 777); vibPh = wrap (vibPh + (float) (p.vibRate * n / fs)); c.vibPh = vibPh;
        c.cutMul = std::exp2 (1.6f * p.bloom - 3.2f * p.melt);

        float vl[kTick * 2] = {}, vr[kTick * 2] = {}; const int N = n * over; Voice* lead = nullptr;
        for (auto& v : voices) if (v.active()) { v.render (c, vl, vr, N); if (lead == nullptr || (int32_t) (v.age - lead->age) > 0) lead = &v; }
        for (int i = 0; i < n; ++i)
        {
            if (over == 2) { dec.push (vl[i * 2], vr[i * 2]); dec.push (vl[i * 2 + 1], vr[i * 2 + 1]); L[i] = dec.read (0); R[i] = dec.read (1); }
            else { L[i] = vl[i]; R[i] = vr[i]; }
        }

        // shared effects follow the newest voice, or the plain knobs when nothing plays
        float v[kNumDests]; { Voice& s = lead != nullptr ? *lead : idle; if (lead == nullptr) { s.note = 60; s.vel = 0; s.modulate (c); } for (int d = 0; d < kNumDests; ++d) { v[d] = s.live[d]; uiMod[d].store (s.modded[d] ? p.range[d]->convertTo0to1 (v[d]) : -1.0f, std::memory_order_relaxed); } }
        float size = p.haloSize, det = p.hyperDetune, glo = p.gloss, wowAmt = 0, autoGlitch = 0; auto up = [] (float& x, float t, float a) { if (t > x) x = lerp (x, t, a); };
        if (const float a = p.bloom; a > 0.0005f) { up (v[dHyper], 0.7f, a); up (det, 0.5f, a); up (v[dHalo], 0.42f, a); up (size, 0.7f, a); up (v[dShim], 0.6f, a); up (glo, 0.45f, a); up (v[dWidth], 1.35f, a); }
        if (const float a = p.wreck; a > 0.0005f) { up (v[dDrive], 28.0f, a); if (v[dBits] > 5) v[dBits] = lerp (v[dBits], 5.0f, a); up (v[dDown], 5.0f, a * a); up (glo, 0.7f, a); autoGlitch = std::max (0.0f, a - 0.35f) * 0.9f; }
        if (const float a = p.melt;  a > 0.0005f) { wowAmt = a; up (v[dHalo], 0.5f, a); up (size, 0.85f, a); up (v[dEcho], 0.2f, a); }

        sDrive.set (v[dDrive]); sDriveOn.set (v[dDrive] > 0.05f ? 1.0f : 0.0f); sBits.set (v[dBits]); sDown.set (v[dDown]); sWidth.set (v[dWidth]); sOut.set (hc::dbToGain (p.outGain)); sWow.set (wowAmt); sTalk.set (p.talk);
        hyper.set (v[dHyper], det); echo.set (v[dEcho], p.echoFb, (float) std::min (fs * 6.0, kEchoBeats[juce::jlimit (0, 10, (int) p.echoTime)] * beatSamples)); halo.set (v[dHalo], size, v[dShim]); gloss.amt.set (glo);

        // TALK: a talkbox that speaks a new vowel every half beat, the same way on every bounce
        const bool talking = p.talk > 0.0005f || ! sTalk.isZero(); Formants::Coef tc {};
        if (talking) { const auto k = (int64_t) std::floor (beats * 2 + 1.0e-7); talkPos += (hc::hash01 (k, 55) - talkPos) * (1.0f - std::exp (-(float) n / (float) (fs * 0.022))); tc = Formants::make (fs, vowelAt (talkPos), 1.05f, 60); }
        for (int i = 0; i < n; ++i) { const float t = sTalk.next(); if (talking) { const float a = talk[0].process (L[i], tc) * 5.0f, b = talk[1].process (R[i], tc) * 5.0f; L[i] = lerp (L[i], a, t); R[i] = lerp (R[i], b, t); } }

        // SMASH at 4x, level matched, then CRUSH
        float pre[2][kTick]; for (int i = 0; i < n; ++i) { pre[0][i] = L[i]; pre[1][i] = R[i]; osDelay[0].push (L[i]); osDelay[1].push (R[i]); }
        {
            const float on0 = sDriveOn.v, g0 = hc::dbToGain (sDrive.v); for (int i = 0; i < n; ++i) { sDrive.next(); sDriveOn.next(); } const float on1 = sDriveOn.v, g1 = hc::dbToGain (sDrive.v);
            float* io[2] = { L, R }; juce::dsp::AudioBlock<float> block (io, 2, (size_t) n); auto ups = os->processSamplesUp (block); const int M = n * 4;
            if (on0 > 0 || on1 > 0) for (size_t ch = 0; ch < 2; ++ch) { float* d = ups.getChannelPointer (ch); for (int i = 0; i < M; ++i) d[i] = hc::Shaper::shape ((int) p.driveMode, d[i] * lerp (g0, g1, (float) (i + 1) / (float) M)); }
            os->processSamplesDown (block);
            for (int i = 0; i < n; ++i) { const float t = lerp (on0, on1, (float) (i + 1) / (float) n), a = osDelay[0].tap (n - 1 - i + osLat), b = osDelay[1].tap (n - 1 - i + osLat); L[i] = lerp (a, dc[0].process (t > 0 ? L[i] : 0), t); R[i] = lerp (b, dc[1].process (t > 0 ? R[i] : 0), t); }
        }
        for (int i = 0; i < n; ++i) crusher.process (L[i], R[i], sBits.next(), sDown.next(), 0.0f);
        const bool colour = sDriveOn.v > 0 || sBits.v < 15.99f; for (int i = 0; i < n; ++i) { rmsIn += (pre[0][i] * pre[0][i] + pre[1][i] * pre[1][i] - rmsIn) * rmsK; rmsOut += (L[i] * L[i] + R[i] * R[i] - rmsOut) * rmsK; }
        const float want = colour ? (rmsIn > 1.0e-7f && rmsOut > 1.0e-7f ? juce::jlimit (0.02f, 1.6f, std::sqrt (rmsIn / rmsOut) * 1.15f) : hc::dbToGain (-0.6f * sDrive.v)) : 1.0f, ag0 = agc; agc += (want - agc) * (1.0f - std::exp (-(float) n / (float) (fs * 0.03)));

        float gr = 0; int fxNow = 0; const int* st = stepsAsInt (p); const double sb = kStepBeats[juce::jlimit (0, 2, (int) p.glitchRate)]; const float evNote = lead != nullptr ? (float) lead->note + p.pitch : 69.0f;
        for (int i = 0; i < n; ++i)
        {
            const float ag = lerp (ag0, agc, (float) (i + 1) / (float) n); float l = L[i] * ag, r = R[i] * ag;
            seq.process (l, r, beats + i / beatSamples, sb, beatSamples, st, p.glitchOn > 0.5f, v[dGlitch], p.glitchChance, autoGlitch); fxNow = events.process (l, r, beats + i / beatSamples, sb, beatSamples, st, p.glitchOn > 0.5f, p.glitchChance, p.eventAmt * v[dGlitch] * 0.5f, evNote, lead != nullptr);
            const float w = sWow.next(); wow[0].push (l); wow[1].push (r);
            if (w > 0) { wowPh = wrap (wowPh + (float) (0.8 / fs)); const float m = 0.5f + 0.32f * std::sin (kTau * wowPh) + 0.18f * std::sin (kTau * (wowPh * 3 + 0.2f)), d = 1.0f + m * w * (float) (fs * 0.014), x = std::min (1.0f, w * 20); l = lerp (l, wow[0].tapFrac (d), x); r = lerp (r, wow[1].tapFrac (d), x); }
            hyper.process (l, r); echo.process (l, r); halo.process (l, r); gloss.process (l, r);
            const float wd = sWidth.next(), og = sOut.next(), mid2 = 0.5f * (l + r), sd = 0.5f * (l - r) * wd; l = dcOut[0].process ((mid2 + sd) * og); r = dcOut[1].process ((mid2 - sd) * og);
            lim.process (l, r, p.limiter > 0.5f); gr = std::max (gr, lim.reduction); L[i] = l; R[i] = r;
        }
        uiGr.store (gr, std::memory_order_relaxed); uiFx.store (fxNow > 0 ? fxNow : p.glitchOn > 0.5f && lead != nullptr && seq.action > 0 && seq.action < kFirstEvent ? seq.action : 0, std::memory_order_relaxed);
    }
    const int* stepsAsInt (const Patch& p) { for (int i = 0; i < kNumSteps; ++i) stepsI[i] = (int) p.step[i]; return stepsI; }
    int stepsI[kNumSteps] = {}; Voice idle;
};
} // namespace hb
