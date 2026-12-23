# Sonic Refiner v1.7.0-dev.1 — Testing

## Source-level tests

Run from the project root with a C++17 compiler:

```text
g++ -std=c++17 -Wall -Wextra -Werror -pedantic tests/adaptive_target_stability_test.cpp -o adaptive_target_stability_test
./adaptive_target_stability_test

g++ -std=c++17 -Wall -Wextra -Werror -pedantic tests/atb_startup_accumulation_test.cpp -o atb_startup_accumulation_test
./atb_startup_accumulation_test

g++ -std=c++17 -Wall -Wextra -Werror -pedantic tests/adaptive_boost_gain_test.cpp -o adaptive_boost_gain_test
./adaptive_boost_gain_test
```

Expected output:

```text
All ATB target stability tests passed.
All ATB startup accumulation tests passed.
All adaptive additive boost tests passed.
```

## Windows build and user validation

Build Fix 1 (the SDK service-registration correction, before the always-on behavior update) was built successfully by the user, its component SHA-256 matched the manifest, and it was installed. The user confirmed the `1.7.0-dev.1` component entry, the new settings section, and the +2.0 dB defaults.

Build Fix 2 changes the additive behavior and therefore requires a fresh Windows build, checksum verification, and installation before audio validation. The persistence and listening checks below are still pending. On the user's Windows development environment:

1. Extract this source ZIP into a new folder; do not overwrite the v1.6.0 source or build folders.
2. Run `build_and_package.cmd` for Release / x64.
3. Verify the generated component against `dist\\SHA256SUMS.txt`.
4. Install the development component in foobar2000 and confirm Components reports `1.7.0-dev.1`.
5. Confirm the settings window title and Preset Manager title show `1.7.0-dev.1`.
6. Confirm both boost sliders start at +2.0 dB, move in 0.1 dB steps, and retain their values after switching between built-in and user presets.
7. Restart foobar2000 and confirm both values persist.
8. Test Bass-only, Treble-only and Bass & Treble adaptive presets; confirm each enabled band's configured boost remains active even when that band's adaptive analysis target is 0 dB.
9. Confirm a band with Depth / Clarity set to 0 remains disabled (for example, Treble remains off in Adaptive Bass Boost).
10. Confirm fixed presets do not receive the global adaptive additive boost.
11. Listen across multiple tracks, including bass-heavy and bright recordings. Check startup, steady playback, low-level passages, track changes, seeking, Pause / Resume, Adaptive Tone Balance OFF / ON, and DSP chain reconfiguration.

## Compatibility checks

- Confirm existing user presets still load.
- Confirm `.srpbackup` export and restore remain functional.
- Confirm the existing 19 preset entries remain in their original order and values, with the three new presets appended.
- Confirm DSP preset version remains 11 and SRP6 remains unchanged.
