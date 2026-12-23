# Adaptive Tone Balance logic tests

These standalone C++17 harnesses exercise the same inline helpers used by
`source/sonic_refiner_dsp.cpp`.

## Startup accumulation

`atb_startup_accumulation_test.cpp` validates staged startup target growth,
candidate clamping, shortage thresholds and the startup hysteresis band.

```text
g++ -std=c++17 -Wall -Wextra -pedantic tests/atb_startup_accumulation_test.cpp -o atb_startup_accumulation_test
./atb_startup_accumulation_test
```

## Normal target stability

`adaptive_target_stability_test.cpp` validates the latest-three candidate
median, two-consecutive-window release confirmation, interrupted release
sequences, hysteresis behavior, independent Auto Low / Auto High state, bounds
and reset behavior.

```text
g++ -std=c++17 -Wall -Wextra -pedantic tests/adaptive_target_stability_test.cpp -o adaptive_target_stability_test
./adaptive_target_stability_test
```

These are focused source-level logic tests only. They do not replace the
Windows Release / x64 foobar2000 component build or real-machine audio tests.
