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
} // namespace pushpeek
