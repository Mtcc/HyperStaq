#include "Editor.h"
#include "Visualiser.h"

using namespace ui;

namespace
{
juce::File presetFolder()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    d = d.getChildFile ("Application Support");
   #endif
    return d.getChildFile ("HyperStaq/HyperBloom/Presets");
}

struct PanelInfo { const char* title; int x, y, w, h; juce::Colour c; };
constexpr int yTop = 68, hTop = 262, yTabs = 338, yPage = 372, hRow = 170, yRow2 = 178, hPage = 348, yKeys = 728;

// Panels are drawn once and cached
struct Panels : juce::Component
{
    std::vector<PanelInfo> list; bool backdrop;
    Panels (std::vector<PanelInfo> l, bool b) : list (std::move (l)), backdrop (b) { setOpaque (b); setBufferedToImage (true); setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override
    {
        if (backdrop)
        {
            auto r = getLocalBounds().toFloat(); g.setGradientFill ({ bg1, 0, 0, bg0, r.getWidth(), r.getHeight(), false }); g.fillAll();
            auto blob = [&] (float x, float y, float rad, juce::Colour c) { g.setGradientFill ({ c, x, y, c.withAlpha (0.0f), x + rad, y, true }); g.fillEllipse (x - rad, y - rad, rad * 2, rad * 2); };
            blob (200, 60, 420, violet.withAlpha (0.22f)); blob (1120, 200, 460, pink.withAlpha (0.18f)); blob (300, 780, 480, pink.withAlpha (0.12f)); blob (980, 800, 420, cyan.withAlpha (0.13f));
            juce::Random rng (11); for (int i = 0; i < 26; ++i) { g.setColour (juce::Colours::white.withAlpha (0.10f + rng.nextFloat() * 0.25f)); g.fillPath (sparkle (rng.nextFloat() * r.getWidth(), rng.nextFloat() * r.getHeight(), 2 + rng.nextFloat() * 5)); }
            juce::Path logo; float pen = 0; const auto lf = display (33.0f);
            for (auto ch : juce::String ("HYPERBLOOM")) { juce::GlyphArrangement ga; ga.addLineOfText (lf, juce::String::charToString (ch), 0, 0); juce::Path one; ga.createPath (one); logo.addPath (one, juce::AffineTransform::translation (pen - one.getBounds().getX(), 0)); pen += one.getBounds().getWidth() + 4.5f; }
            logo.applyTransform (juce::AffineTransform::translation (-logo.getBounds().getX(), -logo.getBounds().getY()).followedBy (juce::AffineTransform::shear (-0.14f, 0)).translated (28, 20)); const auto lb = logo.getBounds();
            for (float w : { 16.0f, 10.0f, 5.5f }) { g.setColour (violet.withAlpha (0.12f)); g.strokePath (logo, juce::PathStrokeType (w, juce::PathStrokeType::curved)); }
            g.setColour (juce::Colour (0xff5a22c4)); g.fillPath (logo, juce::AffineTransform::translation (1.6f, 2.4f)); g.setColour (pink.withAlpha (0.8f)); g.fillPath (logo, juce::AffineTransform::translation (-1.3f, 0.6f)); g.setGradientFill (chrome (lb, violet)); g.fillPath (logo);
            g.setColour (juce::Colours::white); g.fillPath (sparkle (lb.getRight() - 1, lb.getY() + 1, 12)); g.fillPath (sparkle (lb.getX() + 2, lb.getBottom() - 1, 7));
        }
        for (auto& p : list) glassPanel (g, juce::Rectangle<int> (p.x, p.y, p.w, p.h).toFloat(), p.c, p.title);
    }
};
} // namespace

