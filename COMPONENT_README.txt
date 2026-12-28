Sonic Refiner v1.7.2
Adaptive Audio Enhancement DSP for foobar2000

============================================================
ENGLISH
============================================================
v1.7.2 — INDEPENDENT ADAPTIVE BOOST PERMISSIONS
- Adaptive Bass Boost keeps Auto Low and Auto High automatic correction enabled, but permits only the additional Bass boost.
- Adaptive Treble Boost keeps both automatic correction bands enabled, but permits only the additional Treble boost.
- Adaptive Bass & Treble Boost keeps both automatic correction bands and both additional boosts enabled.
- All three dedicated presets use Depth 100 / Clarity 100; independent flags gate only the additional global amounts.
- Writes DSP preset version 13 and user-preset format SRP8; reads DSP preset versions 1–13 and SRP1–SRP8.
- DSP versions 1–11 and SRP1–SRP6 default both additive permissions to OFF.
- Migrates v1.7.1 DSP v12 / SRP7 shared markers. Exact old built-in signatures restore both automatic bands and preserve the intended additive scope; customized presets retain their old zero-band behavior.
- Preserves A/B comparison, user-preset save/load, .srpbackup backup / restore, and the SONIC_REFINER_PRESET_BACKUP_V1 outer header.
- Global Bass / Treble amount values, adaptive analysis, correction targets, Master Strength, +15.0 dB combined ceiling, gain movement, and unrelated DSP behavior are unchanged by design.
- Source-level tests and package integrity checks passed. User-confirmed foobar2000 playback checks passed for all three dedicated Adaptive Boost presets.

PREVIOUS FORMAL RELEASE
v1.7.1
- Restricts global Bass / Treble additive boosts to the three dedicated Adaptive Boost presets only.
- Ordinary adaptive presets retain their existing automatic correction without the extra global additive boost.
- DSP preset version 12 / SRP7 stored one shared preset opt-in marker.
- The v1.7.2 migration splits that legacy marker into independent Bass / Treble permissions.

PREVIOUS RELEASE
v1.7.0
- Adds independent global Adaptive Tone Balance Bass and Treble boost amounts.
- Each amount is adjustable from 0.0 to +6.0 dB in 0.1 dB steps; default +2.0 dB.
- Each additive amount is always applied while Adaptive Tone Balance and the corresponding Depth / Clarity band are enabled, even when analysis does not need correction. A band with a 0 limit remains disabled.
- The combined adaptive correction remains limited to +15.0 dB; Master Strength scales the combined value.
- The amounts are global settings, persist across restarts, and are not changed by loading DSP presets.
- Adds Adaptive Bass Boost, Adaptive Treble Boost, and Adaptive Bass & Treble Boost presets (22 built-in presets total).
- Renames the existing fixed preset to Fixed Bass Boost to distinguish it from the adaptive preset.
- Fixed / non-adaptive presets do not receive the global adaptive additive boost.

============================================================

Sonic Refiner is a real-time tone and soundstage enhancement DSP for
foobar2000 2.x on Windows x64.

PREVIOUS RELEASE
v1.6.0

V1.6.0 ADAPTIVE TONE BALANCE STABILITY AND UI CONSISTENCY
- Uses staged additive startup correction for Auto Low and Auto High: up to +4.0 dB per valid 1-second analysis window when a shortage is confirmed.
- After the six-window gate, independently uses the median of each band's latest three candidate correction values.
- Requires two consecutive valid low-shortage windows before releasing a correction target to 0 dB; the 0.40-0.70 hysteresis band holds the target.
- Keeps actual correction movement at 8.0 dB/s upward and 1.0 dB/s downward.
- Corrects the Settings and Preset Manager title bars to display v1.6.0.
- Preserves DSP preset version 11, SRP6, older readers and .srpbackup compatibility.

V1.6.0-DEV.3 AUTO LOW / AUTO HIGH TARGET STABILIZATION
- After the six-window gate, each band uses the median of its latest three candidate correction values.
- A target is released to 0 dB only after two consecutive valid 1-second windows fall below the existing 0.40 shortage-release threshold.
- The 0.40-0.70 hysteresis band holds the target and interrupts a release sequence.
- Auto Low and Auto High maintain independent candidate histories and release counters.
- The dev.2 staged additive startup correction remains unchanged: up to +4.0 dB per valid 1-second startup window.
- Actual gain movement remains 8.0 dB/s upward and 1.0 dB/s downward.
- User installed and listened to dev.3; stability improvements were reported across multiple tracks and playback controls.

