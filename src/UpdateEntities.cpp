#include "Game.h"


void updatePlayer() {

    if (player.update(frameCount) == PlayerUpdate::Dead) {

        gameState = GameState::Play_EndOfGame;
        launchParticles(player.getX().getInteger() + 6, player.getY().getInteger() + 6);
        playSFX(MusicSFX::SFX_Death);

        if (score > cookie.highScore) {

            cookie.highScore = score;
            cookie.saveCookie();
            newHighScore = true;

        }

    }

}


// The view looks ahead of the player, further the faster they go ..

void updateCamera() {

    SQ15x16 target = player.getX() - CAMERA_OFFSET_X + (player.getVelocityX() * CAMERA_OFFSET_X_VEL_DELTA);

    if (player.getDirectionX() == Direction::Right) {
        target += CAMERA_OFFSET_X_DELTA;
    }
    else {
        target -= CAMERA_OFFSET_X_DELTA;
    }

    camera.moveTowards(target);

}


static void explode(Enemy &enemy) {

    enemy.setImageIdx(1);
    launchParticles(enemy.getX().getInteger() + (enemy.isPlane() ? 10 : 4), enemy.getY().getInteger() + 6);
    playSFX(MusicSFX::SFX_Explosion);

}


void updatePlayerBullet(Bullet &bullet) {

    if (!bullet.isActive()) return;

    bullet.update(player.getX().getInteger());

    for (Enemy &enemy : enemies) {

        if (!enemy.isActive() || enemy.getImageIdx() != 0 || !collide(bullet.getRect(), enemy.getRect())) continue;

        bullet.setActive(false);
        explode(enemy);

        if (enemy.isPlane()) {
            score += 25;
        }
        else if (enemy.getEnemyType() == EnemyType::Mine) {
            score += 10;
        }
        else if (enemy.getEnemyType() == EnemyType::Zap) {
            player.decHealth(Constants::Health_Zap);
            world.setZapFlash(11);
        }

        return;

    }

}


void updateEnemyBullet(Bullet &bullet) {

    if (!bullet.isActive()) return;

    bullet.update(player.getX().getInteger());

    if (gameState == GameState::Play && collide(bullet.getRect(), player.getRect())) {

        bullet.setActive(false);
        launchParticles(player.getX().getInteger() + 8, player.getY().getInteger() + 6);
        player.decHealth(Constants::Health_Bullet);
        playSFX(MusicSFX::SFX_Explosion);

    }

}


// Something that has gone out of the radar comes in at its other side ..

template <class T> static void wrap(T &thing) {

    const SQ15x16 diffX = thing.getX() - player.getX();

    if (diffX < -Constants::WorldWidth) thing.incX(2 * Constants::WorldWidth);
    if (diffX > Constants::WorldWidth) thing.incX(-2 * Constants::WorldWidth);

}


static void hitPlayer(Enemy &enemy) {

    if (enemy.getEnemyType() == EnemyType::Heart) {

        player.incHealth(rnd(Constants::HealthMax / 2, Constants::HealthMax + 1));
        enemy.setImageIdx(11);
        playSFX(MusicSFX::SFX_XPGain);
        return;

    }

    player.decHealth(Constants::Health_Plane);
    if (enemy.getEnemyType() == EnemyType::Zap) world.setZapFlash(11);
    explode(enemy);

}


static void relaunchEnemy(Enemy &enemy) {

    const bool left = rnd(0, 2) == 0;

    enemy.setDirection(left ? Direction::Left : Direction::Right);
    enemy.setX(left ? player.getX() + Constants::WorldWidth - 10 : player.getX() - Constants::WorldWidth + 10);


    // A plane may have been landing or picking up: it starts afresh. The rest come back as they were.

    if (enemy.isPlane()) enemy.setEnemyType(EnemyType::Plane);

    enemy.setActive(true);
    enemy.setImageIdx(0);
    enemy.setY(rnd(0, Constants::Enemy_MaxY));
    enemy.setSpeed(SQ15x16(rnd(12, 24)).over(8));

}


