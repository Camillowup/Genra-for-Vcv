#!/usr/bin/env python3
"""GENRA TECHNO, the main module (48 HP): writes res/GenraTechno.svg, src/GenraTechnoLayout.hpp, docs/panels/genratechno.png."""
from tpanel import *

P = Panel("GenraTechno", 48, "GENRA", "CLUB SEQUENCER · 5 TRACKS")
W = P.W

# ---- head: transport and the big knobs
import os
SONG = os.environ.get("SONGPAGE") == "1"
P.button("TAB_MAIN", 70, 3.6, 11.5, 7.2, "MAIN", "#2c2e36" if SONG else mix("#ff4a4a", 0.7), "#ffffff", 1.3)
P.button("TAB_SONG", 82.5, 3.6, 11.5, 7.2, "SONG", mix("#ff4a4a", 0.7) if SONG else "#2c2e36", "#ffffff", 1.3)
P.button("BTN_STOP", 96, 3.6, 15, 7.2, "STOP")
P.button("BTN_PLAY", 113, 3.6, 15, 7.2, "PLAY", "#2c2e36", TXT)
P.knob("K_BPM", 140, 9.2, "medium", None, "BPM")
P.knob("K_SWING", 155, 9.2, "medium", None, "SWING")
P.knob("K_ENERGY", 174, 9.2, "large", RED, "ENERGY")
P.knob("K_EVOLVE", 194, 9.2, "large", RED, "EVOLVE")
P.knob("K_LENGTH", 216, 9.2, "medium", None, "LENGTH")

# ---- display and the choices under it
P.display("DISP_MAIN", 5, 21.5, 150, 25.5)
# keys in the display: a part back / on, MAIN (the drop in a loop) or the song
P.button("BTN_PREV", 80, 23.7, 12.5, 5.5, "< PART", "#2c2e36", TXT, 1.25)
P.button("BTN_NEXT", 93.5, 23.7, 12.5, 5.5, "PART >", "#2c2e36", TXT, 1.25)
P.button("BTN_MAIN", 96, 12.4, 15, 5.8, "MAIN", mix("#3dc9ff", 0.55), "#ffffff", 1.3)
P.button("BTN_SONGMODE", 113, 12.4, 15, 5.8, "LIVE SONG", "#2c2e36", DIM, 1.1)
P.field("F_STYLE", 5, 50, 52, 5.6, "STYLE  BASS · DRUM & BASS")
P.field("F_KEY", 59, 50, 17, 5.6, "KEY  F")
P.field("F_SCALE", 78, 50, 29, 5.6, "SCALE  AUTO", BA)
P.field("F_FEEL", 109, 50, 21, 5.6, "FEEL  AUTO", "#3dc9ff")
P.field("F_BUILD", 132, 50, 23, 5.6, "BUILD  AUTO", YEL)

# ---- PERFORM
P.section(160, 21.5, 79, 34.1, "PERFORM")
bw, bh = 17.4, 8.4
for i, (n, s) in enumerate((("BTN_BUILD", "BUILD"), ("BTN_DROP", "DROP"), ("BTN_BREAK", "BREAK"), ("BTN_FILL", "FILL"))):
    P.button(n, 162.5 + i * (bw + 1.6), 28.0, bw, bh, s, "#3a2a2e", "#ffb3b3", 1.6)
for i, (n, s) in enumerate((("BTN_NEWALL", "NEW ALL"), ("BTN_MUTATE", "MUTATE"), ("BTN_LOCKALL", "LOCK"), ("BTN_UNDO", "UNDO"))):
    P.button(n, 162.5 + i * (bw + 1.6), 38.4, bw, 7.0, s, "#ff8c2e" if s == "NEW ALL" else "#2c2e36", "#ffffff" if s == "NEW ALL" else TXT)
P.text(199.5, 49.6, "BUILD / DROP / BREAK: NEXT PHRASE", 1.15, DIM, 600, sp=0.2)
P.text(199.5, 52.8, "HOLD = STAY IN THE PART", 1.15, DIM, 600, sp=0.2)

