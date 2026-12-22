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

## Formal v1.3.0 — completed (user-reported and GitHub/API verified, 2026-10-18)
- [x] VS2022 Release/x64 `build_and_package.cmd` succeeded; generated the formal `.fb2k-component` and `SHA256SUMS.txt`.
- [x] Formal component installed; Preferences → Components displayed 1.3.0.
- [x] 19th `Adaptive Headphone Natural Imaging / 適応型ヘッドホン自然定位` preset displayed Crossfeed 50 and ATB ON.
- [x] User confirmed normal headphone playback, no dropouts, noise or unusual gain behavior, and normal Processing Monitor update.
- [x] Formal component ZIP passed integrity verification and contained four packaging files.
- [x] SHA-256 matched the uploaded `SHA256SUMS.txt` and GitHub release asset digest:
  `8f854844f7b2d47a8c23ea37a11c1507efb6ae1d6dab39a33eb2797b67a382b3`.
- [x] GitHub Latest Release v1.3.0, non-draft, non-prerelease verified. `main` and tag `v1.3.0` pointed to commit `40277c22dbbea7a32d7da10067b1f5b1c63f3cdf`.
- [x] Release asset `SHA256SUMS.txt` digest confirmed:
  `67a9e58f92a86fd1150bc5fa058304a4d92cac71a8459a643ba363628e4bc6c6`.
- [x] Formal release published on 2026-10-18T07:27:40Z (16:27:40 JST), Release ID 416302394.

## Precautions
- Only user-reported and API-verified formal checks are marked completed; a full laboratory DSP regression suite was not performed.
- Not all historic presets, all 0–100 values, Reverb track-end tail, or every host/language mode has been exhaustively re-tested in dev.2; prior behavior remains a regression requirement.
- New v1.3.0 DSP preset version 11 / SRP6 is not backward-readable by v1.2.1; keep older profile and `.srpbackup` backup.
