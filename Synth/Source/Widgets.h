#pragma once
#include "../../Source/ui/Theme.h"
#include "Processor.h"

// Same look as HyperCrush, bound to the synth's parameters
namespace ui
{
using APVTS = juce::AudioProcessorValueTreeState;

//==============================================================================
class Knob : public juce::Slider
{
public:
    enum Size { Small, Big };
    Knob (HyperBloomProcessor& p, const juce::String& paramId, const juce::String& shown, juce::Colour c, const juce::String& tip, Size s = Small)
        : proc (p), id (paramId), name (shown), colour (c), size (s), att (p.apvts, paramId, *this)
    {
        setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
        setTooltip (tip); setTitle (shown); setMouseDragSensitivity (190); setPopupMenuEnabled (false);
        if (auto* par = p.apvts.getParameter (paramId)) { setDoubleClickReturnValue (true, par->convertFrom0to1 (par->getDefaultValue())); bipolar = par->getNormalisableRange().start < 0 || paramId == "width"; }
        for (int d = 0; d < hb::kNumDests; ++d) if (paramId == hb::kDests[d].id) dest = d;
    }

    void tick()
    {
        const float m = dest >= 0 && proc.engine.uiVoices.load() > 0 ? proc.engine.uiMod[dest].load (std::memory_order_relaxed) : -1.0f;
        if (std::abs (m - mod) > 0.003f) { mod = m; repaint(); }
        const float target = isMouseOverOrDragging() && isEnabled() ? 1.0f : 0.0f;
        if (std::abs (target - hot) > 0.01f) { hot += (target - hot) * 0.35f; repaint(); }
    }

