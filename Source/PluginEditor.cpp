#include "PluginEditor.h"
#include "Presets.h"
#include "ui/StepGrid.h"
#include "ui/Visualiser.h"

using namespace ui;

namespace
{
juce::File presetFolder()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    return d.getChildFile ("HyperStaq/HyperCrush/Presets");
}

struct PanelInfo { const char* title; int x, y, w, h; juce::Colour c; };
constexpr int yA = 68, hA = 262, yB = 338, hB = 104, yC = 450, yD = 624, hP = 166;
enum { pMacro, pMod, pGlitch, pVox, pCrush, pDrive, pFilter, pGate, pNeon, pHyper, pEcho, pHalo, pGloss, pOut, numPanels };
const PanelInfo panels[numPanels] = {
    { "MACROS", 14, yA, 300, hA, pink },      { "MODULATION", 890, yA, 336, hA, lime },  { "GLITCH", 14, yB, 1212, hB, pink },
    { "VOX", 14, yC, 330, hP, violet },       { "CRUSH", 352, yC, 250, hP, cyan },       { "SMASH", 610, yC, 190, hP, pink },   { "FILTER", 808, yC, 250, hP, violet }, { "GATE", 1066, yC, 160, hP, cyan },
    { "NEON", 14, yD, 260, hP, cyan },        { "HYPER", 282, yD, 170, hP, pink },       { "ECHO", 460, yD, 180, hP, blue },    { "HALO", 648, yD, 240, hP, violet },   { "GLOSS", 896, yD, 98, hP, lime }, { "OUTPUT", 1002, yD, 224, hP, peach } };

struct Backdrop : juce::Component
{
    Backdrop() { setOpaque (true); setBufferedToImage (true); setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        juce::ColourGradient bg (bg1, 0, 0, bg0, r.getWidth(), r.getHeight(), false); g.setGradientFill (bg); g.fillAll();
        auto blob = [&] (float x, float y, float rad, juce::Colour c) { g.setGradientFill ({ c, x, y, c.withAlpha (0.0f), x + rad, y, true }); g.fillEllipse (x - rad, y - rad, rad * 2, rad * 2); };
        blob (150, 40, 420, pink.withAlpha (0.20f)); blob (1130, 240, 460, violet.withAlpha (0.20f)); blob (330, 790, 480, cyan.withAlpha (0.12f)); blob (960, 800, 380, pink.withAlpha (0.12f));
        juce::Random rng (3); for (int i = 0; i < 26; ++i) { g.setColour (juce::Colours::white.withAlpha (0.10f + rng.nextFloat() * 0.25f)); g.fillPath (sparkle (rng.nextFloat() * r.getWidth(), rng.nextFloat() * r.getHeight(), 2 + rng.nextFloat() * 5)); }

        // chrome wordmark
        juce::Path logo; float pen = 0; const auto lf = display (33.0f);
        for (auto ch : juce::String ("HYPERCRUSH"))
        {
            juce::GlyphArrangement ga; ga.addLineOfText (lf, juce::String::charToString (ch), 0, 0); juce::Path one; ga.createPath (one);
            logo.addPath (one, juce::AffineTransform::translation (pen - one.getBounds().getX(), 0)); pen += one.getBounds().getWidth() + 4.5f;
        }
        logo.applyTransform (juce::AffineTransform::translation (-logo.getBounds().getX(), -logo.getBounds().getY()).followedBy (juce::AffineTransform::shear (-0.14f, 0)).translated (28, 20)); const auto lb = logo.getBounds();
        for (float w : { 16.0f, 10.0f, 5.5f }) { g.setColour (pink.withAlpha (0.10f)); g.strokePath (logo, juce::PathStrokeType (w, juce::PathStrokeType::curved)); }
        g.setColour (juce::Colour (0xffb0126a)); g.fillPath (logo, juce::AffineTransform::translation (1.6f, 2.4f)); g.setColour (cyan.withAlpha (0.8f)); g.fillPath (logo, juce::AffineTransform::translation (-1.3f, 0.6f));
        g.setGradientFill (chrome (lb, pink)); g.fillPath (logo);
        g.setColour (juce::Colours::white); g.fillPath (sparkle (lb.getRight() - 1, lb.getY() + 1, 12)); g.fillPath (sparkle (lb.getX() + 2, lb.getBottom() - 1, 7));

        for (auto& p : panels) glassPanel (g, juce::Rectangle<int> (p.x, p.y, p.w, p.h).toFloat(), p.c, p.title);
    }
};
} // namespace

