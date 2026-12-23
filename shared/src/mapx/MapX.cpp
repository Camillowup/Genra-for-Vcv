// SPDX-License-Identifier: GPL-3.0-only
// GENRA MAP-X: a MIDI mapper. Four places for any MIDI controller; it understands notes, CCs, program changes and SysEx
// (VCV's MIDI-MAP only CCs), so the buttons and pads of a controller can press GENRA's buttons.
//
//  - The places (5 Dec 2026, approved sketch Project-2501 entwuerfe/mapx/mapx_4_plaetze.png): each has DEVICE (the MIDI
//    input), MAP (AUTO: from the device's name; FREE; or one of the ready-made maps) and LIGHT (states sent back to the
//    controller's pads). Ready-made maps for GENRA CHOP and GENRA TECHNO (found in the rack by themselves):
//      Akai MIDImix (factory settings): the tracks' knobs and faders, the buttons.
//      Novation Launchpad X: Custom 1 on channel 6 (the tracks; channel 1 until 9 Dec 2026), Custom 2 on channel 2
//      (SONG; SCHLEIFE's keys left with SCHLEIFE on 14 Dec 2026), Custom 3 on channel 1 (notes 11-88: GENRA CHOP BREAK's PERFORM grid, fixed colours,
//      green = active), Custom 4 on channel 4 ("Genra Steps": a step grid of SCHLAG DRAW's 8 drum rows, the
//      half of the bar that plays). Its messages carry the page (Src.num = page*128 + n; page 0 = Custom 1 = channel 6).
//      Akai MPK mini MK3: the 8 knobs (CC 70-77) are SCHLAG's RANDOM of its 8 tracks (its pads play SCHLAG directly).
//      Akai APC mini mk2: the 8x8 pads are Custom 1 of the Launchpad (the same pads, the same colours); faders and the
//      buttons below and right are free for LEARN.
//    The Akai MPD218 is no longer one of them (5 Dec 2026); it can still be learned on a FREE place.
//  - Own mappings: LEARN, move a control, click a parameter of any module (or the other way round). An own mapping always
//    wins over the ready-made map; CLEAR on a control of the ready-made map switches it off (OFF), CLEAR again brings it
//    back. UNDO takes back the last change of the own mappings. SAVE / LOAD keeps them in a file (any patch).
//  - The way a button acts (the lamps): ONCE (a short press of the parameter), ON/OFF (each press toggles), HOLD (on
//    while held), STEP (each press the next value). Knobs and faders (CCs) set the value directly (no lamp lit); a lamp
//    turns a CC into a button (on above the middle). A click on the lit lamp goes back to direct.
//  - SYNC: every place's device closed and opened again (as unplugging and plugging in).
//  - LINK (Ableton Link, LinkGlue.cpp): the main module's tempo with Live and other Link apps; START / STOP shared;
//    BAR: the quantum.
//  - Right-click > Show map: a window with each place's controller as a picture and what each control does.
//
// Threads: the audio thread reads the MIDI and sets the parameters through Rack's ParamHandles (as VCV MIDI-MAP); the
// table it works from is built on the UI thread (the widget's step) and swapped in whole (two buffers).
#include "../core/Family.hpp"
#include "../ui/GenraUI.hpp"
#include "../Follow.hpp"
#include "../jiant/JiantUI.hpp"
#include "MapXLayout.hpp"
#include "LinkGlue.hpp"
#include "../schlag/SchlagLink.hpp"
#include "../schlag/SchlagDraw.hpp"
#include "../gridx/GridX.hpp"
#include "../core/MidiCycle.hpp"
#include "../core/KisteGrid.hpp"
#include "../core/MiniPages.hpp"
#include "../core/BreakGrid.hpp"
#include "../core/PushBus.hpp"
#include "../core/TheoryBoard.hpp"
#include <osdialog.h>
#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstring>
#include <vector>

namespace L = mapxl;

