// Copyright (c) Johan Plus Kei, Kazufumi Nishida
#include "PluginEditor.h"

DynamicsEditor::DynamicsEditor (DynamicsProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    const char* ids[6]   { pid::thr, pid::ratio, pid::knee, pid::attack, pid::release, pid::makeup };
    const char* names[6] { "Threshold", "Ratio", "Knee", "Attack", "Release", "Makeup" };
    for (size_t i = 0; i < 6; ++i)
    {
        auto& k = knobs[i];
        k.s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
        k.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ids[i], k.s);
        k.l.setText (names[i], juce::dontSendNotification); k.l.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (k.s); addAndMakeVisible (k.l);
    }
    bypassAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, pid::bypass, bypass);
    addAndMakeVisible (bypass);
    addAndMakeVisible (compare);
    lessons.setToggleState (! proc.isMyMix(), juce::dontSendNotification);
    lessons.onClick = [this] { proc.setMode (lessons.getToggleState() ? jpk::lab::Mode::Lessons : jpk::lab::Mode::MyMix); };
    addAndMakeVisible (lessons);
    for (int r = 0; r < jpk::lab::kNumRoles; ++r) role.addItem (jpk::lab::roleName (r, proc.isJapanese()), r + 1);
    role.setSelectedId (proc.getRole() + 1, juce::dontSendNotification);
    role.onChange = [this] { proc.setRole (role.getSelectedId() - 1); };
    addAndMakeVisible (role);
    setSize (640, 380);
    startTimerHz (15);
}

DynamicsEditor::~DynamicsEditor() { proc.compareHeld = false; }

void DynamicsEditor::timerCallback()
{
    grDb = proc.grNowDb();
    guide = proc.guideItems();
    lessons.setToggleState (! proc.isMyMix(), juce::dontSendNotification);
    proc.compareHeld = compare.isDown();
    repaint();
}

void DynamicsEditor::resized()
{
    auto r = getLocalBounds().reduced (12);
    auto top = r.removeFromTop (28);
    lessons.setBounds (top.removeFromLeft (90)); role.setBounds (top.removeFromLeft (110).reduced (4, 0));
    bypass.setBounds (top.removeFromLeft (90)); compare.setBounds (top.removeFromLeft (230));
    auto row = r.removeFromTop (150);
    const int w = row.getWidth() / 6;
    for (auto& k : knobs) { auto c = row.removeFromLeft (w); k.l.setBounds (c.removeFromTop (20)); k.s.setBounds (c); }
    r.removeFromTop (10);
    guideArea = r;
}

void DynamicsEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1b1e24));
    g.setColour (juce::Colours::white);
    g.setFont (13.0f);
    const bool ja = proc.isJapanese();
    auto a = guideArea;
    g.drawText (juce::String ("MSN040 Dynamics — Compressor    GR ") + juce::String (grDb, 1) + " dB", a.removeFromTop (22), juce::Justification::left);
    if (! proc.isMyMix())
    {
        g.drawText (ja ? "練習（Lessons）は準備中です。" : "Lessons: coming soon.", a, juce::Justification::topLeft);
        return;
    }
    for (auto& it : guide)
    {
        auto line = a.removeFromTop (22);
        g.setColour (jpk::lab::lampColour (it.lamp)); g.fillEllipse (line.removeFromLeft (16).toFloat().reduced (3));
        g.setColour (juce::Colours::white);
        g.drawText (it.name.get (ja) + "  " + it.value + (it.reason.ja[0] ? "   " + it.reason.get (ja) : juce::String()), line, juce::Justification::left);
    }
}