//==============================================================================
struct HyperBloomEditor::Content : juce::Component
{
    struct Page : juce::Component { Page() { setInterceptsMouseClicks (false, true); } };
    HyperBloomProcessor& proc; Panels back; Page pages[3]; juce::OwnedArray<Panels> pageBacks; juce::Component* host = this;
    juce::OwnedArray<Knob> knobs; juce::OwnedArray<Combo> combos; juce::OwnedArray<Pill> pills; juce::OwnedArray<AmountBar> bars; juce::OwnedArray<Pill> tabs; juce::OwnedArray<EnvView> envs; juce::OwnedArray<OscView> oscs; Knob* shapeK[2] = {}; Knob* toneK[2] = {};
    Visualiser vis; Meter meter; LfoView lfo1v, lfo2v; FilterView curve; StepGrid arpGrid, glitchGrid; BrushPalette arpBrush, glitchBrush; Keys keys;
    Pill prev { "<", "<", pink }, next { ">", ">", pink }, name { "INIT", "INIT", pink }, save { "SAVE", "SAVE", cyan }, undo { "UNDO", "UNDO", cyan }, ab { "A", "B", lime }, make { "MAKE IT", "MAKE IT", pink }, mutate { "MUTATE", "MUTATE", violet }, arpRoll { "ROLL", "ROLL", cyan }, arpClear { "CLEAR", "CLEAR", dim }, dice { "ROLL", "ROLL", pink }, clear { "CLEAR", "CLEAR", dim };
    juce::TextEditor prompt; juce::Slider weird; juce::Random rng; std::vector<std::pair<juce::ValueTree, juce::String>> history; juce::ValueTree other; juce::String otherName, shown; std::unique_ptr<juce::FileChooser> chooser; int frame = 0, page = 0;

    explicit Content (HyperBloomProcessor& p) : proc (p), back ({ { "MACROS", 14, yTop, 300, hTop, pink }, { "MODULATION", 890, yTop, 336, hTop, lime } }, true),
        vis (p), meter (p), lfo1v (p, 0, cyan), lfo2v (p, 1, pink), curve (p), arpGrid (p, true), glitchGrid (p, false), arpBrush (arpGrid), glitchBrush (glitchGrid), keys (p)
    {
        setSize (kW, kH); addAndMakeVisible (back); back.setBounds (getLocalBounds());
        auto page0 = std::vector<PanelInfo> { { "OSC A", 14, 0, 392, hRow, cyan }, { "OSC B", 414, 0, 392, hRow, pink }, { "FILTER", 814, 0, 412, hRow, violet }, { "AMP ENVELOPE", 14, yRow2, 292, hRow, lime }, { "MOD ENVELOPE", 314, yRow2, 292, hRow, peach }, { "PITCH", 614, yRow2, 300, hRow, blue }, { "VOICE", 922, yRow2, 304, hRow, violet } };
        auto page1 = std::vector<PanelInfo> { { "ARP", 14, 0, 1212, hRow, cyan }, { "GLITCH", 14, yRow2, 1212, hRow, pink } };
        auto page2 = std::vector<PanelInfo> { { "SMASH", 14, 0, 220, hRow, pink }, { "CRUSH", 242, 0, 290, hRow, cyan }, { "HYPER", 540, 0, 290, hRow, pink }, { "GLOSS", 838, 0, 388, hRow, lime }, { "ECHO", 14, yRow2, 398, hRow, blue }, { "HALO", 420, yRow2, 410, hRow, violet }, { "OUTPUT", 838, yRow2, 388, hRow, peach } };
        int i = 0; for (auto& l : { page0, page1, page2 }) { auto* b = pageBacks.add (new Panels (l, false)); addChildComponent (pages[i]); pages[i].setBounds (0, yPage, kW, hPage + 6); pages[i].addAndMakeVisible (b); b->setBounds (pages[i].getLocalBounds()); ++i; }
        for (auto* c : std::initializer_list<juce::Component*> { &vis, &meter, &lfo1v, &lfo2v, &keys, &prev, &next, &name, &save, &undo, &ab, &make, &mutate, &prompt, &weird }) addAndMakeVisible (c);

        // ---- top bar ----
        name.setBounds (478, 16, 250, 32); prev.setBounds (438, 16, 34, 32); next.setBounds (734, 16, 34, 32); save.setBounds (782, 18, 66, 28); undo.setBounds (854, 18, 66, 28); ab.setBounds (926, 18, 44, 28); meter.setBounds (1208, 12, 16, 44);
        name.onClick = [this] { presetMenu(); }; prev.onClick = [this] { stepPreset (-1); }; next.onClick = [this] { stepPreset (1); }; save.onClick = [this] { savePreset(); };
        undo.setTooltip ("Undo the last preset, MAKE IT, MUTATE or ROLL"); undo.onClick = [this] { if (history.empty()) return; auto h = history.back(); history.pop_back(); restore (h.first, h.second); vis.say ("Undone"); };
        ab.setClickingTogglesState (true); ab.setTooltip ("Flip between two versions of the patch"); ab.onClick = [this] { auto cur = proc.apvts.copyState(); auto n = proc.presetName; if (other.isValid()) restore (other, otherName); other = cur; otherName = n; };
        combo ("key", violet, 990, 20, 58, 24, "Song key: used by CHORD and kept when you change presets"); combo ("scale", violet, 1054, 20, 108, 24, "Song scale");

        // ---- centre ----
        vis.setBounds (322, yTop, 560, 222); vis.accent = violet;
        prompt.setBounds (334, yTop + 231, 262, 26); prompt.setFont (label (14, false)); prompt.setTextToShowWhenEmpty ("describe a sound: dreamy choir pad, no echo", dim); prompt.setIndents (10, 4); prompt.setInputRestrictions (160); prompt.setTitle ("Describe a sound"); prompt.onReturnKey = [this] { runPrompt(); };
        make.setBounds (602, yTop + 230, 80, 28); make.solid = true; make.setTooltip ("Builds a patch from your words. Runs offline on a built-in word list."); make.onClick = [this] { runPrompt(); };
        mutate.setBounds (692, yTop + 230, 80, 28); mutate.setTooltip ("Makes a new variation of the current patch"); mutate.onClick = [this] { remember(); hb::applyPatch (proc.apvts, hb::mutatePatch (proc.apvts, (float) weird.getValue(), rng), false); vis.say ("Mutated. UNDO brings the last one back."); };
        weird.setBounds (778, yTop + 232, 100, 24); weird.setSliderStyle (juce::Slider::LinearBar); weird.setRange (0, 1); weird.setValue (0.45); weird.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0); weird.setTooltip ("Weirdness: how far MUTATE is allowed to go"); weird.setTitle ("Weirdness"); weird.setAlpha (0.011f);

