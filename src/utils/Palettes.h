#pragma once

#include <stdint.h>

namespace Palettes {

    // The game's 16 colours. PAL in scripts/make_art.py is the same: change both.
    static const uint16_t Game[16] = {
        0x000,      //  0 black
        0xFFF,      //  1 white
        0x113,      //  2 sky, top
        0x326,      //  3 sky, middle
        0x737,      //  4 sky, low
        0xF95,      //  5 orange: the horizon, fire
        0x435,      //  6 dusk purple: the mountains
        0x124,      //  7 navy: the city
        0xABC,      //  8 silver
        0x567,      //  9 slate
        0xD22,      // 10 red
        0xFE4,      // 11 yellow
        0x6B4,      // 12 green
        0x253,      // 13 dark green
        0x6DF,      // 14 cyan
        0xF0F,      // 15 clear: never drawn
    };

    // Colours 2, 3 and 4 while a zap lights up the sky.
    static const uint16_t Zap[3] = { 0xFFF, 0xEEF, 0xDDF };

    // The splash screen's own colours. SPLASH_PAL in scripts/make_art.py.
    static const uint16_t Splash[16] = {
        0x000, 0xFFF, 0x00F, 0x29F, 0xF04, 0xF91, 0xFF1, 0x174,
        0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0xF0F,
    };

}

namespace Colour {
    constexpr uint8_t Black = 0;
    constexpr uint8_t White = 1;
    constexpr uint8_t Sky_Top = 2;
    constexpr uint8_t Orange = 5;
    constexpr uint8_t Silver = 8;
    constexpr uint8_t Slate = 9;
    constexpr uint8_t Red = 10;
    constexpr uint8_t Yellow = 11;
    constexpr uint8_t Green = 12;
    constexpr uint8_t Cyan = 14;
}
