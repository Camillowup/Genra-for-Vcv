// SPDX-License-Identifier: GPL-3.0-only
// MAP-PUSH (17 Dec 2026): the Ableton Push 2 as GENRA CHOP's master controller, in its User mode (Project-2501
// entwuerfe/push2: Entwurf 1-4, the display sketches). Its own module, next to MAP-X:
//  - the 8 encoders and the 8 buttons above the display work on one of eight pages (MIX, CHOP, STIL, SCHLAG, BREAK,
//    KISTE, BEBEN, SPLITTER; PAGE ◀ ▶ or SHIFT + a button above the display), TEMPO and SWING always, PLAY STOP
//    RECORD UNDO NEW always;
//  - the 64 pads: the scene column (1/4 … 1/16) chooses a page of the Launchpad Minis (STEPS, SPUREN, SONG, BREAK,
//    KISTE); 2.41.0: MAP-PUSH plays them itself (SPUREN, SONG, START with MAP-X's map, core/MiniPages.hpp; BREAK, KISTE
//    straight to the module), no MAP-X needed; only STEPS (the step sequencer) still goes to MAP-X on a free place as if a
//    Mini were there (core/PushBus.hpp), the buttons under the display then its top row; 1/16t (or the encoder page CHOP) gives the pads the 64 chops of GENRA CHOP (banks A-D);
//  - the display (960 x 160) through USB (Windows' WinUSB with the driver Ableton Live installs; Windows only for now): names and values, GENRA CHOP's
//    waveform, BREAK's chops, KISTE's record, SCHLAG's samples, SPLITTER's fractals. It is drawn with NanoVG into a
//    framebuffer on the UI thread and sent by a thread of its own.
// Ableton Live must not use the Push meanwhile (one program at a time). MIDI: the Push's second port (User).
#include "../GenraChopModule.hpp"
#include "../ChopUI.hpp"
#include "../../../shared/src/core/Family.hpp"
#include "../../../shared/src/ui/GenraUI.hpp"
#include "../../../shared/src/core/PushBus.hpp"
#include "../../../shared/src/core/BreakGrid.hpp"
#include "../../../shared/src/core/KisteGrid.hpp"
#include "../../../shared/src/core/PushPeek.hpp"
#include "../../../shared/src/core/MiniPages.hpp"
#include "../../../shared/src/beben/BebenIds.hpp"
#include "../../../shared/src/Follow.hpp"
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <mutex>
#include <thread>
#ifdef ARCH_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <setupapi.h>
#include <winusb.h>
#endif

