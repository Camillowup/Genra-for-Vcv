// SPDX-License-Identifier: GPL-3.0-only
// SCHLAG DRAW (2 Dec 2026): an expander right of SCHLAG, without cables. A grid of 8 rows (SCHLAG's tracks) × 16 steps,
// up to 4 bars, to draw hits of one's own that SCHLAG plays with GENRA's pattern: per row ADD (as well) or ONLY (instead
// of GENRA), M mutes the drawn row. GENRA's hits show in grey; a click switches one off, GRAB takes them into the
// drawing. Per hit: VEL, CHANCE, TUNE, DECAY, REPEAT (the selected hit, or the new ones); SWING as GENRA's.
// The module (this header) is what SCHLAG talks to from its audio thread; the panel is SchlagDraw.cpp.
// Sketch: Project-2501/entwuerfe/schlag-draw/schlag_draw_chop.png.
#pragma once
#include "../core/Family.hpp"
#include <atomic>
#include <cstring>

extern Model* modelSchlagDraw;

namespace schlagdraw {

static const int DT = 8;  // rows: SCHLAG's tracks, in GENRA's order
static const int DS = 64; // steps: 4 bars of 16ths

/** A step of a row: a drawn hit, a GENRA hit switched off, or GENRA's hit with values of its own. */
struct Cell {
	uint8_t on = 0;     // a drawn hit
	uint8_t genOff = 0; // GENRA's hit here is switched off
	uint8_t own = 0;    // GENRA's hit here plays with the values below
	uint8_t rep = 1;    // hits in the step (1..4)
	float vel = 0.85f, chance = 1.f, tune = 0.f, decay = 1.f; // decay: × SCHLAG's DECAY (0.1 .. 2)
	bool empty() const { return !on && !genOff && !own; }
};

struct Grid {
	Cell c[DT][DS];
	uint8_t only[DT] = {}; // ONLY: the row instead of GENRA
	uint8_t mute[DT] = {}; // M: the drawn hits of the row are silent
};

struct SchlagDraw : Module {
	enum ParamId { VEL_PARAM, CHANCE_PARAM, SWING_PARAM, TUNE_PARAM, DECAY_PARAM, REP_PARAM, PARAMS_LEN };
	enum InputId { CLEAR_INPUT, BAR_INPUT, VEL_INPUT, INPUTS_LEN };
	enum OutputId { TRIG_OUTPUT, VELO_OUTPUT, OUTPUTS_LEN };
	enum LightId { LIGHTS_LEN };

	Grid g;
	int lenBars = 4;            // 1, 2 or 4
	std::atomic<int> page{0};   // the bar on the screen
	bool follow = true;         // the screen goes with the bar playing
	bool showGenra = true;      // GENRA's hits in grey
	// GENRA's hits as SCHLAG heard them (for the grey steps and GRAB)
	int64_t seenAt[DT][DS];
	float seenVel[DT][DS];
	std::atomic<int64_t> absNow{0}; // GENRA's steps counted
	std::atomic<int> playIdx{-1};   // the step playing (in the drawing), -1: stopped
	std::atomic<bool> linked{false};
	float swingEst = 0.f;           // GENRA's swing: how late its odd 16ths come (steps)
	// the drawn hits fired (SCHLAG -> the outputs)
	std::atomic<uint32_t> fired{0};
	float firedVel[DT] = {};
	dsp::PulseGenerator pulse[DT];
	float outVel[DT] = {};
	dsp::SchmittTrigger clearTrig, barTrig;

	SchlagDraw() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		configParam(VEL_PARAM, 0.05f, 1.f, 0.85f, "VEL (the hit selected, or new hits)", "%", 0.f, 100.f);
		configParam(CHANCE_PARAM, 0.f, 1.f, 1.f, "CHANCE (how likely it plays)", "%", 0.f, 100.f);
		configParam(SWING_PARAM, 0.f, 1.f, 0.5f, "SWING of the drawn hits (middle: as GENRA, left straight, right more)", "%",
		            0.f, 200.f);
		configParam(TUNE_PARAM, -12.f, 12.f, 0.f, "TUNE", " semitones");
		paramQuantities[TUNE_PARAM]->snapEnabled = true;
		configParam(DECAY_PARAM, 0.1f, 2.f, 1.f, "DECAY (× SCHLAG's decay)", "%", 0.f, 100.f);
		configParam(REP_PARAM, 1.f, 4.f, 1.f, "REPEAT (hits in the step)");
		paramQuantities[REP_PARAM]->snapEnabled = true;
		configInput(CLEAR_INPUT, "CLEAR (the whole drawing)");
		configInput(BAR_INPUT, "BAR (the next bar on the screen)");
		configInput(VEL_INPUT, "VEL (0..10 V: the level of the drawn hits)");
		configOutput(TRIG_OUTPUT, "Drawn hits: triggers (poly 8)");
		configOutput(VELO_OUTPUT, "Drawn hits: velocity (poly 8, 0..10 V)");
		forgetSeen();
	}

