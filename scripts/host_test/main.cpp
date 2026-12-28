// Plays Defender on this computer (not the board): an autopilot that presses the
// game's own buttons through every screen and rule, saving a frame of each to
// shots/*.ppm (run.sh); or, given a seed and a number, that many frames of
// random buttons. The state is checked every frame, and it stops on undefined behaviour
// (UBSan), a sprite or colour out of place, or anything that goes wrong.
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string>
#include <set>
#include "CHGame.h"
#define private public                     // the harness looks at the game's state
#include "src/Game.h"
#undef private

HostChGame chgame;
alignas(4) uint8_t gfx_fb[GFX_FB_STRIDE * GFX_H];
int audio::sfxCount = 0, audio::melodies = 0; bool audio::music_ = false, audio::on_ = true;
int save::stores = 0; uint8_t save::data[save::MAX_DATA]; bool save::have = false;
uint16_t pal::current[16];
uint32_t micros() { static uint32_t t = 12345; return t += 25013; }


// --- the framebuffer --------------------------------------------------------------

void gfx_pixel(int x, int y, uint8_t c) {
    if (c > 15) { fprintf(stderr, "bad colour %d\n", c); abort(); }
    if (c == 15) { fprintf(stderr, "drew the clear colour (15) at %d, %d\n", x, y); abort(); }
    if (x < 0 || y < 0 || x >= GFX_W || y >= GFX_H) return;
    uint8_t &b = gfx_fb[y * GFX_FB_STRIDE + x / 2];
    b = (x & 1) ? (b & 0x0F) | (c << 4) : (b & 0xF0) | c;
}
static uint8_t px(int x, int y) { uint8_t b = gfx_fb[y * GFX_FB_STRIDE + x / 2]; return (x & 1) ? b >> 4 : b & 15; }
void remapRect(int x, int y, int w, int h, const uint8_t *remap) {
    for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++)
        if (i >= 0 && j >= 0 && i < GFX_W && j < GFX_H) gfx_pixel(i, j, remap[px(i, j)]);
}
void gfx_clear(uint8_t c) { memset(gfx_fb, c | (c << 4), sizeof gfx_fb); }
void gfx_hline(int x, int y, int w, uint8_t c) { for (int i = 0; i < w; i++) gfx_pixel(x + i, y, c); }
void gfx_vline(int x, int y, int h, uint8_t c) { for (int i = 0; i < h; i++) gfx_pixel(x, y + i, c); }
void gfx_fillRect(int x, int y, int w, int h, uint8_t c) { for (int j = 0; j < h; j++) gfx_hline(x, y + j, w, c); }
void sprite4(const uint8_t *spr, int x, int y, const uint8_t *remap, int, uint8_t flip) {
    if (!spr) { fprintf(stderr, "drew a null sprite at %d, %d\n", x, y); abort(); }
    int w = spr[0], h = spr[1]; const uint8_t *p = spr + 2;
    for (int r = 0; r < h; r++) {
        int runs = *p++, col = 0;
        for (int k = 0; k < runs; k++) {
            uint8_t b = *p++; int len = (b >> 4) + 1, c = b & 15;
            if (c != 15) for (int i = 0; i < len; i++) {
                int xx = (flip & SPR_FLIP_H) ? x + w - 1 - (col + i) : x + col + i;
                gfx_pixel(xx, y + r, remap ? remap[c] : c);
            }
            col += len;
        }
        if (col > w) { fprintf(stderr, "sprite row %d is %d wide, not %d\n", r, col, w); abort(); }
    }
}