    void paint (juce::Graphics& g) override
    {
        const float alpha = isEnabled() ? 1.0f : 0.28f;
        auto b = getLocalBounds().toFloat(); const float textH = size == Big ? 18.0f : 15.0f;
        auto text = b.removeFromBottom (textH);
        const float R = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f - 3.0f, cx = b.getCentreX(), cy = b.getCentreY() + R * 0.05f;
        const auto rp = getRotaryParameters(); const float pos = (float) valueToProportionOfLength (getValue()), ang = juce::jmap (pos, rp.startAngleRadians, rp.endAngleRadians);
        const float arcR = R - 1.5f, body = R - (size == Big ? 10.0f : 6.5f), th = size == Big ? 5.0f : 3.4f;
        const juce::PathStrokeType st (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

        juce::Path track; track.addCentredArc (cx, cy, arcR, arcR, 0, rp.startAngleRadians, rp.endAngleRadians, true);
        g.setColour (juce::Colour (0xff261c3e).withMultipliedAlpha (alpha)); g.strokePath (track, st);

        const float from = bipolar ? juce::jmap (0.5f, rp.startAngleRadians, rp.endAngleRadians) : rp.startAngleRadians;
        if (std::abs (ang - from) > 0.01f)
        {
            juce::Path v; v.addCentredArc (cx, cy, arcR, arcR, 0, juce::jmin (from, ang), juce::jmax (from, ang), true);
            g.setColour (colour.withAlpha ((0.10f + 0.12f * hot) * alpha)); g.strokePath (v, juce::PathStrokeType (th * 3.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (colour.withAlpha (0.22f * alpha)); g.strokePath (v, juce::PathStrokeType (th * 1.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setGradientFill ({ colour.withMultipliedAlpha (alpha), cx - R, cy + R, colour.interpolatedWith (juce::Colours::white, 0.45f).withMultipliedAlpha (alpha), cx + R, cy - R, false }); g.strokePath (v, st);
        }

        // chrome bezel + dark glass dome
        juce::Rectangle<float> bz (cx - body, cy - body, body * 2, body * 2);
        g.setColour (juce::Colours::black.withAlpha (0.55f * alpha)); g.fillEllipse (bz.translated (0, 2.5f).expanded (1));
        { juce::Graphics::ScopedSaveState s (g); g.setOpacity (alpha); auto cg = chrome (bz, colour); for (int i = 0; i < cg.getNumColours(); ++i) cg.setColour (i, cg.getColour (i).withMultipliedAlpha (alpha)); g.setGradientFill (cg); g.fillEllipse (bz); }
        auto dome = bz.reduced (size == Big ? 4.0f : 2.6f);
        juce::ColourGradient dg (juce::Colour (0xff3a2b5e).interpolatedWith (colour, 0.22f).withMultipliedAlpha (isEnabled() ? 1.0f : 0.8f), cx, dome.getY(), juce::Colour (0xff0a0714), cx, dome.getBottom(), false);
        g.setGradientFill (dg); g.fillEllipse (dome);
        g.setGradientFill ({ juce::Colours::white.withAlpha (0.34f * alpha), cx, dome.getY(), juce::Colours::white.withAlpha (0.0f), cx, cy, false });
        g.fillEllipse (dome.getX() + dome.getWidth() * 0.16f, dome.getY() + 1.0f, dome.getWidth() * 0.68f, dome.getHeight() * 0.44f);

        const float sn = std::sin (ang), cs = -std::cos (ang), r1 = dome.getWidth() * 0.20f, r2 = dome.getWidth() * 0.44f;
        g.setColour (colour.withAlpha (0.45f * alpha)); g.drawLine (cx + sn * r1, cy + cs * r1, cx + sn * r2, cy + cs * r2, th * 1.7f);
        g.setColour (juce::Colours::white.withAlpha (alpha)); g.drawLine (cx + sn * r1, cy + cs * r1, cx + sn * r2, cy + cs * r2, th * 0.62f);

        if (mod >= 0 && isEnabled())
        {
            const float ma = juce::jmap (mod, rp.startAngleRadians, rp.endAngleRadians);
            juce::Path m; m.addCentredArc (cx, cy, arcR, arcR, 0, juce::jmin (ang, ma), juce::jmax (ang, ma), true);
            g.setColour (lime.withAlpha (0.55f)); g.strokePath (m, juce::PathStrokeType (1.6f));
            const float mx = cx + std::sin (ma) * arcR, my = cy - std::cos (ma) * arcR;
            g.setColour (lime.withAlpha (0.35f)); g.fillEllipse (mx - 5, my - 5, 10, 10); g.setColour (lime); g.fillEllipse (mx - 2.6f, my - 2.6f, 5.2f, 5.2f);
        }

        const bool showVal = isMouseOverOrDragging() && isEnabled();
        g.setFont (size == Big ? display (12.0f) : label (12.5f)); g.setColour ((showVal ? colour.interpolatedWith (juce::Colours::white, 0.4f) : ink).withMultipliedAlpha (alpha));
        g.drawFittedText (showVal ? valueText() : name, text.toNearestInt(), juce::Justification::centred, 1, 0.7f);
    }

    juce::String valueText() const
    {
        auto* p = proc.apvts.getParameter (id); if (p == nullptr) return {};
        return p->getCurrentValueAsText();
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! isEnabled()) return;
        if (e.mods.isPopupMenu()) { showMenu(); return; }
        juce::Slider::mouseDown (e);
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) juce::Slider::mouseDrag (e); }

    void rename (const juce::String& n) { if (n != name) { name = n; setTitle (n); repaint(); } }

private:
    void showMenu()
    {
        juce::PopupMenu m; m.setLookAndFeel (&getLookAndFeel());
        m.addItem (1, "Reset"); m.addItem (2, "Type a value...");
        if (dest >= 0)
        {
            m.addSectionHeader ("MODULATE WITH");
            for (int s = 1; s < hb::kNumSources; ++s) m.addItem (10 + s, hb::kSources[s]);
            bool any = false; for (int i = 0; i < hb::kNumSlots; ++i) any |= slotTargets (i);
            m.addItem (20, "Remove modulation", any);
        }
        juce::Component::SafePointer<Knob> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe] (int r) { if (safe != nullptr && r > 0) safe->menu (r); });
    }
    bool slotTargets (int i) const { return proc.apvts.getRawParameterValue (hb::modId (i, "Src"))->load() > 0.5f && (int) proc.apvts.getRawParameterValue (hb::modId (i, "Dst"))->load() == dest; }
    void setP (const juce::String& pid, float v) { if (auto* p = proc.apvts.getParameter (pid)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); } }
    void menu (int r)
    {
        if (r == 1) setP (id, (float) getDoubleClickReturnValue());
        else if (r == 2)
        {
            entry = std::make_unique<juce::TextEditor>(); entry->setFont (label (13)); entry->setJustification (juce::Justification::centred); entry->setColour (juce::TextEditor::backgroundColourId, bg0); entry->setText (juce::String (getValue(), 2));
            entry->setBounds (getLocalBounds().removeFromBottom (20)); addAndMakeVisible (*entry); entry->selectAll(); entry->grabKeyboardFocus();
            entry->onReturnKey = [this] { setP (id, juce::jlimit ((float) getMinimum(), (float) getMaximum(), entry->getText().getFloatValue())); closeEntry(); };
            entry->onEscapeKey = entry->onFocusLost = [this] { closeEntry(); };
        }
        else if (r == 20) { for (int i = 0; i < hb::kNumSlots; ++i) if (slotTargets (i)) { setP (hb::modId (i, "Src"), 0); setP (hb::modId (i, "Amt"), 0); } }
        else
            for (int i = 0; i < hb::kNumSlots; ++i)
                if (proc.apvts.getRawParameterValue (hb::modId (i, "Src"))->load() < 0.5f)
                { setP (hb::modId (i, "Dst"), (float) dest); setP (hb::modId (i, "Amt"), 0.3f); setP (hb::modId (i, "Src"), (float) (r - 10)); break; }
    }
    void closeEntry() { juce::Component::SafePointer<Knob> s (this); juce::MessageManager::callAsync ([s] { if (s != nullptr) s->entry.reset(); }); }

