#!/usr/bin/env python3
"""The panel of KISTE (the crate digger, GENRA CHOP since 16 Dec 2026). 2.35 (sketch 12, approved 16 Dec 2026): GENRA CHOP's
looks through choplook.py - light (RETRO: cream, graphite bands, Akai red; header GENRA | KISTE) and dark (GENRA's dark,
header KISTE | GENRA CHOP, turquoise) - with the font rule (at least 1.8 mm, labels under knobs, buttons and jacks 2.0 mm);
in the display the loop on top and the whole record with its parts below (the module draws both). Both looks have the
same layout. Before: sketch 11 (dark only).

Usage:  kiste_panel.py real           -> res/Kiste.svg, res/dark/Kiste.svg (text as paths) + src/kiste/KisteLayout.hpp
        kiste_panel.py preview OUT.png        (KDARK=1: the dark look)
"""

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gpanel  # noqa: E402
import choplook  # noqa: E402
from gpanel import TXT, DIM  # noqa: E402,F401

ACC = "#2ec4b6"  # KISTE's colour, in the display
SPEC = dict(
    name="KISTE" if choplook.DARKLOOK else "GENRA", sub="", subshort="", acc=ACC if choplook.DARKLOOK else choplook.RED, preset="01  SOUL 70S", screen=160,
    rows=[
        [dict(title="DIG", sidew=28, emph=True, sidefields=[[("FIND", "GROOVE", "FIND")], [("TIME", "", "")]],
              cols=[[("button", "NEXT", "NEXT")], [("button", "LOOP", "LOOP")], [("button", "BACK", "BACK")],
                    [("button", "KEEP", "KEEP")], [("small", "POS", "POSITION")], [("small", "BARSK", "BARS")],
                    [("button", "REV", "REVERSE")]]),
         dict(title="SEARCH", sidew=52, left=True, sidefields=[[("GENRE", "SOUL", "GENRE"), ("DECADE", "1970S", "DECADE")],
                                                              [("FOLDER", "PUNK", "FOLDER"), ("SOURCE", "LOCAL", "SOURCE")]],
              cols=[[("small", "RARE", "RARE")]])],
        [dict(title="PADS", cols=[[("button", "PAD1", "1"), ("button", "PAD5", "5")],
                                  [("button", "PAD2", "2"), ("button", "PAD6", "6")],
                                  [("button", "PAD3", "3"), ("button", "PAD7", "7")],
                                  [("button", "PAD4", "4"), ("button", "PAD8", "8")]]),
         dict(title="STEMS", cols=[[("knob", "SDR", "DRUMS"), ("button", "MDR", "MUTE")],
                                   [("knob", "SBS", "BASS"), ("button", "MBS", "MUTE")],
                                   [("knob", "SVO", "VOCAL"), ("button", "MVO", "MUTE")],
                                   [("knob", "SOT", "OTHER"), ("button", "MOT", "MUTE")]]),
         dict(title="EQ", cols=[[("knob", "EQLOW", "LOW"), ("button", "KLOW", "KILL")],
                                [("knob", "EQMID", "MID"), ("button", "KMID", "KILL")],
                                [("knob", "EQHIGH", "HIGH"), ("button", "KHIGH", "KILL")]]),
         dict(title="COLOR", cols=[[("small", "FILTER", "FILTER"), ("small", "CRUSH", "CRUSH")],
                                   [("small", "DRIVE", "DRIVE"), ("small", "PUNCH", "PUNCH")]]),
         dict(title="TEMPO · PLAY", cols=[[("knob", "PITCH", "PITCH")], [("small", "START", "START")], [("small", "DUST", "VINYL")],
                                          [("small", "LEVEL", "LEVEL")]],
              field=("SYNC", "", ""))],
    ],
    strip=[("GATE", "GATE"), ("VEL", "VEL")], sync=[("CLOCK", "CLOCK"), ("RESET", "RESET"), ("RETRIG", "RETRIG")],
    cvs=[[("NEXT_IN", "NEXT"), ("LOOP_IN", "LOOP"), ("POS_IN", "POS"), ("START_IN", "START"), ("PITCH_IN", "PITCH")],
         [("KLOW_IN", "K LOW"), ("KMID_IN", "K MID"), ("KHIGH_IN", "K HIGH")],
         [("MDR_IN", "M DR"), ("MBS_IN", "M BS"), ("MVO_IN", "M VO"), ("MOT_IN", "M OT")],
         [("PI1", "PAD 1"), ("PI2", "PAD 2"), ("PI3", "PAD 3"), ("PI4", "PAD 4")],
         [("PI5", "PAD 5"), ("PI6", "PAD 6"), ("PI7", "PAD 7"), ("PI8", "PAD 8")]],
    nosplit=True, outs=[("O_DR", "DRUMS"), ("O_BS", "BASS"), ("O_VO", "VOCAL"), ("O_OT", "OTHER"), ("OUT_L", "L"), ("OUT_R", "R")])

