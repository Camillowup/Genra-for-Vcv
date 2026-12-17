// SPDX-License-Identifier: GPL-3.0-only
// MAP-X: Show map (5 Dec 2026, approved sketch Project-2501 entwuerfe/mapx/mapx_show_map.png). A window over the rack
// (right-click on MAP-X > Show map): a tab per place, each place's controller as a picture with what every control does
// (the ready-made map of GENRA CHOP or GENRA TECHNO and the own mappings, live), the control just pressed lit, the own
// mappings listed, SAVE PICTURE (an SVG file). Included by MapX.cpp (it needs MapX).
#pragma once

namespace mapxshow {

static const float CW = 860.f, CH = 560.f; // the window (px)
static const float PX = 20.f, PY = 96.f;   // the picture's top left
static const float PW = 600.f, PH = 440.f; // the picture's size

/** A piece of the picture: drawn on the screen (NanoVG) and written as SVG alike. */
struct Prim {
	int kind = 0; // 0 rounded box, 1 circle, 2 text
	float x = 0, y = 0, w = 0, h = 0;
	NVGcolor fill = nvgRGBA(0, 0, 0, 0), stroke = nvgRGBA(0, 0, 0, 0);
	std::string text;
	float size = 9.f;
	int align = NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE;
	int64_t key = -1; // the control (kind << 32 | num), for the light of the control just pressed
};

static const NVGcolor BG = nvgRGB(0x16, 0x17, 0x1b), PANEL = nvgRGB(0x22, 0x23, 0x29), EDGE = nvgRGB(0x46, 0x48, 0x50),
                      TXT = nvgRGB(0xeb, 0xeb, 0xf0), DIMC = nvgRGB(0x96, 0x96, 0xa0), FREEC = nvgRGB(0x30, 0x32, 0x3a),
                      FREET = nvgRGB(0x6e, 0x70, 0x7a), YEL = nvgRGB(0xff, 0xd2, 0x3c);

/** The colour of a function (the same as on the Launchpad and the APC). */
static NVGcolor funcColour(const std::string& n, bool user) {
	if (user)
		return nvgRGB(0x78, 0x64, 0x1e);
	auto has = [&](const char* w) { return n.find(w) != std::string::npos; };
	if (n.empty() || n == "FREE")
		return FREEC;
	if (has("MUTE"))
		return nvgRGB(0x96, 0x28, 0x28);
	if (has("LOCK"))
		return nvgRGB(0xa0, 0x8c, 0x1e);
	if (has("NEW"))
		return nvgRGB(0x96, 0x5a, 0x1e);
	if (has("PLAY") || has("REC/DUB"))
		return nvgRGB(0x22, 0x96, 0x46);
	if (has("REC"))
		return nvgRGB(0xaa, 0x28, 0x28);
	if (has("SONG") || has("PATT") || has("BANK") || has("MAIN") || has("PREV") || has("NEXT") || has("LIVE"))
		return nvgRGB(0x28, 0x64, 0xc8);
	if (has("WARP") || has("LOOP") || has("BUILD") || has("DROP") || has("BREAK") || has("FILL") || has("VAR"))
		return nvgRGB(0x6e, 0x32, 0x3c);
	if (has("SCHLAG") || has("STEP"))
		return nvgRGB(0x6e, 0x50, 0xbe);
	return nvgRGB(0x46, 0x48, 0x54);
}

struct ShowWindow;
static ShowWindow* openWindow = nullptr;

struct ShowWindow : OpaqueWidget {
	MapX* m = nullptr;
	int64_t moduleId = -1;
	int place = 0, page = 0;
	int pkg = 0;        // 0: the map in use, 1: GENRA CHOP's, 2: GENRA TECHNO's
	std::vector<Prim> prims;
	uint32_t seenSeq = 0;
	int64_t litKey = -1;
	int litPlace = -1;
	double litTime = -10.0;
	std::string saved;  // where the picture went (shown a while)
	double savedTime = -10.0;

