// SPDX-License-Identifier: GPL-3.0-only
// SPLITTER – fractal drums for GENRA CHOP and GENRA TECHNO (8 Dec 2026), after the idea of the app Fractal Bits.
// Eight voices in GENRA's order, no samples: every sound is computed from a Julia set (SplitterDsp.hpp). A click on the
// big fractal grows a new set (the LOCKed voices stay), a click on a voice's fractal a new sound for that voice. ROLE
// keeps every voice in its role (a kick stays a kick), FREE lets anything out. Four knobs per voice with a function
// each (dropdowns, as SCHLAG). Presets (factory + user), SAVE WAV writes the set as eight WAV files into a folder.
// The hits come from GENRA CHOP / TECHNO (Follow: DRUMS, CLOCK, RESET without cables), the TRIG jacks or V/OCT + GATE.
// Panel: tools/panels/splitter_panel.py (+ retro.py, techno.py). Approved sketches: Project-2501/entwuerfe/splitter/.
#include "../core/Family.hpp"
#include "../Follow.hpp"
#include "../core/GmDrums.hpp"
#include "../OutLimit.hpp"
#include "../ui/GenraUI.hpp"
#include "../ui/PresetBank.hpp"
#include "SplitterDsp.hpp"
#include "SplitterLayout.hpp"
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <osdialog.h>
#include <thread>

namespace splitter {

namespace L = slayout;
namespace gui = genra_ui;

static const int NROW = 4;
static const char* const VOICE_NAMES[NV] = {"KICK", "SNARE", "CLAP", "RIM", "C.HAT", "O.HAT", "TOM", "PERC"};
static const NVGcolor& ACCENT = palette::DRUMS;
// the lit buttons: TECHNO's orange, GENRA CHOP's mustard (as its SAMPLE key)
#define KEY (palette::pick(nvgRGB(0xff, 0x8a, 0x2a), nvgRGB(0xd6, 0xa3, 0x3a))) // (by the look being drawn)
#define KEY_TXT (palette::pick(nvgRGB(0x14, 0x15, 0x19), nvgRGB(0x3b, 0x3a, 0x38)))
// a locked voice: violet in TECHNO, GENRA CHOP's red
#define LOCKED (palette::pick(nvgRGB(0x7b, 0x6c, 0xff), palette::HIGHLIGHT))

// ------------------------------------------------------------------------------------------------ the knob functions
enum Fn { F_LEVEL, F_TUNE, F_DECAY, F_SNAP, F_NOISE, F_MORPH, F_CUTOFF, F_DRIVE, F_BITS, F_CRUSH, F_PAN, F_SPREAD, F_CHANCE, NUM_FN };
struct FnInfo {
	const char* name;
	const char* hint;
	float def;
};
static const FnInfo FN[NUM_FN] = {
    {"LEVEL", "volume", 0.8f},
    {"TUNE", "±12 semitones", 0.5f},
    {"DECAY", "shorter · longer", 0.5f},
    {"SNAP", "the click", 0.5f},
    {"NOISE", "noise and metal", 0.5f},
    {"MORPH", "walks the fractal: a variant", 0.f},
    {"CUTOFF", "low pass · off · high pass", 0.5f},
    {"DRIVE", "overdrive", 0.f},
    {"BITS", "bit depth", 0.f},
    {"CRUSH", "sample rate", 0.f},
    {"PAN", "L · C · R", 0.5f},
    {"SPREAD", "stereo width", 0.f},
    {"CHANCE", "how often a hit plays", 1.f},
};
// the knobs a new SPLITTER shows (per voice, in GENRA's order)
static const int DEFAULT_FN[NV][NROW] = {
    {F_LEVEL, F_TUNE, F_DECAY, F_DRIVE}, {F_LEVEL, F_TUNE, F_SNAP, F_NOISE}, {F_LEVEL, F_DECAY, F_SPREAD, F_CUTOFF},
    {F_LEVEL, F_TUNE, F_BITS, F_PAN},     {F_LEVEL, F_DECAY, F_PAN, F_CUTOFF}, {F_LEVEL, F_DECAY, F_CUTOFF, F_PAN},
    {F_LEVEL, F_TUNE, F_DECAY, F_DRIVE}, {F_LEVEL, F_MORPH, F_DECAY, F_CHANCE}};

static std::string fnText(int fn, float v) {
	switch (fn) {
		case F_TUNE: return string::f("%+.1f ST", (v - 0.5f) * 24.f);
		case F_DECAY: return string::f("× %.2f", std::pow(4.f, (v - 0.5f) * 2.f));
		case F_PAN: return v < 0.49f ? string::f("L %d", (int) std::round((0.5f - v) * 200.f)) : v > 0.51f ? string::f("R %d", (int) std::round((v - 0.5f) * 200.f)) : "C";
		case F_CUTOFF: return v < 0.49f ? string::f("LP %d %%", (int) std::round((0.5f - v) * 200.f)) : v > 0.51f ? string::f("HP %d %%", (int) std::round((v - 0.5f) * 200.f)) : "OFF";
		default: return string::f("%d %%", (int) std::round(v * 100.f));
	}
}

// ------------------------------------------------------------------------------------------------ settings
static std::string& wavDir() {
	static std::string d;
	return d;
}
static std::string settingsPath() { return asset::user("Genra/splitter.json"); }
static void loadSettings() {
	static bool done = false;
	if (done)
		return;
	done = true;
	json_t* j = json_load_file(settingsPath().c_str(), 0, nullptr);
	if (!j)
		return;
	if (json_t* d = json_object_get(j, "wavFolder"))
		wavDir() = json_string_value(d) ? json_string_value(d) : "";
	json_decref(j);
}
static void saveSettings() {
	system::createDirectories(asset::user("Genra"));
	json_t* j = json_object();
	json_object_set_new(j, "wavFolder", json_string(wavDir().c_str()));
	json_dump_file(j, settingsPath().c_str(), JSON_INDENT(2));
	json_decref(j);
}
static bool chooseWavDir() {
	loadSettings();
	char* p = osdialog_file(OSDIALOG_OPEN_DIR, wavDir().empty() ? nullptr : wavDir().c_str(), nullptr, nullptr);
	if (!p)
		return false;
	wavDir() = p;
	std::free(p);
	saveSettings();
	return true;
}

// ------------------------------------------------------------------------------------------------ factory presets
struct Factory {
	const char* style;
	const char* name;
	uint32_t set;
	int mode;     // 0 ROLE, 1 FREE
	const char* tweaks; // per voice and row: "v r fn value; …" (fn by index), applied over the defaults
};
#include "SplitterPresets.hpp"

// ------------------------------------------------------------------------------------------------ the module
struct Splitter : Module, follow::Host {
	enum ParamId {
		ENUMS(SEED_PARAM, NV),
		SET_PARAM,
		ENUMS(LOCK_PARAM, NV),
		ENUMS(K_PARAM, NV * NROW),
		ENUMS(FN_PARAM, NV * NROW),
		MODE_PARAM,
		LEVEL_PARAM,
		ACCENT_PARAM,
		SWING_PARAM,
		UNDO_PARAM,
		SAVE_PARAM,
		PARAMS_LEN,
		PRESETSEL_PARAM = PARAMS_LEN // the preset select for MIDI-MAP (after everything a preset holds)
	};
	enum InputId {
		ENUMS(TRIG_INPUT, NV),
		DRUMS_INPUT, VOCT_INPUT, GATE_INPUT, VEL_INPUT, ACC_INPUT, CLOCK_INPUT, RESET_INPUT, NEW_INPUT,
		ENUMS(CV_INPUT, NROW),
		INPUTS_LEN
	};
	enum OutputId { ENUMS(OUT_OUTPUT, NV), L_OUTPUT, R_OUTPUT, POLY_OUTPUT, OUTPUTS_LEN };
	enum LightId { LIGHTS_LEN };