//==============================================================================
struct HyperCrushEditor::Content : juce::Component
{
    HyperCrushProcessor& proc;
    Backdrop backdrop; Visualiser vis; StepGrid grid; BrushPalette brushes; Meter meter; LfoView lfo1v, lfo2v; FilterView curve;
    juce::OwnedArray<Knob> knobs; juce::OwnedArray<Combo> combos; juce::OwnedArray<Pill> pills; juce::OwnedArray<AmountBar> bars; juce::Array<juce::Component*> hdOnly;
    Pill prev { "<", "<", pink }, next { ">", ">", pink }, name { "INIT", "INIT", pink }, save { "SAVE", "SAVE", cyan }, undo { "UNDO", "UNDO", cyan }, ab { "A", "B", lime }, engine { "CLASSIC", "HD ENGINE", lime };
    Pill make { "MAKE IT", "MAKE IT", pink }, mutate { "MUTATE", "MUTATE", violet }, dice { "ROLL", "ROLL", pink }, clear { "CLEAR", "CLEAR", dim };
    juce::TextEditor prompt; juce::Slider weird; juce::Random rng; std::vector<std::pair<juce::ValueTree, juce::String>> history; juce::ValueTree other; juce::String otherName; std::unique_ptr<juce::FileChooser> chooser; bool lastHd = true; int frame = 0;

    explicit Content (HyperCrushProcessor& p) : proc (p), vis (p), grid (p), brushes (grid), meter (p), lfo1v (p, 0, cyan), lfo2v (p, 1, pink), curve (p)
    {
        setSize (kW, kH); addAndMakeVisible (backdrop); backdrop.setBounds (getLocalBounds());
        for (auto* c : std::initializer_list<juce::Component*> { &vis, &grid, &brushes, &meter, &lfo1v, &lfo2v, &curve, &prev, &next, &name, &save, &undo, &ab, &engine, &make, &mutate, &dice, &clear, &prompt, &weird }) addAndMakeVisible (c);

        // ---- top bar ----
        name.setBounds (478, 16, 250, 32); prev.setBounds (438, 16, 34, 32); next.setBounds (734, 16, 34, 32); save.setBounds (782, 18, 66, 28); undo.setBounds (854, 18, 66, 28); ab.setBounds (926, 18, 44, 28); engine.setBounds (1090, 18, 136, 28);
        engine.bind (p, "engine"); engine.setTooltip ("HD: the v3 engine. CLASSIC: the original v2 sound, used automatically by sessions saved before v3.");
        name.onClick = [this] { presetMenu(); }; prev.onClick = [this] { stepPreset (-1); }; next.onClick = [this] { stepPreset (1); }; save.onClick = [this] { savePreset(); };
        undo.setTooltip ("Undo the last preset, MAKE IT, MUTATE or ROLL"); undo.onClick = [this] { if (history.empty()) return; auto h = history.back(); history.pop_back(); restore (h.first, h.second); vis.say ("Undone"); };
        ab.setClickingTogglesState (true); ab.setTooltip ("Flip between two versions of the patch");
        ab.onClick = [this] { auto cur = proc.apvts.copyState(); auto curName = proc.presetName; if (other.isValid()) restore (other, otherName); other = cur; otherName = curName; };

        // ---- centre: visualiser + prompt ----
        vis.setBounds (322, yA, 560, 222);
        prompt.setBounds (334, yA + 231, 262, 26); prompt.setFont (label (14, false)); prompt.setTextToShowWhenEmpty ("describe a sound: glittery robot vocal, chopped", dim); prompt.setIndents (10, 4); prompt.onReturnKey = [this] { runPrompt(); }; prompt.setInputRestrictions (160); prompt.setTitle ("Describe a sound");
        make.setBounds (602, yA + 230, 80, 28); make.solid = true; make.setTooltip ("Builds a patch from your words. Runs offline on a built-in word list."); make.onClick = [this] { runPrompt(); };
        mutate.setBounds (692, yA + 230, 80, 28); mutate.setTooltip ("Makes a new variation of the current patch"); mutate.onClick = [this] { remember(); hc::applyPatch (proc.apvts, hc::mutatePatch (proc.apvts, (float) weird.getValue(), rng), false); vis.say ("Mutated. UNDO brings the last one back."); };
        weird.setBounds (778, yA + 232, 100, 24); weird.setSliderStyle (juce::Slider::LinearBar); weird.setRange (0, 1); weird.setValue (0.45); weird.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0); weird.setTooltip ("Weirdness: how far MUTATE is allowed to go"); weird.setTitle ("Weirdness"); weird.setAlpha (0.0f + 0.011f);

