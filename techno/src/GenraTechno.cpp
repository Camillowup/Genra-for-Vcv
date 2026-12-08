// SPDX-License-Identifier: GPL-3.0-only
// GENRA TECHNO, the main module (see TechnoModule.hpp).
#include "TechnoModule.hpp"
#include "TechnoUI.hpp"
#include "GenraTechnoLayout.hpp"
#include "MidiFolder.hpp"
#include "../../shared/src/GenreMatch.hpp"
#include <algorithm>
#include <cmath>

using namespace tg;
namespace L = genratechno_layout;

// the buttons MIDI-MAP can press (BTN_PARAM + i; only ever append)
static const tui::BtnDef BTNS[] = {
    {L::BTN_PLAY, "PLAY"},
    {L::BTN_STOP, "STOP"},
    {L::BTN_BUILD, "BUILD"},
    {L::BTN_DROP, "DROP"},
    {L::BTN_BREAK, "BREAK"},
    {L::BTN_FILL, "FILL"},
    {L::BTN_NEWALL, "NEW ALL"},
    {L::BTN_MUTATE, "MUTATE"},
    {L::BTN_LOCKALL, "LOCK ALL"},
    {L::BTN_UNDO, "UNDO"},
    {L::BTN_NEW0, "NEW DRUMS"},
    {L::BTN_NEW1, "NEW BASS"},
    {L::BTN_NEW2, "NEW STAB"},
    {L::BTN_NEW3, "NEW LEAD"},
    {L::BTN_NEW4, "NEW ATMO"},
    {L::BTN_LOCK0, "LOCK DRUMS"},
    {L::BTN_LOCK1, "LOCK BASS"},
    {L::BTN_LOCK2, "LOCK STAB"},
    {L::BTN_LOCK3, "LOCK LEAD"},
    {L::BTN_LOCK4, "LOCK ATMO"},
    {L::BTN_MUTE0, "MUTE DRUMS"},
    {L::BTN_MUTE1, "MUTE BASS"},
    {L::BTN_MUTE2, "MUTE STAB"},
    {L::BTN_MUTE3, "MUTE LEAD"},
    {L::BTN_MUTE4, "MUTE ATMO"},
    {L::BTN_PREV, "PREV"},
    {L::BTN_NEXT, "NEXT"},
    {L::BTN_MAIN, "PATTERN"},
    {L::BTN_SONGMODE, "LIVE SONG"},
};
static const int NUM_BTNS = (int) (sizeof(BTNS) / sizeof(BTNS[0]));
// the fields MIDI-MAP can turn through (FLD_PARAM + i; only ever append)
static const tui::BtnDef FLDS[] = {
    {L::F_STYLE, "STYLE"}, {L::F_KEY, "KEY"}, {L::F_SCALE, "SCALE"}, {L::F_FEEL, "FEEL"}, {L::F_BUILD, "BUILD"},
    {L::F_TYPE0, "DRUMS TYPE"}, {L::F_TYPE1, "BASS TYPE"}, {L::F_TYPE2, "STAB TYPE"}, {L::F_TYPE3, "MOTIF"}, {L::F_TYPE4, "ATMO TYPE"},
};
static const int NUM_FLDS = (int) (sizeof(FLDS) / sizeof(FLDS[0]));

// ================================================================ the registry and the links
namespace techno_registry {
static std::mutex mx;
static std::vector<GenraTechno*> mains;
static std::vector<TechnoLink*> links;
static std::atomic<uint32_t> ep{0};
uint32_t epoch() { return ep.load(); }
void add(GenraTechno* g) {
	std::lock_guard<std::mutex> lk(mx);
	mains.push_back(g);
}
void remove(GenraTechno* g) {
	std::lock_guard<std::mutex> lk(mx);
	mains.erase(std::remove(mains.begin(), mains.end(), g), mains.end());
	ep++;
	for (TechnoLink* l : links)
		if (l->main.load() == g)
			l->main.store(nullptr);
}
std::vector<GenraTechno*> all() {
	std::lock_guard<std::mutex> lk(mx);
	return mains;
}
static void addLink(TechnoLink* l) {
	std::lock_guard<std::mutex> lk(mx);
	links.push_back(l);
}
static void removeLink(TechnoLink* l) {
	std::lock_guard<std::mutex> lk(mx);
	links.erase(std::remove(links.begin(), links.end(), l), links.end());
}
} // namespace techno_registry

TechnoLink::TechnoLink() { techno_registry::addLink(this); }
TechnoLink::~TechnoLink() { techno_registry::removeLink(this); }

void TechnoLink::uiStep(float dt) {
	timer -= dt;
	if (timer > 0.f)
		return;
	timer = 0.5f;
	GenraTechno* want = nullptr;
	std::vector<GenraTechno*> all = techno_registry::all();
	for (GenraTechno* g : all)
		if (wantId < 0 || g->id == wantId) {
			want = g;
			break;
		}
	// the one picked is gone (deleted, or a patch from elsewhere): the first there is, and say so
	fellBack = !want && wantId >= 0 && !all.empty();
	if (fellBack)
		want = all.front();
	if (want != main.load())
		main.store(want);
}

void TechnoLink::appendMenu(ui::Menu* menu) {
	menu->addChild(new ui::MenuSeparator);
	menu->addChild(createSubmenuItem("Connect to", "", [=](ui::Menu* sub) {
		sub->addChild(createCheckMenuItem("Automatic (the first GENRA TECHNO)", "", [=]() { return wantId < 0; },
		                                  [=]() {
			                                  wantId = -1;
			                                  timer = 0.f;
		                                  }));
		int n = 0;
		for (GenraTechno* g : techno_registry::all()) {
			int64_t id = g->id;
			sub->addChild(createCheckMenuItem(string::f("GENRA TECHNO #%d", ++n), "", [=]() { return wantId == id; },
			                                  [=]() {
				                                  wantId = id;
				                                  timer = 0.f;
			                                  }));
		}
	}));
}
void TechnoLink::toJson(json_t* root) { json_object_set_new(root, "link", json_integer(wantId)); }
void TechnoLink::fromJson(json_t* root) {
	if (json_t* j = json_object_get(root, "link"))
		wantId = json_integer_value(j);
}

// ================================================================ the module
void songConfig(GenraTechno* g, int first); // TechnoAblauf.cpp: ABLAUF's params, on GENRA TECHNO

GenraTechno::GenraTechno() {
	config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
	// Umbau 2026: the pages and the page SONG (ABLAUF's params; TechnoAblauf.cpp: songConfig)
	configSwitch(PAGE_PARAM, 0.f, 1.f, 0.f, "Page", {"MAIN", "SONG"});
	paramQuantities[PAGE_PARAM]->randomizeEnabled = false;
	songConfig(this, S_ROW_PARAM);
	configButton(UPART_PARAM, "UNDO PART (the pad the last part key made is empty again, 6 steps; for MIDI-MAP)");
	paramQuantities[UPART_PARAM]->randomizeEnabled = false;
	configButton(CSONG_PARAM, "CLEAR SONG (all pads and the song list empty; UNDO brings them back; for MIDI-MAP)");
	paramQuantities[CSONG_PARAM]->randomizeEnabled = false;
	configButton(S_LIVE_PARAM, "SONG page: LIVE (as LIVE SONG; for MIDI-MAP)");
	paramQuantities[S_LIVE_PARAM]->randomizeEnabled = false;
	configInput(NEXT_INPUT, "Next song row (trigger, at the next bar)");
	configInput(PADCV_INPUT, "Pattern pad CV (0..10 V: pads 1..64, PATT mode)");
	configInput(ROWCV_INPUT, "Song row CV (0..10 V over all the rows)");
	configOutput(END_OUTPUT, "End of the song (trigger)");
	configOutput(ROW_OUTPUT, "New song row (trigger)");
	configOutput(PART_OUTPUT, "Part (0 V intro, 1 groove, 2 build, 3 drop, 4 break, 5 outro)");
	configOutput(SBUILD_OUTPUT, "Build (gate)");
	configOutput(SDROP_OUTPUT, "Drop (trigger)");
	configOutput(PHRASE_OUTPUT, "Phrase (a trigger every 8 bars)");
	static_assert(sizeof(BTNS) / sizeof(BTNS[0]) == 29, "BTN_PARAM count");
	tui::configButtons(this, BTN_PARAM, BTNS, NUM_BTNS);
	static_assert(sizeof(FLDS) / sizeof(FLDS[0]) == 10, "FLD_PARAM count");
	tui::configSelects(this, FLD_PARAM, FLDS, NUM_FLDS);
	configButton(MODETGL_PARAM, "PATTERN / LIVE SONG (for a controller: each press switches between the two)");
	paramQuantities[MODETGL_PARAM]->randomizeEnabled = false;
	configParam(BPM_PARAM, 60.f, 200.f, 132.f, "Tempo", " BPM");
	configParam(SWING_PARAM, 50.f, 66.f, 51.f, "Swing", " %");
	configParam(ENERGY_PARAM, 0.f, 1.f, 0.6f, "Energy", " %", 0.f, 100.f);
	configParam(EVOLVE_PARAM, 0.f, 1.f, 0.2f, "Evolve (a small change every 8 bars)", " %", 0.f, 100.f);
	configParam(LENGTH_PARAM, 2.f, 12.f, 6.f, "Song length (LIVE)", " min");
	// Randomize leaves tempo and song length alone (a random tempo is no sound)
	paramQuantities[BPM_PARAM]->randomizeEnabled = false;
	paramQuantities[LENGTH_PARAM]->randomizeEnabled = false;
	static const char* const flav[5] = {"Groove (swing feel, ghosts)", "Acid (slides and accents)", "Dub (echo hits)",
	                                    "Loop (length of the loop)", "Move (the MOD output)"};
	for (int t = 0; t < NUM_TRACKS; t++) {
		configParam(DENS_PARAM + t, 0.f, 1.f, 0.5f, std::string(TRACK_NAMES[t]) + " density", " %", 0.f, 100.f);
		configParam(FLAV_PARAM + t, 0.f, 1.f, 0.5f, std::string(TRACK_NAMES[t]) + " " + flav[t], " %", 0.f, 100.f);
		configParam(LEN_PARAM + t, 0.f, 64.f, 0.f, std::string(TRACK_NAMES[t]) + " loop length (0: the pattern's)", " 16ths");
		paramQuantities[LEN_PARAM + t]->snapEnabled = true;
		paramQuantities[LEN_PARAM + t]->randomizeEnabled = false; // (a random loop length scrambles the pattern)
	}
	// MOTIV (2.2.0) in place of the LEAD
	paramQuantities[DENS_PARAM + T_LEAD]->name = "MOTIV density";
	paramQuantities[FLAV_PARAM + T_LEAD]->name = "Lead loop (off the panel since 2.2.0: MOTIV)";
	paramQuantities[LEN_PARAM + T_LEAD]->name = "Lead loop length (off the panel since 2.2.0: MOTIV)";
	configParam(MOTIV_VARY_PARAM, 0.f, 1.f, 0.5f, "MOTIV vary (answer and sequence leave the motif)", " %", 0.f, 100.f);
	configParam(MOTIV_RANGE_PARAM, 0.f, 1.f, 0.5f, "MOTIV range", " %", 0.f, 100.f);
	configParam(MOTIV_OCT_PARAM, -2.f, 2.f, 0.f, "MOTIV octave");
	paramQuantities[MOTIV_OCT_PARAM]->snapEnabled = true;
	configSwitch(BARS_PARAM, 0.f, 1.f, 1.f, "Pattern length (BARS)", {"1 bar", "", "2 bars", "", "4 bars"});
	paramQuantities[BARS_PARAM]->snapEnabled = false;
	paramQuantities[BARS_PARAM]->randomizeEnabled = false;
	configInput(CLK_INPUT, "Clock (16ths)");
	configInput(RST_INPUT, "Reset");
	configInput(RUN_INPUT, "Run (trigger: start / stop; a gate in the right-click menu)");
	configInput(NEW_INPUT, "NEW ALL (trigger)");
	configInput(BUILD_INPUT, "BUILD (trigger)");
	configInput(DROP_INPUT, "DROP (trigger)");
	configInput(ENERGY_INPUT, "Energy CV (±5 V adds ±50 %)");
	configInput(EVOLVE_INPUT, "Evolve CV (±5 V adds ±50 %)");
	for (int v = 0; v < 8; v++)
		configOutput(DRUM_OUTPUT + v, std::string(DRUM_NAMES[v]) + " trigger (level = velocity)");
	configOutput(CLK_OUTPUT, "Clock (16ths)");
	configOutput(RST_OUTPUT, "Reset");
	configOutput(BAR_OUTPUT, "Bar (a trigger on every 1)");
	static const char* const mono[5] = {"V/OCT", "Gate", "Velocity", "Accent", "Slide"};
	for (int i = 0; i < 5; i++) {
		configOutput(BASS_OUTPUT + i, std::string("Bass ") + mono[i]);
		configOutput(LEAD_OUTPUT + i, std::string("Lead ") + mono[i]);
	}
	configOutput(STAB_OUTPUT + 0, "Stab V/OCT (poly 4)");
	configOutput(STAB_OUTPUT + 1, "Stab gate (poly 4)");
	configOutput(STAB_OUTPUT + 2, "Stab velocity");
	configOutput(ATMO_OUTPUT + 0, "Atmo V/OCT (poly 4)");
	configOutput(ATMO_OUTPUT + 1, "Atmo gate (poly 4)");
	configOutput(ATMO_OUTPUT + 2, "Atmo MOD (0..10 V, slow movement; MOVE knob)");
	configOutput(DUCK_OUTPUT, "Duck (10 V on every kick, falling: sidechain)");
	configOutput(RISE_OUTPUT, "Rise (0..10 V over a build)");
	songSeed = random::u32();
	motivSeed = random::u32();
	generate(pat, settings(), motivSeed);
	rebuildPlan();
	cur = plans[0].s[0];
	techno_registry::add(this);
	genralink::GenraInfo gi;
	gi.followPub = &followPub[0][0][0];
	gi.outputs = FOLLOW_OUTS;
	gi.stepPeriod = &stepPeriod;
	gi.song = &songPub;
	genralink::hub().addGenra(this, gi);
	song = songNew(this);
}

