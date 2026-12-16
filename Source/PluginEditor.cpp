// Copyright (c) Johan Plus Kei, Kazufumi Nishida
#include "PluginEditor.h"

namespace
{
inline juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
// static transfer curve (output dB for an input dB) with a soft knee
float curveOut (float x, float T, float R, float W)
{
    if (R <= 1.0f) return x;
    if (W > 0.0f && x > T - 0.5f * W && x < T + 0.5f * W) { const float d = x - T + 0.5f * W; return x + (1.0f / R - 1.0f) * d * d / (2.0f * W); }
    return x <= T ? x : T + (x - T) / R;
}
}

void TraceView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (ui::kPanel); g.fillRoundedRectangle (r, 8.0f);
    auto a = r.reduced (10.0f, 22.0f); a.removeFromLeft (26.0f);
    g.setColour (ui::kMuted); g.setFont (ui::uiFont (10.0f));
    g.drawText (U("Level (dBFS) / Gain Reduction (dB)  — 6 s"), getLocalBounds().removeFromTop (20).reduced (10, 0), juce::Justification::centredLeft);
    auto yOf = [&] (float db) { return a.getBottom() - a.getHeight() * juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f); };
    for (int db = -60; db <= 0; db += 12)
    {
        g.setColour (ui::kLine); g.drawHorizontalLine ((int) yOf ((float) db), a.getX(), a.getRight());
        g.setColour (ui::kMuted); g.drawText (juce::String (db), juce::Rectangle<float> (r.getX() + 2.0f, yOf ((float) db) - 7.0f, 30.0f, 14.0f), juce::Justification::centredRight);
    }
    const float dx = a.getWidth() / (float) (DynamicsProcessor::kTrace - 1);
    // GR hangs from the top, 0 .. 20 dB over the upper half
    juce::Path grP; grP.startNewSubPath (a.getX(), a.getY());
    for (int i = 0; i < DynamicsProcessor::kTrace; ++i) grP.lineTo (a.getX() + dx * (float) i, a.getY() + juce::jlimit (0.0f, 20.0f, gr[(size_t) i]) / 20.0f * a.getHeight() * 0.5f);
    grP.lineTo (a.getRight(), a.getY()); grP.closeSubPath();
    g.setColour (ui::kDirty.withAlpha (0.55f)); g.fillPath (grP);
    auto line = [&] (const std::array<float, DynamicsProcessor::kTrace>& v, juce::Colour c, float w)
    {
        juce::Path p;
        for (int i = 0; i < DynamicsProcessor::kTrace; ++i) { const float x = a.getX() + dx * (float) i, y = yOf (v[(size_t) i]); if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y); }
        g.setColour (c); g.strokePath (p, juce::PathStrokeType (w));
    };
    line (in, ui::kClean.withAlpha (0.8f), 1.2f);
    line (out, ui::kAccent, 1.6f);
    g.setFont (ui::uiFont (10.0f));
    g.setColour (ui::kClean); g.drawText ("in", juce::Rectangle<float> (a.getRight() - 120.0f, r.getY() + 2.0f, 30.0f, 16.0f), juce::Justification::centredRight);
    g.setColour (ui::kAccent); g.drawText ("out", juce::Rectangle<float> (a.getRight() - 90.0f, r.getY() + 2.0f, 30.0f, 16.0f), juce::Justification::centredRight);
    g.setColour (ui::kDirty); g.drawText ("GR", juce::Rectangle<float> (a.getRight() - 60.0f, r.getY() + 2.0f, 30.0f, 16.0f), juce::Justification::centredRight);
}

