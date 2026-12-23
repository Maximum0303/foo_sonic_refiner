# Sonic Refiner v1.6.0-dev.3 — Test Record

## Source logic checks
- [x] `tests/adaptive_target_stability_test.cpp` compiled with C++17, `-Wall -Wextra -Werror -pedantic` and AddressSanitizer / UndefinedBehaviorSanitizer.
- [x] Latest-three candidate median behavior passed, including rejection of an isolated candidate spike.
- [x] One low-shortage window holds the current target; two consecutive low-shortage windows release it to 0 dB.
- [x] A return to the increase region interrupts the release sequence.
- [x] The 0.40–0.70 hysteresis band holds the target and resets the release counter.
- [x] Auto Low and Auto High stabilizer states are independent.
- [x] Candidate and target values remain within the +15.0 dB absolute cap.
- [x] Stabilizer reset clears candidate history and release debounce state.
- [x] Existing `tests/atb_startup_accumulation_test.cpp` compiled with the same warning / sanitizer flags and passed unchanged.
- [x] Visual Studio project and filters XML parsed successfully.
- [x] Source review confirms the dev.2 startup additive branch remains unchanged and stabilization runs only after the six-window gate.

### Harness output

```text
All ATB target stability tests passed.
All ATB startup accumulation tests passed.
```

These are focused source-level helper tests, not a full Windows component build or audio test.

## Windows build and installation — user confirmed
- [x] User completed the Release / x64 build with `build_and_package.cmd`.
- [x] User confirmed the generated component SHA-256:
  `203fa40d3256de4810c4fb74124023259103f4a689e5a6e1d7432a1c0b24eec0`.
- [x] Independent PowerShell `Get-FileHash -Algorithm SHA256` output matched the package manifest.
- [x] User installed the component; foobar2000 Components reported `1.6.0-dev.3`.

## Real-machine listening checks — user feedback
- [x] Auto High same-track correction fluctuation was reported as reduced.
- [x] Auto Low was also reported as more stable.
- [x] Occasional attenuation (about 1–2 times per tested track) was followed by a return toward the previous correction level.
- [x] A separate track was reported to have no major issue.
- [x] A brief decrease at a chorus-to-C-section transition settled afterward; user did not report repeated oscillation there.
- [x] Seek test: user reported no issue.
- [x] Track-change test: user reported no issue.
- [x] Pause / Resume test: user reported no issue.
- [x] ATB OFF test: user reported no issue.
- [x] A/B warm-start switching between ATB ON and OFF was completed without a reported problem.
- [x] User-preset backup and restore completed; restored preset list was reported as intact.
- [ ] Manual preset selection / apply test was skipped by the user.
- [ ] A deliberately selected sustained-shortage test and direct observation of the two-window release threshold were not separately performed.

## UI caption issue carried into dev.4
- [x] User noticed that the settings panel and Preset Manager titles still displayed `1.4.0`, although Components correctly reported `1.6.0-dev.3`.
- [x] Source inspection found stale runtime `SetWindowTextW` strings overriding the correct resource captions.
- [ ] v1.6.0-dev.4 corrects these two runtime title strings; Windows build and user confirmation are pending.

## Scope note
The three-candidate median and two-window release confirmation are stability experiments. They may reduce short-term target fluctuation, but only the user's real-machine listening tests can establish whether they improve the audible behavior without making genuine changes too slow to follow.
