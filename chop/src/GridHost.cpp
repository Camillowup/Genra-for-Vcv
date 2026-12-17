// SPDX-License-Identifier: GPL-3.0-only
// GRID in GENRA CHOP (Umbau 2026): what the shared grid (shared/src/gridx) is here and how it talks to GENRA CHOP.
// GENRA CHOP publishes its pattern into `shared` (under shareM); the grid copies it into its own form, edits on the UI
// thread and hands it back with putFromGrid().
#include "GenraChopModule.hpp"
#include "Export.hpp"
#include "../../shared/src/gridx/GridX.hpp"

std::string songSaveToPad(GenraChop* host); // ChopAblauf.cpp: the pattern onto the next free pad of the SONG page

namespace gx {

const char* const NOTE_NAMES[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

static const char* const K_DRUM_[] = {"drum", nullptr};
static const char* const K_BASS_[] = {"bass", nullptr};
static const char* const K_MEL_[] = {"mel", "lead", nullptr};
static const char* const K_PAD_[] = {"pad", "chord", nullptr};
static const char* const K_CHOP_[] = {"chop", nullptr};

const Pack& pack() {
	static const Pack p = {
	    {"DRUMS", "BASS", "MELODY", "PADS", "CHOP"},
	    {nvgRGB(0x8a, 0x8f, 0xb8), nvgRGB(0x9f, 0xbf, 0x5a), nvgRGB(0x5f, 0xb7, 0xb0), nvgRGB(0xd5, 0x8a, 0xa6), nvgRGB(0xd9, 0x56, 0x3f)},
	    {K_DRUM, K_MONO, K_MONO, K_POLY, K_SLOT},
	    {K_DRUM_, K_BASS_, K_MEL_, K_PAD_, K_CHOP_},
	    {"KICK", "SNARE", "CLAP", "RIM", "C.HAT", "O.HAT", "TOM", "PERC"},
	    {36, 38, 39, 37, 42, 46, 45, 56},
	    {hh::KICK, hh::SNARE, hh::CH, hh::OH, hh::CLAP, hh::RIM, hh::TOM, hh::PERC},
	    {0.f, 0.15f, 0.5f, 0.4f, 0.f},
	    false, // noteRatchet
	    true,  // density
	    true,  // ownSwing
	    "res/ChopGrid.svg",
	};
	return p;
}

// ---------------------------------------------------------------- GENRA CHOP's pattern <-> the grid's
static void toGrid(const hh::Pattern& a, Pattern& P) {
	P = Pattern();
	for (int v = 0; v < DRUMS; v++)
		for (int s = 0; s < LEN; s++) {
			const hh::Hit& h = a.drum[v][s];
			Hit& o = P.drum[v][s];
			o.vel = h.vel, o.prio = h.prio, o.off = h.off, o.ratchet = h.ratchet, o.chance = h.chance, o.cond = h.cond;
		}
	for (int s = 0; s < LEN; s++) {
		const hh::Note* src[2] = {&a.bass[s], &a.mel[s]};
		for (int k = 0; k < 2; k++) {
			const hh::Note& n = *src[k];
			Note& o = P.note[hh::T_BASS + k][s];
			o.pitch = n.pitch, o.len = n.len, o.vel = n.vel, o.prio = n.prio, o.off = n.off, o.acc = n.acc;
			o.slide = n.slide, o.chance = n.chance, o.cond = n.cond;
		}
		const hh::PadEv& e = a.pad[s];
		PadEv& pe = P.poly[hh::T_PAD][s];
		for (int k = 0; k < PAD_VOICES; k++)
			pe.pitch[k] = e.pitch[k];
		pe.len = e.len, pe.vel = e.vel, pe.prio = e.prio, pe.off = e.off, pe.mod = e.mod, pe.chance = e.chance, pe.cond = e.cond;
		const hh::ChopEv& c = a.chop[s];
		ChopEv& ce = P.chop[s];
		ce.pad = c.pad, ce.len = c.len, ce.vel = c.vel, ce.off = c.off, ce.pitch = c.pitch, ce.rev = c.rev;
		ce.ratchet = c.ratchet, ce.prio = c.prio, ce.chance = c.chance, ce.cond = c.cond;
	}
	for (int t = 0; t < NUM_TRACKS; t++)
		P.lenTrack[t] = a.lenTrack[t], P.swTrack[t] = a.swTrack[t], P.edited[t] = a.edited[t];
	for (int v = 0; v < DRUMS; v++)
		P.lenDrum[v] = a.lenDrum[v], P.swDrum[v] = a.swDrum[v];
	P.chordFollow = a.chordFollow;
}
/** The grid's pattern into GENRA CHOP's (what the grid does not know, the chords per bar and LOOP, stays). */
static void fromGrid(const Pattern& P, hh::Pattern& a) {
	for (int v = 0; v < DRUMS; v++)
		for (int s = 0; s < LEN; s++) {
			const Hit& h = P.drum[v][s];
			hh::Hit& o = a.drum[v][s];
			o.vel = h.vel, o.prio = h.prio, o.off = h.off, o.ratchet = h.ratchet, o.chance = h.chance, o.cond = h.cond;
		}
	for (int s = 0; s < LEN; s++) {
		hh::Note* dst[2] = {&a.bass[s], &a.mel[s]};
		for (int k = 0; k < 2; k++) {
			const Note& n = P.note[hh::T_BASS + k][s];
			hh::Note& o = *dst[k];
			o.pitch = n.pitch, o.len = n.len, o.vel = n.vel, o.prio = n.prio, o.off = n.off, o.acc = n.acc;
			o.slide = n.slide, o.chance = n.chance, o.cond = n.cond;
		}
		const PadEv& e = P.poly[hh::T_PAD][s];
		hh::PadEv& pe = a.pad[s];
		for (int k = 0; k < PAD_VOICES; k++)
			pe.pitch[k] = e.pitch[k];
		pe.len = e.len, pe.vel = e.vel, pe.prio = e.prio, pe.off = e.off, pe.mod = e.mod, pe.chance = e.chance, pe.cond = e.cond;
		const ChopEv& c = P.chop[s];
		hh::ChopEv& ce = a.chop[s];
		ce.pad = c.pad, ce.len = c.len, ce.vel = c.vel, ce.off = c.off, ce.pitch = c.pitch, ce.rev = c.rev;
		ce.ratchet = c.ratchet, ce.prio = c.prio, ce.chance = c.chance, ce.cond = c.cond;
	}
	for (int t = 0; t < NUM_TRACKS; t++)
		a.lenTrack[t] = P.lenTrack[t], a.swTrack[t] = P.swTrack[t], a.edited[t] = P.edited[t];
	for (int v = 0; v < DRUMS; v++)
		a.lenDrum[v] = P.lenDrum[v], a.swDrum[v] = P.swDrum[v];
	a.chordFollow = P.chordFollow;
}

// ---------------------------------------------------------------- the host
struct ChopHost : Host {
	GenraChop* h;
	hh::Pattern last; // the pattern as pulled (what the grid's form does not hold)
	explicit ChopHost(GenraChop* x) : h(x) {}
	Module* module() override { return h; }
	bool pull(Pattern& P, uint32_t& ver, bool force) override {
		uint32_t v = h->shareVer.load();
		if ((!force && v == ver) || h->gridIn.load())
			return false;
		{
			std::lock_guard<std::mutex> lk(h->shareM);
			last = h->shared;
		}
		toGrid(last, P);
		ver = v;
		return true;
	}
	void push(const Pattern& P) override {
		fromGrid(P, last);
		h->putFromGrid(last);
	}
	float pos() override { return h->posPub.load(); }
	int bars() override { return h->barsNow(); }
	int padPart(int i) override { return i >= 0 && i < 16 ? h->padPartPub[i].load() : -3; }
	float dens(int t) override { return h->params[GenraChop::DENS_PARAM + t].getValue(); }
	float swing() override { return h->params[GenraChop::SWING_PARAM].getValue() / 100.f; }
	bool inScale(int n) override { return hh::inScale(n, hh::scaleOf(h->set), h->set.key.root); }
	int snapToScale(int n) override { return hh::snapToScale(n, hh::scaleOf(h->set), h->set.key.root); }
	hh::Chord chord(const Pattern& P, int s) {
		// (chordAt reads the chops and the chords per bar: only the chops are copied)
		for (int i = 0; i < LEN; i++) {
			const ChopEv& c = P.chop[i];
			hh::ChopEv& ce = last.chop[i];
			ce.pad = c.pad, ce.len = c.len, ce.pitch = c.pitch;
		}
		const hh::ChopSet* c = h->uiChops.load();
		return hh::chordAt(last, c ? c->info : hh::SampleInfo(), h->pads, s);
	}
	int chordTones(const Pattern& P, int s, int* out) override { return hh::tonesOf(chord(P, s), out); }
	std::string chordName(const Pattern& P, int s) override {
		hh::Chord c = chord(P, s);
		if (c.valid())
			c.root = (c.root + h->pitchSemis() + 120) % 12; // 2.36.0: names follow PITCH
		char nm[16];
		hh::chordName(c, nm, sizeof(nm));
		return nm;
	}
	std::string keyName() override {
		char kn[16];
		hh::keyName(h->shiftedKey(), kn, sizeof(kn));
		return kn;
	}
	std::string styleName() override { return h->style().name; }
	int slots() override {
		const hh::ChopSet* c = h->uiChops.load();
		return c ? c->info.count : 16;
	}
	std::string slotLabel(int i) override {
		const hh::ChopSet* c = h->uiChops.load();
		if (!c || i >= c->info.count)
			return "";
		hh::Chord ch = hh::padChord(c->info, h->pads, i);
		if (!ch.valid())
			return "";
		ch.root = (ch.root + h->pads[i].pitch + h->pitchSemis() + 120) % 12;
		char nm[16];
		hh::chordName(ch, nm, sizeof(nm));
		return nm;
	}
	bool midiIn(int& drv, int& dev, int& ch) override {
		if (h->midiIn.getDeviceId() < 0)
			return false;
		drv = h->midiIn.getDriverId(), dev = h->midiIn.getDeviceId(), ch = h->midiIn.getChannel();
		return true;
	}
	void newTrack(int t) override { h->reqNew.fetch_or(1 << t); }
	int solo() override { return h->solo.load(); }
	void setSolo(int t) override { h->solo = t; }
	std::string saveToPad() override { return songSaveToPad(h); }
	std::vector<uint8_t> midiFile(const Pattern& P, int only) override {
		fromGrid(P, last);
		hh::Render r;
		hh::render(last, h->knobs, r);
		return hhx::midiFile(r, h->params[GenraChop::BPM_PARAM].getValue(), h->params[GenraChop::SWING_PARAM].getValue() / 100.f,
		                     h->pads, (int) h->params[GenraChop::PITCH_PARAM].getValue(), last, only, h->barsNow());
	}
};

Host* attach(Module* grid, int64_t linkedId, std::unique_ptr<Host>& keep) {
	GenraChop* hh = nullptr;
	if (linkedId >= 0)
		hh = dynamic_cast<GenraChop*>(APP->engine->getModule(linkedId));
	if (!hh) {
		Module* side[2] = {grid->leftExpander.module, grid->rightExpander.module};
		for (Module* x : side)
			if (x && x->model == modelGenraChop) {
				hh = static_cast<GenraChop*>(x);
				break;
			}
	}
	if (!hh) {
		keep.reset();
		return nullptr;
	}
	if (!keep || keep->module() != hh)
		keep.reset(new ChopHost(hh));
	return keep.get();
}

void appendConnectMenu(ui::Menu* sub, int64_t* linkedId) {
	int n = 0;
	for (int64_t id : APP->engine->getModuleIds()) {
		Module* x = APP->engine->getModule(id);
		if (!x || x->model != modelGenraChop)
			continue;
		n++;
		GenraChop* h = static_cast<GenraChop*>(x);
		std::string nm = string::f("GENRA CHOP #%d (%s)", n, h->style().name);
		sub->addChild(createCheckMenuItem(nm, "", [=]() { return *linkedId == id; }, [=]() { *linkedId = id; }));
	}
	if (!n)
		sub->addChild(createMenuLabel("No GENRA CHOP in the patch"));
}

std::string midiFolder() { return hhx::midiFolder(); }
void pickMidiFolder() { hhx::pickMidiFolder(); }
std::string saveMidi(const std::string& name, const std::vector<uint8_t>& f) {
	std::string dir = hhx::midiFolder();
	try {
		system::createDirectories(dir);
		std::string file = hhx::freeName(dir, "Chop " + name, ".mid");
		system::writeFile(system::join(dir, file), f);
		return "Saved " + file;
	}
	catch (Exception& e) {
		return e.what();
	}
}

} // namespace gx
