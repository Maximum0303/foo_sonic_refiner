Sonic Refiner v1.7.1 — Formal Release Source / 正式版ソース

ENGLISH

This is the formal source package for the v1.7.1 correction to
Sonic Refiner v1.7.0. The global Bass / Treble amount settings remain
independent, but only the three dedicated Adaptive Boost presets may use them.

Preset-scoped adaptive additive boost:
- Bass and Treble are independently adjustable from 0.0 to +6.0 dB in 0.1 dB steps.
- Both default to +2.0 dB.
- The amounts are applied only with Adaptive Bass Boost, Adaptive Treble Boost,
  or Adaptive Bass & Treble Boost selected.
- Adaptive Standard, Adaptive Bass Emphasis, Adaptive Treble Emphasis,
  Adaptive Hall, Adaptive Arena, Adaptive Dome, Adaptive Open Air, and
  Adaptive Headphone Natural Imaging keep automatic correction without the
  extra global additive boost.
- A zero Depth / Clarity band remains disabled; the combined gain ceiling and
  Master Strength behavior are unchanged.
- The global amounts persist independently of DSP presets and across restarts.

Compatibility:
- DSP preset version 12 appends the preset opt-in marker; versions 1–11 remain readable.
- User-preset format SRP7 appends the marker; SRP1–SRP6 remain readable.
- The `.srpbackup` outer header remains `SONIC_REFINER_PRESET_BACKUP_V1`.
- Older formats load with the new opt-in marker OFF.

Build environment:
- Visual Studio 2022 Build Tools, MSVC v143, Windows 11 SDK
- Release / x64
- foobar2000 SDK 2025-03-07
- WTL at F:\foobar2000-dev\WTL\Include

From this folder, run build_and_package.cmd.
Expected output:
- dist\foo_sonic_refiner_v1.7.1.fb2k-component
- dist\SHA256SUMS.txt

Verify the SHA-256 with PowerShell Get-FileHash before installation.

------------------------------------------------------------

日本語

このZIPは、Sonic Refiner v1.7.1の正式版ソースパッケージです。
v1.7.0の共通Bass / Treble上乗せ機能を修正し、追加ブーストを専用の適応型ブースト
プリセット3種類だけに適用します。

適応型上乗せ補正：
- 低域・高域をそれぞれ0.0～+6.0 dB、0.1 dB刻みで調整。初期値は両方+2.0 dB。
- 「Adaptive Bass Boost」「Adaptive Treble Boost」「Adaptive Bass & Treble Boost」の選択時のみ適用。
- Adaptive Standard、Bass Emphasis、Treble Emphasis、Hall、Arena、Dome、Open Air、
  Headphone Natural Imagingは、共通の追加ブーストなしで従来の自動補正のみを行います。
- Depth / Clarityが0の帯域は無効のまま。合計最大+15.0 dBとMaster Strengthの動作は変更なし。
- 上乗せ量はDSPプリセットと独立して保存され、プリセット切替や再起動後も保持。

互換性：
- DSP preset version 12で専用プリセットの許可フラグを保存。version 1～11は読み込み可能。
- 任意プリセットはSRP7で保存。SRP1～SRP6は読み込み可能。
- .srpbackup外側のヘッダーはSONIC_REFINER_PRESET_BACKUP_V1のまま。旧形式の許可フラグはOFF。

ビルド環境：
- Visual Studio 2022 Build Tools、MSVC v143、Windows 11 SDK
- Release / x64
- foobar2000 SDK 2025-03-07
- WTL：F:\foobar2000-dev\WTL\Include

build_and_package.cmdを実行してください。
出力先：
- dist\foo_sonic_refiner_v1.7.1.fb2k-component
- dist\SHA256SUMS.txt

インストール前にPowerShellのGet-FileHashでSHA-256を照合してください。
