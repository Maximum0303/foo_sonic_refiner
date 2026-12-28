> **Latest published release: Sonic Refiner v1.7.1.**
> **Current release candidate source: v1.7.2 (not yet published).**
> v1.7.2 fixes the dedicated Adaptive Boost presets so Auto Low and Auto High both remain available, while the additional Bass and Treble amounts are gated independently.
> The release candidate writes DSP preset version 13 and user-preset format SRP8; it reads the older formats and migrates the v1.7.1 shared marker.
> v1.7.1 remains the latest published release until the v1.7.2 component is rebuilt and released. v1.7.0 introduced the global boost settings and three dedicated adaptive boost presets. v1.6.0 introduced staged Auto Low / Auto High startup correction and target stabilization.

# Sonic Refiner

**Adaptive Audio Enhancement DSP for foobar2000**

Sonic Refiner is a real-time tone and soundstage enhancement DSP for foobar2000 2.x on Windows x64.

> **Release candidate v1.7.2** separates the automatic Auto Low / Auto High correction bands from the independent Bass / Treble additive-boost permissions in the three dedicated Adaptive Boost presets.

> v0.8.4 redesigns Auto Headroom so brief transients no longer cause an abrupt whole-signal attenuation; sustained high peaks are handled with smoothed detection and gain movement.

> Recommended downstream loudness processor: **R128 Real-time Loudness Normalizer**

