// SPDX-License-Identifier: GPL-3.0-only
// KISTE's page on the Launchpad Minis (MAP-X, 5th key of the page column; 16 Dec 2026, sketch Project-2501
// entwuerfe/mapx/minis_kiste_seite3.png, bottom to top): the 8x8 pads as one grid, cell 0 bottom left, 8 per row, as
// BREAK PERFORM's (BreakGrid.hpp: the same Host, a registry of its own). KISTE (GENRA CHOP) is a Host; MAP-X finds it
// here and hands it the presses (any thread) and reads its colours (UI thread). In GENRA TECHNO there is none: the
// page stays dark.
#pragma once
#include "BreakGrid.hpp"

namespace kistegrid {

typedef breakgrid::Host Host;

/** The KISTEs alive (constructor / destructor of the module register). */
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
	/** The first KISTE (nullptr: none, or the list is being changed right now). Any thread. */
	Host* first() {
		std::unique_lock<std::mutex> lk(m, std::try_to_lock);
		if (!lk.owns_lock() || all.empty())
			return nullptr;
		return all[0];
	}
};

} // namespace kistegrid
