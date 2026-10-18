# Sonic Refiner v1.3.0 — verification record

## Completed in v1.3.0-dev.1 (user-reported)
- [x] Built and installed; Components reported v1.3.0-dev.1.
- [x] Crossfeed 0 and 35 sound different; 35 was judged more natural than OFF.
- [x] On two songs, Crossfeed 50 was preferred to 35; on one song 50 was preferred to 65.

## Completed in v1.3.0-dev.2 (user-reported)
- [x] VS2022 Release/x64 build and component packaging succeeded.
- [x] Installed; Components reported v1.3.0-dev.2.
- [x] New 19th preset showed Crossfeed 50, Depth/Clarity 100/100, Width 0, Ambience 20, Reverb 0, ATB ON, Auto Headroom and Level-Matched Bypass ON.
- [x] Playback with Crossfeed 50 judged normal, without reported noise, clicks, or abrupt level changes.
- [x] Existing Adaptive Standard preset retained its expected settings and Crossfeed 0 (OFF).
- [x] Older v1.2.1 `.srpbackup` restored; old presets displayed Crossfeed 0.
- [x] Pre-restore v1.3.0-dev.2 `.srpbackup` restored again.
- [x] Created user preset `Crossfeed50_テスト`; Preset Manager preview showed Crossfeed 50 and saved values.
- [x] User preset survived foobar2000 restart, Crossfeed still 50.
- [x] A/B saved Crossfeed 50 and 0, switching affected settings and audible sound, and End Comparison restored the pre-comparison settings.
- [x] Processing Monitor 4 values and bars displayed and updated.
- [x] Monitor position survived foobar2000 shutdown / restart.
- [x] `Minimize with foobar2000` ON hid monitor on minimize and restored it at the original position.
- [x] OFF kept monitor visible with updating meters while foobar2000 was minimized.
- [x] Pause / Resume, Next / Previous / Seek, Crossfeed 50 playback, English ↔ Japanese switching: user reported all four grouped tests OK.

## Formal v1.3.0 (pending until tested)
- [ ] VS2022 Release/x64 `build_and_package.cmd` succeeds.
- [ ] `dist/foo_sonic_refiner_v1.3.0.fb2k-component` and `SHA256SUMS.txt` generated.
- [ ] Formal component installs, Preferences → Components shows 1.3.0.
- [ ] 19th Adaptive Headphone Natural Imaging preset displays Crossfeed 50 and ATB ON; existing Adaptive Standard has Crossfeed OFF.
- [ ] Normal stereo playback, Crossfeed and Processing Monitor smoke test passes.
- [ ] Formal component SHA-256 verified against generated SHA256SUMS.txt.
- [ ] GitHub `main`/tag/release/assets/digest verified after publication.

## Precautions
- Unchecked formal rows have NOT been claimed as completed.
- Not all historic presets, all 0–100 values, Reverb track-end tail, or every host/language mode has been exhaustively re-tested in dev.2; prior behavior remains a regression requirement.
- New v1.3.0 DSP preset version 11 / SRP6 is not backward-readable by v1.2.1; keep older profile and `.srpbackup` backup.
