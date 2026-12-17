// Copyright (c) Johan Plus Kei, Kazufumi Nishida
#include "PluginEditor.h"
#include "LabTexture.h"

using namespace ui;
static const juce::Colour kWell (0xff0c0f14);
static const juce::Colour kGrRed (0xffe0443a);   // gain reduction: solid red, hanging from the top
static const juce::Colour kAmber (0xffe8c15a);

namespace
{
juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
juce::String num (double v, int d) { return d <= 0 ? juce::String (juce::roundToInt (v)) : juce::String (v, d); }

void drawPanelSurface (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour fill = ui::kPanel, juce::Colour accent = ui::kAccent)
{
    if (r.isEmpty()) return;
    g.setColour (fill); g.fillRoundedRectangle (r, 9.0f);
    ui::paintPanelTexture (g, r, 9.0f);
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
    ui::paintPanelTexture (g, r, 8.0f);
    auto a = r.reduced (10.0f, 22.0f); a.removeFromLeft (26.0f);
    auto strip = a.removeFromRight (132.0f); a.removeFromRight (6.0f);   // IN / OUT / GR meters share the vertical axis of the graph
    g.setColour (ui::kMuted); g.setFont (ui::uiFont (10.0f));
    g.drawText (u8 ("Level (dBFS) / Gain Reduction (dB)  — 6 s"), getLocalBounds().removeFromTop (20).reduced (10, 0), juce::Justification::centredLeft);
    auto yOf = [&] (float db) { return a.getBottom() - a.getHeight() * juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f); };
    for (int db = -60; db <= 0; db += 12)
    {
        g.setColour (ui::kLine); g.drawHorizontalLine ((int) yOf ((float) db), a.getX(), a.getRight());
        g.setColour (ui::kMuted); g.drawText (juce::String (db), juce::Rectangle<float> (r.getX() + 2.0f, yOf ((float) db) - 7.0f, 30.0f, 14.0f), juce::Justification::centredRight);
    }
    const float dx = a.getWidth() / (float) (DynamicsProcessor::kTrace - 1);
    plot = a; heldTick();
    // Pro-C / Smart:Comp style: everything in ONE graph. Input = filled silhouette, output on top, the gap between them (coloured) = gain reduction, plus the threshold line.
    juce::Path inFill; inFill.startNewSubPath (a.getX(), a.getBottom());
    for (int i = 0; i < DynamicsProcessor::kTrace; ++i) inFill.lineTo (a.getX() + dx * (float) i, yOf (in[(size_t) i]));
    inFill.lineTo (a.getRight(), a.getBottom()); inFill.closeSubPath();
    g.setColour (ui::kClean.withAlpha (0.22f)); g.fillPath (inFill);
    {   // GR: a red line hanging from the top (0 dB) down by the gain reduction, same vertical scale as the level axis (Pro-C style)
        juce::Path gl, gf;
        gf.startNewSubPath (a.getX(), a.getY());
        for (int i = 0; i < DynamicsProcessor::kTrace; ++i)
        {
            const float x = a.getX() + dx * (float) i, y = yOf (-juce::jlimit (0.0f, 60.0f, gr[(size_t) i]));
            if (i == 0) gl.startNewSubPath (x, y); else gl.lineTo (x, y);
            gf.lineTo (x, y);
        }
        gf.lineTo (a.getRight(), a.getY()); gf.closeSubPath();
        g.setColour (kGrRed.withAlpha (0.16f)); g.fillPath (gf);
        g.setColour (kGrRed); g.strokePath (gl, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved));
    }
    auto line = [&] (const std::array<float, DynamicsProcessor::kTrace>& v, juce::Colour c, float w)
    {
        juce::Path p;
        for (int i = 0; i < DynamicsProcessor::kTrace; ++i) { const float x = a.getX() + dx * (float) i, y = yOf (v[(size_t) i]); if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y); }
        g.setColour (c); g.strokePath (p, juce::PathStrokeType (w));
    };
    line (in, ui::kClean.withAlpha (0.9f), 1.1f);
    line (out, ui::kAccent, 1.7f);
    if (showCurve)   // transfer curve on the SAME scale as the graph and the meters: y = output dB (identical to the level axis), x = input dB across the plot (like the Pro-C knee display)
    {
        const float T = proc.effective2 (pid::thr), R = proc.effective2 (pid::ratio), W = proc.effective2 (pid::knee);
        const float sq = a.getHeight();   // 1:1: the curve box is a square (same dB per pixel on both axes), at the left of the plot
        auto xOf = [&] (float db) { return a.getX() + sq * juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f); };
        g.setColour (ui::kMuted.withAlpha (0.35f)); g.drawLine (xOf (-60.0f), yOf (-60.0f), xOf (0.0f), yOf (0.0f), 1.0f);   // 1:1 (no compression)
        juce::Path cp;
        for (int d = -60; d <= 0; ++d) { const float x = xOf ((float) d), y = yOf (curveOut ((float) d, T, R, W)); if (d == -60) cp.startNewSubPath (x, y); else cp.lineTo (x, y); }
        g.setColour (ui::kAccent.withAlpha (0.9f)); g.strokePath (cp, juce::PathStrokeType (2.0f));
        const float li = juce::jlimit (-60.0f, 0.0f, proc.latestInputDb());
        if (li > -59.0f) { g.setColour (ui::kText); g.fillEllipse (xOf (li) - 3.5f, yOf (curveOut (li, T, R, W)) - 3.5f, 7.0f, 7.0f); }
        g.setColour (ui::kMuted); g.setFont (ui::uiFont (9.0f));
        g.drawText (u8 ("入力 dB →（カーブの横軸）"), juce::Rectangle<float> (a.getX() + sq - 204.0f, a.getBottom() - 14.0f, 200.0f, 12.0f), juce::Justification::centredRight);
    }
    // threshold line (drag it up/down when the tool is free)
    const float thr = proc.effective2 (pid::thr), ty = yOf (thr);
    juce::Path dash; const float pat[] { 6.0f, 4.0f };
    juce::Path tl; tl.startNewSubPath (a.getX(), ty); tl.lineTo (a.getRight(), ty);
    juce::PathStrokeType (1.4f).createDashedStroke (dash, tl, pat, 2);
    const bool free = proc.toolFree (pid::thr), live = thr < -0.05f;
    g.setColour (ui::kGold.withAlpha (free ? 0.95f : 0.45f)); g.fillPath (dash);
    {
        auto tag = juce::Rectangle<float> (a.getRight() - 96.0f, ty - 9.0f, 94.0f, 18.0f);   // sits at the right end of the plot, left of the handle
        g.setColour (ui::kGold.withAlpha (free ? 0.95f : 0.4f)); g.fillRoundedRectangle (tag, 4.0f);
        g.setColour (juce::Colour (0xff1a1e24)); g.setFont (ui::uiFont (10.5f, true));
        g.drawText ("THR " + juce::String (thr, 1) + " dB", tag, juce::Justification::centred);
        if (! live) { g.setColour (ui::kMuted); g.setFont (ui::uiFont (9.5f)); g.drawText (u8 ("0 dB = 効いていません"), tag.translated (-130.0f, 0.0f).withWidth (126.0f), juce::Justification::centredRight); }
    }
    // ---- side strip: IN / OUT level (RMS fill + held peak) and GR, same vertical extent as the graph; the threshold handle sits on the IN bar
    {
        const float bw = 26.0f, gap = 12.0f, x0 = strip.getX() + 6.0f;
        auto bar = [&] (float x, const juce::String& name, juce::Colour nameCol) -> juce::Rectangle<float>
        {
            g.setColour (nameCol); g.setFont (ui::uiFont (10.0f, true));
            g.drawText (name, juce::Rectangle<float> (x - 8.0f, r.getY() + 4.0f, bw + 16.0f, 14.0f), juce::Justification::centred);
            juce::Rectangle<float> b (x, a.getY(), bw, a.getHeight());
            g.setColour (juce::Colour (0xff0c0f14)); g.fillRoundedRectangle (b, 3.0f);
            g.setColour (ui::kLine); g.drawRoundedRectangle (b, 3.0f, 0.8f);
            return b;
        };
        auto level = [&] (juce::Rectangle<float> b, float rmsDb, float peakDb)
        {
            const float y = yOf (rmsDb);
            juce::ColourGradient gr (juce::Colour (0xffd9534a), 0.0f, yOf (0.0f), juce::Colour (0xff4fd1a0), 0.0f, yOf (-24.0f), false);
            gr.addColour (0.25, ui::kGold);
            g.setGradientFill (gr);
            g.fillRect (juce::Rectangle<float> (b.getX() + 1.0f, y, b.getWidth() - 2.0f, b.getBottom() - y - 0.5f));
            if (peakDb > -60.0f) { g.setColour (ui::kText); g.fillRect (juce::Rectangle<float> (b.getX() + 1.0f, yOf (peakDb) - 1.0f, b.getWidth() - 2.0f, 2.0f)); }
        };
        const auto bi = bar (x0, "IN", ui::kClean), bg = bar (x0 + bw + gap, "GR", kGrRed), bo = bar (x0 + 2.0f * (bw + gap), "OUT", ui::kAccent);   // order: IN, GR, OUT
        level (bi, proc.inRmsDb(), heldIn); level (bo, proc.outRmsDb(), heldOut);
        const float grNow = juce::jlimit (0.0f, 60.0f, proc.grNowDb());
        g.setColour (kGrRed);
        g.fillRect (juce::Rectangle<float> (bg.getX() + 1.0f, bg.getY() + 0.5f, bg.getWidth() - 2.0f, a.getHeight() * grNow / 60.0f));   // same scale as the graph
        // threshold: the dashed line continues over the IN bar and ends in a handle
        g.setColour (ui::kGold.withAlpha (free ? 0.95f : 0.45f));
        g.drawLine (a.getRight(), ty, bi.getRight() + 1.0f, ty, 1.4f);
        juce::Path tri; tri.addTriangle (bi.getX() - 1.0f, ty, bi.getX() - 9.0f, ty - 6.0f, bi.getX() - 9.0f, ty + 6.0f);
        g.fillPath (tri);
        thrTag = { strip.getX() - 96.0f, ty - 9.0f, 94.0f, 18.0f };
    }
}

