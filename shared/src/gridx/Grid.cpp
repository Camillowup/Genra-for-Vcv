// SPDX-License-Identifier: GPL-3.0-only
// GRID (Umbau 2026): the grid editor of GENRA CHOP and GENRA TECHNO (52 HP), one code for both (base: GENRA CHOP
// GRID; what each package's tracks are and how it talks to its main module: GridX.hpp, the package's GridHost.cpp).
// Drum raster, chop raster (GENRA CHOP), piano roll for the note tracks, VEL / CHANCE / RATCHET lanes; selection,
// copy / paste, nudge, own length and swing per track and drum voice, track tools, SNAP, CHORD FOLLOW, ALL / SCALE /
// USED rows, ONE / GHOST / ALL 5 views, UNDO / REDO, REC MIDI, MIDI export and import, SOLO, NEW TRACK, the lock of
// fixed tracks, STEP: ACCENT, SLIDE, RATCHET, and SAVE TO PAD (onto the SONG page of the main module).
//
// How it talks to the main module: pull() copies its pattern into the grid's (gx::Pattern), the grid edits its copy on
// the UI thread and hands it back with push(). With a density (GENRA CHOP) the first edit of a track "bakes" it: what
// DENS shows becomes fixed notes (prio 0), the rest goes; an edited track is fixed (the lock: NEW TRACK leaves it).
#include "GridX.hpp"
#include "../core/MidiCycle.hpp"
#include "../ui/ChopUI.hpp"
#include "../ui/MidiLearn.hpp"
#include "GridLayout.hpp"
#include <algorithm>
#include <cstring>

// MIDI-MAP (2.8): the buttons and fields by their place on the panel (BTN_PARAM + i, FLD_PARAM + i; only ever append)

using namespace gx;

static const MapCtl MAP_BTNS[] = {
    {ghl::TRK0, "TRACK 1"},
    {ghl::TRK1, "TRACK 2"},
    {ghl::TRK2, "TRACK 3"},
    {ghl::TRK3, "TRACK 4"},
    {ghl::TRK4, "TRACK 5"},
    {ghl::AUTO, "AUTO"},
    {ghl::SNAP, "SNAP"},
    {ghl::FOLLOW, "FOLLOW"},
    {ghl::UNDO, "UNDO"},
    {ghl::REDO, "REDO"},
    {ghl::COPY, "COPY"},
    {ghl::PASTE, "PASTE"},
    {ghl::CLEAR, "CLEAR"},
    {ghl::GEN, "GEN"},
    {ghl::REC, "REC"},
    // Umbau 2026: from TECHNO GRID and GENRA GRID
    {ghl::SOLO, "SOLO"},
    {ghl::NEWTRK, "NEW TRACK"},
    {ghl::ACC, "ACCENT"},
    {ghl::SLIDE, "SLIDE"},
    {ghl::TOPAD, "SAVE TO PAD"},
};
static const MapCtl* const MAP_FLDS = nullptr;
static const int NUM_MAP_FLDS = 0;

#define TRACK_NAME (gx::pack().track)
#define DRUM_NAME (gx::pack().drum)
#define GM_DRUM (gx::pack().gmDrum)
#define DRUM_AT (gx::pack().drumAt)
static NVGcolor trackCol(int t) { return LK(gx::pack().col[t]); }
static Kind kindOf(int t) { return gx::pack().kind[clamp(t, 0, NUM_TRACKS - 1)]; }
static bool isPiano(int t) { return kindOf(t) == K_MONO || kindOf(t) == K_POLY; }
static bool hasRatchet(int t) { return kindOf(t) == K_DRUM || kindOf(t) == K_SLOT || gx::pack().noteRatchet; }
static int drumPos(int voice) {
	for (int i = 0; i < DRUMS; i++)
		if (DRUM_AT[i] == voice)
			return i;
	return 0;
}
static const int PADS = SLOTS;

// ================================================================ the items of a track (one model for every track)
struct Ref {
	int s = 0, row = 0; // row: drum voice, pad number or MIDI pitch
	Ref() {}
	Ref(int s_, int row_) : s(s_), row(row_) {}
	bool operator==(const Ref& o) const { return s == o.s && row == o.row; }
};
struct Item {
	int s = 0, row = 0;
	float vel = 0.8f, len = 1.f, chance = 1.f, off = 0.f, prio = 0.f;
	uint8_t cond = 0, ratchet = 1;
	bool acc = false, slide = false, rev = false;
	int pitch = 0; // chop: semitones
	float padLen = 4.f;
};

static int padVoice(const PadEv& e, int pitch) {
	for (int k = 0; k < PAD_VOICES; k++)
		if (e.pitch[k] == pitch)
			return k;
	return -1;
}
static void padSort(PadEv& e) {
	int8_t v[PAD_VOICES];
	int n = 0;
	for (int k = 0; k < PAD_VOICES; k++)
		if (e.pitch[k] >= 0)
			v[n++] = e.pitch[k];
	for (int i = 1; i < n; i++) // (insertion sort: four voices at most)
		for (int j = i; j > 0 && v[j - 1] > v[j]; j--)
			std::swap(v[j - 1], v[j]);
	for (int k = 0; k < PAD_VOICES; k++)
		e.pitch[k] = k < n ? v[k] : -1;
}

static void items(const Pattern& P, int t, std::vector<Ref>& out) {
	out.clear();
	for (int s = 0; s < LEN; s++) {
		switch (kindOf(t)) {
			case K_DRUM:
				for (int v = 0; v < DRUMS; v++)
					if (P.drum[v][s].vel > 0.f)
						out.push_back({s, v});
				break;
			case K_MONO:
				if (P.note[t][s].pitch >= 0)
					out.push_back({s, P.note[t][s].pitch});
				break;
			case K_POLY:
				for (int k = 0; k < PAD_VOICES; k++)
					if (P.poly[t][s].pitch[k] >= 0)
						out.push_back({s, P.poly[t][s].pitch[k]});
				break;
			default:
				if (P.chop[s].pad >= 0)
					out.push_back({s, P.chop[s].pad});
				break;
		}
	}
}

static bool has(const Pattern& P, int t, const Ref& r) {
	if (r.s < 0 || r.s >= LEN)
		return false;
	switch (kindOf(t)) {
		case K_DRUM: return r.row >= 0 && r.row < DRUMS && P.drum[r.row][r.s].vel > 0.f;
		case K_MONO: return P.note[t][r.s].pitch == r.row;
		case K_POLY: return padVoice(P.poly[t][r.s], r.row) >= 0;
		default: return P.chop[r.s].pad == r.row;
	}
}

static Item getItem(const Pattern& P, int t, const Ref& r) {
	Item it;
	it.s = r.s, it.row = r.row;
	switch (kindOf(t)) {
		case K_DRUM: {
			const Hit& h = P.drum[r.row][r.s];
			it.vel = h.vel, it.chance = h.chance, it.off = h.off, it.cond = h.cond, it.ratchet = h.ratchet, it.prio = h.prio;
			break;
		}
		case K_MONO: {
			const Note& n = P.note[t][r.s];
			it.vel = n.vel, it.len = n.len, it.chance = n.chance, it.off = n.off, it.cond = n.cond, it.acc = n.acc;
			it.slide = n.slide, it.prio = n.prio, it.ratchet = n.ratchet;
			break;
		}
		case K_POLY: {
			const PadEv& e = P.poly[t][r.s];
			it.vel = e.vel, it.len = e.len, it.chance = e.chance, it.off = e.off, it.cond = e.cond, it.prio = e.prio;
			it.ratchet = e.ratchet;
			break;
		}
		default: {
			const ChopEv& c = P.chop[r.s];
			it.vel = c.vel, it.len = c.len, it.chance = c.chance, it.off = c.off, it.cond = c.cond, it.ratchet = c.ratchet;
			it.rev = c.rev, it.pitch = c.pitch, it.prio = c.prio;
			break;
		}
	}
	return it;
}

static void erase(Pattern& P, int t, const Ref& r) {
	if (r.s < 0 || r.s >= LEN)
		return;
	switch (kindOf(t)) {
		case K_DRUM:
			if (r.row >= 0 && r.row < DRUMS)
				P.drum[r.row][r.s] = Hit();
			break;
		case K_MONO:
			if (P.note[t][r.s].pitch == r.row)
				P.note[t][r.s] = Note();
			break;
		case K_POLY: {
			PadEv& e = P.poly[t][r.s];
			int k = padVoice(e, r.row);
			if (k >= 0) {
				e.pitch[k] = -1;
				padSort(e);
				if (e.pitch[0] < 0)
					e = PadEv();
			}
			break;
		}
		default:
			if (P.chop[r.s].pad == r.row)
				P.chop[r.s] = ChopEv();
			break;
	}
}

/** Put an item at (s, row): replaces what is there (one note per step on a mono track / the chops, one hit per voice). */
static Ref putItem(Pattern& P, int t, int s, int row, const Item& it) {
	s = ((s % LEN) + LEN) % LEN;
	switch (kindOf(t)) {
		case K_DRUM: {
			row = clamp(row, 0, DRUMS - 1);
			Hit& h = P.drum[row][s];
			h.vel = std::max(0.05f, it.vel), h.chance = it.chance, h.off = it.off, h.cond = it.cond;
			h.ratchet = std::max<uint8_t>(1, it.ratchet), h.prio = 0.f;
			break;
		}
		case K_MONO: {
			row = clamp(row, 0, 127);
			Note& n = P.note[t][s];
			n.pitch = (int8_t) row, n.vel = std::max(0.05f, it.vel), n.len = std::max(0.25f, it.len);
			n.chance = it.chance, n.off = it.off, n.cond = it.cond, n.acc = it.acc, n.slide = it.slide, n.prio = 0.f;
			n.ratchet = std::max<uint8_t>(1, it.ratchet);
			break;
		}
		case K_POLY: {
			row = clamp(row, 0, 127);
			PadEv& e = P.poly[t][s];
			if (e.pitch[0] < 0) {
				e = PadEv();
				e.len = std::max(0.25f, it.len), e.vel = std::max(0.05f, it.vel);
				e.chance = it.chance, e.off = it.off, e.cond = it.cond, e.ratchet = std::max<uint8_t>(1, it.ratchet);
			}
			if (padVoice(e, row) < 0) {
				if (e.pitch[PAD_VOICES - 1] >= 0)
					e.pitch[PAD_VOICES - 1] = -1; // full: the top voice goes
				for (int k = 0; k < PAD_VOICES; k++)
					if (e.pitch[k] < 0) {
						e.pitch[k] = (int8_t) row;
						break;
					}
				padSort(e);
			}
			e.prio = 0.f;
			break;
		}
		default: {
			row = clamp(row, 0, PADS - 1);
			ChopEv& c = P.chop[s];
			c = ChopEv();
			c.pad = (int8_t) row, c.vel = std::max(0.05f, it.vel), c.len = std::max(0.25f, it.len), c.chance = it.chance;
			c.off = it.off, c.cond = it.cond, c.ratchet = std::max<uint8_t>(1, it.ratchet), c.rev = it.rev;
			c.pitch = (int8_t) it.pitch;
			break;
		}
	}
	return {s, row};
}

/** The first edit of a track: what DENS shows becomes fixed notes, the rest goes (without a density: only the lock). */
static void bake(Pattern& P, int t, float dens) {
	if (P.edited[t])
		return;
	std::vector<Ref> rs;
	items(P, t, rs);
	for (const Ref& r : rs) {
		Item it = getItem(P, t, r);
		if (it.prio > dens)
			erase(P, t, r);
	}
	for (int s = 0; s < LEN; s++) {
		for (int v = 0; v < DRUMS && kindOf(t) == K_DRUM; v++)
			P.drum[v][s].prio = 0.f;
		P.note[t][s].prio = 0.f;
		P.poly[t][s].prio = 0.f;
		if (kindOf(t) == K_SLOT)
			P.chop[s].prio = 0.f;
	}
	P.edited[t] = true;
}

/** The track a MIDI file's track is for: by its name, else by its channel (10 drums, 1..4 the other tracks). */
static int trackOfMidi(const std::string& name, int ch) {
	std::string lo = string::lowercase(name);
	for (int t = 0; t < NUM_TRACKS; t++)
		for (const char* const* k = gx::pack().keys[t]; k && *k; k++)
			if (lo.find(*k) != std::string::npos)
				return t;
	return ch == 9 ? T_DRUMS : (ch >= 0 && ch < 4) ? ch + 1 : -1;
}

