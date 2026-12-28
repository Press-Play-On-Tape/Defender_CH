#include "Game.h"

namespace {

    enum : uint8_t { Menu_Play, Menu_Music, Menu_SFX, Menu_Items };

    uint8_t menu = Menu_Play;
    uint8_t titleCounter = 0;

}


void title_Init() {

    gameState = GameState::Title;
    chgame.clearButtonState();                      // the press that got here does nothing more
    menu = Menu_Play;
    titleCounter = 0;
    enemyPickup = nullptr;
    enemyPickupCounter = 0;

    world.init();
    camera.setX(0);
    camera.setVelocityX(0);
    player.init();

    for (Enemy &enemy : enemies) {
        launchEnemy(enemy);
        enemy.setEnemyType(EnemyType::Plane);
    }

    for (Particle &particle : particles) particle.counter = 0;

}


static void title_Update() {

    if (titleCounter < 72) titleCounter++;

    if (chgame.justPressed(UP_BUTTON))      menu = (menu + Menu_Items - 1) % Menu_Items;
    if (chgame.justPressed(DOWN_BUTTON))    menu = (menu + 1) % Menu_Items;

    const bool choose = chgame.justPressed(A_BUTTON | START_BUTTON);
    const bool change = choose || chgame.justPressed(LEFT_BUTTON | RIGHT_BUTTON);

    if (menu == Menu_Play && choose) {
        play_Init();
        return;
    }

    if (menu == Menu_Music && change) {
        cookie.music = !cookie.music;
        cookie.saveCookie();
        applyMusic();
    }

    if (menu == Menu_SFX && change) {
        cookie.sfx = !cookie.sfx;
        cookie.saveCookie();
        playSFX(MusicSFX::SFX_PlayerBlip);
    }


    // The world goes slowly by, with planes about ..

    player.incX(0.5);
    camera.incX(0.5);
    world.scroll(0.25);
    wrapWorld();

    for (Enemy &enemy : enemies) updateEnemy(enemy);

}


void title() {

    title_Update();

    if (gameState != GameState::Title) {            // PLAY was chosen
        play();
        return;
    }

    renderScenery();
    renderEnemies();
    renderFront();

    sprite4(Images::Title_Logo, 0, (Constants::Title_YPos[titleCounter / 2] * 3 / 2) + 9);

    static const char * const items[] = { "PLAY", "MUSIC", "EFFECTS" };

    for (uint8_t i = 0; i < Menu_Items; i++) {

        const int16_t y = 66 + (i * 10);
        const uint8_t colour = i == menu ? Colour::White : Colour::Silver;

        if (i == menu) sprite4(Images::Arrow, 35, y, nullptr, 256, SPR_FLIP_H);
        Text::draw(42, y, items[i], colour);

        if (i != Menu_Play) {
            const bool on = i == Menu_Music ? cookie.music : cookie.sfx;
            Text::draw(80, y, on ? "ON" : "OFF", on ? Colour::Yellow : Colour::Silver);
        }

    }

    gfx_fillRect(0, 0, GFX_W, Layout::Panel_Height, Colour::Black);
    Text::draw(3, 5, "HIGH SCORE", Colour::Silver);
    Text::right(126, 5, cookie.highScore, Colour::Yellow);

    gfx_fillRect(0, 119, GFX_W, 9, Colour::Black);
    Text::centre(120, "2024 PRESS PLAY ON TAPE", Colour::Silver);

}