    HyperBloomProcessor& proc; juce::String id, name; juce::Colour colour; Size size; int dest = -1; float mod = -1, hot = 0; bool bipolar = false;
    std::unique_ptr<juce::TextEditor> entry; APVTS::SliderAttachment att;
};


//==============================================================================
class Combo : public juce::ComboBox
{
public:
    Combo (HyperBloomProcessor& p, const juce::String& id, juce::Colour c, const juce::String& tip = {})
    {
        if (auto* ch = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (id))) addItemList (ch->choices, 1);
        setColour (juce::ComboBox::outlineColourId, c); setTooltip (tip); setTitle (id); setJustificationType (juce::Justification::centred);
        att = std::make_unique<APVTS::ComboBoxAttachment> (p.apvts, id, *this);
    }
private: std::unique_ptr<APVTS::ComboBoxAttachment> att;
};

//==============================================================================
class Pill : public juce::Button
{
public:
    Pill (const juce::String& off, const juce::String& on, juce::Colour c) : juce::Button (off), offT (off), onT (on), colour (c) {}
    void bind (HyperBloomProcessor& p, const juce::String& id) { setClickingTogglesState (true); att = std::make_unique<APVTS::ButtonAttachment> (p.apvts, id, *this); }
    void setTexts (const juce::String& a, const juce::String& b) { offT = a; onT = b; repaint(); }
    bool solid = false;
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        const float al = isEnabled() ? 1.0f : 0.3f; const bool lit = getToggleState() || solid;
        auto r = getLocalBounds().toFloat().reduced (1.0f); if (down) r = r.reduced (0.8f); const float rad = r.getHeight() * 0.5f;
        if (lit)
        {
            g.setColour (colour.withAlpha (0.25f * al)); g.fillRoundedRectangle (r.expanded (1), rad + 1);
            g.setGradientFill ({ colour.interpolatedWith (juce::Colours::white, over ? 0.45f : 0.28f).withMultipliedAlpha (al), 0, r.getY(), colour.darker (0.25f).withMultipliedAlpha (al), 0, r.getBottom(), false }); g.fillRoundedRectangle (r, rad);
            g.setColour (juce::Colours::white.withAlpha (0.45f * al)); g.fillRoundedRectangle (r.reduced (rad * 0.6f, 1.5f).withHeight (r.getHeight() * 0.32f), rad * 0.3f);
        }
        else { g.setColour (juce::Colour (over ? 0xff221738 : 0xff120c20)); g.fillRoundedRectangle (r, rad); g.setColour (colour.withAlpha ((over ? 0.9f : 0.4f) * al)); g.drawRoundedRectangle (r, rad, 1.0f); }
        g.setFont (label (juce::jmin (13.0f, r.getHeight() * 0.68f))); g.setColour ((lit ? juce::Colour (0xff0b0616) : ink).withMultipliedAlpha (al));
        g.drawFittedText (getToggleState() ? onT : offT, getLocalBounds().reduced (4, 0), juce::Justification::centred, 1, 0.7f);
    }
private: juce::String offT, onT; juce::Colour colour; std::unique_ptr<APVTS::ButtonAttachment> att;
};

//==============================================================================
// Centre-zero amount bar for mod slots
class AmountBar : public juce::Slider
{
public:
    AmountBar (HyperBloomProcessor& p, const juce::String& id) : att (p.apvts, id, *this)
    { setSliderStyle (juce::Slider::LinearHorizontal); setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0); setDoubleClickReturnValue (true, 0.0); setTitle ("Modulation amount"); setSliderSnapsToMousePosition (false); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f, 2.0f); const float v = (float) getValue(), cx = r.getCentreX();
        g.setColour (juce::Colour (0xff0a0714)); g.fillRoundedRectangle (r, 5);
        const float x = cx + v * (r.getWidth() * 0.5f - 2);
        if (std::abs (v) > 0.004f) { g.setGradientFill ({ lime.withAlpha (0.25f), cx, 0, lime.withAlpha (0.9f), x, 0, false }); g.fillRoundedRectangle (juce::Rectangle<float>::leftTopRightBottom (juce::jmin (cx, x), r.getY() + 2, juce::jmax (cx, x), r.getBottom() - 2), 3); }
        g.setColour (line); g.drawRoundedRectangle (r, 5, 1); g.fillRect (cx - 0.5f, r.getY() + 2, 1.0f, r.getHeight() - 4);
        if (std::abs (v) > 0.004f || isMouseOverOrDragging()) { g.setColour (juce::Colours::white); g.setFont (label (10.5f)); g.drawText (juce::String (juce::roundToInt (v * 100)), r, juce::Justification::centred); }
    }
private: APVTS::SliderAttachment att;
};

