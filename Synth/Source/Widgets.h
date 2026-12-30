#pragma once
#include "../../Skins/Kit.h"
#include "Processor.h"

namespace ui
{
struct SynthKit : Kit
{
    HyperBloomProcessor& proc; explicit SynthKit (HyperBloomProcessor& p) : Kit (p.apvts), proc (p) { sources = hb::kSources; }
    int destOf (const juce::String& id) override { for (int d = 0; d < hb::kNumDests; ++d) if (id == hb::kDests[d].id) return d; return -1; }
    float modOf (int d) override { return proc.engine.uiVoices.load() > 0 ? proc.engine.uiMod[d].load (std::memory_order_relaxed) : -1.0f; }
    juce::Colour sourceColour (int s) override { 
       #if BOTANICA
        const juce::Colour c[] = { line, cyan, pink, peach, lime, blue, violet, juce::Colour (0xffb08a2a), juce::Colour (0xff6a9a86), juce::Colour (0xffa8674e) };
       #else
        const juce::Colour c[] = { line, cyan, pink, peach, lime, blue, violet, juce::Colour (0xffd8a800), juce::Colour (0xff20b5a0), juce::Colour (0xffc05ad0) };
       #endif
         return c[juce::jlimit (0, hb::kNumSources - 1, s)]; }
    bool slotHits (int i, int d) const { return get (hb::modId (i, "Src")) > 0.5f && (int) get (hb::modId (i, "Dst")) == d; }
    juce::Colour modColour (int d) override { for (int i = 0; i < hb::kNumSlots; ++i) if (slotHits (i, d)) return sourceColour ((int) get (hb::modId (i, "Src"))); return lime; }
    bool modded (int d) override { for (int i = 0; i < hb::kNumSlots; ++i) if (slotHits (i, d)) return true; return false; }
    void unassign (int d) override { for (int i = 0; i < hb::kNumSlots; ++i) if (slotHits (i, d)) { set (hb::modId (i, "Src"), 0); set (hb::modId (i, "Amt"), 0); } }
    std::function<void (const juce::String&)> say;
    void assign (int d, int s) override
    {
        for (int i = 0; i < hb::kNumSlots; ++i) if (slotHits (i, d) && (int) get (hb::modId (i, "Src")) == s) { if (say) say (juce::String (hb::kSources[s]) + " already moves " + hb::kDests[d].label + ". Set the amount in MODULATION."); return; }
        for (int i = 0; i < hb::kNumSlots; ++i) if (get (hb::modId (i, "Src")) < 0.5f) { set (hb::modId (i, "Dst"), (float) d); set (hb::modId (i, "Amt"), 0.3f); set (hb::modId (i, "Src"), (float) s); if (say) say (juce::String (hb::kSources[s]) + " now moves " + hb::kDests[d].label); return; }
        if (say) say ("All six modulation slots are in use");
    }
};

//==============================================================================
class LfoView : public juce::Component
{
public:
    LfoView (HyperBloomProcessor& p, int which, juce::Colour c) : proc (p), idx (which), colour (c) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f); well (g, r, 6); r = r.reduced (4);
        const auto s = "lfo" + juce::String (idx + 1); const int shape = (int) proc.apvts.getRawParameterValue (s + "Shape")->load(); const float per = hb::kLfoBeats[(int) proc.apvts.getRawParameterValue (s + "Rate")->load()];
        const double now = proc.uiBeats.load() / per / 2.0, cyc = std::floor (now) * 2.0; juce::Path p;
        for (int i = 0; i <= 70; ++i) { const float t = (float) i / 70.0f, y = r.getCentreY() - hb::lfoValue (shape, (cyc + juce::jmin (1.9999, t * 2.0)) * per, per, 101 + idx) * r.getHeight() * 0.46f, x = r.getX() + t * r.getWidth(); i == 0 ? p.startNewSubPath (x, y) : p.lineTo (x, y); }
        trace (g, p, colour, 1, 1.6f);
        const float t = (float) (now - std::floor (now)); g.setColour (onDeep); g.fillEllipse (juce::Rectangle<float> (6, 6).withCentre ({ r.getX() + t * r.getWidth(), r.getCentreY() - hb::lfoValue (shape, proc.uiBeats.load(), per, 101 + idx) * r.getHeight() * 0.46f }));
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
        auto r = getLocalBounds().toFloat().reduced (0.5f); well (g, r, 7); r = r.reduced (5, 6); const float al = lit ? 1.0f : 0.3f; juce::Path p;
        for (int i = 0; i < 1920; i += 4) { const float x = r.getX() + r.getWidth() * (float) i / 1919.0f, y = r.getCentreY() - wave[(size_t) i] * r.getHeight() * 0.48f; i == 0 ? p.startNewSubPath (x, y) : p.lineTo (x, y); }
        trace (g, p, colour, al);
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
        auto r = getLocalBounds().toFloat().reduced (0.5f); well (g, r, 7); r = r.reduced (5, 5);
        auto n = [&] (const char* s) { return proc.apvts.getParameter (pre + s)->getValue(); }; const float a = 0.02f + n ("A") * 0.26f, d = 0.03f + n ("D") * 0.28f, s = n ("S"), rel = 0.03f + n ("R") * 0.28f, hold = 1 - 0.85f; const float tot = a + d + hold + rel; juce::Path p;
        auto pt = [&] (float x, float y) { return juce::Point<float> (r.getX() + r.getWidth() * x / tot, r.getBottom() - y * r.getHeight()); };
        p.startNewSubPath (pt (0, 0)); p.quadraticTo (pt (a * 0.4f, 0.75f), pt (a, 1)); p.quadraticTo (pt (a + d * 0.25f, s + (1 - s) * 0.12f), pt (a + d, s)); p.lineTo (pt (a + d + hold, s)); p.quadraticTo (pt (a + d + hold + rel * 0.25f, s * 0.12f), pt (tot, 0));
        auto f = p; f.closeSubPath(); traceFill (g, f, colour, r); trace (g, p, colour);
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
        auto r = getLocalBounds().toFloat().reduced (0.5f); well (g, r, 7); r = r.reduced (3);
        auto live = [&] (int d) { const float m = proc.engine.uiVoices.load() > 0 ? proc.engine.uiMod[d].load() : -1.0f; auto* q = proc.apvts.getParameter (hb::kDests[d].id); return q->convertFrom0to1 (m >= 0 ? m : q->getValue()); };
        const float fc = live (hb::dCut), k = 2.0f - 1.94f * std::pow (live (hb::dReso), 0.6f); const int type = (int) proc.apvts.getRawParameterValue ("fType")->load(); juce::Path p;
        for (int i = 0; i <= 110; ++i)
        {
            const float f = 20.0f * std::pow (1000.0f, (float) i / 110.0f), x = f / fc, den = std::sqrt ((1 - x * x) * (1 - x * x) + k * k * x * x); float m = type == 2 ? juce::jmax (k, 0.35f) * x / den : type == 3 ? x * x / den : 1 / den; if (type == 0) m /= std::sqrt ((1 - x * x) * (1 - x * x) + 2.25f * x * x);
            const float y = r.getY() + r.getHeight() * juce::jlimit (0.0f, 1.0f, (20.0f - hc::gainToDb (m)) / 56.0f), px = r.getX() + r.getWidth() * (float) i / 110.0f; i == 0 ? p.startNewSubPath (px, y) : p.lineTo (px, y);
        }
        auto fill = p; fill.lineTo (r.getBottomRight()); fill.lineTo (r.getBottomLeft()); fill.closeSubPath(); traceFill (g, fill, violet, r); trace (g, p, violet);
    }
