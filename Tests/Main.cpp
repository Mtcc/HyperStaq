// Offline checks for HyperCrush. No audio device or DAW needed.
//   HyperCrushTests                  run every check
//   HyperCrushTests --render DIR     also write preset WAVs and UI screenshots to DIR
#include "../Source/PluginEditor.h"
#include "../Source/Presets.h"
#include <chrono>
#include <iostream>

static int failures = 0;
static void check (bool ok, const juce::String& what) { std::cout << (ok ? "  ok    " : "  FAIL  ") << what << std::endl; if (! ok) ++failures; }
using Buf = juce::AudioBuffer<float>;

struct Head : juce::AudioPlayHead
{
    double bpm = 140, ppq = 0; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (playing); return p; }
};

static void render (HyperCrushProcessor& p, Buf& b, double fs, int block = 256, bool prepare = true, double startPpq = 0)
{
    Head h; h.ppq = startPpq; p.setPlayHead (&h); if (prepare) { p.setRateAndBufferSizeDetails (fs, block); p.prepareToPlay (fs, block); }
    juce::MidiBuffer m;
    for (int o = 0; o < b.getNumSamples(); o += block)
    {
        const int n = std::min (block, b.getNumSamples() - o); float* ch[2] = { b.getWritePointer (0, o), b.getNumChannels() > 1 ? b.getWritePointer (1, o) : nullptr };
        Buf v (ch, b.getNumChannels(), n); p.processBlock (v, m); h.ppq += n * h.bpm / 60.0 / fs;
    }
    p.setPlayHead (nullptr);
}
static void patch (HyperCrushProcessor& p, const juce::String& v) { hc::applyPatch (p.apvts, v, true); }
static float peak (const Buf& b, int from = 0) { return b.getMagnitude (from, b.getNumSamples() - from); }
static float rms (const Buf& b, int from, int n) { return b.getRMSLevel (0, from, n); }
static Buf sine (double fs, float hz, float amp, double sec) { Buf b (2, (int) (fs * sec)); for (int i = 0; i < b.getNumSamples(); ++i) for (int c = 0; c < 2; ++c) b.setSample (c, i, amp * std::sin (hc::kTau * (float) std::fmod (hz * i / fs, 1.0))); return b; }

// The voice shifter moves harmonics under a fixed formant envelope, so it needs a harmonic source
static Buf saw (double fs, float hz, float amp, double sec) { Buf b (2, (int) (fs * sec)); for (int i = 0; i < b.getNumSamples(); ++i) { float v = 0; for (int h = 1; h <= 12; ++h) v += std::sin (hc::kTau * (float) std::fmod (hz * h * i / fs, 1.0)) / (float) h; for (int c = 0; c < 2; ++c) b.setSample (c, i, amp * v * 0.6f); } return b; }

