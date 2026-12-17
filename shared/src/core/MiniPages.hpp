#pragma once
// MAP-PUSH without MAP-X (17 Dec 2026, Bastian: "only MAP-PUSH and the Push, and it runs"): the Minis' pages SPUREN, SONG
// and START of GENRA CHOP as MAP-X has them (its ready-made map and its colours, shared/src/mapx/MapX.cpp), so MAP-PUSH
// plays them itself. Cells 0..63 from the bottom left, 8 per row. Same plugin (GENRA CHOP).
#include <rack.hpp>

namespace minipages {

enum Target { T_GENRA = 0, T_FX = 5, T_SCHLAG = 4 }; // (MAP-X's Target; others are not for GENRA CHOP's Minis)
enum Mode { M_ONCE, M_TOGGLE, M_HOLD, M_STEP, M_DIRECT }; // (MAP-X's Mode)

struct Fn {
	int target = T_GENRA;
	int param = -1;
	int mode = M_HOLD;
	int dir = 1;
	const char* name = nullptr;
};

/** The pages (MAP-X's MiniPage). */
enum Page { P_STEPS, P_SPUREN, P_SONG, P_BREAK, P_KISTE, P_START };

/** GENRA CHOP's map: what pad `cell` does on page SPUREN, SONG or START (false: nothing). */
bool chopPad(int page, int cell, Fn& f);
/** Its colour (Novation's palette; 0 off) from GENRA CHOP's lights (g; nullptr: dark) and, on SONG, the parts of its 16
 *  pattern pads (parts: -2 empty, -1 an original, 0..5 the part; nullptr: unknown). */
uint8_t chopColour(int page, int cell, rack::engine::Module* g, const int* parts);

} // namespace minipages