namespace mappush {

namespace gui = genra_ui;

// ---------------------------------------------------------------- the Push 2's controls (User port, Push2-map.json)
enum : int {
	CC_TAP = 3, CC_METRO = 9, CC_TEMPO = 14, CC_SWING = 15, CC_LOWER = 20, CC_STOP = 29, CC_SCENE = 36, CC_SHIFT = 49,
	CC_ENC = 71, CC_MASTER = 79, CC_PLAY = 85, CC_REC = 86, CC_NEW = 87, CC_PAGEL = 62, CC_PAGER = 63, CC_UPPER = 102,
	CC_UNDO = 119, PAD0 = 36
};
static const uint8_t SYSEX_HEAD[6] = {0xF0, 0x00, 0x21, 0x1D, 0x01, 0x01};

// ---------------------------------------------------------------- the targets
// (M_HIRN: the test plugin GENRA Hirn, found by its plugin's slug; the others are GENRA CHOP's)
enum Mod { M_CHOP, M_BREAK, M_KISTE, M_SCHLAG, M_BEBEN, M_SPLIT, M_FUNKE, M_SCHMELZ, M_HIRN, M_FX, NUM_MODS };
static const char* const MOD_SLUG[NUM_MODS] = {"GenraChop", "GenraChopBreak", "Kiste", "Schlag", "Beben", "Splitter",
                                               "Funke", "Schmelz", "Hirn", "GenraChopFx"};

// GENRA CHOP's parameter ids (as MAP-X: shared/src/mapx/MapX.cpp ChopParam / ChopBtn / ChopFld)
enum {
	C_BPM = 0, C_SWING = 1, C_VOL = 2, C_MUTATE = 4, C_PITCH = 5, C_CHOPS = 6, C_DENS = 7, C_TK2 = 11, C_MOVE = 15,
	C_BTN = 16, C_FLD = C_BTN + 27
};
enum { CB_STOP = 0, CB_PLAY, CB_LOAD = 7, CB_REC, CB_LOCK, CB_ROOT, CB_UNDO, CB_NEWALL = 14, CB_TNEW = 19, CB_TCLR = 23 };
enum { CF_ERA = 0, CF_STYLE, CF_KEY, CF_MODE, CF_CPAT, CF_WMODE, CF_LBARS, CF_TMODE };
// GENRA CHOP BREAK (chop/src/ChopBreak.cpp ParamId)
enum { B_PITCH = 12, B_DECAY, B_STUTTER, B_SHUFFLE, B_RATE, B_MORPH = 45, B_CUT, B_PUNCH, B_GEST = 48 + 4 };
// KISTE (chop/src/kiste/Kiste.cpp ParamId)
enum { K_NEXT = 0, K_LOOP, K_BACK, K_KEEP, K_BARS = 7, K_PITCH = 20, K_LEVEL = 23, K_POS = 37, K_STEM = 40, K_PPREV = 48, K_PNEXT, K_GENSTEM, K_ONEPREV, K_ONENEXT };
// SCHLAG (shared/src/schlag/Schlag.cpp ParamId; 8 tracks, 4 knobs each)
enum { S_SAMPLE = 0, S_RAND = 8, S_BASIC = 16, S_MUTE = 24, S_SOLO = 32, S_K = 40, S_RNDALL = 107, S_UNDO = 108 };
// SPLITTER (shared/src/splitter/Splitter.cpp ParamId)
enum { P_SEED = 0, P_SET = 8, P_LOCK = 9, P_K = 17, P_MODE = 81, P_UNDO = 85, P_SAVE = 86 };
// FUNKE (shared/src/funke/Funke.cpp ParamId)
enum {
	F_MODEL, F_TIMBRE, F_BITE, F_WIDTH, F_SUB, F_VMODE, F_GLIDE, F_ACCENT, F_FTYPE, F_CUTOFF, F_RES, F_FENV, F_KEY, F_FATK,
	F_FDEC, F_DRIVE, F_ATK, F_DEC, F_SUS, F_REL, F_VDEPTH, F_VRATE, F_VDELAY, F_EDIV, F_CHORUS, F_ECHO, F_FDBK, F_LOFI, F_VERB
};
// SCHMELZ (shared/src/schmelz/Schmelz.cpp ParamId)
enum {
	W_REG, W_CRESC, W_REL, W_TONE, W_ENSDEPTH, W_OCT, W_ENS, W_SOUND, W_DECAY, W_SUSTAIN, W_TREM, W_SPLIT, W_ATK, W_TRATE,
	W_VEL, W_HOLD, W_BAL, W_ANIM, W_ARATE, W_PHASER, W_PRATE, W_VERB, W_SIZE, W_VOLUME
};
// GENRA Hirn (testmodulesvcv genra-hirn/src/Hirn.cpp ParamId)
enum { H_LEARN, H_LIKE, H_SKIP, H_FORGET, H_TASTE, H_WSTYLE, H_WBPM, H_WFOLDER, H_WPATT, H_UNDO, H_SUGG, H_WLOOP, H_WKIT, H_WBREAK }; // (2.42: BPM and FOLDER went)

enum Kind : uint8_t { T_NONE, T_KNOB, T_FIELD };     // an encoder: a knob (its range), a field (GENRA CHOP's lists)
// BT_CYCLE (SCHLAG, SPLITTER): the track's own layer goes on; BT_LAYER: the page's layer
enum BKind : uint8_t { BT_NONE, BT_HOLD, BT_TOGGLE, BT_GRID, BT_LAYER, BT_NEWSET, BT_CYCLE };
struct Enc {
	int8_t mod;
	int16_t param;
	Kind kind;
	const char* name;
};
struct Btn {
	int8_t mod;
	int16_t param; // BT_GRID: KISTE's grid cell; BT_LAYER: the layer; BT_CYCLE: the track
	BKind kind;
	const char* name;
};
// 17 Dec 2026 (Bastian): the order MIX CHOP STIL BREAK KISTE SCHLAG SPLITTER BEBEN, then FUNKE SCHMELZ HIRN (SHIFT + the
// scene column: pages 9-16)
enum PageId { PG_MIX, PG_CHOP, PG_STIL, PG_BREAK, PG_KISTE, PG_SCHLAG, PG_SPLIT, PG_BEBEN, PG_FUNKE, PG_SCHMELZ, PG_HIRN, NUM_PAGES };
static const char* const PAGE_NAME[NUM_PAGES] = {"MIX", "CHOP", "STIL", "BREAK", "KISTE", "SCHLAG", "SPLITTER", "BEBEN",
                                                 "FUNKE", "SCHMELZ", "HIRN"};
// the colours of the pages (display) and of their buttons (Push palette, see setPalette)
static const NVGcolor PAGE_COL[NUM_PAGES] = {nvgRGB(0xe0, 0x44, 0x3a), nvgRGB(0xe8, 0xc5, 0x47), nvgRGB(0x6c, 0xc4, 0x6c),
                                            nvgRGB(0xff, 0x9a, 0x2e), nvgRGB(0x2e, 0xc4, 0xb6), nvgRGB(0x8b, 0x6c, 0xff),
                                            nvgRGB(0x5f, 0xb7, 0xff), nvgRGB(0x4f, 0xd0, 0x5a), nvgRGB(0x5e, 0xe0, 0xff),
                                            nvgRGB(0xff, 0x7f, 0xa8), nvgRGB(0x7e, 0xf2, 0xc8)};
static const uint8_t PAGE_LED[NUM_PAGES] = {5, 13, 21, 9, 37, 49, 41, 21, 37, 57, 29};
static const char* const TR[4] = {"DR", "BS", "ML", "PD"};
// the pads' pages (MAP-X's MiniPage; -1: GENRA CHOP's chops). 17 Dec 2026: START = the APC mini's page 1; PM_MOD: the
// page of the module the encoders show (SCHLAG, SPLITTER, BEBEN, FUNKE, SCHMELZ; MAP-PUSH plays it itself)
enum PadPage { PM_STEPS, PM_SPUREN, PM_SONG, PM_BREAK, PM_KISTE, PM_START, NUM_PAD_PAGES, PM_MOD = 8 };
static const char* const PAD_NAME[NUM_PAD_PAGES] = {"STEPS", "SPUREN", "SONG", "BREAK", "KISTE", "START"};
static const char* const DRUM[8] = {"KICK", "SNARE", "CLAP", "RIM", "C.HAT", "O.HAT", "TOM", "PERC"};
static bool hasModPads(int pg) {
	return pg == PG_SCHLAG || pg == PG_SPLIT || pg == PG_BEBEN || pg == PG_FUNKE || pg == PG_SCHMELZ;
}

/** The layers (17 Dec 2026): SCHLAG and SPLITTER per track (the button above it goes on), the others per page. */
struct Layers {
	int8_t drum[8] = {0, 0, 0, 0, 0, 0, 0, 0};  // SCHLAG: 0-3 knobs 1-4, 4 RANDOM, 5 SAMPLE
	int8_t voice[8] = {0, 0, 0, 0, 0, 0, 0, 0}; // SPLITTER: knobs 1-4
	int8_t page[NUM_PAGES] = {};                // BEBEN, FUNKE, SCHMELZ: the layer chosen above the display
};
static const int SCHLAG_LAYERS = 6, SPLIT_LAYERS = 4;
static const char* const BEBEN_LAY[8] = {"KLANG", "SCHICHTEN", "AMP ENV", "FLT ENV", "LFO", "FX 1+2", "FX 3+4", "MACRO"};
static const char* const FUNKE_LAY[4] = {"KLANG", "FILTER", "HÜLLE", "FX"};
static const char* const SCHMELZ_LAY[3] = {"STRINGS", "SOLO", "FX"};
static int layerCount(int pg) { return pg == PG_BEBEN ? 8 : pg == PG_FUNKE ? 4 : pg == PG_SCHMELZ ? 3 : 0; }

/** The page's encoder e. */
static Enc encOf(int pg, int e, const Layers& lay) {
	switch (pg) {
		case PG_MIX:
			if (e < 4)
				return {M_CHOP, (int16_t) (C_DENS + e), T_KNOB, nullptr};
			return {M_CHOP, (int16_t) (C_FLD + CF_TMODE + e - 4), T_FIELD, nullptr};
		case PG_CHOP: {
			static const Enc E[8] = {{M_CHOP, C_MUTATE, T_KNOB, "MUTATE"}, {M_CHOP, C_PITCH, T_KNOB, "PITCH"},
			                         {M_CHOP, C_CHOPS, T_KNOB, "CHOPS"},   {M_CHOP, C_MOVE, T_KNOB, "MOVE"},
			                         {M_CHOP, C_FLD + CF_MODE, T_FIELD, "CUT MODE"}, {M_CHOP, C_FLD + CF_CPAT, T_FIELD, "CHOP PAT"},
			                         {M_CHOP, C_FLD + CF_LBARS, T_FIELD, "LOOP BARS"}, {M_CHOP, C_VOL, T_KNOB, "CHOP LVL"}};
			return E[e];
		}
		case PG_STIL: {
			static const Enc E[8] = {{M_CHOP, C_FLD + CF_ERA, T_FIELD, "ERA"}, {M_CHOP, C_FLD + CF_STYLE, T_FIELD, "STYLE"},
			                         {M_CHOP, C_FLD + CF_KEY, T_FIELD, "KEY"}, {M_CHOP, C_FLD + CF_WMODE, T_FIELD, "WARP MODE"},
			                         {M_CHOP, C_TK2, T_KNOB, "DR CHOP"},     {M_CHOP, C_TK2 + 1, T_KNOB, "BS OCT"},
			                         {M_CHOP, C_TK2 + 2, T_KNOB, "ML CHOP"}, {M_CHOP, C_TK2 + 3, T_KNOB, "PD CHOP"}};
			return E[e];
		}
		case PG_SCHLAG: {
			int l = clamp((int) lay.drum[e], 0, SCHLAG_LAYERS - 1);
			if (l == 4)
				return {M_SCHLAG, (int16_t) (S_RAND + e), T_KNOB, nullptr};
			if (l == 5)
				return {M_SCHLAG, (int16_t) (S_SAMPLE + e), T_KNOB, nullptr};
			return {M_SCHLAG, (int16_t) (S_K + e * 4 + l), T_KNOB, nullptr};
		}
		case PG_BREAK: {
			static const Enc E[8] = {{M_BREAK, B_PITCH, T_KNOB, "PITCH"}, {M_BREAK, B_DECAY, T_KNOB, "DECAY"},
			                         {M_BREAK, B_STUTTER, T_KNOB, "STUTTER"}, {M_BREAK, B_SHUFFLE, T_KNOB, "SHUFFLE"},
			                         {M_BREAK, B_RATE, T_KNOB, "RATE"}, {M_BREAK, B_MORPH, T_KNOB, "MORPH"},
			                         {M_BREAK, B_CUT, T_KNOB, "AUTO-CUT"}, {M_BREAK, B_PUNCH, T_KNOB, "PUNCH"}};
			return E[e];
		}
		case PG_KISTE: {
			static const Enc E[8] = {{M_KISTE, K_POS, T_KNOB, "POSITION"}, {M_KISTE, K_BARS, T_KNOB, "BARS"},
			                         {M_KISTE, K_PITCH, T_KNOB, "PITCH"},  {M_KISTE, K_LEVEL, T_KNOB, "LEVEL"},
			                         {M_KISTE, K_STEM, T_KNOB, "DRUMS"},   {M_KISTE, K_STEM + 1, T_KNOB, "BASS"},
			                         {M_KISTE, K_STEM + 2, T_KNOB, "VOCAL"}, {M_KISTE, K_STEM + 3, T_KNOB, "OTHER"}};
			return E[e];
		}
		case PG_BEBEN: {
			using namespace beben;
			static const int16_t ID[8][8] = {
			    {SUB_LEVEL, BODY_LEVEL, TOP_LEVEL, CUTOFF, RES, FENV, FDRIVE, GLIDE},
			    {SUB_TONE, SUB_SHAPE, SUB_DRIVE, BODY_TONE, BODY_DETUNE, BODY_CHAR, TOP_GROWL, TOP_MOTION},
			    {AA, AD, AS, AR, KEY, SUB_PENV, BODY_FSEND, TOP_FSEND},
			    {FA, FD, FS, FR, FVEL, FTYPE, CUTOFF, RES},
			    {LFO_RATE, LFO_SHAPE, LFO_DEST, LFO_AMT, LFO_DEST2, LFO_AMT2, LFO_DEST3, LFO_AMT3},
			    {FX_K + 0, FX_K + 1, FX_K + 2, FX_K + 3, FX_K + 4, FX_K + 5, FX_K + 6, FX_K + 7},
			    {FX_K + 8, FX_K + 9, FX_K + 10, FX_K + 11, FX_K + 12, FX_K + 13, FX_K + 14, FX_K + 15},
			    {MACRO_FX, MACRO_FX2, MACRO_FX3, MACRO_FX4, MACRO_SUBFX, MACRO_WET, FX_TYPE, FX_TYPE2}};
			static const char* const NM[8][8] = {
			    {"SUB", "BODY", "TOP", "CUTOFF", "RESO", "FLT ENV", "DRIVE", "GLIDE"},
			    {"SUB TONE", "SUB SHAPE", "SUB DRIVE", "BODY TONE", "DETUNE", "CHARACTER", "GROWL", "MOTION"},
			    {"ATTACK", "DECAY", "SUSTAIN", "RELEASE", "KEY", "SUB P-ENV", "BODY > FLT", "TOP > FLT"},
			    {"F ATTACK", "F DECAY", "F SUSTAIN", "F RELEASE", "F VELO", "FILTER", "CUTOFF", "RESO"},
			    {"LFO RATE", "LFO SHAPE", "ZIEL 1", "MENGE 1", "ZIEL 2", "MENGE 2", "ZIEL 3", "MENGE 3"},
			    {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr},
			    {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr},
			    {"MACRO FX1", "MACRO FX2", "MACRO FX3", "MACRO FX4", "SUB FX", "WET", "FX1 TYPE", "FX2 TYPE"}};
			int l = clamp((int) lay.page[PG_BEBEN], 0, 7);
			return {M_BEBEN, ID[l][e], T_KNOB, NM[l][e]};
		}
		case PG_SPLIT:
			return {M_SPLIT, (int16_t) (P_K + e * 4 + clamp((int) lay.voice[e], 0, SPLIT_LAYERS - 1)), T_KNOB, nullptr};
		case PG_FUNKE: {
			static const int16_t ID[4][8] = {{F_TIMBRE, F_BITE, F_WIDTH, F_SUB, F_GLIDE, F_ACCENT, F_DRIVE, F_VDEPTH},
			                                 {F_CUTOFF, F_RES, F_FENV, F_KEY, F_FATK, F_FDEC, F_DRIVE, F_FTYPE},
			                                 {F_ATK, F_DEC, F_SUS, F_REL, F_VDEPTH, F_VRATE, F_VDELAY, F_GLIDE},
			                                 {F_CHORUS, F_ECHO, F_FDBK, F_LOFI, F_VERB, F_EDIV, -1, -1}};
			static const char* const NM[4][8] = {{"TIMBRE", "BITE", "WIDTH", "SUB", "GLIDE", "ACCENT", "DRIVE", "VIBRATO"},
			                                     {"CUTOFF", "RESO", "FLT ENV", "KEY", "F ATTACK", "F DECAY", "DRIVE", "FILTER"},
			                                     {"ATTACK", "DECAY", "SUSTAIN", "RELEASE", "VIB TIEFE", "VIB RATE", "VIB DELAY", "GLIDE"},
			                                     {"CHORUS", "ECHO", "FEEDBACK", "LO-FI", "REVERB", "ECHO ZEIT", nullptr, nullptr}};
			int l = clamp((int) lay.page[PG_FUNKE], 0, 3);
			if (ID[l][e] < 0)
				return {-1, -1, T_NONE, nullptr};
			return {M_FUNKE, ID[l][e], T_KNOB, NM[l][e]};
		}
		case PG_SCHMELZ: {
			static const int16_t ID[3][8] = {{W_REG, W_CRESC, W_REL, W_TONE, W_ENSDEPTH, W_BAL, W_ANIM, W_ARATE},
			                                 {W_SOUND, W_DECAY, W_SUSTAIN, W_TREM, W_TRATE, W_ATK, W_VEL, W_VOLUME},
			                                 {W_PHASER, W_PRATE, W_VERB, W_SIZE, W_VOLUME, W_BAL, -1, -1}};
			static const char* const NM[3][8] = {{"REGISTER", "CRESC", "RELEASE", "TONE", "ENS TIEFE", "BALANCE", "ANIMATE", "ANIM RATE"},
			                                     {"SOLO KLANG", "DECAY", "SUSTAIN", "TREMOLO", "TREM RATE", "ATTACK", "VELOCITY", "VOLUME"},
			                                     {"PHASER", "PHAS RATE", "REVERB", "SIZE", "VOLUME", "BALANCE", nullptr, nullptr}};
			int l = clamp((int) lay.page[PG_SCHMELZ], 0, 2);
			if (ID[l][e] < 0)
				return {-1, -1, T_NONE, nullptr};
			return {M_SCHMELZ, ID[l][e], T_KNOB, NM[l][e]};
		}
		case PG_HIRN: {
			static const Enc E[8] = {{M_HIRN, H_TASTE, T_KNOB, "TASTE"},   {M_HIRN, H_LEARN, T_KNOB, "LEARN"},
			                         {M_HIRN, H_WSTYLE, T_KNOB, "STYLE ✓"}, {M_HIRN, H_WPATT, T_KNOB, "PATT ✓"},
			                         {M_HIRN, H_WLOOP, T_KNOB, "LOOP ✓"},   {M_HIRN, H_WKIT, T_KNOB, "KIT ✓"},
			                         {M_HIRN, H_WBREAK, T_KNOB, "BREAK ✓"}, {-1, -1, T_NONE, nullptr}};
			return E[e];
		}
	}
	return {-1, -1, T_NONE, nullptr};
}

/** The page's button b above the display. */
static Btn btnOf(int pg, int b) {
	switch (pg) {
		case PG_MIX:
			if (b < 4)
				return {M_CHOP, (int16_t) (C_BTN + CB_TNEW + b), BT_HOLD, nullptr};
			return {M_CHOP, (int16_t) (C_BTN + CB_TCLR + b - 4), BT_HOLD, nullptr};
		case PG_CHOP: {
			static const Btn B[8] = {{M_CHOP, C_BTN + CB_LOAD, BT_HOLD, "LOAD SMPL"}, {M_CHOP, C_BTN + CB_NEWALL, BT_HOLD, "NEW ALL"},
			                         {M_CHOP, C_BTN + CB_LOCK, BT_HOLD, "LOCK"},      {M_CHOP, C_BTN + CB_ROOT, BT_HOLD, "ROOT"},
			                         {-1, -1, BT_NONE, nullptr}, {-1, -1, BT_NONE, nullptr}, {-1, -1, BT_NONE, nullptr},
			                         {-1, -1, BT_NONE, nullptr}};
			return B[b];
		}
		case PG_SCHLAG: return {M_SCHLAG, (int16_t) b, BT_CYCLE, nullptr};
		case PG_SPLIT: return {M_SPLIT, (int16_t) b, BT_CYCLE, nullptr};
		case PG_BREAK: {
			static const char* const G[8] = {"REPEAT", "REARRANGE", "REVERSE", "TAPE STOP", "HALFTIME", "GATE", "LOOP", nullptr};
			if (b == 7)
				return {-1, -1, BT_NONE, nullptr};
			return {M_BREAK, (int16_t) (B_GEST + b), BT_HOLD, G[b]};
		}
		case PG_KISTE: {
			static const Btn B[8] = {{M_KISTE, K_NEXT, BT_HOLD, "NEXT"},   {M_KISTE, K_LOOP, BT_HOLD, "LOOP"},
			                         {M_KISTE, K_BACK, BT_HOLD, "BACK"},   {M_KISTE, K_KEEP, BT_HOLD, "KEEP"},
			                         {M_KISTE, K_PPREV, BT_HOLD, "PART ◀"}, {M_KISTE, K_PNEXT, BT_HOLD, "PART ▶"},
			                         {M_KISTE, 7 * 8 + 3, BT_GRID, "PART|LOOP"}, {M_KISTE, 7, BT_GRID, "SPLIT"}};
			return B[b];
		}
		case PG_BEBEN: return {M_BEBEN, (int16_t) b, BT_LAYER, BEBEN_LAY[b]};
		case PG_FUNKE:
			if (b < 4)
				return {M_FUNKE, (int16_t) b, BT_LAYER, FUNKE_LAY[b]};
			break;
		case PG_SCHMELZ:
			if (b < 3)
				return {M_SCHMELZ, (int16_t) b, BT_LAYER, SCHMELZ_LAY[b]};
			break;
		case PG_HIRN: {
			static const Btn B[8] = {{M_HIRN, H_SUGG, BT_HOLD, "SUGGEST"}, {M_HIRN, H_UNDO, BT_HOLD, "UNDO"},
			                         {M_HIRN, H_LIKE, BT_HOLD, "LIKE"},    {M_HIRN, H_SKIP, BT_HOLD, "SKIP"},
			                         {-1, -1, BT_NONE, nullptr}, {-1, -1, BT_NONE, nullptr}, {-1, -1, BT_NONE, nullptr},
			                         {M_HIRN, H_FORGET, BT_HOLD, "FORGET"}};
			return B[b];
		}
	}
	return {-1, -1, BT_NONE, nullptr};
}

// ---------------------------------------------------------------- the Push palette: Novation's indexes (MAP-X's colours)
/** An approximation of the Launchpad palette, so MAP-X's colour indexes look the same on the Push. */
static void novationRgb(int i, uint8_t& r, uint8_t& g, uint8_t& b) {
	static const float HUE[15] = {0, 25, 55, 80, 120, 135, 155, 170, 190, 205, 225, 260, 290, 320, 15};
	if (i == 0) {
		r = g = b = 0;
		return;
	}
	if (i < 4) {
		uint8_t v = i == 1 ? 40 : i == 2 ? 110 : 255;
		r = g = b = v;
		return;
	}
	if (i == 96 || i == 125) { // gold
		float k = i == 96 ? 1.f : 0.35f;
		r = (uint8_t) (255 * k), g = (uint8_t) (170 * k), b = 0;
		return;
	}
	float h, s = 1.f, v = 1.f;
	if (i < 64) {
		int grp = (i - 4) / 4, k = (i - 4) % 4;
		h = HUE[std::min(grp, 14)];
		if (k == 0) s = 0.45f;
		else if (k == 2) v = 0.45f;
		else if (k == 3) v = 0.2f;
	} else {
		h = std::fmod((i - 64) * 23.f, 360.f);
		v = 0.8f;
	}
	float c = v * s, x = c * (1 - std::fabs(std::fmod(h / 60.f, 2.f) - 1)), m = v - c, rr, gg, bb;
	if (h < 60) rr = c, gg = x, bb = 0;
	else if (h < 120) rr = x, gg = c, bb = 0;
	else if (h < 180) rr = 0, gg = c, bb = x;
	else if (h < 240) rr = 0, gg = x, bb = c;
	else if (h < 300) rr = x, gg = 0, bb = c;
	else rr = c, gg = 0, bb = x;
	r = (uint8_t) ((rr + m) * 255), g = (uint8_t) ((gg + m) * 255), b = (uint8_t) ((bb + m) * 255);
}

// ---------------------------------------------------------------- the display through USB
static const int DW = 960, DH = 160;
struct Usb {
	std::mutex m;
	std::condition_variable cv;
	std::vector<uint8_t> frame; // the next frame, ready to send (160 lines of 2048 bytes, masked)
	bool fresh = false, quit = false;
	std::atomic<int> state{0}; // 0 not tried, 1 looking, 2 sending, -1 no USB in this build
	std::thread th;
#ifdef ARCH_WIN
	// The Push 2's display interface (VID 2982, PID 1967, interface 0) through WinUSB: its device node's
	// DeviceInterfaceGUIDs, then the interface's path (as libusb does it).
	HANDLE file = INVALID_HANDLE_VALUE;
	WINUSB_INTERFACE_HANDLE wu = nullptr;
	void close() {
		if (wu)
			WinUsb_Free(wu), wu = nullptr;
		if (file != INVALID_HANDLE_VALUE)
			CloseHandle(file), file = INVALID_HANDLE_VALUE;
	}
	bool open() {
		HDEVINFO all = SetupDiGetClassDevsA(nullptr, "USB", nullptr, DIGCF_ALLCLASSES | DIGCF_PRESENT);
		if (all == INVALID_HANDLE_VALUE)
			return false;
		std::vector<GUID> guids;
		SP_DEVINFO_DATA di;
		di.cbSize = sizeof(di);
		for (DWORD i = 0; SetupDiEnumDeviceInfo(all, i, &di); i++) {
			char hw[1024] = {};
			if (!SetupDiGetDeviceRegistryPropertyA(all, &di, SPDRP_HARDWAREID, nullptr, (PBYTE) hw, sizeof(hw) - 2, nullptr))
				continue;
			std::string h = string::uppercase(hw);
			if (h.find("VID_2982&PID_1967") == std::string::npos)
				continue;
			if (h.find("&MI_") != std::string::npos && h.find("&MI_00") == std::string::npos)
				continue;
			HKEY key = SetupDiOpenDevRegKey(all, &di, DICS_FLAG_GLOBAL, 0, DIREG_DEV, KEY_READ);
			if (key == INVALID_HANDLE_VALUE)
				continue;
			char buf[1024] = {};
			DWORD len = sizeof(buf) - 2, type = 0;
			if (RegQueryValueExA(key, "DeviceInterfaceGUIDs", nullptr, &type, (LPBYTE) buf, &len) != ERROR_SUCCESS) {
				len = sizeof(buf) - 2;
				RegQueryValueExA(key, "DeviceInterfaceGUID", nullptr, &type, (LPBYTE) buf, &len);
			}
			RegCloseKey(key);
			for (char* p = buf; *p; p += std::strlen(p) + 1) {
				GUID g;
				unsigned long a;
				unsigned int b, c, d[8];
				if (std::sscanf(p, "{%8lx-%4x-%4x-%2x%2x-%2x%2x%2x%2x%2x%2x}", &a, &b, &c, &d[0], &d[1], &d[2], &d[3], &d[4],
				                &d[5], &d[6], &d[7]) == 11) {
					g.Data1 = a, g.Data2 = (unsigned short) b, g.Data3 = (unsigned short) c;
					for (int k = 0; k < 8; k++)
						g.Data4[k] = (unsigned char) d[k];
					guids.push_back(g);
				}
				if (type != REG_MULTI_SZ)
					break;
			}
		}
		SetupDiDestroyDeviceInfoList(all);
		for (const GUID& g : guids) {
			HDEVINFO set = SetupDiGetClassDevsA(&g, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
			if (set == INVALID_HANDLE_VALUE)
				continue;
			SP_DEVICE_INTERFACE_DATA ifd;
			ifd.cbSize = sizeof(ifd);
			for (DWORD i = 0; SetupDiEnumDeviceInterfaces(set, nullptr, &g, i, &ifd); i++) {
				DWORD need = 0;
				SetupDiGetDeviceInterfaceDetailA(set, &ifd, nullptr, 0, &need, nullptr);
				std::vector<char> mem(need + 8);
				SP_DEVICE_INTERFACE_DETAIL_DATA_A* det = (SP_DEVICE_INTERFACE_DETAIL_DATA_A*) mem.data();
				det->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_A);
				if (!SetupDiGetDeviceInterfaceDetailA(set, &ifd, det, need, nullptr, nullptr))
					continue;
				std::string path = string::lowercase(det->DevicePath);
				if (path.find("vid_2982&pid_1967") == std::string::npos)
					continue;
				file = CreateFileA(det->DevicePath, GENERIC_WRITE | GENERIC_READ, FILE_SHARE_WRITE | FILE_SHARE_READ, nullptr,
				                   OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OVERLAPPED, nullptr);
				if (file == INVALID_HANDLE_VALUE)
					continue;
				if (WinUsb_Initialize(file, &wu)) {
					ULONG to = 1000;
					WinUsb_SetPipePolicy(wu, 0x01, PIPE_TRANSFER_TIMEOUT, sizeof(to), &to);
					SetupDiDestroyDeviceInfoList(set);
					return true;
				}
				close();
			}
			SetupDiDestroyDeviceInfoList(set);
		}
		return false;
	}
	bool write(const uint8_t* b, size_t n) {
		ULONG done = 0;
		return WinUsb_WritePipe(wu, 0x01, (PUCHAR) b, (ULONG) n, &done, nullptr) && done == n;
	}
	void run() {
		std::vector<uint8_t> buf;
		double lastTry = -10.0;
		while (true) {
			{
				std::unique_lock<std::mutex> lk(m);
				cv.wait_for(lk, std::chrono::milliseconds(40), [&]() { return fresh || quit; });
				if (quit)
					break;
				if (fresh)
					buf.swap(frame), fresh = false;
			}
			if (!wu) {
				double now = system::getTime();
				if (now - lastTry < 2.0)
					continue;
				lastTry = now;
				state = 1;
				if (!open())
					continue;
				state = 2;
			}
			if (buf.empty())
				continue;
			static const uint8_t head[16] = {0xFF, 0xCC, 0xAA, 0x88};
			if (!write(head, 16) || !write(buf.data(), buf.size())) {
				close();
				state = 1;
			}
		}
		close();
	}
	void start() { th = std::thread([this]() { run(); }); }
#else
	void start() { state = -1; }
#endif
	void stop() {
		{
			std::lock_guard<std::mutex> lk(m);
			quit = true;
		}
		cv.notify_all();
		if (th.joinable())
			th.join();
	}
	/** The UI thread: a frame of RGBA (960 x 160, bottom line first as glReadPixels gives it). */
	void put(const std::vector<uint8_t>& rgba) {
		if (state.load() < 0)
			return;
		std::vector<uint8_t> f(DH * 2048, 0);
		static const uint8_t X[4] = {0xE7, 0xF3, 0xE7, 0xFF};
		for (int y = 0; y < DH; y++) {
			const uint8_t* src = &rgba[(size_t) (DH - 1 - y) * DW * 4];
			uint8_t* dst = &f[(size_t) y * 2048];
			for (int x = 0; x < DW; x++) {
				uint16_t p = (uint16_t) (((src[x * 4 + 2] >> 3) << 11) | ((src[x * 4 + 1] >> 2) << 5) | (src[x * 4 + 0] >> 3));
				dst[x * 2] = p & 0xff, dst[x * 2 + 1] = p >> 8;
			}
			for (int i = 0; i < 2048; i++)
				dst[i] ^= X[i & 3];
		}
		{
			std::lock_guard<std::mutex> lk(m);
			frame.swap(f);
			fresh = true;
		}
		cv.notify_all();
	}
};

// ---------------------------------------------------------------- the module
struct MapPush : Module {
	enum ParamId { BRIGHT_PARAM, LED_PARAM, PARAMS_LEN }; // LED_PARAM: 2.41.0
	enum InputId { INPUTS_LEN };
	enum OutputId { OUTPUTS_LEN };
	enum LightId { LIGHTS_LEN };