void TraceView::heldTick()
{   // peak hold: 1.5 s, then it falls 20 dB/s (paint runs about 30 times a second)
    const double t = juce::Time::getMillisecondCounterHiRes();
    auto hold = [&] (float& ph, double& pt, float now) { if (now >= ph) { ph = now; pt = t; } else if (t - pt > 1500.0) ph = std::max (now, ph - 20.0f / 30.0f); };
    hold (heldIn, heldInT, proc.recentPeakDb (false)); hold (heldOut, heldOutT, proc.recentPeakDb (true));
}

float TraceView::thresholdY() const
{
    const float thr = proc.effective2 (pid::thr);
    return plot.getBottom() - plot.getHeight() * juce::jlimit (0.0f, 1.0f, (thr + 60.0f) / 60.0f);
}

void TraceView::mouseMove (const juce::MouseEvent& e)
{
    setMouseCursor (proc.toolFree (pid::thr) && std::abs (e.position.y - thresholdY()) < 9.0f && e.position.x > plot.getX() ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor);
}

void TraceView::mouseDown (const juce::MouseEvent& e)
{
    dragging = proc.toolFree (pid::thr) && std::abs (e.position.y - thresholdY()) < 9.0f;
    if (dragging) if (auto* pr = proc.apvts.getParameter (pid::thr)) pr->beginChangeGesture();
}

