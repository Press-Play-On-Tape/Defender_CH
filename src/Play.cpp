#include "Game.h"


void play_Init() {

    player.init();

    for (uint8_t i = 0; i < Constants::EnemyCount; i++) {

        Enemy &enemy = enemies[i];

        launchEnemy(enemy);

        if (i < Constants::EnemyCount_Heart) {
            enemy.setEnemyType(EnemyType::Heart);
        }
        else if (i < Constants::EnemyCount_Heart + Constants::EnemyCount_Mine) {
            enemy.setEnemyType(EnemyType::Mine);
        }
        else if (i < Constants::EnemyCount_Heart + Constants::EnemyCount_Mine + Constants::EnemyCount_Zap) {
            enemy.setEnemyType(EnemyType::Zap);
        }
        else {
            enemy.setEnemyType(EnemyType::Plane);
        }

    }

    for (Particle &particle : particles) particle.counter = 0;
    for (Bullet &bullet : playerBullets) bullet.setActive(false);
    for (Bullet &bullet : enemyBullets) bullet.setActive(false);

    for (uint8_t i = 0; i < Constants::TreasureCount; i++) {

        treasures[i].setActive(true);
        treasures[i].setX(5 + (i * 200));
        treasures[i].setY(Constants::Treasure_Y);

    }

    gameState = GameState::Play;
    chgame.clearButtonState();                      // the press that got here does nothing more
    score = 0;
    newHighScore = false;
    enemyPickup = nullptr;
    enemyPickupCounter = 0;

    camera.setX(0);
    camera.setVelocityX(0);
    world.init();

}


// Everything that carries on with or without the player ..

static void updateWorld() {

    if (enemyPickupCounter > 0) enemyPickupCounter--;

    updatePlayer();
    updateCamera();
    world.update(player.getVelocityIdxX());
    world.decZapFlash();

    updateTreasures();
    wrapWorld();

    for (Bullet &bullet : playerBullets) updatePlayerBullet(bullet);
    for (Bullet &bullet : enemyBullets) updateEnemyBullet(bullet);

    for (Enemy &enemy : enemies) {

        updateEnemy(enemy);

        if (gameState == GameState::Play && enemyPickup == nullptr && enemy.getEnemyType() == EnemyType::Plane && frameCount % 4 == 0) {
            testForTreasures(enemy);
        }

    }

    updateParticles();
    player.decHealthBlink();
    player.decTreasureBlink();

}


static void play_Update() {

    switch (gameState) {

        case GameState::Play:

            if (frameCount % 512 == 0) score++;

            if (chgame.justPressed(B_BUTTON | START_BUTTON | SELECT_BUTTON)) {
                gameState = GameState::Play_Quit;
                break;
            }

            enemyFireBullet();
            if (chgame.justPressed(A_BUTTON)) playerFireBullet();

            if (frameCount % 4 == 0) {

                if (chgame.pressed(LEFT_BUTTON)) {
                    player.accelerateX(Direction::Left);
                }
                else if (chgame.pressed(RIGHT_BUTTON)) {
                    player.accelerateX(Direction::Right);
                }
                else if (frameCount % 8 == 0) {
                    player.deccelerateX();
                }

                if (chgame.pressed(UP_BUTTON)) {
                    player.accelerateY(Direction::Up);
                }
                else if (chgame.pressed(DOWN_BUTTON)) {
                    player.accelerateY(Direction::Down);
                }
                else if (frameCount % 8 == 0) {
                    player.deccelerateY();
                }

            }

            updateWorld();
            break;

        case GameState::Play_EndOfGame:

            if (chgame.justPressed(A_BUTTON | START_BUTTON) && player.getDeathSeqIdx() == Constants::DeathSeq_Final) {
                title_Init();
                break;
            }

            if (frameCount % 4 == 0) player.deccelerateX();

            updateWorld();
            break;

        case GameState::Play_Quit:

            if (chgame.justPressed(A_BUTTON)) {

                if (score > cookie.highScore) {
                    cookie.highScore = score;
                    cookie.saveCookie();
                }

                title_Init();

            }
            else if (chgame.justPressed(B_BUTTON | START_BUTTON | SELECT_BUTTON)) {
                gameState = GameState::Play;
            }

            break;

        default:
            break;

    }

}


void play() {

    play_Update();

    if (gameState == GameState::Title) {
        title();
        return;
    }

    renderPlay();

}


void playerFireBullet() {


    // Cannot fire a bullet when facing the screen, or once done for ..

    if (player.getVelocityIdxX() == Constants::Player_Velocity_Stationary || player.getDeathSeq()) return;

    for (Bullet &bullet : playerBullets) {

        if (!bullet.isActive()) {

            const bool right = player.getDirectionX() == Direction::Right;

            playSFX(MusicSFX::SFX_PlayerBlip);
            bullet.setActive(true);
            bullet.setY(player.getY() + 6);
            bullet.setX(right ? player.getX() + Constants::Player_Width : player.getX() - 2);
            bullet.setDirection(right ? Direction::Right : Direction::Left);
            return;

        }

    }

}


void enemyFireBullet() {

    if (rnd(0, 16) != 0) return;

    for (Bullet &bullet : enemyBullets) {

        if (bullet.isActive()) continue;


        // Any of the planes. (The Arduboy's could pick one past the last.)

        constexpr uint8_t first = Constants::EnemyCount_Heart + Constants::EnemyCount_Mine + Constants::EnemyCount_Zap;
        Enemy &enemy = enemies[rnd(first, Constants::EnemyCount)];

        if (!enemy.isActive() || enemy.getImageIdx() != 0) return;

        const SQ15x16 xDiff = enemy.getX() - player.getX();
        const bool right = enemy.getDirection() == Direction::Right;

        if (xDiff > -100 && xDiff < 100) playSFX(MusicSFX::SFX_EnemyBlip);

        bullet.setActive(true);
        bullet.setY(enemy.getY() + 4);
        bullet.setX(right ? enemy.getX() + Constants::Player_Width : enemy.getX() - 2);
        bullet.setDirection(right ? Direction::Right : Direction::Left);
        return;

    }

}


void wrapWorld() {

    SQ15x16 offset = 0;

    if (player.getX() < -Constants::WorldWidth) {
        offset = Constants::WorldWidth;
    }
    else if (player.getX() > Constants::WorldWidth) {
        offset = -Constants::WorldWidth;
    }
    else {
        return;
    }

    player.incX(offset);
    camera.incX(offset);

    for (Enemy &enemy : enemies) enemy.incX(offset);
    for (Bullet &bullet : playerBullets) bullet.incX(offset);
    for (Bullet &bullet : enemyBullets) bullet.incX(offset);
    for (Treasure &treasure : treasures) treasure.incX(offset);
    for (Particle &particle : particles) particle.x += offset;

}
