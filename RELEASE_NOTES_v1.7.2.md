# Sonic Refiner v1.7.2

> Release notes draft — publish after the final v1.7.2 component build and SHA-256 verification.

## Fix: independent automatic correction and additive boost permissions

- **Adaptive Bass Boost** keeps both Auto Low and Auto High automatic correction enabled, while allowing only the additional global Bass boost.
- **Adaptive Treble Boost** keeps both Auto Low and Auto High automatic correction enabled, while allowing only the additional global Treble boost.
- **Adaptive Bass & Treble Boost** keeps both automatic correction bands enabled and allows both additional boosts.
- The three dedicated presets now use Depth 100 / Clarity 100. Independent Bass / Treble flags control only the additional global amounts.
- Other adaptive presets retain their existing Depth / Clarity values and do not receive either additional global boost.

## Preset compatibility

- Adds independent Bass and Treble additive-boost permissions to DSP preset version 13.
- Writes user presets in SRP8 format, storing both independent permissions.
- Continues reading DSP preset versions 1–13 and user-preset formats SRP1–SRP8.
- Migrates the v1.7.1 DSP v12 / SRP7 shared opt-in marker into independent Bass / Treble permissions.
- Exact signatures of the three previous built-in Adaptive Boost presets restore Depth 100 / Clarity 100 while preserving their intended additive-boost scope.
- Customized legacy presets retain their existing Depth / Clarity values and derive additive permissions from their configured bands.
- Preserves A/B comparison, user-preset save/load, `.srpbackup` backup/restore, and the existing `SONIC_REFINER_PRESET_BACKUP_V1` outer header.

## Unchanged behavior

- Global Bass / Treble amount controls and their persistence.
- Adaptive analysis, Auto Low / Auto High target calculation and stability behavior.
- Master Strength and the combined +15.0 dB absolute ceiling.
- Gain movement speeds and unrelated DSP processing paths.
- Fixed / non-adaptive preset behavior.

## Validation

- All three standalone C++17 test programs passed.
- The v1.7.2-dev.1 test component passed SHA-256 and archive-integrity checks; its DLL is Windows x64.
- User-confirmed foobar2000 playback tests passed for Adaptive Bass Boost, Adaptive Treble Boost, and Adaptive Bass & Treble Boost.
- Final v1.7.2 version-identity component rebuild and SHA-256 verification are still required before publication.
