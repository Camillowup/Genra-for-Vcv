#pragma once
// MAP-PUSH (17 Dec 2026): what the Push 2's display may show of SCHLAG and SPLITTER (UI thread; same plugin).
#include <rack.hpp>
#include <string>
#include <vector>

namespace pushpeek {
/** SCHLAG's track t: the sample last played (or its base sample) as 64 peaks, its name, the hit's flash (0..1). */
bool schlagTrack(rack::engine::Module* m, int t, float peaks[64], std::string& name, float& flash);
/** SPLITTER's voice v: its fractal as w x h RGBA (the dark look's colours), locked, the hit (0..1). */
bool splitterVoice(rack::engine::Module* m, int v, int w, int h, std::vector<uint8_t>& rgba, bool& locked, float& hit);
// 17 Dec 2026: the Push's pad pages of SCHLAG and SPLITTER (UI thread; the hit is played by the audio thread)
/** SCHLAG: track t played with vel (0..1), as from its TRIG jack. */
void schlagHit(rack::engine::Module* m, int t, float vel);
/** SCHLAG: track t's base sample one on (dir 1) or back (dir -1) in its folder. */
void schlagSample(rack::engine::Module* m, int t, int dir);
/** SPLITTER: voice v played with vel (0..1). */
void splitterHit(rack::engine::Module* m, int v, float vel);
/** SPLITTER: a new sound for voice v (as its click; not when locked). */
void splitterNew(rack::engine::Module* m, int v);
} // namespace pushpeek
