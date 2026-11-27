// SPDX-License-Identifier: GPL-3.0-only
// The colours the code draws with, per package (Umbau 2026). Same code, own look: each plugin sets GENRA_LOOK in its
// Makefile (FLAGS += -DGENRA_LOOK=...). The panels themselves are SVGs from tools/panels (per package).
//   GENRA_LOOK 0: TECHNO (dark; also GENRA Instruments)   1: RETRO (GENRA CHOP: light case, green LCD, muted colours)
// Fields, buttons and knobs stay dark in both looks, so genra_ui::WHITE / TXT / DIM keep working on them; what differs
// is the screen (display), the highlight and the track colours.
#pragma once
#include <rack.hpp>

#ifndef GENRA_LOOK
#define GENRA_LOOK 0
#endif

namespace palette {

enum Look { TECHNO = 0, RETRO = 1 };
static const Look LOOK = (Look) GENRA_LOOK;

#if GENRA_LOOK == 1
// ---- RETRO (GENRA CHOP): sketches in Project-2501/entwuerfe/genra-chop-retro
static const NVGcolor CASE = nvgRGB(0xd8, 0xd1, 0xbf);       // the panel
static const NVGcolor GRAPHITE = nvgRGB(0x3b, 0x3a, 0x38);   // fields, jack blocks, frames
static const NVGcolor SCREEN = nvgRGB(0xa9, 0xb9, 0x8c);     // the LCD
static const NVGcolor SCREEN_TXT = nvgRGB(0x23, 0x2a, 0x1c); // text on the LCD
static const NVGcolor SCREEN_DIM = nvgRGB(0x55, 0x60, 0x48);
static const NVGcolor SCREEN_OFF = nvgRGB(0x93, 0xa2, 0x78); // unlit steps / bars on the LCD
static const NVGcolor HIGHLIGHT = nvgRGB(0xc8, 0x31, 0x2b);  // the red of the GENRA bar, playing step, RND ALL
// the tracks, muted (as GENRA CHOP's GRID)
static const NVGcolor DRUMS = nvgRGB(0x8a, 0x8f, 0xb8), BASS = nvgRGB(0x9f, 0xbf, 0x5a), MELODY = nvgRGB(0x5f, 0xb7, 0xb0),
                      PADS = nvgRGB(0xd5, 0x8a, 0xa6), CHOP = nvgRGB(0xd9, 0x56, 0x3f), STAB = nvgRGB(0x7f, 0xa8, 0xbf);
#else
// ---- TECHNO (GENRA TECHNO, GENRA Instruments): sketches in Project-2501/entwuerfe/genra-techno-look
static const NVGcolor CASE = nvgRGB(0x17, 0x18, 0x1d);
static const NVGcolor GRAPHITE = nvgRGB(0x21, 0x23, 0x29);
static const NVGcolor SCREEN = nvgRGB(0x0d, 0x0e, 0x12);
static const NVGcolor SCREEN_TXT = nvgRGB(0xf2, 0xf3, 0xf7);
static const NVGcolor SCREEN_DIM = nvgRGB(0x8a, 0x8d, 0x99);
static const NVGcolor SCREEN_OFF = nvgRGB(0x26, 0x28, 0x2f);
static const NVGcolor HIGHLIGHT = nvgRGB(0xff, 0x4a, 0x4a);
static const NVGcolor DRUMS = nvgRGB(0x7b, 0x6c, 0xff), BASS = nvgRGB(0xb8, 0xf2, 0x3a), MELODY = nvgRGB(0x5f, 0xe0, 0xc8),
                      PADS = nvgRGB(0xe0, 0x77, 0x9e), CHOP = nvgRGB(0xff, 0x8c, 0x2a), STAB = nvgRGB(0x3d, 0xc9, 0xff);
#endif

} // namespace palette
