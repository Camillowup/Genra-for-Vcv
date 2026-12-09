// SPDX-License-Identifier: GPL-3.0-only
// GENRA CHOP BREAK, PERFORM (2.24.0, 9 Dec 2026): the eight gestures, played on keys (hold), after Stazma's
// "Breakbeat Torture": REPEAT, DRILL, REVERSE, TAPE STOP, HALFTIME, GATE, THROW, CRUSH. They act on the break's mix;
// held ones are chained in the order they were pressed. Each fades in and out over a few ms, so none clicks.
// No Rack in here (test/break_fx_test.cpp).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace hh {

enum Gesture { G_REPEAT, G_DRILL, G_REVERSE, G_TAPESTOP, G_HALFTIME, G_GATE, G_THROW, G_CRUSH, NUM_GESTURES };
static const char* const GESTURE_NAMES[NUM_GESTURES] = {"REPEAT", "DRILL", "REVERSE", "TAPE STOP", "HALFTIME", "GATE", "THROW", "CRUSH"};

/** A stereo history (the input of one gesture), a few seconds. */
struct FxRing {
	std::vector<float> l, r;
	long n = 1;
	long w = 0; // samples written so far
	void init(long size) {
		n = std::max(64L, size);
		l.assign((size_t) n, 0.f);
		r.assign((size_t) n, 0.f);
		w = 0;
	}
	void push(float a, float b) {
		l[(size_t) (w % n)] = a;
		r[(size_t) (w % n)] = b;
		w++;
	}
	/** The sample written as number `at` (absolute; fractions interpolate). Older than the ring: 0. */
	void read(double at, float& a, float& b) const {
		if (at < 0.0 || at > (double) (w - 1) || (double) w - at > (double) (n - 2)) {
			a = b = 0.f;
			return;
		}
		long i0 = (long) at;
		float f = (float) (at - (double) i0);
		long i1 = std::min(i0 + 1, w - 1);
		size_t k0 = (size_t) (i0 % n), k1 = (size_t) (i1 % n);
		a = l[k0] + (l[k1] - l[k0]) * f;
		b = r[k0] + (r[k1] - r[k0]) * f;
	}
};

/** A small reverb for THROW (four combs and two allpasses per side, own code). */
struct FxVerb {
	struct Comb {
		std::vector<float> b;
		size_t i = 0;
		float z = 0.f;
		float run(float x, float fb, float damp) {
			float y = b[i];
			z = y + (z - y) * damp;
			b[i] = x + z * fb;
			if (++i >= b.size())
				i = 0;
			return y;
		}
	};
	struct Ap {
		std::vector<float> b;
		size_t i = 0;
		float run(float x) {
			float y = b[i];
			float v = x + y * 0.5f;
			b[i] = v;
			if (++i >= b.size())
				i = 0;
			return y - v * 0.5f;
		}
	};
	Comb c[2][4];
	Ap a[2][2];
	void init(float sr) {
		static const float CT[4] = {0.0297f, 0.0371f, 0.0411f, 0.0437f}, AT[2] = {0.005f, 0.0017f};
		for (int s = 0; s < 2; s++) {
			for (int k = 0; k < 4; k++) {
				c[s][k].b.assign((size_t) std::max(8.f, sr * CT[k] * (s ? 1.037f : 1.f)), 0.f);
				c[s][k].i = 0;
				c[s][k].z = 0.f;
			}
			for (int k = 0; k < 2; k++) {
				a[s][k].b.assign((size_t) std::max(4.f, sr * AT[k] * (s ? 1.05f : 1.f)), 0.f);
				a[s][k].i = 0;
			}
		}
	}
	void run(float inL, float inR, float& outL, float& outR) {
		float in[2] = {inL, inR}, out[2] = {0.f, 0.f};
		for (int s = 0; s < 2; s++) {
			float y = 0.f;
			for (int k = 0; k < 4; k++)
				y += c[s][k].run(in[s] * 0.25f, 0.86f, 0.35f);
			for (int k = 0; k < 2; k++)
				y = a[s][k].run(y);
			out[s] = y;
		}
		outL = out[0];
		outR = out[1];
	}
};

/** The gestures. The module tells it: which are held (and how hard), the 16th's length, the rate (ROLL's RATE in steps),
 *  and when a 16th starts (a held gesture waits for it unless `instant`). */
