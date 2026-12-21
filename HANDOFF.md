# HANDOFF — 作業の現在地（MSN040 Dynamics）

## 現在地（手動/AI更新欄）
- 2026-12-21 追記：版は CMakeLists.txt（+0.0.1 済）。My Mix の新規インスタンスは thr -16 / 4:1 / knee 6 / 10 ms / 100 ms（デモで GR 最大約 2.6 dB）。APVTS 既定値は不変。VU は 300 ms 型・初期表示 GR。 ユーザー承認で commit・push・Release。DAW 実機と Windows 実機は未確認。
- 2026-12-20 追記（Claude）：v0.1.24（+0.0.1 済）。スタンドアローンでマイク入力が効かない問題の対策：CMake に MICROPHONE_PERMISSION_ENABLED/TEXT を追加、build.sh でスタンドアローンを ad-hoc 署名（未署名だと TCC が InvalidCode と判定し許可が出ない。MSN010 で解決を実機確認済み）。Mac ネイティブビルド・auval 合格・導入済み。この製品のスタンドアローンの実機入力は未確認。未コミット・push しない。
- 2026-12-18 追記（Claude）：画面を Flat Instrument 化（jpk-lab-core 0.1.18：HelpBubble＝ボタン・スイッチ名にもホバーヘルプ、TIME/TYPE 等のセグメント、LOCKED 表示）。SOURCE に DEMO/TRACK・AUTO（DAW 再生で TRACK へ。processor 側も対応）。バージョン 0.1.23（+0.0.1 済）。Mac ネイティブでビルド・test ALL OK・導入済み（auval 合格（2026-12-18, AU VALIDATION SUCCEEDED））。Ableton 実機（AUTO の再生検知）・Windows・Universal は未確認。コミット・push 未実施。旧エディタは ~/Developer/backups/flat_20261218/MSN040Dynamics/（processor は変更後のコピー）。パラメーターID・プラグインコードは不変。
- 2026-12-18 追記（Claude：v0.1.21）：Mac（Intel）へ導入済み・auval 合格。DAW 実機での聴き比べ・Windows は未確認、push 未承認。
- 最終更新：2026-12-17（Claude）
- バージョン：0.1.4（段階5：素材校正）／jpk-lab-core 0.1.8（LabLookAndFeel.h 追加。0.1.6 まで push 済み、0.1.7 はコミット済み・push 未、0.1.8 は未コミット）
- 済んだこと：段階5（全ミッション×5スタイルで開始不合格・答え合格を実測）。段階4（GRトレース・変換カーブ・新レイアウト、画面確認用 test/shots.sh）。段階3（練習モード7ミッション・判定・ヒント・ロック・最小UI）。段階2＝骨組み、8パラメータ、DSP 統合、My Mix（スナップショット・状態保存・入力試聴）、ガイドランプ、最小エディタ、`test/run.sh`（processor テスト）
- ビルド：Mac `./build.sh --native --no-copy` 成功。AU は auval 合格（12/17、Ms40 Jpkl）。AU/VST3 を ~/Library/Audio/Plug-Ins へ導入済み。DAW 実機・Windows は未確認
- 次にやること：段階6 DAW 実機確認（耳での数値の妥当性、auval、Windows 含む）。その後 push・リリース
- 注意：コミット済みは段階4まで（1487fe2、push 未承認）。段階5は未コミット。core 0.1.8 は push 済み。LabLookAndFeel と StemSynth の BPM/キックオンセット getter は core 側に追加予定（追加のみ）

## 作業ログ（自動スナップショット・直近3件保持）
<!-- AUTO-SNAPSHOT-START -->
<!-- AUTO-SNAPSHOT-END -->


## 現在地（2026-12-17 追記・Claude）
- 2026-12-18 追記（Claude：0.1.21・ローカルコミットのみ）：Demo を −5／−7 dB に下げ、固定しきい値・答え・ヒント文を同量ずらした（DECISIONS 参照）。test/run.sh ALL OK。auval・DAW 実機・導入は未実施、push 未承認。
- バージョン：0.1.20（jpk-lab-core 0.1.11）。Mac（Intel）で build・テスト ALL OK・auval 合格・導入済み（0.1.19 まで確認）。
- 済んだこと：シリーズ配置、Pro-C 型グラフ＋縦メーター、VU 切替、質感、ダイヤル、読み取りの英語化と解説、packaging（Mac pkg/zip、Windows Actions）。
- 未確認：Windows 実機、DAW 実機での新UI（スレッショルドのドラッグ等）、Universal ビルドの動作確認。
- 次にやること：Windows 版の実機確認、DAW 実機、ミッションの採点許容値の調整、お手本一致型（0.2 以降）。
