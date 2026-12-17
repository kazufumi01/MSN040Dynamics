# Mix Study Note 040 Dynamics（Compressor）— by Johan Plus Kei

**無料配布中 / Free.** VST3 / AU / Standalone（Mac: Apple Silicon / Intel、Windows 64bit）

コンプの Threshold / Ratio / Attack / Release / Makeup を、数字・グラフ・耳で身につける練習プラグインです。IN / GR / OUT の縦メーター、波形グラフ（GR は上端から垂れる赤いライン）、Threshold カーブ、VU（IN / OUT / GR 切替）を常に表示します。［判定する］で採点されます。
Practise compressor settings (Threshold, Ratio, Attack, Release, Makeup) with a level graph, IN / GR / OUT meters, a transfer-curve overlay and a switchable VU meter. Press **Judge** to get scored.

[![MSN040 Dynamics](docs/after_0.1.20_lesson_1-3.png)](https://github.com/kazufumi01/MSN040Dynamics/releases/latest)

1-3 ドラムの頭と戻り（Attack / Release）/ Drum head and recovery

- 対応する Study Note / Study notes: 初級 5 コンプ・初級 10 バス処理 / Basic 5 (compressor) & Basic 10 (bus processing)
- 使い方：ミッションを選び、道具（Threshold など）を動かして［判定する］。［答え合わせ］で目標が分かります。［◀ 戻る］［次へ ▶］でレッスンを移動します。数値の上下ドラッグで値を変えられます（Shift で細かく）。Threshold は グラフの点線をドラッグしても動かせます。
  Pick a mission, set the tools, press **Judge**; **Reveal** shows the target. **◀ Prev / Next ▶** move between lessons. Drag a number up/down to change it (Shift = fine); the dashed Threshold line in the graph is draggable too.
- **自分の曲 / My Mix**（DAW の既定）：自分のトラックに挿して、そのままコンプとして使えます（判定・点数なし）。**練習 / Lessons** に切り替えるとミッションが始まります。
  **My Mix** (default in a DAW): runs as a real compressor on your own track (no score). Switch to **Lessons** for the missions.
- 読み取り欄の項目名（GR peak / Active time / Range shrink / Level diff / Head / Recovery）にポインターを合わせると解説が出ます（「解説」ボタンで切替）。
  Point at a reading label for a short explanation (toggle with **Help**).
- ダウンロード / Download: [Releases](https://github.com/kazufumi01/MSN040Dynamics/releases/latest)
  - Mac（macOS 11+、AU / VST3 / Standalone）：`*-mac.pkg` インストーラー、または `*-mac.zip`（手動。zip 内の HOW_TO_INSTALL.txt を参照）
    Mac: `*-mac.pkg` installer, or `*-mac.zip` for manual install (see HOW_TO_INSTALL.txt).
  - Windows（10 / 11 64bit、VST3 / Standalone）：`*-win64.exe` インストーラー、または `*-win64.zip`（手動）
    Windows: `*-win64.exe` installer, or `*-win64.zip` for manual install.
- Mac 版は未公証です。pkg を開いて止められたら「システム設定 › プライバシーとセキュリティ」の「このまま開く」を押してください（macOS 14 以前は pkg を右クリック › 開く）。
  Mac builds are not notarized: if the pkg is blocked, click **Open Anyway** in System Settings › Privacy & Security (macOS 14 or earlier: right-click the pkg › Open).
- **Windows 版は実機で動作未検証です**（自動ビルド、コード署名なし。「PC が保護されました」→「詳細情報」→「実行」）。不具合は Issues へ。
  **The Windows build is untested on real hardware** (automated build, not code-signed). Please report problems via Issues.
- **DAW 実機（Ableton Live など）での動作確認は、Mac の AU / VST3 のみ限定的です。** / Real-DAW testing so far is limited to the Mac AU / VST3.

Mix Study Note シリーズは、番号順に立ち上げていくと卓の信号の流れどおりに MIX が進むように並べています（… → 030 Unmasking → 040 Dynamics → … → 065 Pan & Width → …）。
The Mix Study Note numbers follow the console signal flow, so opening them in order walks you through a mix.

- 学習ノート / Study notes: https://kazufumi01.github.io/
- 日本語での解説はブログで → [jpk.seesaa.net](https://jpk.seesaa.net/) / Japanese tutorials on my blog: [jpk.seesaa.net](https://jpk.seesaa.net/)

© 2026 Johan Plus Kei, Kazufumi Nishida. 無料で使えますが、無断の再配布・販売はできません（同梱の license.txt）。
Free to use; please do not redistribute or sell (see license.txt). Uses JUCE and the VST3 SDK; VST is a trademark of Steinberg Media Technologies GmbH.

---

## 開発メモ / Development
- ビルド：`./build.sh`（`--native` で手元のアーキテクチャのみ、`--no-copy` でプラグインフォルダへコピーしない）
- テスト：`test/run.sh`
- 配布 zip：`packaging/mac/build_zip.sh MSN040Dynamics "MSN040 Dynamics" MSN040-Dynamics <ver>`
- インストーラー（Mac）：`packaging/mac/build_pkg.sh MSN040Dynamics "MSN040 Dynamics" MSN040-Dynamics <ver> com.jpk.msn040`
- Windows：Actions の「Build Windows」を手動実行（release_tag に `v<ver>` で Release に添付）
- 仕様は SPEC.md、経緯は DECISIONS.md、現在地は HANDOFF.md
- 共通コード：ThirdParty/jpk-lab-core（jpk-lab-core/tools/vendor.sh で同期。ここでは編集しない）
