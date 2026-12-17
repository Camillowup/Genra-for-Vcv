#!/usr/bin/env python3
"""Panel of SPLITTER, the fractal drum synth (8 Dec 2026), in the dark family look (accent: drums violet); tools/panels/retro.py and
techno.py turn it into the looks of GENRA CHOP and GENRA TECHNO.

Usage:  splitter_panel.py real                -> res/Splitter.svg (text as paths) + shared/src/splitter/SplitterLayout.hpp
        grund_panel.py preview OUT.png [RACK]   -> preview with Rack components and mock display content
                                                   (RACK: a Rack source tree, for res/ComponentLibrary; default ../ext/Rack)

Coordinates in mm (42 HP, height 128.5 mm). Approved sketches: Project-2501/entwuerfe/splitter/. The C++ side converts with mm2px().
The panel holds what never changes; the module widget draws the display and the text in the two fields (model, filter).
"""
import math
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from panellib import genra_strip, SLOT, dim  # noqa: E402

from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.ttLib import TTFont

MODE = sys.argv[1] if len(sys.argv) > 1 else "real"
PREVIEW = MODE == "preview"
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
RACK = sys.argv[3] if PREVIEW and len(sys.argv) > 3 else os.path.join(ROOT, "..", "ext", "Rack")
CL = os.path.join(RACK, "res", "ComponentLibrary")

HP = 42
W, H = HP * 5.08, 128.5
BG, PLATE, LINE, TXT, DIM, DARK = "#17181d", "#212329", "#34363f", "#d9dbe2", "#8a8d99", "#07080a"
TITLE, RING = "#e6e7ec", "#4a4c57"
# the drum track colour (as DRUM-X)
ACC = "#7b6cff"

# component radii (mm)
R = {"small": 3.84, "knob": 4.8, "large": 6.1, "jack": 4.0, "button": 3.6}
KIND = {"small": "RoundSmallBlackKnob", "knob": "RoundBlackKnob", "large": "RoundLargeBlackKnob"}


FONT_DIR = "/usr/share/fonts/opentype/inter/"
FONTS = {400: "Inter-Regular.otf", 500: "Inter-Medium.otf", 600: "Inter-SemiBold.otf", 700: "Inter-Bold.otf",
         800: "Inter-ExtraBold.otf"}
_fonts = {}
out, comps, extra, fields = [], [], {}, {}


def font(weight):
    if weight not in _fonts:
        f = TTFont(FONT_DIR + FONTS[weight])
        _fonts[weight] = (f.getGlyphSet(), f.getBestCmap(), f["head"].unitsPerEm, f["hmtx"])
    return _fonts[weight]


def e(s):
    out.append(s)


RULE = True  # the font rule applies to the printed panel, not to what the module draws (preview mock)


def text(x, y, s, size=1.8, color=DIM, weight=600, anchor="middle", sp=0.25):
    # the font rule (Project-2501 REGELN, 15 Dec 2026): at least 1.8 mm, labels (centred) 2.0 mm
    if RULE:
        big = max(size, 2.0 if anchor == "middle" else 1.8)
        if big > size and len(s) > 1:  # keep the word about as wide as before: the letters move closer together
            w0 = width(s, size, weight, sp)
            sp = max(0.03, sp - (width(s, big, weight, sp) - w0 * 1.06) / (len(s) - 1))
        size = big
    gs, cmap, upm, hmtx = font(weight)
    scale = size / upm
    glyphs = [cmap.get(ord(c), "space") for c in s]
    w = sum(hmtx[g][0] * scale + sp for g in glyphs) - sp
    cx = x - (w / 2 if anchor == "middle" else (w if anchor == "end" else 0))
    paths = []
    for g in glyphs:
        pen = SVGPathPen(gs)
        gs[g].draw(TransformPen(pen, (scale, 0, 0, -scale, cx, y)))
        if pen.getCommands():
            paths.append(pen.getCommands())
        cx += hmtx[g][0] * scale + sp
    if paths:
        e(f'<path fill="{color}" d="{" ".join(paths)}"/>')


def width(s, size, weight, sp):
    gs, cmap, upm, hmtx = font(weight)
    return sum(hmtx[cmap.get(ord(c), "space")][0] * size / upm + sp for c in s) - sp


def tint(f):
    """The accent mixed onto the plate (f: the accent's share), as on GENRA MONO, MONK and the JIANT voices."""
    c = [int(ACC[i:i + 2], 16) for i in (1, 3, 5)]
    p = [int(PLATE[i:i + 2], 16) for i in (1, 3, 5)]
    return "#" + "".join(f"{round(p[i] + (c[i] - p[i]) * f):02x}" for i in range(3))