	int len() const { return 16 * lenBars; }
	void forgetSeen() {
		for (int t = 0; t < DT; t++)
			for (int s = 0; s < DS; s++)
				seenAt[t][s] = -1000000, seenVel[t][s] = 0.f;
	}
	/** GENRA's hit was heard in the last passes (the grey steps). */
	bool seen(int t, int i) const { return absNow.load(std::memory_order_relaxed) - seenAt[t][i] < 96; }

	// ---- SCHLAG's audio thread
	struct Rule {
		bool mute = false;
		const Cell* ov = nullptr;
	};
	/** A hit of GENRA on track t at SCHLAG's step: remembered, and whether it plays (and with what). */
	Rule genraHit(int t, int step, float vel, float frac) {
		int i = step % len();
		seenAt[t][i] = absNow.load(std::memory_order_relaxed);
		seenVel[t][i] = vel;
		if (step % 2 == 1 && frac >= 0.f && frac < 0.5f) // GENRA's swing, from the odd 16ths
			swingEst += 0.15f * (frac - swingEst);
		Rule r;
		const Cell& c = g.c[t][i];
		if (g.only[t] || c.genOff)
			r.mute = true;
		else if (c.own)
			r.ov = &c;
		return r;
	}
	/** SCHLAG's step changed (a new 16th). */
	void stepTo(int step) {
		absNow.fetch_add(1, std::memory_order_relaxed);
		int i = step % len();
		playIdx.store(i, std::memory_order_relaxed);
		if (follow)
			page.store(i / 16, std::memory_order_relaxed);
	}
	void stopped() { playIdx.store(-1, std::memory_order_relaxed); }
	/** The drawn hit of row t at the step playing (nullptr: none, or the row is muted). */
	const Cell* drawnAt(int t) const {
		int i = playIdx.load(std::memory_order_relaxed);
		if (i < 0 || g.mute[t])
			return nullptr;
		const Cell& c = g.c[t][i];
		return c.on ? &c : nullptr;
	}
	/** How late a drawn hit on an odd 16th comes, in steps (SWING: 0 straight, 0.5 as GENRA, 1 twice as much). */
	float swingSteps() { return std::min(0.45f, std::max(0.f, swingEst) * 2.f * params[SWING_PARAM].getValue()); }
	float velScale() {
		return inputs[VEL_INPUT].isConnected() ? clamp(inputs[VEL_INPUT].getVoltage() / 10.f, 0.f, 1.f) : 1.f;
	}
	void markFired(int t, float v) {
		firedVel[t] = v;
		fired.fetch_or(1u << t, std::memory_order_relaxed);
	}

	// ---- edits (UI thread; CLEAR from the jack)
	void clearAll() {
		g = Grid();
	}
	/** A pad of a controller (MAP-X, Launchpad Custom 4; 5 Dec 2026), UI thread: a drawn hit goes, GENRA's hit
	 *  switched off comes back, GENRA's hit is switched off, an empty step gets a hit with the knobs' values. */
	void tap(int t, int s) {
		if (t < 0 || t >= DT || s < 0 || s >= DS)
			return;
		Cell& c = g.c[t][s];
		if (c.on)
			c.on = 0;
		else if (c.genOff)
			c.genOff = 0;
		else if (!g.only[t] && seen(t, s))
			c.genOff = 1, c.own = 0;
		else {
			c.vel = params[VEL_PARAM].getValue();
			c.chance = params[CHANCE_PARAM].getValue();
			c.tune = params[TUNE_PARAM].getValue();
			c.decay = params[DECAY_PARAM].getValue();
			c.rep = (uint8_t) clamp((int) std::round(params[REP_PARAM].getValue()), 1, 4);
			c.on = 1;
		}
	}
	/** What a pad shows for step s of row t: 0 nothing, 1 GENRA's hit, 2 GENRA's hit switched off, 3 a drawn hit,
	 *  4 a drawn hit of a muted row. */
	int look(int t, int s) const {
		if (t < 0 || t >= DT || s < 0 || s >= DS)
			return 0;
		const Cell& c = g.c[t][s];
		if (c.on)
			return g.mute[t] ? 4 : 3;
		if (g.only[t] || !seen(t, s))
			return 0;
		return c.genOff ? 2 : 1;
	}