GenraTechno::~GenraTechno() {
	songDelete(song);
	song = nullptr;
	techno_registry::remove(this);
	genralink::hub().gone(this);
	delete incoming.exchange(nullptr);
	delete spent.exchange(nullptr);
	delete script.exchange(nullptr);
}

void GenraTechno::onRemove(const RemoveEvent& e) {
	techno_registry::remove(this);
	genralink::hub().gone(this);
}

void GenraTechno::onReset(const ResetEvent& e) {
	Module::onReset(e);
	style = 2;
	key = 9;
	scaleSel = -1;
	feelSel = -1;
	liveDj = false;
	forcedBuild = B_AUTO;
	for (int t = 0; t < NUM_TRACKS; t++) {
		typeSel[t] = -1;
		lock[t] = mute[t] = false;
	}
	motivSel = -1;
	motivNo = 1;
	for (int i = 0; i < 6; i++)
		motivPartDens[i] = 1.f;
	motivSeed = random::u32();
	Pattern p;
	generate(p, settings(), motivSeed);
	post(p, true);
	rebuildPlan();
}

GenraTechno::UndoState GenraTechno::snapshot() {
	UndoState s;
	s.pat = pat;
	s.style = style;
	s.key = key;
	s.scaleSel = scaleSel;
	s.feelSel = feelSel;
	for (int t = 0; t < NUM_TRACKS; t++)
		s.typeSel[t] = typeSel[t];
	s.bpm = params[BPM_PARAM].getValue();
	s.swing = params[SWING_PARAM].getValue();
	return s;
}
void GenraTechno::restore(const UndoState& s) {
	bool newPlan = s.style != style || std::fabs(s.bpm - params[BPM_PARAM].getValue()) > 4.f;
	style = s.style;
	key = s.key;
	scaleSel = s.scaleSel;
	feelSel = s.feelSel;
	for (int t = 0; t < NUM_TRACKS; t++)
		typeSel[t] = s.typeSel[t];
	params[BPM_PARAM].setValue(s.bpm);
	params[SWING_PARAM].setValue(s.swing);
	post(s.pat, true);
	pat = s.pat;
	if (newPlan)
		rebuildPlan();
	userEdit(s.pat);
}
void GenraTechno::pushUndo() {
	undoStack.push_back(snapshot());
	while (undoStack.size() > 40)
		undoStack.pop_front();
	redoStack.clear();
}
bool GenraTechno::undoStep() {
	if (undoStack.empty())
		return false;
	redoStack.push_back(snapshot());
	UndoState s = undoStack.back();
	undoStack.pop_back();
	restore(s);
	return true;
}
bool GenraTechno::redoStep() {
	if (redoStack.empty())
		return false;
	undoStack.push_back(snapshot());
	UndoState s = redoStack.back();
	redoStack.pop_back();
	restore(s);
	return true;
}

float GenraTechno::bpm() {
	if (inputs[CLK_INPUT].isConnected() && stepPeriod > 1.f)
		return 60.f * APP->engine->getSampleRate() / (stepPeriod * 4.f);
	return params[BPM_PARAM].getValue();
}

GenSettings GenraTechno::settings() {
	GenSettings g;
	g.style = style;
	g.key = key;
	g.energy = params[ENERGY_PARAM].getValue();
	for (int t = 0; t < NUM_TRACKS; t++) {
		g.dens[t] = params[DENS_PARAM + t].getValue();
		g.flavour[t] = params[FLAV_PARAM + t].getValue();
		g.len[t] = (int) params[LEN_PARAM + t].getValue();
		g.type[t] = typeSel[t];
	}
	g.mode = scaleSel;
	g.feel = feelSel;
	g.motivGroup = motivGroup();
	g.motivVary = params[MOTIV_VARY_PARAM].getValue();
	g.motivRange = params[MOTIV_RANGE_PARAM].getValue();
	g.motivOct = (int) std::round(params[MOTIV_OCT_PARAM].getValue());
	return g;
}

void GenraTechno::post(const Pattern& p, bool now) {
	Pattern* q = new Pattern(p);
	incomingNow = now;
	incomingPad = pubPad.load();
	delete incoming.exchange(q);
}

void GenraTechno::rebuildPlan() {
	std::vector<Section> s = planSong(style, params[LENGTH_PARAM].getValue(), params[BPM_PARAM].getValue(), songSeed,
	                                  forcedBuild, true, liveDj);
	int next = 1 - planCur.load();
	Plan& p = plans[next];
	p.n = (int) std::min<size_t>(s.size(), 96);
	for (int i = 0; i < p.n; i++)
		p.s[i] = s[i];
	planCur = next;
	updateView();
}

void GenraTechno::updateView() {
	std::lock_guard<std::mutex> lk(viewMx);
	view.sections.clear();
	SongScript* sc = script.load();
	if (sc) {
		view.sections = sc->rows;
		view.fromAblauf = true;
	}
	else {
		Plan& p = plans[planCur.load()];
		view.sections.assign(p.s, p.s + p.n);
		view.fromAblauf = false;
	}
}

// ---------------------------------------------------------------- the song (audio thread)
void GenraTechno::enterSection(const Section& s) {
	cur = s;
	secBar = 0;
	if (cur.part == P_DROP)
		dropsSoFar++;
	if (cur.part == P_BUILD)
		buildsSoFar++;
}

void GenraTechno::startSong(int fromRow) {
	songStep = 0;
	secBar = 0;
	inOv = false;
	dropsSoFar = buildsSoFar = 0;
	sinceTick = 0.f;
	phase = 1.f; // the first 16th at once
	SongScript* sc = script.load();
	if (sc && !sc->rows.empty()) {
		row = clamp(fromRow, 0, (int) sc->rows.size() - 1);
		const Section& s = sc->rows[row];
		if (s.pad < sc->pads.size())
			pat = sc->pads[s.pad], pubPad = s.pad;
		enterSection(s);
	}
	else {
		Plan& p = plans[planCur.load()];
		planIdx = 0;
		enterSection(p.n ? p.s[0] : Section());
	}
	wasSong = sc != nullptr;
	if (mainMode.load())
		enterMain();
	songStep = -1; // tick() adds one
	rstPulse.trigger(1e-3f);
}

void GenraTechno::enterMain() {
	// PATTERN (was MAIN): the pattern that plays, 8 bars, again and again: as a drop, or as the part of the ABLAUF pad
	// picked in PATT (BREAK 2 as a break). With ABLAUF's song (SONG): its first drop.
	SongScript* sc = script.load();
	Section s;
	s.part = P_DROP;
	int idx = 0;
	int lp = loopPart.load();
	if (!(sc && !sc->rows.empty()) && lp >= 0 && lp < NUM_PARTS) {
		Plan& p = plans[planCur.load()];
		for (int i = p.n - 1; i >= 0; i--)
			if (p.s[i].part == lp)
				idx = i, s = p.s[i];
		s.part = (uint8_t) lp;
		s.bars = 8;
		s.grow = 0;
		s.dropIdx = 0;
		if (lp == P_BUILD && s.build == BT_NONE)
			s.build = (uint8_t) (forcedBuild != B_AUTO ? forcedBuild : pickBuild(style, songSeed, -1, 0));
		planIdx = idx;
		inOv = false;
		mainIdx = idx;
		dropsSoFar = buildsSoFar = 0;
		enterSection(s);
		inMain = true;
		return;
	}
	if (sc && !sc->rows.empty()) {
		for (int i = (int) sc->rows.size() - 1; i >= 0; i--)
			if (sc->rows[i].part == P_DROP)
				idx = i;
		s = sc->rows[idx];
		row = idx;
		if (s.pad < sc->pads.size())
			pat = sc->pads[s.pad], pubPad = s.pad;
	}
	else {
		Plan& p = plans[planCur.load()];
		for (int i = p.n - 1; i >= 0; i--)
			if (p.s[i].part == P_DROP)
				idx = i;
		if (p.n)
			s = p.s[idx];
		planIdx = idx;
		inOv = false;
	}
	s.part = P_DROP;
	s.bars = 8;
	s.grow = 0;
	s.dropIdx = 0;
	mainIdx = idx;
	dropsSoFar = buildsSoFar = 0;
	enterSection(s);
	inMain = true;
}

void GenraTechno::jumpTo(int bar) {
	inMain = false;
	SongScript* sc = script.load();
	auto place = [&](const Section* secs, int n, int* idxOut) -> int {
		int total = 0;
		for (int i = 0; i < n; i++)
			total += secs[i].bars;
		int b = total > 0 ? bar % total : 0;
		int start = 0, r = 0;
		for (; r < n; r++) {
			if (b < start + secs[r].bars)
				break;
			start += secs[r].bars;
		}
		if (r >= n) {
			r = n - 1;
			start = total - secs[r].bars;
		}
		dropsSoFar = buildsSoFar = 0;
		for (int i = 0; i < r; i++) {
			dropsSoFar += secs[i].part == P_DROP;
			buildsSoFar += secs[i].part == P_BUILD;
		}
		*idxOut = r;
		return b - start;
	};
	if (sc && !sc->rows.empty()) {
		int r = 0;
		int off = place(sc->rows.data(), (int) sc->rows.size(), &r);
		row = r;
		const Section& s = sc->rows[r];
		if (s.pad < sc->pads.size())
			pat = sc->pads[s.pad], pubPad = s.pad;
		enterSection(s);
		secBar = clamp(off, 0, std::max(0, (int) s.bars - 1));
	}
	else {
		Plan& p = plans[planCur.load()];
		if (!p.n)
			return;
		int r = 0;
		int off = place(p.s, p.n, &r);
		planIdx = r;
		inOv = false;
		enterSection(p.s[r]);
		secBar = clamp(off, 0, std::max(0, (int) p.s[r].bars - 1));
	}
	wasSong = sc != nullptr;
}

void GenraTechno::advanceSection() {
	if (mainMode.load()) {
		enterMain();
		return;
	}
	inMain = false;
	SongScript* sc = script.load();
	if (sc && !wasSong)
		row = -1; // ABLAUF's song came in while LIVE played: from its first row
	wasSong = sc != nullptr;
	if (sc && !sc->rows.empty()) {
		int n = (int) sc->rows.size();
		if (sc->loopRow == row && row < n) {
			enterSection(sc->rows[row]);
			return;
		}
		row++;
		if (row >= n) {
			row = 0;
			dropsSoFar = buildsSoFar = 0;
		}
		const Section& s = sc->rows[row];
		if (s.pad < sc->pads.size())
			pat = sc->pads[s.pad], pubPad = s.pad;
		enterSection(s);
		return;
	}
	if (inOv && ovI + 1 < ovN) {
		ovI++;
		enterSection(ov[ovI]);
		return;
	}
	Plan& p = plans[planCur.load()];
	if (!inOv)
		planIdx++;
	inOv = false;
	if (planIdx >= p.n) {
		planIdx = 0;
		dropsSoFar = buildsSoFar = 0;
	}
	enterSection(p.n ? p.s[planIdx] : Section());
}

