#include "../source/adaptive_boost_gain.h"

#include <cmath>
#include <cstdlib>
#include <iostream>

namespace {

void expect_near(
    const char* name,
    double actual,
    double expected
) {
    if (std::abs(actual - expected) > 1.0e-9) {
        std::cerr << name << ": expected " << expected
                  << ", got " << actual << '\n';
        std::exit(1);
    }
}

} // namespace

int main() {
    using sonic_refiner::detail::adaptive_boost_gain_db;

    // The global additive amount is applied while the adaptive processor and
    // the corresponding Depth / Clarity band are enabled, even at a zero target.
    expect_near(
        "zero requirement still applies global bass boost",
        adaptive_boost_gain_db(0.0, 12.0, 20, 15.0, 1.0),
        2.0
    );
    expect_near(
        "zero analysis target still applies global treble boost",
        adaptive_boost_gain_db(0.0, 12.0, 60, 15.0, 1.0),
        6.0
    );
    expect_near(
        "zero band limit keeps that band disabled",
        adaptive_boost_gain_db(8.0, 0.0, 60, 15.0, 1.0),
        0.0
    );
    expect_near(
        "zero requirement and zero additive amount stay at zero",
        adaptive_boost_gain_db(0.0, 12.0, 0, 15.0, 1.0),
        0.0
    );

    // The normal correction is capped first, then the independent global
    // additive amount is applied.
    expect_near(
        "additive boost follows the normal band limit",
        adaptive_boost_gain_db(10.0, 4.0, 20, 15.0, 1.0),
        6.0
    );

    // The absolute ceiling applies to the combined amount.
    expect_near(
        "combined correction respects absolute ceiling",
        adaptive_boost_gain_db(14.5, 14.5, 60, 15.0, 1.0),
        15.0
    );

    // Master Strength scales the combined correction.
    expect_near(
        "master strength scales base and additive boost",
        adaptive_boost_gain_db(4.0, 10.0, 20, 15.0, 0.5),
        3.0
    );

    // The helper clamps out-of-range additive values defensively.
    expect_near(
        "negative boost clamps to zero",
        adaptive_boost_gain_db(4.0, 10.0, -20, 15.0, 1.0),
        4.0
    );
    expect_near(
        "boost above +6 dB clamps to +6 dB",
        adaptive_boost_gain_db(4.0, 10.0, 100, 15.0, 1.0),
        10.0
    );

    std::cout << "All adaptive additive boost tests passed.\n";
    return 0;
}
