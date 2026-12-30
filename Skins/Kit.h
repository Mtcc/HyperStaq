#pragma once
#include "Skin.h"
#include "Scope.h"

// Controls shared by all the plugins. They draw through the skin.
namespace ui
{
using APVTS = juce::AudioProcessorValueTreeState;

// What a control needs to know about its plugin
struct Kit
{
    explicit Kit (APVTS& s) : apvts (s) {} virtual ~Kit() = default;
    APVTS& apvts; juce::StringArray sources;                     // index 0 is "Off"
    virtual int   destOf (const juce::String&) { return -1; }
    virtual float modOf (int) { return -1; }
    virtual juce::Colour modColour (int) { return lime; }
    virtual juce::Colour sourceColour (int) { return lime; }
    virtual void  assign (int, int) {}
    virtual bool  modded (int) { return false; }
    virtual void  unassign (int) {}
    void set (const juce::String& pid, float v) { if (auto* p = apvts.getParameter (pid)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); } }
    float get (const juce::String& pid) const { return apvts.getRawParameterValue (pid)->load(); }
};

//==============================================================================
class Knob : public juce::Slider, public juce::DragAndDropTarget
{
public:
    enum Size { Small, Big };
    Knob (Kit& k, const juce::String& paramId, const juce::String& shown, juce::Colour c, const juce::String& tip, Size s = Small) : kit (k), id (paramId), name (shown), colour (c), size (s), att (k.apvts, paramId, *this)
    {
        setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0); setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
        setTooltip (tip); setTitle (shown); setMouseDragSensitivity (190); setPopupMenuEnabled (false);
        if (auto* par = k.apvts.getParameter (paramId)) { setDoubleClickReturnValue (true, par->convertFrom0to1 (par->getDefaultValue())); bipolar = par->getNormalisableRange().start < 0 || paramId == "width"; }
        dest = k.destOf (paramId);
    }
    void tick()
    {
        const float m = dest >= 0 ? kit.modOf (dest) : -1.0f; if (std::abs (m - mod) > 0.003f) { mod = m; repaint(); }
        const float target = isMouseOverOrDragging() && isEnabled() ? 1.0f : 0.0f; if (std::abs (target - hot) > 0.01f) { hot += (target - hot) * 0.35f; repaint(); }
    }
    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat(); auto text = b.removeFromBottom (size == Big ? 18.0f : 15.0f); const auto rp = getRotaryParameters(); KnobArt k; k.R = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f - 2.5f; k.cx = b.getCentreX(); k.cy = b.getCentreY() + k.R * 0.05f;
        k.a0 = rp.startAngleRadians; k.a1 = rp.endAngleRadians; k.ang = juce::jmap ((float) valueToProportionOfLength (getValue()), k.a0, k.a1); k.from = bipolar ? juce::jmap (0.5f, k.a0, k.a1) : k.a0; k.hot = hot; k.mod = mod; k.colour = colour; if (mod >= 0) k.modColour = kit.modColour (dest); k.on = isEnabled(); k.big = size == Big; knob (g, k);
        if (dropping) { g.setColour (dropColour.withAlpha (0.4f)); g.fillEllipse (k.cx - k.R, k.cy - k.R, k.R * 2, k.R * 2); }
        const bool showVal = isMouseOverOrDragging() && isEnabled(); g.setFont (size == Big ? display (12.5f) : label (12.5f)); g.setColour ((showVal ? colour.interpolatedWith (ink, 0.25f) : ink).withMultipliedAlpha (isEnabled() ? 1.0f : 0.35f)); g.drawFittedText (showVal ? valueText() : name, text.toNearestInt(), juce::Justification::centred, 1, 0.7f);
    }
    juce::String valueText() const { auto* p = kit.apvts.getParameter (id); return p != nullptr ? p->getCurrentValueAsText() : juce::String(); }
    void mouseDown (const juce::MouseEvent& e) override { if (! isEnabled()) return; if (e.mods.isPopupMenu()) { showMenu(); return; } juce::Slider::mouseDown (e); }
    void mouseDrag (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) juce::Slider::mouseDrag (e); }
    void rename (const juce::String& n) { if (n != name) { name = n; setTitle (n); repaint(); } }

    static int sourceIn (const SourceDetails& d) { const auto s = d.description.toString(); return s.startsWith ("src:") ? s.substring (4).getIntValue() : 0; }
    bool isInterestedInDragSource (const SourceDetails& d) override { return dest >= 0 && isEnabled() && sourceIn (d) > 0; }
    void itemDragEnter (const SourceDetails& d) override { dropping = true; dropColour = kit.sourceColour (sourceIn (d)); repaint(); }
    void itemDragExit (const SourceDetails&) override { dropping = false; repaint(); }
    void itemDropped (const SourceDetails& d) override { dropping = false; repaint(); kit.assign (dest, sourceIn (d)); }