void CurveView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (ui::kPanel); g.fillRoundedRectangle (r, 8.0f);
    g.setColour (ui::kMuted); g.setFont (ui::uiFont (10.0f));
    g.drawText (U("In → Out (dB)"), getLocalBounds().removeFromTop (20).reduced (10, 0), juce::Justification::centredLeft);
    auto a = r.reduced (14.0f, 24.0f).withTrimmedBottom (4.0f);
    const float side = std::min (a.getWidth(), a.getHeight());
    a = a.withSizeKeepingCentre (side, side);
    auto xOf = [&] (float db) { return a.getX() + a.getWidth() * (db + 60.0f) / 60.0f; };
    auto yOf = [&] (float db) { return a.getBottom() - a.getHeight() * (db + 60.0f) / 60.0f; };
    for (int db = -60; db <= 0; db += 12)
    {
        g.setColour (ui::kLine); g.drawVerticalLine ((int) xOf ((float) db), a.getY(), a.getBottom()); g.drawHorizontalLine ((int) yOf ((float) db), a.getX(), a.getRight());
    }
    g.setColour (ui::kClean.withAlpha (0.5f)); g.drawLine (xOf (-60.0f), yOf (-60.0f), xOf (0.0f), yOf (0.0f), 1.0f);   // 1:1
    const float T = proc.apvts.getRawParameterValue (pid::thr)->load(), R = proc.apvts.getRawParameterValue (pid::ratio)->load(), W = proc.apvts.getRawParameterValue (pid::knee)->load();
    const bool locked = ! proc.toolFree (pid::ratio);
    juce::Path p; bool first = true;
    for (float x = -60.0f; x <= 0.0f; x += 0.5f)
    {
        const float o = curveOut (x, proc.effective2 (pid::thr), proc.effective2 (pid::ratio), proc.effective2 (pid::knee));
        const float px = xOf (x), py = yOf (juce::jlimit (-60.0f, 0.0f, o));
        if (first) { p.startNewSubPath (px, py); first = false; } else p.lineTo (px, py);
    }
    juce::ignoreUnused (T, R, W, locked);
    g.setColour (ui::kAccent); g.strokePath (p, juce::PathStrokeType (2.0f));
    const float tx = xOf (proc.effective2 (pid::thr));
    g.setColour (ui::kGold.withAlpha (0.6f)); g.drawVerticalLine ((int) tx, a.getY(), a.getBottom());
    if (lastIn > -60.0f)   // where the signal is now
    {
        const float o = curveOut (lastIn, proc.effective2 (pid::thr), proc.effective2 (pid::ratio), proc.effective2 (pid::knee));
        g.setColour (ui::kText); g.fillEllipse (xOf (lastIn) - 4.0f, yOf (juce::jlimit (-60.0f, 0.0f, o)) - 4.0f, 8.0f, 8.0f);
    }
}

//==============================================================================
DynamicsEditor::DynamicsEditor (DynamicsProcessor& p) : AudioProcessorEditor (p), proc (p), trace (p), curve (p)
{
    setLookAndFeel (&lnf);
    const bool ja = proc.isJapanese();
    addAndMakeVisible (trace); addAndMakeVisible (curve);
    const char* ids[6]   { pid::thr, pid::ratio, pid::knee, pid::attack, pid::release, pid::makeup };
    const char* names[6] { "Threshold", "Ratio", "Knee", "Attack", "Release", "Makeup" };
    for (size_t i = 0; i < 6; ++i)
    {
        auto& k = knobs[i];
        k.s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 20);
        k.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ids[i], k.s);
        k.l.setText (names[i], juce::dontSendNotification); k.l.setJustificationType (juce::Justification::centred); k.l.setFont (ui::uiFont (11.0f, true));
        addAndMakeVisible (k.s); addAndMakeVisible (k.l);
    }
    bypassAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, pid::bypass, bypass);
    addAndMakeVisible (bypass);
    modeBtn.setClickingTogglesState (false);
    modeBtn.onClick = [this] { proc.setMode (proc.isMyMix() ? jpk::lab::Mode::Lessons : jpk::lab::Mode::MyMix); };
    addAndMakeVisible (modeBtn);
    hearBtn.setButtonText (ja ? U("押して処理前を聴く") : "Hold: hear input"); addAndMakeVisible (hearBtn);
    for (int r = 0; r < jpk::lab::kNumRoles; ++r) role.addItem (U (jpk::lab::roleName (r, ja)), r + 1);
    role.setSelectedId (proc.getRole() + 1, juce::dontSendNotification);
    role.onChange = [this] { proc.setRole (role.getSelectedId() - 1); };
    addAndMakeVisible (role);
    for (size_t i = 0; i < dm::missions().size(); ++i)
        missionBox.addItem (juce::String (dm::missions()[i].code) + "  " + dm::missions()[i].title.get (ja), (int) i + 1);
    missionBox.setSelectedId (proc.getMission() + 1, juce::dontSendNotification);
    missionBox.onChange = [this] { proc.setMission (missionBox.getSelectedId() - 1); };
    for (int s = 0; s < StemSynth::kNumVariations; ++s) styleBox.addItem (StemSynth::variationShort (s), s + 1);
    styleBox.setSelectedId (proc.getStyle() + 1, juce::dontSendNotification);
    styleBox.onChange = [this] { proc.setStyle (styleBox.getSelectedId() - 1); };
    for (int l = 0; l < jpk::lab::kNumLevels; ++l) levelBox.addItem (U (jpk::lab::levelName (l, ja)), l + 1);
    levelBox.setSelectedId (proc.getLevel() + 1, juce::dontSendNotification);
    levelBox.onChange = [this] { proc.setLevel (levelBox.getSelectedId() - 1); };
    play.onClick = [this] { proc.setPlaying (! proc.isPlaying()); };
    judgeBtn.setButtonText (ja ? U("判定する") : "Judge"); judgeBtn.onClick = [this] { proc.judge(); };
    hintBtn.setButtonText (ja ? U("ヒント") : "Hint"); hintBtn.onClick = [this] { proc.openHint(); };
    retryBtn.setButtonText (ja ? U("最初から") : "Retry"); retryBtn.onClick = [this] { proc.retry(); };
    for (auto* c : std::initializer_list<juce::Component*> { &play, &judgeBtn, &hintBtn, &retryBtn, &missionBox, &styleBox, &levelBox }) addChildComponent (c);
    setSize (kW, kH);
    syncMode();
    startTimerHz (20);
}

