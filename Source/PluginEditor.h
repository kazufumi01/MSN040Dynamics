// Copyright (c) Johan Plus Kei, Kazufumi Nishida
#pragma once
#include "PluginProcessor.h"

// Minimal editor for stage 2: six knobs, Bypass, mode, role, GR readout, guide lamps. The full UI comes in stage 4.
class DynamicsEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DynamicsEditor (DynamicsProcessor&);
    ~DynamicsEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    struct Knob { juce::Slider s; juce::Label l; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att; };

    DynamicsProcessor& proc;
    std::array<Knob, 6> knobs;
    juce::ToggleButton bypass { "Bypass" }, compare { "Hear input (level matched)" }, lessons { "Lessons" };
    juce::ComboBox role, missionBox, styleBox, levelBox;
    juce::TextButton play { "Play" }, judgeBtn { "Judge" }, hintBtn { "Hint" }, retryBtn { "Retry" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAtt;
    std::vector<jpk::lab::GuideItem> guide;
    float grDb = 0.0f;
    bool lastLessons = false;
    juce::Rectangle<int> guideArea;
    void syncLessonsUi();
};
