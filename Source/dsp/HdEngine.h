#pragma once
#include "../Params.h"
#include "Colour.h"
#include "GlitchSeq.h"
#include "Vox.h"

namespace hc
{
struct HdIn
{
    float base[kNumDests] = {};                       // plain (un-normalised) values
    const juce::NormalisableRange<float>* range[kNumDests] = {};
    bool  clipPre = true, autoGain = true, limiter = true, voxOn = false, voxPoly = false, glitchOn = false;
    int   driveMode = 0, key = 0, scale = 0, gateRate = 3, glitchRate = 1, steps[kNumSteps] = {}, neonChord = 0, echoTime = 7;
    int   lfoRate[2] = {}, lfoShape[2] = {}, evolveRate = 2, src[kNumSlots] = {}, dst[kNumSlots] = {};
    float amt[kNumSlots] = {}, jitter = 0, tune = 0, glitchChance = 1, neonFb = 0, hyperDetune = 0, haloSize = 0, outGain = 0, evolve = 0;
    float glitch = 0, melt = 0, rekt = 0, vibe = 0;
};

struct HdEngine
{
    static constexpr int kTick = 32;
    static constexpr float kGateBeats[8] = { 0.125f, 0.25f, 0.5f, 1.0f, 2.0f, 4.0f, 8.0f, 16.0f };

    double fs = 48000;
    std::unique_ptr<juce::dsp::Oversampling<float>> os; int osLat = 0;
    Vox vox; GlitchSeq seq; Crusher crusher; Neon neon; Hyper hyper; Echo echo; Halo halo; Gloss gloss; Limiter lim;
    Svf hp[2], lp[2]; DcBlock dc[2]; Ring dry[2], osDelay[2], wow[2];
    Smooth sDrive, sDriveOn, sBits, sDown, sHpf, sLpf, sReso, sHpOn, sLpOn, sGate, sWidth, sBlend, sOut, sWow, sVox;
    float env = 0, envA = 0, envR = 0, rmsIn = 0, rmsOut = 0, agc = 1, rmsK = 0, wowPh = 0;
    int   lastLat = 0, prevLat = 0; float latFade = 1; bool primed = false, voxWas = false;

    std::atomic<float> uiMod[kNumDests] = {}, uiLfo[2] = {}, uiEnv { 0 }, uiGr { 0 }; std::atomic<float> uiEvolve { 0 };