DynamicsEditor::~DynamicsEditor() { proc.compareHeld = false; setLookAndFeel (nullptr); }

void DynamicsEditor::syncMode()
{
    const bool les = ! proc.isMyMix(), ja = proc.isJapanese();
    modeBtn.setButtonText (les ? (ja ? U("自分の曲へ") : "To My Mix") : (ja ? U("練習へ") : "To Lessons"));
    for (auto* c : std::initializer_list<juce::Component*> { &play, &judgeBtn, &hintBtn, &retryBtn, &missionBox, &styleBox, &levelBox }) c->setVisible (les);
    role.setVisible (! les); hearBtn.setVisible (! les);
    const char* ids[6] { pid::thr, pid::ratio, pid::knee, pid::attack, pid::release, pid::makeup };
    for (size_t i = 0; i < 6; ++i) { knobs[i].s.setEnabled (proc.toolFree (ids[i])); knobs[i].l.setAlpha (proc.toolFree (ids[i]) ? 1.0f : 0.4f); }
    play.setButtonText (proc.isPlaying() ? (ja ? U("停止") : "Stop") : (ja ? U("再生") : "Play"));
    if (les && missionBox.getSelectedId() != proc.getMission() + 1) missionBox.setSelectedId (proc.getMission() + 1, juce::dontSendNotification);
    if (les && styleBox.getSelectedId() != proc.getStyle() + 1) styleBox.setSelectedId (proc.getStyle() + 1, juce::dontSendNotification);
    shownLessons = les; shownMission = proc.getMission();
    resized();
}

void DynamicsEditor::timerCallback()
{
    if ((! proc.isMyMix()) != shownLessons || proc.getMission() != shownMission) syncMode();
    else { play.setButtonText (proc.isPlaying() ? (proc.isJapanese() ? U("停止") : "Stop") : (proc.isJapanese() ? U("再生") : "Play")); }
    proc.compareHeld = hearBtn.isVisible() && hearBtn.isDown();
    trace.update();
    const auto r = proc.reading();
    (void) r;
    curve.update (proc.latestInputDb());
    if (proc.isMyMix()) guide = proc.guideItems();
    repaint (infoArea);
}

void DynamicsEditor::resized()
{
    auto r = getLocalBounds().reduced (12);
    auto head = r.removeFromTop (32);
    modeBtn.setBounds (head.removeFromRight (110)); head.removeFromRight (8);
    bypass.setBounds (head.removeFromRight (90));
    r.removeFromTop (6);
    auto row2 = r.removeFromTop (28);
    if (proc.isMyMix())
    {
        role.setBounds (row2.removeFromLeft (110)); row2.removeFromLeft (8);
        hearBtn.setBounds (row2.removeFromLeft (170)); row2.removeFromLeft (8);
    }
    else
    {
        missionBox.setBounds (row2.removeFromLeft (250)); row2.removeFromLeft (6);
        styleBox.setBounds (row2.removeFromLeft (84)); row2.removeFromLeft (6);
        levelBox.setBounds (row2.removeFromLeft (76)); row2.removeFromLeft (6);
        play.setBounds (row2.removeFromLeft (58)); row2.removeFromLeft (4);
        judgeBtn.setBounds (row2.removeFromLeft (76)); row2.removeFromLeft (4);
        hintBtn.setBounds (row2.removeFromLeft (64)); row2.removeFromLeft (4);
        retryBtn.setBounds (row2.removeFromLeft (70));
    }
    r.removeFromTop (8);
    auto mid = r.removeFromTop (190);
    curve.setBounds (mid.removeFromRight (230)); mid.removeFromRight (8);
    trace.setBounds (mid);
    r.removeFromTop (8);
    auto krow = r.removeFromTop (136);
    const int w = krow.getWidth() / 6;
    for (auto& k : knobs) { auto c = krow.removeFromLeft (w); k.l.setBounds (c.removeFromTop (18)); k.s.setBounds (c); }
    r.removeFromTop (8);
    infoArea = r;
}