        // ---- macros + modulation ----
        knob ("bloom", "BLOOM", pink, "Opens everything up: brighter, wider, shimmering", 24, yTop + 30, 136, 112, Knob::Big); knob ("talk", "TALK", lime, "Talkbox: the synth speaks a new vowel every half beat", 168, yTop + 30, 136, 112, Knob::Big);
        knob ("wreck", "WRECK", peach, "Drive, crush and random glitches", 24, yTop + 146, 136, 112, Knob::Big); knob ("melt", "MELT", violet, "Tape wobble, sinking filter, long tail", 168, yTop + 146, 136, 112, Knob::Big);
        {
            const int x = 898, y = yTop + 33; lfoRow (1, x, y, cyan, lfo1v); lfoRow (2, x, y + 28, pink, lfo2v);
            for (int s = 0; s < hb::kNumSlots; ++s) { const int yy = yTop + 96 + s * 27; combo (hb::modId (s, "Src"), lime, x, yy, 88, 22); auto* b = bars.add (new AmountBar (p, hb::modId (s, "Amt"))); addAndMakeVisible (b); b->setBounds (x + 94, yy, 116, 22); b->setTooltip ("Amount. Double-click for zero."); combo (hb::modId (s, "Dst"), lime, x + 216, yy, 104, 22); }
        }

        // ---- tabs + keys ----
        const char* names[3] = { "SOUND", "RHYTHM", "FX" }; const juce::Colour cols[3] = { cyan, pink, violet };
        for (int t = 0; t < 3; ++t) { auto* b = tabs.add (new Pill (names[t], names[t], cols[t])); addAndMakeVisible (b); b->setBounds (14 + t * 128, yTabs, 120, 27); b->onClick = [this, t] { show (t); }; }
        keys.setBounds (14, yKeys, 1212, 62);

