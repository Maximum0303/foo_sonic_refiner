# Sonic Refiner — Source of Truth / Development Handoff

Date: 2026-12-28
Project: `foo_sonic_refiner`
Base: published **v1.7.1**
Development version: **v1.7.2-dev.1**
Status: Source changes implemented in an isolated copy. Standalone C++ logic
tests pass. Windows Release / x64 build and foobar2000 real-machine validation
are pending.

## Confirmed issue

In v1.7.1, the three dedicated Adaptive Boost built-ins used a shared
`adaptive_boost_preset` marker. Their Depth / Clarity values were:

- Adaptive Bass Boost: Depth 100 / Clarity 0
- Adaptive Treble Boost: Depth 0 / Clarity 100
- Adaptive Bass & Treble Boost: Depth 100 / Clarity 100

The zero opposite-band limit disabled not only that band's additive amount,
but also its normal Auto Low / Auto High automatic correction. This was not
the intended behavior confirmed for v1.7.2.

## Required v1.7.2 behavior

| Built-in preset | Auto Low | Auto High | Additional Bass | Additional Treble |
|---|---:|---:|---:|---:|
| Adaptive Bass Boost | ON | ON | ON | OFF |
| Adaptive Treble Boost | ON | ON | OFF | ON |
| Adaptive Bass & Treble Boost | ON | ON | ON | ON |

- The three dedicated presets use Depth 100 / Clarity 100 so both automatic
  correction bands remain available.
- Two independent settings control only the additive boosts.
- All other adaptive presets keep their existing Depth / Clarity settings and
  both additive permissions OFF.
- Global additive amounts and all other adaptive/DSP behavior are unchanged.

## Implementation

- Replace the shared setting with:
  - `settings::adaptive_bass_boost_enabled`
  - `settings::adaptive_treble_boost_enabled`
- Gate `g_adaptive_bass_boost_tenths_db` and
  `g_adaptive_treble_boost_tenths_db` independently.
- Preserve both flags through A/B capture/apply and built-in preset matching.
- Set the three dedicated built-ins to Depth 100 / Clarity 100 and assign
  flags Bass-only, Treble-only, and both.
- Add a pure migration helper in `source/adaptive_boost_gain.h`.

## Compatibility

### foobar2000 DSP presets

- New write format: `preset_version 13`.
- v13 appends two booleans after the existing Crossfeed field.
- DSP versions 1–11 load with both additive permissions OFF.
- v12's shared marker is migrated band-by-band:
  - exact old Bass Boost signature -> Bass ON / Treble OFF, Depth / Clarity 100
  - exact old Treble Boost signature -> Bass OFF / Treble ON, Depth / Clarity 100
  - exact old Bass & Treble Boost signature -> both ON, Depth / Clarity 100
  - customized old presets derive each additive permission from its nonzero
    Depth / Clarity band and retain their band values.

### User presets / `.srpbackup`

- New write format: `SRP8`, with two booleans appended after Crossfeed.
- SRP1–SRP6 remain readable; both additive permissions default OFF.
- SRP7 shared marker uses the same migration rules as DSP v12.
- SRP8 preserves the independent flags.
- `.srpbackup` outer header remains
  `SONIC_REFINER_PRESET_BACKUP_V1`.

## Tests completed in this source workspace

- `adaptive_boost_gain_test.cpp` compiled with:
  `g++ -std=c++17 -Wall -Wextra -Werror -pedantic`
- Test execution result: `All adaptive additive boost tests passed.`
- Coverage includes independent additive gating, zero-band behavior,
  +15.0 dB ceiling, Master Strength, defensive clamping, exact legacy
  built-in migration, customized legacy migration, and marker-OFF behavior.

## Required user-side validation

1. Build Release / x64 using the project's `build_and_package.cmd`.
2. Verify the produced `.fb2k-component` SHA-256 using `dist\SHA256SUMS.txt`.
3. Install the dev component and confirm all component/settings/preset manager
   version labels show `1.7.2-dev.1`.
4. Playback test each of the three built-ins with nonzero global Bass and
   Treble amounts:
   - Bass Boost: both Auto Low and Auto High operate; only additional Bass is
     present.
   - Treble Boost: both Auto Low and Auto High operate; only additional Treble
     is present.
   - Bass & Treble Boost: both automatic corrections and both additional
     boosts operate.
5. Test Adaptive Standard and ordinary adaptive presets: automatic correction
   remains as before, with no additive amount.
6. Test A/B switching between each dedicated preset and Adaptive Standard.
7. Save / restart / reload each dedicated preset as a user preset.
8. Export and restore an SRP8 `.srpbackup`; confirm both flags survive.
9. Import v1.7.1 SRP7 fixtures for all three exact built-ins and one customized
   preset; confirm migration behavior.
10. Load a v1.7.1 DSP v12 preset for each built-in and confirm the same migration.
11. Confirm old SRP1–SRP7 and DSP v1–v12 formats remain readable.

No GitHub branch, commit, tag, or release has been created or changed by this
workspace. The published v1.7.1 assets remain untouched.
