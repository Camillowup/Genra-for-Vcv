// SPDX-License-Identifier: GPL-3.0-only
#include "plugin.hpp"
#include "../../shared/src/core/Family.hpp"

Plugin* pluginInstance;

// the knobs of the shared modules: res/knob/*.svg in GENRA CHOP's look (tools/panels/retro.py), dark: res/dark/knob
void GenraKnob::load(const char* n) {
	setSvg(Svg::load(asset::plugin(pluginInstance, std::string("res/knob/") + n + ".svg")));
	bg->setSvg(Svg::load(asset::plugin(pluginInstance, std::string("res/knob/") + n + "_bg.svg")));
}

void init(Plugin* p) {
	pluginInstance = p;
	p->addModel(modelKratz);
	p->addModel(modelSchleife);
	p->addModel(modelDrumX);
	p->addModel(modelKugel);
}
