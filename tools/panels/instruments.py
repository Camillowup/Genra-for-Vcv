#!/usr/bin/env python3
"""GENRA Instruments in the look of GENRA TECHNO (Umbau 2026, step 5): every panel in instruments/res gets GENRA
TECHNO's header (the name big, the red bar, "GENRA INSTRUMENTS" and the subtitle) and its fields framed in the
instrument's own colour; everything else stays where it is (the layout headers stay valid). Same conversion as the
shared modules of GENRA TECHNO (techno.py). Approved sketches: Project-2501/entwuerfe/genra-instruments-techno/.

    python3 tools/panels/instruments.py            -> converts instruments/res/<Slug>.svg in place
    python3 tools/panels/instruments.py preview D  -> also D/<slug>.png

A converted panel carries a marker and is left alone; a panel script that writes the panel again (dark, the family's
old header) is converted on the next run.
"""
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from techno import convert, ROOT  # noqa: E402
from retro import attr, num  # noqa: E402

MARK = "<!-- look: GENRA TECHNO (tools/panels/instruments.py) -->"

# file, name, subtitle
MODULES = [
    ("Kwasub", "K-WASUB", "MODERN BASS"), ("KwasubFx", "K-WASUB FX", "EFFECTS EXPANDER"),
    ("Golana", "GOLANA", "ANALOG POLY SYNTH"), ("GolanaFx", "GOLANA FX", "EFFECTS EXPANDER"),
    ("Umlauf", "UMLAUF", "ORBIT VECTOR SYNTH"), ("UmlaufFx", "UMLAUF FX", "ORBIT EXPANDER"),
    ("Monk", "MONK", "VOCAL SYNTH"), ("JiantVoice", "VOICE", "FORMANT SINGER"),
    ("JiantVoiceBend", "VOICE BEND", "CIRCUIT BENDING"), ("JiantAnimal", "ANIMAL", "ANIMAL CALLS"),
    ("Math", "MATH", "BYTEBEAT"), ("Kurbel", "KURBEL", "HURDY-GURDY"), ("Swarm", "SWARM", "DEVICE DRONE"),
    ("Lied", "LIED", "TEXT SINGER"), ("Canta", "CANTA", "SINGING VOICE"), ("Miaou", "MIAOU", "TOY KEYBOARD"),
    ("Saurus", "SAURUS", "CREATURE CALLS"), ("Fumi", "FUMI", "SHIGIN KOTO"), ("Kessel", "KESSEL", "DRUM VOICE"),
    ("KesselFx", "KESSEL FX", "EFFECT BUS"), ("Grund", "GRUND", "BASS VOICE"), ("GrundFx", "GRUND FX", "BASS EXPANDER"),
]
GREYS = {"#07080a", "#17181d", "#212329", "#34363f", "#d9dbe2", "#8a8d99", "#e6e7ec", "#141519", "#4a4c57"}


def accent(svg):
    """The instrument's colour: its header bar, else the bar over its first section."""
    rects = re.findall(r"<rect\b[^>]*/>", svg)
    for h in (1.08, 0.88):
        for r in rects:
            f = attr(r, "fill")
            if f and f.lower() not in GREYS and 'height="' in r and abs(num(r, "height") - h) < 0.01:
                return f
    return "#ff4a4a"


def run(prev=None):
    res = os.path.join(ROOT, "instruments", "res")
    for slug, name, sub in MODULES:
        p = os.path.join(res, slug + ".svg")
        svg = open(p).read()
        if MARK in svg:
            print(f"{slug}: already converted")
        else:
            acc = accent(svg)
            out = convert(svg, name, sub, acc, acc, "GENRA INSTRUMENTS", ("GENRA", "INSTR."))
            out = out.replace(">", ">\n" + MARK, 1)
            open(p, "w").write(out)
            print(f"{slug}: {acc}")
        if prev:
            os.makedirs(prev, exist_ok=True)
            subprocess.run(["rsvg-convert", "-w", "1400", p, "-o", os.path.join(prev, slug + ".png")], check=True)


if __name__ == "__main__":
    run(sys.argv[2] if len(sys.argv) > 2 and sys.argv[1] == "preview" else None)
