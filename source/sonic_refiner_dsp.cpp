#include "../stdafx.h"
#include "sonic_refiner_dsp.h"
#include "biquad.h"
#include "adaptive_startup_target.h"
#include "adaptive_target_stability.h"
#include "adaptive_boost_gain.h"
#include <iomanip>
#include <functional>
#include <utility>
#include <cstdio>
#include <cwchar>
#include <cstdlib>

#ifdef _WIN32
#include <helpers/DarkMode.h>
#include "resource.h"
#endif

namespace {

constexpr double depth_standard_max_boost_db = 8.0;
constexpr double depth_extreme_max_boost_db = 15.0;
constexpr double depth_shelf_frequency_hz = 120.0;
// Development experiment: when Adaptive Tone Balance is enabled,
// preserve the dry signal and add only a filtered 60-180 Hz Bass-band
// component. Manual/fixed Depth remains the legacy 120 Hz shelf.
constexpr double adaptive_depth_band_highpass_frequency_hz = 60.0;
constexpr double adaptive_depth_band_lowpass_frequency_hz = 180.0;
constexpr double adaptive_depth_band_q =
    0.7071067811865476;

constexpr double clarity_standard_max_boost_db = 7.0;
constexpr double clarity_extreme_max_boost_db = 15.0;
constexpr double clarity_shelf_frequency_hz = 3500.0;

constexpr double width_standard_maximum_side_gain = 3.5;
constexpr double width_extreme_maximum_side_gain = 6.0;
constexpr double width_low_frequency_protection_hz = 180.0;

constexpr double ambience_standard_maximum_wet_mix = 0.55;
constexpr double ambience_extreme_maximum_wet_mix = 0.85;
constexpr double ambience_standard_maximum_dry_reduction = 0.18;
constexpr double ambience_extreme_maximum_dry_reduction = 0.28;
constexpr double ambience_first_reflection_ms = 11.0;
constexpr double ambience_second_reflection_ms = 19.0;

// v0.8.0 late-reverb stage. Ambience remains the legacy early-reflection
// processor; Reverb adds a decaying feedback tail after Ambience.
constexpr double reverb_maximum_wet_mix = 0.34;
constexpr double reverb_minimum_decay_seconds = 0.25;
constexpr double reverb_maximum_decay_seconds = 4.25;
constexpr double reverb_feedback_damping = 0.42;
constexpr double reverb_tail_peak_threshold = 0.00003;
constexpr double reverb_tail_extra_seconds = 0.35;
constexpr double reverb_comb_delay_ms[] = { 29.7, 37.1, 41.1, 43.7 };
constexpr std::size_t reverb_comb_count =
    sizeof(reverb_comb_delay_ms) / sizeof(reverb_comb_delay_ms[0]);

constexpr double auto_headroom_ceiling = 0.98;
constexpr double auto_headroom_peak_release_seconds = 0.03;
constexpr double auto_headroom_detector_attack_seconds = 0.08;
constexpr double auto_headroom_detector_release_seconds = 0.20;
constexpr double auto_headroom_gain_attack_seconds = 0.15;
constexpr double auto_headroom_gain_release_seconds = 0.45;

constexpr double level_match_meter_seconds = 0.75;
constexpr double level_match_attack_seconds = 0.10;
constexpr double level_match_release_seconds = 0.80;
constexpr double level_match_minimum_gain = 0.25;
constexpr double level_match_silence_power = 1.0e-10;

constexpr double output_gain_minimum_db = -12.0;
constexpr double output_gain_maximum_db = 6.0;
constexpr double output_gain_step_db = 0.5;

constexpr double two_pi = 6.283185307179586476925286766559;

// v0.5.0 formal release baseline. Audio and persistence behavior are unchanged from the validated release candidate.
// Shared diagnostic helper retained for the internal analyzers.
constexpr double adaptive_low_minimum_hz = 60.0;
constexpr double adaptive_low_maximum_hz = 250.0;
constexpr double adaptive_mid_minimum_hz = 300.0;
constexpr double adaptive_mid_maximum_hz = 2000.0;
constexpr double adaptive_high_minimum_hz = 3500.0;
constexpr double adaptive_high_maximum_hz = 10000.0;
constexpr double adaptive_high_minimum_usable_upper_hz = 6000.0;

// Bass/Body is the active Adaptive Tone Balance Low decision metric.
// L/M and Body/Core remain internal analysis values.
constexpr double adaptive_bass_minimum_hz = 60.0;
constexpr double adaptive_bass_maximum_hz = 180.0;
constexpr double adaptive_body_minimum_hz = 200.0;
constexpr double adaptive_body_maximum_hz = 500.0;
constexpr double adaptive_core_minimum_hz = 500.0;
constexpr double adaptive_core_maximum_hz = 2000.0;

// Presence/Treble split used by the combined Adaptive Tone Balance High decision.
constexpr double diagnostic_presence_minimum_hz = 2000.0;
constexpr double diagnostic_presence_maximum_hz = 5000.0;
constexpr double diagnostic_treble_minimum_hz = 5000.0;
constexpr double diagnostic_treble_maximum_hz = 10000.0;
constexpr double diagnostic_treble_minimum_usable_upper_hz = 6000.0;

constexpr double adaptive_bass_body_target_db = 6.5;
constexpr double adaptive_high_target_db = -6.0;
constexpr double adaptive_tolerance_db = 1.5;

// Validated Auto High demand map.
//
// Keep the existing H/M shortage gate, but once at least six valid T/P
// windows are available, use both H/M and T/P to choose how strongly the
// deficient High region should be restored.
//
// Gentle correction is approximately the Clarity 45% result used during
// listening tests. Extra correction is allowed only when both H/M and T/P
// indicate a deeper deficiency. The final result is never allowed to exceed
// the legacy H/M-derived shortage estimate or the absolute Auto High cap.
constexpr double adaptive_high_combined_gentle_db = 3.2;
constexpr double adaptive_high_hm_severity_start_db = -13.0;
constexpr double adaptive_high_hm_severity_full_db = -16.0;
constexpr double adaptive_high_tp_severity_start_db = -5.0;
constexpr double adaptive_high_tp_severity_full_db = -7.5;

constexpr double adaptive_depth_absolute_maximum_db = 15.0;
constexpr double adaptive_clarity_absolute_maximum_db = 15.0;
constexpr double adaptive_analysis_window_seconds = 1.0;
constexpr std::size_t adaptive_history_windows = 12;
constexpr std::size_t adaptive_minimum_valid_windows = 6;
// During startup, add correction only as successive valid windows confirm a
// shortage. At 4.0 dB per 1-second window, a sustained +15 dB requirement can
// be reached by the fourth valid window without applying the full first-window
// estimate immediately. The actual gain slew remains independently limited.
constexpr double adaptive_startup_target_rise_db_per_second = 4.0;
constexpr double adaptive_shortage_increase_fraction = 0.70;
constexpr double adaptive_shortage_release_fraction = 0.40;

// Faster upward ATB correction; downward release remains deliberately gentle.
constexpr double adaptive_gain_increase_db_per_second = 8.0;
constexpr double adaptive_gain_decrease_db_per_second = 1.0;
constexpr double adaptive_reset_transition_seconds = 0.18;
constexpr double adaptive_input_gate_power =
    3.162277660168379e-6; // 10^(-55 / 10)

enum class adaptive_runtime_state : int {
    off = 0,
    waiting = 1,
    analyzing = 2,
    active = 3
};

// Runtime-only values used by the settings UI and A/B warm-start handoff.
// They are deliberately not serialized.
std::atomic<int> g_adaptive_runtime_state{
    static_cast<int>(adaptive_runtime_state::off)
};
std::atomic<int> g_adaptive_runtime_depth_tenths_db{0};
std::atomic<int> g_adaptive_runtime_clarity_tenths_db{0};

// Global Adaptive Tone Balance additive boosts. These are intentionally
// independent of DSP presets and are persisted by dedicated cfg_string values.
constexpr int adaptive_boost_default_tenths_db = 20;
constexpr int adaptive_boost_maximum_tenths_db = 60;
std::atomic<int> g_adaptive_bass_boost_tenths_db{
    adaptive_boost_default_tenths_db
};
std::atomic<int> g_adaptive_treble_boost_tenths_db{
    adaptive_boost_default_tenths_db
};

// v0.9.0-dev.1: runtime-only values for the independent Processing Monitor.
// These values are deliberately kept outside presets/config serialization.
std::atomic<int> g_monitor_auto_headroom_tenths_db{0};
std::atomic<int> g_monitor_level_match_tenths_db{0};
std::atomic<bool> g_monitor_playback_active{false};
std::atomic<bool> g_monitor_playback_paused{false};

// UI-only guard for playback discontinuities.  The audio processor can retain
// the previous gain very briefly for a click-free transition, but the settings
// dialog must not present that previous-track value as a result for the new
// track.  This flag is runtime-only and is never serialized.
std::atomic<bool> g_adaptive_ui_analysis_pending{false};
// Playback callbacks increment this generation on a new track or seek.
// The audio processor consumes the generation and performs the same runtime
// analysis reset even when foobar2000 does not deliver the discontinuity to
// this DSP through the same path/timing as a normal end-of-track marker.
// Runtime-only; never serialized.
std::atomic<std::uint64_t> g_adaptive_playback_discontinuity_generation{0};

// Development-only diagnostic snapshot. The entire diagnostic set is packed
// into one 64-bit atomic value so that the settings UI can never combine
// L/M, Bass/Body, Body/Core, H/M, shortage rates, or history count from different
// analysis updates. This is runtime-only and is never serialized.
struct adaptive_diagnostic_snapshot_values {
    bool valid = false;
    int low_mid_tenths_db = 0;
    int bass_body_tenths_db = 0;
    int body_core_tenths_db = 0;
    int high_mid_tenths_db = 0;
    int low_shortage_percent = 0;
    int high_shortage_percent = 0;
    int history_count = 0;
    bool high_enabled = true;
};

constexpr unsigned adaptive_diagnostic_db_bits = 10;
constexpr unsigned adaptive_diagnostic_db_mask =
    (1u << adaptive_diagnostic_db_bits) - 1u;
constexpr int adaptive_diagnostic_db_bias = 512;

unsigned encode_adaptive_diagnostic_db(int tenths_db) noexcept {
    const int clamped = std::clamp(tenths_db, -512, 511);
    return static_cast<unsigned>(
        clamped + adaptive_diagnostic_db_bias
    );
}

int decode_adaptive_diagnostic_db(unsigned encoded) noexcept {
    return static_cast<int>(encoded) -
        adaptive_diagnostic_db_bias;
}

std::uint64_t pack_adaptive_diagnostic_snapshot(
    const adaptive_diagnostic_snapshot_values& value
) noexcept {
    const std::uint64_t low =
        encode_adaptive_diagnostic_db(
            value.low_mid_tenths_db
        );
    const std::uint64_t bass_body =
        encode_adaptive_diagnostic_db(
            value.bass_body_tenths_db
        );
    const std::uint64_t body =
        encode_adaptive_diagnostic_db(
            value.body_core_tenths_db
        );
    const std::uint64_t high =
        encode_adaptive_diagnostic_db(
            value.high_mid_tenths_db
        );
    const std::uint64_t low_shortage =
        static_cast<std::uint64_t>(
            std::clamp(value.low_shortage_percent, 0, 100)
        );
    const std::uint64_t high_shortage =
        static_cast<std::uint64_t>(
            std::clamp(value.high_shortage_percent, 0, 100)
        );
    const std::uint64_t history =
        static_cast<std::uint64_t>(
            std::clamp(value.history_count, 0, 15)
        );

    std::uint64_t packed = 0;
    packed |= low;
    packed |= body << 10;
    packed |= high << 20;
    packed |= low_shortage << 30;
    packed |= high_shortage << 37;
    packed |= history << 44;

    if (value.high_enabled) {
        packed |= (std::uint64_t{1} << 48);
    }
    if (value.valid) {
        packed |= (std::uint64_t{1} << 49);
    }

    packed |= bass_body << 50;

    return packed;
}

adaptive_diagnostic_snapshot_values
unpack_adaptive_diagnostic_snapshot(
    std::uint64_t packed
) noexcept {
    adaptive_diagnostic_snapshot_values value;

    value.low_mid_tenths_db =
        decode_adaptive_diagnostic_db(
            static_cast<unsigned>(
                packed & adaptive_diagnostic_db_mask
            )
        );
    value.bass_body_tenths_db =
        decode_adaptive_diagnostic_db(
            static_cast<unsigned>(
                (packed >> 50) &
                adaptive_diagnostic_db_mask
            )
        );
    value.body_core_tenths_db =
        decode_adaptive_diagnostic_db(
            static_cast<unsigned>(
                (packed >> 10) &
                adaptive_diagnostic_db_mask
            )
        );
    value.high_mid_tenths_db =
        decode_adaptive_diagnostic_db(
            static_cast<unsigned>(
                (packed >> 20) &
                adaptive_diagnostic_db_mask
            )
        );
    value.low_shortage_percent =
        static_cast<int>((packed >> 30) & 0x7Fu);
    value.high_shortage_percent =
        static_cast<int>((packed >> 37) & 0x7Fu);
    value.history_count =
        static_cast<int>((packed >> 44) & 0x0Fu);
    value.high_enabled =
        ((packed >> 48) & 0x01u) != 0;
    value.valid =
        ((packed >> 49) & 0x01u) != 0;

    return value;
}

std::atomic<std::uint64_t> g_adaptive_diagnostic_snapshot{0};

// dev.19 diagnostic-only H/M stability snapshot.
// The H/M median, MAD, shortage percentage, and history count are packed
// together so the UI cannot combine values from different analysis updates.
struct adaptive_high_stability_snapshot_values {
    bool valid = false;
    bool enabled = false;
    int high_mid_tenths_db = 0;
    int high_mad_tenths_db = 0;
    int high_candidate_tenths_db = 0;
    int high_shortage_percent = 0;
    int history_count = 0;
};

std::uint64_t pack_adaptive_high_stability_snapshot(
    const adaptive_high_stability_snapshot_values& value
) noexcept {
    std::uint64_t packed = 0;

    packed |= static_cast<std::uint64_t>(
        encode_adaptive_diagnostic_db(
            value.high_mid_tenths_db
        )
    );
    packed |= static_cast<std::uint64_t>(
        encode_adaptive_diagnostic_db(
            value.high_mad_tenths_db
        )
    ) << 10;
    packed |= static_cast<std::uint64_t>(
        std::clamp(value.high_shortage_percent, 0, 100)
    ) << 20;
    packed |= static_cast<std::uint64_t>(
        std::clamp(value.history_count, 0, 15)
    ) << 27;

    if (value.enabled) {
        packed |= (std::uint64_t{1} << 31);
    }
    if (value.valid) {
        packed |= (std::uint64_t{1} << 32);
    }

    packed |= static_cast<std::uint64_t>(
        encode_adaptive_diagnostic_db(
            value.high_candidate_tenths_db
        )
    ) << 33;

    return packed;
}

adaptive_high_stability_snapshot_values
unpack_adaptive_high_stability_snapshot(
    std::uint64_t packed
) noexcept {
    adaptive_high_stability_snapshot_values value;

    value.high_mid_tenths_db =
        decode_adaptive_diagnostic_db(
            static_cast<unsigned>(
                packed & adaptive_diagnostic_db_mask
            )
        );
    value.high_mad_tenths_db =
        decode_adaptive_diagnostic_db(
            static_cast<unsigned>(
                (packed >> 10) &
                adaptive_diagnostic_db_mask
            )
        );
    value.high_shortage_percent =
        static_cast<int>((packed >> 20) & 0x7Fu);
    value.history_count =
        static_cast<int>((packed >> 27) & 0x0Fu);
    value.enabled =
        ((packed >> 31) & 0x01u) != 0;
    value.valid =
        ((packed >> 32) & 0x01u) != 0;
    value.high_candidate_tenths_db =
        decode_adaptive_diagnostic_db(
            static_cast<unsigned>(
                (packed >> 33) &
                adaptive_diagnostic_db_mask
            )
        );

    return value;
}

std::atomic<std::uint64_t>
    g_adaptive_high_stability_snapshot{0};


// Development-only paired diagnostic for measuring the actual tonal change
// produced by the Depth/Clarity filter stage. The input and post-tone values
// are accumulated from the same frames and published together so Delta is
// always derived from a coherent pair.
struct tone_bass_body_comparison_snapshot_values {
    bool valid = false;
    int input_tenths_db = 0;
    int post_tenths_db = 0;
    int history_count = 0;
};

std::uint32_t pack_tone_bass_body_comparison_snapshot(
    const tone_bass_body_comparison_snapshot_values& value
) noexcept {
    std::uint32_t packed = 0;

    packed |= static_cast<std::uint32_t>(
        encode_adaptive_diagnostic_db(
            value.input_tenths_db
        )
    );
    packed |= static_cast<std::uint32_t>(
        encode_adaptive_diagnostic_db(
            value.post_tenths_db
        )
    ) << 10;
    packed |= static_cast<std::uint32_t>(
        std::clamp(value.history_count, 0, 15)
    ) << 20;

    if (value.valid) {
        packed |= (std::uint32_t{1} << 24);
    }

    return packed;
}

tone_bass_body_comparison_snapshot_values
unpack_tone_bass_body_comparison_snapshot(
    std::uint32_t packed
) noexcept {
    tone_bass_body_comparison_snapshot_values value;

    value.input_tenths_db =
        decode_adaptive_diagnostic_db(
            static_cast<unsigned>(
                packed & adaptive_diagnostic_db_mask
            )
        );
    value.post_tenths_db =
        decode_adaptive_diagnostic_db(
            static_cast<unsigned>(
                (packed >> 10) &
                adaptive_diagnostic_db_mask
            )
        );
    value.history_count =
        static_cast<int>((packed >> 20) & 0x0Fu);
    value.valid =
        ((packed >> 24) & 0x01u) != 0;

    return value;
}

std::atomic<std::uint32_t>
    g_tone_bass_body_comparison_snapshot{0};

// dev.18 diagnostic-only High-detail snapshot.
// Packed independently from the adaptive decision snapshot so no existing
// automatic correction logic or its coherent snapshot format is changed.
struct tone_treble_presence_snapshot_values {
    bool valid = false;
    bool enabled = false;
    int treble_presence_tenths_db = 0;
    int treble_presence_mad_tenths_db = 0;
    int presence_mid_tenths_db = 0;
    int high_crest_tenths_db = 0;
    int history_count = 0;
};

std::uint64_t pack_tone_treble_presence_snapshot(
    const tone_treble_presence_snapshot_values& value
) noexcept {
    std::uint64_t packed = 0;

    packed |= static_cast<std::uint64_t>(
        encode_adaptive_diagnostic_db(
            value.treble_presence_tenths_db
        )
    );
    packed |= static_cast<std::uint64_t>(
        encode_adaptive_diagnostic_db(
            value.presence_mid_tenths_db
        )
    ) << 10;
    packed |= static_cast<std::uint64_t>(
        encode_adaptive_diagnostic_db(
            value.high_crest_tenths_db
        )
    ) << 20;
    packed |= static_cast<std::uint64_t>(
        std::clamp(value.history_count, 0, 15)
    ) << 30;

    if (value.enabled) {
        packed |= (std::uint64_t{1} << 34);
    }
    if (value.valid) {
        packed |= (std::uint64_t{1} << 35);
    }

    packed |= static_cast<std::uint64_t>(
        encode_adaptive_diagnostic_db(
            value.treble_presence_mad_tenths_db
        )
    ) << 36;

    return packed;
}

tone_treble_presence_snapshot_values
unpack_tone_treble_presence_snapshot(
    std::uint64_t packed
) noexcept {
    tone_treble_presence_snapshot_values value;

    value.treble_presence_tenths_db =
        decode_adaptive_diagnostic_db(
            static_cast<unsigned>(
                packed & adaptive_diagnostic_db_mask
            )
        );
    value.presence_mid_tenths_db =
        decode_adaptive_diagnostic_db(
            static_cast<unsigned>(
                (packed >> 10) &
                adaptive_diagnostic_db_mask
            )
        );
    value.high_crest_tenths_db =
        decode_adaptive_diagnostic_db(
            static_cast<unsigned>(
                (packed >> 20) &
                adaptive_diagnostic_db_mask
            )
        );
    value.history_count =
        static_cast<int>((packed >> 30) & 0x0Fu);
    value.enabled =
        ((packed >> 34) & 0x01u) != 0;
    value.valid =
        ((packed >> 35) & 0x01u) != 0;
    value.treble_presence_mad_tenths_db =
        decode_adaptive_diagnostic_db(
            static_cast<unsigned>(
                (packed >> 36) &
                adaptive_diagnostic_db_mask
            )
        );

    return value;
}

std::atomic<std::uint64_t>
    g_tone_treble_presence_snapshot{0};

std::atomic<int> g_adaptive_warm_required_depth_tenths_db{0};
std::atomic<int> g_adaptive_warm_required_clarity_tenths_db{0};
std::atomic<bool> g_adaptive_warm_valid{false};
std::atomic<bool> g_adaptive_ab_analysis_requested{false};
std::atomic<int> g_last_tone_depth_tenths_db{0};
std::atomic<int> g_last_tone_clarity_tenths_db{0};
std::atomic<bool> g_last_tone_gain_valid{false};
std::atomic<bool> g_last_tone_was_adaptive{false};

int db_to_tenths(double value) noexcept {
    if (!std::isfinite(value)) {
        return 0;
    }
    return static_cast<int>(std::lround(value * 10.0));
}

double tenths_to_db(int value) noexcept {
    return static_cast<double>(value) / 10.0;
}

int linear_gain_to_tenths_db(double gain) noexcept {
    if (!std::isfinite(gain) || gain >= 0.999999) {
        return 0;
    }

    const double safe_gain = std::clamp(
        gain,
        1.0e-6,
        1.0
    );
    return db_to_tenths(20.0 * std::log10(safe_gain));
}

void publish_adaptive_runtime(
    adaptive_runtime_state state,
    double depth_db,
    double clarity_db
) noexcept {
    g_adaptive_runtime_depth_tenths_db.store(
        db_to_tenths(depth_db),
        std::memory_order_relaxed
    );
    g_adaptive_runtime_clarity_tenths_db.store(
        db_to_tenths(clarity_db),
        std::memory_order_relaxed
    );
    g_adaptive_runtime_state.store(
        static_cast<int>(state),
        std::memory_order_relaxed
    );
}

void mark_adaptive_playback_discontinuity() noexcept {
    g_adaptive_playback_discontinuity_generation.fetch_add(
        1,
        std::memory_order_release
    );

    const adaptive_runtime_state state =
        static_cast<adaptive_runtime_state>(
            g_adaptive_runtime_state.load(
                std::memory_order_relaxed
            )
        );

    if (state != adaptive_runtime_state::off) {
        g_adaptive_ui_analysis_pending.store(
            true,
            std::memory_order_release
        );
        g_adaptive_runtime_state.store(
            static_cast<int>(adaptive_runtime_state::analyzing),
            std::memory_order_relaxed
        );
    }
}

class adaptive_playback_discontinuity_callback
    : public play_callback_static {
public:
    unsigned get_flags() override {
        return flag_on_playback_starting |
            flag_on_playback_new_track |
            flag_on_playback_stop |
            flag_on_playback_seek |
            flag_on_playback_pause;
    }

    void on_playback_starting(
        play_control::t_track_command,
        bool paused
    ) noexcept override {
        g_monitor_playback_active.store(
            true,
            std::memory_order_relaxed
        );
        g_monitor_playback_paused.store(
            paused,
            std::memory_order_relaxed
        );
    }

    void on_playback_new_track(
        metadb_handle_ptr
    ) noexcept override {
        g_monitor_playback_active.store(
            true,
            std::memory_order_relaxed
        );
        mark_adaptive_playback_discontinuity();
    }

    void on_playback_stop(
        play_control::t_stop_reason
    ) noexcept override {
        g_monitor_playback_active.store(
            false,
            std::memory_order_relaxed
        );
        g_monitor_playback_paused.store(
            false,
            std::memory_order_relaxed
        );
        g_monitor_auto_headroom_tenths_db.store(
            0,
            std::memory_order_relaxed
        );
        g_monitor_level_match_tenths_db.store(
            0,
            std::memory_order_relaxed
        );
    }

    void on_playback_seek(double) noexcept override {
        mark_adaptive_playback_discontinuity();
    }

    void on_playback_pause(bool paused) noexcept override {
        g_monitor_playback_paused.store(
            paused,
            std::memory_order_relaxed
        );
    }

    void on_playback_edited(
        metadb_handle_ptr
    ) noexcept override {}

    void on_playback_dynamic_info(
        const file_info&
    ) noexcept override {}

    void on_playback_dynamic_info_track(
        const file_info&
    ) noexcept override {}

    void on_playback_time(double) noexcept override {}

    void on_volume_change(float) noexcept override {}
};

static play_callback_static_factory_t<
    adaptive_playback_discontinuity_callback
> g_adaptive_playback_discontinuity_callback_factory;

void clear_adaptive_diagnostics() noexcept {
    g_adaptive_diagnostic_snapshot.store(
        0,
        std::memory_order_release
    );
    g_adaptive_high_stability_snapshot.store(
        0,
        std::memory_order_release
    );
}

void clear_tone_bass_body_comparison_diagnostics() noexcept {
    g_tone_bass_body_comparison_snapshot.store(
        0,
        std::memory_order_release
    );
}

void clear_tone_treble_presence_diagnostics() noexcept {
    g_tone_treble_presence_snapshot.store(
        0,
        std::memory_order_release
    );
}

void publish_tone_treble_presence_diagnostics(
    double treble_presence_db,
    double treble_presence_mad_db,
    double presence_mid_db,
    double high_crest_db,
    std::size_t history_count,
    bool enabled
) noexcept {
    tone_treble_presence_snapshot_values snapshot;
    snapshot.valid = true;
    snapshot.enabled = enabled;
    snapshot.treble_presence_tenths_db =
        db_to_tenths(treble_presence_db);
    snapshot.treble_presence_mad_tenths_db =
        db_to_tenths(treble_presence_mad_db);
    snapshot.presence_mid_tenths_db =
        db_to_tenths(presence_mid_db);
    snapshot.high_crest_tenths_db =
        db_to_tenths(high_crest_db);
    snapshot.history_count =
        static_cast<int>(history_count);

    g_tone_treble_presence_snapshot.store(
        pack_tone_treble_presence_snapshot(snapshot),
        std::memory_order_release
    );
}

void publish_adaptive_high_stability_diagnostics(
    double high_mid_db,
    double high_mad_db,
    double high_candidate_db,
    double high_shortage_fraction,
    std::size_t history_count,
    bool enabled
) noexcept {
    adaptive_high_stability_snapshot_values snapshot;
    snapshot.valid = true;
    snapshot.enabled = enabled;
    snapshot.high_mid_tenths_db =
        db_to_tenths(high_mid_db);
    snapshot.high_mad_tenths_db =
        db_to_tenths(high_mad_db);
    snapshot.high_candidate_tenths_db =
        db_to_tenths(high_candidate_db);
    snapshot.high_shortage_percent =
        static_cast<int>(std::lround(
            std::clamp(
                high_shortage_fraction,
                0.0,
                1.0
            ) * 100.0
        ));
    snapshot.history_count =
        static_cast<int>(history_count);

    g_adaptive_high_stability_snapshot.store(
        pack_adaptive_high_stability_snapshot(snapshot),
        std::memory_order_release
    );
}

void publish_tone_bass_body_comparison_diagnostics(
    double input_bass_body_db,
    double post_bass_body_db,
    std::size_t history_count
) noexcept {
    tone_bass_body_comparison_snapshot_values snapshot;
    snapshot.valid = true;
    snapshot.input_tenths_db =
        db_to_tenths(input_bass_body_db);
    snapshot.post_tenths_db =
        db_to_tenths(post_bass_body_db);
    snapshot.history_count =
        static_cast<int>(history_count);

    g_tone_bass_body_comparison_snapshot.store(
        pack_tone_bass_body_comparison_snapshot(snapshot),
        std::memory_order_release
    );
}

void publish_adaptive_diagnostics(
    double low_mid_db,
    double bass_body_db,
    double body_core_db,
    double high_mid_db,
    double low_shortage_fraction,
    double high_shortage_fraction,
    std::size_t history_count,
    bool high_enabled
) noexcept {
    adaptive_diagnostic_snapshot_values snapshot;
    snapshot.valid = true;
    snapshot.low_mid_tenths_db =
        db_to_tenths(low_mid_db);
    snapshot.bass_body_tenths_db =
        db_to_tenths(bass_body_db);
    snapshot.body_core_tenths_db =
        db_to_tenths(body_core_db);
    snapshot.high_mid_tenths_db =
        db_to_tenths(high_mid_db);
    snapshot.low_shortage_percent =
        static_cast<int>(std::lround(
            std::clamp(
                low_shortage_fraction,
                0.0,
                1.0
            ) * 100.0
        ));
    snapshot.high_shortage_percent =
        static_cast<int>(std::lround(
            std::clamp(
                high_shortage_fraction,
                0.0,
                1.0
            ) * 100.0
        ));
    snapshot.history_count =
        static_cast<int>(history_count);
    snapshot.high_enabled = high_enabled;

    g_adaptive_diagnostic_snapshot.store(
        pack_adaptive_diagnostic_snapshot(snapshot),
        std::memory_order_release
    );
}

void clear_adaptive_warm_state() noexcept {
    g_adaptive_warm_required_depth_tenths_db.store(
        0,
        std::memory_order_relaxed
    );
    g_adaptive_warm_required_clarity_tenths_db.store(
        0,
        std::memory_order_relaxed
    );
    g_adaptive_warm_valid.store(false, std::memory_order_relaxed);
}

double normalized_parameter(float value) noexcept {
    return std::clamp(
        static_cast<double>(value) / 100.0,
        0.0,
        1.0
    );
}

double expanded_parameter_value(
    float value,
    double standard_maximum,
    double extreme_maximum
) noexcept {
    const double normalized = normalized_parameter(value);

    if (normalized <= 0.60) {
        // Preserve the v0.2.0 response throughout the normal-use range.
        return normalized * standard_maximum;
    }

    if (normalized <= 0.80) {
        const double phase = (normalized - 0.60) / 0.20;
        const double start = standard_maximum * 0.60;
        const double end = extreme_maximum * 0.65;
        return start + ((end - start) * phase);
    }

    const double phase = (normalized - 0.80) / 0.20;
    const double start = extreme_maximum * 0.65;
    return start + ((extreme_maximum - start) * phase);
}

double parameter_to_gain_db(
    float value,
    double standard_maximum_gain_db,
    double extreme_maximum_gain_db
) noexcept {
    return expanded_parameter_value(
        value,
        standard_maximum_gain_db,
        extreme_maximum_gain_db
    );
}

double depth_to_gain_db(float depth) noexcept {
    return parameter_to_gain_db(
        depth,
        depth_standard_max_boost_db,
        depth_extreme_max_boost_db
    );
}

double clarity_to_gain_db(float clarity) noexcept {
    return parameter_to_gain_db(
        clarity,
        clarity_standard_max_boost_db,
        clarity_extreme_max_boost_db
    );
}

double width_to_side_gain(float width) noexcept {
    return 1.0 + expanded_parameter_value(
        width,
        width_standard_maximum_side_gain - 1.0,
        width_extreme_maximum_side_gain - 1.0
    );
}

double ambience_to_wet_mix(float ambience) noexcept {
    return expanded_parameter_value(
        ambience,
        ambience_standard_maximum_wet_mix,
        ambience_extreme_maximum_wet_mix
    );
}

double ambience_to_dry_reduction(float ambience) noexcept {
    return expanded_parameter_value(
        ambience,
        ambience_standard_maximum_dry_reduction,
        ambience_extreme_maximum_dry_reduction
    );
}

double master_strength_factor(float master_strength) noexcept {
    return normalized_parameter(master_strength);
}

double effective_depth_gain_db(
    float depth,
    float master_strength
) noexcept {
    return depth_to_gain_db(depth) *
        master_strength_factor(master_strength);
}

double effective_clarity_gain_db(
    float clarity,
    float master_strength
) noexcept {
    return clarity_to_gain_db(clarity) *
        master_strength_factor(master_strength);
}

double effective_width_side_gain(
    float width,
    float master_strength
) noexcept {
    const double configured_gain = width_to_side_gain(width);
    return 1.0 +
        ((configured_gain - 1.0) *
         master_strength_factor(master_strength));
}

double effective_ambience_wet_mix(
    float ambience,
    float master_strength
) noexcept {
    return ambience_to_wet_mix(ambience) *
        master_strength_factor(master_strength);
}

double effective_ambience_dry_reduction(
    float ambience,
    float master_strength
) noexcept {
    return ambience_to_dry_reduction(ambience) *
        master_strength_factor(master_strength);
}

double reverb_decay_seconds(float reverb) noexcept {
    const double normalized = normalized_parameter(reverb);
    return reverb_minimum_decay_seconds +
        ((reverb_maximum_decay_seconds - reverb_minimum_decay_seconds) *
         std::pow(normalized, 1.5));
}

double effective_reverb_wet_mix(
    float reverb,
    float master_strength
) noexcept {
    return reverb_maximum_wet_mix *
        normalized_parameter(reverb) *
        master_strength_factor(master_strength);
}

double output_gain_to_linear(float output_gain_db) noexcept {
    const double safe_gain_db = std::clamp(
        static_cast<double>(output_gain_db),
        output_gain_minimum_db,
        output_gain_maximum_db
    );

    const double gain = std::pow(10.0, safe_gain_db / 20.0);
    return std::isfinite(gain) ? gain : 1.0;
}

void apply_output_gain(
    audio_sample* data,
    t_size sample_count,
    float output_gain_db
) noexcept {
    if (data == nullptr || sample_count == 0) {
        return;
    }

    const double gain = output_gain_to_linear(output_gain_db);

    if (std::abs(gain - 1.0) <= 1.0e-9) {
        return;
    }

    for (t_size index = 0; index < sample_count; ++index) {
        const double value = static_cast<double>(data[index]);

        if (!std::isfinite(value)) {
            data[index] = static_cast<audio_sample>(0);
            continue;
        }

        data[index] = static_cast<audio_sample>(value * gain);
    }
}


struct adaptive_analysis_channel {
    sonic_refiner::biquad low_highpass;
    sonic_refiner::biquad low_lowpass;
    sonic_refiner::biquad mid_highpass;
    sonic_refiner::biquad mid_lowpass;
    sonic_refiner::biquad bass_highpass;
    sonic_refiner::biquad bass_lowpass;
    sonic_refiner::biquad body_highpass;
    sonic_refiner::biquad body_lowpass;
    sonic_refiner::biquad core_highpass;
    sonic_refiner::biquad core_lowpass;
    sonic_refiner::biquad high_highpass;
    sonic_refiner::biquad high_lowpass;

    void configure(
        double sample_rate,
        double high_upper_hz,
        bool high_enabled
    ) noexcept {
        low_highpass.set_high_pass(
            sample_rate,
            adaptive_low_minimum_hz
        );
        low_lowpass.set_low_pass(
            sample_rate,
            adaptive_low_maximum_hz
        );
        mid_highpass.set_high_pass(
            sample_rate,
            adaptive_mid_minimum_hz
        );
        mid_lowpass.set_low_pass(
            sample_rate,
            adaptive_mid_maximum_hz
        );

        // Diagnostic-only Bass/Body/Core filters.
        bass_highpass.set_high_pass(
            sample_rate,
            adaptive_bass_minimum_hz
        );
        bass_lowpass.set_low_pass(
            sample_rate,
            adaptive_bass_maximum_hz
        );
        body_highpass.set_high_pass(
            sample_rate,
            adaptive_body_minimum_hz
        );
        body_lowpass.set_low_pass(
            sample_rate,
            adaptive_body_maximum_hz
        );
        core_highpass.set_high_pass(
            sample_rate,
            adaptive_core_minimum_hz
        );
        core_lowpass.set_low_pass(
            sample_rate,
            adaptive_core_maximum_hz
        );

        if (high_enabled) {
            high_highpass.set_high_pass(
                sample_rate,
                adaptive_high_minimum_hz
            );
            high_lowpass.set_low_pass(
                sample_rate,
                high_upper_hz
            );
        } else {
            high_highpass.reset();
            high_lowpass.reset();
        }
    }

    void reset() noexcept {
        low_highpass.reset();
        low_lowpass.reset();
        mid_highpass.reset();
        mid_lowpass.reset();
        bass_highpass.reset();
        bass_lowpass.reset();
        body_highpass.reset();
        body_lowpass.reset();
        core_highpass.reset();
        core_lowpass.reset();
        high_highpass.reset();
        high_lowpass.reset();
    }

    double process_low(audio_sample input) noexcept {
        return static_cast<double>(
            low_lowpass.process(
                low_highpass.process(input)
            )
        );
    }

    double process_mid(audio_sample input) noexcept {
        return static_cast<double>(
            mid_lowpass.process(
                mid_highpass.process(input)
            )
        );
    }

    double process_bass(audio_sample input) noexcept {
        return static_cast<double>(
            bass_lowpass.process(
                bass_highpass.process(input)
            )
        );
    }

    double process_body(audio_sample input) noexcept {
        return static_cast<double>(
            body_lowpass.process(
                body_highpass.process(input)
            )
        );
    }

    double process_core(audio_sample input) noexcept {
        return static_cast<double>(
            core_lowpass.process(
                core_highpass.process(input)
            )
        );
    }

    double process_high(audio_sample input) noexcept {
        return static_cast<double>(
            high_lowpass.process(
                high_highpass.process(input)
            )
        );
    }
};

double adaptive_descending_severity(
    double value_db,
    double start_db,
    double full_db
) noexcept {
    if (!std::isfinite(value_db) ||
        !std::isfinite(start_db) ||
        !std::isfinite(full_db) ||
        start_db <= full_db) {
        return 0.0;
    }

    if (value_db >= start_db) {
        return 0.0;
    }
    if (value_db <= full_db) {
        return 1.0;
    }

    return std::clamp(
        (start_db - value_db) /
            (start_db - full_db),
        0.0,
        1.0
    );
}

double adaptive_combined_high_candidate_db(
    double high_mid_db,
    double legacy_high_candidate_db
) noexcept {
    const double legacy_candidate = std::clamp(
        legacy_high_candidate_db,
        0.0,
        adaptive_clarity_absolute_maximum_db
    );

    if (legacy_candidate <= 0.0) {
        return 0.0;
    }

    const tone_treble_presence_snapshot_values
        treble_presence =
            unpack_tone_treble_presence_snapshot(
                g_tone_treble_presence_snapshot.load(
                    std::memory_order_acquire
                )
            );

    // Before the T/P analyzer has a stable six-window history, keep the
    // previous H/M-only behavior. This preserves startup behavior and avoids
    // making an aggressive decision from one or two windows.
    if (!treble_presence.valid ||
        !treble_presence.enabled ||
        treble_presence.history_count <
            static_cast<int>(
                adaptive_minimum_valid_windows
            )) {
        return legacy_candidate;
    }

    // If H/M does not even cross the existing shortage threshold, there is
    // no reason to impose the gentle +3.2 dB floor.
    if (high_mid_db >=
        adaptive_high_target_db -
            adaptive_tolerance_db) {
        return 0.0;
    }

    const double treble_presence_db =
        tenths_to_db(
            treble_presence.treble_presence_tenths_db
        );

    const double hm_severity =
        adaptive_descending_severity(
            high_mid_db,
            adaptive_high_hm_severity_start_db,
            adaptive_high_hm_severity_full_db
        );
    const double tp_severity =
        adaptive_descending_severity(
            treble_presence_db,
            adaptive_high_tp_severity_start_db,
            adaptive_high_tp_severity_full_db
        );

    // AND-style continuous severity:
    // both ratios must indicate a deep deficiency before correction moves
    // far above the gentle baseline.
    const double combined_severity =
        std::sqrt(
            std::clamp(
                hm_severity * tp_severity,
                0.0,
                1.0
            )
        );

    const double gentle_candidate = (std::min)(
        adaptive_high_combined_gentle_db,
        legacy_candidate
    );

    const double combined_candidate =
        gentle_candidate +
        (
            adaptive_clarity_absolute_maximum_db -
            gentle_candidate
        ) * combined_severity;

    // Never demand more correction than the original H/M shortage estimate.
    return std::clamp(
        (std::min)(
            combined_candidate,
            legacy_candidate
        ),
        0.0,
        adaptive_clarity_absolute_maximum_db
    );
}

class adaptive_tone_balance_processor {
public:
    void configure(
        double sample_rate,
        unsigned channels,
        const sonic_refiner::settings& settings,
        bool allow_warm_start
    ) noexcept {
        sample_rate_ = sample_rate;
        analysis_channels_ = (std::min)(channels, 2u);
        active_mode_ = settings.adaptive_tone_balance;
        adaptive_bass_boost_enabled_ =
            settings.adaptive_bass_boost_enabled;
        adaptive_treble_boost_enabled_ =
            settings.adaptive_treble_boost_enabled;
        playback_discontinuity_generation_ =
            g_adaptive_playback_discontinuity_generation.load(
                std::memory_order_acquire
            );
        master_factor_ = master_strength_factor(
            settings.master_strength
        );

        depth_limit_db_ = (std::min)(
            depth_to_gain_db(settings.depth),
            adaptive_depth_absolute_maximum_db
        );
        clarity_limit_db_ = (std::min)(
            clarity_to_gain_db(settings.clarity),
            adaptive_clarity_absolute_maximum_db
        );

        high_upper_hz_ = (std::min)(
            adaptive_high_maximum_hz,
            sample_rate_ * 0.45
        );
        high_enabled_ =
            high_upper_hz_ >=
                adaptive_high_minimum_usable_upper_hz &&
            high_upper_hz_ >
                adaptive_high_minimum_hz + 100.0;

        for (unsigned channel = 0;
             channel < analysis_channels_;
             ++channel) {
            analysis_filters_[channel].configure(
                sample_rate_,
                high_upper_hz_,
                high_enabled_
            );
        }

        clear_history_and_window();
        clear_adaptive_diagnostics();
        latest_window_signal_present_ = false;
        fast_reset_seconds_remaining_ = 0.0;
        warm_started_ = false;

        const bool warm_available =
            allow_warm_start &&
            g_adaptive_warm_valid.load(
                std::memory_order_relaxed
            );

        // A processor reconfiguration may happen after a track change or seek
        // (for example when the audio format also changes).  Preserve the
        // UI-only "analysis pending" state across that reconfiguration so a
        // stale previous-track Auto Low / Auto High value cannot reappear.
        if (!active_mode_) {
            analysis_pending_after_discontinuity_ = false;
            g_adaptive_ui_analysis_pending.store(
                false,
                std::memory_order_relaxed
            );
        } else if (warm_available) {
            analysis_pending_after_discontinuity_ = false;
            g_adaptive_ui_analysis_pending.store(
                false,
                std::memory_order_relaxed
            );
        } else if (g_adaptive_ui_analysis_pending.load(
                       std::memory_order_relaxed)) {
            analysis_pending_after_discontinuity_ = true;
        }

        if (warm_available) {
            required_depth_db_ = std::clamp(
                tenths_to_db(
                    g_adaptive_warm_required_depth_tenths_db.load(
                        std::memory_order_relaxed
                    )
                ),
                0.0,
                adaptive_depth_absolute_maximum_db
            );
            required_clarity_db_ = high_enabled_
                ? std::clamp(
                    tenths_to_db(
                        g_adaptive_warm_required_clarity_tenths_db.load(
                            std::memory_order_relaxed
                        )
                    ),
                    0.0,
                    adaptive_clarity_absolute_maximum_db
                )
                : 0.0;
            warm_started_ = true;

            if (active_mode_) {
                current_depth_db_ =
                    desired_depth_gain_db();
                current_clarity_db_ =
                    desired_clarity_gain_db();
            } else {
                current_depth_db_ = 0.0;
                current_clarity_db_ = 0.0;
            }
        } else {
            required_depth_db_ = 0.0;
            required_clarity_db_ = 0.0;
            current_depth_db_ = 0.0;
            current_clarity_db_ = 0.0;
        }

        if (active_mode_) {
            publish_adaptive_runtime(
                warm_available
                    ? adaptive_runtime_state::active
                    : adaptive_runtime_state::waiting,
                current_depth_db_,
                current_clarity_db_
            );
        } else {
            publish_adaptive_runtime(
                adaptive_runtime_state::off,
                0.0,
                0.0
            );
        }
    }

    void process(
        const audio_sample* data,
        t_size frames,
        unsigned channels,
        bool analysis_requested
    ) noexcept {
        if (data == nullptr ||
            frames == 0 ||
            channels == 0 ||
            analysis_channels_ == 0 ||
            !std::isfinite(sample_rate_) ||
            sample_rate_ <= 0.0) {
            return;
        }

        const std::uint64_t discontinuity_generation =
            g_adaptive_playback_discontinuity_generation.load(
                std::memory_order_acquire
            );

        if (discontinuity_generation !=
            playback_discontinuity_generation_) {
            playback_discontinuity_generation_ =
                discontinuity_generation;

            if (active_mode_) {
                reset_for_discontinuity();
            }
        }

        const double elapsed =
            static_cast<double>(frames) / sample_rate_;

        if (analysis_requested) {
            analyze_samples(data, frames, channels);
        }

        if (active_mode_) {
            advance_current_gains(elapsed);

            adaptive_runtime_state state =
                adaptive_runtime_state::analyzing;

            if (warm_started_ ||
                history_count_ >=
                    adaptive_minimum_valid_windows) {
                state = adaptive_runtime_state::active;
            }

            if (analysis_pending_after_discontinuity_ &&
                history_count_ >=
                    adaptive_minimum_valid_windows) {
                analysis_pending_after_discontinuity_ = false;
                g_adaptive_ui_analysis_pending.store(
                    false,
                    std::memory_order_relaxed
                );
            }

            publish_adaptive_runtime(
                state,
                current_depth_db_,
                current_clarity_db_
            );
        } else {
            current_depth_db_ = 0.0;
            current_clarity_db_ = 0.0;
            publish_adaptive_runtime(
                adaptive_runtime_state::off,
                0.0,
                0.0
            );
        }
    }

    void reset_for_discontinuity() noexcept {
        playback_discontinuity_generation_ =
            g_adaptive_playback_discontinuity_generation.load(
                std::memory_order_acquire
            );
        clear_history_and_window();
        clear_adaptive_diagnostics();
        latest_window_signal_present_ = false;
        for (unsigned channel = 0;
             channel < analysis_channels_;
             ++channel) {
            analysis_filters_[channel].reset();
        }

        required_depth_db_ = 0.0;
        required_clarity_db_ = 0.0;
        warm_started_ = false;
        fast_reset_seconds_remaining_ =
            adaptive_reset_transition_seconds;
        clear_adaptive_warm_state();

        if (active_mode_) {
            analysis_pending_after_discontinuity_ = true;
            g_adaptive_ui_analysis_pending.store(
                true,
                std::memory_order_relaxed
            );
            publish_adaptive_runtime(
                adaptive_runtime_state::analyzing,
                current_depth_db_,
                current_clarity_db_
            );
        } else {
            analysis_pending_after_discontinuity_ = false;
            g_adaptive_ui_analysis_pending.store(
                false,
                std::memory_order_relaxed
            );
            publish_adaptive_runtime(
                adaptive_runtime_state::off,
                0.0,
                0.0
            );
        }
    }

    void stop() noexcept {
        playback_discontinuity_generation_ =
            g_adaptive_playback_discontinuity_generation.load(
                std::memory_order_acquire
            );
        clear_history_and_window();
        clear_adaptive_diagnostics();
        latest_window_signal_present_ = false;

        for (unsigned channel = 0;
             channel < analysis_channels_;
             ++channel) {
            analysis_filters_[channel].reset();
        }

        required_depth_db_ = 0.0;
        required_clarity_db_ = 0.0;
        current_depth_db_ = 0.0;
        current_clarity_db_ = 0.0;
        fast_reset_seconds_remaining_ = 0.0;
        warm_started_ = false;
        analysis_pending_after_discontinuity_ = false;
        clear_adaptive_warm_state();
        g_adaptive_ui_analysis_pending.store(
            false,
            std::memory_order_relaxed
        );

        publish_adaptive_runtime(
            active_mode_
                ? adaptive_runtime_state::waiting
                : adaptive_runtime_state::off,
            0.0,
            0.0
        );
    }

    double current_depth_gain_db() const noexcept {
        return active_mode_ ? current_depth_db_ : 0.0;
    }

    double current_clarity_gain_db() const noexcept {
        return active_mode_ ? current_clarity_db_ : 0.0;
    }

private:
    struct analysis_window {
        double low_minus_mid_db = 0.0;
        double bass_minus_body_db = 0.0;
        double body_minus_core_db = 0.0;
        double high_minus_mid_db = 0.0;
    };

    static double safe_ratio_db(
        double numerator,
        double denominator
    ) noexcept {
        constexpr double minimum_power = 1.0e-20;

        numerator = (std::max)(numerator, minimum_power);
        denominator = (std::max)(denominator, minimum_power);

        const double ratio = 10.0 * std::log10(
            numerator / denominator
        );

        return std::isfinite(ratio) ? ratio : 0.0;
    }

    static double median(
        std::array<double, adaptive_history_windows> values,
        std::size_t count
    ) noexcept {
        if (count == 0) {
            return 0.0;
        }

        std::sort(
            values.begin(),
            values.begin() + count
        );

        const std::size_t middle = count / 2;

        if ((count % 2) != 0) {
            return values[middle];
        }

        return (
            values[middle - 1] +
            values[middle]
        ) * 0.5;
    }

    static double median_absolute_deviation(
        const std::array<
            double,
            adaptive_history_windows
        >& values,
        std::size_t count,
        double center
    ) noexcept {
        if (count == 0) {
            return 0.0;
        }

        std::array<double, adaptive_history_windows>
            deviations{};

        for (std::size_t index = 0;
             index < count;
             ++index) {
            deviations[index] =
                std::abs(values[index] - center);
        }

        return median(deviations, count);
    }

    void clear_history_and_window() noexcept {
        history_count_ = 0;
        low_target_stability_.reset();
        high_target_stability_.reset();
        window_frames_ = 0;
        window_raw_power_sum_ = 0.0;
        window_low_power_sum_ = 0.0;
        window_mid_power_sum_ = 0.0;
        window_bass_power_sum_ = 0.0;
        window_body_power_sum_ = 0.0;
        window_core_power_sum_ = 0.0;
        window_high_power_sum_ = 0.0;
    }

    void push_history(
        double low_minus_mid_db,
        double bass_minus_body_db,
        double body_minus_core_db,
        double high_minus_mid_db
    ) noexcept {
        analysis_window item;
        item.low_minus_mid_db = low_minus_mid_db;
        item.bass_minus_body_db = bass_minus_body_db;
        item.body_minus_core_db = body_minus_core_db;
        item.high_minus_mid_db = high_minus_mid_db;

        if (history_count_ <
            adaptive_history_windows) {
            history_[history_count_] = item;
            ++history_count_;
        } else {
            for (std::size_t index = 1;
                 index < adaptive_history_windows;
                 ++index) {
                history_[index - 1] = history_[index];
            }
            history_.back() = item;
        }
    }

    void analyze_samples(
        const audio_sample* data,
        t_size frames,
        unsigned channels
    ) noexcept {
        const t_size window_frame_target =
            (std::max)(
                static_cast<t_size>(
                    std::lround(
                        sample_rate_ *
                        adaptive_analysis_window_seconds
                    )
                ),
                static_cast<t_size>(1)
            );

        for (t_size frame = 0; frame < frames; ++frame) {
            const t_size frame_offset =
                frame * static_cast<t_size>(channels);

            for (unsigned channel = 0;
                 channel < analysis_channels_;
                 ++channel) {
                const double raw = static_cast<double>(
                    data[frame_offset + channel]
                );

                if (!std::isfinite(raw)) {
                    continue;
                }

                const double low =
                    analysis_filters_[channel].process_low(
                        static_cast<audio_sample>(raw)
                    );
                const double mid =
                    analysis_filters_[channel].process_mid(
                        static_cast<audio_sample>(raw)
                    );
                const double bass =
                    analysis_filters_[channel].process_bass(
                        static_cast<audio_sample>(raw)
                    );
                const double body =
                    analysis_filters_[channel].process_body(
                        static_cast<audio_sample>(raw)
                    );
                const double core =
                    analysis_filters_[channel].process_core(
                        static_cast<audio_sample>(raw)
                    );
                const double high = high_enabled_
                    ? analysis_filters_[channel].process_high(
                        static_cast<audio_sample>(raw)
                    )
                    : 0.0;

                window_raw_power_sum_ += raw * raw;
                window_low_power_sum_ += low * low;
                window_mid_power_sum_ += mid * mid;
                window_bass_power_sum_ += bass * bass;
                window_body_power_sum_ += body * body;
                window_core_power_sum_ += core * core;

                if (high_enabled_) {
                    window_high_power_sum_ += high * high;
                }
            }

            ++window_frames_;

            if (window_frames_ >= window_frame_target) {
                finalize_window();
            }
        }
    }

    void finalize_window() noexcept {
        const double sample_count =
            static_cast<double>(
                window_frames_ *
                static_cast<t_size>(analysis_channels_)
            );

        if (sample_count <= 0.0) {
            clear_window_only();
            return;
        }

        const double raw_power =
            window_raw_power_sum_ / sample_count;

        latest_window_signal_present_ =
            std::isfinite(raw_power) &&
            raw_power >= adaptive_input_gate_power;

        if (latest_window_signal_present_) {
            const double low_power =
                window_low_power_sum_ / sample_count;
            const double mid_power =
                window_mid_power_sum_ / sample_count;
            const double bass_power =
                window_bass_power_sum_ / sample_count;
            const double body_power =
                window_body_power_sum_ / sample_count;
            const double core_power =
                window_core_power_sum_ / sample_count;
            const double high_power = high_enabled_
                ? window_high_power_sum_ / sample_count
                : 0.0;

            const double low_bandwidth =
                adaptive_low_maximum_hz -
                adaptive_low_minimum_hz;
            const double mid_bandwidth =
                adaptive_mid_maximum_hz -
                adaptive_mid_minimum_hz;
            const double bass_bandwidth =
                adaptive_bass_maximum_hz -
                adaptive_bass_minimum_hz;
            const double body_bandwidth =
                adaptive_body_maximum_hz -
                adaptive_body_minimum_hz;
            const double core_bandwidth =
                adaptive_core_maximum_hz -
                adaptive_core_minimum_hz;
            const double high_bandwidth =
                (std::max)(
                    high_upper_hz_ -
                        adaptive_high_minimum_hz,
                    1.0
                );

            const double low_density =
                low_power / low_bandwidth;
            const double mid_density =
                mid_power / mid_bandwidth;
            const double bass_density =
                bass_power / bass_bandwidth;
            const double body_density =
                body_power / body_bandwidth;
            const double core_density =
                core_power / core_bandwidth;
            const double high_density = high_enabled_
                ? high_power / high_bandwidth
                : 0.0;

            if (std::isfinite(mid_density) &&
                mid_density > 1.0e-20) {
                const double low_minus_mid =
                    safe_ratio_db(
                        low_density,
                        mid_density
                    );
                const double bass_minus_body =
                    (std::isfinite(body_density) &&
                     body_density > 1.0e-20)
                        ? safe_ratio_db(
                            bass_density,
                            body_density
                        )
                        : 0.0;
                const double body_minus_core =
                    (std::isfinite(core_density) &&
                     core_density > 1.0e-20)
                        ? safe_ratio_db(
                            body_density,
                            core_density
                        )
                        : 0.0;
                const double high_minus_mid =
                    high_enabled_
                        ? safe_ratio_db(
                            high_density,
                            mid_density
                        )
                        : 0.0;

                push_history(
                    low_minus_mid,
                    bass_minus_body,
                    body_minus_core,
                    high_minus_mid
                );
                recompute_required_gains();
            }
        }

        clear_window_only();
    }

    void clear_window_only() noexcept {
        window_frames_ = 0;
        window_raw_power_sum_ = 0.0;
        window_low_power_sum_ = 0.0;
        window_mid_power_sum_ = 0.0;
        window_bass_power_sum_ = 0.0;
        window_body_power_sum_ = 0.0;
        window_core_power_sum_ = 0.0;
        window_high_power_sum_ = 0.0;
    }

    void recompute_required_gains() noexcept {
        if (history_count_ == 0) {
            return;
        }

        std::array<double, adaptive_history_windows>
            low_values{};
        std::array<double, adaptive_history_windows>
            bass_body_values{};
        std::array<double, adaptive_history_windows>
            body_core_values{};
        std::array<double, adaptive_history_windows>
            high_values{};

        std::size_t low_shortage_count = 0;
        std::size_t high_shortage_count = 0;

        for (std::size_t index = 0;
             index < history_count_;
             ++index) {
            low_values[index] =
                history_[index].low_minus_mid_db;
            bass_body_values[index] =
                history_[index].bass_minus_body_db;
            body_core_values[index] =
                history_[index].body_minus_core_db;
            high_values[index] =
                history_[index].high_minus_mid_db;

            if (history_[index].bass_minus_body_db <
                adaptive_bass_body_target_db -
                    adaptive_tolerance_db) {
                ++low_shortage_count;
            }

            if (high_enabled_ &&
                history_[index].high_minus_mid_db <
                    adaptive_high_target_db -
                        adaptive_tolerance_db) {
                ++high_shortage_count;
            }
        }

        const double low_median = median(
            low_values,
            history_count_
        );
        const double bass_body_median = median(
            bass_body_values,
            history_count_
        );
        const double body_core_median = median(
            body_core_values,
            history_count_
        );
        const double high_median = high_enabled_
            ? median(high_values, history_count_)
            : 0.0;
        const double high_mad = high_enabled_
            ? median_absolute_deviation(
                high_values,
                history_count_,
                high_median
            )
            : 0.0;

        const double low_candidate = std::clamp(
            adaptive_bass_body_target_db -
                bass_body_median,
            0.0,
            adaptive_depth_absolute_maximum_db
        );

        const double legacy_high_candidate = high_enabled_
            ? std::clamp(
                adaptive_high_target_db - high_median,
                0.0,
                adaptive_clarity_absolute_maximum_db
            )
            : 0.0;

        const double high_candidate = high_enabled_
            ? adaptive_combined_high_candidate_db(
                high_median,
                legacy_high_candidate
            )
            : 0.0;

        const double low_fraction =
            static_cast<double>(low_shortage_count) /
            static_cast<double>(history_count_);
        const double high_fraction = high_enabled_
            ? static_cast<double>(high_shortage_count) /
                static_cast<double>(history_count_)
            : 0.0;

        publish_adaptive_diagnostics(
            low_median,
            bass_body_median,
            body_core_median,
            high_median,
            low_fraction,
            high_fraction,
            history_count_,
            high_enabled_
        );
        publish_adaptive_high_stability_diagnostics(
            high_median,
            high_mad,
            high_candidate,
            high_fraction,
            history_count_,
            high_enabled_
        );

        if (history_count_ <
            adaptive_minimum_valid_windows) {
            if (!warm_started_) {
                // Startup uses additive target growth for both bands. Each
                // valid 1-second window can add at most 4 dB, and only while
                // the existing shortage-increase threshold is met. A lower
                // newly estimated candidate can pull the target down, while
                // the actual DSP gain still releases at its normal 1 dB/s.
                const double startup_maximum_increment =
                    adaptive_startup_target_rise_db_per_second *
                    adaptive_analysis_window_seconds;

                required_depth_db_ =
                    sonic_refiner::detail::update_adaptive_startup_target(
                        required_depth_db_,
                        low_candidate,
                        low_fraction,
                        adaptive_depth_absolute_maximum_db,
                        adaptive_shortage_increase_fraction,
                        adaptive_shortage_release_fraction,
                        startup_maximum_increment
                    );

                required_clarity_db_ = high_enabled_
                    ? sonic_refiner::detail::update_adaptive_startup_target(
                        required_clarity_db_,
                        high_candidate,
                        high_fraction,
                        adaptive_clarity_absolute_maximum_db,
                        adaptive_shortage_increase_fraction,
                        adaptive_shortage_release_fraction,
                        startup_maximum_increment
                    )
                    : 0.0;
            }
        } else {
            // Stabilize normal mid-track targets independently for each band:
            // use the median of the latest three candidate values and require
            // two consecutive low-shortage windows before releasing to 0 dB.
            // The staged additive startup path above remains unchanged.
            required_depth_db_ =
                low_target_stability_.update(
                    required_depth_db_,
                    low_candidate,
                    low_fraction,
                    adaptive_depth_absolute_maximum_db,
                    adaptive_shortage_increase_fraction,
                    adaptive_shortage_release_fraction
                );

            if (!high_enabled_) {
                required_clarity_db_ = 0.0;
            } else {
                required_clarity_db_ =
                    high_target_stability_.update(
                        required_clarity_db_,
                        high_candidate,
                        high_fraction,
                        adaptive_clarity_absolute_maximum_db,
                        adaptive_shortage_increase_fraction,
                        adaptive_shortage_release_fraction
                    );
            }

            warm_started_ = false;

            g_adaptive_warm_required_depth_tenths_db.store(
                db_to_tenths(required_depth_db_),
                std::memory_order_relaxed
            );
            g_adaptive_warm_required_clarity_tenths_db.store(
                db_to_tenths(required_clarity_db_),
                std::memory_order_relaxed
            );
            g_adaptive_warm_valid.store(
                true,
                std::memory_order_relaxed
            );
        }
    }

    double desired_depth_gain_db() const noexcept {
        return sonic_refiner::detail::adaptive_boost_gain_db(
            required_depth_db_,
            depth_limit_db_,
            sonic_refiner::detail::adaptive_boost_amount_for_band(
                adaptive_bass_boost_enabled_,
                g_adaptive_bass_boost_tenths_db.load(
                    std::memory_order_relaxed
                )
            ),
            adaptive_depth_absolute_maximum_db,
            master_factor_
        );
    }

    double desired_clarity_gain_db() const noexcept {
        if (!high_enabled_) {
            return 0.0;
        }

        return sonic_refiner::detail::adaptive_boost_gain_db(
            required_clarity_db_,
            clarity_limit_db_,
            sonic_refiner::detail::adaptive_boost_amount_for_band(
                adaptive_treble_boost_enabled_,
                g_adaptive_treble_boost_tenths_db.load(
                    std::memory_order_relaxed
                )
            ),
            adaptive_clarity_absolute_maximum_db,
            master_factor_
        );
    }

    static double move_toward(
        double current,
        double target,
        double maximum_step
    ) noexcept {
        if (target > current) {
            return (std::min)(
                target,
                current + maximum_step
            );
        }

        return (std::max)(
            target,
            current - maximum_step
        );
    }

    void advance_current_gains(double elapsed) noexcept {
        if (elapsed <= 0.0 || !std::isfinite(elapsed)) {
            return;
        }

        if (fast_reset_seconds_remaining_ > 0.0) {
            const double fraction = std::clamp(
                elapsed / fast_reset_seconds_remaining_,
                0.0,
                1.0
            );

            current_depth_db_ *= 1.0 - fraction;
            current_clarity_db_ *= 1.0 - fraction;
            fast_reset_seconds_remaining_ =
                (std::max)(
                    0.0,
                    fast_reset_seconds_remaining_ - elapsed
                );

            if (fast_reset_seconds_remaining_ <= 0.0) {
                current_depth_db_ = 0.0;
                current_clarity_db_ = 0.0;
            }
            return;
        }

        // Very low-level input is excluded from analysis. Once a complete
        // silent/very-low window is observed, hold the current correction
        // instead of continuing to chase the previous target.
        if (!latest_window_signal_present_ && history_count_ > 0) {
            return;
        }

        const double desired_depth =
            desired_depth_gain_db();
        const double desired_clarity =
            desired_clarity_gain_db();

        const double depth_rate =
            desired_depth > current_depth_db_
                ? adaptive_gain_increase_db_per_second
                : adaptive_gain_decrease_db_per_second;
        const double clarity_rate =
            desired_clarity > current_clarity_db_
                ? adaptive_gain_increase_db_per_second
                : adaptive_gain_decrease_db_per_second;

        current_depth_db_ = move_toward(
            current_depth_db_,
            desired_depth,
            depth_rate * elapsed
        );
        current_clarity_db_ = move_toward(
            current_clarity_db_,
            desired_clarity,
            clarity_rate * elapsed
        );
    }

    double sample_rate_ = 0.0;
    unsigned analysis_channels_ = 0;
    bool active_mode_ = false;
    bool adaptive_bass_boost_enabled_ = false;
    bool adaptive_treble_boost_enabled_ = false;
    bool high_enabled_ = false;
    bool warm_started_ = false;
    bool analysis_pending_after_discontinuity_ = false;
    bool latest_window_signal_present_ = false;
    std::uint64_t playback_discontinuity_generation_ = 0;

    double high_upper_hz_ = adaptive_high_maximum_hz;
    double master_factor_ = 1.0;
    double depth_limit_db_ = 0.0;
    double clarity_limit_db_ = 0.0;

    std::array<
        adaptive_analysis_channel,
        2
    > analysis_filters_{};
    std::array<
        analysis_window,
        adaptive_history_windows
    > history_{};
    std::size_t history_count_ = 0;

    t_size window_frames_ = 0;
    double window_raw_power_sum_ = 0.0;
    double window_low_power_sum_ = 0.0;
    double window_mid_power_sum_ = 0.0;
    double window_bass_power_sum_ = 0.0;
    double window_body_power_sum_ = 0.0;
    double window_core_power_sum_ = 0.0;
    double window_high_power_sum_ = 0.0;

    sonic_refiner::detail::adaptive_target_stabilizer
        low_target_stability_{};
    sonic_refiner::detail::adaptive_target_stabilizer
        high_target_stability_{};

    double required_depth_db_ = 0.0;
    double required_clarity_db_ = 0.0;
    double current_depth_db_ = 0.0;
    double current_clarity_db_ = 0.0;
    double fast_reset_seconds_remaining_ = 0.0;
};

#ifdef _WIN32
void run_config_popup(
    const dsp_preset& preset,
    HWND parent,
    dsp_preset_edit_callback& callback
);
#endif


class tone_bass_body_comparison_analyzer {
public:
    void configure(
        double sample_rate,
        unsigned channels
    ) noexcept {
        sample_rate_ = sample_rate;
        analysis_channels_ = (std::min)(channels, 2u);

        for (unsigned channel = 0;
             channel < analysis_channels_;
             ++channel) {
            input_filters_[channel].configure(
                sample_rate_,
                0.0,
                false
            );
            post_filters_[channel].configure(
                sample_rate_,
                0.0,
                false
            );
        }

        reset();
    }

    void reset() noexcept {
        history_count_ = 0;
        window_frames_ = 0;
        window_input_raw_power_sum_ = 0.0;
        window_input_bass_power_sum_ = 0.0;
        window_input_body_power_sum_ = 0.0;
        window_post_bass_power_sum_ = 0.0;
        window_post_body_power_sum_ = 0.0;

        for (unsigned channel = 0;
             channel < analysis_channels_;
             ++channel) {
            input_filters_[channel].reset();
            post_filters_[channel].reset();
        }

        clear_tone_bass_body_comparison_diagnostics();
    }

    void process_frame(
        const audio_sample* input_frame,
        const audio_sample* post_tone_frame,
        unsigned channels
    ) noexcept {
        if (input_frame == nullptr ||
            post_tone_frame == nullptr ||
            channels == 0 ||
            analysis_channels_ == 0 ||
            !std::isfinite(sample_rate_) ||
            sample_rate_ <= 0.0) {
            return;
        }

        const unsigned channels_to_analyze =
            (std::min)(
                analysis_channels_,
                channels
            );

        for (unsigned channel = 0;
             channel < channels_to_analyze;
             ++channel) {
            const double input_value =
                static_cast<double>(
                    input_frame[channel]
                );
            const double post_value =
                static_cast<double>(
                    post_tone_frame[channel]
                );

            if (!std::isfinite(input_value) ||
                !std::isfinite(post_value)) {
                continue;
            }

            const double input_bass =
                input_filters_[channel].process_bass(
                    static_cast<audio_sample>(
                        input_value
                    )
                );
            const double input_body =
                input_filters_[channel].process_body(
                    static_cast<audio_sample>(
                        input_value
                    )
                );
            const double post_bass =
                post_filters_[channel].process_bass(
                    static_cast<audio_sample>(
                        post_value
                    )
                );
            const double post_body =
                post_filters_[channel].process_body(
                    static_cast<audio_sample>(
                        post_value
                    )
                );

            window_input_raw_power_sum_ +=
                input_value * input_value;
            window_input_bass_power_sum_ +=
                input_bass * input_bass;
            window_input_body_power_sum_ +=
                input_body * input_body;
            window_post_bass_power_sum_ +=
                post_bass * post_bass;
            window_post_body_power_sum_ +=
                post_body * post_body;
        }

        ++window_frames_;

        const t_size window_frame_target =
            (std::max)(
                static_cast<t_size>(
                    std::lround(
                        sample_rate_ *
                        adaptive_analysis_window_seconds
                    )
                ),
                static_cast<t_size>(1)
            );

        if (window_frames_ >= window_frame_target) {
            finalize_window();
        }
    }

private:
    struct paired_window {
        double input_bass_body_db = 0.0;
        double post_bass_body_db = 0.0;
    };

    static double safe_ratio_db(
        double numerator,
        double denominator
    ) noexcept {
        constexpr double minimum_power = 1.0e-20;

        numerator = (std::max)(
            numerator,
            minimum_power
        );
        denominator = (std::max)(
            denominator,
            minimum_power
        );

        const double ratio =
            10.0 * std::log10(
                numerator / denominator
            );

        return std::isfinite(ratio)
            ? ratio
            : 0.0;
    }

    static double median(
        std::array<double, adaptive_history_windows> values,
        std::size_t count
    ) noexcept {
        if (count == 0) {
            return 0.0;
        }

        std::sort(
            values.begin(),
            values.begin() + count
        );

        const std::size_t middle = count / 2;

        if ((count % 2) != 0) {
            return values[middle];
        }

        return (
            values[middle - 1] +
            values[middle]
        ) * 0.5;
    }

    void clear_window_only() noexcept {
        window_frames_ = 0;
        window_input_raw_power_sum_ = 0.0;
        window_input_bass_power_sum_ = 0.0;
        window_input_body_power_sum_ = 0.0;
        window_post_bass_power_sum_ = 0.0;
        window_post_body_power_sum_ = 0.0;
    }

    void push_history(
        double input_bass_body_db,
        double post_bass_body_db
    ) noexcept {
        paired_window item;
        item.input_bass_body_db =
            input_bass_body_db;
        item.post_bass_body_db =
            post_bass_body_db;

        if (history_count_ <
            adaptive_history_windows) {
            history_[history_count_] = item;
            ++history_count_;
        } else {
            for (std::size_t index = 1;
                 index < adaptive_history_windows;
                 ++index) {
                history_[index - 1] =
                    history_[index];
            }
            history_.back() = item;
        }
    }

    void finalize_window() noexcept {
        const double sample_count =
            static_cast<double>(
                window_frames_ *
                static_cast<t_size>(
                    analysis_channels_
                )
            );

        if (sample_count <= 0.0) {
            clear_window_only();
            return;
        }

        const double input_raw_power =
            window_input_raw_power_sum_ /
                sample_count;

        if (std::isfinite(input_raw_power) &&
            input_raw_power >=
                adaptive_input_gate_power) {
            const double bass_bandwidth =
                adaptive_bass_maximum_hz -
                adaptive_bass_minimum_hz;
            const double body_bandwidth =
                adaptive_body_maximum_hz -
                adaptive_body_minimum_hz;

            const double input_bass_density =
                (window_input_bass_power_sum_ /
                    sample_count) /
                bass_bandwidth;
            const double input_body_density =
                (window_input_body_power_sum_ /
                    sample_count) /
                body_bandwidth;
            const double post_bass_density =
                (window_post_bass_power_sum_ /
                    sample_count) /
                bass_bandwidth;
            const double post_body_density =
                (window_post_body_power_sum_ /
                    sample_count) /
                body_bandwidth;

            if (std::isfinite(input_body_density) &&
                input_body_density > 1.0e-20 &&
                std::isfinite(post_body_density) &&
                post_body_density > 1.0e-20) {
                push_history(
                    safe_ratio_db(
                        input_bass_density,
                        input_body_density
                    ),
                    safe_ratio_db(
                        post_bass_density,
                        post_body_density
                    )
                );
                publish_current_medians();
            }
        }

        clear_window_only();
    }

    void publish_current_medians() noexcept {
        if (history_count_ == 0) {
            return;
        }

        std::array<double, adaptive_history_windows>
            input_values{};
        std::array<double, adaptive_history_windows>
            post_values{};

        for (std::size_t index = 0;
             index < history_count_;
             ++index) {
            input_values[index] =
                history_[index].input_bass_body_db;
            post_values[index] =
                history_[index].post_bass_body_db;
        }

        publish_tone_bass_body_comparison_diagnostics(
            median(
                input_values,
                history_count_
            ),
            median(
                post_values,
                history_count_
            ),
            history_count_
        );
    }

    double sample_rate_ = 0.0;
    unsigned analysis_channels_ = 0;

    std::array<
        adaptive_analysis_channel,
        2
    > input_filters_{};
    std::array<
        adaptive_analysis_channel,
        2
    > post_filters_{};

    std::array<
        paired_window,
        adaptive_history_windows
    > history_{};
    std::size_t history_count_ = 0;

    t_size window_frames_ = 0;
    double window_input_raw_power_sum_ = 0.0;
    double window_input_bass_power_sum_ = 0.0;
    double window_input_body_power_sum_ = 0.0;
    double window_post_bass_power_sum_ = 0.0;
    double window_post_body_power_sum_ = 0.0;
};

static double safe_crest_db(
    double peak_abs,
    double mean_square
) noexcept {
    constexpr double minimum_power = 1.0e-20;

    if (!std::isfinite(peak_abs) ||
        peak_abs <= 0.0 ||
        !std::isfinite(mean_square) ||
        mean_square <= minimum_power) {
        return 0.0;
    }

    const double rms = std::sqrt(mean_square);
    if (!std::isfinite(rms) || rms <= 0.0) {
        return 0.0;
    }

    const double ratio = (std::max)(
        peak_abs / rms,
        1.0
    );
    const double crest_db =
        20.0 * std::log10(ratio);

    return std::isfinite(crest_db)
        ? crest_db
        : 0.0;
}

class tone_treble_presence_analyzer {
public:
    void configure(
        double sample_rate,
        unsigned channels
    ) noexcept {
        sample_rate_ = sample_rate;
        analysis_channels_ = (std::min)(channels, 2u);

        treble_upper_hz_ = (std::min)(
            diagnostic_treble_maximum_hz,
            sample_rate_ * 0.45
        );
        enabled_ =
            treble_upper_hz_ >=
                diagnostic_treble_minimum_usable_upper_hz &&
            treble_upper_hz_ >
                diagnostic_treble_minimum_hz + 100.0;

        for (unsigned channel = 0;
             channel < analysis_channels_;
             ++channel) {
            filters_[channel].configure(
                sample_rate_,
                treble_upper_hz_,
                enabled_
            );
        }

        reset();
    }

    void reset() noexcept {
        history_count_ = 0;
        window_frames_ = 0;
        window_raw_power_sum_ = 0.0;
        window_mid_power_sum_ = 0.0;
        window_presence_power_sum_ = 0.0;
        window_treble_power_sum_ = 0.0;
        window_high_crest_power_sum_ = 0.0;
        window_high_crest_peak_abs_ = 0.0;

        for (unsigned channel = 0;
             channel < analysis_channels_;
             ++channel) {
            filters_[channel].reset();
        }

        clear_tone_treble_presence_diagnostics();
    }

    void process(
        const audio_sample* data,
        t_size frames,
        unsigned channels
    ) noexcept {
        if (!enabled_ ||
            data == nullptr ||
            frames == 0 ||
            channels == 0 ||
            analysis_channels_ == 0 ||
            !std::isfinite(sample_rate_) ||
            sample_rate_ <= 0.0) {
            return;
        }

        const t_size window_frame_target =
            (std::max)(
                static_cast<t_size>(
                    std::lround(
                        sample_rate_ *
                        adaptive_analysis_window_seconds
                    )
                ),
                static_cast<t_size>(1)
            );

        for (t_size frame = 0; frame < frames; ++frame) {
            const t_size frame_offset =
                frame * static_cast<t_size>(channels);

            for (unsigned channel = 0;
                 channel < analysis_channels_;
                 ++channel) {
                const double raw = static_cast<double>(
                    data[frame_offset + channel]
                );

                if (!std::isfinite(raw)) {
                    continue;
                }

                const audio_sample sample =
                    static_cast<audio_sample>(raw);
                const double mid =
                    filters_[channel].process_mid(sample);
                const double presence =
                    filters_[channel].process_presence(sample);
                const double treble =
                    filters_[channel].process_treble(sample);
                const double high_crest_band =
                    filters_[channel].process_high_crest(sample);

                window_raw_power_sum_ += raw * raw;
                window_mid_power_sum_ +=
                    mid * mid;
                window_presence_power_sum_ +=
                    presence * presence;
                window_treble_power_sum_ +=
                    treble * treble;
                window_high_crest_power_sum_ +=
                    high_crest_band * high_crest_band;
                window_high_crest_peak_abs_ =
                    (std::max)(
                        window_high_crest_peak_abs_,
                        std::abs(high_crest_band)
                    );
            }

            ++window_frames_;

            if (window_frames_ >= window_frame_target) {
                finalize_window();
            }
        }
    }

private:
    struct diagnostic_channel {
        sonic_refiner::biquad mid_highpass;
        sonic_refiner::biquad mid_lowpass;
        sonic_refiner::biquad presence_highpass;
        sonic_refiner::biquad presence_lowpass;
        sonic_refiner::biquad treble_highpass;
        sonic_refiner::biquad treble_lowpass;
        sonic_refiner::biquad high_crest_highpass;
        sonic_refiner::biquad high_crest_lowpass;

        void configure(
            double sample_rate,
            double treble_upper_hz,
            bool enabled
        ) noexcept {
            if (!enabled) {
                reset();
                return;
            }

            mid_highpass.set_high_pass(
                sample_rate,
                adaptive_mid_minimum_hz
            );
            mid_lowpass.set_low_pass(
                sample_rate,
                adaptive_mid_maximum_hz
            );
            presence_highpass.set_high_pass(
                sample_rate,
                diagnostic_presence_minimum_hz
            );
            presence_lowpass.set_low_pass(
                sample_rate,
                diagnostic_presence_maximum_hz
            );
            treble_highpass.set_high_pass(
                sample_rate,
                diagnostic_treble_minimum_hz
            );
            treble_lowpass.set_low_pass(
                sample_rate,
                treble_upper_hz
            );
            high_crest_highpass.set_high_pass(
                sample_rate,
                diagnostic_presence_minimum_hz
            );
            high_crest_lowpass.set_low_pass(
                sample_rate,
                treble_upper_hz
            );
        }

        void reset() noexcept {
            mid_highpass.reset();
            mid_lowpass.reset();
            presence_highpass.reset();
            presence_lowpass.reset();
            treble_highpass.reset();
            treble_lowpass.reset();
            high_crest_highpass.reset();
            high_crest_lowpass.reset();
        }

        double process_mid(
            audio_sample input
        ) noexcept {
            return static_cast<double>(
                mid_lowpass.process(
                    mid_highpass.process(input)
                )
            );
        }

        double process_presence(
            audio_sample input
        ) noexcept {
            return static_cast<double>(
                presence_lowpass.process(
                    presence_highpass.process(input)
                )
            );
        }

        double process_treble(
            audio_sample input
        ) noexcept {
            return static_cast<double>(
                treble_lowpass.process(
                    treble_highpass.process(input)
                )
            );
        }

        double process_high_crest(
            audio_sample input
        ) noexcept {
            return static_cast<double>(
                high_crest_lowpass.process(
                    high_crest_highpass.process(input)
                )
            );
        }
    };

    static double safe_ratio_db(
        double numerator,
        double denominator
    ) noexcept {
        constexpr double minimum_power = 1.0e-20;

        numerator = (std::max)(
            numerator,
            minimum_power
        );
        denominator = (std::max)(
            denominator,
            minimum_power
        );

        const double ratio =
            10.0 * std::log10(
                numerator / denominator
            );

        return std::isfinite(ratio)
            ? ratio
            : 0.0;
    }

    static double median(
        std::array<double, adaptive_history_windows> values,
        std::size_t count
    ) noexcept {
        if (count == 0) {
            return 0.0;
        }

        std::sort(
            values.begin(),
            values.begin() + count
        );

        const std::size_t middle = count / 2;

        if ((count % 2) != 0) {
            return values[middle];
        }

        return (
            values[middle - 1] +
            values[middle]
        ) * 0.5;
    }

    static double median_absolute_deviation(
        const std::array<
            double,
            adaptive_history_windows
        >& values,
        std::size_t count,
        double center
    ) noexcept {
        if (count == 0) {
            return 0.0;
        }

        std::array<double, adaptive_history_windows>
            deviations{};

        for (std::size_t index = 0;
             index < count;
             ++index) {
            deviations[index] =
                std::abs(values[index] - center);
        }

        return median(deviations, count);
    }

    struct diagnostic_history_entry {
        double treble_presence_db = 0.0;
        double presence_mid_db = 0.0;
        double high_crest_db = 0.0;
    };

    void push_history(
        double treble_presence_db,
        double presence_mid_db,
        double high_crest_db
    ) noexcept {
        diagnostic_history_entry entry;
        entry.treble_presence_db =
            treble_presence_db;
        entry.presence_mid_db =
            presence_mid_db;
        entry.high_crest_db =
            high_crest_db;

        if (history_count_ <
            adaptive_history_windows) {
            history_[history_count_] = entry;
            ++history_count_;
        } else {
            for (std::size_t index = 1;
                 index < adaptive_history_windows;
                 ++index) {
                history_[index - 1] =
                    history_[index];
            }
            history_.back() = entry;
        }
    }

    void clear_window_only() noexcept {
        window_frames_ = 0;
        window_raw_power_sum_ = 0.0;
        window_mid_power_sum_ = 0.0;
        window_presence_power_sum_ = 0.0;
        window_treble_power_sum_ = 0.0;
        window_high_crest_power_sum_ = 0.0;
        window_high_crest_peak_abs_ = 0.0;
    }

    void finalize_window() noexcept {
        const double sample_count =
            static_cast<double>(
                window_frames_ *
                static_cast<t_size>(
                    analysis_channels_
                )
            );

        if (sample_count <= 0.0) {
            clear_window_only();
            return;
        }

        const double raw_power =
            window_raw_power_sum_ /
                sample_count;

        if (std::isfinite(raw_power) &&
            raw_power >= adaptive_input_gate_power) {
            const double mid_bandwidth =
                adaptive_mid_maximum_hz -
                adaptive_mid_minimum_hz;
            const double presence_bandwidth =
                diagnostic_presence_maximum_hz -
                diagnostic_presence_minimum_hz;
            const double treble_bandwidth =
                (std::max)(
                    treble_upper_hz_ -
                        diagnostic_treble_minimum_hz,
                    1.0
                );

            const double mid_density =
                (window_mid_power_sum_ /
                    sample_count) /
                mid_bandwidth;
            const double presence_density =
                (window_presence_power_sum_ /
                    sample_count) /
                presence_bandwidth;
            const double treble_density =
                (window_treble_power_sum_ /
                    sample_count) /
                treble_bandwidth;

            if (std::isfinite(mid_density) &&
                mid_density > 1.0e-20 &&
                std::isfinite(presence_density) &&
                presence_density > 1.0e-20 &&
                std::isfinite(treble_density)) {
                push_history(
                    safe_ratio_db(
                        treble_density,
                        presence_density
                    ),
                    safe_ratio_db(
                        presence_density,
                        mid_density
                    ),
                    safe_crest_db(
                        window_high_crest_peak_abs_,
                        window_high_crest_power_sum_ /
                            sample_count
                    )
                );
                publish_current_median();
            }
        }

        clear_window_only();
    }

    void publish_current_median() noexcept {
        if (history_count_ == 0) {
            return;
        }

        std::array<double, adaptive_history_windows>
            treble_presence_values{};
        std::array<double, adaptive_history_windows>
            presence_mid_values{};
        std::array<double, adaptive_history_windows>
            high_crest_values{};

        for (std::size_t index = 0;
             index < history_count_;
             ++index) {
            treble_presence_values[index] =
                history_[index].treble_presence_db;
            presence_mid_values[index] =
                history_[index].presence_mid_db;
            high_crest_values[index] =
                history_[index].high_crest_db;
        }

        const double treble_presence_median =
            median(
                treble_presence_values,
                history_count_
            );
        const double treble_presence_mad =
            median_absolute_deviation(
                treble_presence_values,
                history_count_,
                treble_presence_median
            );

        publish_tone_treble_presence_diagnostics(
            treble_presence_median,
            treble_presence_mad,
            median(
                presence_mid_values,
                history_count_
            ),
            median(
                high_crest_values,
                history_count_
            ),
            history_count_,
            enabled_
        );
    }

    double sample_rate_ = 0.0;
    unsigned analysis_channels_ = 0;
    double treble_upper_hz_ =
        diagnostic_treble_maximum_hz;
    bool enabled_ = false;

    std::array<diagnostic_channel, 2> filters_{};
    std::array<
        diagnostic_history_entry,
        adaptive_history_windows
    > history_{};
    std::size_t history_count_ = 0;

    t_size window_frames_ = 0;
    double window_raw_power_sum_ = 0.0;
    double window_mid_power_sum_ = 0.0;
    double window_presence_power_sum_ = 0.0;
    double window_treble_power_sum_ = 0.0;
    double window_high_crest_power_sum_ = 0.0;
    double window_high_crest_peak_abs_ = 0.0;
};

struct channel_filters {
    sonic_refiner::biquad depth;
    sonic_refiner::biquad adaptive_band_highpass;
    sonic_refiner::biquad adaptive_band_lowpass;
    sonic_refiner::biquad clarity;

    bool adaptive_depth_mode = false;
    double adaptive_band_add_linear = 0.0;

    void reset() noexcept {
        depth.reset();
        adaptive_band_highpass.reset();
        adaptive_band_lowpass.reset();
        clarity.reset();
    }

    void configure_legacy_depth(
        double sample_rate,
        double gain_db,
        bool reset_state
    ) noexcept {
        depth.set_low_shelf(
            sample_rate,
            depth_shelf_frequency_hz,
            gain_db,
            reset_state
        );
        adaptive_depth_mode = false;
        adaptive_band_add_linear = 0.0;
    }

    void configure_adaptive_depth(
        double sample_rate,
        double gain_db,
        bool reset_state
    ) noexcept {
        adaptive_band_highpass.set_high_pass(
            sample_rate,
            adaptive_depth_band_highpass_frequency_hz,
            adaptive_depth_band_q,
            reset_state
        );
        adaptive_band_lowpass.set_low_pass(
            sample_rate,
            adaptive_depth_band_lowpass_frequency_hz,
            adaptive_depth_band_q,
            reset_state
        );

        adaptive_depth_mode = true;

        const double sanitized_gain_db =
            std::isfinite(gain_db)
                ? (std::max)(gain_db, 0.0)
                : 0.0;
        const double requested_linear =
            std::pow(
                10.0,
                sanitized_gain_db / 20.0
            );

        adaptive_band_add_linear =
            std::isfinite(requested_linear)
                ? (std::max)(
                    requested_linear - 1.0,
                    0.0
                )
                : 0.0;
    }

    audio_sample process(audio_sample input) noexcept {
        audio_sample depth_output = input;

        if (adaptive_depth_mode) {
            const audio_sample band =
                adaptive_band_lowpass.process(
                    adaptive_band_highpass.process(input)
                );

            const double combined =
                static_cast<double>(input) +
                (static_cast<double>(band) *
                    adaptive_band_add_linear);

            depth_output = std::isfinite(combined)
                ? static_cast<audio_sample>(combined)
                : input;
        } else {
            depth_output = depth.process(input);
        }

        return clarity.process(depth_output);
    }
};

class stereo_width_processor {
public:
    void configure(
        double sample_rate,
        float width,
        float master_strength
    ) noexcept {
        reset();

        side_gain_ = effective_width_side_gain(
            width,
            master_strength
        );

        if (!std::isfinite(sample_rate) || sample_rate <= 0.0) {
            lowpass_coefficient_ = 0.0;
            return;
        }

        const double frequency = std::clamp(
            width_low_frequency_protection_hz,
            10.0,
            sample_rate * 0.45
        );

        lowpass_coefficient_ =
            std::exp((-two_pi * frequency) / sample_rate);

        if (!std::isfinite(lowpass_coefficient_)) {
            lowpass_coefficient_ = 0.0;
        }

        lowpass_coefficient_ =
            std::clamp(lowpass_coefficient_, 0.0, 1.0);
    }

    void reset() noexcept {
        low_side_state_ = 0.0;
    }

    void process(audio_sample& left, audio_sample& right) noexcept {
        const double input_left = static_cast<double>(left);
        const double input_right = static_cast<double>(right);

        if (!std::isfinite(input_left) || !std::isfinite(input_right)) {
            reset();
            return;
        }

        const double mid = (input_left + input_right) * 0.5;
        const double side = (input_left - input_right) * 0.5;

        const double next_low_side =
            ((1.0 - lowpass_coefficient_) * side) +
            (lowpass_coefficient_ * low_side_state_);

        const double high_side = side - next_low_side;
        const double widened_side =
            next_low_side + (high_side * side_gain_);

        const double output_left = mid + widened_side;
        const double output_right = mid - widened_side;

        if (!std::isfinite(next_low_side) ||
            !std::isfinite(output_left) ||
            !std::isfinite(output_right)) {
            reset();
            return;
        }

        low_side_state_ = next_low_side;
        left = static_cast<audio_sample>(output_left);
        right = static_cast<audio_sample>(output_right);
    }

private:
    double side_gain_ = 1.0;
    double lowpass_coefficient_ = 0.0;
    double low_side_state_ = 0.0;
};

// v1.3.0: headphone crossfeed. Only the stereo side (L-R) passes
// through a 700 Hz first-order low-pass and a 0.25 ms delay. Applying the
// opposite corrections preserves the mono/center signal exactly:
//   L' = L - k * delayed_lowpassed(L-R)
//   R' = R + k * delayed_lowpassed(L-R)
// k(35) is approximately -15 dB for low frequencies, capped at 0.4.
// No processing or allocations occur for Crossfeed=0.
class headphone_crossfeed_processor {
public:
    void configure(double sample_rate, unsigned channels,
                   float strength, float master_strength) {
        enabled_ = channels == 2 && sample_rate > 0.0 &&
            strength > 0.0f && master_strength > 0.0f;
        delay_.clear();
        index_ = 0;
        lowpass_state_ = 0.0;
        current_mix_ = 0.0;
        target_mix_ = 0.0;
        if (!enabled_) return;

        constexpr double pi = 3.14159265358979323846;
        constexpr double cutoff_hz = 700.0;
        constexpr double delay_seconds = 0.00025;
        constexpr double smooth_seconds = 0.030;
        const double norm = std::clamp(
            static_cast<double>(strength) / 100.0, 0.0, 1.0);
        target_mix_ = 0.4 * std::pow(norm, 0.75) *
            (static_cast<double>(master_strength) / 100.0);
        lowpass_alpha_ = 1.0 - std::exp(
            -2.0 * pi * cutoff_hz / sample_rate);
        smooth_alpha_ = 1.0 - std::exp(
            -1.0 / (smooth_seconds * sample_rate));
        const std::size_t delay_frames = (std::max)(
            static_cast<std::size_t>(1),
            static_cast<std::size_t>(std::llround(
                delay_seconds * sample_rate)));
        delay_.assign(delay_frames, 0.0);
    }

    void reset() noexcept {
        std::fill(delay_.begin(), delay_.end(), 0.0);
        index_ = 0;
        lowpass_state_ = 0.0;
        current_mix_ = 0.0;
    }

    bool enabled() const noexcept { return enabled_; }

    void process(audio_sample& left, audio_sample& right) noexcept {
        if (!enabled_ || delay_.empty()) return;
        const double l = static_cast<double>(left);
        const double r = static_cast<double>(right);
        if (!std::isfinite(l) || !std::isfinite(r)) {
            reset();
            return;
        }
        const double side_difference = l - r;
        lowpass_state_ += lowpass_alpha_ *
            (side_difference - lowpass_state_);
        const double delayed_side = delay_[index_];
        delay_[index_] = lowpass_state_;
        index_ = (index_ + 1) % delay_.size();
        current_mix_ += smooth_alpha_ * (target_mix_ - current_mix_);
        const double adjustment = current_mix_ * delayed_side;
        const double out_l = l - adjustment;
        const double out_r = r + adjustment;
        if (!std::isfinite(out_l) || !std::isfinite(out_r)) {
            reset();
            return;
        }
        left = static_cast<audio_sample>(out_l);
        right = static_cast<audio_sample>(out_r);
    }

private:
    bool enabled_ = false;
    std::vector<double> delay_;
    std::size_t index_ = 0;
    double lowpass_alpha_ = 0.0;
    double smooth_alpha_ = 0.0;
    double lowpass_state_ = 0.0;
    double current_mix_ = 0.0;
    double target_mix_ = 0.0;
};

class ambience_processor {
public:
    void configure(
        double sample_rate,
        unsigned channels,
        float ambience,
        float master_strength
    ) {
        channels_ = channels;
        wet_mix_ = effective_ambience_wet_mix(
            ambience,
            master_strength
        );
        dry_gain_ = 1.0 -
            effective_ambience_dry_reduction(
                ambience,
                master_strength
            );

        if (!std::isfinite(sample_rate) ||
            sample_rate <= 0.0 ||
            channels == 0 ||
            wet_mix_ <= 0.0) {
            clear_configuration();
            return;
        }

        first_delay_ = milliseconds_to_samples(
            sample_rate,
            ambience_first_reflection_ms
        );
        second_delay_ = milliseconds_to_samples(
            sample_rate,
            ambience_second_reflection_ms
        );

        buffer_size_ = std::max<t_size>(
            second_delay_ + 1,
            static_cast<t_size>(2)
        );

        delay_buffer_.assign(
            buffer_size_ * static_cast<t_size>(channels_),
            static_cast<audio_sample>(0)
        );
        write_index_ = 0;
    }

    void reset() noexcept {
        std::fill(
            delay_buffer_.begin(),
            delay_buffer_.end(),
            static_cast<audio_sample>(0)
        );
        write_index_ = 0;
    }

    void process_frame(audio_sample* frame, unsigned channels) noexcept {
        if (frame == nullptr ||
            wet_mix_ <= 0.0 ||
            channels == 0 ||
            channels != channels_ ||
            buffer_size_ == 0 ||
            delay_buffer_.empty()) {
            return;
        }

        const t_size first_read =
            (write_index_ + buffer_size_ - first_delay_) % buffer_size_;
        const t_size second_read =
            (write_index_ + buffer_size_ - second_delay_) % buffer_size_;

        for (unsigned channel = 0; channel < channels_; ++channel) {
            const double input = static_cast<double>(frame[channel]);

            if (!std::isfinite(input)) {
                reset();
                return;
            }

            const t_size channel_base =
                static_cast<t_size>(channel) * buffer_size_;

            const double same_first = static_cast<double>(
                delay_buffer_[channel_base + first_read]
            );
            const double same_second = static_cast<double>(
                delay_buffer_[channel_base + second_read]
            );

            double cross_second = 0.0;

            if (channels_ >= 2 && channel < 2) {
                const unsigned other_channel = channel == 0 ? 1 : 0;
                const t_size other_base =
                    static_cast<t_size>(other_channel) * buffer_size_;

                cross_second = static_cast<double>(
                    delay_buffer_[other_base + second_read]
                );
            }

            const double reflection =
                (same_first * 0.58) +
                (same_second * 0.27) +
                (cross_second * 0.15);

            const double output =
                (input * dry_gain_) +
                (reflection * wet_mix_);

            if (!std::isfinite(output)) {
                reset();
                return;
            }

            delay_buffer_[channel_base + write_index_] =
                static_cast<audio_sample>(input);
            frame[channel] = static_cast<audio_sample>(output);
        }

        write_index_ = (write_index_ + 1) % buffer_size_;
    }

private:
    static t_size milliseconds_to_samples(
        double sample_rate,
        double milliseconds
    ) noexcept {
        const double samples =
            sample_rate * milliseconds * 0.001;

        if (!std::isfinite(samples) || samples < 1.0) {
            return 1;
        }

        return static_cast<t_size>(std::lround(samples));
    }

    void clear_configuration() noexcept {
        channels_ = 0;
        buffer_size_ = 0;
        first_delay_ = 0;
        second_delay_ = 0;
        write_index_ = 0;
        wet_mix_ = 0.0;
        dry_gain_ = 1.0;
        delay_buffer_.clear();
    }

    unsigned channels_ = 0;
    t_size buffer_size_ = 0;
    t_size first_delay_ = 0;
    t_size second_delay_ = 0;
    t_size write_index_ = 0;

    double wet_mix_ = 0.0;
    double dry_gain_ = 1.0;

    std::vector<audio_sample> delay_buffer_;
};

class reverb_processor {
public:
    void configure(
        double sample_rate,
        unsigned channels,
        float reverb,
        float master_strength
    ) {
        clear_configuration();

        sample_rate_ = sample_rate;
        channels_ = channels;
        wet_mix_ = effective_reverb_wet_mix(
            reverb,
            master_strength
        );
        decay_seconds_ = reverb_decay_seconds(reverb);

        if (!std::isfinite(sample_rate_) ||
            sample_rate_ <= 0.0 ||
            channels_ == 0 ||
            wet_mix_ <= 0.0) {
            clear_configuration();
            return;
        }

        lines_.resize(
            static_cast<std::size_t>(channels_) * reverb_comb_count
        );
        input_frame_.assign(channels_, 0.0);
        wet_frame_.assign(channels_, 0.0);

        for (unsigned channel = 0; channel < channels_; ++channel) {
            for (std::size_t index = 0; index < reverb_comb_count; ++index) {
                delay_line& line = line_for(channel, index);
                const double channel_offset_ms =
                    0.73 * static_cast<double>(channel);
                const double delay_ms =
                    reverb_comb_delay_ms[index] + channel_offset_ms;
                const t_size delay_samples = milliseconds_to_samples(
                    sample_rate_,
                    delay_ms
                );

                line.buffer.assign(
                    std::max<t_size>(delay_samples, 2),
                    static_cast<audio_sample>(0)
                );
                line.index = 0;
                line.damping_state = 0.0;

                const double delay_seconds =
                    static_cast<double>(line.buffer.size()) / sample_rate_;
                line.feedback = std::pow(
                    10.0,
                    (-3.0 * delay_seconds) / decay_seconds_
                );
                line.feedback = std::clamp(line.feedback, 0.0, 0.985);
            }
        }
    }

    void reset() noexcept {
        for (auto& line : lines_) {
            std::fill(
                line.buffer.begin(),
                line.buffer.end(),
                static_cast<audio_sample>(0)
            );
            line.index = 0;
            line.damping_state = 0.0;
        }
        std::fill(input_frame_.begin(), input_frame_.end(), 0.0);
        std::fill(wet_frame_.begin(), wet_frame_.end(), 0.0);
    }

    bool active() const noexcept {
        return wet_mix_ > 0.0 && channels_ > 0 && !lines_.empty();
    }

    double tail_duration_seconds() const noexcept {
        return active()
            ? decay_seconds_ + reverb_tail_extra_seconds
            : 0.0;
    }

    bool has_audible_tail() const noexcept {
        if (!active()) {
            return false;
        }

        double peak = 0.0;
        for (const auto& line : lines_) {
            peak = (std::max)(peak, std::abs(line.damping_state));
            for (const audio_sample sample : line.buffer) {
                peak = (std::max)(
                    peak,
                    std::abs(static_cast<double>(sample))
                );
                if (peak >= reverb_tail_peak_threshold) {
                    return true;
                }
            }
        }
        return false;
    }

    void process_frame(audio_sample* frame, unsigned channels) noexcept {
        if (frame == nullptr ||
            !active() ||
            channels != channels_ ||
            input_frame_.size() != channels_ ||
            wet_frame_.size() != channels_) {
            return;
        }

        for (unsigned channel = 0; channel < channels_; ++channel) {
            const double input = static_cast<double>(frame[channel]);
            if (!std::isfinite(input)) {
                reset();
                return;
            }
            input_frame_[channel] = input;
            wet_frame_[channel] = 0.0;
        }

        for (unsigned channel = 0; channel < channels_; ++channel) {
            double wet_sum = 0.0;

            for (std::size_t index = 0; index < reverb_comb_count; ++index) {
                delay_line& line = line_for(channel, index);
                const double delayed = static_cast<double>(
                    line.buffer[line.index]
                );
                const double damped =
                    ((1.0 - reverb_feedback_damping) * delayed) +
                    (reverb_feedback_damping * line.damping_state);
                line.damping_state = damped;

                const double feedback_sample =
                    input_frame_[channel] + (damped * line.feedback);

                if (!std::isfinite(feedback_sample)) {
                    reset();
                    return;
                }

                line.buffer[line.index] = static_cast<audio_sample>(
                    std::clamp(feedback_sample, -8.0, 8.0)
                );
                line.index = (line.index + 1) % line.buffer.size();
                wet_sum += damped;
            }

            wet_frame_[channel] =
                wet_sum / static_cast<double>(reverb_comb_count);
        }

        for (unsigned channel = 0; channel < channels_; ++channel) {
            double wet = wet_frame_[channel];

            if (channels_ >= 2 && channel < 2) {
                const unsigned other = channel == 0 ? 1 : 0;
                wet = (wet * 0.78) + (wet_frame_[other] * 0.22);
            }

            const double output =
                input_frame_[channel] + (wet * wet_mix_);

            if (!std::isfinite(output)) {
                reset();
                return;
            }

            frame[channel] = static_cast<audio_sample>(output);
        }
    }

private:
    struct delay_line {
        std::vector<audio_sample> buffer;
        t_size index = 0;
        double feedback = 0.0;
        double damping_state = 0.0;
    };

    static t_size milliseconds_to_samples(
        double sample_rate,
        double milliseconds
    ) noexcept {
        const double samples = sample_rate * milliseconds * 0.001;
        if (!std::isfinite(samples) || samples < 1.0) {
            return 1;
        }
        return static_cast<t_size>(std::lround(samples));
    }

    delay_line& line_for(unsigned channel, std::size_t index) noexcept {
        return lines_[
            static_cast<std::size_t>(channel) * reverb_comb_count + index
        ];
    }

    void clear_configuration() noexcept {
        sample_rate_ = 0.0;
        channels_ = 0;
        wet_mix_ = 0.0;
        decay_seconds_ = 0.0;
        lines_.clear();
        input_frame_.clear();
        wet_frame_.clear();
    }

    double sample_rate_ = 0.0;
    unsigned channels_ = 0;
    double wet_mix_ = 0.0;
    double decay_seconds_ = 0.0;
    std::vector<delay_line> lines_;
    std::vector<double> input_frame_;
    std::vector<double> wet_frame_;
};


class level_match_processor {
public:
    void configure(double sample_rate, bool enabled) noexcept {
        sample_rate_ = sample_rate;
        enabled_ = enabled;
        reset();
    }

    void reset() noexcept {
        smoothed_input_power_ = 0.0;
        smoothed_output_power_ = 0.0;
        current_gain_ = 1.0;
        initialized_ = false;
        gain_initialized_ = false;
    }

    double measure_power(
        const audio_sample* data,
        t_size sample_count
    ) const noexcept {
        if (data == nullptr || sample_count == 0) {
            return 0.0;
        }

        double sum = 0.0;
        t_size valid_samples = 0;

        for (t_size index = 0; index < sample_count; ++index) {
            const double value = static_cast<double>(data[index]);

            if (!std::isfinite(value)) {
                continue;
            }

            sum += value * value;
            ++valid_samples;
        }

        if (valid_samples == 0) {
            return 0.0;
        }

        return sum / static_cast<double>(valid_samples);
    }

    void process(
        audio_sample* data,
        t_size frames,
        unsigned channels,
        double input_power
    ) noexcept {
        if (!enabled_ ||
            data == nullptr ||
            frames == 0 ||
            channels == 0 ||
            !std::isfinite(sample_rate_) ||
            sample_rate_ <= 0.0 ||
            !std::isfinite(input_power) ||
            input_power <= level_match_silence_power) {
            return;
        }

        const t_size sample_count =
            frames * static_cast<t_size>(channels);
        const double output_power =
            measure_power(data, sample_count);

        if (!std::isfinite(output_power) ||
            output_power <= level_match_silence_power) {
            return;
        }

        const double elapsed_seconds =
            static_cast<double>(frames) / sample_rate_;
        const double meter_coefficient = std::exp(
            -elapsed_seconds / level_match_meter_seconds
        );

        if (!initialized_) {
            smoothed_input_power_ = input_power;
            smoothed_output_power_ = output_power;
            initialized_ = true;
        } else {
            smoothed_input_power_ =
                input_power +
                ((smoothed_input_power_ - input_power) *
                 meter_coefficient);
            smoothed_output_power_ =
                output_power +
                ((smoothed_output_power_ - output_power) *
                 meter_coefficient);
        }

        if (smoothed_input_power_ <= level_match_silence_power ||
            smoothed_output_power_ <= level_match_silence_power) {
            return;
        }

        double target_gain = std::sqrt(
            smoothed_input_power_ / smoothed_output_power_
        );

        // Level matching only attenuates enhancement gain.
        // It never boosts the processed signal above unity.
        target_gain = std::clamp(
            target_gain,
            level_match_minimum_gain,
            1.0
        );

        if (!std::isfinite(target_gain)) {
            return;
        }

        if (current_gain_ == 1.0 && !gain_initialized_) {
            current_gain_ = target_gain;
            gain_initialized_ = true;
        } else {
            const double time_constant =
                target_gain < current_gain_
                    ? level_match_attack_seconds
                    : level_match_release_seconds;

            const double gain_coefficient = std::exp(
                -elapsed_seconds / time_constant
            );

            current_gain_ =
                target_gain +
                ((current_gain_ - target_gain) * gain_coefficient);

            current_gain_ = std::clamp(
                current_gain_,
                level_match_minimum_gain,
                1.0
            );
        }

        if (current_gain_ >= 0.999999) {
            return;
        }

        for (t_size index = 0; index < sample_count; ++index) {
            const double value = static_cast<double>(data[index]);

            if (!std::isfinite(value)) {
                data[index] = static_cast<audio_sample>(0);
                continue;
            }

            data[index] = static_cast<audio_sample>(
                value * current_gain_
            );
        }
    }

    double current_gain() const noexcept {
        if (!enabled_ || !std::isfinite(current_gain_)) {
            return 1.0;
        }
        return std::clamp(
            current_gain_,
            level_match_minimum_gain,
            1.0
        );
    }

private:
    bool enabled_ = true;
    bool initialized_ = false;
    bool gain_initialized_ = false;

    double sample_rate_ = 0.0;
    double smoothed_input_power_ = 0.0;
    double smoothed_output_power_ = 0.0;
    double current_gain_ = 1.0;
};

class auto_headroom_processor {
public:
    void configure(double sample_rate, bool enabled) noexcept {
        enabled_ = enabled;
        sample_rate_ = sample_rate;
        reset();
    }

    void reset() noexcept {
        fast_peak_envelope_ = 0.0;
        sustained_peak_envelope_ = 0.0;
        current_gain_ = 1.0;
    }

    void process(
        audio_sample* data,
        t_size frames,
        unsigned channels
    ) noexcept {
        if (!enabled_ ||
            data == nullptr ||
            frames == 0 ||
            channels == 0 ||
            !std::isfinite(sample_rate_) ||
            sample_rate_ <= 0.0) {
            return;
        }

        const double peak_release_coefficient = std::exp(
            -1.0 /
            (sample_rate_ * auto_headroom_peak_release_seconds)
        );
        const double detector_attack_coefficient = std::exp(
            -1.0 /
            (sample_rate_ * auto_headroom_detector_attack_seconds)
        );
        const double detector_release_coefficient = std::exp(
            -1.0 /
            (sample_rate_ * auto_headroom_detector_release_seconds)
        );
        const double gain_attack_coefficient = std::exp(
            -1.0 /
            (sample_rate_ * auto_headroom_gain_attack_seconds)
        );
        const double gain_release_coefficient = std::exp(
            -1.0 /
            (sample_rate_ * auto_headroom_gain_release_seconds)
        );

        for (t_size frame = 0; frame < frames; ++frame) {
            const t_size frame_offset =
                frame * static_cast<t_size>(channels);
            double frame_peak = 0.0;

            for (unsigned channel = 0; channel < channels; ++channel) {
                const t_size index = frame_offset + channel;
                const double value = static_cast<double>(data[index]);

                if (!std::isfinite(value)) {
                    data[index] = static_cast<audio_sample>(0);
                    continue;
                }

                frame_peak = (std::max)(frame_peak, std::abs(value));
            }

            // Stage 1: preserve short transients instead of reacting to a
            // single block/sample peak. Fast peak capture plus a short hold
            // envelope feeds the slower sustained-peak detector below.
            if (frame_peak >= fast_peak_envelope_) {
                fast_peak_envelope_ = frame_peak;
            } else {
                fast_peak_envelope_ =
                    frame_peak +
                    ((fast_peak_envelope_ - frame_peak) *
                     peak_release_coefficient);
            }

            const double detector_coefficient =
                fast_peak_envelope_ > sustained_peak_envelope_
                    ? detector_attack_coefficient
                    : detector_release_coefficient;

            sustained_peak_envelope_ =
                fast_peak_envelope_ +
                ((sustained_peak_envelope_ - fast_peak_envelope_) *
                 detector_coefficient);

            sustained_peak_envelope_ = (std::max)(
                0.0,
                sustained_peak_envelope_
            );

            double target_gain = 1.0;

            if (sustained_peak_envelope_ > auto_headroom_ceiling) {
                target_gain =
                    auto_headroom_ceiling /
                    sustained_peak_envelope_;
            }

            target_gain = std::clamp(target_gain, 0.0, 1.0);

            // Stage 2: move the protection gain smoothly in both
            // directions. This deliberately is not a brick-wall limiter;
            // final True Peak control remains the downstream R128 stage.
            const double gain_coefficient =
                target_gain < current_gain_
                    ? gain_attack_coefficient
                    : gain_release_coefficient;

            current_gain_ =
                target_gain +
                ((current_gain_ - target_gain) * gain_coefficient);

            current_gain_ = std::clamp(
                current_gain_,
                0.0,
                1.0
            );

            if (current_gain_ >= 0.999999) {
                continue;
            }

            for (unsigned channel = 0; channel < channels; ++channel) {
                const t_size index = frame_offset + channel;
                data[index] = static_cast<audio_sample>(
                    static_cast<double>(data[index]) * current_gain_
                );
            }
        }
    }

    double current_gain() const noexcept {
        if (!enabled_ || !std::isfinite(current_gain_)) {
            return 1.0;
        }
        return std::clamp(current_gain_, 0.0, 1.0);
    }

private:
    bool enabled_ = true;
    double sample_rate_ = 0.0;
    double fast_peak_envelope_ = 0.0;
    double sustained_peak_envelope_ = 0.0;
    double current_gain_ = 1.0;
};

class dsp_sonic_refiner : public dsp_impl_base {
public:
    explicit dsp_sonic_refiner(const dsp_preset& preset)
        : settings_(sonic_refiner::parse_preset(preset)) {
        publish_adaptive_runtime(
            settings_.adaptive_tone_balance
                ? adaptive_runtime_state::waiting
                : adaptive_runtime_state::off,
            0.0,
            0.0
        );
    }

    static GUID g_get_guid() {
        return sonic_refiner::guid;
    }

    static void g_get_name(pfc::string_base& out) {
        out = "Sonic Refiner";
    }

    static bool g_get_default_preset(dsp_preset& out) {
        sonic_refiner::make_preset(sonic_refiner::settings{}, out);
        return true;
    }

#ifdef _WIN32
    static void g_show_config_popup(
        const dsp_preset& preset,
        HWND parent,
        dsp_preset_edit_callback& callback
    ) {
        run_config_popup(preset, parent, callback);
    }
#endif

    static bool g_have_config_popup() {
        return true;
    }

    bool on_chunk(audio_chunk* chunk, abort_callback& abort) override {
        abort.check();

        if (chunk == nullptr || chunk->is_empty()) {
            return true;
        }

        g_monitor_playback_active.store(
            true,
            std::memory_order_relaxed
        );

        if (!settings_.enabled) {
            g_monitor_auto_headroom_tenths_db.store(
                0,
                std::memory_order_relaxed
            );
            g_monitor_level_match_tenths_db.store(
                0,
                std::memory_order_relaxed
            );
            publish_adaptive_runtime(
                adaptive_runtime_state::off,
                0.0,
                0.0
            );
            g_last_tone_gain_valid.store(
                false,
                std::memory_order_relaxed
            );
            g_last_tone_was_adaptive.store(
                false,
                std::memory_order_relaxed
            );
            return true;
        }

        const bool analysis_requested =
            settings_.adaptive_tone_balance ||
            g_adaptive_ab_analysis_requested.load(
                std::memory_order_relaxed
            );

        const bool enhancement_active =
            settings_.master_strength > 0.0f &&
            (settings_.depth > 0.0f ||
             settings_.clarity > 0.0f ||
             settings_.width > 0.0f ||
             settings_.ambience > 0.0f ||
             settings_.reverb > 0.0f ||
             (settings_.crossfeed > 0.0f && settings_.crossfeed <= 100.0f));

        if (!enhancement_active &&
            std::abs(settings_.output_gain_db) <= 0.0001f &&
            !analysis_requested) {
            g_monitor_auto_headroom_tenths_db.store(
                0,
                std::memory_order_relaxed
            );
            g_monitor_level_match_tenths_db.store(
                0,
                std::memory_order_relaxed
            );
            return true;
        }

        const unsigned sample_rate = chunk->get_srate();
        const unsigned channels = chunk->get_channels();
        channel_config_ = chunk->get_channel_config();

        if (sample_rate == 0 || channels == 0) {
            return true;
        }

        if (sample_rate != sample_rate_ || channels != channels_) {
            const bool format_changed =
                sample_rate_ != 0 &&
                (sample_rate != sample_rate_ ||
                 channels != channels_);

            if (format_changed) {
                clear_adaptive_warm_state();
                g_last_tone_gain_valid.store(
                    false,
                    std::memory_order_relaxed
                );
                g_last_tone_was_adaptive.store(
                    false,
                    std::memory_order_relaxed
                );
            }

            configure_processors(
                sample_rate,
                channels,
                !format_changed
            );
        }

        audio_sample* data = chunk->get_data();
        const t_size frames = chunk->get_sample_count();

        if (data == nullptr || filters_.size() != channels) {
            return true;
        }

        if (settings_.adaptive_tone_balance) {
            tone_treble_presence_analyzer_.process(
                data,
                frames,
                channels
            );
        }

        adaptive_tone_balance_processor_.process(
            data,
            frames,
            channels,
            analysis_requested
        );

        const double desired_depth_gain_db =
            settings_.adaptive_tone_balance
                ? adaptive_tone_balance_processor_
                    .current_depth_gain_db()
                : effective_depth_gain_db(
                    settings_.depth,
                    settings_.master_strength
                );
        const double desired_clarity_gain_db =
            settings_.adaptive_tone_balance
                ? adaptive_tone_balance_processor_
                    .current_clarity_gain_db()
                : effective_clarity_gain_db(
                    settings_.clarity,
                    settings_.master_strength
                );

        advance_tone_transition(
            desired_depth_gain_db,
            desired_clarity_gain_db,
            static_cast<double>(frames) /
                static_cast<double>(sample_rate)
        );

        const t_size sample_count =
            frames * static_cast<t_size>(channels);
        const double input_power =
            settings_.level_matched_bypass
                ? level_match_processor_.measure_power(
                    data,
                    sample_count
                )
                : 0.0;

        for (t_size frame = 0; frame < frames; ++frame) {
            const t_size frame_offset = frame * channels;

            for (unsigned channel = 0; channel < channels; ++channel) {
                const t_size index = frame_offset + channel;
                data[index] = filters_[channel].process(data[index]);
            }

            if (channels >= 2 &&
                settings_.master_strength > 0.0f &&
                settings_.width > 0.0f) {
                audio_sample& left = data[frame_offset];
                audio_sample& right = data[frame_offset + 1];
                width_processor_.process(left, right);
            }

            // Crossfeed is stereo-only and sits after Width but before
            // Ambience/Reverb. OFF bypasses it completely.
            if (channels == 2 && crossfeed_processor_.enabled()) {
                audio_sample& left = data[frame_offset];
                audio_sample& right = data[frame_offset + 1];
                crossfeed_processor_.process(left, right);
            }

            if (settings_.master_strength > 0.0f &&
                settings_.ambience > 0.0f) {
                ambience_processor_.process_frame(
                    data + frame_offset,
                    channels
                );
            }

            if (settings_.master_strength > 0.0f &&
                settings_.reverb > 0.0f) {
                reverb_processor_.process_frame(
                    data + frame_offset,
                    channels
                );
            }
        }

        if (settings_.level_matched_bypass) {
            level_match_processor_.process(
                data,
                frames,
                channels,
                input_power
            );
            g_monitor_level_match_tenths_db.store(
                linear_gain_to_tenths_db(
                    level_match_processor_.current_gain()
                ),
                std::memory_order_relaxed
            );
        } else {
            g_monitor_level_match_tenths_db.store(
                0,
                std::memory_order_relaxed
            );
        }

        apply_output_gain(
            data,
            sample_count,
            settings_.output_gain_db
        );

        if (settings_.auto_headroom) {
            auto_headroom_processor_.process(
                data,
                frames,
                channels
            );
            g_monitor_auto_headroom_tenths_db.store(
                linear_gain_to_tenths_db(
                    auto_headroom_processor_.current_gain()
                ),
                std::memory_order_relaxed
            );
        } else {
            g_monitor_auto_headroom_tenths_db.store(
                0,
                std::memory_order_relaxed
            );
        }

        return true;
    }

    void on_endofplayback(abort_callback& abort) override {
        emit_reverb_tail(abort);
        adaptive_tone_balance_processor_.stop();
        reset_audio_processors();
        g_last_tone_gain_valid.store(
            false,
            std::memory_order_relaxed
        );
        g_last_tone_was_adaptive.store(
            false,
            std::memory_order_relaxed
        );
        g_monitor_auto_headroom_tenths_db.store(
            0,
            std::memory_order_relaxed
        );
        g_monitor_level_match_tenths_db.store(
            0,
            std::memory_order_relaxed
        );
    }

    void on_endoftrack(abort_callback& abort) override {
        emit_reverb_tail(abort);
        // Never carry crossfeed delay state into the next track.
        crossfeed_processor_.reset();
        adaptive_tone_balance_processor_
            .reset_for_discontinuity();
        tone_bass_body_comparison_analyzer_.reset();
        tone_treble_presence_analyzer_.reset();

        if (settings_.adaptive_tone_balance) {
            tone_transition_seconds_remaining_ =
                adaptive_reset_transition_seconds;
        }
    }

    void flush() override {
        adaptive_tone_balance_processor_
            .reset_for_discontinuity();
        reset_audio_processors();

        if (settings_.adaptive_tone_balance) {
            tone_transition_seconds_remaining_ =
                adaptive_reset_transition_seconds;
        }
    }

    double get_latency() override {
        return 0.0;
    }

    bool need_track_change_mark() override {
        return true;
    }

private:
    void emit_reverb_tail(abort_callback& abort) {
        if (!settings_.enabled ||
            settings_.master_strength <= 0.0f ||
            settings_.reverb <= 0.0f ||
            sample_rate_ == 0 ||
            channels_ == 0 ||
            channel_config_ == 0 ||
            !reverb_processor_.has_audible_tail()) {
            if (settings_.reverb > 0.0f) {
                reverb_processor_.reset();
            }
            return;
        }

        const double maximum_seconds =
            reverb_processor_.tail_duration_seconds();
        const t_size maximum_frames = static_cast<t_size>(
            std::ceil(maximum_seconds * static_cast<double>(sample_rate_))
        );
        const t_size block_frames = std::clamp<t_size>(
            static_cast<t_size>(sample_rate_ / 50),
            static_cast<t_size>(256),
            static_cast<t_size>(2048)
        );
        const t_size minimum_frames = static_cast<t_size>(
            std::ceil(0.10 * static_cast<double>(sample_rate_))
        );

        std::vector<audio_sample> block(
            block_frames * static_cast<t_size>(channels_),
            static_cast<audio_sample>(0)
        );

        t_size generated_frames = 0;
        unsigned quiet_blocks = 0;

        while (generated_frames < maximum_frames) {
            abort.check();

            const t_size frames = (std::min)(
                block_frames,
                maximum_frames - generated_frames
            );
            const t_size samples =
                frames * static_cast<t_size>(channels_);
            std::fill(
                block.begin(),
                block.begin() + samples,
                static_cast<audio_sample>(0)
            );

            double peak = 0.0;
            for (t_size frame_index = 0; frame_index < frames; ++frame_index) {
                audio_sample* frame =
                    block.data() + (frame_index * channels_);
                reverb_processor_.process_frame(frame, channels_);

                for (unsigned channel = 0; channel < channels_; ++channel) {
                    peak = (std::max)(
                        peak,
                        std::abs(static_cast<double>(frame[channel]))
                    );
                }
            }

            if (settings_.level_matched_bypass) {
                const double level_match_gain =
                    level_match_processor_.current_gain();
                for (t_size index = 0; index < samples; ++index) {
                    block[index] = static_cast<audio_sample>(
                        static_cast<double>(block[index]) *
                        level_match_gain
                    );
                }
            }

            apply_output_gain(
                block.data(),
                samples,
                settings_.output_gain_db
            );

            if (settings_.auto_headroom) {
                auto_headroom_processor_.process(
                    block.data(),
                    frames,
                    channels_
                );
            }

            generated_frames += frames;

            if (peak < reverb_tail_peak_threshold) {
                ++quiet_blocks;
            } else {
                quiet_blocks = 0;
            }

            if (quiet_blocks >= 3 && generated_frames >= minimum_frames) {
                break;
            }

            audio_chunk* tail = insert_chunk(samples);
            tail->set_data(
                block.data(),
                frames,
                channels_,
                sample_rate_,
                channel_config_
            );
        }

        // Never carry a venue tail into the next track.
        reverb_processor_.reset();
        ambience_processor_.reset();
    }

    void configure_processors(
        unsigned sample_rate,
        unsigned channels,
        bool allow_warm_start
    ) {
        sample_rate_ = sample_rate;
        channels_ = channels;

        filters_.assign(channels, channel_filters{});

        adaptive_tone_balance_processor_.configure(
            static_cast<double>(sample_rate),
            channels,
            settings_,
            allow_warm_start
        );

        tone_bass_body_comparison_analyzer_.configure(
            static_cast<double>(sample_rate),
            channels
        );

        tone_treble_presence_analyzer_.configure(
            static_cast<double>(sample_rate),
            channels
        );

        const double desired_depth_gain_db =
            settings_.adaptive_tone_balance
                ? adaptive_tone_balance_processor_
                    .current_depth_gain_db()
                : effective_depth_gain_db(
                    settings_.depth,
                    settings_.master_strength
                );
        const double desired_clarity_gain_db =
            settings_.adaptive_tone_balance
                ? adaptive_tone_balance_processor_
                    .current_clarity_gain_db()
                : effective_clarity_gain_db(
                    settings_.clarity,
                    settings_.master_strength
                );

        const bool previous_was_adaptive =
            g_last_tone_was_adaptive.load(
                std::memory_order_relaxed
            );
        const bool handoff_available =
            allow_warm_start &&
            (settings_.adaptive_tone_balance ||
             previous_was_adaptive) &&
            g_last_tone_gain_valid.load(
                std::memory_order_relaxed
            );

        if (handoff_available) {
            current_tone_depth_gain_db_ =
                tenths_to_db(
                    g_last_tone_depth_tenths_db.load(
                        std::memory_order_relaxed
                    )
                );
            current_tone_clarity_gain_db_ =
                tenths_to_db(
                    g_last_tone_clarity_tenths_db.load(
                        std::memory_order_relaxed
                    )
                );
            tone_transition_seconds_remaining_ =
                adaptive_reset_transition_seconds;
        } else {
            current_tone_depth_gain_db_ =
                desired_depth_gain_db;
            current_tone_clarity_gain_db_ =
                desired_clarity_gain_db;
            tone_transition_seconds_remaining_ = 0.0;
        }

        set_tone_filter_gains(
            current_tone_depth_gain_db_,
            current_tone_clarity_gain_db_,
            true
        );

        width_processor_.configure(
            static_cast<double>(sample_rate),
            settings_.width,
            settings_.master_strength
        );

        crossfeed_processor_.configure(
            static_cast<double>(sample_rate),
            channels,
            settings_.crossfeed,
            settings_.master_strength
        );

        ambience_processor_.configure(
            static_cast<double>(sample_rate),
            channels,
            settings_.ambience,
            settings_.master_strength
        );

        reverb_processor_.configure(
            static_cast<double>(sample_rate),
            channels,
            settings_.reverb,
            settings_.master_strength
        );

        level_match_processor_.configure(
            static_cast<double>(sample_rate),
            settings_.level_matched_bypass
        );

        auto_headroom_processor_.configure(
            static_cast<double>(sample_rate),
            settings_.auto_headroom
        );
    }

    void set_tone_filter_gains(
        double depth_gain_db,
        double clarity_gain_db,
        bool reset_state
    ) noexcept {
        if (!std::isfinite(depth_gain_db)) {
            depth_gain_db = 0.0;
        }
        if (!std::isfinite(clarity_gain_db)) {
            clarity_gain_db = 0.0;
        }

        const bool desired_depth_is_adaptive_band =
            settings_.adaptive_tone_balance;
        const bool depth_mode_changed =
            desired_depth_is_adaptive_band !=
                configured_depth_is_adaptive_band_;

        const bool depth_changed =
            reset_state ||
            depth_mode_changed ||
            std::abs(
                depth_gain_db -
                configured_depth_gain_db_
            ) >= 0.005;
        const bool clarity_changed =
            reset_state ||
            std::abs(
                clarity_gain_db -
                configured_clarity_gain_db_
            ) >= 0.005;

        if (!depth_changed && !clarity_changed) {
            return;
        }

        for (auto& filters : filters_) {
            if (depth_changed) {
                const bool reset_depth_state =
                    reset_state ||
                    depth_mode_changed;

                if (desired_depth_is_adaptive_band) {
                    filters.configure_adaptive_depth(
                        static_cast<double>(sample_rate_),
                        depth_gain_db,
                        reset_depth_state
                    );
                } else {
                    filters.configure_legacy_depth(
                        static_cast<double>(sample_rate_),
                        depth_gain_db,
                        reset_depth_state
                    );
                }
            }

            if (clarity_changed) {
                filters.clarity.set_high_shelf(
                    static_cast<double>(sample_rate_),
                    clarity_shelf_frequency_hz,
                    clarity_gain_db,
                    reset_state
                );
            }
        }

        configured_depth_gain_db_ = depth_gain_db;
        configured_depth_is_adaptive_band_ =
            desired_depth_is_adaptive_band;
        configured_clarity_gain_db_ = clarity_gain_db;
    }

    void advance_tone_transition(
        double desired_depth_gain_db,
        double desired_clarity_gain_db,
        double elapsed_seconds
    ) noexcept {
        if (!std::isfinite(elapsed_seconds) ||
            elapsed_seconds <= 0.0) {
            return;
        }

        if (tone_transition_seconds_remaining_ > 0.0) {
            const double fraction = std::clamp(
                elapsed_seconds /
                    tone_transition_seconds_remaining_,
                0.0,
                1.0
            );

            current_tone_depth_gain_db_ +=
                (desired_depth_gain_db -
                 current_tone_depth_gain_db_) *
                fraction;
            current_tone_clarity_gain_db_ +=
                (desired_clarity_gain_db -
                 current_tone_clarity_gain_db_) *
                fraction;

            tone_transition_seconds_remaining_ =
                (std::max)(
                    0.0,
                    tone_transition_seconds_remaining_ -
                        elapsed_seconds
                );
        } else {
            current_tone_depth_gain_db_ =
                desired_depth_gain_db;
            current_tone_clarity_gain_db_ =
                desired_clarity_gain_db;
        }

        set_tone_filter_gains(
            current_tone_depth_gain_db_,
            current_tone_clarity_gain_db_,
            false
        );

        g_last_tone_depth_tenths_db.store(
            db_to_tenths(current_tone_depth_gain_db_),
            std::memory_order_relaxed
        );
        g_last_tone_clarity_tenths_db.store(
            db_to_tenths(current_tone_clarity_gain_db_),
            std::memory_order_relaxed
        );
        g_last_tone_gain_valid.store(
            true,
            std::memory_order_relaxed
        );
        g_last_tone_was_adaptive.store(
            settings_.adaptive_tone_balance,
            std::memory_order_relaxed
        );
    }

    void reset_audio_processors() noexcept {
        for (auto& filters : filters_) {
            filters.reset();
        }

        width_processor_.reset();
        crossfeed_processor_.reset();
        ambience_processor_.reset();
        reverb_processor_.reset();
        level_match_processor_.reset();
        auto_headroom_processor_.reset();
        tone_bass_body_comparison_analyzer_.reset();
        tone_treble_presence_analyzer_.reset();
    }

    sonic_refiner::settings settings_;
    unsigned sample_rate_ = 0;
    unsigned channels_ = 0;
    unsigned channel_config_ = 0;
    std::vector<channel_filters> filters_;
    stereo_width_processor width_processor_;
    headphone_crossfeed_processor crossfeed_processor_;
    ambience_processor ambience_processor_;
    reverb_processor reverb_processor_;
    level_match_processor level_match_processor_;
    auto_headroom_processor auto_headroom_processor_;
    adaptive_tone_balance_processor
        adaptive_tone_balance_processor_;
    tone_bass_body_comparison_analyzer
        tone_bass_body_comparison_analyzer_;
    tone_treble_presence_analyzer
        tone_treble_presence_analyzer_;

    double configured_depth_gain_db_ = 0.0;
    bool configured_depth_is_adaptive_band_ = false;
    double configured_clarity_gain_db_ = 0.0;
    double current_tone_depth_gain_db_ = 0.0;
    double current_tone_clarity_gain_db_ = 0.0;
    double tone_transition_seconds_remaining_ = 0.0;
};

dsp_factory_t<dsp_sonic_refiner> g_dsp_factory;

#ifdef _WIN32

#pragma comment(lib, "Comdlg32.lib")

constexpr GUID guid_user_presets = {
    0x245f4c3a, 0x9b9e, 0x4f61,
    { 0x91, 0x6b, 0x2a, 0x77, 0x3e, 0x45, 0x19, 0xd2 }
};

constexpr t_size maximum_user_presets = 20;
constexpr t_size maximum_preset_name_characters = 40;

cfg_string g_user_presets(guid_user_presets, "");

constexpr GUID guid_adaptive_bass_boost_amount = {
    0x84d9c0e1, 0x7a42, 0x4b63,
    { 0x91, 0x2f, 0x38, 0x74, 0xa1, 0xd5, 0x6c, 0x20 }
};
constexpr GUID guid_adaptive_treble_boost_amount = {
    0x84d9c0e2, 0x7a42, 0x4b63,
    { 0x91, 0x2f, 0x38, 0x74, 0xa1, 0xd5, 0x6c, 0x20 }
};

cfg_string g_adaptive_bass_boost_amount(
    guid_adaptive_bass_boost_amount,
    "20"
);
cfg_string g_adaptive_treble_boost_amount(
    guid_adaptive_treble_boost_amount,
    "20"
);

int parse_adaptive_boost_amount(const char* serialized) noexcept {
    if (serialized == nullptr || *serialized == '\0') {
        return adaptive_boost_default_tenths_db;
    }

    char* end = nullptr;
    const long parsed = std::strtol(serialized, &end, 10);
    if (end == serialized || *end != '\0') {
        return adaptive_boost_default_tenths_db;
    }

    return static_cast<int>(std::clamp(
        parsed,
        0L,
        static_cast<long>(adaptive_boost_maximum_tenths_db)
    ));
}

void load_adaptive_boost_amounts() noexcept {
    g_adaptive_bass_boost_tenths_db.store(
        parse_adaptive_boost_amount(
            g_adaptive_bass_boost_amount.get_ptr()
        ),
        std::memory_order_relaxed
    );
    g_adaptive_treble_boost_tenths_db.store(
        parse_adaptive_boost_amount(
            g_adaptive_treble_boost_amount.get_ptr()
        ),
        std::memory_order_relaxed
    );
}

void save_adaptive_boost_amounts(
    int bass_tenths_db,
    int treble_tenths_db
) noexcept {
    const int safe_bass = std::clamp(
        bass_tenths_db,
        0,
        adaptive_boost_maximum_tenths_db
    );
    const int safe_treble = std::clamp(
        treble_tenths_db,
        0,
        adaptive_boost_maximum_tenths_db
    );

    char serialized[16] = {};
    std::snprintf(
        serialized,
        sizeof(serialized),
        "%d",
        safe_bass
    );
    g_adaptive_bass_boost_amount = serialized;

    std::snprintf(
        serialized,
        sizeof(serialized),
        "%d",
        safe_treble
    );
    g_adaptive_treble_boost_amount = serialized;

    g_adaptive_bass_boost_tenths_db.store(
        safe_bass,
        std::memory_order_relaxed
    );
    g_adaptive_treble_boost_tenths_db.store(
        safe_treble,
        std::memory_order_relaxed
    );
}

class adaptive_boost_settings_initquit : public initquit {
public:
    void on_init() override {
        load_adaptive_boost_amounts();
    }
};

static initquit_factory_t<adaptive_boost_settings_initquit>
    g_adaptive_boost_settings_initquit_factory;


constexpr GUID guid_ui_language = {
    0x7c189419, 0xe2e1, 0x4a1d,
    { 0xa5, 0x35, 0x1d, 0x63, 0xa4, 0x6c, 0x28, 0xf1 }
};

enum class ui_language : t_int32 {
    japanese = 0,
    english = 1
};

enum class ui_language_mode : t_int32 {
    automatic = 0,
    japanese = 1,
    english = 2
};

cfg_string g_ui_language(guid_ui_language, "");

constexpr GUID guid_preset_manager_window_size = {
    0x9f6b2c8d, 0x2c64, 0x4742,
    { 0x84, 0x14, 0xee, 0xe9, 0xe5, 0xde, 0x84, 0x55 }
};

cfg_string g_preset_manager_window_size(
    guid_preset_manager_window_size,
    ""
);

bool load_preset_manager_window_size(
    int& width,
    int& height
) noexcept {
    const char* saved =
        g_preset_manager_window_size.get_ptr();

    if (saved == nullptr || saved[0] == '\0') {
        return false;
    }

    int parsed_width = 0;
    int parsed_height = 0;

    if (
        std::sscanf(
            saved,
            "%d,%d",
            &parsed_width,
            &parsed_height
        ) != 2 ||
        parsed_width <= 0 ||
        parsed_height <= 0
    ) {
        return false;
    }

    width = parsed_width;
    height = parsed_height;
    return true;
}

void save_preset_manager_window_size(
    int width,
    int height
) {
    if (width <= 0 || height <= 0) {
        return;
    }

    char serialized[64] = {};
    std::snprintf(
        serialized,
        sizeof(serialized),
        "%d,%d",
        width,
        height
    );
    g_preset_manager_window_size = serialized;
}

constexpr GUID guid_preset_manager_split_ratio = {
    0x1f82989e, 0xee7b, 0x42fa,
    { 0x83, 0x63, 0x48, 0x64, 0x3b, 0xd1, 0x99, 0xdf }
};

cfg_string g_preset_manager_split_ratio(
    guid_preset_manager_split_ratio,
    ""
);

bool load_preset_manager_split_ratio(
    int& ratio_basis_points
) noexcept {
    const char* saved =
        g_preset_manager_split_ratio.get_ptr();

    if (saved == nullptr || saved[0] == '\0') {
        return false;
    }

    int parsed_ratio = 0;
    if (
        std::sscanf(
            saved,
            "%d",
            &parsed_ratio
        ) != 1 ||
        parsed_ratio <= 0 ||
        parsed_ratio >= 10000
    ) {
        return false;
    }

    ratio_basis_points = parsed_ratio;
    return true;
}

void save_preset_manager_split_ratio(
    int ratio_basis_points
) {
    if (
        ratio_basis_points <= 0 ||
        ratio_basis_points >= 10000
    ) {
        return;
    }

    char serialized[32] = {};
    std::snprintf(
        serialized,
        sizeof(serialized),
        "%d",
        ratio_basis_points
    );
    g_preset_manager_split_ratio = serialized;
}

// v0.4.0: modeless direct settings window opened from Playback.
// These HWNDs are runtime-only and are never serialized.
HWND g_direct_sonic_refiner_settings_window = nullptr;
HWND g_standard_sonic_refiner_settings_window = nullptr;
HWND g_sonic_refiner_monitor_window = nullptr;

constexpr GUID guid_processing_monitor_open = {
    0xb43c2d17, 0x2f86, 0x4c31,
    { 0xa4, 0xe1, 0x67, 0x91, 0x02, 0x54, 0xcb, 0x73 }
};
constexpr GUID guid_processing_monitor_position = {
    0x6fd8a123, 0x91ee, 0x4b7a,
    { 0x9d, 0x15, 0x38, 0xae, 0xd0, 0x6f, 0x44, 0x8c }
};
constexpr GUID guid_processing_monitor_topmost = {
    0x21c58eb4, 0x7d0a, 0x41f2,
    { 0x8e, 0xc5, 0xa9, 0x33, 0x5b, 0x17, 0x2d, 0xe6 }
};
constexpr GUID guid_processing_monitor_minimize_with_foobar2000 = {
    0x59ae204b, 0xda5a, 0x4476,
    { 0xa0, 0x35, 0x98, 0x44, 0xf8, 0xbc, 0xe6, 0x4e }
};

cfg_bool g_processing_monitor_open(
    guid_processing_monitor_open,
    false
);
cfg_string g_processing_monitor_position(
    guid_processing_monitor_position,
    ""
);
cfg_bool g_processing_monitor_topmost(
    guid_processing_monitor_topmost,
    false
);
cfg_bool g_processing_monitor_minimize_with_foobar2000(
    guid_processing_monitor_minimize_with_foobar2000,
    true
);

constexpr UINT wm_sonic_refiner_direct_chain_invalidated = WM_APP + 0x04A1;
constexpr UINT wm_sonic_refiner_preset_manager_drag_reorder = WM_APP + 0x04A2;

bool is_english(ui_language language) noexcept {
    return language == ui_language::english;
}

const wchar_t* localized(
    ui_language language,
    const wchar_t* japanese,
    const wchar_t* english
) noexcept {
    return is_english(language) ? english : japanese;
}

const char* localized_utf8(
    ui_language language,
    const char* japanese,
    const char* english
) noexcept {
    return is_english(language) ? english : japanese;
}

ui_language detect_default_ui_language() noexcept {
    const LANGID language_id = ::GetUserDefaultUILanguage();
    return PRIMARYLANGID(language_id) == LANG_JAPANESE
        ? ui_language::japanese
        : ui_language::english;
}

ui_language_mode load_ui_language_mode() noexcept {
    const char* saved = g_ui_language.get_ptr();

    if (saved != nullptr && std::strcmp(saved, "ja") == 0) {
        return ui_language_mode::japanese;
    }

    if (saved != nullptr && std::strcmp(saved, "en") == 0) {
        return ui_language_mode::english;
    }

    if (saved != nullptr && std::strcmp(saved, "auto") == 0) {
        return ui_language_mode::automatic;
    }

    g_ui_language = "auto";
    return ui_language_mode::automatic;
}

ui_language resolve_ui_language(
    ui_language_mode mode
) noexcept {
    if (mode == ui_language_mode::japanese) {
        return ui_language::japanese;
    }

    if (mode == ui_language_mode::english) {
        return ui_language::english;
    }

    return detect_default_ui_language();
}

ui_language load_ui_language() noexcept {
    return resolve_ui_language(load_ui_language_mode());
}

void save_ui_language_mode(ui_language_mode mode) noexcept {
    if (mode == ui_language_mode::japanese) {
        g_ui_language = "ja";
        return;
    }

    if (mode == ui_language_mode::english) {
        g_ui_language = "en";
        return;
    }

    g_ui_language = "auto";
}

struct user_preset {
    pfc::string8 name;
    sonic_refiner::settings value;
};

struct ab_comparison_value {
    float depth = 55.0f;
    float clarity = 45.0f;
    float width = 50.0f;
    float ambience = 40.0f;
    float reverb = 0.0f;
    float master_strength = 100.0f;
    bool adaptive_tone_balance = false;
    float crossfeed = 0.0f;
    bool adaptive_bass_boost_enabled = false;
    bool adaptive_treble_boost_enabled = false;
};

struct ab_comparison_slot {
    bool has_value = false;
    ab_comparison_value value;
};

ab_comparison_slot g_ab_slot_a;
ab_comparison_slot g_ab_slot_b;

ab_comparison_value capture_ab_comparison_value(
    const sonic_refiner::settings& settings
) noexcept {
    return {
        settings.depth,
        settings.clarity,
        settings.width,
        settings.ambience,
        settings.reverb,
        settings.master_strength,
        settings.adaptive_tone_balance,
        settings.crossfeed,
        settings.adaptive_bass_boost_enabled,
        settings.adaptive_treble_boost_enabled
    };
}

void apply_ab_comparison_value(
    const ab_comparison_value& value,
    sonic_refiner::settings& settings
) noexcept {
    settings.depth = value.depth;
    settings.clarity = value.clarity;
    settings.width = value.width;
    settings.ambience = value.ambience;
    settings.reverb = value.reverb;
    settings.master_strength = value.master_strength;
    settings.adaptive_tone_balance =
        value.adaptive_tone_balance;
    settings.crossfeed = value.crossfeed;
    settings.adaptive_bass_boost_enabled =
        value.adaptive_bass_boost_enabled;
    settings.adaptive_treble_boost_enabled =
        value.adaptive_treble_boost_enabled;
    settings = sonic_refiner::sanitize(settings);
}

struct built_in_preset {
    const wchar_t* name_japanese;
    const wchar_t* name_english;
    sonic_refiner::settings value;
};

const built_in_preset g_built_in_presets[] = {
    { L"標準", L"Standard", { 55.0f, 45.0f, 50.0f, 40.0f, 0.0f, 100.0f, 0.0f, true, true, true, false } },
    { L"固定低域強化", L"Fixed Bass Boost", { 90.0f, 30.0f, 30.0f, 25.0f, 0.0f, 100.0f, 0.0f, true, true, true, false } },
    { L"ボーカル重視", L"Vocal Focus", { 35.0f, 90.0f, 25.0f, 25.0f, 0.0f, 100.0f, 0.0f, true, true, true, false } },
    { L"ワイド", L"Wide", { 40.0f, 45.0f, 90.0f, 30.0f, 0.0f, 100.0f, 0.0f, true, true, true, false } },
    { L"ライブ", L"Live", { 55.0f, 50.0f, 70.0f, 80.0f, 0.0f, 100.0f, 0.0f, true, true, true, false } },
    { L"ヘッドホン", L"Headphones", { 45.0f, 50.0f, 65.0f, 40.0f, 0.0f, 100.0f, 0.0f, true, true, true, false } },
    { L"超低域強化", L"Extreme Bass", { 100.0f, 35.0f, 30.0f, 20.0f, 0.0f, 100.0f, 0.0f, true, true, true, false } },
    { L"超明瞭", L"Extreme Clarity", { 30.0f, 100.0f, 25.0f, 20.0f, 0.0f, 100.0f, 0.0f, true, true, true, false } },
    { L"超ワイド", L"Extreme Wide", { 30.0f, 40.0f, 100.0f, 25.0f, 0.0f, 100.0f, 0.0f, true, true, true, false } },
    { L"大ホール", L"Large Hall", { 45.0f, 45.0f, 75.0f, 100.0f, 0.0f, 100.0f, 0.0f, true, true, true, false } },
    { L"フルブースト", L"Full Boost", { 100.0f, 100.0f, 100.0f, 100.0f, 0.0f, 100.0f, 0.0f, true, true, true, false } },
    { L"適応型標準", L"Adaptive Standard", { 100.0f, 100.0f, 50.0f, 40.0f, 0.0f, 100.0f, 0.0f, true, true, true, true } },
    { L"適応型低域強調", L"Adaptive Bass Emphasis", { 100.0f, 65.0f, 50.0f, 40.0f, 0.0f, 100.0f, 0.0f, true, true, true, true } },
    { L"適応型高域強調", L"Adaptive Treble Emphasis", { 65.0f, 100.0f, 50.0f, 40.0f, 0.0f, 100.0f, 0.0f, true, true, true, true } },
    { L"適応型ホール", L"Adaptive Hall", { 100.0f, 100.0f, 60.0f, 55.0f, 50.0f, 100.0f, 0.0f, true, true, true, true } },
    { L"適応型アリーナ", L"Adaptive Arena", { 100.0f, 100.0f, 72.0f, 65.0f, 68.0f, 100.0f, 0.0f, true, true, true, true } },
    { L"適応型ドーム", L"Adaptive Dome", { 100.0f, 100.0f, 85.0f, 75.0f, 85.0f, 100.0f, 0.0f, true, true, true, true } },
    { L"適応型野外", L"Adaptive Open Air", { 100.0f, 100.0f, 75.0f, 20.0f, 10.0f, 100.0f, 0.0f, true, true, true, true } },
    { L"適応型ヘッドホン自然定位", L"Adaptive Headphone Natural Imaging", { 100.0f, 100.0f, 0.0f, 20.0f, 0.0f, 100.0f, 0.0f, true, true, true, true, 50.0f } },
    { L"ベースブースト", L"Adaptive Bass Boost", { 100.0f, 100.0f, 0.0f, 0.0f, 0.0f, 100.0f, 0.0f, true, true, true, true, 0.0f, true, false } },
    { L"トレブルブースト", L"Adaptive Treble Boost", { 100.0f, 100.0f, 0.0f, 0.0f, 0.0f, 100.0f, 0.0f, true, true, true, true, 0.0f, false, true } },
    { L"ベース＆トレブルブースト", L"Adaptive Bass & Treble Boost", { 100.0f, 100.0f, 0.0f, 0.0f, 0.0f, 100.0f, 0.0f, true, true, true, true, 0.0f, true, true } },
};
const wchar_t* built_in_preset_name(
    const built_in_preset& preset,
    ui_language language
) noexcept {
    return is_english(language)
        ? preset.name_english
        : preset.name_japanese;
}

constexpr t_size built_in_preset_count =
    sizeof(g_built_in_presets) /
    sizeof(g_built_in_presets[0]);

bool built_in_preset_settings_match(
    const sonic_refiner::settings& left,
    const sonic_refiner::settings& right
) noexcept {
    constexpr float tolerance = 0.001f;

    const auto same_float = [tolerance](float a, float b) noexcept {
        return std::abs(a - b) <= tolerance;
    };

    return
        same_float(left.depth, right.depth) &&
        same_float(left.clarity, right.clarity) &&
        same_float(left.width, right.width) &&
        same_float(left.ambience, right.ambience) &&
        same_float(left.reverb, right.reverb) &&
        same_float(left.crossfeed, right.crossfeed) &&
        same_float(left.master_strength, right.master_strength) &&
        same_float(left.output_gain_db, right.output_gain_db) &&
        left.auto_headroom == right.auto_headroom &&
        left.level_matched_bypass == right.level_matched_bypass &&
        left.enabled == right.enabled &&
        left.adaptive_tone_balance == right.adaptive_tone_balance &&
        left.adaptive_bass_boost_enabled ==
            right.adaptive_bass_boost_enabled &&
        left.adaptive_treble_boost_enabled ==
            right.adaptive_treble_boost_enabled;
}

int find_matching_builtin_preset_index(
    const sonic_refiner::settings& current
) noexcept {
    const sonic_refiner::settings safe =
        sonic_refiner::sanitize(current);

    for (t_size index = 0;
         index < built_in_preset_count;
         ++index) {
        const sonic_refiner::settings preset =
            sonic_refiner::sanitize(
                g_built_in_presets[index].value
            );

        if (built_in_preset_settings_match(safe, preset)) {
            return static_cast<int>(index);
        }
    }

    return -1;
}

int hex_value(char value) noexcept {
    if (value >= '0' && value <= '9') {
        return value - '0';
    }

    if (value >= 'a' && value <= 'f') {
        return 10 + (value - 'a');
    }

    if (value >= 'A' && value <= 'F') {
        return 10 + (value - 'A');
    }

    return -1;
}

std::string encode_preset_name(const char* value) {
    static constexpr char digits[] = "0123456789ABCDEF";

    std::string encoded;

    if (value == nullptr) {
        return encoded;
    }

    const auto* bytes =
        reinterpret_cast<const unsigned char*>(value);

    while (*bytes != 0) {
        encoded.push_back(digits[(*bytes >> 4) & 0x0f]);
        encoded.push_back(digits[*bytes & 0x0f]);
        ++bytes;
    }

    return encoded;
}

bool decode_preset_name(
    const std::string& encoded,
    pfc::string8& output
) {
    if (encoded.empty() || (encoded.size() % 2) != 0) {
        return false;
    }

    std::string decoded;
    decoded.reserve(encoded.size() / 2);

    for (std::size_t index = 0;
         index < encoded.size();
         index += 2) {
        const int high = hex_value(encoded[index]);
        const int low = hex_value(encoded[index + 1]);

        if (high < 0 || low < 0) {
            return false;
        }

        decoded.push_back(
            static_cast<char>((high << 4) | low)
        );
    }

    if (decoded.empty() ||
        decoded.find('\0') != std::string::npos) {
        return false;
    }

    output.set_string(decoded.c_str(), decoded.size());
    return true;
}

std::vector<std::string> split_tab_fields(
    const std::string& line
) {
    std::vector<std::string> fields;
    std::size_t begin = 0;

    while (true) {
        const std::size_t separator = line.find('\t', begin);

        if (separator == std::string::npos) {
            fields.push_back(line.substr(begin));
            break;
        }

        fields.push_back(
            line.substr(begin, separator - begin)
        );
        begin = separator + 1;
    }

    return fields;
}

bool parse_integer(
    const std::string& text,
    int& output
) noexcept {
    if (text.empty()) {
        return false;
    }

    char* end = nullptr;
    const long value = std::strtol(text.c_str(), &end, 10);

    if (end == text.c_str() ||
        end == nullptr ||
        *end != '\0') {
        return false;
    }

    output = static_cast<int>(value);
    return true;
}

bool is_boolean_integer(int value) noexcept {
    return value == 0 || value == 1;
}

std::string serialize_user_presets(
    const std::vector<user_preset>& presets
) {
    std::ostringstream stream;
    stream << "SRP8\n";

    const std::size_t count = (std::min)(
        presets.size(),
        static_cast<std::size_t>(maximum_user_presets)
    );

    for (std::size_t index = 0; index < count; ++index) {
        const user_preset& preset = presets[index];
        const sonic_refiner::settings value =
            sonic_refiner::sanitize(preset.value);

        stream
            << encode_preset_name(preset.name.get_ptr())
            << '\t'
            << static_cast<int>(std::lround(value.depth))
            << '\t'
            << static_cast<int>(std::lround(value.clarity))
            << '\t'
            << static_cast<int>(std::lround(value.width))
            << '\t'
            << static_cast<int>(std::lround(value.ambience))
            << '\t'
            << static_cast<int>(std::lround(value.reverb))
            << '\t'
            << static_cast<int>(
                std::lround(value.master_strength)
            )
            << '\t'
            << static_cast<int>(
                std::lround(value.output_gain_db * 2.0f)
            )
            << '\t'
            << (value.auto_headroom ? 1 : 0)
            << '\t'
            << (value.level_matched_bypass ? 1 : 0)
            << '\t'
            << (value.enabled ? 1 : 0)
            << '\t'
            << (value.adaptive_tone_balance ? 1 : 0)
            << '\t'
            << static_cast<int>(std::lround(value.crossfeed))
            << '\t'
            << (value.adaptive_bass_boost_enabled ? 1 : 0)
            << '\t'
            << (value.adaptive_treble_boost_enabled ? 1 : 0)
            << '\n';
    }

    return stream.str();
}

bool parse_user_presets(
    const std::string& serialized,
    std::vector<user_preset>& presets,
    bool strict
) {
    presets.clear();

    std::istringstream stream(serialized);
    std::string line;

    if (!std::getline(stream, line)) {
        return false;
    }

    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    const bool srp1_format = line == "SRP1";
    const bool srp2_format = line == "SRP2";
    const bool srp3_format = line == "SRP3";
    const bool srp4_format = line == "SRP4";
    const bool srp5_format = line == "SRP5";
    const bool srp6_format = line == "SRP6";
    const bool srp7_format = line == "SRP7";
    const bool srp8_format = line == "SRP8";

    if (!srp1_format &&
        !srp2_format &&
        !srp3_format &&
        !srp4_format &&
        !srp5_format &&
        !srp6_format &&
        !srp7_format &&
        !srp8_format) {
        return false;
    }

    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        if (line.empty()) {
            continue;
        }

        if (presets.size() >= maximum_user_presets) {
            return strict ? false : true;
        }

        const std::vector<std::string> fields =
            split_tab_fields(line);
        const std::size_t expected_fields =
            srp8_format ? 15 :
            srp7_format ? 14 :
            srp6_format ? 13 :
            srp5_format ? 12 :
            srp4_format ? 11 :
            srp3_format ? 10 :
            srp2_format ? 9 : 8;

        if (fields.size() != expected_fields) {
            if (strict) {
                return false;
            }
            continue;
        }

        user_preset preset;

        if (!decode_preset_name(fields[0], preset.name)) {
            if (strict) {
                return false;
            }
            continue;
        }

        int depth = 0;
        int clarity = 0;
        int width = 0;
        int ambience = 0;
        int reverb = 0;
        int crossfeed = 0;
        int master_strength = 100;
        int output_gain_steps = 0;
        int auto_headroom = 0;
        int level_match = 0;
        int enabled = 0;
        int adaptive_tone_balance = 0;
        int legacy_adaptive_boost_preset = 0;
        int adaptive_bass_boost_enabled = 0;
        int adaptive_treble_boost_enabled = 0;

        bool parsed =
            parse_integer(fields[1], depth) &&
            parse_integer(fields[2], clarity) &&
            parse_integer(fields[3], width) &&
            parse_integer(fields[4], ambience);

        if (srp8_format || srp7_format || srp6_format || srp5_format) {
            parsed = parsed &&
                parse_integer(fields[5], reverb) &&
                parse_integer(fields[6], master_strength) &&
                parse_integer(fields[7], output_gain_steps) &&
                parse_integer(fields[8], auto_headroom) &&
                parse_integer(fields[9], level_match) &&
                parse_integer(fields[10], enabled) &&
                parse_integer(
                    fields[11],
                    adaptive_tone_balance
                ) &&
                (!(srp6_format || srp7_format || srp8_format) ||
                    parse_integer(fields[12], crossfeed)) &&
                (!srp7_format ||
                    parse_integer(
                        fields[13],
                        legacy_adaptive_boost_preset
                    )) &&
                (!srp8_format ||
                    (
                        parse_integer(
                            fields[13],
                            adaptive_bass_boost_enabled
                        ) &&
                        parse_integer(
                            fields[14],
                            adaptive_treble_boost_enabled
                        )
                    ));
        } else if (srp4_format) {
            parsed = parsed &&
                parse_integer(fields[5], master_strength) &&
                parse_integer(fields[6], output_gain_steps) &&
                parse_integer(fields[7], auto_headroom) &&
                parse_integer(fields[8], level_match) &&
                parse_integer(fields[9], enabled) &&
                parse_integer(
                    fields[10],
                    adaptive_tone_balance
                );
        } else if (srp3_format) {
            parsed = parsed &&
                parse_integer(fields[5], master_strength) &&
                parse_integer(fields[6], output_gain_steps) &&
                parse_integer(fields[7], auto_headroom) &&
                parse_integer(fields[8], level_match) &&
                parse_integer(fields[9], enabled);
        } else if (srp2_format) {
            parsed = parsed &&
                parse_integer(fields[5], output_gain_steps) &&
                parse_integer(fields[6], auto_headroom) &&
                parse_integer(fields[7], level_match) &&
                parse_integer(fields[8], enabled);
        } else {
            parsed = parsed &&
                parse_integer(fields[5], auto_headroom) &&
                parse_integer(fields[6], level_match) &&
                parse_integer(fields[7], enabled);
        }

        const bool values_valid =
            parsed &&
            depth >= 0 && depth <= 100 &&
            clarity >= 0 && clarity <= 100 &&
            width >= 0 && width <= 100 &&
            ambience >= 0 && ambience <= 100 &&
            (!(srp5_format || srp6_format || srp7_format || srp8_format) || (reverb >= 0 && reverb <= 100)) &&
            (!(srp6_format || srp7_format || srp8_format) || (crossfeed >= 0 && crossfeed <= 100)) &&
            (!(srp3_format || srp4_format || srp5_format || srp6_format || srp7_format || srp8_format) ||
                (master_strength >= 0 &&
                 master_strength <= 100)) &&
            (srp1_format ||
                (output_gain_steps >= -24 &&
                 output_gain_steps <= 12)) &&
            is_boolean_integer(auto_headroom) &&
            is_boolean_integer(level_match) &&
            is_boolean_integer(enabled) &&
            (!(srp4_format || srp5_format || srp6_format || srp7_format || srp8_format) ||
                is_boolean_integer(adaptive_tone_balance)) &&
            (!srp7_format ||
                is_boolean_integer(legacy_adaptive_boost_preset)) &&
            (!srp8_format ||
                (
                    is_boolean_integer(adaptive_bass_boost_enabled) &&
                    is_boolean_integer(adaptive_treble_boost_enabled)
                ));

        if (!values_valid) {
            if (strict) {
                return false;
            }
            continue;
        }

        preset.value.depth = static_cast<float>(depth);
        preset.value.clarity = static_cast<float>(clarity);
        preset.value.width = static_cast<float>(width);
        preset.value.ambience = static_cast<float>(ambience);
        preset.value.reverb = (srp5_format || srp6_format || srp7_format || srp8_format)
            ? static_cast<float>(reverb)
            : 0.0f;
        preset.value.crossfeed = (srp6_format || srp7_format || srp8_format)
            ? static_cast<float>(crossfeed)
            : 0.0f;
        if (srp8_format) {
            preset.value.adaptive_bass_boost_enabled =
                adaptive_bass_boost_enabled != 0;
            preset.value.adaptive_treble_boost_enabled =
                adaptive_treble_boost_enabled != 0;
        } else if (srp7_format) {
            const auto migration =
                sonic_refiner::detail::migrate_legacy_adaptive_boost(
                    legacy_adaptive_boost_preset != 0,
                    preset.value.depth,
                    preset.value.clarity,
                    preset.value.width,
                    preset.value.ambience,
                    preset.value.reverb,
                    static_cast<double>(master_strength),
                    static_cast<double>(output_gain_steps) * 0.5,
                    auto_headroom != 0,
                    level_match != 0,
                    enabled != 0,
                    adaptive_tone_balance != 0,
                    preset.value.crossfeed
                );
            preset.value.adaptive_bass_boost_enabled =
                migration.bass_boost_enabled;
            preset.value.adaptive_treble_boost_enabled =
                migration.treble_boost_enabled;
            if (migration.restore_both_auto_bands) {
                preset.value.depth = 100.0f;
                preset.value.clarity = 100.0f;
            }
        }
        preset.value.master_strength =
            (srp3_format || srp4_format || srp5_format ||
             srp6_format || srp7_format || srp8_format)
                ? static_cast<float>(master_strength)
                : 100.0f;
        preset.value.output_gain_db = srp1_format
            ? 0.0f
            : static_cast<float>(output_gain_steps) * 0.5f;
        preset.value.auto_headroom = auto_headroom != 0;
        preset.value.level_matched_bypass = level_match != 0;
        preset.value.enabled = enabled != 0;
        preset.value.adaptive_tone_balance =
            (srp4_format || srp5_format || srp6_format || srp7_format || srp8_format) &&
            adaptive_tone_balance != 0;
        preset.value = sonic_refiner::sanitize(preset.value);

        bool duplicate = false;

        for (const auto& existing : presets) {
            if (std::strcmp(
                    existing.name.get_ptr(),
                    preset.name.get_ptr()
                ) == 0) {
                duplicate = true;
                break;
            }
        }

        if (duplicate) {
            if (strict) {
                return false;
            }
            continue;
        }

        presets.push_back(preset);
    }

    return true;
}

std::vector<user_preset> load_user_presets() {
    std::vector<user_preset> presets;

    parse_user_presets(
        g_user_presets.get_ptr(),
        presets,
        false
    );

    return presets;
}

void save_user_presets(
    const std::vector<user_preset>& presets
) {
    const std::string serialized =
        serialize_user_presets(presets);

    g_user_presets = serialized.c_str();
}

std::string make_preset_backup(
    const std::vector<user_preset>& presets
) {
    return std::string("SONIC_REFINER_PRESET_BACKUP_V1\n") +
        serialize_user_presets(presets);
}

bool parse_preset_backup(
    std::string backup,
    std::vector<user_preset>& presets
) {
    if (backup.size() >= 3 &&
        static_cast<unsigned char>(backup[0]) == 0xef &&
        static_cast<unsigned char>(backup[1]) == 0xbb &&
        static_cast<unsigned char>(backup[2]) == 0xbf) {
        backup.erase(0, 3);
    }

    constexpr char magic[] =
        "SONIC_REFINER_PRESET_BACKUP_V1\n";
    constexpr std::size_t magic_length =
        sizeof(magic) - 1;

    if (backup.size() < magic_length ||
        backup.compare(0, magic_length, magic) != 0) {
        return false;
    }

    return parse_user_presets(
        backup.substr(magic_length),
        presets,
        true
    );
}

bool choose_preset_export_path(
    HWND parent,
    ui_language language,
    std::wstring& path
) {
    wchar_t file_name[32768] =
        L"Sonic_Refiner_User_Presets.srpbackup";

    constexpr wchar_t japanese_filter[] =
        L"Sonic Refiner プリセット (*.srpbackup)\0"
        L"*.srpbackup\0"
        L"すべてのファイル (*.*)\0"
        L"*.*\0\0";
    constexpr wchar_t english_filter[] =
        L"Sonic Refiner Presets (*.srpbackup)\0"
        L"*.srpbackup\0"
        L"All Files (*.*)\0"
        L"*.*\0\0";

    OPENFILENAMEW dialog = {};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = parent;
    dialog.lpstrFilter = is_english(language)
        ? english_filter
        : japanese_filter;
    dialog.lpstrFile = file_name;
    dialog.nMaxFile = static_cast<DWORD>(_countof(file_name));
    dialog.lpstrDefExt = L"srpbackup";
    dialog.lpstrTitle = localized(
        language,
        L"任意プリセットを書き出す",
        L"Export User Presets"
    );
    dialog.Flags =
        OFN_OVERWRITEPROMPT |
        OFN_PATHMUSTEXIST |
        OFN_HIDEREADONLY |
        OFN_NOCHANGEDIR;

    if (!::GetSaveFileNameW(&dialog)) {
        return false;
    }

    path = file_name;
    return true;
}

bool choose_preset_backup_path(
    HWND parent,
    ui_language language,
    std::wstring& path
) {
    wchar_t file_name[32768] =
        L"Sonic_Refiner_User_Presets.srpbackup";

    constexpr wchar_t japanese_filter[] =
        L"Sonic Refiner プリセット (*.srpbackup)\0"
        L"*.srpbackup\0"
        L"すべてのファイル (*.*)\0"
        L"*.*\0\0";
    constexpr wchar_t english_filter[] =
        L"Sonic Refiner Presets (*.srpbackup)\0"
        L"*.srpbackup\0"
        L"All Files (*.*)\0"
        L"*.*\0\0";

    OPENFILENAMEW dialog = {};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = parent;
    dialog.lpstrFilter = is_english(language)
        ? english_filter
        : japanese_filter;
    dialog.lpstrFile = file_name;
    dialog.nMaxFile = static_cast<DWORD>(_countof(file_name));
    dialog.lpstrDefExt = L"srpbackup";
    dialog.lpstrTitle = localized(
        language,
        L"任意プリセットをバックアップ",
        L"Backup User Presets"
    );
    dialog.Flags =
        OFN_OVERWRITEPROMPT |
        OFN_PATHMUSTEXIST |
        OFN_HIDEREADONLY |
        OFN_NOCHANGEDIR;

    if (!::GetSaveFileNameW(&dialog)) {
        return false;
    }

    path = file_name;
    return true;
}

bool choose_preset_restore_path(
    HWND parent,
    ui_language language,
    std::wstring& path
) {
    wchar_t file_name[32768] = L"";

    constexpr wchar_t japanese_filter[] =
        L"Sonic Refiner プリセット (*.srpbackup)\0"
        L"*.srpbackup\0"
        L"すべてのファイル (*.*)\0"
        L"*.*\0\0";
    constexpr wchar_t english_filter[] =
        L"Sonic Refiner Presets (*.srpbackup)\0"
        L"*.srpbackup\0"
        L"All Files (*.*)\0"
        L"*.*\0\0";

    OPENFILENAMEW dialog = {};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = parent;
    dialog.lpstrFilter = is_english(language)
        ? english_filter
        : japanese_filter;
    dialog.lpstrFile = file_name;
    dialog.nMaxFile = static_cast<DWORD>(_countof(file_name));
    dialog.lpstrDefExt = L"srpbackup";
    dialog.lpstrTitle = localized(
        language,
        L"任意プリセットを復元",
        L"Restore User Presets"
    );
    dialog.Flags =
        OFN_FILEMUSTEXIST |
        OFN_PATHMUSTEXIST |
        OFN_HIDEREADONLY |
        OFN_NOCHANGEDIR;

    if (!::GetOpenFileNameW(&dialog)) {
        return false;
    }

    path = file_name;
    return true;
}

bool choose_preset_import_path(
    HWND parent,
    ui_language language,
    std::wstring& path
) {
    wchar_t file_name[32768] = {};

    constexpr wchar_t japanese_filter[] =
        L"Sonic Refiner プリセット (*.srpbackup)\0"
        L"*.srpbackup\0"
        L"すべてのファイル (*.*)\0"
        L"*.*\0\0";
    constexpr wchar_t english_filter[] =
        L"Sonic Refiner Presets (*.srpbackup)\0"
        L"*.srpbackup\0"
        L"All Files (*.*)\0"
        L"*.*\0\0";

    OPENFILENAMEW dialog = {};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = parent;
    dialog.lpstrFilter = is_english(language)
        ? english_filter
        : japanese_filter;
    dialog.lpstrFile = file_name;
    dialog.nMaxFile = static_cast<DWORD>(_countof(file_name));
    dialog.lpstrDefExt = L"srpbackup";
    dialog.lpstrTitle = localized(
        language,
        L"任意プリセットを読み込む",
        L"Import User Presets"
    );
    dialog.Flags =
        OFN_FILEMUSTEXIST |
        OFN_PATHMUSTEXIST |
        OFN_HIDEREADONLY |
        OFN_NOCHANGEDIR;

    if (!::GetOpenFileNameW(&dialog)) {
        return false;
    }

    path = file_name;
    return true;
}

bool write_preset_backup_file(
    const std::wstring& path,
    const std::string& data
) noexcept {
    if (data.empty() || data.size() > 1024 * 1024) {
        return false;
    }

    HANDLE file = ::CreateFileW(
        path.c_str(),
        GENERIC_WRITE,
        0,
        nullptr,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );

    if (file == INVALID_HANDLE_VALUE) {
        return false;
    }

    DWORD bytes_written = 0;
    const BOOL written = ::WriteFile(
        file,
        data.data(),
        static_cast<DWORD>(data.size()),
        &bytes_written,
        nullptr
    );

    const BOOL closed = ::CloseHandle(file);

    return written &&
        closed &&
        bytes_written == static_cast<DWORD>(data.size());
}

bool read_preset_backup_file(
    const std::wstring& path,
    std::string& data
) noexcept {
    data.clear();

    HANDLE file = ::CreateFileW(
        path.c_str(),
        GENERIC_READ,
        FILE_SHARE_READ,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );

    if (file == INVALID_HANDLE_VALUE) {
        return false;
    }

    LARGE_INTEGER size = {};

    if (!::GetFileSizeEx(file, &size) ||
        size.QuadPart <= 0 ||
        size.QuadPart > 1024 * 1024) {
        ::CloseHandle(file);
        return false;
    }

    data.resize(static_cast<std::size_t>(size.QuadPart));

    DWORD bytes_read = 0;
    const BOOL read = ::ReadFile(
        file,
        data.data(),
        static_cast<DWORD>(data.size()),
        &bytes_read,
        nullptr
    );

    const BOOL closed = ::CloseHandle(file);

    if (!read ||
        !closed ||
        bytes_read != static_cast<DWORD>(data.size())) {
        data.clear();
        return false;
    }

    return true;
}

int find_user_preset(
    const std::vector<user_preset>& presets,
    const char* name
) noexcept {
    if (name == nullptr) {
        return -1;
    }

    for (std::size_t index = 0;
         index < presets.size();
         ++index) {
        if (std::strcmp(
                presets[index].name.get_ptr(),
                name
            ) == 0) {
            return static_cast<int>(index);
        }
    }

    return -1;
}

std::wstring preset_name_to_wide(const char* name) {
    pfc::stringcvt::string_wide_from_utf8 converted(
        name != nullptr ? name : ""
    );

    return converted.get_ptr();
}

class preset_name_dialog final :
    public CDialogImpl<preset_name_dialog> {
public:
    preset_name_dialog(
        const char* initial_name,
        ui_language language,
        bool rename_mode = false
    )
        : initial_name_(
            initial_name != nullptr ? initial_name : ""
        ),
          language_(language),
          rename_mode_(rename_mode) {
    }

    enum { IDD = IDD_PRESET_NAME };

    BEGIN_MSG_MAP_EX(preset_name_dialog)
        MSG_WM_INITDIALOG(on_init_dialog)
        COMMAND_HANDLER_EX(IDOK, BN_CLICKED, on_button)
        COMMAND_HANDLER_EX(IDCANCEL, BN_CLICKED, on_button)
    END_MSG_MAP()

    const pfc::string8& result() const noexcept {
        return result_;
    }

private:
    BOOL on_init_dialog(CWindow, LPARAM) {
        dark_mode_.AddDialogWithControls(m_hWnd);

        ::SetWindowTextW(
            m_hWnd,
            rename_mode_
                ? localized(
                    language_,
                    L"任意プリセット名を変更",
                    L"Rename User Preset"
                )
                : localized(
                    language_,
                    L"任意プリセットを保存",
                    L"Save User Preset"
                )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_PRESET_NAME_LABEL,
            localized(
                language_,
                L"プリセット名（40文字以内）",
                L"Preset name (up to 40 characters)"
            )
        );
        ::SetDlgItemTextW(m_hWnd, IDOK, L"OK");
        ::SetDlgItemTextW(
            m_hWnd,
            IDCANCEL,
            localized(language_, L"キャンセル", L"Cancel")
        );

        const std::wstring initial =
            preset_name_to_wide(initial_name_.get_ptr());

        ::SetDlgItemTextW(
            m_hWnd,
            IDC_PRESET_NAME_EDIT,
            initial.c_str()
        );

        ::SendDlgItemMessageW(
            m_hWnd,
            IDC_PRESET_NAME_EDIT,
            EM_LIMITTEXT,
            static_cast<WPARAM>(
                maximum_preset_name_characters
            ),
            0
        );

        CWindow edit = GetDlgItem(IDC_PRESET_NAME_EDIT);
        edit.SetFocus();
        edit.SendMessage(
            EM_SETSEL,
            0,
            static_cast<LPARAM>(-1)
        );

        return FALSE;
    }

    void on_button(UINT, int id, CWindow) {
        if (id == IDCANCEL) {
            EndDialog(IDCANCEL);
            return;
        }

        wchar_t buffer[
            maximum_preset_name_characters + 1
        ] = {};

        ::GetDlgItemTextW(
            m_hWnd,
            IDC_PRESET_NAME_EDIT,
            buffer,
            static_cast<int>(
                maximum_preset_name_characters + 1
            )
        );

        std::wstring name(buffer);

        while (!name.empty() &&
               std::iswspace(name.front())) {
            name.erase(name.begin());
        }

        while (!name.empty() &&
               std::iswspace(name.back())) {
            name.pop_back();
        }

        if (name.empty()) {
            ::MessageBoxW(
                m_hWnd,
                localized(
                    language_,
                    L"プリセット名を入力してください。",
                    L"Enter a preset name."
                ),
                L"Sonic Refiner",
                MB_OK | MB_ICONINFORMATION
            );
            return;
        }

        pfc::stringcvt::string_utf8_from_wide utf8(
            name.c_str()
        );
        result_ = utf8.get_ptr();
        EndDialog(IDOK);
    }

    pfc::string8 initial_name_;
    pfc::string8 result_;
    ui_language language_ = ui_language::english;
    bool rename_mode_ = false;
    fb2k::CDarkModeHooks dark_mode_;
};

constexpr const wchar_t* sonic_refiner_help_text_japanese = LR"INFO(
Sonic Refiner ヘルプ

■ 概要
Sonic Refinerは、foobar2000用の適応型音質補正DSPです。
低域の厚み、明瞭感、ステレオの広がり、短い初期反射による空間感、
後期残響による余韻を調整できます。

■ 推奨するDSP順序
Sonic Refiner
↓
R128 Real-time Loudness Normalizer
↓
出力

Sonic Refinerは音色と音場を整えます。
R128 Real-time Loudness Normalizerは、ラウドネス、True Peak、
リミッターなどの最終的な音量管理を担当します。
通常の音楽鑑賞では、R128側は「ナチュラル -18」を基本推奨とします。
ナチュラル -18／パワーブースト -14／リラックス -23／ナイトセーフ -22は
透明なラウドネス統一を優先する標準ノーマライズです。
モダンブースト -9／1バンド・アダプティブ -10／3バンド・アダプティブ -10は
音色・ダイナミクスにも影響する追加マスタリング処理なので、必要な場合だけ使用してください。

■ 基本操作
1. 内蔵プリセットを呼び出します。
2. Depth、Clarity、Width、Ambience、Reverbを好みに合わせて調整します。
3. Master Strengthで5項目の効果を一括調整します。
4. 必要に応じて出力ゲインを調整します。
5. 調整結果を任意プリセットとして保存します。

■ 適応型音色補正 (Adaptive Tone Balance)
オンにすると、処理前の原音を解析し、足りない低域・高域だけを
ゆっくり補います。自動カットは行いません。

ATBオン時のDepthは「低域自動補正の上限」、Clarityは
「高域自動補正の上限」です。100%にしても常時+15 dBになるわけではなく、
必要な場合だけ0～最大+15.0 dBの範囲で自動補正します。
Width、Ambience、ReverbはATBオン時も手動です。Master Strengthは
自動補正を含む5つの効果全体に反映されます。

再生開始、曲変更、シーク、Stop後の再生、ATB OFF→ONでは新しく解析し、
その間は「自動補正：解析中...」と表示します。Pause→Resumeでは解析履歴を
保持します。ATBをオフにすると従来の固定Depth／Clarity処理へ戻ります。

■ スライダーの範囲
0～60%：通常の調整域
60～80%：強い補正域
80～100%：極端な演出・確認用

■ プリセット
内蔵プリセットは変更・削除できません。
内蔵プリセットを呼び出して調整した後、任意プリセットとして
別名保存できます。任意プリセットは最大20件です。保存済みの任意
プリセットは「プリセット管理...」から、名前変更、削除、複製、現在設定での
上書き、並べ替えなどを行えます。並べ替えた順序は再起動後や.srpbackupの
バックアップ／復元でも維持されます。

■ バックアップ
Preset Managerの「バックアップ...」で任意プリセット全件を.srpbackupへ
保存します。「復元...」では現在の任意プリセット一覧をバックアップ内容で
置き換えます。内蔵プリセットと現在の音質設定は変わりません。

■ A/B比較
「Aへ保存」「Bへ保存」でDepth、Clarity、Width、Ambience、Reverb、
Master Strength、適応型音色補正のオン／オフを一時保存できます。
「Aを試聴」「Bを試聴」で
即時に切り替え、「比較終了」で比較開始直前の全設定へ戻ります。
A/Bスロットはfoobar2000起動中だけ保持され、再起動すると空になります。
任意プリセットや.srpbackupには保存されません。

■ Playbackメニューから直接開く
Playbackメニューの「Sonic Refiner の設定...」から、DSP Managerを
経由せず設定画面を直接開けます。直接起動画面を開いたまま
foobar2000本体を操作できます。Preferences → Keyboard Shortcutsから
このコマンドへ任意のショートカットキーを割り当てることもできます。
Sonic RefinerがDSPチェーンにない場合や複数登録されている場合は、
誤編集防止のため直接編集を開始しません。

■ 比較
レベルマッチ・バイパスを有効にすると、補正で増えた平均音量を
穏やかに抑え、単なる音量差に惑わされにくくなります。
)INFO";

constexpr const wchar_t* sonic_refiner_help_text_english = LR"INFO(
Sonic Refiner Help

■ Overview
Sonic Refiner is an adaptive audio enhancement DSP for foobar2000.
It adjusts low-frequency body, clarity, stereo width, space from short early
reflections, and late-Reverb decay / tail.

■ Recommended DSP Order
Sonic Refiner
↓
R128 Real-time Loudness Normalizer
↓
Output

Sonic Refiner shapes tone and soundstage.
R128 Real-time Loudness Normalizer handles final loudness management,
including loudness control, True Peak protection, and limiting.
For normal music listening, Natural -18 is the recommended R128 starting point.
Natural -18 / Power Boost -14 / Relaxed -23 / Night Safe -22 are the standard
normalization choices when transparent loudness matching is the priority.
Modern Boost -9 / 1-Band Adaptive -10 / 3-Band Adaptive -10 also affect tone
and dynamics, so use them only when that additional mastering is desired.

■ Basic Operation
1. Load a built-in preset.
2. Adjust Depth, Clarity, Width, Ambience, and Reverb to taste.
3. Use Master Strength to adjust all five effects together.
4. Adjust Output Gain when necessary.
5. Save the result as a user preset.

■ Adaptive Tone Balance
When enabled, Sonic Refiner analyzes the original pre-processing signal and
slowly raises only low/high energy that appears deficient. It never applies
automatic cuts.

With ATB On, Depth is the Auto Low correction limit and Clarity is the
Auto High correction limit. Setting either to 100% does not force a constant
+15 dB boost; the actual correction can range from 0 to the +15.0 dB
maximum only when the source needs it. Width, Ambience, and Reverb remain manual.
Master Strength also scales the adaptive correction together with the other
effects.

Playback start, track change, seek, playback after Stop, and ATB Off→On start
a fresh analysis, during which the UI shows "Auto: Analyzing...". Pause→Resume
keeps the current analysis history. Turning ATB Off restores the original fixed
Depth / Clarity processing.

■ Slider Ranges
0–60%: Normal adjustment range
60–80%: Strong enhancement range
80–100%: Extreme effects and testing

■ Presets
Built-in presets cannot be changed or deleted.
After loading and adjusting one, you can save the result under a new
name as a user preset. Up to 20 user presets can be stored. Use Preset Manager... for Rename, Delete, Duplicate, Update from Current,
reordering, and other management operations. The saved order is preserved after
restart and through .srpbackup Backup / Restore.

■ Backup
Preset Manager's "Backup..." saves all user presets to an .srpbackup file.
"Restore..." replaces the current user preset list with the list in the backup.
Built-in presets and the current sound settings are unchanged.

■ A/B Comparison
Store A and Store B temporarily save Depth, Clarity, Width, Ambience, Reverb,
Master Strength, and the Adaptive Tone Balance On/Off state. Listen A and
Listen B switch instantly. End Comparison
restores the complete settings from immediately before comparison began.
A/B slots remain only while foobar2000 is running and are cleared after a
restart. They are not stored in user presets or .srpbackup files.

■ Open Directly from the Playback Menu
Use Playback → Sonic Refiner Settings... to open the settings window without
going through DSP Manager. The direct window is modeless, so foobar2000 remains
usable while it is open. You can also assign this command to any key in
Preferences → Keyboard Shortcuts. If Sonic Refiner is missing from the active
DSP chain or appears more than once, direct editing is not started for safety.

■ Comparison
Level-Matched Bypass gently reduces average level added by processing,
helping you compare the sound without being misled by loudness alone.
)INFO";

constexpr const wchar_t* sonic_refiner_glossary_text_japanese = LR"INFO(
Sonic Refiner 用語集

■ Depth（音の厚み）
約120 Hzを中心とした低域シェルフ補正です。
最大値は約+15.0 dBです。低音、胴鳴り、低中域の存在感を増やします。

■ Clarity（明瞭感）
約3.5 kHzから上を持ち上げる高域シェルフ補正です。
最大値は約+15.0 dBです。ボーカルや楽器の輪郭、抜けを強調します。

■ Width（音場の広がり）
Mid/Side方式でステレオのSide成分を広げます。
約180 Hz以下は保護され、最大Side 600%です。
モノラル音源には広がり効果がありません。

■ Ambience（空間・奥行き感）
約11 msと19 msの短い初期反射を加えます。
最大Wet Mixは85%です。長いリバーブではなく、近い反射音によって
空間の広さや奥行きを作ります。

■ Reverb（残響・余韻）
Ambienceの後段で、複数のフィードバック反射を使った後期残響を加えます。
値が大きいほど残響量と減衰時間が増えます。曲中の無音でも自然に減衰し、
曲末のカットアウト時は残響テールを追加出力してから次曲へ移ります。

■ Master Strength（全体効果量）
Depth、Clarity、Width、Ambience、Reverbのバランスを保ったまま、
5項目の実効効果を0～100%で一括調整します。
0%では5項目が無補正、100%では各スライダーの設定どおりになります。
Output Gain、自動ヘッドルーム保護、レベルマッチは対象外です。

■ 適応型音色補正 (Adaptive Tone Balance)
処理前の原音を解析して、不足した低域・高域だけを補うブースト専用の
自動音色補正です。自動カットは行いません。
オン時はDepthがAuto Lowの上限、ClarityがAuto Highの上限として働き、
100%は「最大+15.0 dBまで許可する」という意味です。実際の補正量は
音源に応じて0 dBから上限まで変化します。Width／Ambience／Reverbは手動です。

■ Auto Low（低域自動補正）
Bass 60～180 HzとBody 200～500 Hzの相対バランスを見て、Bassが不足する
場合だけ補正します。60～180 HzのBass帯域を原音へ並列加算し、Dryは
削りません。絶対上限は+15.0 dBで、DepthとMaster Strengthの制約も受けます。

■ Auto High（高域自動補正）
主にHigh 3.5～10 kHzとMid 300 Hz～2.0 kHzのバランスを見て、
Treble 5～10 kHzとPresence 2～5 kHzも補助判定に使います。高域不足時だけ
補正し、自動カットは行いません。絶対上限は+15.0 dBで、Clarityと
Master Strengthの制約も受けます。

■ ATBの解析状態
新しい再生、曲変更、シーク、Stop後の再生、ATB OFF→ONでは解析を
やり直します。十分な解析が集まるまでは「自動補正：解析中...」と表示します。
Pause→Resumeでは履歴を保持します。Auto Low／Auto Highの現在値や解析履歴は
プリセット、バックアップ、A/Bスロットへ保存されません。

■ Output Gain（出力ゲイン）
すべての音質・音場補正とレベルマッチの後で音量を調整します。
範囲は-12.0～+6.0 dB、0.5 dB刻みです。

■ 自動ヘッドルーム保護
補正後のピークを短時間平滑化し、約-0.2 dBFS付近を継続的に
超える状態だけを穏やかに減衰します。一瞬のピークには過剰反応せず、
保護解除後も急に戻さず滑らかに復帰します。
これは軽量なヘッドルーム保護であり、True Peakリミッターではありません。

■ レベルマッチ・バイパス
処理前後の平均電力を約0.75秒で測定します。
補正によって増えた平均音量だけを下げ、音量を持ち上げません。
オン／オフ比較を公平にしやすくする機能です。

■ 内蔵プリセット
Sonic Refinerに固定で収録された設定です。
上書きや削除はできません。

■ 任意プリセット
ユーザーが名前を付けて保存する設定です。
補正値（Reverbを含む）、Master Strength、出力ゲイン、保護、レベル一致、
本体の有効状態、適応型音色補正のオン／オフを保存します。
保存後に名前だけ変更でき、設定値はそのまま維持されます。

■ A/B比較
Depth、Clarity、Width、Ambience、Reverb、Master Strengthと適応型音色補正の
オン／オフをA/Bへ一時保存して比較する機能です。Output Gain、保護、
レベル一致、本体の有効状態はA/Bへ保存しません。解析履歴も保存せず、
A/B内容は再起動後に消去されます。

■ R128 Real-time Loudness Normalizer
Sonic Refinerとは別の後段DSPです。
ラウドネス正規化、True Peak保護、リミッターなどを担当します。
基本推奨は「ナチュラル -18」です。
標準ノーマライズ：ナチュラル -18、パワーブースト -14、
リラックス -23、ナイトセーフ -22。
追加マスタリング：モダンブースト -9、1バンド・アダプティブ -10、
3バンド・アダプティブ -10。追加マスタリング3種は音色・ダイナミクスにも
影響するため、Sonic Refinerの音作りを保ちたい場合は標準4種から選びます。
)INFO";

constexpr const wchar_t* sonic_refiner_glossary_text_english = LR"INFO(
Sonic Refiner Glossary

■ Depth
A low-shelf adjustment centered around 120 Hz.
The maximum boost is approximately +15.0 dB. It adds bass weight, body,
and low-mid presence.

■ Clarity
A high-shelf adjustment above approximately 3.5 kHz.
The maximum boost is approximately +15.0 dB. It emphasizes vocal and
instrument definition and presence.

■ Width
Expands the stereo Side component using Mid/Side processing.
Frequencies below approximately 180 Hz are protected, and the maximum
Side level is 600%. Mono sources are not widened.

■ Ambience
Adds short early reflections at approximately 11 ms and 19 ms.
The maximum Wet Mix is 85%. It creates space and depth with nearby
reflections rather than a long reverb tail.

■ Reverb
Adds decaying late reflections after Ambience using a lightweight feedback
network. Higher values increase both wet level and decay time. The tail continues
through silence and is emitted after abrupt track endings before the next track.

■ Master Strength
Adjusts the effective amount of Depth, Clarity, Width, Ambience, and Reverb
from 0% to 100% while preserving their balance.
At 0%, all five are neutral. At 100%, each slider works at its full
configured value. Output Gain, Auto Headroom Protection, and Level
Match are not affected.

■ Adaptive Tone Balance
A boost-only automatic tone correction that analyzes the original source and
raises only low/high energy that appears deficient. It never applies automatic
cuts. With ATB On, Depth is the Auto Low limit and Clarity is the Auto High
limit. 100% means "allow up to +15.0 dB"; the actual correction varies from
0 dB to the allowed maximum according to the source. Width, Ambience, and Reverb
remain manual.

■ Auto Low
Compares Bass 60–180 Hz with Body 200–500 Hz and corrects only when Bass is
deficient. The 60–180 Hz Bass band is added in parallel while the Dry signal is
preserved. The absolute maximum is +15.0 dB, also constrained by Depth and
Master Strength.

■ Auto High
Primarily compares High 3.5–10 kHz with Mid 300 Hz–2.0 kHz, with Treble
5–10 kHz versus Presence 2–5 kHz used as an additional cue. It boosts only
when high-frequency energy is deficient and never applies automatic cuts. The
absolute maximum is +15.0 dB, also constrained by Clarity and Master Strength.

■ ATB Analysis State
Playback start, track change, seek, playback after Stop, and ATB Off→On start
a fresh analysis. Until enough new analysis is available, the UI shows
"Auto: Analyzing...". Pause→Resume preserves the current history. Current
Auto Low / Auto High values and runtime analysis history are not stored in
presets, backups, or A/B slots.

■ Output Gain
Adjusts level after all tone, soundstage, and level-match processing.
The range is -12.0 to +6.0 dB in 0.5 dB steps.

■ Auto Headroom Protection
Smooths processed peaks over a short time and gently reduces gain only when
levels remain around/above approximately -0.2 dBFS. Brief transients normally
pass without a sudden gain drop, and recovery is also smoothed.
This is lightweight headroom protection, not a True Peak limiter.

■ Level-Matched Bypass
Measures average power before and after processing over approximately
0.75 seconds. It only reduces average level added by processing and
never raises level, making on/off comparison fairer.

■ Built-in Presets
Fixed settings included with Sonic Refiner.
They cannot be overwritten or deleted.

■ User Presets
Settings saved under a user-defined name.
They store the enhancement values, Master Strength, Output Gain,
protection, level match, the enabled state, and the Adaptive Tone Balance
On/Off state. An existing user preset can be renamed without changing its
stored settings.

■ A/B Comparison
Temporarily stores Depth, Clarity, Width, Ambience, Reverb, Master Strength,
and the Adaptive Tone Balance On/Off state in A or B. Output Gain, protection,
level match, the enabled state, and runtime analysis history are not stored
in A/B. The slots are cleared when foobar2000 restarts.

■ R128 Real-time Loudness Normalizer
A separate downstream DSP used after Sonic Refiner.
It handles loudness normalization, True Peak protection, and limiting.
Natural -18 is the recommended starting point.
Standard normalization: Natural -18, Power Boost -14, Relaxed -23,
Night Safe -22.
Additional mastering: Modern Boost -9, 1-Band Adaptive -10,
3-Band Adaptive -10. The three additional mastering presets also affect tone
and dynamics; use the standard four first when preserving Sonic Refiner's
tone and soundstage is the priority.
)INFO";

constexpr const wchar_t* sonic_refiner_notice_text_japanese = LR"INFO(
Sonic Refiner 使用上の注意

■ 80%以上の拡張レンジ
80～100%は極端な演出・効果確認用です。
常用を前提とした自然な補正範囲ではありません。

■ Depth
強い低域補正は、スピーカー、サブウーファー、アンプへ大きな負担を
かける場合があります。音量を下げてから調整してください。

■ Clarity
高い設定では、サ行、シンバル、録音ノイズ、歪みまで強調されます。
耳に刺さる場合は値を下げてください。

■ Width
高い設定では、中央のボーカルが薄くなる、左右の定位が不安定になる、
モノラル互換性が低下する場合があります。

■ Ambience
高い設定では、反射音がエコーのように分離する、ボーカルが遠くなる、
音が濁る場合があります。

■ Reverb
高い設定では残響が長く濃くなり、定位や明瞭感が弱く感じられる場合があります。
会場系プリセットも含め、必要に応じてReverbを下げてください。

■ Master Strength
0%にするとDepth、Clarity、Width、Ambience、Reverbは無補正になります。
Output Gainと保護・比較機能の設定値は変更されません。

■ 適応型音色補正
音源の周波数バランスによって結果は変わります。低域・高域とも
最大+15 dBまでの自動ブーストに制限されていますが、
レコード取り込みなどノイズを含む音源ではノイズも強調される場合があります。
不自然に感じる場合はDepth／Clarityを下げるか機能をオフにしてください。

■ 出力ゲイン
正の出力ゲインを使用し、自動ヘッドルーム保護を無効にすると、
0 dBFSを超えるピークが発生する可能性があります。

■ 自動ヘッドルーム保護
軽量なブロックピーク保護です。
インターサンプルピークを保証するTrue Peakリミッターではありません。
通常使用では、後段のR128 Real-time Loudness Normalizerも有効にしてください。
通常の音楽鑑賞では、R128側は「ナチュラル -18」から始めることを推奨します。

■ 聴覚と機器の保護
フルブーストなどの極端な設定を試す際は、再生音量を十分に下げてください。
長時間の大音量再生は避けてください。

■ A/B比較
A/Bスロットは一時比較専用で、foobar2000終了時に消去されます。
残したい設定は任意プリセットとして保存してください。

■ プリセット復元
「復元...」は、現在の任意プリセット一覧をバックアップ内容で全件置換します。
必要なプリセットは、復元前に「バックアップ...」で保存してください。

■ 動作上の注意
音源や再生環境によって補正結果は異なります。
重要な用途では、実際の出力レベルと音質を確認してください。
)INFO";

constexpr const wchar_t* sonic_refiner_notice_text_english = LR"INFO(
Sonic Refiner Important Notes

■ Extended Range Above 80%
The 80–100% range is intended for extreme effects and testing.
It is not a natural adjustment range intended for continuous use.

■ Depth
Strong bass enhancement can place a heavy load on speakers,
subwoofers, and amplifiers. Lower the playback volume before adjusting it.

■ Clarity
High settings can emphasize sibilance, cymbals, recording noise,
and distortion. Reduce the value if the sound becomes harsh.

■ Width
High settings can weaken centered vocals, destabilize left/right imaging,
and reduce mono compatibility.

■ Ambience
High settings can make reflections sound like separate echoes, move vocals
farther away, or make the sound muddy.

■ Reverb
High settings produce longer and denser decay and can reduce perceived imaging
or clarity. Reduce Reverb when necessary, including with venue presets.

■ Master Strength
At 0%, Depth, Clarity, Width, Ambience, and Reverb are neutral.
Output Gain and protection/comparison settings are unchanged.

■ Adaptive Tone Balance
Results depend on the source spectrum. Automatic boosts are limited to
+15 dB for both low and high frequencies, but noise can
also be emphasized in sources such as vinyl transfers. Reduce Depth/Clarity
or turn Adaptive Tone Balance off if the result sounds unnatural.

■ Output Gain
Using positive Output Gain with Auto Headroom Protection disabled may
produce peaks above 0 dBFS.

■ Auto Headroom Protection
This is lightweight block-peak protection, not a True Peak limiter that
guarantees control of inter-sample peaks. For normal use, also enable the
downstream R128 Real-time Loudness Normalizer. For normal music listening,
Natural -18 is the recommended R128 starting point.

■ Hearing and Equipment Safety
Lower the playback volume before trying extreme settings such as Full Boost.
Avoid prolonged listening at high volume.

■ A/B Comparison
A/B slots are temporary and are cleared when foobar2000 exits. Save settings
you want to keep as a user preset.

■ Preset Restore
Restore replaces the entire current user preset list with the backup contents.
Use Backup first if you need to preserve the current list.

■ Operating Notes
Results vary with the source material and playback system.
For critical use, check the actual output level and sound quality.
)INFO";

constexpr const wchar_t* sonic_refiner_license_text_japanese = LR"INFO(
Sonic Refiner ライセンス

MIT License

Copyright (c) 2026 Maximum

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

このライセンス表示はSonic Refiner自身のソースコードに対するものです。
foobar2000およびfoobar2000 SDKには、それぞれの権利と利用条件が適用されます。
)INFO";

constexpr const wchar_t* sonic_refiner_license_text_english = LR"INFO(
Sonic Refiner License

MIT License

Copyright (c) 2026 Maximum

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

This license notice applies to the Sonic Refiner source code itself.
foobar2000 and the foobar2000 SDK are subject to their respective rights and
terms of use.
)INFO";

class sonic_refiner_information_dialog final :
    public CDialogImpl<sonic_refiner_information_dialog> {
public:
    sonic_refiner_information_dialog(
        const wchar_t* title,
        const wchar_t* text,
        ui_language language
    )
        : title_(title != nullptr ? title : L"Sonic Refiner"),
          text_(text != nullptr ? text : L""),
          language_(language) {
    }

    enum { IDD = IDD_INFORMATION };

    BEGIN_MSG_MAP_EX(sonic_refiner_information_dialog)
        MSG_WM_INITDIALOG(on_init_dialog)
        COMMAND_HANDLER_EX(IDOK, BN_CLICKED, on_close)
        COMMAND_HANDLER_EX(IDCANCEL, BN_CLICKED, on_close)
    END_MSG_MAP()

private:
    BOOL on_init_dialog(CWindow, LPARAM) {
        dark_mode_.AddDialogWithControls(m_hWnd);

        ::SetWindowTextW(m_hWnd, title_.c_str());
        ::SetDlgItemTextW(
            m_hWnd,
            IDOK,
            localized(language_, L"閉じる", L"Close")
        );

        std::wstring display_text;
        display_text.reserve(text_.size() + 64);

        for (std::size_t index = 0;
             index < text_.size();
             ++index) {
            const wchar_t character = text_[index];

            if (character == L'\n') {
                if (display_text.empty() ||
                    display_text.back() != L'\r') {
                    display_text.push_back(L'\r');
                }

                display_text.push_back(L'\n');
                continue;
            }

            display_text.push_back(character);
        }

        ::SetDlgItemTextW(
            m_hWnd,
            IDC_INFORMATION_TEXT,
            display_text.c_str()
        );
        ::SendDlgItemMessageW(
            m_hWnd,
            IDC_INFORMATION_TEXT,
            EM_SETSEL,
            0,
            0
        );
        ::SendDlgItemMessageW(
            m_hWnd,
            IDC_INFORMATION_TEXT,
            EM_SCROLLCARET,
            0,
            0
        );

        CWindow close_button = GetDlgItem(IDOK);
        close_button.SetFocus();

        return FALSE;
    }

    void on_close(UINT, int, CWindow) {
        EndDialog(IDOK);
    }

    std::wstring title_;
    std::wstring text_;
    ui_language language_ = ui_language::english;
    fb2k::CDarkModeHooks dark_mode_;
};

class sonic_refiner_preset_manager_dialog final :
    public CDialogImpl<sonic_refiner_preset_manager_dialog> {
public:
    sonic_refiner_preset_manager_dialog(
        const std::vector<user_preset>& presets,
        const sonic_refiner::settings& current_settings,
        ui_language language,
        int initial_selected_preset_index,
        std::function<void(const sonic_refiner::settings&)> apply_callback,
        std::function<void(
            const std::vector<user_preset>&,
            int
        )> presets_changed_callback,
        std::function<void(int)> session_selection_callback
    )
        : presets_(presets),
          current_settings_(sonic_refiner::sanitize(current_settings)),
          language_(language),
          initial_selected_preset_index_(
              initial_selected_preset_index
          ),
          apply_callback_(std::move(apply_callback)),
          presets_changed_callback_(
              std::move(presets_changed_callback)
          ),
          session_selection_callback_(
              std::move(session_selection_callback)
          ) {
    }

    enum { IDD = IDD_PRESET_MANAGER };

    BEGIN_MSG_MAP_EX(sonic_refiner_preset_manager_dialog)
        MSG_WM_INITDIALOG(on_init_dialog)
        COMMAND_HANDLER_EX(
            IDC_PM_LIST,
            LBN_SELCHANGE,
            on_selection_changed
        )
        COMMAND_HANDLER_EX(
            IDC_PM_LIST,
            LBN_DBLCLK,
            on_list_double_click
        )
        COMMAND_HANDLER_EX(
            IDC_PM_SEARCH,
            EN_CHANGE,
            on_search_changed
        )
        COMMAND_HANDLER_EX(
            IDC_PM_NEW_CURRENT,
            BN_CLICKED,
            on_new_current_button
        )
        COMMAND_HANDLER_EX(
            IDC_PM_UPDATE_CURRENT,
            BN_CLICKED,
            on_update_current_button
        )
        COMMAND_HANDLER_EX(
            IDC_PM_DUPLICATE,
            BN_CLICKED,
            on_duplicate_button
        )
        COMMAND_HANDLER_EX(
            IDC_PM_RENAME,
            BN_CLICKED,
            on_rename_button
        )
        COMMAND_HANDLER_EX(
            IDC_PM_DELETE,
            BN_CLICKED,
            on_delete_button
        )
        COMMAND_HANDLER_EX(
            IDC_PM_MOVE_UP,
            BN_CLICKED,
            on_move_up_button
        )
        COMMAND_HANDLER_EX(
            IDC_PM_MOVE_DOWN,
            BN_CLICKED,
            on_move_down_button
        )
        COMMAND_HANDLER_EX(
            IDC_PM_BACKUP,
            BN_CLICKED,
            on_backup_button
        )
        COMMAND_HANDLER_EX(
            IDC_PM_RESTORE,
            BN_CLICKED,
            on_restore_button
        )
        COMMAND_HANDLER_EX(IDOK, BN_CLICKED, on_apply_button)
        COMMAND_HANDLER_EX(IDCANCEL, BN_CLICKED, on_close_button)
        MESSAGE_HANDLER(WM_SIZE, on_size)
        MESSAGE_HANDLER(WM_GETMINMAXINFO, on_get_min_max_info)
        MESSAGE_HANDLER(WM_SETCURSOR, on_set_cursor)
        MESSAGE_HANDLER(WM_LBUTTONDOWN, on_splitter_lbutton_down)
        MESSAGE_HANDLER(WM_MOUSEMOVE, on_splitter_mouse_move)
        MESSAGE_HANDLER(WM_LBUTTONUP, on_splitter_lbutton_up)
        MESSAGE_HANDLER(WM_CAPTURECHANGED, on_capture_changed)
        MESSAGE_HANDLER(WM_CLOSE, on_close_message)
        MESSAGE_HANDLER(WM_CONTEXTMENU, on_context_menu)
        MESSAGE_HANDLER(
            wm_sonic_refiner_preset_manager_drag_reorder,
            on_drag_reorder
        )
    END_MSG_MAP()

private:
    BOOL on_init_dialog(CWindow, LPARAM) {
        dark_mode_.AddDialogWithControls(m_hWnd);
        search_edit_ = GetDlgItem(IDC_PM_SEARCH);
        preset_list_ = GetDlgItem(IDC_PM_LIST);
        preview_edit_ = GetDlgItem(IDC_PM_PREVIEW);

        apply_language();
        refresh_list(initial_selected_preset_index_);
        restore_saved_window_size();
        restore_saved_split_ratio();
        layout_controls();
        configure_tab_navigation();
        install_keyboard_shortcuts();

        if (!presets_.empty()) {
            preset_list_.SetFocus();
        } else {
            GetDlgItem(IDC_PM_NEW_CURRENT).SetFocus();
        }

        return FALSE;
    }

    void configure_tab_navigation() {
        if (::IsWindow(preview_edit_.m_hWnd)) {
            LONG_PTR style =
                ::GetWindowLongPtrW(
                    preview_edit_.m_hWnd,
                    GWL_STYLE
                );

            style &=
                ~static_cast<LONG_PTR>(
                    WS_TABSTOP
                );

            ::SetWindowLongPtrW(
                preview_edit_.m_hWnd,
                GWL_STYLE,
                style
            );
        }

        const int tab_order[] = {
            IDC_PM_SEARCH,
            IDC_PM_LIST,
            IDC_PM_MOVE_UP,
            IDC_PM_MOVE_DOWN,
            IDC_PM_NEW_CURRENT,
            IDC_PM_UPDATE_CURRENT,
            IDC_PM_DUPLICATE,
            IDC_PM_RENAME,
            IDC_PM_DELETE,
            IDC_PM_BACKUP,
            IDC_PM_RESTORE,
            IDOK,
            IDCANCEL
        };

        HWND insert_after = HWND_TOP;

        for (const int control_id : tab_order) {
            const HWND control =
                GetDlgItem(control_id);

            if (!::IsWindow(control)) {
                continue;
            }

            LONG_PTR style =
                ::GetWindowLongPtrW(
                    control,
                    GWL_STYLE
                );

            style |=
                static_cast<LONG_PTR>(
                    WS_TABSTOP
                );

            ::SetWindowLongPtrW(
                control,
                GWL_STYLE,
                style
            );

            ::SetWindowPos(
                control,
                insert_after,
                0,
                0,
                0,
                0,
                SWP_NOMOVE |
                    SWP_NOSIZE |
                    SWP_NOACTIVATE
            );

            insert_after = control;
        }
    }

    static constexpr const wchar_t*
        keyboard_original_proc_property() noexcept {
        return L"SonicRefiner.PresetManager.KeyboardOriginalProc";
    }

    static constexpr const wchar_t*
        drag_source_row_property() noexcept {
        return L"SonicRefiner.PresetManager.DragSourceRow";
    }

    static constexpr const wchar_t*
        drag_start_point_property() noexcept {
        return L"SonicRefiner.PresetManager.DragStartPoint";
    }

    static constexpr const wchar_t*
        drag_active_property() noexcept {
        return L"SonicRefiner.PresetManager.DragActive";
    }

    static void clear_drag_properties(HWND window) noexcept {
        ::RemovePropW(window, drag_source_row_property());
        ::RemovePropW(window, drag_start_point_property());
        ::RemovePropW(window, drag_active_property());
    }

    static LRESULT CALLBACK keyboard_subclass_proc(
        HWND window,
        UINT message,
        WPARAM wparam,
        LPARAM lparam
    ) {
        const auto original_proc =
            reinterpret_cast<WNDPROC>(
                ::GetPropW(
                    window,
                    keyboard_original_proc_property()
                )
            );

        const bool is_preset_list =
            ::GetDlgCtrlID(window) == IDC_PM_LIST;
        const bool is_search_edit =
            ::GetDlgCtrlID(window) == IDC_PM_SEARCH;

        if (
            is_preset_list &&
            message == WM_CONTEXTMENU
        ) {
            const HWND dialog =
                ::GetAncestor(window, GA_ROOT);

            if (::IsWindow(dialog)) {
                return ::SendMessageW(
                    dialog,
                    WM_CONTEXTMENU,
                    reinterpret_cast<WPARAM>(window),
                    lparam
                );
            }

            return 0;
        }

        if (is_preset_list && message == WM_LBUTTONDOWN) {
            clear_drag_properties(window);

            const int x =
                static_cast<int>(
                    static_cast<short>(LOWORD(lparam))
                );
            const int y =
                static_cast<int>(
                    static_cast<short>(HIWORD(lparam))
                );

            const DWORD item_result =
                static_cast<DWORD>(
                    ::SendMessageW(
                        window,
                        LB_ITEMFROMPOINT,
                        0,
                        MAKELPARAM(x, y)
                    )
                );

            const int row =
                static_cast<int>(LOWORD(item_result));
            const bool outside =
                HIWORD(item_result) != 0;
            const int count =
                static_cast<int>(
                    ::SendMessageW(
                        window,
                        LB_GETCOUNT,
                        0,
                        0
                    )
                );

            if (
                !outside &&
                row >= 0 &&
                row < count
            ) {
                ::SetPropW(
                    window,
                    drag_source_row_property(),
                    reinterpret_cast<HANDLE>(
                        static_cast<INT_PTR>(row + 1)
                    )
                );

                const ULONG_PTR packed =
                    static_cast<ULONG_PTR>(
                        MAKELPARAM(x, y)
                    ) + 1;

                ::SetPropW(
                    window,
                    drag_start_point_property(),
                    reinterpret_cast<HANDLE>(packed)
                );
            }
        }

        if (
            is_preset_list &&
            message == WM_MOUSEMOVE &&
            (wparam & MK_LBUTTON) != 0
        ) {
            const auto source_value =
                reinterpret_cast<INT_PTR>(
                    ::GetPropW(
                        window,
                        drag_source_row_property()
                    )
                );
            const auto point_value =
                reinterpret_cast<ULONG_PTR>(
                    ::GetPropW(
                        window,
                        drag_start_point_property()
                    )
                );

            if (
                source_value > 0 &&
                point_value > 0
            ) {
                const ULONG_PTR packed =
                    point_value - 1;

                const int start_x =
                    static_cast<int>(
                        static_cast<short>(LOWORD(packed))
                    );
                const int start_y =
                    static_cast<int>(
                        static_cast<short>(HIWORD(packed))
                    );
                const int x =
                    static_cast<int>(
                        static_cast<short>(LOWORD(lparam))
                    );
                const int y =
                    static_cast<int>(
                        static_cast<short>(HIWORD(lparam))
                    );

                const int threshold_x =
                    (std::max)(
                        1,
                        ::GetSystemMetrics(SM_CXDRAG) / 2
                    );
                const int threshold_y =
                    (std::max)(
                        1,
                        ::GetSystemMetrics(SM_CYDRAG) / 2
                    );

                const int delta_x =
                    x >= start_x
                        ? x - start_x
                        : start_x - x;
                const int delta_y =
                    y >= start_y
                        ? y - start_y
                        : start_y - y;

                if (
                    delta_x >= threshold_x ||
                    delta_y >= threshold_y
                ) {
                    ::SetPropW(
                        window,
                        drag_active_property(),
                        reinterpret_cast<HANDLE>(
                            static_cast<INT_PTR>(1)
                        )
                    );
                }
            }
        }

        if (
            is_search_edit &&
            message == WM_CHAR &&
            wparam == 0x7F
        ) {
            return 0;
        }

        if (
            is_search_edit &&
            message == WM_KEYDOWN &&
            wparam == VK_BACK &&
            (::GetKeyState(VK_CONTROL) & 0x8000) != 0 &&
            (::GetKeyState(VK_MENU) & 0x8000) == 0
        ) {
            ::SetWindowTextW(
                window,
                L""
            );
            return 0;
        }

        if (
            message == WM_KEYDOWN &&
            wparam == static_cast<WPARAM>('F') &&
            (::GetKeyState(VK_CONTROL) & 0x8000) != 0 &&
            (::GetKeyState(VK_MENU) & 0x8000) == 0
        ) {
            const HWND dialog =
                ::GetAncestor(window, GA_ROOT);

            if (::IsWindow(dialog)) {
                const HWND search_edit =
                    ::GetDlgItem(
                        dialog,
                        IDC_PM_SEARCH
                    );

                if (
                    search_edit != nullptr &&
                    ::IsWindowEnabled(search_edit)
                ) {
                    ::SetFocus(search_edit);
                }
            }

            return 0;
        }

        if (
            is_preset_list &&
            message == WM_KEYDOWN &&
            wparam == VK_F2
        ) {
            const HWND dialog =
                ::GetAncestor(window, GA_ROOT);

            if (::IsWindow(dialog)) {
                const HWND rename_button =
                    ::GetDlgItem(
                        dialog,
                        IDC_PM_RENAME
                    );

                if (
                    rename_button != nullptr &&
                    ::IsWindowEnabled(rename_button)
                ) {
                    ::SendMessageW(
                        dialog,
                        WM_COMMAND,
                        MAKEWPARAM(
                            IDC_PM_RENAME,
                            BN_CLICKED
                        ),
                        reinterpret_cast<LPARAM>(
                            rename_button
                        )
                    );
                }
            }

            return 0;
        }

        if (
            is_preset_list &&
            message == WM_KEYDOWN &&
            wparam == VK_DELETE
        ) {
            const HWND dialog =
                ::GetAncestor(window, GA_ROOT);

            if (::IsWindow(dialog)) {
                const HWND delete_button =
                    ::GetDlgItem(
                        dialog,
                        IDC_PM_DELETE
                    );

                if (
                    delete_button != nullptr &&
                    ::IsWindowEnabled(delete_button)
                ) {
                    ::SendMessageW(
                        dialog,
                        WM_COMMAND,
                        MAKEWPARAM(
                            IDC_PM_DELETE,
                            BN_CLICKED
                        ),
                        reinterpret_cast<LPARAM>(
                            delete_button
                        )
                    );
                }
            }

            return 0;
        }

        const bool alt_pressed =
            (::GetKeyState(VK_MENU) & 0x8000) != 0;
        const bool arrow_key =
            wparam == VK_UP || wparam == VK_DOWN;
        const bool keyboard_message =
            message == WM_SYSKEYDOWN ||
            message == WM_KEYDOWN;

        if (
            keyboard_message &&
            alt_pressed &&
            arrow_key
        ) {
            const HWND dialog =
                ::GetAncestor(window, GA_ROOT);

            if (::IsWindow(dialog)) {
                const int command_id =
                    wparam == VK_UP
                        ? IDC_PM_MOVE_UP
                        : IDC_PM_MOVE_DOWN;

                ::SendMessageW(
                    dialog,
                    WM_COMMAND,
                    MAKEWPARAM(command_id, BN_CLICKED),
                    reinterpret_cast<LPARAM>(
                        ::GetDlgItem(dialog, command_id)
                    )
                );
            }

            return 0;
        }

        if (original_proc == nullptr) {
            return ::DefWindowProcW(
                window,
                message,
                wparam,
                lparam
            );
        }

        if (is_preset_list && message == WM_LBUTTONUP) {
            const auto source_value =
                reinterpret_cast<INT_PTR>(
                    ::GetPropW(
                        window,
                        drag_source_row_property()
                    )
                );
            const bool drag_active =
                ::GetPropW(
                    window,
                    drag_active_property()
                ) != nullptr;

            int target_row = -1;

            if (
                drag_active &&
                source_value > 0
            ) {
                const int x =
                    static_cast<int>(
                        static_cast<short>(LOWORD(lparam))
                    );
                const int y =
                    static_cast<int>(
                        static_cast<short>(HIWORD(lparam))
                    );

                RECT client = {};
                ::GetClientRect(window, &client);

                if (
                    x >= client.left &&
                    x < client.right &&
                    y >= client.top &&
                    y < client.bottom
                ) {
                    const DWORD item_result =
                        static_cast<DWORD>(
                            ::SendMessageW(
                                window,
                                LB_ITEMFROMPOINT,
                                0,
                                MAKELPARAM(x, y)
                            )
                        );

                    const int row =
                        static_cast<int>(
                            LOWORD(item_result)
                        );
                    const int count =
                        static_cast<int>(
                            ::SendMessageW(
                                window,
                                LB_GETCOUNT,
                                0,
                                0
                            )
                        );

                    if (
                        row >= 0 &&
                        row < count
                    ) {
                        target_row = row;
                    }
                }
            }

            const LRESULT result =
                ::CallWindowProcW(
                    original_proc,
                    window,
                    message,
                    wparam,
                    lparam
                );

            if (
                drag_active &&
                source_value > 0 &&
                target_row >= 0
            ) {
                const int source_row =
                    static_cast<int>(
                        source_value - 1
                    );

                if (source_row != target_row) {
                    const HWND dialog =
                        ::GetAncestor(window, GA_ROOT);

                    if (::IsWindow(dialog)) {
                        ::SendMessageW(
                            dialog,
                            wm_sonic_refiner_preset_manager_drag_reorder,
                            static_cast<WPARAM>(source_row),
                            static_cast<LPARAM>(target_row)
                        );
                    }
                }
            }

            clear_drag_properties(window);
            return result;
        }

        const LRESULT result =
            ::CallWindowProcW(
                original_proc,
                window,
                message,
                wparam,
                lparam
            );

        if (message == WM_NCDESTROY) {
            clear_drag_properties(window);
            ::RemovePropW(
                window,
                keyboard_original_proc_property()
            );
        }

        return result;
    }

    static void install_keyboard_shortcut_on_control(
        HWND control
    ) {
        if (
            control == nullptr ||
            ::GetPropW(
                control,
                keyboard_original_proc_property()
            ) != nullptr
        ) {
            return;
        }

        const auto original_proc =
            reinterpret_cast<WNDPROC>(
                ::GetWindowLongPtrW(
                    control,
                    GWLP_WNDPROC
                )
            );

        if (original_proc == nullptr) {
            return;
        }

        if (!::SetPropW(
                control,
                keyboard_original_proc_property(),
                reinterpret_cast<HANDLE>(original_proc)
            )) {
            return;
        }

        ::SetLastError(ERROR_SUCCESS);
        const LONG_PTR previous =
            ::SetWindowLongPtrW(
                control,
                GWLP_WNDPROC,
                reinterpret_cast<LONG_PTR>(
                    &keyboard_subclass_proc
                )
            );

        if (
            previous == 0 &&
            ::GetLastError() != ERROR_SUCCESS
        ) {
            ::RemovePropW(
                control,
                keyboard_original_proc_property()
            );
        }
    }

    void install_keyboard_shortcuts() {
        HWND child =
            ::GetWindow(m_hWnd, GW_CHILD);

        while (child != nullptr) {
            install_keyboard_shortcut_on_control(child);
            child =
                ::GetWindow(child, GW_HWNDNEXT);
        }
    }

    bool settings_match(
        const sonic_refiner::settings& left,
        const sonic_refiner::settings& right
    ) const noexcept {
        return built_in_preset_settings_match(
            sonic_refiner::sanitize(left),
            sonic_refiner::sanitize(right)
        );
    }

    void apply_language() {
        ::SetWindowTextW(
            m_hWnd,
            L"Sonic Refiner - Preset Manager - 1.7.2"
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_PM_GROUP_LIST,
            localized(language_, L"任意プリセット", L"User Presets")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_PM_SEARCH_LABEL,
            localized(language_, L"検索", L"Search")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_PM_GROUP_PREVIEW,
            localized(
                language_,
                L"設定内容プレビュー",
                L"Settings Preview"
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_PM_NEW_CURRENT,
            localized(
                language_,
                L"新規作成...",
                L"New from Current..."
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_PM_UPDATE_CURRENT,
            localized(
                language_,
                L"現在の設定で上書き...",
                L"Update from Current..."
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_PM_DUPLICATE,
            localized(
                language_,
                L"複製...",
                L"Duplicate..."
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_PM_RENAME,
            localized(
                language_,
                L"名前変更...",
                L"Rename..."
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_PM_DELETE,
            localized(
                language_,
                L"削除...",
                L"Delete..."
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_PM_MOVE_UP,
            L"↑"
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_PM_MOVE_DOWN,
            L"↓"
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_PM_BACKUP,
            localized(
                language_,
                L"バックアップ...",
                L"Backup..."
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_PM_RESTORE,
            localized(
                language_,
                L"復元...",
                L"Restore..."
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDOK,
            localized(language_, L"適用", L"Apply")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDCANCEL,
            localized(language_, L"閉じる", L"Close")
        );
    }

    int selected_preset_index() const noexcept {
        const int selected_row = preset_list_.GetCurSel();
        if (selected_row < 0 ||
            static_cast<std::size_t>(selected_row) >= visible_indices_.size()) {
            return -1;
        }

        const std::size_t preset_index =
            visible_indices_[static_cast<std::size_t>(selected_row)];
        if (preset_index >= presets_.size()) {
            return -1;
        }
        return static_cast<int>(preset_index);
    }

    std::wstring search_text() const {
        const int length = search_edit_.GetWindowTextLengthW();
        if (length <= 0) {
            return {};
        }

        std::wstring text(
            static_cast<std::size_t>(length) + 1,
            L'\0'
        );
        search_edit_.GetWindowTextW(
            text.data(),
            length + 1
        );
        text.resize(static_cast<std::size_t>(length));
        return text;
    }

    static wchar_t ascii_fold(wchar_t ch) noexcept {
        if (ch >= L'A' && ch <= L'Z') {
            return static_cast<wchar_t>(ch - L'A' + L'a');
        }
        return ch;
    }

    bool name_matches_search(
        const user_preset& preset,
        const std::wstring& query
    ) const {
        if (query.empty()) {
            return true;
        }

        std::wstring folded_name =
            preset_name_to_wide(preset.name.get_ptr());
        std::wstring folded_query = query;

        for (wchar_t& ch : folded_name) {
            ch = ascii_fold(ch);
        }
        for (wchar_t& ch : folded_query) {
            ch = ascii_fold(ch);
        }

        return folded_name.find(folded_query) != std::wstring::npos;
    }

    int row_for_preset_index(std::size_t preset_index) const noexcept {
        for (std::size_t row = 0; row < visible_indices_.size(); ++row) {
            if (visible_indices_[row] == preset_index) {
                return static_cast<int>(row);
            }
        }
        return -1;
    }

    void update_count_text(
        std::size_t visible_count,
        std::size_t total_count,
        bool search_active
    ) {
        std::wstring count;
        if (!search_active) {
            count =
                std::to_wstring(
                    static_cast<unsigned long long>(total_count)
                ) + L" / " +
                std::to_wstring(
                    static_cast<unsigned long long>(maximum_user_presets)
                );
        } else if (language_ == ui_language::japanese) {
            count =
                std::to_wstring(
                    static_cast<unsigned long long>(visible_count)
                ) + L"件表示 / 全" +
                std::to_wstring(
                    static_cast<unsigned long long>(total_count)
                ) + L"件";
        } else {
            count =
                std::to_wstring(
                    static_cast<unsigned long long>(visible_count)
                ) + L" shown / " +
                std::to_wstring(
                    static_cast<unsigned long long>(total_count)
                ) + L" total";
        }

        ::SetDlgItemTextW(m_hWnd, IDC_PM_COUNT, count.c_str());
    }

    void refresh_new_button() {
        GetDlgItem(IDC_PM_NEW_CURRENT).EnableWindow(
            presets_.size() < maximum_user_presets
                ? TRUE
                : FALSE
        );
    }

    void refresh_move_buttons() {
        const bool search_active =
            search_edit_.GetWindowTextLengthW() > 0;
        const int selected = selected_preset_index();

        const bool can_move_up =
            !search_active &&
            selected > 0;

        const bool can_move_down =
            !search_active &&
            selected >= 0 &&
            static_cast<std::size_t>(selected + 1) <
                presets_.size();

        GetDlgItem(IDC_PM_MOVE_UP).EnableWindow(
            can_move_up ? TRUE : FALSE
        );
        GetDlgItem(IDC_PM_MOVE_DOWN).EnableWindow(
            can_move_down ? TRUE : FALSE
        );
    }

    void refresh_delete_button() {
        GetDlgItem(IDC_PM_DELETE).EnableWindow(
            selected_preset_index() >= 0 ? TRUE : FALSE
        );
    }

    void refresh_rename_button() {
        GetDlgItem(IDC_PM_RENAME).EnableWindow(
            selected_preset_index() >= 0 ? TRUE : FALSE
        );
    }

    void refresh_duplicate_button() {
        const bool can_duplicate =
            selected_preset_index() >= 0 &&
            presets_.size() < maximum_user_presets;

        GetDlgItem(IDC_PM_DUPLICATE).EnableWindow(
            can_duplicate ? TRUE : FALSE
        );
    }

    void refresh_update_button() {
        GetDlgItem(IDC_PM_UPDATE_CURRENT).EnableWindow(
            selected_preset_index() >= 0 ? TRUE : FALSE
        );
    }

    void refresh_apply_button() {
        const int selected = selected_preset_index();
        bool enable_apply = false;

        if (selected >= 0) {
            const auto& preset =
                presets_[static_cast<std::size_t>(selected)];
            enable_apply = !settings_match(
                current_settings_,
                preset.value
            );
        }

        GetDlgItem(IDOK).EnableWindow(
            enable_apply ? TRUE : FALSE
        );
    }

    void refresh_list(int preferred_preset_index = -1) {
        preset_list_.ResetContent();
        visible_indices_.clear();
        refresh_new_button();
        refresh_update_button();
        refresh_duplicate_button();
        refresh_rename_button();
        refresh_delete_button();
        refresh_move_buttons();

        const std::wstring query = search_text();
        const bool search_active = !query.empty();

        if (presets_.empty()) {
            ::SendMessageW(
                preset_list_,
                LB_ADDSTRING,
                0,
                reinterpret_cast<LPARAM>(
                    localized(
                        language_,
                        L"任意プリセットはありません",
                        L"No user presets"
                    )
                )
            );
            preset_list_.SetCurSel(-1);
            preset_list_.EnableWindow(FALSE);
            update_count_text(0, 0, search_active);
            refresh_preview();
            refresh_apply_button();
            refresh_update_button();
            refresh_duplicate_button();
            refresh_rename_button();
            refresh_delete_button();
            refresh_move_buttons();
            notify_session_selection();
            return;
        }

        int first_matching_row = -1;

        for (std::size_t index = 0; index < presets_.size(); ++index) {
            const user_preset& preset = presets_[index];
            if (!name_matches_search(preset, query)) {
                continue;
            }

            const bool match = settings_match(
                current_settings_,
                preset.value
            );

            const int row =
                static_cast<int>(visible_indices_.size());
            visible_indices_.push_back(index);

            if (match && first_matching_row < 0) {
                first_matching_row = row;
            }

            std::wstring display = match ? L"● " : L"   ";
            display += preset_name_to_wide(preset.name.get_ptr());

            ::SendMessageW(
                preset_list_,
                LB_ADDSTRING,
                0,
                reinterpret_cast<LPARAM>(display.c_str())
            );
        }

        update_count_text(
            visible_indices_.size(),
            presets_.size(),
            search_active
        );

        if (visible_indices_.empty()) {
            ::SendMessageW(
                preset_list_,
                LB_ADDSTRING,
                0,
                reinterpret_cast<LPARAM>(
                    localized(
                        language_,
                        L"一致するプリセットはありません",
                        L"No matching presets"
                    )
                )
            );
            preset_list_.SetCurSel(-1);
            preset_list_.EnableWindow(FALSE);
            refresh_preview();
            refresh_apply_button();
            refresh_update_button();
            refresh_duplicate_button();
            refresh_rename_button();
            refresh_delete_button();
            refresh_move_buttons();
            notify_session_selection();
            return;
        }

        preset_list_.EnableWindow(TRUE);

        int selected_row = -1;
        if (preferred_preset_index >= 0) {
            selected_row = row_for_preset_index(
                static_cast<std::size_t>(preferred_preset_index)
            );
        }

        if (selected_row < 0) {
            selected_row =
                first_matching_row >= 0 ? first_matching_row : 0;
        }

        preset_list_.SetCurSel(selected_row);
        refresh_preview();
        refresh_apply_button();
        refresh_update_button();
        refresh_duplicate_button();
        refresh_rename_button();
        refresh_delete_button();
        refresh_move_buttons();
        notify_session_selection();
    }

    void refresh_preview() {
        const int selected = selected_preset_index();
        if (selected < 0) {
            ::SetDlgItemTextW(
                m_hWnd,
                IDC_PM_PREVIEW,
                localized(
                    language_,
                    L"表示する任意プリセットがありません。",
                    L"There is no user preset to preview."
                )
            );
            return;
        }

        const user_preset& preset =
            presets_[static_cast<std::size_t>(selected)];
        const sonic_refiner::settings value =
            sonic_refiner::sanitize(preset.value);

        const wchar_t* on_text =
            localized(language_, L"オン", L"On");
        const wchar_t* off_text =
            localized(language_, L"オフ", L"Off");

        std::wostringstream text;
        text << localized(language_, L"【音質補正】", L"[Tone]")
             << L"\r\n";
        text << L"Depth: "
             << static_cast<int>(std::lround(value.depth))
             << L"%\r\n";
        text << L"Clarity: "
             << static_cast<int>(std::lround(value.clarity))
             << L"%\r\n";
        text << L"Width: "
             << static_cast<int>(std::lround(value.width))
             << L"%\r\n";
        text << L"Ambience: "
             << static_cast<int>(std::lround(value.ambience))
             << L"%\r\n";
        text << L"Reverb: "
             << static_cast<int>(std::lround(value.reverb))
             << L"%\r\n";
        text << L"Crossfeed: "
             << static_cast<int>(std::lround(value.crossfeed))
             << L"%\r\n";
        text << L"Master Strength: "
             << static_cast<int>(std::lround(value.master_strength))
             << L"%\r\n\r\n";

        text << localized(
                    language_,
                    L"【出力・保護】",
                    L"[Output & Protection]"
                )
             << L"\r\n";
        text << L"Output Gain: "
             << std::showpos << std::fixed << std::setprecision(1)
             << value.output_gain_db
             << std::noshowpos << L" dB\r\n";
        text << localized(
                    language_,
                    L"自動ヘッドルーム保護",
                    L"Auto Headroom Protection"
                )
             << L": "
             << (value.auto_headroom ? on_text : off_text)
             << L"\r\n";
        text << localized(
                    language_,
                    L"レベルマッチ・バイパス",
                    L"Level-Matched Bypass"
                )
             << L": "
             << (value.level_matched_bypass ? on_text : off_text)
             << L"\r\n\r\n";

        text << localized(language_, L"【動作】", L"[Operation]")
             << L"\r\n";
        text << L"Sonic Refiner: "
             << (value.enabled ? on_text : off_text)
             << L"\r\n";
        text << L"Adaptive Tone Balance: "
             << (value.adaptive_tone_balance ? on_text : off_text)
             << L"\r\n";

        ::SetDlgItemTextW(
            m_hWnd,
            IDC_PM_PREVIEW,
            text.str().c_str()
        );
        ::SendDlgItemMessageW(
            m_hWnd,
            IDC_PM_PREVIEW,
            EM_SETSEL,
            0,
            0
        );
    }

    void notify_session_selection() {
        if (!session_selection_callback_) {
            return;
        }

        const int selected = selected_preset_index();
        if (selected >= 0) {
            session_selection_callback_(selected);
            return;
        }

        if (presets_.empty()) {
            session_selection_callback_(-1);
        }
    }

    void on_selection_changed(UINT, int, CWindow) {
        refresh_preview();
        refresh_apply_button();
        refresh_update_button();
        refresh_duplicate_button();
        refresh_rename_button();
        refresh_delete_button();
        refresh_move_buttons();
        notify_session_selection();
    }

    void on_list_double_click(UINT, int, CWindow) {
        if (
            !::IsWindowEnabled(
                GetDlgItem(IDOK)
            )
        ) {
            return;
        }

        on_apply_button(
            0,
            0,
            CWindow()
        );
    }

    void on_search_changed(UINT, int, CWindow) {
        if (suppress_search_change_) {
            return;
        }

        const int preferred_preset_index = selected_preset_index();
        refresh_list(preferred_preset_index);
    }

    void on_new_current_button(UINT, int, CWindow) {
        if (presets_.size() >= maximum_user_presets) {
            return;
        }

        preset_name_dialog dialog("", language_);
        if (dialog.DoModal(m_hWnd) != IDOK) {
            return;
        }

        const pfc::string8 name = dialog.result();
        if (find_user_preset(
                presets_,
                name.get_ptr()
            ) >= 0) {
            const std::wstring wide_name =
                preset_name_to_wide(name.get_ptr());

            const std::wstring message =
                is_english(language_)
                    ? L"A user preset named “" + wide_name +
                        L"” already exists."
                    : L"「" + wide_name +
                        L"」という任意プリセットは既に存在します。";

            ::MessageBoxW(
                m_hWnd,
                message.c_str(),
                L"Sonic Refiner",
                MB_OK | MB_ICONINFORMATION
            );
            return;
        }

        user_preset preset;
        preset.name = name;
        preset.value = current_settings_;
        presets_.push_back(preset);

        const int new_index = static_cast<int>(
            presets_.size() - 1
        );

        if (presets_changed_callback_) {
            presets_changed_callback_(
                presets_,
                new_index
            );
        }

        if (search_edit_.GetWindowTextLengthW() > 0) {
            suppress_search_change_ = true;
            search_edit_.SetWindowTextW(L"");
            suppress_search_change_ = false;
        }

        refresh_list(new_index);
        preset_list_.SetFocus();
    }

    void on_restore_button(UINT, int, CWindow) {
        std::wstring path;

        if (!choose_preset_restore_path(
                m_hWnd,
                language_,
                path
            )) {
            return;
        }

        std::string backup;
        if (!read_preset_backup_file(path, backup)) {
            ::MessageBoxW(
                m_hWnd,
                localized(
                    language_,
                    L"プリセットのバックアップファイルを読み込めませんでした。",
                    L"Could not read the preset backup file."
                ),
                L"Sonic Refiner",
                MB_OK | MB_ICONERROR
            );
            return;
        }

        std::vector<user_preset> restored_presets;
        if (!parse_preset_backup(
                backup,
                restored_presets
            )) {
            ::MessageBoxW(
                m_hWnd,
                localized(
                    language_,
                    L"有効なSonic Refinerプリセットバックアップではありません。",
                    L"This is not a valid Sonic Refiner preset backup."
                ),
                L"Sonic Refiner",
                MB_OK | MB_ICONERROR
            );
            return;
        }

        if (restored_presets.size() > maximum_user_presets) {
            ::MessageBoxW(
                m_hWnd,
                localized(
                    language_,
                    L"バックアップに含まれる任意プリセット数が上限を超えています。",
                    L"The backup contains more user presets than the supported limit."
                ),
                L"Sonic Refiner",
                MB_OK | MB_ICONERROR
            );
            return;
        }

        const int answer = ::MessageBoxW(
            m_hWnd,
            localized(
                language_,
                L"現在の任意プリセット一覧を、選択したバックアップの内容で置き換えます。\r\n"
                L"よろしいですか？",
                L"Replace the current user-preset list with the selected backup?"
            ),
            localized(
                language_,
                L"任意プリセットを復元",
                L"Restore User Presets"
            ),
            MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2
        );
        if (answer != IDYES) {
            return;
        }

        presets_ = std::move(restored_presets);

        const int selected_index =
            presets_.empty() ? -1 : 0;

        if (presets_changed_callback_) {
            presets_changed_callback_(
                presets_,
                selected_index
            );
        }

        if (search_edit_.GetWindowTextLengthW() > 0) {
            suppress_search_change_ = true;
            search_edit_.SetWindowTextW(L"");
            suppress_search_change_ = false;
        }

        refresh_list(selected_index);

        if (selected_index >= 0) {
            preset_list_.SetFocus();
        } else {
            GetDlgItem(IDC_PM_NEW_CURRENT).SetFocus();
        }

        std::wstring message;
        const std::size_t count = presets_.size();

        if (is_english(language_)) {
            message =
                L"Restored " +
                std::to_wstring(count) +
                (count == 1
                    ? L" user preset."
                    : L" user presets.");
        } else {
            message =
                std::to_wstring(count) +
                L"件の任意プリセットを復元しました。";
        }

        ::MessageBoxW(
            m_hWnd,
            message.c_str(),
            L"Sonic Refiner",
            MB_OK | MB_ICONINFORMATION
        );
    }

    void on_backup_button(UINT, int, CWindow) {
        std::wstring path;

        if (!choose_preset_backup_path(
                m_hWnd,
                language_,
                path
            )) {
            return;
        }

        const std::string backup =
            make_preset_backup(presets_);

        if (!write_preset_backup_file(path, backup)) {
            ::MessageBoxW(
                m_hWnd,
                localized(
                    language_,
                    L"プリセットのバックアップに失敗しました。",
                    L"Could not create the preset backup."
                ),
                L"Sonic Refiner",
                MB_OK | MB_ICONERROR
            );
            return;
        }

        std::wstring message;
        const std::size_t count = presets_.size();

        if (is_english(language_)) {
            message =
                L"Backed up " +
                std::to_wstring(count) +
                (count == 1
                    ? L" user preset."
                    : L" user presets.");
        } else {
            message =
                std::to_wstring(count) +
                L"件の任意プリセットをバックアップしました。";
        }

        ::MessageBoxW(
            m_hWnd,
            message.c_str(),
            L"Sonic Refiner",
            MB_OK | MB_ICONINFORMATION
        );
    }

    void on_move_up_button(UINT, int, CWindow) {
        if (search_edit_.GetWindowTextLengthW() > 0) {
            return;
        }

        const int selected = selected_preset_index();
        if (selected <= 0) {
            return;
        }

        const std::size_t selected_index =
            static_cast<std::size_t>(selected);
        const std::size_t new_index =
            selected_index - 1;

        std::swap(
            presets_[selected_index],
            presets_[new_index]
        );

        if (presets_changed_callback_) {
            presets_changed_callback_(
                presets_,
                static_cast<int>(new_index)
            );
        }

        refresh_list(static_cast<int>(new_index));
        preset_list_.SetFocus();
    }

    void on_move_down_button(UINT, int, CWindow) {
        if (search_edit_.GetWindowTextLengthW() > 0) {
            return;
        }

        const int selected = selected_preset_index();
        if (selected < 0) {
            return;
        }

        const std::size_t selected_index =
            static_cast<std::size_t>(selected);
        const std::size_t new_index =
            selected_index + 1;

        if (new_index >= presets_.size()) {
            return;
        }

        std::swap(
            presets_[selected_index],
            presets_[new_index]
        );

        if (presets_changed_callback_) {
            presets_changed_callback_(
                presets_,
                static_cast<int>(new_index)
            );
        }

        refresh_list(static_cast<int>(new_index));
        preset_list_.SetFocus();
    }

    void on_delete_button(UINT, int, CWindow) {
        const int selected = selected_preset_index();
        if (selected < 0) {
            return;
        }

        const std::size_t selected_index =
            static_cast<std::size_t>(selected);
        const std::wstring preset_name =
            preset_name_to_wide(
                presets_[selected_index].name.get_ptr()
            );

        const std::wstring message =
            is_english(language_)
                ? L"Delete user preset “" +
                    preset_name +
                    L"”?"
                : L"任意プリセット「" +
                    preset_name +
                    L"」を削除します。\r\n"
                    L"よろしいですか？";

        const int answer = ::MessageBoxW(
            m_hWnd,
            message.c_str(),
            localized(
                language_,
                L"任意プリセットを削除",
                L"Delete User Preset"
            ),
            MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2
        );
        if (answer != IDYES) {
            return;
        }

        presets_.erase(
            presets_.begin() +
                static_cast<std::ptrdiff_t>(selected_index)
        );

        int next_index = -1;
        if (!presets_.empty()) {
            if (selected_index < presets_.size()) {
                next_index =
                    static_cast<int>(selected_index);
            } else {
                next_index =
                    static_cast<int>(presets_.size() - 1);
            }
        }

        if (presets_changed_callback_) {
            presets_changed_callback_(
                presets_,
                next_index
            );
        }

        if (search_edit_.GetWindowTextLengthW() > 0) {
            suppress_search_change_ = true;
            search_edit_.SetWindowTextW(L"");
            suppress_search_change_ = false;
        }

        refresh_list(next_index);
        if (next_index >= 0) {
            preset_list_.SetFocus();
        } else {
            GetDlgItem(IDC_PM_NEW_CURRENT).SetFocus();
        }
    }

    void on_rename_button(UINT, int, CWindow) {
        const int selected = selected_preset_index();
        if (selected < 0) {
            return;
        }

        const std::size_t selected_index =
            static_cast<std::size_t>(selected);
        const char* current_name =
            presets_[selected_index].name.get_ptr();

        preset_name_dialog dialog(
            current_name,
            language_,
            true
        );

        if (dialog.DoModal(m_hWnd) != IDOK) {
            return;
        }

        const pfc::string8 name = dialog.result();
        const int existing = find_user_preset(
            presets_,
            name.get_ptr()
        );

        if (existing >= 0 && existing != selected) {
            ::MessageBoxW(
                m_hWnd,
                localized(
                    language_,
                    L"同じ名前の任意プリセットが既にあります。",
                    L"A user preset with that name already exists."
                ),
                L"Sonic Refiner",
                MB_OK | MB_ICONINFORMATION
            );
            return;
        }

        if (std::strcmp(
                current_name,
                name.get_ptr()
            ) == 0) {
            return;
        }

        presets_[selected_index].name = name;

        if (presets_changed_callback_) {
            presets_changed_callback_(
                presets_,
                selected
            );
        }

        if (search_edit_.GetWindowTextLengthW() > 0) {
            suppress_search_change_ = true;
            search_edit_.SetWindowTextW(L"");
            suppress_search_change_ = false;
        }

        refresh_list(selected);
        preset_list_.SetFocus();
    }

    void on_duplicate_button(UINT, int, CWindow) {
        const int selected = selected_preset_index();
        if (selected < 0 ||
            presets_.size() >= maximum_user_presets) {
            return;
        }

        preset_name_dialog dialog("", language_);
        if (dialog.DoModal(m_hWnd) != IDOK) {
            return;
        }

        const pfc::string8 name = dialog.result();
        if (find_user_preset(
                presets_,
                name.get_ptr()
            ) >= 0) {
            const std::wstring wide_name =
                preset_name_to_wide(name.get_ptr());

            const std::wstring message =
                is_english(language_)
                    ? L"A user preset named “" + wide_name +
                        L"” already exists."
                    : L"「" + wide_name +
                        L"」という任意プリセットは既に存在します。";

            ::MessageBoxW(
                m_hWnd,
                message.c_str(),
                L"Sonic Refiner",
                MB_OK | MB_ICONINFORMATION
            );
            return;
        }

        const std::size_t source_index =
            static_cast<std::size_t>(selected);

        user_preset duplicate = presets_[source_index];
        duplicate.name = name;

        const std::size_t insert_index = source_index + 1;
        presets_.insert(
            presets_.begin() +
                static_cast<std::ptrdiff_t>(insert_index),
            duplicate
        );

        const int new_index =
            static_cast<int>(insert_index);

        if (presets_changed_callback_) {
            presets_changed_callback_(
                presets_,
                new_index
            );
        }

        if (search_edit_.GetWindowTextLengthW() > 0) {
            suppress_search_change_ = true;
            search_edit_.SetWindowTextW(L"");
            suppress_search_change_ = false;
        }

        refresh_list(new_index);
        preset_list_.SetFocus();
    }

    void on_update_current_button(UINT, int, CWindow) {
        const int selected = selected_preset_index();
        if (selected < 0) {
            return;
        }

        const std::size_t index =
            static_cast<std::size_t>(selected);
        const std::wstring preset_name =
            preset_name_to_wide(
                presets_[index].name.get_ptr()
            );

        const std::wstring message =
            is_english(language_)
                ? L"Overwrite the saved settings of user preset “" +
                    preset_name +
                    L"” with the current Sonic Refiner settings?"
                : L"任意プリセット「" +
                    preset_name +
                    L"」の設定内容を現在のSonic Refiner設定で上書きします。\r\n"
                    L"よろしいですか？";

        const int answer = ::MessageBoxW(
            m_hWnd,
            message.c_str(),
            localized(
                language_,
                L"現在の設定で上書き",
                L"Update from Current"
            ),
            MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2
        );
        if (answer != IDYES) {
            return;
        }

        presets_[index].value = current_settings_;

        if (presets_changed_callback_) {
            presets_changed_callback_(
                presets_,
                selected
            );
        }

        refresh_list(selected);
        preset_list_.SetFocus();
    }

    void on_apply_button(UINT, int, CWindow) {
        const int selected = selected_preset_index();
        if (selected < 0) {
            return;
        }

        current_settings_ = sonic_refiner::sanitize(
            presets_[static_cast<std::size_t>(selected)].value
        );

        if (apply_callback_) {
            apply_callback_(current_settings_);
        }

        refresh_list(selected);
    }

    void on_close_button(UINT, int, CWindow) {
        save_current_window_size();
        save_current_split_ratio();
        EndDialog(IDCANCEL);
    }

    LRESULT on_context_menu(
        UINT,
        WPARAM wparam,
        LPARAM lparam,
        BOOL& handled
    ) {
        const HWND source =
            reinterpret_cast<HWND>(wparam);

        if (source != preset_list_.m_hWnd) {
            handled = FALSE;
            return 0;
        }

        if (visible_indices_.empty()) {
            return 0;
        }

        int selected_row = -1;
        POINT menu_point = {};

        const bool keyboard_invocation =
            static_cast<short>(LOWORD(lparam)) == -1 &&
            static_cast<short>(HIWORD(lparam)) == -1;

        if (keyboard_invocation) {
            selected_row = preset_list_.GetCurSel();
            if (
                selected_row < 0 ||
                static_cast<std::size_t>(selected_row) >=
                    visible_indices_.size()
            ) {
                return 0;
            }

            RECT item_rect = {};
            if (
                ::SendMessageW(
                    preset_list_,
                    LB_GETITEMRECT,
                    static_cast<WPARAM>(selected_row),
                    reinterpret_cast<LPARAM>(&item_rect)
                ) == LB_ERR
            ) {
                return 0;
            }

            menu_point.x =
                item_rect.left +
                (item_rect.right - item_rect.left) / 2;
            menu_point.y =
                item_rect.top +
                (item_rect.bottom - item_rect.top) / 2;

            ::ClientToScreen(
                preset_list_,
                &menu_point
            );
        } else {
            menu_point.x =
                static_cast<int>(
                    static_cast<short>(LOWORD(lparam))
                );
            menu_point.y =
                static_cast<int>(
                    static_cast<short>(HIWORD(lparam))
                );

            POINT client_point = menu_point;
            ::ScreenToClient(
                preset_list_,
                &client_point
            );

            RECT client_rect = {};
            ::GetClientRect(
                preset_list_,
                &client_rect
            );

            if (!::PtInRect(
                    &client_rect,
                    client_point
                )) {
                return 0;
            }

            const DWORD item_result =
                static_cast<DWORD>(
                    ::SendMessageW(
                        preset_list_,
                        LB_ITEMFROMPOINT,
                        0,
                        MAKELPARAM(
                            client_point.x,
                            client_point.y
                        )
                    )
                );

            selected_row =
                static_cast<int>(LOWORD(item_result));

            if (
                HIWORD(item_result) != 0 ||
                selected_row < 0 ||
                static_cast<std::size_t>(selected_row) >=
                    visible_indices_.size()
            ) {
                return 0;
            }

            RECT item_rect = {};
            if (
                ::SendMessageW(
                    preset_list_,
                    LB_GETITEMRECT,
                    static_cast<WPARAM>(selected_row),
                    reinterpret_cast<LPARAM>(&item_rect)
                ) == LB_ERR ||
                !::PtInRect(
                    &item_rect,
                    client_point
                )
            ) {
                return 0;
            }

            preset_list_.SetCurSel(selected_row);
            on_selection_changed(0, 0, CWindow());
        }

        const int selected_index =
            selected_preset_index();
        if (selected_index < 0) {
            return 0;
        }

        HMENU menu = ::CreatePopupMenu();
        if (menu == nullptr) {
            return 0;
        }

        const bool can_apply =
            ::IsWindowEnabled(GetDlgItem(IDOK)) != FALSE;
        const bool can_duplicate =
            ::IsWindowEnabled(
                GetDlgItem(IDC_PM_DUPLICATE)
            ) != FALSE;
        const bool can_rename =
            ::IsWindowEnabled(
                GetDlgItem(IDC_PM_RENAME)
            ) != FALSE;
        const bool can_update =
            ::IsWindowEnabled(
                GetDlgItem(IDC_PM_UPDATE_CURRENT)
            ) != FALSE;
        const bool can_delete =
            ::IsWindowEnabled(
                GetDlgItem(IDC_PM_DELETE)
            ) != FALSE;

        const auto menu_flags = [](bool enabled) -> UINT {
            return MF_STRING |
                (enabled ? MF_ENABLED : MF_GRAYED);
        };

        ::AppendMenuW(
            menu,
            menu_flags(can_apply),
            IDOK,
            localized(language_, L"適用", L"Apply")
        );
        ::AppendMenuW(
            menu,
            menu_flags(can_duplicate),
            IDC_PM_DUPLICATE,
            localized(language_, L"複製...", L"Duplicate...")
        );
        ::AppendMenuW(
            menu,
            menu_flags(can_rename),
            IDC_PM_RENAME,
            localized(language_, L"名前変更...", L"Rename...")
        );
        ::AppendMenuW(
            menu,
            menu_flags(can_update),
            IDC_PM_UPDATE_CURRENT,
            localized(
                language_,
                L"現在の設定で上書き...",
                L"Update from Current..."
            )
        );
        ::AppendMenuW(
            menu,
            menu_flags(can_delete),
            IDC_PM_DELETE,
            localized(language_, L"削除...", L"Delete...")
        );

        const UINT command =
            ::TrackPopupMenu(
                menu,
                TPM_RIGHTBUTTON |
                    TPM_RETURNCMD |
                    TPM_NONOTIFY,
                menu_point.x,
                menu_point.y,
                0,
                m_hWnd,
                nullptr
            );

        ::DestroyMenu(menu);

        if (command != 0) {
            ::SendMessageW(
                m_hWnd,
                WM_COMMAND,
                MAKEWPARAM(command, BN_CLICKED),
                reinterpret_cast<LPARAM>(
                    ::GetDlgItem(
                        m_hWnd,
                        static_cast<int>(command)
                    )
                )
            );
        }

        return 0;
    }

    LRESULT on_drag_reorder(
        UINT,
        WPARAM wparam,
        LPARAM lparam,
        BOOL&
    ) {
        if (search_edit_.GetWindowTextLengthW() > 0) {
            return 0;
        }

        const int source_row =
            static_cast<int>(wparam);
        const int target_row =
            static_cast<int>(lparam);

        if (
            source_row < 0 ||
            target_row < 0 ||
            static_cast<std::size_t>(source_row) >=
                visible_indices_.size() ||
            static_cast<std::size_t>(target_row) >=
                visible_indices_.size()
        ) {
            return 0;
        }

        const std::size_t source_index =
            visible_indices_[
                static_cast<std::size_t>(source_row)
            ];
        const std::size_t target_index =
            visible_indices_[
                static_cast<std::size_t>(target_row)
            ];

        if (
            source_index >= presets_.size() ||
            target_index >= presets_.size() ||
            source_index == target_index
        ) {
            return 0;
        }

        const user_preset moved =
            presets_[source_index];

        presets_.erase(
            presets_.begin() +
                static_cast<std::ptrdiff_t>(source_index)
        );

        presets_.insert(
            presets_.begin() +
                static_cast<std::ptrdiff_t>(target_index),
            moved
        );

        if (presets_changed_callback_) {
            presets_changed_callback_(
                presets_,
                static_cast<int>(target_index)
            );
        }

        refresh_list(
            static_cast<int>(target_index)
        );
        preset_list_.SetFocus();
        return 0;
    }

    LRESULT on_close_message(
        UINT,
        WPARAM,
        LPARAM,
        BOOL&
    ) {
        save_current_window_size();
        save_current_split_ratio();
        EndDialog(IDCANCEL);
        return 0;
    }

    SIZE minimum_window_size() const noexcept {
        RECT minimum = { 0, 0, 640, 400 };
        ::MapDialogRect(m_hWnd, &minimum);

        const DWORD style = static_cast<DWORD>(
            ::GetWindowLongPtrW(m_hWnd, GWL_STYLE)
        );
        const DWORD ex_style = static_cast<DWORD>(
            ::GetWindowLongPtrW(m_hWnd, GWL_EXSTYLE)
        );

        ::AdjustWindowRectEx(
            &minimum,
            style,
            FALSE,
            ex_style
        );

        SIZE result = {};
        result.cx = minimum.right - minimum.left;
        result.cy = minimum.bottom - minimum.top;
        return result;
    }

    void restore_saved_window_size() {
        int saved_width = 0;
        int saved_height = 0;

        if (
            !load_preset_manager_window_size(
                saved_width,
                saved_height
            )
        ) {
            return;
        }

        const SIZE minimum = minimum_window_size();
        saved_width = (std::max)(
            saved_width,
            static_cast<int>(minimum.cx)
        );
        saved_height = (std::max)(
            saved_height,
            static_cast<int>(minimum.cy)
        );

        ::SetWindowPos(
            m_hWnd,
            nullptr,
            0,
            0,
            saved_width,
            saved_height,
            SWP_NOMOVE |
                SWP_NOZORDER |
                SWP_NOACTIVATE
        );
    }

    void save_current_window_size() const {
        if (!::IsWindow(m_hWnd)) {
            return;
        }

        RECT window = {};
        if (!::GetWindowRect(m_hWnd, &window)) {
            return;
        }

        save_preset_manager_window_size(
            window.right - window.left,
            window.bottom - window.top
        );
    }

    static constexpr int default_split_ratio_basis_points_ =
        4000;
    static constexpr int split_ratio_scale_ = 10000;
    static constexpr int minimum_left_pane_width_ = 220;
    static constexpr int minimum_right_pane_width_ = 300;
    static constexpr int layout_margin_ = 12;
    static constexpr int layout_gap_ = 10;
    static constexpr int layout_bottom_area_ = 78;

    void restore_saved_split_ratio() noexcept {
        int saved_ratio = 0;
        if (
            load_preset_manager_split_ratio(
                saved_ratio
            )
        ) {
            split_ratio_basis_points_ = saved_ratio;
        }
    }

    void save_current_split_ratio() const {
        save_preset_manager_split_ratio(
            split_ratio_basis_points_
        );
    }

    int pane_available_width(int client_width) const noexcept {
        return (std::max)(
            0,
            client_width -
                (layout_margin_ * 2) -
                layout_gap_
        );
    }

    int calculate_left_pane_width(
        int available_width
    ) const noexcept {
        if (available_width <= 0) {
            return 0;
        }

        const long long scaled =
            static_cast<long long>(available_width) *
            static_cast<long long>(split_ratio_basis_points_);

        int desired = static_cast<int>(
            (
                scaled +
                (split_ratio_scale_ / 2)
            ) /
            split_ratio_scale_
        );

        const int maximum_left =
            available_width - minimum_right_pane_width_;

        if (maximum_left <= minimum_left_pane_width_) {
            return (std::max)(
                0,
                maximum_left
            );
        }

        desired = (std::max)(
            minimum_left_pane_width_,
            desired
        );
        desired = (std::min)(
            maximum_left,
            desired
        );
        return desired;
    }

    RECT splitter_hit_rect() const noexcept {
        RECT client = {};
        ::GetClientRect(m_hWnd, &client);

        const int width =
            client.right - client.left;
        const int height =
            client.bottom - client.top;
        const int available_width =
            pane_available_width(width);
        const int left_width =
            calculate_left_pane_width(
                available_width
            );

        RECT result = {};
        result.left =
            layout_margin_ + left_width;
        result.right =
            result.left + layout_gap_;
        result.top = layout_margin_;
        result.bottom =
            height - layout_bottom_area_;

        if (result.bottom < result.top) {
            result.bottom = result.top;
        }

        return result;
    }

    bool point_is_on_splitter(
        POINT point
    ) const noexcept {
        const RECT splitter =
            splitter_hit_rect();
        return ::PtInRect(
            &splitter,
            point
        ) != FALSE;
    }

    void update_split_ratio_from_client_x(
        int x
    ) {
        RECT client = {};
        ::GetClientRect(m_hWnd, &client);

        const int width =
            client.right - client.left;
        const int available_width =
            pane_available_width(width);
        if (available_width <= 0) {
            return;
        }

        int desired_left =
            x -
            layout_margin_ -
            (layout_gap_ / 2);

        const int maximum_left =
            available_width -
            minimum_right_pane_width_;

        if (maximum_left <= minimum_left_pane_width_) {
            return;
        }

        desired_left = (std::max)(
            minimum_left_pane_width_,
            desired_left
        );
        desired_left = (std::min)(
            maximum_left,
            desired_left
        );

        const long long scaled =
            static_cast<long long>(desired_left) *
            split_ratio_scale_;

        split_ratio_basis_points_ =
            static_cast<int>(
                (
                    scaled +
                    (available_width / 2)
                ) /
                available_width
            );

        split_ratio_basis_points_ =
            (std::max)(
                1,
                split_ratio_basis_points_
            );
        split_ratio_basis_points_ =
            (std::min)(
                split_ratio_scale_ - 1,
                split_ratio_basis_points_
            );

        layout_controls();
    }

    LRESULT on_set_cursor(
        UINT,
        WPARAM,
        LPARAM,
        BOOL& handled
    ) {
        POINT point = {};
        if (!::GetCursorPos(&point)) {
            handled = FALSE;
            return 0;
        }

        ::ScreenToClient(
            m_hWnd,
            &point
        );

        if (
            splitter_drag_active_ ||
            point_is_on_splitter(point)
        ) {
            ::SetCursor(
                ::LoadCursorW(
                    nullptr,
                    IDC_SIZEWE
                )
            );
            return TRUE;
        }

        handled = FALSE;
        return 0;
    }

    LRESULT on_splitter_lbutton_down(
        UINT,
        WPARAM,
        LPARAM lParam,
        BOOL& handled
    ) {
        POINT point = {
            static_cast<short>(LOWORD(lParam)),
            static_cast<short>(HIWORD(lParam))
        };

        if (!point_is_on_splitter(point)) {
            handled = FALSE;
            return 0;
        }

        splitter_drag_active_ = true;
        ::SetCapture(m_hWnd);
        update_split_ratio_from_client_x(
            point.x
        );
        return 0;
    }

    LRESULT on_splitter_mouse_move(
        UINT,
        WPARAM,
        LPARAM lParam,
        BOOL& handled
    ) {
        if (!splitter_drag_active_) {
            handled = FALSE;
            return 0;
        }

        const int x =
            static_cast<short>(
                LOWORD(lParam)
            );
        update_split_ratio_from_client_x(x);
        return 0;
    }

    LRESULT on_splitter_lbutton_up(
        UINT,
        WPARAM,
        LPARAM lParam,
        BOOL& handled
    ) {
        if (!splitter_drag_active_) {
            handled = FALSE;
            return 0;
        }

        const int x =
            static_cast<short>(
                LOWORD(lParam)
            );
        update_split_ratio_from_client_x(x);

        splitter_drag_active_ = false;

        if (::GetCapture() == m_hWnd) {
            ::ReleaseCapture();
        }

        save_current_split_ratio();
        return 0;
    }

    LRESULT on_capture_changed(
        UINT,
        WPARAM,
        LPARAM,
        BOOL&
    ) {
        if (splitter_drag_active_) {
            splitter_drag_active_ = false;
            save_current_split_ratio();
        }
        return 0;
    }

    LRESULT on_get_min_max_info(
        UINT,
        WPARAM,
        LPARAM lParam,
        BOOL&
    ) {
        auto* info = reinterpret_cast<MINMAXINFO*>(lParam);
        if (info == nullptr) {
            return 0;
        }

        const SIZE minimum = minimum_window_size();
        info->ptMinTrackSize.x = minimum.cx;
        info->ptMinTrackSize.y = minimum.cy;
        return 0;
    }

    LRESULT on_size(
        UINT,
        WPARAM,
        LPARAM,
        BOOL&
    ) {
        if (::IsWindow(GetDlgItem(IDC_PM_LIST)) &&
            ::IsWindow(GetDlgItem(IDC_PM_PREVIEW))) {
            layout_controls();
        }
        return 0;
    }

    void layout_controls() {
        RECT client = {};
        GetClientRect(&client);
        const int width = client.right - client.left;
        const int height = client.bottom - client.top;
        if (width <= 0 || height <= 0) {
            return;
        }

        const int margin = layout_margin_;
        const int gap = layout_gap_;
        const int bottom_area = layout_bottom_area_;
        const int group_top = margin;
        const int group_bottom = height - bottom_area;
        const int available_width =
            pane_available_width(width);
        const int adjusted_left_width =
            calculate_left_pane_width(
                available_width
            );
        const int right_width =
            available_width -
            adjusted_left_width;
        const int right_x =
            margin +
            adjusted_left_width +
            gap;
        const int group_height = group_bottom - group_top;

        ::SetWindowPos(
            GetDlgItem(IDC_PM_GROUP_LIST),
            nullptr,
            margin,
            group_top,
            adjusted_left_width,
            group_height,
            SWP_NOZORDER | SWP_NOACTIVATE
        );
        ::SetWindowPos(
            GetDlgItem(IDC_PM_SEARCH_LABEL),
            nullptr,
            margin + 10,
            group_top + 22,
            adjusted_left_width - 20,
            16,
            SWP_NOZORDER | SWP_NOACTIVATE
        );
        ::SetWindowPos(
            GetDlgItem(IDC_PM_SEARCH),
            nullptr,
            margin + 10,
            group_top + 40,
            adjusted_left_width - 20,
            22,
            SWP_NOZORDER | SWP_NOACTIVATE
        );
        ::SetWindowPos(
            GetDlgItem(IDC_PM_LIST),
            nullptr,
            margin + 10,
            group_top + 70,
            adjusted_left_width - 20,
            (std::max)(80, group_height - 136),
            SWP_NOZORDER | SWP_NOACTIVATE
        );

        const int move_button_width = 34;
        const int move_button_height = 24;
        const int move_button_gap = 6;
        const int move_down_x =
            margin + adjusted_left_width - 10 - move_button_width;
        const int move_up_x =
            move_down_x - move_button_gap - move_button_width;
        const int move_button_y =
            group_top + group_height - 58;

        ::SetWindowPos(
            GetDlgItem(IDC_PM_MOVE_UP),
            nullptr,
            move_up_x,
            move_button_y,
            move_button_width,
            move_button_height,
            SWP_NOZORDER | SWP_NOACTIVATE
        );
        ::SetWindowPos(
            GetDlgItem(IDC_PM_MOVE_DOWN),
            nullptr,
            move_down_x,
            move_button_y,
            move_button_width,
            move_button_height,
            SWP_NOZORDER | SWP_NOACTIVATE
        );
        ::SetWindowPos(
            GetDlgItem(IDC_PM_COUNT),
            nullptr,
            margin + 10,
            group_top + group_height - 26,
            adjusted_left_width - 20,
            16,
            SWP_NOZORDER | SWP_NOACTIVATE
        );

        ::SetWindowPos(
            GetDlgItem(IDC_PM_GROUP_PREVIEW),
            nullptr,
            right_x,
            group_top,
            right_width,
            group_height,
            SWP_NOZORDER | SWP_NOACTIVATE
        );
        ::SetWindowPos(
            GetDlgItem(IDC_PM_PREVIEW),
            nullptr,
            right_x + 10,
            group_top + 24,
            right_width - 20,
            (std::max)(90, group_height - 36),
            SWP_NOZORDER | SWP_NOACTIVATE
        );

        const int button_width = 88;
        const int button_height = 26;
        const int button_gap = 8;
        const int new_button_width = 112;
        const int update_button_width = 145;
        const int duplicate_button_width = 82;
        const int rename_button_width = 82;
        const int delete_button_width = 72;
        const int backup_button_width = 112;
        const int restore_button_width = 96;
        const int close_x = width - margin - button_width;
        const int apply_x = close_x - button_gap - button_width;
        const int top_button_y =
            height - margin - (button_height * 2) - button_gap;
        const int bottom_button_y =
            height - margin - button_height;

        ::SetWindowPos(
            GetDlgItem(IDC_PM_NEW_CURRENT),
            nullptr,
            margin,
            top_button_y,
            new_button_width,
            button_height,
            SWP_NOZORDER | SWP_NOACTIVATE
        );
        ::SetWindowPos(
            GetDlgItem(IDC_PM_UPDATE_CURRENT),
            nullptr,
            margin + new_button_width + button_gap,
            top_button_y,
            update_button_width,
            button_height,
            SWP_NOZORDER | SWP_NOACTIVATE
        );
        ::SetWindowPos(
            GetDlgItem(IDC_PM_DUPLICATE),
            nullptr,
            margin + new_button_width + button_gap +
                update_button_width + button_gap,
            top_button_y,
            duplicate_button_width,
            button_height,
            SWP_NOZORDER | SWP_NOACTIVATE
        );
        ::SetWindowPos(
            GetDlgItem(IDC_PM_RENAME),
            nullptr,
            margin + new_button_width + button_gap +
                update_button_width + button_gap +
                duplicate_button_width + button_gap,
            top_button_y,
            rename_button_width,
            button_height,
            SWP_NOZORDER | SWP_NOACTIVATE
        );
        ::SetWindowPos(
            GetDlgItem(IDC_PM_DELETE),
            nullptr,
            margin + new_button_width + button_gap +
                update_button_width + button_gap +
                duplicate_button_width + button_gap +
                rename_button_width + button_gap,
            top_button_y,
            delete_button_width,
            button_height,
            SWP_NOZORDER | SWP_NOACTIVATE
        );
        ::SetWindowPos(
            GetDlgItem(IDC_PM_BACKUP),
            nullptr,
            margin,
            bottom_button_y,
            backup_button_width,
            button_height,
            SWP_NOZORDER | SWP_NOACTIVATE
        );
        ::SetWindowPos(
            GetDlgItem(IDC_PM_RESTORE),
            nullptr,
            margin + backup_button_width + button_gap,
            bottom_button_y,
            restore_button_width,
            button_height,
            SWP_NOZORDER | SWP_NOACTIVATE
        );

        ::SetWindowPos(
            GetDlgItem(IDOK),
            nullptr,
            apply_x,
            bottom_button_y,
            button_width,
            button_height,
            SWP_NOZORDER | SWP_NOACTIVATE
        );
        ::SetWindowPos(
            GetDlgItem(IDCANCEL),
            nullptr,
            close_x,
            bottom_button_y,
            button_width,
            button_height,
            SWP_NOZORDER | SWP_NOACTIVATE
        );
    }

    std::vector<user_preset> presets_;
    sonic_refiner::settings current_settings_;
    ui_language language_ = ui_language::english;
    CEdit search_edit_;
    CListBox preset_list_;
    CEdit preview_edit_;
    std::vector<std::size_t> visible_indices_;
    int initial_selected_preset_index_ = -1;
    std::function<void(const sonic_refiner::settings&)> apply_callback_;
    std::function<void(
        const std::vector<user_preset>&,
        int
    )> presets_changed_callback_;
    std::function<void(int)> session_selection_callback_;
    int split_ratio_basis_points_ =
        default_split_ratio_basis_points_;
    bool splitter_drag_active_ = false;
    bool suppress_search_change_ = false;
    fb2k::CDarkModeHooks dark_mode_;
};

class sonic_refiner_dialog final :
    public CDialogImpl<sonic_refiner_dialog> {
public:
    sonic_refiner_dialog(
        const dsp_preset& initial_preset,
        dsp_preset_edit_callback& callback,
        bool modeless = false,
        HWND* tracked_window = nullptr
    )
        : initial_preset_(initial_preset),
          callback_(callback),
          settings_(sonic_refiner::parse_preset(initial_preset)),
          modeless_(modeless),
          tracked_window_(tracked_window) {
    }

    void OnFinalMessage(HWND window) override {
        if (tracked_window_ != nullptr &&
            *tracked_window_ == window) {
            *tracked_window_ = nullptr;
        }

        if (modeless_) {
            delete this;
        }
    }

    enum { IDD = IDD_SONIC_REFINER };

    BEGIN_MSG_MAP_EX(sonic_refiner_dialog)
        MSG_WM_INITDIALOG(on_init_dialog)
        MSG_WM_HSCROLL(on_hscroll)
        COMMAND_HANDLER_EX(
            IDC_LANGUAGE_COMBO,
            CBN_SELCHANGE,
            on_language_changed
        )
        COMMAND_HANDLER_EX(
            IDC_ENABLE,
            BN_CLICKED,
            on_enable_changed
        )
        COMMAND_HANDLER_EX(
            IDC_AUTO_HEADROOM,
            BN_CLICKED,
            on_auto_headroom_changed
        )
        COMMAND_HANDLER_EX(
            IDC_LEVEL_MATCH,
            BN_CLICKED,
            on_level_match_changed
        )
        COMMAND_HANDLER_EX(
            IDC_ADAPTIVE_TONE_BALANCE,
            BN_CLICKED,
            on_adaptive_tone_balance_changed
        )
        COMMAND_HANDLER_EX(
            IDC_HELP_BUTTON,
            BN_CLICKED,
            on_help
        )
        COMMAND_HANDLER_EX(
            IDC_GLOSSARY_BUTTON,
            BN_CLICKED,
            on_glossary
        )
        COMMAND_HANDLER_EX(
            IDC_NOTICE_BUTTON,
            BN_CLICKED,
            on_notice
        )
        COMMAND_HANDLER_EX(
            IDC_LICENSE_BUTTON,
            BN_CLICKED,
            on_license
        )
        COMMAND_HANDLER_EX(
            IDC_BUILTIN_PRESET_LOAD,
            BN_CLICKED,
            on_builtin_preset_load
        )
        COMMAND_HANDLER_EX(
            IDC_BUILTIN_PRESET_COMBO,
            CBN_SELCHANGE,
            on_builtin_preset_selection_changed
        )
        COMMAND_HANDLER_EX(
            IDC_PRESET_SAVE,
            BN_CLICKED,
            on_preset_save
        )
        COMMAND_HANDLER_EX(
            IDC_PRESET_LOAD,
            BN_CLICKED,
            on_preset_load
        )
        COMMAND_HANDLER_EX(
            IDC_PRESET_RENAME,
            BN_CLICKED,
            on_preset_rename
        )
        COMMAND_HANDLER_EX(
            IDC_PRESET_MOVE_UP,
            BN_CLICKED,
            on_preset_move_up
        )
        COMMAND_HANDLER_EX(
            IDC_PRESET_MOVE_DOWN,
            BN_CLICKED,
            on_preset_move_down
        )
        COMMAND_HANDLER_EX(
            IDC_PRESET_DELETE,
            BN_CLICKED,
            on_preset_delete
        )
        COMMAND_HANDLER_EX(
            IDC_PRESET_MANAGER,
            BN_CLICKED,
            on_preset_manager
        )
        COMMAND_HANDLER_EX(
            IDC_PRESET_COMBO,
            CBN_SELCHANGE,
            on_preset_selection_changed
        )
        COMMAND_HANDLER_EX(
            IDC_AB_STORE_A,
            BN_CLICKED,
            on_ab_store_a
        )
        COMMAND_HANDLER_EX(
            IDC_AB_LISTEN_A,
            BN_CLICKED,
            on_ab_listen_a
        )
        COMMAND_HANDLER_EX(
            IDC_AB_STORE_B,
            BN_CLICKED,
            on_ab_store_b
        )
        COMMAND_HANDLER_EX(
            IDC_AB_LISTEN_B,
            BN_CLICKED,
            on_ab_listen_b
        )
        COMMAND_HANDLER_EX(
            IDC_AB_END,
            BN_CLICKED,
            on_ab_end
        )
        COMMAND_HANDLER_EX(IDOK, BN_CLICKED, on_button)
        COMMAND_HANDLER_EX(IDCANCEL, BN_CLICKED, on_button)
        MSG_WM_TIMER(on_timer)
        MSG_WM_DESTROY(on_destroy)
        MSG_WM_CLOSE(on_close)
        MESSAGE_HANDLER(
            wm_sonic_refiner_direct_chain_invalidated,
            on_direct_chain_invalidated
        )
    END_MSG_MAP()

private:
    BOOL on_init_dialog(CWindow, LPARAM) {
        if (tracked_window_ != nullptr) {
            *tracked_window_ = m_hWnd;
        }

        dark_mode_.AddDialogWithControls(m_hWnd);

        depth_slider_ = GetDlgItem(IDC_DEPTH_SLIDER);
        clarity_slider_ = GetDlgItem(IDC_CLARITY_SLIDER);
        width_slider_ = GetDlgItem(IDC_WIDTH_SLIDER);
        ambience_slider_ = GetDlgItem(IDC_AMBIENCE_SLIDER);
        reverb_slider_ = GetDlgItem(IDC_REVERB_SLIDER);
        crossfeed_slider_ = GetDlgItem(IDC_CROSSFEED_SLIDER);
        master_strength_slider_ =
            GetDlgItem(IDC_MASTER_STRENGTH_SLIDER);
        output_gain_slider_ =
            GetDlgItem(IDC_OUTPUT_GAIN_SLIDER);
        adaptive_bass_boost_slider_ =
            GetDlgItem(IDC_ADAPTIVE_BASS_BOOST_SLIDER);
        adaptive_treble_boost_slider_ =
            GetDlgItem(IDC_ADAPTIVE_TREBLE_BOOST_SLIDER);
        enable_checkbox_ = GetDlgItem(IDC_ENABLE);
        auto_headroom_checkbox_ =
            GetDlgItem(IDC_AUTO_HEADROOM);
        level_match_checkbox_ =
            GetDlgItem(IDC_LEVEL_MATCH);
        adaptive_tone_balance_checkbox_ =
            GetDlgItem(IDC_ADAPTIVE_TONE_BALANCE);
        built_in_preset_combo_ =
            GetDlgItem(IDC_BUILTIN_PRESET_COMBO);
        ::SendMessageW(
            built_in_preset_combo_,
            CB_SETDROPPEDWIDTH,
            340,
            0
        );
        preset_combo_ = GetDlgItem(IDC_PRESET_COMBO);
        language_combo_ = GetDlgItem(IDC_LANGUAGE_COMBO);
        language_mode_ = load_ui_language_mode();
        language_ = resolve_ui_language(language_mode_);
        comparison_state_ = comparison_state::none;
        comparison_start_valid_ = false;

        configure_slider(
            depth_slider_,
            static_cast<int>(std::lround(settings_.depth))
        );
        configure_slider(
            clarity_slider_,
            static_cast<int>(std::lround(settings_.clarity))
        );
        configure_slider(
            width_slider_,
            static_cast<int>(std::lround(settings_.width))
        );
        configure_slider(
            ambience_slider_,
            static_cast<int>(std::lround(settings_.ambience))
        );
        configure_slider(
            reverb_slider_,
            static_cast<int>(std::lround(settings_.reverb))
        );
        configure_slider(
            crossfeed_slider_,
            static_cast<int>(std::lround(settings_.crossfeed))
        );
        configure_slider(
            master_strength_slider_,
            static_cast<int>(
                std::lround(settings_.master_strength)
            )
        );
        configure_output_gain_slider(
            output_gain_slider_,
            settings_.output_gain_db
        );
        configure_adaptive_boost_slider(
            adaptive_bass_boost_slider_,
            g_adaptive_bass_boost_tenths_db.load(
                std::memory_order_relaxed
            )
        );
        configure_adaptive_boost_slider(
            adaptive_treble_boost_slider_,
            g_adaptive_treble_boost_tenths_db.load(
                std::memory_order_relaxed
            )
        );

        apply_settings_to_controls();

        user_presets_ = load_user_presets();
        refresh_preset_combo(
            user_presets_.empty() ? -1 : 0
        );

        refresh_builtin_preset_combo(
            find_matching_builtin_preset_index(settings_)
        );

        apply_language();
        refresh_labels();
        SetTimer(1, 250);
        return TRUE;
    }

    static void configure_slider(
        CTrackBarCtrl& slider,
        int position
    ) {
        slider.SetRange(0, 100);
        slider.SetTicFreq(10);
        slider.SetPos(position);
    }

    static int output_gain_to_slider_position(
        float output_gain_db
    ) noexcept {
        const double safe_gain = std::clamp(
            static_cast<double>(output_gain_db),
            output_gain_minimum_db,
            output_gain_maximum_db
        );

        return static_cast<int>(std::lround(
            (safe_gain - output_gain_minimum_db) /
            output_gain_step_db
        ));
    }

    static float slider_position_to_output_gain(
        int position
    ) noexcept {
        const int maximum_position = static_cast<int>(
            std::lround(
                (output_gain_maximum_db -
                 output_gain_minimum_db) /
                output_gain_step_db
            )
        );
        const int safe_position = std::clamp(
            position,
            0,
            maximum_position
        );

        return static_cast<float>(
            output_gain_minimum_db +
            (static_cast<double>(safe_position) *
             output_gain_step_db)
        );
    }

    static void configure_output_gain_slider(
        CTrackBarCtrl& slider,
        float output_gain_db
    ) {
        const int maximum_position = static_cast<int>(
            std::lround(
                (output_gain_maximum_db -
                 output_gain_minimum_db) /
                output_gain_step_db
            )
        );

        slider.SetRange(0, maximum_position);
        slider.SetTicFreq(2);
        slider.SetPos(
            output_gain_to_slider_position(output_gain_db)
        );
    }

    static void configure_adaptive_boost_slider(
        CTrackBarCtrl& slider,
        int tenths_db
    ) {
        slider.SetRange(
            0,
            adaptive_boost_maximum_tenths_db
        );
        slider.SetTicFreq(10);
        slider.SetLineSize(1);
        slider.SetPageSize(10);
        slider.SetPos(std::clamp(
            tenths_db,
            0,
            adaptive_boost_maximum_tenths_db
        ));
    }

    void refresh_language_combo_items() {
        language_combo_.ResetContent();

        ::SendMessageW(
            language_combo_,
            CB_ADDSTRING,
            0,
            reinterpret_cast<LPARAM>(
                localized(
                    language_,
                    L"自動（Windows）",
                    L"Automatic (Windows)"
                )
            )
        );
        ::SendMessageW(
            language_combo_,
            CB_ADDSTRING,
            0,
            reinterpret_cast<LPARAM>(
                localized(language_, L"日本語", L"Japanese")
            )
        );
        ::SendMessageW(
            language_combo_,
            CB_ADDSTRING,
            0,
            reinterpret_cast<LPARAM>(L"English")
        );

        language_combo_.SetCurSel(
            static_cast<int>(language_mode_)
        );
    }

    void apply_language() {
        const int selected_builtin =
            selected_builtin_preset_index();

        refresh_language_combo_items();

        ::SetWindowTextW(
            m_hWnd,
            L"Sonic Refiner - 1.7.2"
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_ENABLE,
            localized(
                language_,
                L"Sonic Refiner を有効にする",
                L"Enable Sonic Refiner"
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_LANGUAGE_LABEL,
            localized(language_, L"表示言語：", L"Display language:")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_HELP_BUTTON,
            localized(language_, L"ヘルプ", L"Help")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_GLOSSARY_BUTTON,
            localized(language_, L"用語集", L"Glossary")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_NOTICE_BUTTON,
            localized(language_, L"注意事項", L"Important Notes")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_LICENSE_BUTTON,
            localized(language_, L"ライセンス", L"License")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_GROUP_TONE,
            localized(language_, L"音色・音場補正", L"Tone & Soundstage")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_DEPTH_LABEL,
            localized(language_, L"音の厚み (Depth)", L"Depth")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_DEPTH_DESCRIPTION,
            localized(
                language_,
                L"通常は120 Hz付近を補正。適応型ではBass帯の自動補正上限です。",
                L"Normally adjusts around 120 Hz; in adaptive mode this sets the Auto Low limit."
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_CLARITY_LABEL,
            localized(language_, L"明瞭感 (Clarity)", L"Clarity")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_CLARITY_DESCRIPTION,
            localized(
                language_,
                L"3.5 kHz付近から最大約+15.0 dBまで輪郭を強調します。",
                L"Enhances definition above approximately 3.5 kHz, up to +15.0 dB."
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_WIDTH_LABEL,
            localized(language_, L"音場の広がり (Width)", L"Width")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_WIDTH_DESCRIPTION,
            localized(
                language_,
                L"約180 Hz以下を保護し、Side最大600%まで広げます。",
                L"Protects below approximately 180 Hz and expands Side up to 600%."
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_AMBIENCE_LABEL,
            localized(
                language_,
                L"空間・奥行き感 (Ambience)",
                L"Ambience"
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_AMBIENCE_DESCRIPTION,
            localized(
                language_,
                L"11 ms・19 msの初期反射を最大Mix 85%まで加えます。",
                L"Adds 11 ms and 19 ms early reflections, up to 85% Mix."
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_REVERB_LABEL,
            localized(
                language_,
                L"残響・余韻 (Reverb)",
                L"Reverb"
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_REVERB_DESCRIPTION,
            localized(
                language_,
                L"自然に減衰する後期残響。曲末のカットアウトでも余韻を残します。",
                L"Adds a decaying late-reverb tail, including after abrupt track endings."
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_ADAPTIVE_TONE_BALANCE,
            localized(
                language_,
                L"適応型音色補正",
                L"Adaptive Tone Balance"
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_ADAPTIVE_BOOST_GROUP,
            localized(
                language_,
                L"適応型ブースト量（共通設定）",
                L"Adaptive Boost Amount (Global)"
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_ADAPTIVE_BASS_BOOST_LABEL,
            localized(language_, L"低域 (Bass)", L"Bass")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_ADAPTIVE_TREBLE_BOOST_LABEL,
            localized(language_, L"高域 (Treble)", L"Treble")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_ADAPTIVE_BOOST_DESCRIPTION,
            localized(
                language_,
                L"専用プリセットで対応する帯域のみ追加：0.0～+6.0 dB / 合計上限+15.0 dB",
                L"Each amount is added only by its matching Adaptive Boost preset: 0.0 to +6.0 dB / +15.0 dB max"
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_GROUP_BUILTIN,
            localized(language_, L"内蔵プリセット", L"Built-in Presets")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_BUILTIN_PRESET_LOAD,
            localized(language_, L"呼出", L"Load")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_BUILTIN_DESCRIPTION,
            localized(
                language_,
                L"固定プリセット。調整後は任意プリセットへ保存できます。",
                L"Fixed presets. Adjust and save as a user preset."
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_GROUP_USER,
            localized(
                language_,
                L"任意プリセット（最大20件）",
                L"User Presets (Max. 20)"
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_PRESET_SAVE,
            localized(language_, L"保存...", L"Save...")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_PRESET_LOAD,
            localized(language_, L"呼出", L"Load")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_PRESET_RENAME,
            localized(language_, L"名前変更...", L"Rename...")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_PRESET_DELETE,
            localized(language_, L"削除", L"Delete")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_PRESET_MANAGER,
            localized(
                language_,
                L"プリセット管理...",
                L"Preset Manager..."
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_GROUP_AB,
            localized(language_, L"A/B比較", L"A/B Comparison")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_AB_STORE_A,
            localized(language_, L"Aへ保存", L"Store A")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_AB_LISTEN_A,
            localized(language_, L"Aを試聴", L"Listen A")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_AB_STORE_B,
            localized(language_, L"Bへ保存", L"Store B")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_AB_LISTEN_B,
            localized(language_, L"Bを試聴", L"Listen B")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_AB_END,
            localized(language_, L"比較終了", L"End Comparison")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_CROSSFEED_GROUP,
            localized(language_, L"ヘッドホン定位", L"Headphone Imaging")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_CROSSFEED_LABEL,
            localized(language_, L"ヘッドホン定位 (Crossfeed)",
                      L"Headphone Imaging (Crossfeed)")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_CROSSFEED_DESCRIPTION,
            localized(language_, L"左右の分離を自然に和らげます。",
                      L"Softens hard-panned headphone imaging.")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_GROUP_MASTER,
            localized(
                language_,
                L"全体効果・出力・保護",
                L"Master, Output & Protection"
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_MASTER_STRENGTH_LABEL,
            localized(
                language_,
                L"全体効果量 (Master Strength)",
                L"Master Strength"
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_OUTPUT_GAIN_LABEL,
            localized(
                language_,
                L"出力ゲイン (Output Gain)",
                L"Output Gain"
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_AUTO_HEADROOM,
            localized(
                language_,
                L"自動ヘッドルーム保護（約-0.2 dBFS）",
                L"Auto Headroom Protection (approx. -0.2 dBFS)"
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_LEVEL_MATCH,
            localized(
                language_,
                L"レベルマッチ・バイパス（平均音量差を補正）",
                L"Level-Matched Bypass (average level compensation)"
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_EXTREME_NOTICE,
            localized(
                language_,
                L"80%以上は強い演出用：定位・残響の変化に注意",
                L"80% and above is for extreme effects: check imaging and ambience."
            )
        );
        ::SetDlgItemTextW(m_hWnd, IDOK, L"OK");
        ::SetDlgItemTextW(
            m_hWnd,
            IDCANCEL,
            localized(language_, L"キャンセル", L"Cancel")
        );

        refresh_builtin_preset_combo(selected_builtin);
        refresh_ab_controls();
    }

    void apply_settings_to_controls() {
        depth_slider_.SetPos(
            static_cast<int>(std::lround(settings_.depth))
        );
        clarity_slider_.SetPos(
            static_cast<int>(std::lround(settings_.clarity))
        );
        width_slider_.SetPos(
            static_cast<int>(std::lround(settings_.width))
        );
        ambience_slider_.SetPos(
            static_cast<int>(std::lround(settings_.ambience))
        );
        reverb_slider_.SetPos(
            static_cast<int>(std::lround(settings_.reverb))
        );
        crossfeed_slider_.SetPos(
            static_cast<int>(std::lround(settings_.crossfeed))
        );
        master_strength_slider_.SetPos(
            static_cast<int>(
                std::lround(settings_.master_strength)
            )
        );
        output_gain_slider_.SetPos(
            output_gain_to_slider_position(
                settings_.output_gain_db
            )
        );

        enable_checkbox_.SetCheck(
            settings_.enabled ? BST_CHECKED : BST_UNCHECKED
        );
        auto_headroom_checkbox_.SetCheck(
            settings_.auto_headroom
                ? BST_CHECKED
                : BST_UNCHECKED
        );
        level_match_checkbox_.SetCheck(
            settings_.level_matched_bypass
                ? BST_CHECKED
                : BST_UNCHECKED
        );
        adaptive_tone_balance_checkbox_.SetCheck(
            settings_.adaptive_tone_balance
                ? BST_CHECKED
                : BST_UNCHECKED
        );
    }

    int selected_builtin_preset_index() const noexcept {
        const int selected = built_in_preset_combo_.GetCurSel();

        if (selected < 0 ||
            static_cast<t_size>(selected) >=
                built_in_preset_count) {
            return -1;
        }

        return selected;
    }

    void refresh_builtin_preset_combo(
        int selected_index
    ) {
        built_in_preset_combo_.ResetContent();

        for (t_size index = 0;
             index < built_in_preset_count;
             ++index) {
            const built_in_preset& preset =
                g_built_in_presets[index];
            const wchar_t* category = preset.value.adaptive_tone_balance
                ? localized(
                    language_,
                    L"[適応型] ",
                    L"[ADAPTIVE] "
                )
                : localized(
                    language_,
                    L"[通常] ",
                    L"[NORMAL] "
                );
            const std::wstring display_name =
                std::wstring(category) +
                built_in_preset_name(preset, language_);

            ::SendMessageW(
                built_in_preset_combo_,
                CB_ADDSTRING,
                0,
                reinterpret_cast<LPARAM>(display_name.c_str())
            );
        }

        if (selected_index < 0 ||
            static_cast<t_size>(selected_index) >=
                built_in_preset_count) {
            ::SendMessageW(
                built_in_preset_combo_,
                CB_ADDSTRING,
                0,
                reinterpret_cast<LPARAM>(
                    localized(
                        language_,
                        L"カスタム",
                        L"Custom"
                    )
                )
            );
            selected_index = static_cast<int>(
                built_in_preset_count
            );
        }

        built_in_preset_combo_.SetCurSel(selected_index);
        refresh_builtin_preset_button();
    }

    void sync_builtin_preset_selection_to_settings() {
        refresh_builtin_preset_combo(
            find_matching_builtin_preset_index(settings_)
        );
    }

    void refresh_builtin_preset_button() {
        const BOOL selected =
            selected_builtin_preset_index() >= 0
                ? TRUE
                : FALSE;

        GetDlgItem(IDC_BUILTIN_PRESET_LOAD)
            .EnableWindow(selected);
    }

    int selected_preset_index() const noexcept {
        const int selected = preset_combo_.GetCurSel();

        if (selected < 0 ||
            static_cast<std::size_t>(selected) >=
                user_presets_.size()) {
            return -1;
        }

        return selected;
    }

    void refresh_preset_combo(int selected_index) {
        preset_combo_.ResetContent();

        for (const auto& preset : user_presets_) {
            const std::wstring name =
                preset_name_to_wide(preset.name.get_ptr());

            ::SendMessageW(
                preset_combo_,
                CB_ADDSTRING,
                0,
                reinterpret_cast<LPARAM>(name.c_str())
            );
        }

        if (selected_index >= 0 &&
            static_cast<std::size_t>(selected_index) <
                user_presets_.size()) {
            preset_combo_.SetCurSel(selected_index);
        } else {
            preset_combo_.SetCurSel(-1);
        }

        refresh_preset_buttons();
    }

    void refresh_preset_buttons() {
        const int selected_index = selected_preset_index();
        const BOOL selected = selected_index >= 0 ? TRUE : FALSE;
        const BOOL can_move_up = selected_index > 0 ? TRUE : FALSE;
        const BOOL can_move_down =
            selected_index >= 0 &&
            static_cast<std::size_t>(selected_index + 1) <
                user_presets_.size()
                ? TRUE
                : FALSE;

        GetDlgItem(IDC_PRESET_LOAD).EnableWindow(selected);
        GetDlgItem(IDC_PRESET_RENAME).EnableWindow(selected);
        GetDlgItem(IDC_PRESET_DELETE).EnableWindow(selected);
        GetDlgItem(IDC_PRESET_MOVE_UP).EnableWindow(can_move_up);
        GetDlgItem(IDC_PRESET_MOVE_DOWN).EnableWindow(can_move_down);
    }

    enum class comparison_state {
        none,
        slot_a,
        slot_b
    };

    void begin_comparison_if_needed() {
        if (comparison_state_ != comparison_state::none) {
            return;
        }

        comparison_start_settings_ = settings_;
        comparison_start_valid_ = true;
    }

    void store_ab_slot(ab_comparison_slot& slot) {
        slot.value = capture_ab_comparison_value(settings_);
        slot.has_value = true;
        refresh_ab_controls();
    }

    void listen_ab_slot(
        const ab_comparison_slot& slot,
        comparison_state state
    ) {
        if (!slot.has_value) {
            return;
        }

        begin_comparison_if_needed();
        apply_ab_comparison_value(slot.value, settings_);
        comparison_state_ = state;
        apply_settings_to_controls();
        sync_builtin_preset_selection_to_settings();
        notify_changed();
        refresh_labels();
    }

    void on_ab_store_a(UINT, int, CWindow) {
        store_ab_slot(g_ab_slot_a);
    }

    void on_ab_listen_a(UINT, int, CWindow) {
        listen_ab_slot(g_ab_slot_a, comparison_state::slot_a);
    }

    void on_ab_store_b(UINT, int, CWindow) {
        store_ab_slot(g_ab_slot_b);
    }

    void on_ab_listen_b(UINT, int, CWindow) {
        listen_ab_slot(g_ab_slot_b, comparison_state::slot_b);
    }

    void on_ab_end(UINT, int, CWindow) {
        if (comparison_state_ == comparison_state::none ||
            !comparison_start_valid_) {
            return;
        }

        settings_ = comparison_start_settings_;
        comparison_state_ = comparison_state::none;
        comparison_start_valid_ = false;
        apply_settings_to_controls();
        sync_builtin_preset_selection_to_settings();
        notify_changed();
        refresh_labels();
    }

    void refresh_ab_controls() {
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_AB_STATUS_A,
            g_ab_slot_a.has_value
                ? localized(language_, L"保存済み", L"Saved")
                : localized(language_, L"未保存", L"Empty")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_AB_STATUS_B,
            g_ab_slot_b.has_value
                ? localized(language_, L"保存済み", L"Saved")
                : localized(language_, L"未保存", L"Empty")
        );

        const wchar_t* current = localized(
            language_,
            L"現在：比較なし",
            L"Current: None"
        );

        if (comparison_state_ == comparison_state::slot_a) {
            current = localized(language_, L"現在：A", L"Current: A");
        } else if (comparison_state_ == comparison_state::slot_b) {
            current = localized(language_, L"現在：B", L"Current: B");
        }

        ::SetDlgItemTextW(m_hWnd, IDC_AB_CURRENT, current);
        ::CheckDlgButton(
            m_hWnd,
            IDC_AB_LISTEN_A,
            comparison_state_ == comparison_state::slot_a
                ? BST_CHECKED
                : BST_UNCHECKED
        );
        ::CheckDlgButton(
            m_hWnd,
            IDC_AB_LISTEN_B,
            comparison_state_ == comparison_state::slot_b
                ? BST_CHECKED
                : BST_UNCHECKED
        );
        ::CheckDlgButton(
            m_hWnd,
            IDC_AB_END,
            BST_UNCHECKED
        );

        GetDlgItem(IDC_AB_LISTEN_A).EnableWindow(
            g_ab_slot_a.has_value ? TRUE : FALSE
        );
        GetDlgItem(IDC_AB_LISTEN_B).EnableWindow(
            g_ab_slot_b.has_value ? TRUE : FALSE
        );
        GetDlgItem(IDC_AB_END).EnableWindow(
            comparison_state_ != comparison_state::none
                ? TRUE
                : FALSE
        );

        const bool adaptive_slot_present =
            (g_ab_slot_a.has_value &&
             g_ab_slot_a.value.adaptive_tone_balance) ||
            (g_ab_slot_b.has_value &&
             g_ab_slot_b.value.adaptive_tone_balance);

        g_adaptive_ab_analysis_requested.store(
            comparison_state_ != comparison_state::none &&
                adaptive_slot_present,
            std::memory_order_relaxed
        );
    }

    void on_language_changed(UINT, int, CWindow) {
        const int selected = language_combo_.GetCurSel();

        if (selected < 0 || selected > 2) {
            return;
        }

        const ui_language_mode selected_mode =
            static_cast<ui_language_mode>(selected);

        if (selected_mode == language_mode_) {
            return;
        }

        language_mode_ = selected_mode;
        save_ui_language_mode(language_mode_);
        language_ = resolve_ui_language(language_mode_);
        apply_language();
        refresh_labels();
    }

    void on_hscroll(UINT, UINT, CScrollBar scroll_bar) {
        const HWND scroll_window = scroll_bar;
        const int scroll_control_id = scroll_window != nullptr
            ? ::GetDlgCtrlID(scroll_window)
            : 0;

        if (scroll_control_id == IDC_ADAPTIVE_BASS_BOOST_SLIDER ||
            scroll_control_id == IDC_ADAPTIVE_TREBLE_BOOST_SLIDER) {
            save_adaptive_boost_amounts(
                adaptive_bass_boost_slider_.GetPos(),
                adaptive_treble_boost_slider_.GetPos()
            );
            refresh_labels();
            return;
        }

        settings_.depth =
            static_cast<float>(depth_slider_.GetPos());
        settings_.clarity =
            static_cast<float>(clarity_slider_.GetPos());
        settings_.width =
            static_cast<float>(width_slider_.GetPos());
        settings_.ambience =
            static_cast<float>(ambience_slider_.GetPos());
        settings_.reverb =
            static_cast<float>(reverb_slider_.GetPos());
        settings_.crossfeed =
            static_cast<float>(crossfeed_slider_.GetPos());
        settings_.master_strength =
            static_cast<float>(
                master_strength_slider_.GetPos()
            );
        settings_.output_gain_db =
            slider_position_to_output_gain(
                output_gain_slider_.GetPos()
            );

        sync_builtin_preset_selection_to_settings();
        notify_changed();
        refresh_labels();
    }

    void on_enable_changed(UINT, int, CWindow) {
        settings_.enabled =
            enable_checkbox_.GetCheck() == BST_CHECKED;
        sync_builtin_preset_selection_to_settings();
        notify_changed();
        refresh_labels();
    }

    void on_auto_headroom_changed(UINT, int, CWindow) {
        settings_.auto_headroom =
            auto_headroom_checkbox_.GetCheck() ==
                BST_CHECKED;
        sync_builtin_preset_selection_to_settings();
        notify_changed();
        refresh_labels();
    }

    void on_level_match_changed(UINT, int, CWindow) {
        settings_.level_matched_bypass =
            level_match_checkbox_.GetCheck() ==
                BST_CHECKED;
        sync_builtin_preset_selection_to_settings();
        notify_changed();
        refresh_labels();
    }

    void on_adaptive_tone_balance_changed(
        UINT,
        int,
        CWindow
    ) {
        settings_.adaptive_tone_balance =
            adaptive_tone_balance_checkbox_.GetCheck() ==
                BST_CHECKED;
        sync_builtin_preset_selection_to_settings();
        notify_changed();
        refresh_labels();
    }

    void show_information(
        const wchar_t* title,
        const wchar_t* text
    ) {
        sonic_refiner_information_dialog dialog(
            title,
            text,
            language_
        );
        dialog.DoModal(m_hWnd);
    }

    void on_help(UINT, int, CWindow) {
        show_information(
            localized(
                language_,
                L"Sonic Refiner ヘルプ",
                L"Sonic Refiner Help"
            ),
            localized(
                language_,
                sonic_refiner_help_text_japanese,
                sonic_refiner_help_text_english
            )
        );
    }

    void on_glossary(UINT, int, CWindow) {
        show_information(
            localized(
                language_,
                L"Sonic Refiner 用語集",
                L"Sonic Refiner Glossary"
            ),
            localized(
                language_,
                sonic_refiner_glossary_text_japanese,
                sonic_refiner_glossary_text_english
            )
        );
    }

    void on_notice(UINT, int, CWindow) {
        show_information(
            localized(
                language_,
                L"Sonic Refiner 使用上の注意",
                L"Sonic Refiner Important Notes"
            ),
            localized(
                language_,
                sonic_refiner_notice_text_japanese,
                sonic_refiner_notice_text_english
            )
        );
    }

    void on_license(UINT, int, CWindow) {
        show_information(
            localized(
                language_,
                L"Sonic Refiner ライセンス",
                L"Sonic Refiner License"
            ),
            localized(
                language_,
                sonic_refiner_license_text_japanese,
                sonic_refiner_license_text_english
            )
        );
    }

    void on_builtin_preset_selection_changed(
        UINT,
        int,
        CWindow
    ) {
        refresh_builtin_preset_button();
    }

    void on_builtin_preset_load(UINT, int, CWindow) {
        const int selected =
            selected_builtin_preset_index();

        if (selected < 0) {
            return;
        }

        settings_ = g_built_in_presets[
            static_cast<t_size>(selected)
        ].value;
        settings_ = sonic_refiner::sanitize(settings_);

        apply_settings_to_controls();
        sync_builtin_preset_selection_to_settings();
        notify_changed();
        refresh_labels();
    }

    void on_preset_selection_changed(
        UINT,
        int,
        CWindow
    ) {
        refresh_preset_buttons();
    }

    void on_preset_save(UINT, int, CWindow) {
        const int selected = selected_preset_index();
        const char* initial_name = "";

        if (selected >= 0) {
            initial_name =
                user_presets_[
                    static_cast<std::size_t>(selected)
                ].name.get_ptr();
        }

        preset_name_dialog dialog(initial_name, language_);

        if (dialog.DoModal(m_hWnd) != IDOK) {
            return;
        }

        const pfc::string8 name = dialog.result();
        int existing = find_user_preset(
            user_presets_,
            name.get_ptr()
        );

        if (existing >= 0) {
            const std::wstring wide_name =
                preset_name_to_wide(name.get_ptr());
            const std::wstring message = is_english(language_)
                ? L"Overwrite “" + wide_name +
                    L"” with the current settings?"
                : L"「" + wide_name +
                    L"」を現在の設定で上書きしますか？";

            if (::MessageBoxW(
                    m_hWnd,
                    message.c_str(),
                    L"Sonic Refiner",
                    MB_YESNO |
                    MB_ICONQUESTION |
                    MB_DEFBUTTON2
                ) != IDYES) {
                return;
            }

            user_presets_[
                static_cast<std::size_t>(existing)
            ].value = settings_;
        } else {
            if (user_presets_.size() >=
                maximum_user_presets) {
                ::MessageBoxW(
                    m_hWnd,
                    localized(
                        language_,
                        L"任意プリセットは最大20件まで保存できます。",
                        L"You can save up to 20 user presets."
                    ),
                    L"Sonic Refiner",
                    MB_OK | MB_ICONINFORMATION
                );
                return;
            }

            user_preset preset;
            preset.name = name;
            preset.value = settings_;
            user_presets_.push_back(preset);
            existing = static_cast<int>(
                user_presets_.size() - 1
            );
        }

        save_user_presets(user_presets_);
        refresh_preset_combo(existing);
    }

    void on_preset_load(UINT, int, CWindow) {
        const int selected = selected_preset_index();

        if (selected < 0) {
            return;
        }

        settings_ = user_presets_[
            static_cast<std::size_t>(selected)
        ].value;
        settings_ = sonic_refiner::sanitize(settings_);

        apply_settings_to_controls();
        sync_builtin_preset_selection_to_settings();
        notify_changed();
        refresh_labels();
    }

    void on_preset_rename(UINT, int, CWindow) {
        const int selected = selected_preset_index();

        if (selected < 0) {
            return;
        }

        const std::size_t selected_index =
            static_cast<std::size_t>(selected);
        const char* current_name =
            user_presets_[selected_index].name.get_ptr();

        preset_name_dialog dialog(
            current_name,
            language_,
            true
        );

        if (dialog.DoModal(m_hWnd) != IDOK) {
            return;
        }

        const pfc::string8 name = dialog.result();
        const int existing = find_user_preset(
            user_presets_,
            name.get_ptr()
        );

        if (existing >= 0 && existing != selected) {
            ::MessageBoxW(
                m_hWnd,
                localized(
                    language_,
                    L"同じ名前の任意プリセットが既にあります。",
                    L"A user preset with that name already exists."
                ),
                L"Sonic Refiner",
                MB_OK | MB_ICONINFORMATION
            );
            return;
        }

        if (std::strcmp(current_name, name.get_ptr()) == 0) {
            return;
        }

        user_presets_[selected_index].name = name;
        save_user_presets(user_presets_);
        refresh_preset_combo(selected);
    }

    void move_selected_preset(int direction) {
        const int selected = selected_preset_index();

        if (selected < 0) {
            return;
        }

        const int target = selected + direction;

        if (target < 0 ||
            static_cast<std::size_t>(target) >=
                user_presets_.size()) {
            return;
        }

        std::swap(
            user_presets_[static_cast<std::size_t>(selected)],
            user_presets_[static_cast<std::size_t>(target)]
        );
        save_user_presets(user_presets_);
        refresh_preset_combo(target);
    }

    void on_preset_move_up(UINT, int, CWindow) {
        move_selected_preset(-1);
    }

    void on_preset_move_down(UINT, int, CWindow) {
        move_selected_preset(1);
    }

    void on_preset_delete(UINT, int, CWindow) {
        const int selected = selected_preset_index();

        if (selected < 0) {
            return;
        }

        const std::wstring wide_name = preset_name_to_wide(
            user_presets_[
                static_cast<std::size_t>(selected)
            ].name.get_ptr()
        );
        const std::wstring message = is_english(language_)
            ? L"Delete the user preset “" + wide_name + L"”?"
            : L"「" + wide_name + L"」を削除しますか？";

        if (::MessageBoxW(
                m_hWnd,
                message.c_str(),
                L"Sonic Refiner",
                MB_YESNO |
                MB_ICONWARNING |
                MB_DEFBUTTON2
            ) != IDYES) {
            return;
        }

        user_presets_.erase(
            user_presets_.begin() + selected
        );
        save_user_presets(user_presets_);

        int next_selection = selected;

        if (next_selection >=
            static_cast<int>(user_presets_.size())) {
            next_selection =
                static_cast<int>(user_presets_.size()) - 1;
        }

        refresh_preset_combo(next_selection);
    }

    int preset_manager_initial_selection() const noexcept {
        if (!preset_manager_session_selection_valid_) {
            return -1;
        }

        const int by_name = find_user_preset(
            user_presets_,
            preset_manager_session_selected_name_.get_ptr()
        );
        if (by_name >= 0) {
            return by_name;
        }

        if (
            preset_manager_session_selected_index_ >= 0 &&
            static_cast<std::size_t>(
                preset_manager_session_selected_index_
            ) < user_presets_.size()
        ) {
            return preset_manager_session_selected_index_;
        }

        return -1;
    }

    void remember_preset_manager_selection(int selected_index) {
        if (
            selected_index >= 0 &&
            static_cast<std::size_t>(selected_index) <
                user_presets_.size()
        ) {
            preset_manager_session_selected_name_ =
                user_presets_[
                    static_cast<std::size_t>(selected_index)
                ].name;
            preset_manager_session_selected_index_ =
                selected_index;
            preset_manager_session_selection_valid_ = true;
            return;
        }

        if (user_presets_.empty()) {
            preset_manager_session_selected_name_ = "";
            preset_manager_session_selected_index_ = -1;
            preset_manager_session_selection_valid_ = false;
        }
    }

    void on_preset_manager(UINT, int, CWindow) {
        sonic_refiner_preset_manager_dialog dialog(
            user_presets_,
            settings_,
            language_,
            preset_manager_initial_selection(),
            [this](const sonic_refiner::settings& applied) {
                settings_ = sonic_refiner::sanitize(applied);
                apply_settings_to_controls();
                sync_builtin_preset_selection_to_settings();
                notify_changed();
                refresh_labels();
            },
            [this](
                const std::vector<user_preset>& presets,
                int selected_index
            ) {
                user_presets_ = presets;
                save_user_presets(user_presets_);
                refresh_preset_combo(selected_index);
            },
            [this](int selected_index) {
                remember_preset_manager_selection(
                    selected_index
                );
            }
        );
        dialog.DoModal(m_hWnd);
    }

    void on_preset_export(UINT, int, CWindow) {
        if (user_presets_.empty()) {
            ::MessageBoxW(
                m_hWnd,
                localized(
                    language_,
                    L"書き出す任意プリセットがありません。",
                    L"There are no user presets to export."
                ),
                L"Sonic Refiner",
                MB_OK | MB_ICONINFORMATION
            );
            return;
        }

        std::wstring path;

        if (!choose_preset_export_path(
                m_hWnd,
                language_,
                path
            )) {
            return;
        }

        const std::string backup =
            make_preset_backup(user_presets_);

        if (!write_preset_backup_file(path, backup)) {
            ::MessageBoxW(
                m_hWnd,
                localized(
                    language_,
                    L"プリセットの書き出しに失敗しました。",
                    L"Could not export the preset backup."
                ),
                L"Sonic Refiner",
                MB_OK | MB_ICONERROR
            );
            return;
        }

        std::wstring message;
        const std::size_t count = user_presets_.size();

        if (is_english(language_)) {
            message = L"Exported " + std::to_wstring(count) +
                (count == 1
                    ? L" user preset."
                    : L" user presets.");
        } else {
            message = std::to_wstring(count) +
                L"件の任意プリセットを書き出しました。";
        }

        ::MessageBoxW(
            m_hWnd,
            message.c_str(),
            L"Sonic Refiner",
            MB_OK | MB_ICONINFORMATION
        );
    }

    void on_preset_import(UINT, int, CWindow) {
        std::wstring path;

        if (!choose_preset_import_path(
                m_hWnd,
                language_,
                path
            )) {
            return;
        }

        std::string backup;

        if (!read_preset_backup_file(path, backup)) {
            ::MessageBoxW(
                m_hWnd,
                localized(
                    language_,
                    L"バックアップファイルを読み込めませんでした。",
                    L"Could not read the backup file."
                ),
                L"Sonic Refiner",
                MB_OK | MB_ICONERROR
            );
            return;
        }

        std::vector<user_preset> imported;

        if (!parse_preset_backup(backup, imported)) {
            ::MessageBoxW(
                m_hWnd,
                localized(
                    language_,
                    L"有効なSonic Refinerプリセットバックアップではありません。",
                    L"This is not a valid Sonic Refiner preset backup."
                ),
                L"Sonic Refiner",
                MB_OK | MB_ICONERROR
            );
            return;
        }

        std::wstring confirmation;
        const std::size_t count = imported.size();

        if (is_english(language_)) {
            confirmation =
                L"Replace the current user preset list with " +
                std::to_wstring(count) +
                (count == 1
                    ? L" preset from the backup?\n\n"
                    : L" presets from the backup?\n\n") +
                L"Built-in presets and the current sound settings "
                L"will not be changed.";
        } else {
            confirmation =
                L"現在の任意プリセットを、バックアップ内の" +
                std::to_wstring(count) +
                L"件で置き換えますか？\n\n"
                L"内蔵プリセットと現在の音質設定は変更されません。";
        }

        if (::MessageBoxW(
                m_hWnd,
                confirmation.c_str(),
                L"Sonic Refiner",
                MB_YESNO |
                MB_ICONWARNING |
                MB_DEFBUTTON2
            ) != IDYES) {
            return;
        }

        user_presets_ = imported;
        save_user_presets(user_presets_);
        refresh_preset_combo(
            user_presets_.empty() ? -1 : 0
        );

        std::wstring message;

        if (is_english(language_)) {
            message = L"Imported " + std::to_wstring(count) +
                (count == 1
                    ? L" user preset."
                    : L" user presets.");
        } else {
            message = std::to_wstring(count) +
                L"件の任意プリセットを読み込みました。";
        }

        ::MessageBoxW(
            m_hWnd,
            message.c_str(),
            L"Sonic Refiner",
            MB_OK | MB_ICONINFORMATION
        );
    }

    void on_timer(UINT_PTR timer_id) {
        if (timer_id == 1) {
            refresh_adaptive_runtime_status();
        }
    }

    void on_destroy() {
        KillTimer(1);
        g_adaptive_ab_analysis_requested.store(
            false,
            std::memory_order_relaxed
        );
    }

    void on_button(UINT, int id, CWindow) {
        close_settings_dialog(id);
    }

    void on_close() {
        close_settings_dialog(IDCANCEL);
    }

    void close_settings_dialog(int id) {
        if (id == IDCANCEL) {
            callback_.on_preset_changed(initial_preset_);
        }

        if (modeless_) {
            DestroyWindow();
        } else {
            EndDialog(id);
        }
    }

    LRESULT on_direct_chain_invalidated(
        UINT,
        WPARAM,
        LPARAM,
        BOOL&
    ) {
        direct_invalidated_ = true;
        refresh_labels();
        return 0;
    }

    void notify_changed() {
        if (direct_invalidated_) {
            return;
        }
        dsp_preset_impl preset;
        sonic_refiner::make_preset(settings_, preset);
        callback_.on_preset_changed(preset);
    }

    void refresh_adaptive_diagnostic_status() {
        if (direct_invalidated_ ||
            !settings_.enabled ||
            !settings_.adaptive_tone_balance) {
            return;
        }

        const adaptive_diagnostic_snapshot_values diagnostic =
            unpack_adaptive_diagnostic_snapshot(
                g_adaptive_diagnostic_snapshot.load(
                    std::memory_order_acquire
                )
            );

        if (!diagnostic.valid) {
            uSetDlgItemText(
                m_hWnd,
                IDC_STATUS,
                localized_utf8(
                    language_,
                    "診断: 有効な解析データを待っています...",
                    "Diag: Waiting for valid analysis data..."
                )
            );
            return;
        }

        const int low_shortage =
            diagnostic.low_shortage_percent;

        const adaptive_high_stability_snapshot_values
            high_stability =
                unpack_adaptive_high_stability_snapshot(
                    g_adaptive_high_stability_snapshot.load(
                        std::memory_order_acquire
                    )
                );

        if (!high_stability.valid) {
            uSetDlgItemText(
                m_hWnd,
                IDC_STATUS,
                localized_utf8(
                    language_,
                    "診断: H/M安定度解析を待っています...",
                    "Diag: Waiting for H/M stability analysis..."
                )
            );
            return;
        }

        const double high_mid_db = tenths_to_db(
            high_stability.high_mid_tenths_db
        );
        const double high_mad_db = tenths_to_db(
            high_stability.high_mad_tenths_db
        );
        const double high_candidate_db = tenths_to_db(
            high_stability.high_candidate_tenths_db
        );
        const int high_shortage =
            high_stability.high_shortage_percent;
        const bool high_enabled =
            high_stability.enabled;

        const tone_bass_body_comparison_snapshot_values
            comparison =
                unpack_tone_bass_body_comparison_snapshot(
                    g_tone_bass_body_comparison_snapshot.load(
                        std::memory_order_acquire
                    )
                );

        if (!comparison.valid) {
            uSetDlgItemText(
                m_hWnd,
                IDC_STATUS,
                localized_utf8(
                    language_,
                    "診断: Bass/Body 処理前/処理後の比較を待っています...",
                    "Diag: Waiting for pre/post Bass/Body comparison..."
                )
            );
            return;
        }

        const tone_treble_presence_snapshot_values
            treble_presence =
                unpack_tone_treble_presence_snapshot(
                    g_tone_treble_presence_snapshot.load(
                        std::memory_order_acquire
                    )
                );

        if (!treble_presence.valid) {
            uSetDlgItemText(
                m_hWnd,
                IDC_STATUS,
                localized_utf8(
                    language_,
                    "診断: Treble/Presence 解析を待っています...",
                    "Diag: Waiting for Treble/Presence analysis..."
                )
            );
            return;
        }

        const double treble_presence_db =
            tenths_to_db(
                treble_presence.treble_presence_tenths_db
            );
        const double treble_presence_mad_db =
            tenths_to_db(
                treble_presence.treble_presence_mad_tenths_db
            );
        const double presence_mid_db =
            tenths_to_db(
                treble_presence.presence_mid_tenths_db
            );
        const double high_crest_db =
            tenths_to_db(
                treble_presence.high_crest_tenths_db
            );

        const double input_bass_body_db =
            tenths_to_db(
                comparison.input_tenths_db
            );
        const double post_bass_body_db =
            tenths_to_db(
                comparison.post_tenths_db
            );
        const double delta_bass_body_db =
            post_bass_body_db -
            input_bass_body_db;

        pfc::string_formatter text;
        text << localized_utf8(
            language_,
            "診断: B/B ",
            "Diag: B/B "
        );

        if (input_bass_body_db >= 0.0) {
            text << "+";
        }
        text << pfc::format_float(
            input_bass_body_db,
            0,
            1
        );

        text << localized_utf8(
            language_,
            "→",
            "->"
        );

        if (post_bass_body_db >= 0.0) {
            text << "+";
        }
        text << pfc::format_float(
            post_bass_body_db,
            0,
            1
        );

        text << " ";
        text << localized_utf8(
            language_,
            "Δ",
            "d"
        );
        if (delta_bass_body_db >= 0.0) {
            text << "+";
        }
        text
            << pfc::format_float(
                delta_bass_body_db,
                0,
                1
            )
            << " "
            << localized_utf8(
                language_,
                "不",
                "S"
            )
            << low_shortage
            << "%  ";

        if (high_enabled) {
            text << "H/M ";
            if (high_mid_db >= 0.0) {
                text << "+";
            }
            text
                << pfc::format_float(
                    high_mid_db,
                    0,
                    1
                )
                << "±"
                << pfc::format_float(
                    high_mad_db,
                    0,
                    1
                )
                << " HC";
            if (high_candidate_db >= 0.0) {
                text << "+";
            }
            text
                << pfc::format_float(
                    high_candidate_db,
                    0,
                    1
                )
                << " "
                << localized_utf8(
                    language_,
                    "不",
                    "S"
                )
                << high_shortage
                << "%";
        } else {
            text << localized_utf8(
                language_,
                "H/M使用不可",
                "H/M unavailable"
            );
        }

        text << "  ";

        if (treble_presence.enabled) {
            text << "T/P ";
            if (treble_presence_db >= 0.0) {
                text << "+";
            }
            text
                << pfc::format_float(
                    treble_presence_db,
                    0,
                    1
                )
                << "±"
                << pfc::format_float(
                    treble_presence_mad_db,
                    0,
                    1
                )
                << " P/M ";
            if (presence_mid_db >= 0.0) {
                text << "+";
            }
            text
                << pfc::format_float(
                    presence_mid_db,
                    0,
                    1
                )
                << " Cr"
                << pfc::format_float(
                    high_crest_db,
                    0,
                    1
                );
        } else {
            text << localized_utf8(
                language_,
                "T/P・P/M・Crest使用不可",
                "T/P, P/M & Crest unavailable"
            );
        }

        text
            << " n"
            << comparison.history_count;

        uSetDlgItemText(
            m_hWnd,
            IDC_STATUS,
            text
        );
    }

    void refresh_adaptive_runtime_status() {
        if (!settings_.enabled ||
            !settings_.adaptive_tone_balance) {
            ::SetDlgItemTextW(
                m_hWnd,
                IDC_ADAPTIVE_STATUS,
                localized(
                    language_,
                    L"自動補正：オフ",
                    L"Auto: Off"
                )
            );
            return;
        }

        // A track change / seek invalidates the previous track's displayed
        // correction immediately.  Keep the status at "Analyzing" until the
        // new track has accumulated the normal minimum stable history, even if
        // a retained transition gain is still being used internally for audio
        // continuity.
        if (g_adaptive_ui_analysis_pending.load(
                std::memory_order_relaxed)) {
            ::SetDlgItemTextW(
                m_hWnd,
                IDC_ADAPTIVE_STATUS,
                localized(
                    language_,
                    L"自動補正：解析中...",
                    L"Auto: Analyzing..."
                )
            );
            return;
        }

        const adaptive_runtime_state state =
            static_cast<adaptive_runtime_state>(
                g_adaptive_runtime_state.load(
                    std::memory_order_relaxed
                )
            );

        if (state == adaptive_runtime_state::waiting) {
            ::SetDlgItemTextW(
                m_hWnd,
                IDC_ADAPTIVE_STATUS,
                localized(
                    language_,
                    L"自動補正：待機中...",
                    L"Auto: Waiting..."
                )
            );
            return;
        }

        if (state == adaptive_runtime_state::analyzing) {
            ::SetDlgItemTextW(
                m_hWnd,
                IDC_ADAPTIVE_STATUS,
                localized(
                    language_,
                    L"自動補正：解析中...",
                    L"Auto: Analyzing..."
                )
            );
            return;
        }

        if (state != adaptive_runtime_state::active) {
            ::SetDlgItemTextW(
                m_hWnd,
                IDC_ADAPTIVE_STATUS,
                localized(
                    language_,
                    L"自動補正：待機中...",
                    L"Auto: Waiting..."
                )
            );
            return;
        }

        const double depth_db = tenths_to_db(
            g_adaptive_runtime_depth_tenths_db.load(
                std::memory_order_relaxed
            )
        );
        const double clarity_db = tenths_to_db(
            g_adaptive_runtime_clarity_tenths_db.load(
                std::memory_order_relaxed
            )
        );

        pfc::string_formatter text;
        text
            << localized_utf8(
                language_,
                "自動補正：低域 +",
                "Auto: Low +"
            )
            << pfc::format_float(depth_db, 0, 1)
            << " dB / "
            << localized_utf8(
                language_,
                "高域 +",
                "High +"
            )
            << pfc::format_float(clarity_db, 0, 1)
            << " dB";

        uSetDlgItemText(
            m_hWnd,
            IDC_ADAPTIVE_STATUS,
            text
        );
    }

    void refresh_labels() {
        if (settings_.adaptive_tone_balance) {
            ::SetDlgItemTextW(
                m_hWnd,
                IDC_DEPTH_LABEL,
                localized(
                    language_,
                    L"低域自動補正上限 (Depth)",
                    L"Depth (Auto Low Limit)"
                )
            );
            ::SetDlgItemTextW(
                m_hWnd,
                IDC_DEPTH_DESCRIPTION,
                localized(
                    language_,
                    L"Auto Lowの最大補正量。100%でも常時+15 dBではありません。",
                    L"Sets the Auto Low limit; 100% does not mean constant +15 dB."
                )
            );
            ::SetDlgItemTextW(
                m_hWnd,
                IDC_CLARITY_LABEL,
                localized(
                    language_,
                    L"高域自動補正上限 (Clarity)",
                    L"Clarity (Auto High Limit)"
                )
            );
            ::SetDlgItemTextW(
                m_hWnd,
                IDC_CLARITY_DESCRIPTION,
                localized(
                    language_,
                    L"Auto Highの最大補正量。100%でも常時+15 dBではありません。",
                    L"Sets the Auto High limit; 100% does not mean constant +15 dB."
                )
            );
        } else {
            ::SetDlgItemTextW(
                m_hWnd,
                IDC_DEPTH_LABEL,
                localized(language_, L"音の厚み (Depth)", L"Depth")
            );
            ::SetDlgItemTextW(
                m_hWnd,
                IDC_DEPTH_DESCRIPTION,
                localized(
                    language_,
                    L"120 Hz付近を中心に、最大約+15.0 dBまで厚みを加えます。",
                    L"Adds body around 120 Hz, up to approximately +15.0 dB."
                )
            );
            ::SetDlgItemTextW(
                m_hWnd,
                IDC_CLARITY_LABEL,
                localized(language_, L"明瞭感 (Clarity)", L"Clarity")
            );
            ::SetDlgItemTextW(
                m_hWnd,
                IDC_CLARITY_DESCRIPTION,
                localized(
                    language_,
                    L"3.5 kHz付近から最大約+15.0 dBまで輪郭を強調します。",
                    L"Enhances definition above approximately 3.5 kHz, up to +15.0 dB."
                )
            );
        }

        const int depth =
            static_cast<int>(std::lround(settings_.depth));
        const int clarity =
            static_cast<int>(std::lround(settings_.clarity));
        const int width =
            static_cast<int>(std::lround(settings_.width));
        const int ambience =
            static_cast<int>(std::lround(settings_.ambience));
        const int reverb =
            static_cast<int>(std::lround(settings_.reverb));
        const int crossfeed =
            static_cast<int>(std::lround(settings_.crossfeed));
        const int master_strength = static_cast<int>(
            std::lround(settings_.master_strength)
        );
        const int side_percent = static_cast<int>(
            std::lround(
                effective_width_side_gain(
                    settings_.width,
                    settings_.master_strength
                ) * 100.0
            )
        );
        const int wet_percent = static_cast<int>(
            std::lround(
                effective_ambience_wet_mix(
                    settings_.ambience,
                    settings_.master_strength
                ) * 100.0
            )
        );

        pfc::string_formatter depth_text;
        depth_text << depth;

        if (settings_.adaptive_tone_balance) {
            const double adaptive_depth_limit =
                (std::min)(
                    depth_to_gain_db(settings_.depth),
                    adaptive_depth_absolute_maximum_db
                ) *
                master_strength_factor(
                    settings_.master_strength
                );

            depth_text
                << localized_utf8(
                    language_,
                    "%  /  自動上限 +",
                    "%  /  Auto max +"
                )
                << pfc::format_float(
                    adaptive_depth_limit,
                    0,
                    1
                )
                << " dB";
        } else {
            depth_text
                << localized_utf8(
                    language_,
                    "%  /  約 +",
                    "%  /  approx. +"
                )
                << pfc::format_float(
                    effective_depth_gain_db(
                        settings_.depth,
                        settings_.master_strength
                    ),
                    0,
                    1
                )
                << " dB";
        }

        uSetDlgItemText(
            m_hWnd,
            IDC_DEPTH_VALUE,
            depth_text
        );

        pfc::string_formatter clarity_text;
        clarity_text << clarity;

        if (settings_.adaptive_tone_balance) {
            const double adaptive_clarity_limit =
                (std::min)(
                    clarity_to_gain_db(settings_.clarity),
                    adaptive_clarity_absolute_maximum_db
                ) *
                master_strength_factor(
                    settings_.master_strength
                );

            clarity_text
                << localized_utf8(
                    language_,
                    "%  /  自動上限 +",
                    "%  /  Auto max +"
                )
                << pfc::format_float(
                    adaptive_clarity_limit,
                    0,
                    1
                )
                << " dB";
        } else {
            clarity_text
                << localized_utf8(
                    language_,
                    "%  /  約 +",
                    "%  /  approx. +"
                )
                << pfc::format_float(
                    effective_clarity_gain_db(
                        settings_.clarity,
                        settings_.master_strength
                    ),
                    0,
                    1
                )
                << " dB";
        }

        uSetDlgItemText(
            m_hWnd,
            IDC_CLARITY_VALUE,
            clarity_text
        );

        pfc::string_formatter width_text;
        width_text
            << width
            << "%  /  Side "
            << side_percent
            << "%";
        uSetDlgItemText(
            m_hWnd,
            IDC_WIDTH_VALUE,
            width_text
        );

        pfc::string_formatter ambience_text;
        ambience_text
            << ambience
            << "%  /  Mix "
            << wet_percent
            << "%";
        uSetDlgItemText(
            m_hWnd,
            IDC_AMBIENCE_VALUE,
            ambience_text
        );

        pfc::string_formatter reverb_text;
        reverb_text << reverb << "%";
        if (reverb > 0 && settings_.master_strength > 0.0f) {
            reverb_text
                << localized_utf8(language_, "  /  余韻 約 ", "  /  Tail approx. ")
                << pfc::format_float(reverb_decay_seconds(settings_.reverb), 0, 1)
                << " s";
        } else {
            reverb_text << localized_utf8(language_, "  /  オフ", "  /  Off");
        }
        uSetDlgItemText(
            m_hWnd,
            IDC_REVERB_VALUE,
            reverb_text
        );

        pfc::string_formatter crossfeed_text;
        if (crossfeed == 0 || settings_.master_strength <= 0.0f) {
            crossfeed_text << localized_utf8(language_, "オフ", "OFF");
        } else {
            crossfeed_text << crossfeed << "%";
        }
        uSetDlgItemText(m_hWnd, IDC_CROSSFEED_VALUE, crossfeed_text);

        const int bass_boost_tenths_db =
            g_adaptive_bass_boost_tenths_db.load(
                std::memory_order_relaxed
            );
        const int treble_boost_tenths_db =
            g_adaptive_treble_boost_tenths_db.load(
                std::memory_order_relaxed
            );

        pfc::string_formatter bass_boost_text;
        bass_boost_text
            << "+"
            << pfc::format_float(
                static_cast<double>(bass_boost_tenths_db) * 0.1,
                0,
                1
            )
            << " dB";
        uSetDlgItemText(
            m_hWnd,
            IDC_ADAPTIVE_BASS_BOOST_VALUE,
            bass_boost_text
        );

        pfc::string_formatter treble_boost_text;
        treble_boost_text
            << "+"
            << pfc::format_float(
                static_cast<double>(treble_boost_tenths_db) * 0.1,
                0,
                1
            )
            << " dB";
        uSetDlgItemText(
            m_hWnd,
            IDC_ADAPTIVE_TREBLE_BOOST_VALUE,
            treble_boost_text
        );

        pfc::string_formatter master_strength_text;
        master_strength_text
            << master_strength
            << "%";
        uSetDlgItemText(
            m_hWnd,
            IDC_MASTER_STRENGTH_VALUE,
            master_strength_text
        );

        pfc::string_formatter output_gain_text;
        if (settings_.output_gain_db >= 0.0f) {
            output_gain_text << "+";
        }
        output_gain_text
            << pfc::format_float(
                settings_.output_gain_db,
                0,
                1
            )
            << " dB";
        uSetDlgItemText(
            m_hWnd,
            IDC_OUTPUT_GAIN_VALUE,
            output_gain_text
        );

        const BOOL enabled =
            settings_.enabled ? TRUE : FALSE;

        GetDlgItem(IDC_DEPTH_SLIDER).EnableWindow(enabled);
        GetDlgItem(IDC_DEPTH_VALUE).EnableWindow(enabled);
        GetDlgItem(IDC_CLARITY_SLIDER).EnableWindow(enabled);
        GetDlgItem(IDC_CLARITY_VALUE).EnableWindow(enabled);
        GetDlgItem(IDC_WIDTH_SLIDER).EnableWindow(enabled);
        GetDlgItem(IDC_WIDTH_VALUE).EnableWindow(enabled);
        GetDlgItem(IDC_AMBIENCE_SLIDER).EnableWindow(enabled);
        GetDlgItem(IDC_AMBIENCE_VALUE).EnableWindow(enabled);
        GetDlgItem(IDC_REVERB_SLIDER).EnableWindow(enabled);
        GetDlgItem(IDC_REVERB_VALUE).EnableWindow(enabled);
        GetDlgItem(IDC_MASTER_STRENGTH_SLIDER)
            .EnableWindow(enabled);
        GetDlgItem(IDC_MASTER_STRENGTH_VALUE)
            .EnableWindow(enabled);
        GetDlgItem(IDC_OUTPUT_GAIN_SLIDER).EnableWindow(enabled);
        GetDlgItem(IDC_OUTPUT_GAIN_VALUE).EnableWindow(enabled);
        GetDlgItem(IDC_AUTO_HEADROOM).EnableWindow(enabled);
        GetDlgItem(IDC_LEVEL_MATCH).EnableWindow(enabled);
        GetDlgItem(IDC_ADAPTIVE_TONE_BALANCE)
            .EnableWindow(enabled);
        GetDlgItem(IDC_ADAPTIVE_STATUS)
            .EnableWindow(enabled);
        GetDlgItem(IDC_ADAPTIVE_BASS_BOOST_LABEL)
            .EnableWindow(enabled);
        GetDlgItem(IDC_ADAPTIVE_BASS_BOOST_SLIDER)
            .EnableWindow(enabled);
        GetDlgItem(IDC_ADAPTIVE_BASS_BOOST_VALUE)
            .EnableWindow(enabled);
        GetDlgItem(IDC_ADAPTIVE_TREBLE_BOOST_LABEL)
            .EnableWindow(enabled);
        GetDlgItem(IDC_ADAPTIVE_TREBLE_BOOST_SLIDER)
            .EnableWindow(enabled);
        GetDlgItem(IDC_ADAPTIVE_TREBLE_BOOST_VALUE)
            .EnableWindow(enabled);
        GetDlgItem(IDC_ADAPTIVE_BOOST_DESCRIPTION)
            .EnableWindow(enabled);

        refresh_adaptive_runtime_status();

        const char* status_text = localized_utf8(
            language_,
            "処理状態: バイパス",
            "Status: Bypassed"
        );

        if (settings_.enabled) {
            if (settings_.auto_headroom &&
                settings_.level_matched_bypass) {
                status_text = localized_utf8(
                    language_,
                    "処理状態: 有効 / 保護オン / レベル一致オン",
                    "Status: Active / Protection On / Level Match On"
                );
            } else if (settings_.auto_headroom) {
                status_text = localized_utf8(
                    language_,
                    "処理状態: 有効 / 保護オン / レベル一致オフ",
                    "Status: Active / Protection On / Level Match Off"
                );
            } else if (settings_.level_matched_bypass) {
                status_text = localized_utf8(
                    language_,
                    "処理状態: 有効 / 保護オフ / レベル一致オン",
                    "Status: Active / Protection Off / Level Match On"
                );
            } else {
                status_text = localized_utf8(
                    language_,
                    "処理状態: 有効 / 保護オフ / レベル一致オフ",
                    "Status: Active / Protection Off / Level Match Off"
                );
            }
        }

        uSetDlgItemText(
            m_hWnd,
            IDC_STATUS,
            status_text
        );

        refresh_builtin_preset_button();
        refresh_preset_buttons();
        refresh_ab_controls();

        if (direct_invalidated_) {
            const int edit_control_ids[] = {
                IDC_ENABLE,
                IDC_DEPTH_SLIDER, IDC_DEPTH_VALUE,
                IDC_CLARITY_SLIDER, IDC_CLARITY_VALUE,
                IDC_WIDTH_SLIDER, IDC_WIDTH_VALUE,
                IDC_AMBIENCE_SLIDER, IDC_AMBIENCE_VALUE,
                IDC_REVERB_SLIDER, IDC_REVERB_VALUE,
                IDC_CROSSFEED_SLIDER, IDC_CROSSFEED_VALUE,
                IDC_BUILTIN_PRESET_COMBO, IDC_BUILTIN_PRESET_LOAD,
                IDC_PRESET_COMBO, IDC_PRESET_SAVE, IDC_PRESET_LOAD,
                IDC_PRESET_DELETE,
                IDC_PRESET_MOVE_UP, IDC_PRESET_MOVE_DOWN, IDC_PRESET_MANAGER,
                IDC_AB_STORE_A, IDC_AB_LISTEN_A,
                IDC_AB_STORE_B, IDC_AB_LISTEN_B, IDC_AB_END,
                IDC_MASTER_STRENGTH_SLIDER, IDC_MASTER_STRENGTH_VALUE,
                IDC_OUTPUT_GAIN_SLIDER, IDC_OUTPUT_GAIN_VALUE,
                IDC_AUTO_HEADROOM, IDC_LEVEL_MATCH,
                IDC_ADAPTIVE_TONE_BALANCE, IDC_ADAPTIVE_STATUS,
                IDC_ADAPTIVE_BASS_BOOST_LABEL,
                IDC_ADAPTIVE_BASS_BOOST_SLIDER,
                IDC_ADAPTIVE_BASS_BOOST_VALUE,
                IDC_ADAPTIVE_TREBLE_BOOST_LABEL,
                IDC_ADAPTIVE_TREBLE_BOOST_SLIDER,
                IDC_ADAPTIVE_TREBLE_BOOST_VALUE,
                IDC_ADAPTIVE_BOOST_DESCRIPTION
            };

            for (const int control_id : edit_control_ids) {
                GetDlgItem(control_id).EnableWindow(FALSE);
            }

            uSetDlgItemText(
                m_hWnd,
                IDC_STATUS,
                localized_utf8(
                    language_,
                    "処理状態: 直接編集を停止しました",
                    "Status: Direct editing stopped"
                )
            );
        }
    }

    dsp_preset_impl initial_preset_;
    dsp_preset_edit_callback& callback_;
    sonic_refiner::settings settings_;
    std::vector<user_preset> user_presets_;
    pfc::string8 preset_manager_session_selected_name_;
    int preset_manager_session_selected_index_ = -1;
    bool preset_manager_session_selection_valid_ = false;
    comparison_state comparison_state_ = comparison_state::none;
    bool comparison_start_valid_ = false;
    sonic_refiner::settings comparison_start_settings_;

    CTrackBarCtrl depth_slider_;
    CTrackBarCtrl clarity_slider_;
    CTrackBarCtrl width_slider_;
    CTrackBarCtrl ambience_slider_;
    CTrackBarCtrl reverb_slider_;
    CTrackBarCtrl crossfeed_slider_;
    CTrackBarCtrl master_strength_slider_;
    CTrackBarCtrl output_gain_slider_;
    CTrackBarCtrl adaptive_bass_boost_slider_;
    CTrackBarCtrl adaptive_treble_boost_slider_;
    CButton enable_checkbox_;
    CButton auto_headroom_checkbox_;
    CButton level_match_checkbox_;
    CButton adaptive_tone_balance_checkbox_;
    CComboBox built_in_preset_combo_;
    CComboBox preset_combo_;
    CComboBox language_combo_;
    ui_language_mode language_mode_ = ui_language_mode::automatic;
    ui_language language_ = ui_language::english;
    fb2k::CDarkModeHooks dark_mode_;
    bool modeless_ = false;
    HWND* tracked_window_ = nullptr;
    bool direct_invalidated_ = false;
};

class direct_sonic_refiner_preset_callback final
    : public dsp_preset_edit_callback {
public:
    void prepare(HWND dialog) noexcept {
        dialog_ = dialog;
        invalidated_ = false;
    }

    void on_preset_changed(
        const dsp_preset& new_preset
    ) override {
        if (invalidated_) {
            return;
        }

        static_api_ptr_t<dsp_config_manager> manager;
        dsp_chain_config_impl chain;
        manager->get_core_settings(chain);

        t_size match_count = 0;
        t_size match_index = 0;

        for (t_size index = 0;
             index < chain.get_count();
             ++index) {
            if (chain.get_item(index).get_owner() ==
                sonic_refiner::guid) {
                match_index = index;
                ++match_count;
            }
        }

        if (match_count != 1) {
            invalidated_ = true;
            const ui_language language = load_ui_language();

            const wchar_t* message = match_count == 0
                ? localized(
                    language,
                    L"Sonic RefinerがDSPチェーンから削除されました。\n"
                    L"この設定画面からの変更はこれ以上適用できません。",
                    L"Sonic Refiner has been removed from the DSP chain.\n"
                    L"Further changes from this window cannot be applied."
                )
                : localized(
                    language,
                    L"Sonic Refinerが複数登録されたため、\n"
                    L"直接編集を続行できません。",
                    L"Multiple Sonic Refiner instances are now present in the DSP chain.\n"
                    L"Direct editing cannot continue."
                );

            ::MessageBoxW(
                IsWindow(dialog_) ? dialog_ : core_api::get_main_window(),
                message,
                L"Sonic Refiner",
                MB_OK | MB_ICONWARNING
            );

            if (IsWindow(dialog_)) {
                ::PostMessageW(
                    dialog_,
                    wm_sonic_refiner_direct_chain_invalidated,
                    0,
                    0
                );
            }
            return;
        }

        chain.replace_item(new_preset, match_index);
        manager->set_core_settings(chain);
    }

private:
    HWND dialog_ = nullptr;
    bool invalidated_ = false;
};

static direct_sonic_refiner_preset_callback
    g_direct_sonic_refiner_preset_callback;

static const GUID guid_mainmenu_open_sonic_refiner_settings = {
    0x9d5ae2c4, 0x7fa1, 0x4ab9,
    { 0x86, 0x8d, 0x57, 0x6b, 0x0d, 0x4f, 0x2b, 0x91 }
};

static const GUID guid_mainmenu_open_sonic_refiner_monitor = {
    0x4a6fdc88, 0x5e91, 0x4b76,
    { 0x99, 0x12, 0x0b, 0xe4, 0x65, 0xd8, 0x3a, 0x2f }
};

bool load_processing_monitor_position(int& x, int& y) noexcept {
    const char* saved = g_processing_monitor_position.get_ptr();
    if (saved == nullptr || saved[0] == '\0') {
        return false;
    }

    int parsed_x = 0;
    int parsed_y = 0;
    if (std::sscanf(saved, "%d,%d", &parsed_x, &parsed_y) != 2) {
        return false;
    }

    x = parsed_x;
    y = parsed_y;
    return true;
}

void save_processing_monitor_position(HWND window) {
    if (!IsWindow(window)) {
        return;
    }

    RECT rect{};
    if (!::GetWindowRect(window, &rect)) {
        return;
    }

    char serialized[64] = {};
    std::snprintf(
        serialized,
        sizeof(serialized),
        "%ld,%ld",
        static_cast<long>(rect.left),
        static_cast<long>(rect.top)
    );
    g_processing_monitor_position = serialized;
}

void place_processing_monitor_window(HWND window, HWND owner) {
    if (!IsWindow(window)) {
        return;
    }

    RECT window_rect{};
    ::GetWindowRect(window, &window_rect);
    const int width = window_rect.right - window_rect.left;
    const int height = window_rect.bottom - window_rect.top;

    int x = window_rect.left;
    int y = window_rect.top;

    if (!load_processing_monitor_position(x, y)) {
        RECT owner_rect{};
        if (IsWindow(owner) && ::GetWindowRect(owner, &owner_rect)) {
            x = owner_rect.right + 8;
            y = owner_rect.top;
        } else {
            x = ::GetSystemMetrics(SM_XVIRTUALSCREEN) + 32;
            y = ::GetSystemMetrics(SM_YVIRTUALSCREEN) + 32;
        }
    }

    const int virtual_left = ::GetSystemMetrics(SM_XVIRTUALSCREEN);
    const int virtual_top = ::GetSystemMetrics(SM_YVIRTUALSCREEN);
    const int virtual_width = ::GetSystemMetrics(SM_CXVIRTUALSCREEN);
    const int virtual_height = ::GetSystemMetrics(SM_CYVIRTUALSCREEN);
    const int virtual_right = virtual_left + virtual_width;
    const int virtual_bottom = virtual_top + virtual_height;

    if (virtual_width > width) {
        x = std::clamp(x, virtual_left, virtual_right - width);
    }
    if (virtual_height > height) {
        y = std::clamp(y, virtual_top, virtual_bottom - height);
    }

    ::SetWindowPos(
        window,
        nullptr,
        x,
        y,
        0,
        0,
        SWP_NOZORDER | SWP_NOSIZE | SWP_NOACTIVATE
    );
}

void apply_processing_monitor_topmost(HWND window) {
    if (!IsWindow(window)) {
        return;
    }

    ::SetWindowPos(
        window,
        g_processing_monitor_topmost ? HWND_TOPMOST : HWND_NOTOPMOST,
        0,
        0,
        0,
        0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE
    );
}

void apply_processing_monitor_owner(HWND window) {
    if (!IsWindow(window)) {
        return;
    }

    const HWND owner =
        g_processing_monitor_minimize_with_foobar2000
            ? core_api::get_main_window()
            : nullptr;

    ::SetWindowLongPtrW(
        window,
        GWLP_HWNDPARENT,
        reinterpret_cast<LONG_PTR>(owner)
    );
}

constexpr const wchar_t* sonic_refiner_monitor_guide_text_japanese = LR"GUIDE(
Sonic Refiner モニターの見方

■ 4項目の意味
補正モニターは約100 ms間隔で現在の補正状態を表示します。

1. 低域補正 / Auto Low
Adaptive Tone Balance (ATB)による現在の低域自動補正量です。
ATBは不足していると判断した低域だけを補い、自動カットは行いません。
+0.0 dBは補正なし、プラス値が大きいほど低域を強く補っています。
最大許容量はDepth設定に従い、絶対上限は+15.0 dBです。
ATBがオフなら「オフ」、解析中は「...」と表示します。

2. 高域補正 / Auto High
ATBによる現在の高域自動補正量です。
+0.0 dBは補正なし、プラス値が大きいほど高域を強く補っています。
最大許容量はClarity設定に従い、絶対上限は+15.0 dBです。
100%設定でも常時+15 dBになるわけではありません。
ATBがオフなら「オフ」、解析中は「...」と表示します。

3. 自動ヘッドルーム / Auto Headroom
Auto Headroom Protectionによる現在の保護ゲインです。
+0.0 dBは減衰なし、マイナス値は全体を抑えている量を表します。
短い瞬間ピークにはできるだけ反応せず、持続的な大きいピークだけを
滑らかに抑える軽量保護です。True Peak limiterではありません。
最終True Peak管理は後段のR128 Real-time Loudness Normalizerが担当します。
Auto Headroomがオフなら「オフ」と表示します。

4. レベル一致 / Level Match
Level-Matched Bypassによる現在のレベル合わせ量です。
補正で増えた平均音量を穏やかに抑え、原音との比較で単なる音量差に
惑わされにくくするための値です。
+0.0 dBは減衰なし、マイナス値はレベル合わせのための減衰を表します。
この処理は増幅せず、必要な場合だけ減衰します。
Level-Matched Bypassがオフなら「オフ」と表示します。

■ バーの見方
低域補正 / 高域補正：0～15 dB
自動ヘッドルーム / レベル一致：絶対値0～12 dB

バーは補正量の「大きさ」を見やすくした表示です。
自動ヘッドルームとレベル一致は数値がマイナスでも、バーは絶対値で伸びます。
バーが満杯だから音質が良い／悪い、安全／危険という意味ではありません。
表示範囲を超えた場合はバーだけ端で止まり、数値は実際の値を表示します。

■ 状態表示
動作中：現在の値を表示しています。
解析中：ATBが解析中です。低域補正／高域補正は「...」になります。
待機中：再生していません。現在値は「—」になります。
一時停止中：再生を一時停止しています。4項目は「—」、メーターバーは空表示になります。再開すると現在値の表示へ戻ります。
無効：Sonic Refinerが無効、DSPチェーンにない、または安全に対象を特定できません。

「—」は現在値を表示できない状態です。数値の0や「オフ」とは意味が異なります。

■ 読み方の目安
まず状態を確認し、ATB使用時は低域補正／高域補正を見ます。
次に自動ヘッドルームとレベル一致が必要以上に大きく動き続けていないかを確認します。
瞬間的な数値だけで音質の良し悪しを判断するものではありません。

■ 推奨DSP順序
Sonic Refiner
↓
R128 Real-time Loudness Normalizer
↓
出力

Sonic Refinerは音色・音場補正を担当し、R128は最終ラウドネスとTrue Peakを
管理します。両モニターは表示する値・測定方法が異なるため、数値を単純に
足し算しないでください。

開く：Playback → Sonic Refiner 補正モニター
右クリック → 常に手前に表示：最前面表示を切り替えます。
右クリック → foobar2000と一緒に最小化：オンならfoobar2000本体を最小化したとき
このモニターも画面から消えます。オフならfoobar2000本体を最小化しても
このモニターは画面に残ります。
右クリック → モニターの見方...：この解説を開きます。

位置・開閉状態・最前面設定・「foobar2000と一緒に最小化」設定を保存します。
開いたままfoobar2000を終了すると次回起動時に再表示します。
手動で閉じた場合は再表示しません。

この窓は表示用です。開く・閉じる・解説を読む操作でDSP音声処理や設定を変更しません。
)GUIDE";

constexpr const wchar_t* sonic_refiner_monitor_guide_text_english = LR"GUIDE(
How to Read the Sonic Refiner Monitor

■ The four values
The monitor refreshes the current correction state about every 100 ms.

1. Auto Low
Current low-frequency automatic correction from Adaptive Tone Balance (ATB).
ATB boosts only low-frequency energy it considers deficient; it does not apply automatic cuts.
+0.0 dB means no correction. Larger positive values mean stronger low-frequency correction.
The allowed maximum follows the Depth setting, with an absolute ceiling of +15.0 dB.
When ATB is off, the row shows OFF. During analysis, it shows "...".

2. Auto High
Current high-frequency automatic correction from ATB.
+0.0 dB means no correction. Larger positive values mean stronger high-frequency correction.
The allowed maximum follows the Clarity setting, with an absolute ceiling of +15.0 dB.
A 100% setting does not mean a constant +15 dB boost.
When ATB is off, the row shows OFF. During analysis, it shows "...".

3. Auto Headroom
Current protection gain from Auto Headroom Protection.
+0.0 dB means no attenuation. Negative values show how much the whole signal is being reduced.
It is lightweight protection designed to avoid reacting strongly to brief transients and to reduce
sustained excessive peaks smoothly. It is not a True Peak limiter.
Final True Peak management belongs to the downstream R128 Real-time Loudness Normalizer.
When Auto Headroom is off, the row shows OFF.

4. Level Match
Current attenuation from Level-Matched Bypass.
It gently reduces average level added by enhancement so original/processed comparisons are less
biased by simple loudness differences.
+0.0 dB means no attenuation. Negative values mean level-matching attenuation.
This stage never boosts; it attenuates only when needed.
When Level-Matched Bypass is off, the row shows OFF.

■ Bars
Auto Low / Auto High: 0 to 15 dB
Auto Headroom / Level Match: magnitude 0 to 12 dB

Bars visualize correction magnitude. Auto Headroom and Level Match use the absolute magnitude for the bar
even though their numeric values are negative during attenuation.
A full bar is not a sound-quality or safety rating. If the displayed value exceeds the bar range,
only the bar clamps at its endpoint while the number keeps the actual value.

■ Display states
Active: current values are being displayed.
Analyzing: ATB is analyzing; Auto Low / Auto High show "...".
Waiting: playback is stopped; current values show an em dash.
Paused: playback is paused; all four values show an em dash and the meter bars are empty. Live values resume when playback continues.
Disabled: Sonic Refiner is disabled, absent from the DSP chain, or cannot be identified safely.

An em dash means no reliable current value. It is different from numeric zero or OFF.

■ Reading it
Check the state first. When ATB is active, watch Auto Low and Auto High.
Then check whether Auto Headroom or Level Match remains unusually large for long periods.
Momentary readings alone do not rate sound quality.

■ Recommended DSP order
Sonic Refiner
↓
R128 Real-time Loudness Normalizer
↓
Output

Sonic Refiner handles tone and soundstage enhancement. R128 handles final loudness and True Peak.
The two monitors use different values and measurement methods, so their numbers should not simply be added.

Open: Playback → Sonic Refiner Processing Monitor
Right-click → Always on Top toggles topmost display.
Right-click → Minimize with foobar2000: when enabled, minimizing the foobar2000 main window
also hides this monitor. When disabled, this monitor remains visible while foobar2000 is minimized.
Right-click → How to read the monitor... opens this guide.

Position, visibility, topmost state and the Minimize with foobar2000 setting are saved.
Leaving the monitor open when quitting foobar2000 restores it on the next startup.
Closing it manually prevents that restoration.

This is a display window. Opening, closing or reading this guide does not change DSP audio processing or settings.
)GUIDE";

class sonic_refiner_monitor_dialog final
    : public CDialogImpl<sonic_refiner_monitor_dialog> {
public:
    enum { IDD = IDD_PROCESSING_MONITOR };

    void OnFinalMessage(HWND window) override {
        if (g_sonic_refiner_monitor_window == window) {
            g_sonic_refiner_monitor_window = nullptr;
        }
        delete this;
    }

    BEGIN_MSG_MAP_EX(sonic_refiner_monitor_dialog)
        MSG_WM_INITDIALOG(on_init_dialog)
        MSG_WM_TIMER(on_timer)
        MSG_WM_CLOSE(on_close)
        MESSAGE_HANDLER(WM_EXITSIZEMOVE, on_exit_size_move)
        MSG_WM_DESTROY(on_destroy)
        MSG_WM_CONTEXTMENU(on_context_menu)
    END_MSG_MAP()

private:
    static constexpr UINT_PTR timer_id_ = 1;
    static constexpr UINT monitor_timer_ms_ = 100;
    static constexpr UINT context_always_on_top_ = 1;
    static constexpr UINT context_minimize_with_foobar2000_ = 2;
    static constexpr UINT context_monitor_guide_ = 3;

    BOOL on_init_dialog(CWindow, LPARAM) {
        g_sonic_refiner_monitor_window = m_hWnd;
        language_ = load_ui_language();
        dark_mode_.AddDialogWithControls(m_hWnd);

        for (const int control : {
            IDC_MONITOR_AUTO_LOW_BAR,
            IDC_MONITOR_AUTO_HIGH_BAR,
            IDC_MONITOR_HEADROOM_BAR,
            IDC_MONITOR_LEVEL_MATCH_BAR
        }) {
            ::SendDlgItemMessageW(
                m_hWnd,
                control,
                PBM_SETRANGE32,
                0,
                150
            );
        }

        apply_language();
        refresh_chain_settings();
        refresh_values();
        place_processing_monitor_window(
            m_hWnd,
            core_api::get_main_window()
        );
        apply_processing_monitor_owner(m_hWnd);
        apply_processing_monitor_topmost(m_hWnd);
        ::SetTimer(m_hWnd, timer_id_, monitor_timer_ms_, nullptr);
        return TRUE;
    }

    void on_timer(UINT_PTR timer_id) {
        if (timer_id != timer_id_) {
            return;
        }

        const ui_language current_language = load_ui_language();
        if (current_language != language_) {
            language_ = current_language;
            apply_language();
        }

        ++chain_poll_ticks_;
        if (chain_poll_ticks_ >= 10) {
            chain_poll_ticks_ = 0;
            refresh_chain_settings();
        }

        refresh_values();
    }

    void on_close() {
        g_processing_monitor_open = false;
        ::DestroyWindow(m_hWnd);
    }

    LRESULT on_exit_size_move(UINT, WPARAM, LPARAM, BOOL&) {
        // Persist the new monitor position as soon as a user move/resize loop ends.
        // foobar2000 may serialize cfg_* state before initquit::on_quit(), so relying
        // only on WM_DESTROY/on_quit can lose the final position on application exit.
        save_processing_monitor_position(m_hWnd);
        return 0;
    }

    void on_destroy() {
        ::KillTimer(m_hWnd, timer_id_);
        save_processing_monitor_position(m_hWnd);
    }

    void on_context_menu(CWindow, CPoint point) {
        HMENU menu = ::CreatePopupMenu();
        if (menu == nullptr) {
            return;
        }

        const UINT flags = MF_STRING |
            (g_processing_monitor_topmost ? MF_CHECKED : MF_UNCHECKED);
        ::AppendMenuW(
            menu,
            flags,
            context_always_on_top_,
            localized(
                language_,
                L"常に手前に表示",
                L"Always on Top"
            )
        );

        const UINT minimize_flags = MF_STRING |
            (g_processing_monitor_minimize_with_foobar2000
                ? MF_CHECKED
                : MF_UNCHECKED);
        ::AppendMenuW(
            menu,
            minimize_flags,
            context_minimize_with_foobar2000_,
            localized(
                language_,
                L"foobar2000と一緒に最小化",
                L"Minimize with foobar2000"
            )
        );

        ::AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        ::AppendMenuW(
            menu,
            MF_STRING,
            context_monitor_guide_,
            localized(
                language_,
                L"モニターの見方...",
                L"How to read the monitor..."
            )
        );

        if (point.x == -1 && point.y == -1) {
            RECT rect{};
            ::GetWindowRect(m_hWnd, &rect);
            point.x = rect.left + 16;
            point.y = rect.top + 16;
        }

        const UINT selected = ::TrackPopupMenu(
            menu,
            TPM_RETURNCMD | TPM_RIGHTBUTTON,
            point.x,
            point.y,
            0,
            m_hWnd,
            nullptr
        );
        ::DestroyMenu(menu);

        if (selected == context_monitor_guide_) {
            sonic_refiner_information_dialog dialog(
                localized(
                    language_,
                    L"Sonic Refiner モニターの見方",
                    L"Sonic Refiner Monitor Guide"
                ),
                localized(
                    language_,
                    sonic_refiner_monitor_guide_text_japanese,
                    sonic_refiner_monitor_guide_text_english
                ),
                language_
            );
            dialog.DoModal(m_hWnd);
        } else if (selected == context_always_on_top_) {
            g_processing_monitor_topmost =
                !static_cast<bool>(g_processing_monitor_topmost);
            apply_processing_monitor_topmost(m_hWnd);
        } else if (selected == context_minimize_with_foobar2000_) {
            g_processing_monitor_minimize_with_foobar2000 =
                !static_cast<bool>(
                    g_processing_monitor_minimize_with_foobar2000
                );
            apply_processing_monitor_owner(m_hWnd);
            apply_processing_monitor_topmost(m_hWnd);
        }
    }

    void apply_language() {
        ::SetWindowTextW(
            m_hWnd,
            localized(
                language_,
                L"Sonic Refiner 補正モニター",
                L"Sonic Refiner Monitor"
            )
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_MONITOR_AUTO_LOW_LABEL,
            localized(language_, L"低域補正", L"Auto Low")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_MONITOR_AUTO_HIGH_LABEL,
            localized(language_, L"高域補正", L"Auto High")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_MONITOR_HEADROOM_LABEL,
            localized(language_, L"自動HR", L"AutoHeadroom")
        );
        ::SetDlgItemTextW(
            m_hWnd,
            IDC_MONITOR_LEVEL_MATCH_LABEL,
            localized(language_, L"レベル一致", L"Level Match")
        );
    }

    void refresh_chain_settings() {
        static_api_ptr_t<dsp_config_manager> manager;
        dsp_chain_config_impl chain;
        manager->get_core_settings(chain);

        t_size match_count = 0;
        t_size match_index = 0;
        for (t_size index = 0; index < chain.get_count(); ++index) {
            if (chain.get_item(index).get_owner() == sonic_refiner::guid) {
                match_index = index;
                ++match_count;
            }
        }

        chain_valid_ = match_count == 1;
        if (!chain_valid_) {
            settings_ = sonic_refiner::settings{};
            return;
        }

        const dsp_preset_impl preset(chain.get_item(match_index));
        settings_ = sonic_refiner::parse_preset(preset);
    }

    void set_row_text(int control, const wchar_t* text) {
        ::SetDlgItemTextW(m_hWnd, control, text);
    }

    void set_bar(int control, int value, int maximum = 150) {
        const int safe_maximum = (std::max)(1, maximum);
        const int safe_value = std::clamp(value, 0, safe_maximum);
        ::SendDlgItemMessageW(
            m_hWnd,
            control,
            PBM_SETRANGE32,
            0,
            safe_maximum
        );
        ::SendDlgItemMessageW(
            m_hWnd,
            control,
            PBM_SETPOS,
            safe_value,
            0
        );
    }

    void set_rows_unavailable(const wchar_t* text) {
        set_row_text(IDC_MONITOR_AUTO_LOW_VALUE, text);
        set_row_text(IDC_MONITOR_AUTO_HIGH_VALUE, text);
        set_row_text(IDC_MONITOR_HEADROOM_VALUE, text);
        set_row_text(IDC_MONITOR_LEVEL_MATCH_VALUE, text);
        set_bar(IDC_MONITOR_AUTO_LOW_BAR, 0);
        set_bar(IDC_MONITOR_AUTO_HIGH_BAR, 0);
        set_bar(IDC_MONITOR_HEADROOM_BAR, 0, 120);
        set_bar(IDC_MONITOR_LEVEL_MATCH_BAR, 0, 120);
    }

    void set_signed_db_row(
        int value_control,
        int bar_control,
        int tenths_db,
        int maximum_tenths
    ) {
        wchar_t text[32] = {};
        const double db = tenths_to_db(tenths_db);
        std::swprintf(
            text,
            sizeof(text) / sizeof(text[0]),
            L"%+.1f dB",
            db
        );
        set_row_text(value_control, text);
        set_bar(
            bar_control,
            std::abs(tenths_db),
            maximum_tenths
        );
    }

    void refresh_values() {
        const bool enabled = chain_valid_ && settings_.enabled;
        const bool paused = g_monitor_playback_paused.load(
            std::memory_order_relaxed
        );
        const bool playing = g_monitor_playback_active.load(
            std::memory_order_relaxed
        );

        if (!enabled) {
            set_rows_unavailable(L"—");
            set_row_text(
                IDC_MONITOR_STATUS,
                localized(language_, L"無効", L"Disabled")
            );
            return;
        }

        if (paused) {
            set_rows_unavailable(L"—");
            set_row_text(
                IDC_MONITOR_STATUS,
                localized(language_, L"一時停止中", L"Paused")
            );
            return;
        }

        if (!playing) {
            set_rows_unavailable(L"—");
            set_row_text(
                IDC_MONITOR_STATUS,
                localized(language_, L"待機中", L"Waiting")
            );
            return;
        }

        bool analyzing = false;
        if (!settings_.adaptive_tone_balance) {
            const wchar_t* off_text = localized(
                language_,
                L"オフ",
                L"OFF"
            );
            set_row_text(IDC_MONITOR_AUTO_LOW_VALUE, off_text);
            set_row_text(IDC_MONITOR_AUTO_HIGH_VALUE, off_text);
            set_bar(IDC_MONITOR_AUTO_LOW_BAR, 0);
            set_bar(IDC_MONITOR_AUTO_HIGH_BAR, 0);
        } else {
            const adaptive_runtime_state adaptive_state =
                static_cast<adaptive_runtime_state>(
                    g_adaptive_runtime_state.load(
                        std::memory_order_relaxed
                    )
                );
            analyzing =
                g_adaptive_ui_analysis_pending.load(
                    std::memory_order_acquire
                ) ||
                adaptive_state == adaptive_runtime_state::waiting ||
                adaptive_state == adaptive_runtime_state::analyzing;

            if (analyzing) {
                set_row_text(IDC_MONITOR_AUTO_LOW_VALUE, L"...");
                set_row_text(IDC_MONITOR_AUTO_HIGH_VALUE, L"...");
                set_bar(IDC_MONITOR_AUTO_LOW_BAR, 0);
                set_bar(IDC_MONITOR_AUTO_HIGH_BAR, 0);
            } else {
                set_signed_db_row(
                    IDC_MONITOR_AUTO_LOW_VALUE,
                    IDC_MONITOR_AUTO_LOW_BAR,
                    g_adaptive_runtime_depth_tenths_db.load(
                        std::memory_order_relaxed
                    ),
                    150
                );
                set_signed_db_row(
                    IDC_MONITOR_AUTO_HIGH_VALUE,
                    IDC_MONITOR_AUTO_HIGH_BAR,
                    g_adaptive_runtime_clarity_tenths_db.load(
                        std::memory_order_relaxed
                    ),
                    150
                );
            }
        }

        if (!settings_.auto_headroom) {
            set_row_text(
                IDC_MONITOR_HEADROOM_VALUE,
                localized(language_, L"オフ", L"OFF")
            );
            set_bar(IDC_MONITOR_HEADROOM_BAR, 0, 120);
        } else {
            set_signed_db_row(
                IDC_MONITOR_HEADROOM_VALUE,
                IDC_MONITOR_HEADROOM_BAR,
                g_monitor_auto_headroom_tenths_db.load(
                    std::memory_order_relaxed
                ),
                120
            );
        }

        if (!settings_.level_matched_bypass) {
            set_row_text(
                IDC_MONITOR_LEVEL_MATCH_VALUE,
                localized(language_, L"オフ", L"OFF")
            );
            set_bar(IDC_MONITOR_LEVEL_MATCH_BAR, 0, 120);
        } else {
            set_signed_db_row(
                IDC_MONITOR_LEVEL_MATCH_VALUE,
                IDC_MONITOR_LEVEL_MATCH_BAR,
                g_monitor_level_match_tenths_db.load(
                    std::memory_order_relaxed
                ),
                120
            );
        }

        set_row_text(
            IDC_MONITOR_STATUS,
            paused
                ? localized(language_, L"一時停止中", L"Paused")
                : (analyzing
                    ? localized(language_, L"解析中", L"Analyzing")
                    : localized(language_, L"動作中", L"Active"))
        );
    }

    ui_language language_ = ui_language::japanese;
    sonic_refiner::settings settings_{};
    bool chain_valid_ = false;
    unsigned chain_poll_ticks_ = 0;
    fb2k::CDarkModeHooks dark_mode_;
};

void activate_existing_sonic_refiner_monitor(HWND dialog) {
    if (!IsWindow(dialog)) {
        return;
    }

    if (IsIconic(dialog)) {
        ::ShowWindow(dialog, SW_RESTORE);
    } else {
        ::ShowWindow(dialog, SW_SHOW);
    }
    ::SetForegroundWindow(dialog);
}

void show_sonic_refiner_monitor(bool remember_open = true) {
    if (IsWindow(g_sonic_refiner_monitor_window)) {
        if (remember_open) {
            g_processing_monitor_open = true;
        }
        activate_existing_sonic_refiner_monitor(
            g_sonic_refiner_monitor_window
        );
        return;
    }

    auto* dialog = new sonic_refiner_monitor_dialog();
    const HWND window = dialog->Create(core_api::get_main_window());
    if (!IsWindow(window)) {
        delete dialog;
        if (remember_open) {
            g_processing_monitor_open = false;
        }
        ::MessageBoxW(
            core_api::get_main_window(),
            localized(
                load_ui_language(),
                L"Sonic Refinerの補正モニターを開けませんでした。",
                L"Could not open the Sonic Refiner processing monitor."
            ),
            L"Sonic Refiner",
            MB_OK | MB_ICONERROR
        );
        return;
    }

    if (remember_open) {
        g_processing_monitor_open = true;
    }
    ::ShowWindow(window, SW_SHOW);
}

class sonic_refiner_monitor_initquit : public initquit {
public:
    void on_init() override {
        if (g_processing_monitor_open) {
            show_sonic_refiner_monitor(false);
        }
    }

    void on_quit() override {
        if (IsWindow(g_sonic_refiner_monitor_window)) {
            save_processing_monitor_position(
                g_sonic_refiner_monitor_window
            );
            ::DestroyWindow(g_sonic_refiner_monitor_window);
        }
    }
};

static initquit_factory_t<sonic_refiner_monitor_initquit>
    g_sonic_refiner_monitor_initquit_factory;

void activate_existing_sonic_refiner_dialog(HWND dialog) {
    if (!IsWindow(dialog)) {
        return;
    }

    if (IsIconic(dialog)) {
        ::ShowWindow(dialog, SW_RESTORE);
    } else {
        ::ShowWindow(dialog, SW_SHOW);
    }

    ::SetForegroundWindow(dialog);
}

void show_sonic_refiner_settings_from_main_menu() {
    if (IsWindow(g_direct_sonic_refiner_settings_window)) {
        activate_existing_sonic_refiner_dialog(
            g_direct_sonic_refiner_settings_window
        );
        return;
    }

    if (IsWindow(g_standard_sonic_refiner_settings_window)) {
        activate_existing_sonic_refiner_dialog(
            g_standard_sonic_refiner_settings_window
        );
        return;
    }

    static_api_ptr_t<dsp_config_manager> manager;
    dsp_chain_config_impl chain;
    manager->get_core_settings(chain);

    t_size match_count = 0;
    t_size match_index = 0;

    for (t_size index = 0;
         index < chain.get_count();
         ++index) {
        if (chain.get_item(index).get_owner() ==
            sonic_refiner::guid) {
            match_index = index;
            ++match_count;
        }
    }

    const HWND owner = core_api::get_main_window();
    const ui_language language = load_ui_language();

    if (match_count == 0) {
        ::MessageBoxW(
            owner,
            localized(
                language,
                L"Sonic Refinerは現在のDSPチェーンに追加されていません。\n\n"
                L"DSP ManagerでSonic RefinerをActive DSPsへ追加してから、\n"
                L"もう一度お試しください。",
                L"Sonic Refiner is not currently in the active DSP chain.\n\n"
                L"Add Sonic Refiner to Active DSPs in DSP Manager,\n"
                L"then try again."
            ),
            L"Sonic Refiner",
            MB_OK | MB_ICONINFORMATION
        );
        return;
    }

    if (match_count > 1) {
        ::MessageBoxW(
            owner,
            localized(
                language,
                L"Sonic Refinerが複数のDSPスロットに登録されています。\n\n"
                L"安全のため直接編集できません。\n"
                L"DSP Managerから設定してください。",
                L"Multiple Sonic Refiner instances are present in the DSP chain.\n\n"
                L"Direct editing is unavailable for safety.\n"
                L"Configure the desired instance from DSP Manager."
            ),
            L"Sonic Refiner",
            MB_OK | MB_ICONWARNING
        );
        return;
    }

    const dsp_preset_impl preset(chain.get_item(match_index));

    auto* dialog = new sonic_refiner_dialog(
        preset,
        g_direct_sonic_refiner_preset_callback,
        true,
        &g_direct_sonic_refiner_settings_window
    );

    const HWND window = dialog->Create(owner);
    if (!IsWindow(window)) {
        delete dialog;
        ::MessageBoxW(
            owner,
            localized(
                language,
                L"Sonic Refinerの設定画面を開けませんでした。",
                L"Could not open the Sonic Refiner settings window."
            ),
            L"Sonic Refiner",
            MB_OK | MB_ICONERROR
        );
        return;
    }

    g_direct_sonic_refiner_preset_callback.prepare(window);
    ::ShowWindow(window, SW_SHOW);
    ::SetForegroundWindow(window);
}

void run_config_popup(
    const dsp_preset& preset,
    HWND parent,
    dsp_preset_edit_callback& callback
) {
    if (IsWindow(g_direct_sonic_refiner_settings_window)) {
        activate_existing_sonic_refiner_dialog(
            g_direct_sonic_refiner_settings_window
        );
        return;
    }

    sonic_refiner_dialog dialog(
        preset,
        callback,
        false,
        &g_standard_sonic_refiner_settings_window
    );

    if (dialog.DoModal(parent) != IDOK) {
        callback.on_preset_changed(preset);
    }
}

class mainmenu_commands_sonic_refiner_settings
    : public mainmenu_commands {
public:
    t_uint32 get_command_count() override {
        return 2;
    }

    GUID get_command(t_uint32 index) override {
        if (index == 0) {
            return guid_mainmenu_open_sonic_refiner_settings;
        }
        if (index == 1) {
            return guid_mainmenu_open_sonic_refiner_monitor;
        }
        uBugCheck();
    }

    void get_name(
        t_uint32 index,
        pfc::string_base& out
    ) override {
        const bool english = is_english(load_ui_language());

        if (index == 0) {
            out = english
                ? "Sonic Refiner Settings..."
                : "Sonic Refiner の設定...";
            return;
        }

        if (index == 1) {
            out = english
                ? "Sonic Refiner Processing Monitor"
                : "Sonic Refiner 補正モニター";
            return;
        }

        uBugCheck();
    }

    bool get_description(
        t_uint32 index,
        pfc::string_base& out
    ) override {
        const bool english = is_english(load_ui_language());

        if (index == 0) {
            out = english
                ? "Opens the Sonic Refiner settings dialog directly."
                : "Sonic Refinerの設定画面を直接開きます。";
            return true;
        }

        if (index == 1) {
            out = english
                ? "Shows the independent real-time Sonic Refiner processing monitor."
                : "Sonic Refinerのリアルタイム補正量を独立した小窓で表示します。";
            return true;
        }

        uBugCheck();
    }

    GUID get_parent() override {
        return mainmenu_groups::playback;
    }

    void execute(
        t_uint32 index,
        service_ptr_t<service_base>
    ) override {
        if (index == 0) {
            show_sonic_refiner_settings_from_main_menu();
            return;
        }
        if (index == 1) {
            show_sonic_refiner_monitor(true);
            return;
        }
        uBugCheck();
    }
};

static mainmenu_commands_factory_t<
    mainmenu_commands_sonic_refiner_settings
> g_mainmenu_commands_sonic_refiner_settings_factory;

#endif

} // namespace
