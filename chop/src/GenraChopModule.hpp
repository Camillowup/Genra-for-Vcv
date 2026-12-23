// SPDX-License-Identifier: GPL-3.0-only
// GENRA CHOP: the module (shared with GENRA CHOP GRID, which edits its pattern).
#pragma once
#include "plugin.hpp"
#include "Export.hpp"
#include "hh/Core.hpp"
#include "hh/Chop.hpp"
#include "warp/Stretch.hpp"
#include "kiste/KisteBus.hpp"
#include "MidiLearn.hpp"
#include "../../shared/src/link/Hub.hpp"
#include "../../shared/src/link/GenraPorts.hpp"
#include <osdialog.h>
#include <algorithm>
#include <atomic>
#include <memory>
#include <mutex>
#include <thread>

using namespace hh;

// a sample being loaded / analysed (shared with the worker thread, which may outlive the module)
struct Loader {
	std::atomic<ChopSet*> done{nullptr};
	std::atomic<bool> busy{false};
	std::mutex m;
	std::string err;    // under m
	std::string status; // under m: what happened last (shown when there is no sample)
	bool keepPattern = false;
	bool keepMove = false; // WARP: the MOVE offsets stay
	// a cut edited by hand in the waveform window (2.6.0): what happened to the chops, for the pattern's pad numbers
	enum { EDIT_NONE = -1, EDIT_MOVE, EDIT_DELETE, EDIT_INSERT, EDIT_RESTORE };
	int editKind = EDIT_NONE;
	int editIdx = -1; // DELETE: the chop that went (merged into the one before); INSERT: the new chop's number
	LoopFixInfo fix;      // under m: what LOOP FIX did to the break loaded last (GENRA CHOP BREAK, 2.22.0)
	void setFix(const LoopFixInfo& i) {
		std::lock_guard<std::mutex> lk(m);
		fix = i;
	}
	void say(const std::string& s, bool isErr) {
		std::lock_guard<std::mutex> lk(m);
		(isErr ? err : status) = s;
		if (isErr)
			status.clear();
		else
			err.clear();
		INFO("GENRA CHOP: %s", s.c_str());
	}
	~Loader() { delete done.exchange(nullptr); }
};

/** WARP as asked for: on, how (AUTO / BEATS / TONE), which stretcher, the tempo to warp to, x2 / /2 of the found one. */
struct WarpCfg {
	bool on = false;
	int mode = WARP_AUTO;
	int engine = hhw::ENGINE_RUBBER;
	float dst = 92.f;
	float mul = 1.f;
};

/** With WARP on: the warped set made from the original `src` (which it keeps); else nullptr. Worker thread. */
inline ChopSet* warped(std::shared_ptr<const ChopSet> src, const WarpCfg& w, std::string& err) {
	if (!w.on || !src || src->bpm <= 0.f || w.dst <= 0.f)
		return nullptr;
	double ratio = std::max(0.25, std::min(4.0, (double) src->bpm * w.mul / w.dst));
	int how = w.mode == WARP_AUTO ? autoWarp(*src) : w.mode;
	SampleData audio;
	if (how == WARP_BEATS)
		warpBeats(*src, ratio, audio);
	else if (!hhw::stretch(src->data, ratio, w.engine, audio, err))
		return nullptr;
	ChopSet* out = new ChopSet();
	makeWarped(*src, std::move(audio), ratio, how, *out);
	out->source = src;
	return out;
}

/** Cut and analyse `cs` (owned), then WARP it if asked; hands the result over (or says what went wrong). */
inline void finishSet(std::shared_ptr<Loader> L, ChopSet* cs, const WarpCfg& w) {
	std::string err;
	if (w.on) {
		std::shared_ptr<const ChopSet> src(cs);
		if (ChopSet* wcs = warped(src, w, err)) {
			delete L->done.exchange(wcs);
			L->say(string::f("warped x%.3f", wcs->warpRatio), false);
			return;
		}
		// WARP failed: the original after all
		ChopSet* copy = new ChopSet();
		copyAnalysis(*src, *copy);
		copy->data = src->data;
		delete L->done.exchange(copy);
		if (!err.empty())
			L->say("WARP: " + err, true);
		return;
	}
	delete L->done.exchange(cs);
}

/** A cut edited by hand: `starts` are the new cut points in the live set's audio. With WARP the original is cut along
 *  (at the same places / ratio), so warping again keeps the edit; BEATS is warped again from it (fast), TONE keeps
 *  its stretched audio and is only cut anew. */
inline void startEdit(std::shared_ptr<Loader> L, const ChopSet* from, std::vector<size_t> starts, int kind, int idx) {
	if (!from || L->busy)
		return;
	L->busy = true;
	L->keepPattern = true;
	L->keepMove = true;
	L->editKind = kind;
	L->editIdx = idx;
	// copied here (UI thread) while the live set cannot go away
	std::shared_ptr<const ChopSet> src = from->source;
	ChopSet* live = new ChopSet();
	copyAnalysis(*from, *live);
	live->data = from->data;
	live->warpRatio = from->warpRatio;
	live->warpHow = from->warpHow;
	std::thread([L, src, live, starts]() {
		ChopSet* out = live;
		if (src) {
			double r = live->warpRatio > 0.0 ? live->warpRatio : 1.0;
			ChopSet* ns = new ChopSet();
			copyAnalysis(*src, *ns);
			ns->data = src->data;
			std::vector<size_t> ss;
			for (size_t x : starts)
				ss.push_back((size_t) std::llround(x / r));
			recut(*ns, ss);
			std::shared_ptr<const ChopSet> nsp(ns);
			if (live->warpHow == WARP_BEATS) {
				SampleData audio;
				warpBeats(*nsp, r, audio);
				out = new ChopSet();
				makeWarped(*nsp, std::move(audio), r, WARP_BEATS, *out);
				delete live;
			}
			else {
				float bpm = live->bpm;
				recut(*live, starts);
				live->bpm = bpm;
			}
			out->source = nsp;
			out->warpRatio = r;
		}
		else
			recut(*out, starts);
		delete L->done.exchange(out);
		L->say(string::f("cut edited: %d chops", out->info.count), false);
		L->busy = false;
	}).detach();
}

/** LOOP FIX on the freshly read audio, if asked (worker thread); the Loader keeps what it did. */
inline void applyFix(std::shared_ptr<Loader> L, SampleData& d, bool on, const LoopFix& lf) {
	LoopFixInfo info;
	if (on && !loopFix(d, lf, info))
		L->say("LOOP FIX: no tempo found, the break stays as it is", true);
	L->setFix(info);
}

inline void startLoad(std::shared_ptr<Loader> L, std::string path, int mode, bool keepPattern, int count = DEFAULT_CHOPS,
                      WarpCfg w = WarpCfg(), bool fixOn = false, LoopFix lf = LoopFix()) {
	L->busy = true;
	L->keepPattern = keepPattern;
	L->keepMove = false;
	L->editKind = Loader::EDIT_NONE;
	L->say("loading " + path, false);
	std::thread([L, path, mode, count, w, fixOn, lf]() {
		ChopSet* cs = new ChopSet();
		std::string err;
		bool ok = false;
		try {
			std::vector<uint8_t> buf = system::readFile(path);
			L->say(string::f("read %d bytes", (int) buf.size()), false);
			ok = readWav(buf, cs->data, err);
			if (ok) {
				cs->data.path = path;
				cs->data.name = system::getStem(path);
				applyFix(L, cs->data, fixOn, lf);
				analyse(*cs, mode, count);
				L->say(string::f("analysed: %d chops, %.1f s, %.1f BPM", cs->info.count, cs->data.frames() / cs->data.sampleRate,
				                 cs->bpm),
				       false);
				if (cs->info.count <= 0) {
					ok = false;
					err = "no chops found";
				}
			}
			if (ok)
				finishSet(L, cs, w);
		}
		catch (Exception& e) {
			ok = false;
			err = e.what();
		}
		catch (std::exception& e) {
			ok = false;
			err = e.what();
		}
		catch (...) {
			ok = false;
			err = "unknown error";
		}
		if (!ok) {
			delete cs;
			L->say(err.empty() ? std::string("could not read the file") : err, true);
		}
		L->busy = false;
	}).detach();
}

/** Re-cut a loaded sample in another mode / into another number of chops (from its original audio, warped again
 *  if WARP is on). */
inline void startRecut(std::shared_ptr<Loader> L, const ChopSet* from, int mode, int count, WarpCfg w = WarpCfg()) {
	if (!from)
		return;
	L->busy = true;
	L->keepPattern = false;
	L->keepMove = false;
	L->editKind = Loader::EDIT_NONE;
	SampleData data = from->source ? from->source->data : from->data;
	std::thread([L, data, mode, count, w]() {
		ChopSet* cs = new ChopSet();
		cs->data = data;
		analyse(*cs, mode, count);
		finishSet(L, cs, w);
		L->busy = false;
	}).detach();
}

/** WARP turned on / off / changed: from the original (kept in a warped set, else a copy of the live one); the cut, the
 *  pattern and the MOVE offsets stay. */
inline void startWarp(std::shared_ptr<Loader> L, const ChopSet* from, WarpCfg w) {
	if (!from)
		return;
	std::shared_ptr<const ChopSet> src = from->source;
	if (!w.on && !src)
		return; // not warped, nothing to undo
	L->busy = true;
	L->keepPattern = true;
	L->keepMove = true;
	L->editKind = Loader::EDIT_NONE;
	ChopSet* copy = nullptr;
	if (!src) {
		// the live set, copied here (UI thread) while it cannot go away: its audio and what was found
		copy = new ChopSet();
		copyAnalysis(*from, *copy);
		copy->data = from->data;
	}
	std::thread([L, src, copy, w]() {
		std::shared_ptr<const ChopSet> s = src ? src : std::shared_ptr<const ChopSet>(copy);
		std::string err;
		ChopSet* out = w.on ? warped(s, w, err) : nullptr;
		if (!out) {
			// WARP off (or failed): the original again
			out = new ChopSet();
			copyAnalysis(*s, *out);
			out->data = s->data;
			if (!err.empty())
				L->say("WARP: " + err, true);
		}
		delete L->done.exchange(out);
		L->busy = false;
	}).detach();
}

// ---------------------------------------------------------------- a pattern in JSON (the module, ABLAUF's pads)
inline float jnum(json_t* a, size_t i) { return (float) json_number_value(json_array_get(a, i)); }
inline bool jbool(json_t* o, const char* k, bool d) {
	json_t* j = json_object_get(o, k);
	return j ? json_is_true(j) : d;
}
inline void patToJson(json_t* r, const Pattern& pat) {
	json_t* jd = json_array();
	for (int v = 0; v < DRUMS; v++)
		for (int s = 0; s < LEN; s++) {
			const Hit& h = pat.drum[v][s];
			if (h.vel > 0.f)
				json_array_append_new(jd, json_pack("[iiffffff]", v, s, h.vel, h.prio, h.off, (double) h.ratchet, h.chance,
				                                    (double) h.cond));
		}
	json_object_set_new(r, "drums", jd);
	auto notes = [&](const Note* ln) {
		json_t* a = json_array();
		for (int s = 0; s < LEN; s++)
			if (ln[s].pitch >= 0)
				json_array_append_new(a, json_pack("[iiffffbbff]", s, (int) ln[s].pitch, ln[s].len, ln[s].vel, ln[s].prio,
				                                   ln[s].off, ln[s].acc, ln[s].slide, ln[s].chance, (double) ln[s].cond));
		return a;
	};
	json_object_set_new(r, "bass", notes(pat.bass));
	json_object_set_new(r, "mel", notes(pat.mel));
	json_t* jpad = json_array();
	for (int s = 0; s < LEN; s++) {
		const PadEv& e = pat.pad[s];
		if (e.pitch[0] >= 0)
			json_array_append_new(jpad, json_pack("[iiiiifffffff]", s, (int) e.pitch[0], (int) e.pitch[1], (int) e.pitch[2],
			                                      (int) e.pitch[3], e.len, e.vel, e.prio, e.off, e.mod, e.chance, (double) e.cond));
	}
	json_object_set_new(r, "padEvents", jpad);
	json_t* jc = json_array();
	for (int s = 0; s < LEN; s++) {
		const ChopEv& e = pat.chop[s];
		if (e.pad >= 0)
			json_array_append_new(jc, json_pack("[iifffiiifff]", s, (int) e.pad, e.len, e.vel, e.off, (int) e.pitch,
			                                    e.rev ? 1 : 0, (int) e.ratchet, e.prio, e.chance, (double) e.cond));
	}
	json_object_set_new(r, "chops", jc);
	json_t* jb = json_array();
	for (int b = 0; b < BARS; b++)
		json_array_append_new(jb, json_pack("[ii]", pat.bar[b].root, pat.bar[b].quality));
	json_object_set_new(r, "bars", jb);
	json_t* jt = json_array();
	for (int t = 0; t < NUM_TRACKS; t++)
		json_array_append_new(jt, json_pack("[ifb]", (int) pat.lenTrack[t], pat.swTrack[t], pat.edited[t]));
	json_object_set_new(r, "trackSettings", jt);
	json_t* jv = json_array();
	for (int v = 0; v < DRUMS; v++)
		json_array_append_new(jv, json_pack("[if]", (int) pat.lenDrum[v], pat.swDrum[v]));
	json_object_set_new(r, "voiceSettings", jv);
	json_object_set_new(r, "chordFollow", json_boolean(pat.chordFollow));
	json_object_set_new(r, "loop", json_boolean(pat.loop));
}
inline void patFromJson(json_t* r, Pattern& pat) {
	auto num = jnum;
	auto getb = jbool;
	{
		pat.clear();
		json_t* a = json_object_get(r, "drums");
		for (size_t i = 0; i < json_array_size(a); i++) {
			json_t* o = json_array_get(a, i);
			int v = (int) num(o, 0), s = (int) num(o, 1);
			if (v < 0 || v >= DRUMS || s < 0 || s >= LEN)
				continue;
			Hit& h = pat.drum[v][s];
			h.vel = num(o, 2), h.prio = num(o, 3), h.off = num(o, 4), h.ratchet = (uint8_t) clamp((int) num(o, 5), 1, 8);
			if (json_array_size(o) >= 8)
				h.chance = num(o, 6), h.cond = (uint8_t) num(o, 7);
		}
		auto notes = [&](const char* key, Note* ln) {
			json_t* a = json_object_get(r, key);
			for (size_t i = 0; i < json_array_size(a); i++) {
				json_t* o = json_array_get(a, i);
				int s = (int) num(o, 0);
				if (s < 0 || s >= LEN)
					continue;
				Note& n = ln[s];
				n.pitch = (int8_t) clamp((int) num(o, 1), 0, 127);
				n.len = num(o, 2), n.vel = num(o, 3), n.prio = num(o, 4), n.off = num(o, 5);
				n.acc = json_is_true(json_array_get(o, 6));
				n.slide = json_is_true(json_array_get(o, 7));
				if (json_array_size(o) >= 10)
					n.chance = num(o, 8), n.cond = (uint8_t) num(o, 9);
			}
		};
		notes("bass", pat.bass);
		notes("mel", pat.mel);
		a = json_object_get(r, "padEvents");
		for (size_t i = 0; i < json_array_size(a); i++) {
			json_t* o = json_array_get(a, i);
			int s = (int) num(o, 0);
			if (s < 0 || s >= LEN)
				continue;
			PadEv& e = pat.pad[s];
			for (int k = 0; k < PAD_VOICES; k++)
				e.pitch[k] = (int8_t) clamp((int) num(o, 1 + k), -1, 127);
			e.len = num(o, 5), e.vel = num(o, 6), e.prio = num(o, 7), e.off = num(o, 8), e.mod = num(o, 9);
			if (json_array_size(o) >= 12)
				e.chance = num(o, 10), e.cond = (uint8_t) num(o, 11);
		}
		a = json_object_get(r, "chops");
		for (size_t i = 0; i < json_array_size(a); i++) {
			json_t* o = json_array_get(a, i);
			int s = (int) num(o, 0);
			if (s < 0 || s >= LEN)
				continue;
			ChopEv& e = pat.chop[s];
			e.pad = (int8_t) clamp((int) num(o, 1), 0, PADS - 1);
			e.len = num(o, 2), e.vel = num(o, 3), e.off = num(o, 4);
			e.pitch = (int8_t) num(o, 5);
			e.rev = num(o, 6) != 0.f;
			e.ratchet = (uint8_t) clamp((int) num(o, 7), 1, 8);
			e.prio = num(o, 8);
			if (json_array_size(o) >= 11)
				e.chance = num(o, 9), e.cond = (uint8_t) num(o, 10);
		}
		a = json_object_get(r, "bars");
		for (size_t i = 0; i < json_array_size(a) && i < (size_t) BARS; i++) {
			json_t* o = json_array_get(a, i);
			pat.bar[i].root = (int) num(o, 0);
			pat.bar[i].quality = (int) num(o, 1);
		}
		a = json_object_get(r, "trackSettings");
		for (size_t i = 0; i < json_array_size(a) && i < (size_t) NUM_TRACKS; i++) {
			json_t* o = json_array_get(a, i);
			pat.lenTrack[i] = (uint8_t) clamp((int) num(o, 0), 0, LEN);
			pat.swTrack[i] = num(o, 1);
			pat.edited[i] = json_is_true(json_array_get(o, 2));
		}
		a = json_object_get(r, "voiceSettings");
		for (size_t i = 0; i < json_array_size(a) && i < (size_t) DRUMS; i++) {
			json_t* o = json_array_get(a, i);
			pat.lenDrum[i] = (uint8_t) clamp((int) num(o, 0), 0, LEN);
			pat.swDrum[i] = num(o, 1);
		}
		pat.chordFollow = getb(r, "chordFollow", true);
		pat.loop = getb(r, "loop", false);
	}
}

