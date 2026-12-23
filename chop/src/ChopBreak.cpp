// SPDX-License-Identifier: GPL-3.0-only
// GENRA CHOP BREAK (2.7.0): a drum break, cut into its hits (at most 16), every hit a drum voice; played on the drums of
// GENRA CHOP next to it (or on the eight trigger jacks), as a loop in time, or as its own pattern - and mangled:
// SHUFFLE, STUTTER, PITCH, REVERSE by the pattern's dice (NEW rolls them), DECAY, ROLL in a rate, TUNE and DRIVE.
// Without a break of your own it plays its own (hh/Break: made here, free of rights).
//
// The link to GENRA CHOP (no cables): it reads the hits GENRA CHOP fires (counters per voice), its step and tempo, NEW
// ALL and ABLAUF's parts (NEW, unless LOCK); it can silence the kit's triggers for the voices it plays (MIX: replace)
// and hands its mix over for CHOP FX ("CHOP + BREAK"). Its heartbeat tells GENRA CHOP it is still there.
#include "GenraChopModule.hpp"
#include "ChopUI.hpp"
#include "ChopBreakLayout.hpp"
#include "hh/Break.hpp"
#include "hh/BreakFx.hpp"
#include "../../shared/src/core/BreakGrid.hpp"

// 2.31.0: the WARP button is gone (it is in the STRETCH / SLICE field now); its param stays, at no place
static const float NO_PLACE[4] = {-1000.f, -1000.f, 1.f, 1.f};
// MIDI-MAP (2.8): the buttons and fields by their place on the panel (BTN_PARAM + i, FLD_PARAM + i; only ever append)
static const MapCtl MAP_BTNS[] = {
    {cbl::LOAD, "LOAD BREAK"},
    {NO_PLACE, "WARP"},
    {cbl::WX2, "WARP x2"},
    {cbl::WD2, "WARP /2"},
    {cbl::VSEL0, "VOICE 1"},
    {cbl::VSEL1, "VOICE 2"},
    {cbl::VSEL2, "VOICE 3"},
    {cbl::VSEL3, "VOICE 4"},
    {cbl::VSEL4, "VOICE 5"},
    {cbl::VSEL5, "VOICE 6"},
    {cbl::VSEL6, "VOICE 7"},
    {cbl::VSEL7, "VOICE 8"},
    {cbl::LOCK, "LOCK"},
    {cbl::UNDO, "UNDO"},
    {cbl::CLEAR, "CLEAR"},
    {cbl::COPY, "COPY"},
    {cbl::PASTE, "PASTE"},
    {cbl::SAVE, "SAVE"},
    {cbl::ROLL, "ROLL"},
    {cbl::MNEW, "NEW"},
    {cbl::MREV, "REVERSE"},
};
static const MapCtl MAP_FLDS[] = {
    {cbl::MODE, "PLAY MODE"},
    {cbl::MIX, "MIX"},
    {cbl::CMODE, "CHOP MODE"},
};
static const int NUM_MAP_FLDS = 3;
// 2.22.0: LOOP FIX's button and BARS field (params after the others: LFIX_BTN_PARAM, LBARS_FLD_PARAM)
static const MapCtl FIX_BTNS[] = {{cbl::LOOPFIX, "LOOP FIX"}};
static const MapCtl FIX_FLDS[] = {{cbl::LBARS, "LOOP FIX BARS"}};
// 2.24.0 PERFORM (9 Dec 2026): the slots, the gestures, SNARE VARY, PRINT; the STRETCH / SLICE field
static const MapCtl PERF_BTNS[] = {{cbl::SLOT0, "BREAK A"}, {cbl::SLOT1, "BREAK B"}, {cbl::SLOT2, "BREAK C"}, {cbl::SLOT3, "BREAK D"},
                                   {cbl::GEST0, "REPEAT"},  {cbl::GEST1, "REARRANGE"},   {cbl::GEST2, "REVERSE"}, {cbl::GEST3, "TAPE STOP"},
                                   {cbl::GEST4, "HALFTIME"}, {cbl::GEST5, "GATE"},   {cbl::GEST6, "LOOP"},   {cbl::GEST7, "LOW PASS"},
                                   {cbl::PSNR, "SNARE VARY"}, {cbl::PPRINT, "PRINT"}};
static const int NUM_PERF_BTNS = 14;
static const MapCtl PERF_FLDS[] = {{cbl::WSTR, "WARP: OFF / STRETCH / SLICE"}};
// 2.31.0 (14 Dec 2026): eight breaks A-H (params after the others: SLOT2_BTN_PARAM)
static const MapCtl SLOT2_BTNS[] = {{cbl::SLOT4, "BREAK E"}, {cbl::SLOT5, "BREAK F"}, {cbl::SLOT6, "BREAK G"}, {cbl::SLOT7, "BREAK H"}};
static const int SLOTS = 8;
// 2.43.0 (23 Dec 2026): two more gestures and the fields of REPEAT, REARRANGE, TAPE STOP, LOOP (GEST2_BTN_PARAM)
static const MapCtl GEST2_BTNS[] = {{cbl::GEST8, "HIGH PASS"}, {cbl::GEST9, "TUNE (gesture)"}};
static const MapCtl GEST2_FLDS[] = {{cbl::REPF, "REPEAT pattern"}, {cbl::REAF, "REARRANGE pattern"}, {cbl::TAPF, "TAPE STOP length"},
                                    {cbl::LOOF, "LOOP length"}};
// the grid's gesture row
static const int GRID_GEST[8] = {G_REVERSE, G_HALFTIME, G_GATE, G_LOOP, G_TAPESTOP, G_LOWPASS, G_HIGHPASS, G_TUNE};

// the voices on the panel: GENRA CHOP's order of the drum jacks (DRUM_AT), their colours
static const char* const VNAME[DRUMS] = {"KICK", "SNR", "CH", "OH", "CLAP", "RIM", "TOM", "PERC"};
// 2.27.0: the grid's first row, in SCHLAG's order: KICK, SNARE, RIM, CLAP, CH, OH, TOM, PERC (DrumVoice)
static const int GRID_VOICE[8] = {KICK, SNARE, RIM, CLAP, CH, OH, TOM, PERC};
static const NVGcolor VCOL[DRUMS] = {nvgRGB(0xc8, 0x31, 0x2b), nvgRGB(0xd6, 0xa6, 0x40), nvgRGB(0x9f, 0xd3, 0xff),
                                     nvgRGB(0x7f, 0xb3, 0xd8), nvgRGB(0xe0, 0x8a, 0x5a), nvgRGB(0xb4, 0x8a, 0xd8),
                                     nvgRGB(0x8f, 0xbf, 0x6a), nvgRGB(0xd8, 0x8a, 0xb4)};
/** The panel's column of a voice (DrumVoice). */
static int colOf(int voice) { return drumPos(voice); }

// COPY / PASTE: one clipboard for every GENRA CHOP BREAK in the patch
struct BrkClip {
	std::mutex m;
	BrkPat pat;
	bool has = false;
	static BrkClip& get() {
		static BrkClip c;
		return c;
	}
};

/** Its own break, cut and analysed (worker thread), WARP if asked. */
static void startOwn(std::shared_ptr<Loader> L, int mode, int count, WarpCfg w, bool keepPattern, bool fixOn = false,
                     LoopFix lf = LoopFix()) {
	L->busy = true;
	L->keepPattern = keepPattern;
	L->keepMove = false;
	L->editKind = Loader::EDIT_NONE;
	std::thread([L, mode, count, w, fixOn, lf]() {
		ChopSet* cs = new ChopSet();
		synthBreak(cs->data, 44100.f);
		applyFix(L, cs->data, fixOn, lf);
		analyse(*cs, mode, count);
		finishSet(L, cs, w);
		L->busy = false;
	}).detach();
}

struct ChopBreak : Module, breakgrid::Host {
	ml::CtrlIn ctrl[ml::CTRLS]; // 2.8: the own MIDI learn (as GENRA CHOP, ABLAUF, FX)
	enum ParamId {
		TUNE_PARAM,
		DRIVE_PARAM,
		LEVEL_PARAM,
		CHOPS_PARAM,
		ENUMS(VLVL_PARAM, 8), // by the panel's column
		PITCH_PARAM,
		DECAY_PARAM,
		STUTTER_PARAM,
		SHUFFLE_PARAM,
		RATE_PARAM,
		NUM_PARAMS,
		BTN_PARAM = NUM_PARAMS, // 2.8: MIDI-MAP of the buttons and fields
		FLD_PARAM = BTN_PARAM + 21,
		MAP_END = FLD_PARAM + 3,
		// 2.22.0 LOOP FIX (8 Dec 2026): its button and BARS field (MIDI-MAP), START and END (middle: automatic)
		LFIX_BTN_PARAM = MAP_END,
		LBARS_FLD_PARAM,
		LSTART_PARAM,
		LEND_PARAM,
		// 2.24.0 PERFORM (9 Dec 2026): MORPH, AUTO-CUT, PUNCH; its buttons and the STRETCH / SLICE field (MIDI-MAP)
		MORPH_PARAM,
		CUT_PARAM,
		PUNCH_PARAM,
		PERF_BTN_PARAM,
		PERF_FLD_PARAM = PERF_BTN_PARAM + NUM_PERF_BTNS,
		SLOT2_BTN_PARAM, // 2.31.0 BREAK E-H (MIDI-MAP)
		GEST2_BTN_PARAM = SLOT2_BTN_PARAM + 4, // 2.43.0 HIGH PASS, TUNE, the four fields (MIDI-MAP)
		GEST2_FLD_PARAM = GEST2_BTN_PARAM + 2,
		ALL_PARAMS = GEST2_FLD_PARAM + 4
	};
	enum InputId {
		CLK_INPUT,
		RST_INPUT,
		ENUMS(TRIG_INPUT, 8),
		PITCH_INPUT,
		STUT_INPUT,
		ROLL_INPUT,
		NEW_INPUT,
		MORPH_INPUT, // 2.24.0
		CUT_INPUT,
		GEST_INPUT,
		NUM_INPUTS
	};
	enum OutputId { ENUMS(VOICE_OUTPUT, 8), MIXL_OUTPUT, MIXR_OUTPUT, NUM_OUTPUTS };

	// ---- saved
	std::string path;                 // the break ("": its own)
	int playMode = BP_HITS, mixMode = BM_LAYER, chopMode = CM_TRANSIENT;
	bool warpOn = false;
	float warpMul = 1.f;
	bool fixOn = false; // 2.22.0 LOOP FIX
	int fixBars = 2;    // 1, 2, 4, 8
	int voicePad[DRUMS] = {-1, -1, -1, -1, -1, -1, -1, -1}; // by DrumVoice
	// 2.27.0: the grid's second row was FREE 1-8, a chop each; since 2.43.0 it plays REPEAT (kept in the patch only)
	int freePad[8] = {0, 1, 2, 3, 4, 5, 6, 7};
	uint32_t muteMask = 0;            // bit per DrumVoice
	std::atomic<bool> lock{false}, reverseOn{false};
	int64_t linkedId = -1;            // the GENRA CHOP (-1: automatic)
	// 2.24.0 the slots A-H: the current one is `path`, `warpMul`, `voicePad`, `loader`, `chops` (the UI thread's `cur`,
	// the audio thread's `curA`); the others keep theirs here. A slot of its own break: used with an empty path (A only)
	int cur = 0;
	std::atomic<int> reqSlot{-1};
	int curA = 0;
	std::string slotPath[SLOTS];
	bool slotUsed[SLOTS] = {true, false, false, false, false, false, false, false};
	float slotMul[SLOTS] = {1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f};
	bool slotSlice[SLOTS] = {};
	int slotVoice[SLOTS][DRUMS];
	std::shared_ptr<Loader> loaders[SLOTS];
	ChopSet* slotCs[SLOTS] = {};            // the audio thread's (slotCs[curA] == chops)
	std::atomic<ChopSet*> incomingS[SLOTS];
	std::atomic<uint32_t> slotWant[SLOTS];
	std::atomic<const ChopSet*> uiSlot[SLOTS];
	std::atomic<bool> snareVary{false};
	std::atomic<bool> instantGest{false};   // right-click: the gestures at once (else on the next 16th)
	uint32_t morphSeed = 0x1234567u, cutSeed = 0x89abcdu;
	BreakFx fx;
	// 2.43.0: the patterns and lengths of the gestures (BreakFx.hpp), any thread
	std::atomic<int> repeatPat{RP_STRAIGHT}, rearrPat{RA_MIRROR}, tapeLen{3}, loopLen{1};
	std::atomic<int> orderPub[16];          // REARRANGE's order, for the Push's display
	int patCell[2] = {-1, -1};              // the pattern pad that holds REPEAT / REARRANGE
	std::atomic<uint32_t> gestHeld{0};      // for the panel
	int gestCv = 0;                         // the GEST jack's gesture (0: none)
	int rollTimes = 0;                      // SNARE VARY: the how-manieth repeat
	// MIDI: its own input (the grid's notes 36-99 as on the Launchpad, CC 1: the gestures' rate)
	midi::InputQueue midiIn;
	float modRate = -1.f;                   // CC 1 (-1: none yet, ROLL's RATE counts)
	// PRINT: the next bars recorded, then saved and loaded into a free slot
	std::vector<float> recL, recR;
	std::atomic<int> printState{0};         // 0 off, 1 waiting for bar 1, 2 recording, 3 done (the UI saves it)
	size_t recN = 0, recWant = 0;
	int printSlot = -1;

	// ---- the break (as in GENRA CHOP: a worker thread cuts it, the audio thread swaps it in)
	std::shared_ptr<Loader> loader = std::make_shared<Loader>();
	ChopSet* chops = nullptr;
	std::atomic<ChopSet*> incoming{nullptr};
	std::atomic<ChopSet*> trash[16];
	std::atomic<const ChopSet*> uiChops{nullptr};
	int cutCount = BRK_PADS;
	float warpFor = 0.f;
	bool warpPending = false;
	std::atomic<uint32_t> wantPath{0}; // the break wanted (a hash of its path; its own: ""): an older one that comes late goes
	bool started = false;              // a break is on its way (the patch's, or its own when the module is new)
	static uint32_t pathHash(const std::string& p) {
		uint32_t x = 2166136261u;
		for (unsigned char ch : p)
			x = (x ^ ch) * 16777619u;
		return x;
	}
	void want(const std::string& p) { wantSlot(cur, p); }
	void wantSlot(int i, const std::string& p) {
		slotWant[i] = pathHash(p);
		if (i == cur)
			wantPath = pathHash(p);
		started = true;
	}

	// ---- the pattern
	BrkPat pat;
	std::vector<BrkPat> undo;
	int undoN = 0, undoTop = 0;
	std::atomic<int> undoCount{0};
	std::mutex shareM;
	BrkPat shared, pasteBuf;          // under shareM: a copy for COPY; what PASTE brings
	std::atomic<bool> pasteIn{false};
	bool patDirty = true;
	std::atomic<bool> reqNew{false}, reqUndo{false}, reqClear{false};

	// ---- GENRA CHOP
	std::atomic<GenraChop*> host{nullptr};
	std::atomic<bool> hostChanged{true};
	GenraChop* h = nullptr;
	uint32_t hostEpoch = 0;
	uint32_t seenHit[DRUMS] = {};
	uint32_t seenNewAll = 0;
	int seenPart = -1;
	int lastHostStep = -1;
	std::atomic<bool> linkPub{false};

	// ---- the clock (own jack, else GENRA CHOP's)
	dsp::SchmittTrigger clkTrig, rstTrig, newTrig, trig[DRUMS];
	float clockGap = 0.f, stepPeriod = 5512.5f, sinceTick = 0.f;
	int step = -1;
	long lstep = -1;
	std::atomic<int> stepPub{-1};
	std::atomic<float> bpmPub{0.f};

	// ---- the voices: two per drum voice (a new hit cuts its voice's last), four without a voice, two for LOOP
	struct Shot {
		const ChopSet* cs = nullptr;
		double from = 0.0, to = 0.0, inc = 1.0;
		int voice = -1, pad = -1;
		float vel = 1.f;
		bool rev = false;
		int len = -1;
		int slot = 0; // 2.24.0: the slot it is from (SNARE VARY: that slot's voices)
	};
	SVoice vv[DRUMS][2];
	int vvNext[DRUMS] = {};
	SVoice fv[4];
	int fvNext = 0;
	SVoice lv[2];
	int lvVoice[2] = {-1, -1};
	int lvNext = 0;
	int prevSrc = -1;
	bool prevPlain = false;
	struct Later {
		int delay;
		Shot s;
		bool loop;
	};
	Later later[64];
	int nLater = 0;
	Shot last;            // ROLL repeats it
	bool haveLast = false;
	std::atomic<bool> rollHeld{false};
	bool rolling = false;
	float rollPhase = 0.f;
	int playSeen = BP_HITS;

	// ---- for the panel
	std::atomic<int> padQ[32];
	std::atomic<int> padQw{0};
	int padQr = 0;
	std::atomic<int> lastPad{-1};
	std::atomic<uint32_t> lastPadTick{0};
	std::atomic<float> posPub{-1.f};
	const SVoice* posVoice = nullptr;
	uint32_t tick = 0;

