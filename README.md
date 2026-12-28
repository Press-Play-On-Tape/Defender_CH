# Defender for CHGame

Five gems lie in the city, and the planes are coming down for them. Shoot the thieves before their beams have done, dodge the mines, and leave the lightning alone.

This is Press Play On Tape's Arduboy FX game, ported to CHGame. The Arduboy project is kept unchanged in [Defender/](Defender/).

## Controls

| Button | Title | Playing | Paused |
|---|---|---|---|
| LEFT / RIGHT | Music or effects on and off | Fly that way, faster the longer it is held | |
| UP / DOWN | Move in the menu | Climb and dive | |
| A | Choose | Fire (not while facing the front) | Quit |
| B | | Pause | Carry on |
| START | Choose | Pause. Hold for 3 s to go back to the CHGame menu | Carry on |

- **Planes** score 25. When one comes down for a gem, a sign says which way it is. Shoot it before its beam has finished and the gem is safe.
- **Mines** score 10.
- **Zaps** (lightning) score nothing, and shooting one hurts you.
- **Hearts** give health back: fly into them, don't shoot them.
- The game ends when your health or the gems run out.

Along the top: health over gems, the radar, and the score over the high score. On the radar you are white, planes green, mines silver, zaps yellow, hearts red and gems cyan. The plane after a gem flashes.

## Art

Every graphic is a PNG in [art/](art/), at the size it is drawn. Edit them with any paint program, then rebuild the image data and the game:

```
python3 scripts/make_art.py
sh scripts/build.sh
```

`make_art.py` writes [src/images/Sprites.h](src/images/Sprites.h) and [Sprites.cpp](src/images/Sprites.cpp), plus `art/sheet.png` (every picture, 4×) so you can check the result. It never changes your PNGs. Python needs Pillow.

- **Transparency:** magenta (#FF00FF) is see-through. Fully transparent pixels work too.
- **Colours:** the game has 15. Any other colour becomes the nearest of those. To pick them in an editor, use `art/palette/Defender.clr` (the Mac colour picker) or `Defender.ase` (Photoshop, Aseprite, Affinity, Pixelmator). To change a colour, change `PAL` in `scripts/make_art.py` and `Game` in [src/utils/Palettes.h](src/utils/Palettes.h) to match, then run `python3 scripts/make_swatches.py`.
- **Which way things face:** the player, planes, thrust, beams and bullets are drawn facing left. The game turns them round.

| Files | What they are |
|---|---|
| `Player_*` | The ship: `Fast` is side on, then `Medium`, `Slow` and `Front` as it turns round |
| `Thrust_1_*` to `Thrust_3_*` | Its exhaust, small to large, 3 frames each |
| `Bullet_Player`, `Bullet_Enemy` | Shots |
| `Plane_1` to `4`, `Mine_*`, `Zap_*` | 1 is whole; 2 to 4 are it coming apart |
| `Beam_1` to `9` | The beam, short to long, drawn behind the plane |
| `Heart_1` to `4`, `Gem_1` to `4` | 4 frames, over and over |
| `Sky` | The whole backdrop and ground, repeated across the screen. It must be 112 high and 8, 16, 32, 64 or 128 wide, with nothing see-through. A 128 wide one takes 7 KB |
| `Stars`, `Moon` | They stay still |
| `Mountains`, `Treeline` | They repeat, so the left and right ends should meet. Widths: 128 and 96 |
| `City_1` to `4`, `Front_1` to `4` | The city, and the buildings in front of everything |
| `Panel`, `Heart_Full` / `Half` / `Empty`, `Gem_Full` / `Empty`, `Arrow` | The top of the screen |
| `Title_Logo`, `Game_Over`, `Abandon`, `Landing_*` | The logo and signs |
| `Font` | All the text: 16 × 4 cells of 12 × 14, from space to `_` in ASCII order. The game changes its white to other colours |
| `Splash_*` | The splash, in its own colours (`Defender_Splash.*` in the palette folder) |

Keep the ships, mines, zaps and hearts at their sizes: hits are worked out from their places. The only things drawn in code are the sparks, the dots on the radar and the plain black bands on the title.

`scripts/draw_art.py` made the first version of the PNGs by colouring the Arduboy's own pictures. It never overwrites one that exists unless you name it (`python3 scripts/draw_art.py Mine_1`) or pass `--force`, so your edits are safe.

## Sound

CHGame has one buzzer. It plays the Arduboy's theme, with the bass in its rests, under the effects. Both are made from the original's files in [music/](music/) by `python3 scripts/make_sound.py`, an octave or two higher, where so small a buzzer can be heard. The volume setting has gone, as the buzzer has none.

## Changes from the Arduboy version

- **Screen:** the whole 128 × 128, in colour, with 40 more rows of sky, mountains, stars and a moon.
- **Enemies:** 15 instead of 10, to fill the taller sky. In tests with random play, games last about as long as before (1.6 minutes against 1.7).
- **Landing planes** come down twice as fast, as they have twice as far to go.
- **Always drawn:** the Arduboy hid the ships while paused and after the end.
- **Several explosions** at once, which stay where they happened.
- **The zap's flash** is two pulses instead of a rapid flicker.
- **The credits page** has gone. The high score and credit are on the title.
- **Fixes:**
  - Scores of 1,000 or more were shown wrongly.
  - An enemy shot could be fired from past the end of the list of enemies.
  - Half the enemies started in the same place.
  - A hit while the ship was going down put off the end of the game.
  - A zap that was shot didn't come apart.
  - A tap up or down could leave the ship slowly drifting.
  - A zap that was destroyed came back as a plane. It now comes back as a zap.

## Building

Open `Defender_CH.ino` in the Arduino IDE with the CHGame board package, then choose board Rev0 or Rev1. Or, without the IDE:

```
sh scripts/build.sh            # both boards; or rev0 / rev1
```

This writes `build/rev0/Defender_CH.bin` and `build/rev1/Defender_CH.bin`. A build uses about 36 KB of the 50.9 KB of flash and 14 KB of the 18.4 KB of RAM.

To pack both into `build/Defender_CH.chgame` for the SD card menu:

```
python3 scripts/make_chgame.py
```

The menu picture is [docs/cart.png](docs/cart.png), which `python3 scripts/make_cart.py` remakes from the host test's title screen. The Arduboy project has no licence file, so the package has none either.

## Testing on a computer

```
sh scripts/host_test/run.sh
```

An autopilot plays the game on a Mac with stand-ins for the CHGame library, through every screen and rule, beside four runs of random play. It saves a frame of each step to `scripts/host_test/shots/`, and stops on undefined behaviour or anything that doesn't go as it should.
