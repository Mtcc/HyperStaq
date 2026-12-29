#include "PluginProcessor.h"
#include "PluginEditor.h"

HyperCrushProcessor::HyperCrushProcessor()
    : AudioProcessor (BusesProperties()
          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", hc::createLayout())
{
    auto get = [this] (const juce::String& id) { auto* p = apvts.getRawParameterValue (id); jassert (p != nullptr); return p; };
    for (int d = 0; d < hc::kNumDests; ++d) { raw.dest[d] = get (hc::kDests[d].id); ranges[d] = &apvts.getParameter (hc::kDests[d].id)->getNormalisableRange(); }
    for (int i = 0; i < hc::kNumSteps; ++i) raw.steps[i] = get (hc::stepId (i));
    for (int i = 0; i < hc::kNumSlots; ++i) { raw.src[i] = get (hc::modId (i, "Src")); raw.dst[i] = get (hc::modId (i, "Dst")); raw.amt[i] = get (hc::modId (i, "Amt")); }
   #define HC_RAW(x) raw.x = get (#x);
    HC_RAW (engine) HC_RAW (autoGain) HC_RAW (limiter) HC_RAW (outGain) HC_RAW (driveMode) HC_RAW (jitter) HC_RAW (clipPre) HC_RAW (stutterRate)
    HC_RAW (voxOn) HC_RAW (voxMode) HC_RAW (tune) HC_RAW (key) HC_RAW (scale) HC_RAW (glitchOn) HC_RAW (glitchChance) HC_RAW (glitchRate)
    HC_RAW (neonFb) HC_RAW (neonChord) HC_RAW (hyperDetune) HC_RAW (echoTime) HC_RAW (haloSize) HC_RAW (lfo1Rate) HC_RAW (lfo1Shape)
    HC_RAW (lfo2Rate) HC_RAW (lfo2Shape) HC_RAW (evolve) HC_RAW (evolveRate)
   #undef HC_RAW
    raw.glitch = get ("macroGlitch"); raw.melt = get ("macroMelt"); raw.rekt = get ("macroRekt"); raw.vibe = get ("macroVibe");
    startTimerHz (10);
}

bool HyperCrushProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    const auto mono = juce::AudioChannelSet::mono(), stereo = juce::AudioChannelSet::stereo();
    return (in == mono && (out == mono || out == stereo)) || (in == stereo && out == stereo);
}

int HyperCrushProcessor::wantedLatency() const { return raw.engine->load() > 0.5f ? hd.latencyFor (raw.voxOn->load() > 0.5f) : 0; }

// Latency is reported from the message thread: calling the host from the audio thread is not safe
void HyperCrushProcessor::timerCallback()
{
    if (isPrepared.load (std::memory_order_acquire) && wantedLatency() != getLatencySamples()) setLatencySamples (wantedLatency());
}

double HyperCrushProcessor::getTailLengthSeconds() const
{
    if (raw.engine->load() < 0.5f) return 0.0;
    return 12.0;
}

void HyperCrushProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    isPrepared.store (false, std::memory_order_release);
    sampleRateHz = sampleRate; freeBeats = 0;
    classic.prepare (sampleRate); hd.prepare (sampleRate);
    for (auto& b : bypass) b.prepare (hd.latencyFor (true) + 16);
    scratch.setSize (2, std::max (samplesPerBlock, 64));
    for (auto& v : vis) v.store (0.0f, std::memory_order_relaxed);
    wasHd = raw.engine->load() > 0.5f; engineFade = 1.0f;
    setLatencySamples (wantedLatency());
    isPrepared.store (true, std::memory_order_release);
}

