// SPDX-License-Identifier: GPL-3.0-only
// GENRA CHOP (was GENRA HIP-HOP): the module. The engine (hh/Core) makes the patterns; this plays them (clock, swing, the drunk
// timing, rolls), plays the sample's chops (the break: GENRA CHOP BREAK), takes the pads from the mouse and MIDI, records them
// with REC, keeps the undo steps, loads and analyses samples in a worker thread, exports MIDI and the chops.
#include "GenraChopModule.hpp"
#include "ChopUI.hpp"
#include "GenraChopLayout.hpp"
#include "MidiLearn.hpp"
#include "hh/Song.hpp"

// MIDI-MAP (2.8): the buttons and fields by their place on the panel (BTN_PARAM + i, FLD_PARAM + i; only ever append)
static const MapCtl MAP_BTNS[] = {
    {hhl::STOP, "STOP"},
    {hhl::PLAY, "PLAY"},
    {hhl::SPLAY, "SAMPLE"},
    {hhl::BANK0, "BANK A"},
    {hhl::BANK1, "BANK B"},
    {hhl::BANK2, "BANK C"},
    {hhl::BANK3, "BANK D"},
    {hhl::LOAD, "LOAD SAMPLE"},
    {hhl::REC, "REC"},
    {hhl::LOCK, "LOCK"},
    {hhl::ROOT, "ROOT"},
    {hhl::UNDO, "UNDO"},
    {hhl::SAVE, "SAVE"},
    {hhl::CLEAR, "CLEAR"},
    {hhl::NEWALL, "NEW ALL"},
    {hhl::WARP, "WARP"},
    {hhl::WX2, "WARP x2"},
    {hhl::WD2, "WARP /2"},
    {hhl::LOOP, "LOOP"},
    {hhl::TNEW0, "NEW DRUMS"},
    {hhl::TNEW1, "NEW BASS"},
    {hhl::TNEW2, "NEW MELODY"},
    {hhl::TNEW3, "NEW PADS"},
    {hhl::TCLR0, "CLEAR DRUMS"},
    {hhl::TCLR1, "CLEAR BASS"},
    {hhl::TCLR2, "CLEAR MELODY"},
    {hhl::TCLR3, "CLEAR PADS"},
};
static const MapCtl MAP_FLDS[] = {
    {hhl::ERA, "ERA"},
    {hhl::STYLE, "STYLE"},
    {hhl::KEY, "KEY"},
    {hhl::MODE, "MODE"},
    {hhl::CPAT, "CHOP PATTERN"},
    {hhl::WMODE, "WARP MODE"},
    {hhl::LBARS, "LOOP BARS"},
    {hhl::TMODE0, "DRUMS MODE"},
    {hhl::TMODE1, "BASS MODE"},
    {hhl::TMODE2, "MOTIV GROUP"},
    {hhl::TMODE3, "PADS MODE"},
};

struct HHPad : widget::OpaqueWidget {
	GenraChop* module = nullptr;
	int slot = 0; // 0..15 on the panel; the chop: bank * 16 + slot
	int idx = 0;
	float flash = 0.f;
	uint32_t seenTick = 0;
	void step() override {
		idx = (module ? module->bank.load() * 16 : 0) + slot;
		if (module && module->lastPad.load() == idx && module->lastPadTick.load() != seenTick) {
			seenTick = module->lastPadTick.load();
			flash = 1.f;
		}
		flash = std::max(0.f, flash - 0.06f);
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& args) override {
		NVGcontext* vg = args.vg;
		const ChopSet* c = module ? module->uiChops.load() : nullptr;
		bool has = c && idx < c->info.count;
		NVGcolor fill = nvgLerpRGBA(C_PAD, nvgRGB(0xf2, 0xc9, 0x6a), flash * 0.85f);
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0.6f, 0.6f, box.size.x - 1.2f, box.size.y - 1.2f, 3.5f);
		nvgFillColor(vg, fill);
		nvgFill(vg);
		nvgStrokeColor(vg, C_PADEDGE);
		nvgStrokeWidth(vg, 1.2f);
		nvgStroke(vg);
		label(vg, uiBold(), box.size.x / 2, 8.f, std::to_string(idx + 1), 7.5f, C_INKDIM);
		if (!module || !has)
			return;
		const PadSet& ps = module->pads[idx];
		Chord ch = padChord(c->info, module->pads, idx);
		char name[16];
		if (ch.valid()) {
			ch.root = (ch.root + ps.pitch + module->pitchSemis() + 120) % 12; // 2.36.0: PITCH moves the names too
			chordName(ch, name, sizeof(name));
		}
		else
			snprintf(name, sizeof(name), "%s", c->info.chop[idx].kind == 2 ? "HIT" : "-");
		labelFit(vg, uiBold(), box.size.x / 2, box.size.y / 2 + 2.f, name, 10.5f, box.size.x - 5.f, ps.chordQ >= 0 ? C_RED : C_PADINK);
		std::string tags;
		if (ps.lock)
			tags += "L ";
		if (ps.rev)
			tags += "R ";
		if (ps.pitch)
			tags += string::f("%+d", ps.pitch);
		if (!tags.empty())
			labelFit(vg, uiBold(), box.size.x / 2, box.size.y - 6.f, tags, 7.f, box.size.x - 5.f, C_RED);
	}
	void onButton(const ButtonEvent& e) override {
		if (!module)
			return;
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && e.action == GLFW_PRESS) {
			module->queuePad(idx, 0.9f);
			e.consume(this);
		}
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT && e.action == GLFW_PRESS) {
			menu();
			e.consume(this);
		}
	}
	void menu() {
		GenraChop* m = module;
		int i = idx;
		ui::Menu* menu = createMenu();
		menu->addChild(createMenuLabel(string::f("Pad %d", i + 1)));
		menu->addChild(createBoolPtrMenuItem("Lock (stays through NEW and MUTATE)", "", &m->pads[i].lock));
		menu->addChild(createBoolPtrMenuItem("Reverse", "", &m->pads[i].rev));
		menu->addChild(createSubmenuItem("Pitch", string::f("%+d", m->pads[i].pitch), [=](ui::Menu* sub) {
			for (int p = -12; p <= 12; p++)
				sub->addChild(createCheckMenuItem(string::f("%+d", p), "", [=]() { return m->pads[i].pitch == p; },
				                                  [=]() { m->pads[i].pitch = (int8_t) p; }));
		}));
		const ChopSet* c = m->uiChops.load();
		std::string det = "-";
		if (c && i < c->info.count) {
			char nm[16];
			chordName(c->info.chop[i].chord, nm, sizeof(nm));
			det = nm;
		}
		menu->addChild(createSubmenuItem("Chord", m->pads[i].chordQ >= 0 ? "set by hand" : "detected", [=](ui::Menu* sub) {
			sub->addChild(createCheckMenuItem("As detected (" + det + ")", "", [=]() { return m->pads[i].chordQ < 0; }, [=]() {
				m->pads[i].chordQ = -1;
				m->reqRender = true;
			}));
			sub->addChild(createCheckMenuItem("No chord (a hit)", "", [=]() { return m->pads[i].chordQ == 99; }, [=]() {
				m->pads[i].chordQ = 99;
			}));
			for (int r = 0; r < 12; r++)
				sub->addChild(createSubmenuItem(NOTE_NAMES[r], "", [=](ui::Menu* s2) {
					for (int q = 0; q < NUM_QUALITIES; q++) {
						std::string nm = std::string(NOTE_NAMES[r]) + QUALITY_NAMES[q];
						s2->addChild(createCheckMenuItem(nm, "", [=]() { return m->pads[i].chordRoot == r && m->pads[i].chordQ == q; },
						                                 [=]() {
							                                 m->pads[i].chordRoot = (int8_t) r;
							                                 m->pads[i].chordQ = (int8_t) q;
						                                 }));
					}
				}));
		}));
	}
};

struct HHLcd : widget::Widget {
	GenraChop* module = nullptr;
	std::string learnText; // MIDI learn waiting (set by the panel)
	// 2.14.0 (sketch 1 Dec 2026, variant A): the text on the left, the track lanes on the right, the song along the bottom
	const float TEXT_W = 146.f, LANE_X = 152.f, LANE_W = 108.f, LANE_Y = 2.f, LANE_H = 27.f;
	const float SONG_X = 3.f, SONG_Y = 32.5f, SONG_H = 6.f;

	/** The row of the song strip under x (-1: none). */
	int rowAt(float x, const SongStrip& st) const {
		int total = 0;
		for (int b : st.bars)
			total += b;
		if (total <= 0)
			return -1;
		float w = box.size.x - 2 * SONG_X;
		float f = clamp((x - SONG_X) / w, 0.f, 0.9999f);
		int bar = (int) (f * total), acc = 0;
		for (size_t i = 0; i < st.bars.size(); i++) {
			acc += st.bars[i];
			if (bar < acc)
				return (int) i;
		}
		return -1;
	}
	void onButton(const ButtonEvent& e) override {
		if (module && e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT && e.pos.y >= SONG_Y - 1.5f &&
		    e.pos.y <= SONG_Y + SONG_H + 1.5f) {
			SongStrip st;
			songStrip(module->song, st);
			int r = rowAt(e.pos.x, st);
			if (r >= 0) {
				songJumpRow(module->song, r);
				e.consume(this);
				return;
			}
		}
		Widget::onButton(e);
	}

