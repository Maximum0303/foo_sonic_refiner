# Sonic Refiner v1.1.0 Testing

Target host: foobar2000 v2.26.1  
Build: Release / x64  
SDK: SDK-2025-03-07

## Validated development build: v1.1.0-dev.1

- [x] Release / x64 build succeeded.
- [x] Component installed successfully.
- [x] Preferences → Components showed `1.1.0-dev.1`.
- [x] Right-click menu showed Always on Top → Minimize with foobar2000 → separator → guide.
- [x] New option was ON by default.
- [x] ON: minimizing foobar2000 hid the Monitor.
- [x] ON: restoring foobar2000 restored the previously open Monitor.
- [x] OFF: minimizing foobar2000 left the Monitor visible.
- [x] OFF: live Monitor values continued updating during playback.
- [x] OFF setting survived restart.
- [x] A manually closed Monitor was not reopened by minimize/restore.
- [x] Always on Top remained independent.
- [x] English label was `Minimize with foobar2000`.
- [x] Automatic (Windows) returned the menu to Japanese and preserved the option state.
- [x] Normal playback had no dropout, noise, click or unexpected level change.
- [x] Pause / Resume and Monitor updates remained normal.

## Formal v1.1.0 build / install

Validated on foobar2000 v2.26.1:

- [x] `build_and_package.cmd` succeeded.
- [x] `dist\foo_sonic_refiner_v1.1.0.fb2k-component` was generated.
- [x] Component installed successfully.
- [x] Preferences → Components showed `1.1.0`.

## Formal v1.1.0 focused regression

Validated on foobar2000 v2.26.1:

- [x] Right-click menu order remained correct.
- [x] The saved Minimize with foobar2000 ON/OFF state was preserved after formal update.
- [x] ON: Monitor followed foobar2000 minimize/restore.
- [x] OFF: Monitor remained visible while foobar2000 was minimized.
- [x] OFF: Monitor continued live updates during playback.

The remaining behavior below was already validated in v1.1.0-dev.1 and the formalization did not change the related implementation:

- [x] Saved ON/OFF state survives restart.
- [x] Manually closed Monitor remains closed through minimize/restore.
- [x] Always on Top remains independent.
- [x] Japanese / English / Automatic (Windows) labels remain correct.
- [x] Pause / Resume and Monitor updates remain normal.
- [x] Normal playback has no dropout, noise, click or unexpected level change.

Formal component SHA-256:

`9839d8582a8641c33f97244e19970f3d8be02661c0026eba034ff1f205bcf992`

## Compatibility

Expected unchanged:
- DSP algorithms and coefficients.
- SRP5.
- `preset_version 10`.
- `.srpbackup`.
- Legacy readers.
- 16 built-in preset values.