	midi::InputQueue in;
	midi::Output out;
	std::string pickIn, pickOut; // chosen by hand (right-click); empty: found by name
	// audio -> UI: the Push's messages that are not pads (status | d1 << 8 | d2 << 16)
	static const int QN = 512;
	std::atomic<uint32_t> q[QN];
	std::atomic<uint32_t> qw{0};
	uint32_t qr = 0;
	// the state (UI thread; padMode / chop read by the audio thread)
	std::atomic<int> page{PG_MIX};
	std::atomic<int> padMode{-1}; // -1: the pads are GENRA CHOP's chops; 0..5: a Mini page through MAP-X (5: START)
	int miniPage = 1;             // the Mini page last chosen (SPUREN)
	Layers lay;                   // the layers (SCHLAG / SPLITTER per track, the others per page)
	std::atomic<int> padModPg{PG_SCHLAG}; // PM_MOD: whose pads
	std::atomic<GenraChop*> chop{nullptr};
	std::atomic<uint32_t> chopEpoch{0};
	std::atomic<int> padHit{-1}; // the chop pad last hit here (its light)

	MapPush() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		configParam(BRIGHT_PARAM, 0.f, 1.f, 0.7f, "Brightness of the Push's display", " %", 0.f, 100.f);
		configParam(LED_PARAM, 0.f, 1.f, 1.f, "Brightness of the Push's pads and buttons", " %", 0.f, 100.f);
		for (auto& x : q)
			x.store(0);
		in.setChannel(-1);
	}

	void process(const ProcessArgs& args) override {
		midi::Message msg;
		while (in.tryPop(&msg, args.frame)) {
			if (msg.bytes.size() == 2 && msg.bytes[0] >> 4 == 0xd)
				msg.bytes.push_back(0); // channel pressure
			if (msg.bytes.size() < 3)
				continue;
			uint8_t st = msg.bytes[0], d1 = msg.bytes[1] & 0x7f, d2 = msg.bytes[2] & 0x7f;
			int hi = st >> 4;
			// the pads: here (timing), the rest on the UI thread
			if ((hi == 0x9 || hi == 0x8) && d1 >= PAD0 && d1 < PAD0 + 64) {
				int n = d1 - PAD0, r = n / 8, c = n % 8;
				int vel = hi == 0x8 ? 0 : d2;
				int pm = padMode.load();
				// 2.41.0 (Bastian: MAP-PUSH alone, without MAP-X): BREAK and KISTE straight to the module, SPUREN, SONG,
				// START and the module pages through the UI thread here; only STEPS still goes to MAP-X
				if (pm == PM_MOD || pm == PM_SPUREN || pm == PM_SONG || pm == PM_START) {
					uint32_t w = qw.load(std::memory_order_relaxed);
					q[w % QN].store((uint32_t) (vel ? 0x90 : 0x80) | ((uint32_t) d1 << 8) | ((uint32_t) vel << 16), std::memory_order_relaxed);
					qw.store(w + 1, std::memory_order_release);
				} else if (pm == PM_BREAK) {
					if (breakgrid::Host* bh = breakgrid::Registry::get().first())
						bh->push(n, vel);
				} else if (pm == PM_KISTE) {
					if (kistegrid::Host* kh = kistegrid::Registry::get().first())
						kh->push(n, vel ? std::max(1, vel) : 0);
				} else if (pm == PM_STEPS)
					pushbus::bus().push(vel ? 0x90 : 0x80, (uint8_t) (11 + 10 * r + c), (uint8_t) vel);
				else if (vel) {
					GenraChop* g = chop.load();
					if (g && ChopRegistry::get().epoch.load() == chopEpoch.load()) {
						int bank = (r < 4 ? 0 : 2) + (c < 4 ? 0 : 1);
						int pad = bank * 16 + (r % 4) * 4 + c % 4;
						g->queuePad(pad, vel / 127.f);
						padHit = pad;
					}
				}
				continue;
			}
			if (hi == 0xa && d1 >= PAD0 && d1 < PAD0 + 64 && padMode.load() == PM_BREAK) { // 2.43.0: LOW PASS, HIGH PASS, TUNE
				if (breakgrid::Host* bh = breakgrid::Registry::get().first())
					bh->touch(d1 - PAD0, d2);
				continue;
			}
			if (hi == 0xd && padMode.load() == PM_BREAK) { // channel pressure: the gesture pads held
				if (breakgrid::Host* bh = breakgrid::Registry::get().first())
					for (int c = 24; c < 32; c++)
						bh->touch(c, d1);
				continue;
			}
			if (hi == 0xa || hi == 0xd || hi == 0x9 || hi == 0x8)
				continue; // pressure; the encoders' touch notes (0-12) are no pads (2.41.0: they played SCHLAG)
			uint32_t w = qw.load(std::memory_order_relaxed);
			q[w % QN].store((uint32_t) st | ((uint32_t) d1 << 8) | ((uint32_t) d2 << 16), std::memory_order_relaxed);
			qw.store(w + 1, std::memory_order_release);
		}
	}

	json_t* dataToJson() override {
		json_t* r = json_object();
		json_object_set_new(r, "page", json_integer(page.load()));
		json_object_set_new(r, "padMode", json_integer(padMode.load()));
		json_object_set_new(r, "miniPage", json_integer(miniPage));
		json_t* L = json_array();
		for (int i = 0; i < 8; i++)
			json_array_append_new(L, json_integer(lay.drum[i]));
		for (int i = 0; i < 8; i++)
			json_array_append_new(L, json_integer(lay.voice[i]));
		for (int i = 0; i < NUM_PAGES; i++)
			json_array_append_new(L, json_integer(lay.page[i]));
		json_object_set_new(r, "layers", L);
		json_object_set_new(r, "padModPg", json_integer(padModPg.load()));
		json_object_set_new(r, "in", json_string(pickIn.c_str()));
		json_object_set_new(r, "out", json_string(pickOut.c_str()));
		return r;
	}
	void dataFromJson(json_t* r) override {
		if (json_t* j = json_object_get(r, "page"))
			page = clamp((int) json_integer_value(j), 0, NUM_PAGES - 1);
		if (json_t* j = json_object_get(r, "padMode"))
			padMode = clamp((int) json_integer_value(j), -1, (int) PM_MOD);
		if (json_t* j = json_object_get(r, "miniPage"))
			miniPage = clamp((int) json_integer_value(j), 0, (int) PM_START);
		if (json_t* L = json_object_get(r, "layers"))
			for (int i = 0; i < 16 + NUM_PAGES && i < (int) json_array_size(L); i++) {
				int v = (int) json_integer_value(json_array_get(L, i));
				if (i < 8)
					lay.drum[i] = (int8_t) clamp(v, 0, SCHLAG_LAYERS - 1);
				else if (i < 16)
					lay.voice[i - 8] = (int8_t) clamp(v, 0, SPLIT_LAYERS - 1);
				else
					lay.page[i - 16] = (int8_t) clamp(v, 0, 7);
			}
		if (json_t* j = json_object_get(r, "padModPg"))
			padModPg = clamp((int) json_integer_value(j), 0, NUM_PAGES - 1);
		if (padMode.load() > PM_START && padMode.load() != PM_MOD)
			padMode = -1;
		if (json_t* j = json_object_get(r, "in"))
			pickIn = json_string_value(j) ? json_string_value(j) : "";
		if (json_t* j = json_object_get(r, "out"))
			pickOut = json_string_value(j) ? json_string_value(j) : "";
	}
};