void HyperCrushProcessor::readParams (hc::HdIn& p) const
{
    auto i = [] (const std::atomic<float>* a) { return (int) std::lround (a->load (std::memory_order_relaxed)); };
    auto f = [] (const std::atomic<float>* a) { return a->load (std::memory_order_relaxed); };
    auto b = [] (const std::atomic<float>* a) { return a->load (std::memory_order_relaxed) > 0.5f; };
    for (int d = 0; d < hc::kNumDests; ++d) { p.base[d] = f (raw.dest[d]); p.range[d] = ranges[d]; }
    for (int k = 0; k < hc::kNumSteps; ++k) p.steps[k] = i (raw.steps[k]);
    for (int k = 0; k < hc::kNumSlots; ++k) { p.src[k] = i (raw.src[k]); p.dst[k] = i (raw.dst[k]); p.amt[k] = f (raw.amt[k]); }
    p.clipPre = b (raw.clipPre); p.autoGain = b (raw.autoGain); p.limiter = b (raw.limiter); p.voxOn = b (raw.voxOn); p.voxPoly = b (raw.voxMode); p.glitchOn = b (raw.glitchOn);
    p.driveMode = i (raw.driveMode); p.key = i (raw.key); p.scale = i (raw.scale); p.gateRate = i (raw.stutterRate); p.glitchRate = i (raw.glitchRate); p.neonChord = i (raw.neonChord); p.echoTime = i (raw.echoTime);
    p.lfoRate[0] = i (raw.lfo1Rate); p.lfoRate[1] = i (raw.lfo2Rate); p.lfoShape[0] = i (raw.lfo1Shape); p.lfoShape[1] = i (raw.lfo2Shape); p.evolveRate = i (raw.evolveRate);
    p.jitter = f (raw.jitter); p.tune = f (raw.tune); p.glitchChance = f (raw.glitchChance); p.neonFb = f (raw.neonFb); p.hyperDetune = f (raw.hyperDetune); p.haloSize = f (raw.haloSize);
    p.outGain = f (raw.outGain); p.evolve = f (raw.evolve); p.glitch = f (raw.glitch); p.melt = f (raw.melt); p.rekt = f (raw.rekt); p.vibe = f (raw.vibe);
}

void HyperCrushProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples(), outCh = std::min (2, getTotalNumOutputChannels()), inCh = std::min (2, getTotalNumInputChannels());
    if (! isPrepared.load (std::memory_order_acquire) || buffer.getNumChannels() < 1) { buffer.clear(); return; }
    if (n == 0) return;
    if (inCh == 1 && outCh == 2 && buffer.getNumChannels() > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);
    for (int c = 0; c < std::min (outCh, buffer.getNumChannels()); ++c)
        for (int i = 0; i < n; ++i) if (! std::isfinite (buffer.getReadPointer (c)[i])) buffer.getWritePointer (c)[i] = 0.0f;   // never let a bad upstream plug-in poison our state

    double bpm = 120.0, ppq = 0; bool hasPpq = false, playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = juce::jlimit (20.0, 300.0, *b);
            if (auto q = pos->getPpqPosition()) { ppq = *q; hasPpq = true; }
            playing = pos->getIsPlaying();
        }
    if (hasPpq && playing) freeBeats = ppq;          // follow the song; free-run while stopped so tweaking still moves

    const bool useHd = raw.engine->load() > 0.5f;
    if (useHd != wasHd)
    {
        if (useHd) hd.prepareForSwitch(); else classic.prepare (sampleRateHz);
        wasHd = useHd; engineFade = 0.0f;
    }

    const int chans = std::min (outCh, buffer.getNumChannels());
    float* L = buffer.getWritePointer (0); float* R = chans > 1 ? buffer.getWritePointer (1) : nullptr;
    if (useHd)
    {
        hc::HdIn p; readParams (p);
        for (int o = 0; o < n;)
        {
            const int m = std::min (n - o, scratch.getNumSamples());
            const double beats = freeBeats + o * bpm / 60.0 / sampleRateHz;
            if (R != nullptr) hd.process (L + o, R + o, m, p, bpm, beats);
            else
            {
                float* r = scratch.getWritePointer (1); juce::FloatVectorOperations::copy (r, L + o, m);
                hd.process (L + o, r, m, p, bpm, beats);
                for (int i = 0; i < m; ++i) L[o + i] = 0.5f * (L[o + i] + r[i]);
            }
            o += m;
        }
    }
    else
    {
        hc::ClassicEngine::In p;
        p.bitDepth = raw.dest[hc::dBits]->load(); p.downsample = raw.dest[hc::dDown]->load(); p.drive = raw.dest[hc::dDrive]->load(); p.clipPre = raw.clipPre->load() > 0.5f;
        p.hpf = raw.dest[hc::dHpf]->load(); p.lpf = raw.dest[hc::dLpf]->load(); p.reso = raw.dest[hc::dReso]->load(); p.rate = (int) raw.stutterRate->load();
        p.depth = raw.dest[hc::dGate]->load(); p.mix = raw.dest[hc::dBlend]->load();
        p.glitch = raw.glitch->load(); p.melt = raw.melt->load(); p.rekt = raw.rekt->load(); p.vibe = raw.vibe->load();
        float* io[2] = { L, R };
        classic.process (io, chans, n, p, bpm, hasPpq, ppq);
    }

    if (engineFade < 1.0f)
        for (int i = 0; i < n; ++i) { engineFade = std::min (1.0f, engineFade + (float) (1.0 / (sampleRateHz * 0.02))); L[i] *= engineFade; if (R) R[i] *= engineFade; }

    bool bad = false; float pk[2] = {};
    int w = visPos.load (std::memory_order_relaxed);
    for (int i = 0; i < n; ++i)
    {
        const float l = L[i], r = R ? R[i] : l;
        if (! std::isfinite (l) || ! std::isfinite (r)) { bad = true; break; }
        pk[0] = std::max (pk[0], std::abs (l)); pk[1] = std::max (pk[1], std::abs (r));
        vis[w].store (0.5f * (l + r), std::memory_order_relaxed); w = (w + 1) & (kVisSize - 1);
    }
    visPos.store (w, std::memory_order_release);
    if (bad) { buffer.clear(); hd.resetState(); classic.prepare (sampleRateHz); }
    for (int c = 0; c < 2; ++c) peak[c].store (std::max (peak[c].load (std::memory_order_relaxed) * 0.9f, pk[c]), std::memory_order_relaxed);

    freeBeats += n * bpm / 60.0 / sampleRateHz;
    uiBeats.store (freeBeats, std::memory_order_relaxed);
}

void HyperCrushProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    // stay time-aligned with the rest of the session while bypassed
    const int d = getLatencySamples(); if (bypass[0].size() <= d) return;
    for (int c = 0; c < std::min (2, buffer.getNumChannels()); ++c)
    {
        float* x = buffer.getWritePointer (c);
        for (int i = 0; i < buffer.getNumSamples(); ++i) { bypass[c].push (x[i]); x[i] = bypass[c].tap (d); }
    }
}

juce::AudioProcessorEditor* HyperCrushProcessor::createEditor() { return new HyperCrushEditor (*this); }

void HyperCrushProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("presetName", presetName, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void HyperCrushProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes)) loadState (juce::ValueTree::fromXml (*xml));
}

void HyperCrushProcessor::loadState (juce::ValueTree state)
{
    if (! state.hasType (apvts.state.getType())) return;
    const bool preV3 = ! state.getChildWithProperty ("id", "engine").isValid();
    for (auto* p : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (! state.getChildWithProperty ("id", r->paramID).isValid())
            {
                const float def = preV3 && r->paramID == "engine" ? 0.0f : r->convertFrom0to1 (r->getDefaultValue());
                state.appendChild (juce::ValueTree ("PARAM", { { "id", r->paramID }, { "value", def } }), nullptr);
            }
    presetName = state.getProperty ("presetName", preV3 ? "V2 SESSION" : "CUSTOM").toString();
    apvts.replaceState (state);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HyperCrushProcessor(); }
