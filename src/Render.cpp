#include "Game.h"

using Layout::World_Y;

namespace {

    // The remainder of a division, from 0 up for negative numbers too.
    int16_t mod(int16_t a, int16_t b) {

        const int16_t r = a % b;
        return r < 0 ? r + b : r;

    }

    void drawSprite(const uint8_t *image, int16_t x, int16_t y, bool flip = false) {

        if (x >= GFX_W || x + gfx_sprite4W(image) <= 0) return;
        sprite4(image, x, y, nullptr, 256, flip ? SPR_FLIP_H : 0);

    }

    // Something in the world.
    void drawInWorld(const uint8_t *image, SQ15x16 x, SQ15x16 y, bool flip = false, int16_t dx = 0, int16_t dy = 0) {

        drawSprite(image, (x - camera.getX()).getInteger() + dx, y.getInteger() + World_Y + dy, flip);

    }

    // One picture over and over, standing on a row of the screen.
    void drawLayer(const uint8_t *image, int16_t x, int16_t bottom) {

        const int16_t w = gfx_sprite4W(image);

        for (x = mod(x, w) - w; x < GFX_W; x += w) drawSprite(image, x, bottom - gfx_sprite4H(image));

    }

    // Four pictures in turn, 96 pixels apart, in the Arduboy's order.
    void drawPanels(const uint8_t * const images[4], int16_t x, int16_t bottom) {

        const int16_t at = mod(x, 384);
        uint8_t image = 3 - (at / 96);

        for (x = (at % 96) - 96; x < GFX_W; x += 96) {
            image = (image + 1) % 4;
            drawSprite(images[image], x, bottom - gfx_sprite4H(images[image]));
        }

    }

}


// ----------------------------------------------------------------------------
//  The sky, and behind to front: the stars and moon, which stay put, the
//  mountains, the trees, and the city, which goes with the world ..
//
void renderScenery() {

    uint32_t *out = reinterpret_cast<uint32_t *>(gfx_fb);
    const uint32_t *in = Images::Sky;

    for (uint16_t i = 0; i < Layout::Panel_Height * GFX_FB_STRIDE / 4; i++) *out++ = 0;

    for (uint8_t y = 0; y < Images::Sky_Height; y++, in += Images::Sky_Words) {
        for (uint8_t i = 0; i < GFX_FB_STRIDE / 4; i++) *out++ = in[i % Images::Sky_Words];
    }

    const int16_t cam = camera.getX().getInteger();
    const int16_t behind = (world.getBackgroundX() - camera.getX()).getInteger();

    drawSprite(Images::Stars, 0, Layout::Panel_Height + 2);
    drawSprite(Images::Moon, 99, 24);
    drawLayer(Images::Mountains, behind >> 2, Layout::Horizon);
    drawLayer(Images::Treeline, behind, Layout::Horizon);
    drawPanels(Images::City, -cam, Layout::City_Bottom);

}


// The buildings nearest us, over everything in the world ..

void renderFront() {

    drawPanels(Images::Front, (world.getForegroundX() - camera.getX()).getInteger(), Layout::Front_Bottom);

}


void renderEnemies() {

    for (Enemy &enemy : enemies) {

        if (!enemy.isActive()) continue;

        const uint8_t frame = enemy.getImageIdx() / 3;          // 0 whole, 1 to 3 coming apart
        const bool flip = enemy.getDirection() == Direction::Right;

        switch (enemy.getEnemyType()) {

            case EnemyType::Heart:
                drawInWorld(Images::Heart[(frameCount / 12) % 4], enemy.getX(), enemy.getY());
                break;

            case EnemyType::Mine:
                drawInWorld(Images::Mine[frame], enemy.getX(), enemy.getY());
                break;

            case EnemyType::Zap:
                drawInWorld(Images::Zap[frame], enemy.getX(), enemy.getY());
                break;

            default:

                if (enemy.getEnemyType() == EnemyType::Plane_Pickup && frame == 0) {
                    drawInWorld(Images::Beam[enemy.getPickupImageIdx()], enemy.getX(), enemy.getY(), flip);
                }

                drawInWorld(Images::Plane[frame], enemy.getX(), enemy.getY(), flip);
                break;

        }

    }

}


static void renderTreasures() {

    for (Treasure &treasure : treasures) {

        if (!treasure.isActive()) continue;

        const uint8_t lift = enemyPickup != nullptr && enemyPickup->getTreasure() == &treasure ? enemyPickup->getLift() : 0;
        drawInWorld(Images::Gem[(frameCount / 12) % 4], treasure.getX(), treasure.getY(), false, 0, -lift);

    }

}


static void renderPlayer() {

    const bool right = player.getDirectionX() == Direction::Right;
    const uint8_t idx = player.getVelocityIdxX();
    const uint8_t speed = idx > Constants::Player_Velocity_Stationary ? idx - Constants::Player_Velocity_Stationary
                                                                      : Constants::Player_Velocity_Stationary - idx;

    // Turning round, slowest to fastest: to the front, then two steps to the side ..

    const uint8_t *image = speed == 0 ? Images::Player_Front : speed == 1 ? Images::Player_Slow : speed == 2 ? Images::Player_Medium : Images::Player_Fast;

    if (speed > 0) {
        const int16_t behind = speed <= 2 ? 8 : 16;
        const uint8_t *thrust = Images::Thrust[Constants::Thrust_Img[speed]][(frameCount % 9) / 3];
        drawInWorld(thrust, player.getX(), player.getY(), right, right ? -behind : behind, 3);
    }

    drawInWorld(image, player.getX(), player.getY(), right);

}