static Section mk(int part, int bars, int build = BT_NONE, int grow = 0, int dropIdx = 0) {
	Section s;
	s.part = (uint8_t) part;
	s.bars = (uint8_t) bars;
	s.build = (uint8_t) build;
	s.grow = (uint8_t) grow;
	s.dropIdx = (uint8_t) dropIdx;
	return s;
}

void GenraTechno::tick(float sr) {
	songStep++;
	int sib = (int) (((songStep % 16) + 16) % 16);
	if (sib == 0) {
		int jb = jumpBar.exchange(-1);
		if (jb >= 0) {
			mainMode = false;
			jumpTo(jb);
		}
		else if (mainReq.exchange(false) && mainMode.load())
			enterMain();
		else if (songStep > 0) {
			secBar++;
			// a part button held: the part goes on (8 bars more)
			if (secBar >= cur.bars && performHold.load() == cur.part && cur.bars <= 240)
				cur.bars += 8;
			if (secBar >= cur.bars || nextRowReq.exchange(false))
				advanceSection();
		}
		// PERFORM at the start of a phrase
		if (secBar % 8 == 0 && performReq.load() >= 0) {
			int req = performReq.exchange(-1);
			if (inMain) { // PATTERN: the part for 8 bars over the loop, then the loop again
				Section s;
				s.part = (uint8_t) req;
				s.bars = 8;
				if (req == P_BUILD)
					s.build = (uint8_t) (forcedBuild != B_AUTO ? forcedBuild : pickBuild(style, hash(songSeed, (uint32_t) songStep, 9), cur.build, 0));
				enterSection(s);
				inMain = true;
			}
			else {
			SongScript* sc = script.load();
			if (sc && !sc->rows.empty()) {
				int n = (int) sc->rows.size();
				for (int k = 1; k < n; k++) {
					int r = (row + k) % n;
					if (sc->rows[r].part == req) {
						row = r - 1;
						advanceSection();
						break;
					}
				}
			}
			else {
				int lastB = cur.build;
				int g = std::min(2, buildsSoFar);
				int b = forcedBuild != B_AUTO ? forcedBuild : pickBuild(style, hash(songSeed, (uint32_t) buildsSoFar, 9), lastB, g);
				int dg = std::min(2, dropsSoFar);
				ovN = 0;
				if (req == P_BUILD) {
					ov[ovN++] = mk(P_BUILD, g > 0 ? 16 : 8, b, g);
					ov[ovN++] = mk(P_DROP, 32, BT_NONE, std::min(2, dg), dropsSoFar);
				}
				else if (req == P_DROP)
					ov[ovN++] = mk(P_DROP, 32, BT_NONE, dg, dropsSoFar);
				else if (req == P_BREAK) {
					ov[ovN++] = mk(P_BREAK, 16);
					ov[ovN++] = mk(P_BUILD, g > 0 ? 16 : 8, b, g);
					ov[ovN++] = mk(P_DROP, 32, BT_NONE, std::min(2, dg + 1), dropsSoFar);
				}
				if (ovN) {
					if (!inOv)
						planIdx++; // afterwards: the section after the one we leave
					inOv = true;
					ovI = 0;
					enterSection(ov[0]);
				}
			}
			}
		}
		// a new pattern at the start of a bar, unless the song moved on to another pad meanwhile
		if (Pattern* q = incoming.exchange(nullptr)) {
			if (incomingPad.load() == pubPad.load())
				pat = *q;
			delete spent.exchange(q);
		}
		barPulse.trigger(1e-3f);
		pubBarCount++;
		int deg = pat.chordDeg[(songStep / 16) % std::max(1, (int) pat.bars) & 3];
		if (deg != lastChordDeg)
			pubChordCount++;
		lastChordDeg = deg;
		// EVOLVE: every 8 bars, maybe a small change of one track
		if (secBar % 8 == 0 && songStep > 0) {
			float ev = clamp(params[EVOLVE_PARAM].getValue() + inputs[EVOLVE_INPUT].getVoltage() / 10.f, 0.f, 1.f);
			if (random::uniform() < ev)
				mutateReq |= 1 << (int) (random::u32() % NUM_TRACKS);
		}
	}
	else if (incomingNow.load()) {
		if (Pattern* q = incoming.exchange(nullptr)) {
			pat = *q;
			delete spent.exchange(q);
		}
	}
	clkPulse.trigger(1e-3f);
	fireStep(sr);
	// what the displays show
	pubPart = cur.part;
	pubSecBar = secBar;
	pubSecBars = cur.bars;
	pubBuild = cur.build;
	pubDropIdx = cur.dropIdx;
	pubGrow = cur.grow;
	pubStepInBar = sib;
	pubSongStep = songStep;
	SongScript* sc = script.load();
	pubSongMode = sc != nullptr;
	if (sc && !sc->rows.empty()) {
		pubRow = row;
		pubSecIdx = row;
		int n = (int) sc->rows.size();
		pubNextPart = sc->loopRow == row ? (int) cur.part : (int) sc->rows[(row + 1) % n].part;
	}
	else {
		pubRow = -1;
		Plan& p = plans[planCur.load()];
		pubSecIdx = inOv ? planIdx - 1 : planIdx;
		if (inOv && ovI + 1 < ovN)
			pubNextPart = ov[ovI + 1].part;
		else
			pubNextPart = p.n ? p.s[(planIdx + 1) % p.n].part : P_GROOVE;
	}
	int bar = 0;
	if (sc && !sc->rows.empty()) {
		for (int i = 0; i < row && i < (int) sc->rows.size(); i++)
			bar += sc->rows[i].bars;
	}
	else {
		Plan& p = plans[planCur.load()];
		for (int i = 0; i < planIdx && i < p.n; i++)
			bar += p.s[i].bars;
	}
	pubSongBar = bar + secBar;
	pubMain = inMain;
	pubMainIdx = mainIdx;
	if (inMain) {
		pubSecIdx = mainIdx;
		pubNextPart = P_DROP;
	}
}

void GenraTechno::lanes(bool on[NUM_TRACKS][16], int* curStep) {
	bool run = running.load();
	int64_t st = run ? pubSongStep.load() : 0;
	int64_t barStart = st - (st % 16);
	Ctx c;
	c.part = run ? pubPart.load() : (int) P_DROP;
	c.secBar = run ? pubSecBar.load() : 0;
	c.secBars = std::max(1, run ? pubSecBars.load() : 8);
	c.build = pubBuild.load();
	c.grow = pubGrow.load();
	c.dropIdx = pubDropIdx.load();
	c.nextPart = pubNextPart.load();
	c.djEdges = false;
	c.energy = params[ENERGY_PARAM].getValue();
	c.rnd = songSeed;
	for (int i = 0; i < 6; i++)
		c.leadPartDens[i] = motivPartDens[i];
	c.bars = barsNow();
	Pattern p = pat; // (a copy: the audio thread may take a new one meanwhile)
	for (int i = 0; i < 16; i++) {
		c.songStep = barStart + i;
		StepOut o;
		resolveStep(p, c, o);
		bool d = false;
		for (int v = 0; v < DRUMS; v++)
			d = d || o.drum[v].vel > 0;
		on[T_DRUMS][i] = d && !mute[T_DRUMS];
		for (int t = T_BASS; t < NUM_TRACKS; t++)
			on[t][i] = o.mel[t - 1].on && !mute[t];
	}
	*curStep = run ? (int) (st % 16) : -1;
}

void GenraTechno::fireStep(float sr) {
	Ctx c;
	c.part = cur.part;
	c.secBar = secBar;
	c.secBars = std::max(1, (int) cur.bars);
	c.build = cur.build;
	c.grow = cur.grow;
	c.dropIdx = cur.dropIdx;
	c.nextPart = pubNextPart.load();
	SongScript* sc = script.load();
	c.djEdges = sc ? sc->djEdges : liveDj;
	int sib = (int) (songStep % 16);
	if (fillReq.exchange(false))
		fillBar = true;
	c.fill = fillBar;
	if (sib == 15)
		fillBar = false;
	c.energy = clamp(params[ENERGY_PARAM].getValue() + inputs[ENERGY_INPUT].getVoltage() / 10.f, 0.f, 1.f);
	c.songStep = songStep;
	c.rnd = songSeed;
	for (int i = 0; i < 6; i++)
		c.leadPartDens[i] = motivPartDens[i];
	c.bars = barsNow();
	StepOut o;
	resolveStep(pat, c, o);
	pubSecPos = (secBar * 16 + sib) / (float) (c.secBars * 16);
	pubRise = o.rise;
	int so = solo.load();
	auto silent = [&](int t) { return mute[t] || (so >= 0 && so != t); };
	float swing = (params[SWING_PARAM].getValue() - 50.f) / 50.f;
	float base = (sib & 1) ? swing * stepPeriod : 0.f;
	if (!silent(T_DRUMS))
		for (int v = 0; v < 8; v++) {
			const DrumFire& f = o.drum[v];
			if (!f.vel)
				continue;
			DrumV& d = drums[v];
			d.delay = std::max(0.f, base + f.micro * stepPeriod / 100.f);
			d.pVel = f.vel / 127.f;
			d.pRat = std::max(1, (int) f.ratch);
			songPub.drumStep[v].store((int) (songStep % 128), std::memory_order_relaxed);
		}
	for (int t = 0; t < MELS; t++) {
		const NoteFire& f = o.mel[t];
		if (!f.on || silent(t + 1))
			continue;
		MelV& m = mels[t];
		m.delay = std::max(0.f, base + f.note.micro * stepPeriod / 100.f);
		m.pending = f.note;
		m.pendingOct = f.octave;
	}
}

