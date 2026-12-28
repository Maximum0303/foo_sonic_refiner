# Sonic Refiner v1.7.2-dev.1 — Testing Checklist

Status: source-level tests passed; Windows and foobar2000 tests pending.

## Source-level tests

- [x] `adaptive_boost_gain_test.cpp` builds with C++17, `-Wall -Wextra -Werror -pedantic`.
- [x] Independent Bass / Treble additive permissions.
- [x] Normal correction remains available independently of additive permission.
- [x] Zero band limit remains disabled.
- [x] Combined +15.0 dB ceiling and Master Strength.
- [x] Exact v1.7.1 built-in migration signatures.
- [x] Customized legacy preset migration.
- [x] Legacy marker OFF remains OFF.

## Windows Release / x64

- [ ] Build using `build_and_package.cmd`.
- [ ] Verify SHA-256 in `dist\SHA256SUMS.txt`.
- [ ] Confirm package name `foo_sonic_refiner_v1.7.2-dev.1.fb2k-component`.
- [ ] Install in foobar2000 and confirm version labels.

## Audio behavior

- [ ] Adaptive Bass Boost: Auto Low ON, Auto High ON, additive Bass ON, additive Treble OFF.
- [ ] Adaptive Treble Boost: Auto Low ON, Auto High ON, additive Bass OFF, additive Treble ON.
- [ ] Adaptive Bass & Treble Boost: both automatic bands and both additive boosts ON.
- [ ] Adaptive Standard and all ordinary adaptive presets: no additive boost.
- [ ] Fixed / non-adaptive presets remain unaffected.
- [ ] A/B switching preserves the two independent permissions.
- [ ] Confirm no regression in seek / track-change / startup behavior.

## Persistence and migration

- [ ] User presets save, survive restart, and reload with both flags.
- [ ] SRP8 export / restore preserves both flags.
- [ ] v1.7.1 SRP7 exact Bass Boost migrates to Bass-only additive.
- [ ] v1.7.1 SRP7 exact Treble Boost migrates to Treble-only additive.
- [ ] v1.7.1 SRP7 exact Bass & Treble Boost migrates to both.
- [ ] Customized SRP7 presets retain old Depth / Clarity and derive per-band flags.
- [ ] DSP preset v12 exact built-ins migrate as above.
- [ ] DSP preset versions 1–11 and SRP1–SRP6 remain readable.
- [ ] `.srpbackup` outer header remains `SONIC_REFINER_PRESET_BACKUP_V1`.
