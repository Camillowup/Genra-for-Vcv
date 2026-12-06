// SPDX-License-Identifier: GPL-3.0-only
// MAP-X SYNC (6 Dec 2026): every MIDI input of the package's modules (MAP-X, SCHLAG, GRID) is listed here, so SYNC can
// close all of them at once and open them again. Rack keeps a MIDI device open as long as one module still listens to
// it; closing only MAP-X's own input (SCHLAG held the MPK mini too) never really reconnected the device.
#pragma once
#include <rack.hpp>
#include <algorithm>
#include <mutex>
#include <vector>

namespace midicycle {

struct Reg {
	std::mutex m;
	std::vector<rack::midi::Port*> ports;
};
inline Reg& reg() {
	static Reg r;
	return r;
}
inline void add(rack::midi::Port* p) {
	std::lock_guard<std::mutex> lk(reg().m);
	reg().ports.push_back(p);
}
inline void remove(rack::midi::Port* p) {
	std::lock_guard<std::mutex> lk(reg().m);
	auto& v = reg().ports;
	v.erase(std::remove(v.begin(), v.end(), p), v.end());
}
/** UI thread: closes every listed input that has a device, then opens each again (driver, device, channel as they
 *  were): as unplugging and plugging in. Returns how many were reconnected. */
inline int cycle() {
	struct S {
		rack::midi::Port* p;
		int drv, dev, ch;
	};
	std::vector<S> v;
	std::lock_guard<std::mutex> lk(reg().m);
	for (rack::midi::Port* p : reg().ports)
		if (p->getDeviceId() >= 0)
			v.push_back({p, p->getDriverId(), p->getDeviceId(), p->getChannel()});
	for (S& s : v)
		s.p->setDeviceId(-1);
	for (S& s : v) {
		s.p->setDriverId(s.drv);
		s.p->setDeviceId(s.dev);
		s.p->setChannel(s.ch);
	}
	return (int) v.size();
}

}  // namespace midicycle
