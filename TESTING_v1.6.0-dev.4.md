# Sonic Refiner v1.6.0-dev.4 — Test Record

## Scope
This is a UI-only maintenance update based on the user-tested v1.6.0-dev.3
source. It corrects the settings dialog and Preset Manager title captions.
No DSP or preset behavior is intentionally changed.

## Static source checks
- [x] Settings dialog runtime title displays `Sonic Refiner - 1.6.0-dev.4`.
- [x] Preset Manager runtime title displays `Sonic Refiner - Preset Manager - 1.6.0-dev.4`.
- [x] Resource CAPTION strings match the runtime title strings.
- [x] No runtime dialog title string remains at v1.4.0.

## Source logic regression tests
Both C++17 harnesses were compiled with `-Wall -Wextra -Werror -pedantic` and AddressSanitizer / UndefinedBehaviorSanitizer. Output:

```text
All ATB target stability tests passed.
All ATB startup accumulation tests passed.
```

- [x] `tests/adaptive_target_stability_test.cpp` passes with C++17.
- [x] `tests/atb_startup_accumulation_test.cpp` passes with C++17.
- [x] Visual Studio project and filters XML parse successfully.

## Windows build and installation — pending
- [ ] Release / x64 build completes with `build_and_package.cmd`.
- [ ] `foo_sonic_refiner_v1.6.0-dev.4.fb2k-component` is created.
- [ ] `dist\SHA256SUMS.txt` matches PowerShell `Get-FileHash -Algorithm SHA256`.
- [ ] foobar2000 Components reports `1.6.0-dev.4`.
- [ ] Settings dialog title displays `1.6.0-dev.4`.
- [ ] Preset Manager title displays `1.6.0-dev.4`.

## Regression scope carried forward from dev.3
The user has already reported successful real-machine checks on dev.3 for
normal playback stability, seek, track change, pause/resume, ATB OFF, A/B
comparison and preset backup/restore. These observations carry forward as
regression context; this UI-only change does not alter the corresponding DSP
code. The updated component should still receive a brief smoke test after
installation.
