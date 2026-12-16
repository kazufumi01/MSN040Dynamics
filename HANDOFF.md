# HANDOFF — 作業の現在地（MSN040 Dynamics）

## 現在地（手動/AI更新欄）
- 最終更新：2026-12-17（Claude）
- バージョン：0.1.2（段階3＋1-2をGR判定へ）／jpk-lab-core 0.1.7（StemSynth の拍位置 getter を追加。0.1.6 までは push 済み、0.1.7 は未コミット）
- 済んだこと：段階3（練習モード7ミッション・判定・ヒント・ロック・最小UI）。段階2＝骨組み、8パラメータ、DSP 統合、My Mix（スナップショット・状態保存・入力試聴）、ガイドランプ、最小エディタ、`test/run.sh`（processor テスト）
- ビルド：Mac `./build.sh --native --no-copy` と `test/run.sh` の結果は下の作業ログ／報告を参照。auval・DAW 実機・Windows は未確認
- 次にやること：段階4 UI（GRトレース・カーブ・LabLookAndFeel を core へ）→ 段階5 素材校正（1-2 の指標見直しを含む）→ 段階6 DAW 実機確認
- 注意：コミット済みは段階2（bf797ff、push 未承認）。段階3は未コミット。LabLookAndFeel と StemSynth の BPM/キックオンセット getter は core 側に追加予定（追加のみ）

## 作業ログ（自動スナップショット・直近3件保持）
<!-- AUTO-SNAPSHOT-START -->
<!-- AUTO-SNAPSHOT-END -->
