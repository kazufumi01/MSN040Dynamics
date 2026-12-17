// Copyright (c) Johan Plus Kei, Kazufumi Nishida
#include "PluginEditor.h"

using namespace ui;
static const juce::Colour kWell (0xff0c0f14);
static const juce::Colour kAmber (0xffe8c15a);

namespace
{
juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
juce::String num (double v, int d) { return d <= 0 ? juce::String (juce::roundToInt (v)) : juce::String (v, d); }

void drawPanelSurface (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour fill = ui::kPanel, juce::Colour accent = ui::kAccent)
{
    if (r.isEmpty()) return;
    g.setColour (fill); g.fillRoundedRectangle (r, 9.0f);
    g.setColour (ui::kLine.brighter (0.12f)); g.drawRoundedRectangle (r.reduced (0.5f), 9.0f, 1.0f);
    g.setColour (accent.withAlpha (0.85f));
    g.fillRoundedRectangle (juce::Rectangle<float> (r.getX() + 1.0f, r.getY() + 10.0f, 3.0f, r.getHeight() - 20.0f), 1.5f);
}

void drawPill (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& text, juce::Colour colour, const juce::Font& font)
{
    if (r.isEmpty()) return;
    g.setColour (colour.withAlpha (0.14f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (colour.withAlpha (0.75f)); g.drawRoundedRectangle (r.reduced (0.5f), r.getHeight() * 0.5f, 1.0f);
    g.setColour (colour); g.setFont (font);
    g.drawFittedText (text, r.toNearestInt().reduced (8, 1), juce::Justification::centred, 1);
}

void drawEyebrow (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& text)
{
    g.setColour (ui::kMuted); g.setFont (ui::uiFont (10.5f, true));
    g.drawText (text.toUpperCase(), r, juce::Justification::centredLeft);
}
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
    g.drawText (u8 ("Level (dBFS) / Gain Reduction (dB)  — 6 s"), getLocalBounds().removeFromTop (20).reduced (10, 0), juce::Justification::centredLeft);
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
    g.drawText (u8 ("In → Out (dB)"), getLocalBounds().removeFromTop (20).reduced (10, 0), juce::Justification::centredLeft);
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
DynamicsView::DynamicsView (DynamicsProcessor& p) : proc (p), trace (p), curve (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (trace); addAndMakeVisible (curve);

    addAndMakeVisible (missionBox);
    missionBox.onChange = [this] { const int i = missionBox.getSelectedId() - 1; if (i >= 0 && i != proc.getMission()) { proc.setMission (i); refreshTexts(); } };
    addAndMakeVisible (levelBox);
    levelBox.onChange = [this] { proc.setLevel (levelBox.getSelectedId() - 1); refreshTexts(); };
    retryBtn.onClick = [this] { proc.retry(); refreshTexts(); };
    prevBtn.onClick  = [this] { if (proc.getMission() > 0) { proc.setMission (proc.getMission() - 1); refreshTexts(); } };
    nextBtn.onClick  = [this] { proc.setMission ((proc.getMission() + 1) % (int) dm::missions().size()); refreshTexts(); };
    revealBtn.setClickingTogglesState (true);
    revealBtn.onClick = [this] { proc.revealed = revealBtn.getToggleState(); refreshTexts(); };
    langBtn.onClick  = [this] { proc.setJapanese (! proc.isJapanese()); refreshTexts(); };
    hintBtn.onClick  = [this] { proc.openHint(); refreshTexts(); };
    for (auto* b : { &prevBtn, &retryBtn, &nextBtn, &revealBtn, &langBtn, &hintBtn }) { b->setWantsKeyboardFocus (false); addAndMakeVisible (b); }
    judgeBtn.setWantsKeyboardFocus (false); judgeBtn.onClick = [this] { judge(); }; addAndMakeVisible (judgeBtn);
    liveBtn.setWantsKeyboardFocus (false);
    liveBtn.onClick = [this] { proc.setLiveScore (liveBtn.getToggleState()); refreshTexts(); };
    addAndMakeVisible (liveBtn);
    addAndMakeVisible (zoom);
    for (auto* b : { &modeMyBtn, &modeLessonBtn }) { b->setWantsKeyboardFocus (false); b->setClickingTogglesState (false); addAndMakeVisible (b); }
    modeMyBtn.onClick = [this] { proc.setMode (jpk::lab::Mode::MyMix); applyMode(); };
    modeLessonBtn.onClick = [this] { proc.setMode (jpk::lab::Mode::Lessons); applyMode(); };
    compareBtn.setWantsKeyboardFocus (false);
    compareBtn.onStateChange = [this] { proc.compareHeld = compareBtn.isDown(); };
    addAndMakeVisible (compareBtn);
    roleBox.setWantsKeyboardFocus (false); roleBox.onChange = [this] { proc.setRole (roleBox.getSelectedId() - 1); };
    addAndMakeVisible (roleBox);
    for (int s = 0; s < StemSynth::kNumVariations; ++s) styleBox.addItem (StemSynth::variationName (s, true), s + 1);
    styleBox.setSelectedId (proc.getStyle() + 1, juce::dontSendNotification);
    styleBox.onChange = [this] { proc.setStyle (styleBox.getSelectedId() - 1); refreshTexts(); };
    addAndMakeVisible (styleBox);
    playBtn.setWantsKeyboardFocus (false); playBtn.onClick = [this] { proc.setPlaying (! proc.isPlaying()); };
    addAndMakeVisible (playBtn);
    matchBtn.setWantsKeyboardFocus (false);
    matchBtn.onClick = [this] { if (auto* pr = proc.apvts.getParameter (pid::matchLvl)) pr->setValueNotifyingHost (pr->getValue() > 0.5f ? 0.0f : 1.0f); };
    addAndMakeVisible (matchBtn);

    const char* ids[6] { pid::thr, pid::ratio, pid::knee, pid::attack, pid::release, pid::makeup };
    const char* names[6] { "THRESHOLD", "RATIO", "KNEE", "ATTACK", "RELEASE", "MAKEUP" };
    const double defs[6] { 0.0, 1.0, 6.0, 10.0, 150.0, 0.0 };
    for (size_t i = 0; i < 6; ++i)
    {
        auto& k = knobs[i];
        k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 74, 22);
        k.setWantsKeyboardFocus (false);
        k.setDoubleClickReturnValue (true, defs[i]);
        knobLabels[i].setFont (uiFont (11.0f, true)); knobLabels[i].setJustificationType (juce::Justification::centred);
        knobLabels[i].setColour (juce::Label::textColourId, kMuted); knobLabels[i].setText (names[i], juce::dontSendNotification);
        addAndMakeVisible (k); addAndMakeVisible (knobLabels[i]);
        knobAtt[i] = std::make_unique<SA> (proc.apvts, ids[i], k);
    }
    addAndMakeVisible (bypassBtn);
    bypassAtt = std::make_unique<BA> (proc.apvts, pid::bypass, bypassBtn);

    lastHash = toolsHash();
    refreshTexts();
    startTimerHz (30);
}

DynamicsView::~DynamicsView() { proc.compareHeld = false; stopTimer(); setLookAndFeel (nullptr); }

void DynamicsView::refreshMissionBox()
{
    missionBox.clear (juce::dontSendNotification);
    for (size_t i = 0; i < dm::missions().size(); ++i)
    {
        const auto& m = dm::missions()[i];
        missionBox.addItem ((proc.getProgress().isPassed (m.code) ? u8 ("✓ ") : juce::String ("    ")) + m.code + "  " + m.title.get (ja()), (int) i + 1);
    }
    missionBox.setSelectedId (proc.getMission() + 1, juce::dontSendNotification);
}

void DynamicsView::refreshTexts()
{
    const bool j = ja();
    refreshMissionBox();
    levelBox.clear (juce::dontSendNotification);
    for (int i = 0; i < 3; ++i) levelBox.addItem (u8 (jpk::lab::levelName (i, j)), i + 1);
    levelBox.setSelectedId (proc.getLevel() + 1, juce::dontSendNotification);
    retryBtn.setButtonText (tr ("やり直し", "Retry"));
    retryBtn.setTooltip (tr ("同じ素材のまま、ツールを最初の値に戻す", "Same material, tools back to their start values"));
    nextBtn.setButtonText (tr ("次へ ▶", "Next ▶"));
    prevBtn.setButtonText (tr ("◀ 戻る", "◀ Prev"));
    prevBtn.setTooltip (tr ("前のレッスンに戻る", "Back to the previous lesson"));
    prevBtn.setEnabled (proc.getMission() > 0);
    revealBtn.setButtonText (tr ("答え合わせ", "Reveal"));
    revealBtn.setToggleState (proc.revealed, juce::dontSendNotification);
    langBtn.setButtonText (j ? "EN" : u8 ("日本語"));
    hintBtn.setButtonText (tr ("ヒントを見る", "Show hint") + " (" + juce::String (proc.hints.opened) + "/3)");
    hintBtn.setEnabled (proc.hints.canOpenMore());
    matchBtn.setButtonText (tr ("音量をそろえる", "Match level"));
    bypassBtn.setButtonText (tr ("Bypass（処理なしと聴き比べ）", "Bypass (compare with the original)"));
    liveBtn.setButtonText (tr ("点数を常に表示", "Always show score"));
    liveBtn.setToggleState (proc.isLiveScore(), juce::dontSendNotification);
    judgeBtn.setButtonText (tr ("判定する", "Judge"));
    styleBox.clear (juce::dontSendNotification);
    for (int s = 0; s < StemSynth::kNumVariations; ++s) styleBox.addItem (StemSynth::variationName (s, j), s + 1);
    styleBox.setSelectedId (proc.getStyle() + 1, juce::dontSendNotification);
    modeMyBtn.setButtonText (u8 (jpk::lab::modeName (jpk::lab::Mode::MyMix, j)));
    modeLessonBtn.setButtonText (u8 (jpk::lab::modeName (jpk::lab::Mode::Lessons, j)));
    modeMyBtn.setTooltip (tr ("自分の曲：DAW の入力にそのままかかります。判定・点数はありません", "My Mix: runs on the DAW input as a real processor. No judging, no score"));
    modeLessonBtn.setTooltip (tr ("練習：ミッションと判定。自分の曲の設定は退避され、戻ると元に戻ります", "Lessons: missions and judging. Your settings are kept and come back with My Mix"));
    compareBtn.setButtonText (tr ("押して処理前を聴く", "Hold: hear input"));
    compareBtn.setTooltip (tr ("押している間だけ処理前の音を出します（音量は処理後にそろえます）", "While held you hear the input (level matched to the output)"));
    roleBox.clear (juce::dontSendNotification);
    for (int i = 0; i < jpk::lab::kNumRoles; ++i) roleBox.addItem (u8 (jpk::lab::roleName (i, j)), i + 1);
    roleBox.setSelectedId (proc.getRole() + 1, juce::dontSendNotification);
    roleBox.setTooltip (tr ("このトラックの役割。ガイドのランプに使います", "Role of this track, used by the guide lamps"));
    applyMode();
    resized();
    repaint();
}

// Visibility of everything that belongs to one mode only.
void DynamicsView::applyMode()
{
    const bool mm = proc.isMyMix();
    lastMode = mm ? 0 : 1;
    modeMyBtn.setToggleState (mm, juce::dontSendNotification);
    modeLessonBtn.setToggleState (! mm, juce::dontSendNotification);
    for (auto* c : std::initializer_list<juce::Component*> { &prevBtn, &missionBox, &levelBox, &retryBtn, &nextBtn, &revealBtn, &judgeBtn, &liveBtn, &hintBtn, &styleBox, &playBtn })
        c->setVisible (! mm);
    judgeBtn.setVisible (! mm && ! proc.isLiveScore());
    compareBtn.setVisible (mm); roleBox.setVisible (mm);
    const char* ids[6] { pid::thr, pid::ratio, pid::knee, pid::attack, pid::release, pid::makeup };
    for (size_t i = 0; i < 6; ++i) { const bool f = proc.toolFree (ids[i]); knobs[i].setEnabled (f); knobLabels[i].setAlpha (f ? 1.0f : 0.4f); }
    resized(); repaint();
}

void DynamicsView::judge()
{
    const double now = juce::Time::getMillisecondCounterHiRes(), ready = proc.lastToolChange + 6500.0;   // the 6 s measuring window must settle
    if (now < ready) { proc.judgePendingAt = ready; repaint(); return; }
    proc.judge();
    repaint();
}

float DynamicsView::toolsHash() const
{
    float h = 0.0f, k = 1.0f;
    for (auto* id : { pid::thr, pid::ratio, pid::knee, pid::attack, pid::release, pid::makeup, pid::bypass }) { h += k * proc.apvts.getRawParameterValue (id)->load(); k *= 1.37f; }
    return h;
}

void DynamicsView::timerCallback()
{
    if (lastMode != (proc.isMyMix() ? 0 : 1) || proc.getMission() != lastMission) { lastMission = proc.getMission(); refreshTexts(); }
    if (proc.isMyMix()) guide = proc.guideItems();
    reading = proc.reading(); onsets = proc.onsetReading();
    score = proc.currentScore();
    const double now = juce::Time::getMillisecondCounterHiRes();
    const float h = toolsHash();
    if (h != lastHash) { lastHash = h; proc.lastToolChange = now; if (proc.hasJudged) proc.judgedStale = true; }
    if (proc.judgePendingAt > 0.0 && now >= proc.judgePendingAt) judge();
    if (! proc.isMyMix() && proc.isLiveScore() && score.valid && score.passed && ! proc.getProgress().isPassed (proc.mission().code))
    { proc.getProgress().markPassed (proc.mission().code); refreshMissionBox(); }
    judgeBtn.setEnabled (proc.judgePendingAt <= 0.0);
    matchBtn.setToggleState (proc.apvts.getRawParameterValue (pid::matchLvl)->load() > 0.5f, juce::dontSendNotification);
    playBtn.setButtonText (proc.isPlaying() ? u8 ("■") : u8 ("▶"));
    playBtn.setToggleState (proc.isPlaying(), juce::dontSendNotification);
    playBtn.setTooltip (tr ("再生／停止", "Play / stop"));
    trace.update();
    curve.update (proc.latestInputDb());
    repaint (cardArea); repaint (meterArea); repaint (resultArea);
}

//==============================================================================
void DynamicsView::paint (juce::Graphics& g)
{
    juce::ColourGradient bg (juce::Colour (0xff1a1e24), 0.0f, 0.0f, kBg, 0.0f, (float) getHeight(), false);
    g.setGradientFill (bg); g.fillAll();
    paintHeader (g);
    if (proc.isMyMix()) paintMyMixCard (g, cardArea); else paintCard (g, cardArea);
    paintToolsPanel (g, toolsArea);
    paintMeters (g, meterArea);
    if (proc.isMyMix()) paintGuide (g, resultArea); else paintResult (g, resultArea);
}

void DynamicsView::paintHeader (juce::Graphics& g)
{
    drawPanelSurface (g, headerArea.toFloat(), kPanel, kAccent);
    auto h = headerArea.reduced (10, 3);
    auto mark = h.removeFromLeft (28).reduced (3, 7).toFloat();
    g.setColour (kAccent.withAlpha (0.15f)); g.fillRoundedRectangle (mark, 5.0f);
    g.setColour (kAccent);   // compression curve mark
    juce::Path p; p.startNewSubPath (mark.getX() + 3.0f, mark.getBottom() - 3.0f); p.lineTo (mark.getCentreX(), mark.getCentreY()); p.lineTo (mark.getRight() - 3.0f, mark.getY() + 6.0f);
    g.strokePath (p, juce::PathStrokeType (1.8f));
    auto brand = h.removeFromLeft (kBrandW);
    g.setColour (kText); g.setFont (uiFont (14.0f, true));
    g.drawFittedText ("Mix Study Note 040 Dynamics", brand.removeFromTop (21), juce::Justification::centredLeft, 1, 0.85f);
    g.setColour (kMuted); g.setFont (uiFont (9.5f));
    g.drawText ("by Johan Plus Kei   /   v" JucePlugin_VersionString, brand, juce::Justification::centredLeft);
}

juce::String DynamicsView::criteriaText() const
{
    const auto& m = proc.mission();
    const float s = jpk::lab::toleranceScale (proc.getLevel());
    juce::String t = tr ("合格の基準（", "Pass (") + u8 (jpk::lab::levelName (proc.getLevel(), ja())) + tr ("）：", "): ");
    juce::StringArray a;
    for (const auto& gl : m.goals)
        a.add (gl.name.get (ja()) + " " + num (gl.ref, gl.decimals) + " ± " + num (gl.tol * s, gl.decimals) + (gl.unit[0] ? juce::String (" ") + gl.unit : juce::String()));
    if (m.needsBypass) a.add (tr ("Bypass で聴き比べる", "compare with Bypass"));
    return t + a.joinIntoString (tr ("、", ", "));
}

void DynamicsView::paintCard (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kGold);
    const auto& m = proc.mission();
    const bool j = ja();
    auto r = area.reduced (14, 12);
    drawEyebrow (g, r.removeFromTop (16), "LEARNING PATH");
    auto titleRow = r.removeFromTop (26);
    drawPill (g, titleRow.removeFromLeft (48).reduced (0, 2).toFloat(), m.code, kGold, uiFont (10.5f, true));
    auto status = titleRow.removeFromRight (76);
    if (scoreVisible() && shownScore().valid) drawPill (g, status.reduced (1, 4).toFloat(), shownScore().passed ? tr ("合格", "PASS") : tr ("もう一度", "RETRY"), shownScore().passed ? kPass : kAccent, uiFont (9.5f, true));
    g.setColour (kText); g.setFont (uiFont (14.0f, true));
    g.drawFittedText (m.title.get (j), r.removeFromTop (42), juce::Justification::topLeft, 2);

    drawEyebrow (g, r.removeFromTop (16), "MISSION OBJECTIVE");
    auto goal = r.removeFromTop (78).reduced (0, 2);
    g.setColour (kAccent.withAlpha (0.10f)); g.fillRoundedRectangle (goal.toFloat(), 6.0f);
    g.setColour (kAccent); g.fillRoundedRectangle (juce::Rectangle<float> ((float) goal.getX(), (float) goal.getY() + 5.0f, 3.0f, (float) goal.getHeight() - 10.0f), 1.5f);
    g.setColour (kText); g.setFont (uiFont (11.0f, true));
    g.drawFittedText (m.task.get (j), goal.reduced (10, 5), juce::Justification::topLeft, 5);

    drawEyebrow (g, r.removeFromTop (16), "PASS CRITERIA");
    auto crit = r.removeFromTop (66).reduced (0, 2);
    g.setColour (kGold.withAlpha (0.10f)); g.fillRoundedRectangle (crit.toFloat(), 6.0f);
    g.setColour (kGold); g.setFont (uiFont (10.5f));
    g.drawFittedText (criteriaText(), crit.reduced (9, 5), juce::Justification::topLeft, 5);

    if (proc.hints.opened > 0)
    {
        juce::String h;
        for (int i = 0; i < std::min (proc.hints.opened, 3); ++i) h << tr ("ヒント", "HINT ") << juce::String (i + 1) << "  " << m.hints[(size_t) i].get (j) << "\n";
        auto hint = juce::Rectangle<int> (r.getX(), r.getY() + 4, r.getWidth(), area.getBottom() - 292 - r.getY() - 8);
        g.setColour (kHint.withAlpha (0.10f)); g.fillRoundedRectangle (hint.toFloat(), 5.0f);
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (hint);
        juce::AttributedString as; as.append (h.trimEnd(), uiFont (9.5f), kHint); as.setWordWrap (juce::AttributedString::byWord);
        as.draw (g, hint.reduced (8, 4).toFloat());
    }

    const float controlsY = (float) area.getBottom() - 292.0f;
    g.setColour (kLine.brighter (0.25f)); g.drawHorizontalLine ((int) controlsY, (float) area.getX() + 12.0f, (float) area.getRight() - 12.0f);
    drawEyebrow (g, juce::Rectangle<int> (area.getX() + 14, (int) controlsY + 8, 200, 16), "AUDIO SOURCE");
    drawEyebrow (g, juce::Rectangle<int> (area.getX() + 14, (int) controlsY + 92, 200, 16), "LISTEN / A-B");
    g.setColour (kMuted); g.setFont (uiFont (9.5f));
    g.drawFittedText (tr ("下の Bypass を切り替えて、処理前と聴き比べます。", "Switch Bypass below to compare with the original."),
                      juce::Rectangle<int> (area.getX() + 14, (int) controlsY + 182, area.getWidth() - 28, 40), juce::Justification::topLeft, 3);

    const int total = (int) dm::missions().size();
    int passed = 0;
    for (int i = 0; i < total; ++i) if (proc.getProgress().isPassed (dm::missions()[(size_t) i].code)) ++passed;
    auto label = juce::Rectangle<int> (area.getX() + 14, area.getBottom() - 34, area.getWidth() - 28, 12);
    g.setColour (kMuted); g.setFont (uiFont (9.5f, true));
    g.drawText ("COURSE PROGRESS", label.removeFromLeft (label.getWidth() - 42), juce::Justification::centredLeft);
    g.drawText (juce::String (passed) + " / " + juce::String (total), label, juce::Justification::centredRight);
    auto bar = juce::Rectangle<float> ((float) area.getX() + 14.0f, (float) area.getBottom() - 18.0f, (float) area.getWidth() - 28.0f, 6.0f);
    g.setColour (kLine); g.fillRoundedRectangle (bar, 2.0f);
    g.setColour (kPass); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * (float) passed / (float) total), 2.0f);
}

