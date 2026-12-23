// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

/** An approximation of the Launchpad palette, so MAP-X's colour indexes look the same on the Push. */
inline void novationRgb(int i, uint8_t& r, uint8_t& g, uint8_t& b) {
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