void GenraTechno::process(const ProcessArgs& args) {
	float sr = args.sampleRate;
	if ((args.frame & 255) == 0) { // 2.1.4: the states MAP-X lights the Launchpad X with
		lights[RUN_LIGHT].setBrightness(running.load() ? 1.f : 0.f);
		lights[LIVE_LIGHT].setBrightness(mainMode.load() ? 0.f : 1.f);
		bool all = true;
		for (int t = 0; t < 5; t++) {
			lights[MUTE_LIGHT + t].setBrightness(mute[t] ? 1.f : 0.f);
			lights[LOCK_LIGHT + t].setBrightness(lock[t] ? 1.f : 0.f);
			all = all && lock[t];
		}
		lights[LOCKALL_LIGHT].setBrightness(all ? 1.f : 0.f);
	}
	if (song)
		songProcess(song, this, args); // the page SONG (its requests are taken below)
	// ---- PATTERN / LIVE SONG on one button (MAP-X, MIDI-MAP): as the two buttons on the panel
	if (modeTgl.process(params[MODETGL_PARAM].getValue() > 0.5f)) {
		if (mainMode.load()) { // as LIVE SONG
			mainMode = false;
			jumpBar = 0;
			if (!running.load())
				runReq = true;
		}
		else { // as PATTERN
			mainMode = true;
			if (running.load())
				mainReq = true;
		}
	}
	// ---- transport
	bool runEdge = runTrig.process(inputs[RUN_INPUT].getVoltage(), 0.1f, 1.f);
	if (runGate) {
		bool high = runTrig.isHigh();
		if (high != runHigh) {
			if (high && !running)
				runReq = true;
			else if (!high && running)
				stopReq = true;
		}
		runHigh = high;
	}
	else if (runEdge) {
		if (running)
			stopReq = true;
		else
			runReq = true;
	}
	if (rstTrig.process(inputs[RST_INPUT].getVoltage(), 0.1f, 1.f)) {
		if (running)
			startRow = 0;
		else
			rstStopped = true;
	}
	if (newTrig.process(inputs[NEW_INPUT].getVoltage(), 0.1f, 1.f))
		newReq |= 1 << 5;
	if (buildTrig.process(inputs[BUILD_INPUT].getVoltage(), 0.1f, 1.f))
		performReq = P_BUILD;
	if (dropTrig.process(inputs[DROP_INPUT].getVoltage(), 0.1f, 1.f))
		performReq = P_DROP;
	int sr0 = startRow.exchange(-1);
	if (sr0 >= 0) {
		startSong(sr0);
		running = true;
	}
	if (runReq.exchange(false)) {
		startSong(0);
		running = true;
	}
	if (stopReq.exchange(false)) {
		running = false;
		for (int t = 0; t < MELS; t++) {
			mels[t].gate = 0.f;
			mels[t].delay = -1.f;
			mels[t].ratLeft = 0;
		}
		for (int v = 0; v < 8; v++) {
			drums[v].delay = -1.f;
			drums[v].ratLeft = 0;
		}
	}
	// a pattern from the UI while stopped: at once
	if (!running && incoming.load()) {
		if (Pattern* q = incoming.exchange(nullptr)) {
			pat = *q;
			delete spent.exchange(q);
		}
	}
	// ---- clock
	bool ext = inputs[CLK_INPUT].isConnected();
	sinceClock += 1.f;
	bool doTick = false;
	if (ext) {
		if (clkTrig.process(inputs[CLK_INPUT].getVoltage(), 0.1f, 1.f)) {
			if (extClockSeen && sinceClock > 10.f)
				stepPeriod = 0.7f * stepPeriod + 0.3f * sinceClock;
			extClockSeen = true;
			sinceClock = 0.f;
			doTick = running;
		}
	}
	else {
		extClockSeen = false;
		stepPeriod = sr * 60.f / std::max(20.f, params[BPM_PARAM].getValue()) / 4.f;
		if (running) {
			phase += 1.f / stepPeriod;
			if (phase >= 1.f) {
				phase -= std::floor(phase);
				doTick = true;
			}
		}
	}
	if (doTick)
		tick(sr);
	// ---- drums
	for (int v = 0; v < 8; v++) {
		DrumV& d = drums[v];
		if (d.delay >= 0.f) {
			d.delay -= 1.f;
			if (d.delay < 0.f) {
				d.trig = 0.005f * sr;
				d.vel = d.pVel;
				d.ratLeft = d.pRat - 1;
				d.ratInterval = stepPeriod / d.pRat;
				d.ratCounter = d.ratInterval;
				if (v == D_KICK)
					duck = 1.f;
			}
		}
		if (d.ratLeft > 0) {
			d.ratCounter -= 1.f;
			if (d.ratCounter <= 0.f) {
				d.ratLeft--;
				d.ratCounter += d.ratInterval;
				d.trig = std::min(0.005f * sr, d.ratInterval * 0.5f);
			}
		}
		float out = 0.f;
		if (d.trig > 0.f) {
			d.trig -= 1.f;
			out = 10.f * d.vel;
		}
		outputs[DRUM_OUTPUT + v].setVoltage(out);
	}
	// ---- the melodic voices
	for (int t = 0; t < MELS; t++) {
		MelV& m = mels[t];
		if (m.delay >= 0.f) {
			m.delay -= 1.f;
			if (m.delay < 0.f) {
				const Note& n = m.pending;
				bool legato = m.slide && m.gate > 0.f;
				if (m.gate > 0.f && !legato)
					m.retrig = 0.001f * sr;
				m.n = std::max(1, std::min(4, (int) n.n));
				for (int i = 0; i < 4; i++) {
					int pitch = n.pitch[std::min(i, m.n - 1)] + 12 * m.pendingOct;
					m.voct[i] = (pitch - 60) / 12.f;
				}
				m.vel = n.vel / 127.f;
				m.acc = n.acc;
				m.slide = n.slide;
				float len = std::max(1, (int) n.len) * stepPeriod;
				int r = std::max(1, (int) n.ratch);
				if (r > 1) {
					m.ratLeft = r - 1;
					m.ratInterval = len / r;
					m.ratCounter = m.ratInterval;
					m.ratGate = m.ratInterval * 0.5f;
					m.gate = m.ratGate;
				}
				else {
					m.ratLeft = 0;
					m.gate = n.slide ? len + 0.004f * sr : std::max(0.002f * sr, len - 0.003f * sr);
				}
			}
		}
		if (m.retrig > 0.f)
			m.retrig -= 1.f;
		if (m.gate > 0.f)
			m.gate -= 1.f;
		if (m.ratLeft > 0) {
			m.ratCounter -= 1.f;
			if (m.ratCounter <= 0.f) {
				m.ratLeft--;
				m.ratCounter += m.ratInterval;
				m.retrig = 0.001f * sr;
				m.gate = m.ratGate;
			}
		}
	}
	auto gateOn = [&](const MelV& m) { return m.gate > 0.f && m.retrig <= 0.f; };
	auto mono = [&](int out, const MelV& m) {
		outputs[out + 0].setVoltage(m.voct[0]);
		outputs[out + 1].setVoltage(gateOn(m) ? 10.f : 0.f);
		outputs[out + 2].setVoltage(m.vel * 10.f);
		outputs[out + 3].setVoltage(m.acc ? 10.f : 0.f);
		outputs[out + 4].setVoltage(m.slide ? 10.f : 0.f);
	};
	mono(BASS_OUTPUT, mels[0]);
	mono(LEAD_OUTPUT, mels[2]);
	auto poly = [&](int voct, int gate, const MelV& m) {
		outputs[voct].setChannels(4);
		outputs[gate].setChannels(4);
		bool g = gateOn(m);
		for (int i = 0; i < 4; i++) {
			outputs[voct].setVoltage(m.voct[i], i);
			outputs[gate].setVoltage(g && i < m.n ? 10.f : 0.f, i);
		}
	};
	poly(STAB_OUTPUT + 0, STAB_OUTPUT + 1, mels[1]);
	outputs[STAB_OUTPUT + 2].setVoltage(mels[1].vel * 10.f);
	poly(ATMO_OUTPUT + 0, ATMO_OUTPUT + 1, mels[3]);
	{
		// MOD: a slow movement over 8 bars, its depth from MOVE
		double pos = songStep + std::min(0.999f, sinceTick / std::max(1.f, stepPeriod));
		songPub.pos.store(running.load() ? (float) std::fmod(pos, 128.0) : -1.f, std::memory_order_relaxed);
		float lfo = 0.5f + 0.5f * std::sin(2.f * (float) M_PI * (float) (pos / 128.0));
		float depth = params[FLAV_PARAM + T_ATMO].getValue();
		if (effectiveType(T_ATMO) == tg::A_SWELL) { // 2.5.0: SWELL, the MOD rises and falls with the 2-bar chord
			float ph = (float) std::fmod(pos, 32.0) / 32.f;
			lfo = ph < 0.6f ? ph / 0.6f : (1.f - ph) / 0.4f;
			depth = 0.3f + 0.7f * depth;
		}
		outputs[ATMO_OUTPUT + 2].setVoltage(10.f * lfo * depth);
	}
	sinceTick = doTick ? 0.f : sinceTick + 1.f;
	// ---- clock outputs, duck, rise
	outputs[CLK_OUTPUT].setVoltage(clkPulse.process(args.sampleTime) ? 10.f : 0.f);
	outputs[RST_OUTPUT].setVoltage(rstPulse.process(args.sampleTime) ? 10.f : 0.f);
	outputs[BAR_OUTPUT].setVoltage(barPulse.process(args.sampleTime) ? 10.f : 0.f);
	duck *= 1.f - 1.f / (0.15f * sr);
	outputs[DUCK_OUTPUT].setVoltage(10.f * duck);
	float rise = running ? pubRise.load() : 0.f;
	riseSm += (rise - riseSm) * 0.0005f;
	outputs[RISE_OUTPUT].setVoltage(10.f * riseSm);
	publishFollow(args.frame);
}

void GenraTechno::publishFollow(int64_t frame) {
	float(*p)[genraports::PUB_CHANNELS] = followPub[frame & 1];
	auto put = [&](int to, int from) {
		for (int c = 0; c < genraports::PUB_CHANNELS; c++)
			p[to][c] = outputs[from].getVoltage(c);
	};
	for (int v = 0; v < 8; v++)
		put(genraports::DRUM_OUTPUT + v, DRUM_OUTPUT + v); // the same order as GENRA
	put(genraports::BASS_VOCT_OUTPUT, BASS_OUTPUT + 0);
	put(genraports::BASS_GATE_OUTPUT, BASS_OUTPUT + 1);
	put(genraports::BASS_VEL_OUTPUT, BASS_OUTPUT + 2);
	put(genraports::BASS_ACC_OUTPUT, BASS_OUTPUT + 3);
	put(genraports::BASS_SLIDE_OUTPUT, BASS_OUTPUT + 4);
	put(genraports::MEL_VOCT_OUTPUT, LEAD_OUTPUT + 0);
	put(genraports::MEL_GATE_OUTPUT, LEAD_OUTPUT + 1);
	put(genraports::MEL_VEL_OUTPUT, LEAD_OUTPUT + 2);
	put(genraports::MEL_ACC_OUTPUT, LEAD_OUTPUT + 3);
	put(genraports::MEL_SLIDE_OUTPUT, LEAD_OUTPUT + 4);
	put(genraports::PAD_VOCT_OUTPUT, ATMO_OUTPUT + 0);
	put(genraports::PAD_GATE_OUTPUT, ATMO_OUTPUT + 1);
	for (int c = 0; c < genraports::PUB_CHANNELS; c++)
		p[genraports::PAD_VEL_OUTPUT][c] = 8.f;
	put(genraports::PAD_MOD_OUTPUT, ATMO_OUTPUT + 2);
	put(genraports::CLOCK_OUTPUT, CLK_OUTPUT);
	put(genraports::RESET_OUTPUT, RST_OUTPUT);
	put(genraports::STAB_VOCT_OUTPUT, STAB_OUTPUT + 0);
	put(genraports::STAB_GATE_OUTPUT, STAB_OUTPUT + 1);
	put(genraports::STAB_VEL_OUTPUT, STAB_OUTPUT + 2);
}

int GenraTechno::rollPresets(int t) {
	// like GENRA's follow::rollFollowerPresets (GENRA repo, src/Follow.cpp), through the link hub: the instruments may
	// live in the other plugins
	static const int TO_FOLLOW[NUM_TRACKS] = {follow::T_DRUMS, follow::T_BASS, follow::T_STAB, follow::T_MEL, follow::T_PAD};
	if (t < 0 || t >= NUM_TRACKS)
		return 0;
	int want = TO_FOLLOW[t], n = 0;
	std::string genre = styles()[style].name;
	for (int64_t id : APP->engine->getModuleIds()) {
		Module* m = APP->engine->getModule(id);
		follow::Host* h = m ? genralink::hub().findHost(m) : nullptr;
		if (!h || !h->follows || h->fol.genra.to.load() != this || h->fol.track.load() != want || !h->fol.presets.load())
			continue;
		int cnt = h->hostPresetCount(), cur = h->hostPresetCurrent();
		if (cnt <= 1)
			continue;
		std::vector<std::string> st((size_t) cnt);
		for (int i = 0; i < cnt; i++) {
			char nm[64], sy[96];
			h->hostPresetInfo(i, nm, sizeof(nm), sy, sizeof(sy));
			st[i] = sy;
		}
		std::vector<int> cand = genrematch::candidates(cnt, [&](int i) { return st[i].c_str(); }, genre, cur);
		if (cand.empty()) {
			// no preset for the style: one for its family (e.g. TECHNO, HOUSE, TRANCE), else any other
			cand = genrematch::candidates(cnt, [&](int i) { return st[i].c_str(); }, std::string(FAMILY_NAMES[styles()[style].family]) + " TECHNO", cur);
			if (cand.empty())
				for (int i = 0; i < cnt; i++)
					if (i != cur)
						cand.push_back(i);
		}
		if (cand.empty())
			continue;
		h->hostPresetLoad(cand[random::u32() % cand.size()]);
		n++;
	}
	return n;
}