// ================================================================ a small MIDI file reader (for Import)
static bool readMidi(const std::vector<uint8_t>& b, Pattern& P, std::string& err) {
	auto u32 = [&](size_t i) { return (uint32_t) b[i] << 24 | b[i + 1] << 16 | b[i + 2] << 8 | b[i + 3]; };
	if (b.size() < 14 || memcmp(b.data(), "MThd", 4)) {
		err = "not a MIDI file";
		return false;
	}
	int ntr = b[10] << 8 | b[11];
	int ppq = b[12] << 8 | b[13];
	if (ppq <= 0 || (ppq & 0x8000)) {
		err = "this MIDI timing is not supported";
		return false;
	}
	size_t pos = 8 + u32(4);
	bool got[NUM_TRACKS] = {};
	Pattern N = P;
	for (int tr = 0; tr < ntr && pos + 8 <= b.size(); tr++) {
		if (memcmp(b.data() + pos, "MTrk", 4)) {
			err = "broken MIDI file";
			return false;
		}
		size_t end = std::min(b.size(), pos + 8 + u32(pos + 4));
		size_t i = pos + 8;
		pos = end;
		std::string name;
		uint32_t tick = 0;
		uint8_t run = 0;
		struct On {
			uint32_t tick;
			int vel;
			bool on;
		};
		std::vector<std::pair<int, std::pair<int, On>>> evs; // (channel, (note, on))
		while (i < end) {
			uint32_t d = 0;
			while (i < end) {
				uint8_t c = b[i++];
				d = (d << 7) | (c & 0x7f);
				if (!(c & 0x80))
					break;
			}
			tick += d;
			if (i >= end)
				break;
			uint8_t st = b[i];
			if (st == 0xff) {
				uint8_t type = b[i + 1];
				i += 2;
				uint32_t l = 0;
				while (i < end) {
					uint8_t c = b[i++];
					l = (l << 7) | (c & 0x7f);
					if (!(c & 0x80))
						break;
				}
				if (type == 0x03 && i + l <= end)
					name.assign((const char*) b.data() + i, l);
				i += l;
				continue;
			}
			if (st == 0xf0 || st == 0xf7) {
				i++;
				uint32_t l = 0;
				while (i < end) {
					uint8_t c = b[i++];
					l = (l << 7) | (c & 0x7f);
					if (!(c & 0x80))
						break;
				}
				i += l;
				continue;
			}
			if (st & 0x80)
				run = st, i++;
			uint8_t hi = run >> 4, ch = run & 15;
			int n = (hi == 0xc || hi == 0xd) ? 1 : 2;
			if (i + n > end)
				break;
			if (hi == 0x9 || hi == 0x8) {
				bool on = hi == 0x9 && b[i + 1] > 0;
				evs.push_back({ch, {b[i], {tick, b[i + 1], on}}});
			}
			i += n;
		}
		if (evs.empty())
			continue;
		// which track: by name, else by channel
		int t = trackOfMidi(name, evs[0].first);
		if (t < 0)
			continue;
		if (!got[t]) {
			std::vector<Ref> rs;
			items(N, t, rs);
			for (const Ref& r : rs)
				erase(N, t, r);
			got[t] = true;
			N.edited[t] = true;
		}
		for (size_t k = 0; k < evs.size(); k++) {
			const On& o = evs[k].second.second;
			if (!o.on)
				continue;
			int note = evs[k].second.first;
			int s = (int) std::lround(o.tick * 4.0 / ppq);
			if (s >= LEN)
				continue;
			// the note off
			uint32_t offTick = o.tick + ppq / 4;
			for (size_t q = k + 1; q < evs.size(); q++)
				if (evs[q].second.first == note && !evs[q].second.second.on) {
					offTick = evs[q].second.second.tick;
					break;
				}
			Item it;
			it.vel = o.vel / 127.f;
			it.len = std::max(0.25f, (offTick - o.tick) * 4.f / ppq);
			int row = note;
			if (t == T_DRUMS) {
				row = -1;
				for (int v = 0; v < DRUMS; v++)
					if (GM_DRUM[v] == note)
						row = v;
				if (row < 0)
					row = ((note % 12) + 12) % 12 < DRUMS ? ((note % 12) + 12) % 12 : -1;
				if (row < 0)
					continue;
			}
			if (kindOf(t) == K_SLOT) {
				row = note - 36;
				if (row < 0 || row >= PADS)
					continue;
			}
			putItem(N, t, s, row, it);
		}
	}
	bool any = false;
	for (bool g : got)
		any = any || g;
	if (!any) {
		err = "no notes for the tracks found";
		return false;
	}
	P = N;
	return true;
}

// ================================================================ the module
struct GxGrid : Module {
	ml::CtrlIn ctrl[ml::CTRLS]; // 2.8: the own MIDI learn (as the main module, ABLAUF, FX)
	enum ParamId { BAR_PARAM, ZOOM_PARAM, PITCH_PARAM, VEL_PARAM, LEN_PARAM, CHANCE_PARAM, RATCH_PARAM, NUM_PARAMS,
	                BTN_PARAM = NUM_PARAMS, FLD_PARAM = BTN_PARAM + 20, MAP_END = FLD_PARAM }; // 2.8: MIDI-MAP
	int track = 1;
	bool autoScroll = true;
	int snap = 1;  // 0 off, 1 scale, 2 chord
	int rowsMode = 0; // 0 ALL, 1 SCALE, 2 USED
	int view = 0;     // 0 ONE, 1 GHOST, 2 ALL 5
	int lane = 0;     // 0 VEL, 1 CHANCE, 2 RATCHET (the lane being drawn in)
	int laneVoice = 0; // the drum voice / chop pad the lane shows
	int64_t linkedId = -1;
	float pitchBase[NUM_TRACKS]; // PITCH per track
	std::atomic<bool> recOn{false};
	midi::InputQueue midiIn;
	// no MIDI input of its own: the main module's (the panel sets it; not saved)
	midi::InputQueue midiAuto;
	struct RecEv {
		uint8_t on, note, vel;
	};
	static const uint32_t REC_N = 256;
	RecEv recBuf[REC_N];
	std::atomic<uint32_t> recHead{0}, recTail{0};

	~GxGrid() {
		midicycle::remove(&midiIn);
		midicycle::remove(&midiAuto);
	}
	GxGrid() {
		midicycle::add(&midiIn); // (MAP-X SYNC)
		midicycle::add(&midiAuto);
		for (int t = 0; t < NUM_TRACKS; t++)
			pitchBase[t] = gx::pack().pitchBase[t];
		config(MAP_END, 0, 0, 0);
		configMapCtls(this, BTN_PARAM, 20, FLD_PARAM, 0);
		configParam(RATCH_PARAM, 1.f, 4.f, 1.f, "Ratchet of the selected hits (hits in the step)");
		paramQuantities[RATCH_PARAM]->snapEnabled = true;
		paramQuantities[RATCH_PARAM]->randomizeEnabled = false;
		configParam(BAR_PARAM, 1.f, 4.f, 1.f, "First visible bar")->snapEnabled = true;
		configSwitch(ZOOM_PARAM, 0.f, 2.f, 2.f, "Visible bars", {"1 bar", "2 bars", "4 bars"});
		configParam(PITCH_PARAM, 0.f, 1.f, 0.15f, "Pitch range (piano roll)");
		configParam(VEL_PARAM, 0.05f, 1.f, 0.8f, "Velocity of new notes", "%", 0.f, 100.f);
		configParam(LEN_PARAM, 1.f, 16.f, 2.f, "Length of new notes", " steps")->snapEnabled = true;
		configParam(CHANCE_PARAM, 0.f, 1.f, 1.f, "Chance of new notes", "%", 0.f, 100.f);
	}

	void process(const ProcessArgs& args) override {
		midi::Message msg;
		while (midiIn.tryPop(&msg, args.frame) || midiAuto.tryPop(&msg, args.frame)) {
			uint8_t st = msg.getStatus();
			if ((st != 0x9 && st != 0x8) || !recOn)
				continue;
			uint32_t h = recHead.load();
			if (h - recTail.load() >= REC_N)
				continue;
			recBuf[h % REC_N] = {(uint8_t) (st == 0x9 && msg.getValue() > 0), (uint8_t) (msg.getNote() & 0x7f),
			                     (uint8_t) (msg.getValue() & 0x7f)};
			recHead = h + 1;
		}
	}

	json_t* dataToJson() override {
		json_t* r = json_object();
		json_object_set_new(r, "track", json_integer(track));
		json_object_set_new(r, "autoScroll", json_boolean(autoScroll));
		json_object_set_new(r, "snap", json_integer(snap));
		json_object_set_new(r, "rows", json_integer(rowsMode));
		json_object_set_new(r, "view", json_integer(view));
		json_object_set_new(r, "lane", json_integer(lane));
		json_object_set_new(r, "linkedId", json_integer(linkedId));
		json_t* pb = json_array();
		for (float v : pitchBase)
			json_array_append_new(pb, json_real(v));
		json_object_set_new(r, "pitchBase", pb);
		json_object_set_new(r, "midiIn", midiIn.toJson());
		return r;
	}
	uint32_t mapCode = 0; // bumped by dataFromJson (MIDI-MAP of the buttons and fields)
	void dataFromJson(json_t* r) override {
		mapCode++;
		auto gi = [&](const char* k, int d) {
			json_t* j = json_object_get(r, k);
			return j ? (int) json_integer_value(j) : d;
		};
		track = clamp(gi("track", 1), 0, NUM_TRACKS - 1);
		json_t* j = json_object_get(r, "autoScroll");
		autoScroll = j ? json_is_true(j) : true;
		snap = clamp(gi("snap", 1), 0, 2);
		rowsMode = clamp(gi("rows", 0), 0, 2);
		view = clamp(gi("view", 0), 0, 2);
		lane = clamp(gi("lane", 0), 0, 2);
		j = json_object_get(r, "linkedId");
		linkedId = j ? json_integer_value(j) : -1;
		if (json_t* pb = json_object_get(r, "pitchBase"))
			for (size_t i = 0; i < json_array_size(pb) && i < (size_t) NUM_TRACKS; i++)
				pitchBase[i] = (float) json_number_value(json_array_get(pb, i));
		if (json_t* m = json_object_get(r, "midiIn"))
			midiIn.fromJson(m);
	}
};

// ================================================================ the grid
struct GridView : widget::OpaqueWidget {
	GxGrid* m = nullptr;
	gx::Host* hh = nullptr;
	std::unique_ptr<gx::Host> hostKeep;
	Pattern P;       // the grid's copy
	bool have = false;
	uint32_t ver = 0;
	std::vector<Pattern> undo, redo;
	std::vector<Ref> sel;
	std::vector<Item> clip;
	std::vector<Item> barClip;
	int barClipTrack = -1;
	std::string msg;
	float msgTime = 0.f;
	// drag state
	enum Drag { D_NONE, D_PAINT, D_ERASE, D_MOVE, D_LEN, D_RECT, D_LANE, D_LENMARK, D_SWING };
	Drag drag = D_NONE;
	Vec dragStart, dragNow;
	int dragRow = 0, dragS = 0, dragVoice = -1;
	std::vector<Item> moving;
	bool dragDirty = false;
	float swingStart = 0.f;
	// REC: notes held (pitch -> step started)
	int recStart[128];
	bool recBegun = false; // a REC session is one UNDO step
	double lastClick = 0.0;
	Vec lastClickPos;

	GridView() {
		for (int& r : recStart)
			r = -1;
	}

	// ---------------------------------------------------------------- geometry
	static constexpr float HEAD = 17.f, CHORD_Y = 19.f, CHORD_H = 11.f, KEYS = 44.f, RIGHT = 26.f, LANE_H = 45.f; // the lanes VEL, CHANCE, RATCHET (Umbau 2026: three)
	float rx() const { return KEYS + 4.f; }
	float rw() const { return box.size.x - rx() - RIGHT; }
	float ry() const { return CHORD_Y + CHORD_H + 3.f; }
	float rh() const { return box.size.y - ry() - LANE_H - 6.f; }
	float laneY() const { return box.size.y - LANE_H - 1.f; }
	int zoomBars() const {
		int z = m ? (int) std::round(m->params[GxGrid::ZOOM_PARAM].getValue()) : 2;
		return z == 0 ? 1 : z == 1 ? 2 : 4;
	}
	int firstBar() const {
		int zb = zoomBars();
		if (m && m->autoScroll && hh) {
			float pos = hh->pos();
			if (pos >= 0.f)
				return ((int) (pos / STEPS) / zb) * zb;
		}
		int b = m ? (int) std::round(m->params[GxGrid::BAR_PARAM].getValue()) - 1 : 0;
		return clamp(b, 0, BARS - zb);
	}
	int s0() const { return firstBar() * STEPS; }
	int steps() const { return zoomBars() * STEPS; }
	float cw() const { return rw() / steps(); }
	float xOf(float s) const { return rx() + (s - s0()) * cw(); }
	float stepAt(float x) const { return s0() + (x - rx()) / cw(); }
	int trk() const { return m ? m->track : 1; }
	float dens(int t) const {
		if (!hh || kindOf(t) == K_SLOT || !gx::pack().density)
			return 1.f;
		return hh->dens(t);
	}
	bool inScaleH(int n) const { return hh ? hh->inScale(n) : true; }