	ChopBreak() {
		config(ALL_PARAMS, NUM_INPUTS, NUM_OUTPUTS, 0);
		configMapCtls(this, BTN_PARAM, 21, FLD_PARAM, 3);
		configMapCtls(this, LFIX_BTN_PARAM, 1, LBARS_FLD_PARAM, 1);
		configParam(LSTART_PARAM, -1.f, 1.f, 0.f, "LOOP FIX start (middle: automatic; a beat either way, onto a hit)", " beat");
		configParam(LEND_PARAM, -1.f, 1.f, 0.f, "LOOP FIX end (middle: automatic; a beat either way, onto a hit)", " beat");
		configParam(TUNE_PARAM, -12.f, 12.f, 0.f, "Tune", " semitones")->snapEnabled = true;
		configParam(DRIVE_PARAM, 0.f, 1.f, 0.f, "Drive", "%", 0.f, 100.f);
		configParam(LEVEL_PARAM, 0.f, 1.f, 0.8f, "Level", "%", 0.f, 100.f);
		configParam(CHOPS_PARAM, (float) MIN_CHOPS, (float) BRK_PADS, (float) BRK_PADS, "Chops (how many the break is cut into)")
		    ->snapEnabled = true;
		for (int c = 0; c < DRUMS; c++)
			configParam(VLVL_PARAM + c, 0.f, 1.f, 0.8f, string::f("%s level", VNAME[c]), "%", 0.f, 100.f);
		configParam(PITCH_PARAM, 0.f, 1.f, 0.f, "Pitch (how many hits are pitched)", "%", 0.f, 100.f);
		configParam(DECAY_PARAM, 0.f, 1.f, 1.f, "Decay (how long a chop rings)", "%", 0.f, 100.f);
		configParam(STUTTER_PARAM, 0.f, 1.f, 0.f, "Stutter (how many hits repeat in their step)", "%", 0.f, 100.f);
		configParam(SHUFFLE_PARAM, 0.f, 1.f, 0.f, "Shuffle (how many hits swap for another)", "%", 0.f, 100.f);
		configSwitch(RATE_PARAM, 0.f, (float) (NUM_RATES - 1), 2.f, "Roll rate",
		             {RATE_NAMES[0], RATE_NAMES[1], RATE_NAMES[2], RATE_NAMES[3], RATE_NAMES[4], RATE_NAMES[5], RATE_NAMES[6]});
		configInput(CLK_INPUT, "Clock (16ths; without a cable: GENRA CHOP's)");
		configInput(RST_INPUT, "Reset");
		for (int c = 0; c < DRUMS; c++) {
			configInput(TRIG_INPUT + c, string::f("%s trigger (voltage = velocity; without a cable: GENRA CHOP's)", VNAME[c]));
			configOutput(VOICE_OUTPUT + c, string::f("%s (mono)", VNAME[c]));
		}
		configInput(PITCH_INPUT, "Pitch (V/OCT, added to TUNE)");
		configInput(STUT_INPUT, "Stutter (gate: every hit stutters)");
		configInput(ROLL_INPUT, "Roll (gate, as the button)");
		configInput(NEW_INPUT, "New pattern (trigger)");
		configOutput(MIXL_OUTPUT, "Mix left");
		configOutput(MIXR_OUTPUT, "Mix right");
		// 2.24.0 PERFORM
		configParam(MORPH_PARAM, 0.f, 1.f, 0.f, "Morph (left: the break shown; right: every step from any slot A-H)", "%", 0.f, 100.f);
		configParam(CUT_PARAM, 0.f, 1.f, 0.f, "Auto-cut (how often it cuts in: jumps, stutters, reverses, repeats)", "%", 0.f, 100.f);
		configParam(PUNCH_PARAM, 0.f, 1.f, 0.f, "Punch (every hit shorter, with a short fade)", "%", 0.f, 100.f);
		configMapCtls(this, PERF_BTN_PARAM, NUM_PERF_BTNS, PERF_FLD_PARAM, 1);
		configMapCtls(this, SLOT2_BTN_PARAM, 4, 0, 0);
		configMapCtls(this, GEST2_BTN_PARAM, 2, GEST2_FLD_PARAM, 4);
		configInput(MORPH_INPUT, "Morph (CV, ±5 V = ± half the range)");
		configInput(CUT_INPUT, "Auto-cut (CV, ±5 V = ± half the range)");
		configInput(GEST_INPUT, "Gesture (1 V REPEAT, 2 REARRANGE, 3 REVERSE, 4 TAPE STOP, 5 HALFTIME, 6 GATE, 7 LOOP, 8 LOW PASS, 9 HIGH PASS, 10 TUNE; held while the voltage stays)");
		undo.resize(16);
		for (auto& t : trash)
			t = nullptr;
		for (auto& q : padQ)
			q = -1;
		for (int i = 0; i < 16; i++)
			orderPub[i] = i;
		wantPath = pathHash("");
		loaders[0] = loader;
		for (int i = 0; i < SLOTS; i++) {
			if (!loaders[i])
				loaders[i] = std::make_shared<Loader>();
			incomingS[i] = nullptr;
			slotWant[i] = pathHash(i == 0 ? "" : "\x01");
			uiSlot[i] = nullptr;
			for (int v = 0; v < DRUMS; v++)
				slotVoice[i][v] = -1;
		}
		fx.setSampleRate(APP->engine->getSampleRate());
		breakgrid::Registry::get().add(this);
	}
	void onSampleRateChange(const SampleRateChangeEvent& e) override { fx.setSampleRate(e.sampleRate); }
	/** A new module (not from a patch): its own break. */
	void onAdd(const AddEvent& e) override {
		if (!started) {
			want("");
			startOwn(loader, chopMode, cutCount, WarpCfg(), false);
		}
	}
	~ChopBreak() {
		breakgrid::Registry::get().remove(this);
		unlinkHost();
		for (int i = 0; i < SLOTS; i++) {
			if (slotCs[i] != chops)
				delete slotCs[i];
			delete incomingS[i].exchange(nullptr);
		}
		delete chops;
		for (auto& t : trash)
			delete t.exchange(nullptr);
		delete incoming.exchange(nullptr);
	}
	void onRemove(const RemoveEvent& e) override { unlinkHost(); }
	/** The kit plays again and gets no mix from here (the engine is locked: the host cannot go meanwhile). */
	void unlinkHost() {
		GenraChop* c = host.load();
		if (c && ChopRegistry::get().alive(c)) {
			c->brkReplace = 0;
			c->brkMixL = 0.f;
			c->brkMixR = 0.f;
		}
	}

	/** The voices playing from a set that is about to go. */
	void killVoicesOf(const ChopSet* c) {
		if (!c)
			return;
		for (auto& p : vv)
			for (SVoice& x : p)
				if (x.cs == c)
					x.active = false;
		for (SVoice& x : fv)
			if (x.cs == c)
				x.active = false;
		for (SVoice& x : lv)
			if (x.cs == c)
				x.active = false;
		for (int i = 0; i < nLater;)
			if (later[i].s.cs == c)
				later[i] = later[--nLater];
			else
				i++;
		if (haveLast && last.cs == c)
			haveLast = false;
		if (posVoice && posVoice->cs == c)
			posVoice = nullptr;
	}
	void toTrash(ChopSet* c) {
		if (!c)
			return;
		for (auto& t : trash) {
			ChopSet* none = nullptr;
			if (t.compare_exchange_strong(none, c))
				return;
		}
	}
	int countNow() const { return chops ? std::min(chops->info.count, BRK_PADS) : 0; }
	int voiceOf(int pad) const { return brkVoiceOf(voicePad, pad); }
	bool muted(int voice) const { return voice >= 0 && (muteMask & (1u << voice)); }

	void pushUndo() {
		undo[undoTop] = pat;
		undoTop = (undoTop + 1) % (int) undo.size();
		undoN = std::min(undoN + 1, (int) undo.size());
		undoCount = undoN;
	}
	void newPattern() {
		if (!chops)
			return;
		bool anyMap = false;
		for (int v = 0; v < DRUMS; v++)
			anyMap = anyMap || voicePad[v] >= 0;
		if (!anyMap)
			brkAssign(*chops, voicePad); // after a reset: the voices from the sound again
		pushUndo();
		brkGenerate(pat, *chops, brkBars(*chops), voicePad, random::u32());
		morphSeed = random::u32();
		cutSeed = random::u32();
		patDirty = true;
	}

	// ---------------------------------------------------------------- playing
	/** The voices a new shot of `voice` cuts: its own (and the other hat: closed and open choke each other). */
	void choke(int voice, float sr) {
		auto rel = [&](int v) {
			for (SVoice& x : vv[v])
				if (x.active)
					x.release(sr);
		};
		rel(voice);
		if (voice == CH)
			rel(OH);
		if (voice == OH)
			rel(CH);
	}
	void fire(const Shot& s, float sr) {
		if (!s.cs)
			return;
		SVoice* v;
		if (s.voice >= 0) {
			choke(s.voice, sr);
			v = &vv[s.voice][vvNext[s.voice]];
			vvNext[s.voice] = (vvNext[s.voice] + 1) % 2;
		}
		else {
			for (SVoice& x : fv)
				if (x.active)
					x.release(sr);
			v = &fv[fvNext];
			fvNext = (fvNext + 1) % 4;
		}
		v->startRange(s.cs, s.from, s.to, s.vel, 0, s.rev, sr, s.len);
		v->inc = s.inc;
		posVoice = v;
		if (s.pad >= 0) {
			lastPad = s.pad;
			lastPadTick = tick;
		}
	}
	void fireLoop(const Shot& s, float sr) {
		for (SVoice& x : lv)
			if (x.active)
				x.release(sr);
		SVoice& v = lv[lvNext];
		lvVoice[lvNext] = s.voice;
		lvNext = (lvNext + 1) % 2;
		v.startRange(s.cs, s.from, s.to, s.vel, 0, s.rev, sr, s.len);
		v.inc = s.inc;
		posVoice = &v;
		if (s.pad >= 0) {
			lastPad = s.pad;
			lastPadTick = tick;
		}
	}
	double incFor(float semis, float sr) const { return incOf(chops, semis, sr); }
	static double incOf(const ChopSet* cs, float semis, float sr) {
		return std::pow(2.0, semis / 12.0) * (cs ? cs->data.sampleRate : 44100.f) / sr;
	}
	// ---- 2.24.0 the slots for MORPH: which slot plays step s, its set, its voices
	const ChopSet* setOf(int slot) const { return slot == curA ? chops : (slot >= 0 && slot < SLOTS ? slotCs[slot] : nullptr); }
	const int* voicesOf(int slot) const { return slot == curA ? voicePad : slotVoice[slot]; }
	static int countOf(const ChopSet* c) { return c ? std::min(c->info.count, BRK_PADS) : 0; }
	static uint32_t mixHash(uint32_t a, uint32_t b) {
		uint32_t x = a * 0x9e3779b1u ^ (b + 0x7f4a7c15u + (a << 6) + (a >> 2));
		x ^= x >> 16;
		x *= 0x85ebca6bu;
		x ^= x >> 13;
		x *= 0xc2b2ae35u;
		x ^= x >> 16;
		return x;
	}
	float morphNow() { return clamp(params[MORPH_PARAM].getValue() + 0.1f * inputs[MORPH_INPUT].getVoltage(), 0.f, 1.f); }
	float cutNow() { return clamp(params[CUT_PARAM].getValue() + 0.1f * inputs[CUT_INPUT].getVoltage(), 0.f, 1.f); }
	/** MORPH: the slot step s plays from (the dice stay until NEW, so a bar repeats). */
	int slotAt(int s) {
		float m = morphNow();
		if (m < 0.01f)
			return curA;
		int others[SLOTS], n = 0;
		for (int i = 0; i < SLOTS; i++)
			if (i != curA && countOf(slotCs[i]) > 0)
				others[n++] = i;
		if (!n)
			return curA;
		uint32_t hsh = mixHash((uint32_t) (((s % LEN) + LEN) % LEN), morphSeed);
		float u = (hsh & 0xffff) / 65536.f;
		// right: every slot alike (the shown one too)
		if (u >= m * (float) n / (float) (n + 1))
			return curA;
		return others[(hsh >> 16) % n];
	}
	/** A pad of the shown break as the same voice in slot `slot` (else the pad with the same number). */
	int padIn(int slot, int pad) {
		if (slot == curA)
			return pad;
		int v = voiceOf(pad);
		const int* vp = voicesOf(slot);
		int n = countOf(setOf(slot));
		if (v >= 0 && vp[v] >= 0 && vp[v] < n)
			return vp[v];
		return n > 0 ? pad % n : -1;
	}
	float punchNow() { return params[PUNCH_PARAM].getValue(); }
	/** The mangle of step s: what fires (the knobs over the dice; 2.24.0: and AUTO-CUT over its own dice). */
	struct Mang {
		bool shuffle = false, rev = false;
		int semis = 0, rat = 1;
		float decay = 1.f;
		int jump = 0; // AUTO-CUT: another place of the break (in steps; HITS / CHOP: another chop)
	};
	Mang mangleAt(int s) {
		Mang m;
		s = ((s % LEN) + LEN) % LEN;
		float sh = params[SHUFFLE_PARAM].getValue();
		float st = inputs[STUT_INPUT].getVoltage() >= 1.f ? 1.f : params[STUTTER_PARAM].getValue();
		float pi = params[PITCH_PARAM].getValue();
		m.shuffle = pat.dice[s][D_SHUFFLE] < sh * 0.6f;
		m.rat = pat.dice[s][D_STUTTER] < st * 0.5f ? pat.rat[s] : 1;
		m.semis = pat.dice[s][D_PITCH] < pi * 0.5f ? pat.semis[s] : 0;
		m.rev = reverseOn.load() && pat.dice[s][D_REVERSE] < 0.3f;
		m.decay = params[DECAY_PARAM].getValue();
		// AUTO-CUT: a layer over the pattern (0: off), jungle-style cuts that repeat until NEW
		float a = cutNow();
		if (a > 0.005f) {
			uint32_t hsh = mixHash((uint32_t) s, cutSeed);
			if ((hsh & 0xffff) / 65536.f < a * 0.7f) {
				switch ((hsh >> 16) % 5) {
					case 0: m.jump = 2 * (1 + (int) ((hsh >> 20) % 3)) * (((hsh >> 24) & 1) ? 1 : -1); break; // an 8th or so away
					case 1: m.rat = std::max(m.rat, 2 + (int) ((hsh >> 20) % 3)); break;                    // stutter 2-4
					case 2: m.rev = true; break;                                                            // backwards
					case 3: m.jump = -1; break;                                                             // the step before again
					default: m.rat = std::max(m.rat, 2); m.decay = std::min(m.decay, 0.5f); break;          // a short double
				}
			}
		}
		// PUNCH: every hit shorter (the fade at the end does the rest)
		m.decay = std::min(m.decay, 1.f - 0.75f * punchNow());
		return m;
	}
	/** A chop of slot `slot` as a shot (DECAY: 10..100 % of it). */
	Shot padShot(int pad, float vel, float semis, bool rev, float decay, float sr, int slot = -1) {
		if (slot < 0)
			slot = curA;
		const ChopSet* cs = setOf(slot);
		Shot s;
		s.cs = cs;
		s.slot = slot;
		s.pad = pad;
		s.voice = brkVoiceOf(voicesOf(slot), pad);
		s.from = (double) cs->start[pad];
		s.to = (double) cs->end[pad];
		s.vel = vel;
		s.rev = rev;
		s.inc = incOf(cs, semis, sr);
		if (decay < 0.995f) {
			double frames = (s.to - s.from) * (0.1 + 0.9 * decay);
			s.len = std::max(1, (int) (frames / s.inc));
		}
		return s;
	}
	/** SNARE VARY: a repeat of a snare (or clap) takes another snare of the break (as a drummer's roll). */
	Shot varied(const Shot& s, int k) {
		if (!snareVary.load() || !s.cs || s.pad < 0 || k <= 0 || (s.voice != SNARE && s.voice != CLAP))
			return s;
		const int* vp = voicesOf(s.slot);
		int p = brkSwap(*s.cs, vp, s.pad, k);
		if (p == s.pad || p < 0 || p >= countOf(s.cs))
			return s;
		Shot o = s;
		o.pad = p;
		o.from = (double) s.cs->start[p];
		o.to = (double) s.cs->end[p];
		return o;
	}
	/** A shot now, and its stutter: `rat` hits spread over the step. */
	uint32_t drumAt[2] = {0xffff0000u, 0xffff0000u}; // 2.43.0: when the last kick / snare played (REARRANGE's KICKS, SNARES)
	void shoot(const Shot& s, int rat, bool loop, float sr) {
		if (s.voice == KICK || s.voice == SNARE) {
			drumAt[s.voice == SNARE] = tick;
			fx.drum(s.voice == SNARE);
		}
		if (loop)
			fireLoop(s, sr);
		else
			fire(s, sr);
		last = s;
		haveLast = true;
		rollTimes = 0;
		for (int k = 1; k < rat && nLater < 64; k++) {
			Later& l = later[nLater++];
			l.delay = (int) (k * stepPeriod / rat);
			l.s = loop ? s : varied(s, k);
			l.s.vel = s.vel * (1.f - 0.12f * k);
			l.loop = loop;
		}
	}

	float semisNow() {
		return params[TUNE_PARAM].getValue() + 12.f * inputs[PITCH_INPUT].getVoltage();
	}

	/** HITS: drum voice `voice` hit with `vel` on step s (MORPH: from the slot of the step). */
	void hit(int voice, float vel, int s, float sr) {
		if (!chops || muted(voice) || rolling)
			return;
		int slot = slotAt(s);
		const ChopSet* cs = setOf(slot);
		const int* vp = voicesOf(slot);
		int pad = vp[voice];
		if (!cs || pad < 0 || pad >= countOf(cs)) {
			slot = curA; // that slot has no chop for the voice: the shown one plays
			cs = chops;
			vp = voicePad;
			pad = voicePad[voice];
			if (pad < 0 || pad >= countNow())
				return;
		}
		Mang m = mangleAt(s);
		int ss = ((s % LEN) + LEN) % LEN;
		if (m.shuffle)
			pad = brkSwap(*cs, vp, pad, pat.alt[ss]);
		if (m.jump)
			pad = brkSwap(*cs, vp, pad, pat.alt[ss] + m.jump);
		Shot sh = padShot(pad, vel, semisNow() + m.semis, m.rev, m.decay, sr, slot);
		sh.voice = voice; // it plays for the voice that was hit (its jack, its level)
		shoot(sh, m.rat, false, sr);
	}

	/** CHOP: the pattern's event on step s. */
	void chopStep(int s, float sr) {
		const BrkEv& e = pat.ev[s];
		if (!chops || e.pad < 0 || e.pad >= countNow())
			return;
		int slot = slotAt(s);
		int pad = padIn(slot, e.pad);
		if (pad < 0) {
			slot = curA;
			pad = e.pad;
		}
		const ChopSet* cs = setOf(slot);
		Mang m = mangleAt(s);
		if (m.shuffle)
			pad = brkSwap(*cs, voicesOf(slot), pad, pat.alt[s]);
		if (m.jump)
			pad = brkSwap(*cs, voicesOf(slot), pad, pat.alt[s] + m.jump);
		if (muted(voiceOf(e.pad)))
			return;
		Shot sh = padShot(pad, e.vel, semisNow() + m.semis, m.rev, 1.f, sr, slot);
		// as long as the event (and DECAY), but never past the chop
		int stepsLen = (int) (e.len * stepPeriod * (0.1f + 0.9f * m.decay));
		sh.len = sh.len > 0 ? std::min(sh.len, stepsLen) : stepsLen;
		shoot(sh, m.rat, false, sr);
	}

	/** LOOP: the slice of step s (the break runs on, sixteenth by sixteenth; mangled steps start anew). MORPH: the slice
	 *  of the same step from another slot. SLICE (a slot not stretched): every step its own slice, at its own speed. */
	int prevSlot = -1;
	void loopStep(int s, float sr) {
		int slot = slotAt(s);
		const ChopSet* cs = setOf(slot);
		if (!cs || !cs->data.frames()) {
			slot = curA;
			cs = chops;
		}
		if (!cs || !cs->data.frames())
			return;
		int bars = brkBars(*cs);
		int total = bars * STEPS;
		double fps = (double) cs->data.frames() / total; // frames per step
		int src = (int) (((lstep % total) + total) % total);
		Mang m = mangleAt(s);
		bool slice = slotSlice[slot];
		bool plain = !m.shuffle && !m.rev && m.semis == 0 && m.rat == 1 && m.decay >= 0.995f && !m.jump && !slice;
		if (m.shuffle) {
			int beats = std::max(2, total / 4);
			src = (src + 4 * (1 + ((pat.alt[s] % (beats - 1)) + (beats - 1)) % (beats - 1))) % total;
		}
		if (m.jump)
			src = ((src + m.jump) % total + total) % total;
		double inc = slice ? incOf(cs, semisNow() + m.semis, sr)
		                   : fps / std::max(1.f, stepPeriod) * std::pow(2.0, (semisNow() + m.semis) / 12.0);
		int pad = 0;
		for (int i = 0; i < countOf(cs); i++)
			if ((double) cs->cutStart[i] <= src * fps + 1.0)
				pad = i;
		int voice = brkVoiceOf(voicesOf(slot), pad);
		SVoice& cur0 = lv[(lvNext + 1) % 2];
		// runs on only while it is where it should be (a quarter step off: it starts again, on the spot)
		bool onTime = cur0.active && cur0.cs == cs && std::fabs(cur0.pos - src * fps) < 0.25 * fps;
		if (plain && prevPlain && onTime && slot == prevSlot && src == (prevSrc + 1) % total && !muted(voice)) {
			cur0.inc = inc; // runs on (no click, no restart); only the tempo
			if ((voice == KICK || voice == SNARE) && pad >= 0 && std::fabs((double) cs->cutStart[pad] - src * fps) < 0.6 * fps)
				fx.drum(voice == SNARE);
			lvVoice[(lvNext + 1) % 2] = voice;
			prevSrc = src;
			return;
		}
		prevSrc = src;
		prevPlain = plain;
		prevSlot = slot;
		if (muted(voice)) {
			for (SVoice& x : lv)
				if (x.active)
					x.release(sr);
			return;
		}
		Shot sh;
		sh.cs = cs;
		sh.slot = slot;
		sh.pad = slot == curA ? pad : -1;
		sh.voice = voice;
		sh.from = src * fps;
		sh.to = plain ? (double) cs->data.frames() : std::min((double) cs->data.frames(), (src + 1) * fps + 0.004 * cs->data.sampleRate);
		sh.inc = inc;
		sh.rev = m.rev;
		sh.vel = 1.f;
		sh.len = plain ? -1 : std::max(1, (int) (stepPeriod / m.rat * (0.2f + 0.8f * m.decay)));
		shoot(sh, m.rat, true, sr);
	}