void TraceView::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging || plot.getHeight() <= 0.0f) return;
    const float db = juce::jlimit (-60.0f, 0.0f, -60.0f + 60.0f * (plot.getBottom() - e.position.y) / plot.getHeight());
    if (auto* pr = proc.apvts.getParameter (pid::thr)) pr->setValueNotifyingHost (pr->convertTo0to1 (db));
}

void TraceView::mouseUp (const juce::MouseEvent&)
{
    if (dragging) if (auto* pr = proc.apvts.getParameter (pid::thr)) pr->endChangeGesture();
    dragging = false;
}

void TraceView::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (proc.toolFree (pid::thr) && std::abs (e.position.y - thresholdY()) < 9.0f)
        if (auto* pr = proc.apvts.getParameter (pid::thr)) { pr->beginChangeGesture(); pr->setValueNotifyingHost (pr->convertTo0to1 (0.0f)); pr->endChangeGesture(); }
}

void CurveView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (ui::kPanel.withAlpha (0.93f)); g.fillRoundedRectangle (r, 8.0f);
    g.setColour (ui::kLine); g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);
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
    curveBtn.setClickingTogglesState (true); curveBtn.setToggleState (true, juce::dontSendNotification); curveBtn.setWantsKeyboardFocus (false);
    curveBtn.onClick = [this] { curveShown = curveBtn.getToggleState(); trace.setCurveShown (curveShown); };
    addAndMakeVisible (curveBtn);
    helpBtn.setButtonText (tr ("解説", "Help")); helpBtn.setClickingTogglesState (true); helpBtn.setToggleState (true, juce::dontSendNotification); helpBtn.setWantsKeyboardFocus (false);
    helpBtn.onClick = [this] { helpOn = helpBtn.getToggleState(); hoverCell = -1; repaint(); };
    addAndMakeVisible (helpBtn);
    for (int k = 0; k < 3; ++k)
    {
        vuBtn[k].setButtonText (k == 0 ? "IN" : k == 1 ? "OUT" : "GR");
        vuBtn[k].setClickingTogglesState (false); vuBtn[k].setWantsKeyboardFocus (false);
        vuBtn[k].setToggleState (k == vuSrc, juce::dontSendNotification);
        vuBtn[k].onClick = [this, k] { vuSrc = k; for (int m = 0; m < 3; ++m) vuBtn[m].setToggleState (m == k, juce::dontSendNotification); repaint (meterPanelArea); };
        addAndMakeVisible (vuBtn[k]);
    }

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
        for (auto* c : k.getChildren()) if (dynamic_cast<juce::Label*> (c) != nullptr) { c->addMouseListener (this, false); c->setMouseCursor (juce::MouseCursor::UpDownResizeCursor); }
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
    curveBtn.setButtonText (tr ("カーブ表示", "Curve")); helpBtn.setButtonText (tr ("解説", "Help"));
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
    vuShown = (vuSrc == 0 ? proc.vuInDb() : proc.vuDb()) + 18.0f;
    vuGr += (proc.grNowDb() - vuGr) * 0.35f;
    trace.update();
    curve.update (proc.latestInputDb());
    repaint (cardArea); repaint (meterArea); repaint (meterPanelArea); repaint (resultArea);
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
    paintMeterPanel (g, meterPanelArea);
    if (proc.isMyMix()) paintGuide (g, resultArea); else paintResult (g, resultArea);
    paintHelpBubble (g);
    ui::paintCornerScrews (g, getLocalBounds().toFloat(), 1.5f, 8.0f);   // four corners of the window only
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

