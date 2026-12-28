# Sonic Refiner v1.7.2 — Final Validation Checklist

Status: source tests and dev.1 package verification passed; user confirmed the
three dedicated Adaptive Boost playback behaviors. Final v1.7.2 rebuild and
release-package verification remain pending.

## Source-level tests

- [x] `adaptive_boost_gain_test.cpp` compiled with C++17,
      `-Wall -Wextra -Werror -pedantic` and passed.
- [x] `adaptive_target_stability_test.cpp` compiled and passed.
- [x] `atb_startup_accumulation_test.cpp` compiled and passed.
- [x] Independent Bass / Treble additive permissions.
- [x] Zero-band behavior, combined +15.0 dB ceiling, and Master Strength.
- [x] Exact legacy built-in migration signatures.
- [x] Customized legacy migration and legacy marker OFF behavior.

## v1.7.2-dev.1 package checks

- [x] Uploaded component SHA-256 matches uploaded SHA256SUMS:
      `eb823341204f427cc3e1dc01723383f1a6e45b9af4944916691286eacd3a0a86`.
- [x] Component archive integrity check passed.
- [x] Embedded DLL is PE32+ x86-64.

## User-confirmed foobar2000 playback

- [x] Adaptive Bass Boost: both automatic correction bands remain available;
      additional Bass only.
- [x] Adaptive Treble Boost: both automatic correction bands remain available;
      additional Treble only.
- [x] Adaptive Bass & Treble Boost: both automatic correction bands and both
      additive boosts operate.

## Final v1.7.2 package

- [ ] Build the final source as Release / x64.
- [ ] Verify the new component SHA-256 against `dist\SHA256SUMS.txt`.
- [ ] Confirm component / Settings / Preset Manager version labels show 1.7.2.

## Recommended final compatibility smoke tests

These cases are supported by source logic and the standalone migration helper,
but the user has not yet reported testing them in foobar2000:

- [ ] A/B switching between Adaptive Standard and each dedicated boost preset.
- [ ] Save a dedicated preset as a user preset, restart foobar2000, and reload it.
- [ ] Export / restore an SRP8 `.srpbackup` and confirm both flags survive.
- [ ] Import v1.7.1 SRP7 files for all three exact built-ins and a customized preset.
- [ ] Load a v1.7.1 DSP v12 preset and confirm the corresponding migration.
- [ ] Confirm older DSP v1–v11 and SRP1–SRP6 files remain readable.
- [ ] Confirm ordinary adaptive and fixed / non-adaptive presets remain unaffected.

## Release protection

- [x] Published v1.7.1 assets remain untouched.
- [x] No GitHub branch, tag, commit, or release has been created or modified.
- [ ] Publish v1.7.2 only after final package verification and user approval.
