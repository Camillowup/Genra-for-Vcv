#pragma once
// MAP-PUSH (17 Dec 2026): the Ableton Push 2 as a virtual Launchpad Mini for MAP-X. MAP-PUSH turns the Push's pads, its
// lower display buttons and its scene column into a Mini's Programmer-mode messages (grid notes 11..88, top row CC
// 91..98, right column CC 19..89); MAP-X takes them on a free place as if a Mini were there (pages STEPS, SPUREN, SONG,
// BREAK, KISTE) and writes the lights back here instead of to a MIDI output. Same plugin (GENRA CHOP): one instance.
#include <atomic>
#include <cstdint>

namespace pushbus {

struct Bus {
	std::atomic<double> alive{0.0}; // MAP-PUSH's UI thread: the time it last said it is there (system::getTime)
	// MAP-PUSH (audio thread) -> MAP-X (audio thread): Mini messages, status | data1 << 8 | data2 << 16
	static const int N = 256;
	std::atomic<uint32_t> ring[N];
	std::atomic<uint32_t> w{0};
	uint32_t r = 0; // MAP-X's
	// MAP-X (UI thread) -> MAP-PUSH (UI thread): the lights, [0] notes (grid), [1] CCs (top row, right column)
	std::atomic<uint8_t> led[2][128];
	std::atomic<uint32_t> ledVer{0};
	// MAP-PUSH (UI thread) -> MAP-X (UI thread), 17 Dec 2026: the pad page wanted (MAP-X's MiniPage) and the step
	// sequencer's mode (MiniMode: 0 DRUMS), so the pads follow the Push's page; -1: nothing wanted
	std::atomic<int> reqPage{-1};
	std::atomic<int> reqMode{-1};
	Bus() {
		for (auto& x : ring)
			x.store(0);
		for (auto& a : led)
			for (auto& x : a)
				x.store(0);
	}
	void push(uint8_t st, uint8_t d1, uint8_t d2) {
		uint32_t i = w.load(std::memory_order_relaxed);
		ring[i % N].store((uint32_t) st | ((uint32_t) d1 << 8) | ((uint32_t) d2 << 16), std::memory_order_relaxed);
		w.store(i + 1, std::memory_order_release);
	}
	bool pop(uint32_t& m) {
		uint32_t ww = w.load(std::memory_order_acquire);
		if (r == ww)
			return false;
		if (ww - r > (uint32_t) N)
			r = ww - N;
		m = ring[r % N].load(std::memory_order_relaxed);
		r++;
		return true;
	}
};

inline Bus& bus() {
	static Bus b;
	return b;
}

} // namespace pushbus