void DynamicsView::paintMyMixCard (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kAccent);
    const bool j = ja();
    auto r = area.reduced (14, 12);
    drawEyebrow (g, r.removeFromTop (16), "MY MIX");
    auto titleRow = r.removeFromTop (26);
    drawPill (g, titleRow.removeFromLeft (56).reduced (0, 2).toFloat(), "MSN040", kAccent, uiFont (10.5f, true));
    g.setColour (kText); g.setFont (uiFont (14.0f, true));
    g.drawText (tr ("自分の曲のコンプ", "Compression on your track"), titleRow.withTrimmedLeft (6), juce::Justification::centredLeft);
    g.setColour (kText.withAlpha (0.88f)); g.setFont (uiFont (10.5f));
    g.drawFittedText (tr ("DAW の入力にそのままかかります。点数や判定はありません。初期値の Ratio 1:1 は何もしません。Threshold と Ratio から整え、ランプとメーターで確認します。",
                          "Runs on the DAW input as a real processor. No score, no judging. Ratio 1:1 (the start) does nothing. Set Threshold and Ratio, and check the lamps and meters."),
                      r.removeFromTop (70), juce::Justification::topLeft, 5);
    drawEyebrow (g, r.removeFromTop (16), "TRACK ROLE");
    r.removeFromTop (28 + 8);   // roleBox
    drawEyebrow (g, r.removeFromTop (16), "CHECKPOINTS");
    for (const auto& it : guide)
    {
        auto row = r.removeFromTop (34);
        auto dot = row.removeFromLeft (22).withSizeKeepingCentre (12, 12).toFloat();
        g.setColour (jpk::lab::lampColour (it.lamp)); g.fillEllipse (dot);
        g.setColour (kText); g.setFont (uiFont (10.5f));
        auto vr = row.removeFromRight (80);
        g.drawText (it.name.get (j), row, juce::Justification::centredLeft);
        g.setColour (kMuted); g.drawText (it.value.isEmpty() ? u8 ("—") : it.value, vr, juce::Justification::centredRight);
    }
    const float controlsY = (float) area.getBottom() - 292.0f;
    g.setColour (kLine.brighter (0.25f)); g.drawHorizontalLine ((int) controlsY, (float) area.getX() + 12.0f, (float) area.getRight() - 12.0f);
    drawEyebrow (g, juce::Rectangle<int> (area.getX() + 14, (int) controlsY + 8, 200, 16), "LISTEN");
    g.setColour (kMuted); g.setFont (uiFont (9.5f));
    g.drawFittedText (tr ("入力は DAW のトラックに固定です。上の［押して処理前を聴く］で処理前と比べられます（音量は処理後にそろえます）。",
                          "The input is the DAW track. Hold \"Hold: hear input\" in the header to compare with the unprocessed sound (level matched)."),
                      juce::Rectangle<int> (area.getX() + 14, (int) controlsY + 100, area.getWidth() - 28, 90), juce::Justification::topLeft, 6);
}

