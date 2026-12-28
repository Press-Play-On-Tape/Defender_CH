#pragma once

#include "../utils/Constants.h"

// A spark, at a place in the world.

struct Particle {

    SQ15x16 x, y, vx, vy;
    uint8_t counter = 0;
    uint8_t size = 1;
    uint8_t colour = 0;

    bool isActive() const { return this->counter > 0; }

    void update() {

        if (this->counter == 0) return;
        this->counter--;

        this->vy += 0.03;
        this->vx = this->vx * 0.985;
        this->x += this->vx;
        this->y += this->vy;

        if (this->y > Constants::Ground_Y) {
            this->y = Constants::Ground_Y;
            this->vy = this->vy * -0.4;
        }

        if (this->counter < 20) this->size = 1;

    }

};
