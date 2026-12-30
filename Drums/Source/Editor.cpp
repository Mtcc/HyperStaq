#include "Editor.h"
#include "../../Skins/Kit.h"
#include "../../Skins/SceneOf.h"

using namespace ui;

namespace
{
#if BOTANICA
const char* const kLogo = "Seedpod"; const char* const kMacro[4] = { "STOMP", "GRAVEL", "CLEARING", "WILD" }; const char* const kMake = "GROW BEAT"; const char* const kWeird = "WILD ";
#else
const char* const kLogo = "HyperBeat"; const char* const kMacro[4] = { "PUNCH", "CRUNCH", "SPACE", "CHAOS" }; const char* const kMake = "MAKE BEAT"; const char* const kWeird = "WEIRD ";
#endif
juce::Colour padColour (int p) { static const juce::Colour c[] = { pink, peach, violet, cyan, blue, lime, pink.interpolatedWith (violet, 0.5f), peach.interpolatedWith (lime, 0.45f), dim }; return c[p % 9]; }
void art (juce::Graphics& g, juce::Rectangle<float> r) { backdrop (g, r); logo (g, kLogo, 32, 17, 33); }
juce::File kitFolder() { auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    return d.getChildFile (DRUM_FOLDER); }

// Each pad is a little character that sings when it is hit
void padFace (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float flash, int i)
{
    const float x = r.getCentreX(), y = r.getCentreY(), s = juce::jmin (r.getWidth(), r.getHeight()) / 60.0f; const auto cv = juce::PathStrokeType::curved; const auto rd = juce::PathStrokeType::rounded;
   #if SKIN_PAPER
    auto pod = [&] { juce::Path p; const float w = (15 + (i % 3) * 3.5f) * s, h = (17 - (i % 2) * 3.0f) * s; p.startNewSubPath (x, y - h); p.cubicTo (x + w * 1.2f, y - h * 0.8f, x + w, y + h, x, y + h); p.cubicTo (x - w, y + h, x - w * 1.2f, y - h * 0.8f, x, y - h); p.closeSubPath(); return rough (p, 0.9f * s, i + 3, 5); }(); const float open = flash * 5 * s;
    if (flash > 0.05f) for (int k = 0; k < 7; ++k) { const float a = -hc::kPi * (0.08f + 0.14f * (float) k), d = (20 + 16 * (1 - flash)) * s; g.setColour (juce::Colour (0xfffff2cf).withAlpha (flash)); g.fillEllipse (x + std::cos (a) * d - 2 * s, y + std::sin (a) * d - 2 * s, 4 * s, 4 * s); }
    piece (g, pod, juce::Colour (0xfff3e2b8).interpolatedWith (c, 0.16f), 1.5f, 1.2f, 0.8f); g.setColour (c.darker (0.45f)); for (float o : { -0.45f, 0.0f, 0.45f }) { juce::Path v; v.startNewSubPath (x, y - 15 * s); v.quadraticTo (x + o * 24 * s, y - 2 * s, x, y + 15 * s); g.strokePath (v, juce::PathStrokeType (0.9f)); }
    g.setColour (ink); const float ey = y - 1 * s; g.fillEllipse (x - 8 * s, ey - 2 * s, 4.2f * s, 4.6f * s); g.fillEllipse (x + 4 * s, ey - 2 * s, 4.2f * s, 4.6f * s); if (open > 0.6f) g.fillEllipse (x - 3 * s, y + 4 * s, 6 * s, open + 1.5f * s); else { juce::Path m; m.startNewSubPath (x - 3 * s, y + 5 * s); m.quadraticTo (x, y + 8 * s, x + 3 * s, y + 5 * s); g.strokePath (m, juce::PathStrokeType (1.5f, cv, rd)); }
    for (int k = -1; k <= 1; k += 2) piece (g, leaf (x, y - 15 * s, 15 * s, -1.57f + (float) k * (0.7f + flash * 0.3f), 0.45f), lime, 0.8f, 0.8f, 0.6f);
   #else
    juce::ignoreUnused (c); const float ey = y - 5 * s, w = juce::jmax (0.0f, flash); g.setColour (ink); const juce::PathStrokeType st (2.6f * s, cv, rd);
    for (int k = -1; k <= 1; k += 2) { const float ex = x + (float) k * 11 * s; if (w > 0.35f) { juce::Path p; if (i % 3 == 0) { p.startNewSubPath (ex - 4.5f * s, ey + 3 * s); p.quadraticTo (ex, ey - 6 * s, ex + 4.5f * s, ey + 3 * s); } else { p.startNewSubPath (ex - (float) k * 4 * s, ey - 4.5f * s); p.lineTo (ex + (float) k * 4 * s, ey); p.lineTo (ex - (float) k * 4 * s, ey + 4.5f * s); } g.strokePath (p, st); } else { g.fillEllipse (ex - 4.6f * s, ey - 6.2f * s, 9.2f * s, 12.4f * s); g.setColour (juce::Colours::white); g.fillEllipse (ex - 3.0f * s, ey - 4.8f * s, 4.4f * s, 5.0f * s); g.fillEllipse (ex + 0.8f * s, ey + 1.6f * s, 2.4f * s, 2.6f * s); g.setColour (ink); } g.setColour (juce::Colour (0xffffd0e4).withAlpha (0.85f)); g.fillEllipse (ex + (float) k * 5 * s - 4.5f * s, ey + 7 * s, 9 * s, 4.6f * s); g.setColour (ink); }
    if (w > 0.12f) { const float h = (4 + 11 * w) * s; g.fillRoundedRectangle (x - 5.5f * s, ey + 6 * s, 11 * s, h, 5 * s); g.setColour (pink); g.fillEllipse (x - 3.4f * s, ey + 6 * s + h * 0.5f, 6.8f * s, h * 0.42f); } else { juce::Path m; m.startNewSubPath (x - 5 * s, ey + 8 * s); m.quadraticTo (x - 2.5f * s, ey + 12 * s, x, ey + 8.5f * s); m.quadraticTo (x + 2.5f * s, ey + 12 * s, x + 5 * s, ey + 8 * s); g.strokePath (m, juce::PathStrokeType (2 * s, cv, rd)); }
    if (w > 0.3f) { g.setColour (juce::Colours::white.withAlpha (w)); g.fillPath (sparkle (r.getRight() - 12, r.getY() + 13, 9 * w)); g.fillPath (sparkle (r.getX() + 12, r.getY() + 17, 6 * w)); }
   #endif
}

struct Pads : juce::Component, juce::SettableTooltipClient
{
    DrumProcessor& p; int sel = 0, hits[8] = {}; float flash[8] = {}; std::function<void (int)> onPick; explicit Pads (DrumProcessor& q) : p (q) { setTitle ("Drum pads"); setTooltip ("Click to play and edit. MIDI notes C1 to G1 play the pads. C2 and up plays the selected pad in tune."); }
    juce::Rectangle<float> at (int i) const { const float w = (float) getWidth() / 2, h = (float) getHeight() / 4; return juce::Rectangle<float> ((float) (i % 2) * w, (float) (i / 2) * h, w, h).reduced (4, 3.5f); }
    void tick() { for (int i = 0; i < 8; ++i) { const int h = p.engine.uiPadHits[i].load(); if (h != hits[i]) { hits[i] = h; flash[i] = 1; repaint(); } else if (flash[i] > 0) { flash[i] = flash[i] < 0.03f ? 0 : flash[i] * 0.8f; repaint(); } } }
    void paint (juce::Graphics& g) override
    {
        for (int i = 0; i < 8; ++i)
        {
            auto r = at (i); if (flash[i] > 0.4f) r = r.translated (0, 1.5f); const bool dead = ! p.engine.heard (i); cell (g, r, padColour (i).interpolatedWith (juce::Colours::white, flash[i] * 0.3f), true, false, dead ? 0.35f : 1.0f, 12); padFace (g, r.withTrimmedRight (r.getWidth() * 0.5f).withTrimmedTop (2), padColour (i), flash[i], i);
            g.setFont (label (13)); g.setColour (cellInk()); g.drawFittedText (db::kModelNames[(int) p.apvts.getRawParameterValue (db::padId (i, "Model"))->load()], r.withTrimmedLeft (r.getWidth() * 0.47f).reduced (2, 4).toNearestInt(), juce::Justification::centredLeft, 1, 0.65f); if (i == sel) { g.setColour (ink); g.drawRoundedRectangle (r.expanded (1), 13, 3.4f); g.setColour (peach.interpolatedWith (juce::Colours::white, 0.4f)); g.drawRoundedRectangle (r.reduced (1.2f), 11, 2); }
        }
    }
    void mouseDown (const juce::MouseEvent& e) override { for (int i = 0; i < 8; ++i) if (auto r = at (i); r.contains (e.position)) { sel = i; p.engine.touchVel = juce::jlimit (0.3f, 1.0f, 0.4f + 0.7f * (e.position.y - r.getY()) / r.getHeight()); p.engine.touched.fetch_or (1u << i); if (onPick) onPick (i); repaint(); } }
};

struct Lanes : juce::Component, juce::SettableTooltipClient
{
    static constexpr float kName = 92, kEnd = 44; DrumProcessor& p; int pattern = 0, step = -1, brush = db::Hit, fxBrush = 1, paintV = 0, lane = -1; juce::uint32 hash = 0; std::function<void()> onEdit; std::function<void (int)> onPick; std::function<void (int, int)> onLane;
    explicit Lanes (DrumProcessor& q) : p (q) { setTitle ("Step sequencer"); setTooltip ("Paint steps with the brush. Shift-click softens to a ghost, right-click erases. Drag the number on the right to shorten a lane so it drifts against the others."); }
    float rowH() const { return (float) getHeight() / 9; } int len (int l) const { return l == 8 ? 16 : juce::roundToInt (p.apvts.getRawParameterValue (db::padId (l, "Length"))->load()); }
    juce::Rectangle<float> at (int l, int i) const { const float w = ((float) getWidth() - kName - kEnd - 18) / 16; return { kName + (float) i * w + (float) (i / 4) * 6, (float) l * rowH() + 1, w - 4, rowH() - 4 }; }
    void tick() { const int s = p.engine.uiStep.load(); juce::uint32 h = (juce::uint32) pattern + p.engine.muted.load() * 7 + p.engine.solo.load() * 91; for (int l = 0; l < 9; ++l) { h = h * 31 + (juce::uint32) len (l); for (int i = 0; i < 16; ++i) h = h * 31 + (juce::uint32) p.bank.get (pattern, l, i); } if (s != step || h != hash) { step = s; hash = h; repaint(); } }
    void paint (juce::Graphics& g) override
    {
        for (int l = 0; l < 9; ++l)
        {
            const auto c = l == 8 ? dim.interpolatedWith (pink, 0.4f) : padColour (l); const bool live = l == 8 || p.engine.heard (l); const float y = (float) l * rowH(); auto nm = juce::Rectangle<float> (0, y + 1, kName - 8, rowH() - 4); pill (g, nm, c, live, false, false, 1); g.setFont (label (12)); g.setColour (pillText (live)); g.drawFittedText (l == 8 ? "GLITCH" : db::kModelNames[(int) p.apvts.getRawParameterValue (db::padId (l, "Model"))->load()], nm.reduced (6, 0).toNearestInt(), juce::Justification::centred, 1, 0.7f);
            const int n = len (l), pos = step < 0 ? -1 : step % n; for (int i = 0; i < 16; ++i)
            {
                auto r = at (l, i); const int v = p.bank.get (pattern, l, i); const bool in = i < n; cell (g, r, v == db::Ghost && l < 8 ? c.interpolatedWith (card, 0.45f) : v == db::Accent && l < 8 ? shadeOf (c).interpolatedWith (c, 0.45f) : c, v > 0, (i / 4) % 2 != 0, in ? (live ? 1.0f : 0.5f) : 0.22f, 6); if (v > 0) glyph (g, l, v, r, in ? 1.0f : 0.3f); if (i == pos && p.engine.uiPattern.load() == pattern) { g.setColour (ink); g.drawRoundedRectangle (r.expanded (1), 6.5f, 2.6f); if (v > 0) { g.setColour (juce::Colours::white.withAlpha (0.45f)); g.fillRoundedRectangle (r.reduced (1.5f), 5); } }
            }
            if (l < 8) { auto e = juce::Rectangle<float> ((float) getWidth() - kEnd, y + 1, kEnd - 2, rowH() - 4); field (g, e, c, n < 16); g.setColour (ink); g.setFont (label (12)); g.drawText (juce::String (n), e, juce::Justification::centred); }
        }
    }
    static void glyph (juce::Graphics& g, int l, int v, juce::Rectangle<float> r, float al)
    {
        g.setColour (cellInk().withAlpha (al)); const float x = r.getCentreX(), y = r.getCentreY(); if (l == 8) { g.setFont (label (11)); g.drawFittedText (db::kGlitchNames[v], r.reduced (1, 0).toNearestInt(), juce::Justification::centred, 1, 0.6f); return; }
        switch (v) { case db::Hit: g.fillEllipse (x - 3, y - 3, 6, 6); break; case db::Accent: g.fillPath (sparkle (x, y, 8, 0.28f)); break; case db::Ghost: g.drawEllipse (x - 3, y - 3, 6, 6, 1.5f); break; case db::Roll2: case db::Roll3: case db::Roll4: { const int n = v - db::Roll2 + 2; for (int i = 0; i < n; ++i) g.fillRoundedRectangle (x - (float) n * 3 + (float) i * 6 + 1, y - 5, 4, 10, 1.5f); break; } default: g.setFont (label (11)); g.drawText (v == db::Maybe ? "?" : "1:4", r, juce::Justification::centred); break; }
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        lane = juce::jlimit (0, 8, (int) (e.position.y / rowH())); from = -1; if (e.position.x < kName - 4) { lane < 8 ? (void) (e.mods.isPopupMenu() || e.mods.isShiftDown() ? onLane (lane, e.mods.isShiftDown() ? 2 : 1) : onPick (lane)) : (void) 0; lane = -1; return; }
        if (e.position.x > (float) getWidth() - kEnd) { if (lane < 8) { from = len (lane); dragY = e.position.y; } return; } const int i = col (e.position); if (i < 0) return; if (onEdit) onEdit(); const int b = lane == 8 ? fxBrush : e.mods.isShiftDown() ? (int) db::Ghost : brush; paintV = e.mods.isPopupMenu() || p.bank.get (pattern, lane, i) == b ? 0 : b; p.bank.set (pattern, lane, i, paintV); repaint();
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (lane < 0) return; if (from > 0) { if (auto* q = p.apvts.getParameter (db::padId (lane, "Length"))) q->setValueNotifyingHost (q->convertTo0to1 ((float) juce::jlimit (1, 16, from + (int) ((dragY - e.position.y) / 7)))); return; } if (const int i = col (e.position); i >= 0) { p.bank.set (pattern, lane, i, paintV); repaint(); } }
private: int from = -1; float dragY = 0; int col (juce::Point<float> q) const { for (int i = 0; i < 16; ++i) if (auto r = at (0, i); q.x >= r.getX() - 3 && q.x < r.getRight() + 3) return i; return -1; }
};

struct Brushes : juce::Component
{
    Lanes& grid; explicit Brushes (Lanes& g) : grid (g) { setTitle ("Step brush"); } juce::Rectangle<float> at (int i) const { const float w = (float) getWidth() / 8; return { (float) i * w, 0, w - 4, (float) getHeight() }; }
    void paint (juce::Graphics& g) override { for (int i = 0; i < 8; ++i) { auto r = at (i); const bool s = grid.brush == i + 1; pill (g, r, pink, s, false, false, 1); g.setFont (label (12)); g.setColour (pillText (s)); g.drawFittedText (db::kStepNames[i + 1], r.withTrimmedBottom (2).toNearestInt(), juce::Justification::centred, 1, 0.7f); } }
    void mouseDown (const juce::MouseEvent& e) override { for (int i = 0; i < 8; ++i) if (at (i).contains (e.position)) grid.brush = i + 1; repaint(); }
};

// The selected drum, drawn by actually playing it
struct HitView : juce::Component
{
    DrumProcessor& p; int pad = 0; db::Voice v; std::array<float, 260> hi {}, lo {}; float key = -1; explicit HitView (DrumProcessor& q) : p (q) { v.prepare (24000); setInterceptsMouseClicks (false, false); }
    void tick()
    {
        db::Pad q {}; float* f[] = { &q.model, &q.tune, &q.decay, &q.tone, &q.snap, &q.drive }; float k = (float) pad * 100; for (int i = 0; i < 6; ++i) { *f[i] = p.apvts.getRawParameterValue (db::padId (pad, db::kPadFields[i]))->load(); k = k * 1.7f + *f[i]; } if (k == key) return; key = k; v.prepare (24000); v.hit (q, 1, 0, 0, 7); const int per = 46; float pk = 0.05f;
        for (size_t i = 0; i < hi.size(); ++i) { hi[i] = -1; lo[i] = 1; for (int j = 0; j < per; ++j) { const float y = v.next(); hi[i] = std::max (hi[i], y); lo[i] = std::min (lo[i], y); } pk = std::max (pk, std::max (hi[i], -lo[i])); } for (size_t i = 0; i < hi.size(); ++i) { hi[i] /= pk; lo[i] /= pk; } repaint();
    }
    void paint (juce::Graphics& g) override { auto r = getLocalBounds().toFloat().reduced (0.5f); well (g, r, 8); r = r.reduced (6, 5); juce::Path a; const float n = (float) hi.size() - 1, cy = r.getCentreY(), h = r.getHeight() * 0.47f; for (size_t i = 0; i < hi.size(); ++i) { const float x = r.getX() + r.getWidth() * (float) i / n; i == 0 ? a.startNewSubPath (x, cy - hi[i] * h) : a.lineTo (x, cy - hi[i] * h); } for (size_t i = hi.size(); i-- > 0;) a.lineTo (r.getX() + r.getWidth() * (float) i / n, cy - lo[i] * h + 0.6f); a.closeSubPath(); traceFill (g, a, padColour (pad), r); trace (g, a, padColour (pad), 1, 1.3f); }
};

struct MidiChip : juce::Component, juce::SettableTooltipClient
{
    DrumProcessor& p; std::function<void (const juce::String&)> say; explicit MidiChip (DrumProcessor& q) : p (q) { setTooltip ("Drag into your DAW to drop the beat as a MIDI clip"); setTitle ("Drag MIDI"); setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
    void paint (juce::Graphics& g) override { pill (g, getLocalBounds().toFloat().reduced (1), lime, true, false, false, 1); g.setFont (label (12)); g.setColour (pillText (true)); g.drawText ("DRAG MIDI", getLocalBounds().withTrimmedBottom (2), juce::Justification::centred); }
    void mouseDrag (const juce::MouseEvent& e) override { if (busy || e.getDistanceFromDragStart() < 6) return; busy = true; const int bars = p.apvts.getRawParameterValue ("chain")->load() > 0.5f ? 4 : 1; auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (juce::File::createLegalFileName (juce::String (DRUM_NAME) + " " + p.kitName + ".mid")); f.deleteFile(); bool ok = false; { juce::FileOutputStream o (f); ok = o.openedOk() && p.toMidi (bars).writeTo (o); } if (ok) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this); else if (say) say ("Could not write the MIDI clip"); }
    void mouseUp (const juce::MouseEvent&) override { busy = false; } bool busy = false;
};
} // namespace

