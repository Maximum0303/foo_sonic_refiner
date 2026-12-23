# Sonic Refiner v1.7.0 — Build History

## Build Fix 1 — foobar2000 SDK service registration

The first Windows build exposed MSVC error C3246 because `adaptive_boost_settings_initquit` was declared `final`, while the foobar2000 SDK service factory derives its implementation from the registered class. The `final` specifier was removed. This is a compile-time correction only.

## Build Fix 2 — always-on additive behavior

The global Bass / Treble amount is applied whenever Adaptive Tone Balance and the corresponding Depth / Clarity band are enabled, even when adaptive analysis requests 0 dB. A zero Depth / Clarity limit still disables that band. Fixed / non-adaptive paths remain unchanged.

## Validation

The user completed the Windows Release / x64 build, checksum verification, installation and listening validation for Build Fix 2. See `TESTING_v1.7.0.md` for the exact test record and the remaining formal identity build requirements.
