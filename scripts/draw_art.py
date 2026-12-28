#!/usr/bin/env python3
"""Draws the first version of art/*.png.

    python3 scripts/draw_art.py                  only the PNGs that are missing
    python3 scripts/draw_art.py Mine_1 ...       those again, over what is there
    python3 scripts/draw_art.py --force          all of them (loses your edits!)

You only need this to get a picture back as it first was: to change the art,
edit the PNGs and run scripts/make_art.py. The ships, buildings, trees, logo
and signs are the Arduboy game's own pictures (Defender/images), coloured from
its four greys. The sky, stars, moon, mountains and the panel along the top are
drawn here. The font is SameGame's and the splash is Choplifter's: they are not
made here.
"""
import random
import sys
from pathlib import Path

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
from make_art import ART, CLEAR, PAL, ROOT  # noqa: E402

SRC = ROOT / "Defender" / "images"
K, W, SKY_TOP, SKY_MID, SKY_LOW, ORANGE, DUSK, NAVY, SILVER, SLATE, RED, YELLOW, GREEN, GREEN_DK, CYAN, _ = range(16)
KEY = dict(zip("KW234OPNLDRYGgC.", range(16)))
OUT = {}


def art(text):
    rows = [r.strip() for r in text.splitlines() if r.strip()]
    w = max(map(len, rows))
    return [[KEY[c] for c in r.ljust(w, ".")] for r in rows]


def blank(w, h, c=CLEAR):
    return [[c] * w for _ in range(h)]


