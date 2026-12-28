// Written by scripts/make_sound.py from music/: do not edit.

#pragma once

#include <CHGame.h>

namespace Tunes {

    constexpr uint8_t Effect_Count = 7;
    extern const audio::Effect Effects[Effect_Count];       // in the order of MusicSFX
    extern const uint8_t Theme[1503];

}
