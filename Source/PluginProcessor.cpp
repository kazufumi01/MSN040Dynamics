// Copyright (c) Johan Plus Kei, Kazufumi Nishida
#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

DynamicsProcessor::DynamicsProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    modeA = (int) jpk::lab::ModePrefs::startMode (wrapperType == wrapperType_Standalone);
    uiState.setProperty ("mode", modeA.load(), nullptr);
}

APVTS::ParameterLayout DynamicsProcessor::createLayout()
{
    using namespace juce;
    APVTS::ParameterLayout l;
    auto lab = [] (const char* u) { return AudioParameterFloatAttributes().withLabel (u); };
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::thr, 1 }, "Threshold", NormalisableRange<float> (-60.0f, 0.0f, 0.1f), 0.0f, lab ("dB")));
    NormalisableRange<float> ratioR (1.0f, 20.0f, 0.1f); ratioR.setSkewForCentre (4.0f);
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::ratio, 1 }, "Ratio", ratioR, 1.0f, lab (":1")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::knee, 1 }, "Knee", NormalisableRange<float> (0.0f, 24.0f, 0.1f), 6.0f, lab ("dB")));
    NormalisableRange<float> atkR (0.1f, 300.0f, 0.1f); atkR.setSkewForCentre (5.0f);
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::attack, 1 }, "Attack", atkR, 10.0f, lab ("ms")));
    NormalisableRange<float> relR (10.0f, 2000.0f, 1.0f); relR.setSkewForCentre (200.0f);
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::release, 1 }, "Release", relR, 150.0f, lab ("ms")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid::makeup, 1 }, "Makeup", NormalisableRange<float> (-12.0f, 24.0f, 0.1f), 0.0f, lab ("dB")));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { pid::bypass, 1 }, "Bypass", false));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { pid::matchLvl, 1 }, "Match Level", true));
    return l;
}

bool DynamicsProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && (l.getMainInputChannelSet() == juce::AudioChannelSet::stereo() || l.getMainInputChannelSet() == juce::AudioChannelSet::mono());
}

jpk::dyn::Params DynamicsProcessor::currentParams() const
{
    auto v = [this] (const char* id) { return (double) apvts.getRawParameterValue (id)->load(); };
    jpk::dyn::Params p;
    p.threshold = v (pid::thr); p.ratio = v (pid::ratio); p.knee = v (pid::knee);
    p.attack = v (pid::attack); p.release = v (pid::release);
    p.makeup = 0.0;   // makeup is applied by the product (smoothed), outside the core
    return p;
}

void DynamicsProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    core = std::make_unique<jpk::dyn::Core> (sr);
    core->set (currentParams());
    meter.prepare (sr, 6.0);
    lm.prepare (sr);
    const int n = std::max (16, samplesPerBlock);
    inBuf.setSize (2, n); outBuf.setSize (2, n);
    grBuf.assign ((size_t) n, 0.0f);
    makeupGain = juce::Decibels::decibelsToGain (apvts.getRawParameterValue (pid::makeup)->load());
    sinceReading = 0;
}

void DynamicsProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int nCh = buffer.getNumChannels();
    if (core == nullptr || n > inBuf.getNumSamples())   // host sent a bigger block than announced: stay safe and pass through
        return;

    // mono in is duplicated to both sides
    inBuf.copyFrom (0, 0, buffer, 0, 0, n);
    inBuf.copyFrom (1, 0, buffer, nCh > 1 ? 1 : 0, 0, n);

    const bool bypass = apvts.getRawParameterValue (pid::bypass)->load() > 0.5f;
    if (bypass)
    {
        for (int c = 0; c < 2; ++c) outBuf.copyFrom (c, 0, inBuf, c, 0, n);
        std::fill (grBuf.begin(), grBuf.begin() + n, 0.0f);
    }
    else
    {
        core->set (currentParams());
        jpk::dyn::Taps taps; taps.gr = grBuf.data();
        core->run (inBuf.getReadPointer (0), inBuf.getReadPointer (1), outBuf.getWritePointer (0), outBuf.getWritePointer (1), n, nullptr, nullptr, taps);

        // makeup: 20 ms one-pole smoothing; exactly 1.0 (no multiplication) when it is 0 dB
        const float target = juce::Decibels::decibelsToGain (apvts.getRawParameterValue (pid::makeup)->load());
        const float a = (float) std::exp (-1.0 / (0.020 * sr));
        if (makeupGain != 1.0f || target != 1.0f)
        {
            auto* l = outBuf.getWritePointer (0); auto* r = outBuf.getWritePointer (1);
            for (int i = 0; i < n; ++i)
            {
                makeupGain = target + a * (makeupGain - target);
                l[i] *= makeupGain; r[i] *= makeupGain;
            }
            if (std::abs (makeupGain - target) < 1.0e-6f) makeupGain = target;
        }
    }

    meter.push (inBuf.getReadPointer (0), inBuf.getReadPointer (1), outBuf.getReadPointer (0), outBuf.getReadPointer (1), grBuf.data(), n);
    grNow.store (grBuf[(size_t) n - 1]);
    sinceReading += n;
    if (sinceReading >= (int) (sr * 0.1))
    {
        sinceReading = 0;
        const auto r = meter.result();
        const juce::SpinLock::ScopedTryLockType tl (readLock);
        if (tl.isLocked()) lastReading = r;
    }

    if (compareHeld.load() && ! bypass)   // the input, brought to the loudness of the output so that "louder" does not win
    {
        lm.measure (outBuf, inBuf, 2, n);
        lm.apply (inBuf, 2, n, apvts.getRawParameterValue (pid::matchLvl)->load() > 0.5f);
        for (int c = 0; c < nCh; ++c) buffer.copyFrom (c, 0, inBuf, std::min (c, 1), 0, n);
    }
    else
        for (int c = 0; c < nCh; ++c) buffer.copyFrom (c, 0, outBuf, std::min (c, 1), 0, n);
}

