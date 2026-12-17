// SPDX-License-Identifier: GPL-3.0-only
// MAP-PUSH (17 Dec 2026): the Ableton Push 2 as GENRA CHOP's master controller, in its User mode (Project-2501
// entwuerfe/push2: Entwurf 1-4, the display sketches). Its own module, next to MAP-X:
//  - the 8 encoders and the 8 buttons above the display work on one of eight pages (MIX, CHOP, STIL, SCHLAG, BREAK,
//    KISTE, BEBEN, SPLITTER; PAGE ◀ ▶ or SHIFT + a button above the display), TEMPO and SWING always, PLAY STOP
//    RECORD UNDO NEW always;
//  - the 64 pads: the scene column (1/4 … 1/16) chooses a page of the Launchpad Minis (STEPS, SPUREN, SONG, BREAK,
//    KISTE) - MAP-X plays them on a free place as if a Mini were there (core/PushBus.hpp), the buttons under the display
//    are the Mini's top row; 1/16t (or the encoder page CHOP) gives the pads the 64 chops of GENRA CHOP (banks A-D);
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
#include "../../../shared/src/beben/BebenIds.hpp"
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
enum Mod { M_CHOP, M_BREAK, M_KISTE, M_SCHLAG, M_BEBEN, M_SPLIT, NUM_MODS };
static const char* const MOD_SLUG[NUM_MODS] = {"GenraChop", "GenraChopBreak", "Kiste", "Schlag", "Beben", "Splitter"};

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
enum { K_NEXT = 0, K_LOOP, K_BACK, K_KEEP, K_BARS = 7, K_PITCH = 20, K_LEVEL = 23, K_POS = 37, K_STEM = 40, K_PPREV = 48, K_PNEXT };
// SCHLAG (shared/src/schlag/Schlag.cpp ParamId; 8 tracks, 4 knobs each)
enum { S_SAMPLE = 0, S_RAND = 8, S_K = 40, S_RNDALL = 107, S_UNDO = 108 };
// SPLITTER (shared/src/splitter/Splitter.cpp ParamId)
enum { P_SET = 8, P_K = 17, P_MODE = 81, P_UNDO = 85 };

enum Kind : uint8_t { T_NONE, T_KNOB, T_FIELD };     // an encoder: a knob (its range), a field (GENRA CHOP's lists)
enum BKind : uint8_t { BT_NONE, BT_HOLD, BT_TOGGLE, BT_GRID, BT_LAYER, BT_NEWSET };
struct Enc {
	int8_t mod;
	int16_t param;
	Kind kind;
	const char* name;
};
struct Btn {
	int8_t mod;
	int16_t param; // BT_GRID: KISTE's grid cell; BT_LAYER: the layer
	BKind kind;
	const char* name;
};
enum PageId { PG_MIX, PG_CHOP, PG_STIL, PG_SCHLAG, PG_BREAK, PG_KISTE, PG_BEBEN, PG_SPLIT, NUM_PAGES };
static const char* const PAGE_NAME[NUM_PAGES] = {"MIX", "CHOP", "STIL", "SCHLAG", "BREAK", "KISTE", "BEBEN", "SPLITTER"};
// the colours of the pages (display) and of their buttons (Push palette, see setPalette)
static const NVGcolor PAGE_COL[NUM_PAGES] = {nvgRGB(0xe0, 0x44, 0x3a), nvgRGB(0xe8, 0xc5, 0x47), nvgRGB(0x6c, 0xc4, 0x6c),
                                            nvgRGB(0x8b, 0x6c, 0xff), nvgRGB(0xff, 0x9a, 0x2e), nvgRGB(0x2e, 0xc4, 0xb6),
                                            nvgRGB(0x4f, 0xd0, 0x5a), nvgRGB(0x5f, 0xb7, 0xff)};
static const uint8_t PAGE_LED[NUM_PAGES] = {5, 13, 21, 49, 9, 37, 21, 41};
static const char* const TR[4] = {"DR", "BS", "ML", "PD"};
// the pads' pages (MAP-X's MiniPage; -1: GENRA CHOP's chops). 17 Dec 2026: START = the APC mini's page 1
enum PadPage { PM_STEPS, PM_SPUREN, PM_SONG, PM_BREAK, PM_KISTE, PM_START, NUM_PAD_PAGES };
static const char* const PAD_NAME[NUM_PAD_PAGES] = {"STEPS", "SPUREN", "SONG", "BREAK", "KISTE", "START"};
static const char* const DRUM[8] = {"KICK", "SNARE", "CLAP", "RIM", "C.HAT", "O.HAT", "TOM", "PERC"};