/** The Push's User port: "MIDIIN2 (Ableton Push 2)" on Windows, "Ableton Push 2 User Port" on the Mac. */
static int scorePort(const std::string& n) {
	std::string s = string::lowercase(n);
	if (s.find("push 2") == std::string::npos && s.find("push2") == std::string::npos)
		return -1;
	if (s.find("user") != std::string::npos || s.find("midiin2") != std::string::npos || s.find("midiout2") != std::string::npos)
		return 2;
	return 0;
}

// ---------------------------------------------------------------- the display: drawn with NanoVG, read back
struct Screen {
	NVGLUframebuffer* fb = nullptr;
	std::vector<uint8_t> rgba;
	int thumbImg[8] = {-1, -1, -1, -1, -1, -1, -1, -1};
	std::vector<uint8_t> thumb;
	~Screen() { free(); }
	void free() {
		if (fb)
			nvgluDeleteFramebuffer(fb);
		fb = nullptr;
		if (APP && APP->window && APP->window->fbVg)
			for (int& i : thumbImg)
				if (i >= 0)
					nvgDeleteImage(APP->window->fbVg, i), i = -1;
	}
};

static void fill(NVGcontext* vg, float x, float y, float w, float h, NVGcolor c, float r = 0.f) {
	nvgBeginPath(vg);
	if (r > 0.f)
		nvgRoundedRect(vg, x, y, w, h, r);
	else
		nvgRect(vg, x, y, w, h);
	(nvgFillColor)(vg, c);
	nvgFill(vg);
}
static void txt(NVGcontext* vg, float x, float y, const std::string& s, float size, NVGcolor c, int align = NVG_ALIGN_CENTER,
                float sp = 0.6f) {
	auto f = gui::boldFont();
	if (!f || f->handle < 0 || s.empty())
		return;
	nvgFontFaceId(vg, f->handle);
	nvgFontSize(vg, size);
	nvgTextLetterSpacing(vg, sp);
	nvgTextAlign(vg, align | NVG_ALIGN_BASELINE);
	(nvgFillColor)(vg, c);
	nvgText(vg, x, y, s.c_str(), nullptr);
}
static std::string fit(std::string s, size_t n) { return s.size() > n ? s.substr(0, n) : s; }
// 17 Dec 2026 (sketch Project-2501 entwuerfe/push2/push2_display_rahmen_ring_alle.png): the display's frames and rings
static void frame(NVGcontext* vg, float x, float y, float w, float h, NVGcolor c, float r = 6.f, float sw = 1.5f) {
	nvgBeginPath(vg);
	nvgRoundedRect(vg, x, y, w, h, r);
	(nvgStrokeColor)(vg, c);
	nvgStrokeWidth(vg, sw);
	nvgStroke(vg);
}
static void ring(NVGcontext* vg, float cx, float cy, float r, float v, NVGcolor c, NVGcolor back, float sw) {
	const float a0 = 0.75f * (float) M_PI, span = 1.5f * (float) M_PI;
	nvgLineCap(vg, NVG_ROUND);
	nvgBeginPath(vg);
	nvgArc(vg, cx, cy, r, a0, a0 + span, NVG_CW);
	(nvgStrokeColor)(vg, back);
	nvgStrokeWidth(vg, sw);
	nvgStroke(vg);
	nvgBeginPath(vg);
	nvgArc(vg, cx, cy, r, a0, a0 + span * std::max(0.005f, clamp(v, 0.f, 1.f)), NVG_CW);
	(nvgStrokeColor)(vg, c);
	nvgStroke(vg);
	nvgLineCap(vg, NVG_BUTT);
}
static float textW(NVGcontext* vg, const std::string& s, float size, float sp = 0.6f) {
	auto f = gui::boldFont();
	if (!f || f->handle < 0 || s.empty())
		return 0.f;
	nvgFontFaceId(vg, f->handle);
	nvgFontSize(vg, size);
	nvgTextLetterSpacing(vg, sp);
	float b[4];
	return nvgTextBounds(vg, 0, 0, s.c_str(), nullptr, b);
}

struct MapPushWidget : ModuleWidget {
	MapPush* mp = nullptr;
	Usb usb;
	Screen scr;
	double lastFrame = 0, lastFind = -10, lastPort = -10, lastPal = -10, lastPadSync = -10;
	int64_t modId[NUM_MODS];
	int acc[128] = {};        // the encoders' ticks not used yet (the raster of stepped values)
	int presetWant = -1;      // MASTER on BEBEN / FUNKE / SCHMELZ: the preset chosen, loaded when it rests
	double presetAt = 0;
	uint8_t ledSent[2][128];
	uint32_t seenLed = 0;
	bool userSent = false;
	std::string portIn, portOut;
	// buttons held (to release after at least 30 ms), per Push CC
	struct Held {
		int64_t mod;
		int param;
		double at;
		bool up;
		float off; // the value on release (2.41.0: a Mini pad's HOLD can have other values than 0 / 1)
	};
	std::vector<std::pair<int, Held>> held;
	int previewImg = -1;
	bool shift = false; // SHIFT held
	int touchEnc = -1;    // the encoder last turned (its frame lights for a moment)
	double touchAt = -10;
	std::vector<uint8_t> preview;