	genra_presets::Bank bank;

	// ---- the recipes: built by a worker thread (a recipe takes a moment), handed to the audio thread through a slot
	struct Slot {
		Recipe r;
		std::atomic<int> full{0};
		uint32_t seed = 0;
		float morph = -1.f;
		int mode = -1;
	};
	Slot slot[NV];
	std::atomic<uint32_t> want{0}; // voices whose recipe the audio thread wants rebuilt
	std::thread worker;
	std::mutex mx;
	std::condition_variable cv;
	std::atomic<bool> quit{false};
	// what the worker builds next (written by the audio thread before it sets the bit in want)
	std::atomic<uint32_t> reqSeed[NV];
	std::atomic<float> reqMorph[NV];
	std::atomic<int> reqMode[NV];

	// ---- audio thread
	Recipe rec[NV];
	uint32_t recSeed[NV];
	float recMorph[NV];
	int recMode[NV];
	struct Track {
		Voice v, tail;
		float delay = -1.f; // swing: samples until the delayed hit
		float dVel = 0.f;
		bool dAcc = false;
		float buf[2048] = {}; // spread: the delayed copy for the right side
		int wp = 0;
		float meter = 0.f;
	} tr[NV];
	dsp::SchmittTrigger trigIn[NV], drumIn[NV], clockTrig, resetTrig, newTrig;
	bool gateWas[16] = {};
	int clkStep = 0;
	float clkPeriod = 0.f, sinceClk = 1e9f;
	uint32_t rng = 0x2545f491u;
	int ctl = 0;
	float sr = 48000.f;
	float mods[NV][NUM_FN]; // the functions' values in use (knob + CV), per voice
	std::atomic<int> newReq{0}; // the NEW jack: the UI rolls a new set
	std::atomic<float> meterOut[NV];
	std::atomic<int> pushVel[NV]; // MAP-PUSH (17 Dec 2026): a pad hit (velocity 1..127; 0: none)

	// ---- UI thread
	struct Undo {
		float seeds[NV + 1];
	};
	std::vector<Undo> undoStack;
	std::string message;
	double messageAt = -10.0;

	Splitter() {
		config(PARAMS_LEN + 1, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		loadSettings();
		srcName = "SPLITTER";
		audioL = L_OUTPUT;
		audioR = R_OUTPUT;
		fol.bind(DRUMS_INPUT, follow::DRUMS);
		fol.bind(CLOCK_INPUT, follow::CLOCK);
		fol.bind(RESET_INPUT, follow::RESET);
		fol.drumsOnly = true;
		fol.track = follow::T_DRUMS; // a new SPLITTER plays the main module's drums right away (a cable always wins)
		for (int v = 0; v < NV; v++) {
			std::string n = VOICE_NAMES[v];
			configParam(SEED_PARAM + v, 0.f, (float) SEED_MAX, (float) voiceSeed(1u, v), n + " sound (its fractal's number)");
			paramQuantities[SEED_PARAM + v]->snapEnabled = true;
			configSwitch(LOCK_PARAM + v, 0.f, 1.f, 0.f, n + " LOCK: stays when a new set grows", {"Off", "On"});
			for (int r = 0; r < NROW; r++) {
				int k = v * NROW + r;
				std::vector<std::string> names;
				for (int f = 0; f < NUM_FN; f++)
					names.push_back(FN[f].name);
				configSwitch(FN_PARAM + k, 0.f, NUM_FN - 1, DEFAULT_FN[v][r], n + string::f(" knob %d function", r + 1), names);
				configParam<KnobQuantity>(K_PARAM + k, 0.f, 1.f, FN[DEFAULT_FN[v][r]].def, "");
			}
			configInput(TRIG_INPUT + v, n + " trigger (velocity: the trigger's height, 10 V full)");
			configOutput(OUT_OUTPUT + v, n + " alone (with its level, without pan)");
			for (int f = 0; f < NUM_FN; f++)
				mods[v][f] = FN[f].def;
			recSeed[v] = 0, recMorph[v] = -1.f, recMode[v] = -1;
			reqSeed[v] = 0, reqMorph[v] = 0.f, reqMode[v] = 0;
			meterOut[v] = 0.f;
			pushVel[v] = 0;
		}
		configParam(SET_PARAM, 0.f, (float) SEED_MAX, 1.f, "Set (the big fractal's number)");
		paramQuantities[SET_PARAM]->snapEnabled = true;
		configSwitch(MODE_PARAM, 0.f, 1.f, 0.f, "Mode", {"ROLE: every voice keeps its role", "FREE: anything goes"});
		configParam(LEVEL_PARAM, 0.f, 1.f, 0.8f, "Level", " %", 0.f, 100.f);
		configParam(ACCENT_PARAM, 0.f, 1.f, 0.5f, "Accent (how much louder an accented hit is)", " %", 0.f, 100.f);
		configParam(SWING_PARAM, 0.f, 1.f, 0.f, "Swing (delays the hits on the off 16ths; needs CLOCK)", " %", 0.f, 50.f);
		configButton(UNDO_PARAM, "UNDO: the last new set / sound");
		configButton(SAVE_PARAM, "SAVE WAV: the set as eight WAV files (right-click: the folder)");
		configInput(DRUMS_INPUT, "Drums (polyphonic, GENRA's order: kick, snare, clap, rim, closed hat, open hat, tom, perc; height = velocity)");
		configInput(VOCT_INPUT, "V/Oct (General MIDI drum notes: C2 kick, D2 snare, F#2 closed hat …; outside: C kick, C# snare … from C of each octave)");
		configInput(GATE_INPUT, "Gate (polyphonic, with V/Oct)");
		configInput(VEL_INPUT, "Velocity for V/Oct + Gate (0..10 V)");
		configInput(ACC_INPUT, "Accent (high: the hit is louder by ACCENT)");
		configInput(CLOCK_INPUT, "Clock (16ths: for SWING)");
		configInput(RESET_INPUT, "Reset (back to step 1)");
		configInput(NEW_INPUT, "NEW trigger: a new set (the locked voices stay)");
		for (int r = 0; r < NROW; r++)
			configInput(CV_INPUT + r, string::f("CV for the knobs in row %d (polyphonic: channel n = voice n; mono: every voice; ±5 V = ± half the range)", r + 1));
		configOutput(L_OUTPUT, "Left");
		configOutput(R_OUTPUT, "Right");
		configOutput(POLY_OUTPUT, "The eight voices (polyphonic, GENRA's order; as the OUT jacks)");
		for (int i = 0; i < PARAMS_LEN; i++)
			paramQuantities[i]->randomizeEnabled = false;
		genra_presel::config(this, PRESETSEL_PARAM);
		genra_presets::Factory f;
		f.count = NUM_FACTORY;
		f.style = [](int i) { return FACTORY[i].style; };
		f.name = [](int i) { return FACTORY[i].name; };
		f.info = [](int i) { return FACTORY[i].mode ? "FREE" : "ROLE"; };
		f.values = [](int i, float* v) { factoryValues(i, v); };
		bank.sel = PRESETSEL_PARAM;
		bank.init(this, f, asset::user("Genra/SplitterPresets"));
		// the first recipes right away (not by the worker): a new SPLITTER sounds at once
		for (int v = 0; v < NV; v++) {
			uint32_t s = voiceSeed(1u, v);
			rec[v] = build(s, 0.f, v, false);
			recSeed[v] = s, recMorph[v] = 0.f, recMode[v] = 0;
			reqSeed[v] = s, reqMorph[v] = 0.f, reqMode[v] = 0;
		}
		worker = std::thread([this]() { work(); });
	}

	~Splitter() {
		quit = true;
		cv.notify_all();
		if (worker.joinable())
			worker.join();
	}

	static void factoryValues(int i, float* v) {
		const Factory& p = FACTORY[i];
		v[SET_PARAM] = (float) (p.set & SEED_MAX);
		for (int k = 0; k < NV; k++)
			v[SEED_PARAM + k] = (float) voiceSeed(p.set, k);
		v[MODE_PARAM] = (float) p.mode;
		// tweaks: "voice row fn value;…"
		const char* s = p.tweaks;
		while (s && *s) {
			int vv, rr, ff;
			float val;
			int used = 0;
			if (std::sscanf(s, " %d %d %d %f%n", &vv, &rr, &ff, &val, &used) != 4)
				break;
			if (vv >= 0 && vv < NV && rr >= 0 && rr < NROW && ff >= 0 && ff < NUM_FN) {
				v[FN_PARAM + vv * NROW + rr] = (float) ff;
				v[K_PARAM + vv * NROW + rr] = val;
			}
			s += used;
			while (*s == ';' || *s == ' ')
				s++;
		}
	}

	/** The knob's value as the function shows it. */
	struct KnobQuantity : ParamQuantity {
		int fn() {
			Splitter* m = dynamic_cast<Splitter*>(module);
			int k = paramId - K_PARAM;
			return m ? clamp((int) std::round(m->params[FN_PARAM + k].getValue()), 0, NUM_FN - 1) : 0;
		}
		std::string getLabel() override {
			int k = paramId - K_PARAM;
			return std::string(VOICE_NAMES[k / NROW]) + " " + FN[fn()].name;
		}
		std::string getDisplayValueString() override { return fnText(fn(), getValue()); }
		std::string getUnit() override { return ""; }
	};

	void onRemove(const RemoveEvent& e) override { follow::gone(this); }
	void onPortChange(const PortChangeEvent& e) override { fol.portChange(e); }
	void onSampleRateChange(const SampleRateChangeEvent& e) override { sr = e.sampleRate; }
	void onAdd(const AddEvent& e) override { sr = APP->engine->getSampleRate(); }
	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		bank.reset();
		undoStack.clear();
	}