def section(x, y, w, h, title):
    e(f'<rect x="{x}" y="{y}" width="{w:.2f}" height="{h}" rx="1.2" fill="{PLATE}"/>')
    e(f'<rect x="{x}" y="{y}" width="{w:.2f}" height="0.88" rx="0.44" fill="{ACC}"/>')
    text(x + w / 2, y + 5.0, title, 2.03, ACC, 800, "middle", 0.75)


def knob(name, x, y, label, kind="knob", hot=False, ring=0.88):
    comps.append((kind, name, x, y))
    r = R[kind] + ring
    e(f'<circle cx="{x}" cy="{y}" r="{r:.2f}" fill="none" stroke="{ACC if hot else RING}" stroke-width="0.29" '
      f'stroke-dasharray="0.29 0.73" stroke-linecap="round"/>')
    text(x, y + R[kind] + 3.4, label, 1.7, TXT, 600, "middle", 0.3)


def button(name, x, y, label):
    comps.append(("button", name, x, y))
    text(x, y + R["button"] + 3.0, label, 1.7, TXT, 600, "middle", 0.3)


def lamps(name, x0, dx, y, names, label):
    """A lamp row for a switch parameter; the module places a LampRow at (x0, y), dx apart."""
    extra[name] = (x0, y, dx)
    if label:
        text(x0 - 5.0, y + 0.65, label, 1.6, DIM, 700, "end", 0.3)
    for i, n in enumerate(names):
        e(f'<circle cx="{x0 + i * dx:.2f}" cy="{y}" r="1.25" fill="#0d0e11"/>')
        text(x0 + i * dx, y + 4.0, n, 1.45, TXT, 600, "middle", 0.25)


def jack(name, x, y, label, out_=False):
    comps.append(("output" if out_ else "input", name, x, y))
    if out_:
        e(f'<rect x="{x - 4.6:.2f}" y="{y - 3.9:.2f}" width="9.2" height="10.6" rx="0.9" fill="{tint(0.32)}"/>')
    text(x, y + 5.7, label, 1.5, TXT if out_ else DIM, 600, "middle", 0.25)


def field(name, x, y, w):
    """A dark selection field (the module draws its text); the chevron marks it as a list."""
    fields[name] = (x, y, w, 5.4)
    e(f'<rect x="{x}" y="{y}" width="{w:.2f}" height="5.4" rx="0.9" fill="{DARK}" stroke="{LINE}" stroke-width="0.4"/>')
    e(f'<polyline points="{x + w - 4.2:.2f},{y + 2.1:.2f} {x + w - 3:.2f},{y + 3.4:.2f} {x + w - 1.8:.2f},{y + 2.1:.2f}" '
      f'fill="none" stroke="{ACC}" stroke-width="0.4" stroke-linecap="round" stroke-linejoin="round"/>')




def strip(x0, y, items, line):
    """A jack tray like the GENRA strip (panellib), here with DRUMS in front as on DRUM-X."""
    from panellib import TRAY, TRAY_TOP, TRAY_H
    w = len(items) * SLOT
    e(f'<rect x="{x0 + 0.3:.2f}" y="{y + TRAY_TOP:.2f}" width="{w - 0.6:.2f}" height="{TRAY_H}" rx="1" fill="{TRAY}"/>')
    e(f'<rect x="{x0 + 1.2:.2f}" y="{y + TRAY_TOP:.2f}" width="{w - 2.4:.2f}" height="0.55" rx="0.27" fill="{line}"/>')
    for i, (nm, lb) in enumerate(items):
        jack(nm, x0 + SLOT / 2 + i * SLOT, y, lb)
    return x0 + w


# ---------------------------------------------------------------- frame, header, display
e(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W:.2f}mm" height="{H}mm" viewBox="0 0 {W:.2f} {H}">')
e(f'<rect width="{W:.2f}" height="{H}" fill="{BG}"/>')
text(12.9, 7.6, "SPLITTER", 5.1, TITLE, 800, "start", 1.08)
text(12.9 + width("SPLITTER", 5.1, 800, 1.08) + 3.4, 7.45, "GENRA · FRACTAL DRUMS", 1.76, DIM, 600, "start", 0.47)
# the header: SAVE WAV (the module draws the button) and the preset field at the right, as on every GENRA module
PW = 56.0
fields["PRESETF"] = (W - 3 - PW, 3.4, PW, 5.4)
e(f'<rect x="{W - 3 - PW:.2f}" y="3.4" width="{PW:.2f}" height="5.4" rx="0.9" fill="{DARK}" stroke="{LINE}" stroke-width="0.4"/>')
e(f'<polyline points="{W - 3 - 4.2:.2f},5.5 {W - 3 - 3:.2f},6.8 {W - 3 - 1.8:.2f},5.5" fill="none" stroke="{ACC}" '
  f'stroke-width="0.4" stroke-linecap="round" stroke-linejoin="round"/>')
