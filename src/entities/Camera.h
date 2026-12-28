#pragma once

#include "../utils/Constants.h"

class Camera {

    private:

        SQ15x16 x = 0;
        SQ15x16 vx = 0;

    public:

        SQ15x16 getX()                                  { return this->x; }

        void setX(SQ15x16 val)                          { this->x = val; }
        void setVelocityX(SQ15x16 val)                  { this->vx = val; }
        void incX(SQ15x16 val)                          { this->x += val; }

        // A spring towards a place: the Arduboy's, with omega 30, zeta 1 and dt
        // 0.007. Its products are worked out here, as 900 * the distance could
        // overflow.

        void moveTowards(SQ15x16 target) {

            const SQ15x16 dv = ((target - this->x) * 6.3) - (this->vx * 0.42);

            this->x += this->vx * 0.007;
            this->vx += dv;

        }

};