	uint32_t seedOf(int v) { return (uint32_t) clamp((int) std::lround(params[SEED_PARAM + v].getValue()), 0, (int) SEED_MAX); }
	int fnOf(int v, int r) { return clamp((int) std::round(params[FN_PARAM + v * NROW + r].getValue()), 0, NUM_FN - 1); }
	/** The MORPH of voice v as set on the panel (0 when no knob shows it). */
	float morphOf(int v) {
		for (int r = 0; r < NROW; r++)
			if (fnOf(v, r) == F_MORPH)
				return params[K_PARAM + v * NROW + r].getValue();
		return 0.f;
	}
	bool freeMode() { return params[MODE_PARAM].getValue() > 0.5f; }
	bool locked(int v) { return params[LOCK_PARAM + v].getValue() > 0.5f; }

	// ============================================================================================ the worker
	void work() {
		while (!quit) {
			uint32_t w = want.exchange(0);
			if (!w) {
				std::unique_lock<std::mutex> lk(mx);
				cv.wait_for(lk, std::chrono::milliseconds(40));
				continue;
			}
			for (int v = 0; v < NV && !quit; v++) {
				if (!(w & (1u << v)))
					continue;
				uint32_t s = reqSeed[v].load();
				float mo = reqMorph[v].load();
				int md = reqMode[v].load();
				Recipe r = build(s, mo, v, md != 0);
				// wait until the audio thread has taken the last one (it takes one per control tick)
				for (int k = 0; k < 200 && slot[v].full.load() && !quit; k++)
					std::this_thread::sleep_for(std::chrono::milliseconds(1));
				if (slot[v].full.load()) { // not taken (the engine is paused): try again later
					want.fetch_or(1u << v);
					continue;
				}
				slot[v].r = r;
				slot[v].seed = s, slot[v].morph = mo, slot[v].mode = md;
				slot[v].full = 1;
			}
		}
	}

	// ============================================================================================ audio thread
	void controlTick() {
		// the knobs' functions and values (+ CV)
		for (int v = 0; v < NV; v++) {
			for (int f = 0; f < NUM_FN; f++)
				mods[v][f] = FN[f].def;
			for (int r = 0; r < NROW; r++) {
				float x = params[K_PARAM + v * NROW + r].getValue();
				Input& in = inputs[CV_INPUT + r];
				if (in.isConnected())
					x += 0.1f * (in.getChannels() > 1 ? in.getPolyVoltage(v) : in.getVoltage());
				mods[v][fnOf(v, r)] = clamp(x, 0.f, 1.f);
			}
		}
		// recipes: take what the worker built, ask for what changed
		int mode = freeMode() ? 1 : 0;
		uint32_t ask = 0;
		for (int v = 0; v < NV; v++) {
			if (slot[v].full.load()) {
				rec[v] = slot[v].r;
				recSeed[v] = slot[v].seed, recMorph[v] = slot[v].morph, recMode[v] = slot[v].mode;
				slot[v].full = 0;
			}
			uint32_t s = seedOf(v);
			float mo = std::round(mods[v][F_MORPH] * 200.f) / 200.f; // (a recipe per 0.5 % of MORPH, not per sample)
			if (s != recSeed[v] || mo != recMorph[v] || mode != recMode[v]) {
				if (reqSeed[v].load() != s || reqMorph[v].load() != mo || reqMode[v].load() != mode) { // (asked once)
					reqSeed[v] = s, reqMorph[v] = mo, reqMode[v] = mode;
					ask |= 1u << v;
				}
			}
		}
		if (ask) {
			want.fetch_or(ask);
			cv.notify_one();
		}
		for (int v = 0; v < NV; v++)
			meterOut[v] = tr[v].meter;
	}

	Mods modsOf(int v) {
		Mods m;
		const float* x = mods[v];
		m.tune = (x[F_TUNE] - 0.5f) * 24.f;
		m.decay = std::pow(4.f, (x[F_DECAY] - 0.5f) * 2.f);
		m.snap = x[F_SNAP] * 2.f;
		m.noise = x[F_NOISE] * 2.f;
		m.cutoff = x[F_CUTOFF];
		m.drive = x[F_DRIVE];
		m.bits = x[F_BITS];
		m.crush = x[F_CRUSH];
		return m;
	}

	float rnd01() {
		rng ^= rng << 13, rng ^= rng >> 17, rng ^= rng << 5;
		return (rng >> 8) * (1.f / 16777216.f);
	}

	void hit(int v, float vel, bool acc) {
		if (rnd01() > mods[v][F_CHANCE] + 1e-4f)
			return;
		Track& k = tr[v];
		float sw = params[SWING_PARAM].getValue();
		// swing: a hit on an off 16th (by the clock) waits
		if (sw > 0.001f && clkPeriod > 0.f && sinceClk < clkPeriod * 0.5f && (clkStep & 1) && k.delay < 0.f) {
			k.delay = sw * 0.5f * clkPeriod;
			k.dVel = vel, k.dAcc = acc;
			return;
		}
		start(v, vel, acc);
	}
	void start(int v, float vel, bool acc) {
		Track& k = tr[v];
		if (acc)
			vel *= 1.f + params[ACCENT_PARAM].getValue();
		if (k.v.active) {
			k.tail = k.v;
			k.tail.release(3.f);
		}
		k.v.start(rec[v], modsOf(v), vel, sr);
		if (v == CHAT) { // the closed hat cuts the open one
			tr[OHAT].v.release(20.f);
			tr[OHAT].tail.release(20.f);
		}
	}

