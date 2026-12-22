Sonic Refiner v1.5.0 — Formal Release Source / 正式版ソース

ENGLISH

This is the formal v1.5.0 source build package, based on the user-validated
v1.5.0-dev.2 implementation. The formal release keeps immediate ATB analysis
and first-window correction, while limiting the provisional Auto Low target
to +3.0 dB until six valid 1-second analysis windows are available. After that,
the existing shortage/stability gate controls whether the normal calculated
target (up to +15.0 dB) is allowed.

Auto High startup behavior, upward / downward correction rates (8.0 / 1.0 dB/s),
analysis formulas, preset values, serialization formats and backup compatibility
remain unchanged.

Build environment:
- Visual Studio 2022 Build Tools, MSVC v143, Windows 11 SDK
- Release / x64
- foobar2000 SDK 2025-03-07
- WTL at F:\foobar2000-dev\WTL\Include

From this folder, run build_and_package.cmd.
Expected output:
- dist\foo_sonic_refiner_v1.5.0.fb2k-component
- dist\SHA256SUMS.txt

This is the formal release source build input. Build and verify the component
before publishing the GitHub release.

------------------------------------------------------------

日本語

このZIPは、実機検証済みのv1.5.0-dev.2を基にした、正式版v1.5.0のビルド用ソースです。
曲開始直後からATB解析を開始し、最初の有効な1秒分析ウィンドウから補正を開始できる動作を維持しながら、
有効な1秒分析ウィンドウが6回分そろうまではAuto Lowの暫定補正目標を最大+3.0 dBに制限します。
その後は従来の不足率・安定判定により、通常の補正目標（最大+15.0 dB）を許可するか判断します。

Auto Highの開始時動作、補正上昇／下降速度（8.0／1.0 dB/秒）、分析式、プリセット値、
保存形式、バックアップ互換性は変更していません。

ビルド環境：
- Visual Studio 2022 Build Tools、MSVC v143、Windows 11 SDK
- Release / x64
- foobar2000 SDK 2025-03-07
- WTL：F:\foobar2000-dev\WTL\Include

このフォルダーで build_and_package.cmd を実行してください。
出力先：
- dist\foo_sonic_refiner_v1.5.0.fb2k-component
- dist\SHA256SUMS.txt

これは正式版ビルド用ソースです。GitHub公開前にコンポーネントをビルドし、整合性を確認してください。
