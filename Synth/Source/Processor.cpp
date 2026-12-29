#include "Processor.h"
#include "Editor.h"

HyperBloomProcessor::HyperBloomProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "HyperBloom", hb::createLayout()), reader (apvts) {}

bool HyperBloomProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet(); return l.getMainInputChannelSet().isDisabled() && (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo());
}
void HyperBloomProcessor::prepareToPlay (double sr, int block)
{
    ready = false; rate = sr; freeBeats = 0; engine.prepare (sr); scratch.setSize (2, std::max (64, block)); setLatencySamples (engine.latency()); ready = true;
}
void HyperBloomProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals; const int n = buffer.getNumSamples(); buffer.clear(); if (! ready || n == 0 || buffer.getNumChannels() < 1) return;
    keyboard.processNextMidiBuffer (midi, 0, n, true);
    double bpm = 120, ppq = 0; bool playing = false, has = false;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { if (auto b = pos->getBpm()) bpm = juce::jlimit (20.0, 400.0, *b); if (auto q = pos->getPpqPosition()) { ppq = *q; has = true; } playing = pos->getIsPlaying(); }
    if (has && playing) freeBeats = ppq;
    hb::Patch p; reader.read (p); float* L = buffer.getWritePointer (0);
    if (buffer.getNumChannels() > 1) engine.process (L, buffer.getWritePointer (1), n, midi, p, bpm, freeBeats);
    else
    {
        if (scratch.getNumSamples() < n) { midi.clear(); return; }       // a host breaking its own block-size promise
        float* r = scratch.getWritePointer (1); engine.process (L, r, n, midi, p, bpm, freeBeats); for (int i = 0; i < n; ++i) L[i] = 0.5f * (L[i] + r[i]);
    }
    const float* R = buffer.getNumChannels() > 1 ? buffer.getReadPointer (1) : L; float pk[2] = {}; int w = visPos.load (std::memory_order_relaxed); bool bad = false;
    for (int i = 0; i < n; ++i) { if (! std::isfinite (L[i]) || ! std::isfinite (R[i])) { bad = true; break; } pk[0] = std::max (pk[0], std::abs (L[i])); pk[1] = std::max (pk[1], std::abs (R[i])); vis[w].store (0.5f * (L[i] + R[i]), std::memory_order_relaxed); w = (w + 1) & (kVisSize - 1); }
    if (bad) { buffer.clear(); engine.prepare (rate); }                   // last resort, should never happen
    visPos.store (w, std::memory_order_release); for (int c = 0; c < 2; ++c) peak[c].store (std::max (peak[c].load (std::memory_order_relaxed) * 0.9f, pk[c]), std::memory_order_relaxed);
    freeBeats += n * bpm / 60.0 / rate; uiBeats.store (freeBeats, std::memory_order_relaxed); midi.clear();
}
void HyperBloomProcessor::getStateInformation (juce::MemoryBlock& m) { auto s = apvts.copyState(); s.setProperty ("presetName", presetName, nullptr); if (auto x = s.createXml()) copyXmlToBinary (*x, m); }
void HyperBloomProcessor::setStateInformation (const void* d, int n) { if (auto x = getXmlFromBinary (d, n)) loadState (juce::ValueTree::fromXml (*x)); }
void HyperBloomProcessor::loadState (juce::ValueTree s)
{
    if (! s.hasType (apvts.state.getType())) return;
    for (auto* q : getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (q)) if (! s.getChildWithProperty ("id", r->paramID).isValid()) s.appendChild (juce::ValueTree ("PARAM", { { "id", r->paramID }, { "value", r->convertFrom0to1 (r->getDefaultValue()) } }), nullptr);
    s.setProperty ("uiScale", apvts.state.getProperty ("uiScale", s.getProperty ("uiScale", 0.92)), nullptr);
    presetName = s.getProperty ("presetName", "CUSTOM").toString(); apvts.replaceState (s);
}
juce::AudioProcessorEditor* HyperBloomProcessor::createEditor() { return new HyperBloomEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HyperBloomProcessor(); }