# the jacks: PAD 1-4 above PAD 5-8, both at the start of their row
_jack_rows = gpanel.jack_rows


def _rows(spec, W):
    c = spec["cvs"]  # 0: the CV row, 1: kills, 2: stem mutes, 3: PAD 1-4, 4: PAD 5-8
    return [[("cv", c[3]), ("strip", spec["strip"]), ("sync", spec["sync"]), ("cv", c[0])],
            [("cv", c[4]), ("cv", c[1]), ("cv", c[2]), ("out", spec["outs"])]]


gpanel.jack_rows = _rows


def _draw_jacks(p, rows, W):
    """As gpanel.draw_jacks, but both rows start where the bottom one must (clear of the screws), so PAD 5-8 sit
    right under PAD 1-4."""
    g = gpanel
    n = len(rows)
    top = g.H - 0.7 - n * 11.9
    p.e(f'<rect x="3" y="{top:.2f}" width="{W - 6:.2f}" height="{n * 11.9 + 0.2:.2f}" rx="1.2" fill="{choplook.JACKBAR}"/>')
    for ri, r in enumerate(rows):
        y = top + 4.8 + ri * 11.9
        last = ri == n - 1
        x = 11.5
        right = W - 11.5 if last else W - 6
        for gi, (kind, items) in enumerate(r):
            if kind == "out":
                x = max(x, right - len(items) * 11.0)
                for i, (name, lb) in enumerate(items):
                    p.jack(name, x + 5.5 + i * 11.0, y, lb, True)
                x += len(items) * 11.0 + 2.3
            else:
                line = g.mix(p.acc, g.TRAY, 0.35) if kind == "strip" else (g.SYNC_LINE if kind == "sync" else None)
                p.tray(x, y, len(items), line)
                for i, (name, lb) in enumerate(items):
                    p.jack(name, x + g.SLOT / 2 + i * g.SLOT, y, lb)
                x += len(items) * g.SLOT + 2.3


gpanel.draw_jacks = _draw_jacks

# DIG and SEARCH are flat: their dropdowns sit beside the buttons and knobs, not above them
_sec_size, _draw_section = gpanel.sec_size, gpanel.draw_section


GAP = 2.6  # DIG: room for the line after NEXT


def _cw(c):
    return 11.4 if c[0][0] == "button" else gpanel.col_w(c)


def _size(s):
    if "sidefields" not in s:
        return _sec_size(s)
    w = sum(_cw(c) for c in s["cols"]) + s["sidew"] + 2 + 6 + (GAP if s.get("emph") else 0)
    h = 8.2 + max(max(gpanel.col_h(c) for c in s["cols"]), 7.5 * len(s["sidefields"])) + 0.6
    return w, h


