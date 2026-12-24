# Sonic Refiner v1.7.1 Release Notes

## Fix: Adaptive Boost is now limited to its dedicated presets

- Fixes a v1.7.0 issue where the global Adaptive Tone Balance Bass / Treble additive amounts were applied to every adaptive preset.
- The global Bass amount is now applied only with **Adaptive Bass Boost** or **Adaptive Bass & Treble Boost** selected.
- The global Treble amount is now applied only with **Adaptive Treble Boost** or **Adaptive Bass & Treble Boost** selected.
- Adaptive Standard, Adaptive Bass Emphasis, Adaptive Treble Emphasis, Adaptive Hall, Adaptive Arena, Adaptive Dome, Adaptive Open Air, and Adaptive Headphone Natural Imaging continue using their existing automatic correction without the extra global additive boost.
- Fixed / non-adaptive presets remain unaffected.

## Settings and audio behavior

- Global Bass and Treble settings remain independently adjustable from 0.0 to +6.0 dB in 0.1 dB steps (default +2.0 dB each).
- The settings remain independent of DSP presets and persist across foobar2000 restarts.
- The existing Auto Low / Auto High analysis, Depth / Clarity limits, +15.0 dB combined ceiling, Master Strength, and gain movement are unchanged.
- A band with a zero Depth / Clarity limit remains disabled, even in an Adaptive Boost preset.

## Preset compatibility

- Adds a per-preset opt-in marker in DSP preset version 12.
- Adds the same marker to user-preset format SRP7.
- Continues reading DSP preset versions 1–11 and SRP1–SRP6; older formats default the new marker to OFF.
- Preserves the marker through A/B comparison and `.srpbackup` backup / restore.
- The `.srpbackup` outer header remains `SONIC_REFINER_PRESET_BACKUP_V1`.

## 日本語

### 修正内容

- v1.7.0で、共通のAdaptive Tone Balance Bass／Treble上乗せ量がすべての適応型プリセットに適用されてしまう問題を修正。
- 低域の上乗せは **Adaptive Bass Boost** と **Adaptive Bass & Treble Boost** の選択時のみ適用。
- 高域の上乗せは **Adaptive Treble Boost** と **Adaptive Bass & Treble Boost** の選択時のみ適用。
- Adaptive Standard、低域強調、高域強調、Hall、Arena、Dome、Open Air、Headphone Natural Imagingは、共通の追加ブーストなしで従来の自動補正のみを行います。
- 固定・非適応型プリセットには適用しません。

### 設定と音声処理

- 共通Bass／Treble量の調整範囲は各0.0～+6.0 dB、0.1 dB刻み、初期値は各+2.0 dB。
- 設定値はDSPプリセットと独立して保存され、foobar2000再起動後も保持。
- Auto Low／Auto Highの解析、Depth／Clarity上限、合計+15.0 dB上限、Master Strength、ゲイン変化速度は変更なし。
- Depth／Clarityが0の帯域は、専用ブーストプリセットでも無効のままです。

### プリセット互換性

- DSP preset version 12にプリセットごとの許可フラグを追加。
- 任意プリセット形式をSRP7に拡張。
- DSP preset version 1～11、SRP1～SRP6は引き続き読み込み可能。旧形式では新しい許可フラグはOFF。
- A/B比較と`.srpbackup`のバックアップ／復元で許可フラグを保持。
- `.srpbackup`外側ヘッダーは`SONIC_REFINER_PRESET_BACKUP_V1`のまま。
