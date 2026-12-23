// SPDX-License-Identifier: GPL-3.0-only
// BREAK PERFORM's grid (9 Dec 2026, sketch Project-2501 entwuerfe/launchpad/launchpad-break-perform.png): the 8x8 pads of
// a controller (Launchpad X Custom 5, APC mini mk2 page 2, or BREAK's own MIDI input) as one grid, cell 0 bottom left,
// 8 per row. GENRA CHOP BREAK is a Host; MAP-X finds it here (no cast across modules of other kinds) and hands it the
// presses (any thread) and reads its colours (UI thread).
#pragma once
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace breakgrid {

/** A module that plays the grid. push() and touch() may be called from any thread (a lock-free ring the host reads in its own
 *  process()); colour() from the UI thread. */
struct Host {
	static const int Q = 128;
	std::atomic<uint32_t> q[Q];
	std::atomic<uint32_t> qw{0};
	uint32_t qr = 0;
	Host() {
		for (auto& x : q)
			x = 0;
	}
	virtual ~Host() {}
	/** cell 0..63 (BREAK 2.43: 64 + n = its gesture n, the panel's buttons), velocity 1..127 (0: released). */
	void push(int cell, int vel) {
		if (cell < 0 || cell > 127)
			return;
		uint32_t w = qw.fetch_add(1);
		q[w % Q].store(0x80000000u | ((uint32_t) (vel & 0x7f) << 8) | (uint32_t) cell);
	}
	/** The pressure of a held cell, 0..127 (2.43: Push 2, Launchpad X, TheoryBoard). Any thread. */
	void touch(int cell, int pressure) {
		if (cell < 0 || cell > 127)
			return;
		uint32_t w = qw.fetch_add(1);
		q[w % Q].store(0xc0000000u | ((uint32_t) (pressure & 0x7f) << 8) | (uint32_t) cell);
	}
	/** The host's audio thread: the next press (false: none); `pressure`: it was touch(). */
	bool pop(int& cell, int& vel, bool* pressure = nullptr) {
		uint32_t v = q[qr % Q].exchange(0);
		if (!(v & 0x80000000u))
			return false;
		qr++;
		cell = (int) (v & 0x7f);
		vel = (int) ((v >> 8) & 0x7f);
		if (pressure)
			*pressure = v & 0x40000000u;
		return true;
	}
	/** The colour of a cell (Launchpad / APC mk2 palette index; 0: off). */
	virtual uint8_t colour(int cell) = 0;
	/** MAP-PUSH (17 Dec 2026): what the Push 2's display shows of this module (UI thread); false: nothing. */
	struct Picture {
		std::vector<float> peaks;      // the waveform, 0..1, left to right
		std::vector<float> marks;      // cut lines, 0..1 (chops)
		std::vector<int> markKind;     // per mark: 0 KICK, 1 SNARE, 2 HAT, 3 CLAP, 4 PERC, -1 none (BREAK)
		float selA = -1.f, selB = -1.f; // a part shown (the loop playing), 0..1
		float pos = -1.f;              // the play head, 0..1 (-1: none)
		std::string title;
		std::string gesture;           // 2.43: the gesture held with its pattern (REARRANGE · MIRROR)
		std::vector<int> order;        // REARRANGE held: which 16th of the bar plays at each place (0..15)
		int orderPos = -1;             // the place playing now
	};
	virtual bool picture(Picture& p) { return false; }
};

/** The hosts alive (constructor / destructor of the module register; the engine is locked meanwhile). */
struct Registry {
	std::mutex m;
	std::vector<Host*> all;
	static Registry& get() {
		static Registry r;
		return r;
	}
	void add(Host* h) {
		std::lock_guard<std::mutex> lk(m);
		all.push_back(h);
	}
	void remove(Host* h) {
		std::lock_guard<std::mutex> lk(m);
		for (size_t i = 0; i < all.size(); i++)
			if (all[i] == h) {
				all.erase(all.begin() + i);
				return;
			}
	}
	/** The first host (nullptr: none, or the list is being changed right now). Any thread. */
	Host* first() {
		std::unique_lock<std::mutex> lk(m, std::try_to_lock);
		if (!lk.owns_lock() || all.empty())
			return nullptr;
		return all[0];
	}
};

// palette (Launchpad X / APC mini mk2 velocity colours)
static const uint8_t C_OFF = 0, C_WHITE = 3, C_GREY = 1, C_RED = 5, C_RED_D = 7, C_ORANGE = 9, C_ORANGE_D = 11,
                     C_YELLOW = 13, C_YELLOW_D = 15, C_GREEN = 21, C_GREEN_D = 23, C_MINT = 29, C_MINT_D = 31,
                     C_CYAN = 37, C_CYAN_D = 39, C_BLUE = 45, C_BLUE_D = 47, C_GOLD = 96, C_GOLD_D = 125,
                     C_UNDO = 41, C_UNDO_D = 43, C_VIOLET = 49, C_VIOLET_D = 51, C_PINK = 57, C_PINK_D = 59; // 2.31.0
/** A bright colour = something active (the dim ones, grey and off = at rest). The Launchpad's Custom 3 only knows on /
 *  off (fixed colours of its own, green = on): MAP-X sends this (2.26.0). */
inline bool lit(uint8_t c) {
	return c == C_WHITE || c == C_RED || c == C_ORANGE || c == C_YELLOW || c == C_GREEN || c == C_MINT || c == C_CYAN ||
	       c == C_BLUE || c == C_GOLD || c == C_UNDO || c == C_VIOLET || c == C_PINK;
}

} // namespace breakgrid