struct DrumEditor::Content : juce::Component
{
    DrumProcessor& proc; Kit kit; Panels back; Scene scene; Meter meter; Pads pads; Lanes grid; Brushes brushes; HitView hit; MidiChip midi; juce::OwnedArray<Knob> knobs; juce::OwnedArray<Combo> combos; juce::OwnedArray<Pill> pills; juce::OwnedArray<Pill> pats; juce::OwnedArray<juce::Component> sets; juce::Component* host = this;
    Pill prev { "<", "<", pink }, next { ">", ">", pink }, name { "", "", pink }, save { "SAVE", "SAVE", cyan }, undo { "UNDO", "UNDO", cyan }, play { "PLAY", "STOP", lime }, follow { "DAW SYNC", "DAW SYNC", violet }, make { kMake, kMake, pink }, fill { "FILL", "FILL", peach }, clear { "CLEAR", "CLEAR", dim }, copy { "COPY TO NEXT", "COPY TO NEXT", cyan }, fxBrush { "Chop", "Chop", violet };
    juce::ComboBox groove; juce::Slider weird; juce::Label padTitle; juce::Random rng; std::vector<juce::ValueTree> history; juce::String shown; std::unique_ptr<juce::FileChooser> chooser; int sel = 0, frame = 0; bool gesturing = false;

