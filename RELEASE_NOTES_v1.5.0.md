# Sonic Refiner v1.5.0 Release Notes

## English

### Auto Low startup stabilization
- Keep Adaptive Tone Balance (ATB) analysis starting from the first audio block at track playback start.
- Keep the first complete valid 1-second analysis window eligible to establish the initial correction target.
- While fewer than six valid analysis windows are available, limit the provisional Auto Low target to +3.0 dB.
- Once six valid windows are available, the existing shortage/stability gate decides whether the full calculated Auto Low target (up to the existing +15.0 dB absolute limit) is allowed.
- Keep Auto High startup behavior unchanged.
- Keep upward correction at 8.0 dB/s and downward correction at 1.0 dB/s.

### Compatibility
- Keep the existing analysis formulas, normal history size (12 windows), minimum stable history (six valid windows), shortage thresholds, Master Strength, input signal gate, seek / track reset behavior and 0.18-second transition.
- No built-in preset values, DSP preset serialization, user-preset formats or `.srpbackup` compatibility formats are changed.
- The release formalizes the user-validated v1.5.0-dev.2 implementation.

---

## 日本語

### Auto Low開始時の安定化
- 曲の再生開始と同時にAdaptive Tone Balance（ATB）の解析を開始する動作を維持します。
- 最初の有効な1秒分析ウィンドウから初期補正目標を設定できる動作を維持します。
- 有効な分析ウィンドウが6回分そろうまでは、Auto Lowの暫定補正目標を最大+3.0 dBに制限します。
- 6回分の有効な分析がそろった後は、従来の不足率・安定判定により、既存の最大+15.0 dBまでの補正を許可するか判断します。
- Auto Highの開始時動作は変更しません。
- 補正上昇速度8.0 dB/秒、下降速度1.0 dB/秒を維持します。

### 互換性
- 既存の分析式、通常の履歴数（12ウィンドウ）、安定判定に必要な有効履歴数（6ウィンドウ）、不足率の閾値、Master Strength、入力信号ゲート、シーク／曲変更時のリセット、0.18秒トランジションは変更しません。
- 内蔵プリセット値、DSPプリセット保存形式、任意プリセット形式、`.srpbackup`互換形式は変更しません。
- 実機検証済みのv1.5.0-dev.2の実装を正式版として確定したリリースです。