// ---------------------------------------------------------------- a voice playing a part of a sample
struct SVoice {
	const ChopSet* cs = nullptr;
	double pos = 0.0, inc = 1.0;
	double a = 0.0, b = 0.0; // the chop's frames
	bool rev = false, active = false;
	float gain = 1.f, env = 0.f, envTarget = 1.f, envStep = 0.f;
	int remain = 0; // samples until it lets go (-1: to the end of the chop)
	void start(const ChopSet* c, int pad, float vel, int semis, bool reverse, float engineSr, int lenSamples) {
		startRange(c, (double) c->start[pad], (double) c->end[pad], vel, semis, reverse, engineSr, lenSamples);
	}
	/** Any part of the sample (SAMPLE plays it all). */
	void startRange(const ChopSet* c, double from, double to, float vel, int semis, bool reverse, float engineSr, int lenSamples) {
		cs = c;
		a = from;
		b = to;
		inc = std::pow(2.0, semis / 12.0) * c->data.sampleRate / engineSr;
		rev = reverse;
		pos = rev ? b - 2.0 : a;
		gain = vel;
		env = 0.f;
		envTarget = 1.f;
		envStep = 1.f / (0.001f * engineSr);
		remain = lenSamples;
		active = true;
	}
	void release(float engineSr) {
		envTarget = 0.f;
		envStep = 1.f / (0.004f * engineSr);
	}
	void next(float sr, float& L, float& R) {
		if (!active)
			return;
		if (remain > 0 && --remain == 0)
			release(sr);
		double p = pos;
		if (p < a || p >= b - 1.0) {
			active = false;
			return;
		}
		size_t i0 = (size_t) p;
		float fr = (float) (p - i0);
		const std::vector<float>& l = cs->data.L;
		const std::vector<float>& r = cs->data.R.empty() ? cs->data.L : cs->data.R;
		float yl = l[i0] + (l[i0 + 1] - l[i0]) * fr;
		float yr = r[i0] + (r[i0 + 1] - r[i0]) * fr;
		if (env < envTarget)
			env = std::min(envTarget, env + envStep);
		else if (env > envTarget)
			env = std::max(envTarget, env - envStep);
		// the last 5 ms of the chop fade (2.7.0, was 3 ms; a quarter of a very short chop), so a cut never clicks
		double left = rev ? (p - a) : (b - p);
		double fadeLen = std::max(8.0, std::min(0.005 * cs->data.sampleRate, (b - a) * 0.25));
		float tail = (float) std::min(1.0, left / fadeLen);
		float g = gain * env * tail;
		L += yl * g;
		R += yr * g;
		pos += rev ? -inc : inc;
		if (envTarget == 0.f && env <= 0.f)
			active = false;
	}
};

// ---------------------------------------------------------------- what waits to be played (with swing and timing)
struct Pending {
	int delay = 0;
	int kind = 0; // 0 drum, 1 bass, 2 mel, 3 pad, 4 chop
	int idx = 0;  // drum voice
	int step = 0; // the step in the rendered pattern
	int sub = 0, subs = 1; // a roll's hit
};

struct Gate {
	int left = 0; // samples
	float v = 0.f;
};

/** GENRA CHOP's own order of the drum outputs (and of the drum rows in CHOP GRID): position -> voice. Only GENRA
 *  CHOP; inside, the voices keep GENRA's order (the styles, the patterns, MIDI). */
static const int DRUM_AT[DRUMS] = {KICK, SNARE, CH, OH, CLAP, RIM, TOM, PERC};
inline int drumPos(int voice) {
	for (int i = 0; i < DRUMS; i++)
		if (DRUM_AT[i] == voice)
			return i;
	return voice;
}

struct GenraChop;
// the SONG page (Umbau 2026): ABLAUF's engine, owned by GENRA CHOP (ChopAblauf.cpp)
struct ChopAblauf;
ChopAblauf* songNew(GenraChop* host);
void songDelete(ChopAblauf* s);
void songProcess(ChopAblauf* s, GenraChop* host, const engine::Module::ProcessArgs& args);
void songToggleLoop(ChopAblauf* s); // SONG LOOP from MIDI-MAP (2.10.0)
/** The page SONG's state for the controller's lights (2.12.0): bank 0..3, SONG mode, loop, the pad playing (in the
 *  bank, -1: none) and which of the bank's 16 pads hold a pattern (bit per pad). Audio thread (try_lock). */
void songLeds(ChopAblauf* s, int* bank, bool* songMode, bool* loop, int* playing, uint32_t* used);
/** The bank's 16 pattern pads: -2 empty, -1 an original, 0..5 the part (MAP-X's Minis; false: editing, keep the last). */
bool songPadParts(ChopAblauf* s, int8_t out[16]);
/** 2.14.0, the display's song strip (UI thread): the song list's rows (part, -1: an original pattern; bars), the row
 *  playing (-1: none), the bar in it, whether the song plays (SONG mode). */
struct SongStrip {
	std::vector<int> part, bars;
	int cur = -1, bar = 0;
	bool playing = false;
};
void songStrip(ChopAblauf* s, SongStrip& out);
/** 2.14.0: a click on the strip: the song from this row (at once when stopped, else from the next bar). */
void songJumpRow(ChopAblauf* s, int row);
json_t* songToJson(ChopAblauf* s);
void songFromJson(ChopAblauf* s, json_t* j);
// every GENRA CHOP alive (GENRA CHOP ABLAUF checks its host here; the epoch changes when one goes)
struct ChopRegistry {
	std::mutex m;
	std::vector<GenraChop*> all;
	std::atomic<uint32_t> epoch{0};
	static ChopRegistry& get() {
		static ChopRegistry r;
		return r;
	}
	void add(GenraChop* c) {
		std::lock_guard<std::mutex> lk(m);
		all.push_back(c);
	}
	void remove(GenraChop* c) {
		std::lock_guard<std::mutex> lk(m);
		all.erase(std::remove(all.begin(), all.end(), c), all.end());
		epoch++;
	}
	bool alive(GenraChop* c) {
		std::lock_guard<std::mutex> lk(m);
		return std::find(all.begin(), all.end(), c) != all.end();
	}
};

struct GenraChop : Module {
	enum ParamId {
		BPM_PARAM,
		SWING_PARAM,
		VOL_PARAM,
		BRK_PARAM,
		MUTATE_PARAM,
		PITCH_PARAM,
		CHOPS_PARAM, // how many chops (4..64); was DUST
		ENUMS(DENS_PARAM, 4),
		ENUMS(TK2_PARAM, 4), // CHOP (drums, melody, pads), OCT (bass)
		MOVE_PARAM,          // the start of the chop last played by hand (ms)
		NUM_PARAMS,
		// 2.8: MIDI-MAP of the buttons and fields (GenraChop.cpp: MAP_BTNS, MAP_FLDS), after the knobs
		BTN_PARAM = NUM_PARAMS,
		FLD_PARAM = BTN_PARAM + 27,
		MAP_END = FLD_PARAM + 11,
		// Umbau 2026: the pages MAIN | SONG and the SONG page (ABLAUF): its buttons and fields (as ABLAUF's, for
		// MIDI-MAP), PATT / SONG, the 16 pattern pads of the bank, the song list's row and GO
		PAGE_PARAM = MAP_END,
		SBTN_PARAM,
		SFLD_PARAM = SBTN_PARAM + 19,
		SMODE_PARAM = SFLD_PARAM + 1,
		SPAD_PARAM,
		SROW_PARAM = SPAD_PARAM + 16,
		SGO_PARAM,
		SONG_END,
		// 2.10.0 (Launchpad X, same pads as GENRA TECHNO): MUTE and LOCK per track (DRUMS, BASS, MELODY, PADS, CHOP; the
		// param is the state), NEW CHOP, LOCK ALL, SONG LOOP (buttons, read here in the audio thread)
		MUTE_PARAM = SONG_END,
		MUTE_PARAM_LAST = MUTE_PARAM + 4,
		ENUMS(TLOCK_PARAM, 5),
		NEWCHOP_PARAM,
		LOCKALL_PARAM,
		SLOOP_PARAM,
		// 2.11.0: MOTIV in place of the melody's mode (its DENS stays DENS_PARAM + T_MEL, its MIDI chop TK2_PARAM + T_MEL)
		MOTIV_VARY_PARAM,
		MOTIV_RANGE_PARAM,
		MOTIV_OCT_PARAM,
		// 2.15.0: BARS, the pattern's length (0: 1 bar, 0.5: 2, 1: 4 – a field, also by MIDI-MAP)
		BARS_PARAM,
		// 2.22.0 (8 Dec 2026): the SONG page's UNDO PART and CLEAR SONG (buttons for MIDI-MAP, no keys on the panel)
		UPART_PARAM,
		CSONG_PARAM,
		ALL_PARAMS
	};
	enum InputId { CLK_INPUT, RST_INPUT, RUN_INPUT, NEW_INPUT, ROWCV_INPUT, PADCV_INPUT, NEXT_INPUT, PREV_INPUT, NUM_INPUTS };
	enum OutputId {
		ENUMS(DRUM_OUTPUT, 8),
		ENUMS(BASS_OUTPUT, 5),
		ENUMS(MEL_OUTPUT, 5),
		ENUMS(PAD_OUTPUT, 4),
		CHOP_L_OUTPUT,
		CHOP_R_OUTPUT,
		BRK_L_OUTPUT,
		BRK_R_OUTPUT,
		CLK_OUTPUT,
		RST_OUTPUT,
		BAR_OUTPUT,
		END_OUTPUT, // the SONG page (Umbau 2026)
		ROW_OUTPUT,
		NUM_OUTPUTS
	};
	// 2.12.0: states for the controller's lights (MAP-X sends them to the Launchpad X; no light on the panel)
	enum LightId {
		RUN_LIGHT,     // running
		LOCKCH_LIGHT,  // LOCK (the chords)
		REC_LIGHT,
		PAGE_LIGHT,    // the page SONG shows
		SMODE_LIGHT,   // the page SONG in SONG mode (else PATT)
		SLOOP_LIGHT,   // the song loops
		ENUMS(SBANK_LIGHT, 4),  // the bank of the page SONG
		ENUMS(SPAD_LIGHT, 16),  // the pattern pads of that bank: 1 plays, 0.5 holds a pattern, 0 empty
		ENUMS(MUTE_LIGHT, 5),
		ENUMS(TLOCK_LIGHT, 5),
		LOCKALL_LIGHT, // all five locked
		NUM_LIGHTS
	};
	ChopAblauf* song = nullptr; // the SONG page's engine

	// ---- state (saved)
	Settings set;
	Pattern pat;
	PadSet pads[PADS];
	int chopMode = CM_TRANSIENT;
	bool newDetect = true; // 2.16.0: the new transient detection (old patches: false, see dataFromJson)
	int modeArg() const { return chopMode | (newDetect ? CM_NEW_DETECT : 0); }
	bool lockChords = false;
	int clockDiv = 1; // clock pulses per 16th: 1, 6 (24 PPQN), 12 (48 PPQN)
	bool bakeChops = false; // SAVE writes the chops with their pitch and direction
	std::string samplePath;

	// ---- the sample (the break has its own module since 2.7.0: GENRA CHOP BREAK)
	std::shared_ptr<Loader> loader = std::make_shared<Loader>();
	ChopSet* chops = nullptr; // the audio thread's (swapped in process())
	std::atomic<ChopSet*> trash[4];                        // old sets, deleted by the UI
	std::atomic<ChopSet*> incoming{nullptr};               // handed over by the UI
	std::atomic<bool> taken{false};                        // the audio thread took a new sample (for the log)
	void toTrash(ChopSet* c) {
		if (!c)
			return;
		for (auto& t : trash) {
			ChopSet* none = nullptr;
			if (t.compare_exchange_strong(none, c))
				return;
		}
		// all four full (the UI is not running?): keep it, a small leak is better than a crash
	}
	std::atomic<const ChopSet*> uiChops{nullptr}; // for the panel (deleted only via trash, after the UI let go)