    explicit Content (DrumProcessor& p) : proc (p), kit (p.apvts), back ({ { "PADS", 14, 68, 300, 266, pink }, { "MACROS", 890, 68, 336, 266, lime }, { "PATTERN", 14, 342, 1212, 280, violet }, { "", 14, 630, 760, 178, cyan }, { "MIX", 782, 630, 444, 178, peach } }, art), scene (p, [&p] { return p.getSampleRate(); }), meter (p, [&p] { return p.engine.uiGr.load(); }), pads (p), grid (p), brushes (grid), hit (p), midi (p)
    {
        setSize (kW, kH); addAndMakeVisible (back); back.setBounds (getLocalBounds()); for (auto* c : std::initializer_list<juce::Component*> { &scene, &meter, &pads, &grid, &brushes, &hit, &midi, &prev, &next, &name, &save, &undo, &play, &follow, &make, &fill, &clear, &copy, &fxBrush, &groove, &weird, &padTitle }) addAndMakeVisible (c);
        play.setBounds (346, 17, 76, 30); play.setClickingTogglesState (true); play.setTooltip ("Play without the DAW"); play.onClick = [this] { proc.play = play.getToggleState(); }; prev.setBounds (438, 16, 34, 32); name.setBounds (478, 16, 250, 32); next.setBounds (734, 16, 34, 32); save.setBounds (782, 18, 66, 28); undo.setBounds (854, 18, 66, 28); follow.setBounds (934, 18, 96, 28); midi.setBounds (1040, 18, 106, 28); meter.setBounds (1204, 12, 20, 44); midi.say = [this] (const juce::String& m) { scene.say (m); };
        follow.setClickingTogglesState (true); follow.setTooltip ("On: the pattern plays with your DAW. Off: only MIDI notes and the pads play."); follow.onClick = [this] { proc.follow = follow.getToggleState(); }; name.onClick = [this] { menu(); }; prev.onClick = [this] { stepKit (-1); }; next.onClick = [this] { stepKit (1); }; save.onClick = [this] { saveKit(); }; undo.setTooltip ("Undo the last edit"); undo.onClick = [this] { if (history.empty()) return; auto h = history.back(); history.pop_back(); proc.loadState (h); };
        pads.setBounds (20, 96, 288, 234); pads.onPick = [this] (int i) { pick (i); }; scene.setBounds (322, 68, 560, 222); scene.accent = violet; scene.setTooltip (juce::String ("Drag here to play ") + kMacro[3] + " (across) and " + kMacro[1] + " (up)"); scene.xy = [this] { return juce::Point<float> (kit.get ("chaos"), kit.get ("crunch")); };
        scene.onXY = [this] (float x, float y, bool down) { for (auto* id : { "chaos", "crunch" }) if (auto* q = proc.apvts.getParameter (id)) { if (down && ! gesturing) q->beginChangeGesture(); if (down) q->setValueNotifyingHost (juce::String (id) == "chaos" ? x : y); else if (gesturing) q->endChangeGesture(); } gesturing = down; };
        // beat maker
        { int i = 1; for (auto& g : db::grooves()) groove.addItem (g.name, i++); } groove.setSelectedId (1); for (auto& k : db::kits()) if (p.kitName == k.name) for (int i = 0; i < (int) db::grooves().size(); ++i) if (juce::String (db::grooves()[(size_t) i].name) == k.groove) groove.setSelectedId (i + 1); groove.setBounds (326, 300, 164, 28); groove.setJustificationType (juce::Justification::centred); groove.setColour (juce::ComboBox::outlineColourId, pink); groove.setTooltip ("Style for the beat maker"); make.setBounds (498, 299, 104, 30); make.solid = true; make.setTooltip ("Writes a new beat in this style into the pattern you are looking at"); make.onClick = [this] { makeBeat(); }; fill.setBounds (610, 299, 60, 30); fill.setTooltip ("Turns this pattern into a drum fill in the next slot"); fill.onClick = [this] { remember(); const int to = (grid.pattern + 1) % 4; db::makeFill (proc.bank, grid.pattern, to, rng); scene.say (juce::String ("Fill written to pattern ") + "ABCD"[to]); };
        weird.setBounds (678, 301, 116, 26); weird.setSliderStyle (juce::Slider::LinearBar); weird.setRange (0, 1); weird.setValue (0.25); weird.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0); weird.setAlpha (0.011f); weird.setTitle ("Weirdness"); weird.setTooltip ("How far the beat maker may stray from the style"); clear.setBounds (802, 299, 76, 30); clear.onClick = [this] { remember(); for (int l = 0; l < 9; ++l) for (int i = 0; i < 16; ++i) proc.bank.set (grid.pattern, l, i, 0); };
        // macros
        const juce::Colour mc[4] = { pink, peach, cyan, violet }; const char* const mid[4] = { "punch", "crunch", "space", "chaos" }; const char* const mt[4] = { "More snap, drive and loudness on every pad", "Drive and bit reduction on the whole kit", "How much of each pad's Send reaches the room", "Rolls, ghosts and glitches that were never written. The same every time you play the song." }; for (int i = 0; i < 4; ++i) knob (mid[i], kMacro[i], mc[i], mt[i], 900 + (i % 2) * 162, 98 + (i / 2) * 118, 154, 114, Knob::Big);
        // pattern panel
        for (int i = 0; i < 4; ++i) { auto* b = pats.add (new Pill (juce::String::charToString ("ABCD"[i]), juce::String::charToString ("ABCD"[i]), pink)); addAndMakeVisible (b); b->setBounds (114 + i * 34, 346, 31, 20); b->onClick = [this, i] { showPattern (i); }; } combo ("chain", pink, 256, 345, 86, 21, "LOOP repeats the lit pattern. The others chain patterns, one per bar."); combo ("rate", cyan, 348, 345, 70, 21, "Step length"); copy.setBounds (424, 345, 98, 21); copy.onClick = [this] { remember(); const int to = (grid.pattern + 1) % 4; for (int l = 0; l < 9; ++l) for (int i = 0; i < 16; ++i) proc.bank.set (to, l, i, proc.bank.get (grid.pattern, l, i)); showPattern (to); };
        brushes.setBounds (536, 345, 500, 21); fxBrush.setBounds (1044, 345, 172, 21); fxBrush.setTooltip ("Brush for the GLITCH lane"); fxBrush.onClick = [this] { juce::PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); for (int i = 1; i < 9; ++i) m.addItem (i, db::kGlitchNames[i], true, grid.fxBrush == i); juce::Component::SafePointer<Content> s (this); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (fxBrush), [s] (int r) { if (s != nullptr && r > 0) { s->grid.fxBrush = r; s->nameFx(); } }); }; nameFx();
        grid.setBounds (26, 372, 1190, 246); grid.onEdit = [this] { remember(); }; grid.onPick = [this] (int i) { pads.sel = i; pads.repaint(); proc.engine.touchVel = 0.8f; proc.engine.touched.fetch_or (1u << i); pick (i); }; grid.onLane = [this] (int i, int what) { auto& a = what == 2 ? proc.engine.solo : proc.engine.muted; a.fetch_xor (1u << i); scene.say (juce::String (db::kModelNames[(int) kit.get (db::padId (i, "Model"))]) + (what == 2 ? " solo" : " mute") + (((a.load() >> i) & 1u) != 0 ? " on" : " off")); pads.repaint(); };
        // selected pad: one set of controls per pad
        padTitle.setBounds (40, 633, 150, 24); padTitle.setFont (display (12.0f)); padTitle.setColour (juce::Label::textColourId, juce::Colours::white); padTitle.setInterceptsMouseClicks (false, false); hit.setBounds (26, 666, 176, 128); const char* const tips[8] = { "Pitch", "Length", "Colour of the sound", "Attack and transient", "Saturation on this pad", "Stereo position", "Loudness", "Amount sent to the room" };
        for (int s = 0; s < 8; ++s) { auto* c = sets.add (new juce::Component()); c->setInterceptsMouseClicks (false, true); addChildComponent (c); c->setBounds (14, 630, 760, 178); host = c; combo (db::padId (s, "Model"), padColour (s), 190, 2, 126, 22, "What this pad is made of"); pill2 (db::padId (s, "Choke"), padColour (s), 324, 2, 74, 21); for (int k = 0; k < 8; ++k) knob (db::padId (s, db::kPadFields[k + 1]), db::kPadFields[k + 1], padColour (s), tips[k], 198 + (k % 4) * 138, 28 + (k / 4) * 74, 134, 72); } host = this;
        const char* const xs[7] = { "size", "gloss", "swing", "human", "outGain", "", "" }; const char* const xn[7] = { "Room", "Gloss", "Swing", "Human", "Out", "", "" }; const char* const xt[7] = { "Room size", "Glues and brightens the kit", "Pushes every second step late", "Loosens timing and dynamics", "Output level", "", "" }; const juce::Colour xc[5] = { cyan, lime, violet, pink, peach }; for (int i = 0; i < 5; ++i) knob (xs[i], xn[i], xc[i], xt[i], 788 + i * 86, 668, 84, 92); auto* lm = pills.add (new Pill ("LIMITER OFF", "LIMITER ON", peach)); lm->bind (kit, "limiter"); addAndMakeVisible (lm); lm->setBounds (946, 770, 116, 27);
        showPattern ((int) kit.get ("pattern")); pick (0);
    }
    ~Content() override { proc.play = false; }
    Knob* knob (const juce::String& id, const juce::String& n, juce::Colour c, const juce::String& t, int x, int y, int w, int h, Knob::Size s = Knob::Small) { auto* q = knobs.add (new Knob (kit, id, n, c, t, s)); host->addAndMakeVisible (q); q->setBounds (x, y, w, h); return q; }
    void combo (const juce::String& id, juce::Colour c, int x, int y, int w, int h, const juce::String& t) { auto* q = combos.add (new Combo (kit, id, c, t)); host->addAndMakeVisible (q); q->setBounds (x, y, w, h); }
    void pill2 (const juce::String& id, juce::Colour c, int x, int y, int w, int h) { auto* q = pills.add (new Pill ("CHOKE", "CHOKE", c)); q->bind (kit, id); q->setTooltip ("Pads with CHOKE on cut each other off, like a closed hat stopping an open one"); host->addAndMakeVisible (q); q->setBounds (x, y, w, h); }
    void nameFx() { const auto t = "Glitch brush: " + db::kGlitchNames[grid.fxBrush]; fxBrush.setTexts (t, t); }
    void pick (int i) { sel = i; pads.sel = i; proc.engine.selected = i; for (int s = 0; s < 8; ++s) sets[s]->setVisible (s == i); hit.pad = i; hit.key = -1; hit.toFront (false); padTitle.toFront (false); pads.repaint(); }
    void showPattern (int i) { grid.pattern = i; for (int k = 0; k < 4; ++k) { pats[k]->solid = k == i; pats[k]->repaint(); } if ((int) kit.get ("pattern") != i) kit.set ("pattern", (float) i); grid.repaint(); }
    void remember() { history.push_back (proc.saveState()); if (history.size() > 40) history.erase (history.begin()); }
    void makeBeat() { remember(); const auto& g = db::grooves()[(size_t) (groove.getSelectedId() - 1)]; db::growGroove (proc.bank, grid.pattern, g, (float) weird.getValue(), rng); kit.set ("swing", g.swing); kit.set ("rate", (float) g.rate); for (int p = 0; p < 8; ++p) kit.set (db::padId (p, "Length"), (float) juce::String (g.lane[0]).length()); scene.say (juce::String (g.name) + ", freshly made. Press again for another."); }
    void useKit (int i) { remember(); proc.loadKit (i, true); auto& gs = db::grooves(); for (int k = 0; k < (int) gs.size(); ++k) if (juce::String (gs[(size_t) k].name) == db::kits()[(size_t) i].groove) groove.setSelectedId (k + 1); scene.say (proc.kitName); }
    void stepKit (int d) { const int n = (int) db::kits().size(); int c = 0; for (int i = 0; i < n; ++i) if (proc.kitName == db::kits()[(size_t) i].name) c = i; useKit ((c + d + n) % n); }
    void menu()
    {
        juce::PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); m.addSectionHeader ("KITS"); int i = 1; for (auto& k : db::kits()) { m.addItem (i, k.name, true, proc.kitName == k.name); ++i; } auto files = kitFolder().findChildFiles (juce::File::findFiles, false, "*" DRUM_EXT); files.sort(); m.addSectionHeader ("YOURS"); if (files.isEmpty()) m.addItem (9999, "Nothing saved yet", false); for (int k = 0; k < files.size(); ++k) m.addItem (1000 + k, files[k].getFileNameWithoutExtension());
        juce::Component::SafePointer<Content> s (this); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (name), [s, files] (int r) { if (s == nullptr || r == 0) return; if (r < 1000) s->useKit (r - 1); else if (r < 9999) if (auto x = juce::parseXML (files[r - 1000])) { s->remember(); s->proc.loadState (juce::ValueTree::fromXml (*x)); s->proc.kitName = files[r - 1000].getFileNameWithoutExtension(); } });
    }
    void saveKit() { kitFolder().createDirectory(); chooser = std::make_unique<juce::FileChooser> ("Save kit and patterns", kitFolder().getChildFile (juce::File::createLegalFileName (proc.kitName) + DRUM_EXT), "*" DRUM_EXT); juce::Component::SafePointer<Content> s (this); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [s] (const juce::FileChooser& c) { auto f = c.getResult(); if (s == nullptr || f == juce::File()) return; f = f.withFileExtension (DRUM_EXT); auto x = s->proc.saveState().createXml(); const bool ok = x != nullptr && x->writeTo (f); if (ok) s->proc.kitName = f.getFileNameWithoutExtension(); s->scene.say (ok ? "Saved " + s->proc.kitName : "Could not save there"); }); }
    void paintOverChildren (juce::Graphics& g) override { auto w = weird.getBounds().toFloat().reduced (0.5f, 1); const float v = (float) weird.getValue(); field (g, w, violet, weird.isMouseOver()); g.setColour (tintOf (violet, 0.55f)); g.fillRoundedRectangle (w.reduced (2.5f).withWidth (juce::jmax (6.0f, (w.getWidth() - 5) * v)), 6); g.setFont (label (12)); g.setColour (ink); g.drawText (kWeird + juce::String (juce::roundToInt (v * 100)), w, juce::Justification::centred); }
    void tick()
    {
        scene.wreck = kit.get ("crunch"); scene.tick (1.0f / 30); for (auto* k : knobs) if (k->isShowing()) k->tick(); pads.tick(); grid.tick(); hit.tick(); meter.repaint(); undo.setEnabled (! history.empty()); if (proc.kitName != shown) { shown = proc.kitName; name.setTexts (shown, shown); } const auto t = "PAD " + juce::String (sel + 1); if (padTitle.getText() != t) padTitle.setText (t, juce::dontSendNotification); if (follow.getToggleState() != proc.follow.load()) follow.setToggleState (proc.follow.load(), juce::dontSendNotification); if (play.getToggleState() != proc.play.load()) play.setToggleState (proc.play.load(), juce::dontSendNotification);
        if ((int) kit.get ("chain") == 0 && (int) kit.get ("pattern") != grid.pattern) showPattern ((int) kit.get ("pattern")); const int now = proc.engine.uiStep.load() >= 0 ? proc.engine.uiPattern.load() : -1; for (int k = 0; k < 4; ++k) pats[k]->setColourOf (k == now ? lime : pink);
    }
};

