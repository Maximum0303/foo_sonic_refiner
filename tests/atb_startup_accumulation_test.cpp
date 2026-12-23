#include "../source/adaptive_startup_target.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iostream>

namespace {

constexpr double maximum = 15.0;
constexpr double increase_fraction = 0.70;
constexpr double release_fraction = 0.40;
constexpr double increment = 4.0;

void expect_near(const char* name, double actual, double expected) {
    if (std::abs(actual - expected) > 1.0e-9) {
        std::cerr << name << ": expected " << expected
                  << ", got " << actual << '\n';
        std::exit(1);
    }
}

double update(
    double current,
    double candidate,
    double shortage_fraction
) {
    return sonic_refiner::detail::update_adaptive_startup_target(
        current,
        candidate,
        shortage_fraction,
        maximum,
        increase_fraction,
        release_fraction,
        increment
    );
}

} // namespace

int main() {
    // Persistent maximum shortage: +4 / +8 / +12 / +15 dB.
    double target = 0.0;
    const double expected[] = {4.0, 8.0, 12.0, 15.0, 15.0};
    for (std::size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        target = update(target, 15.0, 1.0);
        expect_near("persistent +15 dB progression", target, expected[i]);
    }

    // A smaller candidate is reached sooner and is never exceeded.
    target = update(0.0, 5.0, 1.0);
    expect_near("+5 dB first window", target, 4.0);
    target = update(target, 5.0, 1.0);
    expect_near("+5 dB second window", target, 5.0);

    target = update(0.0, 3.0, 1.0);
    expect_near("+3 dB candidate", target, 3.0);

    // The release threshold clears the target; the hysteresis band does not
    // increase and cannot keep a target above the latest candidate.
    expect_near("below release threshold", update(8.0, 12.0, 0.39), 0.0);
    expect_near("hysteresis holds", update(4.0, 10.0, 0.50), 4.0);
    expect_near("hysteresis clamps lower candidate", update(8.0, 6.0, 0.50), 6.0);
    expect_near("increase threshold boundary", update(0.0, 10.0, 0.70), 4.0);
    expect_near("release threshold boundary", update(4.0, 10.0, 0.40), 4.0);

    // Input targets are clamped to the absolute maximum.
    expect_near("absolute maximum", update(14.0, 20.0, 1.0), 15.0);

    std::cout << "All ATB startup accumulation tests passed.\n";
    return 0;
}
