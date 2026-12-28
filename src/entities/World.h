#pragma once

#include "../utils/Constants.h"

// How far the scenery has moved against the city, which stays with the world:
// what is behind it goes slower and what is in front goes faster.

class World {

    private:

        SQ15x16 backgroundX = 0;
        SQ15x16 foregroundX = 0;

        uint8_t sceneryVelocityIdxX = Constants::Player_Velocity_Stationary;
        uint8_t zapFlash = 0;

    public:

        SQ15x16 getBackgroundX()                        { return this->backgroundX; }
        SQ15x16 getForegroundX()                        { return this->foregroundX; }
        uint8_t getZapFlash()                           { return this->zapFlash; }

        void setZapFlash(uint8_t val)                   { this->zapFlash = val; }
        void decZapFlash()                              { if (this->zapFlash > 0) this->zapFlash--; }

        void init() {

            this->backgroundX = 0;
            this->foregroundX = 0;
            this->zapFlash = 0;

        }

        void scroll(SQ15x16 val) {

            this->backgroundX += val;
            this->foregroundX -= val;

            // Kept small: every layer's pattern repeats in this distance.

            if (this->backgroundX > Constants::WorldWidth)      { this->backgroundX -= Constants::WorldWidth; }
            if (this->backgroundX < -Constants::WorldWidth)     { this->backgroundX += Constants::WorldWidth; }
            if (this->foregroundX > Constants::WorldWidth)      { this->foregroundX -= Constants::WorldWidth; }
            if (this->foregroundX < -Constants::WorldWidth)     { this->foregroundX += Constants::WorldWidth; }

        }

        void update(uint8_t playerVelocityIdxX) {

            if (playerVelocityIdxX < this->sceneryVelocityIdxX)         this->sceneryVelocityIdxX--;
            else if (playerVelocityIdxX > this->sceneryVelocityIdxX)    this->sceneryVelocityIdxX++;

            this->scroll(SQ15x16(Constants::Velocity[this->sceneryVelocityIdxX]).over(32));

        }

};
