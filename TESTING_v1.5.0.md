# Sonic Refiner v1.5.0 — Test Record

## Validated development candidate: v1.5.0-dev.2

### Build and installation
- [x] Release / x64 build completed.
- [x] Development component package created.
- [x] Manifest SHA-256 matched the independently calculated component SHA-256.
- [x] Development component installed in foobar2000.

Development component SHA-256:

```text
58efa1a78d7cf21a2668f58b10dd25347c92afaf788f38a3a0f0079985593079
```

### User-confirmed functional checks
- [x] Auto Low startup overshoot from dev.1 was improved.
- [x] Provisional Auto Low correction remained controlled during the first six valid analysis windows.
- [x] Persistent low-frequency shortage could receive correction above +3.0 dB after the six-window gate.
- [x] Auto High behavior remained normal.
- [x] ATB OFF fixed Depth / Clarity behavior remained normal.

### Scope limitation
Seek / track-change reset, pause/resume, user-preset backup compatibility and a full regression of every DSP/UI feature were not separately tested in this focused cycle.

## Formal v1.5.0 build — completed (2026-12-23 JST)

### Build and package
- [x] Formal source BUILD archive extracted and placed in the established development directory.
- [x] `build_and_package.cmd` completed successfully in Release / x64.
- [x] `foo_sonic_refiner_v1.5.0.fb2k-component` was created.
- [x] `SHA256SUMS.txt` was created.
- [x] Manifest SHA-256 matched the independently calculated `Get-FileHash` result.

Formal component SHA-256:

```text
3758136e61edc1dd75f4b03ac9656c26810ae472023fdc94a3567a3c0b1c11c2
```

### Installation and playback smoke test
- [x] Formal v1.5.0 component installed in foobar2000.
- [x] Preferences → Components reported version `1.5.0`.
- [x] Playback smoke test performed with an ATB-enabled preset.
- [x] Approximately 30 seconds of playback completed normally, with no reported playback error or abnormal volume change.
- [x] User confirmed: `再生OK`.

### Scope limitation
The formal post-build check confirms installation and a short playback smoke test. It is not a full regression of every DSP/UI feature. Seek / track-change reset, pause/resume, user-preset backup compatibility and all individual built-in presets were not separately re-tested as part of this formalization.
