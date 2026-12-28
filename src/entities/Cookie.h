#pragma once

#include <Arduino.h>
#include <CHGame.h>

// The settings and the high score, as a save:: record in flash. saveCookie()
// only marks it changed: flush() writes it, between gfx_wait() and the next
// frame's flush (Defender_CH.ino).

struct Cookie {

    static constexpr uint32_t Magic = save::magic("Dfnd");
    static constexpr uint8_t Version = 1;

    uint32_t highScore;
    bool music;
    bool sfx;
    bool dirty;

    void load() {

        if (!save::load(Magic, Version, *this)) {
            this->highScore = 0;
            this->music = true;
            this->sfx = true;
        }

        this->dirty = false;

    }

    void saveCookie() { this->dirty = true; }

    void flush() {

        if (this->dirty) {
            this->dirty = false;
            save::store(Magic, Version, *this);
        }

    }

};