V1.6.0-DEV.2 STAGED ADDITIVE ATB STARTUP
- Auto Low and Auto High start from 0 dB and add at most 4.0 dB per valid 1-second analysis window when a shortage is confirmed.
- The accumulated target never exceeds the latest candidate or the existing +15.0 dB absolute limit.

PREVIOUS RELEASE
v1.5.0

V1.5.0 AUTO LOW STARTUP STABILIZATION
- Keeps ATB analysis starting at track playback start and allows the first valid 1-second window to begin correction.
- Caps the provisional Auto Low target at +3.0 dB until six valid analysis windows are available.
- At six valid windows, the existing shortage/stability gate decides whether the full calculated Auto Low target (up to +15.0 dB) is allowed.
- Auto High startup behavior is unchanged.
- Upward correction remains 8.0 dB/s; downward correction remains 1.0 dB/s.
- Formal release based on the user-validated v1.5.0-dev.2 build.

V1.5.0-DEV.1 FASTER ADAPTIVE TONE BALANCE STARTUP
- Starts ATB analysis at track playback start and uses the first complete valid 1-second window for the initial target.
- Removes the 1.5-second startup delay and 10-second introductory +1.5 dB cap.
- Raises upward correction speed from 0.5 to 8.0 dB/s; downward speed remains 1.0 dB/s.
- Keeps the normal six-window stability path, correction formulas, caps, reset behavior, presets and save formats unchanged.
- Development build; real-machine testing is pending.

V1.4.0 BUILT-IN PRESET CATEGORIES
- Adds [NORMAL] / [ADAPTIVE] prefixes to the 19 built-in preset names.
- Japanese UI uses [通常] / [適応型].
- Keeps the original 19 preset names, order, values and selection mapping unchanged.
- Custom remains a separate UI state and is not a built-in preset.
- Widens the built-in preset drop-down list for readability.
- UI-only change: DSP processing and preset serialization formats are unchanged.

PREVIOUS RELEASE
v1.4.0

V1.3.0 HEADPHONE CROSSFEED
- Adds adjustable stereo Crossfeed 0–100, default 0/OFF.
- 19th built-in preset Adaptive Headphone Natural Imaging / 適応型ヘッドホン自然定位:
  Crossfeed 50, Depth/Clarity 100/100, Width 0, Ambience 20,
  Reverb 0, Master 100, Output 0.0 dB, Auto Headroom ON,
  Level-Matched Bypass ON, Sonic Refiner ON and ATB ON.
- Keeps previous 18 presets unchanged and Crossfeed OFF for existing presets.
- Stores Crossfeed in SRP6 / DSP preset version 11 and includes it in A/B
  comparison and Preset Manager preview.
- Reads older SRP1–SRP5 and DSP preset versions 1–10 with Crossfeed OFF.
- Preserves V1 `.srpbackup` outer header and older backup restoration.
- New-format v1.3.0 saves are not readable by v1.2.1. Keep older backups.
- Crossfeed is not individualized HRTF and does not guarantee externalization.

V1.2.1 PROCESSING MONITOR POSITION FIX
- Saves the Processing Monitor position after a user finishes moving/resizing it.
- Resolves position persistence when closing and reopening foobar2000.
- Existing destroy/quit position saves remain as fallback paths.
- UI-only fix; formal v1.2.1 has 18 built-ins, SRP5, preset version 10.

V1.2.0 ADAPTIVE EMPHASIS PRESETS
- Adds Adaptive Bass Emphasis / 適応型低域強調: Depth 100, Clarity 65, Width 50, Ambience 40, Reverb 0.
- Adds Adaptive Treble Emphasis / 適応型高域強調: Depth 65, Clarity 100, Width 50, Ambience 40, Reverb 0.
- Both use Master 100, Output 0.0 dB, Auto Headroom ON, Level-Matched Bypass ON, Sonic Refiner ON and ATB ON.
- Built-in preset count increases from 16 to 18. Existing 16 preset values remain unchanged.
- ATB algorithm, DSP processing and compatibility formats are unchanged.

V1.1.0-DEV.1 MINIMIZE WITH FOOBAR2000
- Adds Minimize with foobar2000 to the Processing Monitor right-click menu.
- Default ON preserves the previous behavior: minimizing foobar2000 also hides the monitor.
- OFF keeps the monitor visible while the foobar2000 main window is minimized.
- The setting is saved across restarts and is independent from Always on Top.
- Built-in Monitor guide and MONITOR_GUIDE.md are updated.
- UI/window-behavior change only; DSP processing and compatibility formats are unchanged.

