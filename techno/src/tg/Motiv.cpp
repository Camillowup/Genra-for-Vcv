// SPDX-License-Identifier: GPL-3.0-only
// GENRA TECHNO 2.2.0: MOTIV, the LEAD from motifs learned from MIDI songs (see Engine.hpp).
//
// The rules (MotivRules.hpp) are statistics of the melodies in Bastian's MIDI collection, per group (HOUSE, RAVE &
// TRANCE …) and mode (minor / major): which bar rhythms they use, how long the notes are, which degree of the scale
// follows which, what is on the beat, how often a bar repeats the one before, how wide two bars go. No song is copied:
// every motif is made new from those numbers.
//
// Four bars: MOTIF (the idea), ANSWER (its rhythm again or a new one, a little lower), SEQUENCE (the motif a few scale
// steps up), CLOSE (the start of the answer, then the root, held). VARY: how far answer and sequence leave the motif.
#include "Engine.hpp"
#include "MotivRules.hpp"
#include <algorithm>
#include <cmath>

namespace tg {

using namespace motivrules;

int motivGroupCount() { return NUM_GROUPS; }
const char* motivGroupName(int g) { return g >= 0 && g < NUM_GROUPS ? GROUP_NAMES[g] : ""; }

enum { G_HOUSE, G_RAVE, G_MELODIC, G_DARK, G_HIPHOP, G_REGGAE, G_LATIN, G_AMBIENT };

int motivGroupOf(int style) {
	if (style < 0 || style >= numStyles())
		return G_RAVE;
	switch (styles()[style].family) {
	case F_DETROIT: return G_MELODIC;
	case F_MELODIC: return G_MELODIC;
	case F_HOUSE:
	case F_GARAGE: return G_HOUSE;
	case F_ELECTRO: return G_DARK;
	case F_BASS: return G_HIPHOP;
	default: return G_RAVE; // BERLIN, ACID, HARD, TRANCE
	}
}

static int popcount16(int m) {
	int n = 0;
	for (int i = 0; i < 16; i++)
		n += (m >> i) & 1;
	return n;
}

/** A weighted pick from n weights (all zero: 0). */
static int pickW(const float* w, int n, Rng& r) {
	float tot = 0.f;
	for (int i = 0; i < n; i++)
		tot += std::max(0.f, w[i]);
	if (tot <= 0.f)
		return 0;
	float x = r.uni() * tot;
	for (int i = 0; i < n; i++) {
		x -= std::max(0.f, w[i]);
		if (x <= 0.f)
			return i;
	}
	return n - 1;
}

/** A bar rhythm: the learned ones, weighted toward the density the knob asks for (2 … 12 notes). */
static int pickRhythm(const Rules& R, float dens, Rng& r) {
	float w[NUM_RHYTHMS];
	float want = 3.f + dens * 7.f; // notes in the bar
	for (int i = 0; i < NUM_RHYTHMS; i++) {
		int n = popcount16(R.rhythm[i]);
		if (n < 2 || n > 12) {
			w[i] = 0.f;
			continue;
		}
		float d = (n - want) / 3.f;
		w[i] = R.rhythmW[i] * std::exp(-d * d);
	}
	int k = pickW(w, NUM_RHYTHMS, r);
	int m = R.rhythm[k];
	return popcount16(m) >= 2 ? m : 0x1111; // (all weights zero: four on the beat)
}

/** Is a degree (semitones over the key) in the pattern's scale? */
static bool degInScale(const Pattern& p, int deg) {
	const Scale& sc = SCALES[p.mode % NUM_SCALES];
	for (int i = 0; i < sc.n; i++)
		if (sc.iv[i] == ((deg % 12) + 12) % 12)
			return true;
	return false;
}
/** `steps` scale steps from `from` (MIDI). */
static int stepScale(const Pattern& p, int from, int steps) {
	int v = from, dir = steps > 0 ? 1 : -1;
	for (int k = 0; k != steps; k += dir) {
		v += dir;
		int guard = 0;
		while (!inScale(p, v) && guard++ < 12)
			v += dir;
	}
	return v;
}
/** The nearest note of the bar's chord to v (v itself if there is no chord). */
static int nearestChordTone(const Pattern& p, int bar, int v) {
	int n = p.chordN[bar & 3];
	int best = v, bd = 99;
	for (int k = 0; k < n; k++) {
		int pc = ((p.chord[bar & 3][k] % 12) + 12) % 12;
		for (int o = -1; o <= 1; o++) {
			int c = (v - ((v % 12) + 12) % 12) + pc + 12 * o;
			if (std::abs(c - v) < bd) {
				bd = std::abs(c - v);
				best = c;
			}
		}
	}
	return best;
}

void genMotiv(Pattern& p, const GenSettings& g, uint32_t seed) {
	Note* m = p.mel[T_LEAD - 1];
	for (int i = 0; i < STEPS; i++)
		m[i] = Note();
	p.len[T_LEAD] = 64;
	Rng r(hash(seed, 0x4d4f54, 7)); // "MOT"
	int grp = g.motivGroup >= 0 && g.motivGroup < NUM_GROUPS ? g.motivGroup : motivGroupOf(g.style);
	const Scale& sc = SCALES[p.mode % NUM_SCALES];
	bool minor = sc.iv[2] == 3;
	const Rules& R = RULES[grp][minor ? 0 : 1];
	float dens = std::max(0.f, std::min(1.f, g.dens[T_LEAD]));
	float vary = std::max(0.f, std::min(1.f, g.motivVary));
	float rng = std::max(0.f, std::min(1.f, g.motivRange));
	int oct = std::max(-2, std::min(2, g.motivOct));

	// ---- rhythms of the four bars
	int b1 = pickRhythm(R, dens, r);
	float rep = R.repeatBar * (1.f - 0.7f * vary) + 0.15f * (1.f - vary);
	int b2 = r.chance(rep) ? b1 : pickRhythm(R, dens, r);
	int b3 = (vary > 0.6f && r.chance(vary - 0.5f)) ? pickRhythm(R, dens, r) : b1;
	// CLOSE: the first half of the answer, then one long note on 8 (or 12 when the half is full)
	int b4 = (b2 & 0xff) | 0x100;
	if (popcount16(b2 & 0xff) >= 5)
		b4 = (b2 & 0xfff) | 0x1000;
	const int bars[4] = {b1, b2, b3, b4};

	// ---- pitches: degrees (semitones over the key) from the learned chain, in this scale
	int span = (int) std::round(R.range * (0.55f + 1.0f * rng)); // semitones the motif may cover
	span = std::max(4, std::min(19, span));
	int base = 60 + p.key; // the key's root near middle C
	if (base > 66)
		base -= 12;
	int lo = base - 2, hi = base + span;
	auto fold = [&](int v) { // into the range by octaves (clamping would leave the scale; as GENRA CHOP 2.11.0)
		while (v > hi)
			v -= 12;
		while (v < lo)
			v += 12;
		return v;
	};
	auto pickDeg = [&](const float* w) {
		float ww[12];
		for (int d = 0; d < 12; d++)
			ww[d] = degInScale(p, d) ? w[d] : 0.f;
		int d = pickW(ww, 12, r);
		return degInScale(p, d) ? d : 0;
	};
	auto place = [&](int deg, int near) { // the octave of `deg` nearest `near`, inside the range
		int pc = ((p.key + deg) % 12 + 12) % 12;
		int v = near - ((near - pc) % 12 + 12) % 12; // at or below near
		if (near - v > 6)
			v += 12;
		while (v > hi)
			v -= 12;
		while (v < lo)
			v += 12;
		return v;
	};
	int pitch[4][16];
	for (int b = 0; b < 4; b++)
		for (int i = 0; i < 16; i++)
			pitch[b][i] = -1;
	// MOTIF
	int deg = pickDeg(R.degStart);
	int prev = place(deg, base + span / 3);
	bool first = true;
	for (int i = 0; i < 16; i++) {
		if (!((b1 >> i) & 1))
			continue;
		if (!first) { // the first note keeps the start degree
			float w[12];
			for (int d = 0; d < 12; d++) {
				w[d] = R.degNext[deg][d];
				if (i % 4 == 0)
					w[d] *= 0.4f + 6.f * R.degBeat[d];
			}
			int nd = pickDeg(w);
			deg = nd;
			prev = place(deg, prev);
		}
		if (i % 8 == 0 && p.chordN[0] > 0 && r.chance(0.6f))
			prev = nearestChordTone(p, 0, prev);
		pitch[0][i] = prev;
		deg = ((prev - p.key) % 12 + 12) % 12;
		first = false;
	}
	// ANSWER: the motif's notes on its rhythm, a little lower; VARY lets notes go their own way
	int down = r.chance(0.6f) ? -2 : -1;
	for (int i = 0; i < 16; i++) {
		if (!((b2 >> i) & 1))
			continue;
		int src = -1;
		for (int k = i; k >= 0 && src < 0; k--)
			src = pitch[0][k];
		if (src < 0)
			src = prev;
		int v = stepScale(p, src, down);
		if (r.chance(0.15f + 0.7f * vary)) {
			float w[12];
			for (int d = 0; d < 12; d++)
				w[d] = R.degNext[deg][d];
			deg = pickDeg(w);
			v = place(deg, v);
		}
		if (i % 8 == 0 && p.chordN[1] > 0 && r.chance(0.6f))
			v = nearestChordTone(p, 1, v);
		pitch[1][i] = fold(v);
		deg = ((pitch[1][i] - p.key) % 12 + 12) % 12;
	}
	// SEQUENCE: the motif a few scale steps up (VARY: some notes new)
	int up = r.chance(0.5f) ? 2 : (r.chance(0.5f) ? 1 : 3);
	for (int i = 0; i < 16; i++) {
		if (!((b3 >> i) & 1))
			continue;
		int src = -1;
		for (int k = i; k >= 0 && src < 0; k--)
			src = pitch[0][k];
		if (src < 0)
			src = prev;
		int v = stepScale(p, src, up);
		if (r.chance(0.1f + 0.6f * vary)) {
			float w[12];
			for (int d = 0; d < 12; d++)
				w[d] = R.degNext[deg][d];
			deg = pickDeg(w);
			v = place(deg, v);
		}
		if (i % 8 == 0 && p.chordN[2] > 0 && r.chance(0.5f))
			v = nearestChordTone(p, 2, v);
		pitch[2][i] = fold(v);
		deg = ((pitch[2][i] - p.key) % 12 + 12) % 12;
	}
	// CLOSE: the answer's start, then the root
	int lastOn = 15;
	while (lastOn > 0 && !((b4 >> lastOn) & 1))
		lastOn--;
	for (int i = 0; i < 16; i++) {
		if (!((b4 >> i) & 1))
			continue;
		if (i == lastOn)
			pitch[3][i] = place(0, pitch[1][0] >= 0 ? pitch[1][0] : base);
		else
			pitch[3][i] = pitch[1][i] >= 0 ? pitch[1][i] : place(0, base);
	}

	// ---- notes: lengths from the learned ones (or held to the next note: legato), velocity on the beat
	for (int b = 0; b < 4; b++) {
		int mask = bars[b];
		for (int i = 0; i < 16; i++) {
			if (!((mask >> i) & 1) || pitch[b][i] < 0)
				continue;
			int nx = i + 1;
			while (nx < 16 && !((mask >> nx) & 1))
				nx++;
			int gap = nx - i;
			int len;
			if (b == 3 && i == lastOn)
				len = 16 - i; // the last note held to the end
			else if (r.chance(R.legato))
				len = gap;
			else
				len = std::max(1, std::min(gap, 1 + pickW(R.length + 1, 16, r)));
			Note& n = m[b * 16 + i];
			n.on = 1;
			n.n = 1;
			n.len = (uint8_t) len;
			int v = pitch[b][i] + 12 * oct;
			n.pitch[0] = (int8_t) std::max(12, std::min(115, v));
			bool beat = i % 4 == 0;
			n.vel = (uint8_t) (beat ? 104 + r.range(16) : 82 + r.range(16));
			n.acc = (uint8_t) (beat && i % 8 == 0 && r.chance(0.35f));
			n.slide = (uint8_t) (gap == 1 && len >= 1 && r.chance(0.12f * R.legato));
		}
	}
}

} // namespace tg