# ---- the five tracks
TR = [("DRUMS", DR, "GROOVE"), ("BASS", BA, "ACID"), ("STAB", ME, "DUB"), ("LEAD", LE, "LOOP"), ("ATMO", PA, "MOVE")]
tw = (W - 10 - 4 * 2.0) / 5
ty = 59.0
for i, (name, col, fl) in enumerate(TR):
    x = 5 + i * (tw + 2.0)
    P.rect(x, ty, tw, 41.0, PLATE, 1.2)
    P.rect(x, ty, tw, 0.8, col, 0.3)
    P.text(x + tw / 2, ty + 4.6, name, 1.9, col, 800, sp=0.7)
    P.field(f"F_TYPE{i}", x + 2, ty + 6.6, tw - 4, 5.4, "TYPE", col)
    P.knob(f"K_DENS{i}", x + tw * 0.25, ty + 19.4, "large", col, "DENS")
    P.knob(f"K_FLAV{i}", x + tw * 0.585, ty + 19.4, "medium", None, fl, 3.3 + (12.19 - 9.6) / 2)
    P.knob(f"K_LEN{i}", x + tw * 0.86, ty + 19.4, "small", None, "LEN", 3.3 + (12.19 - 7.68) / 2)
    bw2 = (tw - 4 - 2 * 1.2) / 3
    for k, s in enumerate(("NEW", "LOCK", "MUTE")):
        P.button(f"BTN_{s}{i}", x + 2 + k * (bw2 + 1.2), ty + 32.0, bw2, 6.6, s, "#ff8c2e" if s == "NEW" else "#2c2e36", "#ffffff" if s == "NEW" else TXT, 1.35)

# ---- jacks
P.strip()
Y1, Y2 = 107.5, 121.0
x = 9.0
for k, (n, s) in enumerate((("IN_CLK", "CLK"), ("IN_RST", "RST"), ("IN_RUN", "RUN"), ("IN_NEW", "NEW"),
                            ("IN_BUILD", "BUILD"), ("IN_DROP", "DROP"), ("IN_ENERGY", "ENRG"), ("IN_EVOLVE", "EVOL"))):
    P.jack(n, x + k * J, Y1, s)
x = 9.0 + 8 * J + 3.0
P.rect(x - 4.3, 102.4, 8 * J - 0.6, 0.5, DR, 0.2)
for k, s in enumerate(("KICK", "SNR", "CLAP", "RIM", "CH", "OH", "TOM", "PERC")):
    P.jack(f"OUT_DRUM{k}", x + k * J, Y1, s, mix(DR), True)
for k, (n, s_) in enumerate((("IN_NEXT", "NEXT"), ("IN_PADCV", "PAD CV"), ("IN_ROWCV", "ROW CV"))):
    P.jack(n, 163.0 + k * J, Y1, s_)
P.text(140.0 + J, 101.0 + 0.0, "", 1.0)
x = W - 9.0 - 2 * J
for k, (n, s) in enumerate((("OUT_CLK", "CLK"), ("OUT_RST", "RST"), ("OUT_BAR", "BAR"))):
    P.jack(n, x + k * J, Y1, s, "#2c2e36", True)
x = 9.0
groups = [("BASS", ("V/OCT", "GATE", "VEL", "ACC", "SLIDE"), BA), ("STAB", ("V/OCT", "GATE", "VEL"), ME),
          ("LEAD", ("V/OCT", "GATE", "VEL", "ACC", "SLIDE"), LE), ("ATMO", ("V/OCT", "GATE", "MOD"), PA)]
for gname, labels, col in groups:
    P.rect(x - 4.3, 115.9, len(labels) * J - 0.6, 0.5, col, 0.2)
    for k, s in enumerate(labels):
        P.jack(f"OUT_{gname}{k}", x + k * J, Y2, s, mix(col), True)
    x += len(labels) * J + 1.6
x = 166.0
P.rect(x - 4.3, 115.9, 6 * J - 0.6, 0.5, RED, 0.2)
for k, (n, s_) in enumerate((("OUT_END", "END"), ("OUT_ROW", "ROW"), ("OUT_PART", "PART"), ("OUT_SBUILD", "BUILD"),
                             ("OUT_SDROP", "DROP"), ("OUT_PHRASE", "PHRASE"))):
    P.jack(n, x + k * J, Y2, s_, mix(RED), True)
x = W - 9.0 - J
for k, (n, s) in enumerate((("OUT_DUCK", "DUCK"), ("OUT_RISE", "RISE"))):
    P.jack(n, x + k * J, Y2, s, mix(RED), True)

