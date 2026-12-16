# DECISIONS — MSN040 Dynamics

| 日付 | 決定 | 理由 | 代替案と却下理由 |
|---|---|---|---|
| 2026-12-17 | DSP は jpk-lab-core 0.1.6 の `jpk::dyn::Core`（CompCore.h 由来）。ModCore は使わない | 理想設定で mod::Core と同一結果（実測差0）。26モデルは教材に不要 | ModCore 流用：サイズ・保守が増える |
| 2026-12-17 | 既定 Ratio 1:1（素通し・ビット一致） | 挿しただけで音が変わらない。My Mix の安全側 | 既定 4:1：挿した瞬間に音が変わる |
| 2026-12-17 | BUNDLE_ID `com.jpk.msn040`、PLUGIN_CODE `Ms40` | MSN010 `com.jpk.msn010`、MSN060 `com.jpk.msn060` と同形式。Cmp2 は CompAnatomyLab2 と衝突 | `com.jpk.msn040dynamics`：既存と不揃い |
| 2026-12-17 | Makeup はコア外で適用（20 ms 平滑） | コアは makeup 0 で素通し判定が成立する | コア内 makeup：0 dB 以外で素通し不可 |
| 2026-12-17 | 段階2はモード・ガイドランプまで。Lessons は段階3 | 骨組みを先に検証し手戻りを減らす | 一括実装：検証範囲が広すぎる |
| 2026-12-17 | コピーライトは「Johan Plus Kei, Kazufumi Nishida」 | ユーザー指定（12/16） | — |
