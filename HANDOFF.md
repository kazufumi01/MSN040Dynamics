# HANDOFF — 作業の現在地（MSN040 Dynamics）

## 現在地（手動/AI更新欄）
- 最終更新：2026-12-17（Claude）
- バージョン：0.1.3（段階4）／jpk-lab-core 0.1.8（LabLookAndFeel.h 追加。0.1.6 まで push 済み、0.1.7 はコミット済み・push 未、0.1.8 は未コミット）
- 済んだこと：段階4（GRトレース・変換カーブ・新レイアウト、画面確認用 test/shots.sh）。段階3（練習モード7ミッション・判定・ヒント・ロック・最小UI）。段階2＝骨組み、8パラメータ、DSP 統合、My Mix（スナップショット・状態保存・入力試聴）、ガイドランプ、最小エディタ、`test/run.sh`（processor テスト）
- ビルド：Mac `./build.sh --native --no-copy` と `test/run.sh` の結果は下の作業ログ／報告を参照。auval・DAW 実機・Windows は未確認
- 次にやること：段階5 素材校正（各ミッションの数値を実測で固める）→ 段階6 DAW 実機確認（auval・Windows 含む）
- 注意：コミット済みは段階3まで（799dbfc 付近、push 未承認）。段階4は未コミット。LabLookAndFeel と StemSynth の BPM/キックオンセット getter は core 側に追加予定（追加のみ）

## 作業ログ（自動スナップショット・直近3件保持）
<!-- AUTO-SNAPSHOT-START -->
<!-- AUTO-SNAPSHOT-END -->
