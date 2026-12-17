#!/usr/bin/env python3
"""GENRA CHOP's panel in the look of an old production center (cream case, grey pads, Akai red, green LCD).

Writes res/GenraChop.svg (all text as paths, Inter), the two knobs res/HHKnob.svg, res/HHKnobSmall.svg and
src/GenraChopLayout.hpp (positions in Rack pixels). Every printed text is checked against every other: an overlap stops
the script. Run from anywhere: python3 tools/chop_panel.py
"""
import os
import sys

from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.ttLib import TTFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HP = 38
W = HP * 5.08
H = 128.5
PX = 75 / 25.4

CASE, CASE_TOP, SECTION, EDGE = "#d8d1bf", "#cbc4b1", "#cdc6b3", "#a9a290"
GRAPH, GRAPH_D, CREAM, RED, PAD, LCD = "#3b3a38", "#2a2928", "#ece7da", "#c8312b", "#b9b4a6", "#a9b98c"
YELLOW = "#d6a640"  # LOAD SAMPLE
INK, INK_DIM = "#3b3a38", "#77736a"

FONT_DIR = "/usr/share/fonts/opentype/inter/"
FONTS = {700: "Inter-Bold.otf", 900: "Inter-Black.otf", 600: "Inter-SemiBold.otf"}
_f = {}


def font(w):
    if w not in _f:
        f = TTFont(FONT_DIR + FONTS[w])
        _f[w] = (f.getGlyphSet(), f.getBestCmap(), f["head"].unitsPerEm, f["hmtx"])
    return _f[w]


def twidth(s, size, w, sp):
    gs, cmap, upm, hmtx = font(w)
    return sum(hmtx[cmap.get(ord(c), "space")][0] * size / upm + sp for c in s) - sp


out = []
boxes = []
comps = {}


def e(s):
    out.append(s)


def text(x, y, s, size=1.6, color=INK, w=700, anchor="middle", sp=0.15, check=True, lab=True):
    # the font rule (Project-2501 REGELN, 15 Dec 2026): printed text at least 1.8 mm, labels (centred under knobs and
    # jacks) 2.0 mm; group captions (lab=False) 1.8 mm. (check=False: what the module draws, only in the preview)
    if check:
        size = max(size, 2.0 if anchor == "middle" and lab else 1.8)
    gs, cmap, upm, hmtx = font(w)
    sc = size / upm
    tw = twidth(s, size, w, sp)
    cx = x - (tw / 2 if anchor == "middle" else (tw if anchor == "end" else 0))
    if check:
        boxes.append((cx, y - size * 0.75, cx + tw, y + 0.05, s))
    paths = []
    for c in s:
        g = cmap.get(ord(c), "space")
        pen = SVGPathPen(gs)
        gs[g].draw(TransformPen(pen, (sc, 0, 0, -sc, cx, y)))
        d = pen.getCommands()
        if d:
            paths.append(d)
        cx += hmtx[g][0] * sc + sp
    if paths:
        e(f'<path fill="{color}" d="{" ".join(paths)}"/>')
    return tw


def rect(x, y, w, h, fill, rx=1.0, stroke=None, sw=0.3):
    st = f' stroke="{stroke}" stroke-width="{sw}"' if stroke else ""
    e(f'<rect x="{x:.2f}" y="{y:.2f}" width="{w:.2f}" height="{h:.2f}" rx="{rx}" fill="{fill}"{st}/>')


def comp(name, x, y, *extra):
    comps[name] = (x, y) + extra


# ---------------------------------------------------------------- case
rect(0, 0, W, H, CASE, 0)
rect(0, 0, W, 1.6, CASE_TOP, 0)