	const std::vector<PEntry>& tab() const {
		if (pkg == 1)
			return CHOPMAP();
		if (pkg == 2)
			return TECHNO();
		return m->table();
	}
	/** What a control of this place does: an own mapping, else the ready-made map (FREE when it leaves it free). */
	std::string labelOf(int type, int kind, int num, bool& user) {
		user = false;
		Src s;
		s.dev = (int8_t) place;
		s.kind = (int8_t) kind;
		s.num = num;
		int u = m->findUser(s);
		if (u >= 0) {
			user = true;
			const UserMap& um = m->users[u];
			if (um.off)
				return "OFF";
			Module* mm = APP->engine->getModule(um.moduleId);
			engine::ParamQuantity* pq = (mm && um.paramId >= 0 && um.paramId < (int) mm->paramQuantities.size())
			                                ? mm->paramQuantities[um.paramId] : nullptr;
			return mm ? shortParamName(pq) : "(GONE)";
		}
		for (const PEntry& e : tab())
			if (e.dev == type && e.kind == kind && e.num == num)
				return e.param == G_FREE || !e.name ? "FREE" : e.name;
		return "";
	}
	static int64_t key(int kind, int num) { return ((int64_t) kind << 32) | (uint32_t) num; }

	void rect(float x, float y, float w, float h, NVGcolor f, int64_t k = -1, NVGcolor st = nvgRGBA(0, 0, 0, 0)) {
		Prim p;
		p.kind = 0, p.x = x, p.y = y, p.w = w, p.h = h, p.fill = f, p.stroke = st, p.key = k;
		prims.push_back(p);
	}
	void circle(float x, float y, float r, NVGcolor f, int64_t k = -1, NVGcolor st = nvgRGBA(0, 0, 0, 0)) {
		Prim p;
		p.kind = 1, p.x = x, p.y = y, p.w = r, p.fill = f, p.stroke = st, p.key = k;
		prims.push_back(p);
	}
	void text(float x, float y, const std::string& s, float size, NVGcolor c, int align = NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE) {
		if (s.empty())
			return;
		Prim p;
		p.kind = 2, p.x = x, p.y = y, p.text = s, p.size = size, p.fill = c, p.align = align;
		prims.push_back(p);
	}
	/** A label in a box: up to two lines (split at the first space after the middle). */
	void label2(float cx, float cy, std::string s, float size, NVGcolor c) {
		if (s.size() > 9) {
			size_t sp = s.find(' ', s.size() / 3);
			if (sp == std::string::npos)
				sp = s.find(' ');
			if (sp != std::string::npos) {
				std::string a = s.substr(0, sp), b = s.substr(sp + 1);
				if (b.size() > 9)
					b = b.substr(0, 9);
				text(cx, cy - size * 0.55f, a.substr(0, 10), size, c);
				text(cx, cy + size * 0.55f, b, size, c);
				return;
			}
			s = s.substr(0, 10);
		}
		text(cx, cy, s, size, c);
	}
	/** A pad: its function's colour and name. */
	void pad(float x, float y, float s, int type, int kind, int num, int64_t k) {
		bool user;
		std::string l = labelOf(type, kind, num, user);
		rect(x, y, s, s, funcColour(l, user), k);
		label2(x + s / 2, y + s / 2, l == "FREE" ? "" : l, 8.2f, l == "FREE" ? FREET : TXT);
	}
	/** A knob or fader cap with its name under it. */
	void knob(float x, float y, float r, int type, int kind, int num, NVGcolor ring) {
		bool user;
		std::string l = labelOf(type, kind, num, user);
		circle(x, y, r, nvgRGB(0x1c, 0x1d, 0x22), key(kind, num), l == "FREE" || l.empty() ? EDGE : (user ? YEL : ring));
		text(x, y + r + 9.f, l.empty() ? "" : l.substr(0, 12), 7.6f, l == "FREE" ? FREET : TXT);
	}