	MapPushWidget(MapPush* module) {
		setModule(module);
		mp = module;
		setPanel(createPanel(asset::plugin(pluginInstance, "res/MapPush.svg")));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		// 2.41.0: two knobs, the display's and the pads' brightness (the Push's own, by SysEx)
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(18.f, 108.f)), module, MapPush::BRIGHT_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(42.96f, 108.f)), module, MapPush::LED_PARAM));
		std::memset(ledSent, 0xff, sizeof(ledSent));
		for (auto& m : modId)
			m = -1;
		if (module)
			usb.start();
	}
	~MapPushWidget() {
		usb.stop();
		if (mp)
			pushOff();
	}

	// ---- the targets
	Module* mod(int m) {
		if (m < 0 || m >= NUM_MODS || modId[m] < 0)
			return nullptr;
		return APP->engine->getModule(modId[m]);
	}
	void findModules() {
		for (int m = 0; m < NUM_MODS; m++) {
			if (modId[m] >= 0 && APP->engine->getModule(modId[m]))
				continue;
			modId[m] = -1;
			for (int64_t id : APP->engine->getModuleIds()) {
				Module* x = APP->engine->getModule(id);
				bool ours = m == M_HIRN ? (x && x->model && x->model->plugin && x->model->plugin->slug == "GenraHirn")
				                        : (x && x->model && x->model->plugin == pluginInstance);
				if (ours && x->model->slug == MOD_SLUG[m]) {
					modId[m] = id;
					break;
				}
			}
		}
		GenraChop* g = dynamic_cast<GenraChop*>(mod(M_CHOP));
		mp->chopEpoch = ChopRegistry::get().epoch.load();
		mp->chop = g;
	}
	/** GENRA CHOP's field (a list) for a parameter: its widget on the panel. */
	HHField* fieldOf(int64_t id, int param) {
		if (!APP->scene || !APP->scene->rack)
			return nullptr;
		app::ModuleWidget* w = APP->scene->rack->getModule(id);
		if (!w)
			return nullptr;
		for (widget::Widget* c : w->children)
			if (HHField* f = dynamic_cast<HHField*>(c))
				if (f->paramId == param && f->count)
					return f;
		return nullptr;
	}

	// ---- MIDI out
	void send(uint8_t a, uint8_t b, uint8_t c) {
		midi::Message m;
		m.setSize(3);
		m.bytes[0] = a, m.bytes[1] = b, m.bytes[2] = c;
		mp->out.sendMessage(m);
	}
	void sysex(std::initializer_list<uint8_t> body) {
		midi::Message m;
		m.bytes.assign(SYSEX_HEAD, SYSEX_HEAD + 6);
		for (uint8_t x : body)
			m.bytes.push_back(x);
		m.bytes.push_back(0xF7);
		mp->out.sendMessage(m);
	}
	void led(int kind, int n, uint8_t v) { // kind 0 note (pads), 1 CC (buttons)
		if (n < 0 || n > 127 || ledSent[kind][n] == v)
			return;
		ledSent[kind][n] = v;
		send(kind ? 0xB0 : 0x90, (uint8_t) n, v);
	}
	void setPalette() {
		for (int i = 0; i < 128; i++) {
			uint8_t r, g, b;
			novationRgb(i, r, g, b);
			uint8_t w = (uint8_t) std::max(r, std::max(g, b));
			sysex({0x03, (uint8_t) i, (uint8_t) (r & 0x7f), (uint8_t) (r >> 7), (uint8_t) (g & 0x7f), (uint8_t) (g >> 7),
			       (uint8_t) (b & 0x7f), (uint8_t) (b >> 7), (uint8_t) (w & 0x7f), (uint8_t) (w >> 7)});
		}
		sysex({0x05});
	}
	void pushOff() {
		if (mp->out.getDeviceId() < 0)
			return;
		for (int k = 0; k < 2; k++)
			for (int n = 0; n < 128; n++)
				if (ledSent[k][n] != 0xff && ledSent[k][n] != 0)
					send(k ? 0xB0 : 0x90, (uint8_t) n, 0);
	}
	void ports() {
		auto pick = [&](midi::Port& port, const std::string& want, std::string& name) {
			int best = -1, bs = -1;
			for (int id : port.getDeviceIds()) {
				std::string n = port.getDeviceName(id);
				int s = !want.empty() ? (n == want ? 9 : -1) : scorePort(n);
				if (s > bs)
					bs = s, best = id;
			}
			if (bs >= 0 && best != port.getDeviceId()) {
				port.setDeviceId(best);
				name = port.getDeviceName(best);
				return true;
			}
			if (bs < 0 && port.getDeviceId() >= 0 && want.empty() && scorePort(port.getDeviceName(port.getDeviceId())) < 0)
				port.setDeviceId(-1);
			return false;
		};
		bool a = pick(mp->in, mp->pickIn, portIn);
		bool b = pick(mp->out, mp->pickOut, portOut);
		if (a || b) {
			userSent = false;
			std::memset(ledSent, 0xff, sizeof(ledSent));
		}
		if (mp->out.getDeviceId() >= 0 && !userSent) {
			userSent = true;
			sysex({0x0A, 0x01}); // MIDI mode: User
			sysex({0x1E, 0x01}); // 2.43.0 the pads' pressure each on its own (BREAK: LOW PASS, HIGH PASS, TUNE)
			sentDisp = sentLed = -1;
			setPalette();
			lastPal = system::getTime();
		}
	}

	// ---- the Push's controls (UI thread)
	void press(int cc, int64_t id, int param, float on = 1.f, float off = 0.f) {
		Module* m = id >= 0 ? APP->engine->getModule(id) : nullptr;
		if (!m || param < 0 || param >= (int) m->params.size())
			return;
		m->params[param].setValue(on);
		held.push_back({cc, {id, param, system::getTime(), false, off}});
	}
	void release(int cc) {
		for (auto& h : held)
			if (h.first == cc)
				h.second.up = true;
	}
	void releaseStep() {
		double now = system::getTime();
		for (size_t i = 0; i < held.size();) {
			Held& h = held[i].second;
			if (h.up && now - h.at > 0.03) {
				if (Module* m = APP->engine->getModule(h.mod))
					if (h.param < (int) m->params.size())
						m->params[h.param].setValue(h.off);
				held.erase(held.begin() + i);
			} else
				i++;
		}
	}
	/** An encoder turned by d ticks (key: its CC, for the raster). 17 Dec 2026 (Bastian: far too fast): a stepped value
	 *  (a field, a switch) moves one step every 8 ticks (SHIFT: 16); a knob goes its whole way in about 2 turns (400
	 *  ticks; SHIFT: 10 times finer). */
	void turn(const Enc& e, int d, int key) {
		Module* m = mod(e.mod);
		if (!m || e.param < 0 || e.param >= (int) m->params.size() || !d)
			return;
		auto steps = [&]() {
			int r = shift ? 16 : 8;
			int& a = acc[key & 127];
			if ((a > 0 && d < 0) || (a < 0 && d > 0))
				a = 0;
			a += d;
			int n = a / r;
			a -= n * r;
			return n;
		};
		if (e.kind == T_FIELD) {
			HHField* f = fieldOf(modId[e.mod], e.param);
			if (!f)
				return;
			int n = f->count();
			int st = steps();
			if (n < 2 || !st)
				return;
			int cur = f->want >= 0 ? f->want : (f->current ? f->current() : 0);
			int to = clamp(cur + st, 0, n - 1);
			m->params[e.param].setValue((float) to / (n - 1));
			return;
		}
		engine::ParamQuantity* pq = m->paramQuantities[e.param];
		if (!pq)
			return;
		float lo = pq->getMinValue(), hi = pq->getMaxValue();
		float v = pq->getValue();
		if (pq->snapEnabled) {
			int st = steps();
			if (!st)
				return;
			v = std::round(v) + st;
		} else
			v += d * (hi - lo) / (shift ? 4000.f : 400.f);
		pq->setValue(clamp(v, lo, hi));
	}
	/** A switch param one step on (wrapping), or set to a value. */
	void stepParam(int md, int param, int dir) {
		Module* m = mod(md);
		if (!m || param < 0 || param >= (int) m->params.size() || !m->paramQuantities[param])
			return;
		engine::ParamQuantity* pq = m->paramQuantities[param];
		int lo = (int) pq->getMinValue(), hi = (int) pq->getMaxValue();
		int v = (int) std::round(pq->getValue()) + dir;
		if (v > hi)
			v = lo;
		if (v < lo)
			v = hi;
		pq->setValue((float) v);
	}
	void setParam(int md, int param, float v) {
		Module* m = mod(md);
		if (m && param >= 0 && param < (int) m->params.size())
			m->params[param].setValue(v);
	}
	float getParam(int md, int param) {
		Module* m = mod(md);
		return m && param >= 0 && param < (int) m->params.size() ? m->params[param].getValue() : 0.f;
	}
	void toggleParam(int md, int param) { setParam(md, param, getParam(md, param) > 0.5f ? 0.f : 1.f); }
	/** 2.41.0: a pad of the Minis' pages SPUREN, SONG, START, played here as MAP-X would (its map: core/MiniPages.hpp). */
	void miniPad(int pm, int n, int vel) {
		int key = -3000 - n;
		if (!vel) {
			release(key);
			return;
		}
		minipages::Fn f;
		if (!minipages::chopPad(pm, n, f))
			return;
		int md = f.target == minipages::T_FX ? M_FX : f.target == minipages::T_SCHLAG ? M_SCHLAG : M_CHOP;
		Module* m = mod(md);
		if (!m || f.param < 0 || f.param >= (int) m->paramQuantities.size() || !m->paramQuantities[f.param])
			return;
		engine::ParamQuantity* pq = m->paramQuantities[f.param];
		float lo = pq->getMinValue(), hi = pq->getMaxValue();
		switch (f.mode) {
			case minipages::M_TOGGLE: pq->setValue(pq->getValue() > (lo + hi) / 2 ? lo : hi); break;
			case minipages::M_STEP:
				if (pq->snapEnabled) {
					int cnt = (int) std::round(hi - lo) + 1;
					int v = (int) std::round(pq->getValue() - lo);
					v = ((v + f.dir) % cnt + cnt) % cnt;
					pq->setValue(lo + v);
				} else {
					float x = pq->getValue() + f.dir * (hi - lo) * 0.1f;
					if (x > hi + 1e-4f) x = lo;
					if (x < lo - 1e-4f) x = hi;
					pq->setValue(clamp(x, lo, hi));
				}
				break;
			case minipages::M_ONCE:
				press(key, modId[md], f.param, hi, lo);
				release(key);
				break;
			default: // HOLD (and DIRECT on a pad): on while held, at least 30 ms
				press(key, modId[md], f.param, hi, lo);
				break;
		}
	}
	/** 2.41.0: the Push's own brightness (SysEx), display 0..255 and the LEDs 0..127, sent when a knob moved. */
	int sentDisp = -1, sentLed = -1;
	void brightness() {
		if (mp->out.getDeviceId() < 0) {
			sentDisp = sentLed = -1;
			return;
		}
		int d = (int) std::round(mp->params[MapPush::BRIGHT_PARAM].getValue() * 255.f);
		int l = (int) std::round(mp->params[MapPush::LED_PARAM].getValue() * 127.f);
		if (d != sentDisp) {
			sentDisp = d;
			sysex({0x08, (uint8_t) (d & 0x7f), (uint8_t) (d >> 7)});
		}
		if (l != sentLed) {
			sentLed = l;
			sysex({0x06, (uint8_t) l});
		}
	}
	/** The module of the page with presets (BEBEN, FUNKE, SCHMELZ), as a preset host. */
	follow::Host* presetHost(int pg) {
		int md = pg == PG_BEBEN ? M_BEBEN : pg == PG_FUNKE ? M_FUNKE : pg == PG_SCHMELZ ? M_SCHMELZ : -1;
		Module* m = md >= 0 ? mod(md) : nullptr;
		return m ? follow::host(m) : nullptr;
	}
	void onCc(int cc, int v) {
		int pg = mp->page.load();
		bool on = v > 0;
		// encoders (relative: 1..63 right, 127..64 left)
		int d = v < 64 ? v : v - 128;
		if (cc >= CC_ENC && cc < CC_ENC + 8) {
			touchEnc = cc - CC_ENC, touchAt = system::getTime();
			turn(encOf(pg, cc - CC_ENC, mp->lay), d, cc);
			return;
		}
		if (cc == CC_TEMPO) {
			turn({M_CHOP, C_BPM, T_KNOB, nullptr}, d, cc);
			return;
		}
		if (cc == CC_SWING) {
			turn({M_CHOP, C_SWING, T_KNOB, nullptr}, d, cc);
			return;
		}
		if (cc == CC_MASTER) { // BEBEN, FUNKE, SCHMELZ: the preset (loads when the encoder rests, 0.3 s)
			follow::Host* h = presetHost(pg);
			int n = h ? h->hostPresetCount() : 0;
			if (n <= 0)
				return;
			int& a = acc[CC_MASTER];
			if ((a > 0 && d < 0) || (a < 0 && d > 0))
				a = 0;
			a += d;
			int st = a / 6;
			a -= st * 6;
			if (!st)
				return;
			int cur = presetWant >= 0 ? presetWant : std::max(0, h->hostPresetCurrent());
			presetWant = clamp(cur + st, 0, n - 1);
			presetAt = system::getTime();
			return;
		}
		if (cc == CC_SHIFT) {
			shift = on;
			return;
		}
		bool modPads = mp->padMode.load() == PM_MOD;
		if (!on) {
			if (cc >= CC_LOWER && cc < CC_LOWER + 8 && mp->padMode.load() == PM_STEPS)
				pushbus::bus().push(0xB0, (uint8_t) (91 + cc - CC_LOWER), 0);
			release(cc);
			return;
		}
		// fixed
		switch (cc) {
			case CC_PLAY: press(cc, modId[M_CHOP], C_BTN + CB_PLAY); return;
			// 2.41.0 (Bastian): STOP on the key Record (beside Play), REC (the chop pads recorded) on Stop Clip
			case CC_REC: press(cc, modId[M_CHOP], C_BTN + CB_STOP); return;
			case CC_STOP: press(cc, modId[M_CHOP], C_BTN + CB_REC); return;
			case CC_UNDO: press(cc, modId[M_CHOP], C_BTN + CB_UNDO); return;
			case CC_NEW: press(cc, modId[M_CHOP], C_BTN + CB_NEWALL); return;
			case CC_PAGEL: setPage((pg + NUM_PAGES - 1) % NUM_PAGES); return;
			case CC_PAGER: setPage((pg + 1) % NUM_PAGES); return;
		}
		// above the display: the page's buttons (SHIFT: pages 1-8)
		if (cc >= CC_UPPER && cc < CC_UPPER + 8) {
			int b = cc - CC_UPPER;
			if (shift && pg == PG_KISTE && (b == 4 || b == 5)) { // 2.41.0: SHIFT + PART ◀ ▶ = KISTE's 1|1 ◀ ▶
				press(cc, modId[M_KISTE], b == 4 ? K_ONEPREV : K_ONENEXT);
				return;
			}
			if (shift) {
				setPage(b);
				return;
			}
			Btn x = btnOf(pg, b);
			switch (x.kind) {
				case BT_HOLD: press(cc, modId[x.mod], x.param); break;
				case BT_TOGGLE: toggleParam(x.mod, x.param); break;
				case BT_GRID:
					if (kistegrid::Host* kh = kistegrid::Registry::get().first()) {
						kh->push(x.param, 127);
						kh->push(x.param, 0);
					}
					break;
				case BT_LAYER: mp->lay.page[pg] = (int8_t) x.param; break;
				case BT_CYCLE: cycle(pg, x.param); break;
				case BT_NEWSET:
					if (Module* m = mod(x.mod))
						if (engine::ParamQuantity* pq = m->paramQuantities[x.param])
							pq->setValue(std::floor(random::uniform() * pq->getMaxValue()));
					break;
				default: break;
			}
			return;
		}
		// under the display: the Mini's top row (a Mini page on the pads), or the module page's buttons
		if (cc >= CC_LOWER && cc < CC_LOWER + 8) {
			int k = cc - CC_LOWER;
			if (modPads) {
				int mpg = mp->padModPg.load();
				if (mpg == PG_SCHLAG) {
					if (k == 0)
						press(cc, modId[M_SCHLAG], S_RNDALL);
					else if (k == 1)
						press(cc, modId[M_SCHLAG], S_UNDO);
				} else if (mpg == PG_SPLIT) {
					if (k == 0) {
						if (Module* m = mod(M_SPLIT))
							if (engine::ParamQuantity* pq = m->paramQuantities[P_SET])
								pq->setValue(std::floor(random::uniform() * pq->getMaxValue()));
					} else if (k == 1)
						press(cc, modId[M_SPLIT], P_UNDO);
					else if (k == 2)
						toggleParam(M_SPLIT, P_MODE);
					else if (k == 3)
						press(cc, modId[M_SPLIT], P_SAVE);
				}
			} else if (mp->padMode.load() == PM_STEPS)
				pushbus::bus().push(0xB0, (uint8_t) (91 + k), 127);
			return;
		}
		// the scene column (1/4 top … 1/32t bottom): the pads' page; the display follows (START, SPUREN -> MIX;
		// CHOPS -> CHOP; BREAK, KISTE -> theirs; STEPS, SONG: the page stays). SHIFT: pages 9-16 (Bastian 17 Dec 2026)
		if (cc >= CC_SCENE && cc < CC_SCENE + 8) {
			int k = cc - CC_SCENE;
			if (shift) {
				if (8 + k < NUM_PAGES)
					setPage(8 + k);
				return;
			}
			if (k < 5)
				padTo(k);
			else if (k == 5)
				mp->padMode = -1;
			else if (k == 6)
				padTo(PM_START);
			else { // 1/32t: the module page of the encoder page (if it has one)
				if (hasModPads(pg))
					modPadsOf(pg);
				return;
			}
			int pm = mp->padMode.load();
			if (pm == PM_START || pm == PM_SPUREN)
				mp->page = PG_MIX;
			else if (pm == PM_BREAK)
				mp->page = PG_BREAK;
			else if (pm == PM_KISTE)
				mp->page = PG_KISTE;
			else if (pm < 0)
				mp->page = PG_CHOP;
			return;
		}
	}
	/** SCHLAG / SPLITTER: track t's layer goes on (the button above it, or its pad EBENE). */
	void cycle(int pg, int t) {
		if (t < 0 || t > 7)
			return;
		if (pg == PG_SCHLAG)
			mp->lay.drum[t] = (int8_t) ((mp->lay.drum[t] + 1) % SCHLAG_LAYERS);
		else if (pg == PG_SPLIT)
			mp->lay.voice[t] = (int8_t) ((mp->lay.voice[t] + 1) % SPLIT_LAYERS);
	}
	/** The pads to a Mini page through MAP-X (mode: the steps' mode, 0 DRUMS). */
	void padTo(int k, int mode = -1) {
		mp->miniPage = k;
		mp->padMode = k;
		pushbus::bus().reqPage = k;
		if (mode >= 0)
			pushbus::bus().reqMode = mode;
	}
	void modPadsOf(int pg) {
		mp->padModPg = pg;
		mp->padMode = PM_MOD;
	}
	/** 17 Dec 2026 (Bastian): the pads follow the page (MIX, STIL: START; CHOP: the chops; BREAK, KISTE: theirs;
	 *  SCHLAG, SPLITTER, BEBEN, FUNKE, SCHMELZ: their own pad page; HIRN: they stay). */
	void setPage(int p) {
		mp->page = p;
		acc[CC_MASTER] = 0;
		presetWant = -1;
		switch (p) {
			case PG_MIX:
			case PG_STIL: padTo(PM_START); break;
			case PG_CHOP: mp->padMode = -1; break;
			case PG_BREAK: padTo(PM_BREAK); break;
			case PG_KISTE: padTo(PM_KISTE); break;
			default:
				if (hasModPads(p))
					modPadsOf(p);
				break;
		}
	}

	// ---- the module pad pages (17 Dec 2026, sketches Project-2501 entwuerfe/push2/push2_*_padseite.png): r 0 the
	// bottom row, c the column
	void onPad(int n, int vel) {
		int r = n / 8, c = n % 8, pg = mp->padModPg.load();
		if (!vel)
			return;
		switch (pg) {
			case PG_SCHLAG:
				if (r == 0) {
					if (Module* m = mod(M_SCHLAG))
						pushpeek::schlagHit(m, c, vel / 127.f);
				} else if (r == 1)
					toggleParam(M_SCHLAG, S_MUTE + c);
				else if (r == 2)
					toggleParam(M_SCHLAG, S_SOLO + c);
				else if (r == 3 || r == 4) {
					if (Module* m = mod(M_SCHLAG))
						pushpeek::schlagSample(m, c, r == 3 ? -1 : 1);
				} else if (r == 5) {
					press(-1000 - c, modId[M_SCHLAG], S_BASIC + c);
					release(-1000 - c);
				} else if (r == 7)
					cycle(PG_SCHLAG, c);
				break;
			case PG_SPLIT:
				if (r == 0) {
					if (Module* m = mod(M_SPLIT))
						pushpeek::splitterHit(m, c, vel / 127.f);
				} else if (r == 1)
					toggleParam(M_SPLIT, P_LOCK + c);
				else if (r == 2) {
					if (Module* m = mod(M_SPLIT))
						pushpeek::splitterNew(m, c);
				} else if (r == 3 || r == 4) {
					if (Module* m = mod(M_SPLIT))
						if (engine::ParamQuantity* pq = m->paramQuantities[P_SEED + c])
							pq->setValue(clamp(std::round(pq->getValue()) + (r == 3 ? -1.f : 1.f), pq->getMinValue(), pq->getMaxValue()));
				} else if (r == 7)
					cycle(PG_SPLIT, c);
				break;
			case PG_BEBEN: {
				using namespace beben;
				if (r == 7) { // SUB: the models, OKT - +
					if (c < NUM_SUB)
						setParam(M_BEBEN, SUB_MODEL, (float) c);
					else if (c == 6 || c == 7) {
						if (Module* m = mod(M_BEBEN))
							if (engine::ParamQuantity* pq = m->paramQuantities[SUB_OCT])
								pq->setValue(clamp(std::round(pq->getValue()) + (c == 6 ? -1.f : 1.f), pq->getMinValue(), pq->getMaxValue()));
					}
				} else if (r == 6) {
					if (c < NUM_BODY)
						setParam(M_BEBEN, BODY_MODEL, (float) c);
					else
						stepParam(M_BEBEN, BODY_OCT, 1);
				} else if (r == 5) {
					if (c < NUM_TOP)
						setParam(M_BEBEN, TOP_MODEL, (float) c);
					else if (c == 7)
						stepParam(M_BEBEN, TOP_OCT, 1);
				} else if (r == 4)
					setParam(M_BEBEN, FTYPE, (float) c);
				else if (r == 3) {
					if (c < 4)
						toggleParam(M_BEBEN, FX_ON + c);
					else
						stepParam(M_BEBEN, FX_EFFECT + c - 4, 1);
				} else if (r == 2) {
					if (c < 3)
						setParam(M_BEBEN, VMODE, (float) c);
					else if (c == 4)
						toggleParam(M_BEBEN, LFO_SYNC);
					else if (c == 5)
						stepParam(M_BEBEN, LFO_DEST, 1);
				}
				break;
			}
			case PG_FUNKE:
				if (r == 7)
					setParam(M_FUNKE, F_MODEL, (float) c);
				else if (r == 6)
					setParam(M_FUNKE, F_FTYPE, (float) c);
				else if (r == 5 && c < 3)
					setParam(M_FUNKE, F_VMODE, (float) c);
				else if (r == 4 && c < 4)
					setParam(M_FUNKE, F_EDIV, (float) c);
				break;
			case PG_SCHMELZ:
				if (r == 7)
					setParam(M_SCHMELZ, W_REG, c / 7.f);
				else if (r == 6 && c < 5)
					setParam(M_SCHMELZ, W_SOUND, c / 4.f);
				else if (r == 5 && c < 3)
					setParam(M_SCHMELZ, W_OCT, (float) c);
				else if (r == 4 && c < 4)
					setParam(M_SCHMELZ, W_ENS, (float) c);
				else if (r == 3 && c == 0)
					stepParam(M_SCHMELZ, W_SPLIT, 1);
				else if (r == 3 && c == 7)
					toggleParam(M_SCHMELZ, W_HOLD);
				break;
			default: break;
		}
	}
	/** A module pad page's light for pad (r, c) (Novation's palette: base bright, base + 2 dim, 0 off). */
	uint8_t modPadLight(int pg, int r, int c) {
		auto sel = [](uint8_t base, bool on) { return on ? base : (uint8_t) (base + 2); };
		static const uint8_t DCOL[8] = {5, 9, 37, 45, 13, 21, 49, 57};
		auto is = [&](int md, int param, float v) { return std::fabs(getParam(md, param) - v) < 0.01f; };
		switch (pg) {
			case PG_SCHLAG:
				switch (r) {
					case 0: return DCOL[c];
					case 1: return sel(5, getParam(M_SCHLAG, S_MUTE + c) > 0.5f);
					case 2: return sel(45, getParam(M_SCHLAG, S_SOLO + c) > 0.5f);
					case 3:
					case 4: return 37 + 2;
					case 5: return 13 + 2;
					case 7: return sel(49, mp->lay.drum[c] != 0);
					default: return 0;
				}
			case PG_SPLIT:
				switch (r) {
					case 0: return DCOL[c];
					case 1: return sel(13, getParam(M_SPLIT, P_LOCK + c) > 0.5f);
					case 2: return 9 + 2;
					case 3:
					case 4: return 37 + 2;
					case 7: return sel(45, mp->lay.voice[c] != 0);
					default: return 0;
				}
			case PG_BEBEN: {
				using namespace beben;
				if (r == 7)
					return c < NUM_SUB ? sel(21, is(M_BEBEN, SUB_MODEL, (float) c)) : (c >= 6 ? 21 + 2 : 0);
				if (r == 6)
					return c < NUM_BODY ? sel(37, is(M_BEBEN, BODY_MODEL, (float) c)) : 37 + 2;
				if (r == 5)
					return c < NUM_TOP ? sel(41, is(M_BEBEN, TOP_MODEL, (float) c)) : (c == 7 ? 41 + 2 : 0);
				if (r == 4)
					return sel(13, is(M_BEBEN, FTYPE, (float) c));
				if (r == 3)
					return c < 4 ? sel(9, getParam(M_BEBEN, FX_ON + c) > 0.5f) : 9 + 2;
				if (r == 2)
					return c < 3 ? sel(49, is(M_BEBEN, VMODE, (float) c)) : c == 4 ? sel(49, getParam(M_BEBEN, LFO_SYNC) > 0.5f) : c == 5 ? 49 + 2 : 0;
				return 0;
			}
			case PG_FUNKE:
				if (r == 7)
					return sel(37, is(M_FUNKE, F_MODEL, (float) c));
				if (r == 6)
					return sel(13, is(M_FUNKE, F_FTYPE, (float) c));
				if (r == 5)
					return c < 3 ? sel(49, is(M_FUNKE, F_VMODE, (float) c)) : 0;
				if (r == 4)
					return c < 4 ? sel(9, is(M_FUNKE, F_EDIV, (float) c)) : 0;
				return 0;
			case PG_SCHMELZ:
				if (r == 7)
					return sel(57, (int) std::lround(getParam(M_SCHMELZ, W_REG) * 7.f) == c);
				if (r == 6)
					return c < 5 ? sel(45, (int) std::lround(getParam(M_SCHMELZ, W_SOUND) * 4.f) == c) : 0;
				if (r == 5)
					return c < 3 ? sel(13, is(M_SCHMELZ, W_OCT, (float) c)) : 0;
				if (r == 4)
					return c < 4 ? sel(37, is(M_SCHMELZ, W_ENS, (float) c)) : 0;
				if (r == 3)
					return c == 0 ? 49 + 2 : c == 7 ? sel(49, getParam(M_SCHMELZ, W_HOLD) > 0.5f) : 0;
				return 0;
		}
		return 0;
	}

	// ---- lights
	void lights() {
		GenraChop* g = dynamic_cast<GenraChop*>(mod(M_CHOP));
		int pm = mp->padMode.load();
		bool modPads = pm == PM_MOD;
		int mpg = mp->padModPg.load();
		pushbus::Bus& bus = pushbus::bus();
		// pads
		const ChopSet* cs = g ? g->uiChops.load() : nullptr;
		int count = cs ? cs->info.count : 0;
		static const uint8_t BANK[4] = {13, 9, 21, 41};
		int parts[16];
		for (int i = 0; i < 16; i++)
			parts[i] = g ? g->padPartPub[i].load() : -3;
		for (int n = 0; n < 64; n++) {
			int r = n / 8, c = n % 8;
			uint8_t v;
			if (modPads)
				v = modPadLight(mpg, r, c);
			else if (pm == PM_SPUREN || pm == PM_SONG || pm == PM_START)
				v = minipages::chopColour(pm, n, g, g ? parts : nullptr);
			else if (pm == PM_BREAK) {
				breakgrid::Host* bh = breakgrid::Registry::get().first();
				v = bh ? bh->colour(n) : 0;
			} else if (pm == PM_KISTE) {
				kistegrid::Host* kh = kistegrid::Registry::get().first();
				v = kh ? kh->colour(n) : 0;
			} else if (pm >= 0)
				v = bus.led[0][11 + 10 * r + c].load();
			else {
				int bank = (r < 4 ? 0 : 2) + (c < 4 ? 0 : 1);
				int pad = bank * 16 + (r % 4) * 4 + c % 4;
				v = pad == mp->padHit.load() ? 3 : pad < count ? BANK[bank] : 1;
			}
			led(0, PAD0 + n, v);
		}
		// under the display: the Mini's top row, or the module page's buttons
		for (int k = 0; k < 8; k++) {
			uint8_t v = 0;
			if (modPads) {
				if (mpg == PG_SCHLAG)
					v = k == 0 ? 49 : k == 1 ? 3 : 0;
				else if (mpg == PG_SPLIT)
					v = k == 0 ? 41 : k == 1 ? 3 : k == 2 ? (getParam(M_SPLIT, P_MODE) > 0.5f ? 9 : 11) : k == 3 ? 21 : 0;
				for (auto& h : held)
					if (h.first == CC_LOWER + k)
						v = 3;
			} else if (pm == PM_STEPS)
				v = bus.led[1][91 + k].load();
			led(1, CC_LOWER + k, v);
		}
		// the scene column: the pads' page (SHIFT: pages 9-16)
		int pg = mp->page.load();
		for (int k = 0; k < 8; k++) {
			uint8_t v = 0;
			if (shift)
				v = 8 + k < NUM_PAGES ? (8 + k == pg ? 3 : PAGE_LED[8 + k]) : 0;
			else if (k < 5)
				v = pm == k ? 37 : 39;
			else if (k == 5)
				v = pm < 0 ? 13 : 15;
			else if (k == 6)
				v = pm == PM_START ? 9 : 11;
			else
				v = hasModPads(pg) ? (modPads && mpg == pg ? PAGE_LED[pg] : (uint8_t) (PAGE_LED[pg] + 2)) : 0;
			led(1, CC_SCENE + k, v);
		}
		// above the display: the page's buttons (SHIFT: pages 1-8)
		for (int b = 0; b < 8; b++) {
			uint8_t v = 0;
			if (shift)
				v = b == pg ? 3 : PAGE_LED[b];
			else {
				Btn x = btnOf(pg, b);
				if (x.kind == BT_LAYER)
					v = mp->lay.page[pg] == x.param ? PAGE_LED[pg] : (uint8_t) (PAGE_LED[pg] + 2);
				else if (x.kind == BT_CYCLE)
					v = (pg == PG_SCHLAG ? mp->lay.drum[b] : mp->lay.voice[b]) != 0 ? PAGE_LED[pg] : (uint8_t) (PAGE_LED[pg] + 2);
				else if (x.kind != BT_NONE)
					v = PAGE_LED[pg] + 2;
				for (auto& h : held)
					if (h.first == CC_UPPER + b)
						v = 3;
			}
			led(1, CC_UPPER + b, v);
		}
		// the white buttons: 17 Dec 2026 (Bastian) all lit, dim; brighter where they do something
		static const uint8_t WHITE[] = {3, 9, 28, 30, 31, 35, 44, 45, 46, 47, 48, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59,
		                                60, 61, 88, 89, 90, 110, 111, 112, 113, 116, 117, 118}; // (not the ones lit below)
		for (uint8_t w : WHITE)
			led(1, w, 8);
		bool run = g && g->lights.size() > 0 && g->lights[0].getBrightness() > 0.5f;
		led(1, CC_PLAY, run ? 127 : 30);
		bool rec = g && (int) g->lights.size() > 2 && g->lights[2].getBrightness() > 0.5f; // (GENRA CHOP's REC light)
		led(1, CC_REC, 30);                    // STOP (2.41.0)
		led(1, CC_STOP, rec ? 127 : 30);       // REC (2.41.0)
		led(1, CC_UNDO, 40);
		led(1, CC_NEW, 40);
		led(1, CC_PAGEL, 60);
		led(1, CC_PAGER, 60);
		led(1, CC_SHIFT, shift ? 127 : 30);
		(void) seenLed;
	}

	// ---- the display
	std::string valueText(const Enc& e) {
		Module* m = mod(e.mod);
		if (!m || e.param < 0 || e.param >= (int) m->params.size())
			return "–";
		if (e.kind == T_FIELD) {
			HHField* f = fieldOf(modId[e.mod], e.param);
			if (!f)
				return "–";
			if (f->want >= 0 && f->item)
				return f->item(f->want);
			return f->value ? f->value() : "";
		}
		engine::ParamQuantity* pq = m->paramQuantities[e.param];
		if (!pq)
			return "";
		std::string s = pq->getDisplayValueString();
		std::string u = pq->getUnit();
		if (u == " semitones") // (2.42: too long for its field)
			u = " semi";
		return s + u;
	}
	/** A knob's function: its label's last word ("KICK tune" -> TUNE). */
	std::string labelOf(int md, int param) {
		Module* m = mod(md);
		if (!m || param < 0 || param >= (int) m->params.size() || !m->paramQuantities[param])
			return "";
		std::string l = m->paramQuantities[param]->getLabel();
		size_t sp = l.rfind(' ');
		return string::uppercase(sp != std::string::npos ? l.substr(sp + 1) : l);
	}
	/** SCHLAG / SPLITTER: the name of track t's layer. */
	std::string layerName(int pg, int t) {
		if (pg == PG_SCHLAG) {
			int l = mp->lay.drum[t];
			if (l == 4)
				return "RANDOM";
			if (l == 5)
				return "SAMPLE";
			std::string n = labelOf(M_SCHLAG, S_K + t * 4 + l);
			return n.empty() ? string::f("K%d", l + 1) : n;
		}
		std::string n = labelOf(M_SPLIT, P_K + t * 4 + mp->lay.voice[t]);
		return n.empty() ? string::f("K%d", mp->lay.voice[t] + 1) : n;
	}
	std::string encName(const Enc& e, int i) {
		int pg = mp->page.load();
		if (pg == PG_MIX)
			return std::string(TR[i % 4]) + (i < 4 ? " DENS" : " MODE");
		if (pg == PG_SCHLAG || pg == PG_SPLIT)
			return layerName(pg, i);
		if (e.name)
			return e.name;
		Module* m = mod(e.mod);
		if (m && e.param >= 0 && e.param < (int) m->params.size() && m->paramQuantities[e.param])
			return string::uppercase(m->paramQuantities[e.param]->getLabel());
		return "";
	}
	float frac(const Enc& e) {
		Module* m = mod(e.mod);
		if (!m || e.param < 0 || e.param >= (int) m->params.size() || !m->paramQuantities[e.param])
			return 0.f;
		return m->paramQuantities[e.param]->getScaledValue();
	}
	void drawWave(NVGcontext* vg, const std::vector<float>& pk, float x, float y, float w, float h, NVGcolor c, float a0 = -1,
	              float a1 = -1, NVGcolor hot = nvgRGB(0, 0, 0)) {
		int n = (int) pk.size();
		if (n < 2)
			return;
		float mid = y + h / 2;
		nvgBeginPath(vg);
		for (int i = 0; i < n; i++) {
			float xx = x + w * i / (n - 1), a = std::max(0.5f, pk[i] * h * 0.48f);
			nvgMoveTo(vg, xx, mid - a);
			nvgLineTo(vg, xx, mid + a);
		}
		(nvgStrokeColor)(vg, c);
		nvgStrokeWidth(vg, std::max(1.f, w / n * 0.7f));
		nvgStroke(vg);
		if (a0 >= 0.f && a1 > a0) {
			fill(vg, x + w * a0, y, w * (a1 - a0), h, nvgRGBA((int) (hot.r * 255), (int) (hot.g * 255), (int) (hot.b * 255), 50));
			nvgBeginPath(vg);
			nvgRect(vg, x + w * a0, y, w * (a1 - a0), h);
			(nvgStrokeColor)(vg, hot);
			nvgStrokeWidth(vg, 2.f);
			nvgStroke(vg);
		}
	}
	void scene(NVGcontext* vg) {
		const NVGcolor TXT = nvgRGB(0xe6, 0xe7, 0xec), DIM = nvgRGB(0x7d, 0x80, 0x8c), BG = nvgRGB(0x05, 0x06, 0x08),
		               LINE = nvgRGB(0x22, 0x24, 0x2b), WAVE = nvgRGB(0x8a, 0x8d, 0x99);
		int pg = mp->page.load();
		NVGcolor C = PAGE_COL[pg];
		const NVGcolor FR = nvgRGB(0x2c, 0x2f, 0x38), FRB = nvgRGB(0x3a, 0x3d, 0x47);
		fill(vg, 0, 0, DW, DH, BG);
		float cw = DW / 8.f;
		// the buttons above: their names in pills (SHIFT: the pages); the active one (layer, held, page) in the colour
		for (int b = 0; b < 8; b++) {
			std::string s;
			bool act = false;
			if (shift)
				s = PAGE_NAME[b], act = b == pg;
			else {
				Btn x = btnOf(pg, b);
				if (pg == PG_MIX)
					s = std::string(TR[b % 4]) + (b < 4 ? " NEW" : " CLEAR");
				else if (x.kind == BT_CYCLE) {
					s = std::string(DRUM[b]) + " · " + layerName(pg, b);
					act = (pg == PG_SCHLAG ? mp->lay.drum[b] : mp->lay.voice[b]) != 0;
				} else if (x.name)
					s = x.name;
				if (x.kind == BT_LAYER)
					act = mp->lay.page[pg] == x.param;
				for (auto& h : held)
					if (h.first == CC_UPPER + b)
						act = true;
			}
			if (s.empty())
				continue;
			frame(vg, cw * b + 6, 3, cw - 12, 19, act ? C : FRB, 9.5f);
			txt(vg, cw * b + cw / 2, 16.5f, s, s.size() > 13 ? 10.5f : 12.f, act ? C : (shift ? DIM : TXT));
		}
		// the picture (y 26 .. 96)
		float py = 26, ph = 66;
		bool cols = pg == PG_SCHLAG || pg == PG_SPLIT;
		if (pg == PG_CHOP) {
			GenraChop* g = dynamic_cast<GenraChop*>(mod(M_CHOP));
			const ChopSet* cs = g ? g->uiChops.load() : nullptr;
			frame(vg, 6, 27, DW - 12, 70, FR);
			py = 32, ph = 60;
			if (cs && !cs->peaks.empty() && cs->data.frames()) {
				drawWave(vg, cs->peaks, 14, py, DW - 28, ph, WAVE);
				double fr = (double) cs->data.frames();
				for (int i = 0; i < cs->info.count; i++) {
					float x = 14 + (DW - 28) * (float) (cs->start[i] / fr);
					fill(vg, x, py, 1.5f, ph, nvgRGB(0xe0, 0x44, 0x3a));
					if (cs->info.count <= 32)
						txt(vg, x + 3, py + 10, std::to_string(i + 1), 10, nvgRGB(0xe0, 0x44, 0x3a), NVG_ALIGN_LEFT, 0.f);
				}
				int sp = g->selPad.load();
				if (sp >= 0 && sp < cs->info.count) {
					float a = (float) (cs->start[sp] / fr), b = (float) (cs->end[sp] / fr);
					fill(vg, 14 + (DW - 28) * a, py, (DW - 28) * (b - a), ph, nvgRGBA(0xe8, 0xc5, 0x47, 60));
				}
				txt(vg, 10, py + ph + 0, "", 1, TXT);
			} else
				txt(vg, DW / 2, py + ph / 2 + 6, "GENRA CHOP · LOAD A SAMPLE", 18, DIM);
		} else if (pg == PG_BREAK || pg == PG_KISTE) {
			breakgrid::Host* h = pg == PG_BREAK ? breakgrid::Registry::get().first() : kistegrid::Registry::get().first();
			breakgrid::Host::Picture p;
			frame(vg, 6, 27, DW - 12, 70, FR);
			if (h && h->picture(p)) {
				txt(vg, 16, 41, string::uppercase(fit(p.title, 90)), 11, C, NVG_ALIGN_LEFT, 0.6f);
				float wy = 45, wh = 48;
				if (!p.gesture.empty())
					txt(vg, DW - 16, 41, p.gesture, 11, nvgRGB(0x4f, 0xd0, 0x5a), NVG_ALIGN_RIGHT, 0.6f);
				if (p.order.size() == 16 && p.peaks.size() >= 32) { // REARRANGE: the break's 16 parts in the order heard
					float sw = (DW - 28) / 16.f;
					size_t np = p.peaks.size() / 16;
					for (int i = 0; i < 16; i++) {
						int o = clamp(p.order[i], 0, 15);
						bool now = i == p.orderPos;
						std::vector<float> part(p.peaks.begin() + o * np, p.peaks.begin() + (o + 1) * np);
						drawWave(vg, part, 14 + sw * i + 2, wy, sw - 4, wh - 12, now ? C : WAVE);
						txt(vg, 14 + sw * (i + 0.5f), wy + wh - 1, std::to_string(o + 1), 11, now ? nvgRGB(0x4f, 0xd0, 0x5a) : DIM);
						if (now)
							frame(vg, 14 + sw * i, wy - 1, sw, wh + 1, nvgRGB(0x4f, 0xd0, 0x5a), 2);
					}
					p.marks.clear();
					p.pos = -1.f;
				}
				else
				drawWave(vg, p.peaks, 14, wy, DW - 28, wh, WAVE, p.selA, p.selB, C);
				static const NVGcolor KC[5] = {nvgRGB(0xe0, 0x44, 0x3a), nvgRGB(0xe8, 0xc5, 0x47), nvgRGB(0x5f, 0xb7, 0xff),
				                               nvgRGB(0xff, 0x6f, 0xb1), nvgRGB(0x6c, 0xc4, 0x6c)};
				for (size_t i = 0; i < p.marks.size(); i++) {
					int k = i < p.markKind.size() ? p.markKind[i] : -1;
					float x = 14 + (DW - 28) * p.marks[i];
					NVGcolor c = k >= 0 ? KC[k] : DIM;
					fill(vg, x, wy, 1.5f, wh, c);
					float nx = i + 1 < p.marks.size() ? 14 + (DW - 28) * p.marks[i + 1] : DW - 14;
					fill(vg, x + 1, wy, std::max(1.f, nx - x - 2), 4, c);
				}
				if (p.pos >= 0.f)
					fill(vg, 14 + (DW - 28) * p.pos, wy, 2, wh, nvgRGB(0xff, 0xff, 0xff));
			} else
				txt(vg, DW / 2, py + ph / 2 + 6, pg == PG_BREAK ? "NO BREAK IN THE RACK" : "NO KISTE IN THE RACK", 18, DIM);
		} else if (pg == PG_BEBEN || pg == PG_FUNKE || pg == PG_SCHMELZ || pg == PG_HIRN) {
			// 17 Dec 2026 (sketches push2_beben_display_ebenen.png, push2_funke_seite.png, push2_schmelz_seite.png): on the
			// left the preset (MASTER chooses it) or HIRN's state, on the right the layer's values as bars, an envelope as
			// its shape
			frame(vg, 6, 27, DW - 12, 70, FR);
			Module* m = mod(pg == PG_BEBEN ? M_BEBEN : pg == PG_FUNKE ? M_FUNKE : pg == PG_SCHMELZ ? M_SCHMELZ : M_HIRN);
			if (!m)
				txt(vg, DW / 2, 66, std::string("NO ") + PAGE_NAME[pg] + " IN THE RACK", 18, DIM);
			else {
				fill(vg, 14, 33, 220, 58, nvgRGB(0x0d, 0x11, 0x14), 5);
				frame(vg, 14, 33, 220, 58, C, 5);
				if (pg == PG_HIRN) {
					txt(vg, 26, 50, "HIRN", 10, DIM, NVG_ALIGN_LEFT);
					txt(vg, 26, 74, m->params[H_LEARN].getValue() > 0.5f ? "LEARNING" : "LEARN OFF", 18, TXT, NVG_ALIGN_LEFT, 0.3f);
					txt(vg, 26, 86, "SUGGEST · LIKE · SKIP ABOVE", 9.5f, DIM, NVG_ALIGN_LEFT);
				} else {
					follow::Host* h = presetHost(pg);
					int n = h ? h->hostPresetCount() : 0, cur = h ? h->hostPresetCurrent() : -1;
					int show = presetWant >= 0 ? presetWant : cur;
					char nm[64] = "", st[64] = "";
					if (h && show >= 0 && show < n)
						h->hostPresetInfo(show, nm, sizeof(nm), st, sizeof(st));
					txt(vg, 26, 50, presetWant >= 0 ? "PRESET  (LOADS WHEN IT RESTS)" : "PRESET  ◀ MASTER ▶", 10, DIM, NVG_ALIGN_LEFT);
					txt(vg, 26, 74, fit(string::uppercase(show >= 0 ? string::f("%02d · %s", show + 1, nm) : std::string("—")), 17), 17,
					    presetWant >= 0 ? C : TXT, NVG_ALIGN_LEFT, 0.3f);
					txt(vg, 26, 86, fit(string::uppercase(string::f("OF %d%s%s", n, st[0] ? " · " : "", st)), 30), 9.5f, DIM, NVG_ALIGN_LEFT);
				}
				// the layer: an envelope (BEBEN AMP / FLT ENV, FUNKE HÜLLE) as its shape, else the 8 values as bars
				int lay = mp->lay.page[pg];
				bool env = (pg == PG_BEBEN && (lay == 2 || lay == 3)) || (pg == PG_FUNKE && lay == 2);
				float x0 = 256, w0 = DW - 270, y0 = 38, h0 = 50;
				if (env) {
					Enc ea = encOf(pg, 0, mp->lay), ed = encOf(pg, 1, mp->lay), es = encOf(pg, 2, mp->lay), er = encOf(pg, 3, mp->lay);
					float A = 0.05f + 0.2f * frac(ea), D = 0.05f + 0.25f * frac(ed), S = frac(es), R = 0.05f + 0.3f * frac(er);
					float hold = std::max(0.05f, 1.f - A - D - R);
					float xs[5] = {x0, x0 + w0 * A, x0 + w0 * (A + D), x0 + w0 * (A + D + hold), x0 + w0 * (A + D + hold + R)};
					float ys[5] = {y0 + h0, y0, y0 + h0 * (1 - S), y0 + h0 * (1 - S), y0 + h0};
					nvgBeginPath(vg);
					nvgMoveTo(vg, xs[0], ys[0]);
					for (int k = 1; k < 5; k++)
						nvgLineTo(vg, std::min(xs[k], x0 + w0), ys[k]);
					nvgClosePath(vg);
					(nvgFillColor)(vg, nvgRGBAf(C.r, C.g, C.b, 0.15f));
					nvgFill(vg);
					(nvgStrokeColor)(vg, C);
					nvgStrokeWidth(vg, 2.5f);
					nvgStroke(vg);
				} else {
					float bw = w0 / 8.f;
					for (int i = 0; i < 8; i++) {
						Enc e = encOf(pg, i, mp->lay);
						if (e.kind == T_NONE)
							continue;
						float v = frac(e), bx = x0 + bw * i + bw * 0.3f, ww = bw * 0.4f;
						fill(vg, bx, y0, ww, h0, LINE, 3);
						fill(vg, bx, y0 + h0 * (1 - v), ww, h0 * v, C, 3);
					}
				}
			}
		} else if (cols) {
			Module* m = mod(pg == PG_SCHLAG ? M_SCHLAG : M_SPLIT);
			if (!m)
				txt(vg, DW / 2, py + ph / 2 + 6, pg == PG_SCHLAG ? "NO SCHLAG IN THE RACK" : "NO SPLITTER IN THE RACK", 18, DIM);
			for (int i = 0; m && i < 8; i++) {
				float x = cw * i + 10, w = cw - 20, y = py - 2, h = ph - 12;
				if (pg == PG_SCHLAG) {
					float pk[64], fl = 0.f;
					std::string nm;
					fill(vg, x, y, w, h, nvgRGB(0x0e, 0x0c, 0x18), 3);
					if (pushpeek::schlagTrack(m, i, pk, nm, fl)) {
						std::vector<float> v(pk, pk + 64);
						drawWave(vg, v, x + 3, y + 3, w - 6, h - 6, C);
						txt(vg, x + w / 2, y + h + 11, string::uppercase(fit(nm, 14)), 10, TXT, NVG_ALIGN_CENTER, 0.3f);
					}
					if (fl > 0.1f) {
						nvgBeginPath(vg);
						nvgRect(vg, x, y, w, h);
						(nvgStrokeColor)(vg, nvgRGBAf(C.r, C.g, C.b, std::min(1.f, fl)));
						nvgStrokeWidth(vg, 3.f);
						nvgStroke(vg);
					}
				} else {
					bool lk = false;
					float hit = 0.f;
					int tw = 96, th = 52;
					if (pushpeek::splitterVoice(m, i, tw, th, scr.thumb, lk, hit)) {
						int& img = scr.thumbImg[i];
						if (img < 0)
							img = nvgCreateImageRGBA(vg, tw, th, 0, scr.thumb.data());
						else
							nvgUpdateImage(vg, img, scr.thumb.data());
						NVGpaint p = nvgImagePattern(vg, x, y, w, h, 0.f, img, 1.f);
						nvgBeginPath(vg);
						nvgRect(vg, x, y, w, h);
						nvgFillPaint(vg, p);
						nvgFill(vg);
					}
					if (lk || hit > 0.05f) {
						nvgBeginPath(vg);
						nvgRect(vg, x, y, w, h);
						(nvgStrokeColor)(vg, lk ? nvgRGB(0xff, 0x8a, 0x2a) : nvgRGBAf(C.r, C.g, C.b, std::min(1.f, hit + 0.3f)));
						nvgStrokeWidth(vg, 3.f);
						nvgStroke(vg);
					}
					txt(vg, x + w / 2, y + h + 11, DRUM[i], 10, TXT);
				}
				frame(vg, x - 2, y - 2, w + 4, h + 4, FR, 4.f);
			}
		} else if (pg == PG_MIX || pg == PG_STIL) { // a frame with a large ring per knob; the fields side by side in one frame
			int i = 0;
			while (i < 8) {
				Enc e = encOf(pg, i, mp->lay);
				if (e.kind == T_KNOB) {
					frame(vg, cw * i + 8, 28, cw - 16, 67, FR);
					float v = frac(e);
					ring(vg, cw * i + cw / 2, 62, 23, v, C, LINE, 4.f);
					txt(vg, cw * i + cw / 2, 67, std::to_string((int) std::round(v * 100.f)), 14, TXT);
					i++;
					continue;
				}
				int j = i;
				std::string names;
				while (j < 8 && encOf(pg, j, mp->lay).kind == T_FIELD) {
					Enc f = encOf(pg, j, mp->lay);
					std::string n = pg == PG_MIX ? std::string(TR[j % 4]) : string::uppercase(encName(f, j));
					names += (names.empty() ? "" : " · ") + n;
					j++;
				}
				if (j == i) {
					i++;
					continue;
				}
				frame(vg, cw * i + 8, 28, cw * (j - i) - 16, 67, FR);
				txt(vg, cw * (i + j) / 2, 59, names, 14, DIM);
				txt(vg, cw * (i + j) / 2, 78, pg == PG_MIX ? "SPUR-MODUS" : "STIL", 11, nvgRGB(0x4a, 0x4d, 0x58));
				i = j;
			}
		}
		// the 8 encoders: a frame each, the name in its top edge, the value (a small ring beside it; MIX, STIL: above)
		bool bigRings = pg == PG_MIX || pg == PG_STIL;
		bool touched = system::getTime() - touchAt < 1.5;
		for (int i = 0; i < 8; i++) {
			Enc e = encOf(pg, i, mp->lay);
			if (e.kind == T_NONE)
				continue;
			float x = cw * i + 6, cx = cw * i + cw / 2;
			std::string nm = encName(e, i);
			if (cols && pg == PG_SCHLAG)
				nm = std::string(DRUM[i]) + " " + nm;
			nm = fit(string::uppercase(nm), 14);
			frame(vg, x, 101, cw - 12, 46, touched && touchEnc == i ? C : FRB);
			float tw = std::min(cw - 24, textW(vg, nm, 11) + 10);
			fill(vg, cx - tw / 2, 95, tw, 12, BG);
			txt(vg, cx, 104.5f, nm, 11, C);
			std::string v = string::uppercase(valueText(e));
			if (e.kind == T_KNOB && !bigRings) {
				ring(vg, x + 24, 126, 12, frac(e), C, LINE, 3.f);
				{
					std::string t = fit(v, 9);
					float w = textW(vg, t, 17), room = cw - 12 - 38 - 5; // (2.42: never over the frame)
					txt(vg, cx + 17, 132, t, w > room ? 17 * room / w : 17, TXT);
				}
			} else
				txt(vg, cx, 132, fit(v, 12), 18, TXT);
		}
		// the foot line: the pages
		int pm = mp->padMode.load();
		std::string foot = std::string(PAGE_NAME[pg]) + "  ·  PADS " +
		                   (pm < 0 ? "CHOP" : pm == PM_MOD ? PAGE_NAME[mp->padModPg.load()] : PAD_NAME[clamp(pm, 0, NUM_PAD_PAGES - 1)]) +
		                   (layerCount(pg) ? std::string("  ·  ") + btnOf(pg, mp->lay.page[pg]).name : std::string(""));
		txt(vg, 10, 157.5f, foot, 9, DIM, NVG_ALIGN_LEFT, 0.8f);
		GenraChop* g = dynamic_cast<GenraChop*>(mod(M_CHOP));
		if (g && g->paramQuantities.size() > C_SWING) {
			std::string r = g->paramQuantities[C_BPM]->getDisplayValueString() + " BPM · SW " +
			                g->paramQuantities[C_SWING]->getDisplayValueString() + "%";
			txt(vg, DW - 10, 157.5f, r, 9, DIM, NVG_ALIGN_RIGHT, 0.8f);
		}
	}
	void render() {
		NVGcontext* vg = APP->window->vg;
		NVGcontext* fbVg = APP->window->fbVg;
		if (!fbVg)
			return;
		if (!scr.fb)
			scr.fb = nvgluCreateFramebuffer(vg, DW, DH, 0);
		if (!scr.fb)
			return;
		nvgluBindFramebuffer(scr.fb);
		glViewport(0, 0, DW, DH);
		glClearColor(0, 0, 0, 1);
		glClear(GL_COLOR_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
		nvgBeginFrame(fbVg, DW, DH, 1.f);
		nvgSave(fbVg);
		scene(fbVg);
		// (the brightness: 2.41.0 the Push's own backlight by SysEx, brightness(); no more a black veil over the picture)
		nvgRestore(fbVg);
		nvgEndFrame(fbVg);
		scr.rgba.resize((size_t) DW * DH * 4);
		glReadPixels(0, 0, DW, DH, GL_RGBA, GL_UNSIGNED_BYTE, scr.rgba.data());
		nvgluBindFramebuffer(NULL);
		usb.put(scr.rgba);
		// the panel's picture of it
		preview = scr.rgba;
	}

	void step() override {
		ModuleWidget::step();
		if (!mp)
			return;
		double now = system::getTime();
		pushbus::bus().alive = now;
		if (now - lastPort > 1.0) {
			lastPort = now;
			ports();
		}
		// MAP-X keeps the place's page itself (saved apart): every second it hears again which one the pads show
		if (now - lastPadSync > 1.0) {
			lastPadSync = now;
			if (mp->padMode.load() >= 0)
				pushbus::bus().reqPage = mp->padMode.load();
		}
		if (now - lastFind > 0.5) {
			lastFind = now;
			findModules();
		}
		// the Push's messages
		uint32_t w = mp->qw.load(std::memory_order_acquire);
		while (mp->qr != w) {
			uint32_t v = mp->q[mp->qr % MapPush::QN].load(std::memory_order_relaxed);
			mp->qr++;
			int st = v & 0xff, d1 = (v >> 8) & 0x7f, d2 = (v >> 16) & 0x7f;
			if ((st >> 4) == 0xb)
				onCc(d1, d2);
			else if (((st >> 4) == 0x9 || (st >> 4) == 0x8) && d1 >= PAD0 && d1 < PAD0 + 64) {
				int pm = mp->padMode.load(), vel = (st >> 4) == 0x9 ? d2 : 0;
				if (pm == PM_MOD)
					onPad(d1 - PAD0, vel);
				else if (pm == PM_SPUREN || pm == PM_SONG || pm == PM_START)
					miniPad(pm, d1 - PAD0, vel);
			}
		}
		releaseStep();
		if (presetWant >= 0 && now - presetAt > 0.3) {
			if (follow::Host* h = presetHost(mp->page.load()))
				if (presetWant < h->hostPresetCount() && presetWant != h->hostPresetCurrent())
					h->hostPresetLoad(presetWant);
			presetWant = -1;
		}
		if (mp->out.getDeviceId() >= 0) {
			brightness();
			lights();
		}
		if (now - lastFrame >= 1.0 / 30.0) {
			lastFrame = now;
			render();
		}
	}

	/** 2.41.0: the Push small on the panel (63.5 - 96.5 mm): the buttons above and under its display, a strip with the
	 *  pages, the 64 pads and the scene column, each in the colour MAP-PUSH sent it last (ledSent; none yet: unlit). */
	void drawPush(NVGcontext* vg) {
		const float cell = 3.15f, bx0 = (60.96f - 9 * cell - 0.6f) / 2, by0 = 63.5f;
		auto R = [&](float x, float y, float w, float h, NVGcolor c, float r) {
			nvgBeginPath(vg);
			nvgRoundedRect(vg, mm2px(x), mm2px(y), mm2px(w), mm2px(h), r);
			(nvgFillColor)(vg, c);
			nvgFill(vg);
		};
		auto col = [&](int kind, int n) {
			uint8_t v = n >= 0 && n < 128 ? ledSent[kind][n] : 0xff;
			if (v == 0xff || v == 0)
				return nvgRGB(0x3a, 0x3b, 0x42);
			uint8_t r, g, b;
			novationRgb(v, r, g, b);
			return nvgRGB(r, g, b);
		};
		R(bx0 - 1.2f, by0 - 0.8f, 9 * cell + 3.f, 96.5f - by0 + 0.8f, nvgRGB(0x1c, 0x1d, 0x22), 6.f);
		float y = by0;
		for (int i = 0; i < 8; i++)
			R(bx0 + i * cell + 0.25f, y, cell - 0.5f, 1.2f, col(1, CC_UPPER + i), 1.5f);
		y += 1.6f;
		R(bx0 + 0.25f, y, 8 * cell - 0.5f, 3.f, nvgRGB(0, 0, 0), 0.f);
		int pm = mp->padMode.load();
		std::string s = std::string(PAGE_NAME[mp->page.load()]) + "  ·  PADS " +
		                (pm < 0 ? "CHOP" : pm == PM_MOD ? PAGE_NAME[mp->padModPg.load()] : PAD_NAME[clamp(pm, 0, NUM_PAD_PAGES - 1)]);
		txt(vg, mm2px(bx0 + 0.8f), mm2px(y + 2.15f), s, 5.6f, nvgRGB(0x8a, 0x8d, 0x99), NVG_ALIGN_LEFT, 0.3f);
		y += 3.4f;
		for (int i = 0; i < 8; i++)
			R(bx0 + i * cell + 0.25f, y, cell - 0.5f, 1.2f, col(1, CC_LOWER + i), 1.5f);
		y += 1.8f;
		for (int r = 0; r < 8; r++) {
			for (int c = 0; c < 8; c++)
				R(bx0 + c * cell + 0.2f, y + (7 - r) * cell + 0.2f, cell - 0.4f, cell - 0.4f, col(0, PAD0 + r * 8 + c), 1.5f);
			R(bx0 + 8 * cell + 0.6f, y + r * cell + 0.9f, cell - 0.9f, cell - 1.8f, col(1, CC_SCENE + r), 1.5f);
		}
	}
	void draw(const DrawArgs& args) override {
		ModuleWidget::draw(args);
		NVGcontext* vg = args.vg;
		txt(vg, mm2px(4.f), mm2px(8.2f), "MAP-PUSH", 17.f, nvgRGB(0xf2, 0xee, 0xe4), NVG_ALIGN_LEFT, 1.5f);
		txt(vg, mm2px(4.f), mm2px(124.f), "GENRA CHOP · PUSH 2", 9.f, nvgRGB(0xc9, 0xc4, 0xb6), NVG_ALIGN_LEFT, 1.2f);
		// the display, small, on the panel (and the state above it)
		float x = mm2px(3.f), y = mm2px(16.f), w = box.size.x - 2 * x, h = w / 6.f;
		fill(vg, x - 2, y - 2, w + 4, h + 4, nvgRGB(0, 0, 0), 3);
		if (!preview.empty()) {
			// bottom line first (glReadPixels): flip
			static std::vector<uint8_t> flip;
			flip.resize(preview.size());
			for (int r = 0; r < DH; r++)
				std::memcpy(&flip[(size_t) r * DW * 4], &preview[(size_t) (DH - 1 - r) * DW * 4], DW * 4);
			if (previewImg < 0)
				previewImg = nvgCreateImageRGBA(vg, DW, DH, 0, flip.data());
			else
				nvgUpdateImage(vg, previewImg, flip.data());
			NVGpaint p = nvgImagePattern(vg, x, y, w, h, 0.f, previewImg, 1.f);
			nvgBeginPath(vg);
			nvgRect(vg, x, y, w, h);
			nvgFillPaint(vg, p);
			nvgFill(vg);
		}
		const NVGcolor T = nvgRGB(0xe6, 0xe7, 0xec), D = nvgRGB(0x9a, 0x9c, 0xa6), A = nvgRGB(0x2e, 0xc4, 0xb6);
		float ly = y + h + mm2px(7.f), lh = mm2px(4.6f);
		fill(vg, x - 2, ly - mm2px(4.5f), w + 4, lh * 7 + mm2px(1.5f), nvgRGB(0x07, 0x08, 0x0a), 4);
		auto line = [&](int i, const std::string& s, NVGcolor c) { txt(vg, x + mm2px(1.f), ly + i * lh, s, 11.f, c, NVG_ALIGN_LEFT, 0.6f); };
		if (mp) {
			bool midiOk = mp->in.getDeviceId() >= 0 && mp->out.getDeviceId() >= 0;
			int us = usb.state.load();
			line(0, "PUSH 2", A);
			line(1, midiOk ? "MIDI USER PORT  OK" : "MIDI  NO PUSH 2", midiOk ? T : nvgRGB(0xff, 0x8a, 0x2a));
			line(2, us == 2 ? "DISPLAY USB  OK" : us < 0 ? "DISPLAY  (WINDOWS ONLY)" : "DISPLAY  LOOKING …", us == 2 ? T : D);
			line(3, std::string("REGLER  ") + std::to_string(mp->page.load() + 1) + " " + PAGE_NAME[mp->page.load()], T);
			int pm = mp->padMode.load();
			line(4, std::string("PADS  ") + (pm < 0 ? "CHOP" : pm == PM_MOD ? PAGE_NAME[mp->padModPg.load()] : PAD_NAME[clamp(pm, 0, NUM_PAD_PAGES - 1)]), T);
			line(5, modId[M_CHOP] >= 0 ? "GENRA CHOP  OK" : "NO GENRA CHOP", modId[M_CHOP] >= 0 ? T : D);
			line(6, "ABLETON LIVE: CLOSE IT", D);
		}
		// 2.41.0 (Bastian, sketch mappush_skizze2): a picture of the Push in the free field, in the colours it shows now
		if (mp)
			drawPush(vg);
		txt(vg, mm2px(18.f), mm2px(101.f), "DISPLAY", 11.f, nvgRGB(0x80, 0x80, 0x80));
		txt(vg, mm2px(42.96f), mm2px(101.f), "PADS", 11.f, nvgRGB(0x80, 0x80, 0x80));
	}

	void appendContextMenu(Menu* menu) override {
		MapPush* m = mp;
		if (!m)
			return;
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("The Push 2's User port (MIDI)"));
		menu->addChild(createSubmenuItem("Input", m->pickIn.empty() ? "automatic" : m->pickIn, [=](Menu* sub) {
			sub->addChild(createCheckMenuItem("Automatic (the Push 2's User port)", "", [=]() { return m->pickIn.empty(); },
			                                  [=]() { m->pickIn.clear(); }));
			for (int id : m->in.getDeviceIds()) {
				std::string n = m->in.getDeviceName(id);
				sub->addChild(createCheckMenuItem(n, "", [=]() { return m->pickIn == n; }, [=]() { m->pickIn = n; }));
			}
		}));
		menu->addChild(createSubmenuItem("Output", m->pickOut.empty() ? "automatic" : m->pickOut, [=](Menu* sub) {
			sub->addChild(createCheckMenuItem("Automatic (the Push 2's User port)", "", [=]() { return m->pickOut.empty(); },
			                                  [=]() { m->pickOut.clear(); }));
			for (int id : m->out.getDeviceIds()) {
				std::string n = m->out.getDeviceName(id);
				sub->addChild(createCheckMenuItem(n, "", [=]() { return m->pickOut == n; }, [=]() { m->pickOut = n; }));
			}
		}));
		menu->addChild(createMenuItem("Send the User mode and the colours again", "", [=]() { userSent = false; }));
		menu->addChild(createMenuLabel("Pages: PAGE ◀ ▶ or SHIFT + a button above the display"));
		menu->addChild(createMenuLabel("Pads: the column right of them (1/4 … 1/16 Minis' pages, 1/16t the chops)"));
	}
};

} // namespace mappush

Model* modelMapPush = genraModel<mappush::MapPush, mappush::MapPushWidget>("MapPush");
