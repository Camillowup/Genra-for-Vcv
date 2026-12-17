#!/usr/bin/env python3
"""GENRA CHOP's RETRO look for the shared modules (Umbau 2026): turns a panel of the dark family look (res/<Slug>.svg,
from tools/panels/*_panel.py) into the look of GENRA CHOP, with every part where it was (the layout headers stay valid).

    python3 tools/panels/retro.py            -> chop/res/<Slug>.svg (MODULES), extras/res/<Slug>.svg (EXTRAS)
    python3 tools/panels/retro.py preview D  -> also D/<slug>.png (with stand-in knobs and jacks) for checking by eye

Beige case, GENRA wordmark with the red bar, the module's name and "<SUB> · GENRA CHOP" in the header; sections on a
lighter plate with a dark title bar in the module's muted track colour (as GENRA CHOP's GRID); fields dark graphite;
the display a green LCD in a graphite frame; the jacks on a dark graphite strip (as GENRA CHOP and BREAK).
Approved sketches: Project-2501/entwuerfe/genra-chop-retro/*_retro_farbe.png (27 Nov 2026).
"""
import os
import re
import subprocess
import sys

from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.ttLib import TTFont

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

CASE, SECTION, EDGE = "#d8d1bf", "#cdc6b3", "#a9a290"
GRAPH, GRAPH_D, CREAM, RED, LCD = "#3b3a38", "#2a2928", "#ece7da", "#c8312b", "#a9b98c"
INK, INK_DIM, JACK_DIM, LAMP_OFF = "#3b3a38", "#77736a", "#b9b4a6", "#8e897c"

# the dark look's colours (tools/panels/*_panel.py, gpanel.py)
D_BG, D_PLATE, D_LINE, D_TXT, D_DIM, D_DARK = "#17181d", "#212329", "#34363f", "#d9dbe2", "#8a8d99", "#07080a"
D_TITLE, D_RING, D_TRAY = "#e6e7ec", "#4a4c57", "#141519"

# slug, name, subtitle, accent in the dark look, accent in RETRO (GENRA CHOP GRID's muted track colours)
MODULES = [
    ("Schlag", "SCHLAG", "SAMPLE DRUMS", "#7b6cff", "#8a8fb8"),
    ("Splitter", "SPLITTER", "FRACTAL DRUMS", "#7b6cff", "#8a8fb8"),
    ("GenraMono", "MONO", "TAURUS-STYLE BASS", "#b8f23a", "#9fbf5a"),
    ("Funke", "FUNKE", "MELODY VOICE", "#3dc9ff", "#5fb7b0"),
    ("Schmelz", "SCHMELZ", "STRING MACHINE", "#e0779e", "#d58aa6"),
    ("MapX", "MAP-X", "MIDI MAPPER", "#7b6cff", "#c8312b"),
    # 14 Dec 2026: KRATZ, SCHLEIFE and DRUM-X in GENRA Extras (extras/res); BEBEN: tools/panels/beben_panel.py
]
# the modules of GENRA Extras: extras/res, "… · GENRA EXTRAS" in the header
EXTRAS = [
    ("Schleife", "SCHLEIFE", "LOOPER", "#8fd3ff", "#c8312b"),
    ("Kratz", "KRATZ", "SCRATCH", "#a78bfa", "#c8312b"),
    ("JiantDrumX", "DRUM-X", "DRUM SYNTH", "#7b6cff", "#8a8fb8"),
    ("Kugel", "KUGEL", "XY PHYSICS", "#5ec8e6", "#c8312b"),  # 17 Dec 2026, from GENRA TECHNO (master: res/Kugel.svg)
]

FONT = "/usr/share/fonts/opentype/inter/"
_f = {}


def font(w):
    if w not in _f:
        f = TTFont(FONT + {700: "Inter-Bold.otf", 800: "Inter-ExtraBold.otf", 900: "Inter-Black.otf"}[w])
        _f[w] = (f.getGlyphSet(), f.getBestCmap(), f["head"].unitsPerEm, f["hmtx"])
    return _f[w]


def twidth(s, size, w, sp):
    gs, cmap, upm, hmtx = font(w)
    return sum(hmtx[cmap.get(ord(c), "space")][0] * size / upm + sp for c in s) - sp


