#pragma once

#include <algorithm>

namespace sonic_refiner::detail {

// Ordinary adaptive presets pass no additive amount. Only the three dedicated
// Adaptive Boost presets opt into the globally configured Bass / Treble values.
inline int adaptive_boost_amount_for_preset(
    bool adaptive_boost_preset,
    int configured_tenths_db
) noexcept {
    if (!adaptive_boost_preset) {
        return 0;
    }

    return std::clamp(configured_tenths_db, 0, 60);
}

// Applies the user-configured additive boost for an opted-in Adaptive Boost
// preset whenever Adaptive Tone Balance and the corresponding Depth/Clarity
// band are enabled, even when analysis currently requests no correction. A zero
// band limit intentionally keeps that band disabled. The regular correction is first
// limited by the Depth/Clarity setting, then the additive amount is applied;
// the combined result is constrained by
// the existing absolute ceiling. Master Strength scales the final gain.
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