//==============================================================================
class LfoView : public juce::Component
{
public:
    LfoView (HyperBloomProcessor& p, int which, juce::Colour c) : proc (p), idx (which), colour (c) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f); g.setColour (juce::Colour (0xff0a0714)); g.fillRoundedRectangle (r, 6); g.setColour (line); g.drawRoundedRectangle (r, 6, 1); r = r.reduced (4);
        const auto s = "lfo" + juce::String (idx + 1); const int shape = (int) proc.apvts.getRawParameterValue (s + "Shape")->load(); const float per = hb::kLfoBeats[(int) proc.apvts.getRawParameterValue (s + "Rate")->load()];
        const double now = proc.uiBeats.load() / per / 2.0, cyc = std::floor (now) * 2.0; juce::Path p;
        for (int i = 0; i <= 70; ++i) { const float t = (float) i / 70.0f, y = r.getCentreY() - hb::lfoValue (shape, (cyc + juce::jmin (1.9999, t * 2.0)) * per, per, 101 + idx) * r.getHeight() * 0.46f, x = r.getX() + t * r.getWidth(); i == 0 ? p.startNewSubPath (x, y) : p.lineTo (x, y); }
        g.setColour (colour.withAlpha (0.2f)); g.strokePath (p, juce::PathStrokeType (4)); g.setColour (colour); g.strokePath (p, juce::PathStrokeType (1.4f));
        const float t = (float) (now - std::floor (now)); g.setColour (juce::Colours::white); g.fillEllipse (juce::Rectangle<float> (5, 5).withCentre ({ r.getX() + t * r.getWidth(), r.getCentreY() - hb::lfoValue (shape, proc.uiBeats.load(), per, 101 + idx) * r.getHeight() * 0.46f }));
    }
private: HyperBloomProcessor& proc; int idx; juce::Colour colour;
};

//==============================================================================
// Draws one oscillator's actual output by running it
class OscView : public juce::Component
{
public:
    OscView (HyperBloomProcessor& p, int which, juce::Colour c) : proc (p), idx (which), colour (c) { setInterceptsMouseClicks (false, false); osc.prepare (96000, 3); }
    void tick()
    {
        const juce::String p (idx == 0 ? "a" : "b"); auto v = [&] (const char* s) { return proc.apvts.getRawParameterValue (p + s)->load(); };
        auto live = [&] (int d) { const float m = proc.engine.uiVoices.load() > 0 ? proc.engine.uiMod[d].load() : -1.0f; auto* q = proc.apvts.getParameter (hb::kDests[d].id); return q->convertFrom0to1 (m >= 0 ? m : q->getValue()); };
        hb::Patch::Osc o {}; o.type = v ("Type"); o.uni = 1; const float sh = live (idx == 0 ? hb::dAShape : hb::dBShape), to = live (idx == 0 ? hb::dATone : hb::dBTone), key = o.type * 100 + sh * 10 + to; const bool on = v ("Level") > 0.001f;
        if (std::abs (key - last) < 0.004f && on == lit) return; last = key; lit = on;
        osc.start(); osc.rng.s = 99; for (float& q : osc.ph) q = 0; osc.pwm = 0.1f; float l[64], r[64]; const float hz = o.type == hb::oVox || o.type == hb::oPluck ? 200.0f : 96000.0f / 960.0f; const int warm = o.type == hb::oVox ? 40 : o.type == hb::oPluck ? 12 : 0; float pk = 0.05f;
        for (int b = -warm; b < 30; ++b) { std::fill (l, l + 64, 0.0f); std::fill (r, r + 64, 0.0f); osc.render (o, sh, to, 0, 1, hz, l, r, 64); if (b >= 0) for (int i = 0; i < 64; ++i) { wave[(size_t) (b * 64 + i)] = l[i]; pk = juce::jmax (pk, std::abs (l[i])); } }
        for (auto& w : wave) w /= pk; repaint();
    }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f); g.setColour (juce::Colour (0xff0a0714)); g.fillRoundedRectangle (r, 7); g.setColour (line); g.drawRoundedRectangle (r, 7, 1); r = r.reduced (5, 6); const float al = lit ? 1.0f : 0.3f; juce::Path p;
        for (int i = 0; i < 1920; i += 4) { const float x = r.getX() + r.getWidth() * (float) i / 1919.0f, y = r.getCentreY() - wave[(size_t) i] * r.getHeight() * 0.48f; i == 0 ? p.startNewSubPath (x, y) : p.lineTo (x, y); }
        g.setColour (colour.withAlpha (0.2f * al)); g.strokePath (p, juce::PathStrokeType (5)); g.setColour (colour.interpolatedWith (juce::Colours::white, 0.3f).withMultipliedAlpha (al)); g.strokePath (p, juce::PathStrokeType (1.6f));
    }