// Right column: the numbers (series position). The live meters (IN / OUT / GR / VU) sit in the centre panel, next to the knobs.
void DynamicsView::paintMeters (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawPanelSurface (g, area.toFloat(), kPanel, kAccent);
    auto r = area.reduced (14, 8);
    g.setColour (kAccent); g.setFont (uiFont (12.0f, true));
    g.drawText (tr ("読み取り", "READINGS"), r.removeFromTop (22), juce::Justification::centredLeft);
    if (helpOn) { g.setColour (kMuted); g.setFont (uiFont (9.0f)); g.drawText (tr ("項目にポインターを合わせると解説", "Point at a label for help"), area.reduced (14, 8).removeFromTop (22).withTrimmedRight (74), juce::Justification::centredRight); }
    const bool ok = reading.valid;
    helpCells.clear();
    auto cell = [&] (juce::Rectangle<int> c, const juce::String& label, const juce::String& value)
    {
        if (label.isNotEmpty()) helpCells.push_back ({ c, label });
        g.setColour (kMuted); g.setFont (uiFont (9.0f));
        g.drawText (label, c.removeFromTop (15), juce::Justification::centredLeft);
        g.setColour (kText); g.setFont (uiFont (14.0f, true));
        g.drawText (value, c, juce::Justification::centredLeft);
    };
    auto grid = [&] (juce::Rectangle<int> row, const juce::String& l1, const juce::String& v1, const juce::String& l2, const juce::String& v2, const juce::String& l3, const juce::String& v3)
    {
        const int w = row.getWidth() / 3;
        cell (row.removeFromLeft (w), l1, v1); cell (row.removeFromLeft (w), l2, v2); cell (row, l3, v3);
    };
    const auto dash = u8 ("—");
    grid (r.removeFromTop (46), "GR peak", ok ? juce::String (reading.grPk, 1) + " dB" : dash,
          "Active time", ok ? num (reading.activePct, 0) + " %" : dash,
          "Range shrink", ok ? juce::String (reading.rangeShrink(), 1) + " dB" : dash);
    if (! proc.isMyMix())
    {
        const bool lv = proc.levelDiffValid() && ! proc.apvts.getRawParameterValue (pid::bypass)->load();
        const bool d = proc.mission().drumsOnly;
        grid (r.removeFromTop (46), "Level diff", lv ? juce::String (proc.levelDiffDb(), 1) + " dB" : dash,
              d ? "Head" : juce::String(), d ? (onsets.valid ? juce::String (onsets.headThrough, 2) : dash) : juce::String(),
              d ? "Recovery" : juce::String(), d ? (onsets.valid ? juce::String (onsets.recoveryDb, 2) + " dB" : dash) : juce::String());
    }
}

