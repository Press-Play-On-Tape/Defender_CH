#!/usr/bin/env python3
"""Builds src/sounds/Tunes.h and Tunes.cpp from the Arduboy's sounds in music/.

    python3 scripts/make_sound.py            (from anywhere)

music/*.bin are the Arduboy game's own files, as its scripts/convert_midi.py
wrote them from the MIDI files (Defender/music): for each step a volume and a
timer period per voice, then how many 1/52 s ticks it lasts.

CHGame has one buzzer. The theme becomes a Playtune score of its two voices
(the buzzer plays the tune, with the bass in its rests), and each effect a list
of notes. OCTAVES moves each up, to where so small a buzzer can be heard.
"""
import math
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MUSIC, OUT = ROOT / "music", ROOT / "src" / "sounds"

# File, the name in MusicSFX, octaves up, priority (0 to 15: a lower one never cuts off a higher).
# In the order of MusicSFX (src/utils/Enums.h).
EFFECTS = [("SFX_Death", 1, 5), ("SFX_XPGain", 1, 3), ("SFX_ThreeDec", 2, 4), ("SFX_PlayerBlip", 1, 1),
           ("SFX_EnemyBlip", 1, 0), ("SFX_Explosion", 1, 2), ("SFX_DoubleBeep", 1, 3)]
THEME, THEME_OCTAVES = "Defender", 1


def steps(name, voices):
    raw = (MUSIC / f"{name}.bin").read_bytes()
    size = voices * 3 + 1
    out = []
    for i in range(0, len(raw) - size + 1, size):
        v = [struct.unpack_from("<BH", raw, i + 3 * k) for k in range(voices)]
        if any(period == 0 for _, period in v):
            break
        out.append((v, raw[i + size - 1]))
    return out


def score(name, octaves):
    """Note on 0x90 | voice, note; off 0x80 | voice; a wait in ms, high byte first; 0xE0: again."""
    out, held, last, due = bytearray(), [None, None], [0, 0], 0.0

    def wait():
        nonlocal due
        ms = round(due)
        due -= ms
        while ms > 0:
            k = min(ms, 0x7FFF)
            out.extend((k >> 8, k & 255))
            ms -= k
    for voices, ticks in steps(name, 4):
        events = []
        for v, (volume, period) in enumerate(voices[:2]):
            note = round(69 + 12 * math.log2(16e6 / 4 / period / 440)) + 12 * octaves if volume else None
            if note != held[v] or volume > last[v]:
                events.append((v, note))
            held[v], last[v] = note, volume
        if events:
            wait()
            for v, note in events:
                out.extend((0x80 | v,) if note is None else (0x90 | v, note))
        due += ticks * 1000 / 52
    wait()
    return bytes(out + bytes((0x80, 0x81, 0xE0)))


def effect(name, octaves):
    joined = []
    for ((volume, period),), ticks in steps(name, 1):
        hz = round(16e6 / 4 / period) * 2 ** octaves if volume > 8 else 0
        while hz > 5000:
            hz //= 2
        if joined and joined[-1][0] == hz:
            joined[-1][1] += ticks
        else:
            joined.append([hz, ticks])
    out = []
    for hz, ticks in joined:
        ms = round(ticks * 1000 / 52)
        while ms > 0:
            out.append(f"AUDIO_STEP({hz}, 0, {min(ms, 500)})" if hz else f"AUDIO_REST({min(ms, 500)})")
            ms -= 500
    return out


def main():
    note = "// Written by scripts/make_sound.py from music/: do not edit.\n\n"
    theme = score(THEME, THEME_OCTAVES)
    h = note + f"""#pragma once

#include <CHGame.h>

namespace Tunes {{

    constexpr uint8_t Effect_Count = {len(EFFECTS)};
    extern const audio::Effect Effects[Effect_Count];       // in the order of MusicSFX
    extern const uint8_t Theme[{len(theme)}];

}}
"""
    cpp = note + '#include "Tunes.h"\n\nnamespace Tunes {\n\n'
    for name, octaves, _ in EFFECTS:
        cpp += f"    AUDIO_STEPS({name}) = {{\n        " + ",\n        ".join(effect(name, octaves)) + ",\n    };\n\n"
    cpp += "    const audio::Effect Effects[Effect_Count] = {\n"
    cpp += "".join(f"        AUDIO_EFFECT({name}, {priority}),\n" for name, _, priority in EFFECTS) + "    };\n\n"
    cpp += f"    const uint8_t Theme[{len(theme)}] = {{\n"
    cpp += "".join("        " + ", ".join(map(str, theme[i:i + 24])) + ",\n" for i in range(0, len(theme), 24)) + "    };\n\n}\n"
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "Tunes.h").write_text(h)
    (OUT / "Tunes.cpp").write_text(cpp)
    print(f"{len(EFFECTS)} effects, theme {len(theme)} bytes")


if __name__ == "__main__":
    main()
