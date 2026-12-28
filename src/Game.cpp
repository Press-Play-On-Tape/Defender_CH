#include "Game.h"

Cookie cookie;
Player player;
Enemy enemies[Constants::EnemyCount];
Particle particles[Constants::ParticlesMax];
Bullet playerBullets[Constants::BulletCount_Player];
Bullet enemyBullets[Constants::BulletCount_Enemy];
Treasure treasures[Constants::TreasureCount];
World world;
Camera camera;
GameState gameState = GameState::SplashScreen;
uint16_t frameCount = 0;
uint32_t score = 0;
bool newHighScore = false;
Enemy *enemyPickup = nullptr;
uint8_t enemyPickupCounter = 0;


void gameSetup() {

    cookie.load();
    audioInit();

}


void gameLoop() {

    frameCount++;

    switch (gameState) {

        case GameState::SplashScreen:       splashScreen();     break;
        case GameState::Title:              title();            break;
        default:                            play();             break;

    }


    // A zap lights up the sky, twice ..

    const uint8_t flash = world.getZapFlash();
    const bool lit = flash > 8 || (flash > 0 && flash <= 4);

    if (gameState != GameState::SplashScreen) {
        for (uint8_t i = 0; i < 3; i++) {
            pal::setFx(Colour::Sky_Top + i, lit ? Palettes::Zap[i] : Palettes::Game[Colour::Sky_Top + i]);
        }
    }

}


// ----------------------------------------------------------------------------
//  The Press Play On Tape splash, in its own palette (loaded in setup()).
//
void splashScreen() {

    constexpr int16_t CentreY = 32;

    if (chgame.justPressedMask() != 0) {

        rndSeed(micros());
        pal::init(Palettes::Game);
        title_Init();
        title();
        return;

    }

    gfx_clear(Colour::Black);
    sprite4(Images::Splash_PPOT, 32, CentreY + 17);

    const uint8_t step = (frameCount / 12) % 4;

    if (step < 2) sprite4(Images::Splash_Arrow, 91, CentreY + 25);

    // The spindle turns: a dot going round, and its spokes every other step.

    static const uint8_t dots[] = { 0, 30, 31, 32 };
    if (step > 0) gfx_pixel(52, CentreY + dots[step], Colour::White);
    if (step % 2 == 1) sprite4(Images::Splash_Spindle, 45, CentreY + 28);

}


// ----------------------------------------------------------------------------
//  Random numbers (an xorshift: newlib's rand() costs flash).
//
static uint32_t rndState = 0x9E3779B9;

void rndSeed(uint32_t seed) {

    rndState = seed != 0 ? seed : 0x9E3779B9;

}

int16_t rnd(int16_t lo, int16_t hi) {

    if (lo >= hi) return lo;

    rndState ^= rndState << 13;
    rndState ^= rndState >> 17;
    rndState ^= rndState << 5;

    return lo + static_cast<int16_t>(rndState % static_cast<uint32_t>(hi - lo));

}
