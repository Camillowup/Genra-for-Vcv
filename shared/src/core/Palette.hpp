// SPDX-License-Identifier: GPL-3.0-only
// The colours the code draws with, per package (Umbau 2026). Same code, own look: each plugin sets GENRA_LOOK in its
// Makefile (FLAGS += -DGENRA_LOOK=...). The panels themselves are SVGs from tools/panels (per package).
//   GENRA_LOOK 0: TECHNO (dark; also GENRA Instruments)   1: RETRO (GENRA CHOP: light case, green LCD, muted colours)
// Fields, buttons and knobs stay dark in both looks, so genra_ui::WHITE / TXT / DIM keep working on them; what differs
// is the screen (display), the highlight and the track colours.
#pragma once
#include <rack.hpp>
#include <cmath>

#ifndef GENRA_LOOK
#define GENRA_LOOK 0
#endif

namespace palette {

enum Look { TECHNO = 0, RETRO = 1 };
/** The package's own look (fixed per plugin by GENRA_LOOK): it names the package (GENRA CHOP = RETRO). */
static const Look HOME = (Look) GENRA_LOOK;
/** The package's main module, as the shared modules name it (a link light, a menu). */
static const char* const MAIN_NAME = GENRA_LOOK == 1 ? "GENRA CHOP" : "GENRA TECHNO";

// 14 Dec 2026 (dark mode of GENRA CHOP): the colours are no longer fixed per package. LOOK is the look the module that
// is being drawn has right now (core/Look.hpp sets it before each module draws: RETRO, or TECHNO's dark look by
// right-click or Rack's "prefer dark panels"). One copy per plugin (template statics), read as plain names.
namespace detail {
template <int N>
struct P {
	static Look LOOK;
	static NVGcolor CASE, GRAPHITE, SCREEN, SCREEN_TXT, SCREEN_DIM, SCREEN_OFF, HIGHLIGHT, SCREEN_INK, SCREEN_LINE, PANEL_TXT,
	    PANEL_DIM, DRUMS, BASS, MELODY, PADS, CHOP, STAB;
};
template <int N> Look P<N>::LOOK = HOME;
#define GENRA_PAL_DEF(n) template <int N> NVGcolor P<N>::n;
GENRA_PAL_DEF(CASE)
GENRA_PAL_DEF(GRAPHITE)
GENRA_PAL_DEF(SCREEN)
GENRA_PAL_DEF(SCREEN_TXT)
GENRA_PAL_DEF(SCREEN_DIM)
GENRA_PAL_DEF(SCREEN_OFF)
GENRA_PAL_DEF(HIGHLIGHT)
GENRA_PAL_DEF(SCREEN_INK)
GENRA_PAL_DEF(SCREEN_LINE)
GENRA_PAL_DEF(PANEL_TXT)
GENRA_PAL_DEF(PANEL_DIM)
GENRA_PAL_DEF(DRUMS)
GENRA_PAL_DEF(BASS)
GENRA_PAL_DEF(MELODY)
GENRA_PAL_DEF(PADS)
GENRA_PAL_DEF(CHOP)
GENRA_PAL_DEF(STAB)
#undef GENRA_PAL_DEF
} // namespace detail
typedef detail::P<0> Cur;
static Look& LOOK = Cur::LOOK;
static NVGcolor &CASE = Cur::CASE, &GRAPHITE = Cur::GRAPHITE, &SCREEN = Cur::SCREEN, &SCREEN_TXT = Cur::SCREEN_TXT,
                &SCREEN_DIM = Cur::SCREEN_DIM, &SCREEN_OFF = Cur::SCREEN_OFF, &HIGHLIGHT = Cur::HIGHLIGHT,
                &SCREEN_INK = Cur::SCREEN_INK, &SCREEN_LINE = Cur::SCREEN_LINE, &PANEL_TXT = Cur::PANEL_TXT,
                &PANEL_DIM = Cur::PANEL_DIM, &DRUMS = Cur::DRUMS, &BASS = Cur::BASS, &MELODY = Cur::MELODY,
                &PADS = Cur::PADS, &CHOP = Cur::CHOP, &STAB = Cur::STAB;

/** Sets the colours of a look (only what changes is written: cheap enough to call before every module draws). */
inline void setPalette(Look l) {
	if (l == RETRO) {
		// ---- RETRO (GENRA CHOP): sketches in Project-2501/entwuerfe/genra-chop-retro
		CASE = nvgRGB(0xd8, 0xd1, 0xbf);       // the panel
		GRAPHITE = nvgRGB(0x3b, 0x3a, 0x38);   // fields, jack blocks, frames
		SCREEN = nvgRGB(0xa9, 0xb9, 0x8c);     // the LCD
		SCREEN_TXT = nvgRGB(0x23, 0x2a, 0x1c); // text on the LCD
		SCREEN_DIM = nvgRGB(0x55, 0x60, 0x48);
		SCREEN_OFF = nvgRGB(0x93, 0xa2, 0x78); // unlit steps / bars on the LCD
		HIGHLIGHT = nvgRGB(0xc8, 0x31, 0x2b);  // the red of the GENRA bar, playing step, RND ALL
		SCREEN_INK = nvgRGB(0x3e, 0x4c, 0x2e); // what a module draws in its colour on the LCD
		SCREEN_LINE = nvgRGB(0x8c, 0x9b, 0x72);
		PANEL_TXT = nvgRGB(0x3b, 0x3a, 0x37);  // text the module draws on the case or a plate (…37: text, see darkOf)
		PANEL_DIM = nvgRGB(0x77, 0x73, 0x6a);
		// the tracks, muted (as GENRA CHOP's GRID)
		DRUMS = nvgRGB(0x8a, 0x8f, 0xb8), BASS = nvgRGB(0x9f, 0xbf, 0x5a), MELODY = nvgRGB(0x5f, 0xb7, 0xb0);
		PADS = nvgRGB(0xd5, 0x8a, 0xa6), CHOP = nvgRGB(0xd9, 0x56, 0x3f), STAB = nvgRGB(0x7f, 0xa8, 0xbf);
	}
	else {
		// ---- TECHNO (GENRA TECHNO, GENRA Instruments, GENRA CHOP's dark mode): entwuerfe/genra-techno-look
		CASE = nvgRGB(0x17, 0x18, 0x1d);
		GRAPHITE = nvgRGB(0x21, 0x23, 0x29);
		SCREEN = nvgRGB(0x0d, 0x0e, 0x12);
		SCREEN_TXT = nvgRGB(0xf2, 0xf3, 0xf7);
		SCREEN_DIM = nvgRGB(0x8a, 0x8d, 0x99);
		SCREEN_OFF = nvgRGB(0x26, 0x28, 0x2f);
		HIGHLIGHT = nvgRGB(0xff, 0x4a, 0x4a);
		SCREEN_INK = nvgRGB(0, 0, 0); // (unused: the module's own colour, see onScreen)
		SCREEN_LINE = nvgRGB(0x1e, 0x20, 0x26);
		PANEL_TXT = nvgRGB(0xd9, 0xdb, 0xe2);
		PANEL_DIM = nvgRGB(0x8a, 0x8d, 0x99);
		DRUMS = nvgRGB(0x7b, 0x6c, 0xff), BASS = nvgRGB(0xb8, 0xf2, 0x3a), MELODY = nvgRGB(0x5f, 0xe0, 0xc8);
		PADS = nvgRGB(0xe0, 0x77, 0x9e), CHOP = nvgRGB(0xff, 0x8c, 0x2a), STAB = nvgRGB(0x3d, 0xc9, 0xff);
	}
	LOOK = l;
}
/** The look everything is drawn in from now on (the module that draws next). */
inline void setLook(Look l) {
	static bool first = true;
	if (l == LOOK && !first)
		return;
	first = false;
	setPalette(l);
}
/** Sets the package's colours once, before anything uses them (static initialisation of every unit that includes this). */
struct InitPalette {
	InitPalette() {
		if (!Cur::CASE.a)
			setPalette(LOOK);
	}
};
static InitPalette initPalette;

/** A module's own colour as it is drawn on its screen: itself on a dark screen, the LCD's ink on the RETRO LCD. */
inline NVGcolor onScreen(NVGcolor c) { return LOOK == RETRO ? SCREEN_INK : c; }
/** A second, warm signal colour on the screen (rolled steps, messages): itself, or the red on the LCD. */
inline NVGcolor onScreenWarm(NVGcolor c) { return LOOK == RETRO ? HIGHLIGHT : c; }
/** One colour per look (for a module's accent: its TECHNO colour and its muted RETRO colour). */
inline NVGcolor pick(NVGcolor techno, NVGcolor retro) { return LOOK == RETRO ? retro : techno; }

/** The colour a light or a mark of the family's TECHNO colours takes in this look (the muted track colour in RETRO). */
inline NVGcolor inLook(NVGcolor c) {
	if (LOOK != RETRO)
		return c;
	int r = (int) std::round(c.r * 255), g = (int) std::round(c.g * 255), b = (int) std::round(c.b * 255);
	auto is = [&](int R, int G, int B) { return r == R && g == G && b == B; };
	if (is(0x7b, 0x6c, 0xff))
		return DRUMS;
	if (is(0xb8, 0xf2, 0x3a))
		return BASS;
	if (is(0x3d, 0xc9, 0xff) || is(0x5f, 0xe0, 0xc8))
		return MELODY;
	if (is(0xe0, 0x77, 0x9e))
		return PADS;
	return c;
}


/** A colour of GENRA CHOP's RETRO drawing as it is drawn right now (dark mode of GENRA CHOP, 14 Dec 2026): itself while the
 *  module draws in its package's look; in the dark look the warm greys, the cream, the LCD and the muted track colours
 *  become GENRA TECHNO's (the table of tools/panels/retro2techno.py, which made the approved TECHNO GRID and FX). Pads stay
 *  light grey (Bastian, 14 Dec 2026). Colours that are already dark-look colours pass unchanged (only warm greys move). */
inline NVGcolor darkOf(NVGcolor c) {
	struct M {
		int f, t;
	};
	static const M TABLE[] = {
	    {0xd8d1bf, 0x17181d}, {0xcbc4b1, 0x17181d}, {0xcdc6b3, 0x212329}, {0xa9a290, 0x34363f}, {0x2a2928, 0x141519},
	    {0xece7da, 0xe6e7ec}, {0xf6f2e8, 0xf2f3f7}, {0xc8312b, 0xff4a4a}, {0xb9b4a6, 0xb4b8c2}, {0xa9b98c, 0x07080a},
	    {0x24301a, 0xe6e7ec}, {0x232a1c, 0xf2f3f7}, {0x3a4a2a, 0x8a8d99}, {0x3e4c2e, 0xd9dbe2}, {0x556048, 0x8a8d99},
	    {0x93a278, 0x26282f}, {0x8c9b72, 0x1e2026}, {0xd6a640, 0xff8c2e}, {0x77736a, 0x8a8d99}, {0x55534f, 0x2c2e36},
	    {0x8f8a7c, 0x8a8d99}, {0x323130, 0x1d1f24}, {0x2e2d2b, 0x0e0f12}, {0x2a2416, 0xffffff}, {0x7a2e22, 0x5a2226},
	    {0x141413, 0x07080a}, {0x2f2e2c, 0x0e0f12}, {0x454341, 0x2a2c33}, {0x403e3b, 0x24262c}, {0x2c2c2a, 0x2c2e36},
	    {0xc9c4b6, 0xc9ccd3}, {0x1e1d1c, 0x9a9da5}, {0x3b3a38, 0x2c2e36}, {0x3b3a37, 0xd9dbe2}, {0x3b3a39, 0x1d1f24},
	    {0x8a8fb8, 0x7b6cff}, {0x9fbf5a, 0xb8f23a}, {0x5fb7b0, 0x5fe0c8}, {0xd58aa6, 0xe0779e}, {0xd9563f, 0xff8c2a},
	    {0x7fa8bf, 0x3dc9ff}, {0xbeb9af, 0x8a8d99}, {0xdcd7cd, 0xd9dbe2}, {0xe8e2d4, 0xe6e7ec}};
	int r = (int) std::round(c.r * 255), g = (int) std::round(c.g * 255), b = (int) std::round(c.b * 255);
	int best = -1, bd = 1 << 30;
	for (int i = 0; i < (int) (sizeof(TABLE) / sizeof(TABLE[0])); i++) {
		int f = TABLE[i].f;
		int dr = r - (f >> 16 & 255), dg = g - (f >> 8 & 255), db = b - (f & 255);
		int d = dr * dr + dg * dg + db * db;
		if (d < bd) {
			bd = d;
			best = i;
		}
	}
	NVGcolor o = c;
	if (bd == 0 || (bd <= 3 * 6 * 6 && r >= b)) {
		int t = TABLE[best].t;
		o = nvgRGB(t >> 16 & 255, t >> 8 & 255, t & 255);
	}
	else if (std::max(r, std::max(g, b)) - std::min(r, std::min(g, b)) < 0x18 && r < 0xc0 && r > b) {
		// another warm grey: darker and cool (0x55 → 0x2c), as LK() of GRID
		float l = (r + g + b) / (3.f * 255.f);
		float d = std::max(0.f, l * 0.62f - 0.005f);
		o = nvgRGBf(d * 0.95f, d, d * 1.18f);
	}
	o.a = c.a;
	return o;
}
/** What draws on screen: the colour in the look of the module being drawn. */
inline NVGcolor toLook(NVGcolor c) { return (HOME == RETRO && LOOK != RETRO) ? darkOf(c) : c; }

} // namespace palette

// Every colour the GENRA code fills or strokes with goes through the look of the module being drawn (dark mode of
// GENRA CHOP). Nothing changes in GENRA TECHNO and the instruments (toLook gives the colour back).
#define nvgFillColor(vg, c) ::nvgFillColor((vg), palette::toLook(c))
#define nvgStrokeColor(vg, c) ::nvgStrokeColor((vg), palette::toLook(c))
