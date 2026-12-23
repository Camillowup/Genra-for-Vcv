// SPDX-License-Identifier: GPL-3.0-only
// GENRA CHOP BREAK, PERFORM: the gestures, played on keys (hold). They act on the break's mix; held ones are chained in
// the order they were pressed (REARRANGE and LOOP first: they play from what was heard before). Each fades in and out
// over a few ms, so none clicks. 2.43.0 (23 Dec 2026, sketch Project-2501 entwuerfe/break-gesten): ten gestures; DRILL,
// THROW and CRUSH made room for REARRANGE, LOOP, LOW PASS, HIGH PASS and TUNE; REPEAT and REARRANGE with eight patterns
// each, TAPE STOP and LOOP with a length; LOW PASS, HIGH PASS and TUNE follow the pressure.
// No Rack in here (test/break_fx_test.cpp).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace hh {

// the first eight keep the places of 2.24's (MIDI-MAP, the GEST jack)
enum Gesture { G_REPEAT, G_REARRANGE, G_REVERSE, G_TAPESTOP, G_HALFTIME, G_GATE, G_LOOP, G_LOWPASS, G_HIGHPASS, G_TUNE, NUM_GESTURES };
static const char* const GESTURE_NAMES[NUM_GESTURES] = {"REPEAT", "REARRANGE", "REVERSE", "TAPE STOP", "HALFTIME", "GATE", "LOOP", "LOW PASS", "HIGH PASS", "TUNE"};
enum RepeatPattern { RP_STRAIGHT, RP_TRIPLET, RP_FASTER, RP_SLOWER, RP_FADE, RP_UP, RP_DOWN, RP_PAN, NUM_REPEATS };
static const char* const REPEAT_NAMES[NUM_REPEATS] = {"STRAIGHT", "TRIPLET", "FASTER", "SLOWER", "FADE", "UP", "DOWN", "PAN"};
enum RearrangePattern { RA_MIRROR, RA_BOUNCE, RA_HALVES, RA_THREES, RA_SNARES, RA_KICKS, RA_SKIP, RA_SCATTER, NUM_REARRANGES };
static const char* const REARRANGE_NAMES[NUM_REARRANGES] = {"MIRROR", "BOUNCE", "HALVES", "THREES", "SNARES", "KICKS", "SKIP", "SCATTER"};
static const int NUM_GEST_LENS = 5; // TAPE STOP, LOOP: in 16ths
static const int GEST_LEN_STEPS[NUM_GEST_LENS] = {2, 4, 8, 16, 32};
static const char* const GEST_LEN_NAMES[NUM_GEST_LENS] = {"1/2 BEAT", "1 BEAT", "2 BEATS", "1 BAR", "2 BARS"};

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

/** The gestures. The module tells it: which are held (and how hard), the 16th's length, the rate (ROLL's RATE in steps),
 *  and when a 16th starts (a held gesture waits for it unless `instant`). process() runs all the time: it keeps the
 *  last bars for REARRANGE and LOOP. */
struct BreakFx {
	float sr = 48000.f;
	bool want[NUM_GESTURES] = {};    // held
	bool on[NUM_GESTURES] = {};      // engaged
	float vel[NUM_GESTURES] = {};    // 0..1
	bool press[NUM_GESTURES] = {};   // the pad sends its pressure (else: it rises over a bar)
	float amt[NUM_GESTURES] = {};    // LOW PASS, HIGH PASS, TUNE: how much, smoothed
	float mix[NUM_GESTURES] = {};    // fade in / out
	long t[NUM_GESTURES] = {};       // samples since it engaged
	long start[NUM_GESTURES] = {};   // the ring's write count when it engaged
	uint32_t order[NUM_GESTURES] = {}; // when it engaged (the chain's order)
	uint32_t counter = 0;
	// what they play
	int repeatPat = RP_STRAIGHT, rearrPat = RA_MIRROR, tapeLen = 3, loopLen = 1;
	FxRing ring[4];                  // REPEAT, REVERSE, TAPE STOP, HALFTIME
	FxRing hist;                     // the break itself, the last bars (REARRANGE, LOOP)
	double tapePos = 0.0;
	float gateEnv = 1.f;
	bool instant = false;
	int chain[NUM_GESTURES];
	bool reorder = true;
	// REPEAT: the repeat playing
	double repAt = 0.0, repLen = 0.0;
	int repN = 0;
	// REARRANGE: where every 16th of the last two bars began, what was hit there
	static const int STEPS16 = 16, KEEP = 64;
	long stepAt[KEEP];
	uint8_t stepHit[KEEP] = {};      // bit 0: a kick, bit 1: a snare
	long steps = 0;                  // the 16ths so far
	int barStep = 0;                 // the place in the bar of the last one
	long lastW = 0;                  // when it began
	uint32_t seed = 0x2545f491u;
	int scat[8] = {0, 1, 2, 3, 4, 5, 6, 7};
	long raFrom = -1, raWas = -1;    // the piece playing (the ring's place), the one before
	bool raGlue = false;             // it goes on where the one before ended
	long raT = 0;
	// the filters (state variable, per side), TUNE (two taps through a short window)
	float ic1[2][2] = {}, ic2[2][2] = {};
	FxRing tune;
	double tunePh = 0.0;

