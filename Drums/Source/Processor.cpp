#include "Editor.h"

DrumProcessor::DrumProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, DRUM_NAME, db::createLayout()), reader (apvts) { juce::Random r (12); loadKit (0, false); const auto& g = db::grooves()[0]; db::growGroove (bank, 0, g, 0, r); db::makeFill (bank, 0, 1, r); db::growGroove (bank, 2, g, 0.35f, r); db::makeFill (bank, 2, 3, r); }
bool DrumProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto o = l.getMainOutputChannelSet(); return l.getMainInputChannelSet().isDisabled() && (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo()); }
void DrumProcessor::prepareToPlay (double sr, int block) { ready = false; rate = sr; freeBeats = 0; engine.prepare (sr); scratch.setSize (2, std::max (64, block)); setLatencySamples (engine.latency()); ready = true; }
void DrumProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); buf.clear(); if (! ready || n == 0 || buf.getNumChannels() < 1) return;
    double bpm = 140, ppq = 0; bool host = false; if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) { if (auto b = pos->getBpm()) bpm = juce::jlimit (20.0, 400.0, *b); if (auto q = pos->getPpqPosition()) { ppq = *q; host = pos->getIsPlaying(); } }
    hostPlaying = host; const bool own = play.load(); if (host) freeBeats = ppq; else if (own && ! wasPlay) freeBeats = 0; wasPlay = own; const bool run = own || (host && follow.load());
    db::Patch p; reader.read (p); float* L = buf.getWritePointer (0); const bool st = buf.getNumChannels() > 1; if (! st && scratch.getNumSamples() < n) { midi.clear(); return; } float* R = st ? buf.getWritePointer (1) : scratch.getWritePointer (1);
    engine.process (L, R, n, midi, p, bank, bpm, freeBeats, run); if (! st) for (int i = 0; i < n; ++i) L[i] = 0.5f * (L[i] + R[i]);
    if (! feed (L, st ? R : L, n)) { buf.clear(); engine.prepare (rate); } uiHits.store (engine.uiHits.load()); uiFx.store (engine.uiFx.load()); freeBeats += n * bpm / 60 / rate; uiBeats.store (freeBeats); midi.clear();
}
juce::ValueTree DrumProcessor::saveState() { auto s = apvts.copyState(); s.setProperty ("kitName", kitName, nullptr); s.setProperty ("bank", bank.save(), nullptr); s.setProperty ("muted", (int) engine.muted.load(), nullptr); s.setProperty ("follow", follow.load(), nullptr); return s; }
void DrumProcessor::loadState (juce::ValueTree s)
{
    if (! s.hasType (apvts.state.getType())) return; s = s.createCopy(); for (auto* q : getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (q)) if (! s.getChildWithProperty ("id", r->paramID).isValid()) s.appendChild (juce::ValueTree ("PARAM", { { "id", r->paramID }, { "value", r->convertFrom0to1 (r->getDefaultValue()) } }), nullptr);
    s.setProperty ("uiScale", apvts.state.getProperty ("uiScale", s.getProperty ("uiScale", 0.92)), nullptr); kitName = s.getProperty ("kitName", "CUSTOM").toString(); bank.load (s.getProperty ("bank", "").toString()); engine.muted = (uint32_t) (int) s.getProperty ("muted", 0); follow = (bool) s.getProperty ("follow", true); apvts.replaceState (s);
}
void DrumProcessor::getStateInformation (juce::MemoryBlock& m) { if (auto x = saveState().createXml()) copyXmlToBinary (*x, m); }
void DrumProcessor::setStateInformation (const void* d, int n) { if (auto x = getXmlFromBinary (d, n)) loadState (juce::ValueTree::fromXml (*x)); }
void DrumProcessor::loadKit (int i, bool withGroove)
{
    auto& l = db::kits(); if (i < 0 || i >= (int) l.size()) return; auto& k = l[(size_t) i]; db::apply (apvts, db::kitValues (k), true); kitName = k.name; if (! withGroove) return;
    for (auto& g : db::grooves()) if (juce::String (g.name) == k.groove) { juce::Random r (i * 77 + 5); db::growGroove (bank, 0, g, 0, r); db::makeFill (bank, 0, 1, r); db::growGroove (bank, 2, g, 0.4f, r); db::makeFill (bank, 2, 3, r); db::apply (apvts, "swing=" + juce::String (g.swing) + " rate=" + juce::String (g.rate), false); const int len = juce::String (g.lane[0]).length(); for (int p = 0; p < db::kPads; ++p) db::apply (apvts, db::padId (p, "Length") + "=" + juce::String (len), false); }
}
// The current pattern or chain as a MIDI clip, with rolls, chance and swing already played out
juce::MidiFile DrumProcessor::toMidi (int bars) const
{
    db::Patch p; reader.read (p); juce::MidiMessageSequence t; const double tpq = 960, len = db::kRateBeats[(int) p.rate]; db::Engine::hitsBetween (bank, p, 0, bars * 16 - 1, [&] (double at, int pad, float vel) { if (! engine.heard (pad)) return; t.addEvent (juce::MidiMessage::noteOn (10, 36 + pad, vel), at * tpq); t.addEvent (juce::MidiMessage::noteOff (10, 36 + pad), (at + len * 0.24) * tpq); }); t.sort(); t.addEvent (juce::MidiMessage::endOfTrack(), bars * 16 * len * tpq); juce::MidiFile f; f.setTicksPerQuarterNote ((int) tpq); f.addTrack (t); return f;
}
juce::AudioProcessorEditor* DrumProcessor::createEditor() { return new DrumEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DrumProcessor(); }