void DynamicsView::paintToolsPanel (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kAccent);
    auto r = area.reduced (16, 10);
    drawEyebrow (g, r.removeFromTop (16), tr ("COMPRESSOR / ツール", "COMPRESSOR"));
    if (! proc.isMyMix())
    {
        g.setColour (kMuted); g.setFont (uiFont (9.5f));
        g.drawText (tr ("薄いツールは固定", "Dimmed = locked"), area.reduced (16, 10).removeFromTop (16), juce::Justification::centredRight);
    }
}

void DynamicsView::paintMeters (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kAccent);
    auto r = area.reduced (14, 10);
    g.setColour (kAccent); g.setFont (uiFont (12.0f, true));
    g.drawText (tr ("メーター", "METERS"), r.removeFromTop (24), juce::Justification::centredLeft);
    auto bar = [&] (const juce::String& label, float value, float maxV, const juce::String& txt, juce::Colour c)
    {
        auto row = r.removeFromTop (44);
        g.setColour (kText); g.setFont (uiFont (10.0f));
        g.drawText (label, row.removeFromTop (16), juce::Justification::centredLeft);
        auto b = row.removeFromTop (12).toFloat();
        g.setColour (kWell); g.fillRoundedRectangle (b, 3.0f);
        g.setColour (kLine); g.drawRoundedRectangle (b, 3.0f, 0.8f);
        g.setColour (c); g.fillRoundedRectangle (b.withWidth (b.getWidth() * juce::jlimit (0.0f, 1.0f, value / maxV)), 3.0f);
        g.setColour (kMuted); g.setFont (uiFont (9.5f));
        g.drawText (txt, row, juce::Justification::centredLeft);
    };
    const bool ok = reading.valid;
    bar (tr ("今の GR", "GR now"), proc.grNowDb(), 20.0f, juce::String (proc.grNowDb(), 1) + " dB", kDirty);
    bar (tr ("GR（ピーク）", "GR (peak)"), ok ? reading.grPk : 0.0f, 20.0f, ok ? juce::String (reading.grPk, 1) + " dB" : juce::String ("—"), kAccent);
    bar (tr ("圧縮している時間", "Time compressing"), ok ? reading.activePct : 0.0f, 100.0f, ok ? num (reading.activePct, 0) + " %" : juce::String ("—"), kGold);
    bar (tr ("RANGE の縮み", "RANGE shrink"), ok ? std::max (0.0f, reading.rangeShrink()) : 0.0f, 12.0f, ok ? juce::String (reading.rangeShrink(), 1) + " dB" : juce::String ("—"), kClean);
    if (! proc.isMyMix())
    {
        const bool lv = proc.levelDiffValid() && ! proc.apvts.getRawParameterValue (pid::bypass)->load();
        g.setColour (kText); g.setFont (uiFont (10.0f));
        g.drawText (tr ("音量差（出力−入力）  ", "Level out − in  ") + (lv ? juce::String (proc.levelDiffDb(), 1) + " dB" : juce::String ("—")), r.removeFromTop (20), juce::Justification::centredLeft);
        if (proc.mission().drumsOnly)
            g.drawText (tr ("頭の通り ", "Head ") + (onsets.valid ? juce::String (onsets.headThrough, 2) : juce::String ("—")) + tr ("   戻り残り ", "   Left ") + (onsets.valid ? juce::String (onsets.recoveryDb, 2) + " dB" : juce::String ("—")), r.removeFromTop (20), juce::Justification::centredLeft);
    }
}