# ---------------------------------------------------------------- header: GENRA | CHOP PRODUCTION CENTER, transport
tw = text(5, 10.2, "GENRA", 8.6, INK, 900, "start", 0.5)
bx = 5 + tw + 2.6
rect(bx, 3.3, 1.3, 7.2, RED, 0.2)
text(bx + 2.8, 6.0, "CHOP", 1.9, INK_DIM, 700, "start", 0.35)
text(bx + 2.8, 9.6, "PRODUCTION CENTER", 1.9, INK_DIM, 700, "start", 0.35)
# PLAY and the four header knobs
# STOP and PLAY bigger (14.6 x 8.4 mm), easier to find and to hit
# SAMPLE (the whole sample) flush with the LCD's right edge, STOP flush with the waveform's left edge
comp("SPLAY", 80.4, 2.4, 15.6, 8.4)
comp("STOP", 99.0, 2.4, 14.6, 8.4)
comp("PLAY", 114.6, 2.4, 14.6, 8.4)
comp("TAB_MAIN", 130.2, 2.4, 9.4, 8.4)
comp("TAB_SONG", 140.2, 2.4, 9.4, 8.4)
for name, x, label in (("BPM", 155.0, "BPM"), ("SWING", 168.5, "SWING"), ("VOL", 182.0, "CHOP")):  # BREAK went (2.7.0: GENRA CHOP BREAK)
    comp(name, x, 6.0)
    text(x, 12.6, label, 1.45, INK, 700)

# ---------------------------------------------------------------- left: the LCD, the fields, the pads, CHOP
rect(4, 15, 92, 16.6, GRAPH, 1.2)
comp("LCD", 5.4, 16.4, 89.2, 13.8)
for name, x0, x1 in (("ERA", 4, 25), ("STYLE", 27, 59), ("PBARS", 61, 73), ("KEY", 75, 96)):  # PBARS: the pattern length (2.15.0)
    rect(x0, 33.2, x1 - x0, 6.2, GRAPH, 0.8)
    comp(name, x0, 33.2, x1 - x0, 6.2)

rect(3, 41.2, 51.5, 50.6, SECTION, 1.2, EDGE)
PAD_SIZE, PAD_GAP = 10.6, 0.8
PADS_W = 4 * PAD_SIZE + 3 * PAD_GAP
PX0 = 3 + (51.5 - PADS_W) / 2
for r in range(4):
    for c in range(4):
        x = PX0 + c * (PAD_SIZE + PAD_GAP)
        y = 42.0 + r * (PAD_SIZE + PAD_GAP)
        comp(f"PAD{r * 4 + c}", x, y, PAD_SIZE, PAD_SIZE)
# the pad banks A-D (64 chops) under the pads
BKW = (PADS_W - 3 * PAD_GAP) / 4
for i in range(4):
    comp(f"BANK{i}", PX0 + i * (BKW + PAD_GAP), 87.2, BKW, 4.0)

rect(55.5, 41.2, 41.5, 50.6, SECTION, 1.2, EDGE)
text(56.9, 46.5, "CHOP", 1.8, INK, 900, "start", 0.25)
# 2.11.0: M (MUTE) and L (LOCK) of the chop track next to its title (drawn by the module, lit when on)
comp("ML_M4", 63.6, 43.3, 4.0, 4.4)
comp("ML_L4", 68.1, 43.3, 4.0, 4.4)
# 2.7.0: the cut (Transient / Equal) and, next to it, the kind of chop pattern (PAT); 2.11.0 a little narrower
rect(72.7, 42.4, 11.6, 6.2, GRAPH, 0.8)
comp("MODE", 72.7, 42.4, 11.6, 6.2)
rect(84.8, 42.4, 11.4, 6.2, "#7a2e22", 0.8)
comp("CPAT", 84.8, 42.4, 11.4, 6.2)
for name, x, label in (("MUTATE", 61.4, "MUTATE"), ("PITCH", 71.3, "PITCH"), ("CHOPS", 81.2, "CHOPS"), ("MOVE", 91.1, "MOVE")):
    comp(name, x, 56.4)
    text(x, 64.1, label, 1.45, INK, 700)
BW, BG = 9.4, 0.8
# LOAD SAMPLE sits next to the waveform (used often); the chop track's own NEW is gone (NEW ALL does it)
comp("LOCK", 56.2, 66.4, BW, 6.6)
comp("REC", 56.2 + (BW + BG), 66.4, BW, 6.6)
comp("LOAD", 56.2 + 2 * (BW + BG), 66.4, 2 * BW + BG, 6.6)
for i, name in enumerate(("ROOT", "UNDO", "SAVE", "CLEAR")):
    comp(name, 56.2 + i * (BW + BG), 74.8, BW, 6.6)
comp("NEWALL", 56.2, 83.6, 39.8, 6.6)