void updateEnemy(Enemy &enemy) {

    if (!enemy.isActive()) return;

    const EnemyUpdate status = enemy.update();

    if (status == EnemyUpdate::Inactive) {

        if (&enemy == enemyPickup) {
            enemyPickup = nullptr;
            enemyPickupCounter = 0;
        }

        relaunchEnemy(enemy);
        return;

    }

    wrap(enemy);

    if (gameState == GameState::Play && enemy.getImageIdx() == 0 && collide(player.getRect(), enemy.getRect())) {
        hitPlayer(enemy);
    }

    if (status == EnemyUpdate::Treasure_PickedUp) {

        enemyPickup = nullptr;

        player.decTreasureCount();
        player.setTreasureBlink(128);

        if (player.getTreasureCount() == 0 && !player.getDeathSeq()) player.setDeathSeq(true);

        playSFX(MusicSFX::SFX_Three_Dec);

    }

}


void updateTreasures() {

    for (Treasure &treasure : treasures) {
        if (treasure.isActive()) wrap(treasure);
    }

}


// ----------------------------------------------------------------------------
//  Does this plane go down for a treasure? It does if it would come to a stop
//  about over one: that takes it 18 to 22 frames' flight.
//
void testForTreasures(Enemy &enemy) {

    const SQ15x16 playerDiff = player.getX() - enemy.getX();

    if (playerDiff < -300 || playerDiff > 300) return;
    if (!enemy.isActive() || enemy.getImageIdx() != 0) return;

    const bool right = enemy.getDirection() == Direction::Right;

    for (Treasure &treasure : treasures) {

        if (!treasure.isActive()) continue;

        const SQ15x16 distance = right ? treasure.getX() - enemy.getX() : enemy.getX() - treasure.getX();

        if (distance < (right ? 0 : 10) || distance > (right ? 60 : 50)) continue;

        if (distance >= enemy.getSpeed() * 18 && distance <= enemy.getSpeed() * 22) {

            enemy.setEnemyType(EnemyType::Plane_Decelerate);
            enemy.setTreasure(&treasure);
            enemyPickup = &enemy;
            enemyPickupCounter = Constants::EnemyPickup;
            playSFX(MusicSFX::SFX_DoubleBeep);
            return;

        }

    }

}


void launchEnemy(Enemy &enemy) {

    enemy.setActive(true);
    enemy.setImageIdx(0);
    enemy.setDirection(rnd(0, 2) == 0 ? Direction::Left : Direction::Right);
    enemy.setY(rnd(0, Constants::Enemy_MaxY));
    enemy.setSpeed(SQ15x16(rnd(12, 24)).over(8));


    // Either side, out of sight of where the player starts ..

    if (rnd(0, 2) == 0) {
        enemy.setX(rnd(-Constants::WorldWidth + 100, -50));
    }
    else {
        enemy.setX(rnd(160, Constants::WorldWidth - 100));
    }

}


// ----------------------------------------------------------------------------
//  An explosion: the next few sparks of the ring, so that others carry on ..
//
void launchParticles(int16_t x, int16_t y) {

    static const uint8_t colours[] = { Colour::White, Colour::Yellow, Colour::Orange, Colour::Red };
    static uint8_t next = 0;

    for (uint8_t i = 0; i < Constants::ParticlesPerExplosion; i++) {

        Particle &particle = particles[next];
        next = (next + 1) % Constants::ParticlesMax;

        particle.x = x;
        particle.y = y;
        particle.vx = SQ15x16(rnd(-22, 23)).over(16);
        particle.vy = SQ15x16(rnd(-26, 9)).over(16);
        particle.counter = rnd(20, 70);
        particle.size = rnd(1, 3);
        particle.colour = colours[rnd(0, 4)];

    }

}

void updateParticles() {

    for (Particle &particle : particles) particle.update();

}
