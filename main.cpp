#include "stdafx.h"

DECLARE_COMPONENT_VERSION(
    "Sonic Refiner",
    "1.6.0",
    "Adaptive Audio Enhancement DSP for foobar2000.\n\n"
    "Adds adjustable depth, clarity, stereo width, headphone crossfeed, ambience and late reverb with track-end tail rendering, with Master Strength, Adaptive Tone Balance, automatic headroom protection, level-matched bypass, built-in and user presets, Preset Manager, preset backup and restore, A/B comparison slots, direct settings access from the Playback menu, an independent real-time Processing Monitor, keyboard-shortcut support, and an Automatic (Windows)/Japanese/English user interface."
);

VALIDATE_COMPONENT_FILENAME("foo_sonic_refiner.dll");

FOOBAR2000_IMPLEMENT_CFG_VAR_DOWNGRADE;
