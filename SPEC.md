# SPEC — MSN040 Dynamics（Compressor）

設計の正本：Claude ドキュメント「MSN040 Dynamics（Compressor）設計仕様 v0.1」https://claude.ai/artifact/HW43ShzQQdiDpxgnAPyCHS
ここには実装に必要な現在の仕様だけを書く（経緯は DECISIONS.md）。

## 識別
- PRODUCT_NAME / PLUGIN_NAME：`MSN040 Dynamics`　UI タイトル：`Mix Study Note 040 Dynamics — Compressor`
- PLUGIN_CODE `Ms40`、MANUFACTURER `Jpkl`、BUNDLE_ID `com.jpk.msn040`、フォルダ `MSN040Dynamics`
- 対応する Study Note：基礎5（コンプ）・基礎10（バス処理）のコンプ部分

## DSP
- `jpk::dyn::Core`（jpk-lab-core の Compressor.h）。Attack/Release は 1 極の時定数（63 %）で、ハードウェアの ms 定義ではない。
- Ratio 1:1・Makeup 0 は素通し（ビット一致）。レイテンシ 0。ステレオリンク検出。モノ入力は両側へ複製。
- Makeup は製品側で適用（20 ms 平滑）。コアの makeup は 0 固定。

## パラメータ（ID は追加のみ）
| ID | 範囲 | 既定 |
|---|---|---|
| thr | −60…0 dB | 0 |
| ratio | 1…20（中心 4） | 1.0 |
| knee | 0…24 dB | 6 |
| attack | 0.1…300 ms（中心 5） | 10 |
| release | 10…2000 ms（中心 200） | 150 |
| makeup | −12…+24 dB | 0 |
| bypass | bool | off |
| matchLvl | bool | on |

モード・役割・進捗は `uiState`（ValueTree）。Lessons 入場時に thr/ratio/knee/attack/release/makeup/bypass を MyMixSnapshot で保存し、My Mix に戻すと復元。DAW では保存データが Lessons でも My Mix で開く。

## 自分の曲モード（段階2で実装済み）
- 入力に実際に効く。「入力を聴く」押している間は入力をレベル合わせ（LevelMatch）して試聴。
- ガイドランプ（閾値はすべて仮・採点なし）：
  - GR（ピーク）：Bus/Mix は黄>3・赤>5 dB、他は黄>6・赤>10 dB。Ratio 1:1 は灯なし（「何もしていません」）。
  - 圧縮している時間：黄>90 %、赤>98 %。
  - Kick/Snare で Attack<5 ms かつ GR>2 dB：黄。
- 測定：DynMeter（直近6秒、GRpk=10 ms ピークの95パーセンタイル、入力 RMS −70 dBFS 超のみ）。

## 練習モード（段階3で実装済み。数値はすべて仮・段階5で素材校正）
- ミッション7件は `Source/Missions.h`（基礎5：1-1〜1-4、基礎10：2-1〜2-3）。許容は上級、中級×1.6、初級×2.5。
- 素材：StemSynth のデモ（5スタイル）。ドラム系（1-3・2-x）はキック＋ハット/スナレ、他は4ステム。ループ2小節目を −4 dB にして大小差を作る。
- ロック：ミッションが固定するツールは、ノブ・ホスト操作に関わらず音声側でミッション値に固定（ノブは無効表示）。
- 判定：［判定する］で数値を確定。GR（ピーク）／RANGE の縮み／頭の通り・戻り（キックの拍位置から測定）／音量差（K特性、デモ1ループぶんの窓で出力−入力）／Bypass で聴き比べたか。合格は全項目が許容内。
- ヒント3段、進捗は共有設定ファイル（`MSN040Dynamics.passed` / `.hints`）。
- 1-1 は GR（ピーク）のみ判定（「圧縮している時間 40 %」は、4.5 dB のとき実測で約80 %になり両立しないため外した）。
- 1-2 は GR（ピーク）6.0±0.8 dB の判定（12/17ユーザー決定A。RANGE の縮みは Ratio に単調でなかったため）。実測：5スタイルとも合格する Ratio あり（3.5〜11.5、Rock は大きめ）。

## 校正の実測結果（段階5、Mac 実測、上級の許容）
全7ミッション×5スタイルで、開始状態は不合格、答えは合格（`test/run.sh` の Calibration 節）。答えの目安：
- 1-1：Threshold −16〜−18。1-2：Ratio 3.5〜8（Dance は GR が頭打ちで 4 以上が目安）。
- 1-3：Attack 20〜80・Release 40〜80（Dance 以外）。1-4：Makeup 5.9〜6.7 dB。
- 2-1：Threshold −12〜−15。2-2：Attack 20〜60・Release 100〜200。2-3：Makeup 0.7〜1.5 dB。
- 1-3 の開始値は Attack 1・Release 400（Dance では旧開始値 10/150 で最初から合格したため）。
- 各数値は仮のまま：耳での妥当性（教材として良い値か）は DAW 実機で確認する。

## 画面（段階4で実装済み。760×640 固定。ズームは未対応）
- 上段：タイトル、Bypass、モード切替。2段目：自分の曲＝役割・［押して処理前を聴く］／練習＝ミッション・スタイル・レベル・再生・判定・ヒント・最初から。
- 中段：①GRトレース（直近6秒、入力・出力のピークレベルと、上から垂れるGR）、②変換カーブ（In→Out。Threshold の位置と現在の入力レベルの点。ミッションで固定された値で描く）。
- ノブ6個（固定されたものは薄く無効）。下段：自分の曲＝ガイドランプ、練習＝課題文・判定の数字・ヒント。
- 配色・ノブ・ボタンは jpk-lab-core の LabLookAndFeel.h（Pan & Width / Cleanup と同じ見た目）。
- 画面確認：`test/shots.sh` が test/shots/*.png を出力（自分の曲、2-1、1-3）。

## 未実装
素材校正（段階5。他の数値も実測で固める）、DAW 実機・auval・Windows（段階6）、画面のズーム、英語表示の切り替え UI。
