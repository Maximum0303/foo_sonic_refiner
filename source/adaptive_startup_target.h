#pragma once

#include <algorithm>

namespace sonic_refiner::detail {

// Advance an ATB startup target only when the analysis history confirms a
// shortage. The target is bounded by the latest candidate, and its increase
// is limited independently from the applied DSP gain slew.
inline double update_adaptive_startup_target(
    double current_target,
    double candidate_target,
    double shortage_fraction,
    double absolute_maximum,
    double increase_fraction,
    double release_fraction,
    double maximum_increment
) noexcept {
    const double current = (std::clamp)(
        current_target,
        0.0,
        absolute_maximum
    );
    const double candidate = (std::clamp)(
        candidate_target,
        0.0,
        absolute_maximum
    );

    if (shortage_fraction >= increase_fraction) {
        return (std::min)(
            candidate,
            current + (std::max)(0.0, maximum_increment)
        );
    }

    if (shortage_fraction < release_fraction) {
        return 0.0;
    }

    // Preserve hysteresis: do not increase in the middle band, but do not
    // retain a target above the latest calculated requirement.
    return (std::min)(current, candidate);
}

} // namespace sonic_refiner::detail