static const std::initializer_list<const char*> kToolIds { pid::thr, pid::ratio, pid::knee, pid::attack, pid::release, pid::makeup, pid::bypass };

void DynamicsProcessor::setMode (jpk::lab::Mode m)
{
    if (m == getMode()) return;
    compareHeld = false;
    if (m == jpk::lab::Mode::Lessons)
    {
        jpk::lab::MyMixSnapshot::save (apvts, uiState, kToolIds);
        modeA = 1; uiState.setProperty ("mode", 1, nullptr);
        for (auto* id : kToolIds)   // lessons start from the defaults (Ratio 1:1 = untouched)
            if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->getDefaultValue());
    }
    else
    {
        modeA = 0; uiState.setProperty ("mode", 0, nullptr);
        jpk::lab::MyMixSnapshot::restore (apvts, uiState);
    }
}

std::vector<jpk::lab::GuideItem> DynamicsProcessor::guideItems() const
{
    using jpk::lab::GuideItem; using jpk::lab::Lamp; using T = jpk::lab::Text;
    std::vector<GuideItem> g;
    const auto r = reading();
    const bool ok = r.valid;
    const int role = getRole();
    const bool busLike = role == (int) jpk::lab::Role::Bus || role == (int) jpk::lab::Role::Mix;
    const float ratio = apvts.getRawParameterValue (pid::ratio)->load();
    const float atk = apvts.getRawParameterValue (pid::attack)->load();
    auto num = [] (float v, int d, const char* u) { return juce::String (v, d) + (u[0] ? juce::String (" ") + u : juce::String()); };

    {   // gain reduction (provisional thresholds)
        GuideItem it { T { "GR（ピーク）", "GR (peak)" }, ok ? num (r.grPk, 1, "dB") : juce::String(), Lamp::Off, {} };
        if (ratio <= 1.0f) { it.reason = T { "Ratio 1:1 は何もしていません", "Ratio 1:1 does nothing" }; }
        else if (ok)
        {
            const float y = busLike ? 3.0f : 6.0f, rd = busLike ? 5.0f : 10.0f;
            if (r.grPk > rd)      { it.lamp = Lamp::Red;    it.reason = busLike ? T { "バスで5 dBを超える圧縮。かかりすぎかも", "Over 5 dB on a bus: probably too much" } : T { "10 dBを超える圧縮。かかりすぎかも", "Over 10 dB: probably too much" }; }
            else if (r.grPk > y)  { it.lamp = Lamp::Yellow; it.reason = busLike ? T { "バスで3 dBを超えています", "Over 3 dB on a bus" } : T { "6 dBを超えています", "Over 6 dB" }; }
            else                  { it.lamp = Lamp::Green; }
        }
        g.push_back (it);
    }
    {   // how much of the time it works
        GuideItem it { T { "圧縮している時間", "Time compressing" }, ok ? num (r.activePct, 0, "%") : juce::String(), Lamp::Off, {} };
        if (ok && ratio > 1.0f)
        {
            if (r.activePct > 98.0f)      { it.lamp = Lamp::Red;    it.reason = T { "ほぼ常時かかっています。Thresholdを上げる", "Almost always on: raise Threshold" }; }
            else if (r.activePct > 90.0f) { it.lamp = Lamp::Yellow; it.reason = T { "ほとんどの時間かかっています", "On most of the time" }; }
            else                          { it.lamp = Lamp::Green; }
        }
        g.push_back (it);
    }
    if ((role == (int) jpk::lab::Role::Kick || role == (int) jpk::lab::Role::Snare) && ok && ratio > 1.0f && atk < 5.0f && r.grPk > 2.0f)
        g.push_back ({ T { "Attack", "Attack" }, num (atk, 1, "ms"), Lamp::Yellow, T { "Kick/Snareで速いAttack：頭のパンチが削れます", "Fast attack on kick/snare: the punch is lost" } });
    return g;
}

void DynamicsProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    juce::ValueTree root ("MSN040Dynamics");
    root.appendChild (apvts.copyState(), nullptr);
    root.appendChild (uiState.createCopy(), nullptr);
    if (auto xml = root.createXml()) copyXmlToBinary (*xml, dest);
}

void DynamicsProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr) return;
    auto root = juce::ValueTree::fromXml (*xml);
    auto p = root.getChildWithName (apvts.state.getType());
    if (p.isValid()) apvts.replaceState (p);
    auto ui = root.getChildWithName ("UI");
    if (ui.isValid()) uiState.copyPropertiesFrom (ui, nullptr);
    // My Mix is what a DAW session opens in (also when it was saved in Lessons: your values come back from the snapshot).
    const auto startMode = jpk::lab::ModePrefs::startMode (wrapperType == wrapperType_Standalone);
    modeA = (int) startMode; uiState.setProperty ("mode", (int) startMode, nullptr);
    compareHeld = false;
    if (startMode == jpk::lab::Mode::MyMix) jpk::lab::MyMixSnapshot::restore (apvts, uiState);
    else if (! jpk::lab::MyMixSnapshot::has (uiState)) jpk::lab::MyMixSnapshot::save (apvts, uiState, kToolIds);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DynamicsProcessor(); }
juce::AudioProcessorEditor* DynamicsProcessor::createEditor() { return new DynamicsEditor (*this); }
