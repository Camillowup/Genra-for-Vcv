// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <rack.hpp>

using namespace rack;

extern Plugin* pluginInstance;
extern Model* modelGenraChop;
extern Model* modelChopGrid;
extern Model* modelChopFx;
extern Model* modelChopBreak;
extern Model* modelMapX;
extern Model* modelMapPush; // 17 Dec 2026: the Ableton Push 2 (src/mappush)
extern Model* modelKiste; // 16 Dec 2026: the crate digger (src/kiste), from GENRA Test

// the knobs of the production-center look (res/HHKnob*.svg, from tools/chop_panel.py)
struct HHKnob : app::SvgKnob {
	HHKnob() {
		minAngle = -0.83f * M_PI;
		maxAngle = 0.83f * M_PI;
		setSvg(Svg::load(asset::plugin(pluginInstance, "res/HHKnob.svg")));
	}
};
struct HHKnobSmall : app::SvgKnob {
	HHKnobSmall() {
		minAngle = -0.83f * M_PI;
		maxAngle = 0.83f * M_PI;
		setSvg(Svg::load(asset::plugin(pluginInstance, "res/HHKnobSmall.svg")));
	}
};
struct HHKnobTiny : app::SvgKnob { // 2.11.0: MOTIV's RANGE, OCT, CHOP
	HHKnobTiny() {
		minAngle = -0.83f * M_PI;
		maxAngle = 0.83f * M_PI;
		setSvg(Svg::load(asset::plugin(pluginInstance, "res/HHKnobTiny.svg")));
	}
};
