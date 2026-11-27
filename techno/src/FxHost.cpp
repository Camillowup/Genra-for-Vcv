// SPDX-License-Identifier: GPL-3.0-only
// FX in GENRA TECHNO (Umbau 2026): what the shared FX (shared/src/fxx, base GENRA CHOP FX) takes from GENRA TECHNO
// without cables: its clock and reset (GENRA TECHNO makes no sound of its own: the sound comes by cable).
#include "TechnoModule.hpp"
#include "../../shared/src/fxx/FxHost.hpp"

namespace fxh {

const char* const SRC_NAMES[8] = {"IN", "KICK", "SNR", "CH", "OH", "BASS", "LEAD", "ATMO"};
const char* const PANEL = "res/TechnoFx.svg";

int audioKinds() { return 1; }
const char* audioKindName(int) { return "Off (cables only)"; }
uint32_t epoch() { return techno_registry::epoch(); }
bool alive(Module* h) {
	for (GenraTechno* g : techno_registry::all())
		if (g == h)
			return true;
	return false;
}

Module* find(int64_t linkedId) {
	if (linkedId >= 0) {
		Module* x = APP->engine->getModule(linkedId);
		return (x && x->model == modelGenraTechno) ? x : nullptr;
	}
	std::vector<GenraTechno*> all = techno_registry::all();
	return all.empty() ? nullptr : all[0];
}

void audio(Module*, int, float& L, float& R) { L = R = 0.f; }
float clockOut(Module* h) { return h->outputs[GenraTechno::CLK_OUTPUT].getVoltage(); }
float resetOut(Module* h) { return h->outputs[GenraTechno::RST_OUTPUT].getVoltage(); }

void appendHostItems(ui::Menu* sub, int64_t* linkedId) {
	int n = 0;
	for (int64_t id : APP->engine->getModuleIds()) {
		Module* x = APP->engine->getModule(id);
		if (!x || x->model != modelGenraTechno)
			continue;
		n++;
		GenraTechno* g = static_cast<GenraTechno*>(x);
		sub->addChild(createCheckMenuItem(string::f("GENRA TECHNO #%d (%s)", n, tg::styles()[clamp(g->style, 0, tg::numStyles() - 1)].name), "",
		                                  [=]() { return *linkedId == id; }, [=]() { *linkedId = id; }));
	}
}

} // namespace fxh
