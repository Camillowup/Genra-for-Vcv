// SPDX-License-Identifier: GPL-3.0-only
// The TheoryBoard as GENRA CHOP's controller (23 Dec 2026, sketches Project-2501 entwuerfe/theoryboard/). The board runs
// TBOSS with a GENRA mode (hold 5 + 12): 96 pads (channel 1, note 24 * row + column, row 0 at the bottom), 43 buttons
// (channel 2: 0-4 navigation, 5-18 the middle, 19-30 C..B, 31-42 5 12 M1-M7 U1-U3); it shows the colours (channel 1),
// the lights of the middle (channel 2) and four lines of text (channels 3-6) sent here. No SysEx.
//   the four outer columns left: NEW MUTE LOCK CLEAR of DRUMS BASS MELODY PADS, right: the song's parts, PATT, HIRN, NEW
//   ALL …; between them the page: STEPS, SPUREN, SONG, BREAK, KISTE, SPIELEN (buttons C..F)
#include "../GenraChopModule.hpp"
#include "../../../shared/src/core/BreakGrid.hpp"
#include "../../../shared/src/core/KisteGrid.hpp"
#include "../../../shared/src/core/MiniPages.hpp"
#include "../../../shared/src/core/TheoryBoard.hpp"
#include "../../../shared/src/schlag/SchlagDraw.hpp"
#include "../hh/Song.hpp"
#include <array>
#include <map>

std::string songSaveToPad(GenraChop* host); // ChopAblauf.cpp

namespace {

enum Pg { P_STEPS, P_SPUREN, P_SONG, P_BREAK, P_KISTE, P_PLAY, NUM_PG };
const char* const PG_NAME[NUM_PG] = {"STEPS", "TRACKS", "SONG", "BREAK", "KISTE", "PLAY"};
// HIRN's parameters (testmodulesvcv/genra-hirn/src/Hirn.cpp)
enum { H_LIKE = 1, H_SKIP = 2, H_UNDO = 9, H_SUGG = 10 };
// the drums of STEPS in the pads' order (as on the APC mini), as SCHLAG's tracks (KICK SNARE CLAP RIM CH OH TOM PERC)
const int DORDER[8] = {0, 1, 4, 5, 2, 3, 6, 7};
const char* const DNAME[8] = {"KICK", "SNARE", "CH", "OH", "CLAP", "RIM", "TOM", "PERC"};
// Novation's palette
enum { K_OFF = 0, K_GREY = 1, K_WHITE = 3, K_RED = 5, K_RED_D = 7, K_ORG = 9, K_ORG_D = 11, K_YEL = 13, K_YEL_D = 15, K_GRN = 21,
       K_GRN_D = 23, K_CYA = 37, K_CYA_D = 39, K_SKY = 41, K_BLU = 45, K_BLU_D = 47, K_VIO = 49, K_VIO_D = 51, K_PNK = 57, K_PNK_D = 59 };

/** What a pad or button does. */
struct Act {
	enum Kind { NONE, MINI, HIRN, PATT, FN };
	Kind kind = NONE;
	int a = 0, b = 0; // MINI: page, cell; HIRN: parameter; PATT: -1 / +1; FN: Fn, argument
	const char* name = nullptr;
	Act() {}
	Act(Kind k, int a, int b, const char* n) : kind(k), a(a), b(b), name(n) {}
};
enum Fn { F_PAGE, F_VIEW, F_BPM, F_DSEL, F_BAR, F_DSCROLL, F_FOLLOW, F_LEN, F_COPY, F_PASTE, F_GRAB, F_CLRALL, F_ONLY, F_MUTEROW, F_CLRROW,
          F_BOCT, F_MOCT, F_REPLACE, F_SAVE, F_STEPUNDO };
Act mini(int page, int row, int col) { return {Act::MINI, page, row * 8 + col, nullptr}; }
Act fn(Fn f, int arg, const char* name) { return {Act::FN, f, arg, name}; }

struct Board : theoryboard::Board {
	// ---- audio thread -> UI thread
	static const int QN = 256;
	std::atomic<uint32_t> q[QN];
	std::atomic<uint32_t> qw{0};
	uint32_t qr = 0;
	std::atomic<bool> on{false};
	std::atomic<bool> fresh{true}; // everything has to be sent again
	std::atomic<int> pg{P_BREAK};
	std::atomic<GenraChop*> chopA{nullptr};
	std::atomic<uint32_t> chopEp{0};
	std::atomic<int> bassOct{0}, melOct{0}, keyRoot{5}, scaleA{0};
	std::atomic<int> padHit{-1};
	// what each held pad began (audio thread): the page may change meanwhile
	struct Held {
		int8_t kind = 0; // 1 BREAK cell, 2 KISTE cell, 3 live note, 4 UI
		int16_t a = 0, b = 0;
	} held[96];
	std::atomic<int64_t> heardAt{-1000000}; // (ms)
	// ---- UI thread
	int view = 0;     // the display: 0 the page, 1 the tracks, 2 the song
	int dsel = 0, dtop = 0;
	uint8_t sentPad[96], sentLight[19];
	char sentText[4][22];
	uint8_t sentMark[4];
	double lastHello = -10, lastFull = 0;
	std::string note1, note2;
	double noteAt = -10;
	struct Press {
		int key;
		int64_t mod;
		int param;
		float off;
		double at;
		bool up;
	};
	std::vector<Press> presses;
	int64_t fxId = -1, hirnId = -1, schlagId = -1;
	double lastFind = -10;
	std::vector<schlagdraw::Grid> undoG;
	std::vector<std::shared_ptr<hh::Pattern>> undoP; // the drums before each change on STEPS without SCHLAG DRAW
	schlagdraw::Cell clip[8][16];
	hh::Hit clipHit[8][16];
	int hasClip = 0; // 1 SCHLAG DRAW, 2 the pattern
	int stepBar = 0; // without SCHLAG DRAW
	bool stepFollow = true;