def _draw(p, s, x, y, w, h):
    if "sidefields" not in s:
        return _draw_section(p, s, x, y, w, h)
    p.section(x, y, w, h, s["title"])
    cw_tot = sum(_cw(c) for c in s["cols"]) + (GAP if s.get("emph") else 0)
    fw_tot = w - 6 - 2 - cw_tot  # the fields take the spare room
    fx = x + 3 if s.get("left") else x + 3 + cw_tot + 2
    cx = x + 3 + fw_tot + 2 if s.get("left") else x + 3
    fy = y + 6.5
    for fr in s["sidefields"]:
        fw = (fw_tot - 2 * (len(fr) - 1)) / len(fr)
        for i, f in enumerate(fr):
            p.field(f[0], fx + i * (fw + 2), fy, fw, *f[1:])
        fy += 7.5
    if s.get("emph"):
        # NEXT (a new record) on a plate of its own, a line after it; LOOP, BACK, KEEP (what is done with the loop)
        # together on a tray
        g = gpanel
        top, bot = y + 7.4, y + 8.2 + 13.2
        c0 = _cw(s["cols"][0])
        p.e(f'<rect x="{cx + 0.3:.2f}" y="{top:.2f}" width="{c0 - 0.6:.2f}" height="{bot - top:.2f}" rx="1.2" '
            f'fill="{g.mix(p.acc, g.PLATE, 0.34)}"/>')
        lx = cx + c0 + GAP / 2
        p.e(f'<line x1="{lx:.2f}" y1="{top + 0.6:.2f}" x2="{lx:.2f}" y2="{bot - 0.6:.2f}" stroke="{g.mix(p.acc, g.LINE, 0.55)}" '
            f'stroke-width="0.5" stroke-linecap="round"/>')
        tx = cx + c0 + GAP
        tw = sum(_cw(c) for c in s["cols"][1:4])
        p.e(f'<rect x="{tx + 0.3:.2f}" y="{top:.2f}" width="{tw - 0.6:.2f}" height="{bot - top:.2f}" rx="1.2" fill="{g.TRAY if choplook.DARKLOOK else '#c2bba7'}"/>')
    for ci, c in enumerate(s["cols"]):
        if ci == 1 and s.get("emph"):
            cx += GAP
        cw = _cw(c)
        yy = y + 8.2
        for it in c:
            kind, name, label = it[0], it[1], it[2]
            if kind == "button":
                p.button(name, cx + cw / 2, yy + gpanel.CEN[kind], label)
            else:
                p.knob(kind, name, cx + cw / 2, yy + gpanel.CEN[kind], label)
            yy += gpanel.ITEM_H[kind]
        cx += cw


gpanel.sec_size, gpanel.draw_section = _size, _draw

# CHOP 2.39 (Bastian 17 Dec 2026, sketch Project-2501 entwuerfe/kiste/kiste_generate_stems2.png): STEMS' title on the left,
# GENERATE STEMS (the only way to split; the module draws it: blinks while splitting, lit when the stems are there) on
# the right of its head
_section = gpanel.Panel.section


def _sec(self, x, y, w, h, title, dyn=None):
    if title != "STEMS":
        return _section(self, x, y, w, h, title, dyn)
    self.e(f'<rect x="{x:.2f}" y="{y:.2f}" width="{w:.2f}" height="{h:.2f}" rx="1.2" fill="{gpanel.PLATE}"/>')
    self.e(f'<rect x="{x:.2f}" y="{y:.2f}" width="{w:.2f}" height="0.88" rx="0.44" fill="{self.acc}"/>')
    self.text(x + 3.5, y + 5.0, title, 2.03, self.acc, 800, "start", 0.75)
    bx, by, bw, bh = x + w - 26.5, y + 1.7, 24.5, 4.6
    self.area("STEMGEN", bx, by, bw, bh)
    self.e(f'<rect x="{bx:.2f}" y="{by:.2f}" width="{bw:.2f}" height="{bh:.2f}" rx="1.0" fill="{choplook.RED}"/>', mock=True)
    self.text(bx + bw / 2, by + bh / 2 + 0.7, "GENERATE STEMS", 1.9, "#ffffff", 800, "middle", 0.2, mock=True)


gpanel.Panel.section = _sec
p = gpanel.build(SPEC)

choplook.header(p, "KISTE", "CRATE DIGGER" if choplook.DARKLOOK else "CRATE DIGGER · GENRA CHOP")

# ---- the preview only: what the module draws. Sketch 12: the places swapped - on top the loop (to look at only),
# below the whole record with its parts (click a part) in the larger area.
import math, random  # noqa: E402
from gpanel import mix  # noqa: E402
LT, LD = choplook.LCD_TXT, choplook.LCD_DIM
p.mock = [m.replace(gpanel.mix(p.acc, gpanel.DARK, 0.15), '#2f2e2c' if not choplook.DARKLOOK else '#101114') for m in p.mock]
A = {n: (x, y, kw) for k, n, x, y, kw in p.comps if k == "area"}
sx, sy, k = A["SCREEN"]; sw, sh = k["w"], k["h"]
sw0 = sw
sw = sw - 11.5  # 2.37 (sketch 3): a column on the right for ◀ ▶ and PART | LOOP
random.seed(3)
# top: the loop as four stem lanes
lh = sh * 0.30
STEMS = [("DRUMS", "#9b7ce8"), ("BASS", "#6cc46c"), ("VOCAL", "#e87ca8"), ("OTHER", "#2ec4b6")]
lane = (lh - 1.0) / 4
for si, (nm, col) in enumerate(STEMS):
    cy = sy + 0.8 + lane * (si + 0.5)
    muted = nm == "VOCAL"
    for i in range(200):
        x = sx + 9 + i * (sw - 10) / 200
        if nm == "DRUMS":
            a = (lane * 0.46 if i % 25 < 2 else (lane * 0.3 if i % 12 < 1 else lane * 0.06)) * random.uniform(0.6, 1)
        elif nm == "BASS":
            a = lane * 0.34 * abs(math.sin(i * 0.12)) * random.uniform(0.7, 1)
        elif nm == "VOCAL":
            a = lane * 0.4 * max(0, math.sin(i * 0.05)) * random.uniform(0.5, 1)
        else:
            a = lane * 0.24 * random.uniform(0.5, 1)
        p.e(f'<line x1="{x:.2f}" y1="{cy - a:.2f}" x2="{x:.2f}" y2="{cy + a:.2f}" stroke="{col}" stroke-width="0.3" '
            f'opacity="{0.25 if muted else 0.9}"/>', mock=True)
    p.text(sx + 1.0, cy + 0.4, nm, 1.0, LD if muted else col, 700, "start", 0.1, mock=True)
px_ = sx + 9 + 0.41 * (sw - 10)
p.e(f'<line x1="{px_:.2f}" y1="{sy + 0.6:.2f}" x2="{px_:.2f}" y2="{sy + lh:.2f}" stroke="#ffffff" stroke-width="0.3"/>', mock=True)
sep = sy + lh + 0.9
p.e(f'<line x1="{sx + 1:.2f}" y1="{sep:.2f}" x2="{sx + sw - 1:.2f}" y2="{sep:.2f}" stroke="#55534f" stroke-width="0.25"/>', mock=True)
# below: the whole record, the parts as a row of tiles over the waveform (click = play that part)
top = sep + 1.0
bot = sy + sh - 3.6
PARTS = [("INTRO", 0.07), ("VERSE", 0.15), ("CHORUS", 0.11), ("VERSE", 0.15), ("CHORUS", 0.11), ("BRIDGE", 0.10),
         ("CHORUS", 0.16), ("OUTRO", 0.15)]
sel = 4
th = 3.4
x = sx + 1
tops = top + th + 0.6
for pi, (nm, f) in enumerate(PARTS):
    w = (sw - 2) * f
    on = pi == sel
    p.e(f'<rect x="{x + 0.2:.2f}" y="{top:.2f}" width="{w - 0.4:.2f}" height="{th:.2f}" rx="0.5" '
        f'fill="{ACC if on else ("#2c2e36" if choplook.DARKLOOK else "#4a4845")}"/>', mock=True)
    p.text(x + w / 2, top + 2.35, nm, 1.25, "#1b1a19" if on else LT, 700, "middle", 0.15, mock=True)
    if on:
        p.e(f'<rect x="{x + 0.2:.2f}" y="{tops:.2f}" width="{w - 0.4:.2f}" height="{bot - tops:.2f}" fill="{ACC}" opacity="0.18"/>', mock=True)
    x += w
mid = (tops + bot) / 2
amp = (bot - tops) / 2 - 0.3
for i in range(320):
    xx = sx + 1 + i * (sw - 2) / 320
    a = (0.35 + 0.65 * abs(math.sin(i * 0.045))) * random.uniform(0.55, 1) * amp
    p.e(f'<line x1="{xx:.2f}" y1="{mid - a:.2f}" x2="{xx:.2f}" y2="{mid + a:.2f}" stroke="{LD}" stroke-width="0.22"/>', mock=True)
# the loop window inside the part and the play head
x0 = sx + 1 + (sw - 2) * (0.07 + 0.15 + 0.11 + 0.15 + 0.02)
p.e(f'<rect x="{x0:.2f}" y="{tops:.2f}" width="{(sw - 2) * 0.05:.2f}" height="{bot - tops:.2f}" fill="none" stroke="{ACC}" stroke-width="0.35"/>', mock=True)
p.e(f'<line x1="{x0 + (sw - 2) * 0.021:.2f}" y1="{tops:.2f}" x2="{x0 + (sw - 2) * 0.021:.2f}" y2="{bot:.2f}" stroke="#ffffff" stroke-width="0.3"/>', mock=True)
p.text(sx + 2, sy + sh - 0.8, "PART · CHORUS 2 OF 3 · 2 BARS · GROOVE · 96 → 92 BPM · STEMS · NEXT READY", 1.2, LD, 600, "start", 0.2, mock=True)
DK = "#15171c" if choplook.DARKLOOK else "#2a2928"


def toggle(bx, by, bw, bhh, a, b, right):
    p.e(f'<rect x="{bx:.2f}" y="{by:.2f}" width="{bw:.2f}" height="{bhh:.2f}" rx="0.6" fill="{DK}" stroke="#55534f" stroke-width="0.2"/>', mock=True)
    hx = bx + (bw / 2 if right else 0)
    p.e(f'<rect x="{hx + 0.2:.2f}" y="{by + 0.2:.2f}" width="{bw / 2 - 0.4:.2f}" height="{bhh - 0.4:.2f}" rx="0.5" fill="{ACC}"/>', mock=True)
    p.text(bx + bw / 4, by + bhh / 2 + 0.6, a, 1.8, "#1b1a19" if not right else LT, 700, "middle", 0.0, mock=True)
    p.text(bx + bw * 3 / 4, by + bhh / 2 + 0.6, b, 1.8, "#1b1a19" if right else LT, 700, "middle", 0.0, mock=True)


# the column: ◀ ▶ large, centred; PART | LOOP under them
cx0 = sx + sw + 0.5
cw = 10.5
ah, gap, th = 9.0, 0.6, 2.6
top0 = sy + (sh - (ah + gap + th)) / 2
bw2 = (cw - gap) / 2
for kk in range(2):
    x = cx0 + kk * (bw2 + gap)
    p.e(f'<rect x="{x:.2f}" y="{top0:.2f}" width="{bw2:.2f}" height="{ah:.2f}" rx="0.6" fill="{DK}" stroke="#55534f" stroke-width="0.2"/>', mock=True)
    c, cy, t = x + bw2 / 2, top0 + ah / 2, min(bw2 * 0.32, ah * 0.2)
    pts = [(c - t * 0.75, cy - t), (c + t * 0.95, cy), (c - t * 0.75, cy + t)] if kk else [(c + t * 0.75, cy - t), (c - t * 0.95, cy), (c + t * 0.75, cy + t)]
    p.e('<path d="M' + " L".join(f"{a:.2f},{b:.2f}" for a, b in pts) + f' Z" fill="{LT}"/>', mock=True)
toggle(cx0, top0 + ah + gap, cw, th, "PART", "LOOP", False)
# BEAT | BAR under POSITION
POSXY = {n: (x, y) for k, n, x, y, kw in p.comps if n == "POS"}["POS"]
toggle(POSXY[0] - 5.2, POSXY[1] + 7.7, 10.4, 2.5, "BEAT", "BAR", True)
ix, iy, k = A["INFO"]
for i, (t, c) in enumerate([("THE CLASH", LT), ("“LONDON CALLING” · 1979", ACC), ("PUNK · LOCAL", LD),
                            ("134 BPM · G MAJ · LOOP 3 OF 11", LD)]):
    p.text(ix + 1, iy + 2.6 + i * 2.45, t, 1.5, c, 600, "start", 0.25, mock=True)


def tabs(name, words, sel=0):
    fx, fy, fk = A[name]
    fw, fh = fk["w"], fk["h"]
    seg = fw / len(words)
    for i, t in enumerate(words):
        x = fx + i * seg
        on = i == sel
        p.e(f'<rect x="{x + 0.4:.2f}" y="{fy + 0.4:.2f}" width="{seg - 0.8:.2f}" height="{fh - 0.8:.2f}" rx="1" '
            f'fill="{(ACC if choplook.DARKLOOK else choplook.RED) if on else ("#15171c" if choplook.DARKLOOK else "#3b3a38")}"/>', mock=True)
        p.text(x + seg / 2, fy + fh / 2 + 0.65, t, 1.8, ("#0b0c0f" if on and choplook.DARKLOOK else (gpanel.TXT if choplook.DARKLOOK else choplook.CREAM)), 700, "middle", 0.25, mock=True)


tabs("TIME", ["AUTO", "½", "1×", "×2"], 0)
tabs("SYNC", ["STRETCH", "REPITCH", "SLICE", "FREE"])
if not gpanel.preview(p, "Kiste"):
    if not choplook.DARKLOOK:  # the light look, then the same script once more for the dark one
        import subprocess
        open(os.path.join(gpanel.ROOT, "res", "Kiste.svg"), "w").write(gpanel.svg(p))
        hdr = ["// Generated by tools/kiste/kiste_panel.py - do not edit", "// Millimetres (the code converts with mm2px).",
               "#pragma once", gpanel.layout(p, None, "klayout", unit="mm"), ""]
        open(os.path.join(gpanel.ROOT, "src", "kiste", "KisteLayout.hpp"), "w").write("\n".join(hdr))
        subprocess.run([sys.executable, os.path.abspath(__file__), "real"], env=dict(os.environ, KDARK="1"), check=True)
        print(f"Kiste: {p.hp} HP, written res/Kiste.svg res/dark/Kiste.svg src/kiste/KisteLayout.hpp")
    else:
        lay = gpanel.layout(p, None, "klayout", unit="mm")
        have = open(os.path.join(gpanel.ROOT, "src", "kiste", "KisteLayout.hpp")).read()
        if lay not in have:
            sys.exit("Kiste: the dark look's layout differs from the light one")
        os.makedirs(os.path.join(gpanel.ROOT, "res", "dark"), exist_ok=True)
        open(os.path.join(gpanel.ROOT, "res", "dark", "Kiste.svg"), "w").write(gpanel.svg(p))