V1.0.1 MONITOR PAUSE DISPLAY
- Formalizes the validated v1.0.1-dev.1 monitor-display fix.
- Processing Monitor pause display now matches the R128 monitor.
- While paused, all four values show an em dash and all four meter bars are empty.
- Resume restores live values on the next refresh.
- Display-only change; DSP audio processing and runtime states are not reset.
- Formal package: foo_sonic_refiner_v1.0.1.fb2k-component.

V1.0.0 STABLE MILESTONE
- Formalizes the validated v0.9.2 / v1.0.0-dev.1 behavior as the v1.0 stable baseline.
- No DSP algorithm, coefficient, built-in preset value, persistence-format, Monitor, ATB, Auto Headroom, Reverb, A/B or language-behavior changes.
- SRP5, preset_version 10, .srpbackup and legacy readers remain unchanged.
- Built-in Help / Glossary / Important Notes are confirmed as the v1.0 baseline terminology.
- Broad real-machine regression validation completed before formalization.
- Formal package: foo_sonic_refiner_v1.4.0.fb2k-component.

V0.9.2 PRE-V1.0 POLISH
- Fixed stale user-facing Depth / Clarity descriptions so both 100% maxima are +15.0 dB.
- Standardized the old English Auto Bass wording to Auto Low.
- Updated installation examples to foo_sonic_refiner_v0.9.2.fb2k-component.
- Preserved historically correct v0.8.2 “was +16.0 / +14.0 dB” change notes.
- Broad pre-v1.0 regression validation completed.
- No DSP algorithm, preset-value, persistence-format, Monitor, Reverb, ATB, Auto Headroom, A/B, language, or legacy-compatibility changes.

V0.9.1 MONITOR GUIDE
- Adds How to read the monitor... to the Processing Monitor right-click menu.
- Explains Auto Low, Auto High, Auto Headroom, Level Match, bar ranges and display states.
- Uses compact monitor row label AutoHeadroom / 自動HR while keeping the full guide terminology.
- Keeps the 156 DLU monitor width and 49 DLU meter bars aligned with R128.
- Adds MONITOR_GUIDE.md.
- Keeps Always on Top and all v0.9.0 monitor persistence behavior unchanged.
- No DSP audio-processing or compatibility-format changes from formal v0.9.0.

V0.9.0 PROCESSING MONITOR
- Independent compact monitor available from Playback.
- Displays Auto Low, Auto High, Auto Headroom and Level Match.
- Approximately 100 ms refresh with no UI work added to the DSP audio path.
- Persists open/closed state, position and Always on Top.

V0.8.4 AUTO HEADROOM
- Replaces instant peak-triggered attenuation with smoothed sustained-peak detection.
- Brief transients normally do not reduce whole-signal gain.
- Sustained high peaks are reduced with smooth attack/recovery around the existing approx. -0.2 dBFS reference.
- This is still lightweight headroom protection; final True Peak management remains downstream.
- ATB, Level-Matched Bypass, Reverb, preset values and persistence formats are unchanged.

V0.8.3 DISPLAY LANGUAGE
- Adds Automatic (Windows) / 自動（Windows） alongside Japanese / English.
- Automatic follows the Windows UI language. Manual Japanese / English overrides it.
- New installations default to Automatic; existing saved manual ja / en choices are preserved.
- Language preference remains separate from DSP presets.
- DSP processing, preset formats and compatibility are unchanged.

V0.8.2 UNIFIED GAIN CEILING
- Fixed Depth 100% maximum: +15.0 dB (was +16.0 dB).
- Fixed Clarity 100% maximum: +15.0 dB (was +14.0 dB).
- ATB Auto Low absolute maximum: +15.0 dB (was +10.0 dB).
- ATB Auto High absolute maximum: +15.0 dB (was +10.0 dB).
- ATB decision logic, persistence formats, built-in preset parameter values, Reverb, Width, Ambience, Auto Headroom, and legacy compatibility are unchanged.

MAIN FUNCTIONS
- Depth
- Clarity
- Adaptive Tone Balance (ATB)
- Width
- Ambience
- Reverb
- Master Strength
- Output Gain
- Auto Headroom Protection
- Level-Matched Bypass
- A/B comparison
- Preset Manager
- Up to 20 user presets
- .srpbackup backup / restore
- Automatic (Windows) / Japanese / English UI
- foobar2000 Light / Dark mode support

V0.8.0 REVERB
v0.8.0 keeps the existing Ambience stage as short early reflections and
adds an independent late-Reverb stage after it.

