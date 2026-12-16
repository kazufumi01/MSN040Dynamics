// Copyright (c) Johan Plus Kei, Kazufumi Nishida
#pragma once
// MSN040 Dynamics UI: header / GR trace + transfer curve / knobs / guide lamps (My Mix) or mission result (Lessons).
#include "PluginProcessor.h"
#include "LabLookAndFeel.h"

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

class DynamicsEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int kW = 760, kH = 640;
    explicit DynamicsEditor (DynamicsProcessor&);
    ~DynamicsEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tickForSnapshot() { timerCallback(); }

private:
    void timerCallback() override;
    void syncMode();
    struct Knob { juce::Slider s; juce::Label l; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att; };

    LabLookAndFeel lnf;   // before the child components so it outlives them
    DynamicsProcessor& proc;
    TraceView trace; CurveView curve;
    std::array<Knob, 6> knobs;
    juce::TextButton modeBtn, play { "Play" }, judgeBtn, hintBtn, retryBtn, hearBtn;
    juce::ToggleButton bypass { "Bypass" };
    juce::ComboBox role, missionBox, styleBox, levelBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAtt;
    std::vector<jpk::lab::GuideItem> guide;
    juce::Rectangle<int> infoArea;
    bool shownLessons = false;
    int shownMission = -1;
};
