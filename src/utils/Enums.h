#pragma once

#include <stdint.h>

// In the order of EFFECTS in scripts/make_sound.py.
enum class MusicSFX : uint8_t {
    SFX_Death,
    SFX_XPGain,
    SFX_Three_Dec,
    SFX_PlayerBlip,
    SFX_EnemyBlip,
    SFX_Explosion,
    SFX_DoubleBeep,
};

enum class GameState : uint8_t {
    SplashScreen,
    Title,
    Play,
    Play_EndOfGame,
    Play_Quit,
};

enum class Direction : uint8_t {
    None,
    Up,
    Right,
    Down,
    Left
};

enum class EnemyType : uint8_t {
    Heart,
    Mine,
    Plane_Start,
        Plane = Plane_Start,
        Plane_Decelerate,
        Plane_SetHeight,
        Plane_Pickup,
        Plane_Accelerate,
    Plane_End,
    Zap
};

enum class EnemyUpdate : uint8_t {
    Normal,
    Inactive,
    Treasure_PickedUp,
};

enum class PlayerUpdate : uint8_t {
    Normal,
    Dead,
};