juce::String DynamicsView::helpTextFor (const juce::String& k) const
{
    if (k == "GR peak")      return tr ("直近6秒で一番大きかったゲインリダクション（dB）。大きいほど強くかかっています。", "Largest gain reduction in the last 6 s (dB). Bigger = stronger compression.");
    if (k == "Active time")  return tr ("6秒のうち、コンプが動いていた時間の割合。100%近いと常に潰しています。", "Share of the last 6 s in which the compressor was working. Near 100 % = squashing all the time.");
    if (k == "Range shrink") return tr ("音量の大小差（大きい所−小さい所）が、入力から出力でどれだけ縮んだか（dB）。大きいほどダイナミクスが小さくなっています。", "How much the loud-to-quiet spread (loud parts minus quiet parts) shrank from input to output (dB). Bigger = less dynamics.");
    if (k == "Level diff")   return tr ("処理後−処理前の平均音量差（dB）。ズレると「大きい方が良く聞こえる」錯覚が出ます。", "Average output minus input level (dB). A mismatch makes the louder one sound better.");
    if (k == "Head")         return tr ("ドラムの頭（立ち上がり）がどれだけ通ったか。小さいほどよく通っています。", "How much of the drum's attack (the head) got through. Smaller = more punch kept.");
    if (k == "Recovery")     return tr ("次の拍までにゲインが戻りきれず残った量（dB）。0に近いほど戻っています。", "Gain reduction still left when the next beat arrives (dB). Near 0 = fully recovered.");
    return {};
}

void DynamicsView::mouseMove (const juce::MouseEvent& e)
{
    if (! helpOn) return;
    const auto p = e.getEventRelativeTo (this).getPosition();
    int h = -1;
    for (size_t i = 0; i < helpCells.size(); ++i) if (helpCells[i].first.contains (p)) { h = (int) i; break; }
    if (h != hoverCell) { hoverCell = h; repaint(); }
}
void DynamicsView::mouseExit (const juce::MouseEvent&) { if (hoverCell >= 0) { hoverCell = -1; repaint(); } }