	void onTick(int s, float sr) {
		step = s;
		stepPub = s;
		sinceTick = 0.f;
		fx.tick(s % STEPS); // the held gestures start on the 16th
		for (int v : {(int) KICK, (int) SNARE}) // hits just before the clock's step count too
			if (tick - drumAt[v == SNARE] < 48)
				fx.drum(v == SNARE);
		// PRINT: starts on a bar's first step
		if (printState.load() == 1 && s % STEPS == 0) {
			recN = 0;
			printState = 2;
		}
		if (rolling)
			return;
		if (playMode == BP_LOOP)
			loopStep(s, sr);
		else if (playMode == BP_CHOP)
			chopStep(s, sr);
	}

	// ---------------------------------------------------------------- 2.24.0 the grid (audio thread)
	// requests for the UI thread (loading, warping and printing happen there)
	enum UiReq { UR_WARP = 1, UR_X2 = 2, UR_D2 = 4, UR_SLICE = 8, UR_FIX = 16, UR_PRINT = 32 };
	std::atomic<uint32_t> uiReq{0};
	std::atomic<int> uiSlotReq{-1};
	std::atomic<int> uiClearSlot{-1};
	/** REPEAT (0) or REARRANGE (1) with pattern p: held it plays; the last one pressed counts. */
	void patternPad(int which, int p, int vel) {
		int g = which ? G_REARRANGE : G_REPEAT;
		if (vel > 0) {
			(which ? rearrPat : repeatPat) = p;
			fx.repeatPat = repeatPat;
			fx.rearrPat = rearrPat;
			patCell[which] = p;
			if (!which || !fx.want[g]) // a new REPEAT starts anew, REARRANGE goes on with the new order
				fx.hold(g, vel / 127.f);
		}
		else if (patCell[which] == p) {
			patCell[which] = -1;
			fx.hold(g, 0.f);
		}
	}
	/** A held pad's pressure (Push 2, Launchpad X, TheoryBoard): LOW PASS, HIGH PASS, TUNE, GATE. */
	void gridTouch(int cell, int p) {
		int g = cell >= 64 ? cell - 64 : cell / 8 == 3 ? GRID_GEST[cell % 8] : -1;
		if (g == G_LOWPASS || g == G_HIGHPASS || g == G_TUNE || g == G_GATE)
			fx.pressure(g, p / 127.f);
	}
	/** A pad of the grid pressed (vel > 0) or let go: the layout of the sketch launchpad-break-perform.png. */
	void gridEvent(int cell, int vel, float sr) {
		if (cell >= 64) { // the panel's gestures
			fx.hold(cell - 64, vel / 127.f);
			return;
		}
		int r = cell / 8, c = cell % 8;
		bool press = vel > 0;
		float v = vel / 127.f;
		switch (r) {
			case 0: { // 2.27.0: the voices in SCHLAG's order, each plays its chop (at its jack)
				int voice = GRID_VOICE[c];
				int pad = voicePad[voice];
				if (press && chops && pad >= 0 && pad < countNow()) {
					Shot sh = padShot(pad, std::max(0.1f, v), semisNow(), false, params[DECAY_PARAM].getValue(), sr);
					sh.voice = voice;
					shoot(sh, 1, false, sr);
				}
				break;
			}
			case 1: patternPad(0, c, vel); break; // 2.43.0 REPEAT, a pattern each: held it plays (and stays chosen)
			// 2.31.0 (14 Dec 2026, sketch Project-2501 entwuerfe/break-perform/break_neu_mini.png): row 3 the breaks A-H,
			// 4 the gestures, 5 REARRANGE (2.43.0; was CUT), 6 MORPH, 7 LOOP FIX / ROLL / SNARE VARY / REVERSE / CUT - / CUT + /
			// UNDO / LOCK, 8 RATE + NEW
			case 2:
				if (press && c < SLOTS)
					uiSlotReq = c;
				break;
			case 3: fx.hold(GRID_GEST[c], press ? v : 0.f); break; // the gestures, held
			case 4: patternPad(1, c, vel); break;
			case 5:
				if (press)
					params[MORPH_PARAM].setValue(c / 7.f);
				break;
			case 6:
				if (c == 1) {
					rollHeld = press;
					break;
				}
				if (!press)
					break;
				if (c == 0)
					uiReq.fetch_or(UR_FIX);
				else if (c == 2)
					snareVary = !snareVary;
				else if (c == 3)
					reverseOn = !reverseOn;
				else if (c == 4 || c == 5) // AUTO-CUT, an eighth less / more
					params[CUT_PARAM].setValue(clamp((std::round(params[CUT_PARAM].getValue() * 8.f) + (c == 4 ? -1.f : 1.f)) / 8.f, 0.f, 1.f));
				else if (c == 6)
					reqUndo = true;
				else if (c == 7)
					lock = !lock;
				break;
			default:
				if (!press)
					break;
				if (c < NUM_RATES)
					params[RATE_PARAM].setValue((float) c);
				else
					reqNew = true;
				break;
		}
	}
	/** MAP-PUSH (17 Dec 2026): the break for the Push 2's display (UI thread). */
	bool picture(Picture& p) override {
		const ChopSet* cs = uiChops.load();
		if (!cs || cs->peaks.empty() || !cs->data.frames())
			return false;
		p.peaks = cs->peaks;
		double fr = (double) cs->data.frames();
		int n = std::min(cs->info.count, BRK_PADS);
		for (int i = 0; i < n; i++) {
			p.marks.push_back((float) (cs->start[i] / fr));
			int v = voiceOf(i), k = -1;
			if (v == KICK) k = 0;
			else if (v == SNARE) k = 1;
			else if (v == CH || v == OH) k = 2;
			else if (v == CLAP) k = 3;
			else if (v >= 0) k = 4;
			p.markKind.push_back(k);
		}
		p.pos = posPub.load();
		p.title = cs->data.name;
		if (cs->bpm > 0.f)
			p.title += string::f(" · %.0f BPM", cs->bpm);
		p.title += string::f(" · %d CHOPS", n);
		uint32_t gh = gestHeld.load();
		for (int g = 0; g < NUM_GESTURES; g++)
			if (gh >> g & 1) {
				p.gesture = GESTURE_NAMES[g];
				if (g == G_REPEAT)
					p.gesture += std::string(" · ") + REPEAT_NAMES[repeatPat];
				else if (g == G_REARRANGE)
					p.gesture += std::string(" · ") + REARRANGE_NAMES[rearrPat];
				else if (g == G_TAPESTOP || g == G_LOOP)
					p.gesture += std::string(" · ") + GEST_LEN_NAMES[g == G_LOOP ? loopLen : tapeLen];
				if (g == G_REARRANGE) {
					for (auto& x : orderPub)
						p.order.push_back(x.load());
					p.orderPos = stepPub.load() >= 0 ? stepPub.load() % STEPS : -1;
				}
			}
		return true;
	}
	bool patOn(int g, int now, int c) { return now == c && (gestHeld.load() >> g) & 1; }
	/** The grid's colours (UI thread): what is on lights up, the rest dim. */
	uint8_t colour(int cell) override {
		int r = cell / 8, c = cell % 8;
		switch (r) {
			case 1: return patOn(G_REPEAT, repeatPat, c) ? breakgrid::C_WHITE : c == repeatPat ? breakgrid::C_CYAN : breakgrid::C_CYAN_D;
			case 0: {
				int pad = voicePad[GRID_VOICE[c]];
				const ChopSet* cs = uiChops.load();
				if (!cs || pad < 0 || pad >= std::min(cs->info.count, BRK_PADS))
					return breakgrid::C_OFF;
				return lastPad.load() == pad && tick - lastPadTick.load() < 6000 ? breakgrid::C_VIOLET : breakgrid::C_VIOLET_D;
			}
			case 2:
				if (c >= SLOTS)
					return breakgrid::C_OFF;
				return c == cur ? breakgrid::C_GREEN : slotUsed[c] ? breakgrid::C_BLUE : breakgrid::C_BLUE_D;
			case 3: {
				bool on = (gestHeld.load() >> GRID_GEST[c]) & 1;
				return c < 5 ? (on ? breakgrid::C_RED : breakgrid::C_RED_D) : on ? breakgrid::C_ORANGE : breakgrid::C_ORANGE_D;
			}
			case 4: return patOn(G_REARRANGE, rearrPat, c) ? breakgrid::C_WHITE : c == rearrPat ? breakgrid::C_GREEN : breakgrid::C_GREEN_D;
			case 5: return (int) std::round(params[MORPH_PARAM].getValue() * 7.f) >= c ? breakgrid::C_PINK : breakgrid::C_PINK_D;
			case 6:
				switch (c) {
					case 0: return fixOn ? breakgrid::C_GREEN : breakgrid::C_GREY;
					case 1: return rollHeld.load() ? breakgrid::C_RED : breakgrid::C_RED_D;
					case 2: return snareVary ? breakgrid::C_GREEN : breakgrid::C_GREY;
					case 3: return reverseOn.load() ? breakgrid::C_ORANGE : breakgrid::C_ORANGE_D;
					case 4: return breakgrid::C_GOLD_D;
					case 5: return params[CUT_PARAM].getValue() > 0.01f ? breakgrid::C_GOLD : breakgrid::C_GOLD_D;
					case 6: return breakgrid::C_UNDO_D;
					case 7: return lock ? breakgrid::C_BLUE : breakgrid::C_BLUE_D;
					default: return breakgrid::C_OFF;
				}
			default:
				if (c >= NUM_RATES)
					return breakgrid::C_ORANGE_D; // NEW
				return (int) std::round(params[RATE_PARAM].getValue()) == c ? breakgrid::C_WHITE : breakgrid::C_GREY;
		}
	}

	void stopAll(float sr) {
		fx.lost();
		for (SVoice& x : lv)
			if (x.active)
				x.release(sr);
		prevSrc = -1;
		prevPlain = false;
		nLater = 0;
	}

	void process(const ProcessArgs& args) override {
		float sr = args.sampleRate;
		tick++;
		// ---- another slot shown (the panel's A-H): its set plays now
		int rs = reqSlot.exchange(-1);
		if (rs >= 0 && rs < SLOTS && rs != curA) {
			slotCs[curA] = chops;
			chops = slotCs[rs];
			curA = rs;
			uiChops = chops;
			stopAll(sr);
			haveLast = false;
			posVoice = nullptr;
		}
		// ---- a slot emptied
		int cl = uiClearSlot.exchange(-1);
		if (cl >= 0 && cl < SLOTS) {
			ChopSet* c = cl == curA ? chops : slotCs[cl];
			killVoicesOf(c);
			toTrash(c);
			slotCs[cl] = nullptr;
			uiSlot[cl] = nullptr;
			if (cl == curA) {
				chops = nullptr;
				uiChops = nullptr;
			}
		}
		// ---- a new break from the worker threads (one per slot)
		for (int i = 0; i < SLOTS; i++) {
			ChopSet* c = incomingS[i].exchange(nullptr);
			if (!c)
				continue;
			if (pathHash(c->data.path) != slotWant[i].load()) {
				toTrash(c); // a break asked for before the one wanted now (e.g. its own, then the patch's)
				continue;
			}
			if (i != curA) {
				// another slot (MORPH plays it): its voices are found from the sound unless kept
				killVoicesOf(slotCs[i]);
				toTrash(slotCs[i]);
				slotCs[i] = c;
				uiSlot[i] = c;
				bool anyMap = false;
				for (int v = 0; v < DRUMS; v++)
					anyMap = anyMap || (slotVoice[i][v] >= 0 && slotVoice[i][v] < std::min(c->info.count, BRK_PADS));
				if (!(loaders[i]->keepPattern && anyMap))
					brkAssign(*c, slotVoice[i]);
				continue;
			}
			for (auto& p : vv)
				for (SVoice& x : p)
					x.active = false;
			for (SVoice& x : fv)
				x.active = false;
			for (SVoice& x : lv)
				x.active = false;
			nLater = 0;
			haveLast = false;
			posVoice = nullptr;
			toTrash(chops);
			chops = c;
			slotCs[curA] = c;
			uiChops = c;
			uiSlot[curA] = c;
			// 2.25.0: a chop removed or added by hand (the big window): the voices keep their chops
			{
				int ek = loaders[i]->editKind, ei = loaders[i]->editIdx;
				loaders[i]->editKind = Loader::EDIT_NONE;
				for (int v = 0; v < DRUMS && ei >= 0; v++) {
					int& vp = voicePad[v];
					if (vp < 0)
						continue;
					if (ek == Loader::EDIT_DELETE)
						vp = vp == ei ? std::max(0, ei - 1) : vp > ei ? vp - 1 : vp;
					else if (ek == Loader::EDIT_INSERT && vp >= ei)
						vp = std::min(BRK_PADS - 1, vp + 1);
				}
			}
			// the voices: kept through a patch's load and WARP, found from the sound for a new break or a new cut
			bool anyMap = false;
			for (int v = 0; v < DRUMS; v++)
				anyMap = anyMap || (voicePad[v] >= 0 && voicePad[v] < countNow());
			if (!(loaders[i]->keepPattern && anyMap))
				brkAssign(*c, voicePad);
			if (!loaders[i]->keepPattern) {
				pushUndo();
				brkGenerate(pat, *c, brkBars(*c), voicePad, random::u32());
			}
			patDirty = true;
		}
		// ---- GENRA CHOP still there?
		uint32_t ep = ChopRegistry::get().epoch.load();
		if (hostChanged.exchange(false) || ep != hostEpoch) {
			hostEpoch = ep;
			GenraChop* c = host.load();
			GenraChop* before = h;
			h = (c && ChopRegistry::get().alive(c)) ? c : nullptr;
			if (before && before != h && ChopRegistry::get().alive(before)) {
				before->brkReplace = 0;
				before->brkMixL = 0.f;
				before->brkMixR = 0.f;
			}
			if (h) {
				// start from what it did before we came
				for (int v = 0; v < DRUMS; v++)
					seenHit[v] = h->hitCount[v].load();
				seenNewAll = h->newAllCount.load();
				seenPart = h->songPart.load();
				lastHostStep = -1;
			}
		}
		linkPub = h != nullptr;
		if (playMode != playSeen) {
			playSeen = playMode; // another way to play: the loop still running stops
			stopAll(sr);
		}
		// ---- requests
		if (newTrig.process(inputs[NEW_INPUT].getVoltage(), 0.1f, 1.f))
			reqNew = true;
		if (h) {
			uint32_t na = h->newAllCount.load();
			int part = h->songPart.load();
			if (na != seenNewAll) {
				seenNewAll = na;
				if (!lock)
					reqNew = true;
			}
			if (part != seenPart) {
				seenPart = part;
				if (!lock && part >= 0)
					reqNew = true;
			}
		}
		if (reqNew.exchange(false))
			newPattern();
		if (reqClear.exchange(false)) {
			pushUndo();
			pat.clear();
			patDirty = true;
		}
		if (reqUndo.exchange(false) && undoN > 0) {
			undoTop = (undoTop + (int) undo.size() - 1) % (int) undo.size();
			undoN--;
			undoCount = undoN;
			pat = undo[undoTop];
			patDirty = true;
		}
		if ((tick & 255) == 0) {
			if (pasteIn.load()) {
				if (shareM.try_lock()) {
					pushUndo();
					pat = pasteBuf;
					pasteIn = false;
					patDirty = true;
					shareM.unlock();
				}
			}
			else if (patDirty && shareM.try_lock()) {
				shared = pat;
				patDirty = false;
				shareM.unlock();
			}
		}
		// ---- the clock: the jack, else GENRA CHOP's steps
		if (rstTrig.process(inputs[RST_INPUT].getVoltage(), 0.1f, 1.f)) {
			step = -1;
			lstep = -1;
			stopAll(sr);
		}
		sinceTick += 1.f;
		if (inputs[CLK_INPUT].isConnected()) {
			clockGap += 1.f;
			if (clkTrig.process(inputs[CLK_INPUT].getVoltage(), 0.1f, 1.f)) {
				if (clockGap > 1.f && clockGap < 4.f * sr)
					stepPeriod = clockGap;
				clockGap = 0.f;
				lstep++;
				onTick((step + 1) % LEN, sr);
			}
		}
		else if (h) {
			int hs = h->step.load();
			if (hs != lastHostStep) {
				if (hs >= 0) {
					stepPeriod = std::max(1.f, h->stepPeriod);
					bool jumped = lastHostStep < 0 || !(hs == lastHostStep + 1 || (hs == 0 && lastHostStep == LEN - 1));
					lstep = jumped ? hs : lstep + 1;
					onTick(hs, sr);
				}
				else {
					step = -1;
					stepPub = -1;
					stopAll(sr);
				}
				lastHostStep = hs;
			}
		}
		else if (step >= 0 && sinceTick > 4.f * sr) {
			step = -1; // no clock any more
			stepPub = -1;
			stopAll(sr);
		}
		if ((tick & 1023) == 0)
			bpmPub = (step >= 0 || h) ? 60.f * sr / (std::max(1.f, stepPeriod) * 4.f) : 0.f;
		// ---- the hits: a cable at a trigger jack, else GENRA CHOP's drums (HITS only)
		int sNow = step >= 0 ? step : 0;
		for (int c = 0; c < DRUMS; c++) {
			int v = DRUM_AT[c];
			if (inputs[TRIG_INPUT + c].isConnected()) {
				float x = inputs[TRIG_INPUT + c].getVoltage();
				if (trig[c].process(x, 0.1f, 1.f) && playMode == BP_HITS)
					hit(v, clamp(x / 10.f, 0.1f, 1.f), sNow, sr);
			}
			else if (h) {
				uint32_t n = h->hitCount[v].load();
				if (n != seenHit[v]) {
					seenHit[v] = n;
					if (playMode == BP_HITS)
						hit(v, h->hitVel[v].load(), h->hitStep[v].load(), sr);
				}
			}
		}
		// ---- 2.24.0 the grid (Launchpad Custom 5 / APC page 2 via MAP-X, or the own MIDI input) and the GEST jack
		{
			midi::Message msg;
			while (midiIn.tryPop(&msg, args.frame)) {
				int st = msg.getStatus();
				if ((st == 0x9 || st == 0x8) && msg.getNote() >= 36 && msg.getNote() < 100)
					push(msg.getNote() - 36, st == 0x9 ? msg.getValue() : 0);
				else if (st == 0xa && msg.getNote() >= 36 && msg.getNote() < 100)
					touch(msg.getNote() - 36, msg.getValue());
				else if (st == 0xb && msg.getNote() == 1)
					modRate = msg.getValue() / 127.f;
			}
			int cell, vel;
			bool at = false;
			fx.repeatPat = repeatPat;
			fx.rearrPat = rearrPat;
			fx.tapeLen = tapeLen;
			fx.loopLen = loopLen;
			fx.instant = instantGest.load();
			while (pop(cell, vel, &at)) {
				if (at)
					gridTouch(cell, vel);
				else
					gridEvent(cell, vel, sr);
			}
			int gc = inputs[GEST_INPUT].isConnected() ? clamp((int) std::round(inputs[GEST_INPUT].getVoltage()), 0, NUM_GESTURES) : 0;
			if (gc != gestCv) {
				if (gestCv > 0)
					fx.hold(gestCv - 1, 0.f);
				if (gc > 0)
					fx.hold(gc - 1, 0.8f);
				gestCv = gc;
			}
		}
		// ---- the pads by hand
		while (true) {
			int w = padQw.load();
			if (padQr == w)
				break;
			int q = padQ[padQr % 32].load();
			padQr++;
			if (q >= 0 && chops && q < countNow()) {
				Shot sh = padShot(q, 0.9f, semisNow(), false, params[DECAY_PARAM].getValue(), sr);
				shoot(sh, 1, false, sr);
			}
		}
		// ---- ROLL: held, it repeats the last shot in the rate (the pattern and the hits rest meanwhile)
		bool rh = rollHeld.load() || inputs[ROLL_INPUT].getVoltage() >= 1.f;
		if (rh && !rolling) {
			rolling = true;
			rollPhase = 0.f;
			// LOOP: the slice of now, as a slice of one step
			if (playMode == BP_LOOP && haveLast) {
				last.to = std::min(last.to, last.from + std::max(1.0, (double) stepPeriod * last.inc));
				last.len = -1;
			}
		}
		else if (!rh && rolling)
			rolling = false;
		if (rolling && haveLast) {
			float every = std::max(16.f, stepPeriod * RATE_STEPS[clamp((int) std::round(params[RATE_PARAM].getValue()), 0, NUM_RATES - 1)]);
			if (rollPhase <= 0.f) {
				Shot s = playMode == BP_LOOP ? last : varied(last, ++rollTimes);
				s.len = std::max(1, (int) (every * 0.9f));
				s.vel = 0.85f * last.vel;
				if (playMode == BP_LOOP)
					fireLoop(s, sr);
				else
					fire(s, sr);
				rollPhase += every;
			}
			rollPhase -= 1.f;
		}
		// ---- stutters due
		for (int i = 0; i < nLater;) {
			if (--later[i].delay <= 0) {
				Later l = later[i];
				later[i] = later[--nLater];
				if (!rolling) {
					if (l.loop)
						fireLoop(l.s, sr);
					else
						fire(l.s, sr);
				}
			}
			else
				i++;
		}
		// ---- the sound: every voice to its jack (mono) and the mix
		float vo[DRUMS] = {};
		float L = 0.f, R = 0.f;
		for (int v = 0; v < DRUMS; v++) {
			float l = 0.f, r = 0.f;
			for (SVoice& x : vv[v])
				x.next(sr, l, r);
			float g = params[VLVL_PARAM + colOf(v)].getValue();
			vo[v] += 0.5f * (l + r) * g;
			L += l * g;
			R += r * g;
		}
		for (int k = 0; k < 2; k++) {
			float l = 0.f, r = 0.f;
			lv[k].next(sr, l, r);
			int v = lvVoice[k];
			float g = v >= 0 ? params[VLVL_PARAM + colOf(v)].getValue() : 0.8f;
			if (v >= 0)
				vo[v] += 0.5f * (l + r) * g;
			L += l * g;
			R += r * g;
		}
		for (SVoice& x : fv)
			x.next(sr, L, R);
		// 2.24.0 PERFORM: the gestures held (chained in the order pressed); the rate: CC 1, else ROLL's RATE
		{
			uint32_t gh = 0;
			for (int g = 0; g < NUM_GESTURES; g++)
				if (fx.on[g] || fx.want[g])
					gh |= 1u << g;
			gestHeld = gh;
			if ((gh >> G_REARRANGE & 1) && (tick & 511) == 0)
				for (int i = 0; i < 16; i++)
					orderPub[i] = fx.mapped(i, fx.steps - fx.barStep - 16);
			{ // always: it keeps the last bars for REARRANGE and LOOP
				int ri = modRate >= 0.f ? clamp((int) std::round(modRate * (NUM_RATES - 1)), 0, NUM_RATES - 1)
				                        : clamp((int) std::round(params[RATE_PARAM].getValue()), 0, NUM_RATES - 1);
				fx.process(L, R, std::max(16.f, stepPeriod), RATE_STEPS[ri]);
			}
		}
		// DRIVE: a soft clip that pushes the break
		float d = params[DRIVE_PARAM].getValue();
		if (d > 0.001f) {
			float gn = 1.f + 7.f * d;
			float norm = 1.f / std::sqrt(gn);
			L = std::tanh(L * gn) * norm * 1.4f;
			R = std::tanh(R * gn) * norm * 1.4f;
		}
		float lvl = 5.f * params[LEVEL_PARAM].getValue();
		for (int c = 0; c < DRUMS; c++)
			outputs[VOICE_OUTPUT + c].setVoltage(clamp(vo[DRUM_AT[c]] * lvl, -12.f, 12.f));
		// PRINT: what is heard (before LEVEL), the bars asked for
		if (printState.load() == 2) {
			if (recN < recWant && recN < recL.size()) {
				recL[recN] = L;
				recR[recN] = R;
				recN++;
			}
			if (recN >= recWant || recN >= recL.size())
				printState = 3;
		}
		float ml = clamp(L * lvl, -12.f, 12.f), mr = clamp(R * lvl, -12.f, 12.f);
		outputs[MIXL_OUTPUT].setVoltage(ml);
		outputs[MIXR_OUTPUT].setVoltage(mr);
		// ---- to GENRA CHOP: the mix (for CHOP FX), which voices the kit leaves to the break, the heartbeat
		if (h) {
			h->brkMixL = ml;
			h->brkMixR = mr;
			if ((tick & 255) == 0) {
				uint32_t mask = 0;
				if (mixMode == BM_REPLACE) {
					if (playMode == BP_HITS) {
						for (int v = 0; v < DRUMS; v++)
							if (voicePad[v] >= 0 && voicePad[v] < countNow() && !muted(v))
								mask |= 1u << v;
					}
					else if (step >= 0)
						mask = 0xff; // the break plays the drums
				}
				h->brkReplace = mask;
				h->brkBeat++;
			}
		}
		if ((tick & 63) == 0) {
			const SVoice* pv = posVoice;
			posPub = (pv && pv->active && chops && chops->data.frames()) ? (float) (pv->pos / (double) chops->data.frames()) : -1.f;
		}
	}