	void processHits(const ProcessArgs& args) {
		float vel[NV] = {};
		bool any = false;
		for (int v = 0; v < NV; v++) {
			float g = inputs[TRIG_INPUT + v].getVoltage();
			if (trigIn[v].process(g, 0.05f, 0.1f))
				vel[v] = std::max(vel[v], clamp(g / 10.f, 0.01f, 1.f)), any = true;
			int pv = pushVel[v].load(std::memory_order_relaxed) ? pushVel[v].exchange(0) : 0;
			if (pv > 0)
				vel[v] = std::max(vel[v], clamp(pv / 127.f, 0.01f, 1.f)), any = true;
		}
		if (inputs[DRUMS_INPUT].isConnected()) {
			int ch = std::min(NV, inputs[DRUMS_INPUT].getChannels());
			for (int c = 0; c < ch; c++) {
				float g = inputs[DRUMS_INPUT].getPolyVoltage(c);
				if (drumIn[c].process(g, 0.05f, 0.1f))
					vel[c] = std::max(vel[c], clamp(g / 10.f, 0.01f, 1.f)), any = true;
			}
		}
		if (inputs[GATE_INPUT].isConnected()) {
			int n = std::max(1, inputs[GATE_INPUT].getChannels());
			for (int c = 0; c < 16; c++) {
				bool on = false;
				if (c < n) {
					float g = inputs[GATE_INPUT].getPolyVoltage(c);
					on = gateWas[c] ? g > 0.5f : g >= 1.f;
				}
				if (on && !gateWas[c]) {
					int note = clamp((int) std::round(inputs[VOCT_INPUT].getPolyVoltage(c) * 12.f) + 60, 0, 127);
					int v = clamp(gmdrums::voiceOf(note), 0, NV - 1);
					float vv = inputs[VEL_INPUT].isConnected() ? clamp(inputs[VEL_INPUT].getPolyVoltage(c) / 10.f, 0.01f, 1.f) : 1.f;
					vel[v] = std::max(vel[v], vv), any = true;
				}
				gateWas[c] = on;
			}
		}
		if (!any)
			return;
		bool acc = inputs[ACC_INPUT].getVoltage() >= 1.f;
		static const int ORDER[NV] = {CHAT, KICK, SNARE, CLAP, RIM, OHAT, TOM, PERC};
		for (int v : ORDER)
			if (vel[v] > 0.f)
				hit(v, vel[v], acc);
	}

	void process(const ProcessArgs& args) override {
		fol.process(this, args.frame);
		sr = args.sampleRate;
		if (--ctl <= 0) {
			ctl = 32;
			controlTick();
			if (newTrig.process(inputs[NEW_INPUT].getVoltage(), 0.1f, 1.f))
				newReq++;
		}
		// the clock (for SWING)
		sinceClk += 1.f;
		if (resetTrig.process(inputs[RESET_INPUT].getVoltage(), 0.1f, 1.f))
			clkStep = 0, sinceClk = 1e9f;
		if (clockTrig.process(inputs[CLOCK_INPUT].getVoltage(), 0.1f, 1.f)) {
			if (sinceClk < sr * 2.f)
				clkPeriod = sinceClk;
			sinceClk = 0.f;
			clkStep++;
		}
		if (!inputs[CLOCK_INPUT].isConnected())
			clkPeriod = 0.f;
		processHits(args);

		float lv = params[LEVEL_PARAM].getValue() / 0.8f;
		float master = lv * lv;
		float L = 0.f, R = 0.f;
		int polyN = outputs[POLY_OUTPUT].isConnected() ? NV : 0;
		for (int v = 0; v < NV; v++) {
			Track& k = tr[v];
			if (k.delay >= 0.f && (k.delay -= 1.f) < 0.f)
				start(v, k.dVel, k.dAcc);
			float x = k.v.next() + k.tail.next();
			float lvl = mods[v][F_LEVEL] / 0.8f;
			float y = x * lvl * lvl * 5.f; // ±5 V at full scale
			outputs[OUT_OUTPUT + v].setVoltage(genra_out::limit(y));
			if (polyN)
				outputs[POLY_OUTPUT].setVoltage(genra_out::limit(y), v);
			k.meter = std::max(std::fabs(y) * 0.2f, k.meter * 0.9995f);
			// pan (equal power) and spread (the right side a little later)
			float pan = mods[v][F_PAN];
			float pl = std::cos(pan * 0.5f * PI), pr = std::sin(pan * 0.5f * PI);
			float spread = mods[v][F_SPREAD];
			float rr = y;
			if (spread > 0.001f) {
				k.buf[k.wp] = y;
				int d = clamp((int) (spread * 0.012f * sr), 1, 2047);
				rr = 0.5f * (y + k.buf[(k.wp - d + 2048) & 2047]);
				k.wp = (k.wp + 1) & 2047;
			}
			L += y * pl * 1.41421f, R += rr * pr * 1.41421f;
		}
		outputs[POLY_OUTPUT].setChannels(polyN ? NV : 1);
		outputs[L_OUTPUT].setVoltage(genra_out::limit(L * master));
		outputs[R_OUTPUT].setVoltage(genra_out::limit(R * master));
	}

	// ============================================================================================ UI thread
	void pushUndo() {
		Undo u;
		for (int v = 0; v < NV; v++)
			u.seeds[v] = params[SEED_PARAM + v].getValue();
		u.seeds[NV] = params[SET_PARAM].getValue();
		undoStack.push_back(u);
		if (undoStack.size() > 64)
			undoStack.erase(undoStack.begin());
	}
	/** A history step for Ctrl+Z (the module's JSON before and after). */
	void pushHistory(json_t* oldJ, const char* name) {
		history::ModuleChange* h = new history::ModuleChange;
		h->name = name;
		h->moduleId = id;
		h->oldModuleJ = oldJ;
		h->newModuleJ = toJson();
		APP->history->push(h);
	}
	/** A new set: every voice that is not locked gets the sound of the new set. */
	void newSet() {
		json_t* oldJ = toJson();
		pushUndo();
		uint32_t set = (random::u32() % SEED_MAX) + 1u;
		params[SET_PARAM].setValue((float) set);
		int n = 0;
		for (int v = 0; v < NV; v++)
			if (!locked(v))
				params[SEED_PARAM + v].setValue((float) voiceSeed(set, v)), n++;
		pushHistory(oldJ, "SPLITTER new set");
		say(n < NV ? string::f("NEW SET · %d LOCKED", NV - n) : "NEW SET");
	}
	/** A new sound for one voice. */
	bool newVoice(int v) {
		if (locked(v)) {
			say(string::f("%s IS LOCKED", VOICE_NAMES[v]));
			return false;
		}
		json_t* oldJ = toJson();
		pushUndo();
		params[SEED_PARAM + v].setValue((float) ((random::u32() % SEED_MAX) + 1u));
		pushHistory(oldJ, string::f("SPLITTER new %s", VOICE_NAMES[v]).c_str());
		say(string::f("NEW %s", VOICE_NAMES[v]));
		return true;
	}
	void undo() {
		if (undoStack.empty()) {
			say("NOTHING TO UNDO");
			return;
		}
		json_t* oldJ = toJson();
		Undo u = undoStack.back();
		undoStack.pop_back();
		for (int v = 0; v < NV; v++)
			params[SEED_PARAM + v].setValue(u.seeds[v]);
		params[SET_PARAM].setValue(u.seeds[NV]);
		pushHistory(oldJ, "SPLITTER undo");
		say("UNDO");
	}
	void say(const std::string& s) {
		message = s;
		messageAt = system::getTime();
	}

