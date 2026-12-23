# Sonic Refiner v1.7.0 — Test Record

## Source-level checks

- [x] `adaptive_target_stability_test.cpp` compiled and passed with C++17 strict warnings.
- [x] `atb_startup_accumulation_test.cpp` compiled and passed with C++17 strict warnings.
- [x] `adaptive_boost_gain_test.cpp` compiled and passed with C++17 strict warnings.
- [x] All three tests passed under UndefinedBehaviorSanitizer.
- [x] Visual Studio project / filters XML, resource ID uniqueness and adaptive/non-adaptive branch isolation checks passed.
- [ ] AddressSanitizer was not completed in this environment; no ASan pass is claimed.

## User-side Build Fix 1 (service-registration correction)

- [x] Windows build completed successfully.
- [x] Component SHA-256 matched: `862377f2c9e4718639422ed05b50f1fe05437591e859dd852bb6fc767fa22bc1`.
- [x] Installed; Components reported `1.7.0-dev.1` and the new global settings UI was visible with +2.0 dB defaults.

## User-side Build Fix 2 (always-on additive behavior)

- [x] Windows build completed successfully.
- [x] Component SHA-256 matched: `6fb39f0bfa62c68da1e8f661749e103182bdfa570e5b88b3711b428cdf851ef9`.
- [x] Installed in foobar2000; Components reported `1.7.0-dev.1`.
- [x] New global Bass / Treble controls were visible; both initial values showed +2.0 dB.
- [x] Bass-only, Treble-only and Bass & Treble adaptive presets were auditioned and reported as working well.
- [x] Ordinary preset and Fixed Bass Boost isolation from the global settings was confirmed.
- [x] Global values (+2.5 dB Bass / +4.0 dB Treble) persisted after changing presets and restarting foobar2000.
- [x] Track changes, Pause / Resume and ATB ON / OFF were checked; no specific fault was reported.
- [x] With both global values at 0.0 dB, the previously reported low-frequency startup overshoot was reported to occur rarely. The adaptive behavior was described as acceptable, though not perfect.
- [ ] Seek test result was not explicitly recorded; repeat if desired.
- [ ] Existing user-preset load, `.srpbackup` export / restore and long-duration playback were not covered by this test session.

## Formal v1.7.0 package — pending final identity build

The Build Fix 2 binary used for listening tests carries the development identity `1.7.0-dev.1`. The source package for this formal release changes the component identity, window titles and package artifact name to `1.7.0` without changing the tested DSP behavior.

- [ ] Build Release / x64 from this formal source package.
- [ ] Confirm `dist\foo_sonic_refiner_v1.7.0.fb2k-component` is created.
- [ ] Compare `dist\SHA256SUMS.txt` with PowerShell `Get-FileHash -Algorithm SHA256`.
- [ ] Install the formal component and confirm Components reports `1.7.0`.
- [ ] Confirm Settings title `Sonic Refiner - 1.7.0`.
- [ ] Confirm Preset Manager title `Sonic Refiner - Preset Manager - 1.7.0`.
- [ ] Complete a short playback smoke test on the formal binary.

Only after the final identity build and checksum verification should the formal component binary be published.
