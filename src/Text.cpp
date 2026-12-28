#include <CHGame.h>
#include <CHGfx.h>

#include "Text.h"
#include "images/Sprites.h"
#include "utils/Palettes.h"

namespace {

    constexpr int16_t Cap_Top = 5;                  // rows above the capitals in a cell of the font

    int index(char c) {

        const int i = c - Images::Font_First;
        return i >= 0 && i < Images::Font_Count ? i : 0;

    }

}


int16_t Text::width(const char *s) {

    int16_t w = 0;
    for (; *s; s++) w += Images::Font_Width[index(*s)];
    return w;

}

void Text::draw(int16_t x, int16_t y, const char *s, uint8_t colour) {

    uint8_t remap[16];
    for (uint8_t i = 0; i < 16; i++) remap[i] = i;
    remap[Colour::White] = colour;

    for (; *s; s++) {
        const int i = index(*s);
        if (Images::Font[i] != nullptr) sprite4(Images::Font[i], x, y - Cap_Top, remap);
        x += Images::Font_Width[i];
    }

}

void Text::centre(int16_t y, const char *s, uint8_t colour) {

    draw((GFX_W - width(s)) / 2, y, s, colour);

}

void Text::right(int16_t x, int16_t y, uint32_t number, uint8_t colour) {

    char digits[11];
    char *p = digits + sizeof(digits) - 1;
    *p = 0;

    do {
        *--p = '0' + (number % 10);
        number /= 10;
    } while (number > 0);

    draw(x - width(p), y, p, colour);

}