namespace mapx {

#if GENRA_LOOK == 1
using MapXLight = jiant::AccentLight<0xc8, 0x31, 0x2b>;
#else
using MapXLight = jiant::AccentLight<0xff, 0x4a, 0x4a>;
#endif
static const NVGcolor& ACC = palette::HIGHLIGHT; // MAP-X is red in both packages (Umbau 2026)
static const int NDEV = 5;    // the places (5 Dec 2026: four; 10 Dec 2026: five, for two Launchpad Minis)
static const int MAXH = 160;  // parameter handles (targets; 160 since GENRA CHOP 2.10.0: MIDImix + Launchpad need more than 112)
static const int MAXA = 240;  // active mappings

enum Kind : int8_t { K_NONE, K_NOTE, K_CC, K_PC, K_SYSEX };
enum Mode : int8_t { M_ONCE, M_TOGGLE, M_HOLD, M_STEP, M_DIRECT };
static const char* const MODE_NAME[5] = {"ONCE", "ON/OFF", "HOLD", "STEP", ""};
enum DevType { D_MIX, D_MPD, D_OTHER, D_LPX, D_MPK, D_APC, D_LPM, D_THB }; // (D_LPX appended: 2.3.0; D_MPK, D_APC: 5 Dec 2026; D_LPM: Launchpad Mini mk3, 10 Dec 2026; D_THB: TheoryBoard with TBOSS + GENRA mode, 23 Dec 2026)
// MAP of a place: AUTO (by the device's name), FREE, or a ready-made map (only ever append: saved in patches)
enum Profile { PF_AUTO, PF_FREE, PF_MIX, PF_LPX, PF_MPK, PF_APC, PF_LPM, PF_THB, NUM_PROFILES }; // (only ever append: saved)
static const char* const PROFILE_NAME[NUM_PROFILES] = {"AUTO", "FREE", "MIDI MIX", "LAUNCHPAD X", "MPK MINI", "APC MINI", "LP MINI", "THEORYBOARD"};
static const int PROFILE_TYPE[NUM_PROFILES] = {D_OTHER, D_OTHER, D_MIX, D_LPX, D_MPK, D_APC, D_LPM, D_THB};
static const char* const TYPE_NAME[8] = {"MIDI MIX", "MPD 218", "FREE", "LAUNCHPAD X", "MPK MINI", "APC MINI", "LP MINI", "THEORYBOARD"};
static const char* const TYPE_SHORT[8] = {"MIX", "MPD", "", "LPX", "MPK", "APC", "LPM", "THB"};
static const int STEP_CH = 3; // Launchpad X Custom 4 ("Genra Steps", channel 4): the step grid of SCHLAG DRAW
// 9 Dec 2026 (sketch Project-2501 entwuerfe/launchpad/launchpad-break-custom3.png): GENRA CHOP BREAK's PERFORM grid on
// the Launchpad X's Custom 3 and on the APC mini mk2's page 2 (its top scene button switches). Custom 3: pads on channel 1,
// notes 11-88 as in Programmer mode (row*10 + column, from the bottom left), fixed colours of their own (sketch
// entwuerfe/launchpad/launchpad-break-custom3-wegA2.png), green "on colour" = active. Only Novation's lighting page
// (global channel) shows the colours sent, but it pulls the Launchpad back to itself with every light: 10 Dec 2026.
static const int BREAK_CH = 0;
// Custom 1 (page 0) is on channel 6 since 9 Dec 2026, so channel 1 is BREAK's alone
static const int CUSTOM1_CH = 5;
static int lpxPageOf(int ch) { return ch == CUSTOM1_CH ? 0 : ch; }
static int lpxChOf(int page) { return page == 0 ? CUSTOM1_CH : page; }
/** Launchpad note 11..88 (Programmer layout) to the grid cell 0..63 (row*8 + column from the bottom left), else -1. */
static int lpxCell(int note) {
	int r = note / 10, c = note % 10;
	return r >= 1 && r <= 8 && c >= 1 && c <= 8 ? (r - 1) * 8 + (c - 1) : -1;
}
static const int APC_PAGE_NOTE = 112;
// 2.27.0: the second scene button: page 3, SCHLAG DRAW's steps (as on the Launchpad's Custom 4); again = page 1
static const int APC_PAGE3_NOTE = 113;
enum Preset { P_OFF, P_BOTH, P_MIX, P_MPD, P_MIXLPX, P_LPX, NUM_PRESETS }; // (only ever append: saved in patches)
static const char* const PRESET_NAME[NUM_PRESETS] = {"OFF", "MIDI MIX+MPD 218", "MIDI MIX", "MPD 218",
                                                     "MIDI MIX+LAUNCHPAD X", "LAUNCHPAD X"};

/** A control of a controller: which input, what kind of message, its number (SysEx: a hash of the bytes). */
struct Src {
	int8_t dev = -1;
	int8_t kind = K_NONE;
	int32_t num = 0;
	bool same(const Src& o) const { return dev == o.dev && kind == o.kind && num == o.num; }
	bool valid() const { return dev >= 0 && kind != K_NONE; }
};

/** An own mapping (saved with the patch). off: switches a control of the ready-made map off. */
struct UserMap {
	Src src;
	int64_t moduleId = -1;
	int paramId = -1;
	int8_t mode = M_DIRECT;
	int8_t dir = 1;
	bool off = false;
};

/** What the audio thread works from. */
struct Active {
	Src src;
	int slot = -1;
	int8_t mode = M_DIRECT;
	int8_t dir = 1;
};

// ---------------------------------------------------------------- the ready-made map: GENRA's parameters
// GENRA's parameter ids (src/genra/GenraModule.hpp in Genra-for-Vcv; they never change, new ones are appended)
enum GenraParam {
	G_GENRE = 0, G_KEY = 1, G_SCALE = 2, G_BPM = 3, G_SWING = 4, G_COMPLEX = 5, G_COLOR = 6, G_MUTATE = 7, G_LENGTH = 8,
	G_NEW = 9, G_RUN = 10, G_CHORDLOCK = 11, G_DENS = 12, G_FILL = 16, G_GHOST = 17, G_MOVE = 18, G_RANGE = 19,
	G_VOICING = 20, G_OCT = 21, G_MUTE = 24, G_LOCK = 28, G_VARIANT = 32, G_CHORDNEW = 33, G_TNEW = 34, G_FILLPAD = 38,
	G_STOP = 39, G_TAP = 40, G_MAKESONG = 41,
	G_TGENRE = 42, // (2.41.2: the genre fields of the four tracks for MIDI-MAP, after GENRA's own parameters)
	G_FREE = -1
};

struct PEntry {
	int8_t dev;  // D_MIX, D_MPD or D_LPX
	int8_t kind;
	int16_t num;   // D_LPX: channel * 128 + note / CC
	int16_t param; // G_FREE: listed, not mapped
	int8_t mode;
	int8_t dir;
	const char* name; // what it does (the display)
	int8_t target;    // T_GENRA (0, the default), T_LOOP (SCHLEIFE), T_ABLAUF (GENRA TECHNO ABLAUF), T_SCHLAG
};
enum Target { T_GENRA, T_LOOP, T_FOLLOW, T_ABLAUF, T_SCHLAG, T_FX }; // (T_FX: the package's FX, its DJ pads; 6 Dec 2026) // T_GENRA: the main module (GENRA CHOP or TECHNO); T_FOLLOW:
                                                     // param = a TECHNO track, the preset of the instrument following it
// SCHLAG's parameter ids (shared/src/schlag/Schlag.cpp: ParamId): SAMPLE x8, then RANDOM x8
static const int SCHLAG_RAND = 8;
static const int FX_DJ = 13; // FX (shared/src/fxx/Fx.cpp): BTN_PARAM 11 + 2 (FX ON 1, 2), then DJ 1-8

// SCHLEIFE's parameter ids (src/schleife/Schleife.cpp in GENRA Test; new ones are appended there)
enum LoopParam { S_REC = 8, S_UNDO = 12, S_CLEAR = 16, S_CLRALL = 21 };

// Akai MIDImix, factory settings: knobs (top, middle, bottom) and faders CC, MUTE / REC ARM / SOLO+MUTE / BANK notes
static const int MIX_KNOB[8] = {16, 20, 24, 28, 46, 50, 54, 58}; // + 0, 1, 2 the knobs, + 3 the fader
static const int MPD_KNOB[6] = {3, 9, 12, 13, 14, 15};

static void addLaunchpad(std::vector<PEntry>& t);
static void addLaunchpadChop(std::vector<PEntry>& t);
static void addMpk(std::vector<PEntry>& t);
static void addApc(std::vector<PEntry>& t, bool chop);
/** Akai APC mini mk2: the 8x8 pads are notes 0-63 from the bottom left, 8 per row (channel 1). */
static int16_t apc(int row, int col) { return (int16_t) (8 * row + col); }

static std::vector<PEntry> presetTable() {
	std::vector<PEntry> t;
	static const char* TR[4] = {"DR", "BS", "ML", "PD"};
	// channels 1-4: the four tracks
	for (int i = 0; i < 4; i++) {
		static const int ROW2[4] = {G_FILL, G_MOVE, G_RANGE, G_VOICING};
		static const char* ROW2N[4] = {"FILL", "MOVE", "RANGE", "VOICING"};
		t.push_back({D_MIX, K_CC, (int16_t) MIX_KNOB[i], (int16_t) (G_TGENRE + i), M_DIRECT, 1, nullptr, T_GENRA});
		t.back().name = strdup(string::f("%s GENRE", TR[i]).c_str());
		t.push_back({D_MIX, K_CC, (int16_t) (MIX_KNOB[i] + 1), (int16_t) ROW2[i], M_DIRECT, 1, ROW2N[i], T_GENRA});
		t.push_back({D_MIX, K_CC, (int16_t) (MIX_KNOB[i] + 2), (int16_t) (i == 0 ? G_GHOST : G_OCT + i - 1), M_DIRECT, 1, nullptr, T_GENRA});
		t.back().name = i == 0 ? "GHOST" : strdup(string::f("%s OCT", TR[i]).c_str());
		t.push_back({D_MIX, K_CC, (int16_t) (MIX_KNOB[i] + 3), (int16_t) (G_DENS + i), M_DIRECT, 1, nullptr, T_GENRA});
		t.back().name = strdup(string::f("%s DENS", TR[i]).c_str());
		t.push_back({D_MIX, K_NOTE, (int16_t) (1 + 3 * i), (int16_t) (G_MUTE + i), M_TOGGLE, 1, nullptr, T_GENRA});
		t.back().name = strdup(string::f("%s MUTE", TR[i]).c_str());
		t.push_back({D_MIX, K_NOTE, (int16_t) (3 + 3 * i), (int16_t) (G_TNEW + i), M_ONCE, 1, nullptr, T_GENRA});
		t.back().name = strdup(string::f("%s NEW", TR[i]).c_str());
		t.push_back({D_MIX, K_NOTE, (int16_t) (2 + 3 * i), (int16_t) (G_LOCK + i), M_TOGGLE, 1, nullptr, T_GENRA});
		t.back().name = strdup(string::f("%s LOCK", TR[i]).c_str());
	}
	// channels 5-8: global
	static const int16_t KN[4][3] = {{G_GENRE, G_KEY, G_SCALE}, {G_VARIANT, G_LENGTH, G_FREE}, {G_BPM, G_FREE, G_FREE},
	                                 {G_FREE, G_FREE, G_FREE}};
	static const char* KNN[4][3] = {{"GENRE", "KEY", "SCALE"}, {"VARIANT", "LENGTH", nullptr}, {"BPM", nullptr, nullptr},
	                                {nullptr, nullptr, nullptr}};
	static const int16_t FD[4] = {G_COMPLEX, G_COLOR, G_MUTATE, G_SWING};
	static const char* FDN[4] = {"COMPLEX", "COLOR", "MUTATE", "SWING"};
	static const int16_t MU[4] = {G_NEW, G_CHORDNEW, G_CHORDLOCK, G_MAKESONG};
	static const int8_t MUM[4] = {M_ONCE, M_ONCE, M_TOGGLE, M_ONCE};
	static const char* MUN[4] = {"NEW ALL", "HARM NEW", "HARM LOCK", "MAKE SONG"};
	static const int16_t RE[4] = {G_RUN, G_STOP, G_FILLPAD, G_TAP};
	static const int8_t REM[4] = {M_ONCE, M_ONCE, M_HOLD, M_ONCE};
	static const char* REN[4] = {"RUN", "STOP", "FILL", "TAP"};
	for (int i = 0; i < 4; i++) {
		int c = 4 + i;
		for (int k = 0; k < 3; k++)
			t.push_back({D_MIX, K_CC, (int16_t) (MIX_KNOB[c] + k), KN[i][k], M_DIRECT, 1, KNN[i][k], T_GENRA});
		t.push_back({D_MIX, K_CC, (int16_t) (MIX_KNOB[c] + 3), FD[i], M_DIRECT, 1, FDN[i], T_GENRA});
		t.push_back({D_MIX, K_NOTE, (int16_t) (1 + 3 * c), MU[i], MUM[i], 1, MUN[i], T_GENRA});
		t.push_back({D_MIX, K_NOTE, (int16_t) (3 + 3 * c), RE[i], REM[i], 1, REN[i], T_GENRA});
		t.push_back({D_MIX, K_NOTE, (int16_t) (2 + 3 * c), G_FREE, M_ONCE, 1, nullptr, T_GENRA});
	}
	t.push_back({D_MIX, K_CC, 62, G_FREE, M_DIRECT, 1, nullptr, T_GENRA});        // master fader
	t.push_back({D_MIX, K_NOTE, 25, G_GENRE, M_STEP, -1, "GENRE <", T_GENRA});    // BANK LEFT
	t.push_back({D_MIX, K_NOTE, 26, G_GENRE, M_STEP, 1, "GENRE >", T_GENRA});     // BANK RIGHT

	// Akai MPD218, preset 1: pads bank A notes 36-51 from the bottom left, knobs CC 3, 9, 12-15
	static const int16_t PAD[16] = {G_RUN, G_STOP, G_FILLPAD, G_TAP, G_TNEW, G_TNEW + 1, G_TNEW + 2, G_TNEW + 3,
	                                G_MUTE, G_MUTE + 1, G_MUTE + 2, G_MUTE + 3, G_NEW, G_CHORDNEW, G_CHORDLOCK, G_MAKESONG};
	static const int8_t PADM[16] = {M_ONCE, M_ONCE, M_HOLD, M_ONCE, M_ONCE, M_ONCE, M_ONCE, M_ONCE,
	                                M_TOGGLE, M_TOGGLE, M_TOGGLE, M_TOGGLE, M_ONCE, M_ONCE, M_TOGGLE, M_ONCE};
	static const char* PADN[16] = {"RUN", "STOP", "FILL", "TAP", "DR NEW", "BS NEW", "ML NEW", "PD NEW",
	                               "DR MUTE", "BS MUTE", "ML MUTE", "PD MUTE", "NEW ALL", "HARM NEW", "HARM LOCK", "MAKE SONG"};
	for (int i = 0; i < 16; i++)
		t.push_back({D_MPD, K_NOTE, (int16_t) (36 + i), PAD[i], PADM[i], 1, PADN[i], T_GENRA});
	static const int16_t MK[6] = {G_GENRE, G_VARIANT, G_COMPLEX, G_COLOR, G_MUTATE, G_SWING};
	static const char* MKN[6] = {"GENRE", "VARIANT", "COMPLEX", "COLOR", "MUTATE", "SWING"};
	for (int i = 0; i < 6; i++)
		t.push_back({D_MPD, K_CC, (int16_t) MPD_KNOB[i], MK[i], M_DIRECT, 1, MKN[i], T_GENRA});

	return t;
}

static const std::vector<PEntry>& PRESET() {
	static std::vector<PEntry> t = presetTable();
	return t;
}

// ---------------------------------------------------------------- the ready-made map for GENRA TECHNO (2.2.0)
// GENRA TECHNO's parameter ids (src/TechnoModule.hpp in Technogen; new ones are appended there). Its tracks: 0 drums,
// 1 bass, 2 stab, 3 lead, 4 atmo. Its buttons are read where they are drawn (60 times a second), so MAP-X holds them as
// long as the pad is held (M_HOLD) instead of a short press.
enum TechnoParam {
	X_BPM = 0, X_SWING = 1, X_ENERGY = 2, X_EVOLVE = 3, X_LENGTH = 4, X_DENS = 5, X_FLAV = 10, X_LEN = 15, X_BTN = 20,
	X_FLD = 49, X_MODETGL = 59
};
enum TechnoBtn {
	XB_PLAY = 0, XB_STOP, XB_BUILD, XB_DROP, XB_BREAK, XB_FILL, XB_NEWALL, XB_MUTATE, XB_LOCKALL, XB_UNDO, XB_NEW,
	XB_LOCK = XB_NEW + 5, XB_MUTE = XB_LOCK + 5, XB_PREV = XB_MUTE + 5, XB_NEXT, XB_PATTERN, XB_LIVE
};
enum TechnoField { XF_STYLE = 0, XF_KEY, XF_SCALE, XF_FEEL, XF_BUILD, XF_TYPE };
// the MIDImix channels 1-5 and the pad columns: drums, bass, lead, atmo, stab (stab last)
static const int X_ORDER[5] = {0, 1, 3, 4, 2};
static const char* const X_TR[5] = {"DR", "BS", "ST", "LD", "AT"};
// GENRA TECHNO track -> the track an instrument follows (follow::Track), as GenraTechno::rollPresets
static const int X_TO_FOLLOW[5] = {follow::T_DRUMS, follow::T_BASS, follow::T_STAB, follow::T_MEL, follow::T_PAD};

static const char* xname(const char* what, int track) {
	return strdup(string::f("%s %s", X_TR[track], what).c_str());
}

static std::vector<PEntry> technoTable() {
	std::vector<PEntry> t;
	static const char* FLAVN[5] = {"GROOVE", "ACID", "DUB", "LOOP", "MOVE"};
	// MIDImix channels 1-5: the tracks. Knobs TYPE, the track's own knob, PRESET (of the instrument that follows);
	// fader DENSITY; MUTE, REC ARM = NEW, SOLO+MUTE = LOCK
	for (int c = 0; c < 5; c++) {
		int k = X_ORDER[c];
		t.push_back({D_MIX, K_CC, (int16_t) MIX_KNOB[c], (int16_t) (X_FLD + XF_TYPE + k), M_DIRECT, 1, xname("TYPE", k), T_GENRA});
		t.push_back({D_MIX, K_CC, (int16_t) (MIX_KNOB[c] + 1), (int16_t) (X_FLAV + k), M_DIRECT, 1, xname(FLAVN[k], k), T_GENRA});
		t.push_back({D_MIX, K_CC, (int16_t) (MIX_KNOB[c] + 2), (int16_t) k, M_DIRECT, 1, xname("PRESET", k), T_FOLLOW});
		t.push_back({D_MIX, K_CC, (int16_t) (MIX_KNOB[c] + 3), (int16_t) (X_DENS + k), M_DIRECT, 1, xname("DENS", k), T_GENRA});
		t.push_back({D_MIX, K_NOTE, (int16_t) (1 + 3 * c), (int16_t) (X_BTN + XB_MUTE + k), M_HOLD, 1, xname("MUTE", k), T_GENRA});
		t.push_back({D_MIX, K_NOTE, (int16_t) (3 + 3 * c), (int16_t) (X_BTN + XB_NEW + k), M_HOLD, 1, xname("NEW", k), T_GENRA});
		t.push_back({D_MIX, K_NOTE, (int16_t) (2 + 3 * c), (int16_t) (X_BTN + XB_LOCK + k), M_HOLD, 1, xname("LOCK", k), T_GENRA});
	}
	// channels 6-8: only what is not on the MPD218 (the rest is free for LEARN)
	static const int16_t KN[3][3] = {{X_FLD + XF_KEY, X_FLD + XF_SCALE, G_FREE}, {X_FLD + XF_BUILD, X_LENGTH, G_FREE},
	                                 {G_FREE, G_FREE, G_FREE}};
	static const char* KNN[3][3] = {{"KEY", "SCALE", nullptr}, {"BUILD", "LENGTH", nullptr}, {nullptr, nullptr, nullptr}};
	static const int16_t MU[3] = {X_BTN + XB_NEWALL, X_BTN + XB_MUTATE, X_BTN + XB_LOCKALL};
	static const char* MUN[3] = {"NEW ALL", "MUTATE", "LOCK ALL"};
	static const int16_t RE[3] = {X_BTN + XB_PLAY, X_BTN + XB_STOP, X_BTN + XB_UNDO};
	static const char* REN[3] = {"PLAY", "STOP", "UNDO"};
	for (int i = 0; i < 3; i++) {
		int c = 5 + i;
		for (int k = 0; k < 3; k++)
			t.push_back({D_MIX, K_CC, (int16_t) (MIX_KNOB[c] + k), KN[i][k], M_DIRECT, 1, KNN[i][k], T_GENRA});
		t.push_back({D_MIX, K_CC, (int16_t) (MIX_KNOB[c] + 3), G_FREE, M_DIRECT, 1, nullptr, T_GENRA});
		t.push_back({D_MIX, K_NOTE, (int16_t) (1 + 3 * c), MU[i], M_HOLD, 1, MUN[i], T_GENRA});
		t.push_back({D_MIX, K_NOTE, (int16_t) (3 + 3 * c), RE[i], M_HOLD, 1, REN[i], T_GENRA});
		t.push_back({D_MIX, K_NOTE, (int16_t) (2 + 3 * c), G_FREE, M_HOLD, 1, nullptr, T_GENRA});
	}
	t.push_back({D_MIX, K_CC, 62, G_FREE, M_DIRECT, 1, nullptr, T_GENRA});                       // master fader
	t.push_back({D_MIX, K_NOTE, 25, X_BTN + XB_PREV, M_HOLD, 1, "PREV", T_GENRA});               // BANK LEFT
	t.push_back({D_MIX, K_NOTE, 26, X_BTN + XB_NEXT, M_HOLD, 1, "NEXT", T_GENRA});               // BANK RIGHT

	// MPD218 bank A (notes 36-51, from the bottom left): PLAY STOP UNDO MUTATE · NEW of four tracks · MUTE of the same ·
	// NEW ALL, PATTERN/LIVE, free, MUTE STAB
	static const int16_t A[4] = {X_BTN + XB_PLAY, X_BTN + XB_STOP, X_BTN + XB_UNDO, X_BTN + XB_MUTATE};
	static const char* AN[4] = {"PLAY", "STOP", "UNDO", "MUTATE"};
	for (int i = 0; i < 4; i++)
		t.push_back({D_MPD, K_NOTE, (int16_t) (36 + i), A[i], M_HOLD, 1, AN[i], T_GENRA});
	for (int c = 0; c < 4; c++) {
		int k = X_ORDER[c];
		t.push_back({D_MPD, K_NOTE, (int16_t) (40 + c), (int16_t) (X_BTN + XB_NEW + k), M_HOLD, 1, xname("NEW", k), T_GENRA});
		t.push_back({D_MPD, K_NOTE, (int16_t) (44 + c), (int16_t) (X_BTN + XB_MUTE + k), M_HOLD, 1, xname("MUTE", k), T_GENRA});
	}
	t.push_back({D_MPD, K_NOTE, 48, X_BTN + XB_NEWALL, M_HOLD, 1, "NEW ALL", T_GENRA});
	t.push_back({D_MPD, K_NOTE, 49, X_MODETGL, M_HOLD, 1, "PATTERN/LIVE", T_GENRA});
	t.push_back({D_MPD, K_NOTE, 50, G_FREE, M_HOLD, 1, nullptr, T_GENRA});
	t.push_back({D_MPD, K_NOTE, 51, X_BTN + XB_MUTE + 2, M_HOLD, 1, xname("MUTE", 2), T_GENRA});
	// the six knobs
	static const int16_t MK[6] = {X_FLD + XF_STYLE, X_ENERGY, X_EVOLVE, X_SWING, X_FLD + XF_FEEL, X_BPM};
	static const char* MKN[6] = {"STYLE", "ENERGY", "EVOLVE", "SWING", "FEEL", "BPM"};
	for (int i = 0; i < 6; i++)
		t.push_back({D_MPD, K_CC, (int16_t) MPD_KNOB[i], MK[i], M_DIRECT, 1, MKN[i], T_GENRA});

	// bank B: free (SCHLEIFE's keys went with SCHLEIFE to GENRA Extras, 14 Dec 2026)

	// bank C (notes 68-83): BUILD DROP BREAK FILL (held: they stay) · LOCK of four tracks · NEW STAB, LOCK STAB, LOCK ALL,
	// free · PREV, NEXT, free, free
	static const int16_t C1[4] = {X_BTN + XB_BUILD, X_BTN + XB_DROP, X_BTN + XB_BREAK, X_BTN + XB_FILL};
	static const char* C1N[4] = {"BUILD", "DROP", "BREAK", "FILL"};
	for (int i = 0; i < 4; i++)
		t.push_back({D_MPD, K_NOTE, (int16_t) (68 + i), C1[i], M_HOLD, 1, C1N[i], T_GENRA});
	for (int c = 0; c < 4; c++) {
		int k = X_ORDER[c];
		t.push_back({D_MPD, K_NOTE, (int16_t) (72 + c), (int16_t) (X_BTN + XB_LOCK + k), M_HOLD, 1, xname("LOCK", k), T_GENRA});
	}
	t.push_back({D_MPD, K_NOTE, 76, X_BTN + XB_NEW + 2, M_HOLD, 1, xname("NEW", 2), T_GENRA});
	t.push_back({D_MPD, K_NOTE, 77, X_BTN + XB_LOCK + 2, M_HOLD, 1, xname("LOCK", 2), T_GENRA});
	t.push_back({D_MPD, K_NOTE, 78, X_BTN + XB_LOCKALL, M_HOLD, 1, "LOCK ALL", T_GENRA});
	t.push_back({D_MPD, K_NOTE, 79, G_FREE, M_HOLD, 1, nullptr, T_GENRA});
	t.push_back({D_MPD, K_NOTE, 80, X_BTN + XB_PREV, M_HOLD, 1, "PREV", T_GENRA});
	t.push_back({D_MPD, K_NOTE, 81, X_BTN + XB_NEXT, M_HOLD, 1, "NEXT", T_GENRA});
	t.push_back({D_MPD, K_NOTE, 82, G_FREE, M_HOLD, 1, nullptr, T_GENRA});
	t.push_back({D_MPD, K_NOTE, 83, G_FREE, M_HOLD, 1, nullptr, T_GENRA});
	addLaunchpad(t);
	addMpk(t);
	addApc(t, false);
	return t;
}

/** Novation Launchpad X, the Custom Modes of the drawing entwuerfe/launchpad (Project-2501): every pad a note, momentary;
 * the notes count from 36 at the bottom left, 8 per row (row r, column c: 36 + 8 r + c). */
static int16_t lpx(int ch, int row, int col) { return (int16_t) (ch * 128 + 36 + 8 * row + col); }
static void addMini(std::vector<PEntry>& t);
// 16 Dec 2026: the 5th page KISTE (GENRA CHOP's crate digger; sketch Project-2501 entwuerfe/mapx/minis_kiste_seite3.png)
// 17 Dec 2026: MP_START, the APC mini's page 1 (the Launchpad's Custom 1 with the parts, UNDO PART, CLEAR SONG and the
// FX DJ pads top right): only MAP-PUSH's Push has it (the Minis' right column keeps its five pages)
enum MiniPage { MP_STEPS, MP_SPUREN, MP_SONG, MP_BREAK, MP_KISTE, MP_START, NUM_MINI_PAGES };
static const uint8_t MINI_PAGE_COL[NUM_MINI_PAGES] = {5, 9, 45, 49, 37, 13};
/** A Mini's pad on SPUREN / SONG: the map's number (page 1 or 2 × 128 + the Programmer note 11..88). */
static int16_t miniMapNum(int page, int note) { return (int16_t) (page * 128 + note); }

// GENRA TECHNO ABLAUF's buttons (BTN_PARAM = 4, then its table BTNS in src/TechnoAblauf.cpp; only ever appended there)
enum AblaufBtn {
	AB_PLAY = 0, AB_STOP, AB_LOOP, AB_PATT, AB_SONG, AB_TAKE, AB_MAKE, AB_DJ, AB_BANK, AB_VAR = AB_BANK + 4,
	AB_INSERT = AB_VAR + 6, AB_DELETE, AB_COPY, AB_CLEAR, AB_CLEARALL, AB_UNDO
};
static const int A_BTN = 4;
// Umbau 2026: ABLAUF is GENRA TECHNO's page SONG: its params sit on GENRA TECHNO from X_SONG on (ABLAUF's ids + X_SONG;
// techno/src/TechnoModule.hpp: S_ROW_PARAM, checked there)
static const int X_SONG = 61;

static void addLaunchpad(std::vector<PEntry>& t) {
	// Custom 1 (channel 6): the tracks in GENRA TECHNO's order (drums, bass, stab, lead, atmo) in columns 1-5.
	// Row 1: PLAY STOP UNDO MUTATE NEW ALL PATTERN/LIVE PREV NEXT · row 2: NEW per track, LOCK ALL · row 3: MUTE ·
	// row 4: LOCK · row 6: BUILD DROP BREAK FILL (held: they stay)
	static const int16_t R1[8] = {X_BTN + XB_PLAY, X_BTN + XB_STOP, X_BTN + XB_UNDO, X_BTN + XB_MUTATE, X_BTN + XB_NEWALL,
	                              X_MODETGL, X_BTN + XB_PREV, X_BTN + XB_NEXT};
	static const char* R1N[8] = {"PLAY", "STOP", "UNDO", "MUTATE", "NEW ALL", "PATTERN/LIVE", "PREV", "NEXT"};
	for (int c = 0; c < 8; c++)
		t.push_back({D_LPX, K_NOTE, lpx(0, 0, c), R1[c], M_HOLD, 1, R1N[c], T_GENRA});
	for (int k = 0; k < 5; k++) {
		t.push_back({D_LPX, K_NOTE, lpx(0, 1, k), (int16_t) (X_BTN + XB_NEW + k), M_HOLD, 1, xname("NEW", k), T_GENRA});
		t.push_back({D_LPX, K_NOTE, lpx(0, 2, k), (int16_t) (X_BTN + XB_MUTE + k), M_HOLD, 1, xname("MUTE", k), T_GENRA});
		t.push_back({D_LPX, K_NOTE, lpx(0, 3, k), (int16_t) (X_BTN + XB_LOCK + k), M_HOLD, 1, xname("LOCK", k), T_GENRA});
	}
	t.push_back({D_LPX, K_NOTE, lpx(0, 1, 5), X_BTN + XB_LOCKALL, M_HOLD, 1, "LOCK ALL", T_GENRA});
	static const int16_t R6[4] = {X_BTN + XB_BUILD, X_BTN + XB_DROP, X_BTN + XB_BREAK, X_BTN + XB_FILL};
	static const char* R6N[4] = {"BUILD", "DROP", "BREAK", "FILL"};
	for (int c = 0; c < 4; c++)
		t.push_back({D_LPX, K_NOTE, lpx(0, 5, c), R6[c], M_HOLD, 1, R6N[c], T_GENRA});

	// Custom 2 (channel 2): PLAY, STOP bottom left (SCHLEIFE's keys went with SCHLEIFE to GENRA Extras, 14 Dec 2026),
	// ABLAUF on top: row 6 edit, row 7 variations + MAKE SONG, TAKE LIVE, row 8 banks + modes
	t.push_back({D_LPX, K_NOTE, lpx(1, 3, 1), X_BTN + XB_PLAY, M_HOLD, 1, "PLAY", T_GENRA});
	t.push_back({D_LPX, K_NOTE, lpx(1, 3, 2), X_BTN + XB_STOP, M_HOLD, 1, "STOP", T_GENRA});
	static const int R6A[6] = {AB_INSERT, AB_DELETE, AB_COPY, AB_CLEAR, AB_CLEARALL, AB_UNDO};
	static const char* R6AN[6] = {"AB INSERT", "AB DELETE", "AB COPY", "AB CLEAR", "AB CLEAR ALL", "AB UNDO"};
	for (int c = 0; c < 6; c++)
		t.push_back({D_LPX, K_NOTE, lpx(1, 5, c), (int16_t) (A_BTN + R6A[c]), M_HOLD, 1, R6AN[c], T_ABLAUF});
	static const char* VN[6] = {"VAR INTRO", "VAR GROOVE", "VAR BUILD", "VAR DROP", "VAR BREAK", "VAR OUTRO"};
	for (int c = 0; c < 6; c++)
		t.push_back({D_LPX, K_NOTE, lpx(1, 6, c), (int16_t) (A_BTN + AB_VAR + c), M_HOLD, 1, VN[c], T_ABLAUF});
	t.push_back({D_LPX, K_NOTE, lpx(1, 6, 6), A_BTN + AB_MAKE, M_HOLD, 1, "MAKE SONG", T_ABLAUF});
	t.push_back({D_LPX, K_NOTE, lpx(1, 6, 7), A_BTN + AB_TAKE, M_HOLD, 1, "TAKE LIVE", T_ABLAUF});
	static const char* BN[4] = {"BANK 1", "BANK 2", "BANK 3", "BANK 4"};
	for (int c = 0; c < 4; c++)
		t.push_back({D_LPX, K_NOTE, lpx(1, 7, c), (int16_t) (A_BTN + AB_BANK + c), M_HOLD, 1, BN[c], T_ABLAUF});
	static const int R8[4] = {AB_PATT, AB_SONG, AB_LOOP, AB_DJ};
	static const char* R8N[4] = {"PATT", "SONG", "LOOP", "DJ"};
	for (int c = 0; c < 4; c++)
		t.push_back({D_LPX, K_NOTE, lpx(1, 7, 4 + c), (int16_t) (A_BTN + R8[c]), M_HOLD, 1, R8N[c], T_ABLAUF});
}

static const std::vector<PEntry>& TECHNO() {
	static std::vector<PEntry> t = technoTable();
	return t;
}

// ---------------------------------------------------------------- the ready-made map for GENRA CHOP (Umbau 2026)
// GENRA CHOP's parameter ids (chop/src/GenraChopModule.hpp in Genra-for-Vcv): the knobs, then its buttons and fields for
// MIDI-MAP (GenraChop.cpp: MAP_BTNS, MAP_FLDS), then the page SONG.
enum ChopParam {
	C_BPM = 0, C_SWING = 1, C_VOL = 2, C_MUTATE = 4, C_PITCH = 5, C_CHOPS = 6, C_DENS = 7, C_TK2 = 11, C_MOVE = 15,
	C_BTN = 16, C_FLD = C_BTN + 27, C_PAGE = C_FLD + 11, C_SBTN, C_SFLD = C_SBTN + 19, C_SMODE, C_SPAD, C_SROW = C_SPAD + 16, C_SGO,
	// GENRA CHOP 2.10.0: MUTE and LOCK per track (the state), NEW CHOP, LOCK ALL, SONG LOOP
	C_MUTE, C_TLOCK = C_MUTE + 5, C_NEWCHOP = C_TLOCK + 5, C_LOCKALL, C_SLOOP
};
// the SONG page's buttons (C_SBTN + i; chop/src/ChopAblauf.cpp: the last argument of button())
enum ChopSongBtn { CS_STOP = 0, CS_PLAY, CS_BANK, CS_CLEAR = CS_BANK + 4, CS_CLRALL, CS_INSERT, CS_DELETE, CS_UNDO, CS_MIDI,
	               CS_MAKE, CS_PART };
enum ChopBtn { CB_STOP = 0, CB_PLAY, CB_SAMPLE, CB_BANK, CB_LOAD = 7, CB_REC, CB_LOCK, CB_ROOT, CB_UNDO, CB_SAVE, CB_CLEAR,
	           CB_NEWALL, CB_WARP, CB_WX2, CB_WD2, CB_LOOP, CB_TNEW, CB_TCLR = CB_TNEW + 4 };
enum ChopFld { CF_ERA = 0, CF_STYLE, CF_KEY, CF_MODE, CF_CPAT, CF_WMODE, CF_LBARS, CF_TMODE };

static std::vector<PEntry> chopTable() {
	std::vector<PEntry> t;
	static const char* TR[4] = {"DR", "BS", "ML", "PD"};
	// MIDImix channels 1-4: the tracks DRUMS, BASS, MELODY, PADS
	for (int i = 0; i < 4; i++) {
		t.push_back({D_MIX, K_CC, (int16_t) MIX_KNOB[i], (int16_t) (C_FLD + CF_TMODE + i), M_DIRECT, 1, nullptr, T_GENRA});
		t.back().name = strdup(string::f("%s MODE", TR[i]).c_str());
		t.push_back({D_MIX, K_CC, (int16_t) (MIX_KNOB[i] + 1), (int16_t) (C_TK2 + i), M_DIRECT, 1, nullptr, T_GENRA});
		t.back().name = strdup(string::f("%s %s", TR[i], i == 1 ? "OCT" : "CHOP").c_str());
		t.push_back({D_MIX, K_CC, (int16_t) (MIX_KNOB[i] + 2), G_FREE, M_DIRECT, 1, nullptr, T_GENRA});
		t.push_back({D_MIX, K_CC, (int16_t) (MIX_KNOB[i] + 3), (int16_t) (C_DENS + i), M_DIRECT, 1, nullptr, T_GENRA});
		t.back().name = strdup(string::f("%s DENS", TR[i]).c_str());
		t.push_back({D_MIX, K_NOTE, (int16_t) (1 + 3 * i), (int16_t) (C_BTN + CB_TNEW + i), M_ONCE, 1, nullptr, T_GENRA});
		t.back().name = strdup(string::f("%s NEW", TR[i]).c_str());
		t.push_back({D_MIX, K_NOTE, (int16_t) (3 + 3 * i), (int16_t) (C_BTN + CB_TCLR + i), M_ONCE, 1, nullptr, T_GENRA});
		t.back().name = strdup(string::f("%s CLEAR", TR[i]).c_str());
		t.push_back({D_MIX, K_NOTE, (int16_t) (2 + 3 * i), G_FREE, M_ONCE, 1, nullptr, T_GENRA});
	}
	// channels 5-8: CHOP, the style, the cut, the tempo
	static const int16_t KN[4][3] = {{C_MUTATE, C_PITCH, C_CHOPS}, {C_FLD + CF_ERA, C_FLD + CF_STYLE, C_FLD + CF_KEY},
	                                 {C_FLD + CF_MODE, C_FLD + CF_CPAT, C_FLD + CF_LBARS}, {C_FLD + CF_WMODE, G_FREE, G_FREE}};
	static const char* KNN[4][3] = {{"MUTATE", "PITCH", "CHOPS"}, {"ERA", "STYLE", "KEY"}, {"CUT MODE", "CHOP PAT", "LOOP BARS"},
	                                {"WARP MODE", nullptr, nullptr}};
	static const int16_t FD[4] = {C_MOVE, C_SWING, C_VOL, C_BPM};
	static const char* FDN[4] = {"MOVE", "SWING", "CHOP LVL", "BPM"};
	static const int16_t MU[4] = {C_BTN + CB_LOAD, C_BTN + CB_NEWALL, C_BTN + CB_LOCK, C_BTN + CB_PLAY};
	static const char* MUN[4] = {"LOAD SAMPLE", "NEW ALL", "LOCK", "PLAY"};
	static const int16_t RE[4] = {C_BTN + CB_REC, C_BTN + CB_UNDO, C_BTN + CB_ROOT, C_BTN + CB_STOP};
	static const char* REN[4] = {"REC", "UNDO", "ROOT", "STOP"};
	for (int i = 0; i < 4; i++) {
		int c = 4 + i;
		for (int k = 0; k < 3; k++)
			t.push_back({D_MIX, K_CC, (int16_t) (MIX_KNOB[c] + k), KN[i][k], M_DIRECT, 1, KNN[i][k], T_GENRA});
		t.push_back({D_MIX, K_CC, (int16_t) (MIX_KNOB[c] + 3), FD[i], M_DIRECT, 1, FDN[i], T_GENRA});
		t.push_back({D_MIX, K_NOTE, (int16_t) (1 + 3 * c), MU[i], M_ONCE, 1, MUN[i], T_GENRA});
		t.push_back({D_MIX, K_NOTE, (int16_t) (3 + 3 * c), RE[i], M_ONCE, 1, REN[i], T_GENRA});
		t.push_back({D_MIX, K_NOTE, (int16_t) (2 + 3 * c), G_FREE, M_ONCE, 1, nullptr, T_GENRA});
	}
	t.push_back({D_MIX, K_CC, 62, G_FREE, M_DIRECT, 1, nullptr, T_GENRA});  // master fader
	t.push_back({D_MIX, K_NOTE, 25, G_FREE, M_ONCE, 1, nullptr, T_GENRA}); // BANK LEFT
	t.push_back({D_MIX, K_NOTE, 26, G_FREE, M_ONCE, 1, nullptr, T_GENRA}); // BANK RIGHT

	// MPD218 bank A (notes 36-51 from the bottom left): PLAY STOP NEW ALL UNDO, NEW per track, CLEAR per track, BANK A-D
	static const int16_t PAD[16] = {C_BTN + CB_PLAY, C_BTN + CB_STOP, C_BTN + CB_NEWALL, C_BTN + CB_UNDO,
	                                C_BTN + CB_TNEW, C_BTN + CB_TNEW + 1, C_BTN + CB_TNEW + 2, C_BTN + CB_TNEW + 3,
	                                C_BTN + CB_TCLR, C_BTN + CB_TCLR + 1, C_BTN + CB_TCLR + 2, C_BTN + CB_TCLR + 3,
	                                C_BTN + CB_BANK, C_BTN + CB_BANK + 1, C_BTN + CB_BANK + 2, C_BTN + CB_BANK + 3};
	static const char* PADN[16] = {"PLAY", "STOP", "NEW ALL", "UNDO", "DR NEW", "BS NEW", "ML NEW", "PD NEW",
	                               "DR CLEAR", "BS CLEAR", "ML CLEAR", "PD CLEAR", "BANK A", "BANK B", "BANK C", "BANK D"};
	for (int i = 0; i < 16; i++)
		t.push_back({D_MPD, K_NOTE, (int16_t) (36 + i), PAD[i], M_ONCE, 1, PADN[i], T_GENRA});
	static const int16_t MK[6] = {C_FLD + CF_STYLE, C_MUTATE, C_PITCH, C_CHOPS, C_SWING, C_FLD + CF_ERA};
	static const char* MKN[6] = {"STYLE", "MUTATE", "PITCH", "CHOPS", "SWING", "ERA"};
	for (int i = 0; i < 6; i++)
		t.push_back({D_MPD, K_CC, (int16_t) MPD_KNOB[i], MK[i], M_DIRECT, 1, MKN[i], T_GENRA});
	// bank B: free (SCHLEIFE's keys went with SCHLEIFE to GENRA Extras, 14 Dec 2026); bank C (notes 68-83): the 16
	// pattern pads of the page SONG
	for (int i = 0; i < 16; i++) {
		t.push_back({D_MPD, K_NOTE, (int16_t) (68 + i), (int16_t) (C_SPAD + i), M_ONCE, 1, nullptr, T_GENRA});
		t.back().name = strdup(string::f("PATT %d", i + 1).c_str());
	}
	addLaunchpadChop(t);
	addMpk(t);
	addApc(t, true);
	addMini(t);
	return t;
}

/** Novation Launchpad X for GENRA CHOP: the same pads (and Custom Modes) as for GENRA TECHNO, columns 1-5 the five
 * tracks DRUMS, BASS, MELODY, PADS, CHOP (drawing launchpad-chop.png in Project-2501, entwuerfe/launchpad). The panel's
 * buttons are held as long as the pad (the panel reads them where they are drawn); MUTE and LOCK switch on / off. */
static void addLaunchpadChop(std::vector<PEntry>& t) {
	static const char* TN[5] = {"DRUMS", "BASS", "MELODY", "PADS", "CHOP"};
	auto add = [&](int ch, int row, int col, int param, int8_t mode, const char* name, int8_t target = T_GENRA) {
		t.push_back({D_LPX, K_NOTE, lpx(ch, row, col), (int16_t) param, mode, 1, name, target});
	};
	auto nm = [](const char* what, const char* tr) { return strdup(string::f("%s %s", what, tr).c_str()); };
	// Custom 1 (channel 6). Row 1: PLAY STOP UNDO LOCK (chords) NEW ALL MAIN/SONG REC SAMPLE
	static const int R1[8] = {C_BTN + CB_PLAY, C_BTN + CB_STOP, C_BTN + CB_UNDO, C_BTN + CB_LOCK, C_BTN + CB_NEWALL, C_PAGE,
	                          C_BTN + CB_REC, C_BTN + CB_SAMPLE};
	static const int8_t R1M[8] = {M_HOLD, M_HOLD, M_HOLD, M_HOLD, M_HOLD, M_TOGGLE, M_HOLD, M_HOLD};
	static const char* R1N[8] = {"PLAY", "STOP", "UNDO", "LOCK CHORDS", "NEW ALL", "MAIN/SONG", "REC", "SAMPLE"};
	for (int c = 0; c < 8; c++)
		add(0, 0, c, R1[c], R1M[c], R1N[c]);
	// row 2 NEW, row 3 MUTE, row 4 LOCK, row 5 CLEAR (CHOP: no CLEAR) per track; LOCK ALL in row 2
	for (int k = 0; k < 5; k++) {
		add(0, 1, k, k < 4 ? C_BTN + CB_TNEW + k : C_NEWCHOP, M_HOLD, nm("NEW", TN[k]));
		add(0, 2, k, C_MUTE + k, M_TOGGLE, nm("MUTE", TN[k]));
		add(0, 3, k, C_TLOCK + k, M_TOGGLE, nm("LOCK", TN[k]));
		if (k < 4)
			add(0, 4, k, C_BTN + CB_TCLR + k, M_HOLD, nm("CLEAR", TN[k]));
	}
	add(0, 1, 5, C_LOCKALL, M_HOLD, "LOCK ALL");
	// row 6: WARP, WARP x2, WARP /2, LOOP (where GENRA TECHNO has BUILD DROP BREAK FILL)
	static const int R6[4] = {C_BTN + CB_WARP, C_BTN + CB_WX2, C_BTN + CB_WD2, C_BTN + CB_LOOP};
	static const char* R6N[4] = {"WARP", "WARP x2", "WARP /2", "LOOP"};
	for (int c = 0; c < 4; c++)
		add(0, 5, c, R6[c], M_HOLD, R6N[c]);

	// Custom 2 (channel 2) = the Minis' page SONG. 14 Dec 2026 (Bastian, sketch Project-2501
	// entwuerfe/mapx/minis_song_ohne_schleife.png): SCHLEIFE's block (bottom left) is gone with SCHLEIFE; there now the
	// parts: row 4 VAR INTRO VERSE HOOK BRIDGE, row 3 VAR BREAK OUTRO, MAKE SONG, GO (rows 1-2 free); bottom right the
	// 16 pattern pads in the colour of their part (4 x 4, pad 1 bottom left); on top row 8 banks A-D, PATT/SONG,
	// SONG LOOP, row 7 the edit keys (rows 5-6 free)
	for (int i = 0; i < 16; i++)
		add(1, i / 4, 4 + i % 4, C_SPAD + i, M_HOLD, strdup(string::f("PATT %d", i + 1).c_str()));
	static const int R6A[6] = {CS_INSERT, CS_DELETE, CS_MIDI, CS_CLEAR, CS_CLRALL, CS_UNDO};
	static const char* R6AN[6] = {"SONG INSERT", "SONG DELETE", "SONG MIDI", "SONG CLEAR", "SONG CLR ALL", "SONG UNDO"};
	for (int c = 0; c < 6; c++)
		add(1, 6, c, C_SBTN + R6A[c], M_HOLD, R6AN[c]);
	static const char* VN[6] = {"VAR INTRO", "VAR VERSE", "VAR HOOK", "VAR BRIDGE", "VAR BREAK", "VAR OUTRO"};
	for (int c = 0; c < 6; c++)
		add(1, c < 4 ? 3 : 2, c < 4 ? c : c - 4, C_SBTN + CS_PART + c, M_HOLD, VN[c]);
	add(1, 2, 2, C_SBTN + CS_MAKE, M_HOLD, "MAKE SONG");
	add(1, 2, 3, C_SGO, M_HOLD, "GO");
	static const char* BN[4] = {"SONG BANK A", "SONG BANK B", "SONG BANK C", "SONG BANK D"};
	for (int c = 0; c < 4; c++)
		add(1, 7, c, C_SBTN + CS_BANK + c, M_HOLD, BN[c]);
	add(1, 7, 4, C_SMODE, M_TOGGLE, "PATT/SONG");
	add(1, 7, 6, C_SLOOP, M_HOLD, "SONG LOOP"); // pad 98, where GENRA TECHNO has LOOP (97 free)
	// 17 Dec 2026 (Bastian; sketch Project-2501 entwuerfe/mapx/minis_song_play.png): PLAY and STOP again, bottom left
	add(1, 1, 0, C_BTN + CB_PLAY, M_HOLD, "PLAY");
	add(1, 1, 1, C_BTN + CB_STOP, M_HOLD, "STOP");
}

/** Akai MPK mini MK3 (5 Dec 2026): its 8 knobs (CC 70-77, any channel) are SCHLAG's RANDOM of tracks 1-8 (the pads
 *  play SCHLAG through its own MIDI input, not through MAP-X). Both packages. */
static void addMpk(std::vector<PEntry>& t) {
	static const char* RN[8] = {"SCHLAG RND KICK", "SCHLAG RND SNR", "SCHLAG RND CH", "SCHLAG RND OH", "SCHLAG RND CLAP",
	                            "SCHLAG RND RIM", "SCHLAG RND TOM", "SCHLAG RND PERC"};
	for (int i = 0; i < 8; i++)
		t.push_back({D_MPK, K_CC, (int16_t) (70 + i), (int16_t) (SCHLAG_RAND + i), M_DIRECT, 1, RN[i], T_SCHLAG});
	for (int i = 0; i < 8; i++) // (newer MPK mini 3: CC 21-28)
		t.push_back({D_MPK, K_CC, (int16_t) (21 + i), (int16_t) (SCHLAG_RAND + i), M_DIRECT, 1, RN[i], T_SCHLAG});
}

/** Akai APC mini mk2 (5 Dec 2026): a copy of the Launchpad's Custom 1 (same pads, same functions) for another place in
 *  the studio. Its faders, the 8 buttons below and the 8 on the right stay free for LEARN. */
static void addApc(std::vector<PEntry>& t, bool chop) {
	size_t n = t.size();
	for (size_t i = 0; i < n; i++) {
		PEntry e = t[i];
		if (e.dev != D_LPX || e.kind != K_NOTE || e.num / 128 != 0)
			continue;
		int note = e.num % 128;
		if (note < 36 || note >= 100)
			continue;
		e.dev = D_APC;
		e.num = apc((note - 36) / 8, (note - 36) % 8);
		t.push_back(e);
	}
	// 6 Dec 2026 (sketch Project-2501 entwuerfe/mapx/apc_teile_fx.png): the square top right (columns 5-8, rows 5-8):
	// the six parts on top (the page SONG's part keys)
	static const char* PC[6] = {"INTRO", "VERSE", "HOOK", "BRIDGE", "BREAK", "OUTRO"};
	static const char* PT[6] = {"INTRO", "GROOVE", "BUILD", "DROP", "BREAK", "OUTRO"};
	static const int PROW[6] = {7, 7, 7, 7, 6, 6}, PCOL[6] = {4, 5, 6, 7, 4, 5};
	for (int i = 0; i < 6; i++) {
		int16_t par = chop ? (int16_t) (C_SBTN + CS_PART + i) : (int16_t) (A_BTN + AB_VAR + i);
		t.push_back({D_APC, K_NOTE, (int16_t) apc(PROW[i], PCOL[i]), par, M_HOLD, 1,
		             strdup(string::f("PART %s", chop ? PC[i] : PT[i]).c_str()), (int8_t) (chop ? T_GENRA : T_ABLAUF)});
	}
	// 8 Dec 2026 (Bastian, sketch Project-2501 entwuerfe/mapx/apc_clear_undo.png): beside OUTRO UNDO PART, right
	// outside CLEAR SONG (GENRA CHOP 2.22.0: params 111/112; GENRA TECHNO 2.9.0: 95/96; no keys on the panels)
	t.push_back({D_APC, K_NOTE, (int16_t) apc(6, 6), (int16_t) (chop ? 111 : 95), M_HOLD, 1, "UNDO PART", T_GENRA});
	t.push_back({D_APC, K_NOTE, (int16_t) apc(6, 7), (int16_t) (chop ? 112 : 96), M_HOLD, 1, "CLEAR SONG", T_GENRA});
	// the FX DJ pads below (held); 6 Dec 2026 (Bastian): TAPE STOP in MAKE SONG's place, MAKE SONG off the APC
	static const int DJ[8] = {0, 1, 2, 3, 5, 6, 7, 4};
	static const char* DJN[8] = {"FX ECHO OUT", "FX STUTTER 1/4", "FX STUTTER 1/8", "FX STUTTER 1/16", "FX BACKSPIN",
	                             "FX LOW CUT", "FX HIGH CUT", "FX TAPE STOP"};
	for (int i = 0; i < 8; i++)
		t.push_back({D_APC, K_NOTE, (int16_t) apc(i < 4 ? 5 : 4, 4 + i % 4), (int16_t) (FX_DJ + DJ[i]), M_HOLD, 1, DJN[i], T_FX});
	for (int c = 0; c < 9; c++)
		t.push_back({D_APC, K_CC, (int16_t) (48 + c), G_FREE, M_DIRECT, 1, nullptr, T_GENRA});
	for (int c = 0; c < 8; c++) {
		t.push_back({D_APC, K_NOTE, (int16_t) (100 + c), G_FREE, M_HOLD, 1, nullptr, T_GENRA});
		if (!(chop && (112 + c == APC_PAGE_NOTE || 112 + c == APC_PAGE3_NOTE))) // GENRA CHOP: page 2 BREAK, page 3 STEPS
			t.push_back({D_APC, K_NOTE, (int16_t) (112 + c), G_FREE, M_HOLD, 1, nullptr, T_GENRA});
	}
}

/** The Launchpad Minis (12 Dec 2026): pages SPUREN and SONG = the Launchpad X's Custom 1 and 2 (same pads, same functions),
 *  numbered page * 128 + the Programmer note. */
static void addMini(std::vector<PEntry>& t) {
	size_t n = t.size();
	for (size_t i = 0; i < n; i++) {
		PEntry e = t[i];
		if (e.dev != D_LPX || e.kind != K_NOTE)
			continue;
		int pg = e.num / 128, note = e.num % 128;
		if (pg > 1 || note < 36 || note >= 100)
			continue;
		int r = (note - 36) / 8, c = (note - 36) % 8;
		e.dev = D_LPM;
		e.num = miniMapNum(pg == 0 ? MP_SPUREN : MP_SONG, 11 + 10 * r + c);
		t.push_back(e);
	}
	// 17 Dec 2026: the page START = the APC mini's page 1, pad for pad (APC: notes 0-63 from the bottom left)
	for (size_t i = 0; i < n; i++) {
		PEntry e = t[i];
		if (e.dev != D_APC || e.kind != K_NOTE || e.num < 0 || e.num >= 64)
			continue;
		int r = e.num / 8, c = e.num % 8;
		e.dev = D_LPM;
		e.num = miniMapNum(MP_START, 11 + 10 * r + c);
		t.push_back(e);
	}
}

static const std::vector<PEntry>& CHOPMAP() {
	static std::vector<PEntry> t = chopTable();
	return t;
}

// ---------------------------------------------------------------- the Launchpad's lights (GENRA CHOP 2.12.0, TECHNO 2.1.4)
// The main module shows its states as lights (no light on its panel: they are for MAP-X). MAP-X sends them to the
// Launchpad X: a note on the custom page's channel lights that pad in the palette colour (the velocity). Off states get
// a dim colour of their own. Novation's palette: 1 dark grey, 5 red, 7 dark red, 13 yellow, 14 dim yellow, 21 green,
// 23 dark green, 45 blue, 47 dark blue.
struct Led {
	int8_t ch, row, col; // custom page (0: Custom 1, 1: Custom 2), row 0..7 from the bottom, column 0..7
	int16_t light;       // the main module's light
	uint8_t on, half, off; // colour when the light is > 0.75, > 0.25, else
};
enum LedColour : uint8_t { LC_GREY = 1, LC_RED = 5, LC_DRED = 7, LC_YEL = 13, LC_DYEL = 14, LC_GRN = 21, LC_DGRN = 23,
	                       LC_BLUE = 45, LC_DBLUE = 47 };
// GENRA CHOP's lights (chop/src/GenraChopModule.hpp: LightId)
enum ChopLight { CL_RUN, CL_LOCKCH, CL_REC, CL_PAGE, CL_SMODE, CL_SLOOP, CL_SBANK, CL_SPAD = CL_SBANK + 4, CL_MUTE = CL_SPAD + 16,
	             CL_TLOCK = CL_MUTE + 5, CL_LOCKALL = CL_TLOCK + 5 };
// GENRA TECHNO's lights (techno/src/TechnoModule.hpp: LightId)
enum TechnoLight { TL_RUN, TL_LIVE, TL_MUTE, TL_LOCK = TL_MUTE + 5, TL_LOCKALL = TL_LOCK + 5 };
static const std::vector<Led>& chopLeds() {
	static std::vector<Led> t;
	if (t.empty()) {
		t.push_back({0, 0, 0, CL_RUN, LC_GRN, LC_GRN, LC_DGRN});
		t.push_back({0, 0, 3, CL_LOCKCH, LC_YEL, LC_YEL, LC_GREY});
		t.push_back({0, 0, 5, CL_PAGE, LC_BLUE, LC_BLUE, LC_DBLUE});
		t.push_back({0, 0, 6, CL_REC, LC_RED, LC_RED, LC_DRED});
		t.push_back({0, 1, 5, CL_LOCKALL, LC_YEL, LC_YEL, LC_GREY});
		for (int k = 0; k < 5; k++) {
			t.push_back({0, 2, (int8_t) k, (int16_t) (CL_MUTE + k), LC_RED, LC_RED, LC_GREY});
			t.push_back({0, 3, (int8_t) k, (int16_t) (CL_TLOCK + k), LC_YEL, LC_YEL, LC_GREY});
		}
		t.push_back({1, 3, 1, CL_RUN, LC_GRN, LC_GRN, LC_DGRN});
		for (int i = 0; i < 16; i++)
			t.push_back({1, (int8_t) (i / 4), (int8_t) (4 + i % 4), (int16_t) (CL_SPAD + i), LC_YEL, LC_DYEL, LC_GREY});
		for (int b = 0; b < 4; b++)
			t.push_back({1, 7, (int8_t) b, (int16_t) (CL_SBANK + b), LC_BLUE, LC_BLUE, LC_DBLUE});
		t.push_back({1, 7, 4, CL_SMODE, LC_BLUE, LC_BLUE, LC_DBLUE});
		t.push_back({1, 7, 6, CL_SLOOP, LC_BLUE, LC_BLUE, LC_DBLUE});
	}
	return t;
}
static const std::vector<Led>& technoLeds() {
	static std::vector<Led> t;
	if (t.empty()) {
		t.push_back({0, 0, 0, TL_RUN, LC_GRN, LC_GRN, LC_DGRN});
		t.push_back({0, 0, 5, TL_LIVE, LC_BLUE, LC_BLUE, LC_DBLUE});
		t.push_back({0, 1, 5, TL_LOCKALL, LC_YEL, LC_YEL, LC_GREY});
		for (int k = 0; k < 5; k++) {
			t.push_back({0, 2, (int8_t) k, (int16_t) (TL_MUTE + k), LC_RED, LC_RED, LC_GREY});
			t.push_back({0, 3, (int8_t) k, (int16_t) (TL_LOCK + k), LC_YEL, LC_YEL, LC_GREY});
		}
		t.push_back({1, 3, 1, TL_RUN, LC_GRN, LC_GRN, LC_DGRN});
	}
	return t;
}

/** The APC mini mk2 keeps no colours of its own (the Launchpad's pads have Components' colours): MAP-X lights every pad
 *  of its map, from what it does. The same palette as the Launchpad's (velocity = colour). */
static uint8_t apcColour(const char* name) {
	if (!name)
		return 0;
	std::string n = name;
	auto has = [&](const char* w) { return n.find(w) != std::string::npos; };
	if (has("MAKE SONG"))
		return 9;   // orange
	if (has("UNDO PART"))
		return 45;  // blue (8 Dec 2026)
	if (has("CLEAR SONG"))
		return 5;   // red
	if (has("PART"))
		return 13;  // yellow
	if (has("FX "))
		return 49;  // purple
	if (has("NEW"))
		return 9;   // orange
	if (has("WARP") || has("LOOP") || has("BUILD") || has("DROP") || has("BREAK") || has("FILL"))
		return 57;  // pink
	if (has("PREV") || has("NEXT"))
		return 45;  // blue
	return 2;       // grey: STOP, UNDO, CLEAR, SAMPLE, MUTATE …
}
// Launchpad Custom 4, the steps (SchlagDraw::look): nothing, GENRA's hit, GENRA's hit off, drawn, drawn (row muted)
static const uint8_t STEP_COL[5] = {0, 2, 7, 49, 51};
static const uint8_t STEP_COL_PLAY[5] = {1, 3, 5, 53, 3};
static const char* const STEP_ROW[8] = {"KICK", "SNARE", "CH", "OH", "CLAP", "RIM", "TOM", "PERC"};

// Two Launchpad Mini mk3 in Programmer mode (10 Dec 2026, sketch Project-2501/entwuerfe/mapx/minis_step16.png): side by
// side a step sequencer of 16 steps × 8 rows. Mini 1 steps 1-8, Mini 2 steps 9-16. Pads: notes 11-88 (row 1 at the
// bottom), top buttons CC 91-98, right column CC 89 (top) … 19. Lights: a note / CC on channel 1, the velocity = the
// colour of Novation's palette (base: full, base + 2: dim). Mode DRUMS edits SCHLAG DRAW, the others the main module's
// pattern (as GRID: BASS, MELODY, PADS, CHOP; GENRA TECHNO: BASS, LEAD, ATMO, STAB).
static const uint8_t MINI_SYSEX_PROG[9] = {0xf0, 0x00, 0x20, 0x29, 0x02, 0x0d, 0x0e, 0x01, 0xf7};
static const uint8_t MINI_SYSEX_LIVE[9] = {0xf0, 0x00, 0x20, 0x29, 0x02, 0x0d, 0x0e, 0x00, 0xf7};
enum MiniMode { MM_DRUMS, MM_BASS, MM_MEL, MM_PADS, MM_CHOP, NUM_MINI_MODES };
static const uint8_t MINI_DRUM_COL[8] = {5, 9, 37, 45, 13, 21, 49, 57}; // SCHLAG DRAW's rows: KICK SNARE CH OH CLAP RIM TOM PERC
static const uint8_t MINI_MODE_COL[NUM_MINI_MODES] = {5, 21, 37, 57, 9};
static int miniNote(int rowTop, int col) { return 11 + 10 * (7 - rowTop) + col; }
// 12 Dec 2026 (sketch Project-2501 entwuerfe/mapx/minis_seiten.png): each Mini's right column chooses its page (the top
// four keys): STEPS (the step sequencer), SPUREN and SONG (the Launchpad X's Custom 1 and 2, same pads), BREAK (Custom 3:
// BREAK PERFORM's grid). Both Minis on STEPS: 16 steps; one alone: 8, ◀ ▶ (or its bar key again) for the other half.
// (MiniPage, MINI_PAGE_COL, miniMapNum: above, by lpx())
static int miniRowCC(int rowTop) { return 89 - 10 * rowTop; }

/** Which ready-made map (right-click): from what is in the rack, or one of the two for good. */
enum Engine { E_AUTO, E_GENRA, E_TECHNO, NUM_ENGINES };
static const char* const ENGINE_NAME[NUM_ENGINES] = {"Automatic (what is in the rack)", "GENRA CHOP", "GENRA TECHNO"}; // (E_GENRA: GENRA CHOP since the Umbau 2026)

/** The name of a control on the panel of a known controller (else NOTE / CC / PC / SYSEX and the number). */
static std::string srcName(const Src& s, int devType) {
	if (devType == D_MIX) {
		if (s.kind == K_NOTE) {
			if (s.num >= 1 && s.num <= 24) {
				int ch = (s.num - 1) / 3 + 1, r = (s.num - 1) % 3;
				return string::f(r == 0 ? "MUTE %d" : r == 1 ? "SOLO+M %d" : "REC %d", ch);
			}
			if (s.num == 25) return "BANK <";
			if (s.num == 26) return "BANK >";
			if (s.num == 27) return "SOLO";
		}
		if (s.kind == K_CC) {
			for (int c = 0; c < 8; c++)
				if (s.num >= MIX_KNOB[c] && s.num <= MIX_KNOB[c] + 3)
					return s.num - MIX_KNOB[c] == 3 ? string::f("FADER %d", c + 1) : string::f("KNOB %d%c", c + 1, 'A' + s.num - MIX_KNOB[c]);
			if (s.num == 62) return "MASTER";
		}
	}
	if (devType == D_MPD) {
		if (s.kind == K_NOTE && s.num >= 36 && s.num < 36 + 48) {
			int p = s.num - 36;
			return p < 16 ? string::f("PAD %d", p + 1) : string::f("PAD %c%d", 'A' + p / 16, p % 16 + 1);
		}
		if (s.kind == K_CC)
			for (int i = 0; i < 6; i++)
				if (s.num == MPD_KNOB[i])
					return string::f("KNOB %d", i + 1);
	}
	if (devType == D_LPX) { // P = the Custom page (= the channel), R = the row from the bottom, then the column
		int ch = s.num / 128, n = s.num % 128;
		if (s.kind == K_NOTE && n >= 36 && n < 100)
			return string::f("P%d R%d·%d", ch + 1, (n - 36) / 8 + 1, (n - 36) % 8 + 1);
		if (s.kind == K_NOTE)
			return string::f("P%d NOTE %d", ch + 1, n);
		if (s.kind == K_CC)
			return string::f("P%d CC %d", ch + 1, n);
	}
	if (devType == D_MPK) {
		if (s.kind == K_CC && s.num >= 70 && s.num < 78)
			return string::f("KNOB %d", (int) s.num - 69);
		if (s.kind == K_NOTE)
			return string::f("PAD NOTE %d", (int) s.num);
	}
	if (devType == D_APC) { // R = the row from the bottom, then the column
		if (s.kind == K_NOTE && s.num >= 0 && s.num < 64)
			return string::f("R%d·%d", (int) s.num / 8 + 1, (int) s.num % 8 + 1);
		if (s.kind == K_NOTE && s.num >= 100 && s.num < 108)
			return string::f("BTN %d", (int) s.num - 99);
		if (s.kind == K_NOTE && s.num >= 112 && s.num < 120)
			return string::f("SIDE %d", (int) s.num - 111);
		if (s.kind == K_NOTE && s.num == 122)
			return "SHIFT";
		if (s.kind == K_CC && s.num >= 48 && s.num < 57)
			return string::f("FADER %d", (int) s.num - 47);
	}
	if (devType == D_LPM) {
		if (s.kind == K_NOTE && s.num >= 128) {
			int note = s.num % 128;
			return string::f("%s R%d·%d", s.num / 128 == MP_SONG ? "SONG" : s.num / 128 == MP_START ? "START" : "SPUR", note / 10, note % 10);
		}
		if (s.kind == K_NOTE && s.num >= 11 && s.num <= 88)
			return string::f("R%d·%d", (int) s.num / 10, (int) s.num % 10);
		if (s.kind == K_CC && s.num >= 91 && s.num <= 98)
			return string::f("TOP %d", (int) s.num - 90);
		if (s.kind == K_CC && s.num % 10 == 9 && s.num >= 19 && s.num <= 89)
			return string::f("SIDE %d", 9 - (int) s.num / 10);
	}
	std::string in = string::f("IN%d ", s.dev + 1);
	switch (s.kind) {
		case K_NOTE: return in + string::f("NOTE %d", (int) s.num);
		case K_CC: return in + string::f("CC %d", (int) s.num);
		case K_PC: return in + string::f("PC %d", (int) s.num);
		case K_SYSEX: return in + "SYSEX";
		default: return "";
	}
}

static std::string upperNoSpace(const std::string& s) {
	std::string o;
	for (char c : s)
		if (!std::isspace((unsigned char) c) && c != '-' && c != '_')
			o += (char) std::toupper((unsigned char) c);
	return o;
}

static int devTypeOfName(const std::string& name) {
	std::string n = upperNoSpace(name);
	if (n.find("MIDIMIX") != std::string::npos)
		return D_MIX;
	if (n.find("LPX") != std::string::npos || n.find("LAUNCHPADX") != std::string::npos)
		return D_LPX;
	if (n.find("MPKMINI") != std::string::npos)
		return D_MPK;
	if (n.find("APCMINI") != std::string::npos)
		return D_APC;
	if (n.find("LPMINI") != std::string::npos || n.find("LAUNCHPADMINI") != std::string::npos)
		return D_LPM;
	// the TheoryBoard's playing port, not TBOSS's second one for the editor
	if (n.find("THEORYBOARD") != std::string::npos && n.find("EDITOR") == std::string::npos && n.find("MIDIIN2") == std::string::npos &&
	    n.find("MIDIOUT2") == std::string::npos && n.find("PORT2") == std::string::npos)
		return D_THB;
	return D_OTHER;
}

/** A short name for a parameter: its name up to " (", upper case. */
static std::string shortParamName(engine::ParamQuantity* pq) {
	if (!pq)
		return "?";
	std::string n = pq->name;
	size_t b = n.find(" (");
	if (b != std::string::npos && b > 0)
		n = n.substr(0, b);
	n = string::uppercase(n);
	if (n.size() > 16)
		n = n.substr(0, 16);
	return n;
}

} // namespace mapx
using namespace mapx;

