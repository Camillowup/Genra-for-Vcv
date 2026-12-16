#!/usr/bin/env python3
"""Panel of BEBEN, the bass synth (GENRA Test, 8 Dec 2026; in GENRA CHOP and GENRA TECHNO since 14 Dec 2026), in GENRA
TECHNO's look (accent: the bass green).

Usage:  beben_panel.py [chop|techno]   -> <pkg>/res/Beben.svg (text as paths) + shared/src/beben/BebenLayout.hpp
        GENRA CHOP (2.35, 16 Dec 2026, Bastian: only green, "so breit wie möglich", no sketch needed): res/Beben.svg is
        its light look (RETRO: cream, graphite, the bass green only; sketch Project-2501
        entwuerfe/beben/beben_chop_hell_gruen.png), res/dark/Beben.svg the dark one (as before). GENRA TECHNO: dark.
        The font rule (Project-2501 REGELN): at least 1.8 mm, labels under knobs and jacks 2.0 mm; every text is checked
        against every other. For that the panel is 44 HP (was 33): the layout is drawn in the old 33 HP coordinates and
        stretched sideways (X()); knobs, jacks and type keep their size.
Coordinates in mm (44 HP, height 128.5 mm). Approved sketch: Project-2501/entwuerfe/beben/beben_entwurf_7.png.
The panel holds what never changes; the module draws the displays, the fields' text, the FX knobs' names.
"""
import os
import sys
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.ttLib import TTFont

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
PKG = sys.argv[1] if len(sys.argv) > 1 else "techno"
LOOK = sys.argv[2] if len(sys.argv) > 2 else "dark"  # GENRA CHOP: "light" (res/) or "dark" (res/dark/)
HP0, HP = 33, 44        # the layout's coordinates (33 HP) stretched sideways to the panel (44 HP)
SX = HP / HP0
W, H = HP0 * 5.08, 128.5  # W: the layout's width (33 HP coordinates)
WR = HP * 5.08            # the panel's real width


def X(v):
    """A position or width of the layout (33 HP) on the panel (44 HP)."""
    return v * SX
BG, PLATE, LINE, TXT, DIM, DARK = "#17181d", "#212329", "#34363f", "#d9dbe2", "#8a8d99", "#07080a"
TITLE, RING, RED, TRAY = "#e6e7ec", "#4a4c57", "#ff4a4a", "#141519"
ACC = "#b8f23a"     # the bass green (GENRA TECHNO's bass track)
FXC = "#5f8f2a"     # the effects: a darker green
SUBC, TOPC = "#7fd0ff", "#ff8a2a"
SUBC = TOPC = ACC  # 16 Dec 2026 (Bastian): no colour per layer on the panel, only the green
FXFILL, OUTPLATE, TRAYLINE, SYNCLINE, JLBL, JDIM = "#18200f", "#3c4a1e", "#4a5a22", "#5a5c66", TXT, DIM
JACKBAR = PLATE
if LOOK == "light":  # GENRA CHOP's RETRO look, only the green (Bastian 16 Dec 2026)
    BG, PLATE, LINE, TXT, DIM, DARK = "#d8d1bf", "#cdc6b3", "#a9a290", "#3b3a38", "#6f6b62", "#3b3a38"
    TITLE, RING, RED, TRAY = "#3b3a38", "#8f8a7c", "#c8312b", "#2a2928"
    ACC, FXC = "#7d9a2c", "#5f7a22"
    SUBC = TOPC = ACC
    FXFILL, OUTPLATE, TRAYLINE, SYNCLINE, JLBL, JDIM = "#3b3a38", "#5f7a22", "#7d9a2c", "#8f8a7c", "#ece7da", "#cfc9b9"
    JACKBAR = "#3b3a38"
LBL = 2.0  # labels under knobs and jacks
boxes = []
R = {"small": 3.84, "knob": 4.8, "trim": 3.02, "jack": 4.0, "button": 3.6}
FONT_DIR = "/usr/share/fonts/opentype/inter/"
FONTS = {400: "Inter-Regular.otf", 500: "Inter-Medium.otf", 600: "Inter-SemiBold.otf", 700: "Inter-Bold.otf",
         800: "Inter-ExtraBold.otf", 900: "Inter-Black.otf"}