def original(name, w=None, h=None, n=0):
    """Frame n of an Arduboy picture, as greys: ' ' clear, 'k' black, 'd' dark, 'l' light, 'w' white."""
    im = Image.open(SRC / f"{name}.png").convert("RGBA")
    w, h = w or im.width, h or im.height
    across = im.width // w
    x0, y0 = (n % across) * w, (n // across) * h

    def grey(p):
        return " " if p[3] < 128 else "k" if p[0] < 64 else "d" if p[0] < 128 else "l" if p[0] < 192 else "w"
    return [[grey(im.getpixel((x0 + x, y0 + y))) for x in range(w)] for y in range(h)]


def colour(px, white, light, dark, black=K):
    m = {" ": CLEAR, "w": white, "l": light, "d": dark, "k": black}
    return [[m[c] for c in row] for row in px]


def pieces(px, grey):
    """The joined-up patches of a grey, each a list of (x, y)."""
    seen, out = set(), []
    for y, row in enumerate(px):
        for x, c in enumerate(row):
            if c != grey or (x, y) in seen:
                continue
            todo, patch = [(x, y)], []
            seen.add((x, y))
            while todo:
                a, b = todo.pop()
                patch.append((a, b))
                for i, j in ((a + 1, b), (a - 1, b), (a, b + 1), (a, b - 1)):
                    if 0 <= j < len(px) and 0 <= i < len(row) and px[j][i] == grey and (i, j) not in seen:
                        seen.add((i, j))
                        todo.append((i, j))
            out.append(patch)
    return out


# --- the player: 16 x 16, facing left (the game turns it round) ---------------------------

# The cockpit is the white patch nearest this place; the other white is a wing catching the light.
for name, frame, cx, cy in (("Player_Fast", 0, 5, 5), ("Player_Medium", 2, 6, 6), ("Player_Slow", 3, 6, 6), ("Player_Front", 4, 7, 7)):
    src = original("Player/Player", 16, 16, frame)
    out = colour(src, W, SILVER, RED)
    glass = min(pieces(src, "w"), key=lambda p: min((x - cx) ** 2 + (y - cy) ** 2 for x, y in p))
    for x, y in glass:
        out[y][x] = CYAN
    x, y = min(glass, key=lambda p: (p[1], p[0]))
    out[y][x] = W
    OUT[name] = out

for speed in range(3):
    for f in range(3):
        OUT[f"Thrust_{speed + 1}_{f + 1}"] = colour(original("Player/Player_Thrust", 16, 8, speed * 3 + f), YELLOW, ORANGE, RED, CLEAR)

OUT["Bullet_Player"] = colour(original("Player/Player_Bullets", 8, 8, 0), W, YELLOW, ORANGE)
OUT["Bullet_Enemy"] = colour(original("Player/Player_Bullets", 8, 8, 0), W, GREEN, GREEN)

# --- the enemy: facing left; 1 is whole, 2 to 4 are it coming apart ------------------------

for f in range(4):
    plane = original("Enemy/Enemy_00", 21, 16, f)
    out = colour(plane, YELLOW, GREEN, GREEN_DK)
    for y in range(9, 16):                          # the hatch the beam comes from
        for x in range(21):
            if plane[y][x] in "wl":
                out[y][x] = W if plane[y][x] == "w" else ORANGE
    OUT[f"Plane_{f + 1}"] = out
    OUT[f"Mine_{f + 1}"] = colour(original("Enemy/Enemy_01", 9, 16, f), YELLOW, RED, SLATE)
    OUT[f"Heart_{f + 1}"] = colour(original("Enemy/Enemy_02", 7, 8, f), W, RED, ORANGE)
    OUT[f"Zap_{f + 1}"] = colour(original("Enemy/Enemy_03", 8, 16, f), W, YELLOW, ORANGE)
    OUT[f"Gem_{f + 1}"] = colour(original("HUD/Treasure", 7, 8, f), W, CYAN, SILVER)

# The beam: what is under the plane in its nine pictures of picking up.
for f in range(9):
    beam = colour(original("Enemy/Enemy_00_Pickup", 21, 24, f), W, CYAN, SILVER, CLEAR)
    OUT[f"Beam_{f + 1}"] = [blank(21, 1)[0] if y < 9 else row for y, row in enumerate(beam)]

# --- the scenery ----------------------------------------------------------------------------

BAYER = [[0, 32, 8, 40, 2, 34, 10, 42], [48, 16, 56, 24, 50, 18, 58, 26], [12, 44, 4, 36, 14, 46, 6, 38],
         [60, 28, 52, 20, 62, 30, 54, 22], [3, 35, 11, 43, 1, 33, 9, 41], [51, 19, 59, 27, 49, 17, 57, 25],
         [15, 47, 7, 39, 13, 45, 5, 37], [63, 31, 55, 23, 61, 29, 53, 21]]


def sky():
    """Dusk, from row 16 of the screen down, and from row 93 (109 on the screen) the ground."""
    stops = [(12, SKY_TOP), (42, SKY_MID), (70, SKY_LOW), (92, ORANGE)]
    out = []
    for y in range(93):
        c = [stops[0][1]] * 8
        for (y0, a), (y1, b) in zip(stops, stops[1:]):
            if y > y0:
                mix = min(64, (y - y0) * 64 // (y1 - y0))
                c = [b if mix > BAYER[y % 8][x] else a for x in range(8)]
        out.append(c)
    ground = [GREEN_DK, GREEN_DK, GREEN_DK, K, GREEN_DK, GREEN_DK, GREEN_DK, GREEN_DK, GREEN_DK, K] + [GREEN_DK] * 9
    return out + [[c] * 8 for c in ground]


def stars():
    rnd = random.Random(11)
    out = blank(128, 48)
    for i in range(30):
        out[int(rnd.random() ** 1.4 * 48)][rnd.randrange(128)] = SLATE if i % 3 else W if i % 2 else SILVER
    return out


def moon():
    out = blank(17, 17)
    for y in range(17):
        for x in range(17):
            if (x - 8) ** 2 + (y - 8) ** 2 <= 70:
                out[y][x] = W if (x - 6) ** 2 + (y - 6) ** 2 <= 48 else SILVER
    for cx, cy, r in ((5, 6, 2), (11, 5, 1), (9, 11, 2), (4, 12, 1), (13, 10, 1)):
        for y in range(17):
            for x in range(17):
                if (x - cx) ** 2 + (y - cy) ** 2 <= r * r and out[y][x] != CLEAR:
                    out[y][x] = SILVER if out[y][x] == W else SLATE
    return out


def mountains():
    """128 wide, and its ends meet."""
    peaks = [(8, 20), (30, 30), (52, 17), (74, 25), (96, 33), (118, 19)]
    out = blank(128, 34)
    for x in range(128):
        tall, side = 0, 0
        for px, ph in peaks:
            d = (x - px + 64) % 128 - 64
            rise = ph - abs(d) * 1.05 + ((x * 7) % 5) * 0.35
            if rise > tall:
                tall, side = rise, d
        tall = max(5, round(tall))
        for y in range(34 - tall, 34):
            deep = y - (34 - tall)
            # Lit from the left, with the light running down in ragged streaks.
            lit = side < 0 and deep < 9 + (x * 5) % 7 and (deep < 3 or (x + y) % 3)
            out[y][x] = SKY_LOW if lit else DUSK
    return out


def treeline():
    src = original("Scenery/BG_00", 96, 40, 0)
    # Its trees are dark grey on black, down to row 26; the ground under them is in Sky.png.
    return [[GREEN_DK if c == "d" else CLEAR for c in row] for row in src[:27]]


def buildings(name, w, h, n, wall, edge, seed):
    src = original(name, w, h, n)
    out = colour(src, W, edge, SKY_MID, wall)
    rnd = random.Random(seed + n)
    for patch in pieces(src, "d"):
        if len(patch) > 8:                          # a wall in the light, not a window
            continue
        c = rnd.choice((YELLOW, YELLOW, ORANGE, SKY_MID))
        for x, y in patch:
            out[y][x] = c
    return out


OUT["Sky"] = sky()
OUT["Stars"] = stars()
OUT["Moon"] = moon()
OUT["Mountains"] = mountains()
OUT["Treeline"] = treeline()
for f in range(4):
    OUT[f"City_{f + 1}"] = buildings("Scenery/MG_00", 96, 24, f, NAVY, SLATE, 20)
    OUT[f"Front_{f + 1}"] = buildings("Scenery/FG_00", 32, 24, f, K, SILVER, 40)

# --- the title, signs and panel ----------------------------------------------------------------


def logo(name):
    src = original(name, 128, 32)
    out = colour(src, W, RED, RED)
    face = [W] * 5 + [YELLOW] * 8 + [ORANGE] * 32   # white at the top, down to orange
    for y in range(32):
        for x in range(128):
            if src[y][x] == "w":
                c = face[y]
                if y in (4, 12) and x % 2:           # one row of dither where they meet
                    c = face[y + 1]
                out[y][x] = c
    return out


OUT["Title_Logo"] = logo("Titles/Title_Text")
OUT["Game_Over"] = logo("Titles/GameOver")
OUT["Abandon"] = colour(original("Titles/Quit"), W, SILVER, SLATE)
for f, name in enumerate(("Landing_Left_1", "Landing_Left_2", "Landing_Right_1", "Landing_Right_2")):
    out = colour(original("Titles/EnemyLanding", 64, 16, f), YELLOW, W, RED)
    if name.endswith("1"):                          # the arrow, dim in the first of each pair
        for patch in pieces(original("Titles/EnemyLanding", 64, 16, f), "l"):
            xs = [x for x, _ in patch]
            if (max(xs) < 9) if "Left" in name else (min(xs) > 53):
                for x, y in patch:
                    out[y][x] = SLATE
    OUT[name] = out

OUT["Heart_Full"] = art("""
.R.R.
RWRRR
RRRRR
.RRR.
..R..
""")
OUT["Heart_Half"] = art("""
.R.D.
RWRDD
RRRDD
.RRD.
..R..
""")
OUT["Heart_Empty"] = art("""
.D.D.
D.D.D
D...D
.D.D.
..D..
""")
OUT["Gem_Full"] = art("""
..C..
.WCC.
CCCCC
.CCC.
..C..
""")
OUT["Gem_Empty"] = art("""
..D..
.D.D.
D...D
.D.D.
..D..
""")
OUT["Arrow"] = art("""
..Y
.YY
YYY
.YY
..Y
""")


def panel():
    """The top 17 rows (the line is over the sky's first): the radar's window is x 32 to 95, y 1 to 13."""
    out = blank(128, 17, K)
    for x in range(128):
        out[16][x] = SLATE
    for y in range(0, 15):
        for x in range(31, 97):
            edge = x in (31, 96) or y in (0, 14)
            corner = x in (31, 96) and y in (0, 14)
            out[y][x] = K if corner else SLATE if edge else NAVY
    for y in range(2, 13, 2):                       # the middle: where the player is
        out[y][63] = DUSK
    return out


OUT["Panel"] = panel()


def main():
    args = sys.argv[1:]
    force = "--force" in args
    names = [a for a in args if a != "--force"]
    for n in names:
        if n not in OUT:
            sys.exit(f"{n}: not one of {', '.join(OUT)}")
    ART.mkdir(exist_ok=True)
    made = 0
    for name, px in OUT.items():
        path = ART / f"{name}.png"
        if names and name not in names or path.exists() and not (force or names):
            continue
        im = Image.new("P", (len(px[0]), len(px)))
        im.putpalette([v for c in PAL for v in c])
        im.putdata([c for row in px for c in row])
        im.save(path)
        made += 1
    print(f"{made} PNGs drawn, {len(OUT) - made} left alone")


if __name__ == "__main__":
    main()
