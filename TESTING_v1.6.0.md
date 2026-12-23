# Sonic Refiner v1.6.0 — Test Record

## Development-series validation carried into v1.6.0

### v1.6.0-dev.2 — staged startup correction
- [x] User completed Windows Release / x64 build.
- [x] User independently checked component SHA-256.
- [x] User installed dev.2 and confirmed the component version.
- [x] User listened to multiple tracks; the previous startup overshoot was reported as greatly reduced.

### v1.6.0-dev.3 — Auto Low / Auto High target stability
- [x] User completed Windows Release / x64 build and SHA-256 verification.
- [x] User installed dev.3.
- [x] User reported reduced Auto High oscillation and improved Auto Low stability across tracks.
- [x] Seek, track change, Pause / Resume, ATB OFF and A/B warm-start switching were exercised without major reported issues.
- [x] User preset backup and restore were completed successfully.
- [ ] Dedicated playback instrumentation for each shortage threshold and the two-window release condition was not performed.

### v1.6.0-dev.4 — UI title correction and regression smoke test
- [x] User completed Windows Release / x64 build.
- [x] User independently verified component SHA-256: `0e27cd685a70bc36bc1b8aaaf7e724fb859bb5d7319a47f8e4baa3404c0c3a66`.
- [x] foobar2000 Components reported `1.6.0-dev.4`.
- [x] Settings title displayed `Sonic Refiner - 1.6.0-dev.4`.
- [x] Preset Manager title displayed `Sonic Refiner - Preset Manager - 1.6.0-dev.4`.
- [x] User completed a short playback smoke test and reported no issues.

## Formal v1.6.0 Windows build and real-machine validation
- [x] Built the formal source package using Windows Release / x64.
- [x] Build output SHA-256 and independent PowerShell `Get-FileHash -Algorithm SHA256` matched.
- [x] Formal component SHA-256: `dcc0d41628ee027760fc733d06f89d472715877dadf06b800d9de512af4ab164`.
- [x] Installed the formal component in foobar2000.
- [x] Components reported `1.6.0`.
- [x] Settings title displayed `Sonic Refiner - 1.6.0`.
- [x] Preset Manager title displayed `Sonic Refiner - Preset Manager - 1.6.0`.
- [x] User completed a short playback smoke test on the formal component and reported no issues.

## Static source checks
- [x] C++17 adaptive target stability test passed with warnings-as-errors and AddressSanitizer / UndefinedBehaviorSanitizer.
- [x] C++17 startup accumulation test passed with the same compiler flags.
- [x] Visual Studio project and filters XML parsed successfully.
- [x] Formal component identity, Settings / Preset Manager runtime titles, resource captions and package artifact names match `1.6.0`.
- [x] Corrected WTL path resolution was included in the source used for the formal build.

## Build provenance
The formal component was built from the corrected v1.6.0 source package (`foo_sonic_refiner_v1.6.0_source_corrected.zip`, SHA-256 `99ac44a8a9a64c3c991878ec84953d09540ffd5fac19c9bca56724f186f51795`). The final release archive may include documentation-only updates to this test record and release notes; no C++ source, Visual Studio project, resource, or build-script changes were made after the formal component build.
