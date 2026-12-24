# Sonic Refiner v1.7.1 — Testing Checklist

## Change under test

Global Adaptive Tone Balance Bass / Treble additive amounts must be applied only when one of these dedicated presets is selected:

- Adaptive Bass Boost
- Adaptive Treble Boost
- Adaptive Bass & Treble Boost

All other adaptive presets must continue using their normal Auto Low / Auto High correction only. The configured global boost amounts remain saved independently of DSP presets.

## Focused source tests

- [x] `adaptive_boost_gain_test.cpp` — preset gating, zero-target behavior, band disable, limits, ceiling, and Master Strength.
- [x] `adaptive_target_stability_test.cpp`.
- [x] `atb_startup_accumulation_test.cpp`.
- [x] Compiled and run with GCC 14.2 / C++17 / `-Wall -Wextra -Werror -pedantic` in the validation environment.

## User-side v1.7.1-dev.1 validation (completed)

- [x] Windows Release / x64 build completed.
- [x] Component SHA-256 matched the user's `dist\SHA256SUMS.txt`: `478250b4f7cd227661dfa66db25d732e7fe13004136fe77a32bd6434dd7c0b6d`.
- [x] Component installed; foobar2000 Components reported `1.7.1-dev.1`.
- [x] User confirmed the requested preset-scope playback tests completed successfully.

## Formal v1.7.1 package (built and checksum-verified)

- [x] User completed the Windows Release / x64 build for formal version `1.7.1`.
- [x] The uploaded component package SHA-256 was independently checked against the user-supplied value: `0ea20c75f6365ec32e4e03a5c363981d23a3c57e2da43b5f1e63a941164551e1`.
- [x] Updated the packaged `readme.txt` to remove stale release-candidate wording; the built `foo_sonic_refiner.dll` was retained byte-for-byte unchanged.
- [x] Repacked the formal component and independently verified its ZIP integrity and SHA-256: `c462c7b54d2040224e512f54ce924a3fa4549a85e6ee5219bd8b38ef447035dd`.
- [x] Install the reissued component and confirm Components reports `1.7.1`.
- [x] Confirm Settings and Preset Manager title bars show `1.7.1`.

## Compatibility checks to confirm before public release

- [x] Save a user preset derived from each dedicated Adaptive Boost preset and confirm the opt-in behavior survives restart.
  - Adaptive Bass Boost: saved and reloaded successfully.
  - Adaptive Treble Boost: saved and reloaded successfully.
  - Adaptive Bass & Treble Boost: saved and reloaded successfully.
- [x] Export and restore an SRP7 `.srpbackup`; confirmed the per-preset opt-in marker was preserved.
  - Adaptive Bass Boost, Adaptive Treble Boost, and Adaptive Bass & Treble Boost were retained after restore.
- [x] Import an SRP6-format compatibility fixture (`Sonic_Refiner_SRP6_Compatibility_Test.srpbackup`); the test preset imported successfully.
  - The fixture contains 13 SRP6 fields and omits the SRP7 opt-in marker.
  - [x] Confirmed the imported SRP6 preset does not unexpectedly enable global boost; the new opt-in defaults OFF.
- [x] Load an existing DSP preset v11; user confirmed it remains readable.
  - [x] Confirmed the new Adaptive Boost additive opt-in defaults OFF for the v11 preset.
- [x] A/B comparison between Adaptive Standard and Adaptive Bass Boost; user confirmed the additive boost state follows the selected preset correctly.
- [x] Fixed / non-adaptive preset isolation: user confirmed switching from Adaptive Bass Boost to ordinary Standard / Dome presets does not carry over additive boost.

## Status

The preset-scope correction passed the user's requested v1.7.1-dev.1 playback tests. The formal v1.7.1 Windows component has been built, repackaged with the corrected formal-version readme, and checksum-verified. Installation and UI identity confirmation are complete. The three dedicated Adaptive Boost user presets have also passed save / restart / reload validation. SRP7 backup / restore has passed. SRP6 fixture import and effective boost-state check both passed; the new opt-in correctly defaults OFF. All planned v1.7.1 functional and compatibility checks passed, including DSP preset v11 loading/default-OFF, A/B preset-scope switching, and fixed/non-adaptive preset isolation. Only public repository/release preparation remains.


## SRP7 backup restoration after SRP6 test

- [x] Restored the original user-preset list from the saved SRP7 `.srpbackup` after completing the SRP6 compatibility test.
- [x] User confirmed the original user-preset list was restored.


## DSP preset v11 compatibility

- [x] User confirmed an existing DSP preset v11 loads successfully.
- [x] User confirmed the new Adaptive Boost additive opt-in defaults OFF for the v11 preset.


## A/B preset-scope switching

- [x] Switched between Adaptive Standard and Adaptive Bass Boost.
- [x] User confirmed Adaptive Standard does not apply the additional boost and Adaptive Bass Boost does.


## Fixed / non-adaptive preset isolation

- [x] Switched from Adaptive Bass Boost to ordinary Standard / Dome presets.
- [x] User confirmed the Adaptive Boost additive gain does not carry over.
- [x] User confirmed ordinary preset behavior is normal.