Width     = stereo spread
Ambience  = early reflections / immediate room impression
Reverb    = late reflections / decay / tail

Reverb range: 0-100.

Reverb naturally decays through silent passages.
At track end, Sonic Refiner can emit a Reverb tail so that a cut-off ending
decays naturally before playback fully ends.

Reverb state is reset at track boundaries, seeks, Stop, and other playback
discontinuities so that the previous track's tail does not leak into the next.

With Reverb = 0, the Reverb processor is effectively disabled and older
Sonic Refiner sound is preserved.

NEW V0.8.0 VENUE PRESETS
- Adaptive Hall
  Width 60 / Ambience 55 / Reverb 50
- Adaptive Arena
  Width 72 / Ambience 65 / Reverb 68
- Adaptive Dome
  Width 85 / Ambience 75 / Reverb 85
- Adaptive Open Air
  Width 75 / Ambience 20 / Reverb 10

BUILT-IN PRESETS
1. Standard
2. Fixed Bass Boost
3. Vocal Focus
4. Wide
5. Live
6. Headphones
7. Extreme Bass
8. Extreme Clarity
9. Extreme Wide
10. Large Hall
11. Full Boost
12. Adaptive Standard
13. Adaptive Bass Emphasis
14. Adaptive Treble Emphasis
15. Adaptive Hall
16. Adaptive Arena
17. Adaptive Dome
18. Adaptive Open Air
19. Adaptive Headphone Natural Imaging
20. Adaptive Bass Boost
21. Adaptive Treble Boost
22. Adaptive Bass & Treble Boost

The original 12 presets keep Reverb = 0.
Custom is a UI state, not a 23rd built-in preset.

ADAPTIVE TONE BALANCE
ATB is Off by default.

ATB Off:
- Depth / Clarity use the fixed processing behavior.

ATB On:
- Depth becomes the Auto Low correction limit.
- Clarity becomes the Auto High correction limit.
- 100% means maximum permission, not a constant +15 dB boost.
- Automatic correction is boost-only; no automatic cuts.
- Auto Low absolute maximum: +15 dB.
- Auto High absolute maximum: +15 dB.
- Runtime analysis values are not persisted.

PRESET MANAGER
The Preset Manager supports:
- Search
- Read-only preview
- Current-setting match marker
- New from Current
- Update from Current
- Duplicate
- Rename
- Delete
- Backup / Restore
- Up / Down reordering
- Alt+Up / Alt+Down
- Drag & Drop
- Right-click menu
- Double-click Apply
- Keyboard shortcuts
- Resizable two-pane layout
- Automatic (Windows) / Japanese / English and Light / Dark modes

PROCESSING ORDER
Depth / Clarity / ATB
-> Width
-> Ambience
-> Reverb
-> Level-Matched Bypass
-> Output Gain
-> Auto Headroom
-> Output

RECOMMENDED DSP ORDER
Sonic Refiner
-> R128 Real-time Loudness Normalizer
-> Output

Sonic Refiner handles tone and soundstage.
R128 Real-time Loudness Normalizer handles final loudness, LUFS, True Peak
management, and limiting.

RECOMMENDED R128 PRESET
For normal music listening, start with:

Sonic Refiner
-> R128 Real-time Loudness Normalizer: Natural -18
-> Output

As of 2026-10-03, R128 Real-time Loudness Normalizer v1.11.0 has these
built-in presets.

Standard normalization:
- Natural -18
- Power Boost -14
- Relaxed -23
- Night Safe -22

Use the standard four presets when transparent loudness matching is the
priority. Natural -18 is the recommended starting point.

Additional mastering processing:
- Modern Boost -9
  Compression + soft clipping + True Peak limiting.
- 1-Band Adaptive -10
  Automatically adjusts Modern Processing strength from loudness / LRA.
- 3-Band Adaptive -10
  Controls low / mid / high bands independently.
  Approximate crossover boundaries: 160 Hz / 4 kHz.

The three additional mastering presets affect tone and dynamics as well as
loudness. Use them only when that extra processing is desired.

3-Band Adaptive may overlap with Sonic Refiner Depth / Clarity / ATB because
it processes low, mid, and high bands independently.

PRESET COMPATIBILITY
- DSP write format: preset_version 10
- User-preset write format: SRP5
- SRP1 / SRP2 / SRP3 / SRP4 / SRP5 readable
- DSP preset versions 1-10 readable
- Older presets without Reverb load with Reverb = 0
- Older .srpbackup files remain restorable
- .srpbackup outer header remains:
  SONIC_REFINER_PRESET_BACKUP_V1