struct MapX : Module {
	enum ParamId { LEARN_PARAM, CLEAR_PARAM, UNDO_PARAM, PARAMS_LEN };
	enum InputId { INPUTS_LEN };
	enum OutputId { OUTPUTS_LEN };
	enum LightId { LEARN_LIGHT, LIGHTS_LEN };

	midi::InputQueue midiIn[NDEV];
	ParamHandle handles[MAXH];
	// the controllers' lights (UI thread): an output per place (the one belonging to its input), what was sent per
	// channel and note (status byte and velocity), when all were sent last (again every second: the page may have changed)
	midi::Output outs[NDEV];
	std::string outName[NDEV];
	std::string outPick[NDEV]; // the output chosen by hand in LIGHT (saved; empty: found from the input)
	bool outOk[NDEV] = {};     // the place's lights have an output (for LIGHT: NO OUT)
	double noDrawTime = -10.0; // a Custom 4 pad came but no SCHLAG DRAW of this package is in the rack
	uint16_t ledSent[NDEV][16][128];
	double ledFull[NDEV] = {};
	std::atomic<bool> isLpx[NDEV]; // the place is a Launchpad X: its messages carry the channel (set on the UI thread)
	// Launchpad Custom 4: the pads pressed (bit = note - 36), for the UI thread (SCHLAG DRAW)
	std::atomic<uint64_t> stepTaps{0};
	std::atomic<bool> isApc[NDEV];   // the place is an APC mini mk2 (set on the UI thread)
	std::atomic<int> apcPg[NDEV]; // its page: 0 the map, 1 BREAK's grid, 2 SCHLAG DRAW's steps (2.27.0)
	// the Launchpad Minis (10 Dec 2026): what their pads and buttons did (audio thread -> UI thread)
	std::atomic<bool> isLpm[NDEV];
	// the TheoryBoard (23 Dec 2026): what it does is the main plugin's (core/TheoryBoard.hpp); its place (-1: none)
	std::unique_ptr<theoryboard::Board> theory;
	std::atomic<int> theoryD{-1};
	bool theoryLight = true;
	int64_t theoryFrame = 0;
	struct MiniEv {
		uint8_t d, cc, num, on;
	};
	static const int MQ = 256;
	MiniEv mq[MQ];
	std::atomic<uint32_t> mqW{0}, mqR{0};
	std::atomic<int> lpmPg[NDEV]; // each Mini's page (MiniPage), set by its right column (audio thread), saved
	int miniHalf = 0;              // one Mini alone on STEPS: which 8 steps of the bar it shows
	bool progSent[NDEV] = {}; // Programmer mode sent to the place's output (then Live again when the module goes)
	bool progWant[NDEV] = {}; // the menu asks for it
	// the step sequencer (UI thread; mode, FOLLOW and the octaves saved)
	int miniMode = MM_DRUMS;
	int miniPage = 0;       // the bar on the pads (0..bars-1)
	bool miniFollow = true; // the pads go with the bar playing
	int miniOct[NUM_MINI_MODES] = {};
	int miniChop = 0;       // CHOP: the first chop of the rows (0, 8, …)
	bool miniSwap = false;  // the second Mini is steps 1-8
	struct Held {
		bool on = false;
		int s = 0;
	} held[8];
	struct MiniUndo {
		bool draw = false;
		int track = 0;
		std::shared_ptr<gx::Pattern> p;
		std::shared_ptr<schlagdraw::Grid> g;
	};
	std::vector<MiniUndo> miniUndo;
	std::unique_ptr<gx::Host> gxKeep;
	gx::Pattern gxP;
	uint32_t gxVer = 0;
	bool gxHave = false;
	double noGridTime = -10.0;
	int stepBase = 0; // the first step of the half shown (UI thread)