void DynamicsView::paintGuide (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kGold);
    auto r = area.reduced (14, 10);
    g.setColour (kGold); g.setFont (uiFont (12.0f, true));
    g.drawText (tr ("ガイド", "GUIDE"), r.removeFromTop (24), juce::Justification::centredLeft);
    g.setColour (kMuted); g.setFont (uiFont (9.5f));
    g.drawFittedText (tr ("目安です。点数ではありません。", "A rule of thumb, not a score."), r.removeFromTop (18), juce::Justification::topLeft, 1);
    r.removeFromTop (6);
    bool any = false;
    for (const auto& it : guide)
    {
        if (it.lamp != jpk::lab::Lamp::Yellow && it.lamp != jpk::lab::Lamp::Red) continue;
        any = true;
        auto row = r.removeFromTop (58);
        auto dot = row.removeFromLeft (22).removeFromTop (22).withSizeKeepingCentre (12, 12).toFloat();
        g.setColour (jpk::lab::lampColour (it.lamp)); g.fillEllipse (dot);
        g.setColour (kText); g.setFont (uiFont (10.5f, true));
        g.drawText (it.name.get (ja()) + "  " + it.value, row.removeFromTop (20), juce::Justification::centredLeft);
        g.setColour (kText.withAlpha (0.88f)); g.setFont (uiFont (10.0f));
        g.drawFittedText (it.reason.get (ja()), row, juce::Justification::topLeft, 2);
    }
    if (! any)
    {
        g.setColour (reading.valid ? kPass : kMuted); g.setFont (uiFont (11.0f));
        g.drawFittedText (reading.valid ? tr ("気になる点はありません。", "Nothing stands out.") : tr ("再生すると表示されます（約0.2秒〜）。", "Play to see the guide."), r.removeFromTop (40), juce::Justification::topLeft, 2);
    }
}