INSTALLATION
1. Install foo_sonic_refiner_v1.6.0.fb2k-component generated from this formal source.
2. Restart foobar2000.
3. Add Sonic Refiner in DSP Manager.
4. If R128 Real-time Loudness Normalizer is used, place it after Sonic Refiner.

LICENSE
MIT License
Copyright (c) 2026 Maximum


============================================================
日本語

## v1.7.1 適応型ブーストの適用範囲修正

- 共通の低域／高域上乗せ量を、専用の「Adaptive Bass Boost」「Adaptive Treble Boost」「Adaptive Bass & Treble Boost」の3種類だけに適用。
- それ以外の適応型プリセットは、共通の追加ブーストを加えず、従来のAuto Low／Auto High自動補正のみを行います。
- プリセットごとの許可フラグをDSP preset version 12／任意プリセット形式SRP7に保存。
- DSP preset version 1～11、SRP1～SRP6は引き続き読み込み可能。旧形式では新しい許可フラグをOFFとして読み込みます。
- A/B比較と`.srpbackup`のバックアップ／復元でも許可フラグを保持。外側ヘッダーは従来どおりです。
- 既存の適応型解析、補正目標、Depth／Clarity上限、合計+15.0 dB上限、Master Strength、ゲイン変化速度は変更していません。

## v1.7.0 正式版

- 適応型音色補正の低域・高域に、独立した共通上乗せ量を追加（各0.0～+6.0 dB、0.1 dB刻み、初期値+2.0 dB）。
- ATBがONで該当帯域のDepth / Clarityが有効なら、解析上の補正が不要でも常時加算。該当帯域の上限が0の場合は加算しません。
- 合計補正は最大+15.0 dB。Master Strengthは合計値に適用します。
- 上乗せ量はDSPプリセットと独立して保存され、プリセット切替・foobar2000再起動後も保持されます。
- 適応型ベースブースト／トレブルブースト／ベース＆トレブルブーストを追加。内蔵プリセットは合計22種類です。
- 既存の通常型「低域強化」を「固定低域強化」に改名。固定・通常プリセットには共通上乗せを適用しません。

============================================================

Sonic Refinerは、foobar2000 2.x（Windows x64）向けの
リアルタイム音色・音場補正DSPです。

以前の正式版
v1.6.0

V1.6.0 適応型音色補正の安定化と表示統一
- Auto Low / Auto Highは、起動時に不足が確認された有効な1秒分析ごとに最大+4.0 dBずつ補正目標を加算。
- 6有効窓の安定判定後は、低域・高域それぞれ直近3候補値の中央値を使用。
- 不足率0.40未満が有効な1秒分析で2回連続するまで補正目標を解除せず、0.40～0.70では現在の目標を保持。
- 実際の補正上昇8.0 dB/秒、下降1.0 dB/秒を維持。
- 設定画面とプリセットマネージャーのタイトルをv1.6.0に統一。
- DSP preset version 11、SRP6、旧形式の読み込み、.srpbackup互換性を維持。

V1.6.0-DEV.3 AUTO LOW / AUTO HIGHの補正目標安定化
- 6有効窓の安定判定後、低域・高域それぞれ直近3回分の補正候補値の中央値を使用。
- 不足率0.40未満が連続する有効な1秒分析窓で2回確認されるまで、補正目標を0 dBに戻しません。
- 0.40～0.70のヒステリシス領域では現在の目標を保持し、解除判定の連続回数をリセット。
- Auto LowとAuto Highの候補履歴・解除判定は独立。
- dev.2の起動時段階加算（有効な1秒分析ごとに最大+4.0 dB）は維持。
- 実際の補正上昇8.0 dB/秒、下降1.0 dB/秒は維持。
- dev.3はWindows Release / x64でビルド・導入済み。複数曲での試聴、シーク、曲変更、一時停止・再開、ATB OFF、A/B比較、バックアップ・復元で大きな問題は報告されていません。

V1.6.0-DEV.2 ATB起動時の段階的な足し算方式
- Auto LowとAuto Highの両方を0 dBから開始し、不足が確認された有効な1秒分析ごとに最大+4.0 dBずつ補正目標を加算。
- 最新の必要補正量と既存の絶対上限+15.0 dBを超えません。
- 実際の補正上昇8.0 dB/秒、下降1.0 dB/秒は維持。
以前の正式版
v1.5.0