	void draw(const DrawArgs& args) override {
		NVGcontext* vg = args.vg;
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0, 0, box.size.x, box.size.y, 1.5f);
		nvgFillColor(vg, C_LCD);
		nvgFill(vg);
		auto f = lcdFont();
		NVGcolor ink2 = nvgRGB(0x3a, 0x4a, 0x2a), dim = nvgRGB(0x8c, 0x9e, 0x70);
		std::string l1 = "HOOK  EAST COAST BOOM BAP", l2 = "92 BPM  F#m  SW 58%", l3 = "NO SAMPLE - PRESS LOAD";
		if (module) {
			const Style& st = module->style();
			l1 = string::uppercase(st.name);
			int sp = module->songPart.load();
			if (sp >= 0 && sp < NUM_PARTS)
				l1 = std::string(PART_NAMES[sp]) + "  " + l1; // the part the page SONG plays
			char kn[16];
			keyName(module->shiftedKey(), kn, sizeof(kn)); // 2.36.0: the key PITCH plays in
			l2 = string::f("%3.0f BPM  %s%s  SW %2.0f%%", module->bpmNow(), kn, module->set.keyAuto ? "" : "*",
			               module->params[GenraChop::SWING_PARAM].getValue());
			int s = module->step.load();
			std::string bar = s >= 0 ? string::f("BAR %d.%d", s / STEPS + 1, (s % STEPS) / 4 + 1) : "STOP";
			const ChopSet* c = module->uiChops.load();
			if (module->loader->busy)
				l3 = "ANALYSING SAMPLE...";
			else if (c)
				l3 = bar + "  " + string::uppercase(c->data.name) + string::f("  %d CH", c->info.count);
			else {
				std::lock_guard<std::mutex> lk(module->loader->m);
				if (!module->loader->err.empty())
					l3 = string::uppercase("ERR: " + module->loader->err);
				else if (!module->loader->status.empty())
					l3 = string::uppercase(module->loader->status);
				else
					l3 = bar + "  NO SAMPLE";
			}
			if (module->rec)
				l3 = "REC  " + l3;
		}
		// a MIDI learn waiting: the whole display says so
		if (module && !learnText.empty()) {
			labelFit(vg, f, 6.f, box.size.y / 2, learnText, 10.f, box.size.x - 12.f, C_LCDINK, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			return;
		}
		labelFit(vg, f, 5.f, 7.5f, l1, 10.5f, TEXT_W - 5.f, C_LCDINK, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		labelFit(vg, f, 5.f, 17.5f, l2, 9.f, TEXT_W - 5.f, C_LCDINK, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		labelFit(vg, f, 5.f, 26.5f, l3, 7.5f, TEXT_W - 5.f, ink2, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);

		// ---- the lanes: per track the 16 steps of the bar that plays, the step that plays as a dark column
		static const char* const LN[NUM_TRACKS] = {"D", "B", "M", "P", "C"};
		uint16_t bits[NUM_TRACKS];
		int cur = 5;
		if (module) {
			for (int t = 0; t < NUM_TRACKS; t++)
				bits[t] = module->laneBits[t].load(std::memory_order_relaxed);
			cur = module->laneStep.load(std::memory_order_relaxed);
		}
		else {
			static const uint16_t demo[NUM_TRACKS] = {0x2491, 0x0509, 0x0c24, 0x0101, 0x29a5};
			for (int t = 0; t < NUM_TRACKS; t++)
				bits[t] = demo[t];
		}
		float lw = 6.f, sw = (LANE_W - lw) / STEPS, rh = LANE_H / NUM_TRACKS;
		if (cur >= 0 && cur < STEPS) {
			nvgBeginPath(vg);
			nvgRect(vg, LANE_X + lw + cur * sw, LANE_Y, sw, LANE_H);
			nvgFillColor(vg, ink2);
			nvgFill(vg);
		}
		for (int t = 0; t < NUM_TRACKS; t++) {
			float y = LANE_Y + t * rh;
			bool muted = module && module->muted(t);
			label(vg, f, LANE_X + 1.f, y + rh / 2 + 0.3f, LN[t], 5.6f, muted ? dim : C_LCDINK, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			for (int i = 0; i < STEPS; i++) {
				float x = LANE_X + lw + i * sw;
				bool on = bits[t] & (1u << i);
				bool now = i == cur;
				nvgBeginPath(vg);
				if (on)
					nvgRect(vg, x + 0.5f, y + 0.6f, sw - 1.f, rh - 1.2f);
				else
					nvgRect(vg, x + sw / 2 - 0.4f, y + rh / 2 - 0.4f, 0.8f, 0.8f);
				nvgFillColor(vg, on ? (now ? C_LCD : C_LCDINK) : (now ? C_LCD : dim));
				nvgFill(vg);
			}
		}

		// ---- the song along the bottom: the rows of the page SONG, where it plays; a click jumps there
		SongStrip st;
		if (module)
			songStrip(module->song, st);
		else {
			static const int dp[9] = {0, 1, 2, 1, 2, 3, 4, 2, 5}, db[9] = {4, 8, 8, 8, 8, 4, 4, 8, 4};
			for (int i = 0; i < 9; i++)
				st.part.push_back(dp[i]), st.bars.push_back(db[i]);
			st.cur = 2;
			st.playing = true;
		}
		int total = 0;
		for (int b : st.bars)
			total += b;
		float W = box.size.x - 2 * SONG_X;
		if (total <= 0) {
			labelFit(vg, f, box.size.x / 2, SONG_Y + SONG_H / 2, "NO SONG  -  MAKE SONG ON THE PAGE SONG", 6.f, W, dim);
			return;
		}
		float x = SONG_X;
		for (size_t i = 0; i < st.bars.size(); i++) {
			float w = W * st.bars[i] / total;
			bool now = st.playing && (int) i == st.cur;
			int p = st.part[i];
			// the parts in three shades (the LCD has one ink): HOOK dark, VERSE middle, the others light
			NVGcolor fill = now ? C_LCDINK : p == P_HOOK ? nvgLerpRGBA(C_LCD, C_LCDINK, 0.55f)
			                                : p == P_VERSE ? nvgLerpRGBA(C_LCD, C_LCDINK, 0.35f) : dim;
			nvgBeginPath(vg);
			nvgRect(vg, x + 0.4f, SONG_Y, std::max(0.6f, w - 0.8f), SONG_H);
			nvgFillColor(vg, fill);
			nvgFill(vg);
			if (now) {
				nvgBeginPath(vg);
				nvgRect(vg, x - 0.2f, SONG_Y - 0.7f, w + 0.4f, SONG_H + 1.4f);
				nvgStrokeColor(vg, C_LCDINK);
				nvgStrokeWidth(vg, 0.6f);
				nvgStroke(vg);
			}
			if (w > 9.f) {
				std::string nm = p >= 0 && p < NUM_PARTS ? PART_NAMES[p] : "PATT";
				if (w < 20.f)
					nm = nm.substr(0, 1);
				labelFit(vg, f, x + w / 2, SONG_Y + SONG_H / 2 + 0.3f, nm, 5.f, w - 2.f, now || p == P_HOOK ? C_LCD : C_LCDINK);
			}
			x += w;
		}
		// where it plays: a small mark over the strip
		if (st.playing && st.cur >= 0 && st.cur < (int) st.bars.size()) {
			int before = 0;
			for (int i = 0; i < st.cur; i++)
				before += st.bars[i];
			float pos = (before + std::min(st.bar, st.bars[st.cur] - 1) + 0.5f) / total;
			float px = SONG_X + W * pos;
			nvgBeginPath(vg);
			nvgMoveTo(vg, px - 1.6f, SONG_Y - 2.4f);
			nvgLineTo(vg, px + 1.6f, SONG_Y - 2.4f);
			nvgLineTo(vg, px, SONG_Y - 0.6f);
			nvgClosePath(vg);
			nvgFillColor(vg, C_LCDINK);
			nvgFill(vg);
		}
	}
};

struct HHWave : widget::OpaqueWidget {
	GenraChop* module = nullptr;
	// 2.6.0: the cut by hand. Drag a chop line = move that cut; double-click on a line = that chop goes (merged into
	// the one before), double-click elsewhere = a new chop there. Without a sample a click loads one.
	int dragChop = -1;    // the cut being dragged
	float dragX = 0.f;    // where it is (px)
	float pressX = 0.f;
	int hover = -1;
	const ChopSet* set() const { return module ? module->uiChops.load() : nullptr; }
	/** The cut line nearest to x (within 4 px), or -1. */
	int lineAt(float x) const {
		const ChopSet* c = set();
		if (!c || !c->data.frames())
			return -1;
		float w = box.size.x;
		int best = -1;
		float bd = 4.f;
		for (int p = 0; p < c->info.count; p++) {
			float lx = w * c->start[p] / c->data.frames(); // where it is drawn (with MOVE)
			if (std::fabs(lx - x) <= bd)
				bd = std::fabs(lx - x), best = p;
		}
		return best;
	}
	size_t frameAt(float x) const {
		const ChopSet* c = set();
		if (!c)
			return 0;
		float f = clamp(x / box.size.x, 0.f, 1.f);
		return std::min(c->data.frames() ? c->data.frames() - 1 : 0, (size_t) (f * c->data.frames()));
	}
	std::vector<size_t> cuts() const {
		const ChopSet* c = set();
		std::vector<size_t> st;
		if (c)
			st.assign(c->cutStart, c->cutStart + c->info.count);
		return st;
	}
	void onButton(const ButtonEvent& e) override {
		if (!module || e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;
		if (e.action == GLFW_PRESS) {
			if (!set()) {
				if (!module->loader->busy)
					module->loadSample();
				e.consume(this);
				return;
			}
			pressX = e.pos.x;
			dragChop = module->loader->busy ? -1 : lineAt(e.pos.x);
			dragX = e.pos.x;
			e.consume(this);
		}
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (dragChop < 0)
			return;
		float z = APP->scene->rackScroll->getZoom();
		dragX += e.mouseDelta.x / z;
	}
	void onDragEnd(const DragEndEvent& e) override {
		int p = dragChop;
		dragChop = -1;
		const ChopSet* c = set();
		if (p < 0 || !c || std::fabs(dragX - pressX) < 1.5f || module->loader->busy)
			return;
		std::vector<size_t> st = cuts();
		if (p >= (int) st.size())
			return;
		// between its neighbours (10 ms room), on the quietest point nearby
		size_t gap = (size_t) (0.01f * c->data.sampleRate);
		size_t lo = p > 0 ? st[p - 1] + gap : 0;
		size_t hi = p + 1 < (int) st.size() ? st[p + 1] - std::min(st[p + 1], gap) : c->data.frames() - 1;
		size_t f = nearZero(c->data, frameAt(dragX));
		if (lo > hi)
			return;
		st[p] = std::max(lo, std::min(hi, f));
		startEdit(module->loader, c, st, Loader::EDIT_MOVE, p);
	}
	void onDoubleClick(const DoubleClickEvent& e) override {
		const ChopSet* c = set();
		if (!module || !c || module->loader->busy)
			return;
		std::vector<size_t> st = cuts();
		int p = lineAt(pressX);
		if (p >= 0) {
			if (st.size() < 2)
				return;
			st.erase(st.begin() + p);
			startEdit(module->loader, c, st, Loader::EDIT_DELETE, p);
		}
		else {
			if ((int) st.size() >= PADS)
				return;
			size_t f = nearZero(c->data, frameAt(pressX));
			int at = 0;
			while (at < (int) st.size() && st[at] < f)
				at++;
			st.insert(st.begin() + at, f);
			startEdit(module->loader, c, st, Loader::EDIT_INSERT, at);
		}
		e.consume(this);
	}
	void onHover(const HoverEvent& e) override {
		hover = lineAt(e.pos.x);
		OpaqueWidget::onHover(e);
	}
	void onLeave(const LeaveEvent& e) override {
		hover = -1;
		OpaqueWidget::onLeave(e);
	}
	void draw(const DrawArgs& args) override {
		NVGcontext* vg = args.vg;
		const ChopSet* c = module ? module->uiChops.load() : nullptr;
		float w = box.size.x, h = box.size.y;
		if (!c || c->peaks.empty()) {
			label(vg, uiBold(), w / 2, h / 2, module && module->loader->busy ? "ANALYSING..." : "CLICK HERE OR PRESS LOAD", 9.f,
			      nvgRGB(0x8f, 0x8a, 0x7c));
			return;
		}
		size_t total = c->data.frames();
		// the chop MOVE works on (last hit by hand): a frame
		int sp = module->selPad.load();
		if (sp >= 0 && sp < c->info.count && total) {
			float x0 = w * c->start[sp] / total, x1 = w * c->end[sp] / total;
			nvgBeginPath(vg);
			nvgRect(vg, x0, 0.5f, std::max(1.f, x1 - x0), h - 1.f);
			nvgStrokeColor(vg, C_YELLOW);
			nvgStrokeWidth(vg, 1.f);
			nvgStroke(vg);
		}
		// the chop playing right now
		int lp = module->lastPad.load();
		if (lp >= 0 && lp < c->info.count && total) {
			float x0 = w * c->start[lp] / total, x1 = w * c->end[lp] / total;
			nvgBeginPath(vg);
			nvgRect(vg, x0, 0, x1 - x0, h);
			nvgFillColor(vg, nvgRGBA(0xa9, 0xb9, 0x8c, 0x30));
			nvgFill(vg);
		}
		nvgBeginPath(vg);
		size_t n = c->peaks.size();
		for (size_t i = 0; i < n; i++) {
			float x = w * i / (n - 1), a = c->peaks[i] * h * 0.48f;
			nvgRect(vg, x, h / 2 - a, waveMin(w / n), 2 * a);
		}
		nvgFillColor(vg, waveCol());
		nvgFill(vg);
		// SAMPLE: where the whole sample is playing
		float sp2 = module->samplePos.load();
		if (sp2 >= 0.f && sp2 <= 1.f) {
			nvgBeginPath(vg);
			nvgRect(vg, w * sp2 - 0.6f, 0, 1.2f, h);
			nvgFillColor(vg, C_YELLOW);
			nvgFill(vg);
		}
		// LOOP: the window says so (the line shows where the loop is)
		if (module->loopPub.load())
			label(vg, uiBold(), 4.f, h - 5.f, string::f("LOOP  %d BAR%s", module->loopBarsPub.load(), module->loopBarsPub.load() > 1 ? "S" : ""), 7.f,
			      C_YELLOW, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		for (int p = 0; p < c->info.count; p++) {
			float x = total ? w * c->start[p] / total : 0.f;
			bool hl = p == hover || p == dragChop;
			nvgBeginPath(vg);
			nvgRect(vg, x - (hl ? 0.4f : 0.f), 0, hl ? 1.6f : 0.8f, h);
			nvgFillColor(vg, hl && dragChop < 0 ? C_YELLOW : C_RED);
			nvgFill(vg);
			label(vg, uiBold(), x + 2.f, 5.f, std::to_string(p + 1), 6.5f, nvgRGB(0xd8, 0xd1, 0xbf), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		}
		// a cut being dragged: where it will go
		if (dragChop >= 0) {
			float x = clamp(dragX, 0.f, w);
			nvgBeginPath(vg);
			nvgRect(vg, x - 0.8f, 0, 1.6f, h);
			nvgFillColor(vg, C_YELLOW);
			nvgFill(vg);
			nvgBeginPath(vg);
			nvgMoveTo(vg, x - 3.f, 0);
			nvgLineTo(vg, x + 3.f, 0);
			nvgLineTo(vg, x, 4.f);
			nvgClosePath(vg);
			nvgFill(vg);
			std::string t = string::f("CHOP %d", dragChop + 1);
			nvgBeginPath(vg);
			nvgRoundedRect(vg, x - 14.f, h - 10.f, 28.f, 9.f, 1.5f);
			nvgFill(vg);
			label(vg, uiBold(), x, h - 5.5f, t, 6.f, C_GRAPH);
		}
		if (module->loader->busy)
			label(vg, uiBold(), w - 4.f, h - 5.f, "CUTTING...", 6.5f, C_YELLOW, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
	}
};

struct HHBars : widget::Widget {
	GenraChop* module = nullptr;
	void draw(const DrawArgs& args) override {
		int s = module ? module->step.load() : 16;
		for (int i = 0; i < BARS; i++) {
			float w = box.size.x / BARS;
			nvgBeginPath(args.vg);
			nvgRoundedRect(args.vg, i * w + 1.5f, 0, w - 3.f, box.size.y, 1.8f);
			nvgFillColor(args.vg, s >= 0 && s / STEPS == i ? C_RED : C_GRAPH);
			nvgFill(args.vg);
		}
	}
};

/** 2.11.0: M (MUTE) and L (LOCK) of a track: a small key in the header that lights when on (red / yellow). The
 * param is the state (MAP-X and MIDI-MAP switch the same); a click toggles it. */
struct HHChip : app::ParamWidget {
	char letter = 'M';
	std::function<bool()> learning;
	void onEnter(const EnterEvent& e) override { ParamWidget::onEnter(e); }
	void onDoubleClick(const DoubleClickEvent& e) override { e.consume(this); }
	void draw(const DrawArgs& args) override {
		engine::ParamQuantity* pq = getParamQuantity();
		bool on = pq && pq->getValue() > 0.5f;
		NVGcolor c = on ? (letter == 'M' ? C_RED : C_YELLOW) : nvgRGB(0x55, 0x53, 0x4f);
		nvgBeginPath(args.vg);
		nvgRoundedRect(args.vg, 0, 0, box.size.x, box.size.y, 1.8f);
		nvgFillColor(args.vg, c);
		nvgFill(args.vg);
		std::string t(1, letter);
		label(args.vg, uiBold(), box.size.x / 2, box.size.y / 2 + 0.5f, t, 8.5f,
		      on && letter == 'L' ? C_YELLOWINK : C_CREAM);
		if (learning && learning())
			learnRing(args.vg, box.size.x, box.size.y);
		ParamWidget::draw(args);
	}
	void onButton(const ButtonEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && e.action == GLFW_PRESS && (e.mods & RACK_MOD_MASK) == 0) {
			ParamWidget::onButton(e); // touch the param (MIDI-MAP learns it)
			if (engine::ParamQuantity* pq = getParamQuantity())
				pq->setValue(pq->getValue() > 0.5f ? 0.f : 1.f);
			e.consume(this);
			return;
		}
		ParamWidget::onButton(e); // right-click: Rack's param menu (MIDI-MAP)
	}
};

/** 2.11.0: a muted track fades a little (a veil in the case colour over its card). */
struct HHFade : widget::TransparentWidget {
	GenraChop* module = nullptr;
	int track = 0;
	void draw(const DrawArgs& args) override {
		if (!module || !module->muted(track))
			return;
		nvgBeginPath(args.vg);
		nvgRoundedRect(args.vg, 0, 0, box.size.x, box.size.y, 3.f);
		nvgFillColor(args.vg, nvgRGBA(0xd8, 0xd1, 0xbf, 0x80));
		nvgFill(args.vg);
	}
};

/** WARP's tempo: the sample's (found, x2 / /2) > the beat's; while working "WARPING". */
/** LOOP's length: a field whose text shrinks to fit (it is narrow). */
struct LoopBarsField : HHField {
	void draw(const DrawArgs& args) override {
		if (learning && learning())
			learnRing(args.vg, box.size.x, box.size.y);
		labelFit(args.vg, uiBold(), 4.f, box.size.y / 2 + 0.5f, value ? value() : "", 9.f, box.size.x - 12.f, C_CREAM,
		         NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		float x = box.size.x - 6.f, y = box.size.y / 2;
		nvgBeginPath(args.vg);
		nvgMoveTo(args.vg, x - 2.6f, y - 1.3f);
		nvgLineTo(args.vg, x + 2.6f, y - 1.3f);
		nvgLineTo(args.vg, x, y + 1.7f);
		nvgClosePath(args.vg);
		nvgFillColor(args.vg, C_RED);
		nvgFill(args.vg);
	}
};

struct WarpBpm : widget::Widget {
	GenraChop* module = nullptr;
	void draw(const DrawArgs& args) override {
		NVGcontext* vg = args.vg;
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0, 0, box.size.x, box.size.y, 1.5f);
		nvgFillColor(vg, C_LCD);
		nvgFill(vg);
		std::string t = "-- BPM";
		if (module) {
			const ChopSet* c = module->uiChops.load();
			float src = c ? (c->source ? c->source->bpm : c->bpm) * module->warpMul : 0.f;
			if (module->loader->busy && module->warpOn)
				t = "WARPING...";
			else if (src > 0.f && module->warpOn)
				t = string::f("%.0f > %.0f BPM", src, module->bpmNow());
			else if (src > 0.f)
				t = string::f("%.1f BPM", src);
		}
		labelFit(vg, lcdFont(), box.size.x / 2, box.size.y / 2 + 0.5f, t, 11.f, box.size.x - 6.f, C_LCDINK);
	}
};

// the SONG page (ChopAblauf.cpp, Umbau 2026)
void buildSongPage(widget::Widget* page, GenraChop* host, const uint32_t* code,
                   std::function<void(HHButton*, const std::string&, const std::string&)> reg,
                   std::function<void(HHField*, const std::string&, const std::string&)> regField, std::string* msg,
                   float* msgTime);
void songStep(GenraChop* host, float dt);
void songRequest(ChopAblauf* s, int what);

struct GenraChopWidget : ModuleWidget, ml::LearnHost {
	widget::Widget* songPage = nullptr;      // the page SONG (over the panel)
	std::vector<widget::Widget*> mainOnly;    // what the page SONG covers (shown on MAIN only)
	std::string songMsg;
	float songMsgTime = 0.f;
	int pageShown = -1;
	// MOTIV (2.11.0): VARY, RANGE, OCT turn the same motif, once the knob rests a moment (one UNDO step per turn)
	float motivLast[3] = {-9.f, -9.f, -9.f};
	float motivIdle = 9.f;
	bool motivDirty = false, motivSeen = false;
	uint32_t motivCode = 0;
	bool songPageOn() const {
		return module && module->params[GenraChop::PAGE_PARAM].getValue() >= 0.5f;
	}
	bool mapDone = false;
	ml::Learner learn;
	HHLcd* lcd = nullptr;
	float takenCheck = 0.f;
	ml::Learner* learner() override { return &learn; }
	float lastStop = -10.f;
	int chopsSeen = -1;
	float chopsRest = 0.f;
	float warpSeen = -1.f, warpRest = 0.f;
	std::string note; // last export message
	float noteTime = 0.f;

	template <typename T>
	T* at(const float* r) {
		T* w = new T();
		w->box = rectOf(r);
		addChild(w);
		return w;
	}
	HHButton* button(const float* r, const char* text, NVGcolor col, std::function<void()> act) {
		HHButton* b = at<HHButton>(r);
		b->text = text;
		b->col = col;
		b->act = act;
		return b;
	}
	/** Registers a control for MIDI learn: its right-click menu, its ring while learning. */
	void learnButton(HHButton* b, const std::string& id, const std::string& lab) {
		ml::Target t;
		t.id = id;
		t.label = lab;
		t.btn = b;
		learn.targets.push_back(t);
		b->rightMenu = [=](ui::Menu* m) {
			m->addChild(createMenuLabel(lab));
			learn.appendTargetMenu(m, id);
		};
		b->learning = [=]() { return learn.learning == id; };
	}
	void learnField(HHField* f, const std::string& id, const std::string& lab) {
		ml::Target t;
		t.id = id;
		t.label = lab;
		t.field = f;
		learn.targets.push_back(t);
		f->rightMenu = [=](ui::Menu* m) {
			m->addChild(createMenuLabel(lab));
			learn.appendTargetMenu(m, id);
		};
		f->learning = [=]() { return learn.learning == id; };
	}
	template <class K>
	void knob(const float* p, GenraChop* m, int id, const std::string& lab, float fine = 1.f) {
		addParam(createParamCentered<ml::LearnKnob<K>>(Vec(p[0], p[1]), m, id));
		ml::Target t;
		t.id = string::f("p%d", id);
		t.label = lab;
		t.param = id;
		t.fine = fine;
		learn.targets.push_back(t);
	}

	HHField* pbars = nullptr;
	GenraChopWidget(GenraChop* m) {
		setModule(m);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/GenraChop.svg")));
		using M = GenraChop;
		learn.kind = "chop";
		learn.module = m;
		learn.ins = m ? m->ctrl : nullptr;
		if (m)
			learn.restorePorts();
		// header
		HHButton* stop = button(hhl::STOP, "STOP", C_GRAPH, [=]() {
			if (!m)
				return;
			float now = (float) system::getTime();
			if (!m->running && now - lastStop < 0.5f)
				m->reqKill = true; // twice: cut the chops still ringing too
			if (songPageOn() && m->song) { // the page SONG: the song stops (twice: back to its start)
				songRequest(m->song, 2);
				return;
			}
			m->running = false;
			lastStop = now;
		});
		stop->symbol = 2;
		learnButton(stop, "stop", "STOP");
		HHButton* play = button(hhl::PLAY, "PLAY", C_RED, [=]() {
			if (m && songPageOn() && m->song)
				songRequest(m->song, 1); // the page SONG: the pad (PATT) or the song from the row picked
			else if (m)
				m->running = true;
		});
		play->symbol = 1;
		play->lit = [=]() { return m && m->running; };
		learnButton(play, "play", "PLAY");
		HHButton* smp = button(hhl::SPLAY, "SAMPLE", C_YELLOW, [=]() {
			if (m)
				m->reqSample = m->samplePlaying ? 2 : 1;
		});
		smp->textCol = C_YELLOWINK;
		smp->lit = [=]() { return m && m->samplePlaying; };
		learnButton(smp, "sample", "SAMPLE");
		knob<HHKnobSmall>(hhl::BPM, m, M::BPM_PARAM, "BPM");
		knob<HHKnobSmall>(hhl::SWING, m, M::SWING_PARAM, "SWING");
		knob<HHKnobSmall>(hhl::VOL, m, M::VOL_PARAM, "CHOP level");
		// LCD, fields
		lcd = at<HHLcd>(hhl::LCD);
		lcd->module = m;
		HHField* era = at<HHField>(hhl::ERA);
		era->value = [=]() { return std::string("ERA  ") + ERA_NAMES[m ? m->style().era : 1]; };
		era->count = []() { return (int) NUM_ERAS; };
		era->current = [=]() { return m ? m->style().era : 1; };
		era->item = [](int i) { return std::string(ERA_NAMES[i]); };
		era->choose = [=](int i) {
			if (!m || i == m->style().era)
				return;
			int list[NUM_STYLES];
			stylesInEra(i, list, NUM_STYLES);
			chooseStyle(m, list[0]);
		};
		learnField(era, "era", "ERA");
		HHField* sty = at<HHField>(hhl::STYLE);
		sty->value = [=]() { return std::string("STYLE  ") + (m ? m->style().name : "East Coast Boom Bap"); };
		sty->count = [=]() { return m ? stylesInEra(m->style().era, nullptr, 0) : 0; };
		sty->current = [=]() { return m ? styleIndexInEra(m->set.style) : 0; };
		sty->item = [=](int i) {
			int list[NUM_STYLES];
			stylesInEra(m->style().era, list, NUM_STYLES);
			return std::string(STYLES[list[i]].name);
		};
		sty->choose = [=](int i) {
			int list[NUM_STYLES];
			stylesInEra(m->style().era, list, NUM_STYLES);
			chooseStyle(m, list[i]);
		};
		learnField(sty, "style", "STYLE");
		// 2.15.0: BARS, the pattern's length (1, 2 or 4 bars; also by MIDI-MAP and the mouse wheel)
		pbars = at<HHField>(hhl::PBARS);
		pbars->value = [=]() { return string::f("BARS %d", m ? m->barsNow() : 4); };
		pbars->count = []() { return 3; };
		pbars->current = [=]() { return !m ? 2 : m->barsNow() == 1 ? 0 : m->barsNow() == 2 ? 1 : 2; };
		pbars->item = [](int i) {
			return i == 0 ? std::string("1 bar") : i == 1 ? std::string("2 bars (bar 1 and the 4th, its end)") : std::string("4 bars");
		};
		pbars->choose = [=](int i) {
			if (m)
				m->params[GenraChop::BARS_PARAM].setValue(i * 0.5f);
		};
		learnField(pbars, "bars", "BARS");
		HHField* key = at<HHField>(hhl::KEY);
		key->value = [=]() {
			if (!m)
				return std::string("KEY  Auto");
			char kn[16];
			keyName(m->set.key, kn, sizeof(kn));
			return std::string("KEY  ") + (m->set.keyAuto ? "Auto " : "") + kn;
		};
		key->count = []() { return 25; };
		key->current = [=]() { return !m || m->set.keyAuto ? 0 : 1 + m->set.key.root * 2 + (m->set.key.minor ? 1 : 0); };
		key->item = [](int i) {
			if (i == 0)
				return std::string("Auto (from the sample)");
			Key k;
			k.root = (i - 1) / 2;
			k.minor = (i - 1) % 2;
			char kn[16];
			keyName(k, kn, sizeof(kn));
			return std::string(kn) + (k.minor ? " minor" : " major");
		};
		key->choose = [=](int i) {
			if (!m)
				return;
			if (i == 0) {
				m->set.keyAuto = true;
				if (const ChopSet* c = m->uiChops.load())
					m->set.key = c->info.key;
			}
			else {
				m->set.keyAuto = false;
				m->set.key.root = (i - 1) / 2;
				m->set.key.minor = (i - 1) % 2;
			}
			m->reqNew.fetch_or((1 << T_BASS) | (1 << T_MEL) | (1 << T_PAD));
		};
		learnField(key, "key", "KEY");
		// the pads
		for (int i = 0; i < 16; i++) {
			const float* r = i == 0 ? hhl::PAD0 : i == 1 ? hhl::PAD1 : i == 2 ? hhl::PAD2 : i == 3 ? hhl::PAD3 : i == 4 ? hhl::PAD4
			                 : i == 5 ? hhl::PAD5 : i == 6 ? hhl::PAD6 : i == 7 ? hhl::PAD7 : i == 8 ? hhl::PAD8 : i == 9 ? hhl::PAD9
			                 : i == 10 ? hhl::PAD10 : i == 11 ? hhl::PAD11 : i == 12 ? hhl::PAD12 : i == 13 ? hhl::PAD13
			                 : i == 14 ? hhl::PAD14 : hhl::PAD15;
			HHPad* p = at<HHPad>(r);
			p->module = m;
			p->slot = (3 - i / 4) * 4 + i % 4; // as on an MPC (and the MPD218): pad 1 bottom left
			p->idx = p->slot;
		}
		// the pad banks A-D: 64 chops at most
		const float* BK[4] = {hhl::BANK0, hhl::BANK1, hhl::BANK2, hhl::BANK3};
		for (int i = 0; i < 4; i++) {
			HHButton* b = button(BK[i], i == 0 ? "A" : i == 1 ? "B" : i == 2 ? "C" : "D", C_GRAPH, [=]() {
				if (m)
					m->bank = i;
			});
			b->fontSize = 8.f;
			b->colOf = [=]() { return m && m->bank.load() == i ? C_RED : C_GRAPH; };
			// a bank without chops (the sample has fewer) stays dim
			b->textColOf = [=]() {
				const ChopSet* c = m ? m->uiChops.load() : nullptr;
				return (c && c->info.count <= i * 16) ? nvgRGB(0x77, 0x73, 0x6a) : C_CREAM;
			};
			learnButton(b, string::f("bank%d", i), string::f("PAD BANK %c", 'A' + i));
		}
		// CHOP: the cut (narrow since 2.7.0: its text shrinks to fit) and the kind of chop pattern next to it
		HHField* mode = at<LoopBarsField>(hhl::MODE);
		mode->light = true; // dark mode: light grey (Transient, 14 Dec 2026)
		mode->value = [=]() { int c = m ? m->chopMode : 0; return std::string(c == CM_TRANSIENT ? "Trans" : CHOP_MODES[c]); };  // short in the field, full in the menu
		mode->count = []() { return (int) NUM_CHOP_MODES; };
		mode->current = [=]() { return m ? m->chopMode : 0; };
		mode->item = [](int i) { return std::string(CHOP_MODES[i]); };
		mode->choose = [=](int i) {
			if (m)
				m->setChopMode(i);
		};
		learnField(mode, "chopmode", "CHOP mode");
		HHField* cpat = at<LoopBarsField>(hhl::CPAT);
		cpat->value = [=]() {
			int k = m ? m->set.chopPat : 0;
			return k == CP_AUTO ? std::string("PAT AUTO") : std::string(CHOP_PAT_NAMES[k]);
		};
		cpat->count = []() { return (int) NUM_CHOP_PATS; };
		cpat->current = [=]() { return m ? m->set.chopPat : 0; };
		cpat->item = [](int i) { return std::string(CHOP_PAT_TEXT[i]); };
		cpat->choose = [=](int i) {
			if (!m || i == m->set.chopPat)
				return;
			m->set.chopPat = i;
			m->reqNew.fetch_or(1 << T_CHOP); // only the chop track is rolled anew
		};
		learnField(cpat, "choppat", "CHOP pattern");
		knob<HHKnob>(hhl::MUTATE, m, M::MUTATE_PARAM, "MUTATE");
		knob<HHKnob>(hhl::PITCH, m, M::PITCH_PARAM, "PITCH");
		knob<HHKnob>(hhl::CHOPS, m, M::CHOPS_PARAM, "CHOPS");
		knob<HHKnob>(hhl::MOVE, m, M::MOVE_PARAM, "MOVE", 0.25f);
		// LOAD SAMPLE: big and yellow, right under the waveform (used often)
		HHButton* load = button(hhl::LOAD, "LOAD SAMPLE", C_YELLOW, [=]() {
			if (m)
				m->loadSample();
		});
		load->textCol = C_YELLOWINK;
		learnButton(load, "load", "LOAD SAMPLE");
		HHButton* rec = button(hhl::REC, "REC", C_RED, [=]() {
			if (m)
				m->rec = !m->rec;
		});
		rec->lit = [=]() { return m && m->rec; };
		learnButton(rec, "rec", "REC");
		HHButton* lock = button(hhl::LOCK, "LOCK", C_GRAPH, [=]() {
			if (m)
				m->lockChords = !m->lockChords;
		});
		lock->lit = [=]() { return m && m->lockChords; };
		learnButton(lock, "lock", "LOCK");
		HHButton* root = button(hhl::ROOT, "ROOT", C_GRAPH, [=]() {
			if (m)
				m->rootHeld = true;
		});
		root->release = [=]() {
			if (m)
				m->rootHeld = false;
		};
		learnButton(root, "root", "ROOT");
		learnButton(button(hhl::UNDO, "UNDO", C_GRAPH, [=]() {
			if (m)
				m->reqUndo = true;
		}), "undo", "UNDO");
		learnButton(button(hhl::SAVE, "SAVE", C_GRAPH, [=]() {
			if (m)
				say(m->saveChops());
		}), "save", "SAVE");
		// CLEAR: alone the whole chop pattern; held while pads are hit, only those pads' hits
		HHButton* clr = button(hhl::CLEAR, "CLEAR", C_GRAPH, [=]() {
			if (!m)
				return;
			m->clearUsed = false;
			m->clearHeld = true;
		});
		clr->release = [=]() {
			if (!m)
				return;
			m->clearHeld = false;
			if (!m->clearUsed)
				m->reqClearAll = true;
		};
		clr->lit = [=]() { return m && m->clearHeld; };
		learnButton(clr, "clear", "CLEAR");
		learnButton(button(hhl::NEWALL, "NEW ALL", C_RED, [=]() {
			if (!m)
				return;
			if (!m->locked(T_CHOP)) // LOCK CHOP (2.10.0): the cut stays as it is
				m->freshCut(); // CHOPS and MOVE stay as set (2.16.0)
			m->reqNew.fetch_or(1 << 5);
		}), "newall", "NEW ALL");
		// the waveform and the tracks
		HHWave* wave = at<HHWave>(hhl::WAVE);
		wave->module = m;
		// WARP: the strip under the waveform, the stretcher top right in it
		HHButton* warp = button(hhl::WARP, "WARP", nvgRGB(0x55, 0x53, 0x4f), [=]() {
			if (!m)
				return;
			m->warpOn = !m->warpOn;
			m->rewarp();
		});
		warp->colOf = [=]() { return m && m->warpOn ? C_RED : nvgRGB(0x55, 0x53, 0x4f); };
		learnButton(warp, "warp", "WARP");
		HHField* wmode = at<HHField>(hhl::WMODE);
		wmode->count = []() { return (int) NUM_WARP_MODES; };
		wmode->current = [=]() { return m ? m->warpMode : 0; };
		wmode->item = [](int i) {
			const char* T[NUM_WARP_MODES] = {"AUTO (BEATS or TONE, from the sample)", "BEATS (the chops on the grid)",
			                                 "TONE (stretched, for loops)"};
			return std::string(T[i]);
		};
		wmode->value = [=]() {
			if (!m)
				return std::string("AUTO");
			std::string v = WARP_MODES[m->warpMode];
			const ChopSet* c = m->uiChops.load();
			if (m->warpMode == WARP_AUTO && c && c->warpHow >= 0)
				v += c->warpHow == WARP_BEATS ? " B" : " T";
			return v;
		};
		wmode->choose = [=](int i) {
			if (!m || i == m->warpMode)
				return;
			m->warpMode = i;
			if (m->warpOn)
				m->rewarp();
		};
		learnField(wmode, "warpmode", "WARP mode");
		WarpBpm* wb = at<WarpBpm>(hhl::WBPM);
		wb->module = m;
		HHButton* x2 = button(hhl::WX2, "x2", nvgRGB(0x55, 0x53, 0x4f), [=]() {
			if (!m)
				return;
			m->warpMul = std::min(4.f, m->warpMul * 2.f);
			if (m->warpOn)
				m->rewarp();
		});
		learnButton(x2, "warpx2", "WARP x2");
		HHButton* d2 = button(hhl::WD2, "/2", nvgRGB(0x55, 0x53, 0x4f), [=]() {
			if (!m)
				return;
			m->warpMul = std::max(0.25f, m->warpMul * 0.5f);
			if (m->warpOn)
				m->rewarp();
		});
		learnButton(d2, "warpd2", "WARP /2");
		// LOOP (from 2.5.0): the whole sample loops in time (switches WARP on); the length next to it
		HHButton* lp = button(hhl::LOOP, "LOOP", nvgRGB(0x55, 0x53, 0x4f), [=]() {
			if (!m)
				return;
			bool on = !m->loopPub.load();
			m->reqLoop = on ? 1 : 2;
			m->loopPub = on;
			if (on && !m->warpOn) {
				m->warpOn = true;
				m->rewarp();
			}
		});
		lp->colOf = [=]() {
			if (!m)
				return nvgRGB(0x55, 0x53, 0x4f);
			// 2.7.0: switched while playing, it blinks until the pattern comes round
			if (m->loopPendPub.load() && std::fmod(system::getTime(), 0.4) < 0.2)
				return nvgRGB(0x8a, 0x3a, 0x30);
			return m->loopPub.load() ? C_RED : nvgRGB(0x55, 0x53, 0x4f);
		};
		learnButton(lp, "loop", "LOOP");
		LoopBarsField* lb = at<LoopBarsField>(hhl::LBARS);
		static const int LB[6] = {0, 1, 2, 4, 8, 16};
		lb->count = []() { return 6; };
		lb->current = [=]() {
			for (int i = 0; i < 6; i++)
				if (m && LB[i] == m->loopBars)
					return i;
			return 0;
		};
		lb->item = [](int i) { return i == 0 ? std::string("AUTO (from the sample's length)") : string::f("%d bar%s", LB[i], LB[i] > 1 ? "s" : ""); };
		lb->value = [=]() {
			if (!m)
				return std::string("AUTO 4");
			if (m->loopBars == 0)
				return string::f("AUTO %d", m->loopBarsPub.load() > 0 ? m->loopBarsPub.load() : 4);
			return string::f("%d BAR", m->loopBars);
		};
		lb->choose = [=](int i) {
			if (m)
				m->loopBars = LB[i];
		};
		learnField(lb, "loopbars", "LOOP length");
		for (int e = 0; e < hhw::NUM_ENGINES; e++) {
			float r[4] = {hhl::WALGO[0] + e * hhl::WALGO[2] / 2.f + (e ? 0.6f : 0.f), hhl::WALGO[1], hhl::WALGO[2] / 2.f - 0.6f,
			              hhl::WALGO[3]};
			HHButton* ab = new HHButton();
			ab->box = rectOf(r);
			addChild(ab);
			ab->text = hhw::ENGINE_NAMES[e];
			ab->fontSize = 7.f;
			ab->act = [=]() {
				if (!m || m->warpEngine == e)
					return;
				m->warpEngine = e;
				if (m->warpOn)
					m->rewarp();
			};
			ab->colOf = [=]() { return m && m->warpEngine == e ? C_YELLOW : nvgRGB(0x55, 0x53, 0x4f); };
			ab->textColOf = [=]() { return m && m->warpEngine == e ? C_YELLOWINK : C_CREAM; };
			learnButton(ab, string::f("stretch%d", e), string::f("STRETCHER %s", hhw::ENGINE_NAMES[e]));
		}
		const float* TM[4] = {hhl::TMODE0, hhl::TMODE1, hhl::TMODE2, hhl::TMODE3};
		const float* DN[4] = {hhl::DENS0, hhl::DENS1, hhl::DENS2, hhl::DENS3};
		const float* K2[4] = {hhl::TK2_0, hhl::TK2_1, hhl::TK2_2, hhl::TK2_3};
		const float* NW[4] = {hhl::TNEW0, hhl::TNEW1, hhl::TNEW2, hhl::TNEW3};
		const float* CL[4] = {hhl::TCLR0, hhl::TCLR1, hhl::TCLR2, hhl::TCLR3};
		for (int t = 0; t < 4; t++) {
			HHField* f = at<HHField>(TM[t]);
			f->light = true; // dark mode: light grey (STYLE, FOLLOW, MOTIV, SUSTAIN; 14 Dec 2026)
			if (t == T_MEL) { // 2.11.0: MOTIV - the field picks the group the motifs come from; NEW rolls a motif
				f->count = []() { return motivGroupCount() + 2; };
				f->item = [](int i) {
					if (i == motivGroupCount() + 1)
						return std::string("HIRN (from the melodies HIRN learned from you; needs HIRN in the patch)");
					return i == 0 ? std::string("AUTO (") + motivGroupName(motivGroupAuto(0)) + ")" : std::string(motivGroupName(i - 1));
				};
				f->current = [=]() { return !m ? 0 : m->set.melMode == MEL_HIRN ? motivGroupCount() + 1 : m->set.motivGroup + 1; };
				f->value = [=]() {
					if (!m)
						return std::string("HIP-HOP · 01");
					if (m->set.melMode == MEL_HIRN)
						return std::string("HIRN");
					int g = m->set.motivGroup >= 0 ? m->set.motivGroup : motivGroupAuto(m->set.style);
					return string::f("%s · %02d", motivGroupShort(g), m->motivNo);
				};
				f->choose = [=](int i) {
					if (!m || f->current() == i)
						return;
					bool hirn = i == motivGroupCount() + 1;
					m->set.melMode = hirn ? MEL_HIRN : 0; // (0-3: not used since 2.11.0)
					if (!hirn)
						m->set.motivGroup = i - 1;
					if (m->locked(T_MEL))
						say("MOTIV IS LOCKED: THE GROUP COMES WITH ITS NEW");
					else
						m->reqNew.fetch_or(1 << T_MEL);
				};
				learnField(f, "mode2", "MOTIV group");
				knob<HHKnob>(hhl::VARY, m, M::MOTIV_VARY_PARAM, "MOTIV VARY");
				knob<HHKnob>(DN[t], m, M::DENS_PARAM + t, "MOTIV DENS");
				knob<HHKnobTiny>(hhl::RANGE, m, M::MOTIV_RANGE_PARAM, "MOTIV RANGE");
				knob<HHKnobTiny>(hhl::OCT, m, M::MOTIV_OCT_PARAM, "MOTIV OCT");
				knob<HHKnobTiny>(K2[t], m, M::TK2_PARAM + t, "MOTIV CHOP");
				learnButton(button(NW[t], "NEW", C_RED, [=]() {
					if (m)
						m->reqNew.fetch_or(1 << T_MEL);
				}), "new2", "MOTIV NEW");
				HHButton* clrM = button(CL[t], "CLEAR", C_GRAPH, [=]() {
					if (m)
						m->reqClearTrack.fetch_or(1 << T_MEL);
				});
				clrM->fontSize = 8.f;
				learnButton(clrM, "clear2", "MOTIV CLEAR");
				continue;
			}
			f->count = [t]() { return t == 0 ? (int) NUM_GROOVES : t == 1 ? NUM_BASS_MODES : t == 2 ? 4 : NUM_PAD_MODES; };
			// the drums: their GROOVE (2.7.0; the list says what each does, the field shows it short)
			f->item = [t](int i) {
				return std::string(t == 0 ? GROOVE_TEXT[i] : t == 1 ? BASS_MODES[i] : t == 2 ? MEL_MODES[i] : PAD_MODES[i]);
			};
			f->current = [=]() {
				if (!m)
					return 0;
				return t == 0 ? m->set.drumMode : t == 1 ? m->set.bassMode : t == 2 ? m->set.melMode : m->set.padMode;
			};
			f->value = [=]() { return t == 0 ? std::string(GROOVE_NAMES[f->current()]) : f->item(f->current()); };
			f->choose = [=](int i) {
				if (!m)
					return;
				(t == 0 ? m->set.drumMode : t == 1 ? m->set.bassMode : t == 2 ? m->set.melMode : m->set.padMode) = i;
				m->reqNew.fetch_or(1 << t); // the drums too: the groove is rolled in
			};
			const char* TN[4] = {"DRUMS", "BASS", "MELODY", "PADS"};
			learnField(f, string::f("mode%d", t), string::f("%s mode", TN[t]));
			knob<HHKnob>(DN[t], m, M::DENS_PARAM + t, string::f("%s DENS", TN[t]));
			knob<HHKnob>(K2[t], m, M::TK2_PARAM + t, string::f("%s %s", TN[t], t == 1 ? "OCT" : "CHOP"));
			learnButton(button(NW[t], "NEW", C_RED, [=]() {
				if (m)
					m->reqNew.fetch_or(1 << t);
			}), string::f("new%d", t), string::f("%s NEW", TN[t]));
			HHButton* clrT = button(CL[t], "CLEAR", C_GRAPH, [=]() {
				if (m)
					m->reqClearTrack.fetch_or(1 << t);
			});
			clrT->fontSize = 8.f;
			learnButton(clrT, string::f("clear%d", t), string::f("%s CLEAR", TN[t]));
		}
		HHBars* bars = at<HHBars>(hhl::BARS);
		bars->module = m;
		// ---- 2.11.0: M and L per track (the state is the param; MAP-X and MIDI-MAP switch the same) and the veil
		{
			const float* MM[5] = {hhl::ML_M0, hhl::ML_M1, hhl::ML_M2, hhl::ML_M3, hhl::ML_M4};
			const float* LL[5] = {hhl::ML_L0, hhl::ML_L1, hhl::ML_L2, hhl::ML_L3, hhl::ML_L4};
			const char* TN5[5] = {"DRUMS", "BASS", "MOTIV", "PADS", "CHOP"};
			for (int t = 0; t < 5; t++) {
				HHFade* fd = new HHFade();
				fd->module = m;
				fd->track = t;
				fd->box = t < 4 ? math::Rect(mm2px(Vec(99.f + t * 22.8f, 46.8f)), mm2px(Vec(21.6f, 38.0f)))
				                : math::Rect(mm2px(Vec(55.5f, 49.2f)), mm2px(Vec(41.5f, 42.6f)));
				addChild(fd);
				for (int k = 0; k < 2; k++) {
					const float* r = k ? LL[t] : MM[t];
					int id = (k ? M::TLOCK_PARAM : M::MUTE_PARAM) + t;
					HHChip* c = createParam<HHChip>(Vec(r[0], r[1]), m, id);
					c->box.size = Vec(r[2], r[3]);
					c->letter = k ? 'L' : 'M';
					addParam(c);
					ml::Target tg;
					tg.id = string::f("p%d", id);
					tg.label = string::f("%s %s", TN5[t], k ? "LOCK" : "MUTE");
					tg.param = id;
					learn.targets.push_back(tg);
					std::string tid = tg.id;
					c->learning = [=]() { return learn.learning == tid; };
				}
			}
		}
		// ---- the pages MAIN | SONG (Umbau 2026): what the page SONG covers is shown on MAIN only
		{
			auto mmR = [](float x, float y, float w, float h) { return math::Rect(mm2px(Vec(x, y)), mm2px(Vec(w, h))); };
			const math::Rect cover[4] = {mmR(4, 15, 92, 24.6), mmR(3, 41.2, 51.5, 50.6), mmR(99, 15, 90, 77.0),
			                             mmR(4, 33.2, 92, 6.2)};
			for (widget::Widget* w : children) {
				if (w == getPanel())
					continue;
				math::Rect b = w->box;
				for (const math::Rect& c : cover)
					if (c.contains(b.getCenter())) {
						mainOnly.push_back(w);
						break;
					}
			}
		}
		HHButton* tabMain = button(hhl::TAB_MAIN, "MAIN", C_GRAPH, [=]() {
			if (m)
				m->params[M::PAGE_PARAM].setValue(0.f);
		});
		tabMain->colOf = [=]() { return songPageOn() ? C_GRAPH : C_RED; };
		learnButton(tabMain, "pagemain", "PAGE MAIN");
		HHButton* tabSong = button(hhl::TAB_SONG, "SONG", C_GRAPH, [=]() {
			if (m)
				m->params[M::PAGE_PARAM].setValue(1.f);
		});
		tabSong->colOf = [=]() { return songPageOn() ? C_RED : C_GRAPH; };
		if (m)
			tabSong->map(m, M::PAGE_PARAM, &m->mapCode); // MIDI-MAP: over half SONG, under half MAIN
		learnButton(tabSong, "pagesong", "PAGE SONG");
		songPage = new widget::Widget;
		songPage->box = math::Rect(Vec(0, 0), box.size);
		songPage->visible = false;
		addChild(songPage);
		buildSongPage(songPage, m, m ? &m->mapCode : nullptr,
		              [=](HHButton* b, const std::string& id, const std::string& lab) { learnButton(b, id, lab); },
		              [=](HHField* f, const std::string& id, const std::string& lab) { learnField(f, id, lab); }, &songMsg,
		              &songMsgTime);
		// jacks
		auto in = [&](const float* p, int id) { addInput(createInputCentered<PJ301MPort>(Vec(p[0], p[1]), m, id)); };
		auto out = [&](const float* p, int id) { addOutput(createOutputCentered<PJ301MPort>(Vec(p[0], p[1]), m, id)); };
		in(hhl::CLK_IN, M::CLK_INPUT);
		in(hhl::RST_IN, M::RST_INPUT);
		in(hhl::RUN_IN, M::RUN_INPUT);
		in(hhl::NEW_IN, M::NEW_INPUT);
		const float* DR[8] = {hhl::DRUM0, hhl::DRUM1, hhl::DRUM2, hhl::DRUM3, hhl::DRUM4, hhl::DRUM5, hhl::DRUM6, hhl::DRUM7};
		for (int i = 0; i < 8; i++)
			out(DR[i], M::DRUM_OUTPUT + i);
		const float* BA[5] = {hhl::BASS0, hhl::BASS1, hhl::BASS2, hhl::BASS3, hhl::BASS4};
		const float* ME[5] = {hhl::MEL0, hhl::MEL1, hhl::MEL2, hhl::MEL3, hhl::MEL4};
		for (int i = 0; i < 5; i++) {
			out(BA[i], M::BASS_OUTPUT + i);
			out(ME[i], M::MEL_OUTPUT + i);
		}
		const float* PO[4] = {hhl::PADO0, hhl::PADO1, hhl::PADO2, hhl::PADO3};
		for (int i = 0; i < 4; i++)
			out(PO[i], M::PAD_OUTPUT + i);
		out(hhl::CHOP_L, M::CHOP_L_OUTPUT);
		out(hhl::CHOP_R, M::CHOP_R_OUTPUT);
		out(hhl::CLK_OUT, M::CLK_OUTPUT);
		out(hhl::RST_OUT, M::RST_OUTPUT);
		out(hhl::BAR_OUT, M::BAR_OUTPUT);
		// the page SONG's jacks
		in(hhl::ROWCV_IN, M::ROWCV_INPUT);
		in(hhl::PADCV_IN, M::PADCV_INPUT);
		in(hhl::NEXT_IN, M::NEXT_INPUT);
		in(hhl::PREV_IN, M::PREV_INPUT);
		out(hhl::END_OUT, M::END_OUTPUT);
		out(hhl::ROW_OUT, M::ROW_OUTPUT);
	}

	static void chooseStyle(GenraChop* m, int s) {
		if (!m)
			return;
		m->set.style = s;
		m->applyStyleDefaults();
		m->params[GenraChop::BPM_PARAM].setValue(STYLES[s].bpm);
		m->params[GenraChop::SWING_PARAM].setValue(STYLES[s].swing * 100.f);
		m->reqStyle = true;
	}

	void say(const std::string& s) {
		note = s;
		noteTime = 3.f;
	}

	void onPathDrop(const PathDropEvent& e) override {
		GenraChop* m = dynamic_cast<GenraChop*>(module);
		if (m && !e.paths.empty()) {
			m->loadPath(e.paths[0]);
			e.consume(this);
		}
	}

	/** KISTE's loop as the sample: a copy of its own in the patch's folder (the patch keeps it when KISTE moves on). */
	void receiveKiste(GenraChop* m) {
		std::string kwav;
		{
			kistebus::Pub& b = kistebus::pub();
			std::lock_guard<std::mutex> lk(b.mx);
			kwav = b.wav;
		}
		if (kwav.empty())
			kwav = system::join(asset::user("GenraKiste/to-chop"), "loop.wav"); // (a KISTE of an earlier session)
		if (!system::isFile(kwav)) {
			say("KISTE has no loop ready");
			return;
		}
		std::string dir;
		try {
			dir = m->getPatchStorageDirectory();
		}
		catch (...) {
		}
		if (dir.empty())
			dir = asset::user("GenraChop/from-kiste");
		system::createDirectories(dir);
		int n = 1;
		for (const std::string& e : system::getEntries(dir)) {
			std::string f = system::getFilename(e);
			if (f.compare(0, 6, "kiste-") == 0) {
				n = std::max(n, std::atoi(f.c_str() + 6) + 1);
				if (e != m->samplePath)
					system::remove(e); // (older ones nobody uses)
			}
		}
		std::string dst = system::join(dir, string::f("kiste-%d.wav", n));
		if (!system::copy(kwav, dst)) {
			say("could not copy the loop");
			return;
		}
		m->loadPath(dst);
	}
	/** Follow KISTE (UI thread): a new loop there - its WAV as the sample, or only its key. */
	void followKiste(GenraChop* m) {
		if (!m->followKiste)
			return;
		uint64_t ls, fs;
		int key;
		{
			kistebus::Pub& b = kistebus::pub();
			std::lock_guard<std::mutex> lk(b.mx);
			ls = b.loopSerial, fs = b.fileSerial, key = b.key;
		}
		if (m->followKiste == 1 && fs != 0 && fs != m->kisteFileSeen && !m->loader->busy) {
			m->kisteFileSeen = fs;
			receiveKiste(m);
		}
		if (m->followKiste == 2 && ls != 0 && ls != m->kisteLoopSeen) {
			m->kisteLoopSeen = ls;
			if (key >= 0)
				m->kisteKey = key;
		}
	}

	void step() override {
		if (GenraChop* fm = dynamic_cast<GenraChop*>(module)) {
			// 2.35: the Minis' page KISTE (MAP-X): Follow KISTE and RECEIVE from the pads
			kistebus::Pub& kb = kistebus::pub();
			int fr = kb.followReq.exchange(-1);
			if (fr >= 0) {
				fm->followKiste = clamp(fr, 0, 2);
				fm->kisteLoopSeen = fm->kisteFileSeen = 0; // (takes the loop now)
			}
			if (kb.receiveReq.exchange(0))
				receiveKiste(fm);
			kb.followNow = fm->followKiste;
			followKiste(fm);
		}
		if (!mapDone && module) { // MIDI-MAP: the buttons and fields get their params (the panel is built by now)
			if (GenraChop* mm = dynamic_cast<GenraChop*>(module))
			{
				mapCtls(this, mm, GenraChop::BTN_PARAM, MAP_BTNS, 27, GenraChop::FLD_PARAM, MAP_FLDS, 11, &mm->mapCode);
				if (pbars)
					pbars->map(mm, GenraChop::BARS_PARAM, nullptr); // (its own param: the state itself)
			}
			mapDone = true;
		}
		{ // the page shown
			int pg = songPageOn() ? 1 : 0;
			if (pg != pageShown) {
				pageShown = pg;
				for (widget::Widget* w : mainOnly)
					w->visible = pg == 0;
				if (songPage)
					songPage->visible = pg == 1;
			}
			float dt = (float) APP->window->getLastFrameDuration();
			if (songMsgTime > 0.f)
				songMsgTime -= dt;
			songStep(dynamic_cast<GenraChop*>(module), dt);
		}
		if (GenraChop* m = dynamic_cast<GenraChop*>(module)) {
			m->collectTrash();
			learn.step();
			{ // MOTIV: a turn of VARY / RANGE / OCT makes the same motif again (not a patch or preset that loads)
				float mv[3] = {m->params[GenraChop::MOTIV_VARY_PARAM].getValue(), m->params[GenraChop::MOTIV_RANGE_PARAM].getValue(),
				               m->params[GenraChop::MOTIV_OCT_PARAM].getValue()};
				bool changed = false;
				for (int i = 0; i < 3; i++)
					changed = changed || mv[i] != motivLast[i];
				if (m->mapCode != motivCode) {
					motivCode = m->mapCode;
					changed = false;
					motivDirty = false;
				}
				if (changed && motivSeen) {
					motivIdle = 0.f;
					motivDirty = true;
				}
				for (int i = 0; i < 3; i++)
					motivLast[i] = mv[i];
				motivSeen = true;
				motivIdle += (float) APP->window->getLastFrameDuration();
				if (motivDirty && motivIdle > 0.15f) {
					motivDirty = false;
					m->reqMotivTurn = true;
				}
			}
			// UNDO of a hand edit of the cut: cut back (worker thread)
			if (m->restoreReq.load() && !m->loader->busy) {
				std::vector<size_t> st;
				{
					std::lock_guard<std::mutex> lk(m->restoreM);
					st = m->restoreCut;
					m->restoreReq = false;
				}
				if (!st.empty())
					startEdit(m->loader, m->uiChops.load(), st, Loader::EDIT_RESTORE, -1);
			}
			if (m->warpPending && !m->loader->busy)
				m->rewarp();
			// NEW at the jack: the sample cut fresh, as with the button
			if (m->freshReq.exchange(false) && !m->locked(T_CHOP))
				m->freshCut();
			// WARP follows the tempo: when it rests a moment on a new one, the sample is warped again
			if (m->warpOn && m->uiChops.load()) {
				float now = m->bpmNow();
				if (std::fabs(now - m->warpFor) > 0.05f) {
					if (std::fabs(now - warpSeen) > 0.01f) {
						warpSeen = now;
						warpRest = 0.4f;
					}
					else if (warpRest > 0.f) {
						warpRest -= APP->window->getLastFrameDuration();
						if (warpRest <= 0.f && !m->loader->busy)
							m->rewarp();
						else if (warpRest <= 0.f)
							warpRest = 0.1f;
					}
				}
			}
			// CHOPS: when it rests a moment on a new number, the sample is cut anew
			int want = m->chopsWanted();
			if (want != chopsSeen) {
				chopsSeen = want;
				chopsRest = 0.35f;
			}
			if (chopsRest > 0.f) {
				chopsRest -= APP->window->getLastFrameDuration();
				if (chopsRest <= 0.f && want != m->cutCount && m->loader->busy)
					chopsRest = 0.1f; // still cutting: try again a little later
				else if (chopsRest <= 0.f)
					m->setChopCount(want);
			}
			// notes learned as controls: the pad input leaves them
			takenCheck -= APP->window->getLastFrameDuration();
			if (takenCheck <= 0.f) {
				takenCheck = 0.5f;
				uint32_t t[4] = {0, 0, 0, 0};
				for (auto& kv : ml::Store::get().bindings) // also notes learned for GENRA CHOP ABLAUF
					for (const ml::Binding& b : kv.second)
						if (b.kind == ml::K_NOTE)
							t[b.num >> 5] |= 1u << (b.num & 31);
				for (int i = 0; i < 4; i++)
					m->takenNotes[i] = t[i];
			}
		}
		if (lcd)
			lcd->learnText = learn.learning.empty() ? "" : "MIDI LEARN " + string::uppercase(learn.labelOf(learn.learning)) + ": MOVE A CONTROL";
		if (noteTime > 0.f)
			noteTime -= APP->window->getLastFrameDuration();
		ModuleWidget::step();
	}

	void draw(const DrawArgs& args) override {
		ModuleWidget::draw(args);
		if (noteTime > 0.f && !note.empty()) {
			// a short message over the waveform (export done / failed)
			float x = hhl::WAVE[0], y = hhl::WAVE[1] + hhl::WAVE[3] - 12.f, w = hhl::WAVE[2];
			nvgBeginPath(args.vg);
			nvgRect(args.vg, x, y, w, 12.f);
			nvgFillColor(args.vg, nvgRGBA(0x2a, 0x29, 0x28, 0xe0));
			nvgFill(args.vg);
			label(args.vg, uiBold(), x + 4.f, y + 6.f, note, 8.f, C_CREAM, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		}
	}

	void appendContextMenu(Menu* menu) override {
		GenraChop* m = dynamic_cast<GenraChop*>(module);
		if (!m)
			return;
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("Sample"));
		menu->addChild(createMenuItem("Load sample…", "", [=]() { m->loadSample(); }));
		// 2.33.0: the loop KISTE plays; 2.34.0: KISTE is in this plugin, and GENRA CHOP can follow it
		{
			std::string what = "no loop (KISTE: press NEXT)";
			{
				kistebus::Pub& b = kistebus::pub();
				std::lock_guard<std::mutex> lk(b.mx);
				if (!b.wav.empty())
					what = b.name.empty() ? "ready" : (b.name.size() > 40 ? b.name.substr(0, 39) + "…" : b.name);
			}
			menu->addChild(createMenuItem("Receive the loop from KISTE", what, [=]() { receiveKiste(m); }));
			menu->addChild(createIndexSubmenuItem("Follow KISTE", {"Off", "LOOP + HARMONY (each new loop as the sample)",
			                                                       "HARMONY (its key: bass, melody, pads anew; the chops stay)"},
			                                      [=]() { return m->followKiste; },
			                                      [=](int i) {
				                                      m->followKiste = i;
				                                      m->kisteLoopSeen = m->kisteFileSeen = 0; // (takes the loop now)
			                                      }));
		}
		std::string root = hhx::sampleFolder();
		menu->addChild(createMenuItem("Sample root folder…", root.empty() ? "not set" : system::getFilename(root),
		                              []() { hhx::pickSampleFolder(); }));
		// 2.16.0: compare the two detections (switching cuts the loaded sample again)
		menu->addChild(createSubmenuItem("Transient detection", m->newDetect ? "New" : "Old", [=](Menu* sub) {
			sub->addChild(createCheckMenuItem("New (cuts spread over the sample, soft attacks too)", "",
			                                  [=]() { return m->newDetect; }, [=]() { m->setNewDetect(true); }));
			sub->addChild(createCheckMenuItem("Old (only the strongest attacks)", "", [=]() { return !m->newDetect; },
			                                  [=]() { m->setNewDetect(false); }));
		}));
		menu->addChild(createBoolPtrMenuItem("SAVE writes the chops with their pitch and direction", "", &m->bakeChops));
		menu->addChild(createMenuItem("Chop folder…", "", []() { hhx::pickChopFolder(); }));
		menu->addChild(createMenuItem("Open chop folder", "", []() {
			system::createDirectories(hhx::chopFolder());
			system::openDirectory(hhx::chopFolder());
		}));
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("MIDI"));
		menu->addChild(createMenuItem("Export MIDI (the bars as set by BARS, 5 tracks)", "", [=]() { say(m->exportMidi()); }));
		menu->addChild(createMenuItem("MIDI export folder…", "", []() { hhx::pickMidiFolder(); }));
		menu->addChild(createMenuItem("Open MIDI export folder", "", []() {
			system::createDirectories(hhx::midiFolder());
			system::openDirectory(hhx::midiFolder());
		}));
		menu->addChild(createSubmenuItem("MIDI input (plays the pads, C1 = pad 1)", "", [=](Menu* sub) {
			app::appendMidiMenu(sub, &m->midiIn);
		}));
		learn.appendModuleMenu(menu, [=](const std::string& s) { say(s); });
		menu->addChild(new MenuSeparator);
		menu->addChild(createIndexSubmenuItem("Clock input", {"16ths", "24 PPQN", "48 PPQN"},
		                                      [=]() { return m->clockDiv == 6 ? 1 : m->clockDiv == 12 ? 2 : 0; },
		                                      [=](int i) { m->clockDiv = i == 1 ? 6 : i == 2 ? 12 : 1; }));
		menu->addChild(createMenuItem("Undo steps", string::f("%d", m->undoCount.load()), []() {}));
		// 2.11.0: MOTIV - how much of the motif plays in each song part (the parts shape it, never roll it)
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("MOTIV"));
		menu->addChild(createSubmenuItem("MOTIV density per part", "", [=](Menu* sub) {
			for (int pt = 0; pt < NUM_PARTS; pt++)
				sub->addChild(createSubmenuItem(PART_NAMES[pt], string::f("%d %%", (int) std::round(m->set.motivPartDens[pt] * 100.f)),
				                                [=](Menu* sm) {
					                                for (int v = 0; v <= 100; v += 25)
						                                sm->addChild(createCheckMenuItem(
						                                    string::f("%d %%%s", v, v == 0 ? " (none)" : ""), "",
						                                    [=]() { return (int) std::round(m->set.motivPartDens[pt] * 100.f) == v; },
						                                    [=]() { m->set.motivPartDens[pt] = v / 100.f; }));
				                                }));
			sub->addChild(new MenuSeparator);
			sub->addChild(createMenuLabel("For the next variations (song parts, MAKE SONG)"));
		}));
	}
};

Model* modelGenraChop = genraModel<GenraChop, GenraChopWidget>("GenraChop");

// MAP-X's ready-made map for GENRA CHOP (shared/src/mapx/MapX.cpp: ChopParam) counts on these ids
static_assert(GenraChop::BTN_PARAM == 16 && GenraChop::FLD_PARAM == 43 && GenraChop::PAGE_PARAM == 54 &&
                  GenraChop::SPAD_PARAM == 76 && GenraChop::SGO_PARAM == 93 && GenraChop::MUTE_PARAM == 94 &&
                  GenraChop::TLOCK_PARAM == 99 && GenraChop::NEWCHOP_PARAM == 104 && GenraChop::LOCKALL_PARAM == 105 &&
                  GenraChop::SLOOP_PARAM == 106 && GenraChop::UPART_PARAM == 111 &&
                  GenraChop::CSONG_PARAM == 112,
              "GENRA CHOP's parameter ids changed: update MAP-X's ChopParam");

// The chops GENRA CHOP has played so far (the BLANK panel in orange blinks with them, 2.13.0). Audio thread, no locks.
uint32_t genraChopHits(Module* m) {
	GenraChop* g = dynamic_cast<GenraChop*>(m);
	return g ? g->chopHits.load(std::memory_order_relaxed) : 0;
}
