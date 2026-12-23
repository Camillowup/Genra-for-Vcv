// SPDX-License-Identifier: GPL-3.0-only
#include "plugin.hpp"
#include "../../shared/src/core/Family.hpp"

Plugin* pluginInstance;

// the knobs of the shared modules: res/knob/*.svg in GENRA CHOP's look (tools/panels/retro.py)
void GenraKnob::load(const char* n) {
	setSvg(Svg::load(asset::plugin(pluginInstance, std::string("res/knob/") + n + ".svg")));
	bg->setSvg(Svg::load(asset::plugin(pluginInstance, std::string("res/knob/") + n + "_bg.svg")));
}

void theoryBoardInit(); // theory/TheoryBoard.cpp

void init(Plugin* p) {
	pluginInstance = p;
	theoryBoardInit(); // 23 Dec 2026: the TheoryBoard in MAP-X
	p->addModel(modelGenraChop);
	p->addModel(modelChopGrid);
	p->addModel(modelChopFx);
	p->addModel(modelChopBreak);
	// the shared modules (Umbau 2026)
	p->addModel(modelSchlag);
	p->addModel(modelGenraMono);
	p->addModel(modelFunke);
	p->addModel(modelSchmelz);
	p->addModel(modelMapX);
	p->addModel(modelBlank);
	p->addModel(modelSchlagDraw);
	p->addModel(modelSplitter);
	p->addModel(modelBeben); // 14 Dec 2026: from GENRA Test
	p->addModel(modelKiste); // 16 Dec 2026: the crate digger, from GENRA Test
	p->addModel(modelMapPush); // 17 Dec 2026: the Ableton Push 2 as master controller
	// (14 Dec 2026: KRATZ, SCHLEIFE and DRUM-X moved to GENRA Extras)
}
