Sonic Refiner v1.7.2 — Release Candidate Source

ENGLISH

This source package contains the v1.7.2 Adaptive Boost preset fix, based on the
published v1.7.1 source. The implementation was first validated as v1.7.2-dev.1.
The final version identity is v1.7.2; this package has not been published yet.

Behavior:
- Adaptive Bass Boost keeps both Auto Low and Auto High automatic correction
  enabled, but permits only the additional Bass boost.
- Adaptive Treble Boost keeps both automatic correction bands enabled, but
  permits only the additional Treble boost.
- Adaptive Bass & Treble Boost keeps both automatic correction bands enabled
  and permits both additional boosts.
- Other adaptive presets retain their existing Depth / Clarity settings and do
  not receive either global additive boost.
- Global Bass / Treble amounts, adaptive analysis, correction targets, Master
  Strength, the +15.0 dB combined ceiling, gain movement, and unrelated DSP
  behavior are unchanged by design.

Compatibility:
- DSP preset version 13 writes two independent additive-boost flags.
- DSP preset versions 1–13 remain readable.
- User-preset format SRP8 writes the two independent flags; SRP1–SRP8 remain
  readable.
- DSP v12 / SRP7 shared markers from v1.7.1 are migrated per band.
- The .srpbackup outer header remains SONIC_REFINER_PRESET_BACKUP_V1.

Validation already completed:
- All three standalone C++17 test programs pass.
- The v1.7.2-dev.1 component package passed SHA-256 and archive-integrity checks
  and contains a Windows x64 PE DLL.
- The user confirmed that all three dedicated Adaptive Boost presets behave as
  intended during foobar2000 playback.

Build environment:
- Visual Studio 2022 Build Tools, MSVC v143, Windows 11 SDK
- Release / x64
- foobar2000 SDK 2025-03-07
- WTL at F:\foobar2000-dev\WTL\Include

From this folder, run build_and_package.cmd.
Expected output:
- dist\foo_sonic_refiner_v1.7.2.fb2k-component
- dist\SHA256SUMS.txt

Verify the new package hash before installation. The published v1.7.1 release
and its assets must remain untouched. Do not publish v1.7.2 until the final
v1.7.2 component build and SHA-256 have been checked.

------------------------------------------------------------

日本語

このソースZIPは、公開済みv1.7.1を基にしたSonic Refiner v1.7.2のリリース候補です。
実装はv1.7.2-dev.1として先行検証済みで、最終バージョン表記をv1.7.2に統一しています。
このパッケージ自体はまだGitHub等で公開していません。

動作：
- ベースブースト：Auto Low／Auto Highの両方を有効にし、追加Bassだけを許可。
- トレブルブースト：Auto Low／Auto Highの両方を有効にし、追加Trebleだけを許可。
- ベース＆トレブルブースト：両方の自動補正と両方の追加ブーストを許可。
- その他の適応型プリセットは従来のDepth／Clarity設定を維持し、共通の追加ブーストは受けません。
- 共通Bass／Treble量、適応型解析、補正目標、Master Strength、合計+15.0 dB上限、ゲイン変化速度、その他のDSP処理は意図的に変更していません。

互換性：
- DSP preset version 13で低域・高域の追加ブースト許可を個別に保存。
- DSP preset version 1～13を読み込み可能。
- 任意プリセットはSRP8で保存し、SRP1～SRP8を読み込み可能。
- v1.7.1のDSP v12／SRP7にある共通フラグは帯域別に移行。
- .srpbackup外側ヘッダーはSONIC_REFINER_PRESET_BACKUP_V1のまま。

完了済みの検証：
- C++17の単体テスト3本がすべて合格。
- v1.7.2-dev.1コンポーネントのSHA-256・ZIP整合性検査に合格し、Windows x64形式を確認。
- 専用3プリセットがfoobar2000実機再生で想定どおり動作することをユーザーが確認。

ビルド環境：
- Visual Studio 2022 Build Tools、MSVC v143、Windows 11 SDK
- Release / x64
- foobar2000 SDK 2025-03-07
- WTL：F:\foobar2000-dev\WTL\Include

このフォルダでbuild_and_package.cmdを実行してください。
出力先：
- dist\foo_sonic_refiner_v1.7.2.fb2k-component
- dist\SHA256SUMS.txt

新しいコンポーネントのSHA-256を照合してからインストールしてください。
公開済みv1.7.1とそのリリース資産は変更しないでください。
最終v1.7.2コンポーネントのビルドとSHA-256確認が終わるまでは公開しないでください。