// CHGame's 3 x 5 font (Draw.cpp).
static const uint8_t F35[][3] = {
    {0x00,0x17,0x00},{0x03,0x00,0x03},{0x1F,0x0A,0x1F},{0x12,0x1F,0x09},{0x19,0x04,0x13},{0x0A,0x15,0x1A},{0x00,0x03,0x00},{0x00,0x0E,0x11},
    {0x11,0x0E,0x00},{0x0A,0x04,0x0A},{0x04,0x0E,0x04},{0x20,0x10,0x00},{0x04,0x04,0x04},{0x00,0x10,0x00},{0x18,0x06,0x01},{0x1F,0x11,0x1F},
    {0x12,0x1F,0x10},{0x1D,0x15,0x17},{0x11,0x15,0x1F},{0x07,0x04,0x1F},{0x17,0x15,0x1D},{0x1F,0x15,0x1D},{0x01,0x01,0x1F},{0x1F,0x15,0x1F},
    {0x17,0x15,0x1F},{0x0A,0x00,0x00},{0x20,0x1A,0x00},{0x04,0x0A,0x11},{0x0A,0x0A,0x0A},{0x11,0x0A,0x04},{0x02,0x29,0x06},{0x00,0x00,0x00},
    {0x1F,0x05,0x1F},{0x1F,0x15,0x1B},{0x1F,0x11,0x11},{0x1F,0x11,0x0E},{0x1F,0x15,0x11},{0x1F,0x05,0x01},{0x1F,0x11,0x1D},{0x1F,0x04,0x1F},
    {0x00,0x1F,0x00},{0x10,0x10,0x1F},{0x1F,0x04,0x1B},{0x1F,0x10,0x10},{0x1F,0x06,0x1F},{0x1F,0x01,0x1F},{0x1F,0x11,0x1F},{0x1F,0x05,0x07},
    {0x1F,0x31,0x1F},{0x1F,0x05,0x1B},{0x17,0x15,0x1D},{0x01,0x1F,0x01},{0x1F,0x10,0x1F},{0x0F,0x10,0x0F},{0x1F,0x0C,0x1F},{0x1B,0x04,0x1B},
    {0x07,0x1C,0x07},{0x19,0x15,0x13},
};
int text35(int x, int y, const char *s, uint8_t c) {
    int x0 = x;
    for (; *s; s++) {
        char ch = *s;
        if (ch >= 'a' && ch <= 'z') ch -= 32;
        if (ch >= '!' && ch <= 'Z')
            for (int i = 0; i < 3; i++) for (int r = 0; r < 6; r++) if (F35[ch - '!'][i] >> r & 1) gfx_pixel(x + i, y + r, c);
        x += 4;
    }
    return x - x0;
}
const uint8_t *glyph35(char ch) { return ch >= '!' && ch <= 'Z' ? F35[ch - '!'] : nullptr; }
int text35Width(const char *s) { int w = strlen(s) * 4; return w ? w - 1 : 0; }

void gfx_line(int x0, int y0, int x1, int y1, uint8_t c) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (;;) {
        gfx_pixel(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * e;
        if (e2 >= dy) { e += dy; x0 += sx; }
        if (e2 <= dx) { e += dx; y0 += sy; }
    }
}
void gfx_scroll(int y, int h, int dx, int dy, int) {
    static uint8_t was[GFX_FB_STRIDE * GFX_H]; memcpy(was, gfx_fb, sizeof was);
    for (int j = y; j < y + h; j++) for (int i = 0; i < GFX_W; i++) {
        int a = i - dx, b = j - dy;
        if (a < 0 || a >= GFX_W || b < y || b >= y + h) continue;
        uint8_t v = was[b * GFX_FB_STRIDE + a / 2]; gfx_pixel(i, j, (a & 1) ? v >> 4 : v & 15);
    }
}
void panel(int x, int y, int w, int h, uint8_t, uint8_t fill, uint8_t edge) {
    gfx_fillRect(x + 1, y, w - 2, h, edge); gfx_fillRect(x, y + 1, w, h - 2, edge); gfx_fillRect(x + 1, y + 1, w - 2, h - 2, fill);
}
int text35s(int x, int y, const char *s, uint8_t c, uint8_t shade) { text35(x + 1, y + 1, s, shade); return text35(x, y, s, c); }
void text35x2s(int x, int y, const char *s, uint8_t c, uint8_t shade) {
    for (int pass = 0; pass < 2; pass++) for (int k = 0; s[k]; k++) {
        const uint8_t *g = glyph35(s[k]); if (!g) continue;
        for (int i = 0; i < 3; i++) for (int r = 0; r < 6; r++) if (g[i] >> r & 1) gfx_fillRect(x + k * 8 + i * 2 + 1 - pass, y + r * 2 + 1 - pass, 2, 2, pass ? c : shade);
    }
}
int fx::isin(int a) { return (int)lround(sin((a & 255) * M_PI / 128) * 256); }

