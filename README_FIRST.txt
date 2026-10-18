Sonic Refiner v1.3.0 — Build and Package / ビルドと梱包

ENGLISH

This package contains the source for the formal Sonic Refiner v1.3.0 build,
based on the user-validated v1.3.0-dev.2 implementation. The sole functional
change from v1.3.0-dev.2 is none: only stable build identity and documents are
updated. DSP/ATB/Crossfeed algorithms and preset values are unchanged.

New in v1.3.0:
- Adjustable stereo headphone Crossfeed (0-100, default OFF).
- 19th built-in: Adaptive Headphone Natural Imaging, Crossfeed 50,
  Depth/Clarity 100/100, Width 0, Ambience 20, Reverb 0, ATB ON.
- New DSP preset version 11 / user-preset format SRP6.
- Old DSP preset versions 1-10 and SRP1-SRP5 load with Crossfeed OFF.
- Existing 18 built-ins and DSP algorithms remain unchanged.

Important: v1.3.0 saved DSP presets (version 11) and user presets (SRP6)
are NOT backward-readable by v1.2.1. Retain your foobar2000 configuration
backup and older v1.2.1 .srpbackup if you may need to downgrade.

Requirements: VS2022, Release/x64, C++17, foobar2000 SDK-2025-03-07,
WTL in F:\foobar2000-dev\WTL\Include.

Copy the CONTENTS of foo_sonic_refiner to:
F:\foobar2000-dev\SDK-2025-03-07\foobar2000\foo_sonic_refiner

Run build_and_package.cmd.
Expected output:
dist\foo_sonic_refiner_v1.3.0.fb2k-component
dist\SHA256SUMS.txt

The formal v1.3.0 source package must still be built and smoke-tested on
Windows. Do not publish until successful package/install/playback confirmation.

------------------------------------------------------------

日本語

このZIPは、実機で確認済みのv1.3.0-dev.2を正式版化した
Sonic Refiner v1.3.0用の完成ソースです。
Crossfeed処理、ATB、既存18プリセット、19番目のCrossfeed 50、
Auto Headroom、Monitorなど音声処理・機能の実装はdev.2から変更しません。
正式版のバージョン表記・配布ファイル名・文書だけを更新しています。

v1.3.0の追加機能：
- ヘッドホン用Crossfeed 0～100（初期値0＝OFF）
- 19番目の内蔵プリセット「適応型ヘッドホン自然定位」Crossfeed 50、ATB ON
- DSP preset version 11 / SRP6
- 旧DSP version 1～10とSRP1～SRP5はCrossfeed 0として読み込み
- 既存18プリセットと既存DSP処理は変更なし

重要：v1.3.0が新形式で保存したSRP6／version 11は
旧v1.2.1では読み込めません。以前のfoobar2000設定と旧.srpbackupを
必ず保管してください。

必要環境：Visual Studio 2022、Release/x64、C++17、
foobar2000 SDK-2025-03-07、WTL。

展開したfoo_sonic_refinerフォルダの中身を次へ上書きコピー：
F:\foobar2000-dev\SDK-2025-03-07\foobar2000\foo_sonic_refiner

build_and_package.cmd を実行します。
生成予定：
dist\foo_sonic_refiner_v1.3.0.fb2k-component
dist\SHA256SUMS.txt

正式版のWindowsビルド・インストール・再生確認はこれから行います。