private: HyperBloomProcessor& proc;
};

//==============================================================================
inline juce::Colour actionColour (int a)
{
   #if BOTANICA
    static const juce::Colour c[] = { line, pink, juce::Colour (0xffa8674e), cyan, violet, lime, blue, peach, dim, juce::Colour (0xff4d8fa0), juce::Colour (0xffc98a3a), juce::Colour (0xffb5532f), juce::Colour (0xff7f9a86), juce::Colour (0xff5f7a35), juce::Colour (0xff80573a) };
   #else
    static const juce::Colour c[] = { line, pink, juce::Colour (0xffd65ac8), cyan, violet, lime, blue, peach, dim, juce::Colour (0xffe0a800), juce::Colour (0xff35b46a), juce::Colour (0xffff6a4d), juce::Colour (0xffe03c8c), juce::Colour (0xff8a4a3c), juce::Colour (0xff20a5b8) };
   #endif
    return c[juce::jlimit (0, 14, a)];
}

// Icons for the six event steps
inline void eventIcon (juce::Graphics& g, int e, juce::Rectangle<float> r, juce::Colour c)
{
    g.setColour (c); const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight(), cx = r.getCentreX(), cy = r.getCentreY(); juce::Path p; const juce::PathStrokeType st (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
   #if BOTANICA
    switch (e)
    {
        case 0: p.startNewSubPath (cx, y); p.cubicTo (x + w * 1.05f, cy + h * 0.1f, cx + w * 0.3f, y + h, cx, y + h); p.cubicTo (cx - w * 0.3f, y + h, x - w * 0.05f, cy + h * 0.1f, cx, y); g.fillPath (p); break;               // drip
        case 1: p.addEllipse (x + w * 0.1f, y + h * 0.3f, w * 0.6f, h * 0.55f); p.addEllipse (x + w * 0.5f, y + h * 0.05f, w * 0.38f, h * 0.42f); p.addTriangle (x + w * 0.84f, y + h * 0.18f, x + w * 1.08f, y + h * 0.28f, x + w * 0.84f, y + h * 0.36f); g.fillPath (p); break;      // chirp
        case 2: for (int i = 0; i < 6; ++i) g.fillEllipse (x + w * (float) ((i * 37) % 80) * 0.01f, y + h * (float) ((i * 53) % 80) * 0.01f, 3.0f, 3.0f); break;                                                                 // crackle
        case 3: for (int i = 0; i < 3; ++i) { p.startNewSubPath (x, y + h * (0.2f + 0.3f * (float) i)); p.cubicTo (x + w * 0.4f, y + h * (0.3f * (float) i), x + w * 0.6f, y + h * (0.4f + 0.3f * (float) i), x + w, y + h * (0.15f + 0.3f * (float) i)); } g.strokePath (p, st); break;      // gust
        case 4: for (int i = 0; i < 4; ++i) g.drawLine (x + w * (0.12f + 0.25f * (float) i), y + h * 0.9f, x + w * (0.2f + 0.25f * (float) i), y + h * 0.1f, 2.0f); break;                                                         // cricket
        default: g.fillRoundedRectangle (x, y + h * 0.35f, w, h * 0.4f, 3); g.drawLine (x + w * 0.2f, y, x + w * 0.55f, y + h * 0.3f, 2.4f); break;                                                                                 // knock
    }
   #else
    switch (e)
    {
        case 0: g.drawEllipse (r.reduced (w * 0.08f, 0.5f), 2.4f); g.fillRect (cx - 1.4f, y + h * 0.28f, 2.8f, h * 0.44f); break;                                                                                                    // coin
        case 1: p.startNewSubPath (x, y + h); p.quadraticTo (cx, y - h * 0.6f, x + w, y + h * 0.8f); g.strokePath (p, st); g.fillEllipse (x + w - 5, y + h * 0.8f - 3, 6, 6); break;                                              // jump
        case 2: for (int i = 0; i < 4; ++i) g.fillRect (x + (float) i * w * 0.26f, y + h * (0.75f - 0.25f * (float) i), w * 0.2f, h * (0.25f + 0.25f * (float) i)); break;                                                      // power up
        case 3: g.drawLine (x, y, x + w * 0.45f, cy, 2.6f); g.drawLine (x + w * 0.45f, cy, x + w * 0.35f, y + h * 0.7f, 2.6f); g.drawLine (x + w * 0.35f, y + h * 0.7f, x + w, y + h, 2.6f); break;                                // laser
        case 4: g.fillPath ([&] { juce::Path q; q.addStar ({ cx, cy }, 8, w * 0.26f, w * 0.62f, 0.2f); return q; }()); break;                                                                                                       // boom
        default: for (int i = 0; i < 3; ++i) g.drawEllipse (r.withSizeKeepingCentre (w * (1.0f - 0.32f * (float) i), h * (1.0f - 0.32f * (float) i)), 1.7f); break;                                                             // warp
    }
   #endif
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
        default: eventIcon (g, a - 9, r, c); break;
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
            auto r = at16 (i); const int a = val (i); const auto c = arp ? stepColour (a) : actionColour (a); const bool filled = arp ? a != 1 : a > 0;
            cell (g, r, c, filled, (i / 4) % 2 != 0, al);
            if (filled) { const auto ic = juce::Rectangle<float> (18, 18).withCentre (r.getCentre()); if (arp) stepIcon (g, a, ic, cellInk().withAlpha (al)); else actionIcon (g, a, ic, cellInk().withAlpha (al)); }
            else if (i % 4 == 0) { g.setColour (dim.withAlpha (0.5f)); g.fillPath (sparkle (r.getCentreX(), r.getCentreY(), 5)); }
            if (i == step) { g.setColour (ink); g.drawRoundedRectangle (r.expanded (1.5f), 9, 3.0f); g.setColour (peach); g.fillRoundedRectangle (r.getX() + 4, r.getBottom() + 3, r.getWidth() - 8, 4.0f, 2); }
        }
    }
    void mouseDown (const juce::MouseEvent& e) override { const int i = at (e.position); if (i < 0) return; paintVal = e.mods.isPopupMenu() || val (i) == brush ? 0 : brush; set (i); }
    void mouseDrag (const juce::MouseEvent& e) override { if (const int i = at (e.position); i >= 0) set (i); }
    std::function<void()> onPaint; HyperBloomProcessor& proc; const bool arp; int blank, brush;
