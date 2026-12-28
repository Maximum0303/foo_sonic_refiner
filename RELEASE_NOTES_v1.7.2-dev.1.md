# Sonic Refiner v1.7.2-dev.1 Release Notes

Status: Development / test build. Not a formal public release.

## Fix: separate automatic correction from additive boost permissions

- Adaptive Bass Boost now keeps both Auto Low and Auto High automatic correction enabled, while allowing only the additional global Bass boost.
- Adaptive Treble Boost now keeps both Auto Low and Auto High automatic correction enabled, while allowing only the additional global Treble boost.
- Adaptive Bass & Treble Boost keeps both automatic correction bands enabled and allows both additional boosts.
- The three dedicated presets now use Depth 100 / Clarity 100. Independent flags determine which additive amount is permitted.
- Other adaptive presets retain their existing Depth / Clarity settings and receive neither additive boost.
- The global Bass / Treble amount controls remain independent and unchanged.

## DSP and persistence

- Adds independent `adaptive_bass_boost_enabled` and `adaptive_treble_boost_enabled` settings.
- Updates foobar2000 DSP preset writing to version 13; versions 1–13 remain readable.
- Updates user-preset writing to SRP8; SRP1–SRP8 remain readable.
- Preserves both flags through A/B comparison, user-preset save/load, and `.srpbackup` backup / restore.
- Keeps the `.srpbackup` outer header `SONIC_REFINER_PRESET_BACKUP_V1`.
- DSP versions 1–11 and SRP1–SRP6 default both additive permissions to OFF.
- Migrates the v1.7.1 DSP v12 / SRP7 shared marker per band.
- Exact signatures of the three old dedicated built-ins restore Depth 100 / Clarity 100 and retain the intended additive scope:
  - old Bass Boost -> Bass additive ON / Treble additive OFF
  - old Treble Boost -> Bass additive OFF / Treble additive ON
  - old Bass & Treble Boost -> both additive boosts ON
- Customized legacy presets are not rewritten; their old zero-band behavior is retained.

## Preserved behavior

- Adaptive analysis and decision logic
- Auto Low / Auto High startup accumulation and target stability
- Existing correction targets and gain movement speeds
- Master Strength
- +15.0 dB combined absolute ceiling
- Global Bass / Treble amount values and persistence
- Fixed / non-adaptive processing and unrelated DSP features

Windows Release / x64 build, SHA-256 verification, foobar2000 installation,
A/B testing, user-preset migration, and real-machine playback validation are
pending.