V1.5.0 AUTO LOW開始時の安定化
- 曲開始時からATB解析を行い、最初の有効な1秒分析ウィンドウから補正を開始できる動作を維持。
- 有効な分析ウィンドウが6回分そろうまでは、Auto Lowの暫定補正目標を最大+3.0 dBに制限。
- 6回分の分析後は、従来の不足率・安定判定により、算出されたAuto Low補正目標（最大+15.0 dB）を許可するか判断。
- Auto Highの開始時動作は変更なし。
- 上昇速度8.0 dB/秒、下降速度1.0 dB/秒を維持。
- dev.2で実機確認した動作を正式化しています。

V1.5.0-DEV.1 ATB立ち上がりの高速化（開発版）
- 曲開始と同時にATB解析を開始し、最初の有効な1秒分析ウィンドウから初期補正目標を設定。
- 開始後1.5秒の待機と、開始後10秒間の補正上限+1.5 dBを撤廃。
- 補正量の上昇速度を0.5 dB/秒から8.0 dB/秒へ変更。下降速度は1.0 dB/秒を維持。
- 通常の6ウィンドウ安定判定、補正計算、上限、リセット、プリセット、保存形式は変更しません。
- 開発版です。実機テストはこれからです。

V1.4.0 内蔵プリセットの分類表示
- 19種類の内蔵プリセット名に [NORMAL] / [ADAPTIVE] の分類表示を追加。
- 日本語UIでは [通常] / [適応型] と表示。
- 既存19種類の名称、順番、設定値、選択対応は変更しません。
- Customは従来どおり独立したUI状態で、内蔵プリセットには含みません。
- UIのみの変更です。DSP処理とプリセット保存形式は変更しません。

V1.3.0 ヘッドホン用Crossfeed
- Crossfeed 0～100（初期値0＝OFF）を追加。
- 19番目の内蔵プリセット「適応型ヘッドホン自然定位」は
  Crossfeed 50、Depth/Clarity 100/100、Width 0、Ambience 20、Reverb 0、ATB ON。
- 既存18プリセットは変更せず、Crossfeed 0。
- 新規保存形式はDSP version 11／SRP6、旧形式はCrossfeed 0で読込。
- `.srpbackup`外側ヘッダーV1を維持。旧v1.2.1へ戻す場合は旧Backupを使用。
- Crossfeedは頭外・前方定位を保証するものではありません。

V1.2.0 適応型強調プリセット
- 適応型低域強調 / Adaptive Bass Emphasisを追加：Depth 100、Clarity 65、Width 50、Ambience 40、Reverb 0。
- 適応型高域強調 / Adaptive Treble Emphasisを追加：Depth 65、Clarity 100、Width 50、Ambience 40、Reverb 0。
- 両方ともMaster 100、Output 0.0 dB、Auto Headroom ON、Level-Matched Bypass ON、Sonic Refiner ON、ATB ON。
- 内蔵プリセットは16個から18個へ増加。既存16個の値は変更しません。
- ATBアルゴリズム、DSP音声処理、互換形式は変更しません。

V1.1.0-DEV.1 FOOBAR2000と一緒に最小化
- 補正モニター右クリックに「foobar2000と一緒に最小化」を追加。
- 初期値はオン。従来どおりfoobar2000本体を最小化するとモニターも画面から消えます。
- オフにするとfoobar2000本体を最小化してもモニターは画面に残ります。
- 設定は再起動後も保存し、「常に手前に表示」とは独立して動作します。
- 内蔵MonitorガイドとMONITOR_GUIDE.mdを更新。
- UI／ウィンドウ動作だけの変更で、DSP処理・互換形式は変更しません。

v1.0.1
- 検証済みv1.0.1-dev.1のMonitor表示修正を正式版化。
- 一時停止中のProcessing Monitor表示をR128モニターと統一。
- 一時停止中は4項目を「—」、4本のメーターバーを空表示。
- 再開すると次回更新からライブ値表示へ復帰。
- 表示のみの変更で、DSP音声処理やランタイム内部状態はリセットしない。
- 正式パッケージ：foo_sonic_refiner_v1.0.1.fb2k-component。

V1.0.0 正式安定版
- v0.9.2／v1.0.0-dev.1で検証済みの動作をv1.0の安定仕様として正式化。
- DSPアルゴリズム、係数、16内蔵プリセット値、保存形式、Monitor、ATB、Auto Headroom、Reverb、A/B、表示言語動作は変更なし。
- SRP5、preset_version 10、.srpbackup、旧形式readerを維持。
- 内蔵Help／Glossary／Important Notesをv1.0の正式基準用語として確定。
- 広範囲の実機回帰確認を完了。
- 正式パッケージ：foo_sonic_refiner_v1.4.0.fb2k-component。

