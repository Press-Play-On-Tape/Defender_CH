#pragma once

#include "Fixed.h"

constexpr uint8_t FRAME_RATE = 52;                  // the Arduboy's: 156 planes a second, 3 to a frame

constexpr int CAMERA_OFFSET_X = 58;
constexpr int CAMERA_OFFSET_X_DELTA = 8;
constexpr int CAMERA_OFFSET_X_VEL_DELTA = 25;       // 100 / the player's fastest, 4


// The screen: the panel along the top, then the world. The Arduboy's world was
// 64 rows with the panel over it. This one has 40 more rows of sky.
namespace Layout {

    constexpr int16_t Panel_Height = 16;
    constexpr int16_t World_Y = 20;                 // the screen's row of y = 0 in the world
    constexpr int16_t Horizon = 109;                // the screen's row where the ground starts
    constexpr int16_t City_Bottom = 114;
    constexpr int16_t Front_Bottom = 120;

    constexpr int16_t Radar_X = 32;                 // the window in art/Panel.png
    constexpr int16_t Radar_Y = 1;
    constexpr int16_t Radar_Width = 64;

}

namespace Constants {

    constexpr int16_t WorldWidth = 96 * 4 * 4;      // each way from the player, to where things wrap round
    constexpr SQ15x16 DecSpeed = 0.01;

    constexpr uint8_t HealthMax = 80;
    constexpr uint8_t Health_Plane = 10;
    constexpr uint8_t Health_Zap = 20;
    constexpr uint8_t Health_Bullet = 5;

    // Half as many again as on the Arduboy (10: 1, 3, 2 and 4 planes), for a sky twice as high.
    constexpr uint8_t EnemyCount = 15;
    constexpr uint8_t EnemyCount_Heart = 1;
    constexpr uint8_t EnemyCount_Mine = 5;
    constexpr uint8_t EnemyCount_Zap = 3;           // the rest are planes

    constexpr uint8_t Player_Width = 14;
    constexpr uint8_t ParticlesMax = 72;            // three explosions at once
    constexpr uint8_t ParticlesPerExplosion = 24;
    constexpr uint8_t BulletCount_Player = 5;
    constexpr uint8_t BulletCount_Enemy = 5;
    constexpr uint8_t TreasureCount = 5;
    constexpr uint8_t EnemyPickup = 192;

    // Heights in the world.
    constexpr int16_t Player_MaxY = 83;
    constexpr int16_t Enemy_MaxY = 82;
    constexpr int16_t Landing_Y = 78;               // where a plane stops to pick a treasure up
    constexpr int16_t Treasure_Y = 91;
    constexpr int16_t Ground_Y = 98;                // where sparks bounce

    constexpr uint8_t DeathSeq_ExplodePlane = 10;
    constexpr uint8_t DeathSeq_Final = 56;

    constexpr uint8_t Player_Velocity_Left_Max = 0;
    constexpr uint8_t Player_Velocity_Left_Min = 13;
    constexpr uint8_t Player_Velocity_Up_Max = 0;
    constexpr uint8_t Player_Velocity_Up_Min = 13;
    constexpr uint8_t Player_Velocity_Stationary = 14;
    constexpr uint8_t Player_Velocity_Right_Min = 15;
    constexpr uint8_t Player_Velocity_Right_Max = 28;
    constexpr uint8_t Player_Velocity_Down_Min = 15;
    constexpr uint8_t Player_Velocity_Down_Max = 28;

    // In sixteenths of a pixel a frame.
    constexpr int8_t Velocity[29] = { -32, -32, -32, -32, -32, -30, -28, -26, -23, -20, -16, -12, -8, -4, 0, 4, 8, 12, 16, 20, 23, 26, 28, 30, 32, 32, 32, 32, 32 };

    // The size of the thrust, by speed from the slowest: art/Thrust_1 to 3.
    constexpr uint8_t Thrust_Img[15] = { 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 2, 2, 2, 2 };

    // How the logo falls and bounces.
    constexpr int8_t Title_YPos[37] = { -48, -45, -42, -39, -36, -33, -30, -27, -24, -21, -18, -15, -12, -9, -6, -3, 0, 3, 6, 9, 6, 3, 1, 0, 0, 1, 3, 6, 9, 7, 6, 6, 7, 9, 8, 8, 9 };

}

struct Rect {
    int16_t x, y;
    uint8_t width, height;
};

inline bool collide(const Rect &a, const Rect &b) {
    return !(b.x >= a.x + a.width || b.x + b.width <= a.x || b.y >= a.y + a.height || b.y + b.height <= a.y);
}

int16_t rnd(int16_t lo, int16_t hi);                // lo .. hi - 1
void rndSeed(uint32_t seed);