        // ---- macros ----
        knob ("macroGlitch", "GLITCH", cyan, "Random synced buffer glitches + crush", 24, yA + 30, 136, 112, false, Knob::Big); knob ("macroMelt", "MELT", violet, "Tape wobble, sinking filter, long reverb", 168, yA + 30, 136, 112, false, Knob::Big);
        knob ("macroRekt", "REKT", pink, "Heavy drive, crush and squash", 24, yA + 146, 136, 112, false, Knob::Big); knob ("macroVibe", "VIBE", lime, "Wide, glossy, shimmery", 168, yA + 146, 136, 112, false, Knob::Big);

        // ---- modulation ----
        {
            const int x = 898, y = yA + 31; lfoRow (1, x, y, cyan, lfo1v); lfoRow (2, x, y + 27, pink, lfo2v);
            knob ("evolve", "EVOLVE", lime, "Moves the whole patch to new variations as the song plays. Follows song position, so bounces match playback.", 1150, yA + 26, 70, 62); combo ("evolveRate", lime, 1056, yA + 3, 0, 0);
            combos.getLast()->setBounds (1146, yA + 3, 76, 19); combos.getLast()->setTooltip ("How often EVOLVE changes direction");
            for (int i = 0; i < hc::kNumSlots; ++i)
            {
                const int yy = yA + 94 + i * 27; combo (hc::modId (i, "Src"), lime, x, yy, 84, 22); auto* b = bars.add (new AmountBar (p, hc::modId (i, "Amt"))); addAndMakeVisible (b); hdOnly.add (b); b->setBounds (x + 90, yy, 120, 22); b->setTooltip ("Amount. Double-click for zero."); combo (hc::modId (i, "Dst"), lime, x + 216, yy, 104, 22);
            }
        }

        // ---- glitch ----
        pill ("glitchOn", "OFF", "ON", pink, 96, yB + 4, 44, 18); brushes.setBounds (24, yB + 31, 316, 64); grid.setBounds (350, yB + 30, 640, 72); hdOnly.add (&grid); hdOnly.add (&brushes); grid.onPaint = [this] { setParam ("glitchOn", 1); };
        dice.setBounds (350, yB + 4, 50, 18); dice.setTooltip ("Roll a new glitch pattern"); dice.onClick = [this] { remember(); setParam ("glitchOn", 1); for (int i = 0; i < 16; ++i) setParam (hc::stepId (i), i % 4 != 0 && rng.nextFloat() < 0.42f ? (float) (1 + rng.nextInt (7)) : 0.0f); };
        clear.setBounds (406, yB + 4, 50, 18); clear.onClick = [this] { remember(); for (int i = 0; i < 16; ++i) setParam (hc::stepId (i), 0); }; hdOnly.add (&dice); hdOnly.add (&clear);
        combo ("glitchRate", pink, 1000, yB + 50, 62, 22, "Step length"); knob ("glitchAmt", "Amount", pink, "Glitch mix", 1070, yB + 28, 72, 72); knob ("glitchChance", "Chance", pink, "How often each step fires", 1146, yB + 28, 72, 72);

