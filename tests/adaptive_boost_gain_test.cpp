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

void expect_true(const char* name, bool actual) {
    if (!actual) {
        std::cerr << name << ": expected true, got false\n";
        std::exit(1);
    }
}

void expect_false(const char* name, bool actual) {
    if (actual) {
        std::cerr << name << ": expected false, got true\n";
        std::exit(1);
    }
}

} // namespace

int main() {
    using sonic_refiner::detail::adaptive_boost_amount_for_band;
    using sonic_refiner::detail::adaptive_boost_gain_db;
    using sonic_refiner::detail::migrate_legacy_adaptive_boost;

    // The Bass and Treble additive permissions are independent.
    expect_near(
        "Bass Boost enables only the Bass additive amount",
        adaptive_boost_amount_for_band(true, 35),
        35.0
    );
    expect_near(
        "Bass Boost suppresses the Treble additive amount",
        adaptive_boost_amount_for_band(false, 35),
        0.0
    );
    expect_near(
        "Treble Boost suppresses the Bass additive amount",
        adaptive_boost_amount_for_band(false, 35),
        0.0
    );
    expect_near(
        "Treble Boost enables only the Treble additive amount",
        adaptive_boost_amount_for_band(true, 35),
        35.0
    );
    expect_near(
        "Bass and Treble Boost can enable both independent amounts",
        adaptive_boost_amount_for_band(true, 60),
        60.0
    );
    expect_near(
        "ordinary adaptive presets suppress configured global boost",
        adaptive_boost_amount_for_band(false, 100),
        0.0
    );
    expect_near(
        "enabled band clamps configured amount to supported range",
        adaptive_boost_amount_for_band(true, 100),
        60.0
    );

    // The additive amount is applied while the adaptive processor and the
    // corresponding Depth / Clarity band are enabled, even at a zero target.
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

    // Ordinary adaptive presets retain their automatic correction without
    // receiving either additional global boost.
    expect_near(
        "ordinary adaptive preset keeps normal automatic correction",
        adaptive_boost_gain_db(4.0, 10.0, 0, 15.0, 1.0),
        4.0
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

    // v1.7.1 used one shared marker. Exact signatures of the three dedicated
    // presets restore both automatic bands and migrate to independent flags.
    const auto legacy_bass_builtin = migrate_legacy_adaptive_boost(
        true, 100.0, 0.0, 0.0, 0.0, 0.0, 100.0, 0.0,
        true, true, true, true, 0.0
    );
    expect_true(
        "legacy Bass Boost restores both auto bands",
        legacy_bass_builtin.restore_both_auto_bands
    );
    expect_true(
        "legacy Bass Boost enables Bass additive boost",
        legacy_bass_builtin.bass_boost_enabled
    );
    expect_false(
        "legacy Bass Boost keeps Treble additive boost disabled",
        legacy_bass_builtin.treble_boost_enabled
    );

    const auto legacy_treble_builtin = migrate_legacy_adaptive_boost(
        true, 0.0, 100.0, 0.0, 0.0, 0.0, 100.0, 0.0,
        true, true, true, true, 0.0
    );
    expect_true(
        "legacy Treble Boost restores both auto bands",
        legacy_treble_builtin.restore_both_auto_bands
    );
    expect_false(
        "legacy Treble Boost keeps Bass additive boost disabled",
        legacy_treble_builtin.bass_boost_enabled
    );
    expect_true(
        "legacy Treble Boost enables Treble additive boost",
        legacy_treble_builtin.treble_boost_enabled
    );

    const auto legacy_both_builtin = migrate_legacy_adaptive_boost(
        true, 100.0, 100.0, 0.0, 0.0, 0.0, 100.0, 0.0,
        true, true, true, true, 0.0
    );
    expect_true(
        "legacy Bass & Treble Boost restores both auto bands",
        legacy_both_builtin.restore_both_auto_bands
    );
    expect_true(
        "legacy Bass & Treble Boost keeps Bass additive enabled",
        legacy_both_builtin.bass_boost_enabled
    );
    expect_true(
        "legacy Bass & Treble Boost keeps Treble additive enabled",
        legacy_both_builtin.treble_boost_enabled
    );

    // A customized legacy SRP7 preset is not rewritten. Its old zero-band
    // behavior is retained, and permissions are inferred per configured band.
    const auto legacy_custom_one_band = migrate_legacy_adaptive_boost(
        true, 75.0, 0.0, 30.0, 20.0, 0.0, 85.0, 1.0,
        true, true, true, true, 0.0
    );
    expect_true(
        "custom legacy preset retains Bass additive permission",
        legacy_custom_one_band.bass_boost_enabled
    );
    expect_false(
        "custom legacy zero-Clarity preset does not gain Treble permission",
        legacy_custom_one_band.treble_boost_enabled
    );
    expect_false(
        "custom legacy preset is not treated as exact built-in",
        legacy_custom_one_band.restore_both_auto_bands
    );

    const auto legacy_marker_off = migrate_legacy_adaptive_boost(
        false, 100.0, 100.0, 0.0, 0.0, 0.0, 100.0, 0.0,
        true, true, true, true, 0.0
    );
    expect_false(
        "legacy marker OFF remains additive-boost OFF",
        legacy_marker_off.bass_boost_enabled ||
            legacy_marker_off.treble_boost_enabled
    );
    expect_false(
        "legacy marker OFF does not trigger built-in migration",
        legacy_marker_off.restore_both_auto_bands
    );

    // Exact matching includes all non-band fields; customized values must not
    // accidentally trigger the automatic-band restoration migration.
    const auto legacy_modified_builtin = migrate_legacy_adaptive_boost(
        true, 100.0, 0.0, 0.0, 1.0, 0.0, 100.0, 0.0,
        true, true, true, true, 0.0
    );
    expect_false(
        "modified legacy preset is not exact built-in signature",
        legacy_modified_builtin.restore_both_auto_bands
    );

    std::cout << "All adaptive additive boost tests passed.\n";
    return 0;
}