	// the table of the audio thread (two buffers; the UI thread fills the other one and swaps)
	Active act[2][MAXA];
	int actN[2] = {0, 0};
	std::atomic<int> cur{0};
	int seenCur = -1;
	bool down[MAXA] = {};
	int onceLeft[MAXH] = {};

	// the last message (for the display, LEARN and the selection)
	std::atomic<int> lastDev{-1}, lastKind{0}, lastNum{0}, lastCh{0}, lastVal{0};
	std::atomic<uint32_t> lastSeq{0};

	// the PRESET knobs (GENRA TECHNO map): the audio thread notes the knob's value, the UI thread loads the preset of the
	// instrument that follows the track. presetKey: the control (packed Src, -1: none)
	std::atomic<int64_t> presetKey[5];
	std::atomic<float> presetVal[5];
	std::atomic<uint32_t> presetSeq[5];
	uint32_t presetSeen[5] = {};

	// LINK (Ableton Link): the session (made on the UI thread when first switched on), what the audio thread reads
	mapxlink::Session* linkS = nullptr;
	std::atomic<mapxlink::Session*> linkA{nullptr};
	std::atomic<int> slotBpm{-1}, slotPlay{-1}, slotStop{-1}; // handles on the main module's BPM, PLAY, STOP
	std::atomic<int> runLight{-1};                          // the main module's light "running"
	std::atomic<float> linkTempo{0.f}, linkPhase{0.f};
	std::atomic<bool> linkPlaying{false};
	int linkCount = 0;
	float bpmSet = -1.f;      // the tempo MAP-X set last (a different one: turned by hand, to the others)
	bool prevLinkPlay = false, prevRun = false, linkKnown = false;
	int pulseSlot = -1, pulseLeft = 0;

	// saved
	std::vector<UserMap> users;
	int profile[NDEV] = {PF_AUTO, PF_AUTO, PF_AUTO, PF_AUTO, PF_AUTO};
	bool lightOn[NDEV] = {true, true, true, true, true};
	int engineSel = E_AUTO; // which ready-made map (right-click)
	bool autoPicked = false;
	bool linkOn = false, linkSS = true;
	int quantum = 4;

	// UI side
	std::vector<std::vector<UserMap>> undo;
	bool learnOn = false;
	bool dirty = true;