static std::set<std::string> taken;
static void shot(const std::string &name) {
    if (!taken.insert(name).second) return;
    std::string path = "shots/" + name + ".ppm";
    FILE *f = fopen(path.c_str(), "wb"); fprintf(f, "P6 128 128 255\n");
    for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) {
        uint16_t c = pal::current[px(x, y)];
        uint8_t rgb[3] = { (uint8_t)((c >> 8 & 15) * 17), (uint8_t)((c >> 4 & 15) * 17), (uint8_t)((c & 15) * 17) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    printf("  frame %6u  %s\n", chgame.frameCount, name.c_str());
}

// --- the autopilot ------------------------------------------------------------------

#define CHECK(c) do { if (!(c)) { shot("FAILED"); printf("FAILED line %d: %s (state %d, frame %u, x %d, y %d, health %d, gems %d)\n", __LINE__, #c, \
    (int)gameState, chgame.frameCount, player.getX().getInteger(), player.getY().getInteger(), player.getHealth(), player.getTreasureCount()); exit(1); } } while (0)

static int screenX(SQ15x16 x) { return (x - camera.getX()).getInteger(); }

static void frame(uint8_t buttons = 0) {
    chgame.prev = chgame.now;
    chgame.now = buttons;
    chgame.frameCount++;
    cookie.flush();
    gameLoop();
    if (gameState == GameState::SplashScreen || gameState == GameState::Title) return;

    int lying = 0;
    for (auto &t : treasures) lying += t.isActive();
    CHECK(lying == player.getTreasureCount());
    CHECK(player.getHealth() <= Constants::HealthMax);
    CHECK(player.getY().getInteger() >= 0 && player.getY().getInteger() <= Constants::Player_MaxY);
    CHECK(abs(player.getX().getInteger()) <= Constants::WorldWidth + 1);
    int sx = screenX(player.getX());
    CHECK(sx >= 0 && sx <= GFX_W - 16);                 // the player never leaves the screen
    for (auto &e : enemies) {
        CHECK(e.isActive() && abs((e.getX() - player.getX()).getInteger()) <= Constants::WorldWidth + 8);
        CHECK(e.getY().getInteger() >= 0 && e.getY().getInteger() <= Constants::Enemy_MaxY);
    }
    if (enemyPickup) CHECK(enemyPickup >= enemies && enemyPickup < enemies + Constants::EnemyCount && enemyPickup->isPlane());
}
static void wait(int n, uint8_t b = 0) { while (n-- > 0) frame(b); }
static void tap(uint8_t b) { frame(b); frame(); frame(); }

// Everything else a long way off, to try one thing at a time.
static void clearSky() {
    for (auto &e : enemies) { e.setImageIdx(0); e.setX(player.getX() + 1300); e.setSpeed(0); }
    for (auto &b : enemyBullets) b.setActive(false);
}
static Enemy &put(EnemyType type, int dx, int y, Direction d = Direction::Left, SQ15x16 speed = 0) {
    Enemy &e = enemies[Constants::EnemyCount - 1];
    e.setEnemyType(type); e.setX(player.getX() + dx); e.setY(y); e.setDirection(d); e.setSpeed(speed); e.setImageIdx(0);
    return e;
}
static void newGame() {
    if (gameState == GameState::Title) { frame(); tap(A_BUTTON); }      // let go first
    CHECK(gameState == GameState::Play);
}
static void untilPickup(Enemy *e) {
    for (int i = 0; i < 600 && e->getEnemyType() != EnemyType::Plane_Pickup; i++) frame();
    CHECK(e->getEnemyType() == EnemyType::Plane_Pickup);
}

// A plane set to come down for the first gem.
static Enemy *thief(Direction d) {
    clearSky(); player.setTreasureCount(5); player.setHealth(Constants::HealthMax);
    for (int i = 0; i < 5; i++) { treasures[i].setActive(true); treasures[i].setX(player.getX() + (i ? 300 + i * 100 : 30)); }
    Enemy &e = put(EnemyType::Plane, d == Direction::Left ? 30 + 45 : 30 - 45, 40, d, 2);
    for (int i = 0; i < 12 && !enemyPickup; i++) frame();
    CHECK(enemyPickup == &e);
    return &e;
}

