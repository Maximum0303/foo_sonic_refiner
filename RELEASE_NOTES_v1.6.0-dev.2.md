# Sonic Refiner v1.6.0-dev.2 Release Notes

## English

### Staged additive ATB startup
- Replace the one-shot initial correction target with staged additive target growth for both Auto Low and Auto High.
- Start from 0 dB and add at most 4.0 dB per valid 1-second analysis window while the existing shortage-increase threshold is met.
- Never add beyond the latest calculated correction candidate or the existing +15.0 dB absolute limit.
- Clear the startup target when the existing shortage-release threshold is crossed; preserve the hysteresis band and gently release actual gain.
- Keep actual gain movement at 8.0 dB/s upward and 1.0 dB/s downward.
- With continuous valid input and a persistent +15 dB candidate, the target progresses +4 / +8 / +12 / +15 dB over four valid windows. Lower correction candidates are reached sooner.

### Preserved behavior and compatibility
- Keep the existing 1.0-second analysis window, 12-window history, six-window stable-history gate, analysis formulas, shortage thresholds, Master Strength, signal gate, warm-start handling, seek / track reset and 0.18-second reset transition.
- Keep the normal mid-track target logic after six valid windows.
- No built-in preset values, DSP preset serialization, SRP6, `.srpbackup` compatibility, or other DSP algorithms are changed.

### Development status
- This is a development / test build, not a formal release.
- Windows Release / x64 build, component checksum, foobar2000 installation and real-machine listening tests are pending.

---

## 日本語

### ATB起動時の段階的な足し算方式
- Auto LowとAuto Highの両方について、最初の分析結果から補正目標全量を一度に設定する方式を廃止し、段階的に加算する方式へ変更します。
- 0 dBから開始し、既存の不足率増加条件を満たす有効な1秒分析ウィンドウごとに、補正目標を最大+4.0 dBずつ加算します。
- 最新の解析で算出された必要補正量、および既存の絶対上限+15.0 dBを超えません。
- 既存の不足率解除条件を下回った場合は起動時の目標を解除し、中間のヒステリシス領域では追加せず、最新の必要量を超えないようにします。
- 実際の補正ゲインの上昇速度8.0 dB/秒、下降速度1.0 dB/秒は維持します。
- 有効な入力が続き、必要補正量が+15 dBで安定している場合、目標は最初の4回の有効分析で+4 / +8 / +12 / +15 dBと進みます。必要量がそれより小さい場合は、より早く到達します。

### 維持する仕様・互換性
- 既存の1.0秒分析窓、12窓履歴、6有効窓の安定判定、分析式、不足率0.70 / 0.40、Master Strength、入力信号ゲート、warm-start、シーク／曲変更時のリセット、0.18秒リセットトランジションを維持します。
- 6有効窓以降の通常再生中の補正目標判定は維持します。
- 内蔵プリセット値、DSP preset_version 11、SRP6、`.srpbackup`互換性、その他のDSPアルゴリズムは変更しません。

### 開発版について
- 本版は開発・テスト用であり、正式リリースではありません。
- Windows Release / x64ビルド、component SHA-256、foobar2000導入、実機試聴はこれからです。