struct BreakFx {
	float sr = 48000.f;
	bool want[NUM_GESTURES] = {};    // held
	bool on[NUM_GESTURES] = {};      // engaged
	float vel[NUM_GESTURES] = {};    // 0..1
	float mix[NUM_GESTURES] = {};    // fade in / out
	long t[NUM_GESTURES] = {};       // samples since it engaged
	long start[NUM_GESTURES] = {};   // the ring's write count when it engaged
	uint32_t order[NUM_GESTURES] = {}; // when it engaged (the chain's order)
	uint32_t counter = 0;
	FxRing ring[5];                  // REPEAT, DRILL, REVERSE, TAPE STOP, HALFTIME
	FxVerb verb;
	double tapePos = 0.0;
	float gateEnv = 1.f, throwEnv = 1.f;
	float crushHold[2] = {}, crushPhase = 0.f;
	bool instant = false;
	int chain[NUM_GESTURES] = {0, 1, 2, 3, 4, 5, 6, 7};
	bool reorder = true;

	void setSampleRate(float s) {
		sr = s;
		for (auto& rg : ring)
			rg.init((long) (sr * 3.f));
		verb.init(sr);
	}
	BreakFx() { setSampleRate(48000.f); }
	/** A key pressed (vel > 0) or let go (vel 0). */
	void hold(int g, float v) {
		if (g < 0 || g >= NUM_GESTURES)
			return;
		if (v > 0.f) {
			want[g] = true;
			vel[g] = std::min(1.f, std::max(0.05f, v));
			if (instant)
				engage(g);
		}
		else {
			want[g] = false;
			on[g] = false;
			reorder = true;
		}
	}
	void engage(int g) {
		on[g] = true;
		t[g] = 0;
		if (g <= G_HALFTIME)
			start[g] = ring[g].w;
		if (g == G_TAPESTOP)
			tapePos = 0.0;
		order[g] = ++counter;
		reorder = true;
	}
	/** A 16th starts: the held ones that wait engage now. */
	void tick() {
		for (int g = 0; g < NUM_GESTURES; g++)
			if (want[g] && !on[g])
				engage(g);
	}
	bool any() const {
		for (int g = 0; g < NUM_GESTURES; g++)
			if (mix[g] > 0.f || on[g])
				return true;
		return false;
	}
	static float edge(double pos, double len, double fade) {
		if (fade <= 0.0)
			return 1.f;
		return (float) std::min(1.0, std::min(pos / fade, (len - pos) / fade));
	}

