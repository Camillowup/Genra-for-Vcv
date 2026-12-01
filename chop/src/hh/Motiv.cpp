// SPDX-License-Identifier: GPL-3.0-only
// GENRA CHOP 2.11.0: MOTIV, the melody from motifs learned from MIDI songs (as GENRA TECHNO's MOTIV, techno/src/tg).
//
// The rules (MotivRules.hpp) are statistics of the melodies in Bastian's MIDI collection, per group (HIP-HOP & BIG
// BEAT, HOUSE …) and mode (minor / major): which bar rhythms they use, how long the notes are, which degree of the scale
// follows which, what is on the beat, how often a bar repeats the one before, how wide two bars go. No song is copied:
// every motif is made new from those numbers.
//
// Four bars: MOTIF (the idea), ANSWER (its rhythm again or a new one, a little lower), SEQUENCE (the motif a few scale
// steps up), CLOSE (the start of the answer, then the root, held). VARY: how far answer and sequence leave the motif.
// GENRA CHOP's DENS filters the notes live by their priority: the first note of a bar stays longest, then the beats.
#include "Core.hpp"
#include "MotivRules.hpp"
#include <algorithm>
#include <cmath>

namespace hh {

using namespace motivrules;

enum { G_HOUSE, G_RAVE, G_MELODIC, G_DARK, G_HIPHOP, G_REGGAE, G_LATIN, G_AMBIENT };
static const char* const GROUP_SHORT[NUM_GROUPS] = {"HOUSE", "RAVE", "MELODIC", "DARK", "HIP-HOP", "REGGAE", "LATIN", "AMBIENT"};

int motivGroupCount() { return NUM_GROUPS; }
const char* motivGroupName(int g) { return g >= 0 && g < NUM_GROUPS ? GROUP_NAMES[g] : ""; }
const char* motivGroupShort(int g) { return g >= 0 && g < NUM_GROUPS ? GROUP_SHORT[g] : ""; }
int motivGroupAuto(int style) {
	(void) style; // every style of GENRA CHOP is hip-hop (80s to 2020s)
	return G_HIPHOP;
}

static int pc12(int n) { return ((n % 12) + 12) % 12; }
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

/** A bar rhythm: the learned ones, weighted toward `want` notes in the bar. */
static int pickRhythm(const Rules& R, float want, Rng& r) {
	float w[NUM_RHYTHMS];
	for (int i = 0; i < NUM_RHYTHMS; i++) {
		int n = popcount16(R.rhythm[i]);
		if (n < 2 || n > 12) {
			w[i] = 0.f;
			continue;
		}
		float d = (n - want) / 2.f;
		w[i] = R.rhythmW[i] * std::exp(-d * d);
	}
	int k = pickW(w, NUM_RHYTHMS, r);
	int m = R.rhythm[k];
	return popcount16(m) >= 2 ? m : 0x1111; // (all weights zero: four on the beat)
}

void genMotiv(Pattern& p, const Style& st, const Settings& set, const SampleInfo& si, const PadSet* pads, uint32_t seed) {
	for (int s = 0; s < LEN; s++)
		p.mel[s] = Note();
	Rng r;
	r.seed(seed * 2654435761u ^ 0x4d4f54u); // "MOT"
	int grp = set.motivGroup >= 0 && set.motivGroup < NUM_GROUPS ? set.motivGroup : motivGroupAuto(set.style);
	int scale = scaleOf(set);
	int key = pc12(set.key.root);
	bool minor = scale != SC_MAJOR;
	const Rules& R = RULES[grp][minor ? 0 : 1];
	float vary = std::max(0.f, std::min(1.f, set.motivVary));
	float rng = std::max(0.f, std::min(1.f, set.motivRange));
	int oct = std::max(-2, std::min(2, set.motivOct));
	auto inSc = [&](int midi) { return inScale(midi, scale, key); };
	auto degIn = [&](int deg) { return inScale(key + deg + 48, scale, key); };
	auto stepScale = [&](int from, int steps) { // `steps` scale steps from `from`
		int v = from, dir = steps > 0 ? 1 : -1;
		for (int k = 0; k != steps; k += dir) {
			v += dir;
			int guard = 0;
			while (!inSc(v) && guard++ < 12)
				v += dir;
		}
		return v;
	};
	auto nearestChordTone = [&](int bar, int v) { // the chord that sounds at the bar's start (the chop's, else the bar's)
		Chord c = chordAt(p, si, pads, bar * STEPS);
		int tones[5];
		int n = c.valid() ? tonesOf(c, tones) : 0;
		int best = v, bd = 99;
		for (int k = 0; k < n; k++)
			for (int o = -1; o <= 1; o++) {
				int t = v - pc12(v) + pc12(tones[k]) + 12 * o;
				if (!inSc(t)) // a chord tone out of the key (V7 in minor …): the motif stays in the scale
					continue;
				if (std::abs(t - v) < bd) {
					bd = std::abs(t - v);
					best = t;
				}
			}
		return best;
	};

	// ---- rhythms of the four bars (about 5 notes a bar: DENS thins them live)
	const float want = 9.f; // (1.12.2026: dense; DENS thins it over the whole range, 0 = no melody)
	int b1 = pickRhythm(R, want, r);
	float rep = R.repeatBar * (1.f - 0.7f * vary) + 0.15f * (1.f - vary);
	int b2 = r.chance(rep) ? b1 : pickRhythm(R, want, r);
	int b3 = (vary > 0.6f && r.chance(vary - 0.5f)) ? pickRhythm(R, want, r) : b1;
	// CLOSE: the first half of the answer, then one long note on 8 (or 12 when the half is full)
	int b4 = (b2 & 0xff) | 0x100;
	if (popcount16(b2 & 0xff) >= 5)
		b4 = (b2 & 0xfff) | 0x1000;
	const int bars[4] = {b1, b2, b3, b4};

	// ---- pitches: degrees (semitones over the key) from the learned chain, in this scale
	int span = (int) std::round(R.range * (0.55f + 1.0f * rng)); // semitones the motif may cover
	span = std::max(4, std::min(19, span));
	int base = st.melOct - 5; // the key's root a little under the style's melody centre
	base = base - pc12(base) + key;
	if (base > st.melOct - 2)
		base -= 12;
	int lo = base - 2, hi = base + span;
	auto fold = [&](int v) { // into the range by octaves (clamping would leave the scale)
		while (v > hi)
			v -= 12;
		while (v < lo)
			v += 12;
		return v;
	};
	auto pickDeg = [&](const float* w) {
		float ww[12];
		for (int d = 0; d < 12; d++)
			ww[d] = degIn(d) ? w[d] : 0.f;
		int d = pickW(ww, 12, r);
		return degIn(d) ? d : 0;
	};
	auto place = [&](int deg, int near) { // the octave of `deg` nearest `near`, inside the range
		int pc = pc12(key + deg);
		int v = near - pc12(near - pc); // at or below near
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
			deg = pickDeg(w);
			prev = place(deg, prev);
		}
		if (i % 8 == 0 && r.chance(0.6f))
			prev = nearestChordTone(0, prev);
		pitch[0][i] = prev;
		deg = pc12(prev - key);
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
		int v = stepScale(src, down);
		if (r.chance(0.15f + 0.7f * vary)) {
			float w[12];
			for (int d = 0; d < 12; d++)
				w[d] = R.degNext[deg][d];
			deg = pickDeg(w);
			v = place(deg, v);
		}
		if (i % 8 == 0 && r.chance(0.6f))
			v = nearestChordTone(1, v);
		pitch[1][i] = fold(v);
		deg = pc12(pitch[1][i] - key);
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
		int v = stepScale(src, up);
		if (r.chance(0.1f + 0.6f * vary)) {
			float w[12];
			for (int d = 0; d < 12; d++)
				w[d] = R.degNext[deg][d];
			deg = pickDeg(w);
			v = place(deg, v);
		}
		if (i % 8 == 0 && r.chance(0.5f))
			v = nearestChordTone(2, v);
		pitch[2][i] = fold(v);
		deg = pc12(pitch[2][i] - key);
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

	// ---- notes: lengths from the learned ones (or held to the next note: legato), velocity on the beat; the
	// priority for DENS (1.12.2026, over the whole range; never 0, so DENS 0 is no melody): the motif's first note
	// lowest, the other bars' first notes a little higher (bars 2 and 3 rest low down), the beats, then the rest
	const float FIRST[4] = {0.02f, 0.10f, 0.16f, 0.06f};
	for (int b = 0; b < 4; b++) {
		int mask = bars[b];
		bool firstInBar = true;
		for (int i = 0; i < 16; i++) {
			if (!((mask >> i) & 1) || pitch[b][i] < 0)
				continue;
			int nx = i + 1;
			while (nx < 16 && !((mask >> nx) & 1))
				nx++;
			int gap = nx - i;
			float len;
			if (b == 3 && i == lastOn)
				len = (float) (16 - i) - 0.1f; // the last note held to the end
			else if (r.chance(R.legato))
				len = (float) gap - 0.1f;
			else
				len = (float) std::max(1, std::min(gap, 1 + pickW(R.length + 1, 16, r))) - 0.1f;
			Note& n = p.mel[b * STEPS + i];
			n.pitch = (int8_t) std::max(12, std::min(115, pitch[b][i] + 12 * oct));
			n.len = std::max(0.5f, len);
			bool beat = i % 4 == 0;
			n.vel = beat ? r.range(0.8f, 0.92f) : r.range(0.64f, 0.76f);
			n.prio = firstInBar ? r.range(FIRST[b], FIRST[b] + 0.08f) : beat ? r.range(0.2f, 0.5f) : r.range(0.45f, 0.97f);
			n.acc = beat && i % 8 == 0 && r.chance(0.35f);
			n.slide = gap == 1 && r.chance(0.12f * R.legato);
			firstInBar = false;
		}
	}
	// with a sample: where a chop starts, the motif steps back a little (comes back with more DENS)
	if (si.count > 0)
		for (int s = 0; s < LEN; s++)
			if (p.mel[s].pitch >= 0 && p.chop[s].pad >= 0 && p.mel[s].prio > 0.03f)
				p.mel[s].prio = std::min(0.99f, p.mel[s].prio + 0.25f);
}

} // namespace hh
