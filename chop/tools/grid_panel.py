#!/usr/bin/env python3
"""GENRA CHOP GRID's panel (the grid editor for GENRA CHOP) in the look of an old production center (cream case, grey pads, Akai red, green LCD).

Writes res/ChopGrid.svg (all text as paths, Inter) and ../shared/src/gridx/GridLayout.hpp (positions in Rack pixels). Every printed text is checked against every other: an overlap stops
the script. Run from anywhere: python3 tools/chop_panel.py
"""
import os
import sys

from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.ttLib import TTFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HP = 52
W = HP * 5.08
H = 128.5
PX = 75 / 25.4

CASE, CASE_TOP, SECTION, EDGE = "#d8d1bf", "#cbc4b1", "#cdc6b3", "#a9a290"
GRAPH, GRAPH_D, CREAM, RED, PAD, LCD = "#3b3a38", "#2a2928", "#ece7da", "#c8312b", "#b9b4a6", "#a9b98c"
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



TRACK_COLORS = ("#8a8fb8", "#9fbf5a", "#5fb7b0", "#d58aa6", "#d9563f")  # drums, bass, melody, pads, chop
# --techno (Umbau 2026): the same panel for GENRA TECHNO (techno/res/TechnoGrid.svg): its header and track colours
# (drums, bass, stab, lead, atmo), then GENRA TECHNO's colours (tools/panels/retro2techno.py)
TECHNO = "--techno" in sys.argv
if TECHNO:
    TRACK_COLORS = ("#7b6cff", "#b8f23a", "#3dc9ff", "#5fe0c8", "#e0779e")

rect(0, 0, W, H, CASE, 0)
rect(0, 0, W, 1.6, CASE_TOP, 0)
tw = text(5, 10.2, "GRID" if TECHNO else "GENRA", 8.6, INK, 900, "start", 0.5)
bx = 5 + tw + 2.6
rect(bx, 3.3, 1.3, 7.2, RED, 0.2)
text(bx + 2.8, 6.0, "GENRA TECHNO" if TECHNO else "CHOP", 1.9, INK_DIM, 700, "start", 0.35)
text(bx + 2.8, 9.6, "GRID EDITOR", 1.9, INK_DIM, 700, "start", 0.35)
comp("LINK", W - 56.0, 7.0)
text(W - 53.4, 7.7, "LINK", 1.7, INK, 700, "start", 0.3)
for i, c in enumerate(TRACK_COLORS):
    rect(W - 41.5 + i * 7.6, 6.2, 6.0, 1.6, c, 0.8)

# the grid (one widget: header line, chord strip, keys, raster, VEL/CHANCE lane)
rect(4, 13.6, W - 8, 79.0, GRAPH, 1.4)
comp("GRID", 5.2, 14.8, W - 10.4, 76.6)

# the four sections
GAP = 3.0
BW = 9.0
secs = []
x = 4.0
w_track = 2 + 5 * BW + 4 * 0.8 + 2
w_view = 2 + 33 + 10 + 2
w_notes = 2 + 33 + 8 + 1.5 + 9 + 2
EW = 7.3
w_edit = 2 + 6 * EW + 5 * 0.8 + 2
w_step = 2 + 2 * 9.0 + 0.8 + 12 + 2
total = w_track + w_view + w_notes + w_step + w_edit
GAP = (W - 8 - total) / 4
SY = 95.2
for name, w in (("TRACK", w_track), ("VIEW", w_view), ("NOTES", w_notes), ("STEP", w_step), ("EDIT", w_edit)):
    rect(x, SY, w, 30.0, SECTION, 1.2, EDGE)
    text(x + w / 2, SY + 4.4, name, 1.9, INK, 900, "middle", 0.4)
    secs.append(x)
    x += w + GAP
tx, vx, nx, stx, ex = secs
for i, name in enumerate(("DRUMS", "BASS", "MEL", "PADS", "CHOP")):
    bxx = tx + 2 + i * (BW + 0.8)
    rect(bxx + 1, SY + 9.8, BW - 2, 1.0, TRACK_COLORS[i], 0.4)
    comp(f"TRK{i}", bxx, SY + 11.8, BW, 6.4)
