#!/usr/bin/env python3
"""The dark mode of GENRA CHOP (14 Dec 2026, Bastian: "bauen"): every panel of the package also in GENRA TECHNO's dark
look, as res/dark/<same name>.svg next to the light one. The module switches between the two (right-click › Look, or
Rack's View › "Use dark panels if available"; shared/src/core/Look.hpp). Every part stays where it is.

    python3 tools/panels/dark.py <plugin folder> [preview D]   e.g. chop, extras

- the shared modules, KRATZ and SCHLEIFE: from the dark masters res/<Slug>.svg with tools/panels/techno.py's header
  ("GENRA CHOP" instead of "GENRA TECHNO"), in GENRA TECHNO's module colours;
- GENRA CHOP, BREAK, GRID, FX: their light panels with the colour table of the approved TECHNO GRID and FX
  (tools/panels/retro2techno.py);
- the knobs: GENRA TECHNO's (res/knob_dark; techno/ is gone since 17 Dec 2026).
Run again whenever a light panel of the package changes.
"""
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from techno import convert  # noqa: E402
from retro2techno import techno_colors  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(HERE))

# slug, name, subtitle, colour in the dark master, colour in the dark look (as GENRA TECHNO's)
FROM_MASTER = [
    ("Schlag", "SCHLAG", "SAMPLE DRUMS", "#7b6cff", "#7b6cff"),
    ("Splitter", "SPLITTER", "FRACTAL DRUMS", "#7b6cff", "#7b6cff"),
    ("JiantDrumX", "DRUM-X", "DRUM SYNTH", "#7b6cff", "#7b6cff"),
    ("GenraMono", "MONO", "TAURUS-STYLE BASS", "#b8f23a", "#b8f23a"),
    ("Funke", "FUNKE", "MELODY VOICE", "#3dc9ff", "#5fe0c8"),
    ("Schmelz", "SCHMELZ", "STRING MACHINE", "#e0779e", "#e0779e"),
    ("MapX", "MAP-X", "MIDI MAPPER", "#7b6cff", "#ff4a4a"),
    ("Schleife", "SCHLEIFE", "LOOPER", "#8fd3ff", "#8fd3ff"),
    ("Kratz", "KRATZ", "SCRATCH", "#a78bfa", "#a78bfa"),
    ("Kugel", "KUGEL", "XY PHYSICS", "#5ec8e6", "#5ec8e6"),  # 17 Dec 2026, from GENRA TECHNO
]
# light panels of the package itself: the colour table
FROM_LIGHT = ["GenraChop", "ChopBreak", "ChopGrid", "ChopFx"]


def main():
    pkg = sys.argv[1] if len(sys.argv) > 1 else "chop"
    prev = sys.argv[3] if len(sys.argv) > 3 and sys.argv[2] == "preview" else None
    res = os.path.join(ROOT, pkg, "res")
    dst = os.path.join(res, "dark")
    os.makedirs(dst, exist_ok=True)
    brand = "GENRA EXTRAS" if pkg == "extras" else "GENRA CHOP"
    short = ("GENRA", "EXTRAS") if pkg == "extras" else ("GENRA", "CHOP")
    done = []
    for slug, name, sub, acc_d, acc in FROM_MASTER:
        if not os.path.exists(os.path.join(res, slug + ".svg")):
            continue  # not in this package
        src = open(os.path.join(ROOT, "res", slug + ".svg")).read()
        open(os.path.join(dst, slug + ".svg"), "w").write(convert(src, name, sub, acc_d, acc, brand=brand, short=short))
        done.append(slug)
    for slug in FROM_LIGHT:
        p = os.path.join(res, slug + ".svg")
        if not os.path.exists(p):
            continue
        open(os.path.join(dst, slug + ".svg"), "w").write(techno_colors(open(p).read()))
        done.append(slug)
    if os.path.isdir(os.path.join(res, "knob")):
        kd = os.path.join(dst, "knob")
        os.makedirs(kd, exist_ok=True)
        for f in os.listdir(os.path.join(ROOT, "res", "knob_dark")):  # GENRA TECHNO's knobs (17 Dec 2026: kept here)
            if os.path.exists(os.path.join(res, "knob", f)):
                shutil.copy(os.path.join(ROOT, "res", "knob_dark", f), os.path.join(kd, f))
    for slug in done:
        print(f"{pkg}/res/dark/{slug}.svg")
        if prev:
            os.makedirs(prev, exist_ok=True)
            subprocess.run(["rsvg-convert", "-w", "1400", os.path.join(dst, slug + ".svg"), "-o",
                            os.path.join(prev, slug + ".png")], check=True)


if __name__ == "__main__":
    main()