_fonts = {}
out, comps, extra, fields = [], [], {}, {}


def font(weight):
    if weight not in _fonts:
        f = TTFont(FONT_DIR + FONTS[weight])
        _fonts[weight] = (f.getGlyphSet(), f.getBestCmap(), f["head"].unitsPerEm, f["hmtx"])
    return _fonts[weight]


def e(s):
    out.append(s)


def text(x, y, s, size=1.8, color=None, weight=600, anchor="middle", sp=0.25, scale=True):
    """x in the layout's coordinates (scale=False: on the panel already). Never smaller than 1.8 mm."""
    if color is None:
        color = DIM
    if scale:
        x = X(x)
    size = max(size, 1.8)
    gs, cmap, upm, hmtx = font(weight)
    scale = size / upm
    glyphs = [cmap.get(ord(c), "space") for c in s]
    w = sum(hmtx[g][0] * scale + sp for g in glyphs) - sp
    cx = x - (w / 2 if anchor == "middle" else (w if anchor == "end" else 0))
    boxes.append((cx, y - size * 0.75, cx + w, y + 0.05, s))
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




def section(x, y, w, h, title, col=None, line=0.8):
    col = col or ACC
    x, w = X(x), X(w)
    e(f'<rect x="{x:.2f}" y="{y:.2f}" width="{w:.2f}" height="{h:.2f}" rx="1.2" fill="{PLATE}"/>')
    e(f'<rect x="{x:.2f}" y="{y:.2f}" width="{w:.2f}" height="{line}" rx="{line/2}" fill="{col}"/>')
    if title:
        text(x + w / 2, y + 4.6, title, 2.0, col, 800, "middle", 0.7, scale=False)


def knob(name, x, y, label, kind="small", col=None, ring=0.9, lsize=LBL):
    x = X(x)
    comps.append((kind, name, x, y))
    r = R[kind] + ring
    e(f'<circle cx="{x:.2f}" cy="{y:.2f}" r="{r:.2f}" fill="none" stroke="{col or RING}" stroke-width="0.29" '
      f'stroke-dasharray="0.29 0.73" stroke-linecap="round"/>')
    if label:
        text(x, y + R[kind] + 2.9, label, lsize, TXT, 700, "middle", 0.2, scale=False)


def field(name, x, y, w, h, col=None, chevron=True, fill=None):
    col, fill = col or ACC, fill or DARK
    x, w = X(x), X(w)
    fields[name] = (x, y, w, h)
    e(f'<rect x="{x:.2f}" y="{y:.2f}" width="{w:.2f}" height="{h:.2f}" rx="0.7" fill="{fill}" stroke="{col}" stroke-width="0.32"/>')
    if chevron:
        cy = y + h / 2
        e(f'<polyline points="{x + w - 3.0:.2f},{cy - 0.55:.2f} {x + w - 2.1:.2f},{cy + 0.45:.2f} {x + w - 1.2:.2f},{cy - 0.55:.2f}" '
          f'fill="none" stroke="{col}" stroke-width="0.3" stroke-linecap="round" stroke-linejoin="round"/>')


def jack(name, x, y, label, out_=False):
    x = X(x)
    comps.append(("output" if out_ else "input", name, x, y))
    if out_:
        e(f'<rect x="{x - 4.6:.2f}" y="{y - 3.9:.2f}" width="9.2" height="10.6" rx="0.8" fill="{OUTPLATE}"/>')
    text(x, y + 5.6, label, LBL, JLBL if out_ else JDIM, 700, "middle", 0.15, scale=False)


def tray(x0, y, n, line):
    s = X(9.4)  # the jacks' pitch on the panel
    w = n * s
    x0 = X(x0) - s / 2
    e(f'<rect x="{x0 + 0.3:.2f}" y="{y - 4.6:.2f}" width="{w - 0.6:.2f}" height="11.4" rx="1" fill="{TRAY}"/>')
    e(f'<rect x="{x0 + 1.2:.2f}" y="{y - 4.6:.2f}" width="{w - 2.4:.2f}" height="0.55" rx="0.27" fill="{line}"/>')