        // ---- row C ----
        const int k = 78, kh = 84, ky = 32, fy = 132;
        pill ("voxOn", "OFF", "ON", violet, 76, yC + 4, 44, 18); knob ("pitch", "Pitch", violet, "Pitch shift in semitones", 22, yC + ky, 100, kh + 8); knob ("formant", "Formant", violet, "Smaller or bigger throat without changing the note (VOICE mode)", 128, yC + ky, 100, kh + 8); knob ("tune", "Hard Tune", pink, "Snaps the voice to the key. 100% is the full robot (VOICE mode)", 234, yC + ky, 100, kh + 8);
        combo ("voxMode", violet, 26, yC + fy, 84, 24, "VOICE for one singer, POLY for chords and full mixes"); combo ("key", violet, 118, yC + fy, 66, 24, "Song key. Also tunes NEON."); combo ("scale", violet, 192, yC + fy, 138, 24, "Scale for Hard Tune");
        knob ("bitDepth", "Crunch", cyan, "Bit depth, down to a true 1 bit", 358, yC + ky, k, kh + 8, false); knob ("downsample", "Mangle", cyan, "Sample rate reduction", 438, yC + ky, k, kh + 8, false); knob ("jitter", "Jitter", cyan, "Unstable clock: noisy, broken-hardware crush", 518, yC + ky, k, kh + 8);
        pill ("autoGain", "LEVEL MATCH OFF", "LEVEL MATCH ON", cyan, 400, yC + fy + 1, 154, 22, "Keeps loudness steady so you hear tone, not volume");
        knob ("drive", "Smash", pink, "Drive, 4x oversampled in HD", 650, yC + ky, 110, kh + 8, false); combo ("driveMode", pink, 620, yC + fy, 90, 24, "Drive character"); pill ("clipPre", "POST", "PRE", pink, 718, yC + fy + 1, 72, 22, "Drive before or after the crusher", false);
        knob ("hpfCutoff", "Slice", violet, "High-pass cutoff", 814, yC + ky, k, kh + 8, false); knob ("lpfCutoff", "Scream", violet, "Low-pass cutoff", 894, yC + ky, k, kh + 8, false); knob ("filterReso", "Reso", violet, "Resonance", 974, yC + ky, k, kh + 8, false);
        curve.setBounds (820, yC + 128, 226, 30);
        knob ("stutterDepth", "Chop", cyan, "Gate depth", 1096, yC + ky, 100, kh + 8, false); combo ("stutterRate", cyan, 1096, yC + fy, 100, 24, "Gate speed", false);

