// Offline checks for HyperBloom. No audio device or DAW needed.
//   HyperBloomTests                 run every check
//   HyperBloomTests --render=DIR    also write a WAV per preset and UI screenshots to DIR
#include "../Source/Editor.h"
#include <chrono>
#include <iostream>

static int failures = 0;
static void check (bool ok, const juce::String& what) { std::cout << (ok ? "  ok    " : "  FAIL  ") << what << std::endl; if (! ok) ++failures; }
using Buf = juce::AudioBuffer<float>; using Proc = HyperBloomProcessor;
struct Head : juce::AudioPlayHead { double bpm = 140, ppq = 0; bool playing = true; juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (playing); return p; } };
struct Note { double at, len; int n; float vel = 0.8f; };                  // seconds

static juce::MidiBuffer notes (const std::vector<Note>& v, double fs) { juce::MidiBuffer m; for (auto& n : v) { m.addEvent (juce::MidiMessage::noteOn (1, n.n, n.vel), (int) (n.at * fs)); m.addEvent (juce::MidiMessage::noteOff (1, n.n), (int) ((n.at + n.len) * fs)); } return m; }
static Buf render (Proc& p, const juce::MidiBuffer& all, double fs, double sec, int block = 256, bool prep = true, int chans = 2, double ppq = 0)
{
    Buf b (chans, (int) (fs * sec)); Head h; h.ppq = ppq; p.setPlayHead (&h); if (prep) { p.setRateAndBufferSizeDetails (fs, block); p.prepareToPlay (fs, block); }
    for (int o = 0; o < b.getNumSamples(); o += block) { const int n = std::min (block, b.getNumSamples() - o); juce::MidiBuffer m; m.addEvents (all, o, n, -o); float* c[2] = { b.getWritePointer (0, o), chans > 1 ? b.getWritePointer (1, o) : nullptr }; Buf v (c, chans, n); p.processBlock (v, m); h.ppq += n * h.bpm / 60 / fs; }
    p.setPlayHead (nullptr); return b;
}
static void patch (Proc& p, const juce::String& v) { hb::applyPatch (p.apvts, v, true); }
static bool finite (const Buf& b) { for (int c = 0; c < b.getNumChannels(); ++c) for (int i = 0; i < b.getNumSamples(); ++i) if (! std::isfinite (b.getSample (c, i))) return false; return true; }
static float peak (const Buf& b, int from = 0) { return b.getMagnitude (from, b.getNumSamples() - from); }
static float rms (const Buf& b, double fs, double from, double len) { return b.getRMSLevel (0, (int) (from * fs), (int) (len * fs)); }
// Loudness of the loud parts: 90th percentile of 50 ms windows, so short sounds compare fairly with held ones
static float loudness (const Buf& b, double fs, double len) { std::vector<float> w; for (double t = 0; t + .05 <= len; t += .05) { const float l = b.getRMSLevel (0, (int) (t * fs), (int) (.05 * fs)), r = b.getRMSLevel (1, (int) (t * fs), (int) (.05 * fs)); w.push_back (std::sqrt (0.5f * (l * l + r * r))); } std::sort (w.begin(), w.end()); return hc::gainToDb (w[w.size() * 9 / 10]); }
static double pitchOf (const Buf& b, double fs, double at, double expect)
{
    const int from = (int) (at * fs), n = 16384; const float* x = b.getReadPointer (0, from); const int lo = (int) (fs / expect * 0.8), hi = (int) (fs / expect * 1.25) + 2; std::vector<double> ac ((size_t) hi + 2); int bl = lo; const int mul = std::max (3, (int) (3000 / (fs / expect) / 4));      // measure over several cycles for precision
    for (int L = lo; L <= hi; ++L) { double s = 0, e0 = 1e-12, e1 = 1e-12; for (int i = 0; i < n - hi; ++i) { s += x[i] * x[i + L]; e0 += x[i] * x[i]; e1 += x[i + L] * x[i + L]; } ac[(size_t) L] = s / std::sqrt (e0 * e1); if (ac[(size_t) L] > ac[(size_t) bl]) bl = L; }
    double per = bl; for (int k = 2; k <= mul; ++k) { const int c = (int) std::lround (per * k); double best = -2; int bi = c; double v[5]; for (int d = -2; d <= 2; ++d) { double s = 0, e0 = 1e-12, e1 = 1e-12; for (int i = 0; i < 6000; ++i) { s += x[i] * x[i + c + d]; e0 += x[i] * x[i]; e1 += x[i + c + d] * x[i + c + d]; } v[d + 2] = s / std::sqrt (e0 * e1); if (v[d + 2] > best) { best = v[d + 2]; bi = d + 2; } } double f = 0; if (bi > 0 && bi < 4) { const double den = v[bi - 1] - 2 * v[bi] + v[bi + 1]; if (std::abs (den) > 1e-12) f = 0.5 * (v[bi - 1] - v[bi + 1]) / den; } per = (c + bi - 2 + f) / k; }
    return fs / per;
}
static int onsets (const Buf& b, double fs, double from, double to) { int c = 0; bool on = false; const int w = (int) (fs * 0.002); for (int o = (int) (from * fs); o + w < (int) (to * fs); o += w) { const float r = b.getRMSLevel (0, o, w); if (! on && r > 0.03f) { on = true; ++c; } else if (on && r < 0.004f) on = false; } return c; }
static void writeWav (const Buf& b, double fs, const juce::File& f) { f.deleteFile(); f.getParentDirectory().createDirectory(); juce::WavAudioFormat w; if (std::unique_ptr<juce::AudioFormatWriter> o { w.createWriterFor (new juce::FileOutputStream (f), fs, 2, 24, {}, 0) }) o->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); }

