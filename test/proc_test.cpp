// Copyright (c) Johan Plus Kei, Kazufumi Nishida
// Processor-level tests: T1 bit-exact at defaults, T9 latency 0, T8 mode snapshot + state round trip, makeup, guide lamps.
#include "PluginProcessor.h"
#include <cstdio>
#include <random>
#include <string>

static int fails = 0;
#define CHECK(c, msg) do { const bool ok_ = (c); std::printf("  %-62s %s\n", msg, ok_ ? "OK" : "FAIL"); if (! ok_) ++fails; } while (0)

static void setP (DynamicsProcessor& p, const char* id, float plain)
{
    auto* q = p.apvts.getParameter (id);
    q->setValueNotifyingHost (q->convertTo0to1 (plain));
}

static juce::AudioBuffer<float> noise (int n, float amp, unsigned seed)
{
    std::mt19937 g (seed); std::uniform_real_distribution<float> d (-1.0f, 1.0f);
    juce::AudioBuffer<float> b (2, n);
    for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) b.setSample (c, i, d (g) * amp);
    return b;
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    const double fs = 48000.0;
    juce::MidiBuffer midi;

    std::printf ("T1 ratio 1:1 is bit exact\n");
    {
        DynamicsProcessor p; p.setPlayConfigDetails (2, 2, fs, 256); p.prepareToPlay (fs, 256);
        CHECK (std::abs (p.apvts.getRawParameterValue (pid::ratio)->load() - 4.0f) < 0.05f
            && std::abs (p.apvts.getRawParameterValue (pid::thr)->load() + 16.0f) < 0.05f, "a new My Mix instance starts compressing (4:1, -16 dB)");
        setP (p, pid::ratio, 1.0f);
        auto in = noise (256 * 40, 0.5f, 1); auto out = in;
        bool same = true;
        for (int pos = 0; pos < in.getNumSamples(); pos += 256)
        {
            juce::AudioBuffer<float> blk (out.getArrayOfWritePointers(), 2, pos, 256);
            p.processBlock (blk, midi);
        }
        for (int c = 0; c < 2; ++c) for (int i = 0; i < in.getNumSamples(); ++i) same &= (in.getSample (c, i) == out.getSample (c, i));
        CHECK (same, "ratio 1:1, makeup 0, output == input");
        CHECK (p.getLatencySamples() == 0, "T9 latency 0");
    }

    std::printf ("Compression and makeup\n");
    {
        DynamicsProcessor p; p.setPlayConfigDetails (2, 2, fs, 256); p.prepareToPlay (fs, 256);
        setP (p, pid::thr, -30.0f); setP (p, pid::ratio, 4.0f);
        auto in = noise (48000 * 8, 0.5f, 2); auto out = in;
        for (int pos = 0; pos + 256 <= in.getNumSamples(); pos += 256)
        {
            juce::AudioBuffer<float> blk (out.getArrayOfWritePointers(), 2, pos, 256);
            p.processBlock (blk, midi);
        }
        const auto r = p.reading();
        CHECK (r.valid && r.grPk > 5.0f, "GR is measured when the threshold is low");
        const float rmsIn = in.getRMSLevel (0, 0, in.getNumSamples()), rmsOut = out.getRMSLevel (0, 0, in.getNumSamples());
        CHECK (rmsOut < rmsIn, "output is quieter than input");
        // makeup +6 dB: after 1 s the level difference to makeup 0 is 6 dB
        setP (p, pid::makeup, 6.0f);
        auto out2 = in;
        for (int pos = 0; pos + 256 <= in.getNumSamples(); pos += 256)
        {
            juce::AudioBuffer<float> blk (out2.getArrayOfWritePointers(), 2, pos, 256);
            p.processBlock (blk, midi);
        }
        const float d = juce::Decibels::gainToDecibels (out2.getRMSLevel (0, 48000 * 6, 48000) / out.getRMSLevel (0, 48000 * 6, 48000));
        std::printf ("    makeup +6 dB gives %.2f dB\n", d);
        CHECK (std::abs (d - 6.0f) < 0.3f, "makeup +6 dB = +6 dB (±0.3)");
    }

    std::printf ("Bypass and mono input\n");
    {
        DynamicsProcessor p; p.setPlayConfigDetails (1, 2, fs, 256); p.prepareToPlay (fs, 256);
        setP (p, pid::thr, -30.0f); setP (p, pid::ratio, 8.0f); setP (p, pid::bypass, 1.0f);
        auto in = noise (256, 0.5f, 3); juce::AudioBuffer<float> io (2, 256); io.clear();
        io.copyFrom (0, 0, in, 0, 0, 256);
        auto ref = io;
        for (int k = 0; k < 20; ++k) { io.copyFrom (0, 0, in, 0, 0, 256); p.processBlock (io, midi); }
        bool same = true; for (int i = 0; i < 256; ++i) same &= (io.getSample (0, i) == in.getSample (0, i));
        CHECK (same, "bypass passes the input unchanged");
    }

    std::printf ("T8 mode snapshot and state\n");
    {
        DynamicsProcessor p; p.setPlayConfigDetails (2, 2, fs, 256); p.prepareToPlay (fs, 256);
        setP (p, pid::thr, -24.0f); setP (p, pid::ratio, 6.0f); setP (p, pid::attack, 20.0f);
        p.setMode (jpk::lab::Mode::Lessons);
        CHECK (std::abs (p.apvts.getRawParameterValue (pid::ratio)->load() - 3.0f) < 1e-3f, "Lessons starts at mission 1-1 start values (ratio 3)");
        setP (p, pid::thr, -10.0f);
        p.setMode (jpk::lab::Mode::MyMix);
        CHECK (std::abs (p.apvts.getRawParameterValue (pid::thr)->load() + 24.0f) < 0.11f
            && std::abs (p.apvts.getRawParameterValue (pid::ratio)->load() - 6.0f) < 0.11f
            && std::abs (p.apvts.getRawParameterValue (pid::attack)->load() - 20.0f) < 0.3f, "My Mix values come back after Lessons");
        juce::MemoryBlock mb; p.setMode (jpk::lab::Mode::Lessons); p.getStateInformation (mb);
        DynamicsProcessor q; q.setPlayConfigDetails (2, 2, fs, 256); q.prepareToPlay (fs, 256);
        q.setStateInformation (mb.getData(), (int) mb.getSize());
        CHECK (q.isMyMix(), "a saved Lessons session opens in My Mix (DAW)");
        CHECK (std::abs (q.apvts.getRawParameterValue (pid::ratio)->load() - 6.0f) < 0.11f, "and your values are restored");
    }

    std::printf ("Guide lamps\n");
    {
        DynamicsProcessor p; p.setPlayConfigDetails (2, 2, fs, 256); p.prepareToPlay (fs, 256);
        auto g0 = p.guideItems();
        CHECK (! g0.empty() && g0[0].lamp == jpk::lab::Lamp::Off, "ratio 1:1: no lamp");
        setP (p, pid::thr, -40.0f); setP (p, pid::ratio, 10.0f);
        auto in = noise (48000 * 8, 0.5f, 4);
        for (int pos = 0; pos + 256 <= in.getNumSamples(); pos += 256)
        {
            juce::AudioBuffer<float> blk (in.getArrayOfWritePointers(), 2, pos, 256);
            p.processBlock (blk, midi);
        }
        auto g1 = p.guideItems();
        CHECK (g1[0].lamp == jpk::lab::Lamp::Red, "heavy compression: GR lamp red");
    }

    std::printf ("Lessons\n");
    auto runSec = [&] (DynamicsProcessor& p, double sec)
    {
        juce::AudioBuffer<float> b (2, 256);
        for (int k = 0; k < (int) (sec * fs / 256); ++k) { b.clear(); p.processBlock (b, midi); }
        return b;
    };
    auto fresh = [&] (DynamicsProcessor& p, int mission)
    {
        p.setPlayConfigDetails (2, 2, fs, 256); p.prepareToPlay (fs, 256);
        p.setMode (jpk::lab::Mode::Lessons); p.setMission (mission);
    };
    {
        DynamicsProcessor p; fresh (p, 0);
        auto silent = runSec (p, 0.2);
        CHECK (silent.getMagnitude (0, 256) == 0.0f, "stopped: silence");
        p.setPlaying (true); runSec (p, 8.0);
        const auto r = p.reading();
        CHECK (r.valid, "playing: meter has numbers");
        CHECK (! p.toolFree (pid::ratio) && p.toolFree (pid::thr), "1-1: ratio locked, threshold free");
        // locked ratio: the parameter value is ignored (two identical runs, only the ratio parameter differs)
        auto gr = [&] (float ratioParam) { DynamicsProcessor q; fresh (q, 0); setP (q, pid::thr, -24.0f); setP (q, pid::ratio, ratioParam); q.setPlaying (true); runSec (q, 8.0); return q.reading().grPk; };
        const float g3 = gr (3.0f), g12 = gr (12.0f);
        std::printf ("    GRpk with ratio param 3 / 12: %.3f / %.3f dB\n", g3, g12);
        CHECK (std::abs (g3 - g12) < 1.0e-4f, "locked ratio cannot be changed");
    }
    // calibration sweeps (printed for every run; assertions only where the design already promises a result)
    {
        std::printf ("  sweep 1-1 (thr -> GRpk / time compressing %%), advanced tolerance\n");
        for (int st = 0; st < 5; ++st)
        {
            DynamicsProcessor p; fresh (p, 0); p.setStyle (st); p.setPlaying (true);
            std::string row = "    style " + std::to_string (st) + ":";
            for (float thr = -4.0f; thr >= -40.0f; thr -= 4.0f)
            {
                setP (p, pid::thr, thr); runSec (p, 9.0); const auto r = p.reading();
                char b[64]; std::snprintf (b, sizeof b, "  %.0f:%.1f/%.0f", thr, r.grPk, r.activePct); row += b;
            }
            std::printf ("%s\n", row.c_str());
        }
        std::printf ("  sweep 1-2 (ratio -> GRpk dB), thr -18, goal 6.0 +- 0.8\n");
        for (int st = 0; st < 5; ++st)
        {
            DynamicsProcessor p; fresh (p, 1); p.setStyle (st); p.setLevel (2); p.setPlaying (true);
            std::string row = "    style " + std::to_string (st) + ":"; float best = 0.0f, bestR = 0.0f;
            for (float ra : { 1.5f, 2.0f, 3.0f, 4.0f, 6.0f, 8.0f, 12.0f })
            {
                setP (p, pid::ratio, ra); runSec (p, 9.0); const auto r = p.reading();
                char b[64]; std::snprintf (b, sizeof b, "  %.1f:%.1f", ra, r.grPk); row += b;
            }
            std::printf ("%s\n", row.c_str());
            for (float ra = 1.5f; ra <= 20.0f; ra += 0.5f)
            { setP (p, pid::ratio, ra); runSec (p, 9.0); const auto s = p.currentScore(); if (s.valid && s.score > best) { best = s.score; bestR = ra; } }
            std::printf ("    style %d: best score %.0f at ratio %.1f\n", st, best, bestR);
            CHECK (best >= 60.0f, "1-2: a ratio passes at the advanced tolerance");
        }
        std::printf ("  sweep 1-3 (attack/release -> head-through / recovery dB), drums thr -20 ratio 4\n");
        for (int st : { 0, 2 })
        {
            DynamicsProcessor p; fresh (p, 2); p.setStyle (st); p.setPlaying (true);
            for (float rel : { 60.0f, 120.0f, 250.0f })
            {
                std::string row = "    style " + std::to_string (st) + " rel " + std::to_string ((int) rel) + ":";
                for (float at : { 1.0f, 5.0f, 15.0f, 30.0f, 60.0f })
                {
                    setP (p, pid::attack, at); setP (p, pid::release, rel); runSec (p, 9.0); const auto o = p.onsetReading();
                    char b[64]; std::snprintf (b, sizeof b, "  a%.0f:%.2f/%.2f", at, o.headThrough, o.recoveryDb); row += b;
                }
                std::printf ("%s\n", row.c_str());
            }
        }
        std::printf ("  sweep 2-1 (thr -> GRpk), drums\n");
        for (int st = 0; st < 5; ++st)
        {
            DynamicsProcessor p; fresh (p, 4); p.setStyle (st); p.setPlaying (true);
            std::string row = "    style " + std::to_string (st) + ":";
            float best = 0.0f, bestThr = 0.0f;
            for (float thr = -2.0f; thr >= -40.0f; thr -= 1.0f)
            {
                setP (p, pid::thr, thr); runSec (p, 9.0); const auto s = p.currentScore();
                if (s.valid && s.score > best) { best = s.score; bestThr = thr; }
            }
            std::printf ("    style %d: best score %.0f at threshold %.0f\n", st, best, bestThr);
            CHECK (best >= 60.0f, "2-1: a threshold passes at the advanced tolerance");
        }
    }
    {   // 1-3 on drums: kick onsets are found
        DynamicsProcessor p; fresh (p, 2); p.setPlaying (true); runSec (p, 9.0);
        const auto o = p.onsetReading();
        CHECK (o.valid && o.hits >= 2, "1-3: kick hits found for head-through / recovery");
        std::printf ("    head-through %.2f, recovery %.2f dB, hits %d\n", o.headThrough, o.recoveryDb, o.hits);
    }
    {   // 1-4: Bypass must be used; level difference measured
        DynamicsProcessor p; fresh (p, 3); p.setPlaying (true); runSec (p, 8.0);
        CHECK (! p.bypassWasUsed(), "1-4: bypass not used yet");
        auto s0 = p.currentScore(); CHECK (s0.valid && ! s0.passed, "1-4: not passed before comparing");
        setP (p, pid::bypass, 1.0f); runSec (p, 1.0); setP (p, pid::bypass, 0.0f); runSec (p, 8.0);
        CHECK (p.bypassWasUsed(), "1-4: bypass use is noticed");
        std::printf ("    level difference out-in: %.2f dB\n", p.levelDiffDb());
        CHECK (p.levelDiffDb() < -0.5f, "compression makes the output quieter");
        // makeup brings it back
        setP (p, pid::makeup, -p.levelDiffDb()); runSec (p, 8.0);
        std::printf ("    after makeup %.1f dB: out-in %.2f dB\n", -p.levelDiffDb(), p.levelDiffDb());
    }

    std::printf ("Calibration: every mission has an answer (advanced tolerance) and the start state does not pass\n");
    for (int mi = 0; mi < 7; ++mi)
    {
        const auto& ms = dm::missionAt (mi);
        for (int st = 0; st < 5; ++st)
        {
            DynamicsProcessor p; fresh (p, mi); p.setStyle (st); p.setLevel (2); p.setPlaying (true);
            runSec (p, 12.0);
            const auto s0 = p.currentScore();
            const bool startPasses = s0.valid && s0.passed;
            float best = 0.0f; juce::String how;
            auto tryNow = [&] (const juce::String& d) { runSec (p, 9.0); const auto s = p.currentScore(); if (s.valid && s.score > best) { best = s.score; how = d; } };
            if (mi == 0 || mi == 4) { for (float thr = -2.0f; thr >= -40.0f; thr -= 1.0f) { setP (p, pid::thr, thr); tryNow ("thr " + juce::String (thr, 0)); } }
            else if (mi == 1) { for (float ra = 1.5f; ra <= 20.0f; ra += 0.5f) { setP (p, pid::ratio, ra); tryNow ("ratio " + juce::String (ra, 1)); } }
            else if (mi == 2 || mi == 5)
            {
                for (float at : { 5.0f, 10.0f, 15.0f, 20.0f, 30.0f, 40.0f, 60.0f, 80.0f })
                    for (float rel : { 40.0f, 60.0f, 80.0f, 100.0f, 150.0f, 200.0f })
                    { setP (p, pid::attack, at); setP (p, pid::release, rel); tryNow ("attack " + juce::String (at, 0) + " release " + juce::String (rel, 0)); }
            }
            else
            {   // 1-4 / 2-3: Bypass once, then Makeup = the measured level difference
                setP (p, pid::bypass, 1.0f); runSec (p, 1.0); setP (p, pid::bypass, 0.0f); runSec (p, 12.0);
                setP (p, pid::makeup, juce::jlimit (-12.0f, 24.0f, -p.levelDiffDb())); tryNow ("makeup " + juce::String (-p.levelDiffDb(), 1));
            }
            std::printf ("    %s style %d: start passes=%d, best %.0f (%s)\n", ms.code, st, (int) startPasses, best, how.toRawUTF8());
            CHECK (! startPasses && best >= 60.0f, (juce::String (ms.code) + " style " + juce::String (st) + ": start fails, an answer passes").toRawUTF8());
        }
    }

    std::printf (fails == 0 ? "\nALL OK\n" : "\n%d FAILED\n", fails);
    return fails == 0 ? 0 : 1;
}
