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

## 画面（0.1.5：シリーズ共通レイアウトに統一。1400×800、ズーム・EN/日本語対応）
- 配置は MSN020 Cleanup / MSN065 Pan & Width と同じ（12/17 ユーザー指定。メモリ msn-ui-consistency）。
- ヘッダー(50px)：ロゴ・タイトル／My Mix｜練習／◀戻る・レッスン選択（✓付き）・レベル・やり直し・次へ▶（練習）、押して処理前を聴く（My Mix）／ズーム／EN。
- 左カード(270px)：練習＝LEARNING PATH・課題・合格基準・ヒント・AUDIO SOURCE（スタイル・再生）・LISTEN/A-B（Bypass・音量をそろえる）・ヒントボタン・COURSE PROGRESS。My Mix＝役割・CHECKPOINTSランプ。
- 中央：GRトレース（直近6秒）、変換カーブ、下にツール（ノブ6個。固定は薄く無効）。
- 右(330px)：メーター（GR今/ピーク、圧縮時間、RANGE、音量差、頭の通り/戻り）。その下に判定：［判定する］［答え合わせ］、「点数を常に表示」。判定は押した後に表示（設定変更後 約6.5秒待ち、変更後は再判定の案内）。My Mix では GUIDE（黄・赤の項目のみ）。
- 配色は jpk-lab-core 0.1.8 の LabLookAndFeel.h。
- 画面確認：`test/shots.sh`（2800×1600 PNG：自分の曲、2-1、1-3）。

## 未実装
DAW 実機（Ableton）での確認、Windows、耳での数値の妥当性確認。


## 画面仕様（0.1.6〜0.1.20 の追記・2026-12-17）
- サイズ 1400×740（ScalingEditor）。左：学習カード／中央：1枚の波形グラフ＋右に IN・GR・OUT の縦メーター（縦軸はグラフと共通 −60〜0 dB）＋ツール6つ／右：VU・読み取り・判定。
- GR：グラフ上端（0 dB）から垂れる赤ライン（6 秒の履歴、レベル軸と同じ目盛り）。右の GR バーも同じ目盛りで上から下へ。
- Threshold：金色の点線＋三角ハンドル。ツールが自由ならドラッグで変更、ダブルクリックで 0 dB。
- カーブ：グラフ左側に縦横 1:1 の正方形で重ね描き（縦＝出力 dB でレベル軸と共通、横＝入力 dB）。［カーブ表示］で切替。
- VU：右上。IN / OUT / GR 切替（0 VU = −18 dBFS RMS、65 ms）。GR は 0〜20 dB、針は右端から左へ。
- 読み取り：GR peak / Active time / Range shrink / Level diff / Head / Recovery（英語表記）。ポインターで解説ポップアップ（「解説」ボタンで切替）。
- 数値の上下ドラッグで増減（Shift で細かく）。無音では読み取りを「—」にする（−70 dBFS を超える信号が 6 秒内に無いとき）。
- 質感：粉体塗装風の粒状＋ごく薄い横ヘアライン（LabTexture.h、パネル地のみ）、ネジは四隅のみ。ダイヤル・ボタンは案A（jpk-lab-core 0.1.11）。
