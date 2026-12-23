#include "../source/adaptive_target_stability.h"

#include <cmath>
#include <cstdlib>
#include <iostream>

namespace {

constexpr double maximum = 15.0;
constexpr double increase_fraction = 0.70;
constexpr double release_fraction = 0.40;

void expect_near(const char* name, double actual, double expected) {
    if (std::abs(actual - expected) > 1.0e-9) {
        std::cerr << name << ": expected " << expected
                  << ", got " << actual << '\n';
        std::exit(1);
    }
}

double update(
    sonic_refiner::detail::adaptive_target_stabilizer& stabilizer,
    double current,
    double candidate,
    double shortage_fraction
) {
    return stabilizer.update(
        current,
        candidate,
        shortage_fraction,
        maximum,
        increase_fraction,
        release_fraction
    );
}

} // namespace

int main() {
    using sonic_refiner::detail::adaptive_target_stabilizer;

    // Candidate median: the first two samples are averaged; once three
    // samples are available, an isolated high candidate is rejected.
    adaptive_target_stabilizer candidate_filter;
    double target = update(candidate_filter, 0.0, 2.0, 0.80);
    expect_near("first candidate", target, 2.0);
    target = update(candidate_filter, target, 8.0, 0.80);
    expect_near("two-candidate median", target, 5.0);
    target = update(candidate_filter, target, 4.0, 0.80);
    expect_near("three-candidate median", target, 4.0);
    target = update(candidate_filter, target, 20.0, 0.80);
    expect_near("isolated candidate spike", target, 8.0);

    // A single low-shortage window holds the current target. The second
    // consecutive low-shortage window releases it to zero.
    adaptive_target_stabilizer release_filter;
    target = update(release_filter, 0.0, 6.0, 0.80);
    expect_near("initial target", target, 6.0);
    target = update(release_filter, target, 0.0, 0.39);
    expect_near("first low-shortage window holds", target, 6.0);
    target = update(release_filter, target, 0.0, 0.39);
    expect_near("second low-shortage window releases", target, 0.0);

    // A return to the increase region interrupts the release sequence.
    adaptive_target_stabilizer interrupted_release;
    target = update(interrupted_release, 0.0, 6.0, 0.80);
    target = update(interrupted_release, target, 0.0, 0.39);
    expect_near("single low before recovery", target, 6.0);
    target = update(interrupted_release, target, 6.0, 0.80);
    expect_near("recovery interrupts release", target, 6.0);
    target = update(interrupted_release, target, 0.0, 0.39);
    expect_near("new first low window holds", target, 6.0);
    target = update(interrupted_release, target, 0.0, 0.39);
    expect_near("new second low window releases", target, 0.0);

    // The hysteresis band also interrupts a release sequence and holds the
    // current target, preserving the existing 0.40-0.70 behavior.
    adaptive_target_stabilizer hysteresis_filter;
    target = update(hysteresis_filter, 0.0, 5.0, 0.80);
    target = update(hysteresis_filter, target, 0.0, 0.39);
    expect_near("low before hysteresis", target, 5.0);
    target = update(hysteresis_filter, target, 0.0, 0.50);
    expect_near("hysteresis holds and resets release count", target, 5.0);
    target = update(hysteresis_filter, target, 0.0, 0.39);
    expect_near("low after hysteresis first window", target, 5.0);
    target = update(hysteresis_filter, target, 0.0, 0.39);
    expect_near("low after hysteresis second window", target, 0.0);

    // Low and High maintain independent candidate histories and release
    // counters even though they share the same stabilizer implementation.
    adaptive_target_stabilizer low_filter;
    adaptive_target_stabilizer high_filter;
    double low_target = update(low_filter, 0.0, 7.0, 0.80);
    double high_target = update(high_filter, 0.0, 4.0, 0.80);
    low_target = update(low_filter, low_target, 0.0, 0.39);
    low_target = update(low_filter, low_target, 0.0, 0.39);
    expect_near("low band releases independently", low_target, 0.0);
    high_target = update(high_filter, high_target, 4.0, 0.50);
    expect_near("high band remains independent", high_target, 4.0);

    // Candidate values and the current target stay within the absolute cap.
    adaptive_target_stabilizer bounded_filter;
    target = update(bounded_filter, 14.0, 20.0, 0.80);
    expect_near("candidate absolute maximum", target, 15.0);

    // Reset discards both the candidate history and release debounce state.
    bounded_filter.reset();
    target = update(bounded_filter, 0.0, 3.0, 0.80);
    expect_near("reset clears candidate history", target, 3.0);

    std::cout << "All ATB target stability tests passed.\n";
    return 0;
}
