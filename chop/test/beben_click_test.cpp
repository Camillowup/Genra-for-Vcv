// BEBEN click test (2.0.1, 9 Dec 2026): plays every preset with GENRA-like gates and looks for jumps in the output.
//   g++ -std=c++11 -O2 -D_USE_MATH_DEFINES -I../shared/src test/beben_click_test.cpp -o bct && ./bct
#include "beben/BebenEngine.hpp"
#include "beben/BebenPresets.hpp"
#include <cstdio>
#include <cstring>
#include <vector>
#include <algorithm>

using namespace beben;

struct Ev { long at; const char* what; };

// A click: a sample-to-sample step far larger than the steps around it (both sides, 2 ms).
static int scan(const std::vector<float>& x, float fs, const std::vector<Ev>& ev, const char* name, const char* scen) {
	int found = 0;
	long w = (long) (0.002f * fs);
	std::vector<float> d(x.size(), 0.f);
	for (size_t i = 2; i < x.size(); i++)
		d[i] = std::fabs(x[i] - 2.f * x[i - 1] + x[i - 2]); // 2nd difference: steps and kinks
	for (long i = w + 2; i + w < (long) x.size(); i++) {
		float m = 0.f;
		for (long k = i - w; k <= i + w; k++)
			if (std::labs(k - i) > 3)
				m = std::max(m, d[k]);
		if (d[i] > 0.02f && d[i] > 6.f * m) {
			const char* what = "mid-note";
			long best = 1 << 30;
			for (const Ev& e : ev)
				if (std::labs(i - e.at) < best)
					best = std::labs(i - e.at), what = best < (long) (0.004f * fs) ? e.what : "mid-note";
			if (found < 3)
				printf("  %-22s %-10s t=%6.3f s  step %.3f (around %.3f)  %s\n", name, scen, i / fs, d[i], m, what);
			found++;
			i += w;
		}
	}
	return found;
}

int main() {
	float fs = 48000.f;
	static const float NOTES[6] = {-2.f, -2.f + 7.f / 12.f, -1.f, -2.f + 3.f / 12.f, -2.f + 5.f / 12.f, -2.f};
	int total = 0, presetsWith = 0;
	const std::vector<Preset>& f = factory();
	for (size_t pi = 0; pi < f.size(); pi++) {
		float vals[NUM_PARAMS];
		std::memcpy(vals, f[pi].v.data(), sizeof(vals));
		if (vals[AA] < 0.25f) vals[AA] = 0.25f; // attack 10 ms
		// attack about 10 ms, as Bastian set it
		int hits = 0;
		for (int scen = 0; scen < 3; scen++) {
			Engine e;
			e.setSampleRate(fs);
			float v[NUM_PARAMS];
			std::memcpy(v, vals, sizeof(v));
			if (scen == 2)
				v[VMODE] = VM_MONO;
			std::vector<float> out;
			std::vector<Ev> ev;
			long len = (long) (0.25f * fs); // 1/8 at 120 BPM
			for (int n = 0; n < 12; n++) {
				long gateLen = scen == 0 ? len - (long) (0.001f * fs) /* retrigger, 1 ms gap */ : (long) (0.6f * len);
				ev.push_back({(long) out.size(), "note start"});
				ev.push_back({(long) out.size() + gateLen, "note end"});
				for (long i = 0; i < len; i++) {
					EngineIn in;
					in.voct[0] = NOTES[n % 6];
					in.gate[0] = i < gateLen;
					in.vel[0] = (n % 3) ? 0.7f : 1.f;
					in.sixteenths = (out.size()) / (fs / 8.f);
					EngineOut o;
					e.process(v, in, o);
					out.push_back(o.l * f[pi].gain);
				}
			}
			static const char* SC[3] = {"retrig", "gap", "mono"};
			hits += scan(out, fs, ev, f[pi].name.c_str(), SC[scen]);
		}
		total += hits;
		presetsWith += hits > 0;
	}
	printf("%d clicks in %d of %d presets\n", total, presetsWith, (int) f.size());
	// 2.0.1 (14 Dec 2026): only RIDDIM GROWL (its hard FUZZ) is left; more is a step back
	return presetsWith > 1 ? 1 : 0;
}