	// ---------------------------------------------------------------- the panel's actions (UI thread)
	void collectTrash() {
		for (int i = 0; i < SLOTS; i++)
			if (!incomingS[i].load())
				if (ChopSet* c = loaders[i]->done.exchange(nullptr))
					incomingS[i] = c;
		const ChopSet* ui = uiChops.load();
		for (auto& t : trash) {
			ChopSet* c = t.load();
			bool shown = c == ui;
			for (int i = 0; i < SLOTS; i++)
				shown = shown || c == uiSlot[i].load();
			if (c && !shown)
				delete t.exchange(nullptr);
		}
	}
	float bpmNow() {
		float b = bpmPub.load();
		if (b > 1.f)
			return b;
		const ChopSet* c = uiChops.load();
		return c && c->bpm > 0.f ? (c->source ? c->source->bpm : c->bpm) : 96.f;
	}
	WarpCfg warpCfg() { return warpCfgFor(cur); }
	/** 2.24.0: more than one slot used: they are all warped to the tempo (MORPH needs them alike); SLICE: never. */
	int usedSlots() const {
		int n = 0;
		for (int i = 0; i < SLOTS; i++)
			n += slotUsed[i] ? 1 : 0;
		return n;
	}
	bool warpEff(int i) const { return (warpOn || usedSlots() > 1) && !slotSlice[i]; }
	WarpCfg warpCfgFor(int i) {
		WarpCfg w;
		w.on = warpEff(i);
		w.mode = WARP_BEATS; // a break: its hits on the grid
		w.engine = hhw::ENGINE_RUBBER;
		w.dst = bpmNow();
		w.mul = i == cur ? warpMul : slotMul[i];
		warpFor = w.dst;
		return w;
	}
	/** Another slot read again (its file, or its own break), with what is asked for now. */
	void reloadSlot(int i, bool keep) {
		if (i == cur || !slotUsed[i])
			return;
		const std::string& p = slotPath[i];
		if (!p.empty() && system::isFile(p)) {
			wantSlot(i, p);
			startLoad(loaders[i], p, chopMode, keep, cutCount, warpCfgFor(i), fixOn, loopFixCfg());
		}
		else if (p.empty()) {
			wantSlot(i, "");
			startOwn(loaders[i], chopMode, cutCount, warpCfgFor(i), keep, fixOn, loopFixCfg());
		}
	}
	void reloadOthers(bool keep) {
		for (int i = 0; i < SLOTS; i++)
			if (i != cur)
				reloadSlot(i, keep);
	}
	/** The panel's A-H: another slot shown (and played; MORPH mixes the others in). */
	void selectSlot(int i) {
		if (i < 0 || i >= SLOTS || i == cur)
			return;
		slotPath[cur] = path;
		slotMul[cur] = warpMul;
		for (int v = 0; v < DRUMS; v++)
			slotVoice[cur][v] = voicePad[v];
		cur = i;
		path = slotPath[i];
		warpMul = slotMul[i];
		for (int v = 0; v < DRUMS; v++)
			voicePad[v] = slotVoice[i][v];
		loader = loaders[i];
		wantPath = slotWant[i].load();
		reqSlot = i;
	}
	/** A slot emptied (right-click on it). */
	void clearSlot(int i) {
		if (i < 0 || i >= SLOTS)
			return;
		slotUsed[i] = false;
		slotPath[i].clear();
		slotSlice[i] = false;
		slotMul[i] = 1.f;
		if (i == cur) {
			path.clear();
			warpMul = 1.f;
		}
		wantSlot(i, "\x01");
		uiClearSlot = i;
	}
	/** The slot after loading into the current one: used; a second slot used turns WARP on for all. */
	void usedNow() {
		int before = usedSlots();
		slotUsed[cur] = true;
		slotPath[cur] = path;
		if (before == 1 && usedSlots() > 1 && !warpOn) {
			rewarp();
			reloadOthers(true);
		}
	}
	void toggleSlice() {
		slotSlice[cur] = !slotSlice[cur];
		rewarp();
	}
	void toggleWarp() {
		warpOn = !warpOn;
		rewarp();
		reloadOthers(true);
	}
	void mulBy(float f) {
		warpMul = clamp(warpMul * f, 0.25f, 4.f);
		slotMul[cur] = warpMul;
		if (warpEff(cur))
			rewarp();
	}
	// ---- PRINT: the next bars (as many as the break has, 1-4) recorded from bar 1 on, saved, loaded into a free slot
	void startPrint() {
		if (printState.load() != 0) {
			printState = 0; // pressed again: no print
			return;
		}
		const ChopSet* c = uiChops.load();
		int bars = c ? clamp(brkBars(*c), 1, 4) : 2;
		float sr = APP->engine->getSampleRate();
		float bpm = std::max(30.f, bpmNow());
		recWant = (size_t) (bars * 4 * 60.f / bpm * sr);
		recL.assign(recWant + 16, 0.f);
		recR.assign(recWant + 16, 0.f);
		recN = 0;
		printSlot = -1;
		for (int k = 1; k <= SLOTS && printSlot < 0; k++) {
			int i = (cur + k) % SLOTS;
			if (!slotUsed[i])
				printSlot = i;
		}
		if (printSlot < 0)
			printSlot = (cur + 1) % SLOTS; // all used: the one after the shown one
		printState = 1;
	}
	/** The recording done: a WAV in the chop folder, loaded into the slot. "" or what went wrong. */
	std::string finishPrint() {
		printState = 0;
		SampleData d;
		size_t n = std::min(recN, recL.size());
		if (n < 64)
			return "nothing recorded";
		d.L.assign(recL.begin(), recL.begin() + n);
		d.R.assign(recR.begin(), recR.begin() + n);
		d.sampleRate = APP->engine->getSampleRate();
		std::string dir = hhx::chopFolder();
		std::string file;
		try {
			system::createDirectories(dir);
			file = hhx::freeName(dir, "BREAK print", ".wav");
			system::writeFile(system::join(dir, file), writeWav(d, 0, n, false, 0));
		}
		catch (Exception& e) {
			return e.what();
		}
		int i = printSlot;
		slotUsed[i] = true;
		slotPath[i] = system::join(dir, file);
		slotSlice[i] = false;
		slotMul[i] = 1.f;
		reloadSlot(i, false);
		return string::f("printed: %s > slot %c", file.c_str(), 'A' + i);
	}
	static int fixBarsOf(int i) { return i <= 0 ? 1 : i == 1 ? 2 : i == 2 ? 4 : 8; }
	LoopFix loopFixCfg() {
		LoopFix f;
		f.bars = fixBars;
		f.startAdj = params[LSTART_PARAM].getValue();
		f.endAdj = params[LEND_PARAM].getValue();
		return f;
	}
	/** LOOP FIX turned on / off or changed: the break read again (the file, else its own); the pattern stays. */
	void refix() {
		cutCount = chopsWanted();
		if (!path.empty() && system::isFile(path)) {
			want(path);
			startLoad(loader, path, chopMode, true, cutCount, warpCfg(), fixOn, loopFixCfg());
		}
		else {
			want("");
			startOwn(loader, chopMode, cutCount, warpCfg(), true, fixOn, loopFixCfg());
		}
		reloadOthers(true);
	}
	int chopsWanted() { return clamp((int) std::round(params[CHOPS_PARAM].getValue()), MIN_CHOPS, BRK_PADS); }
	void loadBreak() {
		std::string dir = path.empty() ? hhx::sampleFolder() : system::getDirectory(path);
		osdialog_filters* f = osdialog_filters_parse("WAV:wav,WAV");
		char* p = osdialog_file(OSDIALOG_OPEN, dir.empty() ? nullptr : dir.c_str(), nullptr, f);
		osdialog_filters_free(f);
		if (!p)
			return;
		path = p;
		std::free(p);
		cutCount = chopsWanted();
		usedNow();
		want(path);
		startLoad(loader, path, chopMode, false, cutCount, warpCfg(), fixOn, loopFixCfg());
	}
	void loadPath(const std::string& p) {
		if (string::lowercase(system::getExtension(p)) != ".wav") {
			loader->say("only WAV files", true);
			return;
		}
		path = p;
		cutCount = chopsWanted();
		usedNow();
		want(path);
		startLoad(loader, path, chopMode, false, cutCount, warpCfg(), fixOn, loopFixCfg());
	}
	void ownBreak() {
		path.clear();
		cutCount = chopsWanted();
		usedNow();
		want("");
		startOwn(loader, chopMode, cutCount, warpCfg(), false, fixOn, loopFixCfg());
	}
	void recut() {
		cutCount = chopsWanted();
		if (const ChopSet* c = uiChops.load())
			startRecut(loader, c, chopMode, cutCount, warpCfg());
		reloadOthers(false);
	}
	void rewarp() {
		if (loader->busy) {
			warpPending = true;
			return;
		}
		warpPending = false;
		if (const ChopSet* c = uiChops.load())
			startWarp(loader, c, warpCfg());
	}
	void queuePad(int pad) {
		int w = padQw.load();
		padQ[w % 32] = pad;
		padQw = w + 1;
	}
	void copyPattern() {
		BrkPat p;
		{
			std::lock_guard<std::mutex> lk(shareM);
			p = shared;
		}
		BrkClip& c = BrkClip::get();
		std::lock_guard<std::mutex> lk(c.m);
		c.pat = p;
		c.has = true;
	}
	bool pastePattern() {
		BrkClip& c = BrkClip::get();
		BrkPat p;
		{
			std::lock_guard<std::mutex> lk(c.m);
			if (!c.has)
				return false;
			p = c.pat;
		}
		std::lock_guard<std::mutex> lk(shareM);
		pasteBuf = p;
		pasteIn = true;
		return true;
	}
	std::string saveChops() {
		const ChopSet* c = uiChops.load();
		if (!c)
			return "No break loaded";
		std::string base = hhx::chopFolder();
		std::string name = c->data.name.empty() ? "break" : c->data.name;
		std::string dir = system::join(base, hhx::freeName(base, name, ""));
		try {
			system::createDirectories(dir);
			for (int i = 0; i < std::min(c->info.count, BRK_PADS); i++) {
				std::vector<uint8_t> w = writeWav(c->data, c->start[i], c->end[i], false, 0);
				int v = brkVoiceOf(voicePad, i);
				std::string tag = v >= 0 ? std::string("_") + string::lowercase(VNAME[colOf(v)]) : "";
				system::writeFile(system::join(dir, string::f("%s_chop%02d%s.wav", hhx::cleanName(name).c_str(), i + 1, tag.c_str())), w);
			}
		}
		catch (Exception& e) {
			return e.what();
		}
		return "Saved to " + dir;
	}