/** The page's encoder e (layer: SCHLAG's knobs). */
static Enc encOf(int pg, int e, int layer) {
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
		case PG_SCHLAG:
			// layers: 0 knob 1 (LEVEL), 1 RANDOM, 2 SAMPLE, 3-5 knobs 2-4
			if (layer == 1)
				return {M_SCHLAG, (int16_t) (S_RAND + e), T_KNOB, DRUM[e]};
			if (layer == 2)
				return {M_SCHLAG, (int16_t) (S_SAMPLE + e), T_KNOB, DRUM[e]};
			return {M_SCHLAG, (int16_t) (S_K + e * 4 + (layer == 0 ? 0 : layer - 2)), T_KNOB, DRUM[e]};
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
			static const Enc E[8] = {{M_BEBEN, beben::SUB_LEVEL, T_KNOB, "SUB"}, {M_BEBEN, beben::BODY_LEVEL, T_KNOB, "BODY"},
			                         {M_BEBEN, beben::TOP_LEVEL, T_KNOB, "TOP"}, {M_BEBEN, beben::CUTOFF, T_KNOB, "CUTOFF"},
			                         {M_BEBEN, beben::RES, T_KNOB, "RESO"},      {M_BEBEN, beben::FENV, T_KNOB, "FLT ENV"},
			                         {M_BEBEN, beben::FDRIVE, T_KNOB, "DRIVE"},  {M_BEBEN, beben::GLIDE, T_KNOB, "GLIDE"}};
			return E[e];
		}
		case PG_SPLIT:
			return {M_SPLIT, (int16_t) (P_K + e * 4), T_KNOB, DRUM[e]};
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
		case PG_SCHLAG: {
			static const Btn B[8] = {{M_SCHLAG, 0, BT_LAYER, "LEVEL"}, {M_SCHLAG, 1, BT_LAYER, "RANDOM"},
			                         {M_SCHLAG, 2, BT_LAYER, "SAMPLE"}, {M_SCHLAG, 3, BT_LAYER, "REGLER 2"},
			                         {M_SCHLAG, 4, BT_LAYER, "REGLER 3"}, {M_SCHLAG, 5, BT_LAYER, "REGLER 4"},
			                         {M_SCHLAG, S_RNDALL, BT_HOLD, "RND ALL"}, {M_SCHLAG, S_UNDO, BT_HOLD, "UNDO"}};
			return B[b];
		}
		case PG_BREAK: {
			static const char* const G[8] = {"REPEAT", "DRILL", "REVERSE", "TAPE STOP", "HALFTIME", "GATE", "THROW", "CRUSH"};
			return {M_BREAK, (int16_t) (B_GEST + b), BT_HOLD, G[b]};
		}
		case PG_KISTE: {
			static const Btn B[8] = {{M_KISTE, K_NEXT, BT_HOLD, "NEXT"},   {M_KISTE, K_LOOP, BT_HOLD, "LOOP"},
			                         {M_KISTE, K_BACK, BT_HOLD, "BACK"},   {M_KISTE, K_KEEP, BT_HOLD, "KEEP"},
			                         {M_KISTE, K_PPREV, BT_HOLD, "PART ◀"}, {M_KISTE, K_PNEXT, BT_HOLD, "PART ▶"},
			                         {M_KISTE, 7 * 8 + 3, BT_GRID, "PART|LOOP"}, {M_KISTE, 7, BT_GRID, "SPLIT"}};
			return B[b];
		}
		case PG_SPLIT: {
			static const Btn B[8] = {{M_SPLIT, P_SET, BT_NEWSET, "NEW SET"}, {M_SPLIT, P_UNDO, BT_HOLD, "UNDO"},
			                         {M_SPLIT, P_MODE, BT_TOGGLE, "MODE"},   {-1, -1, BT_NONE, nullptr}, {-1, -1, BT_NONE, nullptr},
			                         {-1, -1, BT_NONE, nullptr}, {-1, -1, BT_NONE, nullptr}, {-1, -1, BT_NONE, nullptr}};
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
	enum ParamId { BRIGHT_PARAM, PARAMS_LEN };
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
	int layer = 0;                // SCHLAG's layer
	std::atomic<GenraChop*> chop{nullptr};
	std::atomic<uint32_t> chopEpoch{0};
	std::atomic<int> padHit{-1}; // the chop pad last hit here (its light)

	MapPush() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		configParam(BRIGHT_PARAM, 0.f, 1.f, 0.7f, "Brightness of the Push's display", " %", 0.f, 100.f);
		for (auto& x : q)
			x.store(0);
		in.setChannel(-1);
	}

	void process(const ProcessArgs& args) override {
		midi::Message msg;
		while (in.tryPop(&msg, args.frame)) {
			if (msg.bytes.size() < 3)
				continue;
			uint8_t st = msg.bytes[0], d1 = msg.bytes[1] & 0x7f, d2 = msg.bytes[2] & 0x7f;
			int hi = st >> 4;
			// the pads: here (timing), the rest on the UI thread
			if ((hi == 0x9 || hi == 0x8) && d1 >= PAD0 && d1 < PAD0 + 64) {
				int n = d1 - PAD0, r = n / 8, c = n % 8;
				int vel = hi == 0x8 ? 0 : d2;
				int pm = padMode.load();
				if (pm >= 0)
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
			if (hi == 0xa || hi == 0xd)
				continue; // pressure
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
		json_object_set_new(r, "layer", json_integer(layer));
		json_object_set_new(r, "in", json_string(pickIn.c_str()));
		json_object_set_new(r, "out", json_string(pickOut.c_str()));
		return r;
	}
	void dataFromJson(json_t* r) override {
		if (json_t* j = json_object_get(r, "page"))
			page = clamp((int) json_integer_value(j), 0, NUM_PAGES - 1);
		if (json_t* j = json_object_get(r, "padMode"))
			padMode = clamp((int) json_integer_value(j), -1, (int) PM_START);
		if (json_t* j = json_object_get(r, "miniPage"))
			miniPage = clamp((int) json_integer_value(j), 0, (int) PM_START);
		if (json_t* j = json_object_get(r, "layer"))
			layer = clamp((int) json_integer_value(j), 0, 5);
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
	int64_t modId[NUM_MODS] = {-1, -1, -1, -1, -1, -1};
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
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(30.48f, 108.f)), module, MapPush::BRIGHT_PARAM));
		std::memset(ledSent, 0xff, sizeof(ledSent));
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
				if (x && x->model && x->model->plugin == pluginInstance && x->model->slug == MOD_SLUG[m]) {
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
			setPalette();
			lastPal = system::getTime();
		}
	}

	// ---- the Push's controls (UI thread)
	void press(int cc, int64_t id, int param) {
		Module* m = id >= 0 ? APP->engine->getModule(id) : nullptr;
		if (!m || param < 0 || param >= (int) m->params.size())
			return;
		m->params[param].setValue(1.f);
		held.push_back({cc, {id, param, system::getTime(), false}});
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
						m->params[h.param].setValue(0.f);
				held.erase(held.begin() + i);
			} else
				i++;
		}
	}
	void turn(const Enc& e, int d) {
		Module* m = mod(e.mod);
		if (!m || e.param < 0 || e.param >= (int) m->params.size() || !d)
			return;
		if (e.kind == T_FIELD) {
			HHField* f = fieldOf(modId[e.mod], e.param);
			if (!f)
				return;
			int n = f->count();
			if (n < 2)
				return;
			int cur = f->want >= 0 ? f->want : (f->current ? f->current() : 0);
			int to = clamp(cur + (d > 0 ? 1 : -1), 0, n - 1);
			m->params[e.param].setValue((float) to / (n - 1));
			return;
		}
		engine::ParamQuantity* pq = m->paramQuantities[e.param];
		if (!pq)
			return;
		float lo = pq->getMinValue(), hi = pq->getMaxValue();
		float v = pq->getValue();
		if (pq->snapEnabled)
			v += d > 0 ? 1.f : -1.f;
		else
			v += d * (hi - lo) / (shift ? 1000.f : 160.f);
		pq->setValue(clamp(v, lo, hi));
	}
	void onCc(int cc, int v) {
		int pg = mp->page.load();
		bool on = v > 0;
		// encoders (relative: 1..63 right, 127..64 left)
		int d = v < 64 ? v : v - 128;
		if (cc >= CC_ENC && cc < CC_ENC + 8) {
			touchEnc = cc - CC_ENC, touchAt = system::getTime();
			turn(encOf(pg, cc - CC_ENC, mp->layer), d);
			return;
		}
		if (cc == CC_TEMPO) {
			turn({M_CHOP, C_BPM, T_KNOB, nullptr}, d);
			return;
		}
		if (cc == CC_SWING) {
			turn({M_CHOP, C_SWING, T_KNOB, nullptr}, d);
			return;
		}
		if (cc == CC_MASTER)
			return;
		if (cc == CC_SHIFT) {
			shift = on;
			return;
		}
		if (!on) {
			if (cc >= CC_LOWER && cc < CC_LOWER + 8 && mp->padMode.load() >= 0)
				pushbus::bus().push(0xB0, (uint8_t) (91 + cc - CC_LOWER), 0);
			release(cc);
			return;
		}
		// fixed
		switch (cc) {
			case CC_PLAY: press(cc, modId[M_CHOP], C_BTN + CB_PLAY); return;
			case CC_STOP: press(cc, modId[M_CHOP], C_BTN + CB_STOP); return;
			case CC_REC: press(cc, modId[M_CHOP], C_BTN + CB_REC); return;
			case CC_UNDO: press(cc, modId[M_CHOP], C_BTN + CB_UNDO); return;
			case CC_NEW: press(cc, modId[M_CHOP], C_BTN + CB_NEWALL); return;
			case CC_PAGEL: setPage((pg + NUM_PAGES - 1) % NUM_PAGES); return;
			case CC_PAGER: setPage((pg + 1) % NUM_PAGES); return;
		}
		// above the display: the page's buttons (SHIFT: the page)
		if (cc >= CC_UPPER && cc < CC_UPPER + 8) {
			int b = cc - CC_UPPER;
			if (shift) {
				setPage(b);
				return;
			}
			Btn x = btnOf(pg, b);
			switch (x.kind) {
				case BT_HOLD: press(cc, modId[x.mod], x.param); break;
				case BT_TOGGLE:
					if (Module* m = mod(x.mod))
						if (x.param < (int) m->params.size())
							m->params[x.param].setValue(m->params[x.param].getValue() > 0.5f ? 0.f : 1.f);
					break;
				case BT_GRID:
					if (kistegrid::Host* kh = kistegrid::Registry::get().first()) {
						kh->push(x.param, 127);
						kh->push(x.param, 0);
					}
					break;
				case BT_LAYER: mp->layer = x.param; break;
				case BT_NEWSET:
					if (Module* m = mod(x.mod))
						if (engine::ParamQuantity* pq = m->paramQuantities[x.param])
							pq->setValue(std::floor(random::uniform() * pq->getMaxValue()));
					break;
				default: break;
			}
			return;
		}
		// under the display: the Mini's top row (a Mini page on the pads)
		if (cc >= CC_LOWER && cc < CC_LOWER + 8) {
			if (mp->padMode.load() >= 0)
				pushbus::bus().push(0xB0, (uint8_t) (91 + cc - CC_LOWER), 127);
			return;
		}
		// the scene column (1/4 top … 1/32t bottom): the pads' page; 17 Dec 2026: the display follows
		// (START, SPUREN -> MIX; CHOPS -> CHOP; BREAK, KISTE -> theirs; STEPS, SONG: the page stays)
		if (cc >= CC_SCENE && cc < CC_SCENE + 8) {
			int k = cc - CC_SCENE;
			if (k < 5)
				padTo(k);
			else if (k == 5)
				mp->padMode = -1;
			else if (k == 6)
				padTo(PM_START);
			else
				return;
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
	/** The pads to a Mini page through MAP-X (mode: the steps' mode, 0 DRUMS). */
	void padTo(int k, int mode = -1) {
		mp->miniPage = k;
		mp->padMode = k;
		pushbus::bus().reqPage = k;
		if (mode >= 0)
			pushbus::bus().reqMode = mode;
	}
	/** 17 Dec 2026 (Bastian): the pads follow the page (MIX, STIL: START; SCHLAG, SPLITTER: the steps in DRUMS; CHOP:
	 *  the chops; BREAK, KISTE: theirs; BEBEN: they stay). */
	void setPage(int p) {
		mp->page = p;
		switch (p) {
			case PG_MIX:
			case PG_STIL: padTo(PM_START); break;
			case PG_SCHLAG:
			case PG_SPLIT: padTo(PM_STEPS, 0); break;
			case PG_CHOP: mp->padMode = -1; break;
			case PG_BREAK: padTo(PM_BREAK); break;
			case PG_KISTE: padTo(PM_KISTE); break;
			default: break;
		}
	}

	// ---- lights
	void lights() {
		GenraChop* g = dynamic_cast<GenraChop*>(mod(M_CHOP));
		int pm = mp->padMode.load();
		pushbus::Bus& bus = pushbus::bus();
		// pads
		const ChopSet* cs = g ? g->uiChops.load() : nullptr;
		int count = cs ? cs->info.count : 0;
		static const uint8_t BANK[4] = {13, 9, 21, 41};
		for (int n = 0; n < 64; n++) {
			int r = n / 8, c = n % 8;
			uint8_t v;
			if (pm >= 0)
				v = bus.led[0][11 + 10 * r + c].load();
			else {
				int bank = (r < 4 ? 0 : 2) + (c < 4 ? 0 : 1);
				int pad = bank * 16 + (r % 4) * 4 + c % 4;
				v = pad == mp->padHit.load() ? 3 : pad < count ? BANK[bank] : 1;
			}
			led(0, PAD0 + n, v);
		}
		// under the display: the Mini's top row
		for (int k = 0; k < 8; k++)
			led(1, CC_LOWER + k, pm >= 0 ? bus.led[1][91 + k].load() : 0);
		// the scene column: the pads' page
		for (int k = 0; k < 8; k++) {
			uint8_t v = 0;
			if (k < 5)
				v = pm == k ? 37 : 39;
			else if (k == 5)
				v = pm < 0 ? 13 : 15;
			else if (k == 6)
				v = pm == PM_START ? 9 : 11;
			led(1, CC_SCENE + k, v);
		}
		// above the display: the page's buttons
		int pg = mp->page.load();
		for (int b = 0; b < 8; b++) {
			uint8_t v = 0;
			if (shift)
				v = b == pg ? 3 : PAGE_LED[b];
			else {
				Btn x = btnOf(pg, b);
				if (x.kind == BT_LAYER)
					v = mp->layer == x.param ? 49 : 51;
				else if (x.kind != BT_NONE)
					v = PAGE_LED[pg] + 2;
				for (auto& h : held)
					if (h.first == CC_UPPER + b)
						v = 3;
			}
			led(1, CC_UPPER + b, v);
		}
		// white buttons: lit when there is something behind them
		bool run = g && g->lights.size() > 0 && g->lights[0].getBrightness() > 0.5f;
		led(1, CC_PLAY, run ? 127 : 20);
		led(1, CC_STOP, 20);
		led(1, CC_REC, 20);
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
		return s + u;
	}
	std::string encName(const Enc& e, int i) {
		if (e.name && mp->page.load() != PG_SCHLAG && mp->page.load() != PG_SPLIT)
			return e.name;
		int pg = mp->page.load();
		if (pg == PG_MIX)
			return std::string(TR[i % 4]) + (i < 4 ? " DENS" : " MODE");
		Module* m = mod(e.mod);
		if (m && e.param >= 0 && e.param < (int) m->params.size() && m->paramQuantities[e.param]) {
			if (pg == PG_SCHLAG || pg == PG_SPLIT) {
				// the knob's function (its label, after the drum's name)
				std::string l = m->paramQuantities[e.param]->getLabel();
				size_t sp = l.rfind(' ');
				if (mp->layer == 1 && pg == PG_SCHLAG)
					return "RANDOM";
				if (mp->layer == 2 && pg == PG_SCHLAG)
					return "SAMPLE";
				return sp != std::string::npos ? string::uppercase(l.substr(sp + 1)) : string::uppercase(l);
			}
		}
		return e.name ? e.name : "";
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
				else if (x.name)
					s = x.name;
				act = x.kind == BT_LAYER && mp->layer == x.param;
				for (auto& h : held)
					if (h.first == CC_UPPER + b)
						act = true;
			}
			if (s.empty())
				continue;
			frame(vg, cw * b + 6, 3, cw - 12, 19, act ? C : FRB, 9.5f);
			txt(vg, cw * b + cw / 2, 16.5f, s, 12, act ? C : (shift ? DIM : TXT));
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
		} else if (pg == PG_BEBEN) {
			frame(vg, 6, 27, DW - 12, 70, FR);
			Module* m = mod(M_BEBEN);
			if (m) {
				static const char* const L[3] = {"SUB", "BODY", "TOP"};
				static const int P[3] = {beben::SUB_LEVEL, beben::BODY_LEVEL, beben::TOP_LEVEL};
				for (int k = 0; k < 3; k++) {
					float y = py + 6 + k * 20;
					txt(vg, 12, y + 12, L[k], 13, C, NVG_ALIGN_LEFT);
					fill(vg, 70, y + 2, 230, 12, LINE, 3);
					fill(vg, 70, y + 2, 230 * clamp(m->params[P[k]].getValue(), 0.f, 1.f), 12, C, 3);
				}
				// the filter: its curve from CUTOFF and RESO
				float fx = 330, fw = 620, cut = m->paramQuantities[beben::CUTOFF] ? m->paramQuantities[beben::CUTOFF]->getScaledValue() : 0.5f;
				float res = m->paramQuantities[beben::RES] ? m->paramQuantities[beben::RES]->getScaledValue() : 0.f;
				nvgBeginPath(vg);
				for (int i = 0; i <= 120; i++) {
					float f = i / 120.f, x = f / std::max(0.05f, cut);
					float q = 0.5f + 4.f * res;
					float gn = 1.f / std::sqrt((1 - x * x) * (1 - x * x) + (x / q) * (x / q));
					gn = std::min(gn, 3.f);
					float y = py + ph - 4 - (ph - 10) * gn / 3.f;
					if (i == 0)
						nvgMoveTo(vg, fx + fw * f, y);
					else
						nvgLineTo(vg, fx + fw * f, y);
				}
				(nvgStrokeColor)(vg, C);
				nvgStrokeWidth(vg, 2.5f);
				nvgStroke(vg);
				txt(vg, fx + fw / 2, py + ph - 1, "FILTER (CUTOFF · RESO)", 10, DIM);
			} else
				txt(vg, DW / 2, py + ph / 2 + 6, "NO BEBEN IN THE RACK", 18, DIM);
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
		} else { // MIX, STIL: a frame with a large ring per knob; the fields side by side in one frame
			int i = 0;
			while (i < 8) {
				Enc e = encOf(pg, i, mp->layer);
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
				while (j < 8 && encOf(pg, j, mp->layer).kind == T_FIELD) {
					Enc f = encOf(pg, j, mp->layer);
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
			Enc e = encOf(pg, i, mp->layer);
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
				txt(vg, cx + 17, 132, fit(v, 9), 17, TXT);
			} else
				txt(vg, cx, 132, fit(v, 12), 18, TXT);
		}
		// the foot line: the pages
		int pm = mp->padMode.load();
		std::string foot = std::string(PAGE_NAME[pg]) + "  ·  PADS " +
		                   (pm < 0 ? "CHOP" : PAD_NAME[clamp(pm, 0, NUM_PAD_PAGES - 1)]) + (pg == PG_SCHLAG ? std::string("  ·  EBENE ") + std::to_string(mp->layer + 1) : "");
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
		// the brightness: darker on top (the Push's backlight is limited on USB power)
		float br = mp->params[MapPush::BRIGHT_PARAM].getValue();
		if (br < 0.99f)
			fill(fbVg, 0, 0, DW, DH, nvgRGBAf(0, 0, 0, 1.f - br));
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
		}
		releaseStep();
		if (mp->out.getDeviceId() >= 0)
			lights();
		if (now - lastFrame >= 1.0 / 30.0) {
			lastFrame = now;
			render();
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
			line(4, std::string("PADS  ") + (pm < 0 ? "CHOP" : PAD_NAME[clamp(pm, 0, NUM_PAD_PAGES - 1)]), T);
			line(5, modId[M_CHOP] >= 0 ? "GENRA CHOP  OK" : "NO GENRA CHOP", modId[M_CHOP] >= 0 ? T : D);
			line(6, "ABLETON LIVE: CLOSE IT", D);
		}
		txt(vg, box.size.x / 2, mm2px(101.f), "DISPLAY", 11.f, nvgRGB(0x80, 0x80, 0x80));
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
