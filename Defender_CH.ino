// Defender, for CHGame.
//
// Guard the five gems on the ground from the planes that come down for them,
// over a city at dusk. The original is Press Play On Tape's Arduboy FX game
// (kept in Defender/).
//
// The art is in art/*.png, at the size it is drawn: edit those, then run
// python3 scripts/make_art.py to rebuild src/images/Sprites.*.

// Arduino finds libraries from the sketch's own includes, so both are named here.
#include <CHGame.h>
#include <CHGfx.h>

#include "src/Game.h"

void setup() {

    chgame.boot();
    dbg::begin("DEFENDER 1.0");
    gfx_begin(GFX_DIV2, GFX_12BPP);
    pal::init(Palettes::Splash);        // the splash's own colours; the game's come in after it
    pal::setCycling(false);             // 14 and 15 are the game's colours, not FX_A/FX_B
    chgame.setFrameRate(FRAME_RATE);

    gameSetup();

}

void loop() {

    dbg::poll();
    if (!chgame.nextFrame()) return;
    chgame.pollButtons();

    pal::tick();
    audio::update();
    gfx_wait();                         // the last frame has gone: draw this one
    cookie.flush();                     // a changed setting or score is written here, clear of the flush

    gameLoop();

    pal::commit();                      // this frame's colours go out with it
    gfx_flushAsync();

}
