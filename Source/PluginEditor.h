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
private:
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
    static constexpr int kW = 1400, kH = 800;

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