def text(x, y, s, size, color, w=700, anchor="start", sp=0.2):
    gs, cmap, upm, hmtx = font(w)
    sc = size / upm
    cx = x - (twidth(s, size, w, sp) / 2 if anchor == "middle" else 0)
    paths = []
    for c in s:
        g = cmap.get(ord(c), "space")
        pen = SVGPathPen(gs)
        gs[g].draw(TransformPen(pen, (sc, 0, 0, -sc, cx, y)))
        if pen.getCommands():
            paths.append(pen.getCommands())
        cx += hmtx[g][0] * sc + sp
    return f'<path fill="{color}" d="{" ".join(paths)}"/>' if paths else ""


def mix(a, b, f):
    A = [int(a[i:i + 2], 16) for i in (1, 3, 5)]
    B = [int(b[i:i + 2], 16) for i in (1, 3, 5)]
    return "#" + "".join(f"{round(B[i] + (A[i] - B[i]) * f):02x}" for i in range(3))


def attr(el, a):
    m = re.search(rf'\s{a}="([^"]*)"', el)
    return m.group(1) if m else None


def num(el, a, d=0.0):
    v = attr(el, a)
    try:
        return float(v) if v is not None else d
    except ValueError:
        return d


def ypos(el):
    """Where an element sits (mm, its top or its first point)."""
    if el.startswith("<path"):
        m = re.search(r'd="M\s*([-0-9.]+)[ ,]([-0-9.]+)', el)
        return float(m.group(2)) if m else 0.0
    if el.startswith("<circle"):
        return num(el, "cy")
    if el.startswith("<line"):
        return num(el, "y1")
    if el.startswith("<polyline"):
        m = re.search(r'points="\s*[-0-9.]+,([-0-9.]+)', el)
        return float(m.group(1)) if m else 0.0
    return num(el, "y")


def setattr_(el, a, v):
    if re.search(rf'\s{a}="[^"]*"', el):
        return re.sub(rf'(\s{a}=)"[^"]*"', rf'\1"{v}"', el, count=1)
    return el.replace(" ", f' {a}="{v}" ', 1)


