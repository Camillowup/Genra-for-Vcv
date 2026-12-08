// SPDX-License-Identifier: GPL-3.0-only
// SPLITTER's factory presets: a set (its number gives the eight sounds), the mode and a few knobs.
// The sets were picked by what their sounds measure (kick pitch and length, snare noise, hats, crush): by style, per
// package. Tweaks: "voice row function value; …" (functions: 0 LEVEL 1 TUNE 2 DECAY 3 SNAP 4 NOISE 5 MORPH 6 CUTOFF
// 7 DRIVE 8 BITS 9 CRUSH 10 PAN 11 SPREAD 12 CHANCE). Included inside namespace splitter (Splitter.cpp).
#pragma once

#if GENRA_LOOK == 1
// ---- GENRA CHOP: hip-hop
static const Factory FACTORY[] = {
    {"BOOM BAP", "DUSTY BOOM BAP", 170, 0, "0 3 7 0.25; 1 3 4 0.7; 4 2 10 0.4"},
    {"BOOM BAP", "PAPER SNARE", 226, 0, ""},
    {"BOOM BAP", "BASEMENT KIT", 240, 0, "0 2 2 0.6"},
    {"BOOM BAP", "CRATE DIGGER", 254, 0, "3 2 8 0.35"},
    {"LO-FI", "TAPE HISS", 702, 0, "0 3 9 0.25; 1 3 9 0.3; 4 3 6 0.3"},
    {"LO-FI", "COLD COFFEE", 828, 0, "4 3 6 0.25; 5 2 6 0.3"},
    {"LO-FI", "WARPED VINYL", 863, 0, "0 3 8 0.3; 1 3 8 0.35"},
    {"TRAP", "808 SLIDE", 29619, 0, "0 2 2 0.9; 4 1 2 0.2"},
    {"TRAP", "ICE CHAIN", 32468, 0, "0 2 2 0.85; 4 1 2 0.25; 7 3 12 0.6"},
    {"GLITCH", "BROKEN ROBOT", 4711, 1, ""},
    {"GLITCH", "DIGITAL DUST", 8191, 1, "7 3 12 0.7"},
    {"GLITCH", "STATIC BLOOM", 1337, 1, ""},
};
#else
// ---- GENRA TECHNO
static const Factory FACTORY[] = {
    {"TECHNO", "WAREHOUSE TOOLS", 149, 0, ""},
    {"TECHNO", "STEEL FLOOR", 156, 0, "0 3 7 0.3"},
    {"TECHNO", "BUNKER", 219, 0, "0 2 2 0.7"},
    {"TECHNO", "NIGHT SHIFT", 233, 0, ""},
    {"MINIMAL", "CLICK HOUSE", 198, 0, "0 2 2 0.4; 4 1 2 0.3"},
    {"MINIMAL", "DRY ROOM", 289, 0, ""},
    {"MINIMAL", "TINY GEARS", 303, 0, "7 3 12 0.75"},
    {"INDUSTRIAL", "RUST", 380, 0, "0 3 7 0.6; 1 3 4 1.0"},
    {"INDUSTRIAL", "FOUNDRY", 436, 0, "0 3 7 0.5; 3 2 8 0.5"},
    {"INDUSTRIAL", "MACHINE HALL", 548, 0, "6 3 7 0.5"},
    {"ELECTRO", "ELECTRO BREAK", 114, 0, ""},
    {"ELECTRO", "SPACE FUNK", 1752, 0, ""},
    {"ELECTRO", "LASER GRID", 2725, 0, "7 1 5 0.4"},
    {"GLITCH", "BIT STORM", 4711, 1, ""},
    {"GLITCH", "CIRCUIT BENT", 8191, 1, ""},
};
#endif
static const int NUM_FACTORY = (int) (sizeof(FACTORY) / sizeof(FACTORY[0]));