void DynamicsEditor::paint (juce::Graphics& g)
{
    g.fillAll (ui::kBg);
    const bool ja = proc.isJapanese();
    g.setColour (ui::kText); g.setFont (ui::uiFont (15.0f, true));
    g.drawText (U("Mix Study Note 040  Dynamics — Compressor"), 12, 12, 480, 32, juce::Justification::centredLeft);
    auto a = infoArea.toFloat();
    g.setColour (ui::kPanel); g.fillRoundedRectangle (a, 8.0f);
    auto in = infoArea.reduced (12, 8);
    g.setFont (ui::uiFont (11.5f));
    if (proc.isMyMix())
    {
        g.setColour (ui::kMuted); g.drawText (ja ? U("自分の曲：数字は目安です（点数なし）。Ratio 1:1 は何もしません。") : "My Mix: numbers are guides, there is no score. Ratio 1:1 does nothing.", in.removeFromTop (20), juce::Justification::centredLeft);
        for (auto& it : guide)
        {
            auto line = in.removeFromTop (24);
            g.setColour (jpk::lab::lampColour (it.lamp)); g.fillEllipse (line.removeFromLeft (18).toFloat().reduced (4));
            g.setColour (ui::kText); g.drawText (it.name.get (ja) + "   " + it.value, line.removeFromLeft (300), juce::Justification::centredLeft);
            g.setColour (ui::kGold); g.drawText (it.lamp == jpk::lab::Lamp::Off || it.lamp == jpk::lab::Lamp::Green ? juce::String() : it.reason.get (ja), line, juce::Justification::centredLeft);
        }
        return;
    }
    const auto& m = proc.mission();
    g.setColour (ui::kText); g.drawFittedText (m.task.get (ja), in.removeFromTop (38), juce::Justification::topLeft, 2);
    auto drawScore = [&] (const jpk::lab::ScoreResult& sc, bool final)
    {
        if (! sc.valid)
        {
            g.setColour (ui::kMuted);
            g.drawText (proc.isPlaying() ? (ja ? U("数字が出るまで少し待ってください") : "Wait a moment for the numbers") : (ja ? U("［再生］を押してください") : "Press Play"), in.removeFromTop (24), juce::Justification::centredLeft);
            return;
        }
        for (auto& it : sc.items)
        {
            auto line = in.removeFromTop (24);
            g.setColour (it.ok() ? jpk::lab::lampColour (jpk::lab::Lamp::Green) : jpk::lab::lampColour (jpk::lab::Lamp::Red)); g.fillEllipse (line.removeFromLeft (18).toFloat().reduced (4));
            g.setColour (ui::kText);
            g.drawText (it.name.get (ja) + "   " + juce::String (it.yours, 2) + " " + it.unit + "   (" + juce::String (it.reference, 2) + U(" ± ") + juce::String (it.tolerance, 2) + ")", line, juce::Justification::centredLeft);
        }
        if (final)
        {
            g.setColour (sc.passed ? ui::kPass : ui::kGold);
            g.drawText ((sc.passed ? (ja ? U("合格  ") : "Passed  ") : (ja ? U("もう少し  ") : "Not yet  ")) + juce::String ((int) sc.score) + " / 100", in.removeFromTop (24), juce::Justification::centredLeft);
        }
    };
    if (proc.hasJudged) drawScore (proc.judged, true); else drawScore (proc.currentScore(), false);
    for (int h = 0; h < proc.hints.opened; ++h) { g.setColour (ui::kHint); g.drawFittedText (juce::String (h + 1) + ". " + m.hints[(size_t) h].get (ja), in.removeFromTop (34), juce::Justification::topLeft, 2); }
}

juce::AudioProcessorEditor* DynamicsProcessor::createEditor() { return new DynamicsEditor (*this); }
