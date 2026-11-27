// SPDX-License-Identifier: GPL-3.0-only
// FX in GENRA CHOP (Umbau 2026): what the shared FX (shared/src/fxx) takes from GENRA CHOP without cables.
#include "GenraChopModule.hpp"
#include "../../shared/src/fxx/FxHost.hpp"

namespace fxh {

const char* const SRC_NAMES[8] = {"IN", "KICK", "SNR", "CH", "OH", "BASS", "MEL", "PADS"};
const char* const PANEL = "res/ChopFx.svg";

static const char* const AS[3] = {"Off (cables only)", "CHOP L/R", "CHOP + BREAK (GENRA CHOP BREAK)"};
int audioKinds() { return 3; }
const char* audioKindName(int i) { return AS[clamp(i, 0, 2)]; }
uint32_t epoch() { return ChopRegistry::get().epoch.load(); }
bool alive(Module* h) { return ChopRegistry::get().alive(static_cast<GenraChop*>(h)); }

Module* find(int64_t linkedId) {
	if (linkedId >= 0) {
		Module* x = APP->engine->getModule(linkedId);
		return (x && x->model == modelGenraChop) ? x : nullptr;
	}
	ChopRegistry& reg = ChopRegistry::get();
	std::lock_guard<std::mutex> lk(reg.m);
	return reg.all.empty() ? nullptr : reg.all[0];
}

void audio(Module* m, int kind, float& L, float& R) {
	GenraChop* h = static_cast<GenraChop*>(m);
	L = h->outputs[GenraChop::CHOP_L_OUTPUT].getVoltage();
	R = h->outputs[GenraChop::CHOP_R_OUTPUT].getVoltage();
	if (kind == 2) {
		L += h->outputs[GenraChop::BRK_L_OUTPUT].getVoltage();
		R += h->outputs[GenraChop::BRK_R_OUTPUT].getVoltage();
	}
}
float clockOut(Module* h) { return h->outputs[GenraChop::CLK_OUTPUT].getVoltage(); }
float resetOut(Module* h) { return h->outputs[GenraChop::RST_OUTPUT].getVoltage(); }

void appendHostItems(ui::Menu* sub, int64_t* linkedId) {
	int n = 0;
	for (int64_t id : APP->engine->getModuleIds()) {
		Module* x = APP->engine->getModule(id);
		if (!x || x->model != modelGenraChop)
			continue;
		n++;
		GenraChop* c = static_cast<GenraChop*>(x);
		sub->addChild(createCheckMenuItem(string::f("GENRA CHOP #%d (%s)", n, c->style().name), "",
		                                  [=]() { return *linkedId == id; }, [=]() { *linkedId = id; }));
	}
}

} // namespace fxh