        // ---- SOUND ----
        host = &pages[0]; const int ky = 32, kh = 84;
        for (int o = 0; o < 2; ++o)
        {
            const juce::String q (o == 0 ? "a" : "b"); const int x = o == 0 ? 14 : 414; const auto c = o == 0 ? cyan : pink;
            combo (q + "Type", c, x + 86, 2, 122, 21, "What makes the sound. Shape and Tone change meaning with it."); auto* v = oscs.add (new OscView (p, o, c)); host->addAndMakeVisible (v); v->setBounds (x + 12, 34, 132, 66);
            knob (q + "Level", "Level", c, "Loudness of this oscillator", x + 312, ky, 72, kh); shapeK[o] = knob (q + "Shape", "Shape", c, "Main character control. A great modulation target.", x + 150, ky, 78, kh); toneK[o] = knob (q + "Tone", "Tone", c, "Second character control", x + 231, ky, 78, kh);
            knob (q + "Oct", "Octave", c, "Octave", x + 12, 112, 60, 56); knob (q + "Semi", "Semi", c, "Semitones", x + 88, 112, 60, 56); knob (q + "Fine", "Fine", c, "Fine tune", x + 164, 112, 60, 56); knob (q + "Uni", "Unison", c, "Stacked copies", x + 240, 112, 60, 56); knob (q + "Detune", "Detune", c, "Spread between copies", x + 316, 112, 60, 56);
        }
        combo ("fType", violet, 906, 2, 92, 21, "Filter type"); knob ("cutoff", "Cutoff", violet, "Brightness", 824, ky, 84, kh); knob ("reso", "Reso", violet, "Resonance", 908, ky, 84, kh); knob ("fEnv", "Env", peach, "How far the mod envelope opens the filter", 992, ky, 76, kh); knob ("fDrive", "Drive", violet, "Saturation going into the filter", 1068, ky, 76, kh); knob ("fKey", "Key", violet, "Higher notes open the filter", 1144, ky, 76, kh);
        host->addAndMakeVisible (curve); curve.setBounds (826, 120, 220, 42); knob ("sub", "Sub", cyan, "Sine one octave down", 1062, 112, 70, 56); knob ("noise", "Noise", cyan, "White noise", 1140, 112, 70, 56);
        auto env = [&] (const juce::String& pre, int x, juce::Colour c) { const char* id[] = { "A", "D", "S", "R" }; const char* nm[] = { "Attack", "Decay", "Sustain", "Release" }; for (int k = 0; k < 4; ++k) knob (pre + id[k], nm[k], c, juce::String (nm[k]), x + 10 + k * 69, yRow2 + 30, 66, 74); auto* v = envs.add (new EnvView (p, pre, c)); host->addAndMakeVisible (v); v->setBounds (x + 12, yRow2 + 110, 268, 50); };
        env ("a", 14, lime); env ("m", 314, peach);
        knob ("pitch", "Pitch", blue, "Transpose. Also the target for pitch modulation.", 624, yRow2 + 30, 92, 74); knob ("pEnv", "Pitch Env", blue, "Pitch jump at the start of each note", 718, yRow2 + 30, 92, 74); knob ("pDecay", "Fall", blue, "How fast the pitch jump settles", 812, yRow2 + 30, 92, 74); knob ("vib", "Vibrato", blue, "Fades in like a singer. The mod wheel adds more.", 624, yRow2 + 104, 92, 62); knob ("vibRate", "Speed", blue, "Vibrato speed", 718, yRow2 + 104, 92, 62); knob ("bend", "Bend", blue, "Pitch wheel range", 812, yRow2 + 104, 92, 62);
        knob ("glide", "Glide", violet, "Slide time between notes", 932, yRow2 + 30, 92, 74); knob ("velAmt", "Velocity", violet, "How much playing harder matters", 1028, yRow2 + 30, 92, 74); knob ("pan", "Pan", violet, "Stereo position. Try modulating it with Random.", 1124, yRow2 + 30, 92, 74); combo ("mode", violet, 940, yRow2 + 126, 130, 25, "POLY: 16 voices. MONO: one voice. LEGATO: one voice that slides."); combo ("chord", pink, 1078, yRow2 + 126, 130, 25, "Plays a chord in the song key from one finger");