DrumEditor::DrumEditor (DrumProcessor& p) : AudioProcessorEditor (&p), proc (p), look (std::make_unique<Look>())
{
    content = std::make_unique<Content> (p); content->setLookAndFeel (look.get()); addAndMakeVisible (*content); tips = std::make_unique<juce::TooltipWindow> (this, 650); tips->setLookAndFeel (look.get()); setResizable (true, true); setResizeLimits (kW * 6 / 10, kH * 6 / 10, kW * 2, kH * 2); getConstrainer()->setFixedAspectRatio ((double) kW / kH); const double s = juce::jlimit (0.6, 2.0, (double) p.apvts.state.getProperty ("uiScale", 0.92)); setSize (juce::roundToInt (kW * s), juce::roundToInt (kH * s)); startTimerHz (30);
}
DrumEditor::~DrumEditor() { stopTimer(); tips->setLookAndFeel (nullptr); content->setLookAndFeel (nullptr); tips.reset(); content.reset(); }
void DrumEditor::refresh() { content->tick(); }
void DrumEditor::pick (int p) { content->pick (p); }
void DrumEditor::resized() { const float s = (float) getWidth() / (float) kW; content->setTransform (juce::AffineTransform::scale (s)); proc.apvts.state.setProperty ("uiScale", s, nullptr); }