# ---------------------------------------------------------------- right: the waveform, the four tracks
rect(99, 15, 90, 24.4, GRAPH, 1.2)
comp("WAVE", 100.2, 16.2, 87.6, 15.6)
# WARP: on/off, how, the tempo (sample > beat), x2 / /2; then LOOP (the whole sample in time) and its length in bars;
# the stretcher top right in the waveform
comp("WARP", 100.6, 32.4, 11.2, 5.6)
comp("WMODE", 112.4, 32.4, 16.2, 5.6)
comp("WBPM", 129.2, 32.4, 20.6, 5.6)
comp("WX2", 150.4, 32.4, 6.8, 5.6)
comp("WD2", 157.8, 32.4, 6.8, 5.6)
comp("LOOP", 165.4, 32.4, 10.0, 5.6)
comp("LBARS", 176.0, 32.4, 11.8, 5.6)
comp("WALGO", 164.6, 17.0, 22.6, 4.4)
# 2.11.0: the melody is MOTIV (as in GENRA TECHNO): field MOTIF, VARY large, DENS; RANGE, OCT, CHOP small
TRACKS = (("DRUMS", "DENS", "CHOP"), ("BASS", "DENS", "OCT"), ("MOTIV", "DENS", "CHOP"), ("PADS", "DENS", "CHOP"))
CW, CG = 21.6, 1.2
for t, (name, k1, k2) in enumerate(TRACKS):
    x = 99 + t * (CW + CG)
    rect(x, 41.2, CW, 43.6, SECTION, 1.2, EDGE)
    rect(x, 41.2, CW, 5.6, GRAPH, 1.2)
    rect(x, 44.0, CW, 2.8, GRAPH, 0)
    text(x + CW / 2, 45.2, name, 1.75, CREAM, 900, "middle", 0.25)
    # 2.11.0: M (MUTE) left and L (LOCK) right in the header (drawn by the module, lit when on)
    comp(f"ML_M{t}", x + 0.9, 42.0, 4.0, 4.0)
    comp(f"ML_L{t}", x + CW - 4.9, 42.0, 4.0, 4.0)
    rect(x + 1.4, 48.6, CW - 2.8, 6.0, GRAPH, 0.8)
    comp(f"TMODE{t}", x + 1.4, 48.6, CW - 2.8, 6.0)
    if name == "MOTIV":
        # VARY with a dotted ring (the knob that makes the motif), DENS beside it; RANGE, OCT, CHOP small below
        vx, vy = x + 5.6, 60.4
        import math as _m
        for i in range(25):
            a = _m.radians(135 + i * 270 / 24)
            e(f'<circle cx="{vx + 5.0 * _m.cos(a):.2f}" cy="{vy + 5.0 * _m.sin(a):.2f}" r="0.22" fill="{RED}"/>')
        comp("VARY", vx, vy)
        comp(f"DENS{t}", x + 16.0, vy)
        text(vx, 66.9, "VARY", 1.45, INK, 700)
        text(x + 16.0, 66.9, k1, 1.45, INK, 700)
        for i, (nm, lab) in enumerate((("RANGE", "RANGE"), ("OCT", "OCT"), (f"TK2_{t}", "CHOP"))):
            kx = x + 3.9 + i * 6.9
            comp(nm, kx, 70.6)
            text(kx, 74.9, lab, 1.2, RED if lab == "CHOP" else INK, 700, "middle", 0.1)
    else:
        comp(f"DENS{t}", x + 5.6, 62.6)
        comp(f"TK2_{t}", x + 16.0, 62.6)
        text(x + 5.6, 70.4, k1, 1.45, INK, 700)
        text(x + 16.0, 70.4, k2, 1.45, RED if k2 == "CHOP" else INK, 700)
    comp(f"TNEW{t}", x + 1.4, 75.6, (CW - 2.8) * 0.55 - 0.4, 6.6)
    comp(f"TCLR{t}", x + 1.4 + (CW - 2.8) * 0.55 + 0.4, 75.6, (CW - 2.8) * 0.45 - 0.4, 6.6)
comp("BARS", 99, 86.8, 90, 3.6)

# ---------------------------------------------------------------- the SONG page (Umbau 2026: ABLAUF in the main module)
# Only places: the module draws the page over the right side when SONG is chosen (MAIN | SONG in the header); the pads,
# the bank keys and the LCD are the same as on MAIN.
comp("S_MODE", 4, 33.2, 21, 6.2)
comp("S_FORM", 27, 33.2, 46, 6.2)
comp("S_LOOP", 75, 33.2, 21, 6.2)
comp("S_PAGE", 99, 15, 90, 77.0)
comp("S_LIST", 99, 15, 90, 50.4)
for i in range(6):
    comp(f"S_BTN{i}", 99 + i * 15 + 0.4, 67.2, 14.2, 6.2)