[日本語はこちら](#日本語)

---

## English

## What's new in v1.7.2

- Adaptive Bass Boost keeps both Auto Low and Auto High automatic correction enabled, but allows only the additional Bass boost.
- Adaptive Treble Boost keeps both automatic correction bands enabled, but allows only the additional Treble boost.
- Adaptive Bass & Treble Boost keeps both automatic correction bands and both additive boosts enabled.
- The three dedicated presets use Depth 100 / Clarity 100; independent flags control only the additional global amounts.
- Updates DSP preset writing to version 13 and user-preset writing to SRP8; continues reading DSP versions 1–13 and SRP1–SRP8.
- Migrates the v1.7.1 shared marker while preserving the old intended additive scope. Exact legacy built-ins restore both automatic bands; customized presets retain their old zero-band behavior.
- Preserves A/B, user-preset save/load, `.srpbackup` backup / restore, and the V1 outer header.
- Does not intentionally change global amount values, adaptive analysis, correction targets, Master Strength, the +15.0 dB ceiling, gain movement, or unrelated DSP behavior.
- The v1.7.2-dev.1 implementation passed source-level tests, package integrity checks, and user-confirmed foobar2000 playback checks for all three dedicated Adaptive Boost presets. The final v1.7.2 version-identity rebuild is the remaining release step.

## What's new in v1.7.1

- Restricts global Bass / Treble additive boosts to Adaptive Bass Boost, Adaptive Treble Boost, and Adaptive Bass & Treble Boost only.
- Adaptive Standard, Adaptive Bass Emphasis, Adaptive Treble Emphasis, Adaptive Hall, Adaptive Arena, Adaptive Dome, Adaptive Open Air, and Adaptive Headphone Natural Imaging retain automatic correction without global additive boost.
- Persists the preset opt-in marker in DSP preset version 12 and user-preset format SRP7; A/B comparison and user-preset backup / restore preserve it.
- Continues reading DSP preset versions 1–11 and SRP1–SRP6; legacy formats default the opt-in marker to OFF.
- Formalizes the preset-scope correction validated in v1.7.1-dev.1; the existing adaptive analysis, correction targets, gain movement, and unrelated DSP processing remain unchanged.

## What's new in v1.7.0

- Adds independent global Bass and Treble additive amounts for Adaptive Tone Balance: 0.0 to +6.0 dB in 0.1 dB steps, default +2.0 dB.
- Always adds each amount while Adaptive Tone Balance is enabled and the corresponding Depth / Clarity band is enabled, even when analysis requests no correction; combined gain remains capped at +15.0 dB.
- Preserves the existing adaptive analysis and gain movement.
- Adds Adaptive Bass Boost, Adaptive Treble Boost, and Adaptive Bass & Treble Boost presets; renames the existing fixed preset to Fixed Bass Boost.
- Persists both global amounts independently of DSP presets and across restarts; fixed / non-adaptive presets are unaffected.
- Preserves the original 19 preset values and indexes, appending three new presets (22 total); DSP preset version 11, SRP6, legacy readers and `.srpbackup` compatibility remain unchanged.

## What's new in v1.6.0

- Adds staged startup correction for Auto Low and Auto High: start at 0 dB and add up to +4.0 dB per valid 1-second analysis window when a shortage is confirmed.
- After the six-window gate, each band independently uses the median of its latest three candidate correction values.
- Requires two consecutive valid low-shortage windows before releasing a target to 0 dB; the 0.40-0.70 hysteresis band holds the current target.
- Keeps actual correction movement at 8.0 dB/s upward and 1.0 dB/s downward.
- Corrects the Settings title to `Sonic Refiner - 1.6.0` and the Preset Manager title to `Sonic Refiner - Preset Manager - 1.6.0`.
- Preserves the 19 built-in preset values, DSP preset version 11, SRP6, older readers and `.srpbackup` compatibility. Unrelated DSP features and analysis bands are unchanged.

## What's new in v1.5.0

- Keeps ATB analysis starting from the first audio block at track start and keeps the first valid 1-second window eligible to start correction.
- Caps the provisional Auto Low correction target at +3.0 dB while fewer than six valid analysis windows are available.
- Once six valid windows are available, the existing shortage/stability gate determines whether the full calculated Auto Low target (up to +15.0 dB) is allowed.
- Keeps Auto High startup behavior unchanged.
- Keeps upward correction at 8.0 dB/s and downward correction at 1.0 dB/s.
- Does not change analysis formulas, normal history/stability thresholds, Master Strength, signal gating, reset handling, DSP algorithms, presets, or serialization formats.
- Formal release based on the validated v1.5.0-dev.2 behavior.

## What's new in v1.5.0-dev.1 (development build)

- Starts ATB analysis from the first audio block at track start.
- Uses the first complete valid 1-second analysis window to establish the initial correction target.
- Removes the 1.5-second startup delay and 10-second introductory +1.5 dB cap.
- Increases upward correction from 0.5 to 8.0 dB/s; downward correction remains 1.0 dB/s.
- Keeps the normal six-window history/stability behavior and all other ATB/DSP and preset compatibility behavior unchanged.
- Development build; Windows build and real-machine tests are pending.

## What's new in v1.3.0

- Adds stereo headphone Crossfeed (0–100, default 0/OFF) to reduce extreme left/right isolation. It does not guarantee headphone externalization.
- New 19th built-in **Adaptive Headphone Natural Imaging** preset uses **Crossfeed 50**, Depth 100, Clarity 100, Width 0, Ambience 20, Reverb 0 and ATB ON.
- Existing 18 built-in preset settings and Crossfeed OFF behavior are unchanged.
- Adds DSP preset version 11 and user-preset SRP6, reading older formats with Crossfeed OFF. V1 `.srpbackup` header is retained.
- Crossfeed is included in A/B comparison and Preset Manager preview. Existing ATB/Auto Headroom/Reverb/Monitor behavior is retained.
- Keep older foobar2000 profile and `.srpbackup` backups: new-format saves are not readable by v1.2.1.

## What's new in v1.2.1

- Fixes Processing Monitor position persistence on foobar2000 shutdown by saving at the end of a move/resize operation.
- UI persistence only; no DSP audio changes.

## What's new in v1.2.0

- Adds **Adaptive Bass Emphasis / 適応型低域強調**: Depth 100 / Clarity 65 / Width 50 / Ambience 40 / Reverb 0.
- Adds **Adaptive Treble Emphasis / 適応型高域強調**: Depth 65 / Clarity 100 / Width 50 / Ambience 40 / Reverb 0.
- Both keep Master Strength 100, Output Gain 0.0 dB, Auto Headroom ON, Level-Matched Bypass ON, Sonic Refiner ON and ATB ON.
- Built-in preset count becomes 18.
- ATB analysis/decision/history/rate limiting and all DSP algorithms remain unchanged.

## What's new in v1.1.0

- Adds **Minimize with foobar2000** to the Processing Monitor right-click menu.
- The option is **ON by default**, preserving the existing behavior where the monitor follows the foobar2000 main window when minimized.
- Turn it OFF to keep the monitor visible while the foobar2000 main window is minimized.
- The option is saved across restarts and works independently from **Always on Top**.
- The built-in Monitor guide and `MONITOR_GUIDE.md` explain the new behavior.
- This is a UI/window-behavior change only; DSP audio processing and all preset/compatibility formats remain unchanged.

## What's new in v1.0.1

- Formalizes the validated v1.0.1-dev.1 monitor-display fix.
- While playback is paused, the Processing Monitor shows `—` for Auto Low, Auto High, Auto Headroom and Level Match, and all four meter bars are empty.
- Resume returns to live runtime values on the next monitor refresh.
- The paused-state presentation now matches the R128 Real-time Loudness Normalizer monitor.
- This is a display-only Monitor change; DSP audio processing, ATB history, Auto Headroom state and Reverb state are not reset.
- All 16 built-in presets, SRP5, `preset_version 10`, `.srpbackup`, display-language behavior and legacy compatibility remain unchanged.

## What's new in v1.0.0

v1.0.0 is the **first formal stable milestone** for Sonic Refiner. It formalizes the validated v0.9.2 / v1.0.0-dev.1 feature set without adding a new DSP algorithm.

- Freezes the validated DSP/UI behavior as the v1.0 stable baseline.
- Keeps Depth / Clarity, ATB, Width, Ambience, Reverb, Auto Headroom, Level-Matched Bypass, A/B, Preset Manager and Processing Monitor behavior unchanged.
- Keeps all 16 built-in preset values unchanged.
- Keeps SRP5, `preset_version 10`, `.srpbackup`, SRP1-SRP4 reading, DSP preset versions 1-9 reading and other legacy compatibility unchanged.
- Keeps Automatic (Windows) / Japanese / English display-language behavior unchanged.
- Keeps the recommended chain **Sonic Refiner → R128 Real-time Loudness Normalizer → Output**.
- Confirms the built-in Help, Glossary and Important Notes as the v1.0 baseline terminology.
- Formalizes package/build identity as `v1.0.0`.
- Completed broad real-machine regression validation before formalization, covering playback, Monitor, language switching, Preset Manager, A/B, backup/restore, Reverb/tail behavior, Auto Headroom, venue presets, persistence, shortcuts and dark-mode UI.

## What's new in v0.9.2

v0.9.2 is a **pre-v1.0 polish and regression-validation release**. It corrects stale user-facing wording and documentation while keeping the validated DSP and compatibility behavior unchanged.

- Fixed stale fixed-mode descriptions so both **Depth 100%** and **Clarity 100%** are documented as a maximum **+15.0 dB**.
- Standardized the English adaptive Depth wording from the old **Auto Bass** term to **Auto Low**.
- Updated README / COMPONENT_README installation examples to the current v0.9.2 package.
- Preserved historical v0.8.2 change notes such as “was +16.0 dB / +14.0 dB” because they correctly describe the version history.
- Completed broad pre-v1.0 regression checks for normal playback, Processing Monitor, language switching, Preset Manager, A/B, backup/restore, Reverb tail behavior, venue presets, Auto Headroom, restart persistence, keyboard shortcuts, window persistence, and dark-mode UI.
- DSP algorithms, coefficients, Auto Headroom constants, ATB logic, Reverb tuning, 16 built-in preset values, SRP5, `preset_version 10`, `.srpbackup`, monitor geometry/telemetry, display-language behavior, and legacy compatibility are unchanged from v0.9.1.

## What's new in v0.9.1

v0.9.1 adds a built-in **How to read the monitor...** guide to the Processing Monitor introduced in formal v0.9.0. The right-click menu order matches R128: **Always on Top → separator → How to read the monitor...**.

- Right-click the monitor and choose **How to read the monitor...**.
- Japanese UI shows **モニターの見方...**.
- Explains Auto Low, Auto High, Auto Headroom and Level Match values.
- Keeps the R128-aligned 156 DLU monitor width and 49 DLU meter bars; the compact row label is **AutoHeadroom / 自動HR**, while the guide uses the full **Auto Headroom / 自動ヘッドルーム** name.
- Explains bar ranges, Active / Analyzing / Waiting / Paused / Disabled states, and the recommended Sonic Refiner → R128 → Output order.
- Adds `MONITOR_GUIDE.md` with the same guidance for GitHub/source users.
- Keeps Always on Top, position/open-state persistence and startup restoration unchanged.
- DSP algorithms, Auto Headroom constants, ATB logic, 16 built-in preset values, SRP5, `preset_version 10`, `.srpbackup`, Reverb, A/B and legacy compatibility are unchanged from v0.9.0.

## What's new in v0.9.0

v0.9.0 formally introduced the independent, modeless **Sonic Refiner Processing Monitor**. It can remain visible while the normal settings dialog is closed.

- Open it from the Playback menu.
- Displays Auto Low, Auto High, Auto Headroom attenuation and Level Match attenuation.
- Updates approximately every 100 ms.
- Shows Active / Analyzing / Waiting / Paused / Disabled states.
- Remembers open/closed state, window position and Always on Top.
- Follows Automatic (Windows) / Japanese / English and foobar2000 light/dark appearance.
- Monitor telemetry is display-only and does not change DSP processing or persistence formats.

## What's new in v0.8.4

v0.8.4 formalizes the validated **Auto Headroom Protection** redesign to reduce audible level dips, especially on quieter material and ballads using Adaptive Standard / ATB.

- Replaces instant block-peak attenuation with two-stage smoothed peak detection.
- Short transients normally pass without changing the whole-signal gain.
- Sustained high peaks around the existing approx. -0.2 dBFS reference are attenuated gradually.
- Protection gain now uses a smooth attack and recovery instead of an immediate drop plus a long 1.5-second release.
- This remains lightweight headroom protection, not a True Peak limiter; final True Peak control remains the downstream R128 component's responsibility.
- ATB analysis/decision logic, Level-Matched Bypass, Reverb, built-in preset values, SRP5, `preset_version 10`, `.srpbackup`, display-language behavior, and legacy compatibility are unchanged.

## What's new in v0.8.3

v0.8.3 aligns Sonic Refiner's display-language behavior with R128 Real-time Loudness Normalizer.
The settings label is standardized as **Display language** / **表示言語**.

- Adds **Automatic (Windows)** / **自動（Windows）** to the language selector.
- Automatic mode follows the Windows UI language: Japanese for Japanese Windows UI, English otherwise.
- Manual **Japanese** and **English** selections remain available and override Automatic.
- New installations default to Automatic. Existing saved manual `ja` / `en` choices are preserved.
- Language preference remains separate from DSP presets.
- Settings UI, Preset Manager, Help, Glossary, messages, and Playback-menu text continue to use the resolved display language.
- DSP processing, built-in preset values, SRP5, `preset_version 10`, `.srpbackup`, Reverb, ATB, and legacy compatibility are unchanged.

## What's new in v0.8.2

v0.8.2 formalizes the validated unified maximum gain ceiling used by the fixed tone controls and Adaptive Tone Balance.

- Fixed Depth at 100%: maximum **+15.0 dB** (was +16.0 dB).
- Fixed Clarity at 100%: maximum **+15.0 dB** (was +14.0 dB).
- ATB Auto Low absolute maximum: **+15.0 dB** (was +10.0 dB).
- ATB Auto High absolute maximum: **+15.0 dB** (was +10.0 dB).
- ATB analysis, demand logic, history, attack/release behavior, and boost-only policy are unchanged.
- SRP5, `preset_version 10`, `.srpbackup`, built-in preset parameter values, Reverb, Width, Ambience, Auto Headroom, and legacy compatibility are unchanged.

## What's new in v0.8.1

v0.8.1 updates user-facing guidance without changing audio processing.

- Help / Glossary / Important Notes clarify the recommended downstream R128 setup.
- **Natural -18 / ナチュラル -18** is documented as the recommended R128 starting point.
- The four standard R128 normalization presets are distinguished from the three additional mastering presets.
- QUICK_START.md and README_FIRST.txt are refreshed for Reverb, 16 built-in presets, Preset Manager, SRP5, and `preset_version 10`.
- No DSP algorithm, Reverb tuning, built-in preset value, persistence format, or legacy compatibility change.

## What's new in v0.8.0

v0.8.0 adds a dedicated **Reverb** stage while keeping the existing **Ambience** stage as short early reflections.

- New **Reverb** control: 0–100
- Natural Reverb decay through silent passages
- Track-end Reverb tail rendering for cut-off endings
- Existing Ambience remains the early-reflection / room-impression stage
- Four new venue-oriented built-in presets:
  - **Adaptive Hall** — Width 60 / Ambience 55 / Reverb 50
  - **Adaptive Arena** — Width 72 / Ambience 65 / Reverb 68
  - **Adaptive Dome** — Width 85 / Ambience 75 / Reverb 85
  - **Adaptive Open Air** — Width 75 / Ambience 20 / Reverb 10
- Built-in presets increased from 12 to **16**
- User-preset format updated to **SRP5**
- foobar2000 DSP preset format updated to **preset_version 10**
- SRP1–SRP4, DSP preset versions 1–9, and older `.srpbackup` files remain readable
- Older presets load with **Reverb = 0** to preserve their previous sound

See [RELEASE_NOTES_v0.8.2.md](RELEASE_NOTES_v0.8.2.md) for the formal v0.8.2 release notes and [CHANGELOG.md](CHANGELOG.md) for full history.

## Main features

- **Depth** — low-frequency body enhancement
- **Clarity** — high-frequency clarity enhancement
- **Adaptive Tone Balance (ATB)** — source-dependent boost-only Low/High correction
- **Width** — Mid/Side stereo widening with low-frequency protection
- **Ambience** — short early reflections around 11 ms and 19 ms
- **Reverb** — independent late-reverberation / decay stage
- **Master Strength** — scales the overall enhancement amount
- **Output Gain** — output-level adjustment
- **Auto Headroom Protection** — lightweight output protection
- **Level-Matched Bypass** — fairer processed/original comparison
- **A/B comparison**
- **Preset Manager**
- Up to 20 user presets
- `.srpbackup` backup / restore
- Automatic (Windows) / Japanese / English UI
- foobar2000 Light / Dark mode support

## Ambience and Reverb

Ambience and Reverb have different roles.

```text
Width     = stereo spread
Ambience  = early reflections / immediate room impression
Reverb    = late reflections / decay / tail
```

The existing Ambience stage is unchanged from earlier versions.

With **Reverb = 0**, the Reverb processor is effectively disabled and the sound remains compatible with v0.7.0-era behavior.

The Reverb tail is reset at track boundaries and playback discontinuities so that the previous track's decay does not leak unnaturally into the next track.

## Built-in presets

| # | English | Japanese | Depth | Clarity | Width | Ambience | Reverb | Crossfeed | ATB |
|---:|---|---|---:|---:|---:|---:|---:|---:|---|
| 1 | Standard | 標準 | 55 | 45 | 50 | 40 | 0 | 0 | Off |
| 2 | Fixed Bass Boost | 固定低域強化 | 90 | 30 | 30 | 25 | 0 | 0 | Off |
| 3 | Vocal Focus | ボーカル重視 | 35 | 90 | 25 | 25 | 0 | 0 | Off |
| 4 | Wide | ワイド | 40 | 45 | 90 | 30 | 0 | 0 | Off |
| 5 | Live | ライブ | 55 | 50 | 70 | 80 | 0 | 0 | Off |
| 6 | Headphones | ヘッドホン | 45 | 50 | 65 | 40 | 0 | 0 | Off |
| 7 | Extreme Bass | 超低域強化 | 100 | 35 | 30 | 20 | 0 | 0 | Off |
| 8 | Extreme Clarity | 超明瞭 | 30 | 100 | 25 | 20 | 0 | 0 | Off |
| 9 | Extreme Wide | 超ワイド | 30 | 40 | 100 | 25 | 0 | 0 | Off |
| 10 | Large Hall | 大ホール | 45 | 45 | 75 | 100 | 0 | 0 | Off |
| 11 | Full Boost | フルブースト | 100 | 100 | 100 | 100 | 0 | 0 | Off |
| 12 | Adaptive Standard | 適応型標準 | 100 | 100 | 50 | 40 | 0 | 0 | On |
| 13 | Adaptive Bass Emphasis | 適応型低域強調 | 100 | 65 | 50 | 40 | 0 | 0 | On |
| 14 | Adaptive Treble Emphasis | 適応型高域強調 | 65 | 100 | 50 | 40 | 0 | 0 | On |
| 15 | Adaptive Hall | 適応型ホール | 100 | 100 | 60 | 55 | 50 | 0 | On |
| 16 | Adaptive Arena | 適応型アリーナ | 100 | 100 | 72 | 65 | 68 | 0 | On |
| 17 | Adaptive Dome | 適応型ドーム | 100 | 100 | 85 | 75 | 85 | 0 | On |
| 18 | Adaptive Open Air | 適応型野外 | 100 | 100 | 75 | 20 | 10 | 0 | On |
| 19 | Adaptive Headphone Natural Imaging | 適応型ヘッドホン自然定位 | 100 | 100 | 0 | 20 | 0 | 50 | On |
| 20 | Adaptive Bass Boost | ベースブースト | 100 | 0 | 0 | 0 | 0 | 0 | On |
| 21 | Adaptive Treble Boost | トレブルブースト | 0 | 100 | 0 | 0 | 0 | 0 | On |
| 22 | Adaptive Bass & Treble Boost | ベース＆トレブルブースト | 100 | 100 | 0 | 0 | 0 | 0 | On |

All built-in presets use Master Strength 100%, Output Gain 0.0 dB, Auto Headroom On, Level-Matched Bypass On, and Sonic Refiner Enabled.

The three new tone-focused adaptive presets keep Width, Ambience, Reverb, and Crossfeed at 0. The global Adaptive Tone Balance Bass / Treble additive amounts are separate settings and are not stored in presets.

`Custom / カスタム` is a UI state, not a 23rd built-in preset.

## Adaptive Tone Balance

ATB is **Off by default**.

When ATB is Off, Depth and Clarity use the fixed processing behavior.

When ATB is On:

- Depth becomes the maximum permission for **Auto Low**
- Clarity becomes the maximum permission for **Auto High**
- 100% means the automatic correction may use the full allowed range when needed; it does not mean a constant +15 dB boost
- Auto Low / Auto High are boost-only; ATB does not perform automatic cuts
- Absolute maximum automatic correction is +15 dB for Auto Low and +15 dB for Auto High

Runtime analysis values are not stored in presets.

## Preset Manager

The Preset Manager provides:

- Search
- Read-only preset preview
- Current-setting match marker `●`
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
- Automatic (Windows) / Japanese / English and Light / Dark mode support

User presets are saved immediately when they are created, renamed, deleted, reordered, updated, backed up, or restored.

Applying a preset changes the current DSP settings. If the parent Sonic Refiner settings dialog is later cancelled, the DSP settings return to the state that existed when the parent dialog was opened.

## Processing order

```text
Depth / Clarity / ATB
→ Width
→ Ambience
→ Reverb
→ Level-Matched Bypass
→ Output Gain
→ Auto Headroom
→ Output
```

## Recommended DSP order

```text
Sonic Refiner
→ R128 Real-time Loudness Normalizer
→ Output
```

Sonic Refiner handles tone and soundstage. The downstream **R128 Real-time Loudness Normalizer** handles final loudness, LUFS, True Peak management, and limiting.

### Recommended R128 preset

For normal music listening, the recommended starting point is:

```text
Sonic Refiner
→ R128 Real-time Loudness Normalizer: Natural -18
→ Output
```

As of 2026-10-03, R128 Real-time Loudness Normalizer v1.11.0 has seven built-in presets.

#### Standard normalization

- **Natural -18** — recommended starting point
- **Power Boost -14** — higher loudness
- **Relaxed -23** — lower loudness / long listening
- **Night Safe -22** — night / low-volume listening

These four are the preferred choices when transparent loudness matching is the priority.

#### Additional mastering processing

- **Modern Boost -9** — compression + soft clipping + True Peak limiting
- **1-Band Adaptive -10** — automatically adjusts Modern Processing strength from loudness / LRA
- **3-Band Adaptive -10** — controls low / mid / high bands independently; approximate crossover boundaries are 160 Hz and 4 kHz

The three additional mastering presets also affect tone and dynamics. When the goal is to preserve Sonic Refiner's tone, soundstage, and Reverb as transparently as possible, start with one of the four standard R128 presets, especially **Natural -18**.

In particular, **3-Band Adaptive** may overlap with Sonic Refiner's Depth / Clarity / ATB role because it processes low, mid, and high bands independently.

## Installation

1. Install `foo_sonic_refiner_v1.3.0.fb2k-component` generated from this formal source.
2. Open the component package and follow the foobar2000 installation prompt.
3. Restart foobar2000.
4. Add **Sonic Refiner** to the active DSP chain in DSP Manager.
5. If using R128 Real-time Loudness Normalizer, place it **after** Sonic Refiner.

## Basic operation

A simple starting setup is:

1. Load **Adaptive Standard** for automatic tonal correction, or **Standard** for fixed adjustment.
2. Adjust Width and Ambience as needed.
3. Add Reverb only when a longer decay is desired.
4. For venue-style sound, try Adaptive Hall / Arena / Dome / Open Air.
5. Keep Auto Headroom enabled unless there is a specific reason to disable it.
6. If using R128 Real-time Loudness Normalizer, start with **Natural -18** downstream.
7. Save your preferred Sonic Refiner settings as a user preset.

## Compatibility

- Windows x64
- foobar2000 2.x
- Visual Studio 2022 for source builds
- foobar2000 SDK 2025-03-07
- C++17
- v1.7.2 DSP write format: **preset_version 13** (two independent additive-boost flags)
- v1.7.2 user-preset write format: **SRP8**
- Reads SRP1 / SRP2 / SRP3 / SRP4 / SRP5 / SRP6 / SRP7 / SRP8
- Reads DSP preset versions 1–13
- DSP versions 1–11 and SRP1–SRP6 default both additive permissions to OFF
- v1.7.1 DSP v12 / SRP7 shared marker is migrated per band; exact old built-ins restore Depth 100 / Clarity 100
- Older presets without Reverb load with **Reverb = 0**; without Crossfeed, **Crossfeed = 0 (OFF)**
- Older `.srpbackup` files remain restorable
- `.srpbackup` outer header remains `SONIC_REFINER_PRESET_BACKUP_V1`

## License

MIT License  
Copyright (c) 2026 Maximum

---

# 日本語

## v1.7.2 の変更

- ベースブーストではAuto Low／Auto Highの両方を有効にし、追加Bassだけを適用。
- トレブルブーストでもAuto Low／Auto Highの両方を有効にし、追加Trebleだけを適用。
- ベース＆トレブルブーストでは両方の自動補正と両方の追加ブーストを有効化。
- 専用3プリセットのDepth／Clarityを両方100にし、追加ブーストの許可フラグだけを独立化。
- DSP preset version 13／任意プリセット形式SRP8で保存。旧DSP v1～13／SRP1～SRP8も読み込み可能。
- v1.7.1の共通フラグを帯域別に移行。旧内蔵プリセットの完全一致データは両方の自動補正を復元し、追加ブーストの範囲は元の意図を維持。
- A/B比較、任意プリセット、`.srpbackup`の保存・復元に対応。外側ヘッダーは従来どおり。
- 共通ブースト量、適応型解析、補正目標、Master Strength、合計+15.0 dB上限、ゲイン変化速度、その他のDSP処理は意図的に変更しません。
- v1.7.2-dev.1の実装はソーステスト、パッケージ整合性検査、専用3プリセットのfoobar2000実機再生確認を完了。正式版のバージョン表記での最終ビルドが残っています。

## v1.7.1 の変更

- 共通の低域／高域ブーストを「Adaptive Bass Boost」「Adaptive Treble Boost」「Adaptive Bass & Treble Boost」の3種類だけに適用するよう変更。
- Adaptive Standard、Adaptive Bass Emphasis、Adaptive Treble Emphasis、Adaptive Hall、Adaptive Arena、Adaptive Dome、Adaptive Open Air、Adaptive Headphone Natural Imagingは、従来の自動補正のみとし、共通の追加ブーストは適用しません。
- プリセットごとの適用可否をDSP preset version 12／任意プリセット形式SRP7へ保存し、A/B比較と`.srpbackup`のバックアップ／復元にも対応。
- DSP preset version 1～11、SRP1～SRP6は引き続き読み込み可能。旧形式では新しい追加ブースト許可フラグをOFFとして読み込みます。
- v1.7.1-dev.1で検証済みのプリセット適用範囲修正を正式化。既存の適応型解析、補正目標、ゲイン変化速度、その他のDSP処理は変更していません。

## v1.7.0 の追加・変更

- 適応型音色補正の低域・高域へ、独立した共通上乗せ量を追加（0.0～+6.0 dB、0.1 dB刻み、初期値+2.0 dB）。
- 適応型音色補正がONで、該当帯域のDepth / Clarityが有効な間は、解析上の補正が不要でも設定量を常時上乗せ。Depth / Clarityが0の帯域は無効のまま。合計は最大+15.0 dB。
- 上乗せ量はプリセットと独立して保存され、プリセット切替やfoobar2000再起動後も保持されます。
- ベースブースト／トレブルブースト／ベース＆トレブルブーストの適応型プリセットを追加し、既存の通常型は「固定低域強化」に改名。
- 通常プリセットと固定低域強化には共通ブーストを適用しません。
- 既存19種類の値・順序を維持し、新規3種類を末尾に追加（合計22種類）。DSP preset version 11、SRP6、旧形式の読み込み、`.srpbackup`互換性を維持。

## v1.6.0 の追加・変更

- Auto Low / Auto Highは0 dBから開始し、不足が確認された有効な1秒分析ごとに最大+4.0 dBずつ補正目標を加算します。
- 6有効窓の安定判定後は、低域・高域それぞれ直近3回分の補正候補値の中央値を使用します。
- 不足率0.40未満が有効な1秒分析で2回連続するまで補正目標を0 dBへ解除せず、0.40～0.70では現在の目標を保持します。
- 実際の補正上昇8.0 dB/秒、下降1.0 dB/秒を維持します。
- 設定画面のタイトルを `Sonic Refiner - 1.6.0`、プリセットマネージャーを `Sonic Refiner - Preset Manager - 1.6.0` に統一。
- 内蔵プリセット19種類、DSP preset version 11、SRP6、旧形式の読み込み、`.srpbackup`互換性を維持。周波数帯や無関係なDSP機能は変更していません。

## v1.5.0 の追加・変更

- 曲の再生開始と同時にATB解析を開始し、最初の有効な1秒分析ウィンドウから補正を開始できる動作を維持します。
- 有効な分析ウィンドウが6回分そろうまでは、Auto Lowの暫定補正目標を最大+3.0 dBに制限します。
- 6回分の分析がそろった後は、従来の不足率・安定判定により、算出されたAuto Low補正目標（最大+15.0 dB）を許可するか判断します。
- Auto Highの開始時動作は変更しません。
- 補正上昇速度8.0 dB/秒、下降速度1.0 dB/秒を維持します。
- 分析式、通常の履歴・安定判定、Master Strength、入力信号ゲート、リセット処理、DSPアルゴリズム、プリセット、保存形式は変更しません。
- dev.2で実機確認した動作を正式化しています。

## v1.5.0-dev.1 開発版の変更

- 曲の再生開始と同時にATB解析を開始します。
- 最初の有効な1秒分析ウィンドウから初期補正目標を設定します。
- 開始後1.5秒の待機と、開始後10秒間の補正上限+1.5 dBを撤廃します。
- 補正量の上昇速度を0.5 dB/秒から8.0 dB/秒へ変更。下降速度は1.0 dB/秒のままです。
- 通常の6ウィンドウ安定判定、その他のATB/DSP処理、プリセット互換性は維持します。
- 開発版です。Windowsビルドと実機テストはこれからです。

## v1.4.0 の追加内容

- 19種類の内蔵プリセットを [通常] / [適応型] に分類表示（英語UIでは [NORMAL] / [ADAPTIVE]）。
- 既存プリセットの名称・順番・値・選択対応を維持し、ドロップダウン表示幅を拡大。
- UIのみの変更で、DSP処理と保存形式は変更しません。

## v1.3.0 の追加内容

- ヘッドホン用のCrossfeed（0～100、初期0＝OFF）を追加しました。
- 19番目の内蔵プリセット「適応型ヘッドホン自然定位」を追加。Crossfeed 50、Depth/Clarity 100/100、Width 0、Ambience 20、Reverb 0、ATB ONです。
- 既存18個のプリセット値を変更せず、CrossfeedはOFFです。
- 新規保存形式はDSP version 11／SRP6。旧形式を読み込むとCrossfeed 0になります。
- 旧v1.2.1へ戻す場合に備えて、更新前のfoobar2000設定と旧.srpbackupを保管してください。
- Crossfeedは頭外・前方定位を保証するものではありません。

## v1.2.0 の追加内容

- **適応型低域強調 / Adaptive Bass Emphasis** を追加：Depth 100 / Clarity 65 / Width 50 / Ambience 40 / Reverb 0。
- **適応型高域強調 / Adaptive Treble Emphasis** を追加：Depth 65 / Clarity 100 / Width 50 / Ambience 40 / Reverb 0。
- 両方とも Master Strength 100、Output Gain 0.0 dB、Auto Headroom ON、Level-Matched Bypass ON、Sonic Refiner ON、ATB ON。
- 内蔵プリセット数は16個から18個になります。
- ATBの解析・判定・履歴・時間変化ロジック、およびDSPアルゴリズムは変更しません。

**Sonic Refiner** は、foobar2000 2.x（Windows x64）向けのリアルタイム音色・音場補正DSPです。

> 正式安定版：**v1.7.1** — 共通のAdaptive Tone Balance Bass／Treble上乗せ量を、専用のAdaptive Boostプリセット3種類だけに適用するよう修正した版です。

> v0.8.4では自動ヘッドルーム保護を改善し、一瞬のピークで全体音量を急減衰させず、持続的な高ピークだけを平滑化して保護します。

> 推奨する後段ラウドネス処理：**R128 Real-time Loudness Normalizer**

## v1.1.0

- 補正モニター右クリックに **「foobar2000と一緒に最小化」** を追加。
- **初期値はオン**。従来どおりfoobar2000本体を最小化するとモニターも画面から消えます。
- オフにするとfoobar2000本体を最小化してもモニターは画面に残ります。
- 設定は再起動後も保存し、「常に手前に表示」とは独立して動作します。
- 内蔵Monitorガイドと`MONITOR_GUIDE.md`も更新。
- UI／ウィンドウ動作だけの変更で、DSP音声処理・プリセット・互換形式は変更しません。

## v1.0.1

v1.0.1は、一時停止中のProcessing Monitor表示をR128側と揃えたメンテナンス版です。

- 一時停止中は4項目をすべて「—」表示。
- 4本のメーターバーも空表示。
- 再生再開後は次回更新からライブ値へ復帰。
- DSP音声処理、ATB履歴、Auto Headroom内部状態、Reverb状態は一時停止でリセットしません。

## v1.0.0

v1.0.0は、Sonic Refinerの**最初の正式安定版**です。v0.9.2／v1.0.0-dev.1で検証済みの機能・互換性・文書・パッケージ仕様を1.0の安定基準として正式化します。新しいDSPアルゴリズムは追加しません。

- 検証済みDSP／UI動作をv1.0の安定仕様として確定。
- Depth / Clarity、ATB、Width、Ambience、Reverb、Auto Headroom、Level-Matched Bypass、A/B、Preset Manager、Processing Monitorの動作は変更なし。
- 16内蔵プリセット値は変更なし。
- SRP5、`preset_version 10`、`.srpbackup`、SRP1～4読込、DSP preset version 1～9読込など旧形式互換を維持。
- 自動（Windows）／日本語／Englishの表示言語仕様を維持。
- 推奨DSP順 **Sonic Refiner → R128 Real-time Loudness Normalizer → Output** を維持。
- 内蔵Help／Glossary／Important Notesをv1.0の正式基準用語として確定。
- v1.0.0-dev.1で広範囲の実機回帰確認を完了。

## v0.9.2

v0.9.2は、**v1.0前の仕上げ・回帰確認版**です。実機検証済みのDSPや互換性を維持したまま、古い表示・文書表記を現在仕様へ揃えました。

- 固定モードのDepth / Clarity説明に残っていた旧表記を整理し、どちらも100%時の最大 **+15.0 dB** と明記。
- Englishの適応型Depth説明に残っていた旧用語 **Auto Bass** を **Auto Low** へ統一。
- README / COMPONENT_READMEのインストール例をv0.9.2パッケージへ更新。
- v0.8.2の変更履歴として正しい「旧+16.0 dB / +14.0 dB」表記は履歴として維持。
- 通常再生、補正モニター、表示言語、Preset Manager、A/B、Backup / Restore、Reverb tail、会場プリセット、Auto Headroom、再起動保持、ショートカット、ウィンドウ記憶、Dark表示まで広範囲に回帰確認。
- DSPアルゴリズム、係数、Auto Headroom定数、ATB、Reverb調整、16内蔵プリセット値、SRP5、`preset_version 10`、`.srpbackup`、Monitor geometry / telemetry、表示言語、旧形式互換はv0.9.1から変更しません。

## v0.9.1

v0.9.1では、v0.9.0で搭載した補正モニターに **「モニターの見方...」** を追加します。 右クリックメニュー順もR128と揃え、**「常に手前に表示」→ 区切り線 →「モニターの見方...」** とします。

- 補正モニターを右クリックして **「モニターの見方...」** を選択。
- English表示では **How to read the monitor...**。
- 低域補正、高域補正、Auto Headroom、Level Matchの意味を説明。
- バー範囲、動作中／解析中／待機中／一時停止中／無効の意味を説明。
- Sonic Refiner → R128 → 出力の推奨順序も説明。
- GitHub／ソース向けに `MONITOR_GUIDE.md` を追加。
- 常に手前、位置・開閉状態保存、起動時再表示は変更なし。
- DSPアルゴリズム、Auto Headroom定数、ATB、16内蔵プリセット値、SRP5、`preset_version 10`、`.srpbackup`、Reverb、A/B、旧形式互換は正式v0.9.0から変更しません。

## v0.9.0

正式v0.9.0では、通常の設定画面とは独立した小型の **Sonic Refiner 補正モニター** を搭載しました。

- Playbackメニューから表示。
- 低域補正／高域補正／自動ヘッドルーム／レベル一致をリアルタイム表示。
- 約100 ms間隔で更新。
- 動作中／解析中／待機中／一時停止中／無効を表示。
- 開閉状態、位置、常に手前に表示を保存。
- 自動（Windows）／日本語／Englishとlight/darkへ追従。
- Monitorは表示専用で、DSP音声処理や保存形式を変更しません。

## v0.8.4の変更点

v0.8.4では、特に静かな曲やバラードを適応型標準／ATBで聴いた際に起きた「音量が微妙にガクッと下がる」現象を改善するため、**自動ヘッドルーム保護**を見直しました。

- 瞬間的なブロックピークで即座に全体ゲインを下げる方式を廃止
- 2段階の平滑化ピーク検出で短いトランジェントを見送り、持続的な高ピークを検出
- 約-0.2 dBFSの保護基準付近を継続的に超えたときだけ穏やかに減衰
- 保護ゲインの低下／復帰を滑らかにし、急な音量変化を抑制
- True Peakリミッターではなく、最終True Peak管理は従来どおり後段R128が担当
- ATB解析・判定、レベルマッチ・バイパス、Reverb、内蔵プリセット値、SRP5、`preset_version 10`、`.srpbackup`、表示言語、旧形式互換は変更なし

## v0.8.3の変更点

v0.8.3では、R128 Real-time Loudness Normalizerと表示言語の動作を統一します。

- 言語選択へ **自動（Windows）** を追加
- 自動時はWindows UI言語が日本語なら日本語、それ以外はEnglishを使用
- 手動の **日本語**／**English** は引き続き選択でき、自動より優先
- 新規・初期状態は自動。既存の手動`ja`／`en`設定は維持
- 言語設定はDSPプリセットとは別に保存
- 設定画面、Preset Manager、Help、用語集、メッセージ、Playbackメニュー表示へ反映
- DSP処理、内蔵プリセット値、SRP5、`preset_version 10`、`.srpbackup`、Reverb、ATB、旧形式互換は変更なし

## v0.8.2の主な変更

v0.8.2では、実機検証済みのv0.8.2-dev.1を正式版化し、固定音色補正と適応型音色補正（ATB）の最大ゲイン上限を統一しました。

- 固定Depth 100%：最大 **+15.0 dB**（従来+16.0 dB）。
- 固定Clarity 100%：最大 **+15.0 dB**（従来+14.0 dB）。
- ATB Auto Low絶対上限：**+15.0 dB**（従来+10.0 dB）。
- ATB Auto High絶対上限：**+15.0 dB**（従来+10.0 dB）。
- ATBの解析・判定・履歴・増減速度・boost-only方針は変更しません。
- SRP5、`preset_version 10`、`.srpbackup`、内蔵プリセット設定値、Reverb、Width、Ambience、Auto Headroom、旧形式互換は変更しません。

## v0.8.1の主な変更

v0.8.1は、音声処理を変更せず、ユーザー向け説明を現行仕様へ整備した更新です。

- Help／用語集／注意事項で、後段R128の基本推奨として **「ナチュラル -18」** を明記
- R128の標準ノーマライズ4種と追加マスタリング3種の違いを明確化
- QUICK_START.md／README_FIRST.txtをReverb、16内蔵プリセット、Preset Manager、SRP5、`preset_version 10`の現行仕様へ更新
- DSPアルゴリズム、Reverb調整値、内蔵プリセット値、保存形式、旧形式互換はv0.8.0から変更なし

## v0.8.0の主な追加・変更

v0.8.0では、従来の **Ambience** を短い初期反射として維持したまま、その後段に独立した **Reverb** を追加しました。

- 新しい **Reverb** コントロール：0～100
- 曲中の無音でも自然に減衰する残響
- カットアウト気味の曲末にも残響テールを追加出力
- Ambienceは従来どおり初期反射・空間感を担当
- 会場向けプリセット4種を追加
  - **適応型ホール** — Width 60 / Ambience 55 / Reverb 50
  - **適応型アリーナ** — Width 72 / Ambience 65 / Reverb 68
  - **適応型ドーム** — Width 85 / Ambience 75 / Reverb 85
  - **適応型野外** — Width 75 / Ambience 20 / Reverb 10
- 内蔵プリセットを12種類から **16種類**へ拡張
- 任意プリセット形式を **SRP5** へ更新
- foobar2000 DSP preset形式を **preset_version 10** へ更新
- SRP1～SRP4、DSP preset version 1～9、旧`.srpbackup`を引き続き読込可能
- 旧プリセットは **Reverb = 0** として読み込み、従来の音を維持

正式なv0.8.2の変更内容は [RELEASE_NOTES_v0.8.2.md](RELEASE_NOTES_v0.8.2.md)、全履歴は [CHANGELOG.md](CHANGELOG.md) を参照してください。

## 主な機能

- **Depth** — 低域の厚み
- **Clarity** — 高域の明瞭感
- **Adaptive Tone Balance（ATB）** — 音源に応じたboost-onlyの低域／高域自動補正
- **Width** — 低域保護付きMid/Sideステレオ拡張
- **Ambience** — 約11 ms / 19 msの短い初期反射
- **Reverb** — 独立した後期残響・余韻・テール
- **Master Strength** — 全体の補正量
- **Output Gain**
- **Auto Headroom Protection**
- **Level-Matched Bypass**
- **A/B比較**
- **Preset Manager**
- 任意プリセット最大20件
- `.srpbackup`によるバックアップ／復元
- 日本語／英語UI
- foobar2000 Light／Darkモード対応

## AmbienceとReverb

AmbienceとReverbは役割が異なります。

```text
Width     = 左右方向の広がり
Ambience  = 初期反射・すぐ近くの空間感
Reverb    = 後期残響・余韻・テール
```

従来のAmbience処理自体は変更していません。

**Reverb = 0** ではReverb処理が実質OFFとなり、v0.7.0までの音を維持します。

曲末やシーク／停止などでは残響状態を適切にリセットし、前の曲の余韻が次の曲へ不自然に持ち越されないようにしています。

## 内蔵プリセット

内蔵プリセットは現在22種類です。v1.4.0では元の19種類を [通常] / [適応型] に分類表示し、v1.7.0でトーン補正に特化した適応型プリセット3種類を末尾に追加しています。

新しい会場プリセットは：

- **適応型ホール** — Width 60 / Ambience 55 / Reverb 50
- **適応型アリーナ** — Width 72 / Ambience 65 / Reverb 68
- **適応型ドーム** — Width 85 / Ambience 75 / Reverb 85
- **適応型野外** — Width 75 / Ambience 20 / Reverb 10

`カスタム / Custom` はUI上の状態表示であり、23番目の内蔵プリセットではありません。

## Adaptive Tone Balance（ATB）

ATBの初期状態は **OFF** です。

ATB OFFでは、Depth / Clarityは従来の固定補正として動作します。

ATB ONでは：

- Depthは **Auto Lowの自動補正上限**
- Clarityは **Auto Highの自動補正上限**
- 100%は「必要な場合に最大許容量まで使える」という意味で、常時+15 dBではありません
- Auto Low / Auto Highはboost-onlyで、自動カットは行いません
- 自動補正の絶対上限はAuto Low / Auto Highそれぞれ+15 dB

解析履歴や現在のAuto Low / Auto High値はプリセットへ保存しません。

## Preset Manager

Preset Managerでは次を利用できます。

- Search
- 読み取り専用プレビュー
- 現在設定との一致表示 `●`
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

任意プリセットの作成・名前変更・削除・並び替え・更新・バックアップ／復元などの管理操作は即時保存されます。

Applyで現在のDSP設定を変更した後、親のSonic Refiner設定画面でCancelした場合は、親画面を開いた時点のDSP設定へ戻ります。

## Sonic Refiner内の処理順序

```text
Depth / Clarity / ATB
→ Width
→ Ambience
→ Reverb
→ Level-Matched Bypass
→ Output Gain
→ Auto Headroom
→ Output
```

## 推奨DSP順序

```text
Sonic Refiner
→ R128 Real-time Loudness Normalizer
→ Output
```

Sonic Refinerは音色・音場を担当し、後段の **R128 Real-time Loudness Normalizer** が最終ラウドネス、LUFS、True Peak管理、リミッター系を担当します。

### R128側の基本推奨

通常の音楽鑑賞では、まず：

```text
Sonic Refiner
→ R128 Real-time Loudness Normalizer「ナチュラル -18」
→ Output
```

を基本推奨とします。

2026-10-03時点のR128 Real-time Loudness Normalizer v1.11.0には7つの内蔵プリセットがあります。

#### 標準ノーマライズ

- **ナチュラル -18** — 基本推奨
- **パワーブースト -14** — より高いラウドネス感
- **リラックス -23** — 控えめな音量・長時間再生
- **ナイトセーフ -22** — 夜間・小音量再生

Sonic Refinerで作った音色・音場・Reverbをなるべくそのまま生かしながら音量を整えたい場合は、まずこの標準4種類から選びます。

#### 追加マスタリング処理

- **モダンブースト -9** — コンプレッション＋ソフトクリッピング＋True Peakリミッター
- **1バンド・アダプティブ -10** — loudness / LRAからModern Processingの強度を自動調整
- **3バンド・アダプティブ -10** — low / mid / highを独立制御。crossoverの目安は約160 Hz / 4 kHz

この3種類は音量だけでなく音色・ダイナミクスにも影響します。Sonic Refinerの音作りをできるだけそのまま残したい場合は、必要なときだけ使用してください。

特に **3バンド・アダプティブ** はlow / mid / highを独立制御するため、Sonic RefinerのDepth / Clarity / ATBとの役割重複に注意してください。

## インストール

1. この正式ソースから生成した `foo_sonic_refiner_v1.6.0.fb2k-component` をインストールします。
2. ファイルを開き、foobar2000の確認画面に従ってインストールします。
3. foobar2000を再起動します。
4. DSP Managerで **Sonic Refiner** を使用中のDSPへ追加します。
5. R128 Real-time Loudness Normalizerを併用する場合は、Sonic Refinerの**後段**へ配置します。

## 基本的な使い方

最初の設定例：

1. 自動音色補正を使う場合は **適応型標準**、固定補正から始める場合は **標準** を読み込みます。
2. Width / Ambienceを好みに合わせて調整します。
3. 長い余韻が必要な場合だけReverbを加えます。
4. 会場風の音場は適応型ホール／アリーナ／ドーム／野外を試します。
5. 特別な理由がなければAuto HeadroomをONのまま使用します。
6. R128 Real-time Loudness Normalizerを併用する場合は、まず **ナチュラル -18** を後段に設定します。
7. 好みのSonic Refiner設定は任意プリセットとして保存します。

## 互換性

- Windows x64
- foobar2000 2.x
- ソースビルド：Visual Studio 2022
- foobar2000 SDK 2025-03-07
- C++17
- v1.7.2のDSP書込形式：**preset_version 13**（低域・高域の許可フラグを個別保存）
- v1.7.2の任意プリセット書込形式：**SRP8**
- SRP1～SRP8を読込可能
- DSP preset version 1～13を読込可能
- DSP v1～11／SRP1～SRP6は低域・高域の追加許可を両方OFFとして読み込み
- v1.7.1のDSP v12／SRP7共通フラグは帯域別に移行。旧内蔵プリセット完全一致データはDepth／Clarityを両方100に復元
- 旧形式でReverb項目がない場合は **Reverb = 0**、Crossfeed項目がない場合は **Crossfeed = 0（OFF）**
- 旧`.srpbackup`も復元可能
- `.srpbackup`外側ヘッダーは `SONIC_REFINER_PRESET_BACKUP_V1` のまま

## ライセンス

MIT License  
Copyright (c) 2026 Maximum