void DynamicsView::paintResult (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kGold);
    auto r = area.reduced (14, 10);
    auto head = r.removeFromTop (24);
    g.setColour (kGold); g.setFont (uiFont (12.0f, true));
    g.drawText (tr ("判定", "RESULT"), head, juce::Justification::centredLeft);
    const bool live = proc.isLiveScore();
    r.removeFromTop (44);   // the Judge / Reveal buttons
    if (! live && proc.judgePendingAt > 0.0)
    {
        g.setColour (kGold); g.setFont (uiFont (11.0f, true));
        g.drawFittedText (tr ("判定中…（数字が落ち着くまで数秒お待ちください）", "Judging… (a few seconds while the numbers settle)"), r.removeFromTop (40), juce::Justification::topLeft, 2);
        return;
    }
    if (! score.valid)
    {
        g.setColour (kMuted); g.setFont (uiFont (11.0f));
        g.drawFittedText (proc.isPlaying() ? tr ("数字が出るまで少しお待ちください（最大 6 秒）。Bypass を入れている間は音量差は測れません。", "Wait for the numbers (up to 6 s). The level difference is not measured while Bypass is on.")
                                           : tr ("▶ で再生すると判定できます。", "Press ▶: judging needs sound."), r, juce::Justification::topLeft, 4);
        return;
    }
    if (! live && ! proc.hasJudged)
    {
        g.setColour (kText.withAlpha (0.9f)); g.setFont (uiFont (11.0f));
        g.drawFittedText (tr ("耳とメーターで設定できたら［判定する］を押してください。合格かどうかと点数は、判定のあとに表示されます。\n\n（いつも点数を見ながら練習したいときは「点数を常に表示」をオンに）",
                              "When you have set it, press Judge. Pass or fail and the score appear after judging.\n\n(To practise with the score always visible, switch on \"Always show score\".)"),
                          r, juce::Justification::topLeft, 8);
        return;
    }
    const auto& sc = shownScore();
    if (! live && proc.judgedStale)
    {
        g.setColour (kGold); g.setFont (uiFont (10.5f, true));
        g.drawFittedText (tr ("設定を変えました。もう一度［判定する］を押してください（下は前回の判定）。", "Settings changed. Press Judge again (below: the last judgement)."), r.removeFromTop (34), juce::Justification::topLeft, 2);
    }
    g.setColour (sc.passed ? kPass : kAccent); g.setFont (uiFont (13.0f, true));
    g.drawText ((sc.passed ? tr ("合格 ✓  ", "PASS ✓  ") : (live ? tr ("まだ  ", "Not yet  ") : tr ("不合格  ", "Fail  "))) + juce::String (juce::roundToInt (sc.score)) + tr (" 点", " pts"),
                head.withTrimmedRight (158), juce::Justification::centredRight);
    for (const auto& it : sc.items)
    {
        auto row = r.removeFromTop (44);
        g.setColour (kText); g.setFont (uiFont (10.0f));
        g.drawText (it.name.get (ja()), row.removeFromTop (18), juce::Justification::centredLeft);
        auto bar = row.removeFromTop (14).reduced (0, 3).toFloat();   // centre = target, marks = tolerance
        g.setColour (kLine); g.fillRoundedRectangle (bar, 2.0f);
        const float cx = bar.getCentreX(), half = bar.getWidth() * 0.5f;
        const float e = juce::jlimit (-2.5f, 2.5f, it.error() / it.tolerance);
        g.setColour (it.ok() ? kPass : kWarn);
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (std::min (cx, cx + e / 2.5f * half), bar.getY(), std::max (cx, cx + e / 2.5f * half) + 1.0f, bar.getBottom()));
        g.setColour (kGold);
        g.drawVerticalLine ((int) (cx - half / 2.5f), bar.getY() - 2.0f, bar.getBottom() + 2.0f);
        g.drawVerticalLine ((int) (cx + half / 2.5f), bar.getY() - 2.0f, bar.getBottom() + 2.0f);
        g.setColour (kText); g.drawVerticalLine ((int) cx, bar.getY() - 3.0f, bar.getBottom() + 3.0f);
        g.setColour (kMuted); g.setFont (uiFont (9.5f));
        const int dec = it.unit.isEmpty() ? 1 : 2;
        g.drawText (tr ("目標 ", "Target ") + juce::String (it.reference, dec) + tr ("  あなた ", "  Yours ") + juce::String (it.yours, dec) + (it.unit.isEmpty() ? juce::String() : " " + it.unit)
                    + tr ("  許容 ±", "  Tol ±") + juce::String (it.tolerance, dec), row, juce::Justification::centredLeft);
    }
    r.removeFromTop (8);
    if (sc.passed) { g.setColour (kPass); g.setFont (uiFont (10.5f)); g.drawFittedText (tr ("合格！ 次のレッスンへ進めます。", "Passed! You can go on to the next lesson."), r.removeFromTop (40), juce::Justification::topLeft, 2); }
    if (proc.revealed)
    {
        auto box = r.removeFromTop (70).reduced (0, 4);
        g.setColour (kHint.withAlpha (0.10f)); g.fillRoundedRectangle (box.toFloat(), 5.0f);
        g.setColour (kHint); g.setFont (uiFont (10.5f));
        g.drawFittedText (dm::answerAt (proc.getMission()).get (ja()) + tr ("\n結果が合えば、別の設定でも正解です。", "\nAny other setting that reaches the result also passes."), box.reduced (8, 5), juce::Justification::topLeft, 4);
    }
}