	Board() {
		for (auto& x : q)
			x = 0;
		forget();
	}
	void forget() {
		std::memset(sentPad, 0xff, sizeof(sentPad));
		std::memset(sentLight, 0xff, sizeof(sentLight));
		std::memset(sentText, 0, sizeof(sentText));
		std::memset(sentMark, 0xff, sizeof(sentMark));
	}
	static int64_t nowMs() { return (int64_t) (system::getTime() * 1000.0); }
	bool ready() override { return on.load() && nowMs() - heardAt.load() < 5000; }
	std::string page() override { return PG_NAME[clamp(pg.load(), 0, NUM_PG - 1)]; }
	void resend() override { fresh = true; }
	json_t* toJson() override {
		return json_pack("{s:i,s:i,s:i,s:i,s:i}", "page", pg.load(), "bassOct", bassOct.load(), "melOct", melOct.load(), "drum", dsel, "view", view);
	}
	void fromJson(json_t* r) override {
		auto g = [&](const char* k, int d, int lo, int hi) {
			json_t* j = json_object_get(r, k);
			return j ? clamp((int) json_integer_value(j), lo, hi) : d;
		};
		pg = g("page", P_BREAK, 0, NUM_PG - 1);
		bassOct = g("bassOct", 0, -1, 3);
		melOct = g("melOct", 0, -2, 2);
		dsel = g("drum", 0, 0, 7);
		dtop = clamp(dsel - 3, 0, 4);
		view = g("view", 0, 0, 2);
	}

	// ---------------------------------------------------------------- audio thread
	GenraChop* chopNow() {
		GenraChop* g = chopA.load();
		return g && ChopRegistry::get().epoch.load() == chopEp.load() ? g : nullptr;
	}
	/** SPIELEN: the note of a pad (-1: none). side 0 bass, 1 melody; only the key's notes, a row an octave. */
	int noteOf(int side, int row, int col) {
		int n = (side ? 48 + 12 * melOct.load() : 24 + 12 * bassOct.load()) + keyRoot.load() + 12 * row + hh::scaleStep(scaleA.load(), col);
		return n >= 0 && n < 128 ? n : -1;
	}
	void toUi(int kind, int num, int vel) {
		uint32_t w = qw.load(std::memory_order_relaxed);
		q[w % QN].store(0x80000000u | (uint32_t) (kind << 16) | (uint32_t) (num << 8) | (uint32_t) vel, std::memory_order_relaxed);
		qw.store(w + 1, std::memory_order_release);
	}
	void letGo(int n) {
		Held h = held[n];
		held[n] = Held();
		if (h.kind == 1) {
			if (breakgrid::Host* b = breakgrid::Registry::get().first())
				b->push(h.a, 0);
		} else if (h.kind == 2) {
			if (kistegrid::Host* k = kistegrid::Registry::get().first())
				k->push(h.a, 0);
		} else if (h.kind == 3) {
			if (GenraChop* g = chopNow())
				g->queueLive(h.a, h.b, 0);
		} else if (h.kind == 4)
			toUi(0, n, 0);
	}
	void midi(const rack::midi::Message& m) override {
		if (m.bytes.size() < 3)
			return;
		int st = m.bytes[0], a = m.bytes[1] & 0x7f, v = m.bytes[2] & 0x7f;
		if (st == 0xbf && a == 119) { // GENRA mode on / off at the board
			bool now = v > 0;
			if (now != on.load()) {
				fresh = true;
				if (!now)
					for (int n = 0; n < 96; n++)
						letGo(n);
			}
			on = now;
			heardAt = nowMs();
			return;
		}
		if (!on.load())
			return; // TBOSS plays: not for us
		heardAt = nowMs();
		int hi = st >> 4, ch = st & 15;
		if (ch == 1 && (hi == 8 || hi == 9) && a < 43)
			return toUi(1, a, hi == 9 ? v : 0);
		if (ch != 0 || a >= 96)
			return;
		int row = a / 24, col = a % 24;
		if (hi == 0xa) {
			if (held[a].kind == 1)
				if (breakgrid::Host* b = breakgrid::Registry::get().first())
					b->touch(held[a].a, v);
			return;
		}
		if (hi == 8 || (hi == 9 && !v))
			return letGo(a);
		if (hi != 9)
			return;
		letGo(a);
		Held& h = held[a];
		int page = pg.load();
		bool in = col >= 4 && col < 20;
		int side = col >= 12, cell = in ? (side ? (row + 4) * 8 + col - 12 : row * 8 + col - 4) : -1;
		if (in && page == P_BREAK) {
			h.kind = 1, h.a = (int16_t) cell;
			if (breakgrid::Host* b = breakgrid::Registry::get().first())
				b->push(cell, v);
		} else if (in && page == P_KISTE) {
			h.kind = 2, h.a = (int16_t) cell;
			if (kistegrid::Host* k = kistegrid::Registry::get().first())
				k->push(cell, v);
		} else if (in && page == P_PLAY) {
			int n = noteOf(side, row, side ? col - 12 : col - 4);
			if (n >= 0) {
				h.kind = 3, h.a = (int16_t) (side ? hh::T_MEL : hh::T_BASS), h.b = (int16_t) n;
				if (GenraChop* g = chopNow())
					g->queueLive(h.a, n, v);
			}
		} else if (side && in && page == P_SPUREN) { // the chops 1-32
			int pad = row * 8 + col - 12;
			if (GenraChop* g = chopNow()) {
				g->queuePad(pad, v / 127.f);
				padHit = pad;
			}
		} else {
			h.kind = 4;
			toUi(0, a, v);
		}
	}