# ---------------------------------------------------------------- frame and header (as GENRA TECHNO's modules)
e(f'<svg xmlns="http://www.w3.org/2000/svg" width="{WR:.2f}mm" height="{H}mm" viewBox="0 0 {WR:.2f} {H}">')
e(f'<rect width="{WR:.2f}" height="{H}" fill="{BG}"/>')
nw = width("BEBEN", 5.6, 900, 0.3)
text(4.5, 9.0, "BEBEN", 5.6, TITLE, 900, "start", 0.3, scale=False)
e(f'<rect x="{4.5 + nw + 1.8:.2f}" y="2.8" width="0.9" height="6.6" rx="0.2" fill="{RED}"/>')
text(4.5 + nw + 4.4, 5.6, "GENRA CHOP" if PKG == "chop" else "GENRA TECHNO", 2.0, TXT, 800, "start", 0.45, scale=False)
text(4.5 + nw + 4.4, 8.9, "BASS · 3 LAYERS · FX", 1.8, DIM, 700, "start", 0.3, scale=False)
field("PRESETF", W - 3 - 52, 3.4, 52, 5.4)

Wm = 24 * 5.08
DISPLAY = (X(3), 11, X(Wm - 6), 18)
e(f'<rect x="{X(3):.2f}" y="11" width="{X(Wm - 6):.2f}" height="18" rx="1.6" fill="{DARK}" stroke="{LINE}" stroke-width="0.4"/>')
fields["VMODEF"] = (X(5.0), 24.4, X(30.0), 3.6)

# ---------------------------------------------------------------- LFO (top right)
fx0 = Wm - 1.0
fw = W - 3 - fx0
section(fx0, 11, fw, 18, "", ACC, 0.7)
text(fx0 + 2, 14.6, "LFO", 2.0, ACC, 800, "start", 0.6)
knob("LFO_RATE", fx0 + 5.4, 19.0, "", "trim", ring=0.6)
text(fx0 + 5.4, 24.7, "RATE", LBL, TXT, 700, "middle", 0.15)
field("RATEF", fx0 + 10.0, 14.8, 11.4, 5.0, chevron=False)
field("SYNCB", fx0 + 10.0, 20.6, 11.4, 2.9, chevron=False)
knob("LFO_SHAPE", fx0 + 25.8, 19.0, "", "trim", ring=0.6)
text(fx0 + 25.8, 24.7, "SHAPE", LBL, TXT, 700, "middle", 0.15)
field("SHAPEF", fx0 + 30.6, 13.0, fw - 32.0, 9.4, LINE, chevron=False)
tw = (fw - 2.0) / 3
for j in range(3):
    x = fx0 + 1.2 + j * tw
    field(f"DEST{j}", x, 25.2, tw - 4.6, 3.0)
    comps.append(("mini", f"AMT{j}", X(x + tw - 2.6), 26.7))

# ---------------------------------------------------------------- the three layers
LW = 26.5
LAYERS = [("SUB", SUBC, [("SUB_LEVEL", "LEVEL"), ("SUB_TONE", "TONE"), ("SUB_OCT", "OCT"), ("SUB_SHAPE", "SHAPE"),
                         ("SUB_DRIVE", "DRIVE"), ("SUB_PENV", "PITCH ENV")]),
          ("BODY", ACC, [("BODY_LEVEL", "LEVEL"), ("BODY_TONE", "TONE"), ("BODY_OCT", "OCT"), ("BODY_DETUNE", "DETUNE"),
                         ("BODY_CHAR", "CHARACTER"), ("BODY_FSEND", "FILTER")]),
          ("TOP", TOPC, [("TOP_LEVEL", "LEVEL"), ("TOP_TONE", "TONE"), ("TOP_OCT", "OCT"), ("TOP_GROWL", "GROWL"),
                         ("TOP_MOTION", "MOTION"), ("TOP_FSEND", "FILTER")])]