	MapX() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		configButton(LEARN_PARAM, "LEARN: move a control, then click a parameter (or the other way round)");
		configButton(CLEAR_PARAM, "CLEAR: the selected mapping (a control of the ready-made map: off / back on)");
		configButton(UNDO_PARAM, "UNDO: the last change of the own mappings");
		for (int i = 0; i < MAXH; i++) {
			handles[i].color = ACC;
			handles[i].text = "MAP-X";
			APP->engine->addParamHandle(&handles[i]);
		}
		for (int d = 0; d < NDEV; d++) {
			midiIn[d].setChannel(-1);
			isLpx[d].store(false);
			isApc[d].store(false);
			isLpm[d].store(false);
			lpmPg[d].store(MP_STEPS);
			apcPg[d].store(0);
			midicycle::add(&midiIn[d]);
		}
		if (theoryboard::maker())
			theory.reset(theoryboard::maker()());
		std::memset(ledSent, 0xff, sizeof(ledSent));
		for (int k = 0; k < 5; k++) {
			presetKey[k].store(-1);
			presetVal[k].store(0.f);
			presetSeq[k].store(0);
		}
	}

	static int64_t packSrc(const Src& s) { return ((int64_t) s.dev << 40) | ((int64_t) s.kind << 32) | (uint32_t) s.num; }

	~MapX() {
		for (int d = 0; d < NDEV; d++) {
			if (progSent[d] && outs[d].getDeviceId() >= 0) // the Mini back to its normal (Live) mode
				sendSysex(d, MINI_SYSEX_LIVE);
			midicycle::remove(&midiIn[d]);
		}
		linkA.store(nullptr);
		mapxlink::destroy(linkS);
		for (int i = 0; i < MAXH; i++)
			APP->engine->removeParamHandle(&handles[i]);
	}

	void onReset() override {
		users.clear();
		undo.clear();
		for (int d = 0; d < NDEV; d++)
			profile[d] = PF_AUTO, lightOn[d] = true;
		learnOn = false;
		linkOn = false;
		linkSS = true;
		quantum = 4;
		dirty = true;
	}

	// ---------------------------------------------------------------- audio thread
	engine::ParamQuantity* pqOf(int slot) {
		if (slot < 0 || slot >= MAXH)
			return nullptr;
		ParamHandle& h = handles[slot];
		Module* m = h.module;
		if (!m || h.paramId < 0 || h.paramId >= (int) m->paramQuantities.size())
			return nullptr;
		return m->paramQuantities[h.paramId];
	}

	void apply(int i, const Active& a, bool isCC, float v01, bool press, bool release) {
		engine::ParamQuantity* pq = pqOf(a.slot);
		if (!pq)
			return;
		float lo = pq->getMinValue(), hi = pq->getMaxValue();
		int mode = a.mode;
		if (mode == M_DIRECT && !isCC)
			mode = M_HOLD; // a button set to direct: on while held
		if (mode == M_DIRECT) {
			float x = lo + v01 * (hi - lo);
			if (pq->snapEnabled)
				x = std::round(x);
			pq->setValue(clamp(x, lo, hi));
			return;
		}
		// button ways: a CC is a button pressed above the middle
		bool p = press, r = release;
		if (isCC) {
			bool now = v01 >= 0.5f;
			p = now && !down[i];
			r = !now && down[i];
			down[i] = now;
		}
		switch (mode) {
			case M_ONCE:
				if (p) {
					pq->setValue(hi);
					onceLeft[a.slot] = std::max(1, (int) (APP->engine->getSampleRate() * 0.012f));
				}
				break;
			case M_TOGGLE:
				if (p)
					pq->setValue(pq->getValue() > (lo + hi) / 2 ? lo : hi);
				break;
			case M_HOLD:
				if (p)
					pq->setValue(hi);
				if (r)
					pq->setValue(lo);
				break;
			case M_STEP:
				if (p) {
					if (pq->snapEnabled) {
						int n = (int) std::round(hi - lo) + 1;
						int v = (int) std::round(pq->getValue() - lo);
						v = ((v + a.dir) % n + n) % n;
						pq->setValue(lo + v);
					} else {
						float x = pq->getValue() + a.dir * (hi - lo) * 0.1f;
						if (x > hi + 1e-4f) x = lo;
						if (x < lo - 1e-4f) x = hi;
						pq->setValue(clamp(x, lo, hi));
					}
				}
				break;
			default: break;
		}
	}

	void onMessage(int d, const midi::Message& msg, const Active* A, int n) {
		if (msg.bytes.empty())
			return;
		uint8_t st = msg.bytes[0];
		if (theory && d == theoryD.load(std::memory_order_relaxed)) {
			lastDev.store(d);
			return theory->midi(msg);
		}
		Src s;
		s.dev = d;
		float v01 = 0.f;
		bool press = false, release = false;
		int ch = st & 0x0f;
		bool lpmMap = false; // a Mini on SPUREN / SONG: its pad goes through the map below
		if (isLpm[d].load(std::memory_order_relaxed)) { // a Launchpad Mini (Programmer mode): the UI thread does the steps
			int hi = st >> 4;
			if (msg.bytes.size() < 3 || (hi != 0x8 && hi != 0x9 && hi != 0xb))
				return;
			bool on = hi != 0x8 && msg.bytes[2] > 0;
			int nn = msg.bytes[1];
			int pg = lpmPg[d].load(std::memory_order_relaxed);
			bool pad = hi != 0xb && lpxCell(nn) >= 0;
			int npg = d == virtD.load(std::memory_order_relaxed) ? NUM_MINI_PAGES : MP_START; // START: the Push only
			if (hi == 0xb && nn % 10 == 9 && nn >= 89 - 10 * (npg - 1) && nn <= 89) { // the right column's top keys: the page
				if (on)
					lpmPg[d].store((89 - nn) / 10);
				return;
			}
			if (pad && pg == MP_BREAK) { // BREAK PERFORM, as on the Launchpad's Custom 3
				if (breakgrid::Host* bh = breakgrid::Registry::get().first())
					bh->push(lpxCell(nn), on ? msg.bytes[2] : 0);
				return;
			}
			if (pad && pg == MP_KISTE) { // 16 Dec 2026: KISTE (bottom to top: navigation, pads and stems, …)
				if (kistegrid::Host* kh = kistegrid::Registry::get().first())
					kh->push(lpxCell(nn), on ? std::max(1, (int) msg.bytes[2]) : 0);
				return;
			}
			if (pad && (pg == MP_SPUREN || pg == MP_SONG || pg == MP_START))
				lpmMap = true;
		}
		if (isLpm[d].load(std::memory_order_relaxed) && !lpmMap) {
			int hi = st >> 4;
			bool on = hi != 0x8 && msg.bytes[2] > 0;
			uint32_t w = mqW.load(std::memory_order_relaxed);
			if (w - mqR.load(std::memory_order_acquire) < (uint32_t) MQ) {
				mq[w % MQ] = {(uint8_t) d, (uint8_t) (hi == 0xb), msg.bytes[1], (uint8_t) on};
				mqW.store(w + 1, std::memory_order_release);
			}
			if (on) {
				lastDev.store(d);
				lastKind.store(hi == 0xb ? K_CC : K_NOTE);
				lastNum.store(msg.bytes[1]);
				lastCh.store(ch);
				lastVal.store(msg.bytes[2]);
				lastSeq.fetch_add(1);
			}
			return;
		}
		bool lpx = isLpx[d].load(std::memory_order_relaxed);
		if (lpx && ch == BREAK_CH && st >> 4 == 0xa && msg.bytes.size() >= 3 && lpxCell(msg.bytes[1]) >= 0) { // 2.43.0 its pressure
			if (breakgrid::Host* bh = breakgrid::Registry::get().first())
				bh->touch(lpxCell(msg.bytes[1]), msg.bytes[2]);
			return;
		}
		int chOff = lpx ? lpxPageOf(ch) * 128 : 0; // Launchpad: the Custom page (Custom 1 on channel 6)
		switch (st >> 4) {
			case 0x9:
			case 0x8: {
				if (msg.bytes.size() < 3)
					return;
				s.kind = K_NOTE;
				s.num = msg.bytes[1] + chOff;
				if (lpmMap)
					s.num = miniMapNum(lpmPg[d].load(std::memory_order_relaxed), msg.bytes[1]);
				bool on = (st >> 4) == 0x9 && msg.bytes[2] > 0;
				press = on;
				release = !on;
				v01 = on ? 1.f : 0.f;
				// Launchpad Custom 4: a step of SCHLAG DRAW (the UI thread does it)
				if (lpx && ch == STEP_CH && msg.bytes[1] >= 36 && msg.bytes[1] < 100) {
					if (on)
						stepTaps.fetch_or(1ull << (msg.bytes[1] - 36));
				}
				// BREAK PERFORM: Launchpad Custom 3 (channel 1, notes 11-88), APC page 2 (its top scene button switches)
				if (lpx && ch == BREAK_CH && lpxCell(msg.bytes[1]) >= 0) {
					if (breakgrid::Host* bh = breakgrid::Registry::get().first())
						bh->push(lpxCell(msg.bytes[1]), on ? msg.bytes[2] : 0);
					return;
				}
				if (isApc[d].load(std::memory_order_relaxed)) {
					if (chop && (msg.bytes[1] == APC_PAGE_NOTE || msg.bytes[1] == APC_PAGE3_NOTE)) {
						int want = msg.bytes[1] == APC_PAGE_NOTE ? 1 : 2;
						if (on)
							apcPg[d].store(apcPg[d].load() == want ? 0 : want);
						return;
					}
					int pg = apcPg[d].load(std::memory_order_relaxed);
					if (pg == 1 && msg.bytes[1] < 64) {
						if (breakgrid::Host* bh = breakgrid::Registry::get().first())
							bh->push(msg.bytes[1], on ? msg.bytes[2] : 0);
						return;
					}
					if (pg == 2 && msg.bytes[1] < 64) { // a step of SCHLAG DRAW (from the bottom left, as Custom 4)
						if (on)
							stepTaps.fetch_or(1ull << msg.bytes[1]);
						return;
					}
				}
			} break;
			case 0xb:
				if (msg.bytes.size() < 3)
					return;
				s.kind = K_CC;
				s.num = msg.bytes[1] + chOff;
				v01 = msg.bytes[2] / 127.f;
				break;
			case 0xc:
				if (msg.bytes.size() < 2)
					return;
				s.kind = K_PC;
				s.num = msg.bytes[1];
				press = true;
				v01 = 1.f;
				break;
			case 0xf:
				if (st != 0xf0)
					return; // clock, start, stop …: not a control
				{
					uint32_t h = 2166136261u; // FNV-1a over the bytes
					for (uint8_t b : msg.bytes)
						h = (h ^ b) * 16777619u;
					s.kind = K_SYSEX;
					s.num = (int32_t) (h & 0x7fffffff);
					press = true;
					v01 = 1.f;
					ch = -1;
				}
				break;
			default: return;
		}
		// note-offs of an unmapped note are not news for the display (a pad sends both)
		if (!(s.kind == K_NOTE && release)) {
			lastDev.store(d);
			lastKind.store(s.kind);
			lastNum.store(s.num);
			lastCh.store(ch);
			lastVal.store((int) std::round(v01 * 127.f));
			lastSeq.fetch_add(1);
		}
		for (int i = 0; i < n; i++)
			if (A[i].src.same(s))
				apply(i, A[i], s.kind == K_CC, v01, press, release);
		if (s.kind == K_CC) {
			int64_t key = packSrc(s);
			for (int k = 0; k < 5; k++)
				if (presetKey[k].load(std::memory_order_relaxed) == key) {
					presetVal[k].store(v01);
					presetSeq[k].fetch_add(1);
				}
		}
	}

	/** Audio thread: a button of the main module held for 80 ms (its panel reads it where it is drawn). */
	void pulse(int slot, float sr) {
		if (pulseSlot >= 0 && pulseSlot != slot)
			if (engine::ParamQuantity* pq = pqOf(pulseSlot))
				pq->setValue(pq->getMinValue());
		engine::ParamQuantity* pq = pqOf(slot);
		if (!pq)
			return;
		pq->setValue(pq->getMaxValue());
		pulseSlot = slot;
		pulseLeft = std::max(1, (int) (sr * 0.08f));
	}

	/** Audio thread, every 32 frames: Ableton Link and the main module (tempo both ways, start and stop). */
	void linkStep(const ProcessArgs& args) {
		mapxlink::Session* s = linkA.load(std::memory_order_acquire);
		if (!s) {
			linkKnown = false;
			return;
		}
		double q = quantum;
		mapxlink::Frame f = mapxlink::capture(s, q);
		linkTempo.store((float) f.tempo);
		linkPhase.store((float) f.phase);
		linkPlaying.store(f.playing);
		// tempo
		engine::ParamQuantity* bq = pqOf(slotBpm.load());
		if (bq) {
			float bpm = bq->getValue();
			if (bpmSet >= 0.f && std::fabs(bpm - bpmSet) > 0.01f) { // turned in the rack: to the others
				mapxlink::setTempo(s, bpm);
				bpmSet = bpm;
			} else {
				float want = clamp((float) f.tempo, bq->getMinValue(), bq->getMaxValue());
				if (bq->snapEnabled)
					want = std::round(want);
				if (std::fabs(bpm - want) > 0.01f)
					bq->setValue(want);
				bpmSet = bq->getValue();
			}
		}
		// start and stop (Live's "Start Stop Sync")
		ParamHandle* h = nullptr;
		int sp = slotPlay.load();
		if (sp >= 0 && sp < MAXH)
			h = &handles[sp];
		int rl = runLight.load();
		bool canRun = linkSS && h && h->module && rl >= 0 && rl < (int) h->module->lights.size();
		if (!canRun) {
			linkKnown = false;
			return;
		}
		bool run = h->module->lights[rl].getBrightness() > 0.5f;
		if (!linkKnown) {
			linkKnown = true;
			prevLinkPlay = f.playing;
			prevRun = run;
			return;
		}
		if (f.playing != prevLinkPlay) { // the others started or stopped
			if (f.playing && !run)
				pulse(sp, args.sampleRate);
			if (!f.playing && run)
				pulse(slotStop.load(), args.sampleRate);
		} else if (run != prevRun && run != f.playing) // started or stopped in the rack: to the others
			mapxlink::setPlaying(s, run, q);
		prevLinkPlay = f.playing;
		prevRun = run;
	}

	void process(const ProcessArgs& args) override {
		int c = cur.load();
		if (c != seenCur) {
			seenCur = c;
			std::fill(std::begin(down), std::end(down), false);
		}
		const Active* A = act[c];
		int n = actN[c];
		for (int d = 0; d < NDEV; d++) {
			midi::Message msg;
			while (midiIn[d].tryPop(&msg, args.frame))
				onMessage(d, msg, A, n);
		}
		{ // MAP-PUSH's Push 2 as a Mini
			int vd = virtD.load(std::memory_order_relaxed);
			uint32_t pm;
			while (pushbus::bus().pop(pm))
				if (vd >= 0) {
					midi::Message msg;
					msg.setSize(3);
					msg.bytes[0] = pm & 0xff, msg.bytes[1] = (pm >> 8) & 0x7f, msg.bytes[2] = (pm >> 16) & 0x7f;
					onMessage(vd, msg, A, n);
				}
		}
		for (int i = 0; i < MAXH; i++)
			if (onceLeft[i] > 0 && --onceLeft[i] == 0)
				if (engine::ParamQuantity* pq = pqOf(i))
					pq->setValue(pq->getMinValue());
		if (pulseLeft > 0 && --pulseLeft == 0) {
			if (engine::ParamQuantity* pq = pqOf(pulseSlot))
				pq->setValue(pq->getMinValue());
			pulseSlot = -1;
		}
		if (++linkCount >= 32) {
			linkCount = 0;
			linkStep(args);
		}
		lights[LEARN_LIGHT].setBrightness(learnOn ? 1.f : 0.f);
	}

	// ---------------------------------------------------------------- UI thread
	struct Row {
		Src src;
		std::string from, to, mode;
		bool user = false, off = false, free = false, taken = false;
		int userIdx = -1;     // the own mapping (users[]), -1: the ready-made map
		int presetIdx = -1;   // the entry of the ready-made map, -1: none
	};
	std::vector<Row> rows;
	int devType[NDEV] = {D_OTHER, D_OTHER, D_OTHER, D_OTHER, D_OTHER};
	int64_t genraId = -1;
	bool genraFound = false;
	int64_t loopId = -1;   // the looper SCHLEIFE (Launchpad Custom 2)
	int64_t ablaufId = -1; // GENRA TECHNO ABLAUF (old patches)
	int64_t schlagId = -1; // SCHLAG (MPK mini's knobs)
	int64_t drawId = -1;   // SCHLAG DRAW (Launchpad Custom 4)
	int64_t fxId = -1;     // FX of this package (APC: its DJ pads)
	bool techno = false;   // genraId is a GENRA TECHNO: its map (TECHNO())
	bool chop = false;     // genraId is a GENRA CHOP: its map (CHOPMAP())
	/** The param of an entry on its module (ABLAUF's: on GENRA TECHNO's page SONG). */
	static int targetParam(const PEntry& e) { return e.target == T_ABLAUF ? X_SONG + e.param : e.param; }
	/** The module an entry of the ready-made map goes to (-1: not in the rack; T_FOLLOW: no parameter handle). */
	int64_t targetId(int target) const {
		switch (target) {
			case T_LOOP: return loopId;
			case T_ABLAUF: return techno ? genraId : -1;
			case T_FOLLOW: return -1;
			case T_SCHLAG: return schlagId;
			case T_FX: return fxId;
			default: return genraId;
		}
	}
	const std::vector<PEntry>& table() const { return chop ? CHOPMAP() : techno ? TECHNO() : PRESET(); }

	/** The place the ready-made map of this controller listens to (-1: none). */
	int devOfType(int type) {
		for (int d = 0; d < NDEV; d++)
			if (devType[d] == type && live(d))
				return d;
		return -1;
	}

	// MAP-PUSH (17 Dec 2026): the Push 2 as a virtual Launchpad Mini on a free place (-1: none). UI thread sets it.
	std::atomic<int> virtD{-1};
	bool pushAlive() const { return system::getTime() - pushbus::bus().alive.load() < 1.5; }
	/** The place has a controller: a MIDI input, or MAP-PUSH's Push 2. */
	bool live(int d) { return d == virtD.load() || midiIn[d].getDeviceId() >= 0; }

	std::string deviceName(int d) {
		if (d == virtD.load())
			return "PUSH 2 (MAP-PUSH)";
		int id = midiIn[d].getDeviceId();
		if (id < 0)
			return "";
		return midiIn[d].getDeviceName(id);
	}
	/** The ready-made map of a place: chosen, or (AUTO) from the device's name. */
	int typeOf(int d) {
		if (d == virtD.load())
			return D_LPM;
		if (profile[d] == PF_AUTO)
			return devTypeOfName(deviceName(d));
		return PROFILE_TYPE[clamp(profile[d], 0, NUM_PROFILES - 1)];
	}

	int findUser(const Src& s) const {
		for (int i = 0; i < (int) users.size(); i++)
			if (users[i].src.same(s))
				return i;
		return -1;
	}

	static bool isChop(Module* m) {
		return m && m->model && m->model->plugin && m->model->plugin->slug == "GenraChop" && m->model->slug == "GenraChop";
	}
	static bool isTechno(Module* m) {
		return m && m->model && m->model->plugin && m->model->plugin->slug == "GenraTechno" && m->model->slug == "GenraTechno";
	}
	template <typename F>
	int64_t findModule(int64_t was, F is) {
		if (was >= 0 && is(APP->engine->getModule(was)))
			return was;
		for (int64_t id : APP->engine->getModuleIds())
			if (is(APP->engine->getModule(id)))
				return id;
		return -1;
	}

	/** The instrument that follows GENRA TECHNO's track k (Follow GENRA, without a cable), nullptr: none. */
	follow::Host* follower(int k) {
		Module* g = genraId >= 0 ? APP->engine->getModule(genraId) : nullptr;
		if (!g || k < 0 || k >= 5)
			return nullptr;
		for (int64_t id : APP->engine->getModuleIds()) {
			Module* m = APP->engine->getModule(id);
			follow::Host* h = m ? follow::host(m) : nullptr;
			if (h && h->follows && h->fol.genra.to.load() == g && h->fol.track.load() == X_TO_FOLLOW[k])
				return h;
		}
		return nullptr;
	}

	/** UI thread: a PRESET knob moved: its share of the follower's preset list. */
	void presetStep() {
		for (int k = 0; k < 5; k++) {
			uint32_t q = presetSeq[k].load();
			if (q == presetSeen[k])
				continue;
			presetSeen[k] = q;
			follow::Host* h = follower(k);
			int n = h ? h->hostPresetCount() : 0;
			if (n <= 0)
				continue;
			int i = clamp((int) std::round(presetVal[k].load() * (n - 1)), 0, n - 1);
			if (i != h->hostPresetCurrent())
				h->hostPresetLoad(i);
		}
	}

	/** Binds a handle to (module, param): one already on it, else a free one. -1: none free / taken by another. */
	int bind(int64_t moduleId, int paramId, bool overwrite, std::vector<bool>& used) {
		for (int i = 0; i < MAXH; i++)
			if (handles[i].moduleId == moduleId && handles[i].paramId == paramId) {
				used[i] = true;
				return i;
			}
		for (int i = 0; i < MAXH; i++)
			if (!used[i] && handles[i].moduleId < 0) {
				APP->engine->updateParamHandle(&handles[i], moduleId, paramId, overwrite);
				if (handles[i].moduleId < 0)
					return -1; // another mapper holds it
				used[i] = true;
				return i;
			}
		return -1;
	}

	// ---------------------------------------------------------------- the controllers' lights
	/** The output of place d: the one that belongs to its input (Windows "MIDIIN2 (LPX MIDI)" > "MIDIOUT2 (LPX MIDI)",
	 *  Mac "... In" > "... Out"), else the first output of the same kind of controller. */
	/** A name without what tells inputs from outputs and without the number Rack adds on Windows ("... 2"). */
	/** A port's name without the number Rack adds on Windows ("APC mini mk2 6" -> "APC mini mk2"): it moves when a
	 *  device is plugged in or out (11 Dec 2026). */
	static std::string noNum(std::string n) {
		while (!n.empty()) {
			size_t sp = n.find_last_of(' ');
			if (sp == std::string::npos || sp + 1 >= n.size())
				break;
			bool num = true;
			for (size_t i = sp + 1; i < n.size(); i++)
				num &= std::isdigit((unsigned char) n[i]) != 0;
			if (!num)
				break;
			n.erase(sp);
		}
		return n;
	}
	static std::string normPort(std::string n) {
		n = string::uppercase(n);
		while (!n.empty() && (std::isdigit((unsigned char) n.back()) || n.back() == ' ')) {
			size_t sp = n.find_last_of(' ');
			if (sp == std::string::npos)
				break;
			bool num = true;
			for (size_t i = sp + 1; i < n.size(); i++)
				num &= std::isdigit((unsigned char) n[i]) != 0;
			if (!num)
				break;
			n.erase(sp);
		}
		for (const char* w : {"MIDIIN", "MIDIOUT", " IN", " OUT", "INPUT", "OUTPUT"}) {
			size_t p;
			while ((p = n.find(w)) != std::string::npos)
				n.erase(p, strlen(w));
		}
		return n;
	}
	bool outFor(int d) {
		outOk[d] = false;
		int inId = midiIn[d].getDeviceId();
		if (inId < 0)
			return false;
		std::string inName = midiIn[d].getDeviceName(inId);
		std::string key = inName + "|" + outPick[d];
		if (outs[d].getDriverId() != midiIn[d].getDriverId())
			outs[d].setDriverId(midiIn[d].getDriverId());
		if (outs[d].getDeviceId() >= 0 && outName[d] == key)
			return outOk[d] = true;
		int type = devTypeOfName(inName);
		int best = -1, bestScore = -1;
		if (type == D_LPM && outPick[d].empty()) {
			// two Minis have the same port names (Rack only adds a number): the output of the same rank as the input
			std::string k = normPort(inName);
			int rank = 0;
			for (int id : midiIn[d].getDeviceIds()) {
				if (id == inId)
					break;
				if (normPort(midiIn[d].getDeviceName(id)) == k)
					rank++;
			}
			int i = 0;
			for (int id : outs[d].getDeviceIds())
				if (normPort(outs[d].getDeviceName(id)) == k) {
					if (i == rank) {
						best = id, bestScore = 99;
						break;
					}
					i++;
				}
		}
		for (int id : outs[d].getDeviceIds()) {
			if (bestScore >= 99)
				break;
			std::string on = outs[d].getDeviceName(id);
			int score = -1;
			if (!outPick[d].empty())
				score = on == outPick[d] ? 9 : noNum(on) == noNum(outPick[d]) ? 8 : -1;
			else if (normPort(on) == normPort(inName))
				score = 5;
			else if (type != D_OTHER && devTypeOfName(on) == type) {
				std::string u = upperNoSpace(on);
				bool second = u.find("MIDIOUT2") != std::string::npos || u.find("(PORT2)") != std::string::npos;
				bool daw = u.find("DAW") != std::string::npos;
				score = type == D_LPX ? (second ? 4 : daw ? 1 : 2) : (second ? 1 : 2);
			}
			if (score > bestScore)
				bestScore = score, best = id;
		}
		if (best < 0)
			return false;
		outs[d].setDeviceId(best);
		outs[d].setChannel(-1); // each message keeps its own channel
		outName[d] = key;
		std::memset(ledSent[d], 0xff, sizeof(ledSent[d]));
		ledFull[d] = 0.0;
		return outOk[d] = outs[d].getDeviceId() >= 0;
	}
	/** The name of the output the place's lights go to ("" none). */
	std::string outInUse(int d) {
		int id = outs[d].getDeviceId();
		return outOk[d] && id >= 0 ? outs[d].getDeviceName(id) : "";
	}
	/** A light: a note on with this status byte (channel) and velocity (colour); sent when it changed or every second. */
	void led(int d, uint8_t status, uint8_t note, uint8_t vel, bool full) {
		uint16_t v = (uint16_t) ((status << 8) | vel);
		int ch = status & 0x0f;
		if (note > 127 || (!full && ledSent[d][ch][note] == v))
			return;
		ledSent[d][ch][note] = v;
		if (d == virtD.load()) { // MAP-PUSH's Push 2: the lights go to the bus
			int hi = status >> 4;
			pushbus::Bus& b = pushbus::bus();
			if (hi == 0x9 || hi == 0x8)
				b.led[0][note].store(hi == 0x8 ? 0 : vel);
			else if (hi == 0xb)
				b.led[1][note].store(vel);
			b.ledVer.fetch_add(1);
			return;
		}
		midi::Message msg;
		msg.setSize(3);
		msg.bytes[0] = status;
		msg.bytes[1] = note;
		msg.bytes[2] = vel;
		outs[d].sendMessage(msg);
	}
	void sendSysex(int d, const uint8_t* b) {
		midi::Message msg;
		msg.setSize(9);
		for (int i = 0; i < 9; i++)
			msg.bytes[i] = b[i];
		outs[d].sendMessage(msg);
	}

	// ---------------------------------------------------------------- the Launchpad Minis: a step sequencer
	/** Which Mini a place is: 0 steps 1-8, 1 steps 9-16 (the first Mini in the places is 1-8; swapped by the menu). */
	int miniSide(int d) const {
		int n = 0;
		for (int k = 0; k < d; k++)
			if (devType[k] == D_LPM)
				n++;
		return std::min(1, n) ^ (miniSwap ? 1 : 0);
	}
	/** How many Minis show STEPS (2: 16 steps; 1: 8 steps, the half chosen). */
	int miniStepsCount() {
		int n = 0;
		for (int k = 0; k < NDEV; k++)
			if (devType[k] == D_LPM && live(k) && lpmPg[k].load() == MP_STEPS)
				n++;
		return n;
	}
	/** Which 8 steps of the bar a Mini on STEPS shows: its side (both on STEPS), else the half chosen. */
	int miniStepSide(int d) { return miniStepsCount() >= 2 ? miniSide(d) : miniHalf; }
	/** The track of the pattern a mode edits (GRID's tracks of the package). */
	int miniTrack(int mode) const {
		static const int CH[NUM_MINI_MODES] = {0, 1, 2, 3, 4}, TX[NUM_MINI_MODES] = {0, 1, 3, 4, 2};
		return (techno ? TX : CH)[clamp(mode, 0, NUM_MINI_MODES - 1)];
	}
	gx::Host* gridHost() {
		Module* g = genraId >= 0 ? APP->engine->getModule(genraId) : nullptr;
		if (!g) {
			gxKeep.reset();
			gxHave = false;
			return nullptr;
		}
		gx::Host* h = gx::attach(this, genraId, gxKeep);
		if (!h) {
			gxHave = false;
			return nullptr;
		}
		if (h->pull(gxP, gxVer, !gxHave))
			gxHave = true;
		return gxHave ? h : nullptr;
	}
	/** Bars on the pads: DRUMS SCHLAG DRAW's length, else the main module's BARS. */
	int miniBars(schlagdraw::SchlagDraw* dm, gx::Host* h) const {
		if (miniMode == MM_DRUMS)
			return dm ? dm->lenBars : 1;
		return h ? clamp(h->bars(), 1, 4) : 1;
	}
	/** The bar of the pattern a page shows (BARS 2 plays bar 1 and bar 4). */
	static int barOfPage(int page, int bars) { return bars == 2 ? (page == 0 ? 0 : 3) : page; }
	/** The page that plays (-1: stopped) and the step of the pattern that plays (-1). */
	int miniPlaying(schlagdraw::SchlagDraw* dm, gx::Host* h, int bars, int& step) const {
		step = -1;
		if (miniMode == MM_DRUMS) {
			int i = dm ? dm->playIdx.load() : -1;
			if (i < 0)
				return -1;
			step = i;
			return i / 16;
		}
		float p = h ? h->pos() : -1.f;
		if (p < 0.f)
			return -1;
		int sp = (int) p;
		int pg = (sp / 16) % bars;
		step = barOfPage(pg, bars) * 16 + sp % 16;
		return pg;
	}
	/** The rows of a note track (top first): eight tones of the key from its root, OCTAVE up / down. */
	void miniPitches(gx::Host* h, int t, int out[8]) const {
		int base = 24 + (int) std::round(gx::pack().pitchBase[t] * 72.f) + 12 * miniOct[miniMode];
		int root = h ? h->keyRoot() : 0;
		int n = base;
		while (((n % 12) + 12) % 12 != root)
			n++;
		int k = 7;
		for (int guard = 0; k >= 0 && guard < 48; n++, guard++)
			if (!h || h->inScale(n))
				out[k--] = clamp(n, 0, 127);
		for (; k >= 0; k--)
			out[k] = clamp(n++, 0, 127);
	}
	void miniPushUndo(schlagdraw::SchlagDraw* dm, int t) {
		MiniUndo u;
		if (miniMode == MM_DRUMS) {
			if (!dm)
				return;
			u.draw = true;
			u.g = std::make_shared<schlagdraw::Grid>(dm->g);
		} else {
			u.track = t;
			u.p = std::make_shared<gx::Pattern>(gxP);
		}
		miniUndo.push_back(u);
		if (miniUndo.size() > 32)
			miniUndo.erase(miniUndo.begin());
	}
	void miniDoUndo() {
		if (miniUndo.empty())
			return;
		MiniUndo u = miniUndo.back();
		miniUndo.pop_back();
		if (u.draw) {
			if (schlagdraw::SchlagDraw* dm = drawModule())
				dm->g = *u.g;
		} else if (gx::Host* h = gridHost()) {
			gxP = *u.p;
			h->push(gxP);
		}
	}
	/** UI thread: the Minis' pads and buttons. */
	void miniStep() {
		uint32_t r = mqR.load(std::memory_order_relaxed), w = mqW.load(std::memory_order_acquire);
		if (r == w)
			return;
		schlagdraw::SchlagDraw* dm = drawModule();
		gx::Host* h = miniMode == MM_DRUMS ? nullptr : gridHost();
		for (; r != w; r++) {
			MiniEv e = mq[r % MQ];
			int d = e.d;
			if (d < 0 || d >= NDEV || devType[d] != D_LPM)
				continue;
			int side = miniSide(d);
			int bars = miniBars(dm, h);
			bool alone = miniStepsCount() < 2;
			if (!e.cc) {
				side = miniStepSide(d);
				int row = 8 - e.num / 10, col = e.num % 10 - 1; // row from the top
				if (row < 0 || row > 7 || col < 0 || col > 7)
					continue;
				int page = clamp(miniPage, 0, bars - 1);
				if (miniMode == MM_DRUMS) {
					if (!e.on)
						continue;
					if (!dm) {
						noDrawTime = system::getTime();
						continue;
					}
					miniPushUndo(dm, 0);
					dm->tap(row, (page * 16 + side * 8 + col) % dm->len());
					continue;
				}
				int s = barOfPage(page, bars) * 16 + side * 8 + col;
				if (!e.on) {
					if (held[row].on && held[row].s == s)
						held[row].on = false;
					continue;
				}
				if (!h) {
					noGridTime = system::getTime();
					continue;
				}
				int t = miniTrack(miniMode);
				int val;
				if (miniMode == MM_CHOP) {
					val = miniChop + row;
					if (val >= h->slots())
						continue;
				} else {
					int pr[8];
					miniPitches(h, t, pr);
					val = pr[row];
				}
				miniPushUndo(dm, t);
				if (held[row].on && s > held[row].s) { // a long note: from the pad held to this one
					gx::padEdit(h, gxP, t, held[row].s, val, s - held[row].s + 1);
					held[row].on = false;
				} else {
					gx::padEdit(h, gxP, t, s, val, 0);
					held[row].on = true;
					held[row].s = s;
				}
				continue;
			}
			if (!e.on)
				continue;
			int n = e.num;
			if (n >= 91 && n <= 98) {
				int b = n - 91;
				if (side == 0) {
					if (b == 0 || b == 1) { // ▲ ▼: the octave / the next eight chops
						int dir = b == 0 ? 1 : -1;
						if (miniMode == MM_CHOP) {
							int maxC = h ? std::max(0, h->slots() - 1) / 8 * 8 : 8;
							miniChop = clamp(miniChop + 8 * dir, 0, maxC);
						} else if (miniMode != MM_DRUMS)
							miniOct[miniMode] = clamp(miniOct[miniMode] + dir, -3, 3);
					} else if (b == 2 || b == 3) { // ◀ ▶: the bar (one Mini alone on STEPS: the half bar)
						miniFollow = false;
						int dir = b == 2 ? -1 : 1;
						if (alone) {
							int idx = clamp(miniPage * 2 + miniHalf + dir, 0, 2 * bars - 1);
							miniPage = idx / 2;
							miniHalf = idx % 2;
						} else
							miniPage = clamp(miniPage + dir, 0, bars - 1);
					} else
						miniSetMode(b - 4); // DRUMS BASS MELODY PADS
				} else {
					if (b <= 3) { // T1-T4 (one Mini alone on STEPS: the bar's key again = its other half)
						if (b < bars) {
							miniFollow = false;
							if (alone && b == miniPage)
								miniHalf ^= 1;
							else {
								miniPage = b;
								miniHalf = 0;
							}
						}
					} else if (b == 4)
						miniFollow = !miniFollow;
					else if (b == 5)
						miniSetMode(MM_CHOP);
					else if (b == 6) { // CLEAR: the drawing (DRUMS) / the track's notes
						if (miniMode == MM_DRUMS) {
							if (dm) {
								miniPushUndo(dm, 0);
								dm->clearAll();
							}
						} else if (h) {
							int t = miniTrack(miniMode);
							miniPushUndo(dm, t);
							gx::padClear(h, gxP, t);
						}
					} else if (b == 7)
						miniDoUndo();
				}
				h = miniMode == MM_DRUMS ? nullptr : gridHost();
				continue;
			}
		}
		mqR.store(r, std::memory_order_release);
	}
	void miniSetMode(int m) {
		miniMode = clamp(m, 0, NUM_MINI_MODES - 1);
		for (Held& x : held)
			x.on = false;
	}
	/** A light of the main module: 0 off, 1 half, 2 on (as the Launchpad reads it). */
	static int lightState(Module* g, int light) {
		if (!g || light < 0 || light >= (int) g->lights.size())
			return 0;
		float v = g->lights[light].getBrightness();
		return v > 0.75f ? 2 : v > 0.25f ? 1 : 0;
	}
	/** GENRA CHOP on a Mini: the colour of a pad of SPUREN / SONG (row from the bottom). Novation's palette: the base is
	 *  bright, base + 2 dim. Tracks: DRUMS violet, BASS green, MELODY cyan, PADS pink, CHOP yellow (GENRA's). */
	uint8_t miniPageCol(int pg, int row, int col, Module* g, gx::Host* hs) { return chop ? chopPageCol(pg, row, col, g, hs) : 0; }
	/** The same for GENRA CHOP, without a MAP-X (MAP-PUSH, 17 Dec 2026). */
	static uint8_t chopPageCol(int pg, int row, int col, Module* g, gx::Host* hs, const int* parts = nullptr) {
		static const uint8_t TR[5] = {49, 21, 37, 57, 13};
		static const uint8_t PART[6] = {37, 21, 13, 49, 57, 5}; // INTRO VERSE HOOK BRIDGE BREAK OUTRO
		const uint8_t NEUT = 1, RED = 5, YEL = 13, GRN = 21, ORG = 9, BLU = 45, MAG = 53, WHT = 3, SKY = 41;
		auto dim = [](uint8_t c) { return (uint8_t) (c + 2); };
		auto st = [&](int light) { return lightState(g, light); };
		if (pg == MP_SPUREN) {
			if (row == 0) {
				switch (col) {
					case 0: return st(CL_RUN) == 2 ? GRN : dim(GRN);       // PLAY
					case 1: return dim(GRN);                               // STOP
					case 3: return st(CL_LOCKCH) == 2 ? YEL : dim(YEL);    // LOCK CHORDS
					case 4: return ORG;                                    // NEW ALL
					case 5: return st(CL_PAGE) == 2 ? BLU : dim(BLU);      // MAIN/SONG
					case 6: return st(CL_REC) == 2 ? RED : dim(RED);       // REC
					default: return NEUT;                                  // UNDO, SAMPLE
				}
			}
			if (row == 1 && col < 5)
				return TR[col];                                            // NEW per track
			if (row == 1 && col == 5)
				return st(CL_LOCKALL) == 2 ? YEL : dim(YEL);               // LOCK ALL
			if (row == 2 && col < 5)
				return st(CL_MUTE + col) == 2 ? RED : dim(TR[col]);        // MUTE
			if (row == 3 && col < 5)
				return st(CL_TLOCK + col) == 2 ? YEL : dim(TR[col]);       // LOCK
			if (row == 4 && col < 4)
				return dim(TR[col]);                                       // CLEAR
			if (row == 5 && col < 4)
				return 57;                                                 // WARP, WARP x2, WARP /2, LOOP
			return 0;
		}
		// SONG
		if (col >= 4 && row < 4) { // the 16 pattern pads: the colour of their part (an original orange)
			int i = row * 4 + (col - 4);
			int s = st(CL_SPAD + i);
			int part = hs ? hs->padPart(i) : parts ? parts[i] : -3;
			if (part == -3) // unknown: as on the Launchpad
				return s == 2 ? YEL : s == 1 ? dim(YEL) : 0;
			if (part == -2)
				return s == 2 ? WHT : 0;
			uint8_t b = part < 0 ? ORG : PART[clamp(part, 0, 5)];
			return s == 2 ? b : dim(b);
		}
		// 14 Dec 2026: the parts bottom left (where SCHLEIFE was), the edit keys one row higher
		if (row == 3 && col < 4)
			return PART[col];                                          // VAR INTRO VERSE HOOK BRIDGE
		if (row == 2 && col < 4) {
			if (col < 2) return PART[4 + col];                         // VAR BREAK OUTRO
			return col == 2 ? WHT : NEUT;                              // MAKE SONG, GO
		}
		if (row == 1 && col == 0)
			return st(CL_RUN) == 2 ? GRN : dim(GRN);                    // PLAY (17 Dec 2026)
		if (row == 1 && col == 1)
			return dim(GRN);                                           // STOP
		if (row == 6) { // INSERT DELETE MIDI CLEAR CLR ALL UNDO
			if (col == 3 || col == 4) return RED;
			if (col == 5) return SKY;
			return col < 3 ? NEUT : 0;
		}
		if (row == 7) {
			if (col < 4) return st(CL_SBANK + col) == 2 ? BLU : dim(BLU);  // banks
			if (col == 4) return st(CL_SMODE) == 2 ? MAG : dim(MAG);       // PATT/SONG
			if (col == 6) return st(CL_SLOOP) == 2 ? MAG : dim(MAG);       // SONG LOOP
		}
		return 0;
	}
	/** UI thread: the Mini's lights. */
	void ledsMini(int d, Module* g, bool full) {
		// Programmer mode: only when asked (right-click). Sent by itself at the start, the SysEx stopped all MIDI of Rack on
		// Bastian's Windows (no lights, no input from any controller; 10 Dec 2026). By hand: hold Session, Programmer.
		if (progWant[d]) {
			progWant[d] = false;
			sendSysex(d, MINI_SYSEX_PROG);
			progSent[d] = true;
			std::memset(ledSent[d], 0xff, sizeof(ledSent[d]));
			full = true;
		}
		int side = miniSide(d);
		int pg = clamp(lpmPg[d].load(), 0, NUM_MINI_PAGES - 1);
		schlagdraw::SchlagDraw* dm = drawModule();
		// 12 Dec 2026: SCHLAG DRAW's length follows GENRA's BARS (no empty bars after the ones drawn)
		if (dm)
			if (gx::Host* hb = gridHost()) {
				int b = clamp(hb->bars(), 1, 4);
				if (b == 3)
					b = 4;
				if (dm->lenBars != b)
					dm->lenBars = b;
			}
		gx::Host* h = miniMode == MM_DRUMS ? nullptr : gridHost();
		int bars = miniBars(dm, h);
		int pstep = -1;
		int playPg = miniPlaying(dm, h, bars, pstep);
		bool alone = miniStepsCount() < 2;
		if (miniFollow && playPg >= 0) {
			miniPage = playPg;
			if (alone && pstep >= 0)
				miniHalf = (pstep % 16) / 8;
		}
		miniPage = clamp(miniPage, 0, bars - 1);
		bool blink = ((int) (system::getTime() * 4.0)) % 2 == 0;
		// the pads
		if (pg == MP_STEPS) {
			int sside = miniStepSide(d);
			int t = miniTrack(miniMode);
			int pr[8] = {};
			if (h && miniMode != MM_DRUMS && miniMode != MM_CHOP)
				miniPitches(h, t, pr);
			int root = h ? h->keyRoot() : 0;
			for (int row = 0; row < 8; row++)
				for (int c = 0; c < 8; c++) {
					uint8_t col = 0;
					if (miniMode == MM_DRUMS) {
						if (dm) {
							int st = (miniPage * 16 + sside * 8 + c) % dm->len();
							int lk = dm->look(row, st);
							uint8_t b = MINI_DRUM_COL[row];
							col = lk == 3 ? b : lk == 4 ? 1 : lk == 1 ? (uint8_t) (b + 2) : lk == 2 ? 1 : 0;
							if (st == pstep)
								col = lk == 0 ? 2 : 3;
						}
					} else if (h) {
						int st = barOfPage(miniPage, bars) * 16 + sside * 8 + c;
						int val = miniMode == MM_CHOP ? miniChop + row : pr[row];
						bool valid = miniMode != MM_CHOP || val < h->slots();
						int lk = valid ? gx::padLook(gxP, t, st, val) : 0;
						uint8_t b = MINI_MODE_COL[miniMode];
						col = lk == 1 ? b : lk == 2 ? (uint8_t) (b + 2) : 0;
						if (!lk && valid && miniMode != MM_CHOP && ((val % 12) + 12) % 12 == root)
							col = 1; // the key's root: a faint row to find one's way
						if (st == pstep)
							col = lk ? 3 : 2;
					}
					led(d, 0x90, (uint8_t) miniNote(row, c), col, full);
				}
		} else if (pg == MP_BREAK) { // BREAK PERFORM's grid in its colours (as the APC's page 2)
			breakgrid::Host* bh = breakgrid::Registry::get().first();
			for (int cell = 0; cell < 64; cell++)
				led(d, 0x90, (uint8_t) (11 + 10 * (cell / 8) + cell % 8), bh ? bh->colour(cell) : 0, full);
		} else if (pg == MP_KISTE) { // KISTE's page in its colours (KISTE says them; none in the rack: dark)
			kistegrid::Host* kh = kistegrid::Registry::get().first();
			for (int cell = 0; cell < 64; cell++)
				led(d, 0x90, (uint8_t) (11 + 10 * (cell / 8) + cell % 8), kh ? kh->colour(cell) : 0, full);
		} else if (pg == MP_START) { // the APC's page 1: SPUREN's colours, the square top right in the APC's
			const char* sq[64] = {};
			for (const PEntry& e : table())
				if (e.dev == D_LPM && e.kind == K_NOTE && e.num / 128 == MP_START && e.param != G_FREE) {
					int nn = e.num % 128, cell = 8 * (nn / 10 - 1) + nn % 10 - 1;
					if (cell >= 0 && cell < 64)
						sq[cell] = e.name;
				}
			for (int cell = 0; cell < 64; cell++) {
				int row = cell / 8, c = cell % 8;
				uint8_t col = row >= 4 && c >= 4 ? apcColour(sq[cell]) : miniPageCol(MP_SPUREN, row, c, g, nullptr);
				led(d, 0x90, (uint8_t) (11 + 10 * row + c), col, full);
			}
		} else { // SPUREN / SONG: the Launchpad's Custom 1 / 2 (13 Dec 2026: own colours, sketches minis_farben.png, mini_song.png)
			gx::Host* hs = pg == MP_SONG ? gridHost() : nullptr;
			for (int cell = 0; cell < 64; cell++)
				led(d, 0x90, (uint8_t) (11 + 10 * (cell / 8) + cell % 8), miniPageCol(pg, cell / 8, cell % 8, g, hs), full);
		}
		// the buttons on top (the step sequencer's, on every page)
		for (int b = 0; b < 8; b++) {
			uint8_t col = 0;
			if (side == 0) {
				if (b <= 1)
					col = miniMode == MM_DRUMS ? 0 : 2;
				else if (b <= 3)
					col = bars > 1 || alone ? 2 : 0;
				else {
					int m = b - 4;
					col = miniMode == m ? MINI_MODE_COL[m] : (uint8_t) (MINI_MODE_COL[m] + 2);
				}
			} else {
				if (b <= 3) {
					if (b < bars) {
						bool vis = b == miniPage, play = b == playPg;
						col = vis ? 3 : 1;
						if (play && blink)
							col = vis ? 1 : 21;
					}
				} else if (b == 4)
					col = miniFollow ? 13 : 15;
				else if (b == 5)
					col = miniMode == MM_CHOP ? MINI_MODE_COL[MM_CHOP] : (uint8_t) (MINI_MODE_COL[MM_CHOP] + 2);
				else if (b == 6)
					col = 7;
				else
					col = miniUndo.empty() ? 1 : 3;
			}
			led(d, 0xb0, (uint8_t) (91 + b), col, full);
		}
		// the right column: the page (the top five), the rest dark
		int npg = d == virtD.load() ? NUM_MINI_PAGES : MP_START;
		for (int row = 0; row < 8; row++) {
			uint8_t col = 0;
			if (row < npg)
				col = row == pg ? MINI_PAGE_COL[row] : (uint8_t) (MINI_PAGE_COL[row] + 2);
			led(d, 0xb0, (uint8_t) miniRowCC(row), col, full);
		}
	}

	/** A step of SCHLAG DRAW on the Launchpad's Custom 4: the half (8 steps) the bar plays in. */
	schlagdraw::SchlagDraw* drawModule() {
		Module* m = drawId >= 0 ? APP->engine->getModule(drawId) : nullptr;
		return m && m->model == modelSchlagDraw ? dynamic_cast<schlagdraw::SchlagDraw*>(m) : nullptr;
	}
	void stepFollow(schlagdraw::SchlagDraw* dm) {
		int play = dm->playIdx.load();
		if (play >= 0)
			stepBase = (play / 8) * 8;
		int len = dm->len();
		if (stepBase >= len)
			stepBase = 0;
	}
	/** UI thread: the pads pressed on Custom 4 to SCHLAG DRAW. */
	void stepTapStep() {
		uint64_t t = stepTaps.exchange(0);
		if (!t)
			return;
		schlagdraw::SchlagDraw* dm = drawModule();
		if (!dm) {
			noDrawTime = system::getTime();
			return;
		}
		stepFollow(dm);
		for (int i = 0; i < 64; i++)
			if (t & (1ull << i)) {
				int row = i / 8, col = i % 8;
				dm->tap(7 - row, (stepBase + col) % dm->len());
			}
	}
	/** UI thread: the main module's states (and SCHLAG DRAW's steps) to the controllers' pads. */
	void ledStep() {
		Module* g = genraId >= 0 ? APP->engine->getModule(genraId) : nullptr;
		double now = system::getTime();
		for (int d = 0; d < NDEV; d++) {
			int ty = devType[d];
			if (!lightOn[d] || !live(d) || (ty != D_LPX && ty != D_APC && ty != D_MIX && ty != D_LPM))
				continue;
			if (d != virtD.load() && !outFor(d))
				continue;
			bool full = now - ledFull[d] > 1.0;
			if (full)
				ledFull[d] = now;
			if (ty == D_LPM)
				ledsMini(d, g, full);
			else if (ty == D_LPX)
				ledsLpx(d, g, full);
			else if (ty == D_APC)
				ledsApc(d, g, full);
			else
				ledsMix(d, g, full);
		}
	}
	/** UI thread, each frame: the TheoryBoard's pages, lights and display. */
	void theoryStep() {
		int d = theoryD.load();
		if (!theory || d < 0)
			return;
		bool light = lightOn[d];
		if (light && !theoryLight)
			theory->resend();
		theoryLight = light;
		bool out = midiIn[d].getDeviceId() >= 0 && outFor(d) && light;
		Module* g = genraId >= 0 ? APP->engine->getModule(genraId) : nullptr;
		theoryFrame = std::max(theoryFrame, APP->engine->getFrame());
		theory->frame(g, drawModule(), [&](uint8_t a, uint8_t b, uint8_t c) {
			if (!out)
				return;
			midi::Message msg;
			msg.setSize(3);
			msg.bytes[0] = a, msg.bytes[1] = b, msg.bytes[2] = c;
			msg.setFrame(++theoryFrame); // (Rack's MIDI thread sends it, in this order)
			outs[d].sendMessage(msg);
		});
	}
	uint8_t stateCol(Module* g, const Led& e) {
		if (!g || e.light < 0 || e.light >= (int) g->lights.size())
			return e.off;
		float v = g->lights[e.light].getBrightness();
		return v > 0.75f ? e.on : v > 0.25f ? e.half : e.off;
	}
	const std::vector<Led>* ledTable() const { return chop ? &chopLeds() : techno ? &technoLeds() : nullptr; }
	void ledsLpx(int d, Module* g, bool full) {
		if (const std::vector<Led>* L = ledTable())
			if (g)
				for (const Led& e : *L)
					led(d, (uint8_t) (0x90 | lpxChOf(e.ch)), (uint8_t) (36 + 8 * e.row + e.col), stateCol(g, e), full);
		// Custom 3: BREAK PERFORM's grid, notes 11-88 on channel 1: only on / off (the page's own colours at rest, its green
		// "on colour" = active). Novation's lighting page took real colours but pulled the Launchpad back to itself with
		// every light sent, from any page (tested 10 Dec 2026): so a normal Custom page with fixed colours.
		if (breakgrid::Host* bh = breakgrid::Registry::get().first())
			for (int cell = 0; cell < 64; cell++)
				led(d, (uint8_t) (0x90 | BREAK_CH), (uint8_t) (11 + 10 * (cell / 8) + cell % 8),
				    breakgrid::lit(bh->colour(cell)) ? 127 : 0, full);
		// Custom 4: SCHLAG DRAW's steps, the half that plays, the step playing brighter
		schlagdraw::SchlagDraw* dm = drawModule();
		if (!dm)
			return;
		stepFollow(dm);
		int play = dm->playIdx.load(), len = dm->len();
		for (int r = 0; r < 8; r++)
			for (int c = 0; c < 8; c++) {
				int s = (stepBase + c) % len;
				int lk = dm->look(7 - r, s);
				uint8_t col = s == play ? STEP_COL_PLAY[lk] : STEP_COL[lk];
				led(d, (uint8_t) (0x90 | STEP_CH), (uint8_t) (36 + 8 * r + c), col, full);
			}
	}
	void ledsApc(int d, Module* g, bool full) {
		// page 2 (BREAK PERFORM): the grid's colours; page 3: SCHLAG DRAW's steps; the page buttons lit
		int pg = apcPg[d].load();
		bool p2 = pg == 1;
		if (chop) {
			led(d, 0x90, (uint8_t) APC_PAGE_NOTE, p2 ? 1 : 0, full);
			led(d, 0x90, (uint8_t) APC_PAGE3_NOTE, pg == 2 ? 1 : 0, full);
		}
		if (pg == 2) {
			schlagdraw::SchlagDraw* dm = drawModule();
			if (dm)
				stepFollow(dm);
			int play = dm ? dm->playIdx.load() : -1, len = dm ? dm->len() : 1;
			for (int r = 0; r < 8; r++)
				for (int c = 0; c < 8; c++) {
					uint8_t col = 0;
					if (dm) {
						int st = (stepBase + c) % len;
						int lk = dm->look(7 - r, st);
						col = st == play ? STEP_COL_PLAY[lk] : STEP_COL[lk];
					}
					led(d, 0x96, (uint8_t) (8 * r + c), col, full);
				}
			return;
		}
		if (p2) {
			breakgrid::Host* bh = breakgrid::Registry::get().first();
			for (int n = 0; n < 64; n++)
				led(d, 0x96, (uint8_t) n, bh ? bh->colour(n) : 0, full);
			return;
		}
		// every pad of the map: its colour (the APC keeps none); the states as on the Launchpad (on 100 %, off 10 %)
		uint8_t want[64][2];
		std::memset(want, 0, sizeof(want));
		for (const PEntry& e : table())
			if (e.dev == D_APC && e.kind == K_NOTE && e.num < 64 && e.param != G_FREE) {
				want[e.num][0] = 0x96;
				want[e.num][1] = apcColour(e.name);
			}
		if (const std::vector<Led>* L = ledTable())
			for (const Led& e : *L) {
				if (e.ch != 0)
					continue;
				int n = 8 * e.row + e.col;
				float v = g && e.light >= 0 && e.light < (int) g->lights.size() ? g->lights[e.light].getBrightness() : 0.f;
				want[n][0] = v > 0.75f ? 0x96 : v > 0.25f ? 0x93 : 0x90;
				want[n][1] = e.on;
			}
		for (int n = 0; n < 64; n++)
			led(d, want[n][0] ? want[n][0] : 0x90, (uint8_t) n, want[n][1], full);
	}
	void ledsMix(int d, Module* g, bool full) {
		// GENRA TECHNO: the MUTE buttons light with the tracks' MUTE (GENRA CHOP's MUTE buttons are NEW: no light)
		if (!techno || !g)
			return;
		for (int c = 0; c < 5; c++) {
			int k = X_ORDER[c];
			int l = TL_MUTE + k;
			bool on = l < (int) g->lights.size() && g->lights[l].getBrightness() > 0.5f;
			led(d, 0x90, (uint8_t) (1 + 3 * c), on ? 127 : 0, full);
		}
	}

	/** Builds the rows (display) and the table of the audio thread, binds the handles. */
	void rebuild() {
		dirty = false;
		{ // MAP-PUSH: the last place without a controller is the Push 2's (while MAP-PUSH is there)
			int vd = -1;
			if (pushAlive())
				for (int d = NDEV - 1; d >= 0 && vd < 0; d--)
					if (midiIn[d].getDeviceId() < 0)
						vd = d;
			if (vd != virtD.load()) {
				virtD.store(vd);
				for (int d = 0; d < NDEV; d++)
					for (int c = 0; c < 16; c++)
						for (int k = 0; k < 128; k++)
							ledSent[d][c][k] = 0xffff;
			}
		}
		for (int d = 0; d < NDEV; d++) {
			devType[d] = typeOf(d);
			isLpx[d].store(devType[d] == D_LPX);
			isApc[d].store(devType[d] == D_APC);
			isLpm[d].store(devType[d] == D_LPM);
		}
		theoryD.store(devOfType(D_THB));
		// the main module (Umbau 2026): the package's own first (GENRA CHOP in MAP-X CHOP, GENRA TECHNO in MAP-X TECHNO),
		// else the other one, each with its own ready-made map
		int64_t gc = engineSel == E_TECHNO ? -1 : findModule(genraId, isChop);
		int64_t gt = engineSel == E_GENRA ? -1 : findModule(genraId, isTechno);
		int64_t gid = GENRA_LOOK == 1 ? (gc >= 0 ? gc : gt) : (gt >= 0 ? gt : gc);
		chop = gid >= 0 && gid == gc;
		techno = gid >= 0 && gid == gt;
		genraId = gid;
		genraFound = genraId >= 0;
		loopId = findModule(loopId, [](Module* m) { return m && m->model && m->model->slug == "GenraSchleife"; });
		ablaufId = findModule(ablaufId, [](Module* m) {
			return m && m->model && m->model->plugin && m->model->plugin->slug == "GenraTechno" && m->model->slug == "TechnoAblauf";
		});
		schlagId = findModule(schlagId, [](Module* m) { return schlag_link::isSchlag(m); });
		drawId = findModule(drawId, [](Module* m) { return m && m->model == modelSchlagDraw; });
		fxId = findModule(fxId, [](Module* m) {
			return m && m->model && m->model->plugin == pluginInstance &&
			       (m->model->slug == "GenraChopFx" || m->model->slug == "TechnoFx");
		});
		int64_t pk[5] = {-1, -1, -1, -1, -1};

		struct Want {
			Src src;
			int64_t moduleId;
			int paramId;
			int8_t mode, dir;
			bool user;
			int row; // -1: LINK's own (BPM, PLAY, STOP)
			int link;
		};
		std::vector<Want> want;
		std::vector<Row> nr;
		std::vector<bool> userShown(users.size(), false);

		const std::vector<PEntry>& T = table();
		for (int pi = 0; pi < (int) T.size(); pi++) {
			const PEntry& e = T[pi];
			int places[NDEV], np = 0;
			if (e.dev == D_LPM) { // the Minis: each its own page, so the map on every Mini
				for (int k = 0; k < NDEV; k++)
					if (devType[k] == D_LPM && live(k))
						places[np++] = k;
			} else if (devOfType(e.dev) >= 0)
				places[np++] = devOfType(e.dev);
			for (int qi = 0; qi < np; qi++) {
			int d = places[qi];
			Row r;
			r.src.dev = d;
			r.src.kind = e.kind;
			r.src.num = e.num;
			r.presetIdx = pi;
			r.from = srcName(r.src, e.dev);
			int u = findUser(r.src);
			if (u >= 0) {
				userShown[u] = true;
				r.userIdx = u;
				r.user = true;
			} else if (e.param == G_FREE) {
				r.free = true;
				r.to = "FREE";
			} else {
				r.to = e.name ? e.name : "?";
				r.mode = MODE_NAME[e.mode];
				int64_t tid = targetId(e.target);
				if (e.target == T_FOLLOW) { // no handle: the knob loads the follower's presets (presetStep)
					pk[clamp((int) e.param, 0, 4)] = packSrc(r.src);
					if (!follower(e.param))
						r.to += " ·";
				}
				else if (tid >= 0)
					want.push_back({r.src, tid, targetParam(e), e.mode, e.dir, false, (int) nr.size(), 0});
				else
					r.to += " ·";
			}
			nr.push_back(r);
			}
		}
		for (int u = 0; u < (int) users.size(); u++)
			if (!userShown[u]) {
				Row r;
				r.src = users[u].src;
				int dt = r.src.dev >= 0 && r.src.dev < NDEV ? devType[r.src.dev] : D_OTHER;
				r.from = srcName(r.src, dt);
				r.userIdx = u;
				r.user = true;
				nr.push_back(r);
			}
		for (int i = 0; i < (int) nr.size(); i++) {
			Row& r = nr[i];
			if (r.userIdx < 0)
				continue;
			const UserMap& um = users[r.userIdx];
			if (um.off) {
				r.off = true;
				r.to = "OFF";
				r.mode = "";
				continue;
			}
			Module* m = APP->engine->getModule(um.moduleId);
			engine::ParamQuantity* pq = (m && um.paramId >= 0 && um.paramId < (int) m->paramQuantities.size())
			                                ? m->paramQuantities[um.paramId] : nullptr;
			r.to = m ? shortParamName(pq) : "(MODULE GONE)";
			r.mode = MODE_NAME[um.mode];
			if (m)
				want.push_back({r.src, um.moduleId, um.paramId, um.mode, um.dir, true, i, 0});
		}
		// LINK: the main module's BPM, PLAY and STOP (handles of their own, or the ones the map has on them)
		if (linkOn && genraFound) {
			int bp = chop ? C_BPM : X_BPM, pl = chop ? C_BTN + CB_PLAY : X_BTN + XB_PLAY, sp = chop ? C_BTN + CB_STOP : X_BTN + XB_STOP;
			want.push_back({Src(), genraId, bp, M_DIRECT, 1, false, -1, 1});
			want.push_back({Src(), genraId, pl, M_HOLD, 1, false, -1, 2});
			want.push_back({Src(), genraId, sp, M_HOLD, 1, false, -1, 3});
		}

		// handles: keep what is wanted, free the rest, then bind (own mappings first: they may take a parameter over)
		std::vector<bool> used(MAXH, false);
		for (int i = 0; i < MAXH; i++) {
			bool keep = false;
			for (const Want& w : want)
				if (handles[i].moduleId == w.moduleId && handles[i].paramId == w.paramId)
					keep = true;
			if (!keep && handles[i].moduleId >= 0)
				APP->engine->updateParamHandle(&handles[i], -1, 0, true);
		}
		int nxt = 1 - cur.load();
		int n = 0;
		int ls[4] = {-1, -1, -1, -1};
		for (int pass = 0; pass < 2; pass++)
			for (const Want& w : want) {
				if (w.user != (pass == 0))
					continue;
				if (w.link) {
					ls[w.link] = bind(w.moduleId, w.paramId, false, used);
					continue;
				}
				if (n >= MAXA)
					continue;
				int slot = bind(w.moduleId, w.paramId, w.user, used);
				if (slot < 0) {
					nr[w.row].taken = true;
					continue;
				}
				Active& a = act[nxt][n++];
				a.src = w.src;
				a.slot = slot;
				a.mode = w.mode;
				a.dir = w.dir;
			}
		actN[nxt] = n;
		cur.store(nxt);
		slotBpm.store(ls[1]);
		slotPlay.store(ls[2]);
		slotStop.store(ls[3]);
		runLight.store(chop ? (int) CL_RUN : techno ? (int) TL_RUN : -1);
		for (int k = 0; k < 5; k++)
			presetKey[k].store(pk[k]);
		rows = nr;
	}

	void pushUndo() {
		undo.push_back(users);
		if (undo.size() > 32)
			undo.erase(undo.begin());
	}

	/** A guess how a button should act on this parameter. */
	static int8_t modeFor(engine::ParamQuantity* pq, int kind) {
		if (kind == K_CC)
			return M_DIRECT;
		if (!pq)
			return M_ONCE;
		if (auto* sq = dynamic_cast<engine::SwitchQuantity*>(pq))
			return sq->labels.size() > 2 ? M_STEP : M_TOGGLE;
		if (pq->snapEnabled && pq->getMaxValue() - pq->getMinValue() <= 1.01f)
			return M_ONCE;
		if (pq->snapEnabled)
			return M_STEP;
		return M_HOLD;
	}

	void learn(const Src& s, int64_t moduleId, int paramId) {
		pushUndo();
		int u = findUser(s);
		if (u >= 0)
			users.erase(users.begin() + u);
		UserMap um;
		um.src = s;
		um.moduleId = moduleId;
		um.paramId = paramId;
		Module* m = APP->engine->getModule(moduleId);
		engine::ParamQuantity* pq = (m && paramId < (int) m->paramQuantities.size()) ? m->paramQuantities[paramId] : nullptr;
		um.mode = modeFor(pq, s.kind);
		users.push_back(um);
		dirty = true;
	}

	/** CLEAR on a row: an own mapping goes (the ready-made one comes back); a ready-made one is switched off. */
	void clearRow(const Row& r) {
		pushUndo();
		if (r.userIdx >= 0)
			users.erase(users.begin() + r.userIdx);
		else if (r.presetIdx >= 0 && !r.free) {
			UserMap um;
			um.src = r.src;
			um.off = true;
			users.push_back(um);
		}
		dirty = true;
	}

	/** A lamp on a row: the way it acts (an own mapping; a ready-made one becomes an own one). The lit one: direct. */
	void setMode(const Row& r, int mode) {
		if (r.free || r.off)
			return;
		pushUndo();
		int8_t was = M_DIRECT;
		if (r.userIdx >= 0)
			was = users[r.userIdx].mode;
		else if (r.presetIdx >= 0)
			was = table()[r.presetIdx].mode;
		int8_t nm = (was == mode) ? M_DIRECT : (int8_t) mode;
		if (r.userIdx >= 0)
			users[r.userIdx].mode = nm;
		else if (r.presetIdx >= 0 && targetId(table()[r.presetIdx].target) >= 0) {
			const PEntry& e = table()[r.presetIdx];
			UserMap um;
			um.src = r.src;
			um.moduleId = targetId(e.target);
			um.paramId = targetParam(e);
			um.mode = nm;
			um.dir = e.dir;
			users.push_back(um);
		}
		dirty = true;
	}

	int modeOfRow(const Row& r) const {
		if (r.userIdx >= 0 && !users[r.userIdx].off)
			return users[r.userIdx].mode;
		if (r.userIdx < 0 && r.presetIdx >= 0 && !r.free)
			return table()[r.presetIdx].mode;
		return -1;
	}

	/** On a new module: every known controller that is connected gets a place (MIDImix, Launchpad X, MPK mini, APC mini,
	 *  in this order). The Launchpad's MIDI port is the one its Custom Modes send on (not the DAW port; on Windows the
	 *  second one, MIDIIN2); the APC's is its first one (not MIDIIN2 / "Notes"). */
	void autoPick() {
		autoPicked = true;
		static const int ORDER[3] = {D_MIX, D_LPX, D_APC}; // (MPK mini put aside, 10 Dec 2026)
		for (int type : ORDER) {
			bool have = false;
			for (int d = 0; d < NDEV; d++)
				if (midiIn[d].getDeviceId() >= 0 && devTypeOfName(deviceName(d)) == type)
					have = true;
			if (have)
				continue;
			int bestDrv = -1, bestId = -1, bestScore = -1;
			for (int driverId : midi::getDriverIds()) {
				midi::Driver* drv = midi::getDriver(driverId);
				if (!drv)
					continue;
				for (int id : drv->getInputDeviceIds()) {
					std::string name = drv->getInputDeviceName(id);
					if (devTypeOfName(name) != type)
						continue;
					std::string u = upperNoSpace(name);
					bool second = u.find("MIDIIN2") != std::string::npos || u.find("(PORT2)") != std::string::npos;
					int score = 1;
					if (type == D_LPX)
						score = u.find("DAW") != std::string::npos ? 0 : second ? 2 : 1;
					if (type == D_APC)
						score = (second || u.find("NOTES") != std::string::npos) ? 0 : 1;
					if (score > bestScore)
						bestScore = score, bestDrv = driverId, bestId = id;
				}
			}
			if (bestId < 0)
				continue;
			for (int d = 0; d < NDEV; d++)
				if (midiIn[d].getDeviceId() < 0) {
					midiIn[d].setDriverId(bestDrv);
					midiIn[d].setDeviceId(bestId);
					midiIn[d].setChannel(-1);
					break;
				}
		}
		pickMinis();
		pickTheory();
		dirty = true;
	}

	/** The TheoryBoard's playing port onto a free place, else the MPK mini's or one with a device twice (once per patch, if it has none yet). */
	bool theoryPicked = false;
	void pickTheory() {
		theoryPicked = true;
		if (!theory)
			return;
		int place = -1;
		for (int d = NDEV - 1; d >= 0; d--) {
			int id = midiIn[d].getDeviceId();
			if (id >= 0 && devTypeOfName(deviceName(d)) == D_THB)
				return;
			bool twice = false; // the same device on two places: one is spare
			for (int k = 0; k < d && id >= 0; k++)
				twice |= midiIn[k].getDriverId() == midiIn[d].getDriverId() && midiIn[k].getDeviceId() == id;
			if ((id < 0 && d != virtD.load()) || (place < 0 && id >= 0 && (twice || devTypeOfName(deviceName(d)) == D_MPK)))
				place = d;
		}
		if (place < 0)
			return;
		for (int driverId : midi::getDriverIds())
			if (midi::Driver* drv = midi::getDriver(driverId))
				for (int id : drv->getInputDeviceIds())
					if (devTypeOfName(drv->getInputDeviceName(id)) == D_THB) {
						midiIn[place].setDriverId(driverId);
						midiIn[place].setDeviceId(id);
						midiIn[place].setChannel(-1);
						profile[place] = PF_AUTO;
						outs[place].setDeviceId(-1);
						outName[place].clear();
						dirty = true;
						return;
					}
	}

	/** The Launchpad Minis (up to two) onto places: their MIDI ports (Windows: MIDIIN2 …, Mac: … MIDI), not the DAW
	 *  ports. A free place, else the MPK mini's. Also on loading a patch, once, if no Mini has a place yet. */
	bool minisPicked = false;
	void pickMinis() {
		minisPicked = true;
		int haveM = 0;
		for (int d = 0; d < NDEV; d++)
			if (midiIn[d].getDeviceId() >= 0 && devTypeOfName(deviceName(d)) == D_LPM)
				haveM++;
		struct Cand {
			int drv, id, score;
		};
		std::vector<Cand> cs;
		int top = -1;
		for (int driverId : midi::getDriverIds()) {
			midi::Driver* drv = midi::getDriver(driverId);
			if (!drv)
				continue;
			for (int id : drv->getInputDeviceIds()) {
				std::string name = drv->getInputDeviceName(id);
				if (devTypeOfName(name) != D_LPM)
					continue;
				std::string u = upperNoSpace(name);
				int score = u.find("DAW") != std::string::npos ? 0
				            : (u.find("MIDIIN") != std::string::npos || u.find("(PORT2)") != std::string::npos) ? 2 : 1;
				cs.push_back({driverId, id, score});
				top = std::max(top, score);
			}
		}
		for (const Cand& c : cs) {
			if (haveM >= 2 || c.score != top)
				continue;
			bool taken = false;
			for (int d = 0; d < NDEV; d++)
				if (midiIn[d].getDriverId() == c.drv && midiIn[d].getDeviceId() == c.id)
					taken = true;
			if (taken)
				continue;
			int place = -1;
			for (int d = 0; d < NDEV && place < 0; d++)
				if (midiIn[d].getDeviceId() < 0)
					place = d;
			for (int d = 0; d < NDEV && place < 0; d++) // no free place: the MPK mini's (put aside, 10 Dec 2026)
				if (devTypeOfName(deviceName(d)) == D_MPK)
					place = d;
			if (place < 0)
				break;
			midiIn[place].setDriverId(c.drv);
			midiIn[place].setDeviceId(c.id);
			midiIn[place].setChannel(-1);
			profile[place] = PF_AUTO;
			outs[place].setDeviceId(-1);
			outName[place].clear();
			haveM++;
		}
		dirty = true;
	}

	/** SYNC: every place's device closed and opened again (as unplugging and plugging in), the lights sent again. */
	void resync() {
		// every MIDI input of the package at once (MAP-X, SCHLAG, GRID): Rack only closes a device when no one listens
		midicycle::cycle();
		for (int d = 0; d < NDEV; d++) {
			outs[d].setDeviceId(-1);
			outName[d].clear();
		}
		if (theory)
			theory->resend();
		dirty = true;
	}

	/** LINK on / off (UI thread). The session is made the first time and then kept (Link's threads idle when off). */
	void setLink(bool on) {
		linkOn = on;
		if (on && !linkS) {
			float bpm = 120.f;
			if (Module* g = genraId >= 0 ? APP->engine->getModule(genraId) : nullptr) {
				int bp = chop ? C_BPM : X_BPM;
				if (bp < (int) g->params.size())
					bpm = g->params[bp].getValue();
			}
			linkS = mapxlink::create(bpm);
		}
		if (linkS) {
			mapxlink::startStopSync(linkS, linkSS);
			mapxlink::enable(linkS, on);
		}
		bpmSet = -1.f;
		linkA.store(on ? linkS : nullptr, std::memory_order_release);
		dirty = true;
	}
	void setStartStop(bool on) {
		linkSS = on;
		if (linkS)
			mapxlink::startStopSync(linkS, on);
	}

	// ---------------------------------------------------------------- SAVE / LOAD the own mappings (any patch)
	/** The own mappings as a file: each with its controller (kind and place) and its target by plugin, module and
	 *  parameter (the module ids are only good in this patch). */
	json_t* mapsToJson() {
		json_t* arr = json_array();
		for (const UserMap& u : users) {
			json_t* o = json_object();
			json_object_set_new(o, "place", json_integer(u.src.dev));
			int dt = u.src.dev >= 0 && u.src.dev < NDEV ? devType[u.src.dev] : D_OTHER;
			json_object_set_new(o, "controller", json_string(TYPE_SHORT[dt]));
			json_object_set_new(o, "kind", json_integer(u.src.kind));
			json_object_set_new(o, "num", json_integer(u.src.num));
			json_object_set_new(o, "mode", json_integer(u.mode));
			json_object_set_new(o, "dir", json_integer(u.dir));
			json_object_set_new(o, "off", json_boolean(u.off));
			Module* m = u.off ? nullptr : APP->engine->getModule(u.moduleId);
			if (m && m->model && m->model->plugin) {
				json_object_set_new(o, "plugin", json_string(m->model->plugin->slug.c_str()));
				json_object_set_new(o, "model", json_string(m->model->slug.c_str()));
				json_object_set_new(o, "paramId", json_integer(u.paramId));
			}
			json_array_append_new(arr, o);
		}
		json_t* root = json_object();
		json_object_set_new(root, "genraMapX", json_integer(1));
		json_object_set_new(root, "maps", arr);
		return root;
	}
	/** Loads them: the place with the same kind of controller (else the same place), the first module of that plugin and
	 *  model in the rack. Returns how many could be placed. */
	int mapsFromJson(json_t* root) {
		json_t* arr = json_object_get(root, "maps");
		if (!arr)
			return -1;
		pushUndo();
		users.clear();
		int ok = 0;
		size_t i;
		json_t* o;
		json_array_foreach(arr, i, o) {
			UserMap u;
			int place = (int) json_integer_value(json_object_get(o, "place"));
			const char* ctl = json_string_value(json_object_get(o, "controller"));
			u.src.dev = (int8_t) clamp(place, 0, NDEV - 1);
			if (ctl && *ctl)
				for (int d = 0; d < NDEV; d++)
					if (std::string(TYPE_SHORT[devType[d]]) == ctl) {
						u.src.dev = (int8_t) d;
						break;
					}
			u.src.kind = (int8_t) json_integer_value(json_object_get(o, "kind"));
			u.src.num = (int32_t) json_integer_value(json_object_get(o, "num"));
			u.mode = (int8_t) json_integer_value(json_object_get(o, "mode"));
			json_t* dj = json_object_get(o, "dir");
			u.dir = dj ? (int8_t) json_integer_value(dj) : 1;
			u.off = json_is_true(json_object_get(o, "off"));
			if (!u.off) {
				const char* pl = json_string_value(json_object_get(o, "plugin"));
				const char* mo = json_string_value(json_object_get(o, "model"));
				if (!pl || !mo)
					continue;
				u.paramId = (int) json_integer_value(json_object_get(o, "paramId"));
				std::string P = pl, M = mo;
				u.moduleId = findModule(-1, [&](Module* m) {
					return m && m->model && m->model->plugin && m->model->plugin->slug == P && m->model->slug == M;
				});
				if (u.moduleId < 0)
					continue;
			}
			if (u.src.valid()) {
				users.push_back(u);
				ok++;
			}
		}
		dirty = true;
		return ok;
	}
	void saveMaps() {
		std::string dir = system::join(asset::user(""), "Genra");
		system::createDirectories(dir);
		osdialog_filters* f = osdialog_filters_parse("MAP-X maps:mapx.json,json");
		char* path = osdialog_file(OSDIALOG_SAVE, dir.c_str(), "my-maps.mapx.json", f);
		osdialog_filters_free(f);
		if (!path)
			return;
		std::string p = path;
		std::free(path);
		if (p.find(".json") == std::string::npos)
			p += ".mapx.json";
		json_t* root = mapsToJson();
		json_dump_file(root, p.c_str(), JSON_INDENT(2));
		json_decref(root);
	}
	void loadMaps() {
		std::string dir = system::join(asset::user(""), "Genra");
		osdialog_filters* f = osdialog_filters_parse("MAP-X maps:mapx.json,json");
		char* path = osdialog_file(OSDIALOG_OPEN, dir.c_str(), nullptr, f);
		osdialog_filters_free(f);
		if (!path)
			return;
		json_error_t err;
		json_t* root = json_load_file(path, 0, &err);
		std::free(path);
		if (!root)
			return;
		mapsFromJson(root);
		json_decref(root);
	}

	// ---------------------------------------------------------------- saving
	json_t* dataToJson() override {
		json_t* root = json_object();
		json_object_set_new(root, "engine", json_integer(engineSel));
		json_object_set_new(root, "autoPicked", json_boolean(true));
		json_t* pl = json_array();
		for (int d = 0; d < NDEV; d++) {
			json_t* o = json_object();
			json_object_set_new(o, "midi", midiIn[d].toJson());
			json_object_set_new(o, "map", json_integer(profile[d]));
			json_object_set_new(o, "light", json_boolean(lightOn[d]));
			if (!outPick[d].empty())
				json_object_set_new(o, "lightOut", json_string(outPick[d].c_str()));
			json_array_append_new(pl, o);
		}
		json_object_set_new(root, "places", pl);
		json_object_set_new(root, "link", json_boolean(linkOn));
		json_object_set_new(root, "linkStartStop", json_boolean(linkSS));
		json_object_set_new(root, "linkQuantum", json_integer(quantum));
		json_object_set_new(root, "miniMode", json_integer(miniMode));
		json_object_set_new(root, "miniFollow", json_boolean(miniFollow));
		json_object_set_new(root, "miniSwap", json_boolean(miniSwap));
		json_t* oc = json_array();
		for (int k = 0; k < NUM_MINI_MODES; k++)
			json_array_append_new(oc, json_integer(miniOct[k]));
		json_object_set_new(root, "miniOct", oc);
		json_t* mp = json_array();
		for (int k = 0; k < NDEV; k++)
			json_array_append_new(mp, json_integer(lpmPg[k].load()));
		json_object_set_new(root, "miniPages", mp);
		if (theory)
			json_object_set_new(root, "theory", theory->toJson());
		json_t* arr = json_array();
		for (const UserMap& u : users) {
			json_t* o = json_object();
			json_object_set_new(o, "dev", json_integer(u.src.dev));
			json_object_set_new(o, "kind", json_integer(u.src.kind));
			json_object_set_new(o, "num", json_integer(u.src.num));
			json_object_set_new(o, "moduleId", json_integer(u.moduleId));
			json_object_set_new(o, "paramId", json_integer(u.paramId));
			json_object_set_new(o, "mode", json_integer(u.mode));
			json_object_set_new(o, "dir", json_integer(u.dir));
			json_object_set_new(o, "off", json_boolean(u.off));
			json_array_append_new(arr, o);
		}
		json_object_set_new(root, "maps", arr);
		return root;
	}

	void dataFromJson(json_t* root) override {
		if (json_t* j = json_object_get(root, "engine"))
			engineSel = clamp((int) json_integer_value(j), 0, NUM_ENGINES - 1);
		if (engineSel == E_TECHNO)
			engineSel = E_AUTO; // 17 Dec 2026: GENRA TECHNO is discontinued (old patches: automatic)
		autoPicked = true;
		if (json_t* pl = json_object_get(root, "places")) {
			for (int d = 0; d < NDEV && d < (int) json_array_size(pl); d++) {
				json_t* o = json_array_get(pl, d);
				if (json_t* m = json_object_get(o, "midi"))
					midiIn[d].fromJson(m);
				profile[d] = clamp((int) json_integer_value(json_object_get(o, "map")), 0, NUM_PROFILES - 1);
				lightOn[d] = !json_is_false(json_object_get(o, "light"));
				const char* lo = json_string_value(json_object_get(o, "lightOut"));
				outPick[d] = lo ? lo : "";
			}
		} else { // before 5 Dec 2026: IN 1, IN 2 (the map from the device's name)
			bool leds = !json_is_false(json_object_get(root, "leds"));
			for (int d = 0; d < 2; d++)
				if (json_t* j = json_object_get(root, string::f("midi%d", d).c_str()))
					midiIn[d].fromJson(j);
			for (int d = 0; d < NDEV; d++)
				profile[d] = PF_AUTO, lightOn[d] = leds;
		}
		for (int d = 0; d < NDEV; d++)
			midiIn[d].setChannel(-1);
		linkSS = !json_is_false(json_object_get(root, "linkStartStop"));
		if (json_t* j = json_object_get(root, "linkQuantum"))
			quantum = clamp((int) json_integer_value(j), 1, 8);
		if (json_t* j = json_object_get(root, "miniMode"))
			miniMode = clamp((int) json_integer_value(j), 0, NUM_MINI_MODES - 1);
		miniFollow = !json_is_false(json_object_get(root, "miniFollow"));
		miniSwap = json_is_true(json_object_get(root, "miniSwap"));
		if (json_t* oc = json_object_get(root, "miniOct"))
			for (int k = 0; k < NUM_MINI_MODES && k < (int) json_array_size(oc); k++)
				miniOct[k] = clamp((int) json_integer_value(json_array_get(oc, k)), -3, 3);
		if (json_t* mp = json_object_get(root, "miniPages"))
			for (int k = 0; k < NDEV && k < (int) json_array_size(mp); k++)
				lpmPg[k].store(clamp((int) json_integer_value(json_array_get(mp, k)), 0, NUM_MINI_PAGES - 1));
		if (json_t* tj = json_object_get(root, "theory"))
			if (theory)
				theory->fromJson(tj);
		bool lo = json_is_true(json_object_get(root, "link"));
		users.clear();
		if (json_t* arr = json_object_get(root, "maps")) {
			size_t i;
			json_t* o;
			json_array_foreach(arr, i, o) {
				UserMap u;
				u.src.dev = (int8_t) json_integer_value(json_object_get(o, "dev"));
				u.src.kind = (int8_t) json_integer_value(json_object_get(o, "kind"));
				u.src.num = (int32_t) json_integer_value(json_object_get(o, "num"));
				u.moduleId = json_integer_value(json_object_get(o, "moduleId"));
				u.paramId = (int) json_integer_value(json_object_get(o, "paramId"));
				u.mode = (int8_t) json_integer_value(json_object_get(o, "mode"));
				json_t* dj = json_object_get(o, "dir");
				u.dir = dj ? (int8_t) json_integer_value(dj) : 1;
				u.off = json_is_true(json_object_get(o, "off"));
				if (u.src.valid() && u.src.dev < NDEV)
					users.push_back(u);
			}
		}
		undo.clear();
		dirty = true;
		linkWanted = lo; // switched on by the widget (UI thread), once the main module is known
	}
	bool linkWanted = false;
};

