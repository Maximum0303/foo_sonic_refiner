#pragma once

namespace sonic_refiner {

struct settings {
    float depth = 55.0f;
    float clarity = 45.0f;
    float width = 50.0f;
    float ambience = 40.0f;
    float reverb = 0.0f;
    float master_strength = 100.0f;
    float output_gain_db = 0.0f;
    bool auto_headroom = true;
    bool level_matched_bypass = true;
    bool enabled = true;
    bool adaptive_tone_balance = false;
    float crossfeed = 0.0f; // 0 = bit-identical legacy DSP path
    // Only the three dedicated Adaptive Boost presets opt into global boosts.
    bool adaptive_boost_preset = false;
};

inline constexpr GUID guid = {
    0x4a475126, 0x3a54, 0x4ccf,
    { 0x9e, 0x8a, 0xf8, 0x27, 0xee, 0xc2, 0x9e, 0x93 }
};

inline constexpr t_uint32 preset_version = 12;

inline settings sanitize(settings value) {
    value.depth = std::clamp(value.depth, 0.0f, 100.0f);
    value.clarity = std::clamp(value.clarity, 0.0f, 100.0f);
    value.width = std::clamp(value.width, 0.0f, 100.0f);
    value.ambience = std::clamp(value.ambience, 0.0f, 100.0f);
    value.reverb = std::clamp(value.reverb, 0.0f, 100.0f);
    value.crossfeed = std::clamp(value.crossfeed, 0.0f, 100.0f);
    value.master_strength = std::clamp(
        value.master_strength,
        0.0f,
        100.0f
    );

    const double clamped_output_gain = std::clamp(
        static_cast<double>(value.output_gain_db),
        -12.0,
        6.0
    );
    value.output_gain_db = static_cast<float>(
        std::round(clamped_output_gain * 2.0) / 2.0
    );

    return value;
}

inline void make_preset(const settings& value, dsp_preset& out) {
    const settings safe = sanitize(value);

    dsp_preset_builder builder;
    builder << preset_version;
    builder << safe.depth;
    builder << safe.clarity;
    builder << safe.width;
    builder << safe.ambience;
    builder << safe.reverb;
    builder << safe.master_strength;
    builder << safe.output_gain_db;
    builder << static_cast<t_uint32>(safe.auto_headroom ? 1 : 0);
    builder << static_cast<t_uint32>(
        safe.level_matched_bypass ? 1 : 0
    );
    builder << static_cast<t_uint32>(safe.enabled ? 1 : 0);
    builder << static_cast<t_uint32>(
        safe.adaptive_tone_balance ? 1 : 0
    );
    // v11: appended, so v10 field order stays identical.
    builder << safe.crossfeed;
    // v12: append the opt-in marker for dedicated Adaptive Boost presets.
    builder << static_cast<t_uint32>(
        safe.adaptive_boost_preset ? 1 : 0
    );
    builder.finish(guid, out);
}

inline settings parse_preset(const dsp_preset& in) {
    settings value;

    try {
        t_uint32 version = 0;
        t_uint32 enabled = 1;
        t_uint32 auto_headroom = 1;
        t_uint32 level_matched_bypass = 1;

        dsp_preset_parser parser(in);
        parser >> version;

        if (version == 1) {
            parser >> value.depth;
            parser >> enabled;
            value.enabled = enabled != 0;
            return sanitize(value);
        }

        if (version == 2) {
            parser >> value.depth;
            parser >> value.clarity;
            parser >> enabled;
            value.enabled = enabled != 0;
            return sanitize(value);
        }

        if (version == 3) {
            parser >> value.depth;
            parser >> value.clarity;
            parser >> value.width;
            parser >> enabled;
            value.enabled = enabled != 0;
            return sanitize(value);
        }

        if (version == 4) {
            parser >> value.depth;
            parser >> value.clarity;
            parser >> value.width;
            parser >> value.ambience;
            parser >> enabled;
            value.enabled = enabled != 0;
            return sanitize(value);
        }

        if (version == 5) {
            parser >> value.depth;
            parser >> value.clarity;
            parser >> value.width;
            parser >> value.ambience;
            parser >> auto_headroom;
            parser >> enabled;
            value.auto_headroom = auto_headroom != 0;
            value.enabled = enabled != 0;
            return sanitize(value);
        }

        if (version == 6) {
            // Compatibility with legacy preview DSP preset data.
            // Output gain defaults to 0.0 dB.
            parser >> value.depth;
            parser >> value.clarity;
            parser >> value.width;
            parser >> value.ambience;
            parser >> auto_headroom;
            parser >> level_matched_bypass;
            parser >> enabled;
            value.auto_headroom = auto_headroom != 0;
            value.level_matched_bypass =
                level_matched_bypass != 0;
            value.enabled = enabled != 0;
            return sanitize(value);
        }

        if (version == 7) {
            // v0.1.x compatibility.
            // Master Strength defaults to 100%.
            parser >> value.depth;
            parser >> value.clarity;
            parser >> value.width;
            parser >> value.ambience;
            parser >> value.output_gain_db;
            parser >> auto_headroom;
            parser >> level_matched_bypass;
            parser >> enabled;
            value.master_strength = 100.0f;
            value.auto_headroom = auto_headroom != 0;
            value.level_matched_bypass =
                level_matched_bypass != 0;
            value.enabled = enabled != 0;
            return sanitize(value);
        }

        if (version == 8) {
            // v0.2.0-v0.4.0 compatibility.
            // Adaptive Tone Balance defaults to OFF.
            parser >> value.depth;
            parser >> value.clarity;
            parser >> value.width;
            parser >> value.ambience;
            parser >> value.master_strength;
            parser >> value.output_gain_db;
            parser >> auto_headroom;
            parser >> level_matched_bypass;
            parser >> enabled;
            value.auto_headroom = auto_headroom != 0;
            value.level_matched_bypass =
                level_matched_bypass != 0;
            value.enabled = enabled != 0;
            value.adaptive_tone_balance = false;
            return sanitize(value);
        }

        if (version == 9) {
            // v0.5.0-v0.7.0 compatibility.
            // Reverb defaults to OFF.
            t_uint32 adaptive_tone_balance = 0;
            parser >> value.depth;
            parser >> value.clarity;
            parser >> value.width;
            parser >> value.ambience;
            parser >> value.master_strength;
            parser >> value.output_gain_db;
            parser >> auto_headroom;
            parser >> level_matched_bypass;
            parser >> enabled;
            parser >> adaptive_tone_balance;
            value.reverb = 0.0f;
            value.auto_headroom = auto_headroom != 0;
            value.level_matched_bypass =
                level_matched_bypass != 0;
            value.enabled = enabled != 0;
            value.adaptive_tone_balance =
                adaptive_tone_balance != 0;
            return sanitize(value);
        }

        if (version >= 10 && version <= preset_version) {
            t_uint32 adaptive_tone_balance = 0;
            t_uint32 adaptive_boost_preset = 0;
            parser >> value.depth;
            parser >> value.clarity;
            parser >> value.width;
            parser >> value.ambience;
            parser >> value.reverb;
            parser >> value.master_strength;
            parser >> value.output_gain_db;
            parser >> auto_headroom;
            parser >> level_matched_bypass;
            parser >> enabled;
            parser >> adaptive_tone_balance;
            if (version >= 11) {
                parser >> value.crossfeed;
            }
            if (version >= 12) {
                parser >> adaptive_boost_preset;
                value.adaptive_boost_preset =
                    adaptive_boost_preset != 0;
            }
            // All v1-v10 DSP presets default Crossfeed to OFF.
            // All v1-v11 DSP presets default Adaptive Boost opt-in to OFF.
            value.auto_headroom = auto_headroom != 0;
            value.level_matched_bypass =
                level_matched_bypass != 0;
            value.enabled = enabled != 0;
            value.adaptive_tone_balance =
                adaptive_tone_balance != 0;
            return sanitize(value);
        }

        return settings{};
    } catch (const exception_io_data&) {
        return settings{};
    }
}

} // namespace sonic_refiner
