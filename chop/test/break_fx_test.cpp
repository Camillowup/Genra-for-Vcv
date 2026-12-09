// SPDX-License-Identifier: GPL-3.0-only
// GENRA CHOP BREAK, PERFORM (2.24.0): every gesture held on a smooth sine, on the 16th and at once; checks that nothing
// clicks (no jump much larger than the sine's own) and nothing goes wild. CRUSH steps on purpose.
//   g++ -std=c++11 -O2 -Isrc test/break_fx_test.cpp -o break_fx_test && ./break_fx_test
#include "hh/BreakFx.hpp"
#include <cstdio>

using namespace hh;

int main() {
	const float sr = 48000.f;
	const float step = sr * 60.f / 120.f / 4.f;
	int fails = 0;
	for (int instant = 0; instant < 2; instant++)
		for (int g = 0; g < NUM_GESTURES; g++)
			for (float rate : {2.f, 1.f, 0.5f, 0.25f}) {
				BreakFx f;
				f.setSampleRate(sr);
				f.instant = instant;
				float prev = 0.f, maxJump = 0.f, peak = 0.f;
				long n = (long) (sr * 4.f);
				for (long i = 0; i < n; i++) {
					if (i % (long) step == 0)
						f.tick();
					if (i == (long) sr + 1234)
						f.hold(g, 0.8f);
					if (i == (long) (3 * sr) + 777)
						f.hold(g, 0.f);
					float x = 0.5f * std::sin(2.f * 3.14159265f * 110.f * i / sr);
					float l = x, r = x;
					f.process(l, r, step, rate);
					if (!std::isfinite(l) || !std::isfinite(r)) {
						std::printf("%s: not finite\n", GESTURE_NAMES[g]);
						fails++;
						break;
					}
					if (i > 10)
						maxJump = std::max(maxJump, std::fabs(l - prev));
					peak = std::max(peak, std::fabs(l));
					prev = l;
				}
				bool bad = peak > 2.5f || (g != G_CRUSH && maxJump > 0.05f);
				if (bad) {
					std::printf("%-10s rate %.2f %s: peak %.3f, largest jump %.3f\n", GESTURE_NAMES[g], rate, instant ? "at once" : "on 16th",
					            peak, maxJump);
					fails++;
				}
			}
	std::printf(fails ? "%d FAILED\n" : "all gestures clean\n", fails);
	return fails ? 1 : 0;
}