	// ---------------------------------------------------------------- UI thread: what the pads and buttons do
	static Act outer(int row, int col) { // col 0-3 left, 4-7 right; row 0 at the bottom
		static const char* const N[4][4] = {{"CLEAR DR", "CLEAR BS", "CLEAR ML", "CLEAR PD"}, {"LOCK DR", "LOCK BS", "LOCK ML", "LOCK PD"},
		                                    {"MUTE DR", "MUTE BS", "MUTE ML", "MUTE PD"}, {"NEW DR", "NEW BS", "NEW ML", "NEW PD"}};
		if (col < 4) {
			Act a = mini(minipages::P_SPUREN, 4 - row, col); // NEW row 1, MUTE 2, LOCK 3, CLEAR 4 of the Mini's page
			a.name = N[row][col];
			return a;
		}
		int c = col - 4;
		Act a;
		if (row == 3)
			a = mini(minipages::P_START, 7, 4 + c); // INTRO VERSE HOOK BRIDGE
		else if (row == 2) {
			if (c < 2)
				a = mini(minipages::P_START, 6, 4 + c); // BREAK OUTRO
			else
				a = {Act::PATT, c == 2 ? -1 : 1, 0, c == 2 ? "PATT <" : "PATT >"};
		} else if (row == 1) {
			static const int H[4] = {H_SUGG, H_UNDO, H_LIKE, H_SKIP};
			static const char* const HN[4] = {"HIRN SUGGEST", "HIRN UNDO", "HIRN LIKE", "HIRN SKIP"};
			a = {Act::HIRN, H[c], 0, HN[c]};
		} else {
			static const int P[4][2] = {{0, 4}, {1, 5}, {0, 5}, {0, 6}}; // NEW ALL, LOCK ALL, MAIN/SONG, REC
			a = mini(minipages::P_SPUREN, P[c][0], P[c][1]);
		}
		return a;
	}
	Act padAct(int page, int n) {
		int row = n / 24, col = n % 24;
		if (page == P_STEPS && col >= 20) {
			int c = col - 20;
			if (row >= 2)
				return fn(F_DSEL, (3 - row) * 4 + c, DNAME[(3 - row) * 4 + c]);
			static const char* const B[4] = {"BAR 1", "BAR 2", "BAR 3", "BAR 4"};
			if (row == 1)
				return fn(F_BAR, c, B[c]);
			static const Fn F[4] = {F_DSCROLL, F_DSCROLL, F_FOLLOW, F_LEN};
			static const char* const FN_[4] = {"DRUMS UP", "DRUMS DOWN", "FOLLOW", "LEN"};
			return fn(F[c], c == 0 ? -1 : 1, FN_[c]);
		}
		if (col < 4 || col >= 20)
			return outer(row, col < 4 ? col : col - 16);
		int cell = col < 12 ? row * 8 + col - 4 : (row + 4) * 8 + col - 12;
		if (page == P_SONG)
			return mini(minipages::P_SONG, cell / 8, cell % 8);
		if (page == P_SPUREN && col < 12) {
			int c = col - 4;
			if (row == 3) {
				static const int P[8][2] = {{1, 4}, {2, 4}, {3, 4}, {-1, 0}, {5, 0}, {5, 1}, {5, 2}, {5, 3}};
				return P[c][0] < 0 ? Act() : mini(minipages::P_SPUREN, P[c][0], P[c][1]);
			}
			if (row == 2)
				return mini(minipages::P_START, c < 4 ? 5 : 4, 4 + c % 4); // the FX
			if (row == 1) {
				static const int P[5][3] = {{minipages::P_SPUREN, 0, 7}, {minipages::P_SPUREN, 0, 3}, {minipages::P_SPUREN, 0, 2},
				                            {minipages::P_START, 6, 6}, {minipages::P_START, 6, 7}};
				return c < 5 ? mini(P[c][0], P[c][1], P[c][2]) : Act();
			}
		}
		return Act();
	}
	Act buttonAct(int page, int b) {
		static const char* const PN[NUM_PG] = {"STEPS", "TRACKS", "SONG", "BREAK", "KISTE", "PLAY"};
		if (b < 5) {
			static const Act N[5] = {{Act::FN, F_VIEW, -1, nullptr}, {Act::FN, F_BPM, 1, nullptr}, {Act::FN, F_VIEW, 0, nullptr},
			                         {Act::FN, F_BPM, -1, nullptr}, {Act::FN, F_VIEW, 1, nullptr}};
			return N[b];
		}
		if (b < 19) { // the middle: VOICING I II III guitar, SPREAD I II III, V -3 .. +3
			static const int P[14][3] = {{0, 1, 4}, {0, 2, 4}, {0, 3, 4}, {0, 0, 3}, {0, 5, 2}, {0, 5, 0}, {0, 5, 1},
			                             {1, 5, 4}, {1, 5, 5}, {1, 5, 6}, {1, 5, 7}, {1, 4, 4}, {1, 4, 5}, {1, 4, 6}};
			const int* p = P[b - 5];
			return mini(p[0] ? minipages::P_START : minipages::P_SPUREN, p[1], p[2]);
		}
		if (b < 31)
			return b - 19 < NUM_PG ? fn(F_PAGE, b - 19, PN[b - 19]) : Act();
		int m = b - 33; // M1..M7 = 0..6, U1..U3 = 7..9
		if (m == 7 || m == 8)
			return mini(minipages::P_SPUREN, 0, m - 7); // PLAY STOP
		if (m == 9)
			return page == P_STEPS && !(undoG.empty() && undoP.empty()) ? fn(F_STEPUNDO, 0, "UNDO STEPS") : mini(minipages::P_SPUREN, 0, 2);
		if (m >= 0 && page == P_STEPS) {
			static const Fn F[7] = {F_COPY, F_PASTE, F_GRAB, F_CLRALL, F_ONLY, F_MUTEROW, F_CLRROW};
			static const char* const N[7] = {"COPY BAR", "PASTE", "GRAB", "CLEAR ALL", "ADD/ONLY", "MUTE ROW", "CLEAR ROW"};
			return fn(F[m], 0, N[m]);
		}
		if (m >= 0 && page == P_PLAY && m < 6) {
			static const Fn F[6] = {F_BOCT, F_BOCT, F_MOCT, F_MOCT, F_REPLACE, F_SAVE};
			static const char* const N[6] = {"BASS OCT -", "BASS OCT +", "MEL OCT -", "MEL OCT +", "ADD/REPLACE", "SAVE TO PATT"};
			return fn(F[m], m == 0 || m == 2 ? -1 : 1, N[m]);
		}
		return Act();
	}
	void say(const std::string& a, const std::string& b = "") { note1 = a, note2 = b, noteAt = system::getTime(); }
	Module* find(int64_t& id, const char* plug, const char* slug) {
		Module* m = id >= 0 ? APP->engine->getModule(id) : nullptr;
		if (m)
			return m;
		id = -1;
		for (int64_t i : APP->engine->getModuleIds()) {
			Module* x = APP->engine->getModule(i);
			if (x && x->model && x->model->slug == slug && x->model->plugin && (plug ? x->model->plugin->slug == plug : x->model->plugin == pluginInstance)) {
				id = i;
				return x;
			}
		}
		return nullptr;
	}
	void press(int key, Module* m, int param, float onV, float offV) {
		m->params[param].setValue(onV);
		presses.push_back({key, m->id, param, offV, system::getTime(), false});
	}
	void releaseStep() {
		double now = system::getTime();
		for (size_t i = 0; i < presses.size();) {
			Press& p = presses[i];
			if (p.up && now - p.at > 0.03) {
				if (Module* m = APP->engine->getModule(p.mod))
					if (p.param < (int) m->params.size())
						m->params[p.param].setValue(p.off);
				presses.erase(presses.begin() + i);
			} else
				i++;
		}
	}
	/** The name a Mini's pad has, in the display's words. */
	static std::string nameOf(const Act& a) {
		if (a.name)
			return a.name;
		minipages::Fn f;
		if (a.kind == Act::MINI && minipages::chopPad(a.a, a.b, f) && f.name)
			return string::uppercase(f.name);
		return "";
	}
	void doAct(GenraChop* g, schlagdraw::SchlagDraw* dm, const Act& a, int key, int vel) {
		if (!vel) {
			for (Press& p : presses)
				if (p.key == key)
					p.up = true;
			return;
		}
		switch (a.kind) {
			case Act::MINI: {
				minipages::Fn f;
				if (!minipages::chopPad(a.a, a.b, f))
					return;
				Module* m = f.target == minipages::T_FX ? find(fxId, nullptr, "GenraChopFx") : f.target == minipages::T_SCHLAG ? find(schlagId, nullptr, "Schlag") : g;
				if (!m || f.param < 0 || f.param >= (int) m->paramQuantities.size() || !m->paramQuantities[f.param]) {
					say(nameOf(a), f.target == minipages::T_FX ? "NO CHOP FX" : "NO GENRA CHOP");
					return;
				}
				engine::ParamQuantity* pq = m->paramQuantities[f.param];
				float lo = pq->getMinValue(), hi = pq->getMaxValue();
				if (f.mode == minipages::M_TOGGLE) {
					bool up = pq->getValue() <= (lo + hi) / 2;
					pq->setValue(up ? hi : lo);
					say(nameOf(a), up ? "ON" : "OFF");
					return;
				}
				press(key, m, f.param, hi, lo);
				if (f.mode == minipages::M_ONCE)
					presses.back().up = true;
				say(nameOf(a));
				return;
			}
			case Act::HIRN: {
				Module* m = find(hirnId, "GenraHirn", "Hirn");
				say(nameOf(a), m ? "" : "NO HIRN IN THE RACK");
				if (m && a.a < (int) m->params.size())
					press(key, m, a.a, 1.f, 0.f);
				return;
			}
			case Act::PATT: { // the pattern pad beside the one playing (the empty ones left out)
				if (!g)
					return;
				int cur = -1, to = -1;
				float v[16];
				for (int i = 0; i < 16; i++) {
					v[i] = g->lights[GenraChop::SPAD_LIGHT + i].getBrightness();
					if (v[i] > 0.75f)
						cur = i;
				}
				for (int k = 1; k <= 16 && to < 0; k++) {
					int i = ((cur < 0 ? (a.a > 0 ? -1 : 16) : cur) + a.a * k + 32) % 16;
					if (v[i] > 0.25f && i != cur)
						to = i;
				}
				if (to < 0) {
					say(nameOf(a), "NO OTHER PATTERN");
					return;
				}
				Act b = mini(minipages::P_SONG, to / 4, 4 + to % 4);
				doAct(g, dm, b, key, vel);
				return;
			}
			case Act::FN: return doFn(g, dm, a);
			default: return;
		}
	}
	// ---- STEPS: SCHLAG DRAW's drawing, or without it GENRA CHOP's own drums
	int barsOf(GenraChop* g, schlagdraw::SchlagDraw* dm) { return dm ? dm->lenBars : 4; }
	int barOf(schlagdraw::SchlagDraw* dm) { return dm ? clamp(dm->page.load(), 0, dm->lenBars - 1) : stepBar; }
	void pushG(schlagdraw::SchlagDraw* dm) {
		undoG.push_back(dm->g);
		if (undoG.size() > 24)
			undoG.erase(undoG.begin());
	}
	/** GENRA CHOP's pattern changed by f, as from the GRID. */
	template <typename F>
	void editPat(GenraChop* g, F f) {
		hh::Pattern p;
		{
			std::lock_guard<std::mutex> lk(g->shareM);
			p = g->shared;
		}
		undoP.push_back(std::make_shared<hh::Pattern>(p));
		if (undoP.size() > 24)
			undoP.erase(undoP.begin());
		if (!p.edited[hh::T_DRUMS]) { // as heard (DENS): from now on fixed
			float dens = g->params[GenraChop::DENS_PARAM].getValue();
			for (auto& v : p.drum)
				for (hh::Hit& h : v)
					if (h.prio > dens)
						h = hh::Hit();
			p.edited[hh::T_DRUMS] = true;
		}
		f(p);
		g->putFromGrid(p);
	}
	void stepTap(GenraChop* g, schlagdraw::SchlagDraw* dm, int line, int s, int vel) {
		int t = DORDER[clamp(dtop + line, 0, 7)];
		dsel = clamp(dtop + line, 0, 7);
		if (dm) {
			int i = barOf(dm) * 16 + s;
			if (i < dm->len()) {
				pushG(dm);
				dm->tap(t, i);
				if (dm->g.c[t][i].on)
					dm->g.c[t][i].vel = clamp(0.35f + 0.65f * vel / 127.f, 0.05f, 1.f);
			}
		} else if (g)
			editPat(g, [&](hh::Pattern& p) {
				hh::Hit& h = p.drum[t][stepBar * 16 + s];
				bool was = h.vel > 0.f;
				h = hh::Hit();
				if (!was)
					h.vel = 0.35f + 0.65f * vel / 127.f;
			});
	}
	void doFn(GenraChop* g, schlagdraw::SchlagDraw* dm, const Act& a) {
		int arg = a.b;
		auto needDraw = [&]() {
			if (!dm)
				say(a.name ? a.name : "", "NEEDS SCHLAG DRAW");
			return dm != nullptr;
		};
		switch (a.a) {
			case F_PAGE: pg = arg; note1.clear(); noteAt = -10; view = 0; break;
			case F_VIEW: view = arg ? (view + arg + 3) % 3 : 0; noteAt = -10; break;
			case F_BPM:
				if (g) {
					engine::ParamQuantity* q = g->paramQuantities[GenraChop::BPM_PARAM];
					q->setValue(clamp(std::round(q->getValue()) + arg, q->getMinValue(), q->getMaxValue()));
					say("TEMPO", string::f("%.0f BPM", q->getValue()));
				}
				break;
			case F_DSEL:
				dsel = arg;
				dtop = clamp(dtop, std::max(0, dsel - 3), std::min(4, dsel));
				break;
			case F_DSCROLL: dtop = clamp(dtop + arg, 0, 4); break;
			case F_BAR:
				if (arg >= barsOf(g, dm)) {
					say(a.name, "LEN IS SHORTER");
					break;
				}
				if (dm)
					dm->follow = false, dm->page = arg;
				stepBar = arg, stepFollow = false;
				break;
			case F_FOLLOW:
				if (dm)
					dm->follow = !dm->follow;
				else
					stepFollow = !stepFollow;
				break;
			case F_LEN:
				if (needDraw()) {
					dm->lenBars = dm->lenBars >= 4 ? 1 : dm->lenBars * 2;
					dm->page = std::min(dm->page.load(), dm->lenBars - 1);
					say("LEN", string::f("%d BAR%s", dm->lenBars, dm->lenBars > 1 ? "S" : ""));
				}
				break;
			case F_COPY:
				say(a.name, string::f("BAR %d", barOf(dm) + 1));
				hasClip = dm ? 1 : g ? 2 : 0;
				if (dm) {
					for (int t = 0; t < 8; t++)
						for (int i = 0; i < 16; i++)
							clip[t][i] = dm->g.c[t][barOf(dm) * 16 + i];
				} else if (g) {
					std::lock_guard<std::mutex> lk(g->shareM);
					for (int t = 0; t < 8; t++)
						for (int i = 0; i < 16; i++)
							clipHit[t][i] = g->shared.drum[t][stepBar * 16 + i];
				}
				break;
			case F_PASTE:
				if (!hasClip || hasClip != (dm ? 1 : 2)) {
					say(a.name, "NOTHING COPIED");
					break;
				}
				say(a.name, string::f("BAR %d", barOf(dm) + 1));
				if (dm) {
					pushG(dm);
					for (int t = 0; t < 8; t++)
						for (int i = 0; i < 16; i++)
							dm->g.c[t][barOf(dm) * 16 + i] = clip[t][i];
				} else if (g)
					editPat(g, [&](hh::Pattern& p) {
						for (int t = 0; t < 8; t++)
							for (int i = 0; i < 16; i++)
								p.drum[t][stepBar * 16 + i] = clipHit[t][i];
					});
				break;
			case F_GRAB: // GENRA CHOP's hits into the drawing (as SCHLAG DRAW's GRAB)
				if (needDraw()) {
					pushG(dm);
					for (int t = 0; t < 8; t++) {
						bool any = false;
						for (int s = 0; s < dm->len(); s++) {
							schlagdraw::Cell& c = dm->g.c[t][s];
							if (!dm->seen(t, s) || c.genOff)
								continue;
							if (!c.on) {
								schlagdraw::Cell k = c;
								c = schlagdraw::Cell();
								c.on = 1;
								c.vel = k.own ? k.vel : std::max(0.05f, dm->seenVel[t][s]);
								if (k.own)
									c.chance = k.chance, c.tune = k.tune, c.decay = k.decay, c.rep = k.rep;
							}
							any = true;
						}
						if (any)
							dm->g.only[t] = 1;
					}
					say("GRAB", "HITS TAKEN");
				}
				break;
			case F_CLRALL:
				say(a.name);
				if (dm)
					pushG(dm), dm->clearAll();
				else if (g)
					editPat(g, [&](hh::Pattern& p) {
						for (auto& v : p.drum)
							for (hh::Hit& h : v)
								h = hh::Hit();
					});
				break;
			case F_ONLY:
				if (needDraw()) {
					pushG(dm);
					uint8_t& o = dm->g.only[DORDER[dsel]];
					o ^= 1;
					say(DNAME[dsel], o ? "ONLY THE STEPS" : "ADD TO GENRA CHOP");
				}
				break;
			case F_MUTEROW:
				if (needDraw()) {
					pushG(dm);
					uint8_t& o = dm->g.mute[DORDER[dsel]];
					o ^= 1;
					say(DNAME[dsel], o ? "MUTED" : "NOT MUTED");
				}
				break;
			case F_CLRROW:
				say(DNAME[dsel], "CLEARED");
				if (dm) {
					pushG(dm);
					for (auto& c : dm->g.c[DORDER[dsel]])
						c = schlagdraw::Cell();
				} else if (g)
					editPat(g, [&](hh::Pattern& p) {
						for (hh::Hit& h : p.drum[DORDER[dsel]])
							h = hh::Hit();
					});
				break;
			case F_STEPUNDO:
				if (dm && !undoG.empty()) {
					dm->g = undoG.back();
					undoG.pop_back();
					say(a.name);
				} else if (!dm && g && !undoP.empty()) { // only the drums: the other tracks may have changed since
					hh::Pattern p;
					{
						std::lock_guard<std::mutex> lk(g->shareM);
						p = g->shared;
					}
					std::copy(&undoP.back()->drum[0][0], &undoP.back()->drum[0][0] + sizeof(p.drum) / sizeof(hh::Hit), &p.drum[0][0]);
					p.edited[hh::T_DRUMS] = undoP.back()->edited[hh::T_DRUMS];
					undoP.pop_back();
					g->putFromGrid(p);
					say(a.name);
				}
				break;
			case F_BOCT: bassOct = clamp(bassOct.load() + arg, -1, 3); say("BASS OCTAVE", string::f("%+d", bassOct.load())); break;
			case F_MOCT: melOct = clamp(melOct.load() + arg, -2, 2); say("MELODY OCTAVE", string::f("%+d", melOct.load())); break;
			case F_REPLACE:
				if (g) {
					g->liveReplace = !g->liveReplace;
					say("REC", g->liveReplace ? "REPLACES THE NOTES" : "ADDS TO THE NOTES");
				}
				break;
			case F_SAVE:
				if (g)
{
					std::string r = string::uppercase(songSaveToPad(g));
					say("SAVE", r.substr(0, r.find(" (")));
				}
				break;
			default: break;
		}
	}

