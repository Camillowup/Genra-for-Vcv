// SPDX-License-Identifier: GPL-3.0-only
#include "plugin.hpp"

Plugin* pluginInstance;

void GenraKnob::load(const char* n) {
	setSvg(Svg::load(asset::plugin(pluginInstance, std::string("res/knob/") + n + ".svg")));
	bg->setSvg(Svg::load(asset::plugin(pluginInstance, std::string("res/knob/") + n + "_bg.svg")));
}

void init(Plugin* p) {
	pluginInstance = p;
	p->addModel(modelGenraTechno);
	p->addModel(modelTechnoGrid);
	p->addModel(modelTechnoFx);
	p->addModel(modelTechnoMod);
	p->addModel(modelTechnoKugel);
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
}
