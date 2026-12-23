# Sonic Refiner v1.7.0-dev.1 — Build Fix 1

The first Windows build exposed MSVC error C3246 in the foobar2000 SDK service factory.

Change:
- Removed `final` from `adaptive_boost_settings_initquit` in `source/sonic_refiner_dsp.cpp`.
- The foobar2000 `initquit_factory_t` service registration derives its implementation from the registered class, so that class must not be declared `final`.

This is a compile-time compatibility fix only. It does not change DSP behavior, preset data, persistence, GUIDs, or user-facing settings.

The `sscanf` C4996 messages are warnings and are not the cause of C3246.


# Sonic Refiner v1.7.0-dev.1 — Build Fix 2

The user requested that the global Bass / Treble additive amounts remain active even when adaptive analysis currently requests 0 dB correction.

Changes:
- Apply the global additive amount whenever Adaptive Tone Balance is enabled and the corresponding Depth / Clarity band has a nonzero limit.
- A band with Depth / Clarity set to 0 remains disabled. This preserves the focus of Adaptive Bass Boost and Adaptive Treble Boost presets.
- Fixed / non-adaptive processing paths remain unchanged and do not receive the global additive amount.
- The regular adaptive correction is limited by Depth / Clarity first; the additive amount is then added; the combined gain is capped at +15.0 dB; Master Strength scales the final result.

Validation:
- All three source-level test suites pass with C++17 strict warnings.
- All three test suites pass under UndefinedBehaviorSanitizer.
- Visual Studio project XML, filters XML, resource ID uniqueness, and adaptive/non-adaptive branch isolation checks pass.
- A new Windows Release / x64 build and real foobar2000 listening validation are still required.