	/** The rows of the piano roll, top first. */
	std::vector<int> pianoRows(int t) const {
		std::vector<int> rows;
		int base = 24 + (int) std::round((m ? m->pitchBase[t] : 0.3f) * 72.f);
		int mode = m ? m->rowsMode : 0;
		if (mode == 2) {
			bool used[128] = {};
			bool any = false;
			std::vector<Ref> rs;
			items(P, t, rs);
			for (const Ref& r : rs)
				used[clamp(r.row, 0, 127)] = true, any = true;
			if (any) {
				for (int n = 127; n >= 0; n--)
					if (used[n])
						rows.push_back(n);
				return rows;
			}
			mode = 1;
		}
		if (mode == 1) {
			for (int n = base + 36; n >= base; n--)
				if (inScaleH(n))
					rows.push_back(n);
			return rows;
		}
		for (int n = base + 24; n >= base; n--)
			rows.push_back(n);
		return rows;
	}
	/** Rows of a raster: the drum voices, or the chops (as many as the sample has, at least 16). */
	int rowsOfRaster(int t) const {
		if (t == T_DRUMS)
			return DRUMS;
		return clamp(hh ? hh->slots() : 16, 16, PADS);
	}
	/** A row moved by `d` rows on the screen (drums: in the main module's order of the rows). */
	int moveRow(int t, int row, int d) const {
		if (isPiano(t))
			return row + d;
		if (t == T_DRUMS)
			return DRUM_AT[clamp(drumPos(row) + d, 0, DRUMS - 1)];
		return clamp(row + d, 0, rowsOfRaster(t) - 1);
	}
	int rowCount(int t) const { return isPiano(t) ? (int) pianoRows(t).size() : rowsOfRaster(t); }
	float rowH(int t) const { return rh() / std::max(1, rowCount(t)); }
	/** Row index (top 0) of a row value (pitch / voice / pad), -1 if not visible. */
	int rowIndex(int t, int row, const std::vector<int>& pr) const {
		if (t == T_DRUMS)
			return drumPos(row); // the main module's order: kick, snare, hats first
		if (!isPiano(t))
			return row;
		for (size_t i = 0; i < pr.size(); i++)
			if (pr[i] == row)
				return (int) i;
		return -1;
	}
	int rowValueAt(int t, float y, const std::vector<int>& pr) const {
		int i = clamp((int) ((y - ry()) / rowH(t)), 0, rowCount(t) - 1);
		return isPiano(t) ? pr[i] : (t == T_DRUMS ? DRUM_AT[i] : i);
	}
	Rect itemRect(int t, const Item& it, const std::vector<int>& pr) const {
		int ri = rowIndex(t, it.row, pr);
		if (ri < 0)
			return Rect(Vec(-1000, -1000), Vec(0, 0));
		float len = (t == T_DRUMS) ? 1.f : std::max(0.3f, it.len);
		float x = xOf(it.s + it.off);
		return Rect(Vec(x + 0.5f, ry() + ri * rowH(t) + 0.8f), Vec(std::max(3.f, len * cw() - 1.f), rowH(t) - 1.6f));
	}
	int trackLen(int t, int voice = -1) const {
		int L = P.lenTrack[t];
		if (t == T_DRUMS && voice >= 0 && P.lenDrum[voice])
			L = P.lenDrum[voice];
		return (L > 0 && L < LEN) ? L : LEN;
	}

	// ---------------------------------------------------------------- talking to the main module
	/** No MIDI input chosen for REC: the one the main module plays its pads with. */
	void syncMidi() {
		if (!m)
			return;
		int drv = -1, dev = -1, ch = -1;
		if (m->midiIn.getDeviceId() < 0 && hh && !hh->midiIn(drv, dev, ch))
			drv = dev = ch = -1;
		if (dev < 0) {
			if (m->midiAuto.getDeviceId() >= 0)
				m->midiAuto.setDeviceId(-1);
			return;
		}
		if (m->midiAuto.getDriverId() != drv)
			m->midiAuto.setDriverId(drv);
		if (m->midiAuto.getDeviceId() != dev)
			m->midiAuto.setDeviceId(dev);
		if (m->midiAuto.getChannel() != ch)
			m->midiAuto.setChannel(ch);
	}
	void step() override {
		if (lockedT > 0.f)
			lockedT -= (float) APP->window->getLastFrameDuration();
		hh = m ? gx::attach(m, m->linkedId, hostKeep) : nullptr;
		// REC without a MIDI input of its own: the main module's
		syncMidi();
		if (hh && drag == D_NONE && hh->pull(P, ver, !have))
			have = true;
		if (!hh)
			have = false;
		consumeRec();
		if (msgTime > 0.f)
			msgTime -= APP->window->getLastFrameDuration();
		OpaqueWidget::step();
	}
	void say(const std::string& s) {
		msg = s;
		msgTime = 2.5f;
	}
	void begin(int t) {
		undo.push_back(P);
		if (undo.size() > 64)
			undo.erase(undo.begin());
		redo.clear();
		bake(P, t, dens(t));
	}
	void commit() {
		if (hh)
			hh->push(P);
	}
	void doUndo() {
		if (undo.empty())
			return;
		redo.push_back(P);
		P = undo.back();
		undo.pop_back();
		sel.clear();
		commit();
	}
	void doRedo() {
		if (redo.empty())
			return;
		undo.push_back(P);
		P = redo.back();
		redo.pop_back();
		sel.clear();
		commit();
	}

	/** The pitch a new / moved note snaps to (SNAP: off, scale, chord at that step). */
	int snapPitch(int t, int s, int pitch) const {
		int mode = m ? m->snap : 1;
		if (mode == 1)
			return hh ? hh->snapToScale(pitch) : pitch;
		if (mode == 2 && hh) {
			int tones[5];
			int n = hh->chordTones(P, s, tones);
			int best = pitch, bd = 99;
			for (int i = 0; i < n; i++)
				for (int o = -1; o <= 1; o++) {
					int cand = pitch - ((pitch % 12) + 12) % 12 + ((tones[i] % 12) + 12) % 12 + 12 * o;
					if (std::abs(cand - pitch) < bd)
						bd = std::abs(cand - pitch), best = cand;
				}
			return best;
		}
		return pitch;
	}
	void snapAll(int t) {
		if (!isPiano(t))
			return;
		begin(t);
		std::vector<Ref> rs;
		items(P, t, rs);
		std::vector<Item> its;
		for (const Ref& r : rs)
			its.push_back(getItem(P, t, r));
		for (const Ref& r : rs)
			erase(P, t, r);
		for (Item& it : its)
			putItem(P, t, it.s, snapPitch(t, it.s, it.row), it);
		sel.clear();
		commit();
		say("Snapped");
	}

	// ---------------------------------------------------------------- REC MIDI
	void consumeRec() {
		if (!m)
			return;
		if (!m->recOn)
			recBegun = false;
		while (m->recTail.load() != m->recHead.load()) {
			GxGrid::RecEv e = m->recBuf[m->recTail.load() % GxGrid::REC_N];
			m->recTail = m->recTail.load() + 1;
			if (!hh || !have)
				continue;
			float pos = hh->pos();
			if (pos < 0.f)
				continue;
			int t = m->track;
			int L = trackLen(t);
			int s = ((int) std::lround(pos)) % LEN % L;
			if (e.on) {
				Item it;
				it.vel = std::max(0.05f, e.vel / 127.f);
				it.len = 1.f;
				int row = e.note;
				if (t == T_DRUMS) {
					row = -1;
					for (int v = 0; v < DRUMS; v++)
						if (GM_DRUM[v] == e.note)
							row = v;
					if (row < 0 && e.note % 12 < DRUMS)
						row = e.note % 12;
					if (row < 0)
						continue;
				}
				else if (kindOf(t) == K_SLOT) {
					row = e.note - 36;
					if (row < 0 || row >= PADS)
						continue;
				}
				else
					row = snapPitch(t, s, row);
				if (!recBegun || !P.edited[t]) {
					begin(t);
					recBegun = true;
				}
				putItem(P, t, s, row, it);
				recStart[e.note] = s;
				commit();
			}
			else if (recStart[e.note] >= 0) {
				int st = recStart[e.note];
				recStart[e.note] = -1;
				if (isPiano(t) || kindOf(t) == K_SLOT) {
					float len = (float) ((((int) std::lround(pos) - st) % L + L) % L);
					Ref r{st, kindOf(t) == K_SLOT ? e.note - 36 : snapPitch(t, st, e.note)};
					if (has(P, t, r)) {
						Item it = getItem(P, t, r);
						it.len = std::max(1.f, len);
						erase(P, t, r);
						putItem(P, t, st, r.row, it);
						commit();
					}
				}
			}
		}
	}

	// ---------------------------------------------------------------- drawing
	void rectFill(NVGcontext* vg, float x, float y, float w, float h, NVGcolor c, float r = 0.f) {
		nvgBeginPath(vg);
		if (r > 0.f)
			nvgRoundedRect(vg, x, y, w, h, r);
		else
			nvgRect(vg, x, y, w, h);
		nvgFillColor(vg, c);
		nvgFill(vg);
	}

