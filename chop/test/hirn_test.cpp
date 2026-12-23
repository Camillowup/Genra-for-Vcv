// SPDX-License-Identifier: GPL-3.0-only
// The kind HIRN (2.43.0): lines built from kept patterns fall on the new chords and in the key; nothing kept: the
// style's own.   g++ -std=c++11 -O2 -Isrc test/hirn_test.cpp src/hh/*.cpp -o hirn_test && ./hirn_test
#include "hh/Core.hpp"
#include <cstdio>
#include <cstring>
using namespace hh;
int main() {
	int fails = 0;
	Settings a;
	a.style = 12, a.keyAuto = false, a.key.root = 0;
	SampleInfo none, smp;
	PadSet pads[PADS];
	smp.count = 6;
	for (int i = 0; i < 6; i++)
		smp.chop[i].seconds = 0.4f, smp.chop[i].kind = 2, smp.chop[i].chord.quality = Q_NONE;
	HirnLib lib;
	lib.style = a.style;
	for (int k = 0; k < 9; k++) {
		HirnLib::Item it;
		generate(it.p, -1, a, smp, pads, 100 + k, false, 90.f);
		it.key = a.key, it.kind = k % 3, it.sample = 77, it.w = 1.f + k;
		lib.items.push_back(it);
	}
	Settings h = a;
	h.key.root = 5;
	h.bassMode = BASS_HIRN, h.melMode = MEL_HIRN, h.padMode = PAD_HIRN, h.drumMode = G_HIRN, h.chopPat = CP_HIRN;
	int scale = scaleOf(h), off = 0, all = 0, outOf = 0, rootHit = 0, first = 0, same = 0;
	for (int seed = 1; seed < 300; seed++) {
		h.hirn = &lib, h.sample = seed % 2 ? 77 : 5;
		Pattern p;
		SampleInfo& si = smp;
		generate(p, -1, h, si, pads, seed, false, 90.f);
		int nb = 0, nm = 0, np = 0, nd = 0, nc = 0;
		for (int s = 0; s < LEN; s++) {
			for (const Note* n : {&p.bass[s], &p.mel[s]})
				if (n->pitch >= 0) {
					int tones[5], t = tonesOf(p.bar[s / STEPS], tones);
					bool ok = inScale(n->pitch, scale, h.key.root);
					for (int k = 0; k < t; k++)
						ok = ok || (tones[k] % 12 + 12) % 12 == n->pitch % 12;
					all++, off += !ok;
					outOf += n->pitch < 24 || n->pitch > 96;
				}
			if (s % STEPS == 0 && p.bass[s].pitch >= 0)
				first++, rootHit += p.bass[s].pitch % 12 == (p.bar[s / STEPS].root % 12 + 12) % 12;
			nb += p.bass[s].pitch >= 0, nm += p.mel[s].pitch >= 0, np += p.pad[s].pitch[0] >= 0;
			nd += p.drum[KICK][s].vel > 0.f, nc += p.chop[s].pad >= 0;
			if (p.chop[s].pad >= smp.count)
				fails++;
		}
		if (!nb || !nm || !np || !nd || !nc)
			fails++;
		// nothing kept: exactly the style's own
		Settings x = h, y = h;
		x.hirn = nullptr;
		y.hirn = nullptr, y.drumMode = G_STYLE, y.chopPat = CP_AUTO, y.melMode = 0;
		const Style& st = STYLES[y.style];
		y.bassMode = st.bass == BM_808 ? 3 : st.bass == BM_WALK ? 2 : 0, y.padMode = st.pad;
		Pattern q, r;
		generate(q, -1, x, si, pads, seed, false, 90.f);
		generate(r, -1, y, si, pads, seed, false, 90.f);
		bool eq = true;
		for (int s = 0; s < LEN; s++)
			eq = eq && q.bass[s].pitch == r.bass[s].pitch && q.mel[s].pitch == r.mel[s].pitch && q.chop[s].pad == r.chop[s].pad &&
			     q.drum[KICK][s].vel == r.drum[KICK][s].vel && q.pad[s].pitch[0] == r.pad[s].pitch[0];
		same += eq;
	}
	std::printf("notes %d, off key %d, out of range %d, bass on the one = root %d/%d, without HIRN alike %d/299\n", all, off, outOf, rootHit, first, same);
	fails += off * 50 > all || outOf || same != 299;
	std::printf(fails ? "FAILED %d\n" : "ok\n", fails);
	return fails ? 1 : 0;
}