fields["SAVEB"] = (W - 3 - PW - 2.4 - 24.0, 3.4, 24.0, 5.4)
x, y, w, h = fields["SAVEB"]
e(f'<rect x="{x:.2f}" y="{y}" width="{w:.2f}" height="{h}" rx="0.9" fill="{DARK}"/>')

SW = 23.0                      # strip width
SX = [3 + i * SW for i in range(8)]
MX = SX[-1] + SW + 1.6         # the right column
MW = W - 3 - MX
DISPLAY = (3, 10.5, SX[-1] + SW - 3 - 0.6, 21.0)
e(f'<rect x="{DISPLAY[0]}" y="{DISPLAY[1]}" width="{DISPLAY[2]:.2f}" height="{DISPLAY[3]}" rx="1.6" fill="{DARK}" '
  f'stroke="{LINE}" stroke-width="0.4"/>')

NAMES = ["KICK", "SNARE", "CLAP", "RIM", "C.HAT", "O.HAT", "TOM", "PERC"]
ROWS = [64.4, 73.0, 81.6, 90.2]
STRIP_Y, STRIP_H = 33.0, 74.4
JY_T = 100.6


def small_field(name, x, y, w, h=4.4, chevron=True):
    fields[name] = (x, y, w, h)
    e(f'<rect x="{x:.2f}" y="{y:.2f}" width="{w:.2f}" height="{h}" rx="0.7" fill="{DARK}" stroke="{LINE}" stroke-width="0.3"/>')
    if chevron:
        e(f'<polyline points="{x + w - 2.6:.2f},{y + 1.75:.2f} {x + w - 1.8:.2f},{y + 2.6:.2f} {x + w - 1.0:.2f},{y + 1.75:.2f}" '
          f'fill="none" stroke="{ACC}" stroke-width="0.3" stroke-linecap="round" stroke-linejoin="round"/>')


# ---------------------------------------------------------------- the master: LEVEL, ACCENT, SWING, UNDO
e(f'<rect x="{MX:.2f}" y="10.5" width="{MW:.2f}" height="21.0" rx="1.2" fill="{PLATE}"/>')
ml, mr = MX + MW * 0.27, MX + MW * 0.73


def mknob(name, x, y, label):
    comps.append(("small", name, x, y))
    text(x, y + R["small"] + 2.3, label, 1.35, TXT, 600, "middle", 0.25)


mknob("MLVL", ml, 15.0, "LEVEL")
mknob("ACCENT", mr, 15.0, "ACCENT")
mknob("SWING", ml, 24.8, "SWING")
comps.append(("button", "UNDO", mr, 24.8))
text(mr, 24.8 + R["button"] + 2.5, "UNDO", 1.35, TXT, 600, "middle", 0.25)

# ---------------------------------------------------------------- eight strips in GENRA's order
for i, nm in enumerate(NAMES):
    x0 = SX[i]
    cx = x0 + SW / 2
    e(f'<rect x="{x0 + 0.5:.2f}" y="{STRIP_Y}" width="{SW - 1:.2f}" height="{STRIP_H}" rx="1.2" fill="{PLATE}"/>')
    e(f'<rect x="{x0 + 0.5:.2f}" y="{STRIP_Y}" width="{SW - 1:.2f}" height="0.88" rx="0.44" fill="{ACC}"/>')
    text(cx, STRIP_Y + 4.6, nm, 1.85, ACC, 800, "middle", 0.4)
    # the voice's fractal (the module draws it; a click: a new sound), LOCK under it
    fields[f"THUMB{i}"] = (cx - 6.2, 41.0, 12.4, 12.4)
    e(f'<rect x="{cx - 6.8:.2f}" y="40.4" width="13.6" height="13.6" rx="0.8" fill="{DARK}"/>')
    small_field(f"LOCK{i}", x0 + 3.0, 55.2, SW - 6.0, 4.0, chevron=False)
    e(f'<line x1="{x0 + 2.5:.2f}" y1="60.6" x2="{x0 + SW - 2.5:.2f}" y2="60.6" stroke="{LINE}" stroke-width="0.3"/>')
    for r, y in enumerate(ROWS):
        small_field(f"FN{i}_{r}", x0 + 1.8, y - 2.2, 11.2)
        knob(f"K{i}_{r}", x0 + SW - 5.2, y, "", "small", ring=0.3)
    jack(f"TRIG{i}", cx - 5.4, JY_T, "TRIG")
    jack(f"OUT{i}", cx + 5.4, JY_T, "OUT", True)