	void drawHeader(NVGcontext* vg) {
		rectFill(vg, 0, 0, box.size.x, HEAD - 2.f, C_LCD, 1.5f);
		auto f = lcdFont();
		int t = trk();
		std::string left = std::string(TRACK_NAME[t]);
		if (hh)
			left += std::string(" / ") + string::uppercase(hh->styleName());
		else
			left += std::string("  -  NO ") + palette::MAIN_NAME + ": SET IT NEXT TO THE GRID";
		label(vg, f, 5.f, 7.5f, left, 9.f, C_LCDINK, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		// chips (right)
		static const char* CH[6] = {"ALL", "SCALE", "USED", "ONE", "GHOST", "ALL 5"};
		for (int i = 0; i < 6; i++) {
			Rect r = chipRect(i);
			bool on = m && (i < 3 ? m->rowsMode == i : m->view == i - 3);
			rectFill(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, on ? C_GRAPH : LK(nvgRGBA(0x3b, 0x3a, 0x38, 0x30)), 2.f);
			label(vg, uiBold(), r.pos.x + r.size.x / 2, r.pos.y + r.size.y / 2 + 0.5f, CH[i], 6.5f, on ? C_LCD : C_LCDINK);
		}
		// status (left of the chips)
		std::string st;
		if (P.edited[t])
			st += "EDITED  ";
		st += std::string("SNAP ") + (m ? (m->snap == 0 ? "OFF" : m->snap == 1 ? "SCALE" : "CHORD") : "SCALE");
		if (P.chordFollow)
			st += "  FOLLOW";
		int fb = firstBar(), zb = zoomBars();
		st += zb == 1 ? string::f("  BAR %d/4", fb + 1) : string::f("  BAR %d-%d/4", fb + 1, fb + zb);
		if (hh) {
			st += std::string("  ") + hh->keyName();
		}
		int L = trackLen(t);
		if (L < LEN)
			st += string::f("  LEN %d", L);
		if (m && m->recOn)
			st = "* REC  " + st;
		label(vg, f, chipRect(0).pos.x - 8.f, 7.5f, st, 8.f, C_LCDINK, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
	}
	Rect chipRect(int i) const {
		float w = 30.f, gap = 3.f, x0 = box.size.x - 4.f - 6 * w - 5 * gap - 6.f;
		float x = x0 + i * (w + gap) + (i >= 3 ? 6.f : 0.f);
		return Rect(Vec(x, 2.f), Vec(w, HEAD - 6.f));
	}

	void drawChords(NVGcontext* vg) {
		if (!hh)
			return;
		int a = s0(), n = steps();
		std::string prev = "\x01";
		int start = a;
		for (int s = a; s <= a + n; s++) {
			std::string ch = s < a + n ? hh->chordName(P, s) : std::string("\x02");
			bool change = s == a + n || ch != prev;
			if (s > a && change) {
				float x0 = xOf(start), x1 = xOf(s);
				rectFill(vg, x0 + 0.5f, CHORD_Y, x1 - x0 - 1.f, CHORD_H, LK(nvgRGB(0x2e, 0x2d, 0x2b)), 2.f);
				nvgSave(vg);
				nvgIntersectScissor(vg, x0, CHORD_Y, x1 - x0, CHORD_H);
				label(vg, uiBold(), x0 + 4.f, CHORD_Y + CHORD_H / 2 + 0.5f, prev, 8.f, C_CREAM, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
				nvgRestore(vg);
				start = s;
			}
			if (change)
				prev = ch;
		}
	}

	void drawRaster(NVGcontext* vg, int t, float y0, float h, bool active, bool ghostOthers) {
		std::vector<int> pr;
		if (isPiano(t))
			pr = pianoRows(t);
		int rows = isPiano(t) ? (int) pr.size() : rowsOfRaster(t);
		float rhh = h / std::max(1, rows);
		// rows
		for (int i = 0; i < rows; i++) {
			float y = y0 + i * rhh;
			NVGcolor bg = (i % 2) ? LK(nvgRGB(0x2c, 0x2b, 0x29)) : LK(nvgRGB(0x31, 0x30, 0x2e));
			if (isPiano(t)) {
				int n = pr[i];
				bool black = (((n % 12) + 12) % 12 == 1 || n % 12 == 3 || n % 12 == 6 || n % 12 == 8 || n % 12 == 10);
				bg = black ? LK(nvgRGB(0x29, 0x28, 0x26)) : LK(nvgRGB(0x31, 0x30, 0x2e));
				if (inScaleH(n))
					bg = nvgLerpRGBA(bg, LK(nvgRGB(0x50, 0x4e, 0x48)), 0.35f);
			}
			rectFill(vg, rx(), y, rw(), rhh, bg);
			// chord tones (piano): tinted per step range
			if (isPiano(t) && hh) {
				int n = pr[i];
				for (int s = s0(); s < s0() + steps(); s += 2) {
					int tones[5];
					int k = hh->chordTones(P, s, tones);
					for (int q = 0; q < k; q++)
						if (((tones[q] - n) % 12 + 12) % 12 == 0) {
							rectFill(vg, xOf(s), y, 2 * cw(), rhh, LK(nvgRGBA(0x9f, 0xbf, 0x5a, 0x22)));
							break;
						}
				}
			}
			// row labels
			if (active) {
				std::string lb;
				if (t == T_DRUMS)
					lb = DRUM_NAME[DRUM_AT[i]];
				else if (kindOf(t) == K_SLOT) {
					lb = string::f("%d", i + 1);
					std::string nm = hh ? hh->slotLabel(i) : std::string();
					if (!nm.empty())
						lb += std::string(" ") + nm;
				}
				else {
					int n = pr[i];
					lb = string::f("%s%d", NOTE_NAMES[((n % 12) + 12) % 12], n / 12 - 1);
				}
				bool hl = (kindOf(t) == K_DRUM || kindOf(t) == K_SLOT) && m && m->laneVoice == (t == T_DRUMS ? DRUM_AT[i] : i);
				// piano: the black keys black (light text)
				bool blackKey = false;
				if (isPiano(t)) {
					int pc = ((pr[i] % 12) + 12) % 12;
					blackKey = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
				}
				rectFill(vg, 0, y + 0.4f, KEYS, rhh - 0.8f, hl ? C_RED : (blackKey ? LK(nvgRGB(0x1e, 0x1d, 0x1c)) : C_CREAM), 1.5f);
				if (rhh >= 6.f)
					label(vg, uiBold(), KEYS - 3.f, y + rhh / 2 + 0.5f, lb, std::min(7.5f, rhh - 1.f),
					      (hl || blackKey) ? C_CREAM : C_INK, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
			}
		}
		// beat lines
		for (int s = 0; s <= steps(); s++) {
			float x = rx() + s * cw();
			nvgBeginPath(vg);
			nvgMoveTo(vg, x, y0);
			nvgLineTo(vg, x, y0 + h);
			int abs = s0() + s;
			nvgStrokeColor(vg, abs % 16 == 0 ? LK(nvgRGB(0x8f, 0x8a, 0x7c)) : abs % 4 == 0 ? LK(nvgRGB(0x55, 0x53, 0x4e)) : LK(nvgRGB(0x3a, 0x39, 0x36)));
			nvgStrokeWidth(vg, abs % 4 == 0 ? 0.9f : 0.4f);
			nvgStroke(vg);
		}
		// past the track's length: darker, repeats paler
		if (t != T_DRUMS) {
			int L = trackLen(t);
			if (L < LEN && xOf(L) < rx() + rw())
				rectFill(vg, std::max(rx(), xOf(L)), y0, rx() + rw() - std::max(rx(), xOf(L)), h, LK(nvgRGBA(0, 0, 0, 0x70)));
		}
		else
			for (int v = 0; v < DRUMS; v++) {
				int L = trackLen(t, v);
				if (L < LEN && xOf(L) < rx() + rw())
					rectFill(vg, std::max(rx(), xOf(L)), y0 + drumPos(v) * rhh, rx() + rw() - std::max(rx(), xOf(L)), rhh,
					         LK(nvgRGBA(0, 0, 0, 0x70)));
			}
		// ghosts of the other tone tracks
		if (ghostOthers && isPiano(t)) {
			for (int o = 0; o < NUM_TRACKS; o++) {
				if (o == t || !isPiano(o))
					continue;
				std::vector<Ref> rs;
				items(P, o, rs);
				for (const Ref& r : rs) {
					Item it = getItem(P, o, r);
					int ri = rowIndex(t, it.row, pr);
					if (ri < 0 || it.s < s0() || it.s >= s0() + steps())
						continue;
					nvgBeginPath(vg);
					nvgRoundedRect(vg, xOf(it.s) + 0.5f, y0 + ri * rhh + 0.8f, std::max(3.f, it.len * cw() - 1.f), rhh - 1.6f, 1.5f);
					NVGcolor c = trackCol(o);
					c.a = 0.5f;
					nvgStrokeColor(vg, c);
					nvgStrokeWidth(vg, 0.8f);
					nvgStroke(vg);
				}
			}
		}
		// the items
		std::vector<Ref> rs;
		items(P, t, rs);
		float dn = dens(t);
		for (const Ref& r : rs) {
			Item it = getItem(P, t, r);
			int L = trackLen(t, t == T_DRUMS ? r.row : -1);
			// shown in its cycle: the item and its repeats in the visible range
			for (int rep = 0; rep * L < LEN; rep++) {
				int sAbs = it.s + rep * L;
				if (sAbs >= LEN)
					break;
				if (sAbs < s0() || sAbs >= s0() + steps())
					continue;
				int ri = isPiano(t) ? rowIndex(t, it.row, pr) : it.row;
				if (ri < 0)
					continue;
				float x = xOf(sAbs + it.off) + 0.5f;
				float y = y0 + ri * rhh + 0.8f;
				float w = t == T_DRUMS ? cw() - 1.f : std::max(3.f, it.len * cw() - 1.f);
				float hh2 = rhh - 1.6f;
				bool ghost = !P.edited[t] && it.prio > dn;
				NVGcolor c = trackCol(t);
				if (rep > 0)
					c.a = 0.35f;
				nvgBeginPath(vg);
				nvgRoundedRect(vg, x, y, w, hh2, 1.8f);
				if (ghost) {
					nvgStrokeColor(vg, c);
					nvgStrokeWidth(vg, 0.8f);
					nvgStroke(vg);
				}
				else {
					NVGcolor f = c;
					if (kindOf(t) == K_DRUM || kindOf(t) == K_SLOT)
						f = nvgLerpRGBA(LK(nvgRGB(0x40, 0x3f, 0x3c)), c, 0.35f + 0.65f * it.vel);
					nvgFillColor(vg, f);
					nvgFill(vg);
				}
				if (it.chance < 1.f || it.cond) {
					nvgStrokeColor(vg, C_CREAM);
					nvgStrokeWidth(vg, 0.7f);
					nvgStroke(vg);
					if (w > 14.f && active)
						label(vg, uiBold(), x + w - 1.5f, y + hh2 / 2 + 0.5f,
						      it.cond ? std::string("2nd") : string::f("%d%%", (int) std::round(it.chance * 100.f)), 6.f,
						      LK(nvgRGB(0x1e, 0x1d, 0x1c)), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
				}
				bool selected = rep == 0 && std::find(sel.begin(), sel.end(), r) != sel.end() && active;
				if (selected) {
					nvgBeginPath(vg);
					nvgRoundedRect(vg, x - 0.6f, y - 0.6f, w + 1.2f, hh2 + 1.2f, 2.f);
					nvgStrokeColor(vg, LK(nvgRGB(0xff, 0xff, 0xff)));
					nvgStrokeWidth(vg, 1.2f);
					nvgStroke(vg);
				}
				if (active && hh2 >= 6.f) {
					std::string tag;
					if (it.acc)
						tag += ">";
					if (it.slide)
						tag += "~";
					if (it.ratchet > 1)
						tag += string::f("x%d", it.ratchet);
					if (kindOf(t) == K_SLOT && it.pitch)
						tag += string::f("%+d", it.pitch);
					if (it.rev)
						tag += "R";
					if (!tag.empty() && w > 8.f)
						label(vg, uiBold(), x + 1.5f, y + hh2 / 2 + 0.5f, tag, 6.f, LK(nvgRGB(0x1e, 0x1d, 0x1c)),
						      NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
				}
			}
		}
		// what is being moved (follows the mouse)
		if (active && drag == D_MOVE) {
			int ds = (int) std::round(stepAt(dragNow.x) - stepAt(dragStart.x));
			float dy = dragNow.y - dragStart.y;
			for (const Item& it : moving) {
				int ri = isPiano(t) ? rowIndex(t, it.row, pr) : it.row;
				if (ri < 0)
					continue;
				float x = xOf(it.s + ds + it.off) + 0.5f;
				float w = t == T_DRUMS ? cw() - 1.f : std::max(3.f, it.len * cw() - 1.f);
				float y = y0 + ri * rhh + 0.8f + std::round(dy / rhh) * rhh;
				nvgBeginPath(vg);
				nvgRoundedRect(vg, x, y, w, rhh - 1.6f, 1.8f);
				NVGcolor c = trackCol(t);
				c.a = 0.75f;
				nvgFillColor(vg, c);
				nvgFill(vg);
				nvgStrokeColor(vg, LK(nvgRGB(0xff, 0xff, 0xff)));
				nvgStrokeWidth(vg, 1.f);
				nvgStroke(vg);
			}
		}
		// end marks (own length): per drum voice, or one for the track
		if (active) {
			if (t == T_DRUMS)
				for (int v = 0; v < DRUMS; v++)
					drawEndMark(vg, trackLen(t, v), y0 + v * rhh, rhh, P.lenDrum[v] != 0);
			else
				drawEndMark(vg, trackLen(t), y0, h, P.lenTrack[t] != 0);
		}
	}
	void drawEndMark(NVGcontext* vg, int L, float y, float h, bool own) {
		float x = xOf(L);
		if (x < rx() || x > rx() + rw() + 0.5f)
			return;
		if (!own && L == LEN)
			return; // follows the loop: nothing to show at the loop's end
		nvgBeginPath(vg);
		nvgRect(vg, x - 1.f, y, 2.f, h);
		nvgFillColor(vg, LK(nvgRGB(0xf2, 0xc9, 0x4a)));
		nvgFill(vg);
		nvgBeginPath(vg);
		nvgRect(vg, x - 3.f, y + h / 2 - 3.f, 6.f, 6.f);
		nvgFill(vg);
	}
	/** Swing badges: per drum voice, or one for the track (right margin). */
	Rect swingRect(int t, int v) const {
		float x = rx() + rw() + 3.f;
		if (t == T_DRUMS) {
			float rhh = rh() / DRUMS;
			return Rect(Vec(x, ry() + drumPos(v) * rhh + 0.5f), Vec(RIGHT - 4.f, rhh - 1.f));
		}
		return Rect(Vec(x, ry()), Vec(RIGHT - 4.f, 12.f));
	}
	void drawSwing(NVGcontext* vg, int t) {
		if (!gx::pack().ownSwing)
			return;
		int n = t == T_DRUMS ? DRUMS : 1;
		for (int v = 0; v < n; v++) {
			Rect r = swingRect(t, v);
			float sw = t == T_DRUMS ? P.swDrum[v] : P.swTrack[t];
			rectFill(vg, r.pos.x, r.pos.y, r.size.x, r.size.y, sw > 0.f ? LK(nvgRGB(0xf2, 0xc9, 0x4a)) : LK(nvgRGB(0x2a, 0x29, 0x28)), 2.f);
			label(vg, uiBold(), r.pos.x + r.size.x / 2, r.pos.y + r.size.y / 2 + 0.5f,
			      sw > 0.f ? string::f("%d", (int) std::round(sw * 100.f)) : std::string("SW"), 6.5f,
			      sw > 0.f ? C_INK : LK(nvgRGB(0x8f, 0x8a, 0x7c)));
		}
	}

	/** The three lanes under the raster: VEL, CHANCE and RATCHET (hits in the step: drums and chops). */
	void drawLane(NVGcontext* vg, int t) {
		float sub = LANE_H / 3.f;
		static const char* const NAMES[3] = {"VEL", "CHANCE", "RATCHET"};
		std::vector<Ref> rs;
		items(P, t, rs);
		bool hasRat = hasRatchet(t);
		for (int k = 0; k < 3; k++) {
			float y = laneY() + k * sub, h = sub - 1.f;
			rectFill(vg, rx(), y, rw(), h, LK(nvgRGB(0x2a, 0x29, 0x28)), 1.5f);
			bool on = m && m->lane == k;
			NVGcolor lc = k == 2 ? (hasRat ? C_YELLOW : LK(nvgRGB(0x5a, 0x58, 0x54))) : (on ? C_CREAM : LK(nvgRGB(0x8f, 0x8a, 0x7c)));
			label(vg, uiBold(), KEYS, y + h / 2, NAMES[k], 6.5f, lc, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
			if (k == 2 && !hasRat)
				continue;
			for (const Ref& r : rs) {
				if (t == T_DRUMS && m && r.row != m->laneVoice)
					continue;
				if (r.s < s0() || r.s >= s0() + steps())
					continue;
				Item it = getItem(P, t, r);
				float x = xOf(r.s) + cw() * 0.2f, w = std::max(2.f, cw() * 0.6f);
				if (k == 2) {
					int n = std::max(1, (int) it.ratchet);
					float seg = w / n;
					for (int q = 0; q < n; q++)
						rectFill(vg, x + q * seg, y + 2.f, std::max(1.f, seg - 0.8f), h - 4.f, n > 1 ? C_YELLOW : LK(nvgRGB(0x55, 0x53, 0x4f)), 0.6f);
					continue;
				}
				float v = k == 1 ? it.chance : it.vel;
				float bh = (h - 3.f) * v;
				rectFill(vg, x + w * 0.15f, y + h - 1.5f - bh, std::max(2.f, w * 0.7f), bh, k == 1 ? LK(nvgRGB(0x8f, 0x8a, 0x7c)) : trackCol(t), 1.f);
			}
		}
	}

	void draw(const DrawArgs& args) override {
		NVGcontext* vg = args.vg;
		int t = trk();
		drawHeader(vg);
		if (!have) {
			label(vg, uiBold(), box.size.x / 2, box.size.y / 2, std::string("SET ") + palette::MAIN_NAME + " RIGHT NEXT TO THE GRID (OR RIGHT-CLICK > CONNECT)",
			      9.f, LK(nvgRGB(0x8f, 0x8a, 0x7c)));
			return;
		}
		if (m && m->view == 2) {
			// ALL 5: a strip per track
			float y = CHORD_Y, h = (box.size.y - CHORD_Y - 2.f) / NUM_TRACKS;
			for (int k = 0; k < NUM_TRACKS; k++) {
				float yy = y + k * h;
				rectFill(vg, 0, yy + 1.f, KEYS, h - 2.f, k == t ? trackCol(k) : C_CREAM, 1.5f);
				label(vg, uiBold(), KEYS / 2, yy + h / 2, TRACK_NAME[k], 7.f, C_INK);
				drawRaster(vg, k, yy + 1.f, h - 2.f, false, false);
				if (k == t) {
					nvgBeginPath(vg);
					nvgRect(vg, rx() - 1.f, yy + 0.5f, rw() + 2.f, h - 1.f);
					nvgStrokeColor(vg, LK(nvgRGB(0xff, 0xff, 0xff)));
					nvgStrokeWidth(vg, 1.2f);
					nvgStroke(vg);
				}
			}
		}
		else {
			drawChords(vg);
			drawRaster(vg, t, ry(), rh(), true, m && m->view == 1);
			drawSwing(vg, t);
			drawLane(vg, t);
			if (drag == D_RECT) {
				Rect r = Rect::fromCorners(dragStart, dragNow);
				nvgBeginPath(vg);
				nvgRect(vg, r.pos.x, r.pos.y, r.size.x, r.size.y);
				nvgFillColor(vg, LK(nvgRGBA(0xff, 0xff, 0xff, 0x18)));
				nvgFill(vg);
				nvgStrokeColor(vg, LK(nvgRGBA(0xff, 0xff, 0xff, 0x90)));
				nvgStrokeWidth(vg, 0.8f);
				nvgStroke(vg);
			}
		}
		// the play position
		if (hh) {
			float pos = hh->pos();
			if (pos >= 0.f && pos >= s0() && pos < s0() + steps()) {
				float x = xOf(pos);
				nvgBeginPath(vg);
				nvgRect(vg, x - 0.6f, CHORD_Y, 1.2f, box.size.y - CHORD_Y);
				nvgFillColor(vg, C_RED);
				nvgFill(vg);
			}
		}
		if (msgTime > 0.f && !msg.empty()) {
			rectFill(vg, rx(), laneY() - 14.f, rw(), 12.f, LK(nvgRGBA(0x2a, 0x29, 0x28, 0xe8)), 2.f);
			label(vg, uiBold(), rx() + 5.f, laneY() - 8.f, msg, 7.5f, C_CREAM, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		}
	}

	// ---------------------------------------------------------------- finding things under the mouse
	bool inRaster(Vec p) const { return p.x >= rx() && p.x < rx() + rw() && p.y >= ry() && p.y < ry() + rh(); }
	bool inLane(Vec p) const { return p.x >= rx() && p.x < rx() + rw() && p.y >= laneY() && p.y < laneY() + LANE_H; }
	/** The item under the mouse (-1 none), and whether at its right edge. */
	bool hit(Vec p, Ref& out, bool& edge) {
		int t = trk();
		std::vector<int> pr;
		if (isPiano(t))
			pr = pianoRows(t);
		std::vector<Ref> rs;
		items(P, t, rs);
		for (int i = (int) rs.size() - 1; i >= 0; i--) {
			Item it = getItem(P, t, rs[i]);
			Rect r = itemRect(t, it, pr);
			if (t == T_DRUMS)
				r.size.x = cw() - 1.f;
			if (r.contains(p)) {
				out = rs[i];
				edge = t != T_DRUMS && p.x > r.pos.x + r.size.x - 5.f;
				return true;
			}
		}
		return false;
	}
	bool isSel(const Ref& r) const { return std::find(sel.begin(), sel.end(), r) != sel.end(); }

	// ---------------------------------------------------------------- mouse
	void onButton(const ButtonEvent& e) override {
		if (!have || !m) {
			OpaqueWidget::onButton(e);
			return;
		}
		int t = trk();
		Vec p = e.pos;
		// header chips
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT && p.y < HEAD) {
			for (int i = 0; i < 6; i++)
				if (chipRect(i).contains(p)) {
					if (i < 3)
						m->rowsMode = i;
					else
						m->view = i - 3;
					e.consume(this);
					return;
				}
		}
		bool dbl = e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT && system::getTime() - lastClick < 0.3 &&
		           p.minus(lastClickPos).norm() < 4.f;
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) {
			lastClick = system::getTime();
			lastClickPos = p;
		}
		// ALL 5: click selects the track, double click opens it
		if (m->view == 2) {
			if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT && p.y >= CHORD_Y) {
				int k = clamp((int) ((p.y - CHORD_Y) / ((box.size.y - CHORD_Y - 2.f) / NUM_TRACKS)), 0, NUM_TRACKS - 1);
				selectTrack(k);
				if (dbl)
					m->view = 0;
				e.consume(this);
			}
			return;
		}
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_RIGHT) {
			menu(p);
			e.consume(this);
			return;
		}
		if (e.button != GLFW_MOUSE_BUTTON_LEFT || e.action != GLFW_PRESS)
			return;
		int mods = e.mods;
		e.consume(this);
		dragStart = dragNow = p;
		dragDirty = false;
		// row names: the voice / pad for the lane
		if (p.x < KEYS && p.y >= ry() && p.y < ry() + rh() && (kindOf(t) == K_DRUM || kindOf(t) == K_SLOT)) {
			int row = clamp((int) ((p.y - ry()) / rowH(t)), 0, rowsOfRaster(t) - 1);
			m->laneVoice = t == T_DRUMS ? DRUM_AT[row] : row;
			return;
		}
		// lane labels
		if (p.x < KEYS && p.y >= laneY()) {
			m->lane = clamp((int) ((p.y - laneY()) / (LANE_H / 3.f)), 0, 2);
			return;
		}
		// swing badges
		int nb = !gx::pack().ownSwing ? 0 : t == T_DRUMS ? DRUMS : 1;
		for (int v = 0; v < nb; v++)
			if (swingRect(t, v).contains(p)) {
				float& sw = t == T_DRUMS ? P.swDrum[v] : P.swTrack[t];
				if (dbl) {
					begin(t);
					sw = 0.f;
					commit();
					return;
				}
				begin(t);
				drag = D_SWING;
				dragVoice = v;
				swingStart = sw > 0.f ? sw : (hh ? hh->swing() : 0.58f);
				return;
			}
		// end marks
		{
			int L = 0, v = -1;
			if (t == T_DRUMS && p.y >= ry() && p.y < ry() + rh()) {
				v = DRUM_AT[clamp((int) ((p.y - ry()) / rowH(t)), 0, DRUMS - 1)];
				L = trackLen(t, v);
			}
			else if (t != T_DRUMS)
				L = trackLen(t);
			if (L && std::fabs(p.x - xOf(L)) < 4.f && p.y >= ry() && p.y < ry() + rh()) {
				begin(t);
				if (dbl) {
					if (v >= 0)
						P.lenDrum[v] = 0;
					else
						P.lenTrack[t] = 0;
					commit();
					return;
				}
				drag = D_LENMARK;
				dragVoice = v;
				return;
			}
		}
		if (inLane(p)) {
			m->lane = clamp((int) ((p.y - laneY()) / (LANE_H / 3.f)), 0, 2); // the lane under the mouse
			if (m->lane == 2 && !hasRatchet(t))
				return; // (ratchets: drums and chops only)
			begin(t);
			drag = D_LANE;
			laneAt(p);
			return;
		}
		if (!inRaster(p))
			return;
		Ref r;
		bool edge = false;
		bool on = hit(p, r, edge);
		if (mods & GLFW_MOD_SHIFT) {
			drag = D_RECT;
			if (!(mods & RACK_MOD_CTRL))
				sel.clear();
			return;
		}
		if (mods & RACK_MOD_CTRL) {
			if (on) {
				auto it = std::find(sel.begin(), sel.end(), r);
				if (it != sel.end())
					sel.erase(it);
				else
					sel.push_back(r);
			}
			return;
		}
		if (on && dbl && isPiano(t)) {
			begin(t);
			erase(P, t, r);
			sel.clear();
			commit();
			return;
		}
		if (on && edge) {
			begin(t);
			drag = D_LEN;
			dragS = r.s;
			dragRow = r.row;
			if (!isSel(r))
				sel = {r};
			return;
		}
		if (on && (isSel(r) || isPiano(t))) {
			// move (the selection, or this note)
			if (!isSel(r))
				sel = {r};
			begin(t);
			moving.clear();
			for (const Ref& q : sel)
				if (has(P, t, q))
					moving.push_back(getItem(P, t, q));
			for (const Ref& q : sel)
				erase(P, t, q);
			drag = D_MOVE;
			return;
		}
		std::vector<int> pr;
		if (isPiano(t))
			pr = pianoRows(t);
		int s = clamp((int) std::floor(stepAt(p.x)), 0, LEN - 1);
		int row = rowValueAt(t, p.y, pr);
		sel.clear();
		begin(t);
		if (on) {
			// drums / chop: a click on a hit takes it away, dragging erases more
			erase(P, t, r);
			drag = D_ERASE;
		}
		else {
			Item it;
			it.vel = m->params[GxGrid::VEL_PARAM].getValue();
			it.chance = m->params[GxGrid::CHANCE_PARAM].getValue();
			it.len = t == T_DRUMS ? 1.f : m->params[GxGrid::LEN_PARAM].getValue();
			if (kindOf(t) == K_SLOT)
				it.len = std::min(it.len, 4.f);
			if (isPiano(t))
				row = snapPitch(t, s, row);
			Ref nr = putItem(P, t, s, row, it);
			sel = {nr};
			drag = isPiano(t) ? D_LEN : D_PAINT;
			dragS = nr.s;
			dragRow = nr.row;
		}
		commit();
	}

	void laneAt(Vec p) {
		int t = trk();
		int s = clamp((int) std::floor(stepAt(p.x)), 0, LEN - 1);
		float sub = LANE_H / 3.f, top = laneY() + m->lane * sub;
		float v = clamp((top + sub - 2.f - p.y) / (sub - 4.f), 0.f, 1.f);
		std::vector<Ref> rs;
		items(P, t, rs);
		for (const Ref& r : rs) {
			if (r.s != s)
				continue;
			if (t == T_DRUMS && r.row != m->laneVoice)
				continue;
			Item it = getItem(P, t, r);
			if (m->lane == 2)
				it.ratchet = (uint8_t) clamp(1 + (int) std::round(v * 3.f), 1, 4);
			else if (m->lane == 1)
				it.chance = v;
			else
				it.vel = std::max(0.05f, v);
			if (kindOf(t) == K_POLY) {
				P.poly[t][s].vel = it.vel, P.poly[t][s].chance = it.chance;
				continue;
			}
			erase(P, t, r);
			putItem(P, t, r.s, r.row, it);
		}
		dragDirty = true;
	}

	void onDragMove(const DragMoveEvent& e) override {
		if (!m || drag == D_NONE)
			return;
		float zoom = getAbsoluteZoom();
		dragNow = dragNow.plus(e.mouseDelta.div(zoom));
		int t = trk();
		Vec p = dragNow;
		std::vector<int> pr;
		if (isPiano(t))
			pr = pianoRows(t);
		switch (drag) {
			case D_PAINT:
			case D_ERASE: {
				if (!inRaster(p))
					break;
				int s = clamp((int) std::floor(stepAt(p.x)), 0, LEN - 1);
				int row = rowValueAt(t, p.y, pr);
				Ref r{s, row};
				if (drag == D_ERASE && has(P, t, r)) {
					erase(P, t, r);
					dragDirty = true;
				}
				if (drag == D_PAINT && !has(P, t, r)) {
					Item it;
					it.vel = m->params[GxGrid::VEL_PARAM].getValue();
					it.chance = m->params[GxGrid::CHANCE_PARAM].getValue();
					it.len = kindOf(t) == K_SLOT ? std::min(4.f, m->params[GxGrid::LEN_PARAM].getValue()) : 1.f;
					putItem(P, t, s, row, it);
					dragDirty = true;
				}
				break;
			}
			case D_LEN: {
				Ref r{dragS, dragRow};
				if (!has(P, t, r))
					break;
				float len = std::max(0.5f, std::round((stepAt(p.x) - dragS) * 2.f) / 2.f);
				if (kindOf(t) == K_POLY)
					P.poly[t][dragS].len = len;
				else {
					Item it = getItem(P, t, r);
					it.len = len;
					putItem(P, t, dragS, dragRow, it);
				}
				dragDirty = true;
				break;
			}
			case D_LANE: laneAt(p); break;
			case D_LENMARK: {
				int L = clamp((int) std::round(stepAt(p.x)), 1, LEN);
				if (dragVoice >= 0)
					P.lenDrum[dragVoice] = (uint8_t) (L >= LEN ? 0 : L);
				else
					P.lenTrack[t] = (uint8_t) (L >= LEN ? 0 : L);
				dragDirty = true;
				break;
			}
			case D_SWING: {
				float sw = clamp(swingStart + (dragStart.y - p.y) * 0.003f, 0.5f, 0.75f);
				(t == T_DRUMS ? P.swDrum[dragVoice] : P.swTrack[t]) = sw;
				dragDirty = true;
				break;
			}
			default: break;
		}
		if (dragDirty && drag != D_MOVE && drag != D_RECT) {
			commit();
			dragDirty = false;
		}
	}

	void onDragEnd(const DragEndEvent& e) override {
		if (!m)
			return;
		int t = trk();
		if (drag == D_MOVE) {
			std::vector<int> pr;
			if (isPiano(t))
				pr = pianoRows(t);
			int ds = (int) std::round(stepAt(dragNow.x) - stepAt(dragStart.x));
			int drow = 0;
			if (isPiano(t)) {
				int a = rowValueAt(t, dragStart.y, pr), b = rowValueAt(t, dragNow.y, pr);
				drow = b - a;
			}
			else
				drow = (int) std::round((dragNow.y - dragStart.y) / rowH(t));
			sel.clear();
			for (Item& it : moving) {
				int s = clamp(it.s + ds, 0, LEN - 1);
				int row = moveRow(t, it.row, drow);
				if (isPiano(t) && drow)
					row = snapPitch(t, s, row);
				sel.push_back(putItem(P, t, s, row, it));
			}
			moving.clear();
			commit();
		}
		else if (drag == D_RECT) {
			Rect r = Rect::fromCorners(dragStart, dragNow);
			std::vector<int> pr;
			if (isPiano(t))
				pr = pianoRows(t);
			std::vector<Ref> rs;
			items(P, t, rs);
			for (const Ref& q : rs) {
				Rect ir = itemRect(t, getItem(P, t, q), pr);
				if (r.intersects(ir) && !isSel(q))
					sel.push_back(q);
			}
		}
		else if (dragDirty)
			commit();
		drag = D_NONE;
	}

	void onHoverScroll(const HoverScrollEvent& e) override {
		if (!have || !m || m->view == 2)
			return;
		Ref r;
		bool edge;
		if (!inRaster(e.pos) || !hit(e.pos, r, edge))
			return;
		int t = trk();
		float d = e.scrollDelta.y > 0 ? 0.05f : -0.05f;
		begin(t);
		std::vector<Ref> targets = isSel(r) ? sel : std::vector<Ref>{r};
		for (const Ref& q : targets) {
			if (!has(P, t, q))
				continue;
			Item it = getItem(P, t, q);
			it.vel = clamp(it.vel + d, 0.05f, 1.f);
			if (kindOf(t) == K_POLY) {
				P.poly[t][q.s].vel = it.vel;
				continue;
			}
			erase(P, t, q);
			putItem(P, t, q.s, q.row, it);
		}
		commit();
		e.consume(this);
	}

	// ---------------------------------------------------------------- keys (with the mouse over the grid)
	void onHoverKey(const HoverKeyEvent& e) override {
		if (!have || !m || m->view == 2 || (e.action != GLFW_PRESS && e.action != GLFW_REPEAT))
			return;
		int t = trk();
		bool ctrl = (e.mods & RACK_MOD_MASK) == RACK_MOD_CTRL || (e.mods & RACK_MOD_CTRL);
		bool shift = e.mods & GLFW_MOD_SHIFT;
		bool alt = e.mods & GLFW_MOD_ALT;
		auto consume = [&]() { e.consume(this); };
		if (ctrl && e.key == GLFW_KEY_Z) {
			shift ? doRedo() : doUndo();
			return consume();
		}
		if (ctrl && e.key == GLFW_KEY_Y) {
			doRedo();
			return consume();
		}
		if (ctrl && e.key == GLFW_KEY_A) {
			items(P, t, sel);
			return consume();
		}
		if (e.key == GLFW_KEY_ESCAPE) {
			sel.clear();
			return consume();
		}
		if (ctrl && e.key == GLFW_KEY_C) {
			copySel();
			return consume();
		}
		if (ctrl && e.key == GLFW_KEY_V) {
			paste((int) std::floor(stepAt(e.pos.x)));
			return consume();
		}
		if (ctrl && e.key == GLFW_KEY_D) {
			duplicate();
			return consume();
		}
		std::vector<Ref> targets = sel;
		if (targets.empty()) {
			Ref r;
			bool edge;
			if (hit(e.pos, r, edge))
				targets.push_back(r);
		}
		if (targets.empty())
			return;
		if (e.key == GLFW_KEY_DELETE || e.key == GLFW_KEY_BACKSPACE) {
			begin(t);
			for (const Ref& r : targets)
				erase(P, t, r);
			sel.clear();
			commit();
			return consume();
		}
		int ds = 0, drow = 0;
		float nudge = 0.f;
		if (e.key == GLFW_KEY_LEFT || e.key == GLFW_KEY_RIGHT) {
			int dir = e.key == GLFW_KEY_RIGHT ? 1 : -1;
			if (alt)
				nudge = dir / 24.f;
			else
				ds = dir * (shift ? STEPS : 1);
		}
		else if (e.key == GLFW_KEY_UP || e.key == GLFW_KEY_DOWN) {
			int dir = e.key == GLFW_KEY_UP ? 1 : -1;
			drow = isPiano(t) ? dir * (shift ? 12 : 1) : -dir;
		}
		else
			return;
		begin(t);
		std::vector<Item> its;
		for (const Ref& r : targets)
			if (has(P, t, r))
				its.push_back(getItem(P, t, r));
		for (const Ref& r : targets)
			erase(P, t, r);
		sel.clear();
		for (Item& it : its) {
			it.off = clamp(it.off + nudge, -11.f / 24.f, 11.f / 24.f);
			int row = moveRow(t, it.row, drow);
			sel.push_back(putItem(P, t, clamp(it.s + ds, 0, LEN - 1), row, it));
		}
		commit();
		consume();
	}

	void copySel() {
		int t = trk();
		clip.clear();
		int first = LEN;
		for (const Ref& r : sel)
			first = std::min(first, r.s);
		for (const Ref& r : sel)
			if (has(P, t, r)) {
				Item it = getItem(P, t, r);
				it.s -= first;
				clip.push_back(it);
			}
		say(string::f("Copied %d", (int) clip.size()));
	}
	void paste(int at) {
		int t = trk();
		if (clip.empty())
			return;
		begin(t);
		sel.clear();
		for (const Item& it : clip) {
			int s = at + it.s;
			if (s < 0 || s >= LEN)
				continue;
			int row = isPiano(t) ? it.row : clamp(it.row, 0, rowsOfRaster(t) - 1);
			sel.push_back(putItem(P, t, s, row, it));
		}
		commit();
	}
	void duplicate() {
		if (sel.empty())
			return;
		int a = LEN, b = 0;
		for (const Ref& r : sel)
			a = std::min(a, r.s), b = std::max(b, r.s + 1);
		copySel();
		paste(b + ((b - a) % 4 ? 4 - (b - a) % 4 : 0) - 0);
	}

	// ---------------------------------------------------------------- track tools
	void tool(int which) {
		int t = trk();
		begin(t);
		std::vector<Ref> rs = sel;
		if (rs.empty())
			items(P, t, rs);
		std::vector<Item> its;
		for (const Ref& r : rs)
			if (has(P, t, r))
				its.push_back(getItem(P, t, r));
		int L = trackLen(t);
		int a = 0, b = L;
		if (!sel.empty()) {
			a = LEN, b = 0;
			for (const Item& it : its)
				a = std::min(a, it.s), b = std::max(b, it.s + 1);
		}
		int span = std::max(1, b - a);
		for (const Ref& r : rs)
			erase(P, t, r);
		sel.clear();
		for (Item& it : its) {
			int s = it.s, row = it.row;
			switch (which) {
				case 0: s = a + ((s - a - 1) % span + span) % span; break; // rotate left
				case 1: s = a + ((s - a + 1) % span + span) % span; break; // rotate right
				case 2: s = a + (span - 1 - (s - a)); break;                // reverse
				case 3:
					s = a + (s - a) / 2;
					it.len = std::max(0.25f, it.len / 2.f);
					break; // double speed
				case 4:
					s = a + (s - a) * 2;
					it.len *= 2.f;
					break; // half speed
				case 5:
				case 6: {
					if (!isPiano(t))
						break;
					int dir = which == 5 ? 1 : -1;
					int n = row + dir;
					while (!inScaleH(n) && std::abs(n - row) < 3)
						n += dir;
					row = n;
					break;
				}
				case 7: it.vel = clamp(it.vel * (1.f + random::uniform() * 0.3f - 0.15f), 0.05f, 1.f); break;
				case 8: it.vel = 0.8f; break;
			}
			if (s < 0 || s >= LEN)
				continue;
			sel.push_back(putItem(P, t, s, row, it));
		}
		commit();
	}

	// ---------------------------------------------------------------- right-click
	void menu(Vec p) {
		int t = trk();
		Ref r;
		bool edge;
		bool on = inRaster(p) && hit(p, r, edge);
		if (on && !isSel(r))
			sel = {r};
		std::vector<Ref> targets = sel;
		ui::Menu* menu = createMenu();
		GridView* g = this;
		auto apply = [=](std::function<void(Item&)> f) {
			g->begin(t);
			for (const Ref& q : targets) {
				if (!has(g->P, t, q))
					continue;
				Item it = getItem(g->P, t, q);
				f(it);
				if (kindOf(t) == K_POLY) {
					PadEv& e = g->P.poly[t][q.s];
					e.vel = it.vel, e.chance = it.chance, e.cond = it.cond, e.len = it.len, e.ratchet = it.ratchet;
					continue;
				}
				erase(g->P, t, q);
				putItem(g->P, t, q.s, q.row, it);
			}
			g->commit();
		};
		if (on) {
			menu->addChild(createMenuLabel(string::f("%d selected", (int) targets.size())));
			if (kindOf(t) == K_DRUM || kindOf(t) == K_SLOT)
				menu->addChild(createSubmenuItem("Roll", "", [=](ui::Menu* sub) {
					for (int k = 1; k <= 4; k++)
						sub->addChild(createMenuItem(k == 1 ? "Off" : string::f("%dx", k), "", [=]() {
							apply([=](Item& it) { it.ratchet = (uint8_t) k; });
						}));
				}));
			if (kindOf(t) == K_MONO) {
				menu->addChild(createMenuItem("Accent on/off", "", [=]() { apply([](Item& it) { it.acc = !it.acc; }); }));
				menu->addChild(createMenuItem("Slide on/off", "", [=]() { apply([](Item& it) { it.slide = !it.slide; }); }));
			}
			if (kindOf(t) == K_SLOT) {
				menu->addChild(createSubmenuItem("Pitch", "", [=](ui::Menu* sub) {
					for (int k = 12; k >= -12; k--)
						sub->addChild(createMenuItem(string::f("%+d", k), "", [=]() { apply([=](Item& it) { it.pitch = k; }); }));
				}));
				menu->addChild(createMenuItem("Reverse on/off", "", [=]() { apply([](Item& it) { it.rev = !it.rev; }); }));
			}
			menu->addChild(createSubmenuItem("Velocity", "", [=](ui::Menu* sub) {
				for (int k = 100; k >= 20; k -= 20)
					sub->addChild(createMenuItem(string::f("%d%%", k), "", [=]() { apply([=](Item& it) { it.vel = k / 100.f; }); }));
			}));
			menu->addChild(createSubmenuItem("Chance", "", [=](ui::Menu* sub) {
				static const int C[] = {100, 90, 75, 50, 25, 10};
				for (int k : C)
					sub->addChild(createMenuItem(string::f("%d%%", k), "", [=]() { apply([=](Item& it) { it.chance = k / 100.f; }); }));
			}));
			menu->addChild(createMenuItem("Only every 2nd time on/off", "", [=]() {
				apply([](Item& it) { it.cond = it.cond ? 0 : 1; });
			}));
			menu->addChild(createMenuItem("Delete", "Del", [=]() {
				g->begin(t);
				for (const Ref& q : targets)
					erase(g->P, t, q);
				g->sel.clear();
				g->commit();
			}));
			menu->addChild(new ui::MenuSeparator);
		}
		menu->addChild(createSubmenuItem("Track tools", sel.empty() ? "whole track" : "selection", [=](ui::Menu* sub) {
			static const char* N[9] = {"Rotate left", "Rotate right", "Reverse", "Double speed", "Half speed", "Transpose up (scale)",
			                           "Transpose down (scale)", "Velocity random ±15%", "Velocity even"};
			for (int k = 0; k < 9; k++) {
				if ((k == 5 || k == 6) && !isPiano(t))
					continue;
				sub->addChild(createMenuItem(N[k], "", [=]() { g->tool(k); }));
			}
		}));
		menu->addChild(createMenuItem("Select all", "Ctrl+A", [=]() { items(g->P, t, g->sel); }));
		menu->addChild(createMenuItem("Copy", "Ctrl+C", [=]() { g->copySel(); }));
		int at = clamp((int) std::floor(stepAt(p.x)), 0, LEN - 1);
		menu->addChild(createMenuItem("Paste here", "Ctrl+V", [=]() { g->paste(at); }));
		menu->addChild(createMenuItem("Duplicate after", "Ctrl+D", [=]() { g->duplicate(); }));
	}

	// ---------------------------------------------------------------- buttons
	void selectTrack(int k) {
		if (!m)
			return;
		m->pitchBase[m->track] = m->params[GxGrid::PITCH_PARAM].getValue();
		m->track = k;
		m->params[GxGrid::PITCH_PARAM].setValue(m->pitchBase[k]);
		sel.clear();
		if (m->laneVoice >= rowsOfRaster(k))
			m->laneVoice = 0;
	}
	void copyBar() {
		int t = trk();
		barClip.clear();
		int a = firstBar() * STEPS;
		std::vector<Ref> rs;
		items(P, t, rs);
		for (const Ref& r : rs)
			if (r.s >= a && r.s < a + STEPS) {
				Item it = getItem(P, t, r);
				it.s -= a;
				barClip.push_back(it);
			}
		barClipTrack = t;
		say(string::f("Bar %d copied", firstBar() + 1));
	}
	void pasteBar() {
		int t = trk();
		if (barClipTrack != t) {
			say("Copy a bar of this track first");
			return;
		}
		begin(t);
		int a = firstBar() * STEPS;
		std::vector<Ref> rs;
		items(P, t, rs);
		for (const Ref& r : rs)
			if (r.s >= a && r.s < a + STEPS)
				erase(P, t, r);
		for (const Item& it : barClip)
			putItem(P, t, a + it.s, it.row, it);
		commit();
		say(string::f("Pasted into bar %d", firstBar() + 1));
	}
	void clearTrack() {
		int t = trk();
		begin(t);
		std::vector<Ref> rs;
		items(P, t, rs);
		for (const Ref& r : rs)
			erase(P, t, r);
		sel.clear();
		commit();
	}
	// ---- Umbau 2026: the keys of STEP (ACCENT, SLIDE, RATCHET), NEW TRACK, SAVE TO PAD
	/** The first selected note (for the keys' light), or false. */
	bool firstSel(Item& out) {
		if (sel.empty() || !have)
			return false;
		out = getItem(P, trk(), sel[0]);
		return true;
	}
	/** Changes every selected note (fn: false leaves one as it is). */
	void editSel(const std::string& what, std::function<bool(Item&)> fn) {
		int t = trk();
		if (sel.empty()) {
			say("Select notes first (click or drag a frame)");
			return;
		}
		begin(t);
		std::vector<Ref> keep = sel;
		for (const Ref& r : keep) {
			Item it = getItem(P, t, r);
			if (!fn(it))
				continue;
			if (kindOf(t) == K_POLY) { // a chord: the step's values (its notes stay)
				PadEv& e = P.poly[t][r.s];
				e.vel = it.vel, e.chance = it.chance, e.cond = it.cond, e.len = it.len, e.ratchet = it.ratchet, e.off = it.off;
				continue;
			}
			erase(P, t, r);
			putItem(P, t, r.s, r.row, it);
		}
		commit();
		say(what);
	}
	void toggleAccent() {
		int t = trk();
		Item f;
		if (!firstSel(f)) {
			say("Select notes first (click or drag a frame)");
			return;
		}
		if (kindOf(t) == K_MONO) {
			bool on = !f.acc;
			editSel(on ? "Accent on" : "Accent off", [=](Item& it) { it.acc = on; return true; });
		}
		else { // drums and chops: an accent is the full velocity
			bool on = f.vel < 0.99f;
			editSel(on ? "Accent (full velocity)" : "Accent off", [=](Item& it) { it.vel = on ? 1.f : 0.75f; return true; });
		}
	}
	void toggleSlide() {
		int t = trk();
		if (kindOf(t) != K_MONO) {
			say("SLIDE: the one-note tracks");
			return;
		}
		Item f;
		if (!firstSel(f)) {
			say("Select notes first (click or drag a frame)");
			return;
		}
		bool on = !f.slide;
		editSel(on ? "Slide on" : "Slide off", [=](Item& it) { it.slide = on; return true; });
	}
	void setRatchet(int n) {
		int t = trk();
		if (!hasRatchet(t)) {
			say(gx::pack().noteRatchet ? "RATCHET" : "RATCHET: drums and chops");
			return;
		}
		editSel(string::f("Ratchet x%d", n), [=](Item& it) {
			it.ratchet = (uint8_t) clamp(n, 1, 4);
			return true;
		});
	}
	float lockedT = 0.f; // NEW TRACK on a fixed track: "LOCKED" for a moment
	void newTrack() {
		int t = trk();
		if (have && P.edited[t]) { // fixed notes (edited here): NEW TRACK leaves them, GEN frees them
			lockedT = 1.5f;
			say("Locked: the track has fixed notes (GEN makes it new)");
			return;
		}
		if (hh)
			hh->newTrack(t);
		sel.clear();
		say("New track");
	}
	void genTrack() {
		if (hh)
			hh->newTrack(trk());
		sel.clear();
		say("Generated again");
	}
	void toggleFollow() {
		begin(trk());
		P.chordFollow = !P.chordFollow;
		commit();
	}

	// ---------------------------------------------------------------- MIDI
	std::string exportMidi(int only) {
		if (!hh)
			return std::string("No ") + palette::MAIN_NAME;
		std::vector<uint8_t> f = hh->midiFile(P, only);
		std::string name = only < 0 ? "Grid" : std::string("Grid ") + string::lowercase(TRACK_NAME[only]);
		return gx::saveMidi(name, f);
	}
	void importMidi() {
		osdialog_filters* fl = osdialog_filters_parse("MIDI:mid,midi,MID");
		std::string dir = gx::midiFolder();
		char* p = osdialog_file(OSDIALOG_OPEN, dir.c_str(), nullptr, fl);
		osdialog_filters_free(fl);
		if (!p)
			return;
		std::string path = p;
		std::free(p);
		try {
			std::vector<uint8_t> b = system::readFile(path);
			Pattern n = P;
			std::string err;
			if (!readMidi(b, n, err)) {
				say(err);
				return;
			}
			undo.push_back(P);
			redo.clear();
			P = n;
			sel.clear();
			commit();
			say("Imported " + system::getFilename(path));
		}
		catch (Exception& e) {
			say(e.what());
		}
	}
};

// ================================================================ the panel
struct SnapLabel : widget::Widget {
	GxGrid* m = nullptr;
	void draw(const DrawArgs& args) override {
		int s = m ? m->snap : 1;
		label(args.vg, uiBold(), box.size.x / 2, box.size.y / 2, s == 0 ? "OFF" : s == 1 ? "SCALE" : "CHORD", 6.5f,
		      s == 0 ? C_INKDIM : C_RED);
	}
};
struct LinkLed : widget::Widget {
	GridView* g = nullptr;
	void draw(const DrawArgs& args) override {
		bool on = g && g->hh;
		nvgBeginPath(args.vg);
		nvgCircle(args.vg, box.size.x / 2, box.size.y / 2, 3.8f);
		nvgFillColor(args.vg, on ? LK(nvgRGB(0x7f, 0xd3, 0x6b)) : LK(nvgRGB(0x8f, 0x8a, 0x7c)));
		nvgFill(args.vg);
	}
};


/** A small lock over a track key: the track has fixed notes (NEW TRACK / NEW ALL leave it). */
struct LockMark : widget::TransparentWidget {
	GridView* g = nullptr;
	int t = 0;
	void draw(const DrawArgs& args) override {
		if (!g || !g->have || !g->P.edited[t])
			return;
		NVGcontext* vg = args.vg;
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0.f, 3.5f, 7.f, 4.5f, 0.8f);
		nvgFillColor(vg, C_YELLOW);
		nvgFill(vg);
		nvgBeginPath(vg);
		nvgArc(vg, 3.5f, 3.5f, 2.2f, M_PI, 0.f, NVG_CW);
		nvgStrokeColor(vg, C_YELLOW);
		nvgStrokeWidth(vg, 1.1f);
		nvgStroke(vg);
	}
};

struct GxGridWidget : ModuleWidget, ml::LearnHost {
	float ratchSeen = -1.f;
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
	void step() override {
		learn.step();
		if (!mapDone && module) { // MIDI-MAP: the buttons and fields get their params (the panel is built by now)
			if (GxGrid* mm = dynamic_cast<GxGrid*>(module))
				mapCtls(this, mm, GxGrid::BTN_PARAM, MAP_BTNS, 20, GxGrid::FLD_PARAM, MAP_FLDS, 0, &mm->mapCode);
			if (module)
				learnCtls();
			mapDone = true;
		}
		// RATCHET: a turn of the knob sets the selected hits (drums, chops)
		if (GxGrid* mm = dynamic_cast<GxGrid*>(module)) {
			float v = mm->params[GxGrid::RATCH_PARAM].getValue();
			if (ratchSeen >= 0.f && std::fabs(v - ratchSeen) > 0.5f && grid)
				grid->setRatchet((int) std::round(v));
			ratchSeen = v;
		}
		ModuleWidget::step();
	}

	GridView* grid = nullptr;

	template <typename T>
	T* at(const float* r) {
		T* w = new T();
		w->box = rectOf(r);
		addChild(w);
		return w;
	}
	HHButton* button(const float* r, const char* text, NVGcolor col, float fs, std::function<void()> act) {
		HHButton* b = at<HHButton>(r);
		b->text = text;
		b->col = col;
		b->fontSize = fs;
		b->act = act;
		return b;
	}

	GxGridWidget(GxGrid* m) {
		setModule(m);
		setPanel(createPanel(asset::plugin(pluginInstance, gx::pack().panel)));
		{ // 2.8: the own MIDI learn (right-click on a button, field or knob)
			GxGrid* lm = dynamic_cast<GxGrid*>(module);
			learn.kind = "grid";
			learn.module = lm;
			learn.ins = lm ? lm->ctrl : nullptr;
			if (lm)
				learn.restorePorts();
		}
		grid = at<GridView>(ghl::GRID);
		grid->m = m;
		GridView* g = grid;
		LinkLed* led = new LinkLed;
		led->box = Rect(Vec(ghl::LINK[0] - 5.f, ghl::LINK[1] - 5.f), Vec(10.f, 10.f));
		led->g = g;
		addChild(led);
		const float* TR[5] = {ghl::TRK0, ghl::TRK1, ghl::TRK2, ghl::TRK3, ghl::TRK4};
		const char* TN[5] = {"DRUMS", "BASS", "MEL", "PADS", "CHOP"};
		for (int k = 0; k < NUM_TRACKS; k++) {
			HHButton* b = button(TR[k], TN[k], C_GRAPH, 7.f, [=]() { g->selectTrack(k); });
			b->lit = [=]() { return m && m->track == k; };
		}
		addParam(createParamCentered<ml::LearnKnob<UiKnob>>(Vec(ghl::BAR[0], ghl::BAR[1]), m, GxGrid::BAR_PARAM));
		learnKnob(GxGrid::BAR_PARAM);
		addParam(createParamCentered<ml::LearnKnob<UiKnob>>(Vec(ghl::ZOOM[0], ghl::ZOOM[1]), m, GxGrid::ZOOM_PARAM));
		learnKnob(GxGrid::ZOOM_PARAM);
		addParam(createParamCentered<ml::LearnKnob<UiKnob>>(Vec(ghl::PITCH[0], ghl::PITCH[1]), m, GxGrid::PITCH_PARAM));
		learnKnob(GxGrid::PITCH_PARAM);
		HHButton* au = button(ghl::AUTO, "AUTO", C_GRAPH, 7.f, [=]() {
			if (m)
				m->autoScroll = !m->autoScroll;
		});
		au->lit = [=]() { return m && m->autoScroll; };
		addParam(createParamCentered<ml::LearnKnob<UiKnob>>(Vec(ghl::VEL[0], ghl::VEL[1]), m, GxGrid::VEL_PARAM));
		learnKnob(GxGrid::VEL_PARAM);
		addParam(createParamCentered<ml::LearnKnob<UiKnob>>(Vec(ghl::LEN[0], ghl::LEN[1]), m, GxGrid::LEN_PARAM));
		learnKnob(GxGrid::LEN_PARAM);
		addParam(createParamCentered<ml::LearnKnob<UiKnob>>(Vec(ghl::CHANCE[0], ghl::CHANCE[1]), m, GxGrid::CHANCE_PARAM));
		learnKnob(GxGrid::CHANCE_PARAM);
		button(ghl::SNAP, "SNAP", C_GRAPH, 7.f, [=]() {
			if (!m)
				return;
			if (APP->window->getMods() & GLFW_MOD_SHIFT)
				g->snapAll(m->track);
			else
				m->snap = (m->snap + 1) % 3;
		});
		SnapLabel* sl = at<SnapLabel>(ghl::SNAPMODE);
		sl->m = m;
		HHButton* fo = button(ghl::FOLLOW, "FOLLOW", C_GRAPH, 6.2f, [=]() { g->toggleFollow(); });
		fo->lit = [=]() { return g->have && g->P.chordFollow; };
		button(ghl::UNDO, "UNDO", C_GRAPH, 6.2f, [=]() { g->doUndo(); });
		button(ghl::REDO, "REDO", C_GRAPH, 6.2f, [=]() { g->doRedo(); });
		button(ghl::COPY, "COPY", C_GRAPH, 6.2f, [=]() { g->copyBar(); });
		button(ghl::PASTE, "PASTE", C_GRAPH, 6.2f, [=]() { g->pasteBar(); });
		button(ghl::CLEAR, "CLEAR", C_GRAPH, 6.2f, [=]() { g->clearTrack(); });
		button(ghl::GEN, "GEN", C_RED, 6.2f, [=]() { g->genTrack(); });
		HHButton* rec = button(ghl::REC, "REC", C_RED, 7.f, [=]() {
			if (m)
				m->recOn = !m->recOn;
		});
		rec->lit = [=]() { return m && m->recOn; };
		// ---- Umbau 2026: SOLO, NEW TRACK (TECHNO GRID), STEP: ACCENT, SLIDE, RATCHET, SAVE TO PAD (GENRA GRID)
		HHButton* solo = button(ghl::SOLO, "SOLO", C_GRAPH, 7.f, [=]() {
			if (g->hh && m)
				g->hh->setSolo(g->hh->solo() == m->track ? -1 : m->track);
		});
		solo->lit = [=]() { return g->hh && m && g->hh->solo() == m->track; };
		solo->colOf = [=]() { return g->hh && m && g->hh->solo() == m->track ? C_YELLOW : C_GRAPH; };
		solo->textColOf = [=]() { return g->hh && m && g->hh->solo() == m->track ? C_YELLOWINK : C_CREAM; };
		HHButton* nt = button(ghl::NEWTRK, "NEW TRACK", C_RED, 7.f, [=]() { g->newTrack(); });
		nt->colOf = [=]() { return g->lockedT > 0.f ? C_GRAPH : C_RED; };
		HHButton* acc = button(ghl::ACC, "ACCENT", C_GRAPH, 6.4f, [=]() { g->toggleAccent(); });
		auto accOn = [=]() {
			Item f;
			if (!g->firstSel(f))
				return false;
			return (kindOf(g->trk()) == K_MONO) ? f.acc : f.vel >= 0.99f;
		};
		acc->colOf = [=]() { return accOn() ? C_YELLOW : C_GRAPH; };
		acc->textColOf = [=]() { return accOn() ? C_YELLOWINK : C_CREAM; };
		HHButton* sld = button(ghl::SLIDE, "SLIDE", C_GRAPH, 6.4f, [=]() { g->toggleSlide(); });
		sld->colOf = [=]() {
			Item f;
			return g->firstSel(f) && f.slide ? C_YELLOW : C_GRAPH;
		};
		addParam(createParamCentered<ml::LearnKnob<UiKnob>>(Vec(ghl::RATCH[0], ghl::RATCH[1]), m, GxGrid::RATCH_PARAM));
		learnKnob(GxGrid::RATCH_PARAM);
		button(ghl::TOPAD, "SAVE TO PAD", LK(nvgRGB(0x55, 0x53, 0x4f)), 6.4f, [=]() {
			if (g->hh)
				g->say(g->hh->saveToPad());
			else
				g->say(std::string("No ") + palette::MAIN_NAME + " next to the grid");
		});
		// LOCK: a small lock on the track keys whose notes are fixed (edited here: NEW TRACK / NEW ALL leave them)
		for (int k = 0; k < NUM_TRACKS; k++) {
			LockMark* lm = new LockMark;
			math::Rect r = rectOf(TR[k]);
			lm->box = math::Rect(Vec(r.pos.x + r.size.x - 9.f, r.pos.y + 1.5f), Vec(7.f, 8.f));
			lm->g = g;
			lm->t = k;
			addChild(lm);
		}
	}

	void appendContextMenu(Menu* menu) override {
		GxGrid* m = dynamic_cast<GxGrid*>(module);
		if (!m)
			return;
		learn.appendModuleMenu(menu, [](const std::string&) {}); // 2.8: the own MIDI learn
		GridView* g = grid;
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("Connection"));
		menu->addChild(createCheckMenuItem(std::string("Automatic (") + palette::MAIN_NAME + " right next to the grid)", "", [=]() { return m->linkedId < 0; },
		                                   [=]() { m->linkedId = -1; }));
		menu->addChild(createSubmenuItem("Connect to…", "", [=](Menu* sub) {
			gx::appendConnectMenu(sub, &m->linkedId);
		}));
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("MIDI"));
		menu->addChild(createMenuItem("Export as MIDI file (all tracks)", "", [=]() { g->say(g->exportMidi(-1)); }));
		menu->addChild(createMenuItem(string::f("Export %s only", TRACK_NAME[m->track]), "", [=]() { g->say(g->exportMidi(m->track)); }));
		menu->addChild(createMenuItem("Import MIDI file…", "", [=]() { g->importMidi(); }));
		menu->addChild(createMenuItem("MIDI export folder…", "", []() { gx::pickMidiFolder(); }));
		menu->addChild(createSubmenuItem(std::string("MIDI input (for REC; none: ") + palette::MAIN_NAME + "'s)", "", [=](Menu* sub) { app::appendMidiMenu(sub, &m->midiIn); }));
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("Keys (mouse over the grid)"));
		menu->addChild(createMenuLabel("Shift+drag frame, Ctrl+click pick, Ctrl+A/C/V/D, Del"));
		menu->addChild(createMenuLabel("Arrows move (Shift: octave / bar), Alt+←/→ nudge 1/24"));
		menu->addChild(createMenuLabel("Ctrl+Z undo, Ctrl+Y redo, Shift+SNAP snaps the track"));
	}
};