	// ---------------------------------------------------------------- saving
	json_t* dataToJson() override {
		json_t* r = json_object();
		json_object_set_new(r, "version", json_integer(1));
		json_object_set_new(r, "path", json_string(path.c_str()));
		json_object_set_new(r, "play", json_integer(playMode));
		json_object_set_new(r, "mix", json_integer(mixMode));
		json_object_set_new(r, "chopMode", json_integer(chopMode));
		json_object_set_new(r, "warpOn", json_boolean(warpOn));
		json_object_set_new(r, "warpMul", json_real(warpMul));
		json_object_set_new(r, "loopFix", json_boolean(fixOn));
		json_object_set_new(r, "loopFixBars", json_integer(fixBars));
		json_object_set_new(r, "mute", json_integer(muteMask));
		json_object_set_new(r, "lock", json_boolean(lock));
		json_object_set_new(r, "reverse", json_boolean(reverseOn));
		json_object_set_new(r, "linkedId", json_integer(linkedId));
		json_t* jv = json_array();
		for (int v = 0; v < DRUMS; v++)
			json_array_append_new(jv, json_integer(voicePad[v]));
		json_object_set_new(r, "voices", jv);
		json_t* je = json_array();
		json_t* jd = json_array();
		for (int s = 0; s < LEN; s++) {
			const BrkEv& e = pat.ev[s];
			if (e.pad >= 0)
				json_array_append_new(je, json_pack("[iiff]", s, (int) e.pad, e.len, e.vel));
			json_array_append_new(jd, json_pack("[ffffiii]", pat.dice[s][0], pat.dice[s][1], pat.dice[s][2], pat.dice[s][3],
			                                    (int) pat.alt[s], (int) pat.semis[s], (int) pat.rat[s]));
		}
		json_object_set_new(r, "events", je);
		json_object_set_new(r, "dice", jd);
		// 2.24.0 PERFORM: the slots (the top-level path / voices / warpMul are the shown one's, as before)
		json_object_set_new(r, "slot", json_integer(cur));
		json_t* js = json_array();
		for (int i = 0; i < SLOTS; i++) {
			json_t* o = json_object();
			json_object_set_new(o, "used", json_boolean(slotUsed[i]));
			json_object_set_new(o, "path", json_string((i == cur ? path : slotPath[i]).c_str()));
			json_object_set_new(o, "warpMul", json_real(i == cur ? warpMul : slotMul[i]));
			json_object_set_new(o, "slice", json_boolean(slotSlice[i]));
			json_t* v = json_array();
			for (int k = 0; k < DRUMS; k++)
				json_array_append_new(v, json_integer(i == cur ? voicePad[k] : slotVoice[i][k]));
			json_object_set_new(o, "voices", v);
			json_array_append_new(js, o);
		}
		json_object_set_new(r, "slots", js);
		json_object_set_new(r, "snareVary", json_boolean(snareVary));
		json_t* fp = json_array();
		for (int k = 0; k < 8; k++)
			json_array_append_new(fp, json_integer(freePad[k]));
		json_object_set_new(r, "freePads", fp);
		json_object_set_new(r, "instantGestures", json_boolean(instantGest));
		json_object_set_new(r, "gestures", json_pack("{s:i,s:i,s:i,s:i}", "repeat", repeatPat.load(), "rearrange", rearrPat.load(), "tape",
		                                             tapeLen.load(), "loop", loopLen.load()));
		json_object_set_new(r, "morphSeed", json_integer(morphSeed));
		json_object_set_new(r, "cutSeed", json_integer(cutSeed));
		json_object_set_new(r, "midi", midiIn.toJson());
		const ChopSet* hc = uiChops.load();
		json_object_set_new(r, "hirn", json_pack("{s:i,s:f,s:f,s:i,s:s}", "v", 2, "bpm", hc ? (double) (hc->source ? hc->source->bpm : hc->bpm) : 0.0,
		                                         "mul", (double) warpMul, "warp", warpEff(cur) ? 1 : 0,
		                                         "root", hhx::sampleFolder().c_str()));
		return r;
	}
	uint32_t mapCode = 0; // bumped by dataFromJson (MIDI-MAP of the buttons and fields)
	/** CHOP 2.42: HIRN's loop ({"file": "…"}, UI thread): loaded as by hand, then its tempo read as 1/2, 1x or 2x -
	 *  whichever is nearest to the tempo playing (170 fits at 85) - and WARP on if it is off the tempo. */
	const ChopSet* hirnFrom = nullptr;
	bool hirnFit = false, hirnDouble = false; // (hirnDouble, 2.43.0: he plays double time in this style)
	float hirnReal = 0.f;                     // the loop's tempo as its name says it (0: not known)
	std::string hirnPath;
	void hirnDo(json_t* h) {
		const char* f = json_string_value(json_object_get(h, "file"));
		if (!f || !*f)
			return;
		hirnFrom = uiChops.load();
		hirnFit = true;
		hirnDouble = json_is_true(json_object_get(h, "double")) || json_number_value(json_object_get(h, "double")) > 0.0;
		hirnReal = (float) json_number_value(json_object_get(h, "real"));
		hirnPath = f;
		loadPath(f);
	}
	/** UI thread, each frame: the loop HIRN asked for has come. */
	void hirnStep() {
		if (!hirnFit)
			return;
		if (path != hirnPath) { // another loop meanwhile
			hirnFit = false;
			return;
		}
		const ChopSet* c = uiChops.load();
		if (!c || c == hirnFrom || loader->busy)
			return;
		hirnFit = false;
		float src = c->source ? c->source->bpm : c->bpm, dst = bpmNow();
		if (src < 20.f || dst < 20.f)
			return;
		float best = 1.f;
		for (float m : {0.5f, 2.f})
			if (std::fabs(std::log2(src * m / dst)) < std::fabs(std::log2(src * best / dst)))
				best = m;
		// 2.43.0: double time wanted, the loop is a slow one (its name says so: BREAK itself reads 170 as 85): /2, so
		// that it runs twice as fast
		if (hirnDouble && hirnReal > 20.f && !slotSlice[cur] && std::fabs(std::log2(hirnReal / dst)) < 0.25f &&
		    std::fabs(std::log2(hirnReal / src)) < 0.1f) {
			best *= 0.5f;
			warpOn = true;
		}
		warpMul = slotMul[cur] = best;
		if (std::fabs(src * best / dst - 1.f) > 0.005f && !slotSlice[cur])
			warpOn = true;
		rewarp();
	}
	void dataFromJson(json_t* r) override {
		if (json_t* h = json_object_get(r, "hirnDo"))
			return hirnDo(h);
		mapCode++;
		auto geti = [&](const char* k, int d) {
			json_t* j = json_object_get(r, k);
			return j ? (int) json_integer_value(j) : d;
		};
		auto num = [](json_t* a, size_t i) { return (float) json_number_value(json_array_get(a, i)); };
		json_t* jp = json_object_get(r, "path");
		path = jp ? json_string_value(jp) : "";
		playMode = clamp(geti("play", BP_HITS), 0, NUM_BRK_PLAY - 1);
		mixMode = clamp(geti("mix", BM_LAYER), 0, NUM_BRK_MIX - 1);
		chopMode = clamp(geti("chopMode", CM_TRANSIENT), 0, NUM_CHOP_MODES - 1);
		warpOn = json_is_true(json_object_get(r, "warpOn"));
		if (json_t* j = json_object_get(r, "warpMul"))
			warpMul = clamp((float) json_number_value(j), 0.25f, 4.f);
		fixOn = json_is_true(json_object_get(r, "loopFix"));
		{
			int b = geti("loopFixBars", 2);
			fixBars = b >= 8 ? 8 : b >= 4 ? 4 : b >= 2 ? 2 : 1;
		}
		muteMask = (uint32_t) geti("mute", 0) & 0xff;
		lock = json_is_true(json_object_get(r, "lock"));
		reverseOn = json_is_true(json_object_get(r, "reverse"));
		linkedId = geti("linkedId", -1);
		if (json_t* jv = json_object_get(r, "voices")) {
			for (size_t v = 0; v < DRUMS && v < json_array_size(jv); v++)
				voicePad[v] = clamp((int) json_integer_value(json_array_get(jv, v)), -1, BRK_PADS - 1);
		}
		pat.clear();
		json_t* je = json_object_get(r, "events");
		for (size_t i = 0; i < json_array_size(je); i++) {
			json_t* o = json_array_get(je, i);
			int s = (int) num(o, 0);
			if (s < 0 || s >= LEN)
				continue;
			pat.ev[s].pad = (int8_t) clamp((int) num(o, 1), -1, BRK_PADS - 1);
			pat.ev[s].len = std::max(0.25f, num(o, 2));
			pat.ev[s].vel = clamp(num(o, 3), 0.f, 1.f);
		}
		json_t* jd = json_object_get(r, "dice");
		for (size_t s = 0; s < LEN && s < json_array_size(jd); s++) {
			json_t* o = json_array_get(jd, s);
			for (int k = 0; k < NUM_DICE; k++)
				pat.dice[s][k] = clamp(num(o, k), 0.f, 1.f);
			pat.alt[s] = (int8_t) clamp((int) num(o, 4), 0, 127);
			pat.semis[s] = (int8_t) clamp((int) num(o, 5), -24, 24);
			pat.rat[s] = (uint8_t) clamp((int) num(o, 6), 1, 4);
		}
		patDirty = true;
		// 2.24.0 PERFORM: the slots (an older patch: slot A is its break)
		snareVary = json_is_true(json_object_get(r, "snareVary"));
		if (json_t* fp = json_object_get(r, "freePads"))
			for (int k = 0; k < 8 && k < (int) json_array_size(fp); k++)
				freePad[k] = clamp((int) json_integer_value(json_array_get(fp, k)), -1, BRK_PADS - 1);
		instantGest = json_is_true(json_object_get(r, "instantGestures"));
		if (json_t* g = json_object_get(r, "gestures")) { // 2.43.0
			auto gn = [&](const char* k, int d, int n) {
				json_t* j = json_object_get(g, k);
				return j ? clamp((int) json_integer_value(j), 0, n - 1) : d;
			};
			repeatPat = gn("repeat", 0, NUM_REPEATS);
			rearrPat = gn("rearrange", 0, NUM_REARRANGES);
			tapeLen = gn("tape", 3, NUM_GEST_LENS);
			loopLen = gn("loop", 1, NUM_GEST_LENS);
		}
		if (json_t* j = json_object_get(r, "morphSeed"))
			morphSeed = (uint32_t) json_integer_value(j);
		if (json_t* j = json_object_get(r, "cutSeed"))
			cutSeed = (uint32_t) json_integer_value(j);
		if (json_t* j = json_object_get(r, "midi"))
			midiIn.fromJson(j);
		int ncur = 0;
		if (json_t* js = json_object_get(r, "slots")) {
			ncur = clamp(geti("slot", 0), 0, SLOTS - 1);
			for (int i = 0; i < SLOTS; i++) {
				json_t* o = json_array_get(js, i);
				slotUsed[i] = o && json_is_true(json_object_get(o, "used"));
				json_t* pp = o ? json_object_get(o, "path") : nullptr;
				slotPath[i] = pp ? json_string_value(pp) : "";
				json_t* mm = o ? json_object_get(o, "warpMul") : nullptr;
				slotMul[i] = mm ? clamp((float) json_number_value(mm), 0.25f, 4.f) : 1.f;
				slotSlice[i] = o && json_is_true(json_object_get(o, "slice"));
				json_t* vv2 = o ? json_object_get(o, "voices") : nullptr;
				for (int k = 0; k < DRUMS; k++)
					slotVoice[i][k] = vv2 && (size_t) k < json_array_size(vv2) ? clamp((int) json_integer_value(json_array_get(vv2, k)), -1, BRK_PADS - 1) : -1;
				if (!slotUsed[i])
					slotWant[i] = pathHash("\x01");
			}
		}
		else {
			slotUsed[0] = true;
			slotPath[0] = path;
			slotMul[0] = warpMul;
			for (int k = 0; k < DRUMS; k++)
				slotVoice[0][k] = voicePad[k];
		}
		cur = ncur;
		path = slotPath[cur];
		warpMul = slotMul[cur];
		for (int k = 0; k < DRUMS; k++)
			voicePad[k] = slotVoice[cur][k];
		loader = loaders[cur];
		reqSlot = cur;
		if (!slotUsed[cur]) {
			wantSlot(cur, "\x01");
			cutCount = chopsWanted();
			reloadOthers(true);
			return;
		}
		// the break: the file (if it is still there), else its own; the pattern and the voices stay
		cutCount = chopsWanted();
		if (!path.empty() && system::isFile(path)) {
			want(path);
			startLoad(loader, path, chopMode, true, cutCount, warpCfg(), fixOn, loopFixCfg());
		}
		else {
			want("");
			startOwn(loader, chopMode, cutCount, warpCfg(), true, fixOn, loopFixCfg());
		}
		reloadOthers(true);
	}
	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		playMode = BP_HITS;
		mixMode = BM_LAYER;
		muteMask = 0;
		lock = false;
		reverseOn = false;
		for (int v = 0; v < DRUMS; v++)
			voicePad[v] = -1; // found again from the break
		reqNew = true;
	}
};