V0.9.2 v1.0前の仕上げ
- 固定Depth / Clarityの説明を100%時最大+15.0 dBへ統一。
- Englishの旧Auto Bass表記をAuto Lowへ統一。
- インストール例をfoo_sonic_refiner_v0.9.2.fb2k-componentへ更新。
- v0.8.2の変更履歴として正しい旧+16.0 / +14.0 dB表記は維持。
- v1.0前の広範囲な回帰確認を実施。
- DSPアルゴリズム、プリセット値、保存形式、Monitor、Reverb、ATB、Auto Headroom、A/B、表示言語、旧形式互換は変更なし。

V0.9.1 モニターの見方
- 補正モニター右クリックに「モニターの見方...」を追加。
- 低域補正、高域補正、自動ヘッドルーム、レベル一致、バー、状態表示を説明。
- MONITOR_GUIDE.mdを追加。
- 「常に手前に表示」とv0.9.0のMonitor保存動作は変更なし。
- 正式v0.9.0からDSP音声処理・互換形式の変更なし。

V0.9.0 補正モニター
- Playbackから開く独立した小型モニター。
- 低域補正／高域補正／自動ヘッドルーム／レベル一致を表示。
- 約100 ms更新。DSP音声処理経路へUI処理を追加しない。
- 開閉状態、位置、常に手前に表示を保存。

V0.8.4 自動ヘッドルーム保護
- 瞬間ピーク即減衰をやめ、平滑化した持続ピークを検出。
- 短いトランジェントでは原則として全体ゲインを下げない。
- 持続的な高ピークだけを、従来の約-0.2 dBFS基準付近で滑らかに保護。
- True Peakリミッターではなく、最終True Peak管理は後段R128が担当。
- ATB、レベルマッチ・バイパス、Reverb、プリセット値、保存形式は変更なし。

V0.8.3 表示言語
- 日本語 / Englishに「自動（Windows）」を追加。
- 自動時はWindows UI言語に追従し、手動指定は自動より優先。
- 新規環境は自動が初期値。既存の手動ja / en設定は維持。
- 言語設定はDSPプリセットとは別に保存。
- DSP処理、保存形式、互換性は変更なし。

V0.8.2 ゲイン上限統一
- 固定Depth 100%の最大値：+15.0 dB（従来+16.0 dB）。
- 固定Clarity 100%の最大値：+15.0 dB（従来+14.0 dB）。
- ATB Auto Low絶対上限：+15.0 dB（従来+10.0 dB）。
- ATB Auto High絶対上限：+15.0 dB（従来+10.0 dB）。
- ATB判定ロジック、保存形式、内蔵プリセット設定値、Reverb、Width、Ambience、Auto Headroom、旧形式互換は変更しません。

主な機能
- Depth
- Clarity
- Adaptive Tone Balance（ATB）
- Width
- Ambience
- Reverb
- Master Strength
- Output Gain
- Auto Headroom Protection
- Level-Matched Bypass
- A/B比較
- Preset Manager
- 任意プリセット最大20件
- .srpbackupバックアップ／復元
- 日本語／英語UI
- foobar2000 Light／Darkモード対応

V0.8.0 REVERB
v0.8.0では、従来のAmbienceを短い初期反射として維持し、
その後段に独立したReverbを追加しました。

Width     = 左右方向の広がり
Ambience  = 初期反射・すぐ近くの空間感
Reverb    = 後期残響・余韻・テール

Reverbの範囲は0～100です。

曲中の無音でもReverbは自然に減衰します。
カットアウト気味の曲末では残響テールを追加出力し、
再生終了前に自然な余韻を作ります。

曲境界、シーク、Stopなどでは残響状態をリセットし、
前の曲の余韻が次の曲へ不自然に持ち越されないようにします。

Reverb = 0ではReverb処理が実質OFFとなり、
従来のSonic Refinerの音を維持します。

V0.8.0 新会場プリセット
- 適応型ホール
  Width 60 / Ambience 55 / Reverb 50
- 適応型アリーナ
  Width 72 / Ambience 65 / Reverb 68
- 適応型ドーム
  Width 85 / Ambience 75 / Reverb 85
- 適応型野外
  Width 75 / Ambience 20 / Reverb 10

内蔵プリセット
1. 標準
2. 固定低域強化
3. ボーカル重視
4. ワイド
5. ライブ
6. ヘッドホン
7. 超低域強化
8. 超明瞭
9. 超ワイド
10. 大ホール
11. フルブースト
12. 適応型標準
13. 適応型低域強調
14. 適応型高域強調
15. 適応型ホール
16. 適応型アリーナ
17. 適応型ドーム
18. 適応型野外
19. 適応型ヘッドホン自然定位
20. ベースブースト
21. トレブルブースト
22. ベース＆トレブルブースト