def convert(svg, name, sub, acc_d, acc, brand="GENRA CHOP"):
    head = re.search(r"<svg[^>]*>", svg).group(0)
    body = re.findall(r"<(?!svg)[a-z]+\b[^>]*?/>", svg[svg.index(head) + len(head):])
    W = float(re.search(r'viewBox="0 0 ([0-9.]+)', head).group(1))
    # the jack strip: the lowest plate that reaches the bottom
    plates = [el for el in body if el.startswith("<rect") and (attr(el, "fill") == D_PLATE or
              (attr(el, "fill") == D_TRAY and num(el, "height") > 15.0))]
    jtop = max((num(p, "y") for p in plates if num(p, "y") + num(p, "height") > 120 and num(p, "y") > 95.0), default=200.0)
    # the header's fields (kept) and its texts and accent bar (redrawn)
    fields_hdr = [el for el in body if el.startswith("<rect") and attr(el, "fill") == D_DARK and num(el, "y") < 10.3]
    hdr_right = min((num(f, "x") for f in fields_hdr), default=W - 4.0) - 2.0
    # output tiles: the accent mixed onto the plate, about 9 x 11 mm, behind an output jack: dark, with a cream label
    tiles = []
    for el in body:
        if el.startswith("<rect") and 8.0 <= num(el, "width") <= 9.6 and 10.0 <= num(el, "height") <= 12.0:
            tiles.append((num(el, "x"), num(el, "y"), num(el, "x") + num(el, "width"), num(el, "y") + num(el, "height")))

    def in_tile(el):
        m = re.search(r'd="M\s*([-0-9.]+)[ ,]([-0-9.]+)', el)
        if not m:
            return False
        px, py = float(m.group(1)), float(m.group(2))
        return any(t[0] - 1.5 <= px <= t[2] + 1.5 and t[1] <= py <= t[3] + 0.5 for t in tiles)

    # plates with a title: an accent line 0.88 mm high on their top edge
    titled = {(round(num(el, "x"), 1), round(num(el, "y"), 1)) for el in body
              if el.startswith("<rect") and attr(el, "fill") == acc_d and abs(num(el, "height") - 0.88) < 0.01}
    out = []
    for el in body:
        y = ypos(el)
        fill, stroke = attr(el, "fill"), attr(el, "stroke")
        jacks = y >= jtop - 0.05
        tag = el[1:el.index(" ")]
        if y < 10.3 and tag == "path" and fill in (D_TITLE, D_DIM, D_TXT):
            continue  # the old name and subtitle
        if y < 10.3 and tag == "rect" and fill == acc_d and abs(num(el, "height") - 1.08) < 0.01:
            continue  # the old accent bar
        if y < 10.3 and tag == "rect" and fill in ("#ff4a4a", "none", acc_d) and num(el, "width") < 2.0 or (
                y < 10.3 and tag == "rect" and fill == "none"):
            continue  # TECHNO's red bar in the header; an outline the module fills itself
        if tag == "rect" and (num(el, "x"), num(el, "y"), num(el, "x") + num(el, "width"), num(el, "y") + num(el, "height")) in tiles:
            out.append(setattr_(el, "fill", GRAPH_D))
            continue
        if tag == "path" and fill in (D_TXT, D_DIM, D_TITLE) and in_tile(el):
            out.append(setattr_(el, "fill", CREAM))
            continue
        if tag == "circle" and fill == "none" and attr(el, "stroke-dasharray"):
            continue  # the dotted rings round the knobs: not in GENRA CHOP's look
        if tag == "rect" and fill == D_BG:
            el = setattr_(el, "fill", CASE)
        elif tag == "rect" and fill == D_PLATE:
            h = num(el, "height")
            if jacks:
                el = setattr_(el, "fill", GRAPH)
            else:
                el = setattr_(setattr_(el, "fill", SECTION), "stroke", EDGE)
                if "stroke-width" not in el:
                    el = el.replace("/>", ' stroke-width="0.35"/>')
                x, w = num(el, "x"), num(el, "width")
                if (round(x, 1), round(y, 1)) not in titled:
                    out.append(el)
                    continue
                out.append(el)
                # the title bar (dark, square at the bottom) and the accent line under it
                el = (f'<rect x="{x:.2f}" y="{y:.2f}" width="{w:.2f}" height="6.0" rx="1.2" fill="{GRAPH}"/>'
                      f'<rect x="{x:.2f}" y="{y + 3.0:.2f}" width="{w:.2f}" height="3.0" fill="{GRAPH}"/>'
                      f'<rect x="{x + 1.0:.2f}" y="{y + 6.0:.2f}" width="{w - 2.0:.2f}" height="0.5" rx="0.25" fill="{acc}"/>')
        elif tag == "rect" and fill == acc_d and abs(num(el, "height") - 0.88) < 0.01:
            continue  # the accent line on top of a plate (the title bar replaces it)
        elif tag == "rect" and fill == D_DARK:
            h = num(el, "height")
            if h >= 10.0 and y > 9.0 and y < 30.0 and num(el, "width") > W * 0.5:  # the display: an LCD in a frame
                x, w = num(el, "x"), num(el, "width")
                el = (f'<rect x="{x:.2f}" y="{y:.2f}" width="{w:.2f}" height="{h:.2f}" rx="1.6" fill="{GRAPH}"/>'
                      f'<rect x="{x + 1.1:.2f}" y="{y + 1.1:.2f}" width="{w - 2.2:.2f}" height="{h - 2.2:.2f}" rx="0.8" fill="{LCD}"/>')
            else:
                el = setattr_(el, "fill", GRAPH)
                if stroke:
                    el = setattr_(el, "stroke", GRAPH)
        elif tag == "rect" and fill == D_TRAY and num(el, "height") > 15.0:  # a jack strip drawn as one tray
            el = setattr_(el, "fill", GRAPH)
        elif tag == "rect" and fill == D_TRAY:
            el = setattr_(el, "fill", GRAPH_D)
        elif tag == "rect" and jacks and num(el, "height") < 1.0:  # the line over a jack tray
            el = setattr_(el, "fill", RED if fill not in ("#5a5c66", D_LINE) else "#77736a")
        elif tag == "rect" and jacks and fill not in (GRAPH,):  # an output tile (the accent on the plate)
            el = setattr_(el, "fill", GRAPH_D)
        elif tag == "rect" and fill == acc_d:
            el = setattr_(el, "fill", acc)
        elif tag == "rect" and fill == D_LINE:
            el = setattr_(el, "fill", EDGE)
        elif tag == "rect" and fill and fill.startswith("#") and not jacks:  # the accent mixed onto the plate
            el = setattr_(el, "fill", mix(acc, SECTION, 0.35))
        elif tag == "path":
            if fill == acc_d:
                el = setattr_(el, "fill", acc if not jacks else acc)
            elif fill in (D_TXT, D_TITLE, "#ffffff"):
                el = setattr_(el, "fill", CREAM if jacks else INK)
            elif fill == D_DIM:
                el = setattr_(el, "fill", JACK_DIM if jacks else INK_DIM)
        elif tag == "circle":
            if stroke == D_RING:
                el = setattr_(el, "stroke", "#9a947f")
            elif stroke == acc_d:
                el = setattr_(el, "stroke", acc)
            if fill == "#0d0e11":
                el = setattr_(el, "fill", LAMP_OFF)
        elif tag in ("polyline", "line"):
            if stroke == acc_d:
                el = setattr_(el, "stroke", acc)
            elif stroke == D_LINE:
                el = setattr_(el, "stroke", EDGE)
        out.append(el)
    # the header: GENRA, the red bar, the name and the subtitle
    hdr = [text(4.5, 8.6, "GENRA", 6.2, INK, 900, sp=0.25)]
    bx = 4.5 + twidth("GENRA", 6.2, 900, 0.25) + 2.0
    hdr.append(f'<rect x="{bx:.2f}" y="2.6" width="1.0" height="6.6" rx="0.25" fill="{RED}"/>')
    sub2 = f"{sub} · {brand}"
    room = hdr_right - (bx + 3.0)
    for s in (sub2, sub, ""):
        if twidth(s, 1.4, 700, 0.25) <= room:
            break
    if twidth(name, 2.0, 800, 0.35) > room:
        sys.exit(f"{name}: the header does not fit ({room:.1f} mm)")
    hdr.append(text(bx + 3.0, 5.4, name, 2.0, INK, 800, sp=0.35))
    if s:
        hdr.append(text(bx + 3.0, 8.9, s, 1.4, INK_DIM, 700, sp=0.25))
    return "\n".join([head] + out[:1] + hdr + out[1:] + ["</svg>"])