        // ---- RHYTHM ----
        host = &pages[1];
        pill ("arpOn", "OFF", "ON", cyan, 74, 4, 44, 18); pill ("arpHold", "HOLD", "HOLD", lime, 128, 4, 54, 18, "Keeps playing after you let go");
        host->addAndMakeVisible (arpBrush); arpBrush.setBounds (24, 34, 300, 60); host->addAndMakeVisible (arpGrid); arpGrid.setBounds (336, 32, 880, 82); arpGrid.onPaint = [this] { setParam ("arpOn", 1); };
        for (auto* b : { &arpRoll, &arpClear }) host->addAndMakeVisible (b); arpRoll.setBounds (336, 4, 50, 18); arpClear.setBounds (392, 4, 50, 18); arpRoll.setTooltip ("Roll a new rhythm");
        arpRoll.onClick = [this] { remember(); setParam ("arpOn", 1); static constexpr int pool[] = { 0, 0, 0, 0, 1, 1, 2, 3, 4, 5 }; for (int s = 0; s < 16; ++s) setParam (hb::arpStepId (s), s == 0 ? 2.0f : (float) pool[rng.nextInt (10)]); }; arpClear.onClick = [this] { remember(); for (int s = 0; s < 16; ++s) setParam (hb::arpStepId (s), 0); };
        combo ("arpMode", cyan, 26, 112, 140, 26, "Note order"); combo ("arpRate", cyan, 176, 112, 146, 26, "Step length, locked to the song tempo"); knob ("arpOct", "Octaves", cyan, "How many octaves to climb", 336, 114, 90, 54); knob ("arpGate", "Gate", cyan, "Note length", 436, 114, 90, 54); knob ("arpSwing", "Swing", cyan, "Pushes every second step late", 536, 114, 90, 54);
        pill ("glitchOn", "OFF", "ON", pink, 98, yRow2 + 4, 44, 18); host->addAndMakeVisible (glitchBrush); glitchBrush.setBounds (24, yRow2 + 34, 300, 60); host->addAndMakeVisible (glitchGrid); glitchGrid.setBounds (336, yRow2 + 32, 880, 82); glitchGrid.onPaint = [this] { setParam ("glitchOn", 1); };
        for (auto* b : { &dice, &clear }) host->addAndMakeVisible (b); dice.setBounds (336, yRow2 + 4, 50, 18); clear.setBounds (392, yRow2 + 4, 50, 18); dice.setTooltip ("Roll a new glitch pattern");
        dice.onClick = [this] { remember(); setParam ("glitchOn", 1); for (int s = 0; s < 16; ++s) setParam (hb::stepId (s), s % 4 != 0 && rng.nextFloat() < 0.42f ? (float) (1 + rng.nextInt (7)) : 0.0f); }; clear.onClick = [this] { remember(); for (int s = 0; s < 16; ++s) setParam (hb::stepId (s), 0); };
        combo ("glitchRate", pink, 26, yRow2 + 112, 140, 26, "Step length"); knob ("glitchAmt", "Amount", pink, "Glitch mix", 336, yRow2 + 114, 90, 54); knob ("glitchChance", "Chance", pink, "How often each step fires", 436, yRow2 + 114, 90, 54);