	// ---- playing
	Render ren;
	Knobs knobs;
	bool dirty = true;
	std::atomic<bool> running{false};
	std::atomic<int> reqJump{-1};    // GENRA CHOP ABLAUF: the next tick plays this step (a new song row starts at 0)
	std::atomic<int8_t> padPartPub[16]; // the page SONG's pads of the bank shown: -2 empty, -1 original, 0..5 part (for MAP-X)
	std::atomic<int> songPart{-1};   // GENRA CHOP ABLAUF: the part playing (for the display), -1: none
	std::atomic<int> step{-1};
	float phase = 0.f, stepPeriod = 5000.f, sinceTick = 0.f;
	float clockGap = 0.f;
	int clockCount = 0;
	dsp::SchmittTrigger clkTrig, rstTrig, newTrig;
	Pending pend[256];
	int nPend = 0;
	Gate drumGate[DRUMS];
	Gate bassGate, melGate, padGate[PAD_VOICES];
	float bassV = 0.f, melV = 0.f, padV[PAD_VOICES] = {}, bassVel = 0.f, melVel = 0.f, padVel = 0.f;
	float bassTarget = 0.f, melTarget = 0.f; // slides glide to these
	bool bassAcc = false, melAcc = false, bassSlide = false, melSlide = false;
	float padMod = 0.f, padModInc = 0.f;
	SVoice cv[2];
	int cvNext = 0;
	// ---- GENRA CHOP BREAK (2.7.0) next to it: it reads the drum hits here and may play instead of the kit
	std::atomic<uint32_t> hitCount[DRUMS];   // +1 per drum hit (by voice, GENRA's order)
	std::atomic<float> hitVel[DRUMS];
	std::atomic<int> hitStep[DRUMS];         // the step it came on
	std::atomic<uint32_t> newAllCount{0};    // +1 per NEW ALL (and new style): the break rolls along
	std::atomic<uint32_t> brkReplace{0};     // bit per voice: the break plays it, the kit's trigger stays silent
	std::atomic<uint32_t> brkBeat{0};        // the break's heartbeat (it stops: the kit plays again)
	uint32_t brkBeatSeen = 0;
	int brkStale = 0;
	std::atomic<float> brkMixL{0.f}, brkMixR{0.f}; // the break's mix (for CHOP FX: "CHOP + BREAK")
	float rootPhase = 0.f;
	std::atomic<bool> rootHeld{false};
	// CLEAR: pressed alone = the whole chop pattern, held + a pad = only that pad's hits
	std::atomic<bool> clearHeld{false}, clearUsed{false};
	std::atomic<uint64_t> reqClearPads{0}; // bit per pad
	std::atomic<bool> reqClearAll{false};
	std::atomic<int> bank{0}; // the pads on the panel: bank A-D (16 each)
	int cutCount = DEFAULT_CHOPS; // UI thread: the CHOPS the sample was last cut into
	// WARP (saved; the panel starts the work, see GenraChop.cpp)
	bool warpOn = false;
	int warpMode = WARP_AUTO, warpEngine = hhw::ENGINE_RUBBER;
	float warpMul = 1.f;   // x2 / /2 on the tempo found
	float warpFor = 0.f;   // UI: the tempo the set was warped to
	// SAMPLE: the whole sample, from the start (the audio thread plays it; posPub for the line in the waveform)
	std::atomic<int> reqSample{0}; // 1 start, 2 stop
	std::atomic<bool> samplePlaying{false};
	std::atomic<float> samplePos{-1.f};
	SVoice sv;
	// LOOP (from 2.5.0): the whole sample loops in time, restarted on the first step of every LOOP length; the
	// pattern says whether it is on (pat.loop, so ABLAUF's pads keep it), the length is the module's (0: AUTO)
	int loopBars = 0;                    // saved: 0 AUTO, else 1, 2, 4, 8, 16
	std::atomic<int> reqLoop{0};         // from the panel: 1 on, 2 off
	int loopWant = 0;                    // 2.7.0: LOOP switched while playing waits for the end of the pattern
	std::atomic<int> loopPendPub{0};     // for the panel: 1 waits to go on, 2 waits to go off (blinks)
	std::atomic<bool> loopPub{false};    // for the panel: LOOP is on
	std::atomic<int> loopBarsPub{0};     // for the panel: the length playing (bars)
	SVoice lv[2];
	int lvNext = 0;
	long loopStep = -1;                  // steps since PLAY (or the last jump), for the LOOP length
	const ChopSet* lvSet = nullptr;
	/** The LOOP length in bars: as set, or AUTO from the sample's length at the tempo playing (1, 2, 4, 8 or 16). */
	int loopBarsNow(float sr) const {
		if (loopBars > 0)
			return loopBars;
		if (!chops || chops->data.sampleRate <= 0.f || stepPeriod <= 0.f)
			return 4;
		double secs = chops->data.frames() / (double) chops->data.sampleRate;
		double bars = secs * sr / stepPeriod / STEPS;
		int b = 1 << (int) std::lround(std::log2(std::max(0.5, bars)));
		return std::max(1, std::min(16, b));
	}
	/** LOOP on the tick of a step: start (or restart) the loop where it belongs, keep its speed on the tempo. */
	void loopTick(float sr) {
		loopBarsPub = loopBarsNow(sr);
		if (!pat.loop || !chops || !chops->data.frames() || muted(T_CHOP)) {
			for (SVoice& v : lv)
				if (v.active)
					v.release(sr);
			return;
		}
		int N = loopBarsPub.load() * STEPS;
		double frames = (double) chops->data.frames();
		double inc = frames / (N * (double) stepPeriod); // exactly N bars long, whatever the tempo
		long pos = loopStep < 0 ? 0 : loopStep % N;
		SVoice& cur = lv[(lvNext + 1) % 2];
		if (pos == 0 || !cur.active || lvSet != chops) {
			// a fresh start: the voice before fades out (no click), the new one starts where the loop is now
			for (SVoice& v : lv)
				if (v.active)
					v.release(sr);
			SVoice& v = lv[lvNext];
			lvNext = (lvNext + 1) % 2;
			v.startRange(chops, 0.0, frames, 1.f, 0, false, sr, -1);
			v.pos = frames * pos / N;
			v.inc = inc;
			lvSet = chops;
		}
		else
			cur.inc = inc;
	}
	// CLEAR per track (bit per track), NEW ALL from the jack (the panel cuts the sample fresh)
	std::atomic<int> reqClearTrack{0};
	std::atomic<bool> freshReq{false};
	// MOVE: per pad, how far its start is moved (ms); the cut as analysed is kept to move from
	float moveMs[PADS] = {};
	size_t baseStart[PADS] = {}, baseEnd[PADS] = {};
	std::atomic<int> selPad{-1}; // the pad last hit by hand (mouse, MIDI): MOVE works on it
	int moveSel = -2;
	float moveIdle = 0.f;        // samples since MOVE last turned (a new turn = a new undo step)
	bool moveLoad = false;       // offsets from the patch wait for the sample
	int clkOutLeft = 0, rstOutLeft = 0, barOutLeft = 0;

	// ---- from the panel (UI thread) to the audio thread
	// 2.34.0: Follow KISTE (right-click): 0 off, 1 LOOP + HARMONY (each new loop as the sample), 2 HARMONY (its key:
	// bass, melody and pads anew; the chops stay)
	int followKiste = 0;
	uint64_t kisteLoopSeen = 0, kisteFileSeen = 0; // UI thread
	std::atomic<int> kisteKey{-1};               // UI -> audio: the key to take (0..23), then bass, melody, pads anew
	std::atomic<int> reqNew{0};       // bit per track, bit 5: all
	std::atomic<bool> reqUndo{false}, reqStyle{false}, reqRender{false}, reqKill{false};
	bool wasRunning = false;
	std::atomic<int> padQ[32];
	std::atomic<int> padQw{0};
	int padQr = 0;
	std::atomic<bool> rec{false};
	bool recUndone = false;
	std::atomic<int> lastPad{-1};
	std::atomic<uint32_t> lastPadTick{0};
	std::atomic<uint32_t> chopHits{0}; // every chop played (the BLANK panel blinks with it, 2.13.0)
	// 2.14.0: the display's track lanes: per track the 16 steps of the bar that plays (bit per step), the step
	std::atomic<uint16_t> laneBits[NUM_TRACKS];
	std::atomic<int> laneStep{-1};
	uint32_t tick = 0;
	midi::InputQueue midiIn;
	// MIDI learn: the controllers (read by the panel, see MidiLearn.hpp); notes learned as controls skip the pads
	ml::CtrlIn ctrl[ml::CTRLS];
	std::atomic<uint32_t> takenNotes[4];

	// undo: the patterns (and the MOVE offsets) before the last NEWs, CLEARs, recordings, moves
	struct UndoStep {
		Pattern pat;
		float move[PADS];
		PadSet pads[PADS];
		// the cut as it was (2.6.0: edited by hand in the waveform window); valid while cutEpoch is the same
		uint32_t cutEpoch = 0;
		int cutN = 0;
		size_t cut[PADS] = {};
	};
	uint32_t cutEpoch = 1;            // +1 with every set that is not a hand edit (load, re-cut, WARP)
	std::mutex restoreM;              // UNDO of a hand edit: the cut to go back to (the panel starts the job)
	std::vector<size_t> restoreCut;   // under restoreM
	std::atomic<bool> restoreReq{false};
	std::vector<UndoStep> undo;
	int undoN = 0, undoTop = 0;
	std::atomic<int> undoCount{0};

