// Copyright (c) Johan Plus Kei, Kazufumi Nishida
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Compressor.h"
#include "DynMeter.h"
#include "LevelMatch.h"
#include "LabMission.h"
#include "MyMix.h"

namespace pid
{
static const char* thr      = "thr";
static const char* ratio    = "ratio";
static const char* knee     = "knee";
static const char* attack   = "attack";
static const char* release  = "release";
static const char* makeup   = "makeup";
static const char* bypass   = "bypass";
static const char* matchLvl = "matchLvl";
}

class DynamicsProcessor : public juce::AudioProcessor
{
public:
    DynamicsProcessor();
    ~DynamicsProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::ValueTree uiState { "UI" };

    // My Mix = a real compressor on your own track. Lessons (missions) arrive in a later stage.
    jpk::lab::Mode getMode() const { return modeA.load() == 0 ? jpk::lab::Mode::MyMix : jpk::lab::Mode::Lessons; }
    bool isMyMix() const { return modeA.load() == 0; }
    void setMode (jpk::lab::Mode m);
    int getRole() const { return (int) uiState.getProperty ("role", 0); }
    void setRole (int r) { uiState.setProperty ("role", juce::jlimit (0, jpk::lab::kNumRoles - 1, r), nullptr); }
    std::vector<jpk::lab::GuideItem> guideItems() const;   // message thread
    std::atomic<bool> compareHeld { false };               // hold = hear the input, level matched

    bool isJapanese() const { return (bool) uiState.getProperty ("ja", true); }
    void setJapanese (bool ja) { uiState.setProperty ("ja", ja, nullptr); }

    /** Message thread: the latest numbers (published by the audio thread about 10 times a second). */
    jpk::dyn::DynMeter::Result reading() const { const juce::SpinLock::ScopedLockType sl (readLock); return lastReading; }
    float grNowDb() const { return grNow.load(); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    jpk::dyn::Params currentParams() const;

    std::atomic<int> modeA { 0 };
    double sr = 48000.0;
    std::unique_ptr<jpk::dyn::Core> core;
    jpk::dyn::DynMeter meter;
    jpk::LevelMatch lm;
    juce::AudioBuffer<float> inBuf, outBuf;
    std::vector<float> grBuf;
    float makeupGain = 1.0f;
    int sinceReading = 0;
    mutable juce::SpinLock readLock;
    jpk::dyn::DynMeter::Result lastReading;
    std::atomic<float> grNow { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DynamicsProcessor)
};