comp("S_VAR", 99, 75.2, 90, 16.6)
for i in range(6):
    comp(f"S_PART{i}", 101 + i * 14 + 0.3, 81.0, 13.4, 5.6)
comp("S_MAKE", 146.0, 87.4, 41.0, 3.8)

# ---------------------------------------------------------------- the jacks
rect(3, 95.0, W - 6, 31.3, GRAPH, 1.4)
J = 9.4
Y1, Y2 = 104.4, 119.0


def jack(name, x, y, label, plate=False):
    comp(name, x, y)
    text(x, y - 5.7, label, 1.4, CREAM if not plate else CREAM, 700)


def plate(x0, n, y, title=None):
    w = n * J
    rect(x0 - J / 2 + 0.3, y - 8.2, w - 0.6, 13.0, GRAPH_D, 0.8)
    rect(x0 - J / 2 + 1.0, y - 8.2, w - 2.0, 0.5, RED, 0.2)


x = 9.6
for i, (n, lb) in enumerate((("CLK_IN", "CLK"), ("RST_IN", "RST"), ("RUN_IN", "RUN"), ("NEW_IN", "NEW"))):
    jack(n, x + i * J, Y1, lb)
x = 52.0
plate(x, 8, Y1)
for i, lb in enumerate(("KICK", "SNR", "CH", "OH", "CLAP", "RIM", "TOM", "PERC")):  # GENRA CHOP's own order
    jack(f"DRUM{i}", x + i * J, Y1, lb, True)
for i, (n, lb) in enumerate((("ROWCV_IN", "ROW CV"), ("PADCV_IN", "PAD CV"), ("NEXT_IN", "NEXT"))):
    jack(n, 128.0 + i * J, Y1, lb)
x = 160.0
plate(x, 3, Y1)
jack("CLK_OUT", x, Y1, "CLK", True)
jack("RST_OUT", x + J, Y1, "RST", True)
jack("BAR_OUT", x + 2 * J, Y1, "BAR", True)

x = 9.6
plate(x, 5, Y2)
for i, lb in enumerate(("V/OCT", "GATE", "VEL", "ACC", "SLIDE")):
    jack(f"BASS{i}", x + i * J, Y2, lb, True)
x = 9.6 + 5 * J + 3.0
plate(x, 5, Y2)
for i, lb in enumerate(("V/OCT", "GATE", "VEL", "ACC", "SLIDE")):
    jack(f"MEL{i}", x + i * J, Y2, lb, True)
x = 9.6 + 10 * J + 6.0
plate(x, 4, Y2)
for i, lb in enumerate(("V/OCT", "GATE", "VEL", "MOD")):
    jack(f"PADO{i}", x + i * J, Y2, lb, True)
jack("PREV_IN", 147.1, Y2, "PREV")
rect(155.9 - J / 2 + 0.9, Y2 - 8.2, 8.8 + J - 1.8, 13.0, GRAPH_D, 0.8)
rect(155.9 - J / 2 + 1.6, Y2 - 8.2, 8.8 + J - 3.2, 0.5, RED, 0.2)
jack("END_OUT", 155.9, Y2, "END", True)
jack("ROW_OUT", 164.7, Y2, "ROW", True)
x = W - 9.6 - J
plate(x, 2, Y2)
jack("CHOP_L", x, Y2, "CHOP L", True)
jack("CHOP_R", x + J, Y2, "CHOP R", True)
# group names in the gap between the rows (small, dim)
for gx, gn in ((9.6 + 2 * J, "BASS"), (9.6 + 7 * J + 3.0, "MELODY"), (9.6 + 11.5 * J + 6.0, "PADS")):
    text(gx, 125.3, gn, 1.3, "#8f8a7c", 700, lab=False)
text(52.0 + 3.5 * J, 110.3, "DRUMS", 1.3, "#8f8a7c", 700, lab=False)
text(137.4, 110.3, "SONG IN", 1.3, "#8f8a7c", 700, lab=False)
text(155.9, 125.3, "SONG", 1.3, "#8f8a7c", 700, lab=False)

