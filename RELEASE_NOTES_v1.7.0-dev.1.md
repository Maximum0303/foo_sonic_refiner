# Sonic Refiner v1.7.0-dev.1

## English

### Adaptive additive Bass / Treble boost

- Adds independent global Bass and Treble additive boost amounts for Adaptive Tone Balance.
- Each amount is adjustable from 0.0 to +6.0 dB in 0.1 dB steps; both default to +2.0 dB.
- Each additive amount is always applied while Adaptive Tone Balance and the corresponding Depth / Clarity band are enabled, even when analysis requests no correction for that band. A band with a 0 limit remains disabled.
- The existing Depth / Clarity setting first limits the normal adaptive correction. The global additive amount is then added, with the existing +15.0 dB absolute ceiling applied to the combined value.
- Master Strength continues to scale the final correction.
- Existing adaptive analysis, stability history, shortage thresholds, startup accumulation, and 8.0 / 1.0 dB/s gain movement are unchanged.
- The two amounts are stored as global component settings, independently of DSP presets, and are retained when a preset is loaded or changed.
- Adds three tone-focused adaptive presets: Adaptive Bass Boost, Adaptive Treble Boost, and Adaptive Bass & Treble Boost. Their Width, Ambience, and Reverb values are set to 0 to keep the presets focused on tone.
- Renames the existing non-adaptive preset to Fixed Bass Boost to distinguish it from the new adaptive Bass Boost preset.

### Compatibility

- DSP preset version remains 11.
- SRP6 and `.srpbackup` compatibility remain unchanged.
- The 19 existing preset values and indexes are preserved; the three new presets are appended.
- The additive boost amounts are not written into DSP preset payloads or user preset backups.

### Development status

This is a development build. A Windows Release / x64 build, foobar2000 installation, and real-machine listening test are still required.

---

## 日本語

### 適応型ベース／トレブルの上乗せ補正

- 適応型音色補正に、低域・高域それぞれ独立した共通の上乗せ量を追加。
- 調整範囲は各0.0～+6.0 dB、0.1 dB刻み。初期値は両方+2.0 dB。
- 適応型音色補正がONで、該当帯域のDepth / Clarityが有効な間は、解析上の補正が不要でも設定量を常時上乗せします。Depth / Clarityが0の帯域は無効のままです。
- まずDepth / Clarityで通常の適応型補正上限を適用し、その後に共通の上乗せ量を加算。合計は従来どおり最大+15.0 dB。
- Master Strengthは合計補正量に適用。
- 既存の適応型解析、安定判定、履歴、不足率しきい値、起動時段階加算、ゲイン上昇8.0 dB/秒・下降1.0 dB/秒は変更しません。
- 上乗せ量はDSPプリセットと独立したコンポーネント共通設定として保存。プリセットを呼び出しても値は変わりません。
- 音色補正に集中できる3種類の内蔵プリセットを追加：ベースブースト、トレブルブースト、ベース＆トレブルブースト。これらはWidth / Ambience / Reverbを0に設定。
- 既存の通常型「低域強化」を「固定低域強化 / Fixed Bass Boost」に改名し、新しい適応型ベースブーストと区別。

### 互換性

- DSP preset_version 11を維持。
- SRP6および`.srpbackup`互換性を維持。
- 既存19プリセットの値・順序は維持し、新規3プリセットを末尾へ追加。
- 上乗せ量はDSPプリセットやユーザープリセットバックアップには保存しません。

### 開発状態

開発版です。Windows Release / x64ビルド、foobar2000への導入、実機での試聴確認が必要です。


### Build Fix 2 — always-on additive behavior

- The global Bass / Treble amount is now applied whenever Adaptive Tone Balance is enabled and that band has a nonzero Depth / Clarity allowance, even when the adaptive analysis target is 0 dB.
- A band whose Depth / Clarity setting is 0 remains disabled, preserving the Bass-only and Treble-only preset focus.
- Fixed / non-adaptive presets remain unaffected.
- The normal adaptive target is still limited first, the additive amount is added next, the combined gain remains capped at +15.0 dB, and Master Strength scales the final gain.
- Source-level tests pass. Build Fix 2 still requires a fresh Windows Release / x64 build and user-side playback validation.