static void shoot(EnemyType t) {
    for (int i = 0; i < 60 && player.getVelocityIdxX() < 18; i++) { clearSky(); frame(RIGHT_BUTTON); }
    clearSky(); Enemy &e = put(t, 50, player.getY().getInteger());
    frame(); frame(A_BUTTON); shot("20_Fire");
    for (int i = 0; i < 60 && e.getImageIdx() == 0; i++) frame();
    CHECK(e.getImageIdx() > 0); if (t == EnemyType::Zap) { frame(); shot("23_Zap_Flash"); } wait(4);
}

static void story() {
    frame(); shot("01_Splash"); wait(20); shot("01_Splash_2"); tap(A_BUTTON);
    CHECK(gameState == GameState::Title && audio::music_);
    wait(20); shot("02_Title_Falling"); wait(80); shot("02_Title");
    tap(DOWN_BUTTON); tap(A_BUTTON); CHECK(!cookie.music && !audio::music_);
    tap(DOWN_BUTTON); tap(RIGHT_BUTTON); CHECK(!cookie.sfx); shot("03_Sound_Off");
    frame(); cookie.music = true; cookie.load(); CHECK(!cookie.music && !cookie.sfx && cookie.highScore == 0);
    tap(A_BUTTON); CHECK(cookie.sfx); tap(UP_BUTTON); tap(A_BUTTON); CHECK(cookie.music && audio::music_); tap(UP_BUTTON);
    wait(7000);                                         // the title's world goes all the way round
    newGame(); shot("10_Start");

    // Flying: both ways at full speed, top to bottom.
    clearSky(); wait(150, RIGHT_BUTTON | DOWN_BUTTON); shot("11_Right_Low");
    CHECK(player.getVelocityIdxX() == Constants::Player_Velocity_Right_Max && player.getY().getInteger() == Constants::Player_MaxY);
    clearSky(); wait(60, LEFT_BUTTON); shot("12_Turning"); wait(150, LEFT_BUTTON | UP_BUTTON); shot("13_Left_High");
    CHECK(player.getY().getInteger() == 0);
    for (int i = 0; i < 90 && player.getVelocityIdxX() != Constants::Player_Velocity_Stationary; i++) { clearSky(); frame(RIGHT_BUTTON); }
    shot("14_Front");
    int bullets = 0; for (auto &b : playerBullets) b.setActive(false);
    playerFireBullet(); for (auto &b : playerBullets) bullets += b.isActive();
    CHECK(bullets == 0);                                // can't fire facing the front
    wait(20, DOWN_BUTTON); wait(120); int y = player.getY().getInteger(); wait(50); CHECK(y == player.getY().getInteger());

    // Shooting: a plane (25), a mine (10), and a zap, which costs 20.
    uint32_t s = score; shoot(EnemyType::Plane); shot("21_Plane_Hit"); CHECK(score - s >= 25 && score - s <= 26); wait(20);
    s = score; shoot(EnemyType::Mine); shot("22_Mine_Hit"); CHECK(score - s >= 10 && score - s <= 11); wait(20);
    player.setHealth(80); shoot(EnemyType::Zap); shot("23_Zap_Hit"); CHECK(player.getHealth() == 60); wait(20);
    CHECK(enemies[Constants::EnemyCount - 1].getEnemyType() == EnemyType::Zap);     // it comes back as a zap

    // Collisions: a plane costs 10, a heart gives back.
    clearSky(); put(EnemyType::Plane, 4, player.getY().getInteger()); wait(3); shot("24_Crash"); CHECK(player.getHealth() == 50);
    wait(20); clearSky(); put(EnemyType::Heart, 6, player.getY().getInteger() + 4); shot("25_Heart"); wait(3); CHECK(player.getHealth() > 50);

    // Pause.
    clearSky(); tap(B_BUTTON); CHECK(gameState == GameState::Play_Quit); SQ15x16 x = player.getX(); wait(50); shot("30_Pause");
    CHECK(x.getInteger() == player.getX().getInteger()); tap(B_BUTTON); CHECK(gameState == GameState::Play);

    // A thief: down, the beam, a gem gone, and away. Then one stopped in the act: the gem is safe.
    for (Direction d : { Direction::Left, Direction::Right }) {
        const std::string n = d == Direction::Left ? "_Left" : "_Right";
        player.setVelocityIdxX(Constants::Player_Velocity_Stationary); player.setY(0); wait(60);
        Enemy *e = thief(d); wait(20); shot("40_Landing" + n);
        untilPickup(e); wait(120); shot("41_Beam" + n);
        for (int i = 0; i < 100 && enemyPickup; i++) frame();
        CHECK(player.getTreasureCount() == 4 && !enemyPickup); shot("42_Stolen" + n);
        for (int i = 0; i < 1000 && e->getEnemyType() != EnemyType::Plane; i++) frame();
        CHECK(e->getEnemyType() == EnemyType::Plane);
    }
    Enemy *e = thief(Direction::Left);
    untilPickup(e); wait(60); e->setImageIdx(1); wait(20); CHECK(!enemyPickup && player.getTreasureCount() == 5);

    // The end by the last gem, then by health.
    e = thief(Direction::Left);
    for (int i = 1; i < 5; i++) treasures[i].setActive(false);
    player.setTreasureCount(1);
    for (int i = 0; i < 900 && gameState == GameState::Play; i++) frame();
    CHECK(gameState == GameState::Play_EndOfGame && cookie.highScore == score && newHighScore); wait(8); shot("50_Lost_Gems");
    wait(50); shot("51_Game_Over_Falling"); tap(A_BUTTON); CHECK(gameState == GameState::Play_EndOfGame);
    wait(170); shot("52_Game_Over"); tap(A_BUTTON); CHECK(gameState == GameState::Title); wait(100); shot("53_Title_Best");
    newGame(); int n = 0;
    while (gameState == GameState::Play && n++ < 100) { clearSky(); put(EnemyType::Mine, 4, player.getY().getInteger() + 2); wait(14); }
    CHECK(gameState == GameState::Play_EndOfGame && player.getHealth() == 0); wait(200); shot("54_Game_Over_2"); tap(START_BUTTON);
    CHECK(gameState == GameState::Title && save::stores > 0 && audio::sfxCount > 10);
    printf("story: ok, %u frames\n", chgame.frameCount);
}

