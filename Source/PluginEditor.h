// Copyright (c) Johan Plus Kei, Kazufumi Nishida
#pragma once
// MSN040 Dynamics UI in the Lab series layout (same places as Cleanup Lab / Pan & Width Lab):
//   header (mode, prev / lesson / level / retry / next) | left: mission card + controls | centre: GR trace + curve + tools | right: meters + result.
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "LabLookAndFeel.h"
#include "ScalingEditor.h"

class TraceView : public juce::Component
{
public:
    explicit TraceView (DynamicsProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void update() { proc.copyTrace (gr, in, out); repaint(); }
    void setCurveShown (bool b) { showCurve = b; repaint(); }
    float heldInDb() const { return heldIn; }
    float heldOutDb() const { return heldOut; }
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
private:
    bool showCurve = true;
    float thresholdY() const;
    void heldTick();
    float heldIn = -90.0f, heldOut = -90.0f; double heldInT = 0.0, heldOutT = 0.0;
    juce::Rectangle<float> thrTag;
    juce::Rectangle<float> plot;
    bool dragging = false;
    DynamicsProcessor& proc;
    std::array<float, DynamicsProcessor::kTrace> gr {}, in {}, out {};
};

class CurveView : public juce::Component
{
public:
    explicit CurveView (DynamicsProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void update (float inputDb) { lastIn = inputDb; repaint(); }
private:
    DynamicsProcessor& proc;
    float lastIn = -90.0f;
};

class DynamicsView : public juce::Component, private juce::Timer
{
public:
    explicit DynamicsView (DynamicsProcessor&);
    ~DynamicsView() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tickForSnapshot() { timerCallback(); }

    ZoomButton zoom;
    std::function<void (int, int)> onBaseSizeChanged;
    static constexpr int kW = 1400, kH = 740;

private:
    void timerCallback() override;
    void refreshTexts();
    void refreshMissionBox();
    void applyMode();
    void judge();
    float toolsHash() const;
    bool ja() const { return proc.isJapanese(); }
    juce::String tr (const char* j, const char* e) const { return juce::String::fromUTF8 (ja() ? j : e); }
    void paintHeader (juce::Graphics&);
    void paintCard (juce::Graphics&, juce::Rectangle<int>);
    void paintMyMixCard (juce::Graphics&, juce::Rectangle<int>);
    void paintMeters (juce::Graphics&, juce::Rectangle<int>);
    void paintVU (juce::Graphics&, juce::Rectangle<int>);
    void paintMeterPanel (juce::Graphics&, juce::Rectangle<int>);
    juce::Rectangle<int> meterPanelArea;
    juce::TextButton curveBtn;
    juce::TextButton helpBtn;
    bool helpOn = true;
    int hoverCell = -1;
    std::vector<std::pair<juce::Rectangle<int>, juce::String>> helpCells;   // reading labels (filled while painting) for the hover help
    juce::String helpTextFor (const juce::String&) const;
    void paintHelpBubble (juce::Graphics&);
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    bool curveShown = true;
    /** Drag up/down on a knob's number to change it (Shift = fine); a plain click still opens the text editor. Series rule (12/17). */
    void mouseDown (const juce::MouseEvent& e) override { if (auto* sl = sliderOf (e)) dragStart = sl->getValue(); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        auto* sl = sliderOf (e);
        if (sl == nullptr || ! sl->isEnabled() || e.getDistanceFromDragStartY() == 0) return;
        const double per = e.mods.isShiftDown() ? 1000.0 : 200.0;   // pixels for the whole range
        const double p0 = sl->valueToProportionOfLength (dragStart);
        sl->setValue (sl->proportionOfLengthToValue (juce::jlimit (0.0, 1.0, p0 - (double) e.getDistanceFromDragStartY() / per)), juce::sendNotificationSync);
    }
    juce::Slider* sliderOf (const juce::MouseEvent& e) { return dynamic_cast<juce::Slider*> (e.eventComponent != nullptr ? e.eventComponent->getParentComponent() : nullptr); }
    double dragStart = 0.0;
    float vuShown = -72.0f;
    int vuSrc = 1;                                  // 0 IN, 1 OUT, 2 GR (selectable like the hardware)
    float vuGr = 0.0f;                              // smoothed GR for the GR needle
    juce::TextButton vuBtn[3];
    void paintResult (juce::Graphics&, juce::Rectangle<int>);
    void paintGuide (juce::Graphics&, juce::Rectangle<int>);
    void paintToolsPanel (juce::Graphics&, juce::Rectangle<int>);
    juce::String criteriaText() const;
    const jpk::lab::ScoreResult& shownScore() const { return proc.isLiveScore() ? score : proc.judged; }
    bool scoreVisible() const { return proc.isLiveScore() || proc.hasJudged; }

    DynamicsProcessor& proc;
    LabLookAndFeel lnf;   // before the child components so it outlives them
    TraceView trace; CurveView curve;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::array<juce::Slider, 6> knobs;
    std::array<juce::Label, 6> knobLabels;
    std::array<std::unique_ptr<SA>, 6> knobAtt;
    juce::ToggleButton bypassBtn;
    std::unique_ptr<BA> bypassAtt;

    juce::ComboBox missionBox, levelBox, styleBox, roleBox;
    juce::TextButton prevBtn, retryBtn, nextBtn, revealBtn, langBtn, hintBtn, playBtn, matchBtn, judgeBtn;
    juce::ToggleButton liveBtn;
    juce::TextButton modeMyBtn, modeLessonBtn, compareBtn;   // header: My Mix | Lessons, hold to hear the input
    std::vector<jpk::lab::GuideItem> guide;
    int lastMode = -1, lastMission = -1;
    juce::Rectangle<int> headerArea, cardArea, fieldArea, toolsArea, meterArea, resultArea;
    jpk::dyn::DynMeter::Result reading;
    jpk::dyn::DynMeter::OnsetResult onsets;
    jpk::lab::ScoreResult score;
    float lastHash = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DynamicsView)
};

class DynamicsEditor : public ScalingEditor<DynamicsView, DynamicsProcessor>
{
public:
    explicit DynamicsEditor (DynamicsProcessor& p) : ScalingEditor (p, DynamicsView::kW, DynamicsView::kH, "MSN040Dynamics") {}
    void tickForSnapshot() { getView().tickForSnapshot(); }
};
