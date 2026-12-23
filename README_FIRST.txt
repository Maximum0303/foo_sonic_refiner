Sonic Refiner v1.7.0 — Formal Release Source / 正式版ソース

ENGLISH

This is the complete source package for the Sonic Refiner v1.7.0 formal release.
It includes the user-validated Build Fix 2 implementation of global adaptive
Bass / Treble additive boost and the three tone-focused adaptive presets.

Adaptive additive boost:
- Bass and Treble are independently adjustable from 0.0 to +6.0 dB in 0.1 dB steps.
- Both default to +2.0 dB.
- Each amount is always added while Adaptive Tone Balance and the corresponding
  Depth / Clarity band are enabled, even when analysis requests no correction.
- A band with a Depth / Clarity limit of 0 remains disabled.
- The normal Depth / Clarity limit is applied first; the additive amount is then
  added, with the existing +15.0 dB absolute ceiling applied to the combined gain.
- Master Strength scales the combined gain.
- The global amounts persist independently of DSP presets and across restarts.
- Fixed / non-adaptive presets do not receive the global additive amount.

Compatibility:
- The original 19 built-in preset values and indexes are preserved; three new
  adaptive presets are appended (22 total).
- DSP preset version 11, SRP6, legacy readers and `.srpbackup` compatibility remain unchanged.

Build environment:
- Visual Studio 2022 Build Tools, MSVC v143, Windows 11 SDK
- Release / x64
- foobar2000 SDK 2025-03-07
- WTL at F:\foobar2000-dev\WTL\Include

From this folder, run build_and_package.cmd.
Expected output:
- dist\foo_sonic_refiner_v1.7.0.fb2k-component
- dist\SHA256SUMS.txt

Verify the SHA-256 with PowerShell Get-FileHash before installation.

------------------------------------------------------------

日本語

このZIPは、Sonic Refiner v1.7.0正式版の完全なソースパッケージです。
ユーザー実機で検証したBuild Fix 2の実装を含み、適応型音色補正の共通Bass / Treble
上乗せ量と、トーン補正に特化した適応型プリセット3種類を追加しています。

適応型上乗せ補正：
- 低域・高域をそれぞれ0.0～+6.0 dB、0.1 dB刻みで調整。初期値は両方+2.0 dB。
- ATBがONで該当帯域のDepth / Clarityが有効なら、解析上の補正が不要でも常時加算。
- Depth / Clarityが0の帯域は無効のままです。
- 通常のDepth / Clarity上限適用後に加算し、合計最大+15.0 dB。Master Strengthは合計値に適用。
- 上乗せ量はDSPプリセットと独立して保存され、プリセット切替や再起動後も保持。
- 固定・通常プリセットには共通上乗せを適用しません。

互換性：
- 既存19種類のプリセット値・順序を維持し、新規3種類を末尾に追加（合計22種類）。
- DSP preset version 11、SRP6、旧形式の読み込み、.srpbackup互換性を維持。

ビルド環境：
- Visual Studio 2022 Build Tools、MSVC v143、Windows 11 SDK
- Release / x64
- foobar2000 SDK 2025-03-07
- WTL：F:\foobar2000-dev\WTL\Include

build_and_package.cmdを実行してください。
出力先：
- dist\foo_sonic_refiner_v1.7.0.fb2k-component
- dist\SHA256SUMS.txt

インストール前にPowerShellのGet-FileHashでSHA-256を照合してください。