json_t* GenraTechno::dataToJson() {
	json_t* root = json_object();
	json_object_set_new(root, "version", json_integer(1));
	json_object_set_new(root, "pattern", json_string(string::toBase64((const uint8_t*) &pat, sizeof(Pattern)).c_str()));
	json_object_set_new(root, "gridFollow", json_boolean(gridFollow));
	json_object_set_new(root, "style", json_integer(style));
	json_object_set_new(root, "key", json_integer(key));
	json_object_set_new(root, "scale", json_integer(scaleSel));
	json_object_set_new(root, "feel", json_integer(feelSel));
	json_object_set_new(root, "runGate", json_boolean(runGate));
	json_object_set_new(root, "build", json_integer(forcedBuild));
	json_object_set_new(root, "seed", json_integer(songSeed));
	json_object_set_new(root, "main", json_boolean(mainMode.load()));
	json_object_set_new(root, "loopPart", json_integer(loopPart.load()));
	json_object_set_new(root, "liveDj", json_boolean(liveDj));
	json_object_set_new(root, "motivSel", json_integer(motivSel));
	json_object_set_new(root, "motivNo", json_integer(motivNo));
	json_object_set_new(root, "motivSeed", json_integer(motivSeed));
	json_t* md = json_array();
	for (int i = 0; i < 6; i++)
		json_array_append_new(md, json_real(motivPartDens[i]));
	json_object_set_new(root, "motivPartDens", md);
	json_t* tr = json_array();
	for (int t = 0; t < NUM_TRACKS; t++) {
		json_t* o = json_object();
		json_object_set_new(o, "type", json_integer(typeSel[t]));
		json_object_set_new(o, "lock", json_boolean(lock[t]));
		json_object_set_new(o, "mute", json_boolean(mute[t]));
		json_array_append_new(tr, o);
	}
	json_object_set_new(root, "tracks", tr);
	if (song)
		json_object_set_new(root, "song", songToJson(song)); // the page SONG (Umbau 2026)
	return root;
}

void GenraTechno::dataFromJson(json_t* root) {
	jsonCode++;
	if (song)
		if (json_t* sj = json_object_get(root, "song"))
			songFromJson(song, sj);
	if (json_t* j = json_object_get(root, "style"))
		style = clamp((int) json_integer_value(j), 0, numStyles() - 1);
	if (json_t* j = json_object_get(root, "key"))
		key = clamp((int) json_integer_value(j), 0, 11);
	if (json_t* j = json_object_get(root, "scale"))
		scaleSel = clamp((int) json_integer_value(j), -1, NUM_SCALES - 1);
	feelSel = -1;
	if (json_t* j = json_object_get(root, "feel"))
		feelSel = clamp((int) json_integer_value(j), -1, NUM_FEELS - 1);
	runGate = json_is_true(json_object_get(root, "runGate"));
	if (json_t* j = json_object_get(root, "build"))
		forcedBuild = clamp((int) json_integer_value(j), 0, NUM_BUILDS - 1);
	if (json_t* j = json_object_get(root, "seed"))
		songSeed = (uint32_t) json_integer_value(j);
	mainMode = !json_is_false(json_object_get(root, "main"));
	loopPart = -1;
	if (json_t* lp = json_object_get(root, "loopPart"))
		loopPart = clamp((int) json_integer_value(lp), -1, NUM_PARTS - 1);
	liveDj = json_is_true(json_object_get(root, "liveDj"));
	motivSel = -1;
	if (json_t* j = json_object_get(root, "motivSel"))
		motivSel = clamp((int) json_integer_value(j), -1, motivGroupCount() - 1);
	if (json_t* j = json_object_get(root, "motivNo"))
		motivNo = clamp((int) json_integer_value(j), 1, 99);
	if (json_t* j = json_object_get(root, "motivSeed"))
		motivSeed = (uint32_t) json_integer_value(j);
	for (int i = 0; i < 6; i++)
		motivPartDens[i] = 1.f;
	if (json_t* md = json_object_get(root, "motivPartDens"))
		for (int i = 0; i < 6 && i < (int) json_array_size(md); i++)
			motivPartDens[i] = clamp((float) json_number_value(json_array_get(md, i)), 0.f, 1.f);
	if (json_t* tr = json_object_get(root, "tracks"))
		for (int t = 0; t < NUM_TRACKS && t < (int) json_array_size(tr); t++) {
			json_t* o = json_array_get(tr, t);
			if (json_t* j = json_object_get(o, "type"))
				typeSel[t] = clamp((int) json_integer_value(j), -1, typeCount(t) - 1);
			lock[t] = json_is_true(json_object_get(o, "lock"));
			mute[t] = json_is_true(json_object_get(o, "mute"));
		}
	gridFollow = !json_is_false(json_object_get(root, "gridFollow"));
	if (json_t* j = json_object_get(root, "pattern")) {
		std::vector<uint8_t> b = string::fromBase64(json_string_value(j));
		if (b.size() >= sizeof(Pattern) / 2) { // an older (smaller) or newer pattern: what fits, the rest as new
			Pattern p;
			std::memcpy((void*) &p, b.data(), std::min(b.size(), sizeof(Pattern)));
			post(p, true);
			pat = p;
		}
	}
	rebuildPlan();
}

// ================================================================ the panel
widget::Widget* songPageNew(GenraTechno* host, Vec size); // TechnoAblauf.cpp
void songPageMenu(widget::Widget* page, ui::Menu* menu);

struct GenraTechnoWidget : ModuleWidget {
	GenraTechno* gm = nullptr;
	int seenKey = -1, seenMode = -1; // the playing pattern's key and scale, last seen
	float lastLen[NUM_TRACKS] = {-1, -1, -1, -1, -1};
	int origLen[NUM_TRACKS] = {0, 0, 0, 0, 0}; // a track's loop length before its LEN knob took over (0: not known)
	float lastLength = -1.f, lastBpm = -1.f;
	std::string flash;
	float flashT = 0.f;
	float motivLast[4] = {-9.f, -9.f, -9.f, -9.f};
	float motivIdle = 9.f;
	bool motivDirty = false, motivSeen = false;
	uint32_t motivCode = 0;
	float lastParam[GenraTechno::NUM_PARAMS] = {};
	bool paramsSeen = false;

	Rect dispBox;
	Vec hover = Vec(-1, -1);
	// the timeline in the display (px, relative to the display)
	float tlX0() { return mm2px(3.f); } // (2.2.0: the song along the bottom of the display, under the lanes)
	float tlX1() { return mm2px(147.f); }
	bool inBand(Vec p) { return p.y > mm2px(16.8f) && p.y < mm2px(23.f) && p.x >= tlX0() && p.x <= tlX1(); }
	std::vector<Section> sections() {
		std::vector<Section> s;
		if (gm) {
			std::lock_guard<std::mutex> lk(gm->viewMx);
			s = gm->view.sections;
		}
		return s;
	}
	/** The section under x and the bar a click there jumps to (start of the 8-bar phrase). */
	int barAt(float x, int* secOut) {
		std::vector<Section> s = sections();
		int total = songBars(s);
		if (total <= 0)
			return -1;
		float f = clamp((x - tlX0()) / (tlX1() - tlX0()), 0.f, 0.9999f);
		int bar = (int) (f * total), start = 0;
		for (size_t i = 0; i < s.size(); i++) {
			if (bar < start + s[i].bars) {
				if (secOut)
					*secOut = (int) i;
				return start + ((bar - start) / 8) * 8;
			}
			start += s[i].bars;
		}
		return 0;
	}
	void jumpAt(float x) {
		if (!gm)
			return;
		int b = barAt(x, nullptr);
		if (b < 0)
			return;
		gm->jumpBar = b;
		if (!gm->running.load())
			gm->runReq = true;
	}
	void partStep(int d) {
		if (!gm)
			return;
		std::vector<Section> s = sections();
		if (s.empty())
			return;
		bool run = gm->running.load();
		int cur = gm->pubMain.load() ? gm->pubMainIdx.load() : (run ? gm->pubSecIdx.load() : 0);
		if (!run && d > 0 && !gm->mainMode.load())
			cur = -1;
		int t = clamp(cur + d, 0, (int) s.size() - 1);
		int start = 0;
		for (int i = 0; i < t; i++)
			start += s[i].bars;
		gm->jumpBar = start;
		if (!run)
			gm->runReq = true;
	}

	void pushUndo() {
		if (gm)
			gm->pushUndo();
	}
	void say(const std::string& s) {
		flash = s;
		flashT = 1.5f;
	}

	/** New pattern (track -1: all unlocked tracks). A locked track is never made new. push: one UNDO step first. */
	void regenerate(int track, bool push = true) {
		if (!gm)
			return;
		if (track >= 0 && gm->lock[track]) {
			say(std::string(TRACK_NAMES[track]) + " IS LOCKED");
			return;
		}
		if (track < 0) {
			bool all = true;
			for (int t = 0; t < NUM_TRACKS; t++)
				all = all && gm->lock[t];
			if (all) {
				say("ALL TRACKS ARE LOCKED");
				return;
			}
		}
		if (push)
			pushUndo();
		Pattern p = gm->pat;
		GenSettings g = gm->settings();
		uint32_t seed = random::u32();
		bool anyLock = false;
		for (int t = 0; t < NUM_TRACKS; t++)
			anyLock = anyLock || gm->lock[t];
		if (track < 0 && !anyLock)
			generate(p, g, seed, -1);
		else if (track < 0) {
			for (int t = 0; t < NUM_TRACKS; t++)
				if (!gm->lock[t])
					generate(p, g, hash(seed, t), t);
		}
		else
			generate(p, g, seed, track);
		// MOTIV: the motif's seed (VARY, RANGE, OCT, DENS turn this motif) and its number in the field
		if (track == T_LEAD || (track < 0 && !gm->lock[T_LEAD])) {
			gm->motivSeed = track < 0 && anyLock ? hash(seed, T_LEAD) : seed;
			gm->motivNo = gm->motivNo % 99 + 1;
			motivSeen = true;
		}
		gm->post(p, !gm->running.load());
		gm->userEdit(p);
		// instruments that follow (Presets follow GENRA): a preset for the style
		for (int t = 0; t < NUM_TRACKS; t++)
			if ((track < 0 && !gm->lock[t]) || track == t)
				gm->rollPresets(t);
	}
	void setScale(int sel) {
		if (!gm || sel == gm->scaleSel)
			return;
		pushUndo();
		gm->scaleSel = sel;
		Pattern p = gm->pat;
		bool keep[NUM_TRACKS];
		for (int t = 0; t < NUM_TRACKS; t++)
			keep[t] = gm->lock[t] && !gm->gridFollow;
		changeScale(p, gm->effectiveScale(), keep);
		gm->post(p, true);
		gm->userEdit(p);
	}
	/** FEEL: FULL (backbeat on 2 and 4) or HALF (on 3); new drums in it (unless DRUMS is locked). */
	void setFeel(int sel) {
		if (!gm || sel == gm->feelSel)
			return;
		if (gm->lock[T_DRUMS]) {
			gm->feelSel = sel;
			say("DRUMS LOCKED: THE FEEL WITH THE NEXT NEW");
			return;
		}
		pushUndo();
		gm->feelSel = sel;
		regenerate(T_DRUMS, false);
	}
	/** byHand: MUTATE (an edit, ABLAUF keeps it on the pad); else EVOLVE (the song's own movement). */
	void mutateTracks(int mask, float amount, bool byHand = false) {
		if (!gm)
			return;
		Pattern p = gm->pat;
		GenSettings g = gm->settings();
		bool any = false;
		for (int t = 0; t < NUM_TRACKS; t++)
			if ((mask >> t) & 1 && !gm->lock[t]) {
				mutate(p, g, random::u32(), t, amount);
				any = true;
			}
		if (any) {
			gm->post(p, false);
			if (byHand)
				gm->userEdit(p);
		}
	}
	void setStyle(int s) {
		if (!gm || s == gm->style)
			return;
		pushUndo(); // before: UNDO brings back the style, tempo and swing too
		gm->style = s;
		const Style& st = styles()[s];
		gm->params[GenraTechno::BPM_PARAM].setValue(st.bpm);
		gm->params[GenraTechno::SWING_PARAM].setValue(st.swing);
		regenerate(-1, false);
		gm->rebuildPlan();
	}
	void setKey(int k) {
		if (!gm || k == gm->key)
			return;
		pushUndo();
		int d = ((k - gm->key) % 12 + 12) % 12;
		if (d > 5)
			d -= 12;
		Pattern p = gm->pat;
		for (int t = 0; t < MELS; t++)
			for (int i = 0; i < STEPS; i++)
				for (int v = 0; v < VOICES; v++)
					if (p.mel[t][i].on && v < p.mel[t][i].n)
						p.mel[t][i].pitch[v] = (int8_t) clamp(p.mel[t][i].pitch[v] + d, 0, 127);
		for (int b = 0; b < 4; b++)
			for (int v = 0; v < VOICES; v++)
				if (v < p.chordN[b])
					p.chord[b][v] = (int8_t) (p.chord[b][v] + d);
		p.key = (uint8_t) k;
		gm->key = k;
		gm->post(p, true);
		gm->userEdit(p);
	}