private:
    bool lit() const { return proc.apvts.getRawParameterValue (arp ? "arpOn" : "glitchOn")->load() > 0.5f; }
    int val (int i) const { return juce::roundToInt (par[i]->convertFrom0to1 (par[i]->getValue())); }
    void set (int i) { if (val (i) == paintVal) return; par[i]->beginChangeGesture(); par[i]->setValueNotifyingHost (par[i]->convertTo0to1 ((float) paintVal)); par[i]->endChangeGesture(); if (onPaint) onPaint(); repaint(); }
    juce::Rectangle<float> at16 (int i) const { const float gap = 5, grp = 7, w = ((float) getWidth() - 15 * gap - 3 * grp - 6) / 16.0f; return { 3 + (float) i * (w + gap) + (float) (i / 4) * grp, 3, w, (float) getHeight() - 11 }; }
    int at (juce::Point<float> p) const { for (int i = 0; i < 16; ++i) if (at16 (i).expanded (3, 20).contains (p)) return i; return -1; }
    juce::RangedAudioParameter* par[16]; int step = -1, paintVal = 1; juce::uint32 hash = 0;
};

class BrushPalette : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit BrushPalette (StepGrid& g) : grid (g), first (g.arp ? 0 : 1), count (g.arp ? hb::kNumStepTypes : hb::kActions.size() - 1) { setTitle ("Step brush"); }
    void paint (juce::Graphics& g) override
    {
        for (int i = 0; i < count; ++i)
        {
            const int a = i + first; auto r = box (i); auto c = grid.arp ? stepColour (a) : actionColour (a); if (grid.arp && a == 1) c = dim; const bool sel = grid.brush == a, text = r.getWidth() > 60; field (g, r.reduced (0.8f), c, sel);
            const auto ic = juce::Rectangle<float> (13, 12).withCentre ({ text ? r.getX() + 15 : r.getCentreX(), r.getCentreY() }); if (grid.arp) stepIcon (g, a, ic, c); else actionIcon (g, a, ic, c);
            if (text) { g.setFont (label (11.5f)); g.setColour (ink); g.drawFittedText (grid.arp ? hb::kStepTypes[a] : hb::kActions[a], r.withTrimmedLeft (26).withTrimmedRight (2).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f); }
        }
    }
    void mouseMove (const juce::MouseEvent& e) override { for (int i = 0; i < count; ++i) if (box (i).contains (e.position)) setTooltip (grid.arp ? hb::kStepTypes[i + first] : hb::kActions[i + first]); }
    void mouseDown (const juce::MouseEvent& e) override { for (int i = 0; i < count; ++i) if (box (i).contains (e.position)) { grid.brush = i + first; repaint(); if (onPick) onPick(); } }
    std::function<void()> onPick;
private:
    juce::Rectangle<float> box (int i) const { const int cols = (count + 1) / 2; const float w = ((float) getWidth() - 4 * (float) (cols - 1)) / (float) cols, h = ((float) getHeight() - 4) / 2.0f; return { (float) (i % cols) * (w + 4), (float) (i / cols) * (h + 4), w, h }; }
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
                keyFace (g, r, blk, on, c, n);
                if (n % 12 == 0) { if (! on) { g.setColour (dim); g.setFont (label (10)); g.drawText ("C" + juce::String (n / 12 - 2), r.withTop (r.getBottom() - 20).withTrimmedBottom (6), juce::Justification::centred); } }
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
