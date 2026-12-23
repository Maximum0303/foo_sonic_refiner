Sonic Refiner v1.6.0 — Formal Release Source / 正式版ソース

ENGLISH

This is the complete source package for the Sonic Refiner v1.6.0 formal release.
It is based on the user-tested v1.6.0-dev.4 source and changes release identity
and current documentation only. The DSP implementation is carried forward
without modification from the tested development series.

Adaptive Tone Balance behavior:
- During startup, a confirmed shortage can add up to 4.0 dB to the target per
  valid 1-second analysis window.
- After the six-window gate, Auto Low and Auto High independently use the
  median of their latest three candidate values.
- A target is released to 0 dB only after two consecutive valid low-shortage
  windows; the 0.40-0.70 hysteresis band holds the current target.
- Actual gain movement remains 8.0 dB/s upward and 1.0 dB/s downward.

Build environment:
- Visual Studio 2022 Build Tools, MSVC v143, Windows 11 SDK
- Release / x64
- foobar2000 SDK 2025-03-07
- WTL at F:\foobar2000-dev\WTL\Include

From this folder, run build_and_package.cmd.
Expected output:
- dist\foo_sonic_refiner_v1.6.0.fb2k-component
- dist\SHA256SUMS.txt

The component is built locally from this source package. Verify the SHA-256
with PowerShell Get-FileHash before installation.

------------------------------------------------------------

日本語

このZIPは、Sonic Refiner v1.6.0正式版の完全なソースパッケージです。
ユーザー実機で確認したv1.6.0-dev.4のソースを基準とし、正式版の識別情報と
現行ドキュメントを更新しています。DSP実装は検証済みの開発版系列から変更せず
引き継いでいます。

適応型音色補正の動作：
- 起動時は、不足が確認された有効な1秒分析ごとに最大+4.0 dBずつ補正目標を加算。
- 6有効窓の安定判定後、Auto Low / Auto Highそれぞれ直近3候補値の中央値を使用。
- 不足率0.40未満が有効な1秒分析で2回連続するまで補正目標を解除せず、
  0.40～0.70の範囲では現在の目標を保持。
- 実際の補正上昇8.0 dB/秒、下降1.0 dB/秒を維持。

ビルド環境：
- Visual Studio 2022 Build Tools、MSVC v143、Windows 11 SDK
- Release / x64
- foobar2000 SDK 2025-03-07
- WTL：F:\foobar2000-dev\WTL\Include

build_and_package.cmdを実行してください。
出力先：
- dist\foo_sonic_refiner_v1.6.0.fb2k-component
- dist\SHA256SUMS.txt

インストール前にPowerShellのGet-FileHashでSHA-256を照合してください。