comp("SOLO", tx + 2, SY + 20.6, 2 * BW + 0.8, 6.4)
comp("NEWTRK", tx + 2 + 2 * (BW + 0.8), SY + 20.6, 3 * BW + 1.6, 6.4)
comp("ACC", stx + 2, SY + 9.8, 9.0, 6.4)
comp("SLIDE", stx + 2, SY + 17.6, 9.0, 6.4)
comp("RATCH", stx + 2 + 9.0 + 0.8 + 6.5, SY + 14.0)
text(stx + 2 + 9.0 + 0.8 + 6.5, SY + 21.6, "RATCHET", 1.35, INK, 700)
for i, name in enumerate(("BAR", "ZOOM", "PITCH")):
    kx = vx + 7.5 + i * 11
    comp(name, kx, SY + 12.8)
    text(kx, SY + 20.0, name, 1.4, INK, 700)
ax = vx + 2 + 33
comp("AUTO", ax, SY + 9.8, 10.0, 6.4)
text(ax + 5.0, SY + 22.3, "SCROLL", 1.4, INK, 700)
for i, name in enumerate(("VEL", "LEN", "CHANCE")):
    kx = nx + 7.5 + i * 11
    comp(name, kx, SY + 12.8)
    text(kx, SY + 20.0, name, 1.4, INK, 700)
sx = nx + 2 + 33
comp("SNAP", sx, SY + 9.8, 8.0, 6.4)
comp("SNAPMODE", sx - 1.0, SY + 17.2, 10.0, 3.0)
fx = sx + 8.0 + 1.5
comp("FOLLOW", fx, SY + 9.8, 9.0, 6.4)
text(fx + 4.5, SY + 20.0, "CHORDS", 1.35, INK, 700)
for i, (name, sub) in enumerate((("UNDO", ""), ("REDO", ""), ("COPY", "BAR"), ("PASTE", "BAR"), ("CLEAR", "TRACK"), ("GEN", "TRACK"))):
    bxx = ex + 2 + i * (EW + 0.8)
    comp(name, bxx, SY + 9.3, EW, 6.4)
    if sub:
        text(bxx + EW / 2, SY + 19.2, sub, 1.3, INK, 700)
comp("REC", ex + 2, SY + 21.8, 2 * EW + 0.8, 6.4)
comp("TOPAD", ex + 2 + 2 * (EW + 0.8), SY + 21.8, 4 * EW + 2.4, 6.4)

bad = []
for i in range(len(boxes)):
    for j in range(i + 1, len(boxes)):
        a, b = boxes[i], boxes[j]
        if a[0] < b[2] - 0.05 and b[0] < a[2] - 0.05 and a[1] < b[3] - 0.05 and b[1] < a[3] - 0.05:
            bad.append((a[4], b[4]))
if bad:
    print("texts overlap:", bad)
    sys.exit(1)
if x - GAP > W - 3.9:
    print("sections past the edge", x - GAP, W)
    sys.exit(1)

svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{W:.2f}mm" height="{H}mm" viewBox="0 0 {W:.2f} {H}">' +
       "".join(out) + "</svg>")
if TECHNO:
    sys.path.insert(0, os.path.join(ROOT, "..", "tools", "panels"))
    from retro2techno import techno_colors
    open(os.path.join(ROOT, "..", "techno", "res", "TechnoGrid.svg"), "w").write(techno_colors(svg))
    print(f"techno/res/TechnoGrid.svg: {HP} HP")
    sys.exit(0)
open(os.path.join(ROOT, "res", "ChopGrid.svg"), "w").write(svg)
lines = ["// generated by tools/grid_panel.py - do not edit", "#pragma once", "namespace ghl {",
         f"static const float W = {W * PX:.3f}f;"]
for k, v in comps.items():
    vals = ", ".join(f"{a * PX:.3f}f" for a in v)
    lines.append(f"static const float {k}[{len(v)}] = {{{vals}}};")
