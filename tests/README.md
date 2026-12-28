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


## Independent preset-scoped adaptive additive boosts

`adaptive_boost_gain_test.cpp` validates independent Bass / Treble additive
permissions for the three dedicated Adaptive Boost presets. It also checks
zero-target behavior, zero band limits, normal band limits, the combined
+15.0 dB ceiling, Master Strength, defensive clamping, and migration of the
legacy v1.7.1 shared marker. Exact legacy built-in signatures restore both
Auto Low / Auto High bands while retaining the intended independent additive
permissions; customized legacy presets keep their previous zero-band behavior.

```text
g++ -std=c++17 -Wall -Wextra -Werror -pedantic tests/adaptive_boost_gain_test.cpp -o adaptive_boost_gain_test
./adaptive_boost_gain_test
```
