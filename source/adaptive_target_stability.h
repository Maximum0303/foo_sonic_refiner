#pragma once

#include <algorithm>
#include <array>
#include <cstddef>

namespace sonic_refiner::detail {

// Stabilizes normal mid-track ATB target updates after the six-window startup
// gate. Each call represents one newly completed valid 1-second analysis
// window. A three-candidate median rejects isolated candidate spikes, while
// release requires two consecutive windows below the existing release gate.
class adaptive_target_stabilizer {
public:
    static constexpr std::size_t candidate_window_count = 3;
    static constexpr std::size_t release_confirmation_windows = 2;

    void reset() noexcept {
        candidate_history_.fill(0.0);
        candidate_count_ = 0;
        next_candidate_index_ = 0;
        consecutive_release_windows_ = 0;
    }

    double update(
        double current_target,
        double candidate_target,
        double shortage_fraction,
        double absolute_maximum,
        double increase_fraction,
        double release_fraction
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

        push_candidate(candidate);

        if (shortage_fraction >= increase_fraction) {
            consecutive_release_windows_ = 0;
            return median_candidate();
        }

        if (shortage_fraction < release_fraction) {
            if (consecutive_release_windows_ <
                release_confirmation_windows) {
                ++consecutive_release_windows_;
            }

            if (consecutive_release_windows_ >=
                release_confirmation_windows) {
                clear_candidate_history();
                return 0.0;
            }

            return current;
        }

        // The hysteresis band keeps the current target, but interrupts a
        // sequence of low-shortage windows so isolated dips cannot release it.
        consecutive_release_windows_ = 0;
        return current;
    }

private:
    void push_candidate(double candidate) noexcept {
        candidate_history_[next_candidate_index_] = candidate;
        next_candidate_index_ =
            (next_candidate_index_ + 1) % candidate_window_count;

        if (candidate_count_ < candidate_window_count) {
            ++candidate_count_;
        }
    }

    double median_candidate() const noexcept {
        if (candidate_count_ == 0) {
            return 0.0;
        }

        std::array<double, candidate_window_count> values{};
        for (std::size_t index = 0;
             index < candidate_count_;
             ++index) {
            values[index] = candidate_history_[index];
        }

        std::sort(
            values.begin(),
            values.begin() + candidate_count_
        );

        const std::size_t middle = candidate_count_ / 2;
        if ((candidate_count_ % 2) != 0) {
            return values[middle];
        }

        return (values[middle - 1] + values[middle]) * 0.5;
    }

    void clear_candidate_history() noexcept {
        candidate_history_.fill(0.0);
        candidate_count_ = 0;
        next_candidate_index_ = 0;
    }

    std::array<double, candidate_window_count> candidate_history_{};
    std::size_t candidate_count_ = 0;
    std::size_t next_candidate_index_ = 0;
    std::size_t consecutive_release_windows_ = 0;
};

} // namespace sonic_refiner::detail