void DynamicsView::paintHelpBubble (juce::Graphics& g)
{
    if (! helpOn || hoverCell < 0 || hoverCell >= (int) helpCells.size()) return;
    const auto& hc = helpCells[(size_t) hoverCell];
    const auto txt = helpTextFor (hc.second);
    if (txt.isEmpty()) return;
    const int w = 250;
    juce::AttributedString as; as.append (hc.second + "\n", uiFont (11.0f, true), kAccent); as.append (txt, uiFont (11.0f), kText);
    as.setWordWrap (juce::AttributedString::byWord);
    juce::TextLayout tl; tl.createLayout (as, (float) w - 20.0f);
    const int h = (int) tl.getHeight() + 18;
    auto b = juce::Rectangle<int> (hc.first.getX() - 20, hc.first.getBottom() + 6, w, h).constrainedWithin (getLocalBounds().reduced (6));
    g.setColour (juce::Colour (0xf0141820)); g.fillRoundedRectangle (b.toFloat(), 6.0f);
    g.setColour (kAccent.withAlpha (0.8f)); g.drawRoundedRectangle (b.toFloat().reduced (0.5f), 6.0f, 1.0f);
    tl.draw (g, b.toFloat().reduced (10.0f, 9.0f));
}

void DynamicsView::paintMeterPanel (juce::Graphics& g, juce::Rectangle<int> area)
{
    // brushed-metal bezel: a light vertical gradient with a bright top edge
    const auto f = area.toFloat();
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2c323b), f.getX(), f.getY(), juce::Colour (0xff1f242b), f.getX(), f.getBottom(), false));
    g.fillRoundedRectangle (f, 9.0f);
    ui::paintPanelTexture (g, f, 9.0f);
    g.setColour (kLine.brighter (0.12f)); g.drawRoundedRectangle (f.reduced (0.5f), 9.0f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.07f)); g.drawLine (f.getX() + 10.0f, f.getY() + 1.5f, f.getRight() - 10.0f, f.getY() + 1.5f, 1.0f);
    g.setColour (kAccent.withAlpha (0.85f)); g.fillRoundedRectangle (juce::Rectangle<float> (f.getX() + 1.0f, f.getY() + 10.0f, 3.0f, f.getHeight() - 20.0f), 1.5f);
    auto r = area.reduced (14, 8);
    g.setColour (kAccent); g.setFont (uiFont (12.0f, true));
    auto head = r.removeFromTop (22);
    g.drawText (tr ("VU メーター", "VU METER"), head.removeFromLeft (110), juce::Justification::centredLeft);
    const int vw = std::min (r.getHeight() * 17 / 10, r.getWidth());
    paintVU (g, r.withSizeKeepingCentre (vw, r.getHeight()));
}

