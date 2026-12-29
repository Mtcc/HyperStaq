#pragma once
#include "Theme.h"
#include "../PluginProcessor.h"

namespace ui
{
using APVTS = juce::AudioProcessorValueTreeState;

//==============================================================================
class Knob : public juce::Slider
{
public:
    enum Size { Small, Big };
    Knob (HyperCrushProcessor& p, const juce::String& paramId, const juce::String& shown, juce::Colour c, const juce::String& tip, Size s = Small)
        : proc (p), id (paramId), name (shown), colour (c), size (s), att (p.apvts, paramId, *this)
    {
        setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
        setTooltip (tip); setTitle (shown); setMouseDragSensitivity (190); setPopupMenuEnabled (false);
        if (auto* par = p.apvts.getParameter (paramId)) { setDoubleClickReturnValue (true, par->convertFrom0to1 (par->getDefaultValue())); bipolar = par->getNormalisableRange().start < 0 || paramId == "width"; }
        for (int d = 0; d < hc::kNumDests; ++d) if (paramId == hc::kDests[d].id) dest = d;
    }

    void tick()
    {
        const float m = dest >= 0 && proc.apvts.getRawParameterValue ("engine")->load() > 0.5f ? proc.hd.uiMod[dest].load (std::memory_order_relaxed) : -1.0f;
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
        const float v = (float) getValue();
        if (id == "hpfCutoff" || id == "lpfCutoff") return v >= 1000 ? juce::String (v / 1000.0f, v < 10000 ? 2 : 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
        if (id == "bitDepth") return juce::String (v, 1) + " bit";
        if (id == "downsample") return "/" + juce::String (v, 1);
        if (id == "drive") return juce::String (v, 1) + " dB";
        if (id == "filterReso") return "Q " + juce::String (v, 2);
        if (id == "stutterDepth" || id == "dryWet" || id.startsWith ("macro")) return juce::String (juce::roundToInt (v * 100)) + "%";
        return p->getCurrentValueAsText();
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! isEnabled()) return;
        if (e.mods.isPopupMenu()) { showMenu(); return; }
        juce::Slider::mouseDown (e);
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) juce::Slider::mouseDrag (e); }

private:
    void showMenu()
    {
        juce::PopupMenu m; m.setLookAndFeel (&getLookAndFeel());
        m.addItem (1, "Reset"); m.addItem (2, "Type a value...");
        if (dest >= 0)
        {
            m.addSectionHeader ("MODULATE WITH");
            for (int s = 1; s < hc::kNumSources; ++s) m.addItem (10 + s, hc::kSources[s]);
            bool any = false; for (int i = 0; i < hc::kNumSlots; ++i) any |= slotTargets (i);
            m.addItem (20, "Remove modulation", any);
        }
        juce::Component::SafePointer<Knob> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe] (int r) { if (safe != nullptr && r > 0) safe->menu (r); });
    }
    bool slotTargets (int i) const { return proc.apvts.getRawParameterValue (hc::modId (i, "Src"))->load() > 0.5f && (int) proc.apvts.getRawParameterValue (hc::modId (i, "Dst"))->load() == dest; }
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
        else if (r == 20) { for (int i = 0; i < hc::kNumSlots; ++i) if (slotTargets (i)) { setP (hc::modId (i, "Src"), 0); setP (hc::modId (i, "Amt"), 0); } }
        else
            for (int i = 0; i < hc::kNumSlots; ++i)
                if (proc.apvts.getRawParameterValue (hc::modId (i, "Src"))->load() < 0.5f)
                { setP (hc::modId (i, "Dst"), (float) dest); setP (hc::modId (i, "Amt"), 0.3f); setP (hc::modId (i, "Src"), (float) (r - 10)); break; }
    }
    void closeEntry() { juce::Component::SafePointer<Knob> s (this); juce::MessageManager::callAsync ([s] { if (s != nullptr) s->entry.reset(); }); }

    HyperCrushProcessor& proc; juce::String id, name; juce::Colour colour; Size size; int dest = -1; float mod = -1, hot = 0; bool bipolar = false;
    std::unique_ptr<juce::TextEditor> entry; APVTS::SliderAttachment att;
};