if SONG:
    # the page SONG over the display, the fields and the tracks (PERFORM stays)
    pr = lambda *a, **k: P.rect(*a, preview=True, **k)
    pt = lambda *a, **k: P.text(*a, check=False, preview=True, **k)
    pr(4, 20.5, 152.5, 36.5, BG, 0)
    pr(4, 57.5, W - 8, 43.5, BG, 0)
    # timeline
    pr(5, 21.5, 150, 7.6, DISP, 1.2, LINE)
    tl = [("INTRO", 8), ("GROOVE", 16), ("BUILD", 8), ("DROP", 16), ("BREAK", 8), ("BUILD", 8), ("DROP", 32), ("OUTRO", 8)]
    PI = {"INTRO": 0, "GROOVE": 1, "BUILD": 2, "DROP": 3, "BREAK": 4, "OUTRO": 5}
    tot = sum(b for _, b in tl); xx = 6.5; tww = 147
    for nm, b in tl:
        w = tww * b / tot - 0.5
        pr(xx, 22.6, w, 5.4, PART_COLS[PI[nm]], 0.5)
        pt(xx + w / 2, 25.8, nm if w > 9 else nm[:1], 1.1, "#07080a", 900)
        xx += w + 0.5
    pr(6.5 + tww * 44 / tot, 21.8, 0.5, 7.0, "#ffffff", 0.2)
    # song list
    pr(5, 30.6, 74, 25.0, PLATE, 1.2)
    pt(8, 34.6, "SONG", 1.5, RED, 800, "start", sp=0.6)
    pr(7, 36.2, 70, 18.4, DISP, 1.0)
    rows = [("1", "A1 INTRO", "8"), ("2", "A2 GROOVE", "16"), ("3", "A3 BUILD", "8"), ("4", "A4 DROP", "16"), ("5", "A5 BREAK", "8")]
    for i, (n, p, b) in enumerate(rows):
        y = 38.6 + i * 3.4
        if i == 3:
            pr(7.6, y - 2.3, 68.8, 3.1, "#2c2e36", 0.5); pr(7.6, y - 2.3, 0.8, 3.1, RED, 0.3)
        pt(9.5, y, n, 1.3, DIM, 700, "start"); pt(14, y, p, 1.4, TXT, 700, "start"); pt(72, y, b, 1.4, TXT, 700, "end")
    # (sketch 27.11. v2: PATTERNS swapped with VARIATION: the pads larger, VARIATION narrower; all texts at least 1.2)
    # variation, top right (narrower)
    vx, vw = 81, 74
    pr(vx, 30.6, vw, 25.0, PLATE, 1.2)
    pt(vx + 3, 34.6, "VARIATION", 1.5, RED, 800, "start", sp=0.6)
    pt(vx + vw - 2.5, 34.6, "AGAIN = NEXT", 1.2, DIM, 700, "end", sp=0.2)
    bw2 = (vw - 4 - 5 * 1.0) / 6
    for i, nm in enumerate(["INTRO", "GROOVE", "BUILD", "DROP", "BREAK", "OUTRO"]):
        pr(vx + 2 + i * (bw2 + 1.0), 36.6, bw2, 5.8, mix(PART_COLS[i], 0.55), 1.0)
        pt(vx + 2 + i * (bw2 + 1.0) + bw2 / 2, 40.1, nm, 1.2, "#ffffff", 700)
    pr(vx + 2, 43.6, vw - 52, 5.2, DISP, 0.8, TXT, 0.35); pt(vx + 3.4, 46.8, "FORM  PEAK TIME", 1.3, TXT, 700, "start")
    pr(vx + vw - 49, 43.6, 23, 5.2, "#ff8c2e", 1.0); pt(vx + vw - 37.5, 46.8, "TAKE LIVE", 1.25, "#ffffff", 700)
    pr(vx + vw - 25, 43.6, 23, 5.2, "#ff8c2e", 1.0); pt(vx + vw - 13.5, 46.8, "MAKE SONG", 1.25, "#ffffff", 700)
    bw3 = (vw - 4 - 3 * 1.0) / 4
    for i, lab in enumerate(("DJ IN/OUT", "COPY", "CLEAR", "CLEAR ALL")):
        pr(vx + 2 + i * (bw3 + 1.0), 49.8, bw3, 5.0, "#2c2e36", 1.0); pt(vx + 2 + i * (bw3 + 1.0) + bw3 / 2, 52.9, lab, 1.2, TXT, 700)
    # lower row: SONG EDIT, PATTERNS (larger), SONG MODE
    pr(5, 59, 74, 41, PLATE, 1.2); pr(5, 59, 74, 0.6, RED, 0.2)
    pt(8, 63.4, "SONG EDIT", 1.5, RED, 800, "start", sp=0.6)
    for i, (k, lab, big) in enumerate((("K_ROW", "ROW", True), ("K_PAD", "PAD", False), ("K_BARS", "BARS", False), ("K_PART", "PART", False))):
        x = 15 + i * 18.5; d = 12.19 if big else 7.68
        if big:
            P.p(f'<circle cx="{x}" cy="73" r="{d/2+1.1}" fill="none" stroke="{RED}" stroke-width="0.45" stroke-dasharray="0.25 0.75"/>')
        P.p(f'<circle cx="{x}" cy="73" r="{d/2}" fill="#0e0f12"/><circle cx="{x}" cy="73" r="{d/2*0.86}" fill="#26282e"/><rect x="{x-0.3}" y="{73-d/2+0.7}" width="0.6" height="{d*0.3}" rx="0.3" fill="#f2f3f7"/>')
        pt(x, 82.2, lab, 1.4, DIM, 700)
    bw = (70 - 2 * 1.0) / 3
    for i, lab in enumerate(("INSERT", "DELETE", "UNDO")):
        pr(7 + i * (bw + 1.0), 85, bw, 5.6, "#2c2e36", 1.0); pt(7 + i * (bw + 1.0) + bw / 2, 88.4, lab, 1.3, TXT, 700)
    pr(7, 92, 34.5, 5.4, "#2c2e36", 1.0); pt(24.25, 95.3, "EXPORT SONG", 1.25, TXT, 700)
    pr(42.5, 92, 34.5, 5.4, "#2c2e36", 1.0); pt(59.75, 95.3, "EXPORT PAD", 1.25, TXT, 700)
    px, pw_ = 81, 98
    pr(px, 59, pw_, 41, PLATE, 1.2); pr(px, 59, pw_, 0.6, RED, 0.2)
    pt(px + 3, 63.4, "PATTERNS", 1.5, RED, 800, "start", sp=0.6)
    pt(px + 26, 63.4, "TAP = LOAD", 1.2, DIM, 700, "start", sp=0.2)
    for i, b in enumerate("ABCD"):
        pr(px + pw_ - 2 - 4 * 9.2 + 0.6 + i * 9.2, 59.9, 8.6, 4.6, mix("#ff4a4a", 0.7) if i == 0 else "#2c2e36", 0.8)
        pt(px + pw_ - 2 - 4 * 9.2 + 0.6 + i * 9.2 + 4.3, 63.1, b, 1.4, "#ffffff" if i == 0 else DIM, 800)
    NM = ["INTRO", "GROOVE", "BUILD", "DROP", "BREAK", "BUILD 2", "DROP 2", "OUTRO"]
    pc = [0, 1, 2, 3, 4, 2, 3, 5]
    pw = (pw_ - 4 - 3 * 1.2) / 4; ph = 7.2
    for r in range(4):
        for c in range(4):
            i = (3 - r) * 4 + c
            x = px + 2 + c * (pw + 1.2); y = 66.2 + r * (ph + 0.6)
            used = i < 8
            pr(x, y, pw, ph, mix(PART_COLS[pc[i]], 0.55) if used else "#2c2e36", 1.0, RED if i == 3 else None, 0.5)
            pt(x + 1.6, y + 3.0, f"A{i + 1}", 1.4, "#ffffff" if used else DIM, 800, "start")
            if used:
                pt(x + 1.6, y + 5.6, NM[i], 1.3, "#ffffff", 700, "start")
    tx, tw = 181, W - 186
    pr(tx, 59, tw, 41, PLATE, 1.2); pr(tx, 59, tw, 0.6, RED, 0.2)
    pt(tx + 3, 63.4, "SONG MODE", 1.5, RED, 800, "start", sp=0.6)
    for i, (lab, on) in enumerate((("LIVE", False), ("PATT", False), ("SONG", True))):
        bx = tx + 2 + i * ((tw - 6) / 3 + 1.0)
        pr(bx, 66, (tw - 6) / 3, 7.0, mix("#3dc9ff", 0.55) if on else "#2c2e36", 1.0); pt(bx + (tw - 6) / 6, 70.0, lab, 1.2, "#ffffff" if on else DIM, 700)
    pr(tx + 2, 76, tw - 4, 6.0, "#2c2e36", 1.0); pt(tx + tw / 2, 79.8, "LOOP", 1.3, TXT, 700)
    pt(tx + 3, 88, "PLAY / STOP ABOVE", 1.2, DIM, 700, "start", sp=0.15)
    pt(tx + 3, 91.5, "PLAY THE SONG", 1.2, DIM, 700, "start", sp=0.15)
P.finish(1800, "song" if SONG else None)