        // ---- row D ----
        knob ("neonAmt", "Neon", cyan, "Chord-tuned metallic resonators", 22, yD + ky, k, kh + 8); knob ("neonTune", "Tune", cyan, "Shifts the resonator chord", 104, yD + ky, k, kh + 8); knob ("neonFb", "Ring", cyan, "How long the chord rings", 186, yD + ky, k, kh + 8); combo ("neonChord", cyan, 84, yD + fy, 120, 24, "Resonator chord");
        knob ("hyperAmt", "Hyper", pink, "Supersaw-style unison on any sound", 288, yD + 46, k, kh + 8); knob ("hyperDetune", "Detune", pink, "Unison spread", 368, yD + 46, k, kh + 8);
        knob ("echoMix", "Echo", blue, "Ping-pong delay that ducks under the source", 470, yD + ky, k, kh + 8); knob ("echoFb", "Repeat", blue, "Feedback", 552, yD + ky, k, kh + 8); combo ("echoTime", blue, 500, yD + fy, 100, 24, "Delay time");
        knob ("haloMix", "Halo", violet, "Reverb", 654, yD + 46, k, kh + 8); knob ("haloSize", "Size", violet, "Decay time", 730, yD + 46, k, kh + 8); knob ("haloShimmer", "Shimmer", pink, "Octave-up angels in the tail", 806, yD + 46, k, kh + 8);
        knob ("glossAmt", "Gloss", lime, "Three-band up and down compression", 904, yD + 46, 82, kh + 8);
        knob ("width", "Width", peach, "Stereo width", 1006, yD + ky, 65, kh + 8); knob ("dryWet", "Blend", peach, "Dry / wet", 1071, yD + ky, 65, kh + 8, false); knob ("outGain", "Out", peach, "Output level", 1136, yD + ky, 65, kh + 8); pill ("limiter", "LIMITER OFF", "LIMITER ON", peach, 1016, yD + fy + 1, 120, 22, "Clean ceiling at 0 dBFS");
        meter.setBounds (1204, yD + 34, 13, 120);
        applyEngine();
    }

    void paintOverChildren (juce::Graphics& g) override
    {
        // prompt field + weirdness slider skins
        auto pr = prompt.getBounds().toFloat().expanded (2, 1); g.setColour (prompt.hasKeyboardFocus (true) ? cyan : violet.withAlpha (0.6f)); g.drawRoundedRectangle (pr, 13, 1.2f);
        auto w = weird.getBounds().toFloat().reduced (0, 1); const float v = (float) weird.getValue(); g.setColour (juce::Colour (0xff120c20)); g.fillRoundedRectangle (w, 11);
        { juce::Graphics::ScopedSaveState s (g); juce::Path c; c.addRoundedRectangle (w, 11); g.reduceClipRegion (c); g.setGradientFill ({ violet.withAlpha (0.35f), w.getX(), 0, pink.withAlpha (0.9f), w.getRight(), 0, false }); g.fillRect (w.withWidth (w.getWidth() * v)); }
        g.setColour (violet.withAlpha (0.7f)); g.drawRoundedRectangle (w.reduced (0.5f), 11, 1); g.setFont (label (12)); g.setColour (juce::Colours::white); g.drawText ("WEIRD " + juce::String (juce::roundToInt (v * 100)), w, juce::Justification::centred);
    }

    // ---- builders ----
    void knob (const juce::String& id, const juce::String& n, juce::Colour c, const juce::String& tip, int x, int y, int w, int h, bool hd = true, Knob::Size s = Knob::Small) { auto* q = knobs.add (new Knob (proc, id, n, c, tip, s)); addAndMakeVisible (q); q->setBounds (x, y, w, h); if (hd) hdOnly.add (q); }
    void combo (const juce::String& id, juce::Colour c, int x, int y, int w, int h, const juce::String& tip = {}, bool hd = true) { auto* q = combos.add (new Combo (proc, id, c, tip)); addAndMakeVisible (q); q->setBounds (x, y, w, h); if (hd) hdOnly.add (q); }
    void pill (const juce::String& id, const juce::String& off, const juce::String& on, juce::Colour c, int x, int y, int w, int h, const juce::String& tip = {}, bool hd = true) { auto* q = pills.add (new Pill (off, on, c)); q->bind (proc, id); q->setTooltip (tip); addAndMakeVisible (q); q->setBounds (x, y, w, h); if (hd) hdOnly.add (q); }
    void lfoRow (int i, int x, int y, juce::Colour c, LfoView& v) { const auto s = "lfo" + juce::String (i); combo (s + "Rate", c, x, y, 68, 22, "LFO rate"); combo (s + "Shape", c, x + 74, y, 72, 22, "LFO shape"); v.setBounds (x + 152, y, 92, 22); }

    void setParam (const juce::String& id, float v) { if (auto* p = proc.apvts.getParameter (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); } }
    void remember() { history.emplace_back (proc.apvts.copyState(), proc.presetName); if (history.size() > 40) history.erase (history.begin()); }
    void restore (const juce::ValueTree& t, const juce::String& n) { auto s = t.createCopy(); s.setProperty ("presetName", n, nullptr); proc.loadState (s); }

    // ---- presets ----
    void loadFactory (int i) { auto& l = hc::factoryPresets(); if (i < 0 || i >= (int) l.size()) return; remember(); hc::applyPatch (proc.apvts, l[(size_t) i].values, true); proc.presetName = l[(size_t) i].name; vis.accent = juce::Colour (l[(size_t) i].colour); vis.say (juce::String (l[(size_t) i].category) + "  /  " + l[(size_t) i].name); }
    void stepPreset (int d) { auto& l = hc::factoryPresets(); int cur = 0; for (int i = 0; i < (int) l.size(); ++i) if (proc.presetName == l[(size_t) i].name) cur = i; loadFactory ((cur + d + (int) l.size()) % (int) l.size()); }
    void loadFile (const juce::File& f) { if (auto x = juce::parseXML (f)) { auto t = juce::ValueTree::fromXml (*x); if (t.hasType (proc.apvts.state.getType())) { remember(); restore (t, f.getFileNameWithoutExtension()); vis.say ("Loaded " + f.getFileNameWithoutExtension()); return; } } vis.say ("That file is not a HyperCrush preset"); }
    void presetMenu()
    {
        juce::PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); auto& l = hc::factoryPresets(); juce::String cat; int inCol = 0;
        for (int i = 0; i < (int) l.size(); ++i) { if (cat != l[(size_t) i].category) { cat = l[(size_t) i].category; if (inCol > 9) { m.addColumnBreak(); inCol = 0; } m.addSectionHeader (cat); ++inCol; } m.addColouredItem (i + 1, l[(size_t) i].name, juce::Colour (l[(size_t) i].colour).interpolatedWith (juce::Colours::white, 0.45f), true, proc.presetName == l[(size_t) i].name); ++inCol; }
        auto files = presetFolder().findChildFiles (juce::File::findFiles, false, "*.hcpreset"); files.sort(); m.addColumnBreak(); m.addSectionHeader ("YOURS"); if (files.isEmpty()) m.addItem (9999, "Nothing saved yet", false);
        for (int i = 0; i < files.size(); ++i) m.addItem (1000 + i, files[i].getFileNameWithoutExtension());
        m.addSeparator(); m.addItem (9000, "Load from file...");
        juce::Component::SafePointer<Content> s (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (name), [s, files] (int r) { if (s == nullptr || r == 0) return; if (r < 1000) s->loadFactory (r - 1); else if (r == 9000) s->openPreset(); else if (r < 9000) s->loadFile (files[r - 1000]); });
    }
    void openPreset() { chooser = std::make_unique<juce::FileChooser> ("Load preset", presetFolder(), "*.hcpreset"); juce::Component::SafePointer<Content> s (this); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [s] (const juce::FileChooser& c) { if (s != nullptr && c.getResult() != juce::File()) s->loadFile (c.getResult()); }); }
    void savePreset()
    {
        presetFolder().createDirectory(); chooser = std::make_unique<juce::FileChooser> ("Save preset", presetFolder().getChildFile (juce::File::createLegalFileName (proc.presetName) + ".hcpreset"), "*.hcpreset"); juce::Component::SafePointer<Content> s (this);
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [s] (const juce::FileChooser& c) {
            auto f = c.getResult(); if (s == nullptr || f == juce::File()) return; f = f.withFileExtension ("hcpreset"); auto x = s->proc.apvts.copyState().createXml();
            if (x != nullptr && x->writeTo (f)) { s->proc.presetName = f.getFileNameWithoutExtension(); s->vis.say ("Saved " + s->proc.presetName); } else s->vis.say ("Could not save there"); });
    }
    void runPrompt()
    {
        const auto text = prompt.getText().trim(); if (text.isEmpty()) { vis.say ("Type a few words first, like: dreamy underwater choir"); return; }
        const auto r = hc::promptToPatch (text); if (r.values.isEmpty()) { vis.say ("No words I know in there. Try: glitter, crushed, robot, dreamy, chopped, metallic"); return; }
        remember(); hc::applyPatch (proc.apvts, r.values, true); proc.presetName = text.toUpperCase().substring (0, 22).trim(); vis.accent = juce::Colour::fromHSV ((float) (text.hashCode() & 255) / 255.0f, 0.75f, 1.0f, 1.0f); vis.say (r.understood + (r.unknown.isEmpty() ? "" : "    (skipped: " + r.unknown + ")"));
    }

    void applyEngine() { lastHd = proc.apvts.getRawParameterValue ("engine")->load() > 0.5f; for (auto* c : hdOnly) { c->setEnabled (lastHd); if (dynamic_cast<Knob*> (c) == nullptr) c->setAlpha (lastHd ? 1.0f : 0.65f); c->repaint(); } }
    void tick()
    {
        const bool hd = proc.apvts.getRawParameterValue ("engine")->load() > 0.5f; if (hd != lastHd) { applyEngine(); vis.say (hd ? "HD engine: everything unlocked" : "Classic engine: the original v2 sound"); }
        vis.tick (1.0f / 30.0f); for (auto* k : knobs) k->tick(); grid.tick(); meter.repaint(); if ((++frame & 1) == 0) { lfo1v.repaint(); lfo2v.repaint(); curve.repaint(); }
        if (proc.presetName != shown) { shown = proc.presetName; name.setTexts (shown, shown); } undo.setEnabled (! history.empty());
    }
    juce::String shown;
};

