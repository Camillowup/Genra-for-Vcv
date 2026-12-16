// SPDX-License-Identifier: GPL-3.0-only
// What KISTE tells GENRA CHOP (16 Dec 2026, both in this plugin): a new loop (its key, at once) and the loop's WAV
// (written a moment later). GENRA CHOP follows it if asked (right-click › Follow KISTE). The last KISTE that changed
// wins.
#pragma once
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>

namespace kistebus {

struct Pub {
	std::mutex mx;
	uint64_t loopSerial = 0; // +1 for each new loop (another record or place, not a new mix)
	uint64_t fileSerial = 0; // +1 when the loop's WAV was written anew
	int key = -1;            // the record's key: 0..11 major, 12..23 minor (C = 0), -1 unclear
	std::string wav, name;   // the WAV; "Artist – Title"
	// 2.35: the Minis' page KISTE (MAP-X) reaches GENRA CHOP through here: Follow KISTE (0 off, 1 LOOP + HARMONY,
	// 2 HARMONY; -1 nothing asked), RECEIVE (1: once); GENRA CHOP says what it follows (-1: no GENRA CHOP) for the lights
	std::atomic<int> followReq{-1}, receiveReq{0}, followNow{-1};
};

inline Pub& pub() {
	static Pub p;
	return p;
}

} // namespace kistebus