        // ---- FX ----
        host = &pages[2]; const int fy = 134;
        knob ("drive", "Smash", pink, "Drive, 4x oversampled and level matched", 74, 34, 100, 92); combo ("driveMode", pink, 64, fy, 120, 25, "Drive character");
        knob ("bits", "Crunch", cyan, "Bit depth, down to a true 1 bit", 272, 44, 110, 104); knob ("down", "Mangle", cyan, "Sample rate reduction", 392, 44, 110, 104); knob ("hyper", "Hyper", pink, "Extra unison across the whole sound", 570, 44, 110, 104); knob ("hyperDetune", "Detune", pink, "Unison spread", 690, 44, 110, 104); knob ("gloss", "Gloss", lime, "Three-band up and down compression: loud, shiny, finished", 972, 36, 120, 118);
        knob ("echoMix", "Echo", blue, "Ping-pong delay that ducks under your playing", 44, yRow2 + 40, 110, 104); knob ("echoFb", "Repeat", blue, "Feedback", 160, yRow2 + 40, 110, 104); combo ("echoTime", blue, 284, yRow2 + 78, 104, 25, "Delay time");
        knob ("haloMix", "Halo", violet, "Reverb", 440, yRow2 + 40, 116, 104); knob ("haloSize", "Size", violet, "Decay time", 566, yRow2 + 40, 116, 104); knob ("haloShimmer", "Shimmer", pink, "Octave-up angels in the tail", 692, yRow2 + 40, 116, 104);
        knob ("width", "Width", peach, "Stereo width", 858, yRow2 + 40, 110, 104); knob ("outGain", "Out", peach, "Output level", 976, yRow2 + 40, 110, 104); pill ("limiter", "LIMITER OFF", "LIMITER ON", peach, 1098, yRow2 + 78, 116, 25, "Clean ceiling at 0 dBFS");
        host = this; show ((int) p.apvts.state.getProperty ("uiPage", 0));
    }

    void show (int p) { page = juce::jlimit (0, 2, p); for (int i = 0; i < 3; ++i) { pages[i].setVisible (i == page); tabs[i]->solid = i == page; tabs[i]->repaint(); } proc.apvts.state.setProperty ("uiPage", page, nullptr); }

    void paintOverChildren (juce::Graphics& g) override
    {
        auto pr = prompt.getBounds().toFloat().expanded (2, 1); g.setColour (prompt.hasKeyboardFocus (true) ? cyan : violet.withAlpha (0.6f)); g.drawRoundedRectangle (pr, 13, 1.2f);
        auto w = weird.getBounds().toFloat().reduced (0, 1); const float v = (float) weird.getValue(); g.setColour (juce::Colour (0xff120c20)); g.fillRoundedRectangle (w, 11);
        { juce::Graphics::ScopedSaveState s (g); juce::Path c; c.addRoundedRectangle (w, 11); g.reduceClipRegion (c); g.setGradientFill ({ violet.withAlpha (0.35f), w.getX(), 0, pink.withAlpha (0.9f), w.getRight(), 0, false }); g.fillRect (w.withWidth (w.getWidth() * v)); }
        g.setColour (violet.withAlpha (0.7f)); g.drawRoundedRectangle (w.reduced (0.5f), 11, 1); g.setFont (label (12)); g.setColour (juce::Colours::white); g.drawText ("WEIRD " + juce::String (juce::roundToInt (v * 100)), w, juce::Justification::centred);
        // which effects are active, visible from every page
        auto on = [&] (const char* id, float off) { return std::abs (proc.apvts.getRawParameterValue (id)->load() - off) > 0.001f; }; struct T { const char* n; bool b; juce::Colour c; };
        const T t[] = { { "ARP", on ("arpOn", 0), cyan }, { "GLITCH", on ("glitchOn", 0), pink }, { "SMASH", on ("drive", 0), pink }, { "CRUSH", on ("bits", 16) || on ("down", 1), cyan }, { "HYPER", on ("hyper", 0), pink }, { "ECHO", on ("echoMix", 0), blue }, { "HALO", on ("haloMix", 0), violet }, { "GLOSS", on ("gloss", 0), lime } };
        float x = 1226; g.setFont (label (11)); for (int i = 7; i >= 0; --i) { x -= 60; g.setColour (t[i].b ? t[i].c : line); g.fillEllipse (x, (float) yTabs + 10, 6, 6); g.setColour (t[i].b ? ink : dim.withAlpha (0.6f)); g.drawText (t[i].n, juce::Rectangle<float> (x + 10, (float) yTabs + 5, 50, 16), juce::Justification::centredLeft); }
        g.setColour (dim); g.drawText (juce::String (proc.engine.uiVoices.load()) + " VOICES", juce::Rectangle<float> (410, (float) yTabs + 5, 90, 16), juce::Justification::centredLeft);
    }

    // ---- builders ----
    Knob* knob (const juce::String& id, const juce::String& n, juce::Colour c, const juce::String& tip, int x, int y, int w, int h, Knob::Size s = Knob::Small) { auto* q = knobs.add (new Knob (proc, id, n, c, tip, s)); host->addAndMakeVisible (q); q->setBounds (x, y, w, h); return q; }
    void combo (const juce::String& id, juce::Colour c, int x, int y, int w, int h, const juce::String& tip = {}) { auto* q = combos.add (new Combo (proc, id, c, tip)); host->addAndMakeVisible (q); q->setBounds (x, y, w, h); }
    void pill (const juce::String& id, const juce::String& off, const juce::String& on, juce::Colour c, int x, int y, int w, int h, const juce::String& tip = {}) { auto* q = pills.add (new Pill (off, on, c)); q->bind (proc, id); q->setTooltip (tip); host->addAndMakeVisible (q); q->setBounds (x, y, w, h); }
    void lfoRow (int i, int x, int y, juce::Colour c, LfoView& v) { const auto s = "lfo" + juce::String (i); combo (s + "Rate", c, x, y, 88, 22, "LFO rate"); combo (s + "Shape", c, x + 94, y, 88, 22, "LFO shape"); v.setBounds (x + 190, y, 130, 22); }

    void setParam (const juce::String& id, float v) { if (auto* p = proc.apvts.getParameter (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); } }
    void remember() { history.emplace_back (proc.apvts.copyState(), proc.presetName); if (history.size() > 40) history.erase (history.begin()); }
    void restore (const juce::ValueTree& t, const juce::String& n) { auto s = t.createCopy(); s.setProperty ("presetName", n, nullptr); s.setProperty ("uiPage", page, nullptr); proc.loadState (s); }

    // ---- presets ----
    void loadFactory (int i) { auto& l = hb::factoryPresets(); if (i < 0 || i >= (int) l.size()) return; remember(); hb::applyPatch (proc.apvts, l[(size_t) i].values, true); proc.presetName = l[(size_t) i].name; vis.accent = juce::Colour (l[(size_t) i].colour); vis.say (juce::String (l[(size_t) i].category) + "  /  " + l[(size_t) i].name); }
    void stepPreset (int d) { auto& l = hb::factoryPresets(); int cur = 0; for (int i = 0; i < (int) l.size(); ++i) if (proc.presetName == l[(size_t) i].name) cur = i; loadFactory ((cur + d + (int) l.size()) % (int) l.size()); }
    void loadFile (const juce::File& f) { if (auto x = juce::parseXML (f)) { auto t = juce::ValueTree::fromXml (*x); if (t.hasType (proc.apvts.state.getType())) { remember(); restore (t, f.getFileNameWithoutExtension()); vis.say ("Loaded " + f.getFileNameWithoutExtension()); return; } } vis.say ("That file is not a HyperBloom preset"); }
    void presetMenu()
    {
        juce::PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); auto& l = hb::factoryPresets(); juce::String cat; int inCol = 0;
        for (int i = 0; i < (int) l.size(); ++i) { auto& q = l[(size_t) i]; if (cat != q.category) { cat = q.category; if (inCol > 9) { m.addColumnBreak(); inCol = 0; } m.addSectionHeader (cat); ++inCol; } m.addColouredItem (i + 1, q.name, juce::Colour (q.colour).interpolatedWith (juce::Colours::white, 0.45f), true, proc.presetName == q.name); ++inCol; }
        auto files = presetFolder().findChildFiles (juce::File::findFiles, false, "*.hbpreset"); files.sort(); m.addColumnBreak(); m.addSectionHeader ("YOURS"); if (files.isEmpty()) m.addItem (9999, "Nothing saved yet", false); for (int i = 0; i < files.size(); ++i) m.addItem (10000 + i, files[i].getFileNameWithoutExtension());
        m.addSeparator(); m.addItem (9000, "Load from file..."); juce::Component::SafePointer<Content> s (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (name), [s, files] (int r) { if (s == nullptr || r == 0) return; if (r < 1000) s->loadFactory (r - 1); else if (r == 9000) s->openPreset(); else if (r >= 10000) s->loadFile (files[r - 10000]); });
    }
    void openPreset() { chooser = std::make_unique<juce::FileChooser> ("Load preset", presetFolder(), "*.hbpreset"); juce::Component::SafePointer<Content> s (this); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [s] (const juce::FileChooser& c) { if (s != nullptr && c.getResult() != juce::File()) s->loadFile (c.getResult()); }); }
    void savePreset()
    {
        presetFolder().createDirectory(); chooser = std::make_unique<juce::FileChooser> ("Save preset", presetFolder().getChildFile (juce::File::createLegalFileName (proc.presetName) + ".hbpreset"), "*.hbpreset"); juce::Component::SafePointer<Content> s (this);
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [s] (const juce::FileChooser& c) { auto f = c.getResult(); if (s == nullptr || f == juce::File()) return; f = f.withFileExtension ("hbpreset"); auto x = s->proc.apvts.copyState().createXml(); if (x != nullptr && x->writeTo (f)) { s->proc.presetName = f.getFileNameWithoutExtension(); s->vis.say ("Saved " + s->proc.presetName); } else s->vis.say ("Could not save there"); });
    }
    void runPrompt()
    {
        const auto text = prompt.getText().trim(); if (text.isEmpty()) { vis.say ("Type a few words first, like: bouncy chiptune arp"); return; }
        const auto r = hb::promptToPatch (text); if (r.values.isEmpty()) { vis.say ("No words I know in there. Try: pluck, choir, 808, bell, pad, arp, dreamy, glitchy"); return; }
        remember(); hb::applyPatch (proc.apvts, r.values, true); proc.presetName = text.toUpperCase().substring (0, 22).trim(); vis.accent = juce::Colour::fromHSV ((float) (text.hashCode() & 255) / 255.0f, 0.75f, 1.0f, 1.0f); vis.say (r.understood + (r.unknown.isEmpty() ? "" : "    (skipped: " + r.unknown + ")"));
    }

    void tick()
    {
        vis.tick (1.0f / 30.0f); for (auto* k : knobs) if (k->isShowing() || ! isShowing()) k->tick(); keys.tick(); meter.repaint();
        for (int o = 0; o < 2; ++o) { const int t = (int) proc.apvts.getRawParameterValue (o == 0 ? "aType" : "bType")->load(); shapeK[o]->rename (hb::kShapeNames[t]); toneK[o]->rename (hb::kToneNames[t]); }
        if (page == 0) for (auto* v : oscs) v->tick(); if (page == 1) { arpGrid.tick(); glitchGrid.tick(); }
        if ((++frame & 1) == 0) { lfo1v.repaint(); lfo2v.repaint(); if (page == 0) { curve.repaint(); for (auto* e : envs) e->repaint(); } repaint (400, yTabs, 840, 28); }
        if (proc.presetName != shown) { shown = proc.presetName; name.setTexts (shown, shown); } undo.setEnabled (! history.empty());
    }
};

