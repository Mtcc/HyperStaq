#pragma once
#include "Util.h"

namespace hc
{
// The v2 signal path, kept sample-for-sample so sessions saved before v3 sound
// exactly as they did. Do not "fix" anything in here: improvements go in HdEngine.
struct ClassicEngine
{
    struct In
    {
        float bitDepth, downsample, drive; bool clipPre;
        float hpf, lpf, reso; int rate; float depth, mix;
        float glitch, melt, rekt, vibe;
    };

    static constexpr float kRateBeats[8] = { 0.03125f, 0.0625f, 0.125f, 0.25f, 0.5f, 1.0f, 2.0f, 4.0f };

    float  heldSample[2] = {};
    int    sampleCounter[2] = {};
    double hpfZ1[2] = {}, hpfZ2[2] = {}, lpfZ1[2] = {}, lpfZ2[2] = {};
    double stutterPhase = 0.0, fs = 44100.0;

    void prepare (double sampleRate)
    {
        fs = sampleRate; stutterPhase = 0.0;
        for (int c = 0; c < 2; ++c)
        {
            heldSample[c] = 0; sampleCounter[c] = 0;
            hpfZ1[c] = hpfZ2[c] = lpfZ1[c] = lpfZ2[c] = 0.0;
        }
    }

    void process (float* const* io, int numCh, int n, const In& p, double bpm, bool hasPpq, double ppq)
    {
        float bd = p.bitDepth, driveDb = p.drive, lpCut = p.lpf, reso = p.reso, depth = p.depth, mix = p.mix;
        bool isPreClip = p.clipPre;
        int rateIdx = juce::jlimit (0, 7, p.rate);

        if (p.glitch > 0.001f)
        {
            bd      = bd      + (1.0f - bd) * p.glitch;
            driveDb = driveDb + (30.0f - driveDb) * p.glitch;
            rateIdx = juce::jlimit (0, 7, (int) (rateIdx + (0 - rateIdx) * p.glitch + 0.5f));
            depth   = depth   + (1.0f - depth) * p.glitch;
        }
        if (p.melt > 0.001f)
        {
            lpCut   = lpCut   + (200.0f - lpCut) * p.melt;
            reso    = reso    + (8.0f - reso) * p.melt;
            rateIdx = juce::jlimit (0, 7, (int) (rateIdx + (7 - rateIdx) * p.melt + 0.5f));
        }
        if (p.rekt > 0.001f)
        {
            driveDb = driveDb + (40.0f - driveDb) * p.rekt;
            bd      = bd      + (3.0f - bd) * p.rekt;
            rateIdx = juce::jlimit (0, 7, (int) (rateIdx + (1 - rateIdx) * p.rekt + 0.5f));
            depth   = depth   + (1.0f - depth) * p.rekt;
            mix     = mix     + (1.0f - mix) * p.rekt;
            isPreClip = true;
        }
        if (p.vibe > 0.001f)
        {
            bd      = bd      + (10.0f - bd) * p.vibe;
            rateIdx = juce::jlimit (0, 7, (int) (rateIdx + (4 - rateIdx) * p.vibe + 0.5f));
            depth   = depth   + (0.4f - depth) * p.vibe;
            driveDb = driveDb + (5.0f - driveDb) * p.vibe;
            mix     = mix     + (0.7f - mix) * p.vibe;
        }

        const float cutHz    = juce::jlimit (20.0f, (float) (fs * 0.45), p.hpf);
        const float Q        = juce::jlimit (0.5f, 10.0f, reso);
        const float lpfCutHz = juce::jlimit (20.0f, (float) (fs * 0.45), lpCut);

        const int   hold      = juce::jmax (1, (int) p.downsample);
        const float levels    = std::pow (2.0f, bd - 1.0f) - 1.0f;
        const bool  crushOn   = bd < 15.99f;
        const bool  dsOn      = hold > 1;
        const bool  driveOn   = driveDb > 0.05f;
        const bool  hpfOn     = cutHz > 25.0f;
        const bool  lpfOn     = lpfCutHz < (float) (fs * 0.44);
        const bool  stutterOn = depth > 0.001f;
        const float driveGain = driveOn ? std::pow (10.0f, driveDb / 20.0f) : 1.0f;

        double hB0 = 1, hB1 = 0, hB2 = 0, hA1 = 0, hA2 = 0, lB0 = 1, lB1 = 0, lB2 = 0, lA1 = 0, lA2 = 0;
        if (hpfOn)
        {
            const double w0 = juce::MathConstants<double>::twoPi * cutHz / fs, c = std::cos (w0), s = std::sin (w0);
            const double alpha = s / (2.0 * Q), a0inv = 1.0 / (1.0 + alpha);
            hB0 = ((1.0 + c) * 0.5) * a0inv; hB1 = -(1.0 + c) * a0inv; hB2 = hB0;
            hA1 = (-2.0 * c) * a0inv;        hA2 = (1.0 - alpha) * a0inv;
        }
        if (lpfOn)
        {
            const double w0 = juce::MathConstants<double>::twoPi * lpfCutHz / fs, c = std::cos (w0), s = std::sin (w0);
            const double alpha = s / (2.0 * Q), a0inv = 1.0 / (1.0 + alpha);
            lB0 = ((1.0 - c) * 0.5) * a0inv; lB1 = (1.0 - c) * a0inv; lB2 = lB0;
            lA1 = (-2.0 * c) * a0inv;        lA2 = (1.0 - alpha) * a0inv;
        }

        if (stutterOn && hasPpq)
            stutterPhase = std::fmod (ppq / kRateBeats[rateIdx], 1.0);
        const double phaseInc = (bpm / 60.0 / kRateBeats[rateIdx]) / fs;

        for (int i = 0; i < n; ++i)
        {
            const float gate = stutterOn ? ((stutterPhase < 0.5) ? 1.0f : (1.0f - depth)) : 1.0f;
            stutterPhase += phaseInc;
            if (stutterPhase >= 1.0) stutterPhase -= 1.0;

            for (int ch = 0; ch < numCh; ++ch)
            {
                const float dry = io[ch][i];
                float s = dry;
                if (driveOn && isPreClip) s = juce::jlimit (-1.0f, 1.0f, s * driveGain);
                if (dsOn)
                {
                    if (sampleCounter[ch] >= hold) { heldSample[ch] = s; sampleCounter[ch] = 0; }
                    s = heldSample[ch];
                    ++sampleCounter[ch];
                }
                if (crushOn && levels > 0.0f) s = std::round (s * levels) / levels;
                if (driveOn && ! isPreClip) s = juce::jlimit (-1.0f, 1.0f, s * driveGain);
                if (hpfOn)
                {
                    const double in = s, out = hB0 * in + hpfZ1[ch];
                    hpfZ1[ch] = hB1 * in - hA1 * out + hpfZ2[ch];
                    hpfZ2[ch] = hB2 * in - hA2 * out;
                    s = (float) out;
                }
                if (lpfOn)
                {
                    const double in = s, out = lB0 * in + lpfZ1[ch];
                    lpfZ1[ch] = lB1 * in - lA1 * out + lpfZ2[ch];
                    lpfZ2[ch] = lB2 * in - lA2 * out;
                    s = (float) out;
                }
                s *= gate;
                io[ch][i] = dry + (s - dry) * mix;
            }
        }
    }
};
} // namespace hc
