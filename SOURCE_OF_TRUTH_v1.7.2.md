# Sonic Refiner — Source of Truth / v1.7.2 Release Candidate

Date: 2026-12-28  
Project: `foo_sonic_refiner`  
Base: published **v1.7.1**  
Release candidate: **v1.7.2**  
Implementation validation build: **v1.7.2-dev.1**

## Status

The v1.7.2 code change is implemented and source-level tests pass. The user
uploaded the v1.7.2-dev.1 component and its SHA256SUMS file; the hash matches,
the component archive is intact, and the embedded DLL is Windows x64. The user
confirmed that the three dedicated Adaptive Boost presets behave as intended
in foobar2000 playback.

The source is now prepared with the final v1.7.2 version identity. The final
v1.7.2 Windows component still needs to be rebuilt and its new SHA-256 checked
before publication. No GitHub branch, tag, commit, or release has been created
or modified by this work. Published v1.7.1 assets remain untouched.

## Confirmed issue and intended behavior

In v1.7.1, the dedicated Adaptive Boost presets used a shared additive-boost
marker and opposite-band Depth / Clarity values of zero. This unintentionally
disabled the opposite band's ordinary automatic correction as well as its
additive boost.

| Built-in preset | Auto Low | Auto High | Additional Bass | Additional Treble |
|---|---:|---:|---:|---:|
| Adaptive Bass Boost | ON | ON | ON | OFF |
| Adaptive Treble Boost | ON | ON | OFF | ON |
| Adaptive Bass & Treble Boost | ON | ON | ON | ON |

The three dedicated presets use Depth 100 / Clarity 100. Separate flags gate
only the additive Bass and Treble amounts. Other adaptive presets retain their
existing Depth / Clarity settings and both additive permissions OFF.

## Implementation

- Replaces the old shared setting with:
  - `settings::adaptive_bass_boost_enabled`
  - `settings::adaptive_treble_boost_enabled`
- Gates the global Bass and Treble additive amounts independently.
- Preserves both flags through A/B comparison and user-preset save/load.
- Updates built-in preset matching to include both flags.
- Leaves global boost amount controls and DSP analysis / correction behavior
  unchanged.

## Compatibility

### foobar2000 DSP presets

- Writes `preset_version 13`; appends two independent booleans after Crossfeed.
- Reads DSP preset versions 1–13.
- DSP v1–v11 default both additive permissions to OFF.
- DSP v12 shared marker is migrated per band.
- Exact old built-in signatures restore Depth 100 / Clarity 100 and retain the
  intended Bass-only, Treble-only, or both additive permissions.
- Customized legacy presets keep their Depth / Clarity values and derive each
  additive permission from the corresponding nonzero band.

### User presets / `.srpbackup`

- Writes `SRP8`, with two independent booleans appended after Crossfeed.
- Reads SRP1–SRP8.
- SRP1–SRP6 default both additive permissions to OFF.
- SRP7 shared marker uses the same migration logic as DSP v12.
- SRP8 preserves both flags.
- `.srpbackup` outer header remains `SONIC_REFINER_PRESET_BACKUP_V1`.

## Tests and validation completed

- `adaptive_boost_gain_test.cpp` compiled with C++17, `-Wall -Wextra -Werror -pedantic` and passed.
- `adaptive_target_stability_test.cpp` compiled and passed.
- `atb_startup_accumulation_test.cpp` compiled and passed.
- Uploaded dev.1 component SHA-256 matched the supplied checksum:
  `eb823341204f427cc3e1dc01723383f1a6e45b9af4944916691286eacd3a0a86`.
- Component ZIP integrity check passed; embedded DLL is PE32+ x86-64.
- User confirmed the three dedicated Adaptive Boost presets behave as intended
  during foobar2000 playback.

## Remaining release gate

1. Build this final-version source as Release / x64 on the user's Windows setup.
2. Upload the resulting `foo_sonic_refiner_v1.7.2.fb2k-component` and
   `dist/SHA256SUMS.txt` for independent hash / package verification.
3. Confirm the displayed component and Settings / Preset Manager titles show
   `1.7.2`.
4. Before publishing, preferably smoke-test A/B switching, user-preset save /
   reload, SRP7 legacy import, and a DSP v12 legacy preset import. The code and
   standalone migration helper tests cover these paths, but user-side playback
   / persistence validation for these specific cases has not yet been reported.
5. Only after the final package checks, prepare the GitHub release. The user
   performs publication; no GitHub changes are made automatically here.

## Protected baseline

- Published v1.7.1 release/tag/assets remain unchanged.
- No v1.7.2 GitHub tag or release has been created.
- Do not overwrite v1.7.1 component, source ZIP, or checksums.
