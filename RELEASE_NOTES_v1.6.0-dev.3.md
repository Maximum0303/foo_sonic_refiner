# Sonic Refiner v1.6.0-dev.3 Release Notes

## English

### Auto Low / Auto High target stabilization
- Stabilize normal mid-track correction targets independently for Auto Low and Auto High.
- Calculate each target from the median of the latest three candidate correction values, reducing the effect of an isolated candidate spike.
- Require two consecutive valid 1-second analysis windows below the existing 0.40 shortage-release threshold before clearing a target to 0 dB.
- Preserve the existing 0.40–0.70 hysteresis band: it holds the current target and interrupts a release sequence.
- Apply this stabilization only after the existing six-valid-window gate. The v1.6.0-dev.2 staged additive startup path remains unchanged.

### Preserved behavior and compatibility
- Keep the 1.0-second analysis window, 12-window history, six-window stable-history gate, analysis formulas, frequency bands and 0.70 / 0.40 shortage thresholds.
- Keep startup target growth at up to +4.0 dB per valid 1-second window.
- Keep actual gain movement at 8.0 dB/s upward and 1.0 dB/s downward.
- Keep Auto Low and Auto High target histories independent while using the same stabilization helper.
- No built-in preset values, DSP preset serialization, SRP6, `.srpbackup` compatibility, or other DSP algorithms are changed.

### Development status
- This is a development / test build, not a formal release.
- C++17 helper tests pass. Windows Release / x64 build, component checksum, foobar2000 installation and real-machine listening tests are pending.

---

## 日本語

### Auto Low / Auto Highの補正目標安定化
- 通常再生中のAuto Low / Auto Highの補正目標を、それぞれ独立して安定化します。
- 直近3回分の補正候補値の中央値を使用し、一時的な候補値の跳ね上がり・落ち込みの影響を抑えます。
- 既存の不足率解除条件（0.40未満）を、連続する有効な1秒分析窓で2回確認してから補正目標を0 dBに戻します。
- 既存の0.40～0.70のヒステリシス領域は維持します。この領域では現在の補正目標を保持し、解除判定の連続回数をリセットします。
- この安定化処理は、既存の6有効窓による安定判定を通過した後にのみ適用します。v1.6.0-dev.2で導入した起動時の段階的な足し算方式は変更しません。

### 維持する仕様・互換性
- 1.0秒分析窓、12窓履歴、6有効窓の安定判定、分析式、周波数帯、不足率0.70 / 0.40を維持します。
- 起動時の補正目標加算上限は、有効な1秒分析窓ごとに最大+4.0 dBのままです。
- 実際の補正ゲインの上昇速度8.0 dB/秒、下降速度1.0 dB/秒を維持します。
- Auto LowとAuto Highは、同じ安定化ヘルパーを使用しますが、候補履歴と解除判定回数は独立しています。
- 内蔵プリセット値、DSP preset serialization、SRP6、`.srpbackup`互換性、その他のDSPアルゴリズムは変更しません。

### 開発版について
- 本版は開発・テスト用であり、正式リリースではありません。
- C++17のロジックテストは合格済みです。Windows Release / x64ビルド、component SHA-256照合、foobar2000導入、実機試聴はこれからです。