# ---------------------------------------------------------------- MIX: the mode, the voices, the stereo out
section(MX, STRIP_Y, MW, STRIP_H, "MIX")
small_field("MODEB", MX + 2.0, 41.0, MW - 4.0, 5.0, chevron=False)
fields["VOICES"] = (MX + 2.0, 48.2, MW - 4.0, 44.0)
e(f'<rect x="{MX + 2.0:.2f}" y="48.2" width="{MW - 4.0:.2f}" height="44.0" rx="0.9" fill="{DARK}"/>')
jack("OUT_L", MX + MW * 0.27, JY_T, "L", True)
jack("OUT_R", MX + MW * 0.73, JY_T, "R", True)

# ---------------------------------------------------------------- jacks: GENRA strip, NEW, CV, POLY
e(f'<rect x="3" y="107.8" width="{W - 6:.2f}" height="17.6" rx="1.2" fill="{PLATE}"/>')
JY = 115.9
x = strip(13, JY, [("IN_DRUMS", "DRUMS"), ("VOCT", "V/OCT"), ("GATE", "GATE"), ("VEL", "VEL"), ("ACC", "ACC")],
          dim(ACC))
x = strip(x + 2.2, JY, [("CLOCK", "CLOCK"), ("RESET", "RESET")], "#5a5c66")
x = strip(x + 4.0, JY, [("IN_NEW", "NEW")], "#34363f")
cvx = x + 4.0
x = strip(cvx, JY, [("IN_CV1", "CV 1"), ("IN_CV2", "CV 2"), ("IN_CV3", "CV 3"), ("IN_CV4", "CV 4")], "#34363f")
text(cvx + 2 * SLOT, JY - 6.3, "KNOB ROWS · POLY 1–8 = VOICES", 1.2, DIM, 700, "middle", 0.25)
jack("OUT_POLY", W - 14.0, JY, "POLY", True)
text(W - 14.0 - 6.2, JY + 0.6, "8 VOICES ›", 1.3, DIM, 700, "end", 0.25)

e("</svg>")
open(os.path.join(ROOT, "res", "Splitter.svg"), "w").write("\n".join(out))
lines = ["// Generated by tools/panels/splitter_panel.py - do not edit", "#pragma once", "namespace slayout {"]
for kind, n, x, y in comps:
    lines.append(f"static const float {n}[2] = {{{x:.3f}f, {y:.3f}f}};")
for n, (x, y, w, h) in fields.items():
    lines.append(f"static const float {n}[4] = {{{x:.3f}f, {y:.3f}f, {w:.3f}f, {h:.3f}f}};  // field x, y, w, h")
lines.append(f"static const float DISPLAY[4] = {{{DISPLAY[0]:.3f}f, {DISPLAY[1]:.3f}f, {DISPLAY[2]:.3f}f, {DISPLAY[3]:.3f}f}};")
lines.append(f"static const int HP = {HP};")
for fam in ("TRIG", "OUT", "THUMB", "LOCK"):
    lines.append(f"static const float* const {fam}_T[8] = {{" + ", ".join(f"{fam}{i}" for i in range(8)) + "};")
lines.append("static const float* const K_T[8][4] = {" + ", ".join("{" + ", ".join(f"K{i}_{r}" for r in range(4)) + "}" for i in range(8)) + "};")
lines.append("static const float* const FN_T[8][4] = {" + ", ".join("{" + ", ".join(f"FN{i}_{r}" for r in range(4)) + "}" for i in range(8)) + "};")
lines.append("}")
os.makedirs(os.path.join(ROOT, "shared", "src", "splitter"), exist_ok=True)
open(os.path.join(ROOT, "shared", "src", "splitter", "SplitterLayout.hpp"), "w").write("\n".join(lines) + "\n")
print("wrote res/Splitter.svg and shared/src/splitter/SplitterLayout.hpp")
