#pragma once
#include "Voice.h"

namespace db
{
struct Engine
{
    static constexpr int kTick = 32; double fs = 48000; Voice v[kPads]; hc::GlitchSeq glitch; hc::Crusher crusher; hc::Halo halo; hc::Gloss gloss; hc::Limiter lim; hc::DcBlock dc[2]; std::unique_ptr<juce::dsp::Oversampling<float>> os; hc::Ring dry[2]; int osLat = 0; hc::Smooth sOut, sDrive, sBits, sDown, sPan[kPads], sLev[kPads], sSend[kPads];
    std::atomic<int> uiStep { -1 }, uiPattern { 0 }, uiHits { 0 }, uiPadHits[kPads] = {}, uiFx { 0 }; std::atomic<uint32_t> touched { 0 }, muted { 0 }, solo { 0 }; std::atomic<float> touchVel { 0.8f }, uiGr { 0 }; std::atomic<int> selected { 0 };
    struct Event { int at, pad; float vel, semis; }; std::vector<Event> events; int64_t hitSeed = 0;

    void prepare (double rate)
    {
        fs = rate; for (auto& x : v) x.prepare (fs); glitch.prepare (fs); crusher.prepare (fs); halo.prepare (fs); gloss.prepare (fs); lim.prepare (fs); for (auto& d : dc) d.prepare (fs); os = std::make_unique<juce::dsp::Oversampling<float>> (2, 1, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true); os->initProcessing (kTick); osLat = (int) std::lround (os->getLatencyInSamples()); for (auto& d : dry) d.prepare (osLat + kTick + 8);
        for (auto* s : { &sOut, &sDrive, &sBits, &sDown }) s->prepare (fs, 12); sOut.snap (1); sDrive.snap (0); sBits.snap (16); sDown.snap (1); for (int p = 0; p < kPads; ++p) for (auto* s : { &sPan[p], &sLev[p], &sSend[p] }) { s->prepare (fs, 8); s->snap (0); } events.reserve (512); hitSeed = 0;
    }
    int latency() const { return osLat + lim.latency(); }
    static int patternAt (const Patch& p, int64_t bar) { const int b = (int) ((bar % 4 + 4) % 4), a = juce::jlimit (0, 3, (int) p.pattern); switch ((int) p.chain) { case 1: return b & 1; case 2: return b == 3 ? 1 : 0; case 3: return b; default: return a; } }
    bool heard (int pad) const { const auto s = solo.load (std::memory_order_relaxed); return s != 0 ? ((s >> pad) & 1u) != 0 : ((muted.load (std::memory_order_relaxed) >> pad) & 1u) == 0; }

    // Calls f (time in beats, pad, velocity) for every hit from step s0 to s1. The MIDI export uses this too, so it always matches.
    template <typename Fn> static void hitsBetween (const Bank& b, const Patch& p, int64_t s0, int64_t s1, Fn&& f)
    {
        const double len = kRateBeats[juce::jlimit (0, 3, (int) p.rate)];
        for (int64_t s = s0; s <= s1; ++s)
        {
            const int64_t bar = (int64_t) std::floor ((double) s / kSteps); const int pat = patternAt (p, bar); const double at = (double) s * len + ((s & 1) != 0 ? p.swing * 0.5 * len : 0.0);
            for (int l = 0; l < kPads; ++l)
            {
                const int n = juce::jlimit (1, 16, (int) p.pad[l].length); int64_t i = n == 16 ? ((s % 16) + 16) % 16 : ((s % n) + n) % n; int type = b.get (pat, l, (int) i); const float r = hc::hash01 (s, 300 + l), r2 = hc::hash01 (s, 400 + l);
                if (type == Off) { if (p.chaos > 0.001f && r < p.chaos * 0.16f) type = Ghost; else continue; } else if (p.chaos > 0.001f && r2 < p.chaos * 0.22f) type = r < 0.35f ? Roll3 : r < 0.6f ? Roll2 : r < 0.8f ? Off : Accent;
                if (type == Off || (type == Maybe && r >= 0.5f) || (type == Fourth && ((bar % 4) + 4) % 4 != 3)) continue;
                const int rolls = type == Roll2 ? 2 : type == Roll3 ? 3 : type == Roll4 ? 4 : 1; const float base = type == Accent ? 1.0f : type == Ghost ? 0.36f : 0.78f; const double late = p.human * 0.10 * len * hc::hash01 (s, 500 + l);
                for (int k = 0; k < rolls; ++k) f (at + late + len * k / rolls, l, juce::jlimit (0.05f, 1.0f, base * (rolls > 1 ? 0.75f + 0.25f * (float) (k + 1) / (float) rolls : 1.0f) * (1 - p.human * 0.45f * hc::hash01 (s * 5 + k, 600 + l))));
            }
        }
    }