//==============================================================================
HyperCrushEditor::HyperCrushEditor (HyperCrushProcessor& p) : AudioProcessorEditor (&p), proc (p), look (std::make_unique<Look>())
{
    content = std::make_unique<Content> (p); content->setLookAndFeel (look.get()); addAndMakeVisible (*content);
    tips = std::make_unique<juce::TooltipWindow> (this, 650); tips->setLookAndFeel (look.get());
    setResizable (true, true); setResizeLimits (kW * 6 / 10, kH * 6 / 10, kW * 2, kH * 2); getConstrainer()->setFixedAspectRatio ((double) kW / kH);
    const double s = juce::jlimit (0.6, 2.0, (double) p.apvts.state.getProperty ("uiScale", 0.92)); setSize (juce::roundToInt (kW * s), juce::roundToInt (kH * s));
    startTimerHz (30);
}
HyperCrushEditor::~HyperCrushEditor() { stopTimer(); tips->setLookAndFeel (nullptr); content->setLookAndFeel (nullptr); tips.reset(); content.reset(); }
void HyperCrushEditor::refresh() { content->tick(); }
void HyperCrushEditor::resized() { const float s = (float) getWidth() / (float) kW; content->setTransform (juce::AffineTransform::scale (s)); proc.apvts.state.setProperty ("uiScale", s, nullptr); }
