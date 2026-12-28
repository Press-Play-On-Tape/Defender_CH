#pragma once

#include "Sprites.h"

// The pictures the game picks by number, from art/. A new picture in one of
// these goes in here and in Images.cpp by hand; Sprites.* are made.
namespace Images {

    extern const uint8_t * const Thrust[3][3];              // size, frame
    extern const uint8_t * const Plane[4];                  // whole, then coming apart
    extern const uint8_t * const Mine[4];
    extern const uint8_t * const Zap[4];
    extern const uint8_t * const Heart[4];                  // turning
    extern const uint8_t * const Gem[4];
    extern const uint8_t * const Beam[9];                   // short to long
    extern const uint8_t * const City[4];
    extern const uint8_t * const Front[4];
    extern const uint8_t * const Landing[2][2];             // left / right, arrow dim / lit

}