static void renderParticles() {

    for (const Particle &particle : particles) {

        if (!particle.isActive()) continue;
        gfx_fillRect((particle.x - camera.getX()).getInteger(), particle.y.getInteger() + World_Y, particle.size, particle.size, particle.colour);

    }

}


// ----------------------------------------------------------------------------
//  Along the top: health over treasures, the radar, and the score over the
//  high score ..
//
static void renderPanel() {

    using namespace Layout;

    sprite4(Images::Panel, 0, 0);


    // Health, two steps to a heart. It blinks when hurt, and all the time when low.

    const uint8_t health = (player.getHealth() + 7) / 8;
    const bool low = player.getHealth() < 16;
    const bool show = low ? (frameCount % 32) < 16 : (player.getHealthBlink() / 16) % 2 == 0;

    for (uint8_t i = 0; i < 5; i++) {

        const bool full = show && health >= (i * 2) + 2;
        const bool half = show && health == (i * 2) + 1;

        sprite4(full ? Images::Heart_Full : half ? Images::Heart_Half : Images::Heart_Empty, 1 + (i * 6), 2);
        sprite4(i < player.getTreasureCount() || (player.getTreasureBlink() / 16) % 2 == 1 ? Images::Gem_Full : Images::Gem_Empty, 1 + (i * 6), 9);

    }

    Text::right(128, 1, score, Colour::White);
    Text::right(128, 8, score > cookie.highScore ? score : cookie.highScore, Colour::Slate);


    // The radar: the whole world, the player in the middle ..

    const int16_t left = Radar_X, middle = Radar_X + (Radar_Width / 2);

    auto dot = [&](SQ15x16 x, SQ15x16 y, uint8_t size, uint8_t colour) {

        const int16_t dx = middle + ((x - player.getX()).getInteger() / 48);
        const int16_t dy = Radar_Y + 1 + ((y.getInteger() * 10) / Constants::Treasure_Y);
        if (dx >= left && dx + size <= left + Radar_Width) gfx_fillRect(dx, dy, size, 1, colour);

    };

    for (Enemy &enemy : enemies) {

        if (!enemy.isActive()) continue;

        const EnemyType type = enemy.getEnemyType();
        const bool thief = &enemy == enemyPickup;

        dot(enemy.getX(), enemy.getY(), thief ? 2 : 1,
            thief && frameCount % 16 < 8 ? Colour::White : enemy.isPlane() ? Colour::Green : type == EnemyType::Heart ? Colour::Red
                                                                        : type == EnemyType::Zap ? Colour::Yellow : Colour::Silver);

    }

    if (frameCount % 64 < 44) {
        for (Treasure &treasure : treasures) {
            if (treasure.isActive()) dot(treasure.getX(), treasure.getY(), 1, Colour::Cyan);
        }
    }

    if (gameState != GameState::Play_EndOfGame) dot(player.getX(), player.getY(), 2, Colour::White);

    if (enemyPickup != nullptr && frameCount % 32 < 16) {

        const bool toLeft = enemyPickup->getX() < player.getX();
        sprite4(Images::Arrow, toLeft ? left + 1 : left + Radar_Width - 4, 5, nullptr, 256, toLeft ? 0 : SPR_FLIP_H);

    }

}


void renderPlay() {

    renderScenery();

    if (gameState != GameState::Play_EndOfGame) {

        for (Bullet &bullet : playerBullets) {
            if (bullet.isActive()) drawInWorld(Images::Bullet_Player, bullet.getX(), bullet.getY(), bullet.getDirection() == Direction::Right);
        }

    }

    for (Bullet &bullet : enemyBullets) {
        if (bullet.isActive()) drawInWorld(Images::Bullet_Enemy, bullet.getX(), bullet.getY(), bullet.getDirection() == Direction::Right);
    }

    renderTreasures();
    if (gameState != GameState::Play_EndOfGame) renderPlayer();
    renderEnemies();
    renderFront();
    renderParticles();

    if (gameState == GameState::Play_EndOfGame) {

        const uint8_t idx = player.getDeathSeqIdx();

        if (idx >= 20) {
            drawSprite(Images::Game_Over, 0, (Constants::Title_YPos[idx - 20] * 3 / 2) + 24);
        }

        if (idx == Constants::DeathSeq_Final) {
            if (newHighScore) Text::centre(76, "NEW HIGH SCORE!", Colour::Yellow);
            if (frameCount % 64 < 44) Text::centre(88, "PRESS A", Colour::White);
        }

    }
    else if (gameState == GameState::Play_Quit) {

        drawSprite(Images::Abandon, (GFX_W - gfx_sprite4W(Images::Abandon)) / 2, 48);
        Text::centre(68, "A: YES    B: NO", Colour::White);

    }
    else if (enemyPickupCounter > 0 && enemyPickup != nullptr) {

        const uint8_t *image = Images::Landing[enemyPickup->getX() < player.getX() ? 0 : 1][frameCount % 32 < 16];
        drawSprite(image, (GFX_W - gfx_sprite4W(image)) / 2, 19);

    }

    renderPanel();

}