//==============================================================================
void DynamicsView::resized()
{
    auto all = getLocalBounds().reduced (12, 10);
    headerArea = all.removeFromTop (50);
    {
        auto h = headerArea.reduced (10, 9);
        h.removeFromLeft (28 + kBrandW + 10);   // mark + title / byline + version
        modeMyBtn.setBounds (h.removeFromLeft (70)); modeLessonBtn.setBounds (h.removeFromLeft (70)); h.removeFromLeft (12);   // My Mix | Lessons
        langBtn.setBounds (h.removeFromRight (44));
        h.removeFromRight (6);
        zoom.setBounds (h.removeFromRight (62));
        h.removeFromRight (12);
        if (proc.isMyMix()) compareBtn.setBounds (h.removeFromRight (170));
        nextBtn.setBounds (h.removeFromRight (82)); h.removeFromRight (6);
        retryBtn.setBounds (h.removeFromRight (90)); h.removeFromRight (6);
        levelBox.setBounds (h.removeFromRight (96)); h.removeFromRight (6);
        prevBtn.setBounds (h.removeFromLeft (78)); h.removeFromLeft (6);   // left of the lesson selector (same as Cleanup)
        missionBox.setBounds (h.removeFromLeft (std::min (h.getWidth(), 420)));
    }
    all.removeFromTop (10);
    cardArea = all.removeFromLeft (270);
    all.removeFromLeft (12);
    auto right = all.removeFromRight (330);
    all.removeFromRight (12);
    meterArea = right.removeFromTop (300);
    right.removeFromTop (10);
    resultArea = right;
    {
        auto rr = resultArea.reduced (14, 10);
        auto head = rr.removeFromTop (24);
        liveBtn.setBounds (head.removeFromRight (150));
        auto row = rr.removeFromTop (40).reduced (0, 4);   // [判定する] [答え合わせ] side by side
        judgeBtn.setBounds (row.removeFromLeft ((row.getWidth() - 8) / 2));
        row.removeFromLeft (8);
        revealBtn.setBounds (row);
    }
    toolsArea = all.removeFromBottom (210);
    all.removeFromBottom (12);
    fieldArea = all;
    {
        auto f = fieldArea;
        trace.setBounds (f.removeFromTop (290));
        f.removeFromTop (10);
        curve.setBounds (f.removeFromLeft (280));
    }

    // left card controls (same places as Cleanup / Pan & Width)
    {
        const int y0 = cardArea.getBottom() - 292, x = cardArea.getX() + 14, w = cardArea.getWidth() - 28;
        if (proc.isMyMix())
        {
            roleBox.setBounds (x, cardArea.getY() + 12 + 16 + 26 + 70 + 16, w, 28);
            matchBtn.setBounds (x, y0 + 30, w, 28);
            bypassBtn.setBounds (x, y0 + 62, w, 28);
        }
        else
        {
            auto srcRow = juce::Rectangle<int> (x, y0 + 26, w, 28);
            playBtn.setBounds (srcRow.removeFromRight (60).reduced (1));
            srcRow.removeFromRight (4);
            styleBox.setBounds (srcRow);
            bypassBtn.setBounds (x, y0 + 114, w, 28);
            matchBtn.setBounds (x, y0 + 146, w, 28);
            hintBtn.setBounds (x, cardArea.getBottom() - 78, w, 28);
        }
    }

    auto t = toolsArea.reduced (16, 10);
    t.removeFromTop (26);
    const int w = t.getWidth() / 6;
    for (size_t i = 0; i < 6; ++i)
    {
        auto col = t.removeFromLeft (w).reduced (6, 0);
        knobLabels[i].setBounds (col.removeFromTop (20)); knobs[i].setBounds (col.removeFromTop (124));
    }
}

juce::AudioProcessorEditor* DynamicsProcessor::createEditor() { return new DynamicsEditor (*this); }
