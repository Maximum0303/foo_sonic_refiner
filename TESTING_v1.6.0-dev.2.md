# Sonic Refiner v1.6.0-dev.2 — Test Record

## Source logic checks
- [x] Standalone C++17 startup-accumulation harness compiled with `g++ -std=c++17 -Wall -Wextra -pedantic` and passed.
- [x] Persistent +15.0 dB shortage progresses +4 / +8 / +12 / +15 dB over four valid 1-second windows.
- [x] A lower candidate caps the accumulated target (for example +5.0 dB reaches +4.0 then +5.0 dB).
- [x] Both Auto Low and Auto High call the same additive startup helper.
- [x] Shortage fraction below 0.40 clears the startup target.
- [x] The 0.40–0.70 hysteresis band does not increase the target and does not retain a target above the latest candidate.
- [x] Source diff confirms the six-window normal target branch is unchanged.

### Harness output

```text
All ATB startup accumulation tests passed.
```

The harness exercises the exact shared inline helper included by the DSP source. It is a focused logic test, not a full plugin build or audio test.

## Windows build and installation — user confirmed
- [x] User completed the Release / x64 build in Visual Studio.
- [x] User confirmed the generated component SHA-256:
  `cc4f04967edb6b1299362f5647edb6c6e35828e0a4b9ac47171b846e423af91b`.
- [x] User installed the component; foobar2000 Components reported `1.6.0-dev.2`.

## Real-machine listening checks — partial user feedback
- [x] User reported that the startup behavior is better than v1.5.0 and Auto Low now rarely reaches MAX at the beginning.
- [x] User reported that some tracks may show little Auto Low correction for about 10 seconds; this may reflect sufficient low-frequency content and was not confirmed as a defect.
- [x] User reported that Auto High can move up and down within the same track, including sections where the musical arrangement seems steady.
- [x] User later clarified that Auto Low and Auto High often move at the same time and in the same direction; the Auto Low movement is less noticeable.
- [ ] Full regression checks for ATB OFF, seek, track change, pause / resume, warm-start and preset compatibility remain outstanding.

The same-track target fluctuation reported during listening is the reason for the v1.6.0-dev.3 stabilization experiment. The user feedback is observational and does not by itself prove a specific root cause.

## Scope note
The source package is not a Windows build or audio test result. Do not treat source-level checks as proof of component build success or listening-test success. Formal release requires the Windows build, checksum verification, installation and real-machine listening tests.