    void prepare (double sampleRate)
    {
        fs = sampleRate; for (auto& m : uiMod) m.store (-1.0f);
        os = std::make_unique<juce::dsp::Oversampling<float>> (2, 2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
        os->initProcessing (kTick); os->reset(); osLat = (int) std::lround (os->getLatencyInSamples());
        vox.prepare (fs); seq.prepare (fs); crusher.prepare (fs); neon.prepare (fs); hyper.prepare (fs); echo.prepare (fs); halo.prepare (fs); gloss.prepare (fs); lim.prepare (fs);
        for (int c = 0; c < 2; ++c) { hp[c].reset(); lp[c].reset(); dc[c].prepare (fs); dry[c].prepare (osLat + vox.latency + 64); osDelay[c].prepare (osLat + 64); wow[c].prepare ((int) (fs * 0.03)); }
        for (auto* s : { &sDrive, &sDriveOn, &sBits, &sDown, &sWidth, &sBlend, &sOut, &sHpOn, &sLpOn, &sVox }) s->prepare (fs, 10);
        for (auto* s : { &sHpf, &sLpf, &sReso }) s->prepare (fs, 5);
        sGate.prepare (fs, 0.9f); sWow.prepare (fs, 40);
        env = rmsIn = rmsOut = 0; agc = 1; wowPh = 0; rmsK = 1 - std::exp (-1.0f / (float) (fs * 0.12));
        envA = 1 - std::exp (-1.0f / (float) (fs * 0.004)); envR = 1 - std::exp (-1.0f / (float) (fs * 0.16));
        primed = false; latFade = 1; voxWas = false;
    }

    // Clears every tail and filter without touching the heap, so it is safe on the audio thread
    void resetState()
    {
        os->reset(); vox.reset(); seq.reset(); crusher.prepare (fs);
        for (int c = 0; c < 2; ++c)
        {
            hp[c].reset(); lp[c].reset(); dc[c].prepare (fs); dry[c].clear(); osDelay[c].clear(); wow[c].clear();
            for (int v = 0; v < 4; ++v) { neon.ring[c][v].clear(); neon.damp[c][v].z = 0; }
            neon.dc[c].prepare (fs); hyper.ring[c].clear(); hyper.low[c].z = 0; echo.ring[c].clear(); echo.hp[c].z = echo.lp[c].z = 0;
            for (auto& a : halo.ap[c]) a.clear();
            halo.inHp[c].z = 0; lim.d[c].clear();
        }
        for (int i = 0; i < 8; ++i) { halo.line[i].clear(); halo.damp[i].z = 0; }
        halo.shimBuf.clear(); halo.shLp.z = 0; halo.shDc.prepare (fs); halo.shimOut = 0; echo.duck = 0;
        gloss.x1.reset(); gloss.x2.reset(); gloss.a2.reset(); for (int b = 0; b < 3; ++b) { gloss.env[b] = 0; gloss.gain[b] = 1; }
        std::fill (lim.win.begin(), lim.win.end(), 1.0f); std::fill (lim.box.begin(), lim.box.end(), 1.0f); lim.boxSum = lim.look; lim.rel = 1;
        env = rmsIn = rmsOut = 0; agc = 1; latFade = 1; primed = false;
    }
    void prepareForSwitch() { resetState(); }

    int latencyFor (bool voxOn) const { return osLat + lim.latency() + (voxOn ? vox.latency : 0); }

    static float lfoValue (int shape, double beats, float period, int salt)
    {
        const double c = beats / period; const auto cyc = (int64_t) std::floor (c); const float p = (float) (c - (double) cyc);
        switch (shape)
        {
            case 1:  return 1.0f - 4.0f * std::abs (p - 0.5f);
            case 2:  return p * 2.0f - 1.0f;
            case 3:  return 1.0f - p * 2.0f;
            case 4:  return p < 0.5f ? 1.0f : -1.0f;
            case 5:  return hash01 (cyc, salt) * 2.0f - 1.0f;
            case 6:  return lerp (hash01 (cyc, salt), hash01 (cyc + 1, salt), smoothstep (p)) * 2.0f - 1.0f;
            default: return std::sin (kTau * p);
        }
    }

    // Modulation in normalised space, so amounts feel the same on every knob
    void computeMods (const HdIn& p, double beats, float* v)
    {
        float s[kNumSources] = {};
        for (int i = 0; i < 2; ++i) { s[sLfo1 + i] = lfoValue (p.lfoShape[i], beats, kLfoBeats[p.lfoRate[i]], 101 + i); uiLfo[i].store (s[sLfo1 + i], std::memory_order_relaxed); }
        s[sEnv] = std::min (1.0f, env * 2.2f); uiEnv.store (s[sEnv], std::memory_order_relaxed);
        const float evPeriod = kEvolveBeats[p.evolveRate];
        s[sDrift] = lfoValue (6, beats, evPeriod, 777);

        float offs[kNumDests] = {};
        for (int i = 0; i < kNumSlots; ++i) if (p.src[i] != sOff) offs[p.dst[i]] += s[p.src[i]] * p.amt[i];
        if (p.evolve > 0.0005f)
        {
            const double c = beats / evPeriod; const auto seg = (int64_t) std::floor (c); const float t = smoothstep ((float) (c - (double) seg) * 1.6f);
            for (int d = 0; d < kNumDests; ++d)
                if (kDests[d].evolve != 0.0f)
                {
                    // sparse: most targets rest in any one section, a few move a lot
                    auto pick = [&] (int64_t k) { const float h = hash01 (k, 300 + d); return h > 0.45f ? (h - 0.45f) / 0.55f : 0.0f; };
                    float r = lerp (pick (seg), pick (seg + 1), t);
                    offs[d] += r * kDests[d].evolve * p.evolve;
                }
            uiEvolve.store (lerp (hash01 (seg, 1), hash01 (seg + 1, 1), t), std::memory_order_relaxed);
        }
        for (int d = 0; d < kNumDests; ++d)
        {
            if (offs[d] != 0.0f)
            {
                const float nrm = clamp01 (p.range[d]->convertTo0to1 (p.base[d]) + offs[d]);
                v[d] = p.range[d]->convertFrom0to1 (nrm); uiMod[d].store (nrm, std::memory_order_relaxed);
            }
            else { v[d] = p.base[d]; uiMod[d].store (-1.0f, std::memory_order_relaxed); }
        }
    }

    // MACROS: each one is a scene, not just a single effect
    static void applyMacros (const HdIn& p, float* v, float& haloSize, float& detune, float& wowAmt, float& jitter)
    {
        auto to = [] (float& x, float target, float a) { x = lerp (x, target, a); };
        auto up = [] (float& x, float target, float a) { if (target > x) x = lerp (x, target, a); };
        auto hz = [] (float& x, float target, float a) { if (target < x) x *= std::pow (target / x, a); };
        wowAmt = 0;
        if (const float a = p.glitch; a > 0.0005f) { if (v[dBits] > 7) to (v[dBits], 7.0f, a); up (v[dDown], 5.0f, a * a); up (jitter, 0.6f, a); up (v[dGloss], 0.35f, a); }
        if (const float a = p.melt;   a > 0.0005f) { wowAmt = a; hz (v[dLpf], 650.0f, a); up (v[dReso], 3.2f, a); up (v[dHalo], 0.5f, a); up (haloSize, 0.8f, a); up (v[dHyper], 0.4f, a); up (detune, 0.7f, a); }
        if (const float a = p.rekt;   a > 0.0005f) { up (v[dDrive], 32.0f, a); if (v[dBits] > 5) to (v[dBits], 5.0f, a * a); up (v[dGloss], 0.85f, a); up (v[dNeon], 0.25f, a); to (v[dBlend], 1.0f, a); }
        if (const float a = p.vibe;   a > 0.0005f) { up (v[dHyper], 0.65f, a); up (v[dHalo], 0.32f, a); up (v[dShimmer], 0.55f, a); up (v[dGloss], 0.4f, a); up (v[dEcho], 0.16f, a); up (v[dDrive], 5.0f, a); up (v[dWidth], 1.35f, a); }
    }

    void tick (float* L, float* R, int n, const HdIn& p, double bpm, double beats)
    {
        float v[kNumDests]; computeMods (p, beats, v);
        float haloSize = p.haloSize, detune = p.hyperDetune, wowAmt = 0, jitter = p.jitter;
        applyMacros (p, v, haloSize, detune, wowAmt, jitter);

        const double beatSamples = fs * 60.0 / bpm;
        const float hpHz = v[dHpf], lpHz = std::min (v[dLpf], (float) fs * 0.45f);
        sDrive.set (v[dDrive]); sDriveOn.set (v[dDrive] > 0.05f ? 1.0f : 0.0f); sBits.set (v[dBits]); sDown.set (v[dDown]);
        sHpf.set (std::log2 (hpHz)); sLpf.set (std::log2 (lpHz)); sReso.set (juce::jlimit (0.5f, 10.0f, v[dReso]));
        sHpOn.set (hpHz > 25.0f ? 1.0f : 0.0f); sLpOn.set (lpHz < (float) std::min (19500.0, fs * 0.44) ? 1.0f : 0.0f);
        sWidth.set (v[dWidth]); sBlend.set (v[dBlend]); sOut.set (dbToGain (p.outGain)); sWow.set (wowAmt); sVox.set (p.voxOn ? 1.0f : 0.0f);
        neon.set (v[dNeon], v[dNeonTune], p.neonFb, p.neonChord, p.key); hyper.set (v[dHyper], detune);
        echo.set (v[dEcho], v[dEchoFb], (float) std::min (fs * 6.0, kEchoBeats[p.echoTime] * beatSamples)); halo.set (v[dHalo], haloSize, v[dShimmer]); gloss.amt.set (v[dGloss]);
        if (! primed)   // first tick after prepare: start at the current settings, do not sweep to them
        {
            for (auto* s : { &sDrive, &sDriveOn, &sBits, &sDown, &sHpf, &sLpf, &sReso, &sHpOn, &sLpOn, &sWidth, &sBlend, &sOut, &sWow, &sVox, &neon.amt, &neon.fbS, &hyper.amt, &hyper.det, &echo.mix, &echo.fb, &echo.time, &halo.mix, &halo.decay, &halo.shim, &gloss.amt }) s->snap (s->target);
            for (auto& s : neon.len) s.snap (s.target);
            seq.amt.snap (p.glitchOn ? v[dGlitch] : 0.0f); halo.updateGains(); sGate.snap (1); lastLat = prevLat = p.voxOn ? vox.latency : 0; voxWas = p.voxOn; primed = true;
        }

        // ---- dry path + VOX ----
        float dl[kTick], dr[kTick], pre[2][kTick];
        const int wantLat = p.voxOn ? vox.latency : 0;
        if (wantLat != lastLat) { prevLat = lastLat; lastLat = wantLat; latFade = 0; }
        if (p.voxOn && ! voxWas) vox.reset();
        voxWas = p.voxOn;
        for (int i = 0; i < n; ++i)
        {
            const float a = std::max (std::abs (L[i]), std::abs (R[i])); env += (a - env) * (a > env ? envA : envR);
            dry[0].push (L[i]); dry[1].push (R[i]);
            const int d0 = osLat + lastLat, d1 = osLat + prevLat;
            latFade = std::min (1.0f, latFade + (float) (1.0 / (fs * 0.03)));
            dl[i] = latFade >= 1 ? dry[0].tap (d0) : lerp (dry[0].tap (d1), dry[0].tap (d0), latFade);
            dr[i] = latFade >= 1 ? dry[1].tap (d0) : lerp (dry[1].tap (d1), dry[1].tap (d0), latFade);
            const float vm = sVox.next();
            if (vm > 0.0f)
            {
                float a1 = L[i], b1 = R[i];
                if (p.voxOn) vox.process (a1, b1, p.voxPoly, v[dPitch], v[dFormant], p.tune, p.key, p.scale); else a1 = b1 = 0;
                L[i] = lerp (L[i], a1, vm); R[i] = lerp (R[i], b1, vm);
            }
            seq.process (L[i], R[i], beats + i / beatSamples, kStepBeats[p.glitchRate], beatSamples, p.steps, p.glitchOn, v[dGlitch], p.glitchChance, p.glitch);
        }

        // ---- SMASH + CRUNCH (drive runs at 4x) ----
        auto crush = [&] (float* a, float* b) { for (int i = 0; i < n; ++i) crusher.process (a[i], b[i], sBits.next(), sDown.next(), jitter); };
        for (int i = 0; i < n; ++i) { pre[0][i] = L[i]; pre[1][i] = R[i]; }
        if (! p.clipPre) crush (L, R);
        {
            for (int i = 0; i < n; ++i) { osDelay[0].push (L[i]); osDelay[1].push (R[i]); }
            float* io[2] = { L, R }; juce::dsp::AudioBlock<float> block (io, 2, (size_t) n);
            auto up = os->processSamplesUp (block);
            const float on0 = sDriveOn.v, g0 = dbToGain (sDrive.v);
            for (int i = 0; i < n; ++i) { sDrive.next(); sDriveOn.next(); }
            const float on1 = sDriveOn.v, g1 = dbToGain (sDrive.v);
            const bool active = on0 > 0 || on1 > 0; const int N = n * 4;
            if (active) for (size_t c = 0; c < 2; ++c) { float* d = up.getChannelPointer (c); for (int i = 0; i < N; ++i) d[i] = Shaper::shape (p.driveMode, d[i] * lerp (g0, g1, (float) (i + 1) / (float) N)); }
            os->processSamplesDown (block);
            for (int i = 0; i < n; ++i)
            {
                const float t = lerp (on0, on1, (float) (i + 1) / (float) n);
                const float a = osDelay[0].tap (n - 1 - i + osLat), b = osDelay[1].tap (n - 1 - i + osLat);
                if (t <= 0.0f) { dc[0].process (0); dc[1].process (0); L[i] = a; R[i] = b; }
                else { L[i] = lerp (a, dc[0].process (L[i]), t); R[i] = lerp (b, dc[1].process (R[i]), t); }
            }
        }
        if (p.clipPre) crush (L, R);

        // loudness match, so turning things up means "more colour" and not "louder"
        const bool colouring = sDriveOn.v > 0 || sBits.v < 15.99f;
        for (int i = 0; i < n; ++i)
        {
            rmsIn  += (pre[0][i] * pre[0][i] + pre[1][i] * pre[1][i] - rmsIn) * rmsK;
            rmsOut += (L[i] * L[i] + R[i] * R[i] - rmsOut) * rmsK;
        }
        const float agTarget = p.autoGain && colouring ? (rmsIn > 1.0e-7f && rmsOut > 1.0e-7f ? juce::jlimit (0.02f, 1.6f, std::sqrt (rmsIn / rmsOut) * 1.12f) : agc) : 1.0f;
        const float ag0 = agc; agc += (agTarget - agc) * (1.0f - std::exp (-(float) n / (float) (fs * 0.03))); if (std::abs (agc - agTarget) < 1.0e-5f) agc = agTarget;

        // ---- everything after the colour stage ----
        const float gateBeats = kGateBeats[juce::jlimit (0, 7, p.gateRate)], depth = v[dGate];
        for (int c = 0; c < 2; ++c) { hp[c].set (fs, std::exp2 (sHpf.v), sReso.v); lp[c].set (fs, std::exp2 (sLpf.v), sReso.v); }
        float grMax = 0;
        for (int i = 0; i < n; ++i)
        {
            const float ag = ag0 == agc ? agc : lerp (ag0, agc, (float) (i + 1) / (float) n);
            float l = L[i] * ag, r = R[i] * ag;
            neon.process (l, r);
            sHpf.next(); sLpf.next(); sReso.next(); const float ho = sHpOn.next(), lo = sLpOn.next();
            if ((i & 7) == 7) for (int c = 0; c < 2; ++c) { hp[c].set (fs, std::exp2 (sHpf.v), sReso.v); lp[c].set (fs, std::exp2 (sLpf.v), sReso.v); }
            float a, b;
            if (ho > 0) { hp[0].tick (l, a, b); l = lerp (l, b, ho); hp[1].tick (r, a, b); r = lerp (r, b, ho); }
            if (lo > 0) { lp[0].tick (l, a, b); l = lerp (l, a, lo); lp[1].tick (r, a, b); r = lerp (r, a, lo); }
            if (depth > 0.0005f || sGate.v != 1.0f)
            {
                const double gp = (beats + i / beatSamples) / gateBeats;
                sGate.set (gp - std::floor (gp) < 0.5 ? 1.0f : 1.0f - depth); const float g = sGate.next(); l *= g; r *= g;
            }
            const float w = sWow.next(); wow[0].push (l); wow[1].push (r);
            if (w > 0.0f)
            {
                wowPh += (float) (0.9 / fs); wowPh -= std::floor (wowPh);
                const float m = 0.5f + 0.32f * std::sin (kTau * wowPh) + 0.18f * std::sin (kTau * (wowPh * 3.0f + 0.2f)), d = 1.0f + m * w * (float) (fs * 0.011), x = std::min (1.0f, w * 20.0f);
                l = lerp (l, wow[0].tapFrac (d), x); r = lerp (r, wow[1].tapFrac (d), x);
            }
            hyper.process (l, r); echo.process (l, r); halo.process (l, r); gloss.process (l, r);
            const float wd = sWidth.next();
            if (wd != 1.0f) { const float m = 0.5f * (l + r), s = 0.5f * (l - r) * wd; l = m + s; r = m - s; }
            const float mix = sBlend.next(), og = sOut.next();
            l = (mix >= 1.0f ? l : lerp (dl[i], l, mix)) * og; r = (mix >= 1.0f ? r : lerp (dr[i], r, mix)) * og;
            lim.process (l, r, p.limiter); grMax = std::max (grMax, lim.reduction);
            L[i] = l; R[i] = r;
        }
        uiGr.store (grMax, std::memory_order_relaxed);
    }

    void process (float* L, float* R, int total, const HdIn& p, double bpm, double beats)
    {
        const double perSample = bpm / 60.0 / fs;
        for (int o = 0; o < total; o += kTick) tick (L + o, R + o, std::min (kTick, total - o), p, bpm, beats + o * perSample);
    }
};
} // namespace hc