lines.append("} // namespace ghl")
open(os.path.join(ROOT, "..", "shared", "src", "gridx", "GridLayout.hpp"), "w").write("\n".join(lines) + "\n")
print(f"res/ChopGrid.svg: {HP} HP, {len(comps)} parts")

if "--preview" in sys.argv:
    out.clear()
    import random
    random.seed(4)
    LCDC = "#a9b98c"
    BTN = {"AUTO": "AUTO", "SNAP": "1/16", "FOLLOW": "FOLLOW", "UNDO": "UNDO", "REDO": "REDO", "COPY": "COPY", "PASTE": "PASTE",
           "CLEAR": "CLEAR", "GEN": "GEN", "REC": "REC", "SOLO": "SOLO", "NEWTRK": "NEW TRACK", "ACC": "ACCENT", "SLIDE": "SLIDE",
           "TOPAD": "SAVE TO PAD"}
    for k, v in comps.items():
        if len(v) == 2:
            r = 3.3 if k != "LINK" else 0
            if r:
                e(f'<circle cx="{v[0]}" cy="{v[1]}" r="{r}" fill="#2e2d2b"/><circle cx="{v[0]}" cy="{v[1]}" r="{r*0.86}" fill="#3b3a38"/>'
                  f'<rect x="{v[0]-0.3}" y="{v[1]-r*0.84}" width="0.6" height="{r*0.62}" fill="#ece7da"/>')
            else:
                e(f'<circle cx="{v[0]}" cy="{v[1]}" r="1.6" fill="#c8312b"/>')
            continue
        x, y, w, h = v
        if k.startswith("TRK"):
            i = int(k[3:])
            on = i == 1
            e(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="0.8" fill="{TRACK_COLORS[i] if on else "#3b3a38"}"/>')
            text(x + w / 2, y + h / 2 + 0.6, ["DRUMS", "BASS", "MEL", "PADS", "CHOP"][i], 1.3, "#ece7da", 700, check=False)
            if i in (0, 3):  # locked on the main module: a small lock
                e(f'<rect x="{x + w - 2.6}" y="{y + 0.9}" width="1.8" height="1.4" rx="0.2" fill="#d6a640"/>'
                  f'<path d="M{x + w - 2.3} {y + 0.95} v-0.45 a0.6 0.6 0 0 1 1.2 0 v0.45" fill="none" stroke="#d6a640" stroke-width="0.25"/>')
        elif k in BTN:
            col = {"REC": "#c8312b", "NEWTRK": "#c8312b", "GEN": "#c8312b", "ACC": "#d6a640", "TOPAD": "#55534f"}.get(k, "#3b3a38")
            if k == "SOLO":
                col = "#3b3a38"
            e(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="0.8" fill="{col}"/>')
            text(x + w / 2, y + h / 2 + 0.6, BTN[k], 1.35, "#2a2416" if k == "ACC" else "#ece7da", 700, check=False)
        elif k == "SNAPMODE":
            text(x + w / 2, y + 2.2, "GRID", 1.2, INK, 700, check=False)
        elif k == "GRID":
            # header line with bars, chord strip, keys, raster, lanes VEL / CHANCE / RATCHET
            kw = 9.0
            hdr = 3.6
            e(f'<rect x="{x}" y="{y}" width="{w}" height="{hdr}" fill="#2a2928"/>')
            gx0 = x + kw
            gw = w - kw
            for b in range(4):
                text(gx0 + b * gw / 4 + 1.2, y + 2.6, f"BAR {b + 1}", 1.3, "#8f8a7c", 700, "start", check=False)
            chords = ["F#m7", "Bm9", "Dmaj", "C#7"]
            for b in range(4):
                e(f'<rect x="{gx0 + b * gw / 4 + 0.3}" y="{y + hdr + 0.3}" width="{gw / 4 - 0.6}" height="3.2" rx="0.4" fill="#55534f"/>')
                text(gx0 + b * gw / 4 + 1.4, y + hdr + 2.6, chords[b], 1.4, LCDC, 700, "start", check=False)
            ry0 = y + hdr + 4.0
            lane_h = 7.0
            nl = 3
            rh = h - (ry0 - y) - nl * lane_h - 0.6
            rows = 24
            rr = rh / rows
            for i in range(rows):
                black = (i % 12) in (1, 3, 6, 8, 10)
                e(f'<rect x="{x}" y="{ry0 + i * rr}" width="{kw - 0.4}" height="{rr - 0.15}" fill="{"#2a2928" if black else "#d8d1bf"}"/>')
                if i % 12 == 11:
                    text(x + kw - 1.2, ry0 + i * rr + rr * 0.8, "C" + str(3 - i // 12), 1.1, "#77736a", 700, "end", check=False)
            steps = 64
            sw_ = gw / steps
            for s_ in range(steps + 1):
                c = "#55534f" if s_ % 16 == 0 else ("#454341" if s_ % 4 == 0 else "#403e3b")
                e(f'<rect x="{gx0 + s_ * sw_}" y="{ry0}" width="{0.18 if s_ % 4 else 0.3}" height="{rh}" fill="{c}"/>')
            notes = []
            for s_ in range(0, steps, 2):
                if random.random() < 0.55:
                    n = random.choice([14, 14, 17, 19, 21, 9])
                    ln = random.choice([1, 1, 2, 3])
                    notes.append((s_, n, ln))
            col = TRACK_COLORS[1]
            for s_, n, ln in notes:
                e(f'<rect x="{gx0 + s_ * sw_ + 0.15}" y="{ry0 + n * rr + 0.1}" width="{ln * sw_ - 0.3}" height="{rr - 0.3}" rx="0.3" fill="{col}"/>')
                if random.random() < 0.25:
                    e(f'<rect x="{gx0 + s_ * sw_ + 0.15}" y="{ry0 + n * rr + 0.1}" width="0.6" height="{rr - 0.3}" fill="#d6a640"/>')
            # playhead
            e(f'<rect x="{gx0 + 22 * sw_}" y="{ry0}" width="0.35" height="{rh + nl * lane_h}" fill="#c8312b"/>')
            ly = ry0 + rh + 0.6
            for li, name in enumerate(("VEL", "CHANCE", "RATCHET")):
                yy = ly + li * lane_h
                e(f'<rect x="{x}" y="{yy}" width="{w}" height="{lane_h - 0.4}" fill="#2f2e2c"/>')
                text(x + 1.0, yy + 4.2, name, 1.2, "#d6a640" if name == "RATCHET" else "#8f8a7c", 700, "start", check=False)
                for s_, n, ln in notes:
                    if name == "VEL":
                        hh = (lane_h - 1.6) * random.uniform(0.4, 1.0)
                        e(f'<rect x="{gx0 + s_ * sw_ + 0.6}" y="{yy + lane_h - 0.8 - hh}" width="{sw_ - 1.2}" height="{hh}" fill="{col}"/>')
                    elif name == "CHANCE":
                        hh = (lane_h - 1.6) * (1.0 if random.random() < 0.7 else 0.5)
                        e(f'<rect x="{gx0 + s_ * sw_ + 0.6}" y="{yy + lane_h - 0.8 - hh}" width="{sw_ - 1.2}" height="{hh}" fill="#8f8a7c"/>')
                    else:
                        rt = random.choice([1, 1, 1, 2, 3, 4])
                        for q in range(rt):
                            e(f'<rect x="{gx0 + s_ * sw_ + 0.5 + q * (sw_ - 1.0) / rt}" y="{yy + 1.4}" width="{(sw_ - 1.0) / rt - 0.25}" height="{lane_h - 2.8}" rx="0.2" fill="{"#d6a640" if rt > 1 else "#55534f"}"/>')
    prev = svg.replace("</svg>", "".join(out) + "</svg>")
    open("/tmp/grid_preview.svg", "w").write(prev)
    import subprocess
    subprocess.run(["rsvg-convert", "-w", "1700", "/tmp/grid_preview.svg", "-o", sys.argv[sys.argv.index("--preview") + 1]], check=True)