// Fitting phrase for each kind of sound
static std::vector<Note> phrase (const juce::String& cat)
{
    const double q = 60.0 / 140; std::vector<Note> v; auto add = [&] (double beat, double len, std::initializer_list<int> ns, float vel = 0.8f) { for (int n : ns) v.push_back ({ beat * q, len * q * 0.95, n, vel }); };
    if (cat == "BASS") { add (0, 1.5, { 45 }); add (1.5, .5, { 45 }, .6f); add (2, 1.5, { 48 }); add (3.5, .5, { 52 }); add (4, 2, { 41 }, 1); add (6, 1, { 43 }); add (7, 1, { 55 }); }
    else if (cat == "PAD" || cat == "FX" || cat == "BOWED" || cat == "FIELD") { add (0, 4, { 57, 64, 72 }); add (4, 4, { 53, 60, 69 }); }
    else if (cat == "ARP" || cat == "GLITCH") { add (0, 4, { 57, 60, 64, 71 }); add (4, 4, { 53, 57, 60, 67 }); }
    else if (cat == "KEYS" || cat == "STRUCK" || cat == "PLUCKED") { add (0, 1.5, { 57, 64, 72 }); add (1.5, .5, { 76 }, .5f); add (2, 2, { 71 }); add (4, 1.5, { 53, 60, 69 }); add (5.5, .5, { 72 }); add (6, 2, { 76, 64 }, .9f); }
    else { add (0, .5, { 69 }); add (.5, .5, { 72 }); add (1, 1, { 76 }); add (2, .5, { 74 }); add (2.5, .5, { 72 }); add (3, 1, { 79 }, 1); add (4, .75, { 77 }); add (4.75, .75, { 76 }); add (5.5, .5, { 72 }); add (6, 2, { 74 }); }
    return v;
}