for i, (nm, col, ks) in enumerate(LAYERS):
    x0 = 3 + i * LW
    w = LW - 1.0
    section(x0, 31, w, 51.6, nm, col)
    field(f"MODEL{i}", x0 + 1.6, 36.6, w - 3.2, 5.0, col)
    for j, (pn, lb) in enumerate(ks):
        x = x0 + w * (0.28 if j % 2 == 0 else 0.72)
        y = 48.8 + (j // 2) * 12.8
        knob(pn, x, y, lb, "small", col if j < 2 else None)

# ---------------------------------------------------------------- FX MACRO (under the layers)
section(3, 83.4, 3 * LW - 1.0, 11.2, "", FXC, 0.7)
text(5.2, 88.9, "FX", 2.0, FXC, 800, "start", 0.5, scale=False)
text(5.2, 92.3, "MACRO", 1.8, FXC, 800, "start", 0.2, scale=False)
for j, (pn, lb) in enumerate([("MACRO_FX1", "FX 1"), ("MACRO_FX2", "FX 2"), ("MACRO_FX3", "FX 3"), ("MACRO_FX4", "FX 4"),
                              ("MACRO_SUBFX", "SUB › FX"), ("MACRO_WET", "DRY / WET")]):
    x = 18 + j * 11.6
    knob(pn, x, 88.2, "", "trim", FXC, ring=0.6)
    text(x, 93.9, lb, LBL, TXT, 700, "middle", 0.15)

# ---------------------------------------------------------------- FILTER and ENVELOPES
mx = 3 + 3 * LW + 0.2
mw = Wm - 3 - mx
section(mx, 31, mw, 32, "FILTER")
field("FTYPEF", mx + 1.6, 36.6, mw - 3.2, 5.0)
knob("CUTOFF", mx + 8.6, 51.0, "CUTOFF", "knob", ACC)
for (x, y, pn, lb) in [(mx + 20.5, 46.6, "RES", "RES"), (mx + 29.6, 46.6, "FENV", "ENV"), (mx + 20.5, 56.6, "FDRIVE", "DRIVE"),
                       (mx + 29.6, 56.6, "KEY", "KEY")]:
    knob(pn, x, y, "", "trim", ring=0.6)
    text(x, y + 5.5, lb, LBL, TXT, 700, "middle", 0.15)
section(mx, 64.6, mw, 30.0, "ENVELOPES")
text(mx + 1.6, 71.0, "AMP", 1.8, DIM, 700, "start", 0.2)
text(mx + 1.6, 84.4, "FILTER", 1.8, DIM, 700, "start", 0.2)
for i, (pa, la, pf, lf) in enumerate([("AA", "A", "FA", "A"), ("AD", "D", "FD", "D"), ("AS", "S", "FS", "S"),
                                      ("AR", "R", "FR", "R"), ("GLIDE", "GLIDE", "FVEL", "VEL")]):
    x = mx + 4.2 + i * 6.95
    knob(pa, x, 75.0, "", "trim", ring=0.25)
    text(x, 80.3, la, LBL, TXT, 700, "middle", 0.15)
    knob(pf, x, 88.6, "", "trim", ring=0.25)
    text(x, 93.9, lf, LBL, TXT, 700, "middle", 0.15)

# ---------------------------------------------------------------- FX: four slots
rh = 15.3
for k in range(4):
    y0 = 31 + k * (rh + 0.75)
    section(fx0, y0, fw, rh, "", FXC, 0.7)
    field(f"FXON{k}", fx0 + 1.0, y0 + 1.7, 3.0, 4.0, FXC, chevron=False, fill=FXFILL)
    ew = fw * 0.42
    field(f"EFFECT{k}", fx0 + 4.6, y0 + 1.7, ew, 4.0, FXC, fill=FXFILL)
    tx = fx0 + 4.6 + ew + 1.2
    field(f"TYPE{k}", tx, y0 + 1.7, fw - (tx - fx0) - 1.4, 4.0, FXC)
    for j in range(4):
        knob(f"FXK{k}_{j}", fx0 + fw * (0.14 + 0.24 * j), y0 + 9.4, "", "trim", ring=0.5)
    fields[f"FXLABELS{k}"] = (X(fx0), y0 + 12.7, X(fw), 2.4)

# ---------------------------------------------------------------- jacks
e(f'<rect x="3" y="96.4" width="{WR - 6:.2f}" height="30" rx="1.2" fill="{JACKBAR}"/>')
Y1, Y2, SL = 103.6, 118.4, 9.4
tray(8.0, Y1, 5, TRAYLINE)
for i, (n, l) in enumerate([("VOCT", "V/OCT"), ("GATE", "GATE"), ("VEL", "VEL"), ("ACC", "ACC"), ("SLIDE", "SLIDE")]):
    jack(n, 8.0 + i * SL, Y1, l)
x2 = 8.0 + 5 * SL + 2.2
tray(x2, Y1, 2, SYNCLINE)
jack("CLOCK", x2, Y1, "CLOCK")
jack("RESET", x2 + SL, Y1, "RESET")
jack("OUT_ENV", 86.5, Y1, "ENV", True)
for i in range(4):
    jack(f"CV_FX{i + 1}", 103 + i * SL, Y1, f"FX {i + 1}")
text(103 + 1.5 * SL, 98.7, "FX AMOUNT CV", 1.8, JDIM, 700, "middle", 0.2)
for i, (n, l) in enumerate([("CV_SUB", "SUB"), ("CV_BODY", "BODY"), ("CV_TOP", "TOP"), ("CV_TONE", "TONE"),
                            ("CV_CUT", "CUT"), ("CV_RES", "RES")]):
    jack(n, 8.0 + i * SL, Y2, l)
text(8.0 + 2.5 * SL, Y2 - 5.6, "CV IN", 1.8, JDIM, 700, "middle", 0.2)
jack("EXT_L", 66.0, Y2, "IN L")
jack("EXT_R", 75.4, Y2, "IN R")
text(70.7, Y2 - 5.6, "EXT IN", 1.8, JDIM, 700, "middle", 0.2)
jack("OUT_SUB", W - 27.0, Y2, "SUB", True)
jack("OUT_L", W - 17.6, Y2, "L", True)
jack("OUT_R", W - 8.2, Y2, "R", True)

e("</svg>")
bad = [(a[4], b[4]) for i, a in enumerate(boxes) for b in boxes[i + 1:]
       if a[0] < b[2] - 0.05 and b[0] < a[2] - 0.05 and a[1] < b[3] - 0.05 and b[1] < a[3] - 0.05]
if bad:
    sys.exit(f"BEBEN: texts overlap: {bad}")
if PKG == "chop" and len(sys.argv) < 3:  # GENRA CHOP: both looks (light in res/, dark in res/dark/)
    import subprocess
    for lk in ("light", "dark"):
        subprocess.run([sys.executable, os.path.abspath(__file__), "chop", lk], check=True)
    sys.exit(0)
d = os.path.join(ROOT, PKG, "res", "dark") if (PKG == "chop" and LOOK == "dark") else os.path.join(ROOT, PKG, "res")
os.makedirs(d, exist_ok=True)
open(os.path.join(d, "Beben.svg"), "w").write("\n".join(out))
lines = ["// Generated by tools/panels/beben_panel.py - do not edit", "#pragma once", "namespace blayout {"]
for kind, n, x, y in comps:
    lines.append(f"static const float {n}[2] = {{{x:.3f}f, {y:.3f}f}};")
for n, (x, y, w, h) in fields.items():
    lines.append(f"static const float {n}[4] = {{{x:.3f}f, {y:.3f}f, {w:.3f}f, {h:.3f}f}};")
lines.append(f"static const float DISPLAY[4] = {{{DISPLAY[0]:.3f}f, {DISPLAY[1]:.3f}f, {DISPLAY[2]:.3f}f, {DISPLAY[3]:.3f}f}};")
lines.append("static const float* const MODEL_T[3] = {MODEL0, MODEL1, MODEL2};")
for fam in ("DEST", "AMT", "FXON", "EFFECT", "TYPE", "FXLABELS"):
    lines.append(f"static const float* const {fam}_T[{3 if fam in ('DEST', 'AMT') else 4}] = {{" +
                 ", ".join(f"{fam}{i}" for i in range(3 if fam in ('DEST', 'AMT') else 4)) + "};")
lines.append("static const float* const FXK_T[4][4] = {" + ", ".join("{" + ", ".join(f"FXK{k}_{j}" for j in range(4)) + "}" for k in range(4)) + "};")
lines.append("}")
open(os.path.join(ROOT, "shared", "src", "beben", "BebenLayout.hpp"), "w").write("\n".join(lines) + "\n")
print(f"wrote {os.path.relpath(d, ROOT)}/Beben.svg ({HP} HP) and shared/src/beben/BebenLayout.hpp")