# ---------------------------------------------------------------- checks
bad = []
for i in range(len(boxes)):
    for j in range(i + 1, len(boxes)):
        a, b = boxes[i], boxes[j]
        if a[0] < b[2] - 0.05 and b[0] < a[2] - 0.05 and a[1] < b[3] - 0.05 and b[1] < a[3] - 0.05:
            bad.append((a[4], b[4]))
if bad:
    print("texts overlap:", bad)
    sys.exit(1)
# jacks must not touch each other (8.4 mm wide)
jk = [(k, v) for k, v in comps.items() if len(v) == 2 and (k.endswith(("_IN", "_OUT", "_L", "_R")) or k[:-1] in
      ("DRUM", "BASS", "MEL", "PADO"))]
for i in range(len(jk)):
    for j in range(i + 1, len(jk)):
        (n1, (x1, y1)), (n2, (x2, y2)) = jk[i], jk[j]
        if abs(y1 - y2) < 1 and abs(x1 - x2) < 8.6:
            print("jacks too close:", n1, n2)
            sys.exit(1)
if max(v[0] for v in comps.values()) > W - 4:
    print("something past the right edge")
    sys.exit(1)

svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{W:.2f}mm" height="{H}mm" viewBox="0 0 {W:.2f} {H}">' +
       "".join(out) + "</svg>")
os.makedirs(os.path.join(ROOT, "res"), exist_ok=True)
open(os.path.join(ROOT, "res", "GenraChop.svg"), "w").write(svg)


def knob(path, d):
    r = d / 2
    s = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{d}mm" height="{d}mm" viewBox="0 0 {d} {d}">'
         f'<circle cx="{r}" cy="{r}" r="{r}" fill="#2e2d2b"/>'
         f'<circle cx="{r}" cy="{r}" r="{r * 0.86:.3f}" fill="{GRAPH}"/>'
         f'<rect x="{r - 0.3:.3f}" y="{d * 0.08:.3f}" width="0.6" height="{r * 0.62:.3f}" rx="0.3" fill="{CREAM}"/></svg>')
    open(os.path.join(ROOT, "res", path), "w").write(s)


knob("HHKnob.svg", 8.4)
knob("HHKnobSmall.svg", 6.6)
knob("HHKnobTiny.svg", 5.0)  # 2.11.0: MOTIV's RANGE, OCT, CHOP

# ---------------------------------------------------------------- layout header (Rack px)
lines = ["// generated by tools/chop_panel.py - do not edit", "#pragma once", "namespace hhl {",
         f"static const float W = {W * PX:.3f}f;"]
for k, v in comps.items():
    vals = ", ".join(f"{a * PX:.3f}f" for a in v)
    lines.append(f"static const float {k}[{len(v)}] = {{{vals}}};")
lines.append("} // namespace hhl")
open(os.path.join(ROOT, "src", "GenraChopLayout.hpp"), "w").write("\n".join(lines) + "\n")
print(f"res/GenraChop.svg: {HP} HP, {len(comps)} parts")