	// ---------------------------------------------------------------- UI thread: what the board shows
	int parts[16];
	uint8_t miniCol(GenraChop* g, int page, int row, int col) { return minipages::chopColour(page, row * 8 + col, g, g ? parts : nullptr); }
	/** The part of the song (or of the pattern pad) playing, -1: none. */
	int partNow(GenraChop* g) {
		int p = g->songPart.load();
		for (int i = 0; i < 16 && p < 0; i++)
			if (g->lights[GenraChop::SPAD_LIGHT + i].getBrightness() > 0.75f)
				p = parts[i];
		return p;
	}
	uint8_t padColour(GenraChop* g, schlagdraw::SchlagDraw* dm, int page, int n) {
		int row = n / 24, col = n % 24;
		bool in = col >= 4 && col < 20;
		int cell = !in ? -1 : col < 12 ? row * 8 + col - 4 : (row + 4) * 8 + col - 12;
		if (in && page == P_BREAK) {
			breakgrid::Host* b = breakgrid::Registry::get().first();
			return b ? b->colour(cell) : K_OFF;
		}
		if (in && page == P_KISTE) {
			kistegrid::Host* k = kistegrid::Registry::get().first();
			return k ? k->colour(cell) : K_OFF;
		}
		if (in && page == P_STEPS)
			return stepColour(g, dm, 3 - row, col - 4);
		if (in && page == P_PLAY) {
			bool mel = col >= 12;
			int c = mel ? col - 12 : col - 4, note = noteOf(mel, row, c);
			if (note < 0)
				return K_OFF;
			if (this->held[n].kind == 3)
				return K_WHITE;
			if (note % 12 == (keyRoot.load() + 144) % 12)
				return mel ? K_CYA : K_GRN;
			int ch = g ? g->chordPub.load() : -1;
			if (ch >= 0) {
				hh::Chord k;
				k.root = ch / 16, k.quality = ch % 16;
				int t[5], nt = hh::tonesOf(k, t);
				for (int i = 0; i < nt; i++)
					if (((t[i] % 12) + 12) % 12 == note % 12)
						return mel ? K_CYA + 1 : K_GRN + 1;
			}
			return mel ? K_CYA_D : K_GRN_D;
		}
		if (in && page == P_SPUREN && col >= 12) {
			int pad = row * 8 + col - 12;
			const ChopSet* cs = g ? g->uiChops.load() : nullptr;
			if (!cs || pad >= cs->info.count)
				return K_OFF;
			return held[n].kind == 0 && g->lastPad.load() == pad && g->tick - g->lastPadTick.load() < 6000 ? K_WHITE : K_CYA + 1;
		}
		Act a = padAct(page, n);
		bool held = false;
		for (const Press& p : presses)
			held = held || p.key == n;
		switch (a.kind) {
			case Act::MINI: {
				int r = a.b / 8, c = a.b % 8;
				if (held)
					return K_WHITE;
				// quiet at rest, bright while it is on (sketches 3 and 6)
				if (a.a == minipages::P_START) {
					static const uint8_t PART[6] = {37, 21, 13, 49, 57, 5}; // INTRO VERSE HOOK BRIDGE BREAK OUTRO, as the pattern pads
					int part = r == 7 ? c - 4 : r == 6 && c < 6 ? c : -1;
					if (part >= 0)
						return g && part == partNow(g) ? PART[part] : (uint8_t) (PART[part] + 2);
					return r == 6 ? (c == 6 ? K_SKY + 1 : K_RED_D) : K_RED + 1; // UNDO PART, CLEAR SONG, the FX
				}
				if (a.a == minipages::P_SPUREN && r == 1 && c < 5)
					return miniCol(g, a.a, r, c) + 2; // NEW
				if (a.a == minipages::P_SPUREN && r == 0 && c == 4)
					return K_ORG_D; // NEW ALL
				if (a.a == minipages::P_SPUREN && r == 5)
					return c == 0 && g && g->warpOn ? K_PNK : K_PNK + 1;
				uint8_t k = miniCol(g, a.a, r, c);
				return k ? k : nameOf(a).empty() ? (uint8_t) K_OFF : (uint8_t) K_GREY;
			}
			case Act::HIRN: return hirnId < 0 ? K_OFF : held ? K_WHITE : a.a == H_SUGG ? K_RED_D : a.a == H_LIKE ? K_GRN_D : K_GREY;
			case Act::PATT: return held ? K_WHITE : K_GREY;
			case Act::FN:
				if (a.a == F_DSEL)
					return a.b == dsel ? K_VIO : K_VIO_D;
				if (a.a == F_BAR)
					return a.b >= barsOf(g, dm) ? K_OFF : a.b == barOf(dm) ? K_BLU : K_BLU_D;
				if (a.a == F_DSCROLL)
					return (a.b < 0 ? dtop > 0 : dtop < 4) ? K_CYA : K_CYA_D;
				if (a.a == F_FOLLOW)
					return (dm ? dm->follow : stepFollow) ? K_YEL : K_YEL_D;
				return K_GREY;
			default: return K_OFF;
		}
	}
	uint8_t stepColour(GenraChop* g, schlagdraw::SchlagDraw* dm, int line, int s) {
		int k = dtop + line, t = DORDER[k], look = 0, play = -1;
		if (dm) {
			int i = barOf(dm) * 16 + s;
			look = dm->look(t, i);
			int p = dm->playIdx.load();
			play = p >= 0 && p / 16 == barOf(dm) ? p % 16 : -1;
		} else if (g) {
			look = drums[t][stepBar * 16 + s] ? 3 : 0;
			int p = g->step.load();
			play = p >= 0 && p / 16 == stepBar ? p % 16 : -1;
		} else
			return K_OFF;
		if (s == play)
			return look == 3 || look == 1 ? K_WHITE : K_RED + 1;
		bool sel = k == dsel;
		switch (look) {
			case 3: return sel ? K_VIO : K_VIO + 1; // drawn
			case 1: return sel ? K_SKY : K_SKY + 1; // GENRA CHOP's
			case 2: return K_RED_D;                 // GENRA CHOP's, switched off
			case 4: return K_VIO_D;
			default: return sel ? (s % 4 ? K_BLU_D : K_BLU_D - 1) : s % 4 ? K_OFF : K_GREY;
		}
	}
	bool drums[8][64] = {};
	double lastDrums = -1;
	static std::string two(const std::string& l, const std::string& r) {
		std::string a = l.substr(0, 21);
		int room = 21 - (int) a.size() - (int) r.size();
		if (room < 1 && !r.empty())
			a = a.substr(0, std::max(0, 20 - (int) r.size())), room = 21 - (int) a.size() - (int) r.size();
		return a + std::string(std::max(0, room), ' ') + r;
	}
	/** Only the letters the board's display has. */
	static std::string plain(const std::string& s) {
		std::string o;
		for (size_t i = 0; i < s.size(); i++) {
			unsigned char c = (unsigned char) s[i];
			if (c >= 32 && c < 127)
				o += (char) std::toupper(c);
			else if (c == 0xc2 && i + 1 < s.size() && (unsigned char) s[i + 1] == 0xb7)
				o += '-', i++;
			else if (c >= 0xc0)
				o += '?';
		}
		return o;
	}
	void lines(GenraChop* g, schlagdraw::SchlagDraw* dm, int page, std::string* t, uint8_t* mark) {
		std::string part;
		if (g) {
			int p = partNow(g);
			part = p >= 0 && p < hh::NUM_PARTS ? string::uppercase(hh::PART_NAMES[p]) : "";
			char key[16];
			hh::keyName(g->set.key, key, sizeof(key));
			t[3] = two(string::f("%.0f BPM  %s", g->params[GenraChop::BPM_PARAM].getValue(), key), part);
		} else
			t[3] = "NO GENRA CHOP";
		int st = g ? g->step.load() : -1;
		bool run = g && g->running.load();
		t[0] = two(PG_NAME[page], run ? st >= 0 ? string::f("PLAY %d.%d", st / 16 + 1, st % 16 / 4 + 1) : "PLAY" : "STOP");
		mark[0] = 1;
		if (system::getTime() - noteAt < 1.4 && !note1.empty()) {
			t[1] = note1.substr(0, 21), t[2] = note2.substr(0, 21);
			return;
		}
		int patt = -1;
		for (int i = 0; g && i < 16; i++)
			if (g->lights[GenraChop::SPAD_LIGHT + i].getBrightness() > 0.75f)
				patt = i;
		if (view == 1 && g) {
			t[0] = "      DR BS ML PD CH";
			auto row = [&](const char* n, bool lock) {
				std::string s = n;
				for (int k = 0; k < 5; k++)
					s += (lock ? g->locked(k) : g->muted(k)) ? " ##" : " --";
				return s;
			};
			t[1] = row("MUTE ", false), t[2] = row("LOCK ", true);
			return;
		}
		if (view == 2 && g) {
			int bank = 0;
			for (int b = 0; b < 4; b++)
				if (g->lights[GenraChop::SBANK_LIGHT + b].getBrightness() > 0.5f)
					bank = b;
			t[1] = two(string::f("BANK %c", 'A' + bank), patt >= 0 ? string::f("PATT %d", patt + 1) : "");
			t[2] = plain(g->style().name).substr(0, 21);
			return;
		}
		switch (page) {
			case P_STEPS: {
				// each line beside its row of pads: the drum, the selected one marked (sketch 5)
				std::string r[4] = {string::f("BAR %d/%d", barOf(dm) + 1, barsOf(g, dm)), "", "", part};
				r[1] = run ? st >= 0 ? string::f("PLAY %d.%d", st / 16 + 1, st % 16 / 4 + 1) : "PLAY" : "STOP";
				r[2] = g ? string::f("%.0f BPM", g->params[GenraChop::BPM_PARAM].getValue()) : "";
				for (int i = 0; i < 4; i++)
					t[i] = two(string::f(dtop + i == dsel ? "> %s" : "  %s", DNAME[dtop + i]), r[i]);
				mark[0] = 0;
				break;
			}
			case P_SPUREN: {
				const ChopSet* cs = g ? g->uiChops.load() : nullptr;
				t[1] = cs ? plain(cs->data.name).substr(0, 21) : "NO SAMPLE";
				t[2] = cs ? two(string::f("%d CHOPS", cs->info.count), g->warpOn ? "WARP" : "") : "";
				break;
			}
			case P_SONG:
				t[1] = two(patt >= 0 ? string::f("PATT %d", patt + 1) : "NO PATTERN YET", part);
				t[2] = g ? plain(g->style().name).substr(0, 21) : "";
				break;
			case P_BREAK:
			case P_KISTE: {
				breakgrid::Host* h = page == P_BREAK ? breakgrid::Registry::get().first() : kistegrid::Registry::get().first();
				breakgrid::Host::Picture p;
				if (h && h->picture(p)) {
					std::string s = plain(p.title);
					size_t cut = s.find(" - "); // name · tempo · chops
					t[1] = s.substr(0, std::min<size_t>(21, cut));
					t[2] = !p.gesture.empty() ? "> " + plain(p.gesture).substr(0, 19) : cut != std::string::npos ? s.substr(cut + 3, 21) : "";
				} else
					t[1] = h ? "NOTHING LOADED" : page == P_BREAK ? "NO BREAK IN THE RACK" : "NO KISTE IN THE RACK";
				break;
			}
			default:
				t[1] = two("BASS", "MELODY");
				t[2] = !g ? "" : g->rec.load() ? two("* REC", g->liveReplace ? "REPLACE" : "ADD") : "REC: BOTTOM RIGHT";
				break;
		}
	}
	void frame(Module* main, schlagdraw::SchlagDraw* dm, const std::function<void(uint8_t, uint8_t, uint8_t)>& send) override {
		double now = system::getTime();
		GenraChop* g = main && main->model == modelGenraChop ? static_cast<GenraChop*>(main) : nullptr;
		chopEp = ChopRegistry::get().epoch.load();
		chopA = g;
		if (g) {
			keyRoot = g->set.key.root;
			scaleA = hh::scaleOf(g->set);
			for (int i = 0; i < 16; i++)
				parts[i] = g->padPartPub[i].load();
		}
		if (now - lastFind > 1.0) {
			lastFind = now;
			find(hirnId, "GenraHirn", "Hirn");
		}
		if (dm) {
			if (undoG.size() && dm->id != drawId)
				undoG.clear();
			drawId = dm->id;
			undoP.clear();
		} else {
			undoG.clear();
			if (g && now - lastDrums > 0.08 && pg.load() == P_STEPS) {
				lastDrums = now;
				if (g->shareM.try_lock()) {
					float dens = g->params[GenraChop::DENS_PARAM].getValue();
					bool ed = g->shared.edited[hh::T_DRUMS];
					for (int t = 0; t < 8; t++)
						for (int s = 0; s < 64; s++)
							drums[t][s] = g->shared.drum[t][s].vel > 0.f && (ed || g->shared.drum[t][s].prio <= dens);
					g->shareM.unlock();
				}
				if (stepFollow && g->step.load() >= 0)
					stepBar = g->step.load() / 16;
			}
		}
		// ---- what was pressed
		uint32_t w = qw.load(std::memory_order_acquire);
		if (w - qr > (uint32_t) QN)
			qr = w - QN;
		for (; qr != w; qr++) {
			uint32_t v = q[qr % QN].load(std::memory_order_relaxed);
			int kind = (v >> 16) & 1, num = (v >> 8) & 0x7f, vel = v & 0x7f, page = pg.load();
			if (kind)
				doAct(g, dm, vel ? buttonAct(page, num) : Act(), 1000 + num, vel);
			else if (page == P_STEPS && num % 24 >= 4 && num % 24 < 20) {
				if (vel)
					stepTap(g, dm, 3 - num / 24, num % 24 - 4, vel);
			} else
				doAct(g, dm, vel ? padAct(page, num) : Act(), num, vel);
		}
		releaseStep();
		// ---- the board
		if (now - lastHello > 1.5) {
			lastHello = now;
			send(0xbf, 119, 1);
		}
		if (!ready())
			return;
		if (fresh.exchange(false) || now - lastFull > 20.0) {
			lastFull = now;
			forget();
		}
		int page = pg.load(), budget = 120; // (messages a frame)
		for (int n = 0; n < 96 && budget > 0; n++) {
			uint8_t c = padColour(g, dm, page, n) & 0x7f;
			if (c != sentPad[n])
				send(0x90, (uint8_t) n, sentPad[n] = c), budget--;
		}
		for (int b = 0; b < 19 && budget > 0; b++) {
			uint8_t v = 40;
			if (b >= 5) {
				Act a = buttonAct(page, b);
				bool lit = false;
				for (const Press& p : presses)
					lit = lit || p.key == 1000 + b;
				if (g && b == 6)
					lit = g->muted(hh::T_CHOP);
				if (g && b == 7)
					lit = g->locked(hh::T_CHOP);
				if (g && b == 8)
					lit = g->lockChords;
				if (g && b == 10)
					lit = g->warpOn;
				v = lit ? 127 : 40;
			}
			if (v != sentLight[b])
				send(0x91, (uint8_t) b, sentLight[b] = v), budget--;
		}
		std::string t[4];
		uint8_t mark[4] = {0, 0, 0, 0};
		lines(g, dm, page, t, mark);
		for (int l = 0; l < 4; l++) {
			t[l].resize(21, ' ');
			for (int i = 0; i < 21 && budget > 0; i++)
				if (t[l][i] != sentText[l][i])
					send((uint8_t) (0x92 + l), (uint8_t) i, (uint8_t) (sentText[l][i] = t[l][i])), budget--;
			if (mark[l] != sentMark[l] && budget > 0)
				send(0xbf, 118, (uint8_t) (l | (sentMark[l] = mark[l]) << 2)), budget--;
		}
	}
	int64_t drawId = -1;
};

} // namespace

/** GENRA CHOP's MAP-X knows the TheoryBoard (plugin.cpp). */
void theoryBoardInit() {
	theoryboard::maker() = []() -> theoryboard::Board* { return new Board; };
}
