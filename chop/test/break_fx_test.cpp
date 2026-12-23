// SPDX-License-Identifier: GPL-3.0-only
// GENRA CHOP BREAK, PERFORM: every gesture with every pattern / length held on a smooth sine, on the 16th and at once;
// checks that nothing clicks (no jump much larger than the sine's own) and nothing goes wild; REARRANGE's order.
//   g++ -std=c++11 -O2 -Isrc test/break_fx_test.cpp -o break_fx_test && ./break_fx_test
#include "hh/BreakFx.hpp"
#include <cstdio>

using namespace hh;

static int fails = 0;

static void clean(int g, int pat, float rate, bool instant, bool touch) {
	const float sr = 48000.f, step = sr * 60.f / 120.f / 4.f;
	BreakFx f;
	f.setSampleRate(sr);
	f.instant = instant;
	f.repeatPat = f.rearrPat = pat;
	f.tapeLen = f.loopLen = pat % NUM_GEST_LENS;
	float prev = 0.f, maxJump = 0.f, peak = 0.f;
	long n = (long) (sr * 7.f);
	for (long i = 0; i < n; i++) {
		if (i % (long) step == 0)
			f.tick((int) (i / (long) step) % 16);
		if (i == (long) (3 * sr) + 1234)
			f.hold(g, 0.8f);
		if (touch && i > (long) (3 * sr) + 1234 && i % 480 == 0)
			f.pressure(g, 0.5f + 0.5f * std::sin(i / 20000.f));
		if (i == (long) (6 * sr) + 777)
			f.hold(g, 0.f);
		float x = 0.5f * std::sin(2.f * 3.14159265f * 110.f * i / sr);
		float l = x, r = x;
		f.process(l, r, step, rate);
		if (!std::isfinite(l) || !std::isfinite(r)) {
			std::printf("%s: not finite\n", GESTURE_NAMES[g]);
			fails++;
			return;
		}
		if (i > 10)
			maxJump = std::max(maxJump, std::fabs(l - prev));
		peak = std::max(peak, std::fabs(l));
		prev = l;
	}
	if (peak > 1.2f || maxJump > 0.05f) {
		std::printf("%-10s pattern %d rate %.2f %s%s: peak %.3f, largest jump %.3f\n", GESTURE_NAMES[g], pat, rate,
		            instant ? "at once" : "on 16th", touch ? " pressure" : "", peak, maxJump);
		fails++;
	}
}

/** The input is the number of the 16th: what REARRANGE plays in a bar. */
static void order(int pat, const int* want) {
	const long step = 4000;
	BreakFx f;
	f.setSampleRate(48000.f);
	f.rearrPat = pat;
	int got[16];
	for (long i = 0; i < step * 64; i++) {
		int s = (int) (i / step), b = s % 16;
		if (i % step == 0) {
			if (s == 30)
				f.hold(G_REARRANGE, 1.f); // held before bar 3
			f.tick(b);
			if (b == 4 || b == 12)
				f.drum(true);
			if (b == 0 || b == 10)
				f.drum(false);
		}
		float l = (float) b / 16.f, r = l;
		f.process(l, r, (float) step, 1.f);
		if (s >= 32 && s < 48 && i % step == step / 2)
			got[b] = (int) std::lround(l * 16.f);
	}
	bool ok = true;
	for (int k = 0; k < 16; k++)
		ok = ok && got[k] == want[k];
	std::printf("%-8s", REARRANGE_NAMES[pat]);
	for (int k = 0; k < 16; k++)
		std::printf(" %2d", got[k] + 1);
	std::printf(ok ? "\n" : "  WRONG\n");
	fails += ok ? 0 : 1;
}

int main() {
	for (int instant = 0; instant < 2; instant++)
		for (int g = 0; g < NUM_GESTURES; g++)
			for (int pat = 0; pat < 8; pat++)
				for (float rate : {2.f, 1.f, 0.5f, 0.25f})
					for (int touch = 0; touch < (g >= G_LOWPASS ? 2 : 1); touch++)
						clean(g, pat, rate, instant, touch);
	static const int MI[16] = {3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12};
	static const int HA[16] = {8, 9, 10, 11, 12, 13, 14, 15, 0, 1, 2, 3, 4, 5, 6, 7};
	static const int TH[16] = {0, 1, 2, 0, 1, 2, 0, 1, 8, 9, 10, 8, 9, 10, 8, 9};
	static const int SN[16] = {4, 5, 6, 7, 12, 13, 14, 15, 4, 5, 6, 7, 12, 13, 14, 15};
	static const int KI[16] = {0, 1, 2, 3, 10, 11, 12, 13, 0, 1, 2, 3, 10, 11, 12, 13};
	order(RA_MIRROR, MI);
	order(RA_HALVES, HA);
	order(RA_THREES, TH);
	order(RA_SNARES, SN);
	order(RA_KICKS, KI);
	std::printf(fails ? "%d FAILED\n" : "all gestures clean\n", fails);
	return fails ? 1 : 0;
}