// VU on the OUTPUT in the MSN010 style: cream landscape face (about 1.7:1), 65 ms ballistics, 0 VU = −18 dBFS RMS. Always visible so the eye gets used to it.
void DynamicsView::paintVU (juce::Graphics& g, juce::Rectangle<int> r)
{
    auto face = r.toFloat().reduced (1.0f);
    g.setColour (juce::Colour (0xff111418)); g.fillRoundedRectangle (r.toFloat(), 6.0f);                 // bezel
    g.setColour (juce::Colours::white.withAlpha (0.10f)); g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 6.0f, 1.0f);
    face = face.reduced (4.0f);
    g.setColour (juce::Colour (0xffefe6cf)); g.fillRoundedRectangle (face, 3.0f);
    const float R = (face.getWidth() * 0.5f - 12.0f) / std::sin (0.83f), R2 = R - 18.0f;
    const juce::Point<float> pivot (face.getCentreX(), face.getY() + 14.0f + R);
    auto pct = [] (double db) { return 100.0 * std::pow (10.0, db / 20.0); };
    auto angOf = [] (double p) { return (float) juce::jmap (juce::jlimit (0.0, 145.0, p), 0.0, 141.25, -0.83, 0.83); };
    auto pt = [&] (float a, float rad) { return juce::Point<float> (pivot.x + rad * std::sin (a), pivot.y - rad * std::cos (a)); };
    const juce::Colour ink (0xff2a2a2a), red (0xffc8473c);
    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (face.toNearestInt());
    const bool grMode = vuSrc == 2;
    juce::Path hot; hot.addCentredArc (pivot.x, pivot.y, R - 4, R - 4, 0, angOf (pct (0)), angOf (pct (3)), true);
    if (! grMode) { g.setColour (red); g.strokePath (hot, juce::PathStrokeType (4.0f)); }
    juce::Path cool; cool.addCentredArc (pivot.x, pivot.y, R - 4, R - 4, 0, angOf (pct (-20)), angOf (pct (0)), true);
    if (! grMode) { g.setColour (ink); g.strokePath (cool, juce::PathStrokeType (1.1f)); }
    g.setFont (uiFont (8.5f, true));
    auto grAng = [] (float d) { return juce::jmap (juce::jlimit (0.0f, 20.0f, d), 0.0f, 20.0f, 0.83f, -0.83f); };   // GR: needle rests at the right, swings left
    if (grMode)
    {
        for (int d : { 0, 2, 4, 6, 8, 10, 12, 16, 20 })
        {
            const float a = grAng ((float) d);
            g.setColour (ink); g.drawLine ({ pt (a, R - 8), pt (a, R) }, 1.3f);
            const auto c = pt (a, R2 - 2);
            g.drawText (juce::String (d), juce::Rectangle<float> (c.x - 12, c.y - 6, 24, 12), juce::Justification::centred);
        }
    }
    else for (int d : { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 })
    {
        const float a = angOf (pct (d));
        g.setColour (d > 0 ? red : ink);
        g.drawLine ({ pt (a, R - 8), pt (a, R) }, 1.3f);
        if (d == -2 || d == -1) continue;
        const auto c = pt (a, R2 - 2);
        g.drawText (d > 0 ? "+" + juce::String (d) : juce::String (std::abs (d)), juce::Rectangle<float> (c.x - 12, c.y - 6, 24, 12), juce::Justification::centred);
    }
    g.setColour (ink.withAlpha (0.8f)); g.setFont (uiFont (11.0f, true));
    g.drawText (grMode ? "GR dB" : "VU", juce::Rectangle<float> (face.getX(), pivot.y - R * 0.5f, face.getWidth(), 18), juce::Justification::centred);
    g.setColour (ink.withAlpha (0.55f)); g.setFont (uiFont (8.0f));
    g.drawText (grMode ? "GAIN REDUCTION" : (vuSrc == 0 ? "IN  0 VU = -18 dBFS" : "OUT  0 VU = -18 dBFS"), face.reduced (6, 4), juce::Justification::topRight);
    const float a = grMode ? grAng (vuGr) : angOf (pct ((double) vuShown));
    g.setColour (juce::Colour (0xff1b1b1b)); g.drawLine ({ pivot, pt (a, R + 2) }, 1.6f);
    g.setColour (ink.withAlpha (0.7f)); g.setFont (uiFont (9.0f));
    g.drawText (grMode ? "-" + juce::String (vuGr, 1) + " dB" : (vuShown > -40.0f ? (vuShown >= 0 ? "+" : "") + juce::String (vuShown, 1) + " VU" : u8 ("—")), face.reduced (6, 4), juce::Justification::bottomRight);
    // glass: a soft highlight over the upper half
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.16f), face.getX(), face.getY(), juce::Colours::white.withAlpha (0.0f), face.getX(), face.getCentreY(), false));
    g.fillRoundedRectangle (face, 3.0f);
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
    meterPanelArea = right.removeFromTop (196);          // VU (top right)
    right.removeFromTop (10);
    meterArea = right.removeFromTop (150);               // readings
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
    trace.setBounds (fieldArea);                         // one big graph; the transfer curve is an overlay inside it (like the Pro-C knee display)
    curve.setVisible (false);   // retired: the curve is drawn inside the graph now
    helpBtn.setBounds (meterArea.getRight() - 14 - 64, meterArea.getY() + 8, 64, 18);
    curveBtn.setBounds (fieldArea.getX() + 300, fieldArea.getY() + 3, 96, 16);
    for (int k = 0; k < 3; ++k) vuBtn[k].setBounds (meterPanelArea.getRight() - 14 - 3 * 46 + k * 46, meterPanelArea.getY() + 10, 42, 18);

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