// ================================================================ the panel
struct BrkLcd : widget::Widget {
	ChopBreak* m = nullptr;
	void draw(const DrawArgs& args) override {
		NVGcontext* vg = args.vg;
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0, 0, box.size.x, box.size.y, 1.5f);
		nvgFillColor(vg, C_LCD);
		nvgFill(vg);
		auto f = lcdFont();
		std::string l1 = "BRK GENRA FUNK BREAK  16 CHOPS", l2 = "HITS  LAYER  KICK 1  SNR 3", l3 = "LINK: GENRA CHOP";
		if (m) {
			const ChopSet* c = m->uiChops.load();
			if (m->loader->busy)
				l1 = "CUTTING THE BREAK...";
			else if (c) {
				float src = (c->source ? c->source->bpm : c->bpm) * m->warpMul;
				l1 = string::f("BRK %c: %s  %d CHOPS  %s", 'A' + m->cur, string::uppercase(c->data.name).substr(0, 18).c_str(),
				               std::min(c->info.count, BRK_PADS),
				               m->warpEff(m->cur) ? string::f("%.0f>%.0f BPM", src, m->bpmNow()).c_str() : string::f("%.0f BPM", src).c_str());
				std::string others;
				for (int i = 0; i < SLOTS; i++)
					if (i != m->cur && m->slotUsed[i])
						others += std::string(others.empty() ? "" : " ") + (char) ('A' + i);
				if (!others.empty())
					l1 += "  (" + others + ")";
			}
			else if (!m->slotUsed[m->cur])
				l1 = string::f("SLOT %c EMPTY - LOAD A BREAK", 'A' + m->cur);
			else {
				std::lock_guard<std::mutex> lk(m->loader->m);
				l1 = string::uppercase(m->loader->err.empty() ? "NO BREAK" : "ERR: " + m->loader->err);
			}
			l2 = string::uppercase(std::string(BRK_PLAY_NAMES[m->playMode])) + (m->mixMode == BM_REPLACE ? "  REPLACE" : "  LAYER");
			uint32_t gh = m->gestHeld.load();
			float mo = m->params[ChopBreak::MORPH_PARAM].getValue();
			if (mo > 0.01f)
				l2 += string::f("  MORPH %d%%", (int) std::round(mo * 100.f));
			for (int g = 0; g < NUM_GESTURES; g++)
				if (gh & (1u << g))
					l2 += std::string("  ") + GESTURE_NAMES[g] +
					      (g == G_REPEAT ? std::string(" ") + REPEAT_NAMES[m->repeatPat] :
					       g == G_REARRANGE ? std::string(" ") + REARRANGE_NAMES[m->rearrPat] : "");
			if (!gh && mo <= 0.01f)
			for (int col : {0, 1, 2, 3}) {
				int v = DRUM_AT[col];
				int p = m->voicePad[v];
				l2 += string::f("  %s %s", VNAME[col], p >= 0 ? std::to_string(p + 1).c_str() : "-");
			}
			if (m->linkPub.load())
				l3 = "LINK: GENRA CHOP";
			else if (m->inputs[ChopBreak::CLK_INPUT].isConnected())
				l3 = "OWN CLOCK";
			else
				l3 = "NO LINK - TRIGGER JACKS";
			int s = m->stepPub.load();
			if (s >= 0)
				l3 += string::f("  BAR %d.%d", s / STEPS + 1, (s % STEPS) / 4 + 1);
			if (m->lock)
				l3 += "  LOCK";
			if (m->fixOn && !m->loader->busy) { // LOOP FIX (2.22.0): the correction
				LoopFixInfo fx;
				{
					std::lock_guard<std::mutex> lk(m->loader->m);
					fx.done = m->loader->fix.done;
					fx.startSec = m->loader->fix.startSec;
					fx.endSec = m->loader->fix.endSec;
					fx.bpm = m->loader->fix.bpm;
					fx.bars = m->loader->fix.bars;
				}
				l3 = fx.done ? string::f("FIX: START %+.2f s · END %+.2f s · %d BAR%s @ %.0f BPM", fx.startSec, fx.endSec, fx.bars,
				                         fx.bars == 1 ? "" : "S", fx.bpm)
				             : std::string("FIX: NO TEMPO FOUND - THE BREAK AS IT IS");
				fixLine = true;
			}
			else
				fixLine = false;
			if (!note.empty()) {
				l3 = note;
				fixLine = false;
			}
		}
		label(vg, f, 6.f, 9.5f, l1, 12.5f, C_LCDINK, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		label(vg, f, 6.f, 21.5f, l2, 10.5f, C_LCDINK, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		label(vg, f, 6.f, 32.f, l3, 9.5f, fixLine ? nvgRGB(0xa0, 0x2a, 0x20) : nvgRGB(0x3a, 0x4a, 0x2a), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
	}
	std::string note;
	bool fixLine = false;
};

struct BrkWave : widget::OpaqueWidget {
	ChopBreak* m = nullptr;
	std::function<void()> open; // 2.25.0: a click with a break loaded opens the big window (BrkBig)
	void onButton(const ButtonEvent& e) override {
		if (!m || e.button != GLFW_MOUSE_BUTTON_LEFT || e.action != GLFW_PRESS)
			return;
		if (!m->uiChops.load() && !m->loader->busy) {
			m->loadBreak();
			e.consume(this);
		}
		else if (m->uiChops.load() && open) {
			open();
			e.consume(this);
		}
	}
	void draw(const DrawArgs& args) override {
		NVGcontext* vg = args.vg;
		const ChopSet* c = m ? m->uiChops.load() : nullptr;
		float w = box.size.x, h = box.size.y;
		if (!c || c->peaks.empty()) {
			label(vg, uiBold(), w / 2, h / 2, m && m->loader->busy ? "CUTTING..." : "CLICK HERE OR PRESS LOAD BREAK", 9.f,
			      nvgRGB(0x8f, 0x8a, 0x7c));
			return;
		}
		size_t total = c->data.frames();
		int n = std::min(c->info.count, BRK_PADS);
		int lp = m->lastPad.load();
		// LOOP FIX (2.22.0): the loop in the middle, what was cut greyed at the sides (CUT), the marks S and E
		LoopFixInfo fx;
		if (m->fixOn) {
			std::lock_guard<std::mutex> lk(m->loader->m);
			fx = m->loader->fix;
		}
		float full = w;
		if (fx.done && !fx.origPeaks.empty()) {
			float hx = full * fx.headFrac, tx = full * (1.f - fx.tailFrac);
			size_t no = fx.origPeaks.size();
			nvgBeginPath(vg);
			for (size_t i = 0; i < no; i++) {
				float x = full * i / (no - 1);
				if (x >= hx && x <= tx)
					continue;
				float a = fx.origPeaks[i] * h * 0.46f;
				nvgRect(vg, x, h / 2 - a, std::max(0.6f, full / no), 2 * a);
			}
			nvgFillColor(vg, nvgRGB(0x5a, 0x58, 0x52));
			nvgFill(vg);
			NVGcolor cutCol = nvgRGB(0xe0, 0x5a, 0x4a), fixCol = nvgRGB(0x6f, 0xd0, 0x7e);
			for (int side = 0; side < 2; side++) {
				float a = side == 0 ? 0.f : tx, b = side == 0 ? hx : full;
				if (b - a < 0.5f)
					continue;
				nvgBeginPath(vg);
				nvgRect(vg, a, 0, b - a, h);
				nvgFillColor(vg, nvgRGBA(0xc8, 0x31, 0x2b, 0x30));
				nvgFill(vg);
				if (b - a > 14.f)
					label(vg, uiBold(), side == 0 ? a + 2.f : b - 2.f, h - 5.f, "CUT", 6.5f, cutCol,
					      (side == 0 ? NVG_ALIGN_LEFT : NVG_ALIGN_RIGHT) | NVG_ALIGN_MIDDLE);
			}
			for (int side = 0; side < 2; side++) {
				float x = side == 0 ? hx : tx;
				nvgBeginPath(vg);
				nvgRect(vg, x - 0.8f, 0, 1.6f, h);
				nvgFillColor(vg, fixCol);
				nvgFill(vg);
				nvgBeginPath(vg); // a little flag on top
				nvgMoveTo(vg, x - 3.f, 0);
				nvgLineTo(vg, x + 3.f, 0);
				nvgLineTo(vg, x, 4.f);
				nvgClosePath(vg);
				nvgFill(vg);
				label(vg, uiBold(), x + (side == 0 ? 3.f : -3.f), 4.5f, side == 0 ? "S" : "E", 6.5f, fixCol,
				      (side == 0 ? NVG_ALIGN_LEFT : NVG_ALIGN_RIGHT) | NVG_ALIGN_MIDDLE);
			}
			label(vg, uiBold(), tx - 4.f, h - 5.f, "XFADE 10 ms", 6.f, waveCol(), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
			nvgSave(vg);
			nvgTranslate(vg, hx, 0);
			w = std::max(1.f, tx - hx);
		}
		else
			nvgSave(vg);
		if (lp >= 0 && lp < n && total) {
			float x0 = w * c->start[lp] / total, x1 = w * c->end[lp] / total;
			nvgBeginPath(vg);
			nvgRect(vg, x0, 0, x1 - x0, h);
			nvgFillColor(vg, nvgRGBA(0xa9, 0xb9, 0x8c, 0x30));
			nvgFill(vg);
		}
		nvgBeginPath(vg);
		size_t np = c->peaks.size();
		for (size_t i = 0; i < np; i++) {
			float x = w * i / (np - 1), a = c->peaks[i] * h * 0.46f;
			nvgRect(vg, x, h / 2 - a, waveMin(w / np), 2 * a);
		}
		nvgFillColor(vg, waveCol());
		nvgFill(vg);
		float pp = m->posPub.load();
		if (pp >= 0.f && pp <= 1.f) {
			nvgBeginPath(vg);
			nvgRect(vg, w * pp - 0.6f, 0, 1.2f, h);
			nvgFillColor(vg, C_YELLOW);
			nvgFill(vg);
		}
		for (int p = 0; p < n; p++) {
			float x = total ? w * c->start[p] / total : 0.f;
			int v = brkVoiceOf(m->voicePad, p);
			NVGcolor col = v >= 0 ? VCOL[colOf(v)] : nvgRGB(0x77, 0x73, 0x6a);
			nvgBeginPath(vg);
			nvgRect(vg, x, 0, v >= 0 ? 1.2f : 0.8f, h);
			nvgFillColor(vg, col);
			nvgFill(vg);
			label(vg, uiBold(), x + 2.f, 5.f, std::to_string(p + 1), 6.5f, col, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		}
		nvgRestore(vg);
	}
};


/** 2.25.0 (sketch Project-2501 entwuerfe/break-perform/break_wave_gross.png): the break's waveform large, over the panel.
 *  As in CHOP's waveform: drag a cut line = move it; double-click on a line = that chop goes (merged into the one
 *  before); double-click elsewhere = a new chop there (16 at most). SNAP 1/16: a cut lands on the 16th grid of the
 *  break's bars; PLAY SLICE plays the chop chosen (a click in it); UNDO takes back the last cut edit; the mouse wheel
 *  zooms, dragging the empty wave moves the view. X or a click beside it closes the window. */
struct BrkBig : widget::OpaqueWidget {
	ChopBreak* m = nullptr;
	widget::Widget* shade = nullptr; // the catcher behind (a click there closes)
	bool snap = false; // 2.27.0: off at first (a cut stays where it is dropped)
	int sel = 0;             // the chop chosen (PLAY SLICE)
	int dragLine = -1;       // the cut being dragged
	bool panning = false;
	float pressX = 0.f, dragX = 0.f;
	float v0 = 0.f, v1 = 1.f; // the part shown (0..1 of the break)
	int playRel = -1;        // PLAY SLICE: the pad to let go
	float playT = 0.f;
	std::vector<std::vector<size_t>> undo;
	const ChopSet* undoFor = nullptr; // undo belongs to this break (cleared when another is shown)
	std::string undoPath;
	int undoSlot = -1;
	// the parts (in the box)
	float wx0() const { return 10.f; }
	float wx1() const { return box.size.x - 10.f; }
	float wy0() const { return 34.f; }
	float wy1() const { return box.size.y - 22.f; }
	Rect btn(int i) const { // 0 UNDO, 1 SNAP, 2 PLAY SLICE, 3 X
		static const float W[4] = {44.f, 52.f, 60.f, 18.f};
		float x = box.size.x - 8.f;
		for (int k = 3; k >= i; k--)
			x -= W[k] + 4.f;
		return Rect(Vec(x + 4.f, 6.f), Vec(W[i], 18.f));
	}
	const ChopSet* set() const { return m ? m->uiChops.load() : nullptr; }
	/** 2.27.0: what the window shows and cuts: the original break (unwarped). WARP moves every hit to its place on the
	 *  grid afterwards, so a cut made on the warped wave landed elsewhere. */
	const ChopSet* view() const {
		const ChopSet* c = set();
		return c && c->source ? c->source.get() : c;
	}
	double ratio() const {
		const ChopSet* c = set();
		return c && c->source && c->warpRatio > 0.0 ? c->warpRatio : 1.0;
	}
	int count() const {
		const ChopSet* c = set();
		return c ? std::min(c->info.count, BRK_PADS) : 0;
	}
	float xOf(size_t f) const {
		const ChopSet* c = view();
		if (!c || !c->data.frames())
			return wx0();
		float t = (float) f / c->data.frames();
		return wx0() + (t - v0) / (v1 - v0) * (wx1() - wx0());
	}
	size_t frameAt(float x) const {
		const ChopSet* c = view();
		if (!c || !c->data.frames())
			return 0;
		float t = v0 + clamp((x - wx0()) / (wx1() - wx0()), 0.f, 1.f) * (v1 - v0);
		return std::min(c->data.frames() - 1, (size_t) (t * c->data.frames()));
	}
	int lineAt(float x) const {
		const ChopSet* c = view();
		int best = -1;
		float bd = 5.f;
		for (int p = 0; c && p < count(); p++) {
			float d = std::fabs(xOf(c->cutStart[p]) - x);
			if (d <= bd)
				bd = d, best = p;
		}
		return best;
	}
	int sliceAt(size_t f) const {
		const ChopSet* c = view();
		int s = 0;
		for (int p = 0; c && p < count(); p++)
			if (c->cutStart[p] <= f)
				s = p;
		return s;
	}
	/** The cuts in the original's frames (what the window shows). */
	std::vector<size_t> cuts() const {
		const ChopSet* c = view();
		std::vector<size_t> st;
		for (int p = 0; c && p < count(); p++)
			st.push_back(c->cutStart[p]);
		return st;
	}
	/** SNAP: the nearest 16th of the break's bars. */
	size_t snapped(size_t f) const {
		const ChopSet* c = view();
		if (!snap || !c || !c->data.frames())
			return f;
		double steps = 16.0 * brkBars(*c);
		double step = (double) c->data.frames() / steps;
		size_t g = (size_t) std::llround(std::round(f / step) * step);
		return std::min(c->data.frames() - 1, g);
	}
	bool busy() const { return !m || m->loader->busy; }
	/** The original's frames to the set's (startEdit takes them warped and goes back by the ratio). */
	std::vector<size_t> toSet(const std::vector<size_t>& st) const {
		double r = ratio();
		std::vector<size_t> o;
		for (size_t x : st)
			o.push_back((size_t) std::llround(x * r));
		return o;
	}
	void edit(std::vector<size_t> st, int kind, int idx) {
		const ChopSet* c = set();
		if (!c || busy())
			return;
		undo.push_back(cuts());
		if (undo.size() > 32)
			undo.erase(undo.begin());
		startEdit(m->loader, c, toSet(st), kind, idx);
	}
	void close() {
		hide();
		if (shade)
			shade->hide();
		dragLine = -1;
		panning = false;
	}
	void step() override {
		OpaqueWidget::step();
		if (!m)
			return;
		// the undo steps belong to one break of one slot
		const ChopSet* c = set();
		std::string path = c ? c->data.path : "";
		if (m->cur != undoSlot || path != undoPath) {
			undo.clear();
			undoSlot = m->cur;
			undoPath = path;
			v0 = 0.f, v1 = 1.f;
			sel = 0;
		}
		if (playRel >= 0) {
			playT -= (float) APP->window->getLastFrameDuration();
			if (playT <= 0.f) {
				m->push(playRel, 0);
				playRel = -1;
			}
		}
	}
	void onButton(const ButtonEvent& e) override {
		e.consume(this);
		if (!m || e.button != GLFW_MOUSE_BUTTON_LEFT || e.action != GLFW_PRESS)
			return;
		for (int i = 0; i < 4; i++)
			if (btn(i).contains(e.pos)) {
				if (i == 0 && !undo.empty() && set() && !busy()) {
					std::vector<size_t> st = undo.back();
					undo.pop_back();
					startEdit(m->loader, set(), toSet(st), Loader::EDIT_RESTORE, -1);
				}
				else if (i == 1)
					snap = !snap;
				else if (i == 2 && count() > 0) {
					if (playRel >= 0)
						m->push(playRel, 0);
					int p = std::min(sel, count() - 1);
					m->push(p, 100);
					playRel = p;
					playT = 0.15f;
				}
				else if (i == 3)
					close();
				return;
			}
		pressX = dragX = e.pos.x;
		dragLine = -1;
		panning = false;
		if (e.pos.x < wx0() || e.pos.x > wx1() || e.pos.y < wy0() || e.pos.y > wy1() || !set())
			return;
		dragLine = busy() ? -1 : lineAt(e.pos.x);
		if (dragLine < 0) {
			sel = sliceAt(frameAt(e.pos.x));
			panning = v1 - v0 < 0.999f;
		}
	}
	void onDragMove(const DragMoveEvent& e) override {
		float z = APP->scene->rackScroll->getZoom();
		float dx = e.mouseDelta.x / z;
		if (panning) {
			float w = v1 - v0;
			float d = -dx / (wx1() - wx0()) * w;
			v0 = clamp(v0 + d, 0.f, 1.f - w);
			v1 = v0 + w;
			return;
		}
		dragX += dx;
	}
	void onDragEnd(const DragEndEvent& e) override {
		int p = dragLine;
		dragLine = -1;
		panning = false;
		const ChopSet* c = view();
		if (p < 0 || !c || std::fabs(dragX - pressX) < 1.5f || busy())
			return;
		std::vector<size_t> st = cuts();
		if (p >= (int) st.size())
			return;
		size_t gap = (size_t) (0.01f * c->data.sampleRate);
		size_t lo = p > 0 ? st[p - 1] + gap : 0;
		size_t hi = p + 1 < (int) st.size() ? st[p + 1] - std::min(st[p + 1], gap) : c->data.frames() - 1;
		size_t f = frameAt(dragX);
		f = snap ? snapped(f) : nearZero(c->data, f);
		if (lo > hi)
			return;
		st[p] = std::max(lo, std::min(hi, f));
		sel = p;
		edit(st, Loader::EDIT_MOVE, p);
	}
	void onDoubleClick(const DoubleClickEvent& e) override {
		e.consume(this);
		const ChopSet* c = view();
		if (!c || busy() || pressX < wx0() || pressX > wx1())
			return;
		std::vector<size_t> st = cuts();
		int p = lineAt(pressX);
		if (p >= 0) {
			if (st.size() < 2)
				return;
			st.erase(st.begin() + p);
			sel = std::max(0, p - 1);
			edit(st, Loader::EDIT_DELETE, p);
		}
		else {
			if ((int) st.size() >= BRK_PADS)
				return;
			size_t f = frameAt(pressX);
			f = snap ? snapped(f) : nearZero(c->data, f);
			int at = 0;
			while (at < (int) st.size() && st[at] < f)
				at++;
			if ((at > 0 && st[at - 1] == f) || (at < (int) st.size() && st[at] == f))
				return;
			st.insert(st.begin() + at, f);
			sel = at;
			edit(st, Loader::EDIT_INSERT, at);
		}
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		e.consume(this);
		float dy = e.scrollDelta.y;
		if (dy == 0.f)
			return;
		float t = v0 + clamp((e.pos.x - wx0()) / (wx1() - wx0()), 0.f, 1.f) * (v1 - v0);
		float w = clamp((v1 - v0) * (dy > 0.f ? 0.8f : 1.25f), 0.02f, 1.f);
		float a = clamp(t - (t - v0) / (v1 - v0) * w, 0.f, 1.f - w);
		v0 = a, v1 = a + w;
	}
	void draw(const DrawArgs& args) override {
		NVGcontext* vg = args.vg;
		float w = box.size.x, h = box.size.y;
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0, 0, w, h, 5.f);
		nvgFillColor(vg, nvgRGB(0x2a, 0x2a, 0x28));
		nvgFill(vg);
		nvgStrokeColor(vg, C_YELLOW);
		nvgStrokeWidth(vg, 1.5f);
		nvgStroke(vg);
		const ChopSet* c = view();
		std::string title = m ? string::f("BREAK %c", 'A' + m->cur) : "BREAK";
		if (c)
			title += string::f(" · %s · %d CHOPS%s", string::uppercase(c->data.name).c_str(), count(),
			                   ratio() != 1.0 ? " · ORIGINAL (UNWARPED)" : "");
		label(vg, uiBold(), 10.f, 12.f, title, 9.f, C_CREAM, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		label(vg, uiBold(), 10.f, 24.f,
		      "DRAG = MOVE A CUT · DOUBLE-CLICK ON A LINE = REMOVE · BESIDE = NEW · WHEEL = ZOOM", 6.f,
		      nvgRGB(0xa8, 0xa4, 0x96), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		static const char* BT[4] = {"UNDO", "SNAP 1/16", "PLAY SLICE", "X"};
		for (int i = 0; i < 4; i++) {
			Rect r = btn(i);
			bool on = i == 1 && snap;
			nvgBeginPath(vg);
			nvgRoundedRect(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, 3.f);
			nvgFillColor(vg, i == 3 ? C_RED : on ? C_YELLOW : (i == 0 && undo.empty()) ? nvgRGB(0x3a, 0x3a, 0x38)
			                                                                          : nvgRGB(0x50, 0x50, 0x4c));
			nvgFill(vg);
			label(vg, uiBold(), r.pos.x + r.size.x / 2, r.pos.y + r.size.y / 2, BT[i], 6.5f,
			      on ? C_YELLOWINK : C_CREAM);
		}
		float x0 = wx0(), x1 = wx1(), y0 = wy0(), y1 = wy1(), mid = (y0 + y1) / 2, amp = (y1 - y0) * 0.46f;
		nvgBeginPath(vg);
		nvgRect(vg, x0, y0, x1 - x0, y1 - y0);
		nvgFillColor(vg, nvgRGB(0x1c, 0x1c, 0x1b));
		nvgFill(vg);
		if (!c || !c->data.frames()) {
			label(vg, uiBold(), w / 2, mid, "NO BREAK IN THIS SLOT", 9.f, nvgRGB(0x8f, 0x8a, 0x7c));
			return;
		}
		size_t total = c->data.frames();
		int n = count();
		// the chosen chop, lit
		if (sel >= 0 && sel < n) {
			float a = std::max(x0, xOf(c->cutStart[sel])), b = std::min(x1, xOf(sel + 1 < n ? c->cutStart[sel + 1] : total));
			if (b > a) {
				nvgBeginPath(vg);
				nvgRect(vg, a, y0, b - a, y1 - y0);
				nvgFillColor(vg, nvgRGBA(0xd6, 0xa6, 0x40, 0x28));
				nvgFill(vg);
			}
		}
		// the wave: min/max per column of what is shown
		const std::vector<float>& L = c->data.L;
		const std::vector<float>& R = c->data.R;
		int cols = (int) (x1 - x0);
		nvgBeginPath(vg);
		for (int i = 0; i < cols; i++) {
			size_t a = (size_t) ((v0 + (v1 - v0) * i / cols) * total), b = (size_t) ((v0 + (v1 - v0) * (i + 1) / cols) * total);
			b = std::min(total, std::max(b, a + 1));
			float mx = 0.f;
			size_t stepS = std::max((size_t) 1, (b - a) / 64); // a quick look is enough for the picture
			for (size_t k = a; k < b; k += stepS) {
				float v = std::fabs(L[k]);
				if (!R.empty())
					v = std::max(v, std::fabs(R[k]));
				mx = std::max(mx, v);
			}
			float hh = std::min(1.f, mx) * amp;
			nvgRect(vg, x0 + i, mid - hh, darkNow() ? 1.4f : 1.f, std::max(darkNow() ? 1.f : 0.5f, 2.f * hh));
		}
		nvgFillColor(vg, darkNow() ? waveCol() : nvgRGB(0x96, 0xa0, 0x78));
		nvgFill(vg);
		// the cut lines (dragged: where it goes)
		for (int p = 0; p < n; p++) {
			float x = (p == dragLine) ? dragX : xOf(c->cutStart[p]);
			if (x < x0 - 1.f || x > x1 + 1.f)
				continue;
			NVGcolor lc = p == dragLine ? nvgRGB(0xff, 0xdc, 0x5a) : p == sel ? C_YELLOW : nvgRGB(0xcf, 0xca, 0xbb);
			nvgBeginPath(vg);
			nvgRect(vg, x - (p == dragLine ? 1.f : 0.6f), y0, p == dragLine ? 2.f : 1.2f, y1 - y0);
			nvgFillColor(vg, lc);
			nvgFill(vg);
			nvgBeginPath(vg);
			nvgMoveTo(vg, x - 4.f, y0);
			nvgLineTo(vg, x + 4.f, y0);
			nvgLineTo(vg, x, y0 + 5.f);
			nvgClosePath(vg);
			nvgFill(vg);
			label(vg, uiBold(), x + 2.f, y0 + 9.f, string::f("%d", p + 1), 7.f, lc, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		}
		// the zoom: where the part shown lies
		if (v1 - v0 < 0.999f) {
			nvgBeginPath(vg);
			nvgRect(vg, x0, y1 + 3.f, x1 - x0, 3.f);
			nvgFillColor(vg, nvgRGB(0x3a, 0x3a, 0x38));
			nvgFill(vg);
			nvgBeginPath(vg);
			nvgRect(vg, x0 + v0 * (x1 - x0), y1 + 3.f, (v1 - v0) * (x1 - x0), 3.f);
			nvgFillColor(vg, C_YELLOW);
			nvgFill(vg);
		}
		label(vg, uiBold(), x0, h - 8.f,
		      busy() ? "CUTTING..." : "X OR A CLICK BESIDE: BACK TO THE PANEL · THE PADS KEEP THEIR VOICES", 6.f,
		      nvgRGB(0xa8, 0xa4, 0x96), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
	}
};

/** Behind BrkBig: the whole panel; a click there closes the big window. */
struct BrkShade : widget::OpaqueWidget {
	BrkBig* big = nullptr;
	void onButton(const ButtonEvent& e) override {
		e.consume(this);
		if (e.action == GLFW_PRESS && big)
			big->close();
	}
	void draw(const DrawArgs& args) override {
		nvgBeginPath(args.vg);
		nvgRect(args.vg, 0, 0, box.size.x, box.size.y);
		nvgFillColor(args.vg, nvgRGBA(0, 0, 0, 0x70));
		nvgFill(args.vg);
	}
};

struct BrkPad : widget::OpaqueWidget {
	ChopBreak* m = nullptr;
	int idx = 0;
	float flash = 0.f;
	uint32_t seenTick = 0;
	std::function<void(int)> clicked;
	void step() override {
		if (m && m->lastPad.load() == idx && m->lastPadTick.load() != seenTick) {
			seenTick = m->lastPadTick.load();
			flash = 1.f;
		}
		flash = std::max(0.f, flash - 0.06f);
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& args) override {
		NVGcontext* vg = args.vg;
		const ChopSet* c = m ? m->uiChops.load() : nullptr;
		bool has = !m || (c && idx < std::min(c->info.count, BRK_PADS));
		NVGcolor fill = has ? nvgLerpRGBA(C_PAD, nvgRGB(0xf2, 0xc9, 0x6a), flash * 0.85f) : nvgRGB(0xa8, 0xa3, 0x96);
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0.6f, 0.6f, box.size.x - 1.2f, box.size.y - 1.2f, 3.f);
		nvgFillColor(vg, fill);
		nvgFill(vg);
		nvgStrokeColor(vg, C_PADEDGE);
		nvgStrokeWidth(vg, 1.2f);
		nvgStroke(vg);
		label(vg, uiBold(), box.size.x / 2, 7.5f, std::to_string(idx + 1), 7.f, C_INKDIM);
		if (!m || !has)
			return;
		// the voices it plays for: a tag in the first one's colour (+ when more)
		int first = -1, more = 0;
		for (int col = 0; col < DRUMS; col++)
			if (m->voicePad[DRUM_AT[col]] == idx) {
				if (first < 0)
					first = col;
				else
					more++;
			}
		if (first >= 0) {
			float tw = box.size.x - 7.f, th = 7.f, ty = box.size.y - th - 3.5f;
			nvgBeginPath(vg);
			nvgRoundedRect(vg, 3.5f, ty, tw, th, 1.2f);
			nvgFillColor(vg, m->muted(DRUM_AT[first]) ? nvgRGB(0x7a, 0x2e, 0x22) : VCOL[first]);
			nvgFill(vg);
			labelFit(vg, uiBold(), box.size.x / 2, ty + th / 2 + 0.3f, std::string(VNAME[first]) + (more ? "+" : ""), 6.f, tw - 2.f,
			         nvgRGB(0x1e, 0x1d, 0x1c));
		}
	}
	void onButton(const ButtonEvent& e) override {
		if (m && e.button == GLFW_MOUSE_BUTTON_LEFT && e.action == GLFW_PRESS) {
			if (clicked)
				clicked(idx);
			e.consume(this);
		}
		// 2.26.0: right-click = which voice this pad plays (one pad per voice: the voice leaves its old pad)
		if (m && e.button == GLFW_MOUSE_BUTTON_RIGHT && e.action == GLFW_PRESS) {
			e.consume(this);
			ChopBreak* mm = m;
			int pad = idx;
			static const char* const FULL[DRUMS] = {"KICK", "SNARE", "CH (closed hat)", "OH (open hat)", "CLAP", "RIM", "TOM",
			                                        "PERC"};
			ui::Menu* menu = createMenu();
			menu->addChild(createMenuLabel(string::f("Pad %d plays", pad + 1)));
			for (int col = 0; col < DRUMS; col++) {
				int v = DRUM_AT[col];
				menu->addChild(createCheckMenuItem(FULL[col], "", [=]() { return mm->voicePad[v] == pad; },
				                                   [=]() { mm->voicePad[v] = pad; }));
			}
			menu->addChild(createMenuItem("None", "", [=]() {
				for (int v = 0; v < DRUMS; v++)
					if (mm->voicePad[v] == pad)
						mm->voicePad[v] = -1;
			}));
		}
	}
};

/** A voice's button: its name, a strip in its colour; lit while it waits for a pad, dark red when muted. */
struct VoiceButton : HHButton {
	int col = 0;
	void draw(const DrawArgs& args) override {
		HHButton::draw(args);
		nvgBeginPath(args.vg);
		nvgRoundedRect(args.vg, 1.f, box.size.y - 2.4f, box.size.x - 2.f, 1.8f, 0.8f);
		nvgFillColor(args.vg, VCOL[col]);
		nvgFill(args.vg);
	}
};

/** The rate of ROLL in a little screen. */
struct RateDisp : widget::Widget {
	ChopBreak* m = nullptr;
	void draw(const DrawArgs& args) override {
		NVGcontext* vg = args.vg;
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0, 0, box.size.x, box.size.y, 1.5f);
		nvgFillColor(vg, nvgRGB(0x14, 0x14, 0x13));
		nvgFill(vg);
		nvgStrokeColor(vg, nvgRGB(0x55, 0x53, 0x4f));
		nvgStrokeWidth(vg, 0.8f);
		nvgStroke(vg);
		int r = m ? clamp((int) std::round(m->params[ChopBreak::RATE_PARAM].getValue()), 0, NUM_RATES - 1) : 3;
		label(vg, uiBold(), box.size.x / 2, box.size.y / 2 + 0.5f, RATE_NAMES[r], 9.5f, nvgRGB(0x9f, 0xd3, 0xff));
	}
};

/** The break's tempo: found (x2 / /2) > the beat's with WARP. */
struct BrkBpm : widget::Widget {
	ChopBreak* m = nullptr;
	void draw(const DrawArgs& args) override {
		NVGcontext* vg = args.vg;
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0, 0, box.size.x, box.size.y, 1.5f);
		nvgFillColor(vg, C_LCD);
		nvgFill(vg);
		std::string t = "-- BPM";
		if (m) {
			const ChopSet* c = m->uiChops.load();
			float src = c ? (c->source ? c->source->bpm : c->bpm) * m->warpMul : 0.f;
			bool we = m->warpEff(m->cur);
			if (m->loader->busy && we)
				t = "WARPING...";
			else if (src > 0.f && we)
				t = string::f("%.0f > %.0f BPM", src, m->bpmNow());
			else if (src > 0.f)
				t = string::f("%.1f BPM", src);
		}
		labelFit(vg, lcdFont(), box.size.x / 2, box.size.y / 2 + 0.5f, t, 11.f, box.size.x - 6.f, C_LCDINK);
	}
};

/** A field whose text shrinks to fit. */
struct FitField : HHField {
	void draw(const DrawArgs& args) override {
		labelFit(args.vg, uiBold(), 5.f, box.size.y / 2 + 0.5f, value ? value() : "", 9.5f, box.size.x - 14.f, C_CREAM,
		         NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		float x = box.size.x - 6.f, y = box.size.y / 2;
		nvgBeginPath(args.vg);
		nvgMoveTo(args.vg, x - 2.6f, y - 1.3f);
		nvgLineTo(args.vg, x + 2.6f, y - 1.3f);
		nvgLineTo(args.vg, x, y + 1.7f);
		nvgClosePath(args.vg);
		nvgFillColor(args.vg, C_RED);
		nvgFill(args.vg);
	}
};

/** 2.43.0: a gesture's pattern or length, a small dark display (as RATE's). */
struct GestField : HHField {
	void draw(const DrawArgs& args) override {
		NVGcontext* vg = args.vg;
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0.4f, 0.4f, box.size.x - 0.8f, box.size.y - 0.8f, 1.5f);
		nvgFillColor(vg, nvgRGB(0x14, 0x14, 0x13));
		nvgFill(vg);
		nvgStrokeColor(vg, nvgRGB(0x6e, 0x6c, 0x68));
		nvgStrokeWidth(vg, 0.8f);
		nvgStroke(vg);
		labelFit(vg, uiBold(), 3.f, box.size.y / 2 + 0.5f, value ? value() : "", 7.5f, box.size.x - 11.f, nvgRGB(0x9f, 0xd3, 0xff),
		         NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		float x = box.size.x - 4.8f, y = box.size.y / 2;
		nvgBeginPath(vg);
		nvgMoveTo(vg, x - 2.2f, y - 1.2f);
		nvgLineTo(vg, x + 2.2f, y - 1.2f);
		nvgLineTo(vg, x, y + 1.6f);
		nvgClosePath(vg);
		nvgFillColor(vg, C_RED);
		nvgFill(vg);
	}
};

struct ChopBreakWidget : ModuleWidget, ml::LearnHost {
	ml::Learner learn;
	ml::Learner* learner() override { return &learn; }
	/** The own MIDI learn: every button and field of the tables (by name), right-click: learn. */
	void learnCtls() {
		for (widget::Widget* w : children) {
			for (const MapCtl& c : MAP_BTNS)
				if (HHButton* x = dynamic_cast<HHButton*>(w))
					if (x->box.pos.equals(rectOf(c.rect).pos) && x->box.size.equals(rectOf(c.rect).size))
						addTarget(c.name, x, nullptr);
			for (int k = 0; k < NUM_MAP_FLDS; k++)
				if (HHField* y = dynamic_cast<HHField*>(w))
					if (y->box.pos.equals(rectOf(MAP_FLDS[k].rect).pos) && y->box.size.equals(rectOf(MAP_FLDS[k].rect).size))
						addTarget(MAP_FLDS[k].name, nullptr, y);
			if (HHButton* x = dynamic_cast<HHButton*>(w)) // 2.22.0 LOOP FIX
				if (x->box.pos.equals(rectOf(FIX_BTNS[0].rect).pos) && x->box.size.equals(rectOf(FIX_BTNS[0].rect).size))
					addTarget(FIX_BTNS[0].name, x, nullptr);
			if (HHField* y = dynamic_cast<HHField*>(w))
				if (y->box.pos.equals(rectOf(FIX_FLDS[0].rect).pos) && y->box.size.equals(rectOf(FIX_FLDS[0].rect).size))
					addTarget(FIX_FLDS[0].name, nullptr, y);
			for (const MapCtl& c : GEST2_BTNS) // 2.43.0
				if (HHButton* x = dynamic_cast<HHButton*>(w))
					if (x->box.pos.equals(rectOf(c.rect).pos) && x->box.size.equals(rectOf(c.rect).size))
						addTarget(c.name, x, nullptr);
			for (const MapCtl& c : GEST2_FLDS)
				if (HHField* y = dynamic_cast<HHField*>(w))
					if (y->box.pos.equals(rectOf(c.rect).pos) && y->box.size.equals(rectOf(c.rect).size))
						addTarget(c.name, nullptr, y);
			for (const MapCtl& c : SLOT2_BTNS) // 2.31.0 BREAK E-H
				if (HHButton* x = dynamic_cast<HHButton*>(w))
					if (x->box.pos.equals(rectOf(c.rect).pos) && x->box.size.equals(rectOf(c.rect).size))
						addTarget(c.name, x, nullptr);
			for (int k = 0; k < NUM_PERF_BTNS; k++) // 2.24.0 PERFORM
				if (HHButton* x = dynamic_cast<HHButton*>(w))
					if (x->box.pos.equals(rectOf(PERF_BTNS[k].rect).pos) && x->box.size.equals(rectOf(PERF_BTNS[k].rect).size))
						addTarget(PERF_BTNS[k].name, x, nullptr);
			if (HHField* y = dynamic_cast<HHField*>(w))
				if (y->box.pos.equals(rectOf(PERF_FLDS[0].rect).pos) && y->box.size.equals(rectOf(PERF_FLDS[0].rect).size))
					addTarget(PERF_FLDS[0].name, nullptr, y);
		}
	}
	void addTarget(const std::string& name, HHButton* b, HHField* f) {
		ml::Target t;
		t.id = name;
		t.label = name;
		t.btn = b;
		t.field = f;
		learn.targets.push_back(t);
		auto own = b ? b->rightMenu : f->rightMenu;
		auto menu = [=](ui::Menu* mn) {
			if (own)
				own(mn);
			mn->addChild(createMenuLabel(name));
			learn.appendTargetMenu(mn, name);
		};
		if (b) {
			b->rightMenu = menu;
			b->learning = [=]() { return learn.learning == name; };
		}
		else {
			f->rightMenu = menu;
			f->learning = [=]() { return learn.learning == name; };
		}
	}
	void learnKnob(int id) {
		ml::Target t;
		t.id = string::f("p%d", id);
		t.label = module ? module->paramQuantities[id]->getLabel() : t.id;
		t.param = id;
		learn.targets.push_back(t);
	}
	bool mapDone = false;
	BrkLcd* lcd = nullptr;
	BrkBig* big = nullptr;     // 2.25.0: the big waveform window (made on the first step: on top of everything)
	BrkShade* shade = nullptr;
	int selVoice = -1; // the voice waiting for a pad (by DrumVoice)
	int chopsSeen = -1;
	float chopsRest = 0.f;
	float fixSeenS = -10.f, fixSeenE = -10.f, fixRest = 0.f; // LOOP FIX: START / END
	float warpSeen = -1.f, warpRest = 0.f;
	float noteTime = 0.f;

	template <typename T>
	T* at(const float* r) {
		T* w = new T();
		w->box = rectOf(r);
		addChild(w);
		return w;
	}
	HHButton* button(const float* r, const char* text, NVGcolor col, std::function<void()> act) {
		HHButton* b = at<HHButton>(r);
		b->text = text;
		b->col = col;
		b->act = act;
		return b;
	}
	void say(const std::string& s) {
		if (lcd)
			lcd->note = string::uppercase(s);
		noteTime = 3.f;
	}

	ChopBreakWidget(ChopBreak* m) {
		setModule(m);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/ChopBreak.svg")));
		{ // 2.8: the own MIDI learn (right-click on a button, field or knob)
			ChopBreak* lm = dynamic_cast<ChopBreak*>(module);
			learn.kind = "break";
			learn.module = lm;
			learn.ins = lm ? lm->ctrl : nullptr;
			if (lm)
				learn.restorePorts();
		}
		using M = ChopBreak;
		const NVGcolor GREY = nvgRGB(0x55, 0x53, 0x4f);
		auto knobS = [&](const float* p, int id) {
			addParam(createParamCentered<ml::LearnKnob<HHKnobSmall>>(Vec(p[0], p[1]), m, id));
			learnKnob(id);
		};
		auto knobB = [&](const float* p, int id) {
			addParam(createParamCentered<ml::LearnKnob<HHKnob>>(Vec(p[0], p[1]), m, id));
			learnKnob(id);
		};
		knobS(cbl::TUNE, M::TUNE_PARAM);
		knobS(cbl::DRIVE, M::DRIVE_PARAM);
		knobS(cbl::LEVEL, M::LEVEL_PARAM);
		lcd = at<BrkLcd>(cbl::LCD);
		lcd->m = m;
		// PLAY and MIX
		HHField* play = at<FitField>(cbl::MODE);
		play->value = [=]() { return std::string("PLAY  ") + BRK_PLAY_NAMES[m ? m->playMode : 0]; };
		play->count = []() { return (int) NUM_BRK_PLAY; };
		play->current = [=]() { return m ? m->playMode : 0; };
		play->item = [](int i) { return std::string(BRK_PLAY_TEXT[i]); };
		play->choose = [=](int i) {
			if (m)
				m->playMode = i;
		};
		HHField* mix = at<FitField>(cbl::MIX);
		mix->value = [=]() { return std::string("MIX  ") + BRK_MIX_NAMES[m ? m->mixMode : 0]; };
		mix->count = []() { return (int) NUM_BRK_MIX; };
		mix->current = [=]() { return m ? m->mixMode : 0; };
		mix->item = [](int i) {
			return std::string(i == 0 ? "Layer with kit (GENRA CHOP's triggers play on)" : "Replace kit (its triggers rest where the break plays)");
		};
		mix->choose = [=](int i) {
			if (m)
				m->mixMode = i;
		};
		// the waveform and its row
		BrkWave* wave = at<BrkWave>(cbl::WAVE);
		wave->m = m;
		wave->open = [=]() {
			if (big && shade) {
				shade->show();
				big->show();
			}
		};
		HHButton* load = button(cbl::LOAD, "LOAD BREAK", C_YELLOW, [=]() {
			if (m)
				m->loadBreak();
		});
		load->textCol = C_YELLOWINK;
		HHField* cm = at<FitField>(cbl::CMODE);
		cm->light = true; // dark mode: light grey (Transient, 14 Dec 2026)
		cm->value = [=]() { int c = m ? m->chopMode : 0; return std::string(c == CM_TRANSIENT ? "Trans" : CHOP_MODES[c]); };  // short in the field, full in the menu
		cm->count = []() { return (int) NUM_CHOP_MODES; };
		cm->current = [=]() { return m ? m->chopMode : 0; };
		cm->item = [](int i) { return std::string(i == 0 ? "Transient (on the hits)" : "Equal (parts of the same length)"); };
		cm->choose = [=](int i) {
			if (!m || i == m->chopMode)
				return;
			m->chopMode = i;
			m->recut();
		};
		BrkBpm* bb = at<BrkBpm>(cbl::WBPM);
		bb->m = m;
		button(cbl::WX2, "x2", GREY, [=]() {
			if (m)
				m->mulBy(2.f);
		});
		button(cbl::WD2, "/2", GREY, [=]() {
			if (m)
				m->mulBy(0.5f);
		});
		// LOOP FIX (2.22.0): a clean loop of whole bars from the break; START / END move its ends (middle: automatic)
		HHButton* fix = button(cbl::LOOPFIX, "LOOP FIX", GREY, [=]() {
			if (!m)
				return;
			m->fixOn = !m->fixOn;
			m->refix();
		});
		fix->colOf = [=]() { return m && m->fixOn ? nvgRGB(0x3f, 0x9a, 0x4e) : GREY; };
		fix->lit = [=]() { return m && m->fixOn; };
		HHField* fb = at<FitField>(cbl::LBARS);
		fb->value = [=]() {
			int b = m ? m->fixBars : 2;
			return string::f("%d BAR%s", b, b == 1 ? "" : "S");
		};
		fb->count = []() { return 4; };
		fb->current = [=]() {
			int b = m ? m->fixBars : 2;
			return b <= 1 ? 0 : b == 2 ? 1 : b == 4 ? 2 : 3;
		};
		fb->item = [](int i) {
			int b = ChopBreak::fixBarsOf(i);
			return string::f("%d bar%s (the loop's length, from the tempo)", b, b == 1 ? "" : "s");
		};
		fb->choose = [=](int i) {
			if (!m || ChopBreak::fixBarsOf(i) == m->fixBars)
				return;
			m->fixBars = ChopBreak::fixBarsOf(i);
			if (m->fixOn)
				m->refix();
		};
		knobS(cbl::LSTART, M::LSTART_PARAM);
		knobS(cbl::LEND, M::LEND_PARAM);
		knobS(cbl::CHOPSK, M::CHOPS_PARAM);
		// 2.24.0 STRETCH / SLICE (the shown slot) and the slots A-H
		// 2.31.0: WARP and STRETCH / SLICE in one field (with more than one break, WARP is on anyway)
		HHField* str = at<FitField>(cbl::WSTR);
		auto wmode = [=]() { return !m ? 0 : m->slotSlice[m->cur] ? 2 : m->warpEff(m->cur) ? 1 : 0; };
		str->value = [=]() {
			static const char* const N[3] = {"WARP OFF", "STRETCH", "SLICE"};
			return std::string(N[wmode()]);
		};
		str->count = []() { return 3; };
		str->current = [=]() { return wmode(); };
		str->item = [](int i) {
			return std::string(i == 0 ? "Warp off (the break at its own tempo; with two breaks or more: always warped)"
			                          : i == 1 ? "Stretch (the break stretched to the tempo)"
			                                   : "Slice (only its hits moved, not stretched: gaps when slower)");
		};
		str->choose = [=](int i) {
			if (!m)
				return;
			if ((i == 2) != m->slotSlice[m->cur])
				m->toggleSlice();
			if (i == 0 && m->warpOn)
				m->toggleWarp();
			if (i == 1 && !m->warpEff(m->cur))
				m->toggleWarp();
		};
		const float* SL[SLOTS] = {cbl::SLOT0, cbl::SLOT1, cbl::SLOT2, cbl::SLOT3, cbl::SLOT4, cbl::SLOT5, cbl::SLOT6, cbl::SLOT7};
		for (int i = 0; i < SLOTS; i++) {
			static const char* const SLN[SLOTS] = {"A", "B", "C", "D", "E", "F", "G", "H"};
			HHButton* b = button(SL[i], SLN[i], GREY, [=]() {
				if (m)
					m->selectSlot(i);
			});
			b->colOf = [=]() {
				if (!m)
					return i == 0 ? C_LCD : GREY;
				return i == m->cur ? C_LCD : m->slotUsed[i] ? nvgRGB(0x4f, 0x6a, 0x3c) : GREY;
			};
			b->textColOf = [=]() { return m && i == m->cur ? C_LCDINK : C_CREAM; };
			b->rightMenu = [=](ui::Menu* mn) {
				if (!m)
					return;
				mn->addChild(createMenuLabel(string::f("Break %c: click shows it (LOAD BREAK loads into it)", 'A' + i)));
				mn->addChild(createMenuItem("Empty this slot", "", [=]() { m->clearSlot(i); }, !m->slotUsed[i]));
			};
		}
		// the pads: tap = play; with a voice waiting = that voice plays this chop
		const float* PD[16] = {cbl::PAD0, cbl::PAD1, cbl::PAD2, cbl::PAD3, cbl::PAD4, cbl::PAD5, cbl::PAD6, cbl::PAD7,
		                       cbl::PAD8, cbl::PAD9, cbl::PAD10, cbl::PAD11, cbl::PAD12, cbl::PAD13, cbl::PAD14, cbl::PAD15};
		for (int i = 0; i < 16; i++) {
			BrkPad* p = at<BrkPad>(PD[i]);
			p->m = m;
			p->idx = i < 8 ? i + 8 : i - 8; // the top row 9-16, the bottom row 1-8 (pad 1 bottom left, as on an MPC)
			p->clicked = [=](int pad) {
				if (!m)
					return;
				if (selVoice >= 0) {
					m->voicePad[selVoice] = pad;
					selVoice = -1;
				}
				m->queuePad(pad);
			};
		}
		const float* VS[8] = {cbl::VSEL0, cbl::VSEL1, cbl::VSEL2, cbl::VSEL3, cbl::VSEL4, cbl::VSEL5, cbl::VSEL6, cbl::VSEL7};
		const float* VL[8] = {cbl::VLVL0, cbl::VLVL1, cbl::VLVL2, cbl::VLVL3, cbl::VLVL4, cbl::VLVL5, cbl::VLVL6, cbl::VLVL7};
		for (int c = 0; c < DRUMS; c++) {
			int v = DRUM_AT[c];
			VoiceButton* b = at<VoiceButton>(VS[c]);
			b->col = c;
			b->text = VNAME[c];
			b->fontSize = 7.5f;
			b->act = [=]() { selVoice = selVoice == v ? -1 : v; };
			b->colOf = [=]() {
				if (!m)
					return GREY;
				if (selVoice == v)
					return VCOL[c];
				return m->muted(v) ? nvgRGB(0x7a, 0x2e, 0x22) : GREY;
			};
			b->textColOf = [=]() { return selVoice == v ? nvgRGB(0x1e, 0x1d, 0x1c) : C_CREAM; };
			b->lit = [=]() { return selVoice == v; };
			b->rightMenu = [=](ui::Menu* mn) {
				if (!m)
					return;
				mn->addChild(createMenuLabel(string::f("%s: tap it, then a pad (that chop plays it)", VNAME[c])));
				mn->addChild(createCheckMenuItem("Mute", "", [=]() { return m->muted(v); }, [=]() { m->muteMask ^= 1u << v; }));
				mn->addChild(createSubmenuItem("Chop", m->voicePad[v] >= 0 ? std::to_string(m->voicePad[v] + 1) : "none", [=](ui::Menu* sub) {
					sub->addChild(createCheckMenuItem("None", "", [=]() { return m->voicePad[v] < 0; }, [=]() { m->voicePad[v] = -1; }));
					const ChopSet* cs = m->uiChops.load();
					int n = cs ? std::min(cs->info.count, BRK_PADS) : 0;
					for (int p = 0; p < n; p++)
						sub->addChild(createCheckMenuItem(string::f("Chop %d", p + 1), "", [=]() { return m->voicePad[v] == p; },
						                                  [=]() { m->voicePad[v] = p; }));
				}));
				mn->addChild(createMenuItem("All voices found again (from the sound)", "", [=]() {
					if (const ChopSet* cs = m->uiChops.load())
						brkAssign(*cs, m->voicePad);
				}));
			};
			knobS(VL[c], M::VLVL_PARAM + c);
		}
		// PATTERN
		HHButton* lk = button(cbl::LOCK, "LOCK", C_GRAPH, [=]() {
			if (m)
				m->lock = !m->lock;
		});
		lk->lit = [=]() { return m && m->lock; };
		button(cbl::UNDO, "UNDO", C_GRAPH, [=]() {
			if (m)
				m->reqUndo = true;
		});
		button(cbl::CLEAR, "CLEAR", C_GRAPH, [=]() {
			if (m)
				m->reqClear = true;
		});
		button(cbl::COPY, "COPY", C_GRAPH, [=]() {
			if (!m)
				return;
			m->copyPattern();
			say("pattern copied");
		});
		button(cbl::PASTE, "PASTE", C_GRAPH, [=]() {
			if (!m)
				return;
			say(m->pastePattern() ? "pattern pasted" : "nothing copied yet");
		});
		button(cbl::SAVE, "SAVE", C_GRAPH, [=]() {
			if (m)
				say(m->saveChops());
		});
		HHButton* roll = button(cbl::ROLL, "ROLL", C_RED, [=]() {
			if (m)
				m->rollHeld = true;
		});
		roll->release = [=]() {
			if (m)
				m->rollHeld = false;
		};
		roll->fontSize = 11.f;
		roll->lit = [=]() { return m && m->rollHeld; };
		RateDisp* rd = at<RateDisp>(cbl::RDISP);
		rd->m = m;
		knobB(cbl::MRATE, M::RATE_PARAM);
		// MANGLE
		knobB(cbl::M0, M::PITCH_PARAM);
		knobB(cbl::M1, M::DECAY_PARAM);
		knobB(cbl::M2, M::STUTTER_PARAM);
		knobB(cbl::M3, M::SHUFFLE_PARAM);
		button(cbl::MNEW, "NEW", C_RED, [=]() {
			if (m)
				m->reqNew = true; // the button rolls even with LOCK (LOCK holds against NEW ALL and the parts)
		});
		HHButton* rev = button(cbl::MREV, "REVERSE", GREY, [=]() {
			if (m)
				m->reverseOn = !m->reverseOn;
		});
		rev->colOf = [=]() { return m && m->reverseOn ? C_RED : GREY; };
		// 2.24.0 PERFORM: the gestures (hold), MORPH, AUTO-CUT, PUNCH, SNARE VARY, PRINT
		const float* GS[NUM_GESTURES] = {cbl::GEST0, cbl::GEST1, cbl::GEST2, cbl::GEST3, cbl::GEST4, cbl::GEST5, cbl::GEST6, cbl::GEST7, cbl::GEST8, cbl::GEST9};
		static const char* const GN[NUM_GESTURES] = {"REPEAT", "REARRANGE", "REVERSE", "TAPE STOP", "HALF", "GATE", "LOOP", "LP", "HP", "TUNE"};
		for (int g = 0; g < NUM_GESTURES; g++) {
			HHButton* b = button(GS[g], GN[g], GREY, [=]() {
				if (m)
					m->push(64 + g, 100);
			});
			b->release = [=]() {
				if (m)
					m->push(64 + g, 0);
			};
			b->fontSize = 7.5f;
			b->colOf = [=]() { return m && (m->gestHeld.load() >> g) & 1 ? C_RED : GREY; };
			b->lit = [=]() { return m && (m->gestHeld.load() >> g) & 1; };
		}
		auto gestField = [&](const float* rc, std::atomic<int> M::*what, const char* const* names, int n) {
			HHField* f = at<GestField>(rc);
			f->value = [=]() { return std::string(names[m ? (m->*what).load() : (what == &M::tapeLen ? 3 : what == &M::loopLen ? 1 : 0)]); };
			f->count = [=]() { return n; };
			f->current = [=]() { return m ? (m->*what).load() : 0; };
			f->item = [=](int i) { return std::string(names[i]); };
			f->choose = [=](int i) {
				if (m)
					(m->*what) = i;
			};
		};
		gestField(cbl::REPF, &M::repeatPat, REPEAT_NAMES, NUM_REPEATS);
		gestField(cbl::REAF, &M::rearrPat, REARRANGE_NAMES, NUM_REARRANGES);
		gestField(cbl::TAPF, &M::tapeLen, GEST_LEN_NAMES, NUM_GEST_LENS);
		gestField(cbl::LOOF, &M::loopLen, GEST_LEN_NAMES, NUM_GEST_LENS);
		knobB(cbl::PMORPH, M::MORPH_PARAM);
		knobB(cbl::PCUT, M::CUT_PARAM);
		knobB(cbl::PPUNCH, M::PUNCH_PARAM);
		HHButton* sv = button(cbl::PSNR, "SNARE VARY", GREY, [=]() {
			if (m)
				m->snareVary = !m->snareVary;
		});
		sv->colOf = [=]() { return m && m->snareVary ? C_RED : GREY; };
		sv->lit = [=]() { return m && m->snareVary; };
		HHButton* pr = button(cbl::PPRINT, "PRINT", C_YELLOW, [=]() {
			if (m)
				m->startPrint();
		});
		pr->textCol = C_YELLOWINK;
		pr->colOf = [=]() { return m && m->printState.load() ? C_RED : C_YELLOW; };
		pr->textColOf = [=]() { return m && m->printState.load() ? C_CREAM : C_YELLOWINK; };
		// jacks
		auto in = [&](const float* p, int id) { addInput(createInputCentered<PJ301MPort>(Vec(p[0], p[1]), m, id)); };
		auto out = [&](const float* p, int id) { addOutput(createOutputCentered<PJ301MPort>(Vec(p[0], p[1]), m, id)); };
		in(cbl::CLK_IN, M::CLK_INPUT);
		in(cbl::RST_IN, M::RST_INPUT);
		const float* TI[8] = {cbl::TRIG0_IN, cbl::TRIG1_IN, cbl::TRIG2_IN, cbl::TRIG3_IN, cbl::TRIG4_IN, cbl::TRIG5_IN, cbl::TRIG6_IN, cbl::TRIG7_IN};
		const float* VO[8] = {cbl::V0_OUT, cbl::V1_OUT, cbl::V2_OUT, cbl::V3_OUT, cbl::V4_OUT, cbl::V5_OUT, cbl::V6_OUT, cbl::V7_OUT};
		for (int c = 0; c < DRUMS; c++) {
			in(TI[c], M::TRIG_INPUT + c);
			out(VO[c], M::VOICE_OUTPUT + c);
		}
		in(cbl::PITCH_IN, M::PITCH_INPUT);
		in(cbl::STUT_IN, M::STUT_INPUT);
		in(cbl::ROLL_IN, M::ROLL_INPUT);
		in(cbl::NEW_IN, M::NEW_INPUT);
		in(cbl::MORPH_IN, M::MORPH_INPUT);
		in(cbl::CUT_IN, M::CUT_INPUT);
		in(cbl::GEST_IN, M::GEST_INPUT);
		out(cbl::OUTL_OUT, M::MIXL_OUTPUT);
		out(cbl::OUTR_OUT, M::MIXR_OUTPUT);
	}

	/** GENRA CHOP: chosen in the menu, else next to it (or one GENRA CHOP module further: GRID, ABLAUF, FX), else the
	 *  only one in the patch. */
	void findHost(ChopBreak* m) {
		GenraChop* found = nullptr;
		if (m->linkedId >= 0) {
			Module* x = APP->engine->getModule(m->linkedId);
			if (x && x->model == modelGenraChop)
				found = static_cast<GenraChop*>(x);
		}
		if (!found) {
			Module* side[2] = {m->leftExpander.module, m->rightExpander.module};
			for (int k = 0; k < 2 && !found; k++) {
				Module* x = side[k];
				if (!x)
					continue;
				if (x->model == modelGenraChop)
					found = static_cast<GenraChop*>(x);
				else if (x->model == modelChopGrid || x->model == modelChopFx) {
					Module* y = k == 0 ? x->leftExpander.module : x->rightExpander.module;
					if (y && y->model == modelGenraChop)
						found = static_cast<GenraChop*>(y);
				}
			}
		}
		if (!found && m->linkedId < 0) {
			ChopRegistry& reg = ChopRegistry::get();
			std::lock_guard<std::mutex> lk(reg.m);
			if (reg.all.size() == 1)
				found = reg.all[0];
		}
		if (found != m->host.load()) {
			m->host = found;
			m->hostChanged = true;
		}
	}

	void onPathDrop(const PathDropEvent& e) override {
		ChopBreak* m = dynamic_cast<ChopBreak*>(module);
		if (m && !e.paths.empty()) {
			m->loadPath(e.paths[0]);
			e.consume(this);
		}
	}

	void step() override {
		if (!big) { // the big waveform window and its shade, last: above the panel's controls and jacks
			ChopBreak* bm = dynamic_cast<ChopBreak*>(module);
			shade = new BrkShade();
			shade->box = Rect(Vec(0, 0), box.size);
			shade->hide();
			addChild(shade);
			big = new BrkBig();
			big->m = bm;
			big->shade = shade;
			big->box = Rect(Vec(6.f, 86.f), Vec(box.size.x - 12.f, 192.f));
			big->hide();
			addChild(big);
			shade->big = big;
		}
		learn.step();
		if (!mapDone && module) { // MIDI-MAP: the buttons and fields get their params (the panel is built by now)
			if (ChopBreak* mm = dynamic_cast<ChopBreak*>(module))
				mapCtls(this, mm, ChopBreak::BTN_PARAM, MAP_BTNS, 21, ChopBreak::FLD_PARAM, MAP_FLDS, 3, &mm->mapCode);
			if (ChopBreak* mm = dynamic_cast<ChopBreak*>(module))
				mapCtls(this, mm, ChopBreak::LFIX_BTN_PARAM, FIX_BTNS, 1, ChopBreak::LBARS_FLD_PARAM, FIX_FLDS, 1, &mm->mapCode);
			if (ChopBreak* mm = dynamic_cast<ChopBreak*>(module))
				mapCtls(this, mm, ChopBreak::PERF_BTN_PARAM, PERF_BTNS, NUM_PERF_BTNS, ChopBreak::PERF_FLD_PARAM, PERF_FLDS, 1, &mm->mapCode);
			if (ChopBreak* mm = dynamic_cast<ChopBreak*>(module))
				mapCtls(this, mm, ChopBreak::SLOT2_BTN_PARAM, SLOT2_BTNS, 4, 0, nullptr, 0, &mm->mapCode);
			if (ChopBreak* mm = dynamic_cast<ChopBreak*>(module))
				mapCtls(this, mm, ChopBreak::GEST2_BTN_PARAM, GEST2_BTNS, 2, ChopBreak::GEST2_FLD_PARAM, GEST2_FLDS, 4, &mm->mapCode);
			if (module)
				learnCtls();
			mapDone = true;
		}
		if (ChopBreak* m = dynamic_cast<ChopBreak*>(module)) {
			m->collectTrash();
			findHost(m);
			// 2.24.0 the grid's requests (from the audio thread) and PRINT
			int sq = m->uiSlotReq.exchange(-1);
			if (sq >= 0)
				m->selectSlot(sq);
			uint32_t rq = m->uiReq.exchange(0);
			if (rq & ChopBreak::UR_WARP)
				m->toggleWarp();
			if (rq & ChopBreak::UR_X2)
				m->mulBy(2.f);
			if (rq & ChopBreak::UR_D2)
				m->mulBy(0.5f);
			if (rq & ChopBreak::UR_SLICE)
				m->toggleSlice();
			if (rq & ChopBreak::UR_FIX) {
				m->fixOn = !m->fixOn;
				m->refix();
			}
			if (rq & ChopBreak::UR_PRINT)
				m->startPrint();
			if (m->printState.load() == 3)
				say(m->finishPrint());
			else if (m->printState.load() == 1 && noteTime <= 0.f)
				say("PRINT: waits for bar 1");
			else if (m->printState.load() == 2 && noteTime <= 0.f)
				say("PRINT: recording...");
			m->hirnStep();
			if (m->warpPending && !m->loader->busy)
				m->rewarp();
			// WARP follows the tempo: when it rests a moment on a new one, the break is warped again (all slots)
			if (m->warpEff(m->cur) && m->uiChops.load()) {
				float now = m->bpmNow();
				if (std::fabs(now - m->warpFor) > 0.05f) {
					if (std::fabs(now - warpSeen) > 0.01f) {
						warpSeen = now;
						warpRest = 0.4f;
					}
					else if (warpRest > 0.f) {
						warpRest -= APP->window->getLastFrameDuration();
						if (warpRest <= 0.f && !m->loader->busy) {
							m->rewarp();
							m->reloadOthers(true);
						}
						else if (warpRest <= 0.f)
							warpRest = 0.1f;
					}
				}
			}
			// LOOP FIX: START / END, when they rest a moment on a new place, the break is read and fixed anew
			float fs = m->params[ChopBreak::LSTART_PARAM].getValue(), fe = m->params[ChopBreak::LEND_PARAM].getValue();
			if (fs != fixSeenS || fe != fixSeenE) {
				if (fixSeenS > -9.f)
					fixRest = 0.4f;
				fixSeenS = fs;
				fixSeenE = fe;
			}
			if (fixRest > 0.f) {
				fixRest -= APP->window->getLastFrameDuration();
				if (fixRest <= 0.f && m->loader->busy)
					fixRest = 0.1f;
				else if (fixRest <= 0.f && m->fixOn)
					m->refix();
			}
			// CHOPS: when it rests a moment on a new number, the break is cut anew
			int want = m->chopsWanted();
			if (want != chopsSeen) {
				if (chopsSeen >= 0)
					chopsRest = 0.35f;
				chopsSeen = want;
			}
			if (chopsRest > 0.f) {
				chopsRest -= APP->window->getLastFrameDuration();
				if (chopsRest <= 0.f && m->loader->busy)
					chopsRest = 0.1f;
				else if (chopsRest <= 0.f && want != m->cutCount)
					m->recut();
			}
		}
		if (noteTime > 0.f) {
			noteTime -= APP->window->getLastFrameDuration();
			if (noteTime <= 0.f && lcd)
				lcd->note.clear();
		}
		else if (selVoice >= 0 && lcd)
			lcd->note = string::f("%s: TAP THE PAD IT PLAYS", VNAME[colOf(selVoice)]);
		else if (lcd)
			lcd->note.clear();
		ModuleWidget::step();
	}

	void appendContextMenu(Menu* menu) override {
		ChopBreak* m = dynamic_cast<ChopBreak*>(module);
		if (!m)
			return;
		learn.appendModuleMenu(menu, [=](const std::string& s) { say(s); }); // 2.8: the own MIDI learn
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("Break"));
		menu->addChild(createMenuItem("Load break…", "", [=]() { m->loadBreak(); }));
		menu->addChild(createMenuItem("Its own break (GENRA FUNK BREAK)", "", [=]() { m->ownBreak(); }));
		menu->addChild(createMenuItem("Chop folder…", "", []() { hhx::pickChopFolder(); }));
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("PERFORM"));
		menu->addChild(createCheckMenuItem("Gestures at once (else on the next 16th)", "", [=]() { return m->instantGest.load(); },
		                                   [=]() { m->instantGest = !m->instantGest; }));
		menu->addChild(createSubmenuItem("MIDI input (notes 36-99 as the Launchpad grid, CC 1: gesture rate)", "",
		                                 [=](Menu* sub) { app::appendMidiMenu(sub, &m->midiIn); }));
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("Connection"));
		menu->addChild(createCheckMenuItem("Automatic (GENRA CHOP next to it, or the only one)", "", [=]() { return m->linkedId < 0; },
		                                   [=]() { m->linkedId = -1; }));
		menu->addChild(createSubmenuItem("Connect to…", "", [=](Menu* sub) {
			int n = 0;
			for (int64_t id : APP->engine->getModuleIds()) {
				Module* x = APP->engine->getModule(id);
				if (!x || x->model != modelGenraChop)
					continue;
				n++;
				GenraChop* c = static_cast<GenraChop*>(x);
				sub->addChild(createCheckMenuItem(string::f("GENRA CHOP #%d (%s)", n, c->style().name), "",
				                                  [=]() { return m->linkedId == id; }, [=]() { m->linkedId = id; }));
			}
			if (!n)
				sub->addChild(createMenuLabel("No GENRA CHOP in the patch"));
		}));
		menu->addChild(createMenuItem("Undo steps", string::f("%d", m->undoCount.load()), []() {}));
	}
};

Model* modelChopBreak = genraModel<ChopBreak, ChopBreakWidget>("GenraChopBreak");