// ---------------------------------------------------------------- widgets
namespace mapx {

/** A field with a menu (and the mouse wheel): the name left, a short label right. */
struct Field : OpaqueWidget {
	std::string label;
	std::function<std::vector<std::string>()> names;
	std::function<int()> current;
	std::function<void(int)> choose;
	std::function<std::string()> text;     // what it shows (default: the current name)
	std::function<void(Menu*)> menu;       // a menu of its own (instead of the list)
	std::function<NVGcolor()> dot;         // a lamp at its left (a = 0: none)
	std::function<NVGcolor()> color;       // the text's colour (default: TXT)
	void onButton(const ButtonEvent& e) override {
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) {
			Menu* m = createMenu();
			if (!label.empty())
				m->addChild(createMenuLabel(label));
			if (menu)
				menu(m);
			else {
				std::vector<std::string> ns = names();
				auto cur = current;
				auto ch = choose;
				for (int k = 0; k < (int) ns.size(); k++)
					m->addChild(createCheckMenuItem(ns[k], "", [=]() { return cur() == k; }, [=]() { ch(k); }));
			}
			e.consume(this);
			return;
		}
		OpaqueWidget::onButton(e);
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		if (!menu && names && e.scrollDelta.y != 0.f) {
			int n = std::max(1, (int) names().size());
			choose(((current() + (e.scrollDelta.y < 0.f ? 1 : -1)) % n + n) % n);
			e.consume(this);
			return;
		}
		OpaqueWidget::onHoverScroll(e);
	}
	void draw(const DrawArgs& args) override {}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1) {
			auto f = genra_ui::boldFont();
			float y = box.size.y / 2 + 2.7f;
			std::string s = text ? text() : "";
			if (!text && names) {
				std::vector<std::string> ns = names();
				int i = current();
				s = (i >= 0 && i < (int) ns.size()) ? ns[i] : "";
			}
			float x0 = mm2px(2.f);
			if (dot) {
				NVGcolor c = dot();
				if (c.a > 0.f) {
					nvgBeginPath(args.vg);
					nvgCircle(args.vg, mm2px(2.4f), box.size.y / 2, 2.6f);
					nvgFillColor(args.vg, c);
					nvgFill(args.vg);
				}
				x0 = mm2px(4.2f);
			}
			float lw = 0.f;
			if (!label.empty()) {
				genra_ui::text(args.vg, f, box.size.x - mm2px(6.f), y - 0.3f, label, 5.6f, genra_ui::DIM, NVG_ALIGN_RIGHT, 0.7f);
				if (f && f->handle >= 0) {
					float b[4];
					nvgFontFaceId(args.vg, f->handle);
					nvgFontSize(args.vg, 5.6f);
					nvgTextLetterSpacing(args.vg, 0.7f);
					lw = nvgTextBounds(args.vg, 0, 0, label.c_str(), nullptr, b) + 6.f;
				}
			}
			float room = box.size.x - x0 - mm2px(6.f) - lw;
			if (f && f->handle >= 0)
				while (s.size() > 1) {
					float bounds[4];
					nvgFontFaceId(args.vg, f->handle);
					nvgFontSize(args.vg, 7.6f);
					nvgTextLetterSpacing(args.vg, 0.9f);
					if (nvgTextBounds(args.vg, 0, 0, s.c_str(), nullptr, bounds) <= room)
						break;
					s.pop_back();
				}
			genra_ui::text(args.vg, f, x0, y, s, 7.6f, color ? color() : genra_ui::TXT, NVG_ALIGN_LEFT, 0.9f);
		}
		OpaqueWidget::drawLayer(args, layer);
	}
};

