// SPDX-License-Identifier: GPL-3.0-only
// GRID in GENRA TECHNO (Umbau 2026): the shared grid (shared/src/gridx, base GENRA CHOP GRID) on GENRA TECHNO's
// pattern. Tracks DRUMS, BASS, STAB (chords), LEAD, ATMO (chords). The grid reads GENRA TECHNO's pattern (UI copy
// `pat`) when it changed and writes an edit back into it (and to the audio thread, like the old TECHNO GRID); an
// edited track is a locked one (lock: NEW leaves it). The edit goes onto the SONG page's pad that plays (userEdit).
#include "TechnoModule.hpp"
#include "MidiFolder.hpp"
#include "../../shared/src/gridx/GridX.hpp"
#include <cstring>

std::string songSaveToPad(GenraTechno* g); // TechnoAblauf.cpp

namespace gx {

const char* const NOTE_NAMES[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

static const char* const K_DRUM_[] = {"drum", nullptr};
static const char* const K_BASS_[] = {"bass", nullptr};
static const char* const K_STAB_[] = {"stab", "chord", nullptr};
static const char* const K_LEAD_[] = {"lead", "mel", nullptr};
static const char* const K_ATMO_[] = {"atmo", "pad", nullptr};

const Pack& pack() {
	static const Pack p = {
	    {"DRUMS", "BASS", "STAB", "LEAD", "ATMO"},
	    {palette::DRUMS, palette::BASS, palette::STAB, palette::MELODY, palette::PADS},
	    {K_DRUM, K_MONO, K_POLY, K_MONO, K_POLY},
	    {K_DRUM_, K_BASS_, K_STAB_, K_LEAD_, K_ATMO_},
	    {"KICK", "SNARE", "CLAP", "RIM", "C.HAT", "O.HAT", "TOM", "PERC"},
	    {36, 38, 39, 37, 42, 46, 45, 56},
	    {tg::D_KICK, tg::D_SNARE, tg::D_CH, tg::D_OH, tg::D_CLAP, tg::D_RIM, tg::D_TOM, tg::D_PERC},
	    {0.f, 0.15f, 0.4f, 0.5f, 0.4f},
	    true,  // noteRatchet
	    false, // density
	    false, // ownSwing
	    "res/TechnoGrid.svg",
	};
	return p;
}

// ---------------------------------------------------------------- GENRA TECHNO's pattern <-> the grid's
static uint8_t u8(float v, float scale, int lo, int hi) { return (uint8_t) clamp((int) std::lround(v * scale), lo, hi); }

static void toGrid(const tg::Pattern& a, const bool* lock, bool follow, Pattern& P) {
	P = Pattern();
	for (int v = 0; v < DRUMS; v++) {
		for (int s = 0; s < LEN; s++) {
			const tg::Hit& h = a.drum[v][s];
			if (!h.vel)
				continue;
			Hit& o = P.drum[v][s];
			o.vel = h.vel / 127.f, o.chance = h.chance / 100.f, o.ratchet = std::max<uint8_t>(1, h.ratch), o.off = h.micro / 100.f;
		}
		P.lenDrum[v] = a.vlen[v];
	}
	for (int t = 1; t < NUM_TRACKS; t++) {
		bool poly = pack().kind[t] == K_POLY;
		for (int s = 0; s < LEN; s++) {
			const tg::Note& n = a.mel[t - 1][s];
			if (!n.on)
				continue;
			if (poly) {
				PadEv& e = P.poly[t][s];
				for (int k = 0; k < PAD_VOICES; k++)
					e.pitch[k] = k < n.n ? n.pitch[k] : -1;
				e.len = std::max<int>(1, n.len), e.vel = n.vel / 127.f, e.chance = n.chance / 100.f;
				e.ratchet = std::max<uint8_t>(1, n.ratch), e.off = n.micro / 100.f;
			}
			else {
				Note& o = P.note[t][s];
				o.pitch = n.pitch[0], o.len = std::max<int>(1, n.len), o.vel = n.vel / 127.f, o.chance = n.chance / 100.f;
				o.ratchet = std::max<uint8_t>(1, n.ratch), o.off = n.micro / 100.f, o.acc = n.acc, o.slide = n.slide;
			}
		}
	}
	for (int t = 0; t < NUM_TRACKS; t++) {
		int L = a.len[t] ? a.len[t] : 16;
		P.lenTrack[t] = (uint8_t) (L >= LEN ? 0 : L);
		P.edited[t] = lock[t];
	}
	P.chordFollow = follow;
}
/** The grid's pattern into GENRA TECHNO's (key, scale, chords, bars, style and seed stay). */
static void fromGrid(const Pattern& P, tg::Pattern& a) {
	for (int v = 0; v < DRUMS; v++) {
		for (int s = 0; s < LEN; s++) {
			const Hit& h = P.drum[v][s];
			tg::Hit& o = a.drum[v][s];
			o = tg::Hit();
			if (h.vel <= 0.f)
				continue;
			o.vel = u8(h.vel, 127.f, 1, 127), o.chance = u8(h.chance, 100.f, 0, 100), o.ratch = (uint8_t) clamp((int) h.ratchet, 1, 4);
			o.micro = (int8_t) clamp((int) std::lround(h.off * 100.f), -40, 40);
		}
		a.vlen[v] = P.lenDrum[v];
	}
	for (int t = 1; t < NUM_TRACKS; t++) {
		bool poly = pack().kind[t] == K_POLY;
		for (int s = 0; s < LEN; s++) {
			tg::Note& n = a.mel[t - 1][s];
			tg::Note old = n;
			n = tg::Note();
			if (poly) {
				const PadEv& e = P.poly[t][s];
				if (e.pitch[0] < 0)
					continue;
				n.on = 1, n.n = 0;
				for (int k = 0; k < PAD_VOICES; k++)
					if (e.pitch[k] >= 0)
						n.pitch[n.n++] = e.pitch[k];
				n.len = u8(e.len, 1.f, 1, 64), n.vel = u8(e.vel, 127.f, 1, 127), n.chance = u8(e.chance, 100.f, 0, 100);
				n.ratch = (uint8_t) clamp((int) e.ratchet, 1, 4), n.micro = (int8_t) clamp((int) std::lround(e.off * 100.f), -40, 40);
				if (old.on) // (accent and slide of a chord: not in the grid, they stay)
					n.acc = old.acc, n.slide = old.slide;
			}
			else {
				const Note& o = P.note[t][s];
				if (o.pitch < 0)
					continue;
				n.on = 1, n.n = 1, n.pitch[0] = o.pitch;
				n.len = u8(o.len, 1.f, 1, 64), n.vel = u8(o.vel, 127.f, 1, 127), n.chance = u8(o.chance, 100.f, 0, 100);
				n.ratch = (uint8_t) clamp((int) o.ratchet, 1, 4), n.micro = (int8_t) clamp((int) std::lround(o.off * 100.f), -40, 40);
				n.acc = o.acc, n.slide = o.slide;
			}
		}
	}
	for (int t = 0; t < NUM_TRACKS; t++)
		a.len[t] = (uint8_t) (P.lenTrack[t] ? P.lenTrack[t] : LEN);
}

// ---------------------------------------------------------------- the host
struct TechnoHost : Host {
	GenraTechno* g;
	tg::Pattern seen;
	bool seenLock[tg::NUM_TRACKS] = {};
	bool seenFollow = true;
	uint32_t n = 0;
	explicit TechnoHost(GenraTechno* x) : g(x) {}
	Module* module() override { return g; }
	bool pull(Pattern& P, uint32_t& ver, bool force) override {
		bool same = !std::memcmp((const void*) &seen, (const void*) &g->pat, sizeof(tg::Pattern)) &&
		            !std::memcmp(seenLock, g->lock, sizeof(seenLock)) && seenFollow == g->gridFollow;
		if (!force && same && ver == n)
			return false;
		std::memcpy((void*) &seen, (const void*) &g->pat, sizeof(tg::Pattern));
		std::memcpy(seenLock, g->lock, sizeof(seenLock));
		seenFollow = g->gridFollow;
		toGrid(seen, seenLock, seenFollow, P);
		ver = ++n;
		return true;
	}
	void push(const Pattern& P) override {
		tg::Pattern p = g->pat;
		fromGrid(P, p);
		for (int t = 0; t < tg::NUM_TRACKS; t++) {
			g->lock[t] = P.edited[t];
			g->params[GenraTechno::LEN_PARAM + t].setValue(p.len[t]);
		}
		g->gridFollow = P.chordFollow;
		g->post(p, true);
		g->pat = p;
		g->userEdit(p);
		// (what the grid itself wrote is not new to it)
		std::memcpy((void*) &seen, (const void*) &p, sizeof(tg::Pattern));
		std::memcpy(seenLock, g->lock, sizeof(seenLock));
		seenFollow = g->gridFollow;
	}
	float pos() override {
		if (!g->running.load())
			return -1.f;
		int L = std::max(1, (int) g->pat.bars) * STEPS;
		return (float) (g->pubSongStep.load() % L);
	}
	float dens(int t) override { return g->params[GenraTechno::DENS_PARAM + t].getValue(); }
	float swing() override { return g->params[GenraTechno::SWING_PARAM].getValue() / 100.f; }
	bool inScale(int midi) override { return tg::inScale(g->pat, midi); }
	int snapToScale(int midi) override {
		for (int d = 0; d < 7; d++) {
			if (tg::inScale(g->pat, midi - d))
				return midi - d;
			if (tg::inScale(g->pat, midi + d))
				return midi + d;
		}
		return midi;
	}
	int bar(int s) { return (((s % LEN) + LEN) % LEN / STEPS) % std::max(1, (int) g->pat.bars) & 3; }
	int chordTones(const Pattern&, int s, int* out) override {
		int b = bar(s), k = std::min<int>(5, std::min<int>(tg::VOICES, g->pat.chordN[b]));
		for (int i = 0; i < k; i++)
			out[i] = g->pat.chord[b][i];
		return k;
	}
	std::string chordName(const Pattern&, int s) override { return tg::chordName(g->pat, bar(s)); }
	std::string keyName() override {
		return std::string(tg::KEY_NAMES[((g->key % 12) + 12) % 12]) + " " + tg::SCALES[g->effectiveScale() % tg::NUM_SCALES].name;
	}
	std::string styleName() override { return tg::styles()[clamp(g->style, 0, tg::numStyles() - 1)].name; }
	bool midiIn(int&, int&, int&) override { return false; }
	void newTrack(int t) override {
		g->lock[t] = false; // GEN TRACK: the track is generative again
		g->newReq |= 1 << t;
	}
	int solo() override { return g->solo.load(); }
	void setSolo(int t) override { g->solo = t; }
	std::string saveToPad() override { return songSaveToPad(g); }
	std::vector<uint8_t> midiFile(const Pattern& P, int only) override {
		tg::Pattern p = g->pat;
		fromGrid(P, p);
		std::vector<const tg::Pattern*> ps = {&p};
		return tg::songMidi(ps, std::vector<tg::Section>(), g->bpm(), g->params[GenraTechno::ENERGY_PARAM].getValue(), false, only,
		                    g->barsNow());
	}
};

Host* attach(Module* grid, int64_t linkedId, std::unique_ptr<Host>& keep) {
	GenraTechno* g = nullptr;
	if (linkedId >= 0)
		g = dynamic_cast<GenraTechno*>(APP->engine->getModule(linkedId));
	if (!g) {
		Module* side[2] = {grid->leftExpander.module, grid->rightExpander.module};
		for (Module* x : side)
			if (x && x->model == modelGenraTechno) {
				g = static_cast<GenraTechno*>(x);
				break;
			}
	}
	if (!g) {
		keep.reset();
		return nullptr;
	}
	if (!keep || keep->module() != g)
		keep.reset(new TechnoHost(g));
	return keep.get();
}

void appendConnectMenu(ui::Menu* sub, int64_t* linkedId) {
	int n = 0;
	for (int64_t id : APP->engine->getModuleIds()) {
		Module* x = APP->engine->getModule(id);
		if (!x || x->model != modelGenraTechno)
			continue;
		n++;
		GenraTechno* g = static_cast<GenraTechno*>(x);
		std::string nm = string::f("GENRA TECHNO #%d (%s)", n, tg::styles()[clamp(g->style, 0, tg::numStyles() - 1)].name);
		sub->addChild(createCheckMenuItem(nm, "", [=]() { return *linkedId == id; }, [=]() { *linkedId = id; }));
	}
	if (!n)
		sub->addChild(createMenuLabel("No GENRA TECHNO in the patch"));
}

std::string midiFolder() { return midifolder::folder(); }
void pickMidiFolder() { midifolder::pick(); }
std::string saveMidi(const std::string& name, const std::vector<uint8_t>& f) {
	std::string err;
	std::string file = midifolder::save("GENRA TECHNO " + name, f, &err);
	return file.empty() ? err : "Saved " + file;
}

} // namespace gx
