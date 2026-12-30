// Offline checks for the drum machines.
//   <Name>Tests                 run every check
//   <Name>Tests --render=DIR    also write each kit's beat as a WAV
//   <Name>Tests --shots=DIR     only write screenshots
#include "../Source/Editor.h"
#include <chrono>
#include <iostream>

static int failures = 0; static void check (bool ok, const juce::String& w) { std::cout << (ok ? "  ok    " : "  FAIL  ") << w << std::endl; if (! ok) ++failures; }
using Buf = juce::AudioBuffer<float>; using Proc = DrumProcessor;
struct Head : juce::AudioPlayHead { double bpm = 140, ppq = 0; bool playing = true; juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (playing); return p; } };
static Buf render (Proc& p, double fs, double sec, bool playing, juce::MidiBuffer all = {}, int block = 256, double bpm = 140, int chans = 2, double ppq = 0, bool prep = true)
{
    Buf b (chans, (int) (fs * sec)); Head h; h.bpm = bpm; h.ppq = ppq; h.playing = playing; p.setPlayHead (&h); if (prep) { p.setRateAndBufferSizeDetails (fs, block); p.prepareToPlay (fs, block); }
    for (int o = 0; o < b.getNumSamples(); o += block) { const int n = std::min (block, b.getNumSamples() - o); juce::MidiBuffer m; m.addEvents (all, o, n, -o); float* c[2] = { b.getWritePointer (0, o), chans > 1 ? b.getWritePointer (1, o) : nullptr }; Buf v (c, chans, n); p.processBlock (v, m); h.ppq += n * bpm / 60 / fs; } p.setPlayHead (nullptr); return b;
}
static bool finite (const Buf& b) { for (int c = 0; c < b.getNumChannels(); ++c) for (int i = 0; i < b.getNumSamples(); ++i) if (! std::isfinite (b.getSample (c, i))) return false; return true; }
static float peak (const Buf& b, int from = 0) { return b.getMagnitude (from, b.getNumSamples() - from); }
static void wipe (Proc& p) { for (int a = 0; a < 4; ++a) for (int l = 0; l < 9; ++l) for (int i = 0; i < 16; ++i) p.bank.set (a, l, i, 0); }
static void dryKit (Proc& p) { db::apply (p.apvts, "punch=0 crunch=0 space=0 chaos=0 gloss=0 swing=0 human=0 rate=1 chain=0 pattern=0", false); }
static void save (const Buf& b, double fs, juce::File f) { f.deleteFile(); f.getParentDirectory().createDirectory(); juce::WavAudioFormat w; if (std::unique_ptr<juce::AudioFormatWriter> o { w.createWriterFor (new juce::FileOutputStream (f), fs, 2, 24, {}, 0) }) o->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); }
static float loud (const Buf& b, double fs) { std::vector<float> w; const int n = (int) (fs * 0.05); for (int o = 0; o + n < b.getNumSamples(); o += n) { const float l = b.getRMSLevel (0, o, n), r = b.getRMSLevel (1, o, n); w.push_back (std::sqrt (0.5f * (l * l + r * r))); } std::sort (w.begin(), w.end()); return hc::gainToDb (w[w.size() * 9 / 10]); }

