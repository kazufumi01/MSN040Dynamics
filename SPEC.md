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

## 未実装（段階3以降）
Lessons 7ミッション（1-1〜1-4、2-1〜2-3）と採点・ヒント・進捗（段階3）、フルUI：GRトレース・カーブ（段階4）、素材校正（段階5）。
