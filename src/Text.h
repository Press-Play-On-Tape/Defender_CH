#pragma once

#include <stdint.h>

// Text in the game's own letters (art/Font.png). Their white is drawn in the
// colour asked for. y is the top of the capitals, which are 6 high.
namespace Text {

    int16_t width(const char *s);
    void draw(int16_t x, int16_t y, const char *s, uint8_t colour);
    void centre(int16_t y, const char *s, uint8_t colour);
    void right(int16_t x, int16_t y, uint32_t number, uint8_t colour);      // ending at x

}
