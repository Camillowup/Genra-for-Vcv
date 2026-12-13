// SPDX-License-Identifier: GPL-3.0-only
// GRID (Umbau 2026): the grid editor of GENRA CHOP and GENRA TECHNO, one code (Grid.cpp, base: GENRA CHOP GRID).
//
// The grid edits its own pattern (gx::Pattern) on the UI thread. Each package says what its tracks are (pack():
// names, colours, kind of each track, drum order) and talks to its main module through a Host (GridHost.cpp in the
// package): pull() copies the main module's pattern into the grid's form, push() hands an edited one back, the rest
// is what the grid shows (position, chords, scale, key, style) and what its buttons ask for (NEW TRACK, SOLO, SAVE
// TO PAD, MIDI export).
//   GENRA CHOP:   DRUMS, BASS (mono), MELODY (mono), PADS (poly), CHOP (the chops: a raster of pads)
//   GENRA TECHNO: DRUMS, BASS (mono), STAB (poly), LEAD (mono), ATMO (poly)
#pragma once
#include "../core/Family.hpp"
#include <cctype>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace gx {

static const int STEPS = 16, BARS = 4, LEN = STEPS * BARS, DRUMS = 8, PAD_VOICES = 4, SLOTS = 64, NUM_TRACKS = 5;
enum { T_DRUMS = 0 };
/** What a track is: drum raster, one note per step, chords (up to 4 notes per step), or a raster of chops. */
enum Kind { K_DRUM, K_MONO, K_POLY, K_SLOT };
extern const char* const NOTE_NAMES[12];

struct Hit {
	float vel = 0.f;     // 0: no hit
	float prio = 0.f;    // the main module's density shows it when prio <= DENS (GENRA CHOP)
	float off = 0.f;     // timing, in steps (-0.45 .. 0.45)
	uint8_t ratchet = 1; // hits in the step
	float chance = 1.f;
	uint8_t cond = 0;
};
struct Note {
	int8_t pitch = -1; // -1: none
	float len = 1.f, vel = 0.8f, prio = 0.f, off = 0.f;
	bool acc = false, slide = false;
	float chance = 1.f;
	uint8_t cond = 0;
	uint8_t ratchet = 1;
};
struct PadEv {
	int8_t pitch[PAD_VOICES] = {-1, -1, -1, -1};
	float len = 4.f, vel = 0.7f, prio = 0.f, off = 0.f;
	float mod = 0.f;
	float chance = 1.f;
	uint8_t cond = 0;
	uint8_t ratchet = 1;
};
struct ChopEv {
	int8_t pad = -1;
	float len = 1.f, vel = 0.9f, off = 0.f;
	int8_t pitch = 0;
	bool rev = false;
	uint8_t ratchet = 1;
	float prio = 0.f, chance = 1.f;
	uint8_t cond = 0;
};
struct Pattern {
	Hit drum[DRUMS][LEN];
	Note note[NUM_TRACKS][LEN];  // K_MONO tracks
	PadEv poly[NUM_TRACKS][LEN]; // K_POLY tracks
	ChopEv chop[LEN];            // the K_SLOT track
	uint8_t lenTrack[NUM_TRACKS] = {0, 0, 0, 0, 0}; // own length in steps (0: 64)
	uint8_t lenDrum[DRUMS] = {0, 0, 0, 0, 0, 0, 0, 0};
	float swTrack[NUM_TRACKS] = {0, 0, 0, 0, 0}; // own swing 0.5..0.75 (0: the main module's)
	float swDrum[DRUMS] = {0, 0, 0, 0, 0, 0, 0, 0};
	bool edited[NUM_TRACKS] = {false, false, false, false, false}; // fixed notes (the lock): NEW TRACK leaves them
	bool chordFollow = true;
};

/** What a package's grid is. */
struct Pack {
	const char* track[NUM_TRACKS];
	NVGcolor col[NUM_TRACKS];
	Kind kind[NUM_TRACKS];
	const char* const* keys[NUM_TRACKS]; // words in a MIDI file's track name that mean this track (nullptr-ended)
	const char* drum[DRUMS];
	int gmDrum[DRUMS];
	int drumAt[DRUMS]; // the drum voice in each row, top first
	float pitchBase[NUM_TRACKS];
	bool noteRatchet;  // ratchets on the note tracks too (GENRA TECHNO)
	bool density;      // the main module shows the notes up to DENS (GENRA CHOP); the first edit bakes them
	bool ownSwing;     // own swing per track and drum voice (GENRA CHOP)
	const char* panel; // res/…svg
};
const Pack& pack();

