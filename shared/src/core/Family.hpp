// SPDX-License-Identifier: GPL-3.0-only
// What every plugin of the GENRA family gives the shared modules (Umbau 2026): the plugin instance, the knobs and the
// models of the shared modules. Each plugin (GENRA CHOP, GENRA TECHNO, GENRA Instruments …) defines pluginInstance and
// GenraKnob::load in its own plugin.cpp; the knob pictures come from its own res/knob/*.svg, so each package keeps its
// look with the same code. The shared modules include this, never a plugin's plugin.hpp.
#pragma once
#include <rack.hpp>
#include "Palette.hpp"

using namespace rack;

// the plugin's own knobs (res/knob/*.svg; sizes as Rack's round knobs)
struct GenraKnob : RoundKnob {
	void load(const char* n);
};
struct GLargeKnob : GenraKnob {
	GLargeKnob() { load("large"); }
};
struct GKnob : GenraKnob {
	GKnob() { load("medium"); }
};
struct GSmallKnob : GenraKnob {
	GSmallKnob() { load("small"); }
};
struct GTrimpot : GenraKnob {
	GTrimpot() { load("trim"); }
};

extern Plugin* pluginInstance;
// the shared modules (each defined in its own .cpp)
extern Model* modelDrumX; // (GENRA Extras since 14 Dec 2026)
extern Model* modelGenraMono;
extern Model* modelSchmelz;
extern Model* modelFunke;
extern Model* modelSchlag;
extern Model* modelMapX;
extern Model* modelBlank; // the blank panel (GENRA CHOP and GENRA TECHNO, 1 Dec 2026)
extern Model* modelSchlagDraw; // SCHLAG DRAW, the expander right of SCHLAG (2 Dec 2026)
extern Model* modelSplitter; // SPLITTER, the fractal drums (GENRA CHOP and GENRA TECHNO, 8 Dec 2026)
extern Model* modelBeben; // BEBEN, the bass synth (from GENRA Test into GENRA CHOP and GENRA TECHNO, 14 Dec 2026)
#include "Look.hpp" // the dark mode of GENRA CHOP (14 Dec 2026): genraModel<>