def stand_ins(svg, layout_px):
    """For the preview: knobs and jacks drawn in where the layout puts them (dark knobs, cream jacks)."""
    return svg


def knobs(dst):
    """The knobs of the shared modules in GENRA CHOP's look (as res/HHKnob.svg): res/knob/<size>[_bg].svg, the sizes
    of the family's knobs (GenraKnob::load)."""
    os.makedirs(os.path.join(dst, "knob"), exist_ok=True)
    for n, d in (("large", 35.99997), ("medium", 28.34759), ("small", 22.67578), ("trim", 17.85552)):
        r = d / 2
        head = f'<svg xmlns="http://www.w3.org/2000/svg" width="{d}px" height="{d}px" viewBox="0 0 {d} {d}">'
        open(os.path.join(dst, "knob", n + "_bg.svg"), "w").write(
            head + f'<circle cx="{r}" cy="{r}" r="{r}" fill="#2e2d2b"/><circle cx="{r}" cy="{r}" r="{r * 0.86:.4f}" '
            f'fill="{GRAPH}"/></svg>\n')
        lw = d * 0.075
        open(os.path.join(dst, "knob", n + ".svg"), "w").write(
            head + f'<rect x="{r - lw / 2:.4f}" y="{d * 0.08:.4f}" width="{lw:.4f}" height="{r * 0.62:.4f}" '
            f'rx="{lw / 2:.4f}" fill="{CREAM}"/></svg>\n')


if __name__ == "__main__":
    prev = sys.argv[2] if len(sys.argv) > 2 and sys.argv[1] == "preview" else None
    for pkg, mods, brand in (("chop", MODULES, "GENRA CHOP"), ("extras", EXTRAS, "GENRA EXTRAS")):
        dst = os.path.join(ROOT, pkg, "res")
        os.makedirs(dst, exist_ok=True)
        knobs(dst)
        for slug, name, sub, acc_d, acc in mods:
            src = open(os.path.join(ROOT, "res", slug + ".svg")).read()
            svg = convert(src, name, sub, acc_d, acc, brand)
            open(os.path.join(dst, slug + ".svg"), "w").write(svg)
            print(f"{pkg}/res/{slug}.svg")
            if prev:
                os.makedirs(prev, exist_ok=True)
                subprocess.run(["rsvg-convert", "-w", "1600", os.path.join(dst, slug + ".svg"), "-o",
                                os.path.join(prev, slug + ".png")], check=True)