	/** The current knobs of voice v as the WAV gets them (no CV). */
	Mods panelMods(int v, float& morph) {
		float x[NUM_FN];
		for (int f = 0; f < NUM_FN; f++)
			x[f] = FN[f].def;
		for (int r = 0; r < NROW; r++)
			x[fnOf(v, r)] = params[K_PARAM + v * NROW + r].getValue();
		Mods m;
		m.tune = (x[F_TUNE] - 0.5f) * 24.f;
		m.decay = std::pow(4.f, (x[F_DECAY] - 0.5f) * 2.f);
		m.snap = x[F_SNAP] * 2.f;
		m.noise = x[F_NOISE] * 2.f;
		m.cutoff = x[F_CUTOFF];
		m.drive = x[F_DRIVE];
		m.bits = x[F_BITS];
		m.crush = x[F_CRUSH];
		morph = x[F_MORPH];
		return m;
	}
	bool writeVoice(int v, const std::string& path) {
		float morph = 0.f;
		Mods m = panelMods(v, morph);
		Recipe r = build(seedOf(v), morph, v, freeMode());
		std::vector<float> x;
		int rate = (int) std::lround(APP->engine->getSampleRate());
		render(r, m, (float) rate, x);
		return writeWav(path.c_str(), x, rate);
	}
	static std::string clean(std::string s) {
		for (char& c : s)
			if (!std::isalnum((unsigned char) c) && c != ' ' && c != '-' && c != '_' && c != '.')
				c = ' ';
		return string::trim(s);
	}
	std::string setName() {
		if (bank.preset >= 0 && !bank.edited())
			return clean(bank.nameOf(bank.preset));
		return string::f("SET %04d", (int) std::lround(params[SET_PARAM].getValue()) % 10000);
	}
	/** SAVE WAV: a folder of its own for the set, eight WAV files in it. */
	void saveSet() {
		loadSettings();
		if (wavDir().empty() || !system::isDirectory(wavDir())) {
			if (!chooseWavDir())
				return;
		}
		std::string base = system::join(wavDir(), "SPLITTER " + setName());
		std::string dir = base;
		for (int k = 2; system::exists(dir) && k < 1000; k++)
			dir = base + string::f(" %d", k);
		system::createDirectories(dir);
		int ok = 0;
		for (int v = 0; v < NV; v++) {
			std::string n = VOICE_NAMES[v];
			if (n == "C.HAT")
				n = "CHAT";
			if (n == "O.HAT")
				n = "OHAT";
			if (writeVoice(v, system::join(dir, string::f("%02d %s.wav", v + 1, n.c_str()))))
				ok++;
		}
		say(ok == NV ? "SAVED › " + system::getFilename(dir) : "SAVE FAILED");
	}
	/** One voice as one WAV file, into the WAV folder. */
	void saveVoice(int v) {
		loadSettings();
		if (wavDir().empty() || !system::isDirectory(wavDir())) {
			if (!chooseWavDir())
				return;
		}
		std::string n = VOICE_NAMES[v];
		n.erase(std::remove(n.begin(), n.end(), '.'), n.end());
		std::string base = system::join(wavDir(), "SPLITTER " + n + " " + string::f("%07u", seedOf(v)));
		std::string path = base + ".wav";
		for (int k = 2; system::exists(path) && k < 1000; k++)
			path = base + string::f(" %d.wav", k);
		say(writeVoice(v, path) ? "SAVED › " + system::getFilename(path) : "SAVE FAILED");
	}

	json_t* dataToJson() override {
		json_t* j = json_object();
		fol.toJson(j);
		bank.toJson(j);
		return j;
	}
	void dataFromJson(json_t* j) override {
		fol.fromJson(j);
		bank.selCode++;
		bank.fromJson(j);
	}
};

// ------------------------------------------------------------------------------------------------ the pictures
/** Colour of an escape value (0 outside .. 1 inside), in the package's look. */
static NVGcolor fractalColor(float e, bool lockedVoice) {
	if (palette::LOOK == palette::RETRO) {
		// on GENRA CHOP's LCD: the screen's green to its ink; a locked voice in red at the heart
		float t = std::pow(e, 0.55f);
		NVGcolor c = nvgLerpRGBA(palette::SCREEN, palette::SCREEN_INK, std::min(1.f, t * 1.15f));
		if (lockedVoice && e >= 1.f)
			c = palette::HIGHLIGHT;
		return c;
	}
	static const NVGcolor A = nvgRGB(0x0c, 0x0d, 0x12), B = nvgRGB(0x2a, 0x21, 0x60), C = nvgRGB(0x7b, 0x6c, 0xff),
	                      D = nvgRGB(0xbd, 0xf6, 0xff);
	float t = std::pow(e, 0.5f);
	NVGcolor c = t < 0.45f ? nvgLerpRGBA(A, B, t / 0.45f) : t < 0.8f ? nvgLerpRGBA(B, C, (t - 0.45f) / 0.35f)
	                                                                    : nvgLerpRGBA(C, D, (t - 0.8f) / 0.2f);
	if (lockedVoice && e >= 1.f)
		c = nvgRGB(0xff, 0x8a, 0x2a);
	return c;
}

/** A fractal picture as an image (rebuilt when its seed changes). */
struct Picture {
	int image = -1;
	NVGcontext* owner = nullptr;
	int w = 0, h = 0;
	std::vector<uint8_t> rgba;
	uint32_t key = 0xffffffffu;
	float keyMorph = -1.f;
	bool keyLock = false;
	int keyLook = -1;
	~Picture() {
		if (image >= 0 && owner && APP && APP->window && APP->window->vg == owner)
			nvgDeleteImage(owner, image);
	}
	void draw(NVGcontext* vg, uint32_t seed, float morph, bool lockedVoice, int pw, int ph, float zoom, float bw, float bh) {
		if (image >= 0 && owner != vg)
			image = -1;
		// 2.37: the look too (light / dark switch at run time; the small pictures stayed green in the dark look)
		int lookNow = (int) palette::LOOK;
		bool dirty = seed != key || morph != keyMorph || lockedVoice != keyLock || pw != w || ph != h || image < 0 || lookNow != keyLook;
		if (dirty) {
			float cr, ci;
			juliaC(seed, morph, cr, ci);
			std::vector<float> v;
			picture(cr, ci, pw, ph, zoom, v, 60);
			bool sizeChanged = pw != w || ph != h;
			w = pw, h = ph;
			rgba.resize((size_t) w * h * 4);
			for (int i = 0; i < w * h; i++) {
				NVGcolor c = fractalColor(v[i], lockedVoice);
				rgba[i * 4 + 0] = (uint8_t) (c.r * 255), rgba[i * 4 + 1] = (uint8_t) (c.g * 255);
				rgba[i * 4 + 2] = (uint8_t) (c.b * 255), rgba[i * 4 + 3] = 255;
			}
			if (image >= 0 && sizeChanged) {
				nvgDeleteImage(vg, image);
				image = -1;
			}
			if (image < 0) {
				image = nvgCreateImageRGBA(vg, w, h, 0, rgba.data());
				owner = vg;
			} else
				nvgUpdateImage(vg, image, rgba.data());
			key = seed, keyMorph = morph, keyLock = lockedVoice, keyLook = lookNow;
		}
		if (image < 0)
			return;
		NVGpaint paint = nvgImagePattern(vg, 0, 0, bw, bh, 0.f, image, 1.f);
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0, 0, bw, bh, 2.f);
		nvgFillPaint(vg, paint);
		nvgFill(vg);
	}
};

static NVGcolor screenText() { return palette::SCREEN_TXT; }