	GenraChop() {
		for (auto& x : padPartPub)
			x.store(-2);
		for (auto& b : laneBits)
			b = 0;
		config(ALL_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		{
			static const char* TN[5] = {"Drums", "Bass", "Melody", "Pads", "Chop"};
			for (int t = 0; t < 5; t++) {
				configSwitch(MUTE_PARAM + t, 0.f, 1.f, 0.f, string::f("Mute %s", TN[t]), {"Off", "On"});
				paramQuantities[MUTE_PARAM + t]->randomizeEnabled = false;
				configSwitch(TLOCK_PARAM + t, 0.f, 1.f, 0.f, string::f("Lock %s (NEW ALL and a new style leave it)", TN[t]), {"Off", "On"});
				paramQuantities[TLOCK_PARAM + t]->randomizeEnabled = false;
			}
			configButton(NEWCHOP_PARAM, "NEW CHOP (the chop track anew)");
			configButton(LOCKALL_PARAM, "LOCK ALL (all five tracks; again: all free)");
			configButton(SLOOP_PARAM, "SONG LOOP (the song loops)");
			configParam(MOTIV_VARY_PARAM, 0.f, 1.f, 0.5f, "MOTIV vary (answer and sequence leave the motif)", "%", 0.f, 100.f);
			configParam(MOTIV_RANGE_PARAM, 0.f, 1.f, 0.5f, "MOTIV range", "%", 0.f, 100.f);
			configParam(MOTIV_OCT_PARAM, -2.f, 2.f, 0.f, "MOTIV octave")->snapEnabled = true;
			configSwitch(BARS_PARAM, 0.f, 1.f, 1.f, "Pattern length (BARS)", {"1 bar", "", "2 bars", "", "4 bars"});
			paramQuantities[BARS_PARAM]->snapEnabled = false;
			paramQuantities[BARS_PARAM]->randomizeEnabled = false;
			configButton(UPART_PARAM, "UNDO PART (the pad the last part button made is empty again, 6 steps)");
			configButton(CSONG_PARAM, "CLEAR SONG (all pads and the song list empty; UNDO brings them back)");
			for (int i : {NEWCHOP_PARAM, LOCKALL_PARAM, SLOOP_PARAM, UPART_PARAM, CSONG_PARAM})
				paramQuantities[i]->randomizeEnabled = false;
		}
		configSwitch(PAGE_PARAM, 0.f, 1.f, 0.f, "Page", {"MAIN", "SONG"});
		paramQuantities[PAGE_PARAM]->randomizeEnabled = false;
		for (int i = 0; i < 19; i++) {
			configButton(SBTN_PARAM + i, string::f("SONG button %d (for MIDI-MAP)", i + 1));
			paramQuantities[SBTN_PARAM + i]->randomizeEnabled = false;
		}
		configParam(SFLD_PARAM, 0.f, 1.f, 0.f, "SONG FORM select (for MIDI-MAP: a knob goes through the list)", " %", 0.f, 100.f);
		paramQuantities[SFLD_PARAM]->randomizeEnabled = false;
		paramQuantities[SFLD_PARAM]->resetEnabled = false;
		configSwitch(SMODE_PARAM, 0.f, 1.f, 0.f, "PATT / SONG", {"PATT", "SONG"});
		paramQuantities[SMODE_PARAM]->randomizeEnabled = false;
		for (int i = 0; i < 16; i++) {
			configButton(SPAD_PARAM + i, string::f("Pattern pad %d of the bank (SONG page; MIDI-MAP can press it)", i + 1));
			paramQuantities[SPAD_PARAM + i]->randomizeEnabled = false;
		}
		configParam(SROW_PARAM, 0.f, 1.f, 0.f, "Song row (picks a row of the song list)", " %", 0.f, 100.f);
		paramQuantities[SROW_PARAM]->randomizeEnabled = false;
		paramQuantities[SROW_PARAM]->resetEnabled = false;
		configButton(SGO_PARAM, "Song: play from the row picked");
		paramQuantities[SGO_PARAM]->randomizeEnabled = false;
		configInput(ROWCV_INPUT, "Song row CV (0-10 V over the song list, from the next bar)");
		configInput(PADCV_INPUT, "Pattern pad CV (0-10 V over the 64 pads, at the end of the pattern)");
		configInput(NEXT_INPUT, "Next (song row at the next bar / pad at the end of the pattern)");
		configInput(PREV_INPUT, "Previous (song row / pad)");
		configOutput(END_OUTPUT, "End of the song (trigger)");
		configOutput(ROW_OUTPUT, "New song row (trigger)");
		configMapCtls(this, BTN_PARAM, 27, FLD_PARAM, 11);
		configParam(BPM_PARAM, 50.f, 200.f, 92.f, "Tempo", " BPM")->snapEnabled = true;
		configParam(SWING_PARAM, 50.f, 75.f, 58.f, "Swing", "%");
		configParam(VOL_PARAM, 0.f, 1.f, 0.8f, "Chop level", "%", 0.f, 100.f);
		configParam(BRK_PARAM, 0.f, 1.f, 0.8f, "Break level (unused since 2.7.0: GENRA CHOP BREAK)", "%", 0.f, 100.f);
		configParam(MUTATE_PARAM, 0.f, 1.f, 0.f, "Mutate (chops changed every 4 bars)", "%", 0.f, 100.f);
		configParam(PITCH_PARAM, -12.f, 12.f, 0.f, "Pitch of all chops, bass, melody and pads", " semitones")->snapEnabled = true;
		configParam(CHOPS_PARAM, (float) MIN_CHOPS, (float) PADS, (float) DEFAULT_CHOPS, "Chops (how many the sample is cut into)")
		    ->snapEnabled = true;
		configParam(MOVE_PARAM, -250.f, 250.f, 0.f, "Move the start of the chop last played (hit a pad first)", " ms");
		const char* TN[4] = {"Drums", "Bass", "MOTIV", "Pads"}; // 2.11.0: the melody is MOTIV
		for (int t = 0; t < 4; t++) {
			configParam(DENS_PARAM + t, 0.f, 1.f, 0.5f, string::f("%s density", TN[t]), "%", 0.f, 100.f);
			if (t == 1)
				configParam(TK2_PARAM + t, -2.f, 2.f, 0.f, "Bass octave")->snapEnabled = true;
			else
				configParam(TK2_PARAM + t, 0.f, 1.f, 0.f, string::f("%s MIDI chop", TN[t]), "%", 0.f, 100.f);
		}
		configInput(CLK_INPUT, "Clock (16ths; 24 / 48 PPQN in the menu)");
		configInput(RST_INPUT, "Reset");
		configInput(RUN_INPUT, "Run (gate)");
		configInput(NEW_INPUT, "New all (trigger)");
		const char* DN[8] = {"Kick", "Snare", "Clap", "Rim", "Closed hat", "Open hat", "Tom", "Perc"}; // by voice
		for (int i = 0; i < 8; i++)
			configOutput(DRUM_OUTPUT + i, string::f("%s trigger (voltage = velocity)", DN[DRUM_AT[i]]));
		const char* NL[5] = {"V/OCT", "Gate", "Velocity", "Accent", "Slide"};
		for (int i = 0; i < 5; i++) {
			configOutput(BASS_OUTPUT + i, string::f("Bass %s", NL[i]));
			configOutput(MEL_OUTPUT + i, string::f("Melody %s", NL[i]));
		}
		configOutput(PAD_OUTPUT + 0, "Pads V/OCT (poly 4)");
		configOutput(PAD_OUTPUT + 1, "Pads gate (poly 4)");
		configOutput(PAD_OUTPUT + 2, "Pads velocity");
		configOutput(PAD_OUTPUT + 3, "Pads mod (swell)");
		configOutput(CHOP_L_OUTPUT, "Chop left");
		configOutput(CHOP_R_OUTPUT, "Chop right");
		configOutput(BRK_L_OUTPUT, "GENRA CHOP BREAK left (no jack since 2.7.0)");
		configOutput(BRK_R_OUTPUT, "GENRA CHOP BREAK right (no jack since 2.7.0)");
		configOutput(CLK_OUTPUT, "Clock (16ths)");
		configOutput(RST_OUTPUT, "Reset");
		configOutput(BAR_OUTPUT, "Bar (trigger on every bar's one)");
		undo.resize(8);
		for (auto& t : trash)
			t = nullptr;
		for (auto& q : liveQ)
			q = 0;
		for (auto& q : padQ)
			q = -1;
		for (auto& t : takenNotes)
			t = 0;
		for (int v = 0; v < DRUMS; v++) {
			hitCount[v] = 0;
			hitVel[v] = 0.f;
			hitStep[v] = 0;
		}
		set.style = 5;
		applyStyleDefaults();
		syncMotiv();
		generate(pat, -1, set, SampleInfo(), pads, random::u32(), false, 92.f);
		ChopRegistry::get().add(this);
		{
			genralink::GenraInfo gi;
			gi.followPub = &followPub[0][0][0];
			gi.outputs = FOLLOW_OUTS;
			gi.stepPeriod = &stepPeriod;
			gi.song = &songPub;
			genralink::hub().addGenra(this, gi);
		}
		song = songNew(this);
	}

	~GenraChop() {
		songDelete(song);
		genralink::hub().gone(this);
		ChopRegistry::get().remove(this);
		delete chops;
		for (auto& t : trash)
			delete t.exchange(nullptr);
		delete incoming.exchange(nullptr);
	}

	const Style& style() const { return STYLES[clamp(set.style, 0, NUM_STYLES - 1)]; }
	/** PITCH in semitones, and the key it makes (2.36.0: the names of keys and chords follow PITCH, as the sound
	 *  has since 2.26.0). */
	int pitchSemis() { return (int) params[PITCH_PARAM].getValue(); }
	Key shiftedKey() {
		Key k = set.key;
		k.root = (k.root + pitchSemis() + 120) % 12;
		return k;
	}
	const SampleInfo& info() const {
		static const SampleInfo none;
		return chops ? chops->info : none;
	}

	/** The track modes a style starts with. */
	void applyStyleDefaults() {
		const Style& st = style();
		// (2.43.0: a track set to HIRN stays with it)
		if (set.bassMode != BASS_HIRN)
			set.bassMode = st.bass == BM_808 ? 3 : (st.bass == BM_WALK ? 2 : 0);
		if (set.melMode != MEL_HIRN)
			set.melMode = st.mel == MM_STAB ? 0 : st.mel == MM_LEAD ? 1 : st.mel == MM_BELL ? 2 : 3;
		if (set.padMode != PAD_HIRN)
			set.padMode = st.pad;
	}

	/** A chop went or came (hand edit of the cut): the pattern's pad numbers, the pads' settings and MOVE follow. */
	void remapPads(int kind, int idx) {
		if (idx < 0 || (kind != Loader::EDIT_DELETE && kind != Loader::EDIT_INSERT))
			return;
		auto map = [&](int p) -> int {
			if (p < 0)
				return p;
			if (kind == Loader::EDIT_DELETE)
				return p == idx ? std::max(0, idx - 1) : (p > idx ? p - 1 : p);
			return p >= idx ? std::min(PADS - 1, p + 1) : p;
		};
		for (int s = 0; s < LEN; s++)
			if (pat.chop[s].pad >= 0)
				pat.chop[s].pad = (int8_t) map(pat.chop[s].pad);
		PadSet np[PADS];
		float nm[PADS] = {};
		for (int p = 0; p < PADS; p++) {
			int q = map(p);
			if (kind == Loader::EDIT_DELETE && p == idx)
				continue; // merged into the one before: that one keeps its own settings
			np[q] = pads[p];
			nm[q] = moveMs[p];
		}
		for (int p = 0; p < PADS; p++) {
			pads[p] = np[p];
			moveMs[p] = nm[p];
		}
		selPad = -1;
		lastPad = -1;
	}

	void pushUndo() {
		undo[undoTop].pat = pat;
		std::memcpy(undo[undoTop].move, moveMs, sizeof(moveMs));
		for (int i = 0; i < PADS; i++)
			undo[undoTop].pads[i] = pads[i];
		undo[undoTop].cutEpoch = cutEpoch;
		undo[undoTop].cutN = chops ? chops->info.count : 0;
		for (int i = 0; i < PADS; i++)
			undo[undoTop].cut[i] = chops ? chops->cutStart[i] : 0;
		undoTop = (undoTop + 1) % (int) undo.size();
		undoN = std::min(undoN + 1, (int) undo.size());
		undoCount = undoN;
	}

	float bpmNow() {
		return (inputs[CLK_INPUT].isConnected() && stepPeriod > 1.f) ? 60.f * APP->engine->getSampleRate() / (stepPeriod * 4.f)
		                                                               : params[BPM_PARAM].getValue();
	}

	void newTrack(int track) {
		pushUndo();
		if ((track == T_MEL) || (track < 0 && !locked(T_MEL)))
			newMotif();
		syncMotiv();
		generate(pat, track, set, info(), pads, random::u32(), lockChords, bpmNow());
		dirty = true;
	}

	// ---------------------------------------------------------------- the audio thread
	int cycle = 0; // loop passes (for "every 2nd time")

	// ---- the pattern shared with GENRA CHOP GRID (UI thread) - the audio thread only try_locks
	std::mutex shareM;
	Pattern shared;                      // under shareM
	std::atomic<uint32_t> shareVer{0};   // +1 whenever `shared` got the module's pattern
	std::atomic<bool> gridIn{false};     // `shared` holds an edit from the grid for the module
	bool shareDirty = true;
	std::atomic<float> posPub{-1.f};     // play position in steps (-1: stopped)
	genralink::SongPub songPub;          // the song position for SCHLAG (link hub, Umbau 2026); pos every sample
	/** UI thread (CHOP GRID): hand an edited pattern to the module. */
	void putFromGrid(const Pattern& p) {
		{
			std::lock_guard<std::mutex> lk(shareM);
			shared = p;
			gridIn = true;
		}
		markEdit(p, 0x1f | EDIT_RAW); // (the SONG page takes it onto the pad that plays)
	}

	// ---- 6 Dec 2026: a track made anew (NEW, NEW ALL, a track's kind, the style, GRID) while the SONG page plays a pad:
	// the page takes the new tracks onto that pad (else it sends the pad's pattern again at the next bar)
	enum { EDIT_CHORDS = 1 << 7, EDIT_RAW = 1 << 8 }; // bits 0..4: the tracks
	std::mutex editM;
	Pattern editPat;                     // under editM: the pattern after the edit
	std::atomic<uint32_t> editMask{0};   // what was made anew since the page looked
	std::atomic<uint32_t> editSeq{0};
	void markEdit(const Pattern& p, uint32_t mask) {
		if (!editM.try_lock())
			return;
		editPat = p;
		editM.unlock();
		editMask.fetch_or(mask);
		editSeq++;
	}
	uint32_t unlockedMask() {
		uint32_t mk = 0;
		for (int t = 0; t < NUM_TRACKS; t++)
			if (!locked(t))
				mk |= 1u << t;
		return mk;
	}

	static int trackOf(int kind) { return kind == 0 ? T_DRUMS : kind == 1 ? T_BASS : kind == 2 ? T_MEL : kind == 3 ? T_PAD : T_CHOP; }
	/** A track's (or drum voice's) own length: CHOP GRID can make it shorter than the loop. */
	int lenOf(int kind, int idx) const {
		int L = pat.lenTrack[trackOf(kind)];
		if (kind == 0 && pat.lenDrum[idx])
			L = pat.lenDrum[idx];
		return (L > 0 && L < LEN) ? L : LEN;
	}
	float swingOf(int kind, int idx) {
		float sw = pat.swTrack[trackOf(kind)];
		if (kind == 0 && pat.swDrum[idx] > 0.f)
			sw = pat.swDrum[idx];
		return sw > 0.f ? sw : params[SWING_PARAM].getValue() / 100.f;
	}
	/** Chance and "every 2nd time": does the event at step s play this time? */
	bool passes(int kind, int idx, int s) {
		float ch = 1.f;
		int cond = 0;
		switch (kind) {
			case 0: ch = ren.drum[idx][s].chance, cond = ren.drum[idx][s].cond; break;
			case 1: ch = ren.bass[s].chance, cond = ren.bass[s].cond; break;
			case 2: ch = ren.mel[s].chance, cond = ren.mel[s].cond; break;
			case 3: ch = ren.pad[s].chance, cond = ren.pad[s].cond; break;
			default: ch = ren.chop[s].chance, cond = ren.chop[s].cond; break;
		}
		if (cond == 1 && (cycle % 2) == 0)
			return false;
		return ch >= 1.f || random::uniform() < ch;
	}

	void schedule(int kind, int idx, int s, float off, int extraDelay) {
		if (!passes(kind, idx, s))
			return;
		float sw = (s % 2) ? (2.f * swingOf(kind, idx) - 1.f) : 0.f;
		int d = extraDelay + (int) ((sw + off) * stepPeriod);
		if (d < 0)
			d = 0;
		int subs = 1;
		if (kind == 0)
			subs = std::max(1, (int) ren.drum[idx][s].ratchet);
		if (kind == 4)
			subs = std::max(1, (int) ren.chop[s].ratchet);
		for (int k = 0; k < subs && nPend < 256; k++) {
			Pending& p = pend[nPend++];
			p.kind = kind;
			p.idx = idx;
			p.step = s;
			p.sub = k;
			p.subs = subs;
			float span = kind == 4 ? ren.chop[s].len * stepPeriod : stepPeriod;
			p.delay = d + (int) (k * span / subs);
		}
	}

	/** At the tick of loop step s: per track (in its own length) what starts now (late or on time) and what
	 *  starts early on the next step. */
	/** 2.15.0: BARS (1, 2 or 4). */
	int barsNow() const {
		float v = const_cast<GenraChop*>(this)->params[BARS_PARAM].getValue();
		return v < 0.25f ? 1 : v < 0.75f ? 2 : 4;
	}
	/** The step of the pattern that plays at loop step s: a track's own length (GRID) wins; else BARS – 1 bar loops
	 *  bar 1, 2 bars loop bar 1 and bar 4 (the 4th bar ends the phrase: its fill, MOTIV's close). */
	int srcStep(int kind, int idx, int s) const {
		int L = lenOf(kind, idx);
		if (L < LEN)
			return s % L;
		int b = barsNow();
		if (b >= 4)
			return s % LEN;
		int i = s % STEPS, bar = (s / STEPS) % b;
		return (bar == 0 ? 0 : 3) * STEPS + i;
	}
	template <class On, class Off>
	void queueTrack(int s, int kind, int idx, On on, Off offOf) {
		int sT = srcStep(kind, idx, s);
		int nT = srcStep(kind, idx, s + 1 >= LEN ? 0 : s + 1);
		if (on(sT) && offOf(sT) >= 0.f)
			schedule(kind, idx, sT, offOf(sT), 0);
		if (on(nT) && offOf(nT) < 0.f)
			schedule(kind, idx, nT, offOf(nT), (int) stepPeriod);
	}
	/** 2.14.0: for the display, per track what this bar (of loop step s) plays, in the track's own length. */
	void publishLanes(int s, bool playing) {
		int b0 = s - (s % STEPS);
		for (int t = 0; t < NUM_TRACKS; t++) {
			uint16_t bits = 0;
			bool off = muted(t) || (t == T_CHOP && pat.loop);
			for (int i = 0; i < STEPS && !off; i++) {
				int g = b0 + i;
				bool on = false;
				switch (t) {
					case T_DRUMS:
						for (int v = 0; v < DRUMS && !on; v++)
							on = ren.drum[v][srcStep(0, v, g)].vel > 0.f;
						break;
					case T_BASS: on = ren.bass[srcStep(1, 0, g)].pitch >= 0; break;
					case T_MEL: on = ren.mel[srcStep(2, 0, g)].pitch >= 0; break;
					case T_PAD: on = ren.pad[srcStep(3, 0, g)].pitch[0] >= 0; break;
					default: on = ren.chop[srcStep(4, 0, g)].pad >= 0; break;
				}
				if (on)
					bits |= (uint16_t) (1u << i);
			}
			laneBits[t].store(bits, std::memory_order_relaxed);
		}
		laneStep.store(playing ? s % STEPS : -1, std::memory_order_relaxed);
	}
	void queueStep(int s) {
		for (int v = 0; v < DRUMS; v++)
			queueTrack(s, 0, v, [&](int i) { return ren.drum[v][i].vel > 0.f; }, [&](int i) { return ren.drum[v][i].off; });
		queueTrack(s, 1, 0, [&](int i) { return ren.bass[i].pitch >= 0; }, [&](int i) { return ren.bass[i].off; });
		queueTrack(s, 2, 0, [&](int i) { return ren.mel[i].pitch >= 0; }, [&](int i) { return ren.mel[i].off; });
		queueTrack(s, 3, 0, [&](int i) { return ren.pad[i].pitch[0] >= 0; }, [&](int i) { return ren.pad[i].off; });
		if (!pat.loop) // LOOP: the chop pattern rests (the pads still play by hand)
			queueTrack(s, 4, 0, [&](int i) { return ren.chop[i].pad >= 0; }, [&](int i) { return ren.chop[i].off; });
	}

	void playChop(int pad, float vel, int semis, bool rev, int lenSamples, float sr) {
		if (!chops || pad < 0 || pad >= chops->info.count)
			return;
		// mono like an MPC pad in mono mode: the new chop cuts the one before
		for (SVoice& v : cv)
			if (v.active)
				v.release(sr);
		SVoice& v = cv[cvNext];
		cvNext = (cvNext + 1) % 2;
		const PadSet& ps = pads[pad];
		v.start(chops, pad, vel, semis + ps.pitch + (int) params[PITCH_PARAM].getValue(), rev != ps.rev, sr, lenSamples);
		lastPad = pad;
		lastPadTick = tick;
		chopHits.fetch_add(1, std::memory_order_relaxed);
	}

	std::atomic<int> solo{-1}; // GRID's SOLO (Umbau 2026): only this track sounds (-1: all)
	/** MUTE / LOCK per track (2.10.0): the params are the state (saved with the patch). */
	bool muted(int t) { return t >= 0 && t < 5 && params[MUTE_PARAM + t].getValue() > 0.5f; }
	bool locked(int t) { return t >= 0 && t < 5 && params[TLOCK_PARAM + t].getValue() > 0.5f; }
	/** 2.12.0: the states for the controller's lights (MAP-X reads them and lights the Launchpad X). */
	void updateLeds() {
		lights[RUN_LIGHT].setBrightness(running.load() ? 1.f : 0.f);
		lights[LOCKCH_LIGHT].setBrightness(lockChords ? 1.f : 0.f);
		lights[REC_LIGHT].setBrightness(rec.load() ? 1.f : 0.f);
		lights[PAGE_LIGHT].setBrightness(params[PAGE_PARAM].getValue() > 0.5f ? 1.f : 0.f);
		bool all = true;
		for (int t = 0; t < 5; t++) {
			lights[MUTE_LIGHT + t].setBrightness(muted(t) ? 1.f : 0.f);
			lights[TLOCK_LIGHT + t].setBrightness(locked(t) ? 1.f : 0.f);
			all = all && locked(t);
		}
		lights[LOCKALL_LIGHT].setBrightness(all ? 1.f : 0.f);
		int bank = 0, playing = -1;
		bool sm = false, lp = false;
		uint32_t used = 0;
		if (song)
			songLeds(song, &bank, &sm, &lp, &playing, &used);
		lights[SMODE_LIGHT].setBrightness(sm ? 1.f : 0.f);
		lights[SLOOP_LIGHT].setBrightness(lp ? 1.f : 0.f);
		for (int b = 0; b < 4; b++)
			lights[SBANK_LIGHT + b].setBrightness(b == bank ? 1.f : 0.f);
		for (int i = 0; i < 16; i++)
			lights[SPAD_LIGHT + i].setBrightness(i == playing ? 1.f : ((used >> i) & 1) ? 0.5f : 0.f);
		int8_t pp[16];
		if (song && songPadParts(song, pp))
			for (int i = 0; i < 16; i++)
				padPartPub[i].store(pp[i]);
		else if (!song)
			for (int i = 0; i < 16; i++)
				padPartPub[i].store(-2);
	}
	/** After NEW ALL / a new style: the locked tracks get back what they had (the chords may be new). */
	void keepLocked(const Pattern& before) {
		for (int s = 0; s < LEN; s++) {
			if (locked(T_DRUMS))
				for (int v = 0; v < DRUMS; v++)
					pat.drum[v][s] = before.drum[v][s];
			if (locked(T_BASS))
				pat.bass[s] = before.bass[s];
			if (locked(T_MEL))
				pat.mel[s] = before.mel[s];
			if (locked(T_PAD))
				pat.pad[s] = before.pad[s];
			if (locked(T_CHOP))
				pat.chop[s] = before.chop[s];
		}
	}
	dsp::BooleanTrigger newChopBtn, lockAllBtn, songLoopBtn;
	// ---- MOTIV (2.11.0): the motif's number in the field (+1 with each new seed); its seed and group are in `set`
	int motivNo = 1;
	std::atomic<bool> reqMotivTurn{false}; // UI: VARY / RANGE / OCT rested after a turn: the same motif again
	/** The knobs into the settings (before every generate). */
	void syncMotiv() {
		set.motivVary = params[MOTIV_VARY_PARAM].getValue();
		set.motivRange = params[MOTIV_RANGE_PARAM].getValue();
		set.motivOct = (int) std::round(params[MOTIV_OCT_PARAM].getValue());
		if (!set.motivSeed)
			set.motivSeed = random::u32() | 1u;
	}
	/** A new motif (NEW of the melody, NEW ALL and a new style unless MOTIV is locked). */
	void newMotif() {
		set.motivSeed = random::u32() | 1u;
		motivNo = motivNo % 99 + 1;
	}
	void fire(const Pending& p, float sr) {
		int so = solo.load(std::memory_order_relaxed);
		if (so >= 0 && trackOf(p.kind) != so)
			return; // another track is soloed
		if (muted(trackOf(p.kind)))
			return; // MUTE (2.10.0)
		int s = p.step;
		switch (p.kind) {
			case 0: {
				const Hit& h = ren.drum[p.idx][s];
				float vel = h.vel * (p.subs > 1 ? (0.6f + 0.4f * (p.sub == 0)) : 1.f);
				// GENRA CHOP BREAK set to play this voice instead of the kit: the trigger stays silent
				if (!(brkReplace.load() & (1u << p.idx))) {
					drumGate[p.idx].left = (int) (0.005f * sr);
					drumGate[p.idx].v = 10.f * vel;
				}
				hitVel[p.idx] = vel;
				hitStep[p.idx] = s;
				songPub.drumStep[p.idx].store(s, std::memory_order_relaxed);
				hitCount[p.idx]++;
				break;
			}
			case 1:
			case 2: {
				const Note& n = (p.kind == 1 ? ren.bass : ren.mel)[s];
				const Live& lv0 = live[p.kind - 1];
				if (lv0.note >= 0 || lv0.skip == s || n.pitch < 0)
					break; // 2.43.0: a note played live holds the track
				Gate& g = p.kind == 1 ? bassGate : melGate;
				// 2.26.0: PITCH moves bass and melody with the chops (the music stays in tune with them)
				float v = (n.pitch + (int) params[PITCH_PARAM].getValue() - 60) / 12.f;
				bool slide = n.slide;
				(p.kind == 1 ? bassTarget : melTarget) = v;
				if (!slide)
					(p.kind == 1 ? bassV : melV) = v;
				g.left = std::max(1, (int) (n.len * stepPeriod) - (int) (0.002f * sr));
				g.v = 10.f;
				(p.kind == 1 ? bassVel : melVel) = 10.f * n.vel;
				(p.kind == 1 ? bassAcc : melAcc) = n.acc;
				(p.kind == 1 ? bassSlide : melSlide) = slide;
				break;
			}
			case 3: {
				const PadEv& e = ren.pad[s];
				int len = std::max(1, (int) (e.len * stepPeriod) - (int) (0.002f * sr));
				for (int i = 0; i < PAD_VOICES; i++) {
					if (e.pitch[i] < 0)
						continue;
					padV[i] = (e.pitch[i] + (int) params[PITCH_PARAM].getValue() - 60) / 12.f; // PITCH (2.26.0)
					padGate[i].left = len;
					padGate[i].v = 10.f;
				}
				padVel = 10.f * e.vel;
				padMod = 0.f;
				padModInc = e.mod > 0.f ? 10.f / len : 0.f;
				break;
			}
			case 4: {
				if (pat.loop)
					break; // LOOP: the chop pattern rests (a chop queued before it came on stays silent too)
				const ChopEv& e = ren.chop[s];
				int len = (int) (e.len * stepPeriod / p.subs);
				playChop(e.pad, e.vel, e.pitch, e.rev, std::max(1, len), sr);
				break;
			}
		}
	}

	/** LOOP on or off now (on the first step of the pattern, or at once when stopped): the chops still ringing go. */
	void setLoop(bool on, float sr) {
		loopWant = 0;
		loopPendPub = 0;
		if (on == pat.loop)
			return;
		pat.loop = on;
		shareDirty = true; // GRID and ABLAUF see it
		if (on) {
			for (SVoice& v : cv)
				if (v.active)
					v.release(sr);
			for (int i = 0; i < nPend;)
				if (pend[i].kind == 4)
					pend[i] = pend[--nPend];
				else
					i++;
		}
		loopPub = on;
	}

	void doReset() {
		step = -1;
		loopStep = -1;
		phase = 1.f; // the next tick comes at once
		nPend = 0;
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		for (SVoice& v : cv)
			v.active = false;
		for (SVoice& v : lv)
			v.active = false;
	}

	void process(const ProcessArgs& args) override {
		float sr = args.sampleRate;
		if (song)
			songProcess(song, this, args); // the SONG page first: a pattern it hands over is taken below
		tick++;
		if ((tick & 255) == 0)
			updateLeds();
		// ---- a new sample / break from the worker thread
		ChopSet* c = incoming.exchange(nullptr);
		if (c) {
			int ek = loader->editKind;
			if (ek == Loader::EDIT_NONE)
				cutEpoch++;
			else if (ek != Loader::EDIT_RESTORE) {
				pushUndo(); // the pattern, pads and cut before the edit (UNDO goes back to them)
				remapPads(ek, loader->editIdx);
			}
			loader->editKind = Loader::EDIT_NONE;
			for (SVoice& v : cv)
				v.active = false;
			toTrash(chops); // the UI deletes it (collectTrash)
			chops = c;
			uiChops = c;
			for (int p = 0; p < PADS; p++) {
				baseStart[p] = c->cutStart[p];
				baseEnd[p] = c->cutEnd[p];
			}
			sv.active = false;
			samplePlaying = false;
			for (SVoice& v : lv)
				v.active = false;
			lvSet = nullptr;
			// the offsets stay for WARP, and for the patch's own sample; else they start at 0
			bool keepMove = loader->keepMove || (moveLoad && loader->keepPattern);
			moveLoad = false;
			if (!keepMove)
				for (float& m : moveMs)
					m = 0.f;
			applyMove();
			moveSel = -2;
			set.sample = sampleHash(c->data.path.c_str()); // 2.43.0 (the kind HIRN)
			if (set.keyAuto)
				set.key = c->info.key;
			if (!loader->keepPattern) {
				for (PadSet& ps : pads)
					ps = PadSet();
				pushUndo();
				syncMotiv();
				generate(pat, T_CHOP, set, c->info, pads, random::u32(), false, bpmNow());
			}
			dirty = true;
			taken = true;
		}
		// ---- requests from the panel
		if (reqStyle.exchange(false)) {
			pushUndo();
			if (set.keyAuto && chops)
				set.key = chops->info.key;
			Pattern before = pat;
			if (!locked(T_MEL))
				newMotif();
			syncMotiv();
			generate(pat, -1, set, info(), pads, random::u32(), lockChords, bpmNow());
			keepLocked(before);
			dirty = true;
			newAllCount++;
			markEdit(pat, unlockedMask() | (lockChords ? 0 : EDIT_CHORDS));
		}
		// Follow KISTE › HARMONY: KISTE's key, then the harmony tracks anew
		int kk = kisteKey.exchange(-1);
		if (kk >= 0) {
			set.key.root = kk % 12;
			set.key.minor = kk >= 12;
			reqNew |= 1 << 6;
		}
		int rq = reqNew.exchange(0);
		if (newTrig.process(inputs[NEW_INPUT].getVoltage(), 0.1f, 1.f)) {
			rq |= 1 << 5;
			freshReq = true; // the panel cuts the sample fresh (as the NEW ALL button)
		}
		if (newChopBtn.process(params[NEWCHOP_PARAM].getValue() > 0.5f))
			rq |= 1 << T_CHOP;
		if (lockAllBtn.process(params[LOCKALL_PARAM].getValue() > 0.5f)) {
			bool to = true; // all locked: all free; else all locked
			for (int t = 0; t < 5; t++)
				to = to && locked(t);
			for (int t = 0; t < 5; t++)
				params[TLOCK_PARAM + t].setValue(to ? 0.f : 1.f);
		}
		if (songLoopBtn.process(params[SLOOP_PARAM].getValue() > 0.5f) && song)
			songToggleLoop(song);
		if (rq & (1 << 5)) {
			Pattern before = pat;
			newTrack(-1);
			keepLocked(before);
			newAllCount++;
		}
		else if (rq & (1 << 6))
			newTrack(T_HARMONY);
		else
			for (int t = 0; t < NUM_TRACKS; t++)
				if (rq & (1 << t))
					newTrack(t);
		if (rq & 0x7f) {
			uint32_t mk = (rq & (1 << 5)) ? unlockedMask() | (lockChords ? 0 : EDIT_CHORDS)
			                              : (rq & (1 << 6)) ? (uint32_t) ((1 << T_BASS) | (1 << T_MEL) | (1 << T_PAD) | EDIT_CHORDS)
			                                                : (uint32_t) (rq & 0x1f);
			markEdit(pat, mk);
		}
		if (reqMotivTurn.exchange(false) && set.melMode != MEL_HIRN && !locked(T_MEL) && !(rq & ((1 << 5) | (1 << T_MEL)))) {
			// VARY / RANGE / OCT turned: the same motif (seed) made again with the knobs
			pushUndo();
			syncMotiv();
			generate(pat, T_MEL, set, info(), pads, random::u32(), lockChords, bpmNow());
			dirty = true;
		}
		if (reqUndo.exchange(false) && undoN > 0) {
			undoTop = (undoTop + (int) undo.size() - 1) % (int) undo.size();
			undoN--;
			undoCount = undoN;
			pat = undo[undoTop].pat;
			const UndoStep& u = undo[undoTop];
			// a hand edit of the cut is undone too: the panel cuts back (on a worker thread)
			if (chops && u.cutEpoch == cutEpoch && u.cutN > 0) {
				bool same = u.cutN == chops->info.count;
				for (int i = 0; i < u.cutN && same; i++)
					same = u.cut[i] == chops->cutStart[i];
				if (!same) {
					for (int i = 0; i < PADS; i++)
						pads[i] = u.pads[i]; // numbered as in that cut
					std::unique_lock<std::mutex> lk(restoreM, std::try_to_lock);
					if (lk.owns_lock()) {
						restoreCut.assign(u.cut, u.cut + u.cutN);
						restoreReq = true;
					}
				}
			}
			if (std::memcmp(moveMs, undo[undoTop].move, sizeof(moveMs))) {
				std::memcpy(moveMs, undo[undoTop].move, sizeof(moveMs));
				applyMove();
				if (moveSel >= 0)
					params[MOVE_PARAM].setValue(moveMs[moveSel]);
			}
			dirty = true;
		}
		if (reqRender.exchange(false))
			dirty = true;
		int ct = reqClearTrack.exchange(0);
		if (ct) {
			// CLEAR of a track: its notes go, the chords stay (NEW / NEW ALL fill it again)
			pushUndo();
			for (int s = 0; s < LEN; s++) {
				if (ct & (1 << T_DRUMS))
					for (int v = 0; v < DRUMS; v++)
						pat.drum[v][s] = Hit();
				if (ct & (1 << T_BASS))
					pat.bass[s] = Note();
				if (ct & (1 << T_MEL))
					pat.mel[s] = Note();
				if (ct & (1 << T_PAD))
					pat.pad[s] = PadEv();
			}
			dirty = true;
		}
		// LOOP (2.7.0): pressed while playing, it comes (or goes) with the end of the pattern; stopped, at once
		int rl = reqLoop.exchange(0);
		if (rl)
			loopWant = (rl == 1) != pat.loop ? rl : 0;
		if (loopWant && !running.load() && !inputs[RUN_INPUT].isConnected())
			setLoop(loopWant == 1, sr);
		if ((tick & 255) == 0) {
			loopPub = loopWant ? loopWant == 1 : pat.loop;
			loopPendPub = loopWant;
		}
		int rs = reqSample.exchange(0);
		if (rs == 1 && chops) {
			sv.startRange(chops, 0.0, (double) chops->data.frames(), 1.f, (int) params[PITCH_PARAM].getValue(), false, sr, -1);
			samplePlaying = true;
		}
		else if (rs == 2) {
			sv.release(sr);
			samplePlaying = false;
		}
		uint64_t rc = reqClearPads.exchange(0);
		bool rcAll = reqClearAll.exchange(false);
		if (rc || rcAll) {
			pushUndo();
			for (int s = 0; s < LEN; s++) {
				int pd = pat.chop[s].pad;
				if (pd >= 0 && (rcAll || (rc & ((uint64_t) 1 << pd))))
					pat.chop[s] = ChopEv();
			}
			dirty = true;
		}
		// ---- MOVE: follows the pad last hit by hand; turning it moves that chop's start
		if ((tick & 63) == 0)
			doMove(64);
		// ---- the knobs (every 32 samples)
		if ((tick & 31) == 0) {
			Knobs k = knobs;
			for (int t = 0; t < 4; t++)
				k.dens[t] = params[DENS_PARAM + t].getValue();
			k.cut[T_DRUMS] = params[TK2_PARAM + 0].getValue();
			k.bassOct = (int) std::round(params[TK2_PARAM + 1].getValue());
			k.cut[T_MEL] = params[TK2_PARAM + 2].getValue();
			k.cut[T_PAD] = params[TK2_PARAM + 3].getValue();
			if (memcmp(&k, &knobs, sizeof(Knobs)))
				knobs = k, dirty = true;
		}
		if ((tick & 127) == 0) {
			if (gridIn.load()) {
				if (shareM.try_lock()) {
					pat = shared;
					gridIn = false;
					shareM.unlock();
					dirty = true;
				}
			}
			else if (shareDirty && shareM.try_lock()) {
				shared = pat;
				shareVer++;
				shareDirty = false;
				shareM.unlock();
			}
		}
		if (dirty) {
			render(pat, knobs, ren);
			dirty = false;
			shareDirty = true;
		}
		// ---- the pads (mouse) and MIDI
		while (true) {
			int w = padQw.load();
			if (padQr == w)
				break;
			int v = padQ[padQr % 32].exchange(-1);
			if (v < 0)
				break; // (2.41.0) taken, not written yet: on the next sample
			padQr++;
			padHit(v & 0xff, ((v >> 8) & 0xff) / 127.f, sr);
		}
		midi::Message msg;
		while (midiIn.tryPop(&msg, args.frame)) {
			if (msg.getStatus() == 0x9 && msg.getValue() > 0) {
				int nt = msg.getNote() & 0x7f;
				if (takenNotes[nt >> 5].load() & (1u << (nt & 31)))
					continue; // a note learned as a control (MIDI learn)
				int n = nt - 36;
				if (n >= 0 && n < PADS)
					padHit(n, msg.getValue() / 127.f, sr);
			}
		}
		// ---- the clock
		bool run = inputs[RUN_INPUT].isConnected() ? inputs[RUN_INPUT].getVoltage() >= 1.f : running.load();
		if (rstTrig.process(inputs[RST_INPUT].getVoltage(), 0.1f, 1.f)) {
			doReset();
			rstOutLeft = (int) (0.001f * sr);
		}
		bool tickNow = false;
		sinceTick += 1.f;
		if (inputs[CLK_INPUT].isConnected()) {
			clockGap += 1.f;
			if (clkTrig.process(inputs[CLK_INPUT].getVoltage(), 0.1f, 1.f)) {
				if (clockGap > 1.f && clockGap < 4.f * sr)
					stepPeriod = clockGap * clockDiv;
				clockGap = 0.f;
				if (clockCount++ % std::max(1, clockDiv) == 0)
					tickNow = run;
			}
		}
		else {
			stepPeriod = sr * 60.f / std::max(20.f, params[BPM_PARAM].getValue()) / 4.f;
			if (run) {
				phase += 1.f / stepPeriod;
				if (phase >= 1.f) {
					phase -= std::floor(phase);
					tickNow = true;
				}
			}
			else
				phase = 1.f;
		}
		if (wasRunning && !run) {
			// stopped: the gates go, back to bar 1 (PLAY starts there)
			bassGate.left = live[0].note >= 0 ? bassGate.left : 0;
			melGate.left = live[1].note >= 0 ? melGate.left : 0;
			for (Gate& g : padGate)
				g.left = 0;
			for (Gate& g : drumGate)
				g.left = 0;
			nPend = 0;
			step = -1;
			phase = 1.f;
			loopStep = -1;
			for (SVoice& v : lv)
				if (v.active)
					v.release(sr);
		}
		wasRunning = run;
		if (reqKill.exchange(false))
			for (SVoice& v : cv)
				v.release(sr);
		// GENRA CHOP BREAK's heartbeat: when it stops (removed, bypassed), the kit plays all voices again
		if ((tick & 255) == 0) {
			uint32_t hb = brkBeat.load();
			if (hb != brkBeatSeen)
				brkBeatSeen = hb, brkStale = 0;
			else if (++brkStale > (int) (0.5f * sr / 256.f))
				brkReplace = 0;
		}
		if (!rec)
			recUndone = false;
		if (tickNow) {
			int s = (step.load() + 1) % LEN;
			int j = reqJump.exchange(-1);
			if (j >= 0 && j < LEN)
				s = j;
			loopStep = j >= 0 ? s : loopStep + 1;
			step = s;
			sinceTick = 0.f;
			clkOutLeft = (int) (0.001f * sr);
			if (s % STEPS == 0)
				barOutLeft = (int) (0.001f * sr);
			if (s == 0 && loopWant)
				setLoop(loopWant == 1, sr);
			if (s == 0) {
				cycle++;
				float mut = params[MUTATE_PARAM].getValue();
				if (mut > 0.f && chops) {
					mutateChops(pat, set, chops->info, pads, random::u32(), mut, bpmNow());
					render(pat, knobs, ren);
					shareDirty = true;
				}
			}
			liveTick(s);
			{
				Chord c = chordAt(pat, info(), pads, s);
				chordPub = c.valid() ? (((c.root % 12) + 12) % 12) * 16 + c.quality : -1;
			}
			queueStep(s);
			publishLanes(s, true);
			loopTick(sr);
		}
		else if (!run && (tick & 2047) == 0)
			publishLanes(0, false); // stopped: the first bar (PLAY starts there)
		{
			int sp = step.load();
			float pp = (sp >= 0 && run) ? sp + std::min(0.999f, sinceTick / std::max(1.f, stepPeriod)) : -1.f;
			songPub.pos.store(pp, std::memory_order_relaxed);
			if ((tick & 31) == 0)
				posPub = pp;
		}
		liveStep(sr); // 2.43.0
		// ---- what is due
		for (int i = 0; i < nPend;) {
			if (--pend[i].delay <= 0) {
				Pending p = pend[i];
				pend[i] = pend[--nPend];
				fire(p, sr);
			}
			else
				i++;
		}
		// ---- outputs: drums
		for (int v = 0; v < DRUMS; v++) {
			Gate& g = drumGate[v];
			outputs[DRUM_OUTPUT + drumPos(v)].setVoltage(g.left > 0 ? g.v : 0.f);
			if (g.left > 0)
				g.left--;
		}
		// bass and melody (a slide glides in 60 ms)
		float glide = 1.f - std::exp(-1.f / (0.06f * sr));
		if (bassSlide)
			bassV += (bassTarget - bassV) * glide;
		if (melSlide)
			melV += (melTarget - melV) * glide;
		auto line = [&](int base, Gate& g, float v, float vel, bool acc, bool slide) {
			outputs[base + 0].setVoltage(v);
			outputs[base + 1].setVoltage(g.left > 0 ? 10.f : 0.f);
			outputs[base + 2].setVoltage(vel);
			outputs[base + 3].setVoltage(acc && g.left > 0 ? 10.f : 0.f);
			outputs[base + 4].setVoltage(slide && g.left > 0 ? 10.f : 0.f);
			if (g.left > 0)
				g.left--;
		};
		line(BASS_OUTPUT, bassGate, bassV, bassVel, bassAcc, bassSlide);
		line(MEL_OUTPUT, melGate, melV, melVel, melAcc, melSlide);
		outputs[PAD_OUTPUT + 0].setChannels(PAD_VOICES);
		outputs[PAD_OUTPUT + 1].setChannels(PAD_VOICES);
		for (int i = 0; i < PAD_VOICES; i++) {
			outputs[PAD_OUTPUT + 0].setVoltage(padV[i], i);
			outputs[PAD_OUTPUT + 1].setVoltage(padGate[i].left > 0 ? 10.f : 0.f, i);
			if (padGate[i].left > 0)
				padGate[i].left--;
		}
		outputs[PAD_OUTPUT + 2].setVoltage(padVel);
		padMod = std::min(10.f, padMod + padModInc);
		outputs[PAD_OUTPUT + 3].setVoltage(padMod);
		// ---- the chops (the vinyl and the dust: GENRA CHOP FX)
		float L = 0.f, R = 0.f;
		for (SVoice& v : cv)
			v.next(sr, L, R);
		bool lvOn = false;
		for (SVoice& v : lv)
			if (v.active) {
				v.next(sr, L, R);
				lvOn = true;
			}
		if (sv.active) {
			sv.next(sr, L, R);
			if ((tick & 63) == 0 && chops && chops->data.frames())
				samplePos = (float) (sv.pos / (double) chops->data.frames());
		}
		else if (lvOn && pat.loop) {
			// LOOP: the line in the waveform shows where the loop is
			if ((tick & 63) == 0 && chops && chops->data.frames())
				samplePos = (float) (lv[(lvNext + 1) % 2].pos / (double) chops->data.frames());
		}
		else if (samplePlaying.load() || samplePos.load() >= 0.f) {
			samplePlaying = false;
			samplePos = -1.f;
		}
		if (rootHeld) {
			float f = 440.f * std::pow(2.f, (48 + set.key.root - 69) / 12.f);
			rootPhase += f / sr;
			rootPhase -= std::floor(rootPhase);
			float y = 0.25f * std::sin(2.f * (float) M_PI * rootPhase);
			L += y, R += y;
		}
		float vol = 5.f * params[VOL_PARAM].getValue();
		outputs[CHOP_L_OUTPUT].setVoltage(clamp(L * vol, -12.f, 12.f));
		outputs[CHOP_R_OUTPUT].setVoltage(clamp(R * vol, -12.f, 12.f));
		// the break's mix from GENRA CHOP BREAK (no jacks: CHOP FX takes it as "CHOP + BREAK")
		outputs[BRK_L_OUTPUT].setVoltage(brkStale ? 0.f : brkMixL.load());
		outputs[BRK_R_OUTPUT].setVoltage(brkStale ? 0.f : brkMixR.load());
		outputs[CLK_OUTPUT].setVoltage(clkOutLeft > 0 ? 10.f : 0.f);
		outputs[RST_OUTPUT].setVoltage(rstOutLeft > 0 ? 10.f : 0.f);
		outputs[BAR_OUTPUT].setVoltage(barOutLeft > 0 ? 10.f : 0.f);
		if (clkOutLeft > 0)
			clkOutLeft--;
		if (rstOutLeft > 0)
			rstOutLeft--;
		if (barOutLeft > 0)
			barOutLeft--;
		publishFollow(args.frame);
	}

	// ---- FOLLOW GENRA (2.6.0): the instruments of the GENRA plugins follow GENRA CHOP like a GENRA. Through the link
	// hub (link/Hub.hpp) they read this copy of the outputs, laid out as GENRA's (link/GenraPorts.hpp), and the tempo.
	enum { FOLLOW_OUTS = genraports::RESET_OUTPUT + 1 };
	float followPub[2][FOLLOW_OUTS][genraports::PUB_CHANNELS] = {};
	void publishFollow(int64_t frame) {
		float(*p)[genraports::PUB_CHANNELS] = followPub[frame & 1];
		auto put = [&](int to, int from) {
			for (int c = 0; c < genraports::PUB_CHANNELS; c++)
				p[to][c] = outputs[from].voltages[c];
		};
		for (int v = 0; v < genraports::NUM_DRUM_OUTPUTS; v++) {
			int j = 0;
			while (j < DRUMS && DRUM_AT[j] != v)
				j++;
			put(genraports::DRUM_OUTPUT + v, DRUM_OUTPUT + std::min(j, DRUMS - 1));
		}
		put(genraports::BASS_VOCT_OUTPUT, BASS_OUTPUT + 0);
		put(genraports::BASS_GATE_OUTPUT, BASS_OUTPUT + 1);
		put(genraports::BASS_VEL_OUTPUT, BASS_OUTPUT + 2);
		put(genraports::BASS_ACC_OUTPUT, BASS_OUTPUT + 3);
		put(genraports::BASS_SLIDE_OUTPUT, BASS_OUTPUT + 4);
		put(genraports::MEL_VOCT_OUTPUT, MEL_OUTPUT + 0);
		put(genraports::MEL_GATE_OUTPUT, MEL_OUTPUT + 1);
		put(genraports::MEL_VEL_OUTPUT, MEL_OUTPUT + 2);
		put(genraports::MEL_ACC_OUTPUT, MEL_OUTPUT + 3);
		put(genraports::MEL_SLIDE_OUTPUT, MEL_OUTPUT + 4);
		put(genraports::PAD_VOCT_OUTPUT, PAD_OUTPUT + 0);
		put(genraports::PAD_GATE_OUTPUT, PAD_OUTPUT + 1);
		put(genraports::PAD_VEL_OUTPUT, PAD_OUTPUT + 2);
		put(genraports::PAD_MOD_OUTPUT, PAD_OUTPUT + 3);
		put(genraports::CLOCK_OUTPUT, CLK_OUTPUT);
		put(genraports::RESET_OUTPUT, RST_OUTPUT);
	}
	void onRemove(const RemoveEvent& e) override { genralink::hub().gone(this); }

	/** The cut with every pad's MOVE offset: a start moves (to the nearest zero crossing), the chop before ends
	 *  there when they touched. Never shorter than 10 ms, never past the neighbours. Audio thread. */
	void applyMove() {
		ChopSet* c = chops;
		if (!c)
			return;
		int n = c->info.count;
		size_t total = c->data.frames();
		float csr = c->data.sampleRate;
		size_t minLen = (size_t) (0.01f * csr);
		size_t prev = 0;
		for (int p = 0; p < n; p++) {
			double want = (double) baseStart[p] + moveMs[p] * 0.001 * csr;
			double lo = p > 0 ? (double) (prev + minLen) : 0.0;
			double hi = baseEnd[p] > minLen ? (double) (baseEnd[p] - minLen) : 0.0;
			if (moveMs[p] == 0.f)
				want = (double) baseStart[p];
			else {
				want = std::max(lo, std::min(hi, want));
				// the nearest zero crossing (within 2 ms), so the start never clicks
				size_t at = (size_t) std::max(0.0, want);
				size_t span = (size_t) (0.002f * csr);
				const std::vector<float>& L = c->data.L;
				size_t best = at;
				for (size_t d = 0; d < span; d++) {
					if (at + d + 1 < total && ((L[at + d] <= 0.f) != (L[at + d + 1] <= 0.f))) {
						best = at + d;
						break;
					}
					if (at > d + 1 && ((L[at - d] <= 0.f) != (L[at - d - 1] <= 0.f))) {
						best = at - d;
						break;
					}
				}
				want = std::max(lo, std::min(hi, (double) best));
			}
			c->start[p] = (size_t) want;
			c->end[p] = baseEnd[p];
			if (p > 0 && baseEnd[p - 1] + minLen >= baseStart[p])
				c->end[p - 1] = std::max(c->start[p - 1] + minLen, c->start[p]); // they touched: the one before ends here
			prev = c->start[p];
		}
	}
	/** MOVE: shows the selected pad's offset; turning it moves that pad's start. Every `n` samples. */
	void doMove(int n) {
		int sp = selPad.load();
		if (!chops || sp < 0 || sp >= chops->info.count) {
			moveSel = sp;
			return;
		}
		if (sp != moveSel) {
			moveSel = sp;
			params[MOVE_PARAM].setValue(moveMs[sp]);
			moveIdle = 1e9f;
			return;
		}
		float v = params[MOVE_PARAM].getValue();
		moveIdle += n;
		if (std::fabs(v - moveMs[sp]) > 0.01f) {
			if (moveIdle > APP->engine->getSampleRate())
				pushUndo(); // a new turn of the knob: one undo step
			moveIdle = 0.f;
			moveMs[sp] = v;
			applyMove();
		}
	}

	/** A pad hit by hand: it plays, and with REC (while running) it goes into the pattern on the nearest step. */
	void padHit(int pad, float vel, float sr) {
		if (!chops || pad >= chops->info.count)
			return;
		if (clearHeld) {
			// CLEAR held: this pad's hits leave the pattern
			reqClearPads.fetch_or((uint64_t) 1 << pad);
			clearUsed = true;
			return;
		}
		selPad = pad;
		playChop(pad, vel, 0, false, -1, sr);
		int s = step.load();
		if (rec && s >= 0) {
			if (!recUndone) {
				pushUndo(); // one undo step per recording pass
				recUndone = true;
			}
			if (sinceTick > stepPeriod * 0.5f)
				s = (s + 1) % LEN;
			ChopEv e;
			e.pad = (int8_t) pad;
			e.vel = vel;
			e.len = std::max(1.f, std::min(8.f, chops->info.chop[pad].seconds / (stepPeriod / sr)));
			pat.chop[s] = e;
			dirty = true;
		}
	}

	// ---------------------------------------------------------------- 2.43.0: bass and melody played live (TheoryBoard)
	// While a note is held the track's own notes rest. With REC (and running) it goes into the pattern on the nearest
	// step; the track becomes fixed notes, as with GRID's REC. Off (add): the old notes stay; on (replace): each step's
	// old note goes once as the play head comes by, from the first note played on.
	std::atomic<bool> liveReplace{false};
	std::atomic<uint32_t> liveQ[64];
	std::atomic<uint32_t> liveW{0};
	uint32_t liveR = 0;
	std::atomic<int> chordPub{-1}; // the chord playing: root * 16 + quality (-1: none)
	struct Live {
		int note = -1, start = -1, skip = -1; // held; the step it was recorded on (-1: not); that step rests once
		float vel = 0.f;
		bool rec = false;          // played into this recording (REC on)
		uint64_t cleared = 0;      // replace: the steps already emptied
	} live[2]; // bass, melody
	/** Any thread: track T_BASS / T_MEL, a MIDI note, velocity 0 = let go. */
	void queueLive(int track, int pitch, int vel) {
		if ((track != T_BASS && track != T_MEL) || pitch < 0 || pitch > 127)
			return;
		uint32_t w = liveW.fetch_add(1);
		liveQ[w % 64] = 0x80000000u | (uint32_t) (track << 16) | (uint32_t) (pitch << 8) | (uint32_t) (vel & 0x7f);
	}
	Note* lineOf(int track) { return track == T_BASS ? pat.bass : pat.mel; }
	/** The track's notes as heard (DENS) become its fixed ones (as GRID's first change). */
	void fixTrack(int t) {
		if (pat.edited[t])
			return;
		const Note* r = t == T_BASS ? ren.bass : ren.mel;
		Note* n = lineOf(t);
		for (int s = 0; s < LEN; s++)
			if (r[s].pitch < 0)
				n[s] = Note();
		pat.edited[t] = true;
	}
	void livePlay(int t, int pitch, float vel, float sr) {
		Gate& g = t == T_BASS ? bassGate : melGate;
		float v = (pitch + (int) params[PITCH_PARAM].getValue() - 60) / 12.f;
		(t == T_BASS ? bassV : melV) = (t == T_BASS ? bassTarget : melTarget) = v;
		(t == T_BASS ? bassVel : melVel) = 10.f * vel;
		(t == T_BASS ? bassAcc : melAcc) = (t == T_BASS ? bassSlide : melSlide) = false;
		g.left = 1 << 30;
		g.v = 10.f;
	}
	void liveEnd(int t) {
		Live& l = live[t - T_BASS];
		(t == T_BASS ? bassGate : melGate).left = 0;
		if (l.start >= 0) { // its length
			int now = step.load();
			Note& n = lineOf(t)[l.start];
			if (now >= 0 && n.pitch == l.note) {
				float len = (float) (((now - l.start) % LEN + LEN) % LEN) + std::min(1.f, sinceTick / std::max(1.f, stepPeriod));
				n.len = clamp(std::round(len * 2.f) / 2.f, 0.5f, 32.f);
				if (len > 48.f) // let go before the step it was put on came
					n.len = 0.5f;
				dirty = true;
				markEdit(pat, (1u << t) | EDIT_RAW);
			}
		}
		l.note = l.start = -1;
	}
	void liveStep(float sr) {
		bool run = step.load() >= 0;
		if (!rec)
			live[0].rec = live[1].rec = false;
		while (true) {
			uint32_t q = liveQ[liveR % 64].exchange(0);
			if (!(q & 0x80000000u))
				break;
			liveR++;
			int t = (q >> 16) & 7, pitch = (q >> 8) & 0x7f;
			float vel = (q & 0x7f) / 127.f;
			Live& l = live[t - T_BASS];
			if (vel <= 0.f) {
				if (l.note == pitch)
					liveEnd(t);
				continue;
			}
			if (l.note >= 0)
				liveEnd(t); // the last one counts
			l.note = pitch, l.vel = vel;
			livePlay(t, pitch, vel, sr);
			if (!rec || !run)
				continue;
			if (!recUndone) {
				pushUndo(); // one undo step per recording
				recUndone = true;
			}
			fixTrack(t);
			if (!l.rec)
				l.rec = true, l.cleared = 0;
			int s = step.load();
			if (sinceTick > stepPeriod * 0.5f) {
				s = (s + 1) % LEN;
				l.skip = s; // (it sounds already)
			}
			int L = pat.lenTrack[t] ? pat.lenTrack[t] : LEN;
			Note n;
			n.pitch = (int8_t) pitch, n.vel = std::max(0.1f, vel), n.len = 1.f;
			lineOf(t)[s % L] = n;
			l.start = s % L;
			l.cleared |= 1ull << (s % L);
			dirty = true;
			markEdit(pat, (1u << t) | EDIT_RAW);
		}
	}
	/** A new step: replace empties it once. */
	void liveTick(int s) {
		for (int t = T_BASS; t <= T_MEL; t++) {
			Live& l = live[t - T_BASS];
			if (l.skip >= 0 && l.skip != s)
				l.skip = -1;
			if (!rec || !l.rec || !liveReplace)
				continue;
			int L = pat.lenTrack[t] ? pat.lenTrack[t] : LEN, k = s % L;
			if (l.cleared >> k & 1)
				continue;
			l.cleared |= 1ull << k;
			if (lineOf(t)[k].pitch >= 0) {
				lineOf(t)[k] = Note();
				(t == T_BASS ? ren.bass : ren.mel)[k] = Note();
				dirty = true;
			}
		}
	}

	/** UI thread: queue a pad hit for the audio thread. */
	/** Any thread (the panel, MAP-PUSH's audio thread): a pad hit. 2.41.0: the place taken with fetch_add, so two at the
	 *  same moment (a click and the Push) no longer write into the same place (one hit was lost); the place stays empty
	 *  (-1) until written. */
	void queuePad(int pad, float vel) {
		int w = padQw.fetch_add(1);
		padQ[w % 32] = pad | ((int) (vel * 127.f) << 8);
	}

	/** UI thread: after the audio thread let go of a ChopSet (and the panel too), delete it. */
	void collectTrash() {
		// hand finished analyses to the audio thread
		if (!incoming.load())
			if (ChopSet* c = loader->done.exchange(nullptr)) {
				incoming = c;
				loader->say("handed over", false);
			}
		if (taken.exchange(false))
			loader->say("in use", false);
		const ChopSet* ui = uiChops.load();
		for (auto& t : trash) {
			ChopSet* c = t.load();
			if (c && c != ui)
				delete t.exchange(nullptr);
		}
	}

	// ---------------------------------------------------------------- saving
	json_t* dataToJson() override {
		json_t* r = json_object();
		json_object_set_new(r, "version", json_integer(1));
		json_object_set_new(r, "style", json_integer(set.style));
		json_object_set_new(r, "keyAuto", json_boolean(set.keyAuto));
		json_object_set_new(r, "keyRoot", json_integer(set.key.root));
		json_object_set_new(r, "keyMinor", json_boolean(set.key.minor));
		json_object_set_new(r, "followKiste", json_integer(followKiste));
		json_object_set_new(r, "bassMode", json_integer(set.bassMode));
		json_object_set_new(r, "melMode", json_integer(set.melMode));
		json_object_set_new(r, "motivSel", json_integer(set.motivGroup));
		json_object_set_new(r, "motivNo", json_integer(motivNo));
		json_object_set_new(r, "motivSeed", json_integer(set.motivSeed));
		{
			json_t* md = json_array();
			for (int i = 0; i < 6; i++)
				json_array_append_new(md, json_real(set.motivPartDens[i]));
			json_object_set_new(r, "motivPartDens", md);
		}
		json_object_set_new(r, "padMode", json_integer(set.padMode));
		json_object_set_new(r, "groove", json_integer(set.drumMode));
		json_object_set_new(r, "chopPat", json_integer(set.chopPat));
		json_object_set_new(r, "chopMode", json_integer(chopMode));
		json_object_set_new(r, "newDetect", json_boolean(newDetect));
		json_object_set_new(r, "bank", json_integer(bank.load()));
		json_object_set_new(r, "warpOn", json_boolean(warpOn));
		json_object_set_new(r, "warpMode", json_integer(warpMode));
		json_object_set_new(r, "warpEngine", json_integer(warpEngine));
		json_object_set_new(r, "warpMul", json_real(warpMul));
		json_object_set_new(r, "loopBars", json_integer(loopBars));
		json_object_set_new(r, "lockChords", json_boolean(lockChords));
		json_object_set_new(r, "clockDiv", json_integer(clockDiv));
		json_object_set_new(r, "bakeChops", json_boolean(bakeChops));
		json_object_set_new(r, "running", json_boolean(running));
		json_object_set_new(r, "sample", json_string(samplePath.c_str()));
		json_object_set_new(r, "midiIn", midiIn.toJson());
		json_t* jp = json_array();
		for (const PadSet& ps : pads) {
			json_t* o = json_pack("[biiii]", ps.lock, ps.rev ? 1 : 0, (int) ps.pitch, (int) ps.chordRoot, (int) ps.chordQ);
			json_array_append_new(jp, o);
		}
		json_object_set_new(r, "pads", jp);
		json_t* jm = json_array();
		for (float v : moveMs)
			json_array_append_new(jm, json_real(v));
		json_object_set_new(r, "move", jm);
		patToJson(r, pat);
		if (song)
			json_object_set_new(r, "song", songToJson(song)); // the SONG page (Umbau 2026)
		int lk = 0;
		for (int t = 0; t < 5; t++)
			lk |= locked(t) ? 1 << t : 0;
		json_object_set_new(r, "hirn", json_pack("{s:i,s:i,s:s}", "v", 2, "locks", lk, "root", hhx::sampleFolder().c_str()));
		return r;
	}
	/** 2.42.0: what HIRN (a plugin of its own) asks for, from its UI thread: "pattern" (as patToJson) takes the parts in
	 *  "mask" (1 drums, 2 bass, 4 melody, 8 pads, 16 chops, 32 the chords); "modes": the tracks' modes, as they were. */
	std::vector<std::unique_ptr<HirnLib>> hirnLibs;
	void hirnDo(json_t* h) {
		if (json_t* m = json_object_get(h, "modes")) {
			int was[5] = {set.drumMode, set.bassMode, set.melMode == MEL_HIRN ? 1000 : set.motivGroup, set.padMode, set.chopPat};
			set.bassMode = clamp(geti(m, "bassMode", set.bassMode), 0, NUM_BASS_MODES - 1);
			set.melMode = clamp(geti(m, "melMode", set.melMode), 0, (int) MEL_HIRN);
			set.motivGroup = clamp(geti(m, "motivSel", set.motivGroup), -1, motivGroupCount() - 1);
			set.padMode = clamp(geti(m, "padMode", set.padMode), 0, NUM_PAD_MODES - 1);
			set.drumMode = clamp(geti(m, "groove", set.drumMode), 0, NUM_GROOVES - 1);
			set.chopPat = clamp(geti(m, "chopPat", set.chopPat), 0, NUM_CHOP_PATS - 1);
			// 2.43.0, "roll": the tracks whose kind changed play it at once (the locked ones stay)
			if (geti(h, "roll", 0)) {
				int now[5] = {set.drumMode, set.bassMode, set.melMode == MEL_HIRN ? 1000 : set.motivGroup, set.padMode, set.chopPat}, mk = 0;
				for (int t = 0; t < 5; t++)
					if (now[t] != was[t] && !locked(t))
						mk |= 1 << t;
				reqNew.fetch_or(mk);
			}
		}
		if (json_t* a = json_object_get(h, "lines")) { // 2.43.0: what the kind HIRN builds from
			std::unique_ptr<HirnLib> lib(new HirnLib);
			lib->style = geti(h, "style", -1);
			size_t i;
			json_t* o;
			json_array_foreach(a, i, o) {
				if (i >= 32)
					break;
				lib->items.emplace_back();
				HirnLib::Item& it = lib->items.back();
				patFromJson(json_object_get(o, "p"), it.p);
				it.kind = clamp(geti(o, "kind", 0), 0, 2);
				it.key.root = clamp(geti(o, "root", 5), 0, 11);
				it.key.minor = getb(o, "minor", true);
				if (json_t* w = json_object_get(o, "w"))
					it.w = (float) json_number_value(w);
				if (const char* f = json_string_value(json_object_get(o, "sample")))
					it.sample = sampleHash(f);
			}
			set.hirn = lib.get();
			hirnLibs.push_back(std::move(lib));
			if (hirnLibs.size() > 6) // (the audio thread is long done with the oldest)
				hirnLibs.erase(hirnLibs.begin());
		}
		json_t* pj = json_object_get(h, "pattern");
		if (!pj)
			return;
		int mask = geti(h, "mask", 0);
		Pattern in, p;
		patFromJson(pj, in);
		{
			std::lock_guard<std::mutex> lk(shareM);
			p = shared;
		}
		auto settings = [&](int t) { p.lenTrack[t] = in.lenTrack[t], p.swTrack[t] = in.swTrack[t], p.edited[t] = in.edited[t]; };
		if (mask & 1) {
			for (int v = 0; v < DRUMS; v++) {
				std::copy(in.drum[v], in.drum[v] + LEN, p.drum[v]);
				p.lenDrum[v] = in.lenDrum[v], p.swDrum[v] = in.swDrum[v];
			}
			settings(T_DRUMS);
		}
		if (mask & 2)
			std::copy(in.bass, in.bass + LEN, p.bass), settings(T_BASS);
		if (mask & 4)
			std::copy(in.mel, in.mel + LEN, p.mel), settings(T_MEL);
		if (mask & 8)
			std::copy(in.pad, in.pad + LEN, p.pad), settings(T_PAD);
		if (mask & 16)
			std::copy(in.chop, in.chop + LEN, p.chop), settings(T_CHOP);
		if (mask & 32)
			std::copy(in.bar, in.bar + BARS, p.bar);
		putFromGrid(p);
	}

	static int geti(json_t* o, const char* k, int d) {
		json_t* j = json_object_get(o, k);
		return j ? (int) json_integer_value(j) : d;
	}
	static bool getb(json_t* o, const char* k, bool d) {
		json_t* j = json_object_get(o, k);
		return j ? json_is_true(j) : d;
	}
	static float num(json_t* a, size_t i) { return (float) json_number_value(json_array_get(a, i)); }

	uint32_t mapCode = 0; // bumped by dataFromJson (MIDI-MAP of the buttons and fields)
	void dataFromJson(json_t* r) override {
		if (json_t* h = json_object_get(r, "hirnDo"))
			return hirnDo(h);
		mapCode++;
		if (song) {
			if (json_t* sj = json_object_get(r, "song"))
				songFromJson(song, sj);
		}
		set.style = clamp(geti(r, "style", set.style), 0, NUM_STYLES - 1);
		set.keyAuto = getb(r, "keyAuto", true);
		set.key.root = clamp(geti(r, "keyRoot", 5), 0, 11);
		set.key.minor = getb(r, "keyMinor", true);
		followKiste = clamp(geti(r, "followKiste", 0), 0, 2);
		set.bassMode = clamp(geti(r, "bassMode", 0), 0, NUM_BASS_MODES - 1);
		set.melMode = clamp(geti(r, "melMode", 0), 0, (int) MEL_HIRN);
		set.padMode = clamp(geti(r, "padMode", 0), 0, NUM_PAD_MODES - 1);
		// 2.7.0: the drums' field is the GROOVE (KIT / BREAK / BOTH went with the break: STYLE)
		set.drumMode = clamp(geti(r, "groove", G_STYLE), 0, NUM_GROOVES - 1);
		set.chopPat = clamp(geti(r, "chopPat", CP_AUTO), 0, NUM_CHOP_PATS - 1);
		set.motivGroup = clamp(geti(r, "motivSel", -1), -1, motivGroupCount() - 1);
		motivNo = clamp(geti(r, "motivNo", 1), 1, 99);
		set.motivSeed = 0;
		if (json_t* j = json_object_get(r, "motivSeed"))
			set.motivSeed = (uint32_t) json_integer_value(j);
		for (int i = 0; i < 6; i++)
			set.motivPartDens[i] = 1.f;
		if (json_t* md = json_object_get(r, "motivPartDens"))
			for (int i = 0; i < 6 && i < (int) json_array_size(md); i++)
				set.motivPartDens[i] = clamp((float) json_number_value(json_array_get(md, i)), 0.f, 1.f);
		chopMode = clamp(geti(r, "chopMode", 0), 0, NUM_CHOP_MODES - 1);
		newDetect = getb(r, "newDetect", false); // a patch from before 2.16.0: the old detection, cut as it was
		bank = clamp(geti(r, "bank", 0), 0, PADS / 16 - 1);
		warpOn = getb(r, "warpOn", false);
		warpMode = clamp(geti(r, "warpMode", WARP_AUTO), 0, NUM_WARP_MODES - 1);
		warpEngine = clamp(geti(r, "warpEngine", hhw::ENGINE_RUBBER), 0, hhw::NUM_ENGINES - 1);
		if (json_t* j = json_object_get(r, "warpMul"))
			warpMul = clamp((float) json_number_value(j), 0.25f, 4.f);
		{
			int lb = geti(r, "loopBars", 0);
			loopBars = (lb == 1 || lb == 2 || lb == 4 || lb == 8 || lb == 16) ? lb : 0;
		}
		if (!json_object_get(r, "bank"))
			params[CHOPS_PARAM].setValue((float) DEFAULT_CHOPS); // a patch from before CHOPS: this knob was DUST
		lockChords = getb(r, "lockChords", false);
		clockDiv = geti(r, "clockDiv", 1);
		if (clockDiv != 1 && clockDiv != 6 && clockDiv != 12)
			clockDiv = 1;
		bakeChops = getb(r, "bakeChops", false);
		running = getb(r, "running", false);
		if (json_t* m = json_object_get(r, "midiIn"))
			midiIn.fromJson(m);
		if (json_t* jp = json_object_get(r, "pads"))
			for (size_t i = 0; i < json_array_size(jp) && i < (size_t) PADS; i++) {
				json_t* o = json_array_get(jp, i);
				pads[i].lock = json_is_true(json_array_get(o, 0));
				pads[i].rev = num(o, 1) != 0.f;
				pads[i].pitch = (int8_t) num(o, 2);
				pads[i].chordRoot = (int8_t) num(o, 3);
				pads[i].chordQ = (int8_t) num(o, 4);
			}
		if (json_t* jm = json_object_get(r, "move")) {
			for (size_t i = 0; i < json_array_size(jm) && i < (size_t) PADS; i++)
				moveMs[i] = clamp((float) json_number_value(json_array_get(jm, i)), -250.f, 250.f);
			moveLoad = true;
		}
		if (json_object_get(r, "drums"))
			patFromJson(r, pat);
		dirty = true;
		json_t* js = json_object_get(r, "sample");
		samplePath = js ? json_string_value(js) : "";
		if (!samplePath.empty() && system::isFile(samplePath)) {
			cutCount = chopsWanted();
			startLoad(loader, samplePath, modeArg(), true, cutCount, warpCfg());
		}
	}

	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		for (PadSet& ps : pads)
			ps = PadSet();
		lockChords = false;
		set.drumMode = G_STYLE;
		set.chopPat = CP_AUTO;
		set.motivGroup = -1;
		for (int i = 0; i < 6; i++)
			set.motivPartDens[i] = 1.f;
		applyStyleDefaults();
		reqStyle = true;
	}