	bool btnsMapped = false;
	tui::TField* bars = nullptr; // 2.4.0
	// ---- the pages MAIN | SONG (Umbau 2026)
	widget::Widget* songPage = nullptr;
	std::vector<widget::Widget*> mainOnly; // what the page SONG covers
	int pageShown = -1;
	bool songPageOn() const { return module && module->params[GenraTechno::PAGE_PARAM].getValue() >= 0.5f; }
	GenraTechnoWidget(GenraTechno* module) {
		setModule(module);
		gm = module;
		setPanel(createPanel(asset::plugin(pluginInstance, "res/GenraTechno.svg")));
		using namespace tui;
		// knobs
		addParam(createParamCentered<GKnob>(mm(L::K_BPM), module, GenraTechno::BPM_PARAM));
		addParam(createParamCentered<GKnob>(mm(L::K_SWING), module, GenraTechno::SWING_PARAM));
		addParam(createParamCentered<GLargeKnob>(mm(L::K_ENERGY), module, GenraTechno::ENERGY_PARAM));
		addParam(createParamCentered<GLargeKnob>(mm(L::K_EVOLVE), module, GenraTechno::EVOLVE_PARAM));
		addParam(createParamCentered<GKnob>(mm(L::K_LENGTH), module, GenraTechno::LENGTH_PARAM));
		static const float* const KD[5] = {L::K_DENS0, L::K_DENS1, L::K_DENS2, L::K_DENS3, L::K_DENS4};
		static const float* const KF[5] = {L::K_FLAV0, L::K_FLAV1, L::K_FLAV2, nullptr, L::K_FLAV4};
		static const float* const KL[5] = {L::K_LEN0, L::K_LEN1, L::K_LEN2, nullptr, L::K_LEN4};
		for (int t = 0; t < NUM_TRACKS; t++) {
			if (t == T_LEAD) { // 2.2.0: MOTIV (VARY large, DENS, RANGE, OCT small)
				addParam(createParamCentered<GLargeKnob>(mm(L::K_VARY), module, GenraTechno::MOTIV_VARY_PARAM));
				addParam(createParamCentered<GTrimpot>(mm(KD[t]), module, GenraTechno::DENS_PARAM + t));
				addParam(createParamCentered<GTrimpot>(mm(L::K_RANGE), module, GenraTechno::MOTIV_RANGE_PARAM));
				addParam(createParamCentered<GTrimpot>(mm(L::K_OCT), module, GenraTechno::MOTIV_OCT_PARAM));
				continue;
			}
			addParam(createParamCentered<GLargeKnob>(mm(KD[t]), module, GenraTechno::DENS_PARAM + t));
			addParam(createParamCentered<GKnob>(mm(KF[t]), module, GenraTechno::FLAV_PARAM + t));
			addParam(createParamCentered<GSmallKnob>(mm(KL[t]), module, GenraTechno::LEN_PARAM + t));
		}
		// jacks
		static const float* const IN[8] = {L::IN_CLK, L::IN_RST, L::IN_RUN, L::IN_NEW, L::IN_BUILD, L::IN_DROP, L::IN_ENERGY, L::IN_EVOLVE};
		for (int i = 0; i < 8; i++)
			addInput(createInputCentered<PJ301MPort>(mm(IN[i]), module, i));
		static const float* const DR[8] = {L::OUT_DRUM0, L::OUT_DRUM1, L::OUT_DRUM2, L::OUT_DRUM3, L::OUT_DRUM4, L::OUT_DRUM5, L::OUT_DRUM6, L::OUT_DRUM7};
		for (int v = 0; v < 8; v++)
			addOutput(createOutputCentered<PJ301MPort>(mm(DR[v]), module, GenraTechno::DRUM_OUTPUT + v));
		addOutput(createOutputCentered<PJ301MPort>(mm(L::OUT_CLK), module, GenraTechno::CLK_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm(L::OUT_RST), module, GenraTechno::RST_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm(L::OUT_BAR), module, GenraTechno::BAR_OUTPUT));
		static const float* const BO[5] = {L::OUT_BASS0, L::OUT_BASS1, L::OUT_BASS2, L::OUT_BASS3, L::OUT_BASS4};
		static const float* const LO[5] = {L::OUT_LEAD0, L::OUT_LEAD1, L::OUT_LEAD2, L::OUT_LEAD3, L::OUT_LEAD4};
		for (int i = 0; i < 5; i++) {
			addOutput(createOutputCentered<PJ301MPort>(mm(BO[i]), module, GenraTechno::BASS_OUTPUT + i));
			addOutput(createOutputCentered<PJ301MPort>(mm(LO[i]), module, GenraTechno::LEAD_OUTPUT + i));
		}
		static const float* const SO[3] = {L::OUT_STAB0, L::OUT_STAB1, L::OUT_STAB2};
		static const float* const AO[3] = {L::OUT_ATMO0, L::OUT_ATMO1, L::OUT_ATMO2};
		for (int i = 0; i < 3; i++) {
			addOutput(createOutputCentered<PJ301MPort>(mm(SO[i]), module, GenraTechno::STAB_OUTPUT + i));
			addOutput(createOutputCentered<PJ301MPort>(mm(AO[i]), module, GenraTechno::ATMO_OUTPUT + i));
		}
		addOutput(createOutputCentered<PJ301MPort>(mm(L::OUT_DUCK), module, GenraTechno::DUCK_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm(L::OUT_RISE), module, GenraTechno::RISE_OUTPUT));
		// the page SONG's jacks
		addInput(createInputCentered<PJ301MPort>(mm(L::IN_NEXT), module, GenraTechno::NEXT_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm(L::IN_PADCV), module, GenraTechno::PADCV_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm(L::IN_ROWCV), module, GenraTechno::ROWCV_INPUT));
		static const float* const SO2[6] = {L::OUT_END, L::OUT_ROW, L::OUT_PART, L::OUT_SBUILD, L::OUT_SDROP, L::OUT_PHRASE};
		static const int SOI[6] = {GenraTechno::END_OUTPUT, GenraTechno::ROW_OUTPUT, GenraTechno::PART_OUTPUT,
		                           GenraTechno::SBUILD_OUTPUT, GenraTechno::SDROP_OUTPUT, GenraTechno::PHRASE_OUTPUT};
		for (int i = 0; i < 6; i++)
			addOutput(createOutputCentered<PJ301MPort>(mm(SO2[i]), module, SOI[i]));

		// transport
		TButton* play = place<TButton>(this, L::BTN_PLAY);
		play->label = "PLAY";
		play->colOf = [=]() { return gm && gm->running.load() ? PLAYCOL : BTN; }; // green while it plays
		play->textCol = WHITE;
		play->act = [=]() {
			if (gm)
				gm->runReq = true;
		};
		TButton* stop = place<TButton>(this, L::BTN_STOP);
		stop->label = "STOP";
		stop->act = [=]() {
			if (gm)
				gm->stopReq = true;
		};
		// PERFORM
		static const float* const PB[4] = {L::BTN_BUILD, L::BTN_DROP, L::BTN_BREAK, L::BTN_FILL};
		static const char* const PN[4] = {"BUILD", "DROP", "BREAK", "FILL"};
		static const int PP[4] = {P_BUILD, P_DROP, P_BREAK, -1};
		for (int i = 0; i < 4; i++) {
			TButton* b = place<TButton>(this, PB[i]);
			b->label = PN[i];
			b->col = nvgRGB(0x3a, 0x2a, 0x2e);
			b->textCol = nvgRGB(0xff, 0xb3, 0xb3);
			b->fontSize = 10.f;
			int part = PP[i];
			b->lit = [=]() { return gm && part >= 0 && gm->performReq.load() == part; };
			b->act = [=]() {
				if (!gm)
					return;
				if (part < 0)
					gm->fillReq = true;
				else {
					gm->performReq = part;
					gm->performHold = part;
				}
			};
			b->release = [=]() {
				if (gm)
					gm->performHold = -1;
			};
		}
		TButton* na = place<TButton>(this, L::BTN_NEWALL);
		na->label = "NEW ALL";
		na->col = NEWCOL;
		na->textCol = WHITE;
		na->act = [=]() {
			if (gm) {
				gm->songSeed = random::u32();
				regenerate(-1);
				gm->rebuildPlan();
				gm->mainMode = true; // a new theme: hear it in MAIN first
				if (gm->running.load())
					gm->mainReq = true;
			}
		};
		TButton* mu = place<TButton>(this, L::BTN_MUTATE);
		mu->label = "MUTATE";
		mu->act = [=]() {
			pushUndo();
			mutateTracks(31, 0.6f, true);
		};
		TButton* la = place<TButton>(this, L::BTN_LOCKALL);
		la->label = "LOCK";
		la->lit = [=]() {
			if (!gm)
				return false;
			for (int t = 0; t < NUM_TRACKS; t++)
				if (!gm->lock[t])
					return false;
			return true;
		};
		la->act = [=]() {
			if (!gm)
				return;
			bool all = true;
			for (int t = 0; t < NUM_TRACKS; t++)
				all = all && gm->lock[t];
			for (int t = 0; t < NUM_TRACKS; t++)
				gm->lock[t] = !all;
		};
		TButton* un = place<TButton>(this, L::BTN_UNDO);
		un->label = "UNDO";
		un->act = [=]() {
			if (gm && !gm->undoStep())
				say("NOTHING TO UNDO");
		};
		// fields
		// STYLE shows the family too (the list has the families as headings, the wheel goes on into the next one)
		TField* sty = place<TField>(this, L::F_STYLE);
		sty->prefix = "STYLE";
		sty->value = [=]() {
			const Style& s = styles()[gm ? gm->style : 2];
			return std::string(FAMILY_NAMES[s.family]) + " · " + s.name;
		};
		sty->count = []() { return numStyles(); };
		sty->current = [=]() { return gm ? gm->style : 2; };
		sty->fit = true;
		sty->item = [](int i) { return string::f("%s   %.0f BPM", styles()[i].name, styles()[i].bpm); };
		sty->groupOf = [](int i) { return std::string(FAMILY_NAMES[styles()[i].family]); };
		sty->choose = [=](int i) { setStyle(i); };
		// 2.4.0: BARS, the pattern's length (also by MIDI-MAP and the mouse wheel)
		bars = place<TField>(this, L::F_BARS);
		bars->prefix = "BARS";
		bars->value = [=]() { return string::f("%d", gm ? gm->barsNow() : 4); };
		bars->count = []() { return 3; };
		bars->current = [=]() { return !gm ? 2 : gm->barsNow() == 1 ? 0 : gm->barsNow() == 2 ? 1 : 2; };
		bars->item = [](int i) {
			return i == 0 ? std::string("1 bar") : i == 1 ? std::string("2 bars (bar 1 and the 4th, its end)") : std::string("4 bars");
		};
		bars->choose = [=](int i) {
			if (gm)
				gm->params[GenraTechno::BARS_PARAM].setValue(i * 0.5f);
		};
		TField* ky = place<TField>(this, L::F_KEY);
		ky->prefix = "KEY";
		ky->value = [=]() { return std::string(KEY_NAMES[gm ? gm->key : 9]); };
		ky->count = []() { return 12; };
		ky->current = [=]() { return gm ? gm->key : 9; };
		ky->item = [](int i) { return std::string(KEY_NAMES[i]); };
		ky->choose = [=](int i) { setKey(i); };
		TField* sc = place<TField>(this, L::F_SCALE);
		sc->prefix = "SCALE";
		sc->col = TRACK_COL[1];
		sc->value = [=]() {
			if (!gm)
				return std::string("AUTO");
			std::string n = SCALES[gm->effectiveScale()].name;
			return gm->scaleSel < 0 ? "AUTO · " + n : n;
		};
		sc->count = []() { return NUM_SCALES + 1; };
		sc->current = [=]() { return gm ? gm->scaleSel + 1 : 0; };
		sc->item = [=](int i) {
			if (i == 0)
				return std::string("AUTO (the style's: ") + SCALES[styles()[gm ? gm->style : 2].mode].name + ")";
			return std::string(SCALES[i - 1].name);
		};
		sc->choose = [=](int i) { setScale(i - 1); };
		TField* fe = place<TField>(this, L::F_FEEL);
		fe->prefix = "FEEL";
		fe->col = nvgRGB(0x3d, 0xc9, 0xff);
		fe->value = [=]() {
			if (!gm)
				return std::string("AUTO");
			std::string n = FEEL_NAMES[gm->effectiveFeel()];
			return gm->feelSel < 0 ? "AUTO · " + n : n;
		};
		fe->count = []() { return (int) NUM_FEELS + 1; };
		fe->current = [=]() { return gm ? gm->feelSel + 1 : 0; };
		fe->item = [=](int i) {
			if (i == 0)
				return std::string("AUTO (the style's: ") + FEEL_NAMES[styles()[gm ? gm->style : 2].feel] + ")";
			return std::string(i == 1 ? "FULL (backbeat on 2 and 4)" : "HALF (backbeat on 3)");
		};
		fe->choose = [=](int i) { setFeel(i - 1); };
		TField* bu = place<TField>(this, L::F_BUILD);
		bu->prefix = "BUILD";
		bu->col = YEL;
		bu->value = [=]() { return std::string(BUILD_NAMES[gm ? gm->forcedBuild : 0]); };
		bu->count = []() { return (int) NUM_BUILDS; };
		bu->current = [=]() { return gm ? gm->forcedBuild : 0; };
		bu->item = [](int i) { return std::string(BUILD_NAMES[i]); };
		bu->choose = [=](int i) {
			if (gm) {
				gm->forcedBuild = i;
				gm->rebuildPlan();
			}
		};
		// the tracks
		static const float* const FT[5] = {L::F_TYPE0, L::F_TYPE1, L::F_TYPE2, L::F_TYPE3, L::F_TYPE4};
		static const float* const BN[5] = {L::BTN_NEW0, L::BTN_NEW1, L::BTN_NEW2, L::BTN_NEW3, L::BTN_NEW4};
		static const float* const BL[5] = {L::BTN_LOCK0, L::BTN_LOCK1, L::BTN_LOCK2, L::BTN_LOCK3, L::BTN_LOCK4};
		static const float* const BM[5] = {L::BTN_MUTE0, L::BTN_MUTE1, L::BTN_MUTE2, L::BTN_MUTE3, L::BTN_MUTE4};
		for (int t = 0; t < NUM_TRACKS; t++) {
			TField* f = place<TField>(this, FT[t]);
			f->col = TRACK_COL[t];
			if (t == T_LEAD) { // 2.2.0: MOTIF, the group the motifs come from and the motif's number
				f->prefix = "MOTIF";
				f->value = [=]() {
					if (!gm)
						return std::string("HOUSE · 07");
					std::string s = string::f("%s · %02d", motivGroupName(gm->motivGroup()), gm->motivNo);
					return gm->motivSel < 0 ? s : s + " *";
				};
				f->count = [=]() { return motivGroupCount() + 1; };
				f->current = [=]() { return gm ? gm->motivSel + 1 : 0; };
				f->item = [=](int i) {
					if (i == 0)
						return std::string("AUTO (the style's: ") + motivGroupName(motivGroupOf(gm ? gm->style : 2)) + ")";
					return std::string(motivGroupName(i - 1));
				};
				f->choose = [=](int i) {
					if (!gm || gm->motivSel == i - 1)
						return;
					if (gm->lock[t]) {
						gm->motivSel = i - 1;
						say("MOTIV IS LOCKED: THE GROUP COMES WITH THE NEXT NEW");
						return;
					}
					pushUndo();
					gm->motivSel = i - 1;
					regenerate(t, false);
				};
			}
			else
			f->value = [=]() {
				if (!gm)
					return std::string(typeName(t, styleType(2, t)));
				std::string s = typeName(t, gm->effectiveType(t));
				return gm->typeSel[t] < 0 ? s : s + " *";
			};
			if (t != T_LEAD) {
			f->count = [=]() { return typeCount(t) + 1; };
			f->current = [=]() { return gm ? gm->typeSel[t] + 1 : 0; };
			f->item = [=](int i) {
				if (i == 0)
					return std::string("AUTO (the style's: ") + typeName(t, styleType(gm ? gm->style : 2, t)) + ")";
				return std::string(typeName(t, i - 1));
			};
			f->choose = [=](int i) {
				if (!gm || gm->typeSel[t] == i - 1)
					return;
				if (gm->lock[t]) {
					// locked: the type is kept for the next NEW after unlocking, the notes stay
					gm->typeSel[t] = i - 1;
					say(std::string(TRACK_NAMES[t]) + " IS LOCKED: THE TYPE COMES WITH THE NEXT NEW");
					return;
				}
				pushUndo();
				gm->typeSel[t] = i - 1;
				regenerate(t, false);
			};
			}
			TButton* n = place<TButton>(this, BN[t]);
			n->label = "NEW";
			n->col = NEWCOL;
			n->textCol = WHITE;
			n->act = [=]() { regenerate(t); };
			TButton* l = place<TButton>(this, BL[t]);
			l->label = "LOCK";
			l->lit = [=]() { return gm && gm->lock[t]; };
			l->act = [=]() {
				if (gm)
					gm->lock[t] = !gm->lock[t];
			};
			TButton* m = place<TButton>(this, BM[t]);
			m->label = "MUTE";
			m->lit = [=]() { return gm && gm->mute[t]; };
			m->colOf = [=]() { return gm && gm->mute[t] ? dark(TRACK_COL[t], 0.6f) : BTN; };
			m->act = [=]() {
				if (gm)
					gm->mute[t] = !gm->mute[t];
			};
		}
		// the display, the timeline in it (click: jump there at the end of the bar) and its keys
		Drawn* d = place<Drawn>(this, L::DISP_MAIN);
		d->paintLit = [=](const DrawArgs& a) { drawDisplay(a.vg, d->box.size); };
		dispBox = d->box;
		struct Timeline : widget::OpaqueWidget {
			GenraTechnoWidget* w = nullptr;
			void onButton(const ButtonEvent& e) override {
				if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT && w->inBand(e.pos)) {
					w->jumpAt(e.pos.x);
					e.consume(this);
				}
			}
			void onHover(const HoverEvent& e) override {
				w->hover = e.pos;
				OpaqueWidget::onHover(e);
			}
			void onLeave(const LeaveEvent& e) override { w->hover = Vec(-1, -1); }
		};
		Timeline* tl = new Timeline;
		tl->w = this;
		tl->box = d->box;
		addChild(tl);
		TButton* pv = place<TButton>(this, L::BTN_PREV);
		pv->label = "< PART";
		pv->fontSize = 7.5f;
		pv->act = [=]() { partStep(-1); };
		TButton* nx = place<TButton>(this, L::BTN_NEXT);
		nx->label = "PART >";
		nx->fontSize = 7.5f;
		nx->act = [=]() { partStep(1); };
		TButton* mn = place<TButton>(this, L::BTN_MAIN);
		mn->label = "PATTERN";
		mn->fontSize = 8.f;
		mn->colOf = [=]() { return gm && gm->mainMode.load() ? MODECOL : BTN; };
		mn->textCol = WHITE;
		mn->act = [=]() {
			if (!gm)
				return;
			gm->mainMode = true;
			if (gm->running.load())
				gm->mainReq = true;
		};
		TButton* sg = place<TButton>(this, L::BTN_SONGMODE);
		sg->labelOf = [=]() { return std::string(gm && gm->pubSongMode.load() ? "ABLAUF SONG" : "LIVE SONG"); };
		sg->fontSize = 7.f;
		sg->colOf = [=]() { return gm && !gm->mainMode.load() ? MODECOL : BTN; };
		sg->textCol = WHITE;
		sg->act = [=]() {
			if (!gm || !gm->mainMode.load())
				return;
			gm->mainMode = false;
			gm->jumpBar = 0;
			if (!gm->running.load())
				gm->runReq = true;
		};
		// ---- the pages MAIN | SONG: what the page SONG covers (display, fields, tracks, STOP / PLAY) is MAIN's only
		{
			const Rect cover[3] = {mmRect(L::DISP_MAIN).grow(Vec(2, 2)), Rect(mm2px(Vec(4, 49)), mm2px(Vec(152, 7.5))),
			                       Rect(mm2px(Vec(4, 58)), mm2px(Vec(236, 43)))};
			const Rect head[2] = {mmRect(L::BTN_STOP), mmRect(L::BTN_PLAY)};
			for (widget::Widget* w : children) {
				if (w == getPanel())
					continue;
				Vec c = w->box.getCenter();
				bool in = false;
				for (const Rect& r : cover)
					in = in || r.contains(c);
				for (const Rect& r : head)
					in = in || r.contains(c);
				if (in)
					mainOnly.push_back(w);
			}
		}
		TButton* tm = place<TButton>(this, L::TAB_MAIN);
		tm->label = "MAIN";
		tm->fontSize = 8.f;
		tm->colOf = [=]() { return songPageOn() ? BTN : mixc(BTN, RED, 0.7f); };
		tm->textCol = WHITE;
		tm->act = [=]() {
			if (gm)
				gm->params[GenraTechno::PAGE_PARAM].setValue(0.f);
		};
		TButton* ts = place<TButton>(this, L::TAB_SONG);
		ts->label = "SONG";
		ts->fontSize = 8.f;
		ts->colOf = [=]() { return songPageOn() ? mixc(BTN, RED, 0.7f) : BTN; };
		ts->textCol = WHITE;
		ts->act = [=]() {
			if (gm)
				gm->params[GenraTechno::PAGE_PARAM].setValue(1.f);
		};
		if (module)
			ts->map(module, GenraTechno::PAGE_PARAM); // MIDI-MAP: over half SONG, under half MAIN
		songPage = songPageNew(module, box.size);
		songPage->visible = false;
		addChild(songPage);
	}

	void drawDisplay(NVGcontext* vg, Vec sz) {
		// 2.2.0 (sketch 28.11.2026): left the part that plays, big, with bar, tempo and key; right the track lanes as in
		// the old GENRA: 16 steps of the bar that plays per track, the step that plays framed
		using namespace tui;
		auto f = bold();
		auto X = [](float m) { return mm2px(m); };
		int st = gm ? gm->style : 2;
		const Style& s = styles()[st];
		bool run = gm && gm->running.load();
		bool inMain = gm && (run ? gm->pubMain.load() : gm->mainMode.load());
		int part = gm ? (run ? gm->pubPart.load() : (inMain ? (gm->loopPart.load() >= 0 ? gm->loopPart.load() : (int) P_DROP) : (int) P_INTRO))
		              : (int) P_DROP;
		NVGcolor pc = PART_COL[part % 6];
		text(vg, f, X(3.f), X(5.0f), PART_NAMES[part % 6], 15.f, run ? pc : dark(pc, 0.6f), NVG_ALIGN_LEFT, 1.2f);
		std::string l1;
		if (!gm)
			l1 = "BAR 3 / 16  ·  NEXT BREAK";
		else if (inMain)
			l1 = string::f("PATTERN  ·  LOOP AS %s  ·  BAR %d / 8", PART_NAMES[part % 6], run ? gm->pubSecBar.load() + 1 : 1);
		else if (run)
			l1 = string::f("BAR %d / %d  ·  NEXT %s", gm->pubSecBar.load() + 1, gm->pubSecBars.load(), PART_NAMES[gm->pubNextPart.load() % 6]);
		else
			l1 = "STOPPED  ·  CLICK A PART OR PLAY";
		float bpm = gm ? gm->bpm() : s.bpm;
		float sw = gm ? gm->params[GenraTechno::SWING_PARAM].getValue() : s.swing;
		std::string l2 = string::f("%s %s  ·  %.0f BPM  ·  SWING %.0f%%", KEY_NAMES[gm ? gm->key : 9],
		                           SCALES[gm ? gm->effectiveScale() : s.mode].name, bpm, sw);
		if (flashT > 0.f)
			textFit(vg, f, X(3.f), X(9.9f), flash, 7.5f, X(87.f), YEL, NVG_ALIGN_LEFT, 0.6f);
		else
			textFit(vg, f, X(3.f), X(9.9f), l1, 7.f, X(41.f), DIM, NVG_ALIGN_LEFT, 0.6f);
		textFit(vg, f, X(3.f), X(13.1f), l2, 7.f, X(41.f), DIM, NVG_ALIGN_LEFT, 0.6f);
		// the lanes (2.2.0, smaller): 16 steps of the bar that plays per track, the step that plays framed
		bool on[NUM_TRACKS][16] = {};
		int cur = 5;
		if (gm)
			gm->lanes(on, &cur);
		else
			for (int t = 0; t < NUM_TRACKS; t++)
				for (int i = 0; i < 16; i++)
					on[t][i] = (i * 7 + t * 5) % 11 < (5 - t);
		static const char* const LN[NUM_TRACKS] = {"DRUMS", "BASS", "STAB", "MOTIV", "ATMO"};
		float lx = 95.5f, stp = 3.25f;
		for (int t = 0; t < NUM_TRACKS; t++) {
			float y = 1.7f + t * 2.75f;
			NVGcolor col = TRACK_COL[t];
			bool muted = gm && gm->mute[t];
			text(vg, f, X(lx - 1.6f), X(y + 1.1f), LN[t], 5.5f, muted ? dark(col, 0.45f) : col, NVG_ALIGN_RIGHT, 0.6f);
			for (int i = 0; i < 16; i++) {
				float x = lx + i * stp;
				roundRect(vg, X(x), X(y), X(stp - 0.6f), X(2.2f), X(0.3f), on[t][i] ? col : nvgRGB(0x22, 0x23, 0x2a));
				if (i == cur)
					frame(vg, X(x - 0.25f), X(y - 0.25f), X(stp - 0.1f), X(2.7f), X(0.4f), WHITE, X(0.25f));
			}
		}
		// the song along the bottom (as before 2.2.0): sections in their colours, where we are; a click jumps there
		std::vector<Section> secs;
		if (gm) {
			std::lock_guard<std::mutex> lk(gm->viewMx);
			secs = gm->view.sections;
		}
		float x0 = tlX0(), x1 = tlX1(), y = X(17.3f), h = X(5.2f);
		int total = std::max(1, songBars(secs));
		float x = x0;
		int curIdx = gm ? gm->pubSecIdx.load() : 3;
		int mainIdx = 0;
		for (int i = (int) secs.size() - 1; i >= 0; i--)
			if (secs[i].part == P_DROP)
				mainIdx = i;
		if (inMain)
			curIdx = mainIdx;
		int hoverSec = -1;
		if (hover.x >= 0 && inBand(hover))
			barAt(hover.x, &hoverSec);
		for (size_t i = 0; i < secs.size(); i++) {
			float w = (x1 - x0) * secs[i].bars / total;
			bool now = (int) i == curIdx && gm && (run || inMain);
			NVGcolor c = PART_COL[secs[i].part % 6];
			roundRect(vg, x + 0.5f, y, std::max(1.f, w - 1.f), h, 1.2f, now ? c : dark(c, inMain ? 0.3f : 0.5f));
			if ((int) i == hoverSec)
				frame(vg, x + 0.5f, y, std::max(1.f, w - 1.f), h, 1.2f, WHITE, 1.2f);
			if (w > 26)
				textFit(vg, f, x + w / 2, y + h / 2 + 0.5f, PART_NAMES[secs[i].part % 6], 6.5f, w - 4, now ? BG : (inMain ? DIM : TXT),
				        NVG_ALIGN_CENTER, 0.6f);
			x += w;
		}
		if (run && !inMain) {
			float pos = (gm->pubSongBar.load() + gm->pubStepInBar.load() / 16.f) / total;
			float px = x0 + (x1 - x0) * std::min(1.f, pos);
			roundRect(vg, px - 0.8f, y - 2, 1.6f, h + 4, 0.5f, WHITE);
		}
		if (hoverSec >= 0) // where a click goes, in the first line
			text(vg, f, X(47.f), X(9.9f), std::string("CLICK: JUMP › ") + PART_NAMES[secs[hoverSec].part % 6], 6.5f, WHITE, NVG_ALIGN_LEFT, 0.5f);
	}

	void step() override {
		{ // the page shown
			int pg = songPageOn() ? 1 : 0;
			if (pg != pageShown) {
				pageShown = pg;
				for (widget::Widget* w : mainOnly)
					w->visible = pg == 0;
				if (songPage)
					songPage->visible = pg == 1;
			}
		}
		ModuleWidget::step();
		if (!btnsMapped) { // the buttons for MIDI-MAP (the panel is built by now)
			tui::mapButtons(this, module, GenraTechno::BTN_PARAM, BTNS, NUM_BTNS);
			if (gm)
				tui::mapFields(this, module, GenraTechno::FLD_PARAM, FLDS, NUM_FLDS, &gm->jsonCode);
			if (gm && bars)
				bars->mapSelect(module, GenraTechno::BARS_PARAM, nullptr); // (its own param: the state itself)
			btnsMapped = true;
		}
		if (!gm)
			return;
		float dt = APP->window->getLastFrameDuration();
		if (flashT > 0.f)
			flashT -= dt;
		delete gm->spent.exchange(nullptr);
		// KEY and SCALE show the pattern that plays (an ABLAUF pad may be in another key)
		{
			int k = gm->pat.key % 12, m = gm->pat.mode;
			if (k != seenKey || m != seenMode) {
				if (seenKey >= 0) {
					gm->key = k;
					if (m != gm->effectiveScale() && m < NUM_SCALES)
						gm->scaleSel = m == styles()[gm->style].mode ? -1 : m;
				}
				seenKey = k;
				seenMode = m;
			}
		}
		int nr = gm->newReq.exchange(0);
		if (nr) {
			if (nr & (1 << 5))
				regenerate(-1);
			else
				for (int t = 0; t < NUM_TRACKS; t++)
					if (nr & (1 << t))
						regenerate(t);
		}
		int mr = gm->mutateReq.exchange(0);
		if (mr)
			mutateTracks(mr, 0.3f);
		// the LEN knobs act at once on the pattern; back on 0 the track gets the length it had before the knob took over
		for (int t = 0; t < NUM_TRACKS; t++) {
			float v = gm->params[GenraTechno::LEN_PARAM + t].getValue();
			if (v != lastLen[t]) {
				if (lastLen[t] >= 0.f) {
					if (v > 0.f) {
						if (lastLen[t] == 0.f || origLen[t] <= 0)
							origLen[t] = gm->pat.trackLen(t);
						gm->pat.len[t] = (uint8_t) clamp((int) v, 1, 64);
					}
					else
						gm->pat.len[t] = (uint8_t) clamp(origLen[t] > 0 ? origLen[t] : 16 * std::max(1, (int) gm->pat.bars), 1, 64);
					gm->userEdit(gm->pat);
				}
				lastLen[t] = v;
			}
		}
		// MOTIV: VARY, RANGE, OCT and DENS turn the same motif (once the knob rests a moment; one UNDO step per turn)
		{
			float mv[4] = {gm->params[GenraTechno::MOTIV_VARY_PARAM].getValue(), gm->params[GenraTechno::MOTIV_RANGE_PARAM].getValue(),
			               gm->params[GenraTechno::MOTIV_OCT_PARAM].getValue(), gm->params[GenraTechno::DENS_PARAM + T_LEAD].getValue()};
			bool changed = false;
			for (int i = 0; i < 4; i++)
				if (mv[i] != motivLast[i])
					changed = true;
			if (gm->jsonCode != motivCode) { // a patch or preset loaded: its knobs, not a turn
				motivCode = gm->jsonCode;
				changed = false;
			}
			if (changed && motivSeen && !gm->lock[T_LEAD]) {
				if (motivIdle > 0.5f)
					pushUndo();
				motivIdle = 0.f;
				motivDirty = true;
			}
			for (int i = 0; i < 4; i++)
				motivLast[i] = mv[i];
			motivSeen = true;
			motivIdle += dt;
			if (motivDirty && motivIdle > 0.15f) {
				motivDirty = false;
				Pattern p = gm->pat;
				generate(p, gm->settings(), gm->motivSeed, T_LEAD);
				gm->post(p, !gm->running.load());
				gm->userEdit(p);
			}
		}
		// song length and tempo: a new plan
		float len = gm->params[GenraTechno::LENGTH_PARAM].getValue(), bp = gm->params[GenraTechno::BPM_PARAM].getValue();
		if (std::fabs(len - lastLength) > 0.25f || std::fabs(bp - lastBpm) > 4.f) {
			if (lastLength >= 0.f)
				gm->rebuildPlan();
			lastLength = len;
			lastBpm = bp;
		}
		// a knob turned: its value in the display for a moment
		for (int i = 0; i < GenraTechno::BTN_PARAM; i++) { // the knobs (not the buttons and fields)
			float v = gm->params[i].getValue();
			if (paramsSeen && v != lastParam[i]) {
				engine::ParamQuantity* pq = gm->paramQuantities[i];
				flash = pq ? string::uppercase(pq->getLabel()) + ": " + pq->getDisplayValueString() + pq->getUnit() : "";
				if (i >= GenraTechno::LEN_PARAM && i < GenraTechno::LEN_PARAM + 5 && v == 0.f)
					flash = std::string(TRACK_NAMES[i - GenraTechno::LEN_PARAM]) + " LOOP LENGTH: THE PATTERN'S";
				flashT = 1.5f;
			}
			lastParam[i] = v;
		}
		paramsSeen = true;
	}

	void appendContextMenu(Menu* menu) override {
		if (!gm)
			return;
		if (songPage)
			songPageMenu(songPage, menu);
		menu->addChild(new MenuSeparator);
		menu->addChild(createBoolPtrMenuItem("RUN as gate (runs while high)", "", &gm->runGate));
		menu->addChild(createSubmenuItem("MOTIV density per part", "", [=](Menu* m) {
			m->addChild(createMenuLabel("How much of the motif plays (0 %: none)"));
			for (int pt = 0; pt < 6; pt++)
				m->addChild(createSubmenuItem(PART_NAMES[pt], string::f("%d %%", (int) std::round(gm->motivPartDens[pt] * 100.f)),
				                              [=](Menu* mm) {
					                              for (int v = 0; v <= 100; v += 25)
						                              mm->addChild(createCheckMenuItem(
						                                  string::f("%d %%", v), "",
						                                  [=]() { return (int) std::round(gm->motivPartDens[pt] * 100.f) == v; },
						                                  [=]() { gm->motivPartDens[pt] = v / 100.f; }));
				                              }));
		}));
		menu->addChild(createMenuItem("Export the pattern as MIDI", "", [=]() {
			std::vector<const Pattern*> ps = {&gm->pat};
			std::vector<uint8_t> d = songMidi(ps, std::vector<Section>(), gm->bpm(), gm->params[GenraTechno::ENERGY_PARAM].getValue(), false,
			                                   -1, gm->barsNow());
			std::string err;
			midifolder::save(std::string("GENRA TECHNO ") + styles()[gm->style].name, d, &err);
		}));
		menu->addChild(createMenuItem("Export the LIVE song as MIDI", "", [=]() {
			std::vector<Section> s;
			{
				std::lock_guard<std::mutex> lk(gm->viewMx);
				s = gm->view.sections;
			}
			std::vector<const Pattern*> ps = {&gm->pat};
			for (Section& x : s)
				x.pad = 0;
			std::vector<uint8_t> d = songMidi(ps, s, gm->bpm(), gm->params[GenraTechno::ENERGY_PARAM].getValue(), true,
			                                   -1, gm->barsNow());
			std::string err;
			midifolder::save(std::string("GENRA TECHNO song ") + styles()[gm->style].name, d, &err);
		}));
		menu->addChild(createBoolMenuItem("LIVE song: DJ intro and outro (32 bars, drums only)", "",
		                                  [=]() { return gm->liveDj; },
		                                  [=](bool v) {
			                                  gm->liveDj = v;
			                                  gm->rebuildPlan();
		                                  }));
		midifolder::appendMenu(menu);
	}
};

Model* modelGenraTechno = createModel<GenraTechno, GenraTechnoWidget>("GenraTechno");

// MAP-X's ready-made map (shared/src/mapx/MapX.cpp: X_SONG, the Launchpad's ABLAUF keys) counts on this id
static_assert(GenraTechno::S_ROW_PARAM == 61, "GENRA TECHNO's page SONG params moved: update MAP-X's X_SONG");
static_assert(GenraTechno::UPART_PARAM == 95 && GenraTechno::CSONG_PARAM == 96, "update MAP-X's X_UPART / X_CSONG");