/** The big fractal: the set's picture; a click grows a new set. */
struct Display : OpaqueWidget {
	Splitter* module = nullptr;
	Picture pic;
	double flashAt = -10.0;
	void onButton(const ButtonEvent& e) override {
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT && module) {
			module->newSet();
			flashAt = system::getTime();
			e.consume(this);
			return;
		}
		OpaqueWidget::onButton(e);
	}
	void draw(const DrawArgs& args) override {}
	void label(NVGcontext* vg, float x, float y, float w, float h) {
		nvgBeginPath(vg);
		nvgRoundedRect(vg, x, y, w, h, 2.f);
		NVGcolor c = palette::LOOK == palette::RETRO ? palette::SCREEN : nvgRGB(0x07, 0x08, 0x0a);
		c.a = 0.88f;
		nvgFillColor(vg, c);
		nvgFill(vg);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1) {
			NVGcontext* vg = args.vg;
			float in = palette::LOOK == palette::RETRO ? mm2px(1.1f) : mm2px(0.9f);
			nvgSave(vg);
			nvgTranslate(vg, in, in);
			float bw = box.size.x - 2 * in, bh = box.size.y - 2 * in;
			uint32_t set = module ? (uint32_t) std::lround(module->params[Splitter::SET_PARAM].getValue()) : 417u;
			int pw = (int) std::round(bw / 2.5f), ph = (int) std::round(bh / 2.5f);
			pic.draw(vg, set * 7u + 3u, 0.f, false, pw, ph, 0.82f, bw, bh);
			double now = system::getTime();
			if (now - flashAt < 0.25) { // the click: a short flash
				nvgBeginPath(vg);
				nvgRoundedRect(vg, 0, 0, bw, bh, 2.f);
				nvgFillColor(vg, nvgRGBAf(1.f, 1.f, 1.f, 0.25f * (float) (1.0 - (now - flashAt) / 0.25)));
				nvgFill(vg);
			}
			auto font = gui::boldFont();
			NVGcolor tc = screenText();
			int nl = 0;
			bool free = false;
			if (module) {
				for (int v = 0; v < NV; v++)
					nl += module->locked(v) ? 1 : 0;
				free = module->freeMode();
			}
			label(vg, mm2px(1.6f), mm2px(1.4f), mm2px(40.f), mm2px(8.6f));
			gui::text(vg, font, mm2px(3.f), mm2px(5.6f), string::f("SET %04d", (int) (set % 10000)), 10.f, tc, NVG_ALIGN_LEFT, 1.2f);
			gui::text(vg, font, mm2px(3.f), mm2px(8.6f),
			          string::f("MODE: %s  ·  %d LOCKED", free ? "FREE" : "ROLE", nl), 6.4f, tc, NVG_ALIGN_LEFT, 0.8f);
			std::string hint = "CLICK FRACTAL › NEW SET";
			if (module && now - module->messageAt < 3.0)
				hint = module->message;
			float tw = mm2px(1.2f) + hint.size() * mm2px(1.32f);
			label(vg, bw - tw - mm2px(1.6f), bh - mm2px(6.0f), tw, mm2px(4.6f));
			gui::text(vg, font, bw - tw / 2 - mm2px(1.6f), bh - mm2px(2.7f), hint, 6.4f, tc, NVG_ALIGN_CENTER, 0.8f);
			nvgRestore(vg);
		}
		OpaqueWidget::drawLayer(args, layer);
	}
};

/** A voice's fractal: a click, a new sound; right-click: lock, save as WAV. */
struct Thumb : OpaqueWidget {
	Splitter* module = nullptr;
	int voice = 0;
	Picture pic;
	double flashAt = -10.0;
	void onButton(const ButtonEvent& e) override {
		if (e.action == GLFW_PRESS && module) {
			Splitter* m = module;
			int v = voice;
			if (e.button == GLFW_MOUSE_BUTTON_LEFT) {
				if (m->newVoice(v))
					flashAt = system::getTime();
				e.consume(this);
				return;
			}
			if (e.button == GLFW_MOUSE_BUTTON_RIGHT) {
				Menu* menu = createMenu();
				menu->addChild(createMenuLabel(string::f("%s · sound %u", VOICE_NAMES[v], m->seedOf(v))));
				menu->addChild(createMenuItem("New sound", "click", [=]() { m->newVoice(v); }));
				menu->addChild(createCheckMenuItem("Lock", "", [=]() { return m->locked(v); },
				                                   [=]() { m->params[Splitter::LOCK_PARAM + v].setValue(m->locked(v) ? 0.f : 1.f); }));
				menu->addChild(createMenuItem("Save this sound as WAV", "", [=]() { m->saveVoice(v); }));
				e.consume(this);
				return;
			}
		}
		OpaqueWidget::onButton(e);
	}
	void draw(const DrawArgs& args) override {}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1) {
			uint32_t s = module ? module->seedOf(voice) : voiceSeed(1u, voice);
			bool lk = module && module->locked(voice);
			float mo = module ? std::round(module->morphOf(voice) * 100.f) / 100.f : 0.f;
			pic.draw(args.vg, s, mo, lk, 44, 44, 1.05f, box.size.x, box.size.y);
			double now = system::getTime();
			float hit = module ? clamp(module->meterOut[voice].load() * 0.6f, 0.f, 1.f) : 0.f;
			NVGcolor fr = lk ? LOCKED : ACCENT;
			if (hit > 0.02f || now - flashAt < 0.3) { // the frame lights up when the voice plays
				fr.a = std::max(hit, (float) (1.0 - (now - flashAt) / 0.3));
				nvgBeginPath(args.vg);
				nvgRoundedRect(args.vg, 0.5f, 0.5f, box.size.x - 1.f, box.size.y - 1.f, 2.f);
				nvgStrokeColor(args.vg, fr);
				nvgStrokeWidth(args.vg, 1.4f);
				nvgStroke(args.vg);
			}
		}
		OpaqueWidget::drawLayer(args, layer);
	}
};

/** A lit key with its text (LOCK, the mode, SAVE WAV). */
static void drawKey(NVGcontext* vg, Vec size, const std::string& s, bool lit, NVGcolor litCol, NVGcolor litTxt, float fs) {
	nvgBeginPath(vg);
	nvgRoundedRect(vg, 0, 0, size.x, size.y, 2.4f);
	nvgFillColor(vg, lit ? litCol : nvgRGB(0x0c, 0x0d, 0x10));
	nvgFill(vg);
	auto font = gui::boldFont();
	gui::text(vg, font, size.x / 2, size.y / 2 + fs * 0.36f, s, fs, lit ? litTxt : gui::TXT, NVG_ALIGN_CENTER, 0.9f);
}

struct LockKey : app::ParamWidget {
	void onButton(const ButtonEvent& e) override {
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) {
			if (engine::ParamQuantity* pq = getParamQuantity())
				pq->setValue(pq->getValue() > 0.5f ? 0.f : 1.f);
			ParamWidget::onButton(e); // (MIDI-MAP learns it)
			e.consume(this);
			return;
		}
		ParamWidget::onButton(e);
	}
	void draw(const DrawArgs& args) override {}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1) {
			bool on = module && module->params[paramId].getValue() > 0.5f;
			drawKey(args.vg, box.size, on ? "● LOCK" : "LOCK", on, LOCKED, palette::pick(gui::WHITE, nvgRGB(0xf2, 0xee, 0xe3)), 6.6f);
		}
		ParamWidget::drawLayer(args, layer);
	}
};

/** ROLE / FREE: shows the mode, a click switches. */
struct ModeKey : app::ParamWidget {
	void onButton(const ButtonEvent& e) override {
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) {
			if (engine::ParamQuantity* pq = getParamQuantity())
				pq->setValue(pq->getValue() > 0.5f ? 0.f : 1.f);
			ParamWidget::onButton(e);
			e.consume(this);
			return;
		}
		ParamWidget::onButton(e);
	}
	void draw(const DrawArgs& args) override {}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1) {
			bool free = module && module->params[paramId].getValue() > 0.5f;
			drawKey(args.vg, box.size, free ? "FREE" : "ROLE", true, KEY, KEY_TXT, 8.4f);
		}
		ParamWidget::drawLayer(args, layer);
	}
};

/** SAVE WAV: a momentary key (MIDI-MAP too); the widget saves on the press. */
struct SaveKey : app::ParamWidget {
	bool down = false;
	void onButton(const ButtonEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT) {
			engine::ParamQuantity* pq = getParamQuantity();
			if (e.action == GLFW_PRESS && pq)
				pq->setValue(1.f), down = true;
			if (e.action == GLFW_RELEASE && pq)
				pq->setValue(0.f), down = false;
			ParamWidget::onButton(e);
			e.consume(this);
			return;
		}
		ParamWidget::onButton(e);
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (down)
			if (engine::ParamQuantity* pq = getParamQuantity())
				pq->setValue(0.f), down = false;
		ParamWidget::onDragEnd(e);
	}
	void draw(const DrawArgs& args) override {}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1) {
			bool pressed = module && module->params[paramId].getValue() > 0.5f;
			NVGcolor c = KEY;
			if (pressed)
				c = nvgLerpRGBA(c, nvgRGB(255, 255, 255), 0.3f);
			drawKey(args.vg, box.size, "SAVE WAV", true, c, KEY_TXT, 8.0f);
		}
		ParamWidget::drawLayer(args, layer);
	}
};