private: HyperBloomProcessor& proc; int idx; juce::Colour colour; hb::Oscillator osc; std::array<float, 1920> wave {}; float last = -1; bool lit = true;
};

//==============================================================================
class EnvView : public juce::Component
{
public:
    EnvView (HyperBloomProcessor& p, juce::String prefix, juce::Colour c) : proc (p), pre (std::move (prefix)), colour (c) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f); g.setColour (juce::Colour (0xff0a0714)); g.fillRoundedRectangle (r, 7); g.setColour (line); g.drawRoundedRectangle (r, 7, 1); r = r.reduced (5, 5);
        auto n = [&] (const char* s) { return proc.apvts.getParameter (pre + s)->getValue(); }; const float a = 0.02f + n ("A") * 0.26f, d = 0.03f + n ("D") * 0.28f, s = n ("S"), rel = 0.03f + n ("R") * 0.28f, hold = 1 - 0.85f; const float tot = a + d + hold + rel; juce::Path p;
        auto pt = [&] (float x, float y) { return juce::Point<float> (r.getX() + r.getWidth() * x / tot, r.getBottom() - y * r.getHeight()); };
        p.startNewSubPath (pt (0, 0)); p.quadraticTo (pt (a * 0.4f, 0.75f), pt (a, 1)); p.quadraticTo (pt (a + d * 0.25f, s + (1 - s) * 0.12f), pt (a + d, s)); p.lineTo (pt (a + d + hold, s)); p.quadraticTo (pt (a + d + hold + rel * 0.25f, s * 0.12f), pt (tot, 0));
        auto f = p; f.closeSubPath(); g.setGradientFill ({ colour.withAlpha (0.45f), 0, r.getY(), colour.withAlpha (0.03f), 0, r.getBottom(), false }); g.fillPath (f); g.setColour (colour.interpolatedWith (juce::Colours::white, 0.3f)); g.strokePath (p, juce::PathStrokeType (1.7f));
    }
private: HyperBloomProcessor& proc; juce::String pre; juce::Colour colour;
};

//==============================================================================
class FilterView : public juce::Component
{
public:
    explicit FilterView (HyperBloomProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f); g.setColour (juce::Colour (0xff0a0714)); g.fillRoundedRectangle (r, 7); g.setColour (line); g.drawRoundedRectangle (r, 7, 1); r = r.reduced (3);
        auto live = [&] (int d) { const float m = proc.engine.uiVoices.load() > 0 ? proc.engine.uiMod[d].load() : -1.0f; auto* q = proc.apvts.getParameter (hb::kDests[d].id); return q->convertFrom0to1 (m >= 0 ? m : q->getValue()); };
        const float fc = live (hb::dCut), k = 2.0f - 1.94f * std::pow (live (hb::dReso), 0.6f); const int type = (int) proc.apvts.getRawParameterValue ("fType")->load(); juce::Path p;
        for (int i = 0; i <= 110; ++i)
        {
            const float f = 20.0f * std::pow (1000.0f, (float) i / 110.0f), x = f / fc, den = std::sqrt ((1 - x * x) * (1 - x * x) + k * k * x * x); float m = type == 2 ? juce::jmax (k, 0.35f) * x / den : type == 3 ? x * x / den : 1 / den; if (type == 0) m /= std::sqrt ((1 - x * x) * (1 - x * x) + 2.25f * x * x);
            const float y = r.getY() + r.getHeight() * juce::jlimit (0.0f, 1.0f, (20.0f - hc::gainToDb (m)) / 56.0f), px = r.getX() + r.getWidth() * (float) i / 110.0f; i == 0 ? p.startNewSubPath (px, y) : p.lineTo (px, y);
        }
        auto fill = p; fill.lineTo (r.getBottomRight()); fill.lineTo (r.getBottomLeft()); fill.closeSubPath(); g.setGradientFill ({ violet.withAlpha (0.55f), 0, r.getY(), violet.withAlpha (0.04f), 0, r.getBottom(), false }); g.fillPath (fill); g.setColour (violet.interpolatedWith (juce::Colours::white, 0.35f)); g.strokePath (p, juce::PathStrokeType (1.6f));
    }
private: HyperBloomProcessor& proc;
};

//==============================================================================
class Meter : public juce::Component
{
public:
    explicit Meter (HyperBloomProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat(); const float w = (b.getWidth() - 3) * 0.5f;
        for (int c = 0; c < 2; ++c)
        {
            auto r = juce::Rectangle<float> (b.getX() + (float) c * (w + 3), b.getY(), w, b.getHeight()); g.setColour (juce::Colour (0xff0a0714)); g.fillRoundedRectangle (r, 2);
            const float v = juce::jlimit (0.0f, 1.0f, (hc::gainToDb (proc.peak[c].load()) + 48.0f) / 48.0f); shown[c] = juce::jmax (v, shown[c] * 0.92f);
            juce::ColourGradient cg (cyan, 0, r.getBottom(), pink, 0, r.getY(), false); cg.addColour (0.6, violet); g.setGradientFill (cg);
            const int seg = 22; const float h = r.getHeight() / (float) seg; for (int i = 0; i < seg; ++i) if ((float) i < shown[c] * (float) seg) g.fillRect (r.getX(), r.getBottom() - (float) (i + 1) * h + 1, w, h - 1.4f);
        }
        const float gr = proc.engine.uiGr.load(); if (gr > 0.01f) { g.setColour (peach.withAlpha (juce::jmin (1.0f, 0.4f + gr * 2))); g.fillRect (b.removeFromTop (2)); }
    }
private: HyperBloomProcessor& proc; float shown[2] = {};
};

