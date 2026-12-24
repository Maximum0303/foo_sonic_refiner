# Sonic Refiner — Source of Truth / Development Handoff

Date: 2026-12-24  
Project: `foo_sonic_refiner`  
Previous formal release: **v1.7.0**  
Formal version: **v1.7.1**  
Status: **Windows Release / x64 component built and verified; reissued component installed with Components, Settings, and Preset Manager confirmed as v1.7.1. The three dedicated Adaptive Boost user presets passed save / restart / reload and SRP7 backup / restore validation. All planned v1.7.1 functional and compatibility checks passed, including SRP6/SRP7 backup compatibility, DSP preset v11, A/B preset-scope switching, and fixed/non-adaptive preset isolation. The remaining work is public repository/release preparation.**

## Purpose

Correct the v1.7.0 behavior where the global Adaptive Tone Balance Bass / Treble additive amounts were applied to every adaptive preset. The global values remain independent settings, but only the three dedicated Adaptive Boost presets are allowed to use them.

## Required behavior

Global additive boosts are enabled only for:

- Adaptive Bass Boost
- Adaptive Treble Boost
- Adaptive Bass & Treble Boost

All other adaptive presets retain their existing Auto Low / Auto High automatic correction, without the extra global additive amounts:

- Adaptive Standard
- Adaptive Bass Emphasis
- Adaptive Treble Emphasis
- Adaptive Hall
- Adaptive Arena
- Adaptive Dome
- Adaptive Open Air
- Adaptive Headphone Natural Imaging

Fixed / non-adaptive presets remain unaffected. A zero Depth / Clarity band remains disabled. The global Bass / Treble amount settings and their independent persistence are unchanged.

## Implementation

- Add `settings::adaptive_boost_preset`, default OFF.
- Set the marker ON only in the three dedicated Adaptive Boost built-in presets.
- Gate both global Bass and Treble additive amounts with the marker before calling the existing adaptive gain helper.
- Keep the existing adaptive analysis, normal correction target, Depth / Clarity limits, +15.0 dB combined ceiling, Master Strength, and gain movement unchanged.
- Preserve the marker through A/B comparison and built-in preset matching.
- Preserve the marker in user presets and `.srpbackup` backup / restore.
- Update the Settings description so it states that the additive amounts are applied only with an Adaptive Boost preset selected.

## Persistence and compatibility

### foobar2000 DSP preset

- `preset_version` is 12.
- The `adaptive_boost_preset` boolean is appended after the existing v11 Crossfeed field.
- DSP preset versions 1–11 remain readable; versions 1–11 default the new marker to OFF.

### User presets / `.srpbackup`

- User-preset data is written as `SRP7`, appending the opt-in boolean after the existing SRP6 Crossfeed field.
- SRP1–SRP6 remain readable and default the new marker to OFF.
- The `.srpbackup` outer header remains `SONIC_REFINER_PRESET_BACKUP_V1`.
- Older SRP6 user presets cannot identify whether they were originally saved from one of the dedicated Adaptive Boost presets. They therefore load safely with the additive-boost marker OFF. To retain the new behavior in such a user preset, load the corresponding Adaptive Boost built-in preset in this version and save/update the user preset again.

## Validation completed

- Focused C++17 tests passed with `-Wall -Wextra -Werror -pedantic`:
  - `adaptive_boost_gain_test.cpp`
  - `adaptive_target_stability_test.cpp`
  - `atb_startup_accumulation_test.cpp`
- User built v1.7.1-dev.1 on Windows Release / x64.
- The uploaded component SHA-256 was independently checked and matched the user's `dist\SHA256SUMS.txt` value: `478250b4f7cd227661dfa66db25d732e7fe13004136fe77a32bd6434dd7c0b6d`.
- User installed v1.7.1-dev.1; foobar2000 Components reported the expected version.
- User confirmed the requested preset-scope playback tests completed successfully.

## Formal package verification

- User completed the Windows Release / x64 build for formal version `1.7.1`.
- The original uploaded component package hash was independently verified as `0ea20c75f6365ec32e4e03a5c363981d23a3c57e2da43b5f1e63a941164551e1`.
- The packaged `readme.txt` was updated to remove stale release-candidate wording. The built `foo_sonic_refiner.dll` was retained byte-for-byte unchanged.
- Reissued formal component: `foo_sonic_refiner_v1.7.1.fb2k-component`.
- Reissued component SHA-256: `c462c7b54d2040224e512f54ce924a3fa4549a85e6ee5219bd8b38ef447035dd`.
- The reissued component ZIP integrity check passed.

## Installation and UI identity confirmation

- [x] Reissued formal component installed.
- [x] foobar2000 Components reports `1.7.1`.
- [x] Settings title bar reports `1.7.1`.
- [x] Preset Manager title bar reports `1.7.1`.

## User-preset persistence validation

- [x] Adaptive Bass Boost: saved as a user preset, survived restart, and reloaded successfully.
- [x] Adaptive Treble Boost: saved as a user preset, survived restart, and reloaded successfully.
- [x] Adaptive Bass & Treble Boost: saved as a user preset, survived restart, and reloaded successfully.

## SRP7 backup / restore validation

- [x] Exported and restored an SRP7 `.srpbackup`.
- [x] Confirmed the per-preset opt-in marker was preserved.
- [x] Adaptive Bass Boost, Adaptive Treble Boost, and Adaptive Bass & Treble Boost retained their behavior after restore.

## SRP6 compatibility fixture import

- [x] Imported the generated `Sonic_Refiner_SRP6_Compatibility_Test.srpbackup` successfully.
- [x] The fixture uses the legacy `SONIC_REFINER_PRESET_BACKUP_V1` outer header and SRP6 row format with 13 fields.
- [x] Confirmed the imported preset's new additive-boost opt-in defaults OFF and no unexpected global boost is applied.

## Remaining release steps

1. [x] Restore the saved SRP7 backup and confirm the original user-preset list is back in place.
2. [x] Load an existing DSP preset v11; user confirmed it remains readable and the new opt-in defaults OFF.
3. [x] A/B comparison between an ordinary adaptive preset and an Adaptive Boost preset; user confirmed each preset's boost scope follows the selected preset correctly.
4. [x] Confirm fixed / non-adaptive presets remain unaffected; user confirmed switching from Adaptive Bass Boost to the ordinary Standard/Dome presets does not carry over additive boost.
5. Update the public source repository and publish the `v1.7.1` GitHub release (pending explicit release go-ahead).

The release packaging update changes documentation only. The DLL and DSP implementation remain byte-for-byte identical to the user's verified Windows build.


## SRP7 restoration after SRP6 compatibility test

- [x] Restored the saved SRP7 backup after the SRP6 test.
- [x] User confirmed the original user-preset list was restored.


## DSP preset v11 compatibility

- [x] User confirmed an existing DSP preset v11 loads successfully.
- [x] User confirmed the new Adaptive Boost additive opt-in defaults OFF for the v11 preset.


## A/B preset-scope switching

- [x] Switched between Adaptive Standard and Adaptive Bass Boost.
- [x] User confirmed the additive boost state follows the selected preset correctly: Adaptive Standard does not apply the additional boost, while Adaptive Bass Boost does.


## Fixed / non-adaptive preset isolation

- [x] Switched from Adaptive Bass Boost to ordinary Standard / Dome presets.
- [x] User confirmed no Adaptive Boost additive gain carries over to the ordinary presets.
- [x] Confirmed the ordinary presets retain their own intended sound / processing behavior.