/** The function dropdown of a knob (as SCHLAG's). */
struct FnField : app::ParamWidget {
	int voice = 0, row = 0;
	float lastV = -1.f;
	double movedAt = -10.0;
	int fnNow() {
		engine::ParamQuantity* pq = getParamQuantity();
		return pq ? clamp((int) std::round(pq->getValue()), 0, NUM_FN - 1) : 0;
	}
	void set(int fn) {
		Splitter* m = dynamic_cast<Splitter*>(module);
		if (!m)
			return;
		int old = fnNow();
		if (fn == old)
			return;
		history::ComplexAction* ca = new history::ComplexAction;
		ca->name = "change knob function";
		auto change = [&](int id, float to) {
			history::ParamChange* h = new history::ParamChange;
			h->moduleId = m->id;
			h->paramId = id;
			h->oldValue = m->params[id].getValue();
			h->newValue = to;
			m->params[id].setValue(to);
			ca->push(h);
		};
		int me = voice * NROW + row;
		float myVal = m->params[Splitter::K_PARAM + me].getValue();
		// the function is on another knob of the voice: the two swap (with their values)
		bool swapped = false;
		for (int r = 0; r < NROW; r++) {
			int k = voice * NROW + r;
			if (r != row && m->fnOf(voice, r) == fn) {
				float other = m->params[Splitter::K_PARAM + k].getValue();
				change(Splitter::FN_PARAM + k, (float) old);
				change(Splitter::K_PARAM + k, myVal);
				change(Splitter::FN_PARAM + me, (float) fn);
				change(Splitter::K_PARAM + me, other);
				swapped = true;
				break;
			}
		}
		if (!swapped) {
			change(Splitter::FN_PARAM + me, (float) fn);
			change(Splitter::K_PARAM + me, FN[fn].def);
		}
		APP->history->push(ca);
	}
	void onButton(const ButtonEvent& e) override {
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT && module) {
			Menu* menu = createMenu();
			menu->addChild(createMenuLabel(string::f("%s · KNOB %d", VOICE_NAMES[voice], row + 1)));
			for (int f = 0; f < NUM_FN; f++)
				menu->addChild(createCheckMenuItem(FN[f].name, FN[f].hint, [=]() { return fnNow() == f; }, [=]() { set(f); }));
			e.consume(this);
			return;
		}
		ParamWidget::onButton(e);
	}
	void onHoverScroll(const HoverScrollEvent& e) override { // the mouse wheel steps through the functions
		if (module && e.scrollDelta.y != 0.f) {
			set((fnNow() + (e.scrollDelta.y < 0.f ? 1 : NUM_FN - 1)) % NUM_FN);
			e.consume(this);
			return;
		}
		ParamWidget::onHoverScroll(e);
	}
	void draw(const DrawArgs& args) override {}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1 && module) {
			int fn = fnNow();
			float v = module->params[Splitter::K_PARAM + voice * NROW + row].getValue();
			double now = system::getTime();
			if (lastV >= 0.f && v != lastV)
				movedAt = now;
			lastV = v;
			bool showVal = now - movedAt < 1.2;
			std::string s = showVal ? fnText(fn, v) : std::string(FN[fn].name);
			auto font = gui::boldFont();
			nvgSave(args.vg);
			nvgScissor(args.vg, 0, 0, box.size.x - mm2px(3.f), box.size.y);
			gui::text(args.vg, font, mm2px(1.f), box.size.y / 2 + 2.3f, s, showVal ? 6.2f : 6.0f, showVal ? KEY : gui::TXT,
			          NVG_ALIGN_LEFT, 0.2f);
			nvgRestore(args.vg);
		}
		ParamWidget::drawLayer(args, layer);
	}
};

/** MIX: the voices, their level as they play, LOCK marks. */
struct Voices : TransparentWidget {
	Splitter* module = nullptr;
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1) {
			NVGcontext* vg = args.vg;
			float in = mm2px(0.7f);
			nvgBeginPath(vg);
			nvgRoundedRect(vg, in, in, box.size.x - 2 * in, box.size.y - 2 * in, 2.f);
			nvgFillColor(vg, palette::SCREEN);
			nvgFill(vg);
			auto font = gui::boldFont();
			NVGcolor tc = palette::SCREEN_TXT, ink = palette::onScreen(ACCENT), off = palette::SCREEN_OFF;
			gui::text(vg, font, box.size.x / 2, mm2px(4.0f), "VOICES", 6.2f, tc, NVG_ALIGN_CENTER, 1.f);
			float row = (box.size.y - mm2px(6.5f)) / NV;
			for (int v = 0; v < NV; v++) {
				float y = mm2px(6.0f) + v * row;
				gui::text(vg, font, mm2px(1.8f), y + row * 0.42f, VOICE_NAMES[v], 5.6f, tc, NVG_ALIGN_LEFT, 0.4f);
				if (module && module->locked(v))
					gui::text(vg, font, box.size.x - mm2px(1.8f), y + row * 0.42f, "L", 5.8f, palette::onScreenWarm(LOCKED),
					          NVG_ALIGN_RIGHT, 0.f);
				float bw = box.size.x - mm2px(3.6f);
				nvgBeginPath(vg);
				nvgRect(vg, mm2px(1.8f), y + row * 0.55f, bw, row * 0.22f);
				nvgFillColor(vg, off);
				nvgFill(vg);
				float lv = module ? clamp(module->meterOut[v].load(), 0.f, 1.f) : 0.3f + 0.08f * v;
				if (lv > 0.003f) {
					nvgBeginPath(vg);
					nvgRect(vg, mm2px(1.8f), y + row * 0.55f, bw * lv, row * 0.22f);
					nvgFillColor(vg, ink);
					nvgFill(vg);
				}
			}
		}
		TransparentWidget::drawLayer(args, layer);
	}
};

struct SplitterWidget : ModuleWidget {
	dsp::BooleanTrigger undoT, saveT;
	int newSeen = 0;