//==============================================================================
inline juce::Colour actionColour (int a)
{
    static const juce::Colour c[] = { line, pink, juce::Colour (0xffff66c4), cyan, violet, lime, blue, peach, juce::Colour (0xff8a83a3) };
    return c[juce::jlimit (0, 8, a)];
}

inline void actionIcon (juce::Graphics& g, int a, juce::Rectangle<float> r, juce::Colour c)
{
    g.setColour (c); const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight(), cx = r.getCentreX(), cy = r.getCentreY(); juce::Path p;
    switch (a)
    {
        case 1: for (int i = 0; i < 2; ++i) g.fillRoundedRectangle (x + (float) i * w * 0.55f, y, w * 0.42f, h, 2); break;
        case 2: for (int i = 0; i < 4; ++i) g.fillRoundedRectangle (x + (float) i * w * 0.27f, y + h * 0.1f * (float) i, w * 0.18f, h * (1.0f - 0.1f * (float) i), 1.5f); break;
        case 3: for (int i = 0; i < 2; ++i) p.addTriangle (x + (float) i * w * 0.5f, cy, x + (float) i * w * 0.5f + w * 0.5f, y, x + (float) i * w * 0.5f + w * 0.5f, y + h); g.fillPath (p); break;
        case 4: p.startNewSubPath (x, y); p.quadraticTo (x + w * 0.7f, y + h * 0.05f, x + w, y + h); g.strokePath (p, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.fillEllipse (x + w - 3, y + h - 3, 6, 6); break;
        case 5: p.addTriangle (cx, y, x + w, cy, x, cy); p.addTriangle (cx, cy, x + w, y + h, x, y + h); g.fillPath (p); break;
        case 6: p.addTriangle (x, y, x + w, y, cx, cy); p.addTriangle (x, cy, x + w, cy, cx, y + h); g.fillPath (p); break;
        case 7: { static constexpr float k[8] = { .35f, .7f, 1, .55f, .8f, .3f, .6f, .9f }; for (int i = 0; i < 5; ++i) g.fillRect (x + (float) i * w * 0.2f, y + h * (1 - k[i]), w * 0.17f, h * k[i]); break; }
        case 8: g.drawLine (x, y, x + w, y + h, 2.4f); g.drawLine (x + w, y, x, y + h, 2.4f); break;
        default: break;
    }
}

inline juce::Colour stepColour (int a) { static const juce::Colour c[] = { cyan, line, pink, lime, peach, violet }; return c[juce::jlimit (0, 5, a)]; }
inline void stepIcon (juce::Graphics& g, int a, juce::Rectangle<float> r, juce::Colour c)
{
    g.setColour (c); const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight(), cx = r.getCentreX(), cy = r.getCentreY(); juce::Path p;
    switch (a)
    {
        case 0: g.fillEllipse (r.reduced (w * 0.2f)); break;
        case 1: g.drawLine (x + w * 0.2f, cy, x + w * 0.8f, cy, 2.0f); break;
        case 2: g.fillPath (sparkle (cx, cy, w * 0.62f, 0.22f)); break;
        case 3: p.addTriangle (cx, y, x + w, cy, x, cy); p.addTriangle (cx, cy, x + w, y + h, x, y + h); g.fillPath (p); break;
        case 4: for (int i = 0; i < 3; ++i) g.fillRoundedRectangle (x + (float) i * w * 0.36f, y + h * 0.1f, w * 0.24f, h * 0.8f, 1.5f); break;
        default: g.fillRoundedRectangle (x - w * 0.2f, cy - 2.5f, w * 1.4f, 5, 2.5f); break;
    }
}

// 16 paintable steps. Used for both the arp pattern and the glitch pattern.
class StepGrid : public juce::Component, public juce::SettableTooltipClient
{
public:
    StepGrid (HyperBloomProcessor& p, bool isArp) : proc (p), arp (isArp), blank (isArp ? -1 : 0), brush (isArp ? 2 : 1)
    { for (int i = 0; i < 16; ++i) par[i] = p.apvts.getParameter (arp ? hb::arpStepId (i) : hb::stepId (i)); setTooltip ("Pick a brush, then click or drag across the steps. Right-click resets a step."); setTitle (arp ? "Arp steps" : "Glitch steps"); }
    void tick()
    {
        const bool on = lit(); const int s = ! on ? -1 : arp ? proc.engine.uiArp.load() : proc.engine.seq.uiStep.load(); juce::uint32 h = on ? 1u : 0u; for (int i = 0; i < 16; ++i) h = h * 31u + (juce::uint32) val (i);
        if (s != step || h != hash) { step = s; hash = h; repaint(); }
    }
    void paint (juce::Graphics& g) override
    {
        const float al = lit() ? 1.0f : 0.4f;
        for (int i = 0; i < 16; ++i)
        {
            auto r = cell (i); const int a = val (i); const auto c = arp ? stepColour (a) : actionColour (a); const bool filled = arp ? a != 1 : a > 0;
            if (filled)
            {
                g.setColour (c.withAlpha (0.18f * al)); g.fillRoundedRectangle (r.expanded (2), 9);
                g.setGradientFill ({ c.interpolatedWith (juce::Colours::white, 0.35f).withMultipliedAlpha (al), 0, r.getY(), c.darker (0.45f).withMultipliedAlpha (al), 0, r.getBottom(), false }); g.fillRoundedRectangle (r, 7);
                g.setColour (juce::Colours::white.withAlpha (0.38f * al)); g.fillRoundedRectangle (r.reduced (4, 3).withHeight (r.getHeight() * 0.24f), 4);
                const auto ic = juce::Rectangle<float> (17, 17).withCentre (r.getCentre().translated (0, 3)); const auto dark = juce::Colour (0xff0b0616).withAlpha (al); if (arp) stepIcon (g, a, ic, dark); else actionIcon (g, a, ic, dark);
            }
            else { g.setColour (juce::Colour ((i / 4) % 2 == 0 ? 0xff1b1230 : 0xff130c23)); g.fillRoundedRectangle (r, 7); g.setColour (line.withAlpha (0.8f)); g.drawRoundedRectangle (r.reduced (0.5f), 7, 1); if (i % 4 == 0) { g.setColour (dim.withAlpha (0.5f)); g.fillPath (sparkle (r.getCentreX(), r.getCentreY(), 4)); } }
            if (i == step) { g.setColour (juce::Colours::white); g.drawRoundedRectangle (r.reduced (0.5f), 7, 2.0f); g.fillRoundedRectangle (r.getX() + 6, r.getBottom() + 3, r.getWidth() - 12, 2.5f, 1.2f); }
        }
    }
    void mouseDown (const juce::MouseEvent& e) override { const int i = at (e.position); if (i < 0) return; paintVal = e.mods.isPopupMenu() || val (i) == brush ? 0 : brush; set (i); }
    void mouseDrag (const juce::MouseEvent& e) override { if (const int i = at (e.position); i >= 0) set (i); }
    std::function<void()> onPaint; HyperBloomProcessor& proc; const bool arp; int blank, brush;
private:
    bool lit() const { return proc.apvts.getRawParameterValue (arp ? "arpOn" : "glitchOn")->load() > 0.5f; }
    int val (int i) const { return juce::roundToInt (par[i]->convertFrom0to1 (par[i]->getValue())); }
    void set (int i) { if (val (i) == paintVal) return; par[i]->beginChangeGesture(); par[i]->setValueNotifyingHost (par[i]->convertTo0to1 ((float) paintVal)); par[i]->endChangeGesture(); if (onPaint) onPaint(); repaint(); }
    juce::Rectangle<float> cell (int i) const { const float gap = 5, grp = 7, w = ((float) getWidth() - 15 * gap - 3 * grp - 6) / 16.0f; return { 3 + (float) i * (w + gap) + (float) (i / 4) * grp, 3, w, (float) getHeight() - 11 }; }
    int at (juce::Point<float> p) const { for (int i = 0; i < 16; ++i) if (cell (i).expanded (3, 20).contains (p)) return i; return -1; }
    juce::RangedAudioParameter* par[16]; int step = -1, paintVal = 1; juce::uint32 hash = 0;
};

class BrushPalette : public juce::Component
{
public:
    explicit BrushPalette (StepGrid& g) : grid (g), first (g.arp ? 0 : 1), count (g.arp ? 6 : 8) { setTitle ("Step brush"); }
    void paint (juce::Graphics& g) override
    {
        for (int i = 0; i < count; ++i)
        {
            const int a = i + first; auto r = cell (i); auto c = grid.arp ? stepColour (a) : actionColour (a); if (grid.arp && a == 1) c = dim; const bool sel = grid.brush == a;
            g.setColour (sel ? c.withAlpha (0.32f) : juce::Colour (0xff120c20)); g.fillRoundedRectangle (r, 7); g.setColour (c.withAlpha (sel ? 1.0f : 0.35f)); g.drawRoundedRectangle (r.reduced (0.5f), 7, sel ? 1.8f : 1.0f);
            const auto ic = juce::Rectangle<float> (12, 11).withCentre ({ r.getX() + 14, r.getCentreY() }); if (grid.arp) stepIcon (g, a, ic, c); else actionIcon (g, a, ic, c);
            g.setFont (label (11.0f)); g.setColour (ink); g.drawFittedText (grid.arp ? hb::kStepTypes[a] : hb::kActions[a], r.withTrimmedLeft (25).withTrimmedRight (2).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
        }
    }
    void mouseDown (const juce::MouseEvent& e) override { for (int i = 0; i < count; ++i) if (cell (i).contains (e.position)) { grid.brush = i + first; repaint(); } }
private:
    juce::Rectangle<float> cell (int i) const { const int cols = count / 2; const float w = ((float) getWidth() - 4 * (float) (cols - 1)) / (float) cols, h = ((float) getHeight() - 4) / 2.0f; return { (float) (i % cols) * (w + 4), (float) (i / cols) * (h + 4), w, h }; }
    StepGrid& grid; int first, count;
};

//==============================================================================
// On-screen keys. Lights up everything that is sounding, including arp and chord notes.
class Keys : public juce::Component
{
public:
    explicit Keys (HyperBloomProcessor& p) : proc (p) { setTitle ("Keyboard"); }
    void tick() { juce::uint32 h = 0; for (int i = 0; i < 4; ++i) { bits[i] = proc.engine.uiKeys[i].load(); h = h * 16777619u ^ bits[i]; } if (h != hash) { hash = h; repaint(); } }
    void paint (juce::Graphics& g) override
    {
        for (int pass = 0; pass < 2; ++pass)
            for (int n = lo; n <= hi; ++n)
            {
                const bool blk = black (n); if (blk != (pass == 1)) continue; auto r = key (n); const bool on = ((bits[n >> 5] >> (n & 31)) & 1u) != 0; const auto c = pink.interpolatedWith (cyan, (float) (n - lo) / (float) (hi - lo));
                juce::Path p; p.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(), 4, 4, false, false, true, true);
                if (on) { g.setColour (c.withAlpha (0.3f)); g.fillRect (r.expanded (2, 0)); g.setGradientFill ({ c.darker (0.2f), 0, r.getY(), c.interpolatedWith (juce::Colours::white, 0.12f), 0, r.getBottom(), false }); }
                else if (blk) g.setGradientFill ({ juce::Colour (0xff2a1d45), 0, r.getY(), juce::Colour (0xff0a0714), 0, r.getBottom(), false }); else g.setGradientFill ({ juce::Colour (0xffb9aede), 0, r.getY(), juce::Colour (0xfff4efff), 0, r.getBottom(), false });
                g.fillPath (p); g.setColour (juce::Colour (0xff07060f).withAlpha (0.8f)); g.strokePath (p, juce::PathStrokeType (1));
                if (n % 12 == 0) { g.setColour (juce::Colour (0xff4a3b70)); g.setFont (label (10)); g.drawText ("C" + juce::String (n / 12 - 2), r.withTop (r.getBottom() - 14), juce::Justification::centred); }
            }
    }
    void mouseDown (const juce::MouseEvent& e) override { play (e); }
    void mouseDrag (const juce::MouseEvent& e) override { play (e); }
    void mouseUp (const juce::MouseEvent&) override { stop(); }
    ~Keys() override { stop(); }
private:
    static constexpr int lo = 24, hi = 96; static bool black (int n) { return ((0b010101001010 >> (n % 12)) & 1) != 0; }
    static int white (int n) { static constexpr int w[12] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 }; return (n / 12) * 7 + w[n % 12]; }
    juce::Rectangle<float> key (int n) const { const float w = (float) getWidth() / (float) (white (hi) - white (lo) + 1), x = (float) (white (n) - white (lo)) * w, h = (float) getHeight(); return black (n) ? juce::Rectangle<float> (x + w * 0.68f, 0, w * 0.64f, h * 0.60f) : juce::Rectangle<float> (x, 0, w, h); }
    void play (const juce::MouseEvent& e)
    {
        int n = -1; for (int k = lo; k <= hi; ++k) if (black (k) && key (k).contains (e.position)) n = k; if (n < 0) for (int k = lo; k <= hi; ++k) if (! black (k) && key (k).contains (e.position)) n = k;
        if (n == cur) return; stop(); cur = n; if (n >= 0) proc.keyboard.noteOn (1, n, juce::jlimit (0.3f, 1.0f, 0.35f + 0.75f * e.position.y / key (n).getHeight()));
    }
    void stop() { if (cur >= 0) proc.keyboard.noteOff (1, cur, 0); cur = -1; }
    HyperBloomProcessor& proc; juce::uint32 bits[4] = {}, hash = 0; int cur = -1;
};
} // namespace ui