	// ---------------------------------------------------------------- the controllers
	void buildMix() {
		static const NVGcolor TC[8] = {nvgRGB(0x8a, 0x8f, 0xb8), nvgRGB(0x9f, 0xbf, 0x5a), nvgRGB(0x5f, 0xb7, 0xb0),
		                               nvgRGB(0xd5, 0x8a, 0xa6), nvgRGB(0xe0, 0x8c, 0x3c), DIMC, DIMC, DIMC};
		for (int c = 0; c < 8; c++) {
			float x = PX + 40.f + c * 66.f;
			rect(x - 26, PY + 10, 52, 3, TC[c]);
			for (int k = 0; k < 3; k++)
				knob(x, PY + 44 + k * 58, 15, D_MIX, K_CC, MIX_KNOB[c] + k, TC[c]);
			static const char* BN[3] = {"MUTE", "SOLO", "REC"};
			for (int b = 0; b < 3; b++) {
				int note = 1 + 3 * c + (b == 0 ? 0 : b == 1 ? 1 : 2);
				bool user;
				std::string l = labelOf(D_MIX, K_NOTE, note, user);
				rect(x - 26, PY + 214 + b * 30, 52, 24, funcColour(l, user), key(K_NOTE, note));
				text(x, PY + 226 + b * 30, l == "FREE" || l.empty() ? BN[b] : l.substr(0, 10), 7.4f, l == "FREE" ? FREET : TXT);
			}
			rect(x - 2, PY + 310, 4, 100, nvgRGB(0x0c, 0x0c, 0x0f));
			bool user;
			std::string l = labelOf(D_MIX, K_CC, MIX_KNOB[c] + 3, user);
			rect(x - 14, PY + 340, 28, 14, l == "FREE" || l.empty() ? EDGE : TC[c], key(K_CC, MIX_KNOB[c] + 3));
			text(x, PY + 422, l.empty() ? "" : l.substr(0, 10), 7.6f, l == "FREE" ? FREET : TXT);
		}
		float x = PX + 572.f;
		rect(x - 2, PY + 310, 4, 100, nvgRGB(0x0c, 0x0c, 0x0f));
		rect(x - 14, PY + 340, 28, 14, EDGE, key(K_CC, 62));
		text(x, PY + 422, "MASTER", 7.6f, FREET);
		text(PX + 300, PY + 440, "MIDI MIX · factory settings · buttons: MUTE, SOLO (+MUTE), REC ARM", 8.f, DIMC);
	}
	void buildGrid(int type, int ch, float s, float gx, float gy) {
		for (int r = 0; r < 8; r++)
			for (int c = 0; c < 8; c++) {
				float x = gx + c * (s + 6), y = gy + (7 - r) * (s + 6);
				int num = type == D_APC ? 8 * r + c : ch * 128 + 36 + 8 * r + c;
				pad(x, y, s, type, K_NOTE, num, key(K_NOTE, num));
			}
	}
	void buildLpx() {
		static const char* PN[4] = {"CUSTOM 1 · TRACKS", "CUSTOM 2 · SONG", "CUSTOM 3 · BREAK", "CUSTOM 4 · STEPS"};
		for (int i = 0; i < 4; i++) {
			rect(PX + i * 150, PY, 144, 24, i == page ? ACC : PANEL);
			text(PX + i * 150 + 72, PY + 12, PN[i], 8.f, TXT);
		}
		float s = 44.f, gx = PX + 60, gy = PY + 40;
		if (page == 2) { // GENRA CHOP BREAK's PERFORM grid (channel 1, notes 11-88; fixed colours, green = active)
			static const char* ROWS[8][8] = {
			    {"KICK", "SNARE", "RIM", "CLAP", "CH", "OH", "TOM", "PERC"},
			    {"FREE 1", "FREE 2", "FREE 3", "FREE 4", "FREE 5", "FREE 6", "FREE 7", "FREE 8"},
			    {"REPEAT", "DRILL", "REVERSE", "TAPE", "HALF", "GATE", "THROW", "CRUSH"},
			    {"BRK A", "BRK B", "BRK C", "BRK D", "PRINT", "SNR VARY", "NEW", "LOCK"},
			    {"ROLL", "UNDO", "WARP", "WARP x2", "WARP /2", "SLICE", "LOOP FIX", "REVERSE"},
			    {"1/8", "1/8T", "1/16", "1/16T", "1/32", "1/32T", "1/64", ""},
			    {"CUT 0", "CUT 1", "CUT 2", "CUT 3", "CUT 4", "CUT 5", "CUT 6", "CUT 7"},
			    {"MORPH 1", "MORPH 2", "MORPH 3", "MORPH 4", "MORPH 5", "MORPH 6", "MORPH 7", "MORPH 8"}};
			static const NVGcolor RC[8] = {nvgRGB(0x5a, 0x40, 0x22), nvgRGB(0x5a, 0x40, 0x22), nvgRGB(0x1f, 0x4a, 0x55),
			                               nvgRGB(0x2c, 0x4a, 0x35), nvgRGB(0x3a, 0x3c, 0x44), nvgRGB(0x3a, 0x3c, 0x44),
			                               nvgRGB(0x5a, 0x40, 0x22), nvgRGB(0x2c, 0x4a, 0x35)};
			for (int r = 0; r < 8; r++)
				for (int c = 0; c < 8; c++) {
					float x = gx + c * (s + 6), y = gy + (7 - r) * (s + 6);
					rect(x, y, s, s, RC[r]);
					text(x + s / 2, y + s / 2, ROWS[r][c], 7.f, TXT);
				}
			text(gx + 4 * (s + 6), gy + 8 * (s + 6) + 6, "GENRA CHOP BREAK: channel 1, notes 11-88, fixed colours (green = active), "
			     "the same grid as the APC's page 2.", 8.f, DIMC);
			return;
		}
		if (page == 3) { // the step grid of SCHLAG DRAW
			for (int r = 0; r < 8; r++) {
				text(gx - 8, gy + r * (s + 6) + s / 2, STEP_ROW[r], 8.f, DIMC, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
				for (int c = 0; c < 8; c++) {
					int num = STEP_CH * 128 + 36 + 8 * (7 - r) + c;
					rect(gx + c * (s + 6), gy + r * (s + 6), s, s, nvgRGB(0x3c, 0x2e, 0x6e), key(K_NOTE, num));
					text(gx + c * (s + 6) + s / 2, gy + r * (s + 6) + s / 2, string::f("%d", c + 1), 8.f, DIMC);
				}
			}
			text(gx + 4 * (s + 6), gy + 8 * (s + 6) + 6, "SCHLAG DRAW: violet = drawn, grey = GENRA, red = GENRA off, "
			     "white = playing. Steps 1-8 / 9-16 follow the bar.", 8.f, DIMC);
			return;
		}
		buildGrid(D_LPX, page, s, gx, gy);
	}
	void buildApc() {
		float s = 40.f, gx = PX + 40, gy = PY + 10;
		buildGrid(D_APC, 0, s, gx, gy);
		for (int r = 0; r < 8; r++) { // the round buttons on the right (top: 112)
			int num = 112 + r;
			bool user;
			std::string l = labelOf(D_APC, K_NOTE, num, user);
			float y = gy + r * (s + 6) + s / 2;
			circle(gx + 8 * (s + 6) + 14, y, 11, funcColour(l, user), key(K_NOTE, num));
			text(gx + 8 * (s + 6) + 32, y, l == "FREE" ? "free" : l.substr(0, 12), 7.6f, l == "FREE" ? FREET : TXT,
			     NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		}
		float by = gy + 8 * (s + 6) + 4;
		for (int c = 0; c < 8; c++) { // the 8 buttons below
			int num = 100 + c;
			bool user;
			std::string l = labelOf(D_APC, K_NOTE, num, user);
			rect(gx + c * (s + 6), by, s, 16, funcColour(l, user), key(K_NOTE, num));
			text(gx + c * (s + 6) + s / 2, by + 8, l == "FREE" ? "free" : l.substr(0, 7), 7.f, l == "FREE" ? FREET : TXT);
		}
		for (int c = 0; c < 9; c++) { // the faders
			float x = gx + c * (s + 6) + s / 2;
			rect(x - 2, by + 24, 4, 34, nvgRGB(0x0c, 0x0c, 0x0f));
			bool user;
			std::string l = labelOf(D_APC, K_CC, 48 + c, user);
			rect(x - 10, by + 34, 20, 8, l == "FREE" ? EDGE : funcColour(l, user), key(K_CC, 48 + c));
			text(x, by + 66, l == "FREE" ? "free" : l.substr(0, 7), 7.f, l == "FREE" ? FREET : TXT);
		}
	}
	void buildMpk() {
		float s = 64.f;
		for (int i = 0; i < 8; i++) { // the pads: SCHLAG through its own MIDI input
			float x = PX + 20 + (i % 4) * (s + 8), y = PY + 40 + (1 - i / 4) * (s + 8);
			rect(x, y, s, s, nvgRGB(0x6e, 0x50, 0xbe));
			label2(x + s / 2, y + s / 2, string::f("PAD %d", i + 1), 8.6f, TXT);
		}
		text(PX + 20 + 2 * (s + 8), PY + 40 + 2 * (s + 8) + 8, "the pads play SCHLAG (its own MIDI input)", 8.f, DIMC);
		for (int i = 0; i < 8; i++)
			knob(PX + 360 + (i % 4) * 60, PY + 70 + (i / 4) * 90, 20, D_MPK, K_CC, 70 + i, nvgRGB(0x6e, 0x50, 0xbe));
		rect(PX + 20, PY + 260, 540, 110, nvgRGB(0xe6, 0xe6, 0xe6));
		for (int k = 1; k < 25; k++)
			rect(PX + 20 + k * 22.5f, PY + 260, 1, 110, nvgRGB(0x80, 0x80, 0x80));
		text(PX + 290, PY + 392, "keys and joystick: free (whatever MIDI you give them in the rack)", 8.f, DIMC);
	}
	void buildOther() {
		int k = 0;
		text(PX, PY + 10, "A FREE place: what was learned (LEARN on the panel)", 9.f, DIMC, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		for (const MapX::Row& r : m->rows) {
			if (r.src.dev != place)
				continue;
			float y = PY + 36 + k * 18;
			if (y > PY + PH)
				break;
			rect(PX, y - 8, 560, 16, PANEL, key(r.src.kind, r.src.num));
			text(PX + 8, y, r.from, 8.4f, DIMC, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			text(PX + 240, y, r.to, 8.4f, TXT, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			k++;
		}
		if (k == 0)
			text(PX + 300, PY + 200, "nothing learned on this place yet", 10.f, FREET);
	}

	void build() {
		prims.clear();
		int type = m->devType[place];
		if (m->midiIn[place].getDeviceId() < 0)
			type = -1;
		switch (type) {
			case D_MIX: buildMix(); break;
			case D_LPX: buildLpx(); break;
			case D_APC: buildApc(); break;
			case D_MPK: buildMpk(); break;
			case -1: text(PX + 300, PY + 200, "no controller on this place", 11.f, FREET); break;
			default: buildOther(); break;
		}
	}

	// ---------------------------------------------------------------- the window
	std::string placeName(int d) {
		std::string n = m->deviceName(d);
		int t = m->devType[d];
		return string::f("PLACE %d · %s", d + 1, n.empty() ? "NONE" : (t != D_OTHER ? TYPE_NAME[t] : string::uppercase(n).c_str()));
	}
	void step() override {
		if (!m || APP->engine->getModule(moduleId) != m) { // MAP-X gone
			close();
			return;
		}
		uint32_t q = m->lastSeq.load();
		if (q != seenSeq) {
			seenSeq = q;
			litPlace = m->lastDev.load();
			litKey = key(m->lastKind.load(), m->lastNum.load());
			litTime = system::getTime();
			if (litPlace >= 0 && litPlace < NDEV && m->devType[litPlace] == D_LPX && litPlace == place)
				page = clamp(m->lastNum.load() / 128, 0, 3); // the Launchpad: its page follows the pads pressed
		}
		build();
		OpaqueWidget::step();
	}
	void close() {
		if (openWindow == this)
			openWindow = nullptr;
		requestDelete();
	}
	void drawPrims(NVGcontext* vg) {
		auto f = genra_ui::boldFont();
		bool lit = system::getTime() - litTime < 0.6 && litPlace == place;
		for (const Prim& p : prims) {
			nvgBeginPath(vg);
			if (p.kind == 0)
				nvgRoundedRect(vg, p.x, p.y, p.w, p.h, std::min(4.f, p.h / 3));
			else if (p.kind == 1)
				nvgCircle(vg, p.x, p.y, p.w);
			if (p.kind != 2) {
				nvgFillColor(vg, p.fill);
				nvgFill(vg);
				NVGcolor st = p.stroke;
				float sw = 1.6f;
				if (lit && p.key == litKey)
					st = YEL, sw = 3.f;
				if (st.a > 0.f) {
					nvgStrokeColor(vg, st);
					nvgStrokeWidth(vg, sw);
					nvgStroke(vg);
				}
				continue;
			}
			if (f && f->handle >= 0) {
				nvgFontFaceId(vg, f->handle);
				nvgFontSize(vg, p.size);
				nvgTextLetterSpacing(vg, 0.3f);
				nvgFillColor(vg, p.fill);
				nvgTextAlign(vg, p.align);
				nvgText(vg, p.x, p.y, p.text.c_str(), nullptr);
			}
		}
	}
	void draw(const DrawArgs& args) override {
		NVGcontext* vg = args.vg;
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0, 0, box.size.x, box.size.y, 8);
		nvgFillColor(vg, BG);
		nvgFill(vg);
		nvgStrokeColor(vg, ACC);
		nvgStrokeWidth(vg, 2.f);
		nvgStroke(vg);
		auto f = genra_ui::boldFont();
		auto T = [&](float x, float y, const std::string& s, float size, NVGcolor c, int al) {
			if (!f || f->handle < 0)
				return;
			nvgFontFaceId(vg, f->handle);
			nvgFontSize(vg, size);
			nvgTextLetterSpacing(vg, 0.4f);
			nvgFillColor(vg, c);
			nvgTextAlign(vg, al);
			nvgText(vg, x, y, s.c_str(), nullptr);
		};
		const char* pk = pkg == 1 ? "GENRA CHOP" : pkg == 2 ? "GENRA TECHNO" : (m->chop ? "GENRA CHOP" : m->techno ? "GENRA TECHNO" : "-");
		T(20, 26, "MAP-X · SHOW MAP", 18.f, TXT, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		T(230, 27, string::f("%s · own mappings live · a control pressed lights up", pk), 10.f, DIMC, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		// close
		nvgBeginPath(vg);
		nvgRoundedRect(vg, CW - 46, 12, 32, 28, 5);
		nvgFillColor(vg, PANEL);
		nvgFill(vg);
		T(CW - 30, 27, "X", 13.f, TXT, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		// the places
		for (int d = 0; d < NDEV; d++) {
			nvgBeginPath(vg);
			nvgRoundedRect(vg, 20 + d * 208, 50, 200, 30, 5);
			nvgFillColor(vg, d == place ? ACC : PANEL);
			nvgFill(vg);
			T(20 + d * 208 + 100, 65, placeName(d), 9.f, TXT, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		}
		drawPrims(vg);
		// right: the own mappings of this place, the map shown, SAVE PICTURE
		float rx = 640, ry = 96;
		nvgBeginPath(vg);
		nvgRoundedRect(vg, rx, ry, 200, 300, 6);
		nvgFillColor(vg, PANEL);
		nvgFill(vg);
		T(rx + 12, ry + 18, "LEARNED HERE", 10.f, TXT, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		int k = 0;
		for (const MapX::Row& r : m->rows) {
			if (!r.user || r.src.dev != place)
				continue;
			if (k >= 13)
				break;
			float y = ry + 42 + k * 19;
			T(rx + 12, y, r.from, 8.f, YEL, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			T(rx + 92, y, r.to.substr(0, 14), 8.f, TXT, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
			k++;
		}
		if (k == 0)
			T(rx + 12, ry + 42, "nothing (LEARN on the panel)", 8.f, FREET, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		T(rx, ry + 326, "MAP SHOWN", 9.f, DIMC, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		static const char* PK[2] = {"IN USE", "CHOP"}; // 17 Dec 2026: the TECHNO page is gone (GENRA TECHNO discontinued)
		for (int i = 0; i < 2; i++) {
			nvgBeginPath(vg);
			nvgRoundedRect(vg, rx + i * 68, ry + 338, 62, 26, 5);
			nvgFillColor(vg, pkg == i ? ACC : PANEL);
			nvgFill(vg);
			T(rx + i * 68 + 31, ry + 351, PK[i], 9.f, TXT, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		}
		nvgBeginPath(vg);
		nvgRoundedRect(vg, rx, ry + 378, 200, 30, 5);
		nvgFillColor(vg, PANEL);
		nvgFill(vg);
		T(rx + 100, ry + 393, "SAVE PICTURE (SVG)", 9.f, TXT, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
		if (system::getTime() - savedTime < 4.0)
			T(rx, ry + 424, saved, 7.6f, DIMC, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		T(rx, ry + 446, "Right-click outside / X: close", 7.6f, FREET, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		OpaqueWidget::draw(args);
	}
	static bool in(Vec p, float x, float y, float w, float h) { return p.x >= x && p.x < x + w && p.y >= y && p.y < y + h; }
	void onButton(const ButtonEvent& e) override {
		if (e.action != GLFW_PRESS)
			return;
		e.consume(this);
		if (e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;
		Vec p = e.pos;
		if (in(p, CW - 46, 12, 32, 28)) {
			close();
			return;
		}
		for (int d = 0; d < NDEV; d++)
			if (in(p, 20 + d * 208, 50, 200, 30))
				place = d, page = 0;
		if (m->devType[place] == D_LPX)
			for (int i = 0; i < 4; i++)
				if (in(p, PX + i * 150, PY, 144, 24))
					page = i;
		for (int i = 0; i < 2; i++)
			if (in(p, 640 + i * 68, 96 + 338, 62, 26))
				pkg = i;
		if (in(p, 640, 96 + 378, 200, 30))
			savePicture();
	}
	/** SAVE PICTURE: the picture of this place as an SVG file (opens in any browser), in <Rack user folder>/Genra. */
	void savePicture() {
		std::string dir = system::join(asset::user(""), "Genra");
		system::createDirectories(dir);
		std::string name = string::f("MAP-X place %d %s.svg", place + 1, m->devType[place] == D_LPX ? string::f("custom %d", page + 1).c_str() : "");
		std::string path = system::join(dir, name);
		auto hex = [](NVGcolor c) { return string::f("#%02x%02x%02x", (int) (c.r * 255), (int) (c.g * 255), (int) (c.b * 255)); };
		auto esc = [](std::string s) {
			std::string o;
			for (char c : s)
				o += c == '&' ? "&amp;" : c == '<' ? "&lt;" : c == '>' ? "&gt;" : std::string(1, c);
			return o;
		};
		std::string s = string::f("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\" viewBox=\"0 0 %d %d\" "
		                          "font-family=\"Inter, Arial, sans-serif\" font-weight=\"700\">\n", (int) CW - 220, (int) CH,
		                          (int) CW - 220, (int) CH);
		s += string::f("<rect width=\"%d\" height=\"%d\" fill=\"%s\"/>\n", (int) CW - 220, (int) CH, hex(BG).c_str());
		s += string::f("<text x=\"20\" y=\"32\" font-size=\"18\" fill=\"%s\">%s</text>\n", hex(TXT).c_str(), esc(placeName(place)).c_str());
		for (const Prim& p : prims) {
			if (p.kind == 0)
				s += string::f("<rect x=\"%.1f\" y=\"%.1f\" width=\"%.1f\" height=\"%.1f\" rx=\"%.1f\" fill=\"%s\"%s/>\n", p.x, p.y,
				               p.w, p.h, std::min(4.f, p.h / 3), hex(p.fill).c_str(),
				               p.stroke.a > 0 ? string::f(" stroke=\"%s\" stroke-width=\"1.6\"", hex(p.stroke).c_str()).c_str() : "");
			else if (p.kind == 1)
				s += string::f("<circle cx=\"%.1f\" cy=\"%.1f\" r=\"%.1f\" fill=\"%s\"%s/>\n", p.x, p.y, p.w, hex(p.fill).c_str(),
				               p.stroke.a > 0 ? string::f(" stroke=\"%s\" stroke-width=\"1.6\"", hex(p.stroke).c_str()).c_str() : "");
			else {
				const char* anchor = (p.align & NVG_ALIGN_LEFT) ? "start" : (p.align & NVG_ALIGN_RIGHT) ? "end" : "middle";
				s += string::f("<text x=\"%.1f\" y=\"%.1f\" font-size=\"%.1f\" fill=\"%s\" text-anchor=\"%s\" dominant-baseline=\"middle\">%s</text>\n",
				               p.x, p.y, p.size, hex(p.fill).c_str(), anchor, esc(p.text).c_str());
			}
		}
		s += "</svg>\n";
		FILE* fp = std::fopen(path.c_str(), "w");
		if (fp) {
			std::fwrite(s.data(), 1, s.size(), fp);
			std::fclose(fp);
			saved = "Saved: Genra/" + name;
		} else
			saved = "Could not save the picture";
		savedTime = system::getTime();
	}
};

/** A transparent layer over the whole rack: a right-click (or a click) outside the window closes it. */
struct ShowLayer : OpaqueWidget {
	ShowWindow* w = nullptr;
	void step() override {
		box = APP->scene->box.zeroPos();
		if (w)
			w->box.pos = ((box.size - w->box.size) / 2).round();
		OpaqueWidget::step();
		if (!w || w->parent != this || !openWindow)
			requestDelete();
	}
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (!e.isConsumed() && e.action == GLFW_PRESS) {
			e.consume(this);
			if (w)
				w->close();
		}
	}
};

inline void open(MapX* m) {
	if (openWindow) {
		openWindow->close();
	}
	ShowLayer* layer = new ShowLayer;
	ShowWindow* w = new ShowWindow;
	w->m = m;
	w->moduleId = m->id;
	w->box.size = Vec(CW, CH);
	w->seenSeq = m->lastSeq.load();
	for (int d = 0; d < NDEV; d++) // the first place with a controller
		if (m->midiIn[d].getDeviceId() >= 0) {
			w->place = d;
			break;
		}
	layer->w = w;
	layer->addChild(w);
	openWindow = w;
	APP->scene->addChild(layer);
}

}  // namespace mapxshow