//==============================================================================
HyperBloomEditor::HyperBloomEditor (HyperBloomProcessor& p) : AudioProcessorEditor (&p), proc (p), look (std::make_unique<Look>())
{
    content = std::make_unique<Content> (p); content->setLookAndFeel (look.get()); addAndMakeVisible (*content); tips = std::make_unique<juce::TooltipWindow> (this, 650); tips->setLookAndFeel (look.get());
    setResizable (true, true); setResizeLimits (kW * 6 / 10, kH * 6 / 10, kW * 2, kH * 2); getConstrainer()->setFixedAspectRatio ((double) kW / kH);
    const double s = juce::jlimit (0.6, 2.0, (double) p.apvts.state.getProperty ("uiScale", 0.92)); setSize (juce::roundToInt (kW * s), juce::roundToInt (kH * s)); startTimerHz (30);
}
HyperBloomEditor::~HyperBloomEditor() { stopTimer(); tips->setLookAndFeel (nullptr); content->setLookAndFeel (nullptr); tips.reset(); content.reset(); }
void HyperBloomEditor::refresh() { content->tick(); }
void HyperBloomEditor::showPage (int p) { content->show (p); }
void HyperBloomEditor::resized() { const float s = (float) getWidth() / (float) kW; content->setTransform (juce::AffineTransform::scale (s)); proc.apvts.state.setProperty ("uiScale", s, nullptr); }