/** The main module as the grid sees it (made by attach(); UI thread unless noted). */
struct Host {
	virtual ~Host() {}
	virtual Module* module() = 0;
	/** The main module's pattern, if it changed since `ver` (then ver is set): false if not. */
	virtual bool pull(Pattern& P, uint32_t& ver, bool force) = 0;
	/** An edited pattern back to the main module. */
	virtual void push(const Pattern& P) = 0;
	/** The playing step (0..64, fractional), -1 if stopped. */
	virtual float pos() = 0;
	virtual float dens(int t) = 0;
	virtual float swing() = 0; // 0.5..0.75
	virtual bool inScale(int midi) = 0;
	virtual int snapToScale(int midi) = 0;
	/** The chord at a step: its tones (pitch classes or notes) into out (up to 5), and its name. */
	virtual int chordTones(const Pattern& P, int s, int* out) = 0;
	virtual std::string chordName(const Pattern& P, int s) = 0;
	virtual std::string keyName() = 0;
	virtual std::string styleName() = 0;
	/** K_SLOT: how many rows (chops) and a row's label (what is in the chop). */
	virtual int slots() { return 16; }
	virtual std::string slotLabel(int i) { return ""; }
	/** The MIDI input the main module plays with (REC without one of its own); false: none. */
	virtual bool midiIn(int& drv, int& dev, int& ch) = 0;
	/** NEW TRACK / GEN TRACK: a new track from the generator. */
	virtual void newTrack(int t) = 0;
	virtual int solo() = 0;
	virtual void setSolo(int t) = 0;
	/** SAVE TO PAD: the pattern onto the next free pad of the SONG page (what happened, for the display). */
	virtual std::string saveToPad() = 0;
	/** A MIDI file of the pattern (all tracks, or only one). */
	virtual std::vector<uint8_t> midiFile(const Pattern& P, int only) = 0;
	/** The page SONG's pattern pad i (0..15) of the bank shown: -2 empty, -1 an original, 0..5 its part (INTRO VERSE
	 *  HOOK BRIDGE BREAK OUTRO); -3 unknown (no song page). MAP-X's Minis colour the pads by it (13 Dec 2026). */
	virtual int padPart(int i) { return -3; }
	/** BARS of the main module (1, 2 or 4; 2 plays bar 1 and bar 4). MAP-X's Launchpad Minis (10 Dec 2026). */
	virtual int bars() { return 4; }
	/** The key's root as a pitch class (0 = C), from keyName() ("F#m", "Eb"). */
	virtual int keyRoot() {
		std::string k = keyName();
		if (k.empty())
			return 0;
		static const int PC[7] = {9, 11, 0, 2, 4, 5, 7}; // A B C D E F G
		char c = (char) std::toupper((unsigned char) k[0]);
		if (c < 'A' || c > 'G')
			return 0;
		int r = PC[c - 'A'];
		if (k.size() > 1 && k[1] == '#')
			r++;
		if (k.size() > 1 && k[1] == 'b')
			r--;
		return (r + 12) % 12;
	}
};

// MAP-X's Launchpad Minis (10 Dec 2026): a step sequencer of 16 steps × 8 rows that edits the pattern (Grid.cpp).
/** What a step shows for a row (pitch / chop): 0 nothing, 1 a note starts here, 2 a note goes on here. */
int padLook(const Pattern& P, int t, int s, int row);
/** A pad: len 0 switches the note at s (or the one that sounds there) off, else puts one (1/16); len >= 1 puts a note
 *  of len steps at s (a long one: hold a pad, then a pad further right). Bakes the track first, pushes to the host. */
void padEdit(Host* h, Pattern& P, int t, int s, int row, int len);
/** All notes of track t gone (baked first), pushed to the host. */
void padClear(Host* h, Pattern& P, int t);
/** The main module the grid works with: the chosen one (linkedId), else one right next to it. keep holds it. */
Host* attach(Module* grid, int64_t linkedId, std::unique_ptr<Host>& keep);
/** "Connect to…": the main modules in the patch. */
void appendConnectMenu(ui::Menu* sub, int64_t* linkedId);
/** The package's MIDI folder; pick another (menu); a MIDI file into it as <date>_<name>.mid ("Saved …" or the error). */
std::string midiFolder();
void pickMidiFolder();
std::string saveMidi(const std::string& name, const std::vector<uint8_t>& data);

} // namespace gx