既存12種類はReverb = 0のままです。
「カスタム」はUI状態であり、23番目の内蔵プリセットではありません。

ADAPTIVE TONE BALANCE
ATBの初期状態はOFFです。

ATB OFF:
- Depth / Clarityは固定補正として動作します。

ATB ON:
- DepthはAuto Lowの自動補正上限になります。
- ClarityはAuto Highの自動補正上限になります。
- 100%は最大許容量であり、常時+15 dBではありません。
- 自動補正はboost-onlyで、自動カットは行いません。
- Auto Low絶対上限：+15 dB
- Auto High絶対上限：+15 dB
- 解析中のruntime値は保存しません。

PRESET MANAGER
Preset Managerでは次を利用できます。
- Search
- 読み取り専用プレビュー
- 現在設定との一致表示
- New from Current
- Update from Current
- Duplicate
- Rename
- Delete
- Backup / Restore
- ↑ / ↓
- Alt+↑ / Alt+↓
- ドラッグ＆ドロップ
- 右クリックメニュー
- ダブルクリックApply
- キーボードショートカット
- リサイズ可能な2ペインUI
- 日本語／英語、Light／Dark対応

SONIC REFINER内の処理順序
Depth / Clarity / ATB
-> Width
-> Ambience
-> Reverb
-> Level-Matched Bypass
-> Output Gain
-> Auto Headroom
-> Output

推奨DSP順序
Sonic Refiner
-> R128 Real-time Loudness Normalizer
-> Output

Sonic Refinerは音色・音場を担当します。
R128 Real-time Loudness Normalizerは最終ラウドネス、LUFS、
True Peak管理、リミッター系を担当します。

R128側の基本推奨
通常の音楽鑑賞では、まず次を推奨します。

Sonic Refiner
-> R128 Real-time Loudness Normalizer「ナチュラル -18」
-> Output

2026-10-03時点のR128 Real-time Loudness Normalizer v1.11.0には
次の内蔵プリセットがあります。

標準ノーマライズ:
- ナチュラル -18
- パワーブースト -14
- リラックス -23
- ナイトセーフ -22

Sonic Refinerで作った音色・音場・Reverbをなるべくそのまま生かして
音量を整えたい場合は、標準4種類から選びます。
基本推奨は「ナチュラル -18」です。

追加マスタリング処理:
- モダンブースト -9
  コンプレッション＋ソフトクリッピング＋True Peakリミッター
- 1バンド・アダプティブ -10
  loudness / LRAからModern Processingの強度を自動調整
- 3バンド・アダプティブ -10
  low / mid / highを独立制御
  crossoverの目安：約160 Hz / 4 kHz

追加3種類は音量だけでなく音色・ダイナミクスにも影響します。
必要な場合だけ使用してください。

特に3バンド・アダプティブはlow / mid / highを独立制御するため、
Sonic RefinerのDepth / Clarity / ATBとの役割重複に注意してください。

プリセット互換性（v1.7.1）
- DSP書込形式：preset_version 12
- 任意プリセット書込形式：SRP7
- SRP1 / SRP2 / SRP3 / SRP4 / SRP5 / SRP6 / SRP7を読込可能
- DSP preset version 1～12を読込可能
- SRP1～SRP6とDSP preset version 1～11は新しいAdaptive Boost許可フラグをOFFとして読み込み
- 旧形式のCrossfeedは0（OFF）
- Reverb項目を持たない旧プリセットはReverb = 0
- 旧.srpbackupも復元可能
- .srpbackup外側ヘッダーは引き続きSONIC_REFINER_PRESET_BACKUP_V1

インストール
1. この正式ソースから生成したfoo_sonic_refiner_v1.6.0.fb2k-componentをインストールします。
2. foobar2000を再起動します。
3. DSP ManagerへSonic Refinerを追加します。
4. R128 Real-time Loudness Normalizerを併用する場合は、
   Sonic Refinerの後段へ配置します。

ライセンス
MIT License
Copyright (c) 2026 Maximum


v1.3.0: adjustable stereo headphone Crossfeed (0-100), 19th built-in
Adaptive Headphone Natural Imaging (Crossfeed 50, Width 0,
Ambience 20, Reverb 0, ATB ON), SRP6 and preset version 11.
Crossfeed 0 bypasses processing. Keep pre-upgrade backups for downgrading.