private:
    void showMenu()
    {
        juce::PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); m.addItem (1, "Reset"); m.addItem (2, "Type a value...");
        if (dest >= 0) { m.addSectionHeader ("MODULATE WITH"); for (int s = 1; s < kit.sources.size(); ++s) m.addItem (100 + s, kit.sources[s]); m.addItem (20, "Remove modulation", kit.modded (dest)); }
        juce::Component::SafePointer<Knob> safe (this); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe] (int r) { if (safe != nullptr && r > 0) safe->menu (r); });
    }
    void menu (int r)
    {
        if (r == 1) kit.set (id, (float) getDoubleClickReturnValue());
        else if (r == 2)
        {
            entry = std::make_unique<juce::TextEditor>(); entry->setFont (label (13)); entry->setJustification (juce::Justification::centred); entry->setColour (juce::TextEditor::backgroundColourId, card); entry->setText (juce::String (getValue(), 2)); entry->setBounds (getLocalBounds().removeFromBottom (20)); addAndMakeVisible (*entry); entry->selectAll(); entry->grabKeyboardFocus();
            entry->onReturnKey = [this] { kit.set (id, juce::jlimit ((float) getMinimum(), (float) getMaximum(), entry->getText().getFloatValue())); closeEntry(); }; entry->onEscapeKey = entry->onFocusLost = [this] { closeEntry(); };
        }
        else if (r == 20) kit.unassign (dest);
        else if (r > 100) kit.assign (dest, r - 100);
    }
    void closeEntry() { juce::Component::SafePointer<Knob> s (this); juce::MessageManager::callAsync ([s] { if (s != nullptr) s->entry.reset(); }); }
    Kit& kit; juce::String id, name; juce::Colour colour, dropColour; Size size; int dest = -1; float mod = -1, hot = 0; bool bipolar = false, dropping = false; std::unique_ptr<juce::TextEditor> entry; APVTS::SliderAttachment att;
};

//==============================================================================
class Combo : public juce::ComboBox
{
public:
    Combo (Kit& k, const juce::String& id, juce::Colour c, const juce::String& tip = {})
    {
        if (auto* ch = dynamic_cast<juce::AudioParameterChoice*> (k.apvts.getParameter (id))) addItemList (ch->choices, 1);
        setColour (juce::ComboBox::outlineColourId, c); setTooltip (tip); setTitle (id); setJustificationType (juce::Justification::centred); att = std::make_unique<APVTS::ComboBoxAttachment> (k.apvts, id, *this);
    }
private: std::unique_ptr<APVTS::ComboBoxAttachment> att;
};

class Pill : public juce::Button
{
public:
    Pill (const juce::String& off, const juce::String& on, juce::Colour c) : juce::Button (off), offT (off), onT (on), colour (c) {}
    void bind (Kit& k, const juce::String& id) { setClickingTogglesState (true); att = std::make_unique<APVTS::ButtonAttachment> (k.apvts, id, *this); }
    void setTexts (const juce::String& a, const juce::String& b) { offT = a; onT = b; repaint(); }
    void setColourOf (juce::Colour c) { if (c != colour) { colour = c; repaint(); } }
    bool solid = false;
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        const float al = isEnabled() ? 1.0f : 0.35f; const bool lit = getToggleState() || solid; auto r = getLocalBounds().toFloat().reduced (1.0f); pill (g, r, colour, lit, over, down, al);
        g.setFont (label (juce::jmin (13.5f, r.getHeight() * 0.68f))); g.setColour (pillText (lit).withMultipliedAlpha (al)); g.drawFittedText (getToggleState() ? onT : offT, getLocalBounds().reduced (5, 0).withTrimmedBottom (2), juce::Justification::centred, 1, 0.7f);
    }
private: juce::String offT, onT; juce::Colour colour; std::unique_ptr<APVTS::ButtonAttachment> att;
};

