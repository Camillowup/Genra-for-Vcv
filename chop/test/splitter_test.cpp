// SPDX-License-Identifier: GPL-3.0-only
// SPLITTER's fractal drums without Rack: every role, many seeds, ROLE and FREE. Checks that every sound is finite,
// starts, ends, stays under full scale, and that the roles keep their character (kicks low, hats bright).
//   g++ -std=c++11 -O2 -I../shared/src test/splitter_test.cpp -o splitter_test && ./splitter_test [wav-dir]
#include "splitter/SplitterDsp.hpp"
#include <cstdio>
#include <string>

using namespace splitter;

static const char* NAMES[NV] = {"KICK", "SNARE", "CLAP", "RIM", "CHAT", "OHAT", "TOM", "PERC"};

/** Zero crossings per second: a rough measure of brightness. */
static float zcr(const std::vector<float>& x, float sr) {
	int n = 0;
	for (size_t i = 1; i < x.size(); i++)
		if ((x[i - 1] < 0.f) != (x[i] < 0.f))
			n++;
	return x.size() > 1 ? n * sr / (float) x.size() : 0.f;
}

int main(int argc, char** argv) {
	const float sr = 48000.f;
	int fails = 0;
	float zsum[NV] = {}, lsum[NV] = {};
	const int SEEDS = 16;
	for (int free = 0; free < 2; free++)
		for (int v = 0; v < NV; v++)
			for (int s = 0; s < SEEDS; s++) {
				uint32_t seed = voiceSeed(1000u + (uint32_t) s, v);
				for (float morph : {0.f, 0.7f}) {
					Recipe r = build(seed, morph, v, free != 0);
					// live: what the voice plays (knobs at rest)
					Voice vc;
					vc.start(r, Mods(), 1.f, sr);
					float pk = 0.f;
					size_t n = 0;
					bool bad = false;
					while (vc.active && n < (size_t) (sr * 7)) {
						float y = vc.next();
						if (!std::isfinite(y))
							bad = true;
						pk = std::max(pk, std::fabs(y));
						n++;
					}
					if (bad || pk > 1.05f || pk < 0.2f || n >= (size_t) (sr * 7) || n < 200) {
						std::printf("FAIL %s seed %u free %d morph %.1f: peak %.3f, length %zu, bad %d\n", NAMES[v], seed, free,
						            morph, pk, n, (int) bad);
						fails++;
					}
					// the knobs at their ends must stay finite too
					Mods m;
					m.tune = 24.f, m.decay = 4.f, m.drive = 1.f, m.bits = 1.f, m.crush = 1.f, m.cutoff = 0.f, m.noise = 2.f, m.snap = 2.f;
					std::vector<float> w;
					render(r, m, sr, w);
					for (float y : w)
						if (!std::isfinite(y) || std::fabs(y) > 0.9f) {
							std::printf("FAIL %s render with the knobs at the end\n", NAMES[v]);
							fails++;
							break;
						}
					if (!free && morph == 0.f) {
						std::vector<float> x;
						render(r, Mods(), sr, x);
						zsum[v] += zcr(x, sr);
						lsum[v] += x.size() / sr;
					}
				}
			}
	for (int v = 0; v < NV; v++)
		std::printf("%-5s  zero crossings %6.0f /s   length %.2f s\n", NAMES[v], zsum[v] / SEEDS, lsum[v] / SEEDS);
	if (zsum[KICK] / SEEDS > 600.f) {
		std::printf("FAIL kicks too bright\n");
		fails++;
	}
	if (zsum[CHAT] / SEEDS < 4000.f || zsum[OHAT] / SEEDS < 4000.f) {
		std::printf("FAIL hats too dark\n");
		fails++;
	}
	if (lsum[OHAT] <= lsum[CHAT]) {
		std::printf("FAIL open hat not longer than closed\n");
		fails++;
	}
	// a set as WAV files, to listen
	if (argc > 1) {
		for (int set = 0; set < 3; set++)
			for (int v = 0; v < NV; v++) {
				std::vector<float> x;
				render(build(voiceSeed(77u + set, v), 0.f, v, false), Mods(), sr, x);
				std::string p = std::string(argv[1]) + "/set" + std::to_string(set) + "_" + NAMES[v] + ".wav";
				writeWav(p.c_str(), x, (int) sr);
			}
	}
	std::printf(fails ? "%d FAILED\n" : "all good\n", fails);
	return fails ? 1 : 0;
}
