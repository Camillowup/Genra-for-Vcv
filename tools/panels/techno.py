#!/usr/bin/env python3
"""GENRA TECHNO's look for the shared modules (Umbau 2026): turns a panel of the family's dark look (res/<Slug>.svg) into
the look of GENRA TECHNO, with every part where it was (the layout headers stay valid).

    python3 tools/panels/techno.py            -> techno/res/<Slug>.svg for every module in MODULES
    python3 tools/panels/techno.py preview D  -> also D/<slug>.png

The header as on GENRA TECHNO's modules: the module's name big, the red bar, "GENRA TECHNO" and the subtitle; the
fields framed in the module's colour; the colour of each module after GENRA TECHNO's tracks (SCHLAG and DRUM-X violet,
MONO green, FUNKE turquoise, SCHMELZ pink, MAP-X red). Approved sketches: Project-2501/entwuerfe/genra-techno-look/.
"""
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from retro import attr, num, ypos, setattr_, text, twidth  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
RED, TXT, DIM, TITLE, DARK, LINE = "#ff4a4a", "#d9dbe2", "#8a8d99", "#e6e7ec", "#07080a", "#34363f"

# slug, name, subtitle, colour in the dark master, colour in TECHNO
MODULES = [
    ("Schlag", "SCHLAG", "SAMPLE DRUMS", "#7b6cff", "#7b6cff"),
    ("Splitter", "SPLITTER", "FRACTAL DRUMS", "#7b6cff", "#7b6cff"),
    # (14 Dec 2026: DRUM-X in GENRA Extras)
    ("GenraMono", "MONO", "TAURUS-STYLE BASS", "#b8f23a", "#b8f23a"),
    ("Funke", "FUNKE", "MELODY VOICE", "#3dc9ff", "#5fe0c8"),
    ("Schmelz", "SCHMELZ", "STRING MACHINE", "#e0779e", "#e0779e"),
    ("MapX", "MAP-X", "MIDI MAPPER", "#7b6cff", "#ff4a4a"),
]


def mixc(a, b, f):
    A = [int(a[i:i + 2], 16) for i in (1, 3, 5)]
    B = [int(b[i:i + 2], 16) for i in (1, 3, 5)]
    return "#" + "".join(f"{round(B[i] + (A[i] - B[i]) * f):02x}" for i in range(3))


def convert(svg, name, sub, acc_d, acc, brand="GENRA TECHNO", short=("GENRA", "TECHNO")):
    head = re.search(r"<svg[^>]*>", svg).group(0)
    body = re.findall(r"<(?!svg)[a-z]+\b[^>]*?/>", svg[svg.index(head) + len(head):])
    W = float(re.search(r'viewBox="0 0 ([0-9.]+)', head).group(1))
    fields_hdr = [el for el in body if el.startswith("<rect") and attr(el, "fill") == DARK and num(el, "y") < 10.3]
    hdr_right = min((num(f, "x") for f in fields_hdr), default=W - 4.0) - 2.0
    out = []
    for el in body:
        y = ypos(el)
        tag = el[1:el.index(" ")]
        fill, stroke = attr(el, "fill"), attr(el, "stroke")
        if y < 10.3 and tag == "path" and fill in (TITLE, DIM, TXT):
            continue  # the old name and subtitle
        if y < 10.3 and tag == "rect" and fill == acc_d and abs(num(el, "height") - 1.08) < 0.01:
            continue  # the old accent bar
        if y < 10.3 and tag == "rect" and abs(num(el, "width") - 0.8) < 0.01 and abs(num(el, "height") - 6.6) < 0.01:
            continue  # 17 Dec 2026: the bar of a panel drawn with tpanel.py (KRATZ, KUGEL), lay across "GENRA EXTRAS"
        if acc != acc_d:  # the module's colour (FUNKE, MAP-X) and what is mixed from it (tiles, tray lines)
            el = el.replace(f'"{acc_d}"', f'"{acc}"')
            for base in ("#212329", "#141519"):
                for k in range(5, 60):
                    f = k / 100.0
                    el = el.replace(f'"{mixc(acc_d, base, f)}"', f'"{mixc(acc, base, f)}"')
        # fields: framed in the module's colour
        if tag == "rect" and fill == DARK and stroke == LINE and num(el, "height") < 8.0:
            el = setattr_(el, "stroke", acc)
        out.append(el)
    # the header: the name big, the red bar, GENRA TECHNO and the subtitle
    size = 5.6
    while twidth(name, size, 900, 0.3) + 4.5 + 30 > hdr_right and size > 3.4:
        size -= 0.2
    hdr = [text(4.5, 9.0, name, size, TITLE, 900, sp=0.3)]
    bx = 4.5 + twidth(name, size, 900, 0.3) + 1.8
    hdr.append(f'<rect x="{bx:.2f}" y="2.8" width="0.9" height="6.6" rx="0.2" fill="{RED}"/>')
    room = hdr_right - (bx + 2.6)
    if twidth(brand, 1.7, 800, 0.45) <= room:
        hdr.append(text(bx + 2.6, 5.6, brand, 1.7, TXT, 800, sp=0.45))
        if twidth(sub, 1.3, 700, 0.35) <= room:
            hdr.append(text(bx + 2.6, 8.9, sub, 1.3, DIM, 700, sp=0.35))
    elif twidth("GENRA", 1.5, 800, 0.3) <= room:
        hdr.append(text(bx + 2.6, 5.6, short[0], 1.5, TXT, 800, sp=0.3))
        hdr.append(text(bx + 2.6, 8.9, short[1], 1.3, DIM, 700, sp=0.3))
    return "\n".join([head] + out[:1] + hdr + out[1:] + ["</svg>"])


if __name__ == "__main__":
    dst = os.path.join(ROOT, "techno", "res")
    os.makedirs(dst, exist_ok=True)
    prev = sys.argv[2] if len(sys.argv) > 2 and sys.argv[1] == "preview" else None
    for slug, name, sub, acc_d, acc in MODULES:
        src = open(os.path.join(ROOT, "res", slug + ".svg")).read()
        open(os.path.join(dst, slug + ".svg"), "w").write(convert(src, name, sub, acc_d, acc))
        print(f"techno/res/{slug}.svg")
        if prev:
            os.makedirs(prev, exist_ok=True)
            subprocess.run(["rsvg-convert", "-w", "1600", os.path.join(dst, slug + ".svg"), "-o",
                            os.path.join(prev, slug + ".png")], check=True)
