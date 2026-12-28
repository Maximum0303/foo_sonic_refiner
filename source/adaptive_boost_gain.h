#pragma once

#include <algorithm>
#include <cmath>

namespace sonic_refiner::detail {

// The additive Bass and Treble controls are independent. Each dedicated
// Adaptive Boost preset opts into only the corresponding band(s).
inline int adaptive_boost_amount_for_band(
    bool band_boost_enabled,
    int configured_tenths_db
) noexcept {
    if (!band_boost_enabled) {
        return 0;
    }

    return std::clamp(configured_tenths_db, 0, 60);
}

struct legacy_adaptive_boost_migration {
    bool bass_boost_enabled = false;
    bool treble_boost_enabled = false;
    bool restore_both_auto_bands = false;
};

// v1.7.1 stored one shared opt-in marker. For ordinary custom presets, retain
// the old effective behavior by deriving permission from each band's
// configured Depth / Clarity value. The three exact built-in signatures are
// upgraded so both Auto Low and Auto High remain enabled in v1.7.2.
inline legacy_adaptive_boost_migration migrate_legacy_adaptive_boost(
    bool legacy_marker,
    double depth,
    double clarity,
    double width,
    double ambience,
    double reverb,
    double master_strength,
    double output_gain_db,
    bool auto_headroom,
    bool level_matched_bypass,
    bool enabled,
    bool adaptive_tone_balance,
    double crossfeed
) noexcept {
    if (!legacy_marker) {
        return {};
    }

    constexpr double tolerance = 0.001;
    const auto same = [tolerance](double left, double right) noexcept {
        return std::abs(left - right) <= tolerance;
    };

    const bool exact_dedicated_signature =
        adaptive_tone_balance &&
        auto_headroom &&
        level_matched_bypass &&
        enabled &&
        same(width, 0.0) &&
        same(ambience, 0.0) &&
        same(reverb, 0.0) &&
        same(master_strength, 100.0) &&
        same(output_gain_db, 0.0) &&
        same(crossfeed, 0.0) &&
        (
            (same(depth, 100.0) && same(clarity, 0.0)) ||
            (same(depth, 0.0) && same(clarity, 100.0)) ||
            (same(depth, 100.0) && same(clarity, 100.0))
        );

    if (exact_dedicated_signature) {
        return {
            same(depth, 100.0),
            same(clarity, 100.0),
            true
        };
    }

    return {
        depth > 0.0,
        clarity > 0.0,
        false
    };
}

// Applies the independent additive amount while the adaptive processor and
// corresponding Depth / Clarity band are enabled. A zero band limit keeps
// that band disabled. The regular correction is limited first, then the
// additive amount is applied; the combined result remains constrained by the
// existing absolute ceiling. Master Strength scales the final gain.
inline double adaptive_boost_gain_db(
    double required_gain_db,
    double band_limit_db,
    int additive_boost_tenths_db,
    double absolute_maximum_db,
    double master_factor
) noexcept {
    const double safe_absolute_maximum = (std::max)(
        0.0,
        absolute_maximum_db
    );
    const double safe_band_limit = std::clamp(
        band_limit_db,
        0.0,
        safe_absolute_maximum
    );

    // A zero Depth / Clarity limit means this band is intentionally disabled.
    // Do not let the global additive amount turn that band back on.
    if (safe_band_limit <= 0.0 || safe_absolute_maximum <= 0.0) {
        return 0.0;
    }

    const double base_gain = std::clamp(
        (std::min)(required_gain_db, safe_band_limit),
        0.0,
        safe_absolute_maximum
    );

    const int safe_boost_tenths_db = std::clamp(
        additive_boost_tenths_db,
        0,
        60
    );
    const double combined_gain = (std::min)(
        base_gain +
            static_cast<double>(safe_boost_tenths_db) * 0.1,
        safe_absolute_maximum
    );
    const double safe_master_factor = std::clamp(
        master_factor,
        0.0,
        1.0
    );

    return combined_gain * safe_master_factor;
}

} // namespace sonic_refiner::detail