	void process(const ProcessArgs& args) override {
		Module* l = leftExpander.module;
		linked.store(l && l->model && l->model->slug == "Schlag", std::memory_order_relaxed);
		if (!linked.load(std::memory_order_relaxed))
			stopped();
		if (clearTrig.process(inputs[CLEAR_INPUT].getVoltage(), 0.1f, 1.f))
			clearAll(); // (the jack: no undo)
		if (barTrig.process(inputs[BAR_INPUT].getVoltage(), 0.1f, 1.f)) {
			follow = false;
			page.store((page.load() + 1) % lenBars);
		}
		uint32_t f = fired.exchange(0, std::memory_order_relaxed);
		for (int t = 0; t < DT; t++)
			if (f & (1u << t)) {
				pulse[t].trigger(1e-3f);
				outVel[t] = firedVel[t];
			}
		outputs[TRIG_OUTPUT].setChannels(DT);
		outputs[VELO_OUTPUT].setChannels(DT);
		for (int t = 0; t < DT; t++) {
			outputs[TRIG_OUTPUT].setVoltage(pulse[t].process(args.sampleTime) ? 10.f : 0.f, t);
			outputs[VELO_OUTPUT].setVoltage(10.f * outVel[t], t);
		}
	}

	// ---- the patch
	json_t* dataToJson() override {
		json_t* r = json_object();
		json_object_set_new(r, "len", json_integer(lenBars));
		json_object_set_new(r, "page", json_integer(page.load()));
		json_object_set_new(r, "follow", json_boolean(follow));
		json_object_set_new(r, "showGenra", json_boolean(showGenra));
		json_t* rows = json_array();
		for (int t = 0; t < DT; t++) {
			json_t* row = json_object();
			json_object_set_new(row, "only", json_boolean(g.only[t]));
			json_object_set_new(row, "mute", json_boolean(g.mute[t]));
			json_t* cells = json_array();
			for (int s = 0; s < DS; s++) {
				const Cell& c = g.c[t][s];
				if (c.empty())
					continue;
				json_t* j = json_object();
				json_object_set_new(j, "s", json_integer(s));
				json_object_set_new(j, "on", json_integer(c.on));
				json_object_set_new(j, "off", json_integer(c.genOff));
				json_object_set_new(j, "own", json_integer(c.own));
				json_object_set_new(j, "rep", json_integer(c.rep));
				json_object_set_new(j, "vel", json_real(c.vel));
				json_object_set_new(j, "chance", json_real(c.chance));
				json_object_set_new(j, "tune", json_real(c.tune));
				json_object_set_new(j, "decay", json_real(c.decay));
				json_array_append_new(cells, j);
			}
			json_object_set_new(row, "cells", cells);
			json_array_append_new(rows, row);
		}
		json_object_set_new(r, "rows", rows);
		return r;
	}
	void dataFromJson(json_t* r) override {
		g = Grid();
		if (json_t* j = json_object_get(r, "len")) {
			int n = (int) json_integer_value(j);
			lenBars = n >= 4 ? 4 : n >= 2 ? 2 : 1;
		}
		if (json_t* j = json_object_get(r, "page"))
			page.store(clamp((int) json_integer_value(j), 0, lenBars - 1));
		if (json_t* j = json_object_get(r, "follow"))
			follow = json_boolean_value(j);
		if (json_t* j = json_object_get(r, "showGenra"))
			showGenra = json_boolean_value(j);
		json_t* rows = json_object_get(r, "rows");
		for (int t = 0; t < DT && rows && t < (int) json_array_size(rows); t++) {
			json_t* row = json_array_get(rows, t);
			g.only[t] = json_boolean_value(json_object_get(row, "only"));
			g.mute[t] = json_boolean_value(json_object_get(row, "mute"));
			json_t* cells = json_object_get(row, "cells");
			for (size_t k = 0; cells && k < json_array_size(cells); k++) {
				json_t* j = json_array_get(cells, k);
				int s = (int) json_integer_value(json_object_get(j, "s"));
				if (s < 0 || s >= DS)
					continue;
				Cell& c = g.c[t][s];
				c.on = (uint8_t) json_integer_value(json_object_get(j, "on"));
				c.genOff = (uint8_t) json_integer_value(json_object_get(j, "off"));
				c.own = (uint8_t) json_integer_value(json_object_get(j, "own"));
				c.rep = (uint8_t) clamp((int) json_integer_value(json_object_get(j, "rep")), 1, 4);
				c.vel = clamp((float) json_number_value(json_object_get(j, "vel")), 0.05f, 1.f);
				c.chance = clamp((float) json_number_value(json_object_get(j, "chance")), 0.f, 1.f);
				c.tune = clamp((float) json_number_value(json_object_get(j, "tune")), -12.f, 12.f);
				c.decay = clamp((float) json_number_value(json_object_get(j, "decay")), 0.1f, 2.f);
			}
		}
	}
	void onReset() override {
		g = Grid();
		lenBars = 4;
		page.store(0);
		follow = showGenra = true;
	}
};

} // namespace schlagdraw