	// ---------------------------------------------------------------- UI-thread actions
	void loadSample() {
		std::string dir = samplePath.empty() ? hhx::sampleFolder() : system::getDirectory(samplePath);
		if (!hhx::sampleFolder().empty() && !samplePath.empty() &&
		    samplePath.compare(0, hhx::sampleFolder().size(), hhx::sampleFolder()) != 0)
			dir = hhx::sampleFolder(); // the last sample was outside the root folder: back to the root
		osdialog_filters* f = osdialog_filters_parse("WAV:wav,WAV");
		char* p = osdialog_file(OSDIALOG_OPEN, dir.empty() ? nullptr : dir.c_str(), nullptr, f);
		osdialog_filters_free(f);
		if (!p)
			return;
		samplePath = p;
		std::free(p);
		cutCount = chopsWanted();
		startLoad(loader, samplePath, modeArg(), false, cutCount, warpCfg());
	}
	void loadPath(const std::string& p) {
		std::string ext = string::lowercase(system::getExtension(p));
		if (ext != ".wav") {
			loader->say("only WAV files", true);
			return;
		}
		samplePath = p;
		cutCount = chopsWanted();
		startLoad(loader, samplePath, modeArg(), false, cutCount, warpCfg());
	}
	/** WARP as set on the panel, to the tempo playing now. UI thread. */
	WarpCfg warpCfg() {
		WarpCfg w;
		w.on = warpOn;
		w.mode = warpMode;
		w.engine = warpEngine;
		w.dst = bpmNow();
		w.mul = warpMul;
		warpFor = w.dst;
		return w;
	}
	/** WARP changed (on/off, mode, stretcher, x2 / /2, the tempo): warp the sample again. UI thread. */
	void rewarp() {
		if (loader->busy) {
			warpPending = true; // after the work that runs now
			return;
		}
		warpPending = false;
		if (const ChopSet* c = uiChops.load())
			startWarp(loader, c, warpCfg());
	}
	bool warpPending = false;
	/** NEW ALL (2.16.0): CHOPS and MOVE stay as set; the sample is cut again only when its cut does not match the CHOPS
	 *  knob (e.g. the knob moved while the loader was busy). Before 2.16.0 it went back to CHOPS 16 / MOVE 0. UI thread. */
	void freshCut() {
		int n = chopsWanted();
		const ChopSet* c = uiChops.load();
		if (c && !loader->busy && (cutCount != n || c->want != n)) {
			cutCount = n;
			startRecut(loader, c, modeArg(), n, warpCfg());
		}
	}
	int chopsWanted() { return clamp((int) std::round(params[CHOPS_PARAM].getValue()), MIN_CHOPS, PADS); }
	void setChopMode(int m) {
		if (m == chopMode)
			return;
		chopMode = m;
		cutCount = chopsWanted();
		if (const ChopSet* c = uiChops.load())
			startRecut(loader, c, modeArg(), cutCount, warpCfg());
	}
	/** 2.16.0, right-click: the new or the old transient detection; the loaded sample is cut again at once. */
	void setNewDetect(bool on) {
		if (on == newDetect)
			return;
		newDetect = on;
		cutCount = chopsWanted();
		if (const ChopSet* c = uiChops.load())
			startRecut(loader, c, modeArg(), cutCount, warpCfg());
	}
	/** UI thread: CHOPS turned (and resting): cut the sample anew into that many. */
	void setChopCount(int n) {
		if (n == cutCount || loader->busy)
			return;
		cutCount = n;
		if (const ChopSet* c = uiChops.load())
			startRecut(loader, c, modeArg(), n, warpCfg());
	}
	std::string saveChops() {
		const ChopSet* c = uiChops.load();
		if (!c)
			return "No sample loaded";
		std::string base = hhx::chopFolder();
		std::string dirName = hhx::freeName(base, c->data.name.empty() ? "chops" : c->data.name, "");
		std::string dir = system::join(base, dirName);
		try {
			system::createDirectories(dir);
			for (int i = 0; i < c->info.count; i++) {
				bool rev = bakeChops && pads[i].rev;
				int semis = bakeChops ? pads[i].pitch + (int) params[PITCH_PARAM].getValue() : 0;
				std::vector<uint8_t> w = writeWav(c->data, c->start[i], c->end[i], rev, semis);
				system::writeFile(system::join(dir, string::f("%s_chop%02d.wav", hhx::cleanName(c->data.name).c_str(), i + 1)), w);
			}
		}
		catch (Exception& e) {
			return e.what();
		}
		return "Saved to " + dir;
	}
	std::string exportMidi() {
		std::vector<uint8_t> f = hhx::midiFile(ren, params[BPM_PARAM].getValue(), params[SWING_PARAM].getValue() / 100.f, pads,
		                                       (int) params[PITCH_PARAM].getValue(), pat, -1, barsNow());
		std::string dir = hhx::midiFolder();
		std::string name = std::string("Chop ") + style().shortName;
		try {
			system::createDirectories(dir);
			std::string file = hhx::freeName(dir, name, ".mid");
			system::writeFile(system::join(dir, file), f);
			return "Saved " + file;
		}
		catch (Exception& e) {
			return e.what();
		}
	}
};