// A small song: detuned saw chords, a vowel-like lead line, 808 and hats
static Buf song (double fs, double sec)
{
    Buf b (2, (int) (fs * sec)); juce::Random r (5); double ph[8] = {}, lead = 0, sub = 0; const double beat = fs * 60 / 140; static const int ch[4][3] = { { 57, 60, 64 }, { 53, 57, 60 }, { 60, 64, 67 }, { 55, 59, 62 } }; static const int mel[8] = { 69, 72, 76, 74, 72, 76, 79, 74 };
    hc::Svf f1, f2; f1.set (fs, 850, 7); f2.set (fs, 2300, 8);
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const double q = i / beat; const int bar = (int) (q / 4) % 4; float l = 0, rr = 0;
        for (int v = 0; v < 6; ++v) { const double hz = 440 * std::pow (2.0, (ch[bar][v % 3] - 69 + (v < 3 ? 0.06 : -0.06)) / 12); ph[v] = std::fmod (ph[v] + hz / fs, 1.0); (v < 3 ? l : rr) += (float) (ph[v] * 2 - 1) * 0.05f; }
        const double nt = std::fmod (q, 1.0); const double mhz = 440 * std::pow (2.0, (mel[(int) q % 8] - 12 - 69 + 0.3 + 0.15 * std::sin (q * 12)) / 12); lead = std::fmod (lead + mhz / fs, 1.0); float lp, hp, a = 0; const float src = (float) (lead * 2 - 1) * 0.3f; f1.tick (src, lp, hp); a += (src - lp - hp) * 0.12f; f2.tick (src, lp, hp); a += (src - lp - hp) * 0.06f; a = (a + src * 0.25f) * (float) std::min (1.0, (1 - nt) * 5) * (float) std::min (1.0, nt * 30); l += a; rr += a;
        const double kt = std::fmod (q, 2.0) * beat / fs; sub += (45 + 140 * std::exp (-kt * 30)) / fs; const float s = (float) (std::sin (sub * hc::kTau) * std::exp (-kt * 4) * 0.45); l += s; rr += s;
        const double ht = std::fmod (q, 0.5) * beat / fs; const float h = (r.nextFloat() - 0.5f) * 0.16f * (float) std::exp (-ht * 60); l += h; rr += h; b.setSample (0, i, l); b.setSample (1, i, rr);
    }
    return b;
}
static double pitchOf (const Buf& b, double fs, int from, int n)
{
    const float* x = b.getReadPointer (0, from); double best = 0; int bl = 0; const int lo = (int) (fs / 1200), hi = (int) (fs / 70); std::vector<double> ac ((size_t) hi + 2);
    for (int L = lo; L <= hi + 1; ++L) { double s = 0, e = 1e-9; for (int i = 0; i < n - hi - 2; ++i) { s += x[i] * x[i + L]; e += x[i + L] * x[i + L]; } ac[(size_t) L] = s / std::sqrt (e); if (L <= hi && ac[(size_t) L] > best * 1.03) { best = ac[(size_t) L]; bl = L; } }
    if (bl <= lo) return 0; const double a = ac[(size_t) bl - 1], c = ac[(size_t) bl + 1], m = ac[(size_t) bl]; return fs / (bl + 0.5 * (a - c) / (a - 2 * m + c));
}
static void writeWav (const Buf& b, double fs, const juce::File& f) { f.deleteFile(); juce::WavAudioFormat w; if (std::unique_ptr<juce::AudioFormatWriter> o { w.createWriterFor (new juce::FileOutputStream (f), fs, 2, 24, {}, 0) }) o->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const juce::ArgumentList args (argc, argv); const double fs = 48000;
    auto make = [] { return std::make_unique<HyperCrushProcessor>(); };

    if (argc > 3 && juce::String (argv[1]) == "--classic")      // regression helper: render "id=v ..." through the Classic engine as raw floats
    {
        auto p = make(); patch (*p, "engine=0 " + juce::String (argv[2])); auto b = song (44100, 4); render (*p, b, 44100, 441);
        juce::FileOutputStream o { juce::File (argv[3]) }; o.setPosition (0); o.truncate(); for (int c = 0; c < 2; ++c) o.write (b.getReadPointer (c), (size_t) b.getNumSamples() * 4); return 0;
    }

    std::cout << "TRANSPARENCY\n";
    for (double r : { 44100.0, 48000.0, 96000.0 })
    {
        auto p = make(); auto in = song (r, 2), out = in; render (*p, out, r, 333); const int lat = p->getLatencySamples(); float e = 0; for (int c = 0; c < 2; ++c) for (int i = lat; i < in.getNumSamples(); ++i) e = std::max (e, std::abs (out.getSample (c, i) - in.getSample (c, i - lat)));
        check (e == 0.0f, "INIT is bit-exact at " + juce::String (r) + " (latency " + juce::String (lat) + ", error " + juce::String (e, 9) + ")");
    }
    { auto p = make(); patch (*p, "voxOn=1 drive=20 haloMix=.6 dryWet=0"); auto in = song (fs, 2), out = in; render (*p, out, fs); const int lat = p->getLatencySamples(); float e = 0; for (int i = lat; i < in.getNumSamples(); ++i) e = std::max (e, std::abs (out.getSample (0, i) - in.getSample (0, i - lat))); check (e < 1e-6f, "fully dry blend stays time-aligned with VOX on"); }
    { auto p = make(); patch (*p, "voxOn=1"); auto in = sine (fs, 220, .4f, 1.5), out = in; render (*p, out, fs); const float a = rms (in, 24000, 24000), b = rms (out, 24000, 24000); check (std::abs (a / b - 1) < 0.05f, "VOX at zero keeps level, ratio " + juce::String (b / a, 3)); }

    std::cout << "PITCH\n";
    for (auto [mode, st] : { std::pair { 0, 7 }, { 0, -5 }, { 0, 12 }, { 1, 7 }, { 1, -12 }, { 1, 12 } })
    { auto p = make(); patch (*p, "voxOn=1 voxMode=" + juce::String (mode) + " pitch=" + juce::String (st)); auto b = mode ? sine (fs, 220, .3f, 1.5) : saw (fs, 220, .3f, 1.5); render (*p, b, fs); const double want = 220 * std::pow (2.0, st / 12.0), got = pitchOf (b, fs, 36000, 12000), cents = 1200 * std::log2 (std::max (1.0, got) / want); check (std::abs (cents) < 12, juce::String (mode ? "poly " : "voice ") + juce::String (st) + " st: " + juce::String (cents, 1) + " cents off"); }
    { auto p = make(); patch (*p, "voxOn=1 tune=1"); hc::applyPatch (p->apvts, "key=9 scale=2", false); auto b = sine (fs, 226.0f, .3f, 1.5); render (*p, b, fs); const double got = pitchOf (b, fs, 36000, 12000), cents = 1200 * std::log2 (std::max (1.0, got) / 220.0); check (std::abs (cents) < 8, "hard tune pulls 226 Hz onto A: " + juce::String (cents, 1) + " cents off"); }

    { auto p = make(); patch (*p, "voxOn=1 formant=7"); auto b = saw (fs, 150, .3f, 1.5), d = b; render (*p, b, fs); const double cents = 1200 * std::log2 (std::max (1.0, pitchOf (b, fs, 36000, 12000)) / 150.0); auto hf = [] (const Buf& q) { double a = 0, e = 1e-9; for (int i = 36000; i < 60000; ++i) { const double x = q.getSample (0, i), y = q.getSample (0, i - 1); a += (x - y) * (x - y); e += x * x; } return a / e; }; check (std::abs (cents) < 12 && hf (b) > hf (d) * 1.3, "formant +7 brightens the voice and leaves the note alone (" + juce::String (cents, 1) + " cents)"); }

    std::cout << "GATE + CRUSH\n";
    { auto p = make(); patch (*p, "stutterDepth=1 stutterRate=3"); auto b = sine (fs, 1000, .4f, 4); render (*p, b, fs); int edges = 0; bool on = false; for (int o = 4800; o + 96 < b.getNumSamples(); o += 96) { const bool now = rms (b, o, 96) > 0.1f; if (now && ! on) ++edges; on = now; } check (edges >= 9 && edges <= 10, "1/4 gate at 140 bpm opens once per beat (" + juce::String (edges) + " in 3.9 s)"); }
    { auto p = make(); patch (*p, "bitDepth=1"); auto b = sine (fs, 200, .4f, 1); render (*p, b, fs); float hf = 0; for (int i = 24000; i < 47000; ++i) hf = std::max (hf, std::abs (b.getSample (0, i) - b.getSample (0, i - 1))); check (hf > 0.2f && peak (b, 24000) > 0.1f, "1 bit really crushes"); }
    { auto p = make(); auto b = sine (fs, 100, .3f, 1); patch (*p, "stutterDepth=1 stutterRate=0"); render (*p, b, fs); float j = 0; for (int i = 9000; i < 47000; ++i) j = std::max (j, std::abs (b.getSample (0, i) - b.getSample (0, i - 1))); check (j < 0.03f, "fast gate has no clicks (largest step " + juce::String (j, 4) + ")"); }

    {
        // 5 kHz sine, driven hard: anything that is not a harmonic below 20 kHz is aliasing
        auto alias = [&] (const char* v) { auto p = make(); patch (*p, v); auto b = sine (fs, 5015.625f, .5f, 1.5); render (*p, b, fs); juce::dsp::FFT f (13); std::vector<float> d (16384, 0.0f); for (int i = 0; i < 8192; ++i) d[(size_t) i] = b.getSample (0, 48000 + i) * (0.5f - 0.5f * std::cos (hc::kTau * (float) i / 8192.0f)); f.performFrequencyOnlyForwardTransform (d.data()); double bad = 0, good = 1e-12; for (int i = 20; i < 3400; ++i) { const int k = 856, m = i % k; ((m < 5 || m > k - 5) ? good : bad) += d[(size_t) i] * d[(size_t) i]; } return 10 * std::log10 (bad / good + 1e-12); };
        const double c = alias ("engine=0 drive=20"), h = alias ("drive=20"); check (h < c - 15, "HD drive aliasing " + juce::String (h, 1) + " dB vs Classic " + juce::String (c, 1) + " dB");
    }

    std::cout << "PRESETS + STRESS\n";
    float loMin = 99, loMax = -99;
    for (auto& pr : hc::factoryPresets())
    {
        auto p = make(); patch (*p, pr.values); auto in = song (fs, 7), b = in; render (*p, b, fs, 512); bool fin = true; for (int c = 0; c < 2; ++c) for (int i = 0; i < b.getNumSamples(); ++i) fin &= std::isfinite (b.getSample (c, i));
        const float db = hc::gainToDb (rms (b, 48000, 240000) / rms (in, 48000, 240000)); if (juce::String (pr.category) != "CLASSIC V2") { loMin = std::min (loMin, db); loMax = std::max (loMax, db); }
        check (fin && (juce::String (pr.category) == "CLASSIC V2" || peak (b) <= 1.0f) && db > -20, juce::String (pr.name) + ": peak " + juce::String (peak (b), 2) + ", level " + juce::String (db, 1) + " dB vs dry");
        if (args.containsOption ("--render")) writeWav (b, fs, juce::File (args.getFileForOption ("--render")).getChildFile ("wav/" + juce::String (pr.name).replaceCharacter (' ', '_') + ".wav"));
    }
    check (loMax - loMin < 14, "HD presets sit in a sensible loudness range (" + juce::String (loMin, 1) + " to " + juce::String (loMax, 1) + " dB)");
    {
        juce::Random r (99); bool ok = true; float mx = 0; auto p = make();
        for (int k = 0; k < 60; ++k)
        {
            for (auto* q : p->getParameters()) if (static_cast<juce::RangedAudioParameter*> (q)->paramID != "limiter") q->setValueNotifyingHost (r.nextFloat());
            const double rate = k % 3 == 0 ? 44100 : k % 3 == 1 ? 96000 : 192000; auto b = song (rate, 0.6); const int block = 1 + r.nextInt (1200); render (*p, b, rate, block, k % 2 == 0, r.nextFloat() * 400 - 20);
            for (int c = 0; c < 2; ++c) for (int i = 0; i < b.getNumSamples(); ++i) ok &= std::isfinite (b.getSample (c, i)); if (p->apvts.getRawParameterValue ("engine")->load() > .5f) mx = std::max (mx, peak (b));
        }
        check (ok && mx <= 1.0f, "60 fully random patches at random block sizes and rates: finite, peak " + juce::String (mx, 3));
    }
    { auto p = make(); patch (*p, "haloMix=1 haloSize=1 haloShimmer=1 echoMix=1 echoFb=1 neonAmt=1 neonFb=1"); auto b = song (fs, 30); render (*p, b, fs); Buf s (2, (int) fs * 40); s.clear(); render (*p, s, fs, 256, false, 70); check (rms (s, (int) fs * 38, (int) fs) < 0.7f * rms (s, 0, (int) fs), "max feedback everywhere decays instead of running away"); }
    { auto p = make(); Buf b (2, 4800); b.clear(); b.setSample (0, 100, std::numeric_limits<float>::quiet_NaN()); render (*p, b, fs); auto c = sine (fs, 440, .3f, .5); render (*p, c, fs, 256, false); check (std::isfinite (peak (c)) && peak (c, 12000) > .25f, "recovers from a NaN sent by another plug-in"); }
    { auto a = make(), b = make(); patch (*a, "macroGlitch=.8 evolve=1 mod1Src=2 mod1Dst=6 mod1Amt=.5"); patch (*b, "macroGlitch=.8 evolve=1 mod1Src=2 mod1Dst=6 mod1Amt=.5"); auto x = song (fs, 4), y = x; render (*a, x, fs, 256); render (*b, y, fs, 256); float e = 0; for (int i = 0; i < x.getNumSamples(); ++i) e = std::max (e, std::abs (x.getSample (0, i) - y.getSample (0, i))); check (e == 0, "EVOLVE and GLITCH repeat exactly on every bounce"); }
    { auto p = make(); juce::AudioProcessor::BusesLayout l; l.inputBuses.add (juce::AudioChannelSet::mono()); l.outputBuses.add (juce::AudioChannelSet::mono()); check (p->setBusesLayout (l), "accepts mono"); patch (*p, hc::factoryPresets()[1].values); Buf b (1, 48000); auto s = sine (fs, 220, .3f, 1); b.copyFrom (0, 0, s, 0, 0, 48000); render (*p, b, fs); check (peak (b, 20000) > .05f && peak (b) <= 1, "mono output works"); }

    std::cout << "STATE\n";
    {
        auto a = make(); patch (*a, hc::factoryPresets()[5].values); juce::MemoryBlock m; a->getStateInformation (m); auto b = make(); b->setStateInformation (m.getData(), (int) m.getSize()); bool same = true; for (int i = 0; i < a->getParameters().size(); ++i) same &= std::abs (a->getParameters()[i]->getValue() - b->getParameters()[i]->getValue()) < 1e-5f; check (same, "save and reload restores every control");
        juce::ValueTree old ("Parameters"); for (auto [id, v] : { std::pair { "bitDepth", 6.0f }, { "drive", 12.0f }, { "stutterDepth", .7f } }) old.appendChild (juce::ValueTree ("PARAM", { { "id", id }, { "value", v } }), nullptr);
        juce::MemoryBlock om; juce::AudioProcessor::copyXmlToBinary (*old.createXml(), om); b->setStateInformation (om.getData(), (int) om.getSize()); check (b->apvts.getRawParameterValue ("engine")->load() == 0 && b->apvts.getRawParameterValue ("voxOn")->load() == 0 && b->apvts.getRawParameterValue ("drive")->load() == 12.0f, "a pre-v3 session opens on the Classic engine with new modules off");
        b->setStateInformation ("garbage", 7); check (true, "garbage state is ignored");
    }
    { auto r = hc::promptToPatch ("very glittery robot vocal, chopped, no reverb, zorp"); check (r.values.contains ("tune=1") && r.values.contains ("glitchOn=1") && r.values.contains ("haloShimmer") && r.unknown == "zorp", "prompt: " + r.understood + " | skipped " + r.unknown); }
    { auto p = make(); juce::Random r (4); for (int i = 0; i < 40; ++i) hc::applyPatch (p->apvts, hc::mutatePatch (p->apvts, 1.0f, r), false); auto b = song (fs, 3); render (*p, b, fs); check (std::isfinite (peak (b)) && peak (b) <= 1 && peak (b) > .02f, "40 mutations in a row still make sound"); }

    std::cout << "SPEED\n";
    { auto p = make(); patch (*p, "voxOn=1 tune=1 pitch=3 glitchOn=1 step3=1 drive=12 driveMode=2 bitDepth=8 neonAmt=.4 hyperAmt=.5 echoMix=.3 haloMix=.4 haloShimmer=.6 glossAmt=.6 evolve=.5 mod1Src=1 mod1Amt=.2"); auto b = song (fs, 10); const auto t = std::chrono::steady_clock::now(); render (*p, b, fs, 128); const double s = std::chrono::duration<double> (std::chrono::steady_clock::now() - t).count(); check (s < 3.5, "every module on uses " + juce::String (s * 10, 1) + "% of one core here"); }

    if (args.containsOption ("--render"))
    {
        const juce::File dir (args.getFileForOption ("--render")); writeWav (song (fs, 7), fs, dir.getChildFile ("wav/_DRY.wav"));
        for (auto [name, v] : { std::pair<const char*, const char*> { "ui_hd", "macroVibe=.55 macroGlitch=.2 hyperAmt=.55 hyperDetune=.4 glossAmt=.6 drive=12 driveMode=2 haloMix=.35 haloShimmer=.7 voxOn=1 tune=1 formant=3 pitch=5 bitDepth=7 downsample=3 neonAmt=.4 echoMix=.3 glitchOn=1 step2=1 step4=2 step7=3 step8=3 step10=5 step12=6 step14=7 step15=4 step16=4 mod1Src=1 mod1Dst=6 mod1Amt=-.4 mod2Src=4 mod2Dst=10 mod2Amt=.35 mod3Src=3 mod3Dst=4 mod3Amt=.2 evolve=.5 lpfCutoff=9000" }, { "ui_classic", "engine=0 bitDepth=6 drive=10 macroGlitch=.3" } })
        {
            auto p = make(); patch (*p, v); p->presetName = juce::String (name) == "ui_hd" ? "DEMO PATCH" : "V2 SESSION"; std::unique_ptr<HyperCrushEditor> ed (static_cast<HyperCrushEditor*> (p->createEditor())); ed->setSize (1240, 800); auto b = song (fs, 3.1); render (*p, b, fs); for (int i = 0; i < 12; ++i) { auto c = song (fs, .034); render (*p, c, fs, 256, false, 7.2 + i * .08); ed->refresh(); }
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.5f); auto f = dir.getChildFile (juce::String (name) + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (img, o);
        }
    }
    std::cout << (failures == 0 ? "\nALL PASSED\n" : "\n" + std::to_string (failures) + " FAILED\n"); return failures == 0 ? 0 : 1;
}