    void process (float* L, float* R, int n, const juce::MidiBuffer& midi, const Patch& p, const Bank& bank, double bpm, double beats, bool running)
    {
        events.clear(); const double per = bpm / 60 / fs, len = kRateBeats[juce::jlimit (0, 3, (int) p.rate)];
        for (const auto m : midi) { const auto e = m.getMessage(); if (! e.isNoteOn()) continue; const int k = e.getNoteNumber(); if (k >= 36 && k < 44) push ({ m.samplePosition, k - 36, e.getFloatVelocity(), 0 }); else if (k >= 48) push ({ m.samplePosition, selected.load(), e.getFloatVelocity(), (float) (k - 60) }); }
        if (const auto t = touched.exchange (0)) for (int i = 0; i < kPads; ++i) if ((t >> i) & 1u) push ({ 0, i, touchVel.load(), 0 });
        if (running)
        {
            const auto s0 = (int64_t) std::floor (beats / len) - 2, s1 = (int64_t) std::floor ((beats + n * per) / len) + 1;
            hitsBetween (bank, p, s0, s1, [&] (double at, int pad, float vel) { const double x = std::ceil ((at - beats) / per - 1.0e-3); if (x >= 0 && x < n && heard (pad)) push ({ (int) x, pad, vel, 0 }); });
            const auto s = (int64_t) std::floor (beats / len + 1e-9); uiStep.store ((int) (((s % 1024) + 1024) % 1024)); uiPattern.store (patternAt (p, (int64_t) std::floor ((double) s / kSteps)));
        }
        else { uiStep.store (-1); uiPattern.store (juce::jlimit (0, 3, (int) p.pattern)); }
        std::stable_sort (events.begin(), events.end(), [] (const Event& a, const Event& b) { return a.at < b.at; });
        size_t e = 0; for (int o = 0; o < n;)
        {
            while (e < events.size() && events[e].at <= o) { fire (events[e], p); ++e; }
            int m = std::min (kTick, n - o); if (e < events.size()) m = std::min (m, std::max (1, events[e].at - o)); tick (L + o, R + o, m, p, bank, bpm, beats + o * per, running); o += m;
        }
    }

private:
    void push (Event e) { if (events.size() < events.capacity()) events.push_back (e); }
    void fire (const Event& e, const Patch& p)
    {
        if (p.pad[e.pad].choke > 0.5f) for (int i = 0; i < kPads; ++i) if (i != e.pad && p.pad[i].choke > 0.5f) v[i].cut();
        if (! v[e.pad].active()) { sPan[e.pad].snap (p.pad[e.pad].pan); sLev[e.pad].snap (p.pad[e.pad].level); sSend[e.pad].snap (p.pad[e.pad].send); }
        v[e.pad].hit (p.pad[e.pad], e.vel, e.semis, p.punch, (uint32_t) (e.pad * 131 + 7)); uiPadHits[e.pad].fetch_add (1, std::memory_order_relaxed); uiHits.fetch_add (1, std::memory_order_relaxed);
    }
    void tick (float* L, float* R, int n, const Patch& p, const Bank& bank, double bpm, double beats, bool running)
    {
        float sl[kTick] = {}, sr[kTick] = {}; std::fill (L, L + n, 0.0f); std::fill (R, R + n, 0.0f);
        for (int i = 0; i < kPads; ++i)
        {
            sPan[i].set (p.pad[i].pan); sLev[i].set (p.pad[i].level); sSend[i].set (p.pad[i].send); if (! v[i].active()) continue;
            for (int k = 0; k < n; ++k) { const float lv = sLev[i].next(), pn = sPan[i].next(), sd = sSend[i].next(), y = v[i].next() * lv * lv * 0.85f, l = y * std::min (1.0f, 1 - pn), r = y * std::min (1.0f, 1 + pn); L[k] += l; R[k] += r; sl[k] += l * sd; sr[k] += r * sd; }
        }
        // CRUNCH: drive, then fewer bits
        const float c = p.crunch; sDrive.set (c); sBits.set (c < 0.002f ? 16.0f : lerp (12.0f, 4.0f, c)); sDown.set (1 + 7 * c * c); const float d0 = sDrive.v; for (int i = 0; i < n; ++i) { sDrive.next(); dry[0].push (L[i]); dry[1].push (R[i]); } const float d1 = sDrive.v;
        { float* io[2] = { L, R }; juce::dsp::AudioBlock<float> b (io, 2, (size_t) n); auto up = os->processSamplesUp (b); if (d0 > 0 || d1 > 0) for (size_t ch = 0; ch < 2; ++ch) { float* d = up.getChannelPointer (ch); for (int i = 0; i < n * 2; ++i) { const float a = lerp (d0, d1, (float) i / (float) (n * 2)), g = 1 + 9 * a; d[i] = std::tanh (d[i] * g) / std::pow (g, 0.62f); } } os->processSamplesDown (b); if (d0 <= 0 && d1 <= 0) for (int i = 0; i < n; ++i) { L[i] = dry[0].tap (n - 1 - i + osLat); R[i] = dry[1].tap (n - 1 - i + osLat); } }
        halo.set (1, p.size, 0); gloss.amt.set (clamp01 (p.gloss + p.punch * 0.25f)); sOut.set (hc::dbToGain (p.outGain)); int steps[16]; const int pat = uiPattern.load (std::memory_order_relaxed); for (int i = 0; i < 16; ++i) steps[i] = bank.get (pat, 8, i); const double sb = kRateBeats[juce::jlimit (0, 3, (int) p.rate)], beatSamples = fs * 60 / bpm; float gr = 0;
        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R[i]; crusher.process (l, r, sBits.next(), sDown.next(), 0); float a = sl[i] * p.space * 2.2f, b = sr[i] * p.space * 2.2f; const float da = a * 0.6f, dbb = b * 0.6f; halo.process (a, b); l += a - da; r += b - dbb;
            glitch.process (l, r, beats + i / beatSamples, sb, beatSamples, steps, running, 1, 1, running ? std::max (0.0f, p.chaos - 0.4f) * 0.6f : 0);
            gloss.process (l, r); const float g = sOut.next(); l = dc[0].process (l * g); r = dc[1].process (r * g); lim.process (l, r, p.limiter > 0.5f); gr = std::max (gr, lim.reduction); L[i] = l; R[i] = r;
        }
        uiGr.store (gr, std::memory_order_relaxed); uiFx.store (running && glitch.action > 0 ? glitch.action : 0, std::memory_order_relaxed);
    }
};
} // namespace db