/** The four lamps: how the selected mapping acts. */
struct ModeLamps : OpaqueWidget {
	MapX* m = nullptr;
	std::function<int()> selMode;
	std::function<void(int)> pick;
	float dx = 31.f;
	void onButton(const ButtonEvent& e) override {
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) {
			pick(clamp((int) (e.pos.x / dx), 0, 3));
			e.consume(this);
			return;
		}
		OpaqueWidget::onButton(e);
	}
	void draw(const DrawArgs& args) override {
		for (int i = 0; i < 4; i++) {
			nvgBeginPath(args.vg);
			nvgCircle(args.vg, dx * (i + 0.5f), box.size.y / 2, 3.6f);
			nvgFillColor(args.vg, genra_ui::LAMP);
			nvgFill(args.vg);
		}
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1 && selMode) {
			int v = selMode();
			if (v >= 0 && v < 4) {
				float cx = dx * (v + 0.5f), cy = box.size.y / 2;
				NVGcolor glow = ACC, none = ACC;
				glow.a = 0.35f;
				none.a = 0.f;
				nvgBeginPath(args.vg);
				nvgCircle(args.vg, cx, cy, 8.f);
				nvgFillPaint(args.vg, nvgRadialGradient(args.vg, cx, cy, 2.f, 8.f, glow, none));
				nvgFill(args.vg);
				nvgBeginPath(args.vg);
				nvgCircle(args.vg, cx, cy, 3.6f);
				nvgFillColor(args.vg, ACC);
				nvgFill(args.vg);
			}
		}
		OpaqueWidget::drawLayer(args, layer);
	}
};

/** LINK's little screen: the others, the tempo, where in the bar (a box per beat of the quantum), playing or not. */
struct LinkScreen : TransparentWidget {
	MapX* m = nullptr;
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer != 1)
			return;
		auto f = genra_ui::boldFont();
		NVGcontext* vg = args.vg;
		float W = box.size.x;
		bool on = !m || m->linkOn;
		int peers = m ? mapxlink::peers(m->linkS) : 2;
		float tempo = m ? m->linkTempo.load() : 92.f;
		std::string top = !on ? "LINK OFF" : string::f("%d PEER%s · %.1f", peers, peers == 1 ? "" : "S", tempo);
		genra_ui::text(vg, f, 4.f, 8.5f, top, 6.2f, on ? palette::SCREEN_TXT : palette::SCREEN_DIM, NVG_ALIGN_LEFT, 0.4f);
		int q = m ? m->quantum : 4;
		float ph = m ? m->linkPhase.load() : 1.4f;
		bool playing = m ? m->linkPlaying.load() : true;
		float bw = std::min(9.f, (W - 30.f) / q - 2.f);
		for (int i = 0; i < q; i++) {
			nvgBeginPath(vg);
			nvgRoundedRect(vg, 4.f + i * (bw + 2.f), 12.f, bw, 4.f, 1.f);
			nvgFillColor(vg, on && (int) ph == i ? ACC : palette::SCREEN_LINE);
			nvgFill(vg);
		}
		if (on)
			genra_ui::text(vg, f, W - 4.f, 16.f, playing ? "PLAY" : "STOP", 5.4f, playing ? ACC : palette::SCREEN_DIM,
			               NVG_ALIGN_RIGHT, 0.3f);
	}
};

} // namespace mapx

struct MapXWidget;