	SplitterWidget(Splitter* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/Splitter.svg")));
		using M = Splitter;
		auto P = [](const float* p) { return mm2px(Vec(p[0], p[1])); };
		auto R = [](const float* f) { return std::make_pair(mm2px(Vec(f[0], f[1])), mm2px(Vec(f[2], f[3]))); };
		follow::addStrip(this, module, {P(L::IN_DRUMS), P(L::CLOCK), P(L::RESET)});
		addChild(createWidget<ScrewBlack>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewBlack>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewBlack>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewBlack>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		Display* d = new Display;
		d->module = module;
		d->box.pos = mm2px(Vec(L::DISPLAY[0], L::DISPLAY[1]));
		d->box.size = mm2px(Vec(L::DISPLAY[2], L::DISPLAY[3]));
		addChild(d);

		genra_presets::PresetField* pf = createWidget<genra_presets::PresetField>(R(L::PRESETF).first);
		pf->box.size = R(L::PRESETF).second;
		pf->bank = module ? &module->bank : nullptr;
		pf->module = module;
		pf->paramId = M::PRESETSEL_PARAM;
		pf->accent = KEY;
		pf->sample = FACTORY[0].name;
		addChild(pf);

		SaveKey* sk = createParam<SaveKey>(R(L::SAVEB).first, module, M::SAVE_PARAM);
		sk->box.size = R(L::SAVEB).second;
		addParam(sk);

		addParam(createParamCentered<GSmallKnob>(P(L::MLVL), module, M::LEVEL_PARAM));
		addParam(createParamCentered<GSmallKnob>(P(L::ACCENT), module, M::ACCENT_PARAM));
		addParam(createParamCentered<GSmallKnob>(P(L::SWING), module, M::SWING_PARAM));
		addParam(createParamCentered<VCVBezel>(P(L::UNDO), module, M::UNDO_PARAM));

		for (int v = 0; v < NV; v++) {
			Thumb* th = new Thumb;
			th->module = module, th->voice = v;
			th->box.pos = R(L::THUMB_T[v]).first, th->box.size = R(L::THUMB_T[v]).second;
			addChild(th);
			LockKey* lk = createParam<LockKey>(R(L::LOCK_T[v]).first, module, M::LOCK_PARAM + v);
			lk->box.size = R(L::LOCK_T[v]).second;
			addParam(lk);
			for (int r = 0; r < NROW; r++) {
				const float* f = L::FN_T[v][r];
				FnField* ff = createParam<FnField>(mm2px(Vec(f[0], f[1])), module, M::FN_PARAM + v * NROW + r);
				ff->box.size = mm2px(Vec(f[2], f[3]));
				ff->voice = v, ff->row = r;
				addParam(ff);
				addParam(createParamCentered<GSmallKnob>(P(L::K_T[v][r]), module, M::K_PARAM + v * NROW + r));
			}
			addInput(createInputCentered<PJ301MPort>(P(L::TRIG_T[v]), module, M::TRIG_INPUT + v));
			addOutput(createOutputCentered<PJ301MPort>(P(L::OUT_T[v]), module, M::OUT_OUTPUT + v));
		}
		ModeKey* mk = createParam<ModeKey>(R(L::MODEB).first, module, M::MODE_PARAM);
		mk->box.size = R(L::MODEB).second;
		addParam(mk);
		Voices* vs = new Voices;
		vs->module = module;
		vs->box.pos = R(L::VOICES).first, vs->box.size = R(L::VOICES).second;
		addChild(vs);

		const float* ins[] = {L::IN_DRUMS, L::VOCT, L::GATE, L::VEL, L::ACC, L::CLOCK, L::RESET, L::IN_NEW};
		const int inIds[] = {M::DRUMS_INPUT, M::VOCT_INPUT, M::GATE_INPUT, M::VEL_INPUT, M::ACC_INPUT, M::CLOCK_INPUT,
		                     M::RESET_INPUT, M::NEW_INPUT};
		for (int i = 0; i < 8; i++)
			addInput(createInputCentered<PJ301MPort>(P(ins[i]), module, inIds[i]));
		const float* cvs[NROW] = {L::IN_CV1, L::IN_CV2, L::IN_CV3, L::IN_CV4};
		for (int r = 0; r < NROW; r++)
			addInput(createInputCentered<PJ301MPort>(P(cvs[r]), module, M::CV_INPUT + r));
		addOutput(createOutputCentered<PJ301MPort>(P(L::OUT_L), module, M::L_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(P(L::OUT_R), module, M::R_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(P(L::OUT_POLY), module, M::POLY_OUTPUT));
	}

	void step() override {
		ModuleWidget::step();
		Splitter* m = dynamic_cast<Splitter*>(module);
		if (!m)
			return;
		if (undoT.process(m->params[Splitter::UNDO_PARAM].getValue() > 0.5f))
			m->undo();
		if (saveT.process(m->params[Splitter::SAVE_PARAM].getValue() > 0.5f))
			m->saveSet();
		int n = m->newReq.load();
		if (n != newSeen) {
			newSeen = n;
			m->newSet();
		}
	}

	void appendContextMenu(Menu* menu) override {
		Splitter* m = dynamic_cast<Splitter*>(module);
		if (!m)
			return;
		m->fol.appendMenu(menu, m);
		menu->addChild(new MenuSeparator);
		genra_presets::appendMenu(menu, &m->bank);
		menu->addChild(new MenuSeparator);
		menu->addChild(createIndexSubmenuItem("Mode", {"ROLE: every voice keeps its role", "FREE: anything goes"},
		                                      [=]() { return (size_t) (m->freeMode() ? 1 : 0); },
		                                      [=](size_t i) { m->params[Splitter::MODE_PARAM].setValue((float) i); }));
		menu->addChild(createMenuItem("New set", "click the big fractal", [=]() { m->newSet(); }));
		menu->addChild(createMenuItem("Unlock all", "", [=]() {
			for (int v = 0; v < NV; v++)
				m->params[Splitter::LOCK_PARAM + v].setValue(0.f);
		}));
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("SAVE WAV FOLDER"));
		loadSettings();
		menu->addChild(createMenuLabel(wavDir().empty() ? "Not chosen yet" : wavDir()));
		menu->addChild(createMenuItem(wavDir().empty() ? "Choose the folder …" : "Choose another folder …", "", []() { chooseWavDir(); }));
		if (!wavDir().empty())
			menu->addChild(createMenuItem("Open the folder", "", []() { system::openDirectory(wavDir()); }));
		menu->addChild(createMenuItem("Save the set as WAV now", "", [=]() { m->saveSet(); }));
	}
};

}  // namespace splitter

Model* modelSplitter = genraModel<splitter::Splitter, splitter::SplitterWidget>("Splitter");

// MAP-PUSH (17 Dec 2026): a voice's fractal for the Push 2's display (the dark look's colours, as on GENRA's dark panel)
#include "../core/PushPeek.hpp"
bool pushpeek::splitterVoice(rack::engine::Module* mm, int v, int w, int h, std::vector<uint8_t>& rgba, bool& locked, float& hit) {
	splitter::Splitter* m = dynamic_cast<splitter::Splitter*>(mm);
	if (!m || v < 0 || v >= splitter::NV || w <= 0 || h <= 0)
		return false;
	locked = m->locked(v);
	hit = clamp(m->meterOut[v].load() * 0.6f, 0.f, 1.f);
	float cr, ci;
	splitter::juliaC(m->seedOf(v), std::round(m->morphOf(v) * 100.f) / 100.f, cr, ci);
	std::vector<float> val;
	splitter::picture(cr, ci, w, h, 1.05f, val, 48);
	rgba.resize((size_t) w * h * 4);
	static const float A[3] = {0x0c, 0x0d, 0x12}, B[3] = {0x2a, 0x21, 0x60}, C[3] = {0x7b, 0x6c, 0xff}, D[3] = {0xbd, 0xf6, 0xff};
	for (int i = 0; i < w * h && i < (int) val.size(); i++) {
		float e = val[i], t = std::pow(e, 0.5f), c[3];
		for (int k = 0; k < 3; k++)
			c[k] = t < 0.45f ? A[k] + (B[k] - A[k]) * t / 0.45f : t < 0.8f ? B[k] + (C[k] - B[k]) * (t - 0.45f) / 0.35f : C[k] + (D[k] - C[k]) * (t - 0.8f) / 0.2f;
		if (locked && e >= 1.f)
			c[0] = 0xff, c[1] = 0x8a, c[2] = 0x2a;
		rgba[i * 4 + 0] = (uint8_t) c[0], rgba[i * 4 + 1] = (uint8_t) c[1], rgba[i * 4 + 2] = (uint8_t) c[2], rgba[i * 4 + 3] = 255;
	}
	return true;
}
void pushpeek::splitterHit(rack::engine::Module* mm, int v, float vel) {
	splitter::Splitter* m = dynamic_cast<splitter::Splitter*>(mm);
	if (m && v >= 0 && v < splitter::NV)
		m->pushVel[v] = clamp((int) std::round(vel * 127.f), 1, 127);
}
void pushpeek::splitterNew(rack::engine::Module* mm, int v) {
	splitter::Splitter* m = dynamic_cast<splitter::Splitter*>(mm);
	if (m && v >= 0 && v < splitter::NV)
		m->newVoice(v);
}