// ================================================================ MAP-X: the Launchpad Minis edit the pattern (10 Dec 2026)
/** The start of the note of `row` that sounds at step s (starts there, or earlier and lasts): false if none. */
static bool padFind(const Pattern& P, int t, int s, int row, int& s0) {
	for (int a = s; a >= 0 && a > s - LEN; a--) {
		Ref r(a, row);
		if (!has(P, t, r))
			continue;
		if (a == s) {
			s0 = a;
			return true;
		}
		float len = kindOf(t) == K_DRUM ? 1.f : getItem(P, t, r).len;
		if (a + len > s + 0.01f) {
			s0 = a;
			return true;
		}
		if (kindOf(t) != K_POLY)
			return false; // one note per step: an earlier one that ends before s hides any further back
	}
	return false;
}

namespace gx {

int padLook(const Pattern& P, int t, int s, int row) {
	if (s < 0 || s >= LEN)
		return 0;
	int s0;
	if (!padFind(P, t, s, row, s0))
		return 0;
	return s0 == s ? 1 : 2;
}

static void setLen(Pattern& P, int t, int s, float len) {
	switch (kindOf(t)) {
		case K_MONO: P.note[t][s].len = len; break;
		case K_POLY: P.poly[t][s].len = len; break;
		case K_SLOT: P.chop[s].len = len; break;
		default: break;
	}
}

void padEdit(Host* h, Pattern& P, int t, int s, int row, int len) {
	if (!h || t <= 0 || t >= NUM_TRACKS || s < 0 || s >= LEN)
		return;
	bake(P, t, h->dens(t));
	if (len <= 0) {
		int s0;
		if (padFind(P, t, s, row, s0))
			erase(P, t, Ref(s0, row));
		else {
			Item it;
			it.vel = kindOf(t) == K_POLY ? 0.7f : kindOf(t) == K_SLOT ? 0.9f : 0.8f;
			it.len = 1.f;
			bool fresh = kindOf(t) != K_POLY || P.poly[t][s].pitch[0] < 0; // (a chord keeps its length)
			putItem(P, t, s, row, it);
			if (fresh)
				setLen(P, t, s, 1.f);
		}
	} else {
		Item it;
		if (has(P, t, Ref(s, row)))
			it = getItem(P, t, Ref(s, row));
		else
			it.vel = kindOf(t) == K_POLY ? 0.7f : kindOf(t) == K_SLOT ? 0.9f : 0.8f;
		it.len = (float) std::min(len, LEN - s);
		putItem(P, t, s, row, it);
		setLen(P, t, s, it.len);
	}
	h->push(P);
}

void padClear(Host* h, Pattern& P, int t) {
	if (!h || t <= 0 || t >= NUM_TRACKS)
		return;
	bake(P, t, h->dens(t));
	std::vector<Ref> rs;
	items(P, t, rs);
	for (const Ref& r : rs)
		erase(P, t, r);
	h->push(P);
}

} // namespace gx

#if GENRA_LOOK == 1
Model* modelChopGrid = createModel<GxGrid, GxGridWidget>("GenraChopGrid");
#else
Model* modelTechnoGrid = createModel<GxGrid, GxGridWidget>("TechnoGrid");
#endif
