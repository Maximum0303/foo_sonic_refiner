# Sonic Refiner v1.6.0-dev.4 Release Notes

## English

### UI title correction
- Correct the settings dialog title so it displays `Sonic Refiner - 1.6.0-dev.4`.
- Correct the Preset Manager title so it displays `Sonic Refiner - Preset Manager - 1.6.0-dev.4`.
- The dialog resource captions and runtime `SetWindowTextW` captions now agree.

### Preserved behavior
- Carries forward the user-tested v1.6.0-dev.3 DSP behavior without changes.
- No changes to Auto Low / Auto High analysis, target stabilization, gain slew, presets, DSP serialization, SRP6, `.srpbackup` compatibility, or audio processing.
- Component identity and package filename are updated to v1.6.0-dev.4.

### Development status
- This is a development / maintenance build, not a formal release.
- Source-level tests and caption-string checks are included in the test record. Windows Release / x64 build, checksum verification and installation are pending.

---

## 日本語

### 設定画面のバージョン表示修正
- 設定パネルのタイトルを `Sonic Refiner - 1.6.0-dev.4` に修正。
- プリセットマネージャーのタイトルを `Sonic Refiner - Preset Manager - 1.6.0-dev.4` に修正。
- リソース側のCAPTIONと、起動時に実行される `SetWindowTextW` の表示を統一。

### 維持する仕様
- 実機試聴で確認したv1.6.0-dev.3のDSP動作をそのまま引き継ぎます。
- Auto Low / Auto Highの分析・補正目標安定化・ゲイン変化速度、プリセット値、DSP保存形式、SRP6、`.srpbackup`互換性、音声処理は変更しません。
- コンポーネント識別情報とパッケージ名をv1.6.0-dev.4に更新。

### 開発版について
- 本版は表示修正を目的とした開発・メンテナンス版であり、正式リリースではありません。
- ソーステストと表示文字列の確認を実施。Windows Release / x64ビルド、SHA-256照合、導入確認はこれからです。