// So many frames of random play, over as many games as that takes.
static void randomGames(unsigned seed, unsigned budget) {
    srand(seed); rndSeed(seed); pal::init(Palettes::Game); title_Init();
    unsigned best = 0, frames = 0, stolen = 0, games = 0;
    while (frames < budget) {
        newGame();
        uint8_t b = 0;
        for (; frames < budget && gameState != GameState::Title; frames++) {
            if (rand() % 25 == 0) b = (rand() % 4 == 0 ? 0 : rand() % 2 ? LEFT_BUTTON : RIGHT_BUTTON) | (rand() % 3 == 0 ? 0 : rand() % 2 ? UP_BUTTON : DOWN_BUTTON);
            uint8_t x = rand() % 5 == 0 ? A_BUTTON : rand() % 900 == 0 ? B_BUTTON : 0;
            if (gameState == GameState::Play_Quit) x = rand() % 2 ? B_BUTTON : 0;       // carry on
            const int gems = player.getTreasureCount();
            if (score > best) best = score;
            frame(b | x);
            if (gameState != GameState::Title && player.getTreasureCount() < gems) stolen++;
        }
        games += gameState == GameState::Title;
    }
    printf("seed %u: ok, %u minutes of play, %u games finished, best score %u, %u gems stolen\n", seed, frames / 52 / 60, games, best, stolen);
}

int main(int argc, char **argv) {
    setvbuf(stdout, nullptr, _IOLBF, 0);
    pal::init(Palettes::Splash); gameSetup();
    if (argc > 2) randomGames(atoi(argv[1]), atoi(argv[2])); else story();
}
