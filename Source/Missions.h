// Copyright (c) Johan Plus Kei, Kazufumi Nishida
#pragma once
#include "LabMission.h"
#include <array>
#include <vector>

// MSN040 Dynamics: the 7 missions of v0.1 (Study Note basic 5 and 10). All numbers are PROVISIONAL until the material calibration (stage 5).
// Tolerances are the "advanced" ones; jpk::lab::toleranceScale() widens them for intermediate (×1.6) and beginner (×2.5).
// "At most X" goals are written as centre ± half-width.
namespace dm
{
using jpk::lab::Text;

enum class Metric { GRpk, Active, RangeShrink, HeadThrough, Recovery, LevelDiff };

struct Goal { Metric m; Text name; const char* unit; float ref, tol; int decimals; };

struct Mission
{
    const char* code;
    Text title, task;
    // start / locked values
    float thr, ratio, knee, attack, release, makeup;
    // which tools you may move (false = locked at the value above)
    bool freeThr, freeRatio, freeKnee, freeAttack, freeRelease, freeMakeup;
    bool drumsOnly;       // kick + hats/snare stem only; the kick hits are the beat grid for head-through / recovery
    bool needsBypass;     // you must have listened to the Bypass at least once
    std::vector<Goal> goals;
    std::array<Text, 3> hints;
};

inline const std::array<Mission, 7>& missions()
{
    using M = Metric;
    static const std::array<Mission, 7> t { {
        { "1-1", { "Threshold：どこからかけるか", "Threshold: where it starts" },
          { "Ratio 3・Attack 10・Release 150 で固定。Threshold だけで、いちばん大きい所が約4.5 dB縮むようにする。", "Ratio 3, Attack 10, Release 150 are fixed. Use Threshold alone so the loudest parts are reduced by about 4.5 dB." },
          0.0f, 3.0f, 6.0f, 10.0f, 150.0f, 0.0f,  true, false, false, false, false, false, false, false,
          { { M::GRpk, { "GR（ピーク）", "GR (peak)" }, "dB", 4.5f, 0.6f, 1 } },   // "time compressing 40 %" dropped: on this material 4.5 dB means ~80 % (measured), so the two goals contradict
          { { { "Thresholdを下げるほど、かかる時間と量が増えます。", "Lower Threshold = more time and more reduction." },
              { "GRメーターを見ながら、大きい所で4〜5 dB振れる位置を探す。", "Watch the GR meter: find where the loud parts show 4 to 5 dB." },
              { "−25 dB 付近から始めて、0.5 dBずつ動かしてみましょう。", "Start around −25 dB and move in 0.5 dB steps." } } } },
        { "1-2", { "Ratio：どれだけ潰すか", "Ratio: how hard it squeezes" },
          { "Threshold −23 で固定。Ratio だけで、いちばん大きい所が約6 dB縮むようにする。", "Threshold −23 is fixed. Use Ratio alone so the loudest parts are reduced by about 6 dB." },
          -23.0f, 1.0f, 6.0f, 10.0f, 150.0f, 0.0f,  false, true, false, false, false, false, false, false,
          { { M::GRpk, { "GR（ピーク）", "GR (peak)" }, "dB", 6.0f, 0.8f, 1 } },   // 12/17 user chose A: GR instead of RANGE shrink (RANGE was not monotonic in Ratio)
          { { { "Ratio が大きいほど、Threshold を超えた分が強く抑えられ、GR が増えます。", "A higher Ratio holds the part above Threshold down harder, so GR grows." },
              { "GRメーターを見ながら、大きい所で6 dB前後になる Ratio を探す。", "Watch the GR meter and find the Ratio that shows about 6 dB on the loud parts." },
              { "2:1 から 6:1 の間で探し、1:1 に戻して比べる。", "Search between 2:1 and 6:1 and compare with 1:1." } } } },
        { "1-3", { "Attack / Release：ドラムの頭と戻り", "Attack / Release on drums" },
          { "ドラムで Threshold −27・Ratio 4 固定。Attack でキックの頭を通し、Release で次の拍までに戻す。", "On drums with Threshold −27 and Ratio 4 fixed: let the kick head through with Attack, and recover before the next hit with Release." },
          -27.0f, 4.0f, 6.0f, 1.0f, 400.0f, 0.0f,  false, false, false, true, true, false, true, false,
          { { M::HeadThrough, { "頭の通り（小さいほど通る）", "Head through (lower = more)" }, "", 0.25f, 0.25f, 2 }, { M::Recovery, { "次の拍での戻り残り", "Gain reduction left at the next hit" }, "dB", 0.5f, 0.5f, 2 } },
          { { { "Attack が遅いほど、頭がかかる前に通り抜けます。", "A slower Attack lets the head pass before the gain drops." },
              { "Release が長いと、次の拍までに戻りきらず、かかりっぱなしになります。", "A long Release does not recover before the next hit." },
              { "Attack 20〜40 ms、Release 80〜150 ms あたりから探す。", "Try Attack 20 to 40 ms and Release 80 to 150 ms." } } } },
        { "1-4", { "Makeup：同じ音量で聴き比べる", "Makeup: compare at the same level" },
          { "かかり方は固定。Makeup で出力の音量を入力に合わせ、Bypass と聴き比べる。", "The compression is fixed. Match the output loudness to the input with Makeup, and compare with Bypass." },
          -29.0f, 3.0f, 6.0f, 10.0f, 150.0f, 0.0f,  false, false, false, false, false, true, false, true,
          { { M::LevelDiff, { "音量差（出力−入力）", "Level difference (out − in)" }, "dB", 0.0f, 0.2f, 1 } },
          { { { "圧縮すると全体が小さくなります。その分を Makeup で戻します。", "Compression makes the whole thing quieter. Makeup gives it back." },
              { "Bypass と切り替えて、大きく聞こえる方が良い音に感じていないか確認する。", "Switch Bypass and check that louder does not just sound better." },
              { "GRの平均より少し小さい値から始める。", "Start a little below the average gain reduction." } } } },
        { "2-1", { "ドラムバス：Threshold で1〜3 dB", "Drum bus: 1 to 3 dB with Threshold" },
          { "Ratio 4・Attack 30・Release 100 で固定。Threshold だけで、GR が約2 dB（1〜3 dB）になるようにする。", "Ratio 4, Attack 30, Release 100 are fixed. Use Threshold alone so the GR is about 2 dB (1 to 3 dB)." },
          0.0f, 4.0f, 6.0f, 30.0f, 100.0f, 0.0f,  true, false, false, false, false, false, true, false,
          { { M::GRpk, { "GR（ピーク）", "GR (peak)" }, "dB", 2.0f, 0.4f, 1 } },
          { { { "バスのコンプは「かかっているのが分かるか分からないか」の量。", "Bus compression should be just noticeable." },
              { "GR が2 dB前後で止まる Threshold を探す。", "Find a Threshold where GR stays around 2 dB." },
              { "−21 dB 付近から始める。", "Start around −21 dB." } } } },
        { "2-2", { "ドラムバス：Attack / Release をテンポに合わせる", "Drum bus: Attack / Release to the tempo" },
          { "Threshold −21 で固定。Attack と Release を動かして、頭を潰さず、次の拍までに戻し、GR は1〜3 dBに保つ。", "Threshold −21 is fixed. Move Attack and Release so the head passes, it recovers by the next hit, and the GR stays at 1 to 3 dB." },
          -21.0f, 4.0f, 6.0f, 5.0f, 400.0f, 0.0f,  false, false, false, true, true, false, true, false,
          { { M::HeadThrough, { "頭の通り（小さいほど通る）", "Head through (lower = more)" }, "", 0.25f, 0.25f, 2 }, { M::Recovery, { "次の拍での戻り残り", "Gain reduction left at the next hit" }, "dB", 0.25f, 0.25f, 2 }, { M::GRpk, { "GR（ピーク）", "GR (peak)" }, "dB", 2.0f, 1.0f, 1 } },
          { { { "テンポが速いほど、Release は短くします。", "The faster the tempo, the shorter the Release." },
              { "Attack を伸ばすと頭が残り、縮むとパンチが減ります。", "A longer Attack keeps the head; a shorter one loses punch." },
              { "拍の間隔（60000÷BPM ms）の半分以下を Release の目安に。", "Keep Release under half of the beat length (60000 ÷ BPM ms)." } } } },
        { "2-3", { "ドラムバス：Makeup と Bypass", "Drum bus: Makeup and Bypass" },
          { "かかり方は固定。Makeup で音量を合わせ、Bypass と聴き比べて「まとまり」を確かめる。", "The compression is fixed. Match the level with Makeup and compare with Bypass to hear the glue." },
          -21.0f, 4.0f, 6.0f, 30.0f, 100.0f, 0.0f,  false, false, false, false, false, true, true, true,
          { { M::LevelDiff, { "音量差（出力−入力）", "Level difference (out − in)" }, "dB", 0.0f, 0.2f, 1 } },
          { { { "音量を合わせないと、大きい方が良く聞こえます。", "If the level is not matched, the louder one sounds better." },
              { "Bypass と切り替えて、音量差ではなく「まとまり」を聴く。", "Switch Bypass and listen for glue, not loudness." },
              { "Makeup は GR の平均に近い値になります。", "Makeup ends up close to the average GR." } } } },
    } };
    return t;
}
// "Reveal": a worked answer range (measured on the five demo loops in stage 5; differs a little by style)
inline Text answerAt (int i)
{
    static const Text a[7] {
        { "例：Threshold は −21〜−23 dB あたり。", "Example: Threshold around −21 to −23 dB." },
        { "例：Ratio は 4〜8 あたり（スタイルで変わります）。", "Example: Ratio around 4 to 8 (it varies with the style)." },
        { "例：Attack 20〜80 ms、Release 40〜80 ms。", "Example: Attack 20 to 80 ms, Release 40 to 80 ms." },
        { "例：Makeup は約 6 dB（GR の平均あたり）。", "Example: Makeup about 6 dB (near the average GR)." },
        { "例：Threshold は −20〜−22 dB。", "Example: Threshold −20 to −22 dB." },
        { "例：Attack 20〜60 ms、Release 100〜200 ms。", "Example: Attack 20 to 60 ms, Release 100 to 200 ms." },
        { "例：Makeup は約 1 dB。", "Example: Makeup about 1 dB." } };
    return a[(size_t) juce::jlimit (0, 6, i)];
}
// Flat Instrument: one line per step (** = bold: the control name), and the English short name for the lesson selector.
struct Steps { std::array<Text, 4> s; };
inline const Steps& stepsAt (int i)
{
    static const Steps t[7] {
        { { { { "**Ratio 3・Attack 10・Release 150** は固定", "**Ratio 3 · Attack 10 · Release 150** fixed" },
               { "**Threshold** だけを動かす", "Move **Threshold** only" },
               { "大きい所の **GR** を約 4.5 dB に", "Bring the loud parts' **GR** to about 4.5 dB" },
               { "**JUDGE** を押す", "Press **JUDGE**" } } } },
        { { { { "**Threshold −23** は固定", "**Threshold −23** fixed" },
               { "**Ratio** だけを動かす", "Move **Ratio** only" },
               { "大きい所の **GR** を約 6 dB に", "Bring the loud parts' **GR** to about 6 dB" },
               { "**JUDGE** を押す", "Press **JUDGE**" } } } },
        { { { { "**Threshold −27・Ratio 4** は固定（ドラム）", "**Threshold −27 · Ratio 4** fixed (drums)" },
               { "**Attack** でキックの頭を通す", "**Attack** lets the kick head through" },
               { "**Release** で次の拍までに戻す", "**Release** recovers by the next hit" },
               { "**JUDGE** を押す", "Press **JUDGE**" } } } },
        { { { { "かかり方は **固定**", "The compression is **fixed**" },
               { "**MAKEUP** で出力を入力に合わせる", "Match output to input with **MAKEUP**" },
               { "**BYPASS** と聴き比べる", "Compare with **BYPASS**" },
               { "**JUDGE** を押す", "Press **JUDGE**" } } } },
        { { { { "**Ratio 4・Attack 30・Release 100** は固定", "**Ratio 4 · Attack 30 · Release 100** fixed" },
               { "**Threshold** だけを動かす", "Move **Threshold** only" },
               { "**GR** を 1〜3 dB にする", "Bring **GR** to 1-3 dB" },
               { "**JUDGE** を押す", "Press **JUDGE**" } } } },
        { { { { "**Threshold −21** は固定", "**Threshold −21** fixed" },
               { "**Attack** で頭を通す", "**Attack** lets the head through" },
               { "**Release** で戻し、**GR** は 1〜3 dB", "**Release** recovers; keep **GR** at 1-3 dB" },
               { "**JUDGE** を押す", "Press **JUDGE**" } } } },
        { { { { "かかり方は **固定**", "The compression is **fixed**" },
               { "**MAKEUP** で音量を合わせる", "Match the level with **MAKEUP**" },
               { "**BYPASS** と聴き比べる", "Compare with **BYPASS**" },
               { "**JUDGE** を押す", "Press **JUDGE**" } } } }
    };
    return t[juce::jlimit (0, 6, i)];
}
inline const char* shortName (int i)
{
    static const char* n[7] { "THRESHOLD / WHERE IT STARTS", "RATIO / HOW HARD", "ATTACK RELEASE / DRUMS", "MAKEUP / LEVEL MATCH", "DRUM BUS / THRESHOLD", "DRUM BUS / ATTACK RELEASE", "DRUM BUS / MAKEUP" };
    return n[juce::jlimit (0, 6, i)];
}
inline const Mission& missionAt (int i) { return missions()[(size_t) juce::jlimit (0, (int) missions().size() - 1, i)]; }
}