/** The display: what comes in, the list of mappings (wheel: scroll, click: select). */
struct MapXDisplay : OpaqueWidget {
	MapX* m = nullptr;
	int* sel = nullptr;
	int scroll = 0;
	static constexpr float HEAD = 17.f, ROW = 11.f;
	int visible() const { return std::max(1, (int) ((box.size.y - HEAD - 4.f) / ROW)); }
	void ensureVisible(int i) {
		int v = visible();
		if (i < scroll)
			scroll = i;
		if (i >= scroll + v)
			scroll = i - v + 1;
		scroll = std::max(0, scroll);
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		if (m && e.scrollDelta.y != 0.f) {
			int maxS = std::max(0, (int) m->rows.size() - visible());
			scroll = clamp(scroll + (e.scrollDelta.y < 0.f ? 2 : -2), 0, maxS);
			e.consume(this);
			return;
		}
		OpaqueWidget::onHoverScroll(e);
	}
	void onButton(const ButtonEvent& e) override {
		if (m && e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) {
			int i = scroll + (int) ((e.pos.y - HEAD) / ROW);
			if (e.pos.y >= HEAD && i >= 0 && i < (int) m->rows.size())
				*sel = i;
			e.consume(this);
			return;
		}
		OpaqueWidget::onButton(e);
	}
	std::string headLine();
	void draw(const DrawArgs& args) override {}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer != 1) {
			OpaqueWidget::drawLayer(args, layer);
			return;
		}
		NVGcontext* vg = args.vg;
		float W = box.size.x;
		auto f = genra_ui::boldFont();
		nvgSave(vg);
		nvgScissor(vg, 0, 0, W, box.size.y);
		if (!m) {
			genra_ui::text(vg, f, 6, 12, "IN  APC · NOTE 56 · CH1", 7.f, ACC, NVG_ALIGN_LEFT, 0.6f);
			genra_ui::text(vg, f, 6, HEAD + 9, "MIDI MAPPER · 4 CONTROLLERS · LINK", 6.4f, palette::SCREEN_DIM, NVG_ALIGN_LEFT, 0.5f);
		} else {
			genra_ui::text(vg, f, 6, 12, headLine(), 7.f, ACC, NVG_ALIGN_LEFT, 0.6f);
			int n = (int) m->rows.size(), v = visible();
			scroll = clamp(scroll, 0, std::max(0, n - v));
			if (n == 0)
				genra_ui::text(vg, f, 6, HEAD + 9, "NO CONTROLLER · PICK ONE IN CONTROLLER", 6.2f, palette::SCREEN_DIM,
				               NVG_ALIGN_LEFT, 0.4f);
			for (int k = 0; k < v && scroll + k < n; k++) {
				const MapX::Row& r = m->rows[scroll + k];
				float y = HEAD + 8.f + k * ROW;
				bool s = (scroll + k) == *sel;
				if (s) {
					nvgBeginPath(vg);
					nvgRoundedRect(vg, 2, y - 8.f, W - 4, ROW - 0.5f, 2);
					NVGcolor bg = ACC;
					bg.a = 0.16f;
					nvgFillColor(vg, bg);
					nvgFill(vg);
				}
				NVGcolor toC = r.free || r.off ? palette::SCREEN_DIM : (r.taken ? palette::onScreenWarm(nvgRGB(0xff, 0x6a, 0x6a)) : (s ? ACC : palette::SCREEN_TXT));
				int dt = r.src.dev >= 0 && r.src.dev < NDEV ? m->devType[r.src.dev] : D_OTHER;
				std::string from = (dt != D_OTHER ? std::string(TYPE_SHORT[dt]) + " " : string::f("%d ", r.src.dev + 1)) + r.from;
				genra_ui::text(vg, f, 6, y, from, 6.2f, palette::SCREEN_DIM, NVG_ALIGN_LEFT, 0.4f);
				std::string to = r.to;
				if (to.size() > 14)
					to = to.substr(0, 14);
				genra_ui::text(vg, f, W * 0.40f, y, to + (r.user && !r.off ? "*" : ""), 6.2f, toC, NVG_ALIGN_LEFT, 0.4f);
				genra_ui::text(vg, f, W - 5, y, r.taken ? "TAKEN" : r.mode, 5.6f, palette::SCREEN_DIM, NVG_ALIGN_RIGHT, 0.3f);
			}
			// a scroll bar when the list is longer
			if (n > v) {
				float h = box.size.y - HEAD - 4.f;
				float bh = std::max(8.f, h * v / n), by = HEAD + (h - bh) * scroll / std::max(1, n - v);
				nvgBeginPath(vg);
				nvgRoundedRect(vg, W - 2.5f, by, 1.5f, bh, 0.75f);
				nvgFillColor(vg, palette::SCREEN_LINE);
				nvgFill(vg);
			}
		}
		nvgResetScissor(vg);
		nvgRestore(vg);
		OpaqueWidget::drawLayer(args, layer);
	}
};

std::string MapXDisplay::headLine() {
	if (m->learnOn)
		return "LEARN · CONTROL + PARAMETER";
	if (system::getTime() - m->noDrawTime < 3.0)
		return "NO SCHLAG DRAW (SAME PACKAGE AS MAP-X)";
	int d = m->lastDev.load();
	int td = m->theory ? m->theoryD.load() : -1;
	if (td >= 0 && (d < 0 || d == td))
		return m->theory->ready() ? "THEORYBOARD · PAGE " + m->theory->page() : "THEORYBOARD: HOLD 5 + 12 FOR GENRA";
	if (d < 0)
		return m->genraFound ? "WAITING FOR MIDI" : "NO GENRA CHOP / TECHNO IN THE RACK";
	std::string dn = d < NDEV && m->devType[d] != D_OTHER ? TYPE_SHORT[m->devType[d]] : string::f("PLACE %d", d + 1);
	int k = m->lastKind.load(), num = m->lastNum.load() % 128, ch = m->lastCh.load(); // (Launchpad: num carries the channel)
	switch (k) {
		case K_NOTE: return string::f("IN  %s · NOTE %d · CH%d", dn.c_str(), num, ch + 1);
		case K_CC: return string::f("IN  %s · CC %d = %d · CH%d", dn.c_str(), num, m->lastVal.load(), ch + 1);
		case K_PC: return string::f("IN  %s · PC %d · CH%d", dn.c_str(), num, ch + 1);
		case K_SYSEX: return string::f("IN  %s · SYSEX", dn.c_str());
		default: return "";
	}
}

#include "MapXShow.hpp"

struct MapXWidget : ModuleWidget {
	MapXDisplay* disp = nullptr;
	int sel = -1;
	uint32_t seenSeq = 0;
	Src learnSrc;
	int64_t learnModule = -1;
	int learnParam = -1;
	bool prevBtn[3] = {};
	int frames = 0;

	MapXWidget(MapX* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/MapX.svg")));
		jiant::addScrews(this);

		disp = new MapXDisplay;
		disp->m = module;
		disp->sel = &sel;
		disp->box = jiant::area(L::DISPLAY).grow(Vec(-1, -1));
		addChild(disp);

		// CONTROLLER: per place DEVICE (all MIDI inputs of all drivers), MAP, LIGHT
		struct Dev {
			int driver, id;
		};
		auto list = []() {
			std::vector<std::pair<Dev, std::string>> l;
			l.push_back({{-1, -1}, "NONE"});
			for (int driverId : midi::getDriverIds()) {
				midi::Driver* drv = midi::getDriver(driverId);
				if (!drv)
					continue;
				for (int id : drv->getInputDeviceIds())
					l.push_back({{driverId, id}, drv->getInputDeviceName(id)});
			}
			return l;
		};
		static const char* DEMO_DEV[NDEV] = {"MIDI MIX", "LPX MIDI", "APC MINI MK2", "LPMINIMK3 MIDI", "LPMINIMK3 MIDI"};
		for (int d = 0; d < NDEV; d++) {
			Field* f = createWidget<Field>(Vec(L::DEVF[d][0], L::DEVF[d][1]));
			f->box.size = Vec(L::DEVF[d][2], L::DEVF[d][3]);
			f->label = string::f("%d", d + 1);
			f->names = [=]() {
				std::vector<std::string> ns;
				for (auto& e : list())
					ns.push_back(e.second);
				return ns;
			};
			f->current = [=]() {
				if (!module)
					return 0;
				auto l = list();
				for (int k = 1; k < (int) l.size(); k++)
					if (l[k].first.driver == module->midiIn[d].getDriverId() && l[k].first.id == module->midiIn[d].getDeviceId())
						return k;
				return 0;
			};
			f->choose = [=](int k) {
				if (!module)
					return;
				auto l = list();
				if (k <= 0 || k >= (int) l.size())
					module->midiIn[d].setDeviceId(-1);
				else {
					module->midiIn[d].setDriverId(l[k].first.driver);
					module->midiIn[d].setDeviceId(l[k].first.id);
					module->midiIn[d].setChannel(-1);
				}
				module->outs[d].setDeviceId(-1);
				module->outName[d].clear();
				module->dirty = true;
			};
			f->text = [=]() -> std::string {
				if (!module)
					return DEMO_DEV[d];
				std::string n = module->deviceName(d);
				return n.empty() ? "NONE" : string::uppercase(n);
			};
			f->dot = [=]() -> NVGcolor {
				if (!module)
					return nvgRGB(0x3c, 0xc8, 0x6a);
				return module->midiIn[d].getDeviceId() >= 0 ? nvgRGB(0x3c, 0xc8, 0x6a) : genra_ui::LAMP;
			};
			addChild(f);

			Field* mf = createWidget<Field>(Vec(L::MAPF[d][0], L::MAPF[d][1]));
			mf->box.size = Vec(L::MAPF[d][2], L::MAPF[d][3]);
			mf->label = "";
			mf->names = []() { return std::vector<std::string>(PROFILE_NAME, PROFILE_NAME + NUM_PROFILES); };
			mf->current = [=]() { return module ? module->profile[d] : (int) PF_AUTO; };
			mf->choose = [=](int i) {
				if (module) {
					module->profile[d] = clamp(i, 0, NUM_PROFILES - 1);
					module->dirty = true;
				}
			};
			static const char* DEMO_MAP[NDEV] = {"MIDI MIX", "LAUNCHPAD X", "APC MINI", "LP MINI 1-8", "LP MINI 9-16"};
			mf->text = [=]() -> std::string {
				if (!module)
					return DEMO_MAP[d];
				if (module->devType[d] == D_LPM)
					return module->miniSide(d) == 0 ? "LP MINI 1-8" : "LP MINI 9-16";
				return TYPE_NAME[module->devType[d]];
			};
			mf->color = [=]() -> NVGcolor {
				return module && module->devType[d] == D_OTHER ? genra_ui::DIM : genra_ui::TXT;
			};
			addChild(mf);

			Field* lf = createWidget<Field>(Vec(L::LITF[d][0], L::LITF[d][1]));
			lf->box.size = Vec(L::LITF[d][2], L::LITF[d][3]);
			lf->label = "";
			lf->names = []() { return std::vector<std::string>{"LIGHT OFF", "LIGHT ON"}; };
			lf->current = [=]() { return module && !module->lightOn[d] ? 0 : 1; };
			lf->choose = [=](int i) {
				if (module) {
					module->lightOn[d] = i == 1;
					std::memset(module->ledSent[d], 0xff, sizeof(module->ledSent[d]));
				}
			};
			lf->menu = [=](Menu* menu) {
				if (!module)
					return;
				menu->addChild(createCheckMenuItem("Light on", "", [=]() { return module->lightOn[d]; }, [=]() {
					module->lightOn[d] = !module->lightOn[d];
					std::memset(module->ledSent[d], 0xff, sizeof(module->ledSent[d]));
				}));
				menu->addChild(new MenuSeparator);
				std::string use = module->outInUse(d);
				menu->addChild(createMenuLabel(use.empty() ? "Lights go to: NO OUTPUT" : "Lights go to: " + use));
				menu->addChild(createCheckMenuItem("Find the output (automatic)", "", [=]() { return module->outPick[d].empty(); },
				                                   [=]() {
					                                   module->outPick[d].clear();
					                                   module->outName[d].clear();
				                                   }));
				midi::Output& o = module->outs[d];
				for (int id : o.getDeviceIds()) {
					std::string n = o.getDeviceName(id);
					menu->addChild(createCheckMenuItem(n, "", [=]() { return module->outPick[d] == n; }, [=]() {
						module->outPick[d] = n;
						module->outName[d].clear();
					}));
				}
			};
			auto hasLight = [=]() {
				if (!module)
					return true;
				int t = module->devType[d];
				return t == D_LPX || t == D_APC || t == D_MIX || t == D_LPM || t == D_THB;
			};
			lf->text = [=]() -> std::string {
				if (!hasLight())
					return "-";
				if (module && !module->lightOn[d])
					return "OFF";
				if (module && module->midiIn[d].getDeviceId() >= 0 && !module->outOk[d])
					return "NO OUT";
				return "LIGHT";
			};
			lf->color = [=]() -> NVGcolor {
				if (!hasLight() || (module && !module->lightOn[d]))
					return genra_ui::DIM;
				return nvgRGB(0x3c, 0xc8, 0x6a);
			};
			addChild(lf);
		}

		// SAVE / LOAD the own mappings, SYNC
		Field* sv = createWidget<Field>(Vec(L::SAVEF[0], L::SAVEF[1]));
		sv->box.size = Vec(L::SAVEF[2], L::SAVEF[3]);
		sv->label = "MAPS";
		sv->text = []() -> std::string { return "SAVE / LOAD"; };
		sv->menu = [=](Menu* menu) {
			if (!module)
				return;
			menu->addChild(createMenuItem("Save own mappings as …", "", [=]() { module->saveMaps(); }, module->users.empty()));
			menu->addChild(createMenuItem("Load own mappings …", "", [=]() { module->loadMaps(); }));
			menu->addChild(createMenuLabel("(the ready-made maps need no saving)"));
		};
		addChild(sv);
		Field* sy = createWidget<Field>(Vec(L::SYNCF[0], L::SYNCF[1]));
		sy->box.size = Vec(L::SYNCF[2], L::SYNCF[3]);
		sy->label = "RECONNECT";
		sy->text = []() -> std::string { return "SYNC"; };
		sy->menu = [=](Menu* menu) {
			if (!module)
				return;
			menu->addChild(createMenuItem("Reconnect all controllers (as unplugging and plugging in)", "",
			                              [=]() { module->resync(); }));
		};
		addChild(sy);

		addParam(createLightParamCentered<VCVLightBezel<MapXLight>>(jiant::at(L::LEARN), module,
		                                                                                        MapX::LEARN_PARAM, MapX::LEARN_LIGHT));
		addParam(createParamCentered<VCVBezel>(jiant::at(L::CLEAR), module, MapX::CLEAR_PARAM));
		addParam(createParamCentered<VCVBezel>(jiant::at(L::UNDO), module, MapX::UNDO_PARAM));

		ModeLamps* ml = new ModeLamps;
		ml->m = module;
		ml->dx = L::MODE[2];
		ml->box.pos = Vec(L::MODE[0] - ml->dx / 2, L::MODE[1] - 8);
		ml->box.size = Vec(ml->dx * 4, 16);
		ml->selMode = [=]() -> int {
			if (!module)
				return 0;
			if (sel < 0 || sel >= (int) module->rows.size())
				return -1;
			return module->modeOfRow(module->rows[sel]);
		};
		ml->pick = [=](int i) {
			if (module && sel >= 0 && sel < (int) module->rows.size())
				module->setMode(module->rows[sel], i);
		};
		addChild(ml);

		// LINK
		LinkScreen* ls = new LinkScreen;
		ls->m = module;
		ls->box = jiant::area(L::LINKSCR);
		addChild(ls);
		Field* lk = createWidget<Field>(Vec(L::LINKF[0], L::LINKF[1]));
		lk->box.size = Vec(L::LINKF[2], L::LINKF[3]);
		lk->names = []() { return std::vector<std::string>{"LINK OFF", "LINK ON"}; };
		lk->current = [=]() { return module && module->linkOn ? 1 : 0; };
		lk->choose = [=](int i) {
			if (module)
				module->setLink(i == 1);
		};
		lk->color = [=]() -> NVGcolor { return module && module->linkOn ? nvgRGB(0x3c, 0xc8, 0x6a) : genra_ui::TXT; };
		addChild(lk);
		Field* ss = createWidget<Field>(Vec(L::SSF[0], L::SSF[1]));
		ss->box.size = Vec(L::SSF[2], L::SSF[3]);
		ss->names = []() { return std::vector<std::string>{"START OFF", "START ON"}; };
		ss->current = [=]() { return module && !module->linkSS ? 0 : 1; };
		ss->choose = [=](int i) {
			if (module)
				module->setStartStop(i == 1);
		};
		addChild(ss);
		Field* qf = createWidget<Field>(Vec(L::QUANTF[0], L::QUANTF[1]));
		qf->box.size = Vec(L::QUANTF[2], L::QUANTF[3]);
		static const int QV[4] = {1, 2, 4, 8};
		qf->names = []() { return std::vector<std::string>{"BAR = 1", "BAR = 2", "BAR = 4", "BAR = 8"}; };
		qf->current = [=]() {
			int q = module ? module->quantum : 4;
			return q >= 8 ? 3 : q >= 4 ? 2 : q >= 2 ? 1 : 0;
		};
		qf->choose = [=](int i) {
			if (module)
				module->quantum = QV[clamp(i, 0, 3)];
		};
		addChild(qf);
	}

	void selectSrc(const Src& s) {
		MapX* m = dynamic_cast<MapX*>(module);
		for (int i = 0; i < (int) m->rows.size(); i++)
			if (m->rows[i].src.same(s)) {
				sel = i;
				disp->ensureVisible(i);
				return;
			}
	}

	void step() override {
		ModuleWidget::step();
		MapX* m = dynamic_cast<MapX*>(module);
		if (!m)
			return;
		if (!m->autoPicked)
			m->autoPick();
		else if (!m->minisPicked) {
			bool any = false;
			for (int d = 0; d < NDEV; d++)
				any |= m->midiIn[d].getDeviceId() >= 0 && devTypeOfName(m->deviceName(d)) == D_LPM;
			if (any)
				m->minisPicked = true;
			else
				m->pickMinis();
		}
		if (!m->theoryPicked)
			m->pickTheory();
		if (m->linkWanted) {
			m->linkWanted = false;
			m->rebuild();
			m->setLink(true);
		}
		{ // MAP-PUSH came or went, or its place got a controller: build again
			bool want = m->pushAlive();
			int vd = m->virtD.load();
			if (want != (vd >= 0) || (vd >= 0 && m->midiIn[vd].getDeviceId() >= 0))
				m->rebuild();
		}
		m->presetStep();
		m->stepTapStep();
		{ // MAP-PUSH (17 Dec 2026): the pads follow the Push's page (its page START, the steps' mode DRUMS)
			pushbus::Bus& b = pushbus::bus();
			int rp = b.reqPage.exchange(-1), rm = b.reqMode.exchange(-1), vd = m->virtD.load();
			if (vd >= 0 && rp >= 0 && rp < NUM_MINI_PAGES)
				m->lpmPg[vd].store(rp);
			if (rm >= 0)
				m->miniSetMode(rm);
		}
		m->miniStep();
		m->ledStep();
		m->theoryStep();

		// the buttons (here, on the UI thread: they change the own mappings)
		bool btn[3];
		for (int i = 0; i < 3; i++)
			btn[i] = m->params[MapX::LEARN_PARAM + i].getValue() > 0.5f;
		if (btn[0] && !prevBtn[0]) {
			m->learnOn = !m->learnOn;
			learnSrc = Src();
			learnModule = -1;
			learnParam = -1;
			if (APP->scene->rack)
				APP->scene->rack->touchedParam = nullptr;
		}
		if (btn[1] && !prevBtn[1] && sel >= 0 && sel < (int) m->rows.size()) {
			Src s = m->rows[sel].src;
			m->clearRow(m->rows[sel]);
			m->rebuild();
			selectSrc(s);
		}
		if (btn[2] && !prevBtn[2] && !m->undo.empty()) {
			m->users = m->undo.back();
			m->undo.pop_back();
			m->dirty = true;
		}
		for (int i = 0; i < 3; i++)
			prevBtn[i] = btn[i];

		// what came in: select its row; in LEARN it is the control
		uint32_t seq = m->lastSeq.load();
		if (seq != seenSeq) {
			seenSeq = seq;
			Src s;
			s.dev = (int8_t) m->lastDev.load();
			s.kind = (int8_t) m->lastKind.load();
			s.num = m->lastNum.load();
			if (s.valid()) {
				if (m->learnOn)
					learnSrc = s;
				selectSrc(s);
			}
		}
		// in LEARN: the parameter last touched (not one of MAP-X's own)
		if (m->learnOn && APP->scene->rack) {
			ParamWidget* tp = APP->scene->rack->touchedParam;
			if (tp && tp->module && tp->module != m) {
				learnModule = tp->module->id;
				learnParam = tp->paramId;
				APP->scene->rack->touchedParam = nullptr;
			}
			if (learnSrc.valid() && learnModule >= 0) {
				m->learn(learnSrc, learnModule, learnParam);
				m->learnOn = false;
				Src s = learnSrc;
				m->rebuild();
				selectSrc(s);
				learnSrc = Src();
				learnModule = -1;
			}
		}

		// now and then: GENRA added or removed, a device changed name, a module of an own mapping gone
		if (++frames >= 30) {
			frames = 0;
			m->dirty = true;
		}
		if (m->dirty) {
			Src s;
			if (sel >= 0 && sel < (int) m->rows.size())
				s = m->rows[sel].src;
			m->rebuild();
			sel = -1;
			if (s.valid())
				selectSrc(s);
		}
	}

	void appendContextMenu(Menu* menu) override {
		MapX* m = dynamic_cast<MapX*>(module);
		if (!m)
			return;
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuItem("Show map", "", [=]() { mapxshow::open(m); }));
		menu->addChild(createMenuItem("Remove all own mappings", "", [=]() {
			m->pushUndo();
			m->users.clear();
			m->dirty = true;
		}, m->users.empty()));
		menu->addChild(createIndexSubmenuItem(
		    "Ready-made map for", std::vector<std::string>(ENGINE_NAME, ENGINE_NAME + E_TECHNO), // 17 Dec 2026: GENRA TECHNO is discontinued
		    [=]() -> size_t { return (size_t) m->engineSel; }, [=](size_t i) {
			    m->engineSel = (int) i;
			    m->dirty = true;
		    }));
		menu->addChild(createMenuLabel(m->genraFound ? (m->chop ? "Now: GENRA CHOP" : "Now: GENRA TECHNO") : "Now: none in the rack"));
		menu->addChild(createMenuLabel("MIDImix: factory settings. Launchpad X: Custom 1 ch 6, Custom 2 ch 2, Custom 3 BREAK"));
		menu->addChild(createMenuLabel("(Custom 4: SCHLAG DRAW's steps). MPK mini: knobs CC 70-77 = SCHLAG RANDOM."));
		menu->addChild(createMenuLabel("APC mini mk2: in its normal (session) mode, not Note or Drum."));
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("Launchpad Mini mk3 (two): right column = page (STEPS, SPUREN, SONG, BREAK, KISTE)"));
		menu->addChild(createBoolPtrMenuItem("Swap the Minis (the other one is steps 1-8)", "", &m->miniSwap));
		menu->addChild(createMenuLabel("Minis in Programmer mode: hold Session, tap the orange button (after every power-on)"));
		menu->addChild(createMenuItem("Minis: Programmer mode by SysEx (test)", "", [=]() {
			for (int d = 0; d < NDEV; d++)
				if (m->devType[d] == D_LPM)
					m->progWant[d] = true;
		}));
	}
};

Model* modelMapX = genraModel<MapX, MapXWidget>("GenraMapX");

// ---------------------------------------------------------------- MAP-PUSH without MAP-X (17 Dec 2026)
namespace minipages {
bool chopPad(int page, int cell, Fn& f) {
	if (cell < 0 || cell > 63 || (page != MP_SPUREN && page != MP_SONG && page != MP_START))
		return false;
	int16_t num = miniMapNum(page, 11 + 10 * (cell / 8) + cell % 8);
	for (const PEntry& e : CHOPMAP())
		if (e.dev == D_LPM && e.kind == K_NOTE && e.num == num && e.param != G_FREE) {
			if (e.target != mapx::T_GENRA && e.target != mapx::T_FX && e.target != mapx::T_SCHLAG)
				return false;
			f.target = e.target, f.param = e.param, f.mode = e.mode, f.dir = e.dir, f.name = e.name;
			return true;
		}
	return false;
}
uint8_t chopColour(int page, int cell, rack::engine::Module* g, const int* parts) {
	if (cell < 0 || cell > 63)
		return 0;
	int row = cell / 8, c = cell % 8;
	if (page == MP_START) { // the APC's page 1: SPUREN's colours, the square top right in the APC's
		if (row >= 4 && c >= 4) {
			Fn f;
			return chopPad(page, cell, f) ? apcColour(f.name) : 0;
		}
		return MapX::chopPageCol(MP_SPUREN, row, c, g, nullptr);
	}
	if (page == MP_SPUREN || page == MP_SONG)
		return MapX::chopPageCol(page, row, c, g, nullptr, page == MP_SONG ? parts : nullptr);
	return 0;
}
} // namespace minipages