# ---------------------------------------------------------------- preview (python3 tools/chop_panel.py --preview x.png)
if "--preview" in sys.argv:
    out.clear()
    LABELS = {"SPLAY": "SAMPLE", "WARP": "WARP", "WX2": "x2", "WD2": "/2", "LOOP": "LOOP", "LOAD": "LOAD SAMPLE", "CLEAR": "CLEAR", "REC": "REC", "LOCK": "LOCK", "ROOT": "ROOT", "UNDO": "UNDO", "SAVE": "SAVE",
              "NEWALL": "NEW ALL", "PLAY": "PLAY", "STOP": "STOP"}
    CHORDS = ["F#m7", "Bm9", "Dmaj", "C#7", "F#m", "Am7", "E", "Bm"]
    for k, v in comps.items():
        if len(v) == 2:
            tiny = k in ("RANGE", "OCT", "TK2_2")
            big = k in ("MUTATE", "PITCH", "CHOPS", "MOVE", "VARY") or (k.startswith(("DENS", "TK2_")) and not tiny)
            hdr = k in ("BPM", "SWING", "VOL")
            if big or hdr or tiny:
                r = 4.2 if big else (2.5 if tiny else 3.3)
                e(f'<circle cx="{v[0]}" cy="{v[1]}" r="{r}" fill="#2e2d2b"/><circle cx="{v[0]}" cy="{v[1]}" r="{r*0.86}" fill="{GRAPH}"/>'
                  f'<rect x="{v[0]-0.3}" y="{v[1]-r*0.84}" width="0.6" height="{r*0.62}" fill="{CREAM}"/>')
            else:
                e(f'<circle cx="{v[0]}" cy="{v[1]}" r="3.9" fill="#1e1d1c" stroke="#c9c4b6" stroke-width="0.6"/><circle cx="{v[0]}" cy="{v[1]}" r="1.6" fill="#000"/>')
        else:
            x, y, w, h = v
            if k.startswith("PAD"):
                i = int(k[3:])
                i = (3 - i // 4) * 4 + i % 4  # as on an MPC: pad 1 bottom left
                e(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="1.2" fill="{PAD}" stroke="#8f8a7c" stroke-width="0.4"/>')
                text(x + w / 2, y + 3.0, str(i + 1), 1.5, INK_DIM, 700, check=False)
                if i < 8:
                    text(x + w / 2, y + h / 2 + 1.6, CHORDS[i], 2.1, INK, 700, check=False)
            elif k.startswith("BANK"):
                i = int(k[4:])
                e(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="0.6" fill="{RED if i == 0 else GRAPH}"/>')
                text(x + w / 2, y + h / 2 + 0.55, "ABCD"[i], 1.5, CREAM, 700, check=False)
            elif k in LABELS:
                col = RED if k in ("REC", "NEWALL", "PLAY") else (YELLOW if k in ("LOAD", "SPLAY") else ("#55534f" if k in ("WARP", "WX2", "WD2") else (RED if k == "LOOP" else GRAPH)))
                e(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="0.8" fill="{col}"/>')
                text(x + w / 2, y + h / 2 + 0.7, LABELS[k], 1.7, "#2a2416" if k in ("LOAD", "SPLAY") else CREAM, 700, check=False)
            elif k.startswith("ML_"):
                on = k in ("ML_L0", "ML_M1")  # the example: DRUMS locked, BASS muted
                col = (RED if k[3] == "M" else YELLOW) if on else "#55534f"
                e(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="0.6" fill="{col}"/>')
                text(x + w / 2, y + h / 2 + 0.6, k[3], 1.6, "#2a2416" if on and k[3] == "L" else CREAM, 700, check=False)
            elif k.startswith("TCLR"):
                e(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="0.8" fill="{GRAPH}"/>')
                text(x + w / 2, y + h / 2 + 0.6, "CLEAR", 1.45, CREAM, 700, check=False)
            elif k == "WALGO":
                hw = w / 2
                e(f'<rect x="{x}" y="{y}" width="{hw - 0.2}" height="{h}" rx="0.6" fill="{YELLOW}"/>')
                e(f'<rect x="{x + hw + 0.2}" y="{y}" width="{hw - 0.2}" height="{h}" rx="0.6" fill="#55534f"/>')
                text(x + hw / 2, y + h / 2 + 0.55, "RUBBER", 1.35, "#2a2416", 700, check=False)
                text(x + hw * 1.5, y + h / 2 + 0.55, "SIGNAL", 1.35, CREAM, 700, check=False)
            elif k == "WMODE":
                e(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="0.8" fill="#55534f"/>')
                text(x + 1.5, y + h / 2 + 0.6, "AUTO  v", 1.6, CREAM, 700, "start", check=False)
            elif k == "LBARS":
                e(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="0.8" fill="#55534f"/>')
                text(x + 1.2, y + h / 2 + 0.6, "AUTO 4 v", 1.45, CREAM, 700, "start", check=False)
            elif k == "WBPM":
                e(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="0.6" fill="{LCD}"/>')
                text(x + w / 2, y + h / 2 + 0.7, "87 > 92 BPM", 1.6, "#24301a", 700, check=False)
            elif k.startswith("TNEW"):
                e(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="0.8" fill="{RED}"/>')
                text(x + w / 2, y + h / 2 + 0.7, "NEW", 1.7, CREAM, 700, check=False)
            elif k == "LCD":
                e(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="0.4" fill="{LCD}"/>')
                text(x + 2, y + 4.4, "90s > EAST COAST BOOM BAP", 2.4, "#24301a", 700, "start", check=False)
                text(x + 2, y + 8.4, "92 BPM   F#m   SWING 58%", 2.2, "#24301a", 700, "start", check=False)
                text(x + 2, y + 12.0, "SMPL soul_loop_03   KEY:AUTO", 1.9, "#3a4a2a", 700, "start", check=False)
            elif k == "CPAT":
                text(x + 1.0, y + h / 2 + 0.6, "PAT AUTO v", 1.5, CREAM, 700, "start", check=False)
            elif k in ("ERA", "STYLE", "PBARS", "KEY", "MODE") or k.startswith("TMODE"):
                lab = {"ERA": "ERA 90s", "STYLE": "STYLE  East Coast", "PBARS": "BARS 4", "KEY": "KEY Auto F#m", "MODE": "Transient"}.get(k)
                if lab is None:
                    lab = ["STYLE", "FOLLOW", "HIP-HOP · 03", "SUSTAIN"][int(k[-1])]
                text(x + 1.5, y + h / 2 + 0.7, lab + " v", 1.7, CREAM, 700, "start", check=False)
            elif k == "WAVE":
                import math
                pts = " ".join(f"{x + i * w / 200:.2f},{y + h / 2 + math.sin(i * 0.7) * math.sin(i * 0.05) * h * 0.4:.2f}" for i in range(200))
                e(f'<polyline points="{pts}" fill="none" stroke="{LCD}" stroke-width="0.25"/>')
                for i in range(1, 16):
                    e(f'<rect x="{x + i * w / 16}" y="{y}" width="0.25" height="{h}" fill="{RED}"/>')
            elif k == "BARS":
                for i in range(4):
                    e(f'<rect x="{x + i * w / 4 + 0.4}" y="{y}" width="{w / 4 - 0.8}" height="{h}" rx="0.6" fill="{RED if i == 1 else GRAPH}"/>')

    SONG = "--song" in sys.argv
    for k in ("TAB_MAIN", "TAB_SONG"):
        x, y, w, h = comps[k]
        on = (k == "TAB_SONG") == SONG
        e(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="0.8" fill="{RED if on else GRAPH}"/>')
        text(x + w / 2, y + h / 2 + 0.6, k[4:], 1.6, CREAM, 700, check=False)
    if SONG:
        # left: the LCD shows the song, the fields become MODE / FORM / LOOP
        x, y, w, h = comps["LCD"]
        e(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="0.4" fill="{LCD}"/>')
        text(x + 2, y + 4.4, "SONG  ROW 3/10  HOOK", 2.4, "#24301a", 700, "start", check=False)
        text(x + 2, y + 8.4, "PAD A4  BAR 2/8   NEXT: A3 VERSE 2", 2.0, "#24301a", 700, "start", check=False)
        text(x + 2, y + 12.0, "92 BPM   F#m   3:12 / 4:40", 1.9, "#3a4a2a", 700, "start", check=False)
        for (x0, x1), lab, col in (((4, 25), "PATT | SONG", GRAPH), ((27, 73), "SONG FORM  AUTO v", GRAPH), ((75, 96), "LOOP  OFF", GRAPH)):
            rect(x0, 33.2, x1 - x0, 6.2, col, 0.8)
            if lab.startswith("PATT"):
                hw = (x1 - x0) / 2
                rect(x0 + hw, 33.2, hw, 6.2, RED, 0.8)
                text(x0 + hw / 2, 37.0, "PATT", 1.6, CREAM, 700, check=False)
                text(x0 + hw * 1.5, 37.0, "SONG", 1.6, CREAM, 700, check=False)
            else:
                text(x0 + 1.5, 37.0, lab, 1.7, CREAM, 700, "start", check=False)
        # the pads: the 16 pattern pads of the bank
        NAMES = ["INTRO", "VERSE", "VERSE 2", "HOOK", "HOOK 2", "BRIDGE", "BREAK", "OUTRO", "VAR 1", "VAR 2", "", "", "", "", "", ""]
        PCOL = ["#a9b98c", "#8f8a7c", "#8f8a7c", "#d6a640", "#d6a640", "#9a6fa8", "#6f8fa8", "#c87a4a", "#8f8a7c", "#d6a640"]
        for k, v in comps.items():
            if k.startswith("PAD") and len(v) == 4:
                x, y, w, h = v
                i = int(k[3:]); i = (3 - i // 4) * 4 + i % 4
                e(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="1.2" fill="{PAD}" stroke="{"#c8312b" if i == 3 else "#8f8a7c"}" stroke-width="{0.9 if i == 3 else 0.4}"/>')
                text(x + w / 2, y + 3.0, "A" + str(i + 1), 1.5, INK_DIM, 700, check=False)
                if NAMES[i]:
                    rect(x + 1.2, y + h - 2.4, w - 2.4, 1.0, PCOL[i], 0.4)
                    text(x + w / 2, y + h / 2 + 1.2, NAMES[i], 1.45 if len(NAMES[i]) > 5 else 1.7, INK, 700, check=False)
        # right: the song list and the variation (the tracks are on the MAIN page)
        rect(99, 15, 90, 77.0, CASE, 0)
        rect(99, 15, 90, 50.4, GRAPH, 1.2)
        text(101.5, 19.2, "SONG", 1.8, CREAM, 700, "start", 0.3)
        text(186.5, 19.2, "PAD      BARS   FILL", 1.4, "#8f8a7c", 700, "end", 0.2)
        rows = [("INTRO", "A1", 4, ""), ("VERSE", "A2", 16, ""), ("HOOK", "A4", 8, "FILL"), ("VERSE 2", "A3", 16, ""),
                ("HOOK", "A4", 8, ""), ("HOOK 2", "A5", 8, "FILL"), ("BRIDGE", "A6", 8, ""), ("BREAK", "A7", 4, ""),
                ("HOOK 2", "A5", 8, ""), ("OUTRO", "A8", 4, "")]
        for r, (nm, pd, bars, fill) in enumerate(rows):
            y = 21.2 + r * 4.3
            play = r == 2
            rect(100.4, y, 87.2, 3.9, "#55534f" if play else "#323130", 0.5)
            if play:
                rect(100.4, y, 1.0, 3.9, RED, 0.3)
            text(102.6, y + 2.8, f"{r + 1:2d}", 1.5, "#8f8a7c", 700, "start", check=False)
            text(108.0, y + 2.8, nm, 1.7, CREAM, 700, "start", check=False)
            text(158.0, y + 2.8, pd, 1.6, LCD, 700, "middle", check=False)
            text(170.5, y + 2.8, str(bars), 1.6, CREAM, 700, "middle", check=False)
            if fill:
                text(182.0, y + 2.8, fill, 1.4, "#d6a640", 700, "middle", check=False)
        # buttons under the list
        BWS = 90 / 6
        for i, lb in enumerate(("INSERT", "DELETE", "CLEAR", "CLR ALL", "UNDO", "MIDI")):
            rect(99 + i * BWS + 0.4, 67.2, BWS - 0.8, 6.2, GRAPH, 0.8)
            text(99 + i * BWS + BWS / 2, 71.0, lb, 1.45, CREAM, 700, check=False)
        # variation: the six parts and MAKE SONG
        rect(99, 75.2, 90, 16.6, SECTION, 1.2, EDGE)
        text(101.5, 79.4, "VARIATION", 1.7, INK, 900, "start", 0.3)
        PW = 84 / 6
        PARTS = ["INTRO", "VERSE", "HOOK", "BRIDGE", "BREAK", "OUTRO"]
        PC = ["#a9b98c", "#8f8a7c", "#d6a640", "#9a6fa8", "#6f8fa8", "#c87a4a"]
        for i, lb in enumerate(PARTS):
            x = 101 + i * PW
            rect(x + 0.3, 81.0, PW - 0.6, 5.6, GRAPH, 0.8)
            rect(x + 1.2, 85.4, PW - 2.4, 0.7, PC[i], 0.3)
            text(x + PW / 2, 84.3, lb, 1.4, CREAM, 700, check=False)
        rect(146.0, 87.4, 41.0, 3.8, RED, 0.8)
        text(166.5, 89.9, "MAKE SONG", 1.5, CREAM, 700, check=False)
        text(101.5, 90.2, "PART: pad as song part", 1.2, INK_DIM, 700, "start", check=False)
    prev = svg.replace("</svg>", "".join(out) + "</svg>")
    open("/tmp/hh_preview.svg", "w").write(prev)
    import subprocess
    subprocess.run(["rsvg-convert", "-w", "1500", "/tmp/hh_preview.svg", "-o", sys.argv[sys.argv.index("--preview") + 1]], check=True)
