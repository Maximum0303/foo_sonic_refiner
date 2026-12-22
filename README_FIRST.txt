Sonic Refiner v1.4.0 — Build and Package / ビルドと梱包

ENGLISH

This is the formal v1.4.0 source package, based on the tested v1.4.0-dev.1
build. It adds category prefixes to the 19 built-in preset names and widens
the drop-down list. Preset names, order, values, DSP processing, ATB,
Crossfeed, and preset serialization formats remain unchanged.

Build environment:
- Visual Studio 2022 Build Tools, MSVC v143, Windows 11 SDK
- Release / x64
- foobar2000 SDK 2025-03-07
- WTL at F:\foobar2000-dev\WTL\Include

From this folder, run build_and_package.cmd.
Expected output:
- dist\foo_sonic_refiner_v1.4.0.fb2k-component
- dist\SHA256SUMS.txt

The package script uses the v1.4.0 component filename. The development
v1.4.0-dev.1 component and checksum, if present in dist, are not overwritten.
The formal component must be built and its version confirmed in foobar2000
before publication.

------------------------------------------------------------

日本語

このZIPは、実機テスト済みのv1.4.0-dev.1を基にした正式版v1.4.0用ソースです。
19種類の内蔵プリセット名に分類表示を追加し、ドロップダウンの表示幅を広げます。
プリセットの名称・順番・設定値、DSP処理、ATB、Crossfeed、保存形式は変更しません。

ビルド環境：
- Visual Studio 2022 Build Tools、MSVC v143、Windows 11 SDK
- Release / x64
- foobar2000 SDK 2025-03-07
- WTL：F:\foobar2000-dev\WTL\Include

このフォルダーで build_and_package.cmd を実行してください。
出力先：
- dist\foo_sonic_refiner_v1.4.0.fb2k-component
- dist\SHA256SUMS.txt

ビルドスクリプトはv1.4.0専用のコンポーネント名を使用します。
distに開発版v1.4.0-dev.1の成果物が残っている場合も、それらは上書きしません。
公開前に正式版コンポーネントをビルドし、foobar2000上でバージョンを確認してください。