// Centre-zero amount bar for mod slots
class AmountBar : public juce::Slider
{
public:
    AmountBar (Kit& k, const juce::String& id) : att (k.apvts, id, *this) { setSliderStyle (juce::Slider::LinearHorizontal); setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0); setDoubleClickReturnValue (true, 0.0); setTitle ("Modulation amount"); setSliderSnapsToMousePosition (false); }
    std::function<juce::Colour()> colour;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f, 2.0f); const float v = (float) getValue(), cx = r.getCentreX(), x = cx + v * (r.getWidth() * 0.5f - 2); const auto c = colour ? colour() : lime; field (g, r, c, isMouseOverOrDragging());
        if (std::abs (v) > 0.004f) { g.setColour (c); g.fillRoundedRectangle (juce::Rectangle<float>::leftTopRightBottom (juce::jmin (cx, x), r.getY() + 3, juce::jmax (cx, x), r.getBottom() - 3), 3); } g.setColour (ink.withAlpha (0.5f)); g.fillRect (cx - 0.6f, r.getY() + 3, 1.2f, r.getHeight() - 6);
        if (std::abs (v) > 0.004f || isMouseOverOrDragging()) { g.setColour (ink); g.setFont (label (11)); g.drawText (juce::String (juce::roundToInt (v * 100)), v > 0 ? r.withRight (cx - 4) : r.withLeft (cx + 4), v > 0 ? juce::Justification::centredRight : juce::Justification::centredLeft); }
    }
private: APVTS::SliderAttachment att;
};

// Drag one of these onto any knob that can be modulated
class SourceChip : public juce::Component, public juce::SettableTooltipClient
{
public:
    SourceChip (Kit& k, int s, const juce::String& shown) : src (s), name (shown), colour (k.sourceColour (s)) { setTooltip ("Drag onto a knob to make it move"); setTitle (shown + " modulation source"); setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
    void paint (juce::Graphics& g) override { auto r = getLocalBounds().toFloat().reduced (1); pill (g, r, colour, true, isMouseOver(), false, 1); g.setFont (label (11.5f)); g.setColour (pillText (true)); g.drawFittedText (name, getLocalBounds().withTrimmedBottom (2), juce::Justification::centred, 1, 0.7f); }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); } void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseDrag (const juce::MouseEvent&) override { if (auto* c = juce::DragAndDropContainer::findParentDragContainerFor (this)) if (! c->isDragAndDropActive()) c->startDragging ("src:" + juce::String (src), this, juce::ScaledImage (createComponentSnapshot (getLocalBounds(), true, 2.0f), 2.0)); }
private: int src; juce::String name; juce::Colour colour;
};

class Meter : public juce::Component
{
public:
    Meter (Scope& s, std::function<float()> reduction) : scope (s), gr (std::move (reduction)) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat(); well (g, b, 4); auto in = b.reduced (3); const float w = (in.getWidth() - 2) * 0.5f;
        for (int c = 0; c < 2; ++c) { const float v = juce::jlimit (0.0f, 1.0f, (hc::gainToDb (scope.peak[c].load()) + 48.0f) / 48.0f); shown[c] = juce::jmax (v, shown[c] * 0.92f); const int seg = 14; const float h = in.getHeight() / (float) seg; for (int i = 0; i < seg; ++i) { g.setColour ((i < 9 ? lime : i < 12 ? peach : pink).withAlpha ((float) i < shown[c] * (float) seg ? 1.0f : 0.16f)); g.fillRoundedRectangle (in.getX() + (float) c * (w + 2), in.getBottom() - (float) (i + 1) * h + 0.8f, w, h - 1.4f, 1); } }
        if (const float x = gr(); x > 0.01f) { g.setColour (peach.withAlpha (juce::jmin (1.0f, 0.4f + x * 2))); g.fillRect (in.removeFromTop (2)); }
    }
private: Scope& scope; std::function<float()> gr; float shown[2] = {};
};

// Cached art behind the controls
struct PanelInfo { juce::String title; int x, y, w, h; juce::Colour c; };
struct Panels : juce::Component
{
    std::vector<PanelInfo> list; std::function<void (juce::Graphics&, juce::Rectangle<float>)> art;
    Panels (std::vector<PanelInfo> l, std::function<void (juce::Graphics&, juce::Rectangle<float>)> a = {}) : list (std::move (l)), art (std::move (a)) { setOpaque (art != nullptr); setBufferedToImage (true); setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override { if (art) art (g, getLocalBounds().toFloat()); for (auto& p : list) panel (g, juce::Rectangle<int> (p.x, p.y, p.w, p.h).toFloat(), p.c, p.title); }
};
} // namespace ui
