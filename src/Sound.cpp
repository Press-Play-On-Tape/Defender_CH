#include "Game.h"
#include "sounds/Tunes.h"

// One buzzer, one note at a time: the theme, with its bass in the rests, under
// the effects. Both are made from the Arduboy's by scripts/make_sound.py.

void audioInit() {

    audio::begin(Tunes::Effects, Tunes::Effect_Count);
    audio::setMusic(audio::LEAD);
    applyMusic();

}

void applyMusic() {

    if (cookie.music) {
        audio::music(Tunes::Theme);
    }
    else {
        audio::stopMusic();
    }

}

void playSFX(MusicSFX sfx) {

    if (cookie.sfx) audio::sfx(sfx);

}