	/** One sample of gesture g on (l, r). step: a 16th in samples; rate: ROLL's RATE in steps (e.g. 0.5 = a 32nd). */
	void one(int g, float& l, float& r, float step, float rate) {
		float inL = l, inR = r;
		if (g <= G_HALFTIME)
			ring[g].push(inL, inR);
		float target = on[g] ? 1.f : 0.f;
		float k = 1.f / (0.004f * sr);
		mix[g] = mix[g] < target ? std::min(target, mix[g] + k) : std::max(target, mix[g] - k);
		float wl = inL, wr = inR;
		double fade = 0.002 * sr;
		long tt = t[g];
		switch (g) {
			case G_REPEAT: {
				double len = std::max(32.0, (double) step * rate);
				double ph = std::fmod((double) tt, len);
				ring[g].read((double) start[g] + ph, wl, wr);
				// the first pass is the live sound (it fades out at its end), the repeats fade at both ends
				float e = tt >= (long) len ? edge(ph, len, fade) : (float) std::min(1.0, (len - ph) / fade);
				wl *= e;
				wr *= e;
				break;
			}
			case G_DRILL: {
				// the hit stays, then the little bit after it again and again (velocity: shorter)
				double imp = 0.5 * step;
				double len = std::max(24.0, (double) step * std::min(rate, 0.5f) * 0.5 * (1.3 - vel[g]));
				double df = std::min(fade, len * 0.25);
				if (tt < (long) (imp + len)) {
					ring[g].read((double) (start[g] + tt), wl, wr);
					float e = (float) std::min(1.0, (imp + len - (double) tt) / df);
					wl *= e;
					wr *= e;
				}
				else {
					double ph = std::fmod((double) tt - imp, len);
					ring[g].read((double) start[g] + imp + ph, wl, wr);
					float e = edge(ph, len, df);
					wl *= e;
					wr *= e;
				}
				break;
			}
			case G_REVERSE: {
				// every beat: the beat before it, backwards
				double beat = 4.0 * step;
				long seg = (long) ((double) tt / beat);
				double ph = (double) tt - seg * beat;
				ring[g].read((double) start[g] + seg * beat - 1.0 - ph, wl, wr);
				float e = edge(ph, beat, fade);
				wl *= e;
				wr *= e;
				break;
			}
			case G_TAPESTOP: {
				// slows to a stop in a beat (hard: half a beat .. soft: two beats)
				double len = 4.0 * step * (2.2 - 1.8 * vel[g]);
				double v = std::max(0.0, 1.0 - (double) tt / len);
				ring[g].read((double) start[g] + tapePos, wl, wr);
				tapePos += v;
				float gain = (float) std::min(1.0, v * 8.0);
				wl *= gain;
				wr *= gain;
				break;
			}
			case G_HALFTIME: {
				// every half bar: its first half, half as fast (an octave down)
				double cyc = 8.0 * step;
				long seg = (long) ((double) tt / cyc);
				double ph = (double) tt - seg * cyc;
				ring[g].read((double) start[g] + seg * cyc + 0.5 * ph, wl, wr);
				float e = edge(ph, cyc, fade);
				wl *= e;
				wr *= e;
				break;
			}
			case G_GATE: {
				double len = std::max(32.0, (double) step * rate);
				bool open = std::fmod((double) tt, len) < 0.5 * len;
				float tg = open ? 1.f : 1.f - (0.6f + 0.4f * vel[g]);
				float gk = 1.f / (0.0015f * sr);
				gateEnv = gateEnv < tg ? std::min(tg, gateEnv + gk) : std::max(tg, gateEnv - gk);
				wl *= gateEnv;
				wr *= gateEnv;
				break;
			}
			case G_THROW: {
				// held: the hits cut short, thrown into a big room; let go: the room rings out
				float sendL = inL * mix[g], sendR = inR * mix[g]; // the send fades with the key
				float vl, vr;
				verb.run(sendL, sendR, vl, vr);
				double ph = std::fmod((double) tt, (double) step);
				float tg = (!on[g] || ph < 0.3 * step) ? 1.f : 0.f;
				float gk = 1.f / (0.002f * sr);
				throwEnv = throwEnv < tg ? std::min(tg, throwEnv + gk) : std::max(tg, throwEnv - gk);
				float wet = 1.4f * (0.5f + 0.5f * vel[g]);
				// the room is added whole (its tail stays after the key), the cut follows the mix
				l = inL * (1.f - mix[g] + mix[g] * throwEnv) + vl * wet;
				r = inR * (1.f - mix[g] + mix[g] * throwEnv) + vr * wet;
				t[g]++;
				return;
			}
			case G_CRUSH: {
				float bits = 3.f + 9.f * (1.f - vel[g]);
				float q = std::pow(2.f, bits);
				float hold = 1.f + 14.f * vel[g];
				crushPhase += 1.f;
				if (crushPhase >= hold) {
					crushPhase -= hold;
					crushHold[0] = std::round(inL * q) / q;
					crushHold[1] = std::round(inR * q) / q;
				}
				wl = crushHold[0];
				wr = crushHold[1];
				break;
			}
			default: break;
		}
		l = inL + (wl - inL) * mix[g];
		r = inR + (wr - inR) * mix[g];
		if (on[g] || mix[g] > 0.f)
			t[g]++;
	}

	/** The chain: the engaged gestures in the order they were pressed, then the rest (fading out / listening). */
	void process(float& l, float& r, float step, float rate) {
		if (reorder) {
			reorder = false;
			for (int g = 0; g < NUM_GESTURES; g++)
				chain[g] = g;
			std::sort(chain, chain + NUM_GESTURES, [&](int a, int b) {
				uint32_t oa = on[a] ? order[a] : 0xffffffffu, ob = on[b] ? order[b] : 0xffffffffu;
				return oa != ob ? oa < ob : a < b;
			});
		}
		for (int i = 0; i < NUM_GESTURES; i++)
			one(chain[i], l, r, step, rate);
	}
};

} // namespace hh
