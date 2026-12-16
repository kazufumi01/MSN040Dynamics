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
    for (size_t i = 0; i < dm::missions().size(); ++i)
        missionBox.addItem (juce::String (dm::missions()[i].code) + "  " + dm::missions()[i].title.get (proc.isJapanese()), (int) i + 1);
    missionBox.setSelectedId (proc.getMission() + 1, juce::dontSendNotification);
    missionBox.onChange = [this] { proc.setMission (missionBox.getSelectedId() - 1); };
    for (int s = 0; s < StemSynth::kNumVariations; ++s) styleBox.addItem (StemSynth::variationShort (s), s + 1);
    styleBox.setSelectedId (proc.getStyle() + 1, juce::dontSendNotification);
    styleBox.onChange = [this] { proc.setStyle (styleBox.getSelectedId() - 1); };
    for (int l = 0; l < jpk::lab::kNumLevels; ++l) levelBox.addItem (jpk::lab::levelName (l, proc.isJapanese()), l + 1);
    levelBox.setSelectedId (proc.getLevel() + 1, juce::dontSendNotification);
    levelBox.onChange = [this] { proc.setLevel (levelBox.getSelectedId() - 1); };
    play.onClick = [this] { proc.setPlaying (! proc.isPlaying()); };
    judgeBtn.setButtonText (proc.isJapanese() ? "判定する" : "Judge"); judgeBtn.onClick = [this] { proc.judge(); };
    hintBtn.setButtonText (proc.isJapanese() ? "ヒント" : "Hint"); hintBtn.onClick = [this] { proc.openHint(); };
    retryBtn.setButtonText (proc.isJapanese() ? "最初から" : "Retry"); retryBtn.onClick = [this] { proc.retry(); };
    for (auto* c : std::initializer_list<juce::Component*> { &missionBox, &styleBox, &levelBox, &play, &judgeBtn, &hintBtn, &retryBtn }) addAndMakeVisible (c);
    syncLessonsUi();
    setSize (720, 520);
    startTimerHz (15);
}

DynamicsEditor::~DynamicsEditor() { proc.compareHeld = false; }

void DynamicsEditor::syncLessonsUi()
{
    const bool les = ! proc.isMyMix();
    for (auto* c : std::initializer_list<juce::Component*> { &missionBox, &styleBox, &levelBox, &play, &judgeBtn, &hintBtn, &retryBtn }) c->setVisible (les);
    role.setVisible (! les); compare.setVisible (! les);
    const char* ids[6] { pid::thr, pid::ratio, pid::knee, pid::attack, pid::release, pid::makeup };
    for (size_t i = 0; i < 6; ++i) knobs[i].s.setEnabled (proc.toolFree (ids[i]));
    play.setButtonText (proc.isPlaying() ? "Stop" : "Play");
}

void DynamicsEditor::timerCallback()
{
    if ((! proc.isMyMix()) != lastLessons) { lastLessons = ! proc.isMyMix(); resized(); }
    syncLessonsUi();
    if (proc.isMyMix() != ! lessons.getToggleState()) lessons.setToggleState (! proc.isMyMix(), juce::dontSendNotification);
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
    if (! proc.isMyMix())
    {
        auto lr = r.removeFromTop (28);
        missionBox.setBounds (lr.removeFromLeft (330)); styleBox.setBounds (lr.removeFromLeft (100).reduced (4, 0)); levelBox.setBounds (lr.removeFromLeft (90).reduced (4, 0));
        play.setBounds (lr.removeFromLeft (60).reduced (2, 0)); judgeBtn.setBounds (lr.removeFromLeft (80).reduced (2, 0));
        hintBtn.setBounds (lr.removeFromLeft (70).reduced (2, 0)); retryBtn.setBounds (lr.removeFromLeft (80).reduced (2, 0));
        r.removeFromTop (6);
    }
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
        const auto& m = proc.mission();
        g.drawFittedText (m.task.get (ja), a.removeFromTop (40), juce::Justification::topLeft, 2);
        auto drawScore = [&] (const jpk::lab::ScoreResult& sc, bool final)
        {
            if (! sc.valid) { g.setColour (juce::Colours::grey); g.drawText (ja ? "再生して、数字が出るまで待ってください" : "Play and wait for the numbers", a.removeFromTop (22), juce::Justification::left); return; }
            for (auto& it : sc.items)
            {
                auto line = a.removeFromTop (22);
                g.setColour (it.ok() ? jpk::lab::lampColour (jpk::lab::Lamp::Green) : jpk::lab::lampColour (jpk::lab::Lamp::Red)); g.fillEllipse (line.removeFromLeft (16).toFloat().reduced (3));
                g.setColour (juce::Colours::white);
                g.drawText (it.name.get (ja) + "  " + juce::String (it.yours, 2) + "  (" + juce::String (it.reference, 2) + " ± " + juce::String (it.tolerance, 2) + " " + it.unit + ")", line, juce::Justification::left);
            }
            if (final) { g.setColour (sc.passed ? jpk::lab::lampColour (jpk::lab::Lamp::Green) : jpk::lab::lampColour (jpk::lab::Lamp::Yellow));
                         g.drawText ((sc.passed ? (ja ? "合格  " : "Passed  ") : (ja ? "もう少し  " : "Not yet  ")) + juce::String ((int) sc.score) + " / 100", a.removeFromTop (24), juce::Justification::left); }
        };
        if (proc.hasJudged) drawScore (proc.judged, true); else drawScore (proc.currentScore(), false);
        for (int h = 0; h < proc.hints.opened; ++h) { g.setColour (juce::Colour (0xffe8c15a)); g.drawFittedText (juce::String (h + 1) + ". " + m.hints[(size_t) h].get (ja), a.removeFromTop (34), juce::Justification::topLeft, 2); }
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