	static int ringOf(int g) { return g == G_REPEAT ? 0 : g == G_REVERSE ? 1 : g == G_TAPESTOP ? 2 : g == G_HALFTIME ? 3 : -1; }
	void setSampleRate(float s) {
		sr = s;
		for (auto& rg : ring)
			rg.init((long) (sr * 7.f));
		hist.init((long) (sr * 14.f)); // three bars at 52 BPM
		tune.init((long) (sr * 0.5f));
		for (long& x : stepAt)
			x = -1;
		steps = 0;
		lastW = 0;
	}
	BreakFx() {
		for (int g = 0; g < NUM_GESTURES; g++)
			chain[g] = g;
		setSampleRate(48000.f);
	}
	/** A key pressed (vel > 0) or let go (vel 0). */
	void hold(int g, float v) {
		if (g < 0 || g >= NUM_GESTURES)
			return;
		if (v > 0.f) {
			want[g] = true;
			press[g] = false;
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
	/** A held key's pressure, 0..1. */
	void pressure(int g, float v) {
		if (g < 0 || g >= NUM_GESTURES || !want[g])
			return;
		press[g] = true;
		vel[g] = std::min(1.f, std::max(0.f, v));
	}
	void engage(int g) {
		on[g] = true;
		t[g] = 0;
		int k = ringOf(g);
		start[g] = k >= 0 ? ring[k].w : hist.w;
		if (g == G_TAPESTOP)
			tapePos = 0.0;
		if (g == G_REPEAT) {
			repAt = repLen = 0.0;
			repN = -1;
		}
		if (g == G_REARRANGE)
			raFrom = raWas = -1, raT = 1000000;
		if ((g == G_LOWPASS || g == G_HIGHPASS || g == G_TUNE) && mix[g] <= 0.f) {
			amt[g] = 0.f;
			int f = g == G_HIGHPASS ? 1 : 0;
			if (g != G_TUNE)
				ic1[f][0] = ic1[f][1] = ic2[f][0] = ic2[f][1] = 0.f;
			tunePh = g == G_TUNE ? 0.0 : tunePh;
		}
		order[g] = ++counter;
		reorder = true;
	}
	/** A 16th starts (its place in the bar): the held ones that wait engage now. */
	void tick(int inBar = -1) {
		barStep = inBar >= 0 ? inBar % STEPS16 : (barStep + 1) % STEPS16;
		steps++;
		lastW = hist.w;
		stepAt[steps % KEEP] = hist.w;
		stepHit[steps % KEEP] = 0;
		for (int g = 0; g < NUM_GESTURES; g++)
			if (want[g] && !on[g])
				engage(g);
		if (on[G_REARRANGE])
			piece();
	}
	/** A drum plays at this 16th (kick or snare; just before or after its tick). */
	void drum(bool snare) { stepHit[steps % KEEP] |= snare ? 2 : 1; }
	/** The clock stopped or jumped: the bars kept no longer line up. */
	void lost() {
		for (long& x : stepAt)
			x = -1;
	}
	/** REARRANGE: which 16th of the bar before plays at place s. */
	int mapped(int s, long bar0) {
		int q = s / 4, i = s % 4;
		switch (rearrPat) {
			case RA_MIRROR: return q * 4 + 3 - i;
			case RA_BOUNCE: {
				static const int B[8] = {0, 1, 2, 3, 4, 3, 2, 1};
				return (s / 8) * 8 + B[s % 8];
			}
			case RA_HALVES: return (s + 8) % 16;
			case RA_THREES: return (s / 8) * 8 + (s % 8) % 3;
			case RA_SNARES:
			case RA_KICKS: {
				// every beat starts on a snare (a kick) of the bar, one after the other
				int bit = rearrPat == RA_SNARES ? 2 : 1, at[16], n = 0;
				for (int k = 0; k < 16; k++)
					if (stepAt[((bar0 + k) % KEEP + KEEP) % KEEP] >= 0 && (stepHit[((bar0 + k) % KEEP + KEEP) % KEEP] & bit))
						at[n++] = k;
				if (!n) {
					at[n++] = bit == 2 ? 4 : 0;
					at[n++] = bit == 2 ? 12 : 8;
				}
				return (at[q % n] + i) % 16;
			}
			case RA_SKIP: return (2 * s) % 16;
			default: return scat[s / 2] * 2 + s % 2;
		}
	}
	void piece() {
		if (rearrPat == RA_SCATTER && (barStep == 0 || raFrom < 0))
			for (int i = 7; i > 0; i--) { // pairs of 16ths, shuffled anew every bar
				seed ^= seed << 13;
				seed ^= seed >> 17;
				seed ^= seed << 5;
				std::swap(scat[i], scat[seed % (uint32_t) (i + 1)]);
			}
		long bar0 = steps - barStep - STEPS16; // the bar before
		long n = bar0 + mapped(barStep, bar0);
		long at = n > 0 && steps - n < KEEP ? stepAt[n % KEEP] : -1;
		raGlue = raFrom >= 0 && at >= 0 && std::labs(raFrom + raT - at) < (long) (0.004f * sr);
		if (!raGlue) {
			raWas = raFrom >= 0 ? raFrom + raT : -1; // it fades out while the new one fades in
			raFrom = at;
			raT = 0;
		}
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
		return (float) std::max(0.0, std::min(1.0, std::min(pos / fade, (len - pos) / fade)));
	}
	/** REPEAT: the length of repeat n (0: the live one). */
	double repeatLen(int n, double base, double step) const {
		switch (repeatPat) {
			case RP_TRIPLET: return base * 2.0 / 3.0;
			case RP_FASTER: return std::max(step * 0.125, base * std::pow(0.84, std::max(0, n)));
			case RP_SLOWER: return std::min(base * 4.0, std::max(step * 0.125, base * 0.25) * std::pow(1.19, std::max(0, n)));
			default: return base;
		}
	}

	/** One sample of gesture g on (l, r). step: a 16th in samples; rate: ROLL's RATE in steps (e.g. 0.5 = a 32nd). */
	void one(int g, float& l, float& r, float step, float rate) {
		float inL = l, inR = r;
		int rk = ringOf(g);
		if (rk >= 0)
			ring[rk].push(inL, inR);
		if (g == G_TUNE)
			tune.push(inL, inR);
		float target = on[g] ? 1.f : 0.f;
		float k = 1.f / (0.004f * sr);
		mix[g] = mix[g] < target ? std::min(target, mix[g] + k) : std::max(target, mix[g] - k);
		if (mix[g] <= 0.f)
			return;
		float wl = inL, wr = inR;
		double fade = 0.002 * sr;
		long tt = t[g];
		switch (g) {
			case G_REPEAT: {
				double base = std::max(32.0, (double) step * rate);
				if (repN < 0 || (double) tt - repAt >= repLen) {
					repAt = repN < 0 ? 0.0 : repAt + repLen;
					repN++;
					repLen = std::max(32.0, repeatLen(repN, base, step));
				}
				double ph = (double) tt - repAt;
				double sp = repeatPat == RP_UP ? std::pow(2.0, std::min(repN, 12) / 12.0)
				                               : repeatPat == RP_DOWN ? std::pow(2.0, -std::min(repN, 12) / 12.0) : 1.0;
				double body = std::min(repLen, base / sp); // no more than was caught
				if (ph * sp < base)
					ring[rk].read((double) start[g] + ph * sp, wl, wr);
				else
					wl = wr = 0.f;
				double df = std::min(fade, body * 0.25);
				// the first pass is the live sound (it fades out at its end), the repeats fade at both ends
				float e = repN > 0 ? edge(ph, body, df) : (float) std::max(0.0, std::min(1.0, (body - ph) / df));
				if (repeatPat == RP_FADE)
					e *= std::pow(0.84f, (float) repN);
				wl *= e;
				wr *= e;
				if (repeatPat == RP_PAN && repN > 0) {
					float m = 0.5f * (wl + wr);
					bool left = repN & 1;
					wl = m * (left ? 1.3f : 0.15f);
					wr = m * (left ? 0.15f : 1.3f);
				}
				break;
			}
			case G_REARRANGE: {
				// the 16ths of the bar before in another order (that bar not heard yet: as it is)
				float a = inL, b = inR, c = inL, d = inR;
				if (raFrom >= 0)
					hist.read((double) (raFrom + raT), a, b);
				float x = (float) std::min(1.0, (double) raT / fade);
				if (x < 1.f && raWas >= 0)
					hist.read((double) (raWas + raT), c, d);
				wl = a * x + c * (1.f - x);
				wr = b * x + d * (1.f - x);
				if (raFrom < 0 || raFrom + raT < hist.w - 1)
					raT++;
				break;
			}
			case G_LOOP: {
				// what was just heard, again and again (its place in the beat stays)
				double len = (double) GEST_LEN_STEPS[std::max(0, std::min(NUM_GEST_LENS - 1, loopLen))] * step;
				double ph = std::fmod((double) tt, len);
				hist.read((double) start[g] - len + ph, wl, wr);
				float e = edge(ph, len, fade);
				wl *= e;
				wr *= e;
				break;
			}
			case G_REVERSE: {
				// every beat: the beat before it, backwards
				double beat = 4.0 * step;
				long seg = (long) ((double) tt / beat);
				double ph = (double) tt - seg * beat;
				ring[rk].read((double) start[g] + seg * beat - 1.0 - ph, wl, wr);
				float e = edge(ph, beat, fade);
				wl *= e;
				wr *= e;
				break;
			}
			case G_TAPESTOP: {
				// slows to a stop in the length chosen
				double len = (double) GEST_LEN_STEPS[std::max(0, std::min(NUM_GEST_LENS - 1, tapeLen))] * step;
				double v = std::max(0.0, 1.0 - (double) tt / len);
				ring[rk].read((double) start[g] + tapePos, wl, wr);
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
				ring[rk].read((double) start[g] + seg * cyc + 0.5 * ph, wl, wr);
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
			case G_LOWPASS:
			case G_HIGHPASS: {
				amount(g, step);
				bool hp = g == G_HIGHPASS;
				int f = hp ? 1 : 0;
				float fc = hp ? 25.f * std::pow(200.f, amt[g]) : 18000.f * std::pow(0.0067f, amt[g]); // to 5 kHz / 120 Hz
				float gg = std::tan(3.14159265f * std::min(fc, 0.45f * sr) / sr), kk = 0.8f;
				float a1 = 1.f / (1.f + gg * (gg + kk)), a2 = gg * a1, a3 = gg * a2;
				float in[2] = {inL, inR}, out[2];
				for (int c = 0; c < 2; c++) {
					float v3 = in[c] - ic2[f][c];
					float v1 = a1 * ic1[f][c] + a2 * v3;
					float v2 = ic2[f][c] + a2 * ic1[f][c] + a3 * v3;
					ic1[f][c] = 2.f * v1 - ic1[f][c];
					ic2[f][c] = 2.f * v2 - ic2[f][c];
					out[c] = hp ? in[c] - kk * v1 - v2 : v2;
				}
				wl = out[0];
				wr = out[1];
				break;
			}
			case G_TUNE: {
				// down to an octave: two taps a window apart, each faded out while it jumps
				amount(g, step);
				double ratio = std::pow(2.0, -(double) amt[g]);
				double win = 0.045 * sr;
				tunePh += (1.0 - ratio) / win;
				if (tunePh >= 1.0)
					tunePh -= 1.0;
				double p2 = tunePh + 0.5 >= 1.0 ? tunePh - 0.5 : tunePh + 0.5;
				float a, b, c, d;
				tune.read((double) (tune.w - 1) - tunePh * win, a, b);
				tune.read((double) (tune.w - 1) - p2 * win, c, d);
				// at rest (nothing pressed yet) the first tap alone: the sound as it is
				float w1 = (float) (tunePh < 0.5 ? std::min(1.0, tunePh * 2.0) : (1.0 - tunePh) * 2.0);
				float rest = std::max(0.f, 1.f - amt[g] * 50.f);
				wl = (a * w1 + c * (1.f - w1)) * (1.f - rest) + inL * rest;
				wr = (b * w1 + d * (1.f - w1)) * (1.f - rest) + inR * rest;
				break;
			}
			default: break;
		}
		l = inL + (wl - inL) * mix[g];
		r = inR + (wr - inR) * mix[g];
		t[g]++;
	}
	/** LOW PASS, HIGH PASS, TUNE: with pressure it follows the finger, without it rises over a bar. */
	void amount(int g, float step) {
		if (press[g])
			amt[g] += (vel[g] - amt[g]) * std::min(1.f, 1.f / (0.025f * sr));
		else
			amt[g] = std::min(std::max(vel[g], amt[g] - 0.001f), amt[g] + vel[g] / (16.f * step));
	}

	/** The chain: REARRANGE, LOOP, then the engaged gestures in the order they were pressed, then the rest. */
	void process(float& l, float& r, float step, float rate) {
		hist.push(l, r);
		if (reorder) {
			reorder = false;
			for (int g = 0; g < NUM_GESTURES; g++)
				chain[g] = g;
			auto rank = [&](int g) {
				return !on[g] ? 0xffffffffu : g == G_REARRANGE ? 0u : g == G_LOOP ? 1u : order[g] + 1u;
			};
			std::sort(chain, chain + NUM_GESTURES, [&](int a, int b) {
				uint32_t oa = rank(a), ob = rank(b);
				return oa != ob ? oa < ob : a < b;
			});
		}
		for (int i = 0; i < NUM_GESTURES; i++)
			one(chain[i], l, r, step, rate);
	}
};

} // namespace hh
