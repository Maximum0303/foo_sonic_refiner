# Sonic Refiner v1.4.0 — Verification Record

## v1.4.0-dev.1 development build (user-reported, 2026-12-22)

### Build and package
- [x] Release / x64 build completed successfully with Visual Studio 2022 Build Tools.
- [x] Generated `foo_sonic_refiner_v1.4.0-dev.1.fb2k-component` (288,456 bytes).
- [x] Generated `SHA256SUMS_v1.4.0-dev.1.txt`.
- [x] SHA-256 matched the package checksum:
  `02b6fbea92d322f9d8e003fe03e36af89ec9fcba71a6021e983526ecb40cf603`.
- [x] Compiler emitted non-fatal C4996 warnings; build and packaging completed successfully.

### UI and preset loading
- [x] Japanese category labels displayed correctly.
- [x] English category labels displayed correctly.
- [x] A preset from the standard category loaded successfully.
- [x] A preset from the adaptive category loaded successfully.
- [x] The 19th built-in preset loaded successfully.
- [x] Music playback with Sonic Refiner enabled was reported normal.
- [x] Category display remained correct after restarting foobar2000.

## Formal v1.4.0 build and installation (user-reported, 2026-12-22)

### Build and package
- [x] Release / x64 build completed successfully with Visual Studio 2022 Build Tools.
- [x] Generated `foo_sonic_refiner_v1.4.0.fb2k-component`.
- [x] Generated `dist\SHA256SUMS.txt`.
- [x] The checksum file and `certutil -hashfile` output matched exactly:
  `f8ca206ac0e578d291bcfc0bf7959aa514e915ddfb3dc2188f6c8123114546c6`.
- [x] Build script reported `Build and packaging completed.`

### foobar2000 installation and verification
- [x] Installed the formal v1.4.0 component in foobar2000.
- [x] Preferences → Components reported version `1.4.0`.
- [x] Japanese category labels `[通常]` and `[適応型]` displayed correctly.
- [x] English category labels `[NORMAL]` and `[ADAPTIVE]` displayed correctly.
- [x] A standard preset loaded successfully.
- [x] An adaptive preset loaded successfully.
- [x] Built-in preset #19, `Adaptive Headphone Natural Imaging`, loaded successfully.
- [x] Music playback with Sonic Refiner enabled was reported normal.
- [x] Category display remained correct after restarting foobar2000.

## Scope and limits

- This is a focused UI-only preset-category change. The user did not report a full DSP regression suite for v1.4.0.
- Automatic (Windows) language resolution was not separately reported as tested in this v1.4.0 session.
- `Custom` display behavior was not separately reported as tested.
- All individual preset parameter values were not exhaustively re-verified.
- A/B, Preset Manager, Processing Monitor, ATB, Crossfeed, and legacy backup compatibility were not re-tested as part of this focused change.
- GitHub `main`, tag, and Release publication for v1.4.0 have not yet been performed in this session.

Only checks explicitly reported by the user are marked completed. This record does not claim a full DSP regression suite.