//==============================================================================
class Combo : public juce::ComboBox
{
public:
    Combo (HyperCrushProcessor& p, const juce::String& id, juce::Colour c, const juce::String& tip = {})
    {
        if (auto* ch = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (id))) addItemList (ch->choices, 1); else if (id == "stutterRate") addItemList (hc::kGateRates, 1);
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
    void bind (HyperCrushProcessor& p, const juce::String& id) { setClickingTogglesState (true); att = std::make_unique<APVTS::ButtonAttachment> (p.apvts, id, *this); }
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
    AmountBar (HyperCrushProcessor& p, const juce::String& id) : att (p.apvts, id, *this)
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
// Live scrolling view of one LFO
class LfoView : public juce::Component
{
public:
    LfoView (HyperCrushProcessor& p, int which, juce::Colour c) : proc (p), idx (which), colour (c) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f); g.setColour (juce::Colour (0xff0a0714)); g.fillRoundedRectangle (r, 6); g.setColour (line); g.drawRoundedRectangle (r, 6, 1);
        const auto s = "lfo" + juce::String (idx + 1); const int shape = (int) proc.apvts.getRawParameterValue (s + "Shape")->load(), rate = (int) proc.apvts.getRawParameterValue (s + "Rate")->load();
        const float per = hc::kLfoBeats[rate]; const double cyc = std::floor (proc.uiBeats.load() / per / 2.0) * 2.0; juce::Path p; r = r.reduced (4, 4);
        for (int i = 0; i <= 70; ++i) { const float t = (float) i / 70.0f, v = hc::HdEngine::lfoValue (shape, (cyc + juce::jmin (1.9999, t * 2.0)) * per, per, 101 + idx), y = r.getCentreY() - v * r.getHeight() * 0.46f, x = r.getX() + t * r.getWidth(); i == 0 ? p.startNewSubPath (x, y) : p.lineTo (x, y); }
        g.setColour (colour.withAlpha (0.2f)); g.strokePath (p, juce::PathStrokeType (4)); g.setColour (colour); g.strokePath (p, juce::PathStrokeType (1.4f));
        const double pos = proc.uiBeats.load() / per / 2.0; const float t = (float) (pos - std::floor (pos)), v = hc::HdEngine::lfoValue (shape, proc.uiBeats.load(), per, 101 + idx);
        g.setColour (juce::Colours::white); g.fillEllipse (juce::Rectangle<float> (5, 5).withCentre ({ r.getX() + t * r.getWidth(), r.getCentreY() - v * r.getHeight() * 0.46f }));
    }
private: HyperCrushProcessor& proc; int idx; juce::Colour colour;
};

//==============================================================================
// Filter response, including live modulation
class FilterView : public juce::Component
{
public:
    explicit FilterView (HyperCrushProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); }
    float live (int d) const
    {
        const auto* par = proc.apvts.getParameter (hc::kDests[d].id); const float m = proc.hd.uiMod[d].load(); const bool hd = proc.apvts.getRawParameterValue ("engine")->load() > 0.5f;
        return par->convertFrom0to1 (hd && m >= 0 ? m : par->getValue());
    }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f); g.setColour (juce::Colour (0xff0a0714)); g.fillRoundedRectangle (r, 7); g.setColour (line); g.drawRoundedRectangle (r, 7, 1); r = r.reduced (3);
        const float h = live (hc::dHpf), l = live (hc::dLpf), q = live (hc::dReso); juce::Path p;
        for (int i = 0; i <= 110; ++i)
        {
            const float f = 20.0f * std::pow (1000.0f, (float) i / 110.0f); auto mag = [&] (float fc) { const float x = f / fc, a = 1 - x * x, b = x / q; return 1.0f / std::sqrt (a * a + b * b); };
            const float db = hc::gainToDb ((l < 19500 ? mag (l) : 1.0f) * (h > 25 ? mag (h) * (f / h) * (f / h) : 1.0f)), y = r.getY() + r.getHeight() * juce::jlimit (0.0f, 1.0f, (20.0f - db) / 50.0f), x = r.getX() + r.getWidth() * (float) i / 110.0f; i == 0 ? p.startNewSubPath (x, y) : p.lineTo (x, y);
        }
        auto fill = p; fill.lineTo (r.getBottomRight()); fill.lineTo (r.getBottomLeft()); fill.closeSubPath(); g.setGradientFill ({ violet.withAlpha (0.55f), 0, r.getY(), violet.withAlpha (0.04f), 0, r.getBottom(), false }); g.fillPath (fill);
        g.setColour (violet.interpolatedWith (juce::Colours::white, 0.35f)); g.strokePath (p, juce::PathStrokeType (1.6f));
    }
private: HyperCrushProcessor& proc;
};

//==============================================================================
class Meter : public juce::Component
{
public:
    explicit Meter (HyperCrushProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); }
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
        const float gr = proc.hd.uiGr.load(); if (gr > 0.01f) { g.setColour (peach.withAlpha (juce::jmin (1.0f, 0.4f + gr * 2))); g.fillRect (b.removeFromTop (2)); }
    }
private: HyperCrushProcessor& proc; float shown[2] = {};
};
} // namespace ui
