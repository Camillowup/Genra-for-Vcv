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
P.button("BTN_PREV", 50, 23.2, 12.5, 5.5, "< PART", "#2c2e36", TXT, 1.25)
P.button("BTN_NEXT", 63.5, 23.2, 12.5, 5.5, "PART >", "#2c2e36", TXT, 1.25)
P.button("BTN_MAIN", 96, 12.4, 15, 5.8, "MAIN", mix("#3dc9ff", 0.55), "#ffffff", 1.3)
P.button("BTN_SONGMODE", 113, 12.4, 15, 5.8, "LIVE SONG", "#2c2e36", DIM, 1.1)
P.field("F_STYLE", 5, 50, 38, 5.6, "STYLE  BASS · DRUM & BASS")
P.field("F_BARS", 45, 50, 12, 5.6, "BARS 4")  # 2.4.0: the pattern's length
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
# 2.2.0: MOTIV in place of the LEAD (sketch 28.11.2026, Project-2501 entwuerfe/genra-techno-motiv)
TR = [("DRUMS", DR, "GROOVE"), ("BASS", BA, "ACID"), ("STAB", ME, "DUB"), ("MOTIV", LE, "LOOP"), ("ATMO", PA, "MOVE")]
tw = (W - 10 - 4 * 2.0) / 5
ty = 59.0
for i, (name, col, fl) in enumerate(TR):
    x = 5 + i * (tw + 2.0)
    P.rect(x, ty, tw, 41.0, PLATE, 1.2)
    P.rect(x, ty, tw, 0.8, col, 0.3)
    P.text(x + tw / 2, ty + 4.6, name, 1.9, col, 800, sp=0.7)
    if name == "MOTIV":
        P.field(f"F_TYPE{i}", x + 2, ty + 6.6, tw - 4, 5.4, "MOTIF  HOUSE · 07", col)
        P.knob("K_VARY", x + tw * 0.2, ty + 19.4, "large", col, "VARY")
        for k_, (kn, lb) in enumerate(((f"K_DENS{i}", "DENS"), ("K_RANGE", "RANGE"), ("K_OCT", "OCT"))):
            P.knob(kn, x + tw * (0.46 + k_ * 0.2), ty + 19.4, "trim", None, lb, 3.3 + (12.19 - 6.05) / 2)
    else:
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
    # timeline: höher, Namen und Takte gross
    pr(5, 21.5, 150, 11.0, DISP, 1.2, LINE)
    tl = [("INTRO", 8), ("GROOVE", 16), ("BUILD", 8), ("DROP", 16), ("BREAK", 8), ("BUILD", 8), ("DROP", 32), ("OUTRO", 8)]
    PI = {"INTRO": 0, "GROOVE": 1, "BUILD": 2, "DROP": 3, "BREAK": 4, "OUTRO": 5}
    tot = sum(b for _, b in tl); xx = 6.5; tww = 147
    for k_, (nm, b) in enumerate(tl):
        w = tww * b / tot - 0.5
        pr(xx, 22.6, w, 8.8, PART_COLS[PI[nm]] if k_ != 3 else PART_COLS[3], 0.6, "#ffffff" if k_ == 3 else None, 0.5)
        pt(xx + w / 2, 26.4, nm if w > 11 else nm[:5], 1.5, "#07080a", 900)
        pt(xx + w / 2, 29.6, f"{b} BARS" if w > 11 else str(b), 1.2, "#07080a", 700)
        xx += w + 0.5
    pr(6.5 + tww * 44 / tot, 21.8, 0.6, 10.4, "#ffffff", 0.2)
    # song list: grössere Schrift
    pr(5, 33.5, 74, 23.0, PLATE, 1.2)
    pt(8, 37.5, "SONG", 1.6, RED, 800, "start", sp=0.6)
    pt(76, 37.5, "ROW 4 / 9", 1.3, DIM, 700, "end", sp=0.2)
    pr(7, 38.4, 70, 17.0, DISP, 1.0)
    rows = [("3", "A3 BUILD", "8"), ("4", "A4 DROP", "16"), ("5", "A5 BREAK", "8")]
    for i, (n, p, b) in enumerate(rows):
        y = 44.0 + i * 4.9
        if i == 1:
            pr(7.6, y - 3.4, 68.8, 4.6, "#2c2e36", 0.5); pr(7.6, y - 3.4, 1.0, 4.6, RED, 0.3)
        pt(10, y, n, 1.6, DIM, 700, "start"); pt(15, y, p, 1.9, TXT, 800, "start"); pt(73, y, b, 1.9, TXT, 800, "end")
    # variation (2.2.0: larger, all keys kept)
    vx, vw = 81, 74
    pr(vx, 33.5, vw, 23.0, PLATE, 1.2)
    pt(vx + 3, 37.5, "VARIATION", 1.6, RED, 800, "start", sp=0.6)
    pt(vx + vw - 2.5, 37.5, "AGAIN = NEXT", 1.25, DIM, 700, "end", sp=0.2)
    bw2 = (vw - 4 - 5 * 1.0) / 6
    for i, nm in enumerate(["INTRO", "GROOVE", "BUILD", "DROP", "BREAK", "OUTRO"]):
        pr(vx + 2 + i * (bw2 + 1.0), 38.4, bw2, 5.0, mix(PART_COLS[i], 0.55), 1.0)
        pt(vx + 2 + i * (bw2 + 1.0) + bw2 / 2, 41.5, nm, 1.3, "#ffffff", 800)
    pr(vx + 2, 44.2, vw - 52, 4.6, DISP, 0.8, TXT, 0.35); pt(vx + 3.4, 47.1, "FORM  PEAK TIME", 1.3, TXT, 700, "start")
    pr(vx + vw - 49, 44.2, 23, 4.6, "#ff8c2e", 1.0); pt(vx + vw - 37.5, 47.1, "TAKE LIVE", 1.3, "#ffffff", 700)
    pr(vx + vw - 25, 44.2, 23, 4.6, "#ff8c2e", 1.0); pt(vx + vw - 13.5, 47.1, "MAKE SONG", 1.3, "#ffffff", 700)
    bw3 = (vw - 4 - 3 * 1.0) / 4
    for i, lab in enumerate(("DJ IN/OUT", "COPY", "CLEAR", "CLEAR ALL")):
        pr(vx + 2 + i * (bw3 + 1.0), 49.8, bw3, 4.6, "#2c2e36", 1.0); pt(vx + 2 + i * (bw3 + 1.0) + bw3 / 2, 52.7, lab, 1.25, TXT, 700)
    # lower row: SONG EDIT, PATTERNS (grösser beschriftet), SONG MODE mit grosser Anzeige
    pr(5, 59, 74, 41, PLATE, 1.2); pr(5, 59, 74, 0.6, RED, 0.2)
    pt(8, 63.4, "SONG EDIT", 1.6, RED, 800, "start", sp=0.6)
    for i, (k, lab, big) in enumerate((("K_ROW", "ROW", True), ("K_PAD", "PAD", False), ("K_BARS", "BARS", False), ("K_PART", "PART", False))):
        x = 15 + i * 18.5; d = 12.19 if big else 7.68
        if big:
            P.p(f'<circle cx="{x}" cy="73" r="{d/2+1.1}" fill="none" stroke="{RED}" stroke-width="0.45" stroke-dasharray="0.25 0.75"/>')
        P.p(f'<circle cx="{x}" cy="73" r="{d/2}" fill="#0e0f12"/><circle cx="{x}" cy="73" r="{d/2*0.86}" fill="#26282e"/><rect x="{x-0.3}" y="{73-d/2+0.7}" width="0.6" height="{d*0.3}" rx="0.3" fill="#f2f3f7"/>')
        pt(x, 82.2, lab, 1.5, DIM, 700)
    bw = (70 - 2 * 1.0) / 3
    for i, lab in enumerate(("INSERT", "DELETE", "UNDO")):
        pr(7 + i * (bw + 1.0), 85, bw, 5.6, "#2c2e36", 1.0); pt(7 + i * (bw + 1.0) + bw / 2, 88.5, lab, 1.45, TXT, 700)
    pr(7, 92, 34.5, 5.4, "#2c2e36", 1.0); pt(24.25, 95.4, "EXPORT SONG", 1.4, TXT, 700)
    pr(42.5, 92, 34.5, 5.4, "#2c2e36", 1.0); pt(59.75, 95.4, "EXPORT PAD", 1.4, TXT, 700)
    px, pw_ = 81, 98
    pr(px, 59, pw_, 41, PLATE, 1.2); pr(px, 59, pw_, 0.6, RED, 0.2)
    pt(px + 3, 63.4, "PATTERNS", 1.6, RED, 800, "start", sp=0.6)
    pt(px + 27, 63.4, "TAP = LOAD", 1.25, DIM, 700, "start", sp=0.2)
    for i, b in enumerate("ABCD"):
        pr(px + pw_ - 2 - 4 * 9.2 + 0.6 + i * 9.2, 59.9, 8.6, 4.6, mix("#ff4a4a", 0.7) if i == 0 else "#2c2e36", 0.8)
        pt(px + pw_ - 2 - 4 * 9.2 + 0.6 + i * 9.2 + 4.3, 63.1, b, 1.5, "#ffffff" if i == 0 else DIM, 800)
    NM = ["INTRO", "GROOVE", "BUILD", "DROP", "BREAK", "BUILD 2", "DROP 2", "OUTRO"]
    pc = [0, 1, 2, 3, 4, 2, 3, 5]
    pw = (pw_ - 4 - 3 * 1.2) / 4; ph = 7.6
    for r in range(4):
        for c in range(4):
            i = (3 - r) * 4 + c
            x = px + 2 + c * (pw + 1.2); y = 65.6 + r * (ph + 0.6)
            used = i < 8
            pr(x, y, pw, ph, mix(PART_COLS[pc[i]], 0.55) if used else "#2c2e36", 1.0, "#ffffff" if i == 3 else None, 0.6)
            pt(x + 1.6, y + 3.1, f"A{i + 1}", 1.5, "#ffffff" if used else DIM, 900, "start")
            if used:
                pt(x + 1.6, y + 6.1, NM[i], 1.6, "#ffffff", 800, "start")
    tx, tw = 181, W - 186
    pr(tx, 59, tw, 41, PLATE, 1.2); pr(tx, 59, tw, 0.6, RED, 0.2)
    pt(tx + 3, 63.4, "SONG MODE", 1.6, RED, 800, "start", sp=0.6)
    for i, (lab, on) in enumerate((("LIVE", False), ("PATT", False), ("SONG", True))):
        bx = tx + 2 + i * ((tw - 6) / 3 + 1.0)
        pr(bx, 65.5, (tw - 6) / 3, 6.4, mix("#3dc9ff", 0.55) if on else "#2c2e36", 1.0); pt(bx + (tw - 6) / 6, 69.3, lab, 1.4, "#ffffff" if on else DIM, 800)
    pr(tx + 2, 73.4, tw - 4, 5.4, "#2c2e36", 1.0); pt(tx + tw / 2, 76.8, "LOOP", 1.4, TXT, 700)
    pr(tx + 2, 80.4, tw - 4, 18.6, DISP, 1.0)
    pt(tx + 4, 84.6, "DROP", 2.8, RED, 900, "start", sp=0.3)
    pt(tx + tw - 4, 84.4, "BAR 3/16", 1.25, DIM, 700, "end", sp=0.15)
    lanes = [DR, BA, ME, LE, PA]
    pat = ["1011101110111011", "1001001010010010", "0010000100100001", "1101100110001100", "1000000010000000"]
    sw = (tw - 8) / 16
    for t, col in enumerate(lanes):
        y = 86.4 + t * 2.4
        for i in range(16):
            x = tx + 4 + i * sw
            pr(x, y, sw - 0.5, 1.9, col if pat[t][i] == "1" else "#22232a", 0.3)
            if i == 5:
                pr(x - 0.25, y - 0.25, sw, 2.4, "none", 0.4, "#ffffff", 0.25)
P.finish(1800, "song" if SONG else None)