// Screenshots of every page with a busy patch playing
static void shots (const juce::File& dir)
{
    const double fs = 48000; auto make = [] { return std::make_unique<Proc>(); };
    for (int page = 0; page < 3; ++page)
    {
        auto p = make(); patch (*p, "bloom=.35 talk=.2 aDetune=.42 aShape=.3 bType=3 bLevel=.6 bShape=.55 bTone=.4 bUni=5 sub=.2 noise=.1 cutoff=5200 reso=.35 fEnv=.4 aA=25 aR=500 mD=600 vib=.3 glide=30 chord=4 arpOn=1 arpMode=2 arpOct=2 arpStep3=2 arpStep4=1 arpStep7=4 arpStep8=5 arpStep11=3 arpStep14=1 arpStep15=2 glitchOn=1 step3=1 step4=2 step7=3 step8=3 step11=5 step14=7 step15=4 step16=4 drive=9 bits=11 hyper=.4 echoMix=.25 haloMix=.35 haloShimmer=.6 gloss=.45 width=1.3 mod1Src=1 mod1Dst=5 mod1Amt=.35 mod2Src=8 mod2Dst=10 mod2Amt=-.25 mod3Src=7 mod3Dst=12 mod3Amt=.3"); p->presetName = "DEMO PATCH";
        std::unique_ptr<HyperBloomEditor> ed (static_cast<HyperBloomEditor*> (p->createEditor())); ed->setSize (1240, 800); ed->showPage (page); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 57, 0.9f), 0); render (*p, m, fs, 1.55); for (int i = 0; i < 12; ++i) { render (*p, {}, fs, .02, 256, false, 2, 3.6 + i * .04); ed->refresh(); }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.5f); auto f = dir.getChildFile ("ui_" + juce::String (page) + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (img, o);
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const juce::ArgumentList args (argc, argv); const double fs = 48000; auto make = [] { return std::make_unique<Proc>(); };
    if (args.containsOption ("--shots")) { shots (juce::File (args.getFileForOption ("--shots"))); return 0; }
    const juce::String plain = "aUni=1 aDetune=0 ";
    if (args.containsOption ("--tune")) { for (int t = 0; t < hb::kNumOscTypes; ++t) for (int n : { 33, 57, 81 }) { auto p = make(); patch (*p, plain + "aType=" + juce::String (t) + (t == hb::oFm ? " aTone=.1 aShape=.2" : t == hb::oPluck ? " aTone=1 aShape=.6" : t == hb::oVox ? " aShape=.5" : "")); writeWav (render (*p, notes ({ { 0, 3, n } }, fs), fs, 3), fs, juce::File (args.getFileForOption ("--tune")).getChildFile (juce::String (t) + "_" + juce::String (n) + ".wav")); } return 0; }

    std::cout << "TUNING\n";
    for (int t = 0; t < hb::kNumOscTypes; ++t) if (! BOTANICA || t != 5)         // seeds fall at random, so they have no single pitch to measure
        for (double r : { 44100.0, 48000.0, 96000.0 })
        {
            double worst = 0; for (int n : { 33, 57, 81 }) { auto p = make(); patch (*p, plain + "aType=" + juce::String (t) + (t == hb::oFm ? " aTone=.1 aShape=.2" : t == hb::oPluck ? " aTone=1 aShape=.6" : t == hb::oVox ? " aShape=.5" : "")); auto b = render (*p, notes ({ { 0, 2, n } }, r), r, 1.2); const double want = 440 * std::pow (2.0, (n - 69) / 12.0), c = 1200 * std::log2 (pitchOf (b, r, 0.4, want) / want); if (std::abs (c) > std::abs (worst)) worst = c; }
            check (std::abs (worst) < 5, juce::String (hb::kOscTypes[t]) + " at " + juce::String (r) + ": worst " + juce::String (worst, 2) + " cents off over A1 A3 A5");
        }
    {
        // 4.1 kHz saw: anything that is not a harmonic below 18 kHz is aliasing
        for (int t : BOTANICA ? std::vector<int> { 0, 1, 2, 6 } : std::vector<int> { 0, 1, 2, 5 }) { auto p = make(); patch (*p, plain + "aType=" + juce::String (t) + " aShape=" + (t == 2 ? ".6 aTone=.1" : "0")); auto b = render (*p, notes ({ { 0, 3, 108 } }, fs), fs, 1.5); juce::dsp::FFT f (14); std::vector<float> d (32768, 0.0f); for (int i = 0; i < 16384; ++i) d[(size_t) i] = b.getSample (0, 24000 + i) * std::pow (std::sin (hc::kPi * (float) i / 16384.0f), 4.0f); f.performFrequencyOnlyForwardTransform (d.data()); const double k = 4186.009 * 16384 / fs; double bad = 0, good = 1e-12; for (int i = 30; i < 6144; ++i) { const double m = std::abs (i / k - std::round (i / k)) * k; (m < 6 ? good : bad) += d[(size_t) i] * d[(size_t) i]; } const double db = 10 * std::log10 (bad / good + 1e-12); const bool airy = BOTANICA && (t == 0 || t == 6); check (db < (airy ? -30 : -40), juce::String (hb::kOscTypes[t]) + (airy ? " at C8 breath noise plus aliasing " : " at C8 aliasing ") + juce::String (db, 1) + " dB"); }
    }

    std::cout << "PLAYING\n";
    { auto p = make(); auto b = render (*p, {}, fs, 1); check (peak (b) == 0, "silent until played"); }
    { auto p = make(); patch (*p, "aA=.5"); auto b = render (*p, notes ({ { 0.1003, 0.3, 60 } }, fs), fs, 2, 512); int first = 0; while (first < b.getNumSamples() && std::abs (b.getSample (0, first)) < 1e-4f) ++first; const double lateMs = (first - p->getLatencySamples()) / fs * 1000 - 100.3; check (std::abs (lateMs) < 0.6, "notes start on time inside a block (" + juce::String (lateMs, 2) + " ms after latency compensation)"); check (peak (b, 80000) < 1e-4f, "release reaches silence"); }
    { auto p = make(); patch (*p, "aR=800"); std::vector<Note> v; for (int i = 0; i < 60; ++i) v.push_back ({ i * 0.03, 0.8, 40 + (i * 7) % 48 }); auto b = render (*p, notes (v, fs), fs, 4); check (finite (b) && peak (b) <= 1.0f, "60 fast overlapping notes steal voices safely, peak " + juce::String (peak (b), 2)); check (p->engine.uiVoices.load() == 0, "no stuck voices afterwards"); }
    {
        auto p = make(); patch (*p, plain + "aType=6 aA=.5 aR=5"); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), 0); m.addEvent (juce::MidiMessage::noteOn (1, 60, 0.8f), 10); m.addEvent (juce::MidiMessage::noteOff (1, 60), 4800); m.addEvent (juce::MidiMessage::controllerEvent (1, 64, 0), 48000);
        auto b = render (*p, m, fs, 2); check (rms (b, fs, .7, .2) > .05f && rms (b, fs, 1.5, .3) < 1e-4f, "sustain pedal holds and lets go");
    }
    { auto p = make(); patch (*p, plain + "aType=6 bend=12"); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::pitchWheel (1, 16383), 0); m.addEvent (juce::MidiMessage::noteOn (1, 57, 0.8f), 1); auto b = render (*p, m, fs, 1); check (std::abs (1200 * std::log2 (pitchOf (b, fs, .4, 440) / 440)) < 5, "pitch wheel reaches the bend range"); }
    for (int mode : { 1, 2 }) { auto p = make(); patch (*p, plain + "aType=6 aS=1 mode=" + juce::String (mode)); auto b = render (*p, notes ({ { 0, 2, 57 }, { .5, .5, 69 } }, fs), fs, 2.4); const double a = pitchOf (b, fs, .1, 220), c = pitchOf (b, fs, .6, 440), d = pitchOf (b, fs, 1.3, 220); check (std::abs (a - 220) < 1 && std::abs (c - 440) < 2 && std::abs (d - 220) < 1 && rms (b, fs, 2.3, .05) < .01f, juce::String (hb::kVoiceModes[mode]) + ": new note takes over, old one returns, then stops"); }
    {
        int out[6]; hb::Patch q {}; q.key = 9; q.scale = 1; q.chord = 3; auto is = [&] (int root, std::vector<int> want) { const int n = hb::Engine::buildChord (root, q, out); return std::vector<int> (out, out + n) == want; };
        check (is (57, { 57, 60, 64 }) && is (60, { 60, 64, 67 }) && is (59, { 59, 62, 65 }) && is (55, { 55, 59, 62 }), "one-finger triads fit A minor: Am, C, Bdim, G"); q.key = 0; q.scale = 0; q.chord = 4; check (is (60, { 60, 64, 67, 71 }) && is (55, { 55, 59, 62, 65 }) && is (62, { 62, 65, 69, 72 }), "sevenths fit C major: Cmaj7, G7, Dm7");
        auto p = make(); patch (*p, "chord=4 aR=20"); auto b = render (*p, notes ({ { 0, .5, 60 } }, fs), fs, 2); check (p->engine.uiVoices.load() == 0 && peak (b, 60000) < 1e-3f, "chord notes all release together");
    }

    for (int n : { 0, 5, 12, 127 }) { auto p = make(); patch (*p, "aType=4 aDetune=1 aTone=1 aOct=" + juce::String (n < 64 ? -3 : 3)); auto b = render (*p, notes ({ { 0, .4, n } }, fs), fs, .5); check (finite (b), "PLUCK survives extreme note " + juce::String (n)); }

    std::cout << "ARP + RHYTHM\n";
    {
        // Each event step must add sound, and only while something is playing
        for (int e = hb::kFirstEvent; e < hb::kActions.size(); ++e)
        {
            auto run = [&] (float amt, bool key) { auto p = make(); patch (*p, plain + "aType=6 aLevel=.2 glitchOn=1 eventAmt=" + juce::String (amt) + " step5=" + juce::String (e)); return render (*p, key ? notes ({ { 0, 1.6, 60 } }, fs) : juce::MidiBuffer(), fs, 1.2); };
            auto a = run (1, true), b = run (0, true), c = run (1, false); double d = 0; for (int i = 0; i < a.getNumSamples(); ++i) d += std::pow (a.getSample (0, i) - b.getSample (0, i), 2.0); check (std::sqrt (d / a.getNumSamples()) > 0.004 && finite (a) && peak (c) == 0, hb::kActions[e] + " step adds its own sound (" + juce::String (std::sqrt (d / a.getNumSamples()), 3) + ") and stays quiet with no note");
        }
        auto p = make(); patch (*p, plain + "aType=6 chipArp=3"); auto b = render (*p, notes ({ { 0, 2, 57 } }, fs), fs, 1.5); const double fr[] = { 220.0, 277.18, 329.63, 440.0 }; int wins[4] = {}; for (int at = 12000; at + 960 < 60000; at += 480) { double best = 0; int w = 0; for (int k = 0; k < 4; ++k) { double re = 0, im = 0; for (int i = 0; i < 960; ++i) { re += b.getSample (0, at + i) * std::cos (6.283185307 * fr[k] * i / fs); im += b.getSample (0, at + i) * std::sin (6.283185307 * fr[k] * i / fs); } if (re * re + im * im > best) { best = re * re + im * im; w = k; } } ++wins[w]; } const bool ok = wins[0] > 8 && wins[1] > 8 && wins[2] > 8 && wins[3] > 8; check (ok, "chip chord plays A C# E A from one key");
    }
    const juce::String blip = plain + "aType=6 aA=.5 aD=20 aS=0 aR=5 ";
    { auto p = make(); patch (*p, blip + "arpOn=1 arpRate=3 arpGate=.5"); auto b = render (*p, notes ({ { 0, 60.0 / 140 * 4, 69 } }, fs), fs, 2.5); const int c = onsets (b, fs, 0, 1.75); check (c == 16, "1/16 arp plays 16 notes in a bar (" + juce::String (c) + ")"); check (rms (b, fs, 2.2, .2) < 1e-4f && p->engine.uiVoices.load() == 0, "arp stops when the keys are released"); }
    { auto p = make(); patch (*p, blip + "arpOn=1 arpRate=1 arpGate=.3 arpStep2=1 arpStep4=4 arpStep6=1"); auto b = render (*p, notes ({ { 0, 60.0 / 140 * 4, 69 } }, fs), fs, 2.5); const int c = onsets (b, fs, 0, 1.75); check (c == 8, "rests stay silent and a ratchet plays three times (" + juce::String (c) + " hits, want 8)"); }
    { auto p = make(); patch (*p, plain + "aType=6 aS=1 aR=5 arpOn=1 arpRate=1 arpMode=0 arpOct=2"); auto b = render (*p, notes ({ { 0, 3, 57 }, { 0, 3, 64 } }, fs), fs, 1.2); bool ok = true; const double want[] = { 220, 329.63, 440, 659.26 }; for (int i = 0; i < 4; ++i) { Buf s (2, 20000); s.clear(); const int at = (int) ((i * 30.0 / 140 + .03) * fs); double best = 0; int bw = -1; for (int w = 0; w < 4; ++w) { double re = 0, im = 0; for (int k = 0; k < 4000; ++k) { re += b.getSample (0, at + k) * std::cos (6.28318530718 * want[w] * k / fs); im += b.getSample (0, at + k) * std::sin (6.28318530718 * want[w] * k / fs); } if (re * re + im * im > best) { best = re * re + im * im; bw = w; } } ok &= bw == i; } check (ok, "UP over two octaves plays A E A' E'"); }
    { auto p = make(); patch (*p, "arpOn=1 arpHold=1 arpRate=3 aR=20"); auto b = render (*p, notes ({ { 0, .2, 60 } }, fs), fs, 3); check (rms (b, fs, 2, .8) > .02f, "HOLD keeps the arp going"); hb::applyPatch (p->apvts, "arpOn=0", false); b = render (*p, {}, fs, 1, 256, false); check (p->engine.uiVoices.load() == 0, "turning the arp off leaves nothing hanging"); }
    { auto a = make(), b = make(); for (auto* p : { a.get(), b.get() }) patch (*p, "arpOn=1 arpMode=4 arpOct=3 glitchOn=1 step3=1 step7=2 step11=3 glitchChance=.6 talk=.5 mod1Src=2 mod1Amt=.5"); auto m = notes ({ { 0, 3, 57 }, { 0, 3, 60 } }, fs); auto x = render (*a, m, fs, 3), y = render (*b, m, fs, 3); float e = 0; for (int i = 0; i < x.getNumSamples(); ++i) e = std::max (e, std::abs (x.getSample (0, i) - y.getSample (0, i))); check (e == 0, "random arp, glitch and TALK repeat exactly on every bounce"); }

    std::cout << "PRESETS\n"; float lo = 99, hi = -99; std::map<juce::String, int> names; if (args.containsOption ("--trim")) std::cout << "(trim mode)\n";
    for (auto& pr : hb::factoryPresets())
    {
        for (auto& t : juce::StringArray::fromTokens (pr.values, " ", "")) if (t.isNotEmpty()) { auto q = make(); auto* par = q->apvts.getParameter (t.upToFirstOccurrenceOf ("=", false, false)); const float v = t.fromFirstOccurrenceOf ("=", false, false).getFloatValue(); if (par == nullptr || v < par->getNormalisableRange().start - 1e-4f || v > par->getNormalisableRange().end + 1e-4f) check (false, juce::String (pr.name) + ": bad setting " + t); }
        auto p = make(); patch (*p, pr.values); auto b = render (*p, notes (phrase (pr.category), fs), fs, 6.5, 512); const float db = loudness (b, fs, 3.4); if (juce::String (pr.name) != "INIT") { lo = std::min (lo, db); hi = std::max (hi, db); } ++names[pr.name]; if (args.containsOption ("--trim")) std::cout << "TRIM|" << pr.name << "|" << db << "\n";
        check (finite (b) && peak (b) <= 1.0f && peak (b) > .08f, juce::String (pr.name) + ": peak " + juce::String (peak (b), 2) + ", level " + juce::String (db, 1) + " dB");
        if (args.containsOption ("--render")) writeWav (b, fs, juce::File (args.getFileForOption ("--render")).getChildFile ("wav/" + juce::String (pr.category) + "_" + juce::String (pr.name).replaceCharacter (' ', '_') + ".wav"));
    }
    check (hi - lo < 6, "presets sit in a sensible loudness range (" + juce::String (lo, 1) + " to " + juce::String (hi, 1) + " dB)"); check (names.size() == hb::factoryPresets().size(), "every preset name is unique");

    std::cout << "STRESS + STATE\n";
    {
        juce::Random r (99); bool ok = true; float mx = 0; auto p = make();
        for (int k = 0; k < 80; ++k)
        {
            for (auto* q : p->getParameters()) if (static_cast<juce::RangedAudioParameter*> (q)->paramID != "limiter") q->setValueNotifyingHost (r.nextFloat());
            const double rate = k % 3 == 0 ? 44100 : k % 3 == 1 ? 96000 : 192000; std::vector<Note> v; for (int i = 0; i < 14; ++i) v.push_back ({ r.nextFloat() * .5, r.nextFloat() * .4, r.nextInt (128), r.nextFloat() }); auto b = render (*p, notes (v, rate), rate, 0.6, 1 + r.nextInt (1200), k % 2 == 0 || k % 3 != (k - 1) % 3, 2, r.nextFloat() * 400 - 20); ok &= finite (b); mx = std::max (mx, peak (b));
        }
        check (ok && mx <= 1.0f, "80 fully random patches at random rates and block sizes: finite, peak " + juce::String (mx, 3));
    }
    { auto p = make(); patch (*p, "reso=1 fDrive=1 cutoff=300 fEnv=1 mD=2000 aS=1"); auto b = render (*p, notes ({ { 0, 3, 36 }, { 0, 3, 48 }, { 0, 3, 60 } }, fs), fs, 6); check (finite (b) && peak (b, 280000) < 1e-3f, "full resonance stays under control and dies away"); }
    { auto p = make(); check (p->setBusesLayout ({ {}, { juce::AudioChannelSet::mono() } }), "accepts mono output"); auto b = render (*p, notes ({ { 0, 1, 60 } }, fs), fs, 1, 256, true, 1); check (peak (b) > .05f, "mono output works"); }
    { auto a = make(), b = make(); patch (*a, hb::factoryPresets()[8].values); juce::MemoryBlock m; a->getStateInformation (m); b->setStateInformation (m.getData(), (int) m.getSize()); bool same = true; for (int i = 0; i < a->getParameters().size(); ++i) same &= std::abs (a->getParameters()[i]->getValue() - b->getParameters()[i]->getValue()) < 1e-5f; check (same, "save and reload restores every control"); b->setStateInformation ("garbage", 7); check (true, "garbage state is ignored"); }
    { auto r = hb::promptToPatch ("dreamy choir pad, no echo, no reverb, zorp"); check (r.values.contains ("aType=3") && r.values.contains ("haloMix=0.0") && r.values.contains ("echoMix=0.0") && r.unknown == "zorp", "words: " + r.understood + " | skipped " + r.unknown); }
    { auto p = make(); juce::Random r (4); int quiet = 0; for (int i = 0; i < 40; ++i) { hb::applyPatch (p->apvts, hb::mutatePatch (p->apvts, 1.0f, r), false); auto b = render (*p, notes ({ { 0, .8, 60 }, { 0, .8, 64 } }, fs), fs, 1); if (! finite (b) || peak (b) < .02f) ++quiet; } check (quiet == 0, "40 mutations in a row all make sound (" + juce::String (quiet) + " silent)"); }

    std::cout << "SPEED\n";
    { std::vector<Note> v; for (int i = 0; i < 16; ++i) v.push_back ({ 0, 10, 40 + i * 3 }); for (const char* s : { "aS=1", "aS=1 bLevel=.8 bType=3 bUni=7 cutoff=4000 drive=12 hyper=.4 echoMix=.3 haloMix=.4 haloShimmer=.6 gloss=.5" }) { auto p = make(); patch (*p, s); auto m = notes (v, fs); const auto t = std::chrono::steady_clock::now(); render (*p, m, fs, 5, 128); const double c = 20 * std::chrono::duration<double> (std::chrono::steady_clock::now() - t).count(); check (c < 60, "16 voices held use " + juce::String (c, 1) + "% of one core here  [" + s + "]"); } }

    if (args.containsOption ("--render"))
    {
        const juce::File dir (args.getFileForOption ("--render"));
        {
            // Demo: every part is HyperBloom, one instance per track
            const double q = 60.0 / 140; const int bars = 16; Buf mix (2, (int) (fs * (bars * 4 * q + 3))); mix.clear(); static const int root[4] = { 57, 53, 60, 55 };
            auto track = [&] (const char* name, const char* extra, float gain, const std::vector<Note>& v) { for (auto& pr : hb::factoryPresets()) if (juce::String (pr.name) == name) { auto p = make(); patch (*p, pr.values); hb::applyPatch (p->apvts, juce::String ("key=9 scale=1 ") + extra, false); auto b = render (*p, notes (v, fs), fs, mix.getNumSamples() / fs, 512); for (int c = 0; c < 2; ++c) mix.addFrom (c, 0, b, c, 0, b.getNumSamples(), gain); } };
            std::vector<Note> pad, gate, lead, chop, bass, spark; auto at = [&] (std::vector<Note>& v, double beat, double len, int n, float vel = .8f) { v.push_back ({ beat * q, len * q * .97, n, vel }); };
            static const double mt[] = { 0, .75, 1.5, 2, 2.5, 3 }; static const int mel[4][6] = { { 76, 74, 72, 76, 79, 76 }, { 77, 76, 72, 74, 76, 72 }, { 79, 76, 74, 76, 79, 84 }, { 83, 79, 74, 79, 76, 74 } };
            for (int b = 0; b < bars; ++b)
            {
                const int r = root[b % 4]; const double t = b * 4; if (b < 4) at (pad, t, 4, r); if (b >= 4) at (gate, t, 4, r); if (b >= 2) at (spark, t, 4, r, .6f); if (b >= 4 && b < 8) at (chop, t, 4, r + 12);
                if (b >= 4 && b != 7) for (double x : { 0.0, 1.5, 2.75 }) at (bass, t + x, x == 0 ? 1.4 : 1.1, r - 12, x == 0 ? 1.0f : .8f); if (b >= 8) for (int i = 0; i < 6; ++i) at (lead, t + mt[i], i == 5 ? 1 : (mt[i + 1] - mt[i]), mel[b % 4][i], i == 0 ? 1.0f : .75f);
            }
           #if BOTANICA
            track ("MIST OVER FERNS", "chord=3", 1.0f, pad); track ("CLIMBING VINE", "chord=3", .8f, gate); track ("STREAM STONES", "chord=3", .7f, spark); track ("PAN PIPES", "chord=3", .5f, chop); track ("UPRIGHT ROOT", "", .8f, bass); track ("HOLLOW LOG", "", 1.0f, lead);
           #else
            track ("CLOUD CHOIR", "", 1.0f, pad); track ("ANTHEM GATE", "", .75f, gate); track ("SPARKLE ENGINE", "chord=3", .6f, spark); track ("VOCAL CHOPS", "chord=3", .9f, chop); track ("808 MELTDOWN", "", .75f, bass); track ("CANDY SAW", "", .9f, lead);
           #endif
            mix.applyGain (.95f / std::max (.01f, peak (mix))); mix.applyGainRamp (mix.getNumSamples() - 48000, 48000, 1, 0); writeWav (mix, fs, dir.getChildFile ("" SYNTH_NAME " Demo.wav"));
        }
        shots (dir);
    }
    std::cout << (failures == 0 ? "\nALL PASSED\n" : "\n" + std::to_string (failures) + " FAILED\n"); return failures == 0 ? 0 : 1;
}
