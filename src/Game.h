#pragma once

#include <Arduino.h>
#include <CHGame.h>
#include <CHGfx.h>

#include "entities/Entities.h"
#include "images/Images.h"
#include "utils/Constants.h"
#include "utils/Enums.h"
#include "utils/Palettes.h"
#include "Text.h"

// The game's state (Game.cpp), as on the Arduboy.
extern Cookie cookie;
extern Player player;
extern Enemy enemies[Constants::EnemyCount];
extern Particle particles[Constants::ParticlesMax];
extern Bullet playerBullets[Constants::BulletCount_Player];
extern Bullet enemyBullets[Constants::BulletCount_Enemy];
extern Treasure treasures[Constants::TreasureCount];
extern World world;
extern Camera camera;
extern GameState gameState;
extern uint16_t frameCount;
extern uint32_t score;
extern bool newHighScore;
extern Enemy *enemyPickup;                          // the plane that is after a treasure
extern uint8_t enemyPickupCounter;                  // how long its sign still shows

// Game.cpp
void gameSetup();
void gameLoop();
void splashScreen();

// Title.cpp
void title_Init();
void title();

// Play.cpp
void play_Init();
void play();

// UpdateEntities.cpp
void updatePlayer();
void updateCamera();
void updatePlayerBullet(Bullet &bullet);
void updateEnemyBullet(Bullet &bullet);
void updateEnemy(Enemy &enemy);
void updateTreasures();
void updateParticles();
void testForTreasures(Enemy &enemy);
void launchEnemy(Enemy &enemy);
void launchParticles(int16_t x, int16_t y);
void playerFireBullet();
void enemyFireBullet();
void wrapWorld();

// Render.cpp
void renderScenery();
void renderFront();
void renderEnemies();
void renderPlay();

// Sound.cpp
void audioInit();
void applyMusic();
void playSFX(MusicSFX sfx);