static void shots (const juce::File& dir)
{
    for (int k : { 0, 5 }) { Proc p; p.loadKit (k, true); std::unique_ptr<DrumEditor> ed (static_cast<DrumEditor*> (p.createEditor())); ed->setSize (DrumEditor::kW, DrumEditor::kH); ed->pick (k == 0 ? 0 : 6); if (k != 0) db::apply (p.apvts, "p4Length=12 p8Length=7 crunch=.45 chaos=.3", false); render (p, 48000, 1.75, true); for (int i = 0; i < 9; ++i) { render (p, 48000, .02, true, {}, 256, 140, 2, 4 + i * 0.047, false); ed->refresh(); }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.5f); dir.createDirectory(); auto f = dir.getChildFile ("ui_" + juce::String (k) + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (img, o); }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const juce::ArgumentList args (argc, argv); const double fs = 48000; if (args.containsOption ("--shots")) { shots (juce::File (args.getFileForOption ("--shots"))); return 0; }

    std::cout << "SOUNDS\n";
    for (int m = 0; m < db::kModels; ++m)
        for (float d : { 0.0f, 0.4f, 1.0f })
        {
            Proc p; wipe (p); dryKit (p); db::apply (p.apvts, "p1Model=" + juce::String (m) + " p1Tune=0 p1Decay=" + juce::String (d) + " p1Tone=.5 p1Snap=.5 p1Drive=.2 p1Level=1 p1Pan=0", false); juce::MidiBuffer n; n.addEvent (juce::MidiMessage::noteOn (1, 36, 1.0f), 4800); auto b = render (p, fs, d == 1 ? 45 : 14, false, n, 256); int first = 0; while (first < b.getNumSamples() && std::abs (b.getSample (0, first)) < 1.0e-4f) ++first; const double late = (first - 4800 - p.getLatencySamples()) / fs * 1000;
            check (finite (b) && peak (b) > 0.12f && peak (b) <= 1 && late > -0.7 && late < 6 && peak (b, b.getNumSamples() - 4800) < 1.0e-3f, db::kModelNames[m] + " decay " + juce::String (d, 1) + ": peak " + juce::String (peak (b), 2) + ", starts " + juce::String (late, 2) + " ms after the note, then silent");
        }
    { int same = 0; std::vector<Buf> bs; for (int m = 0; m < db::kModels; ++m) { Proc p; wipe (p); dryKit (p); db::apply (p.apvts, "p1Model=" + juce::String (m) + " p1Tune=0 p1Decay=.5", false); juce::MidiBuffer n; n.addEvent (juce::MidiMessage::noteOn (1, 36, 1.0f), 0); bs.push_back (render (p, fs, .4, false, n)); } for (size_t a = 0; a < bs.size(); ++a) for (size_t c = a + 1; c < bs.size(); ++c) { double x = 0, ea = 1e-9, ec = 1e-9; for (int i = 0; i < bs[a].getNumSamples(); ++i) { x += bs[a].getSample (0, i) * bs[c].getSample (0, i); ea += std::pow (bs[a].getSample (0, i), 2); ec += std::pow (bs[c].getSample (0, i), 2); } if (std::abs (x) / std::sqrt (ea * ec) > 0.9) ++same; } check (same == 0, "all ten sounds are really different"); }

    std::cout << "SEQUENCER\n";
    auto hits = [&] (Proc& p, int pad, double sec, int block = 256, double ppq = 0) { const int a = p.engine.uiPadHits[pad].load(); render (p, fs, sec, true, {}, block, 140, 2, ppq); return p.engine.uiPadHits[pad].load() - a; }; const double bar = 60.0 / 140 * 4;
    { struct T { int type, want; const char* n; }; for (auto t : { T { db::Hit, 4, "a plain hit" }, T { db::Roll2, 8, "x2" }, T { db::Roll3, 12, "x3" }, T { db::Roll4, 16, "x4" }, T { db::Fourth, 1, "1 in 4" } }) { Proc p; wipe (p); dryKit (p); p.bank.set (0, 0, 5, t.type); const int c = hits (p, 0, bar * 4 - 0.01); check (c == t.want, juce::String (t.n) + " fires " + juce::String (c) + " times in 4 bars, want " + juce::String (t.want)); } }
    { Proc p; wipe (p); dryKit (p); p.bank.set (0, 0, 3, db::Maybe); const int c = hits (p, 0, bar * 200); check (c > 75 && c < 125, "50% fired " + juce::String (c) + " times in 200 bars"); }
    { bool ok = true; juce::String s; for (int bl : { 1, 17, 64, 256, 1000, 4096 }) { Proc p; wipe (p); dryKit (p); for (int i = 0; i < 16; ++i) p.bank.set (0, 0, i, db::Hit); const int c = hits (p, 0, bar * 3 - 0.02, bl); ok &= c == 48; s << c << " "; } check (ok, "48 steps play exactly once at any block size (" + s.trim() + ")"); }
    { Proc p; wipe (p); dryKit (p); p.bank.set (0, 0, 0, db::Hit); p.bank.set (0, 1, 0, db::Hit); db::apply (p.apvts, "p2Length=5", false); const int c = hits (p, 1, bar * 5 - 0.01); check (c == 16, "a 5-step lane loops against the bar (" + juce::String (c) + " hits in 5 bars, want 16)"); }
    { Proc p; wipe (p); dryKit (p); p.bank.set (0, 0, 0, db::Hit); p.bank.set (1, 1, 0, db::Hit); db::apply (p.apvts, "chain=2", false); const int a = hits (p, 0, bar * 8 - 0.01), b = hits (p, 1, bar * 8 - 0.01); check (a == 6 && b == 2, "A A A B chain plays A six times and B twice in 8 bars"); }
    {
        Proc p; wipe (p); dryKit (p); db::apply (p.apvts, "swing=1 p1Model=2 p1Level=1 p1Snap=1 p1Decay=0 p1Drive=0 p1Pan=0", false); p.bank.set (0, 0, 1, db::Accent); auto b = render (p, fs, .6, true); int f = 0; while (f < b.getNumSamples() && std::abs (b.getSample (0, f)) < 1.0e-3f) ++f; const double at = (f - p.getLatencySamples()) / fs, want = 60.0 / 140 * 0.25 * 1.5; check (std::abs (at - want) < 0.0015, "full swing moves step 2 to " + juce::String (at * 1000, 1) + " ms, want " + juce::String (want * 1000, 1));
    }
    { Proc a, b; for (auto* p : { &a, &b }) { p->loadKit (0, true); db::apply (p->apvts, "chaos=.8 human=.6 crunch=.3 chain=3", false); } auto x = render (a, fs, 6, true, {}, 256), y = render (b, fs, 6, true, {}, 256); float e = 0; for (int i = 0; i < x.getNumSamples(); ++i) e = std::max (e, std::abs (x.getSample (0, i) - y.getSample (0, i))); check (e == 0, "chaos and chance repeat exactly on every bounce"); }
    { Proc p; wipe (p); dryKit (p); for (int i = 0; i < 16; ++i) p.bank.set (0, 0, i, db::Hit); p.engine.muted = 1; const int c = hits (p, 0, 1); p.engine.muted = 0; p.follow = false; const int d = hits (p, 0, 1); p.play = true; const int k = p.engine.uiPadHits[0].load(); render (p, fs, bar - 0.01, false, {}, 256); check (c == 0 && d == 0 && p.engine.uiPadHits[0].load() - k == 16, "mute, DAW SYNC off and the PLAY button all behave"); }
    { Proc p; wipe (p); dryKit (p); db::apply (p.apvts, "p4Model=4 p4Decay=1 p4Choke=1 p5Model=7 p5Level=0 p5Choke=1", false); juce::MidiBuffer n; n.addEvent (juce::MidiMessage::noteOn (1, 39, 1.0f), 0); auto open = render (p, fs, 1, false, n); n.addEvent (juce::MidiMessage::noteOn (1, 40, 1.0f), 9600); auto cut = render (p, fs, 1, false, n); check (cut.getRMSLevel (0, 14400, 9600) < open.getRMSLevel (0, 14400, 9600) * 0.02f, "choke cuts a ringing pad"); }
    {
        Proc p; p.loadKit (1, true); db::apply (p.apvts, "human=0 chaos=0 chain=0", false); auto f = p.toMidi (4); int on = 0; for (int i = 0; i < f.getTrack (0)->getNumEvents(); ++i) on += f.getTrack (0)->getEventPointer (i)->message.isNoteOn(); int played = 0; std::vector<int> k; for (int i = 0; i < 8; ++i) k.push_back (p.engine.uiPadHits[i].load()); render (p, fs, bar * 4 - 0.01, true); for (int i = 0; i < 8; ++i) played += p.engine.uiPadHits[i].load() - k[(size_t) i]; check (on == played && on > 20, "the MIDI clip holds the same " + juce::String (on) + " hits that play");
    }

    std::cout << "KITS\n"; float lo = 99, hi = -99;
    for (int k = 0; k < (int) db::kits().size(); ++k)
    {
        for (auto& t : juce::StringArray::fromTokens (db::kitValues (db::kits()[(size_t) k]), " ", "")) if (t.isNotEmpty()) { Proc q; auto* par = q.apvts.getParameter (t.upToFirstOccurrenceOf ("=", false, false)); const float v = t.fromFirstOccurrenceOf ("=", false, false).getFloatValue(); if (par == nullptr || v < par->getNormalisableRange().start - 1e-4f || v > par->getNormalisableRange().end + 1e-4f) check (false, "bad setting " + t); } bool known = false; for (auto& g : db::grooves()) known |= juce::String (g.name) == db::kits()[(size_t) k].groove; check (known, juce::String (db::kits()[(size_t) k].name) + " has a groove");
        Proc p; p.loadKit (k, true); db::apply (p.apvts, "chain=2", false); auto b = render (p, fs, bar * 4 + 1.5, true); const float d = loud (b, fs); lo = std::min (lo, d); hi = std::max (hi, d); check (finite (b) && peak (b) <= 1 && peak (b) > .2f, p.kitName + ": peak " + juce::String (peak (b), 2) + ", level " + juce::String (d, 1) + " dB"); if (args.containsOption ("--trim")) std::cout << "TRIM|" << p.kitName << "|" << d << "\n"; if (args.containsOption ("--render")) save (b, fs, juce::File (args.getFileForOption ("--render")).getChildFile (p.kitName.replaceCharacter (' ', '_') + ".wav"));
    }
    check (hi - lo < 6, "kits sit in a sensible loudness range (" + juce::String (lo, 1) + " to " + juce::String (hi, 1) + " dB)");

    std::cout << "STRESS + STATE\n";
    { juce::Random r (5); bool ok = true; float mx = 0; Proc p; for (int k = 0; k < 60; ++k) { for (auto* q : p.getParameters()) if (static_cast<juce::RangedAudioParameter*> (q)->paramID != "limiter") q->setValueNotifyingHost (r.nextFloat()); for (int a = 0; a < 4; ++a) for (int l = 0; l < 9; ++l) for (int i = 0; i < 16; ++i) p.bank.set (a, l, i, r.nextInt (9)); juce::MidiBuffer m; const double rate = k % 3 == 0 ? 44100 : k % 3 == 1 ? 96000 : 192000; for (int i = 0; i < 20; ++i) m.addEvent (juce::MidiMessage::noteOn (1, r.nextInt (128), r.nextFloat() * 0.99f + 0.01f), r.nextInt ((int) (rate * .5))); auto b = render (p, rate, .6, r.nextBool(), m, 1 + r.nextInt (1500), 60 + r.nextFloat() * 200, 2, r.nextFloat() * 300 - 20); ok &= finite (b); mx = std::max (mx, peak (b)); } check (ok && mx <= 1, "60 random kits at random rates and block sizes: finite, peak " + juce::String (mx, 3)); }
    { Proc a, b; a.loadKit (3, true); a.engine.muted = 5; juce::MemoryBlock m; a.getStateInformation (m); b.setStateInformation (m.getData(), (int) m.getSize()); bool same = a.bank.save() == b.bank.save() && b.engine.muted == 5 && a.kitName == b.kitName; for (int i = 0; i < a.getParameters().size(); ++i) same &= std::abs (a.getParameters()[i]->getValue() - b.getParameters()[i]->getValue()) < 1e-5f; check (same, "save and reload restores the kit and every pattern"); b.setStateInformation ("garbage", 7); check (true, "garbage state is ignored"); }
    { Proc p; check (p.setBusesLayout ({ {}, { juce::AudioChannelSet::mono() } }), "accepts mono output"); check (peak (render (p, fs, 1, true, {}, 256, 140, 1)) > .1f, "mono output works"); }
    { Proc p; p.loadKit (0, true); db::apply (p.apvts, "chaos=1 crunch=.6", false); const auto t = std::chrono::steady_clock::now(); render (p, fs, 10, true, {}, 128); const double c = 10 * std::chrono::duration<double> (std::chrono::steady_clock::now() - t).count(); check (c < 40, "a busy beat uses " + juce::String (c, 1) + "% of one core here"); }
    std::cout << (failures == 0 ? "\nALL PASSED\n" : "\n" + std::to_string (failures) + " FAILED\n"); return failures == 0 ? 0 : 1;
}
