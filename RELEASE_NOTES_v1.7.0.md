# Sonic Refiner v1.7.0 Release Notes

## English

### Always-on adaptive Bass / Treble boost
- Adds independent global Bass and Treble additive boost amounts for Adaptive Tone Balance.
- Each amount is adjustable from 0.0 to +6.0 dB in 0.1 dB steps; both default to +2.0 dB.
- While Adaptive Tone Balance is enabled, each configured amount is always added when its corresponding Depth / Clarity band is enabled, even when adaptive analysis requests 0 dB correction.
- A band whose Depth / Clarity limit is 0 remains disabled; this preserves the Bass-only and Treble-only preset focus.
- The normal adaptive correction is limited by Depth / Clarity first; the global amount is then added, the combined gain is capped at +15.0 dB, and Master Strength scales the final value.
- The global amounts are saved independently of DSP presets and persist across preset changes and foobar2000 restarts.
- Fixed / non-adaptive presets do not receive the global additive amounts.

### New adaptive tone presets
- Adds Adaptive Bass Boost, Adaptive Treble Boost, and Adaptive Bass & Treble Boost.
- These presets focus on tone correction; Width, Ambience, Reverb and Crossfeed are set to 0.
- Renames the existing non-adaptive Bass Boost preset to Fixed Bass Boost.
- The built-in preset count increases from 19 to 22; the original 19 values and indexes are preserved and the three new presets are appended.

### Compatibility
- DSP preset version remains 11.
- SRP6 and `.srpbackup` compatibility remain unchanged.
- Global Bass / Treble amounts are not stored in DSP preset payloads or user-preset backup files.
- Existing adaptive analysis, history, stability, shortage thresholds, startup accumulation, gain slew, and non-adaptive processing paths are preserved.

## 日本語

### 適応型Bass／Trebleの常時上乗せ補正
- 適応型音色補正に、低域・高域それぞれ独立した共通上乗せ量を追加。
- 調整範囲は各0.0～+6.0 dB、0.1 dB刻み。初期値は両方+2.0 dB。
- 適応型音色補正がONで、該当帯域のDepth / Clarityが有効な間は、解析上の補正が0 dBでも設定量を常時加算します。
- Depth / Clarityが0の帯域は無効のままです。これによりベースブースト／トレブルブーストの対象帯域を維持します。
- まずDepth / Clarityで通常の適応型補正上限を適用し、その後に共通上乗せ量を加算。合計は最大+15.0 dBとし、Master Strengthを最終値に適用します。
- 上乗せ量はDSPプリセットと独立して保存され、プリセット切替・foobar2000再起動後も保持されます。
- 固定・通常プリセットには共通上乗せを適用しません。

### 適応型トーンプリセットの追加
- 適応型ベースブースト、適応型トレブルブースト、適応型ベース＆トレブルブーストを追加。
- 音色補正に集中するため、Width、Ambience、Reverb、Crossfeedは0に設定。
- 既存の通常型「低域強化」を「固定低域強化 / Fixed Bass Boost」に改名。
- 内蔵プリセットは19種類から22種類へ増加。既存19種類の値とインデックスは維持し、新規3種類を末尾に追加。

### 互換性
- DSP preset version 11を維持。
- SRP6および`.srpbackup`互換性を維持。
- 共通Bass / Treble上乗せ量はDSPプリセットやユーザープリセットバックアップには保存しません。
- 既存の適応型解析、履歴、安定判定、不足率しきい値、起動時段階加算、ゲインスルー、通常・固定処理経路は維持。

