// SPDX-License-Identifier: GPL-3.0-only
// SCHLAG DRAW's panel (2 Dec 2026): drawn in code, in the look of its package (GENRA CHOP's RETRO or GENRA TECHNO's
// dark case), after the approved sketch Project-2501/entwuerfe/schlag-draw/schlag_draw_chop.png (26 HP).
// The module and what SCHLAG asks of it: SchlagDraw.hpp. Each package compiles this through src/shared_SchlagDraw.cpp.
//
// The grid: a click on an empty step draws a hit (and selects it); a click on a hit selects it, a second click on the
// selected one takes it away (a GENRA hit: switched off; a click on a switched-off one brings it back). The knobs VEL,
// CHANCE, TUNE, DECAY, REPEAT set the selected hit (or the next ones drawn); a click on a row's name selects the row
// (CLEAR ROW). Mouse wheel on a hit: its VEL.
#include "SchlagDraw.hpp"
#include "../ui/GenraUI.hpp"
#include <deque>

namespace schlagdraw {

using namespace palette;
namespace gui = genra_ui;

static const int HP = 26;
static const float W_MM = HP * 5.08f, H_MM = 128.5f;
static const char* const ROW_NAMES[DT] = {"KICK", "SNARE", "CLAP", "RIM", "C.HAT", "O.HAT", "TOM", "PERC"};

// the layout (mm), as the sketch
static const float GX0 = 4.f, GY0 = 19.5f, GX1 = W_MM - 4.f, RH = 5.4f, LAB = 12.f, RW = 17.f;
static const float GY1 = GY0 + DT * RH + 6.f;
static const float CX0 = GX0 + LAB, CX1 = GX1 - RW - 1.f, CW = (CX1 - CX0) / 16.f;
static const float KY = GY1 + 7.f, KY2 = KY + 13.5f;
static const float KX[3] = {13.f, 31.f, 49.f};
static const float BX = 62.f;
static const float JY = H_MM - 14.f;

static bool retro() { return LOOK == RETRO; }
static NVGcolor fieldCol() { return retro() ? nvgRGB(0x28, 0x2c, 0x40) : nvgRGB(0x2c, 0x2e, 0x36); }
static NVGcolor greyOn() { return retro() ? nvgRGB(0x5a, 0x58, 0x54) : nvgRGB(0x4a, 0x4c, 0x57); }
static NVGcolor drawnCol() { return retro() ? nvgRGB(0x40, 0x48, 0x96) : DRUMS; }
static NVGcolor genraCol() { return retro() ? SCREEN_INK : nvgRGB(0x5a, 0x5d, 0x6a); }
static NVGcolor selCol() { return retro() ? nvgRGB(0xf0, 0xc8, 0x3c) : nvgRGB(0xff, 0xd3, 0x4d); }

static void rrect(NVGcontext* vg, float x, float y, float w, float h, float r, NVGcolor c) {
	nvgBeginPath(vg);
	nvgRoundedRect(vg, mm2px(x), mm2px(y), mm2px(w), mm2px(h), mm2px(r));
	nvgFillColor(vg, c);
	nvgFill(vg);
}
// 2.31.0 (14 Dec 2026, sketch Project-2501 entwuerfe/schlag-draw/schlag_draw_schrift_vergleich.png): the writing
// about 1.6 times larger (the title stays), same width
static const float TXT = 1.6f;
static void label(NVGcontext* vg, float x, float y, const std::string& s, float size, NVGcolor c,
                  int align = NVG_ALIGN_CENTER) {
	if (size < 3.f)
		size *= TXT;
	auto f = gui::boldFont();
	if (!f || f->handle < 0)
		return;
	nvgFontFaceId(vg, f->handle);
	nvgFontSize(vg, mm2px(size));
	nvgTextLetterSpacing(vg, 0.3f);
	nvgTextAlign(vg, align | NVG_ALIGN_MIDDLE);
	nvgFillColor(vg, c);
	nvgText(vg, mm2px(x), mm2px(y), s.c_str(), nullptr);
}

// ------------------------------------------------------------------------------------------------ editing (UI thread)
struct Editor {
	SchlagDraw* m = nullptr;
	int selT = -1, selS = -1; // the hit selected (selS -1: the row only)
	std::deque<Grid> undo;
	Cell clip[DT][16];
	bool hasClip = false;
	float knobWas[SchlagDraw::PARAMS_LEN];
	bool knobsKnown = false;

	void push() {
		if (!m)
			return;
		undo.push_back(m->g);
		if (undo.size() > 32)
			undo.pop_front();
	}
	void doUndo() {
		if (!m || undo.empty())
			return;
		m->g = undo.back();
		undo.pop_back();
		loadKnobs();
	}
	Cell* sel() { return m && selT >= 0 && selS >= 0 ? &m->g.c[selT][selS] : nullptr; }
	float kv(int p) { return m->params[p].getValue(); }
	void setK(int p, float v) {
		m->paramQuantities[p]->setValue(v);
		knobWas[p] = m->params[p].getValue();
	}
	/** The knobs show the selected hit's values. */
	void loadKnobs() {
		Cell* c = sel();
		if (!c)
			return;
		bool genra = !c->on;
		if (genra && !c->own)
			setK(SchlagDraw::VEL_PARAM, std::max(0.05f, m->seenVel[selT][selS]));
		else
			setK(SchlagDraw::VEL_PARAM, c->vel);
		setK(SchlagDraw::CHANCE_PARAM, c->chance);
		setK(SchlagDraw::TUNE_PARAM, c->tune);
		setK(SchlagDraw::DECAY_PARAM, c->decay);
		setK(SchlagDraw::REP_PARAM, c->rep);
	}
	/** A new hit takes the knobs' values. */
	void fromKnobs(Cell& c) {
		c.vel = kv(SchlagDraw::VEL_PARAM);
		c.chance = kv(SchlagDraw::CHANCE_PARAM);
		c.tune = kv(SchlagDraw::TUNE_PARAM);
		c.decay = kv(SchlagDraw::DECAY_PARAM);
		c.rep = (uint8_t) clamp((int) std::round(kv(SchlagDraw::REP_PARAM)), 1, 4);
	}
	/** A knob turned: the selected hit takes it (a GENRA hit then plays with values of its own). */
	void watchKnobs() {
		if (!m)
			return;
		if (!knobsKnown) {
			for (int p = 0; p < SchlagDraw::PARAMS_LEN; p++)
				knobWas[p] = kv(p);
			knobsKnown = true;
			return;
		}
		for (int p = 0; p < SchlagDraw::PARAMS_LEN; p++) {
			float v = kv(p);
			if (v == knobWas[p])
				continue;
			knobWas[p] = v;
			if (p == SchlagDraw::SWING_PARAM)
				continue;
			Cell* c = sel();
			if (!c || (!c->on && !(m->seen(selT, selS) || c->own)))
				continue;
			if (!c->on && !c->own) { // GENRA's hit: from now on with values of its own
				c->own = 1;
				c->vel = std::max(0.05f, m->seenVel[selT][selS]);
			}
			switch (p) {
				case SchlagDraw::VEL_PARAM: c->vel = v; break;
				case SchlagDraw::CHANCE_PARAM: c->chance = v; break;
				case SchlagDraw::TUNE_PARAM: c->tune = v; break;
				case SchlagDraw::DECAY_PARAM: c->decay = v; break;
				case SchlagDraw::REP_PARAM: c->rep = (uint8_t) clamp((int) std::round(v), 1, 4); break;
				default: break;
			}
		}
	}
	/** A click on step s of row t (s: in the whole drawing). */
	void click(int t, int s) {
		if (!m)
			return;
		Cell& c = m->g.c[t][s];
		bool genra = m->showGenra && !m->g.only[t] && m->seen(t, s);
		bool isSel = selT == t && selS == s;
		if (c.on) { // a drawn hit: select it, or (selected) take it away
			if (!isSel) {
				select(t, s);
				return;
			}
			push();
			c.on = 0;
			selS = -1;
			return;
		}
		if (c.genOff) { // GENRA's hit switched off: back on
			push();
			c.genOff = 0;
			select(t, s);
			return;
		}
		if (genra) { // GENRA's hit: select it, or (selected) switch it off
			if (!isSel) {
				select(t, s);
				return;
			}
			push();
			c.genOff = 1, c.own = 0;
			selS = -1;
			return;
		}
		push(); // an empty step: a new hit with the knobs' values
		fromKnobs(c);
		c.on = 1;
		selT = t, selS = s;
	}
	void select(int t, int s) {
		selT = t, selS = s;
		loadKnobs();
	}
	void wheel(int t, int s, float d) {
		Cell& c = m->g.c[t][s];
		if (!c.on && !c.own)
			return;
		c.vel = clamp(c.vel + d * 0.05f, 0.05f, 1.f);
		if (selT == t && selS == s)
			setK(SchlagDraw::VEL_PARAM, c.vel);
	}
	void grab() {
		if (!m)
			return;
		push();
		int n = m->len();
		for (int t = 0; t < DT; t++) {
			bool any = false;
			for (int s = 0; s < n; s++)
				if (m->seen(t, s) && !m->g.c[t][s].genOff) {
					Cell& c = m->g.c[t][s];
					if (!c.on) {
						float v = c.own ? c.vel : std::max(0.05f, m->seenVel[t][s]);
						Cell keep = c;
						c = Cell();
						c.on = 1;
						c.vel = v;
						if (keep.own) {
							c.chance = keep.chance, c.tune = keep.tune, c.decay = keep.decay, c.rep = keep.rep;
						}
					}
					any = true;
				}
			if (any)
				m->g.only[t] = 1; // the row now plays the drawing instead of GENRA
		}
	}
	void copyBar() {
		int p = m->page.load();
		for (int t = 0; t < DT; t++)
			for (int i = 0; i < 16; i++)
				clip[t][i] = m->g.c[t][p * 16 + i];
		hasClip = true;
	}
	void paste() {
		if (!hasClip)
			return;
		push();
		int p = m->page.load();
		for (int t = 0; t < DT; t++)
			for (int i = 0; i < 16; i++)
				m->g.c[t][p * 16 + i] = clip[t][i];
	}
	void clearRow() {
		if (selT < 0)
			return;
		push();
		for (int s = 0; s < DS; s++)
			m->g.c[selT][s] = Cell();
		selS = -1;
	}
	void clearAll() {
		push();
		m->clearAll();
		selT = selS = -1;
	}
};

// ------------------------------------------------------------------------------------------------ widgets
/** A button drawn as the sketch: a dark field, lit in its colour when on. */
struct Btn : widget::OpaqueWidget {
	std::function<std::string()> text;
	std::function<bool()> on;
	std::function<void()> action;
	NVGcolor col = HIGHLIGHT;
	float size = 1.2f;
	std::string tip;
	void draw(const DrawArgs& args) override {
		NVGcontext* vg = args.vg;
		bool lit = on && on();
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0, 0, box.size.x, box.size.y, mm2px(0.5f));
		nvgFillColor(vg, lit ? col : fieldCol());
		nvgFill(vg);
		auto f = gui::boldFont();
		if (f && f->handle >= 0 && text) {
			nvgFontFaceId(vg, f->handle);
			nvgFontSize(vg, mm2px(size * 1.25f * TXT));
			nvgTextLetterSpacing(vg, 0.3f);
			nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			nvgFillColor(vg, nvgRGB(0xf2, 0xef, 0xe8));
			nvgText(vg, box.size.x / 2, box.size.y / 2 + 0.5f, text().c_str(), nullptr);
		}
	}
	void onButton(const ButtonEvent& e) override {
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) {
			if (action)
				action();
			e.consume(this);
			return;
		}
		OpaqueWidget::onButton(e);
	}
};

/** The panel behind everything: case, texts, the LCD frame, the plates. */
struct Face : widget::Widget {
	SchlagDraw* module = nullptr;
	Editor* ed = nullptr;
	void draw(const DrawArgs& args) override {
		NVGcontext* vg = args.vg;
		bool r = retro();
		NVGcolor txt = r ? PANEL_TXT : nvgRGB(0xe6, 0xe7, 0xec), dim = PANEL_DIM;
		nvgBeginPath(vg);
		nvgRect(vg, 0, 0, box.size.x, box.size.y);
		nvgFillColor(vg, CASE);
		nvgFill(vg);
		nvgBeginPath(vg);
		nvgRect(vg, 0.5f, 0.5f, box.size.x - 1.f, box.size.y - 1.f);
		nvgStrokeColor(vg, r ? nvgRGB(0xbe, 0xb7, 0xa5) : nvgRGB(0x2c, 0x2e, 0x36));
		nvgStrokeWidth(vg, 1.f);
		nvgStroke(vg);
		// header
		label(vg, 4.f, 6.3f, "SCHLAG DRAW", 4.0f, txt, NVG_ALIGN_LEFT);
		rrect(vg, 51.f, 3.f, 0.6f, 6.8f, 0.f, HIGHLIGHT);
		label(vg, 53.f, 5.0f, MAIN_NAME, 1.5f, txt, NVG_ALIGN_LEFT);
		label(vg, 53.f, 8.0f, "DRAW ON THE DRUMS", 1.2f, dim, NVG_ALIGN_LEFT);
		bool link = module ? module->linked.load() : true;
		nvgBeginPath(vg);
		nvgCircle(vg, mm2px(W_MM - 6.f), mm2px(6.3f), mm2px(1.f));
		nvgFillColor(vg, link ? nvgRGB(0x5a, 0xbe, 0x5a) : (r ? nvgRGB(0x8e, 0x89, 0x7c) : nvgRGB(0x3d, 0x3f, 0x48)));
		nvgFill(vg);
		label(vg, W_MM - 8.f, 6.3f, link ? "SCHLAG" : "SCHLAG ?", 1.1f, dim, NVG_ALIGN_RIGHT);
		label(vg, 4.f, 14.f, "BAR", 1.2f, txt, NVG_ALIGN_LEFT);
		// LCD frame
		rrect(vg, GX0 - 0.8f, GY0 - 0.8f, GX1 - GX0 + 1.6f, GY1 - GY0 + 1.6f, 1.2f, GRAPHITE);
		rrect(vg, GX0, GY0, GX1 - GX0, GY1 - GY0, 0.8f, SCREEN);
		// knob labels
		static const char* const KL[2][3] = {{"VEL", "CHANCE", "SWING"}, {"TUNE", "DECAY", "REPEAT"}};
		for (int row = 0; row < 2; row++)
			for (int i = 0; i < 3; i++)
				label(vg, KX[i], (row ? KY2 : KY) + 6.4f, KL[row][i], 1.25f, txt);
		label(vg, 31.f, KY2 + 10.2f, "for the hit selected (and new ones)", 1.0f, dim);
		// the HIT field
		rrect(vg, BX, KY + 13.5f, GX1 - BX, 9.5f, 0.6f, GRAPHITE);
		// jacks
		rrect(vg, 4.f, H_MM - 24.f, W_MM - 8.f, 20.f, 1.f, GRAPHITE);
		NVGcolor jl = r ? nvgRGB(0xdc, 0xd7, 0xcd) : nvgRGB(0x8a, 0x8d, 0x99);
		label(vg, 27.f, H_MM - 21.5f, "IN", 1.15f, jl);
		static const char* const IL[3] = {"CLEAR", "BAR", "VEL"};
		for (int i = 0; i < 3; i++)
			label(vg, 12.f + i * 15.f, JY + 4.6f, IL[i], 1.15f, jl);
		rrect(vg, 60.f, H_MM - 23.f, W_MM - 65.f, 18.f, 0.8f, HIGHLIGHT);
		label(vg, (60.f + W_MM - 5.f) / 2, H_MM - 21.5f, "OUT", 1.15f, nvgRGB(0xf2, 0xef, 0xe8));
		label(vg, 80.f, JY + 4.6f, "TRIG (POLY)", 1.15f, nvgRGB(0xf2, 0xef, 0xe8));
		label(vg, 108.f, JY + 4.6f, "VEL (POLY)", 1.15f, nvgRGB(0xf2, 0xef, 0xe8));
	}
};

/** The grid on the LCD (and the HIT field's text). */
struct GridView : widget::OpaqueWidget {
	SchlagDraw* module = nullptr;
	Editor* ed = nullptr;
	// local mm -> the cell
	bool cellAt(Vec p, int& t, int& i) {
		float x = p.x / mm2px(1.f) + GX0, y = p.y / mm2px(1.f) + GY0;
		t = (int) std::floor((y - (GY0 + 2.f)) / RH);
		if (t < 0 || t >= DT)
			return false;
		if (x < CX0) {
			i = -1; // the row's name
			return true;
		}
		i = (int) std::floor((x - CX0) / CW);
		return i >= 0 && i < 16;
	}
	void onButton(const ButtonEvent& e) override {
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT && module) {
			int t, i;
			if (cellAt(e.pos, t, i)) {
				if (i < 0)
					ed->selT = t, ed->selS = -1;
				else
					ed->click(t, module->page.load() * 16 + i);
			}
			e.consume(this);
			return;
		}
		OpaqueWidget::onButton(e);
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		int t, i;
		if (module && cellAt(e.pos, t, i) && i >= 0 && e.scrollDelta.y != 0.f) {
			ed->wheel(t, module->page.load() * 16 + i, e.scrollDelta.y > 0.f ? 1.f : -1.f);
			e.consume(this);
			return;
		}
		OpaqueWidget::onHoverScroll(e);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1)
			paint(args.vg);
		Widget::drawLayer(args, layer);
	}
	void draw(const DrawArgs& args) override {
		if (!module) // the module browser
			paint(args.vg);
	}
	void cellRect(NVGcontext* vg, float x, float y, float w, float h, NVGcolor c) {
		nvgBeginPath(vg);
		nvgRect(vg, mm2px(x), mm2px(y), mm2px(w), mm2px(h));
		nvgFillColor(vg, c);
		nvgFill(vg);
	}
	void paint(NVGcontext* vg) {
		nvgSave(vg);
		nvgTranslate(vg, -mm2px(GX0), -mm2px(GY0));
		bool r = retro();
		NVGcolor ink = r ? SCREEN_TXT : SCREEN_DIM;
		NVGcolor off1 = SCREEN_OFF, off2 = r ? nvgRGB(0x9c, 0xab, 0x80) : nvgRGB(0x1e, 0x20, 0x26);
		int page = module ? module->page.load() : 1;
		int play = module ? module->playIdx.load() : 6 + 16;
		for (int t = 0; t < DT; t++) {
			float y = GY0 + 2.f + t * RH;
			bool selRow = ed && ed->selT == t;
			label(vg, GX0 + 1.3f, y + RH / 2, ROW_NAMES[t], 1.15f, selRow ? selCol() : ink, NVG_ALIGN_LEFT);
			for (int i = 0; i < 16; i++) {
				int s = page * 16 + i;
				float x = CX0 + i * CW;
				cellRect(vg, x + 0.3f, y + 0.5f, CW - 0.6f, RH - 1.f, (i / 4) % 2 ? off2 : off1);
				if (!module) {
					static const char* DEMO[DT] = {"x.....x.x.x.....", "....x.......x...", "", "", "x.x.x.x.x.x.x.x.",
					                               "...x.......x....", "", ""};
					if ((int) strlen(DEMO[t]) > i && DEMO[t][i] == 'x')
						cellRect(vg, x + 0.3f, y + 0.5f, CW - 0.6f, RH - 1.f, genraCol());
					continue;
				}
				const Cell& c = module->g.c[t][s];
				bool gen = module->showGenra && module->seen(t, s);
				if (gen && !module->g.only[t]) {
					if (c.genOff) {
						nvgBeginPath(vg);
						nvgRect(vg, mm2px(x + 0.5f), mm2px(y + 0.7f), mm2px(CW - 1.f), mm2px(RH - 1.4f));
						nvgMoveTo(vg, mm2px(x + 1.f), mm2px(y + 1.2f));
						nvgLineTo(vg, mm2px(x + CW - 1.f), mm2px(y + RH - 1.2f));
						nvgStrokeColor(vg, genraCol());
						nvgStrokeWidth(vg, 1.2f);
						nvgStroke(vg);
					}
					else {
						cellRect(vg, x + 0.3f, y + 0.5f, CW - 0.6f, RH - 1.f, genraCol());
						if (c.own) // values of its own: a mark
							cellRect(vg, x + 0.3f, y + 0.5f, CW - 0.6f, 0.6f, drawnCol());
					}
				}
				else if (gen && module->g.only[t])
					cellRect(vg, x + CW / 2 - 0.3f, y + RH / 2 - 0.3f, 0.6f, 0.6f, genraCol()); // (ONLY: a dot)
				if (c.on) {
					float h = (RH - 1.f) * c.vel;
					NVGcolor dc = drawnCol();
					if (module->g.mute[t])
						dc = nvgTransRGBAf(dc, 0.35f);
					cellRect(vg, x + 0.3f, y + RH - 0.5f - h, CW - 0.6f, h, dc);
					if (c.rep > 1)
						for (int k = 1; k < c.rep; k++)
							cellRect(vg, x + 0.3f + (CW - 0.6f) * k / c.rep - 0.15f, y + RH - 0.5f - h, 0.3f, h, SCREEN);
				}
				if (ed && ed->selT == t && ed->selS == s) {
					nvgBeginPath(vg);
					nvgRect(vg, mm2px(x + 0.1f), mm2px(y + 0.3f), mm2px(CW - 0.2f), mm2px(RH - 0.6f));
					nvgStrokeColor(vg, selCol());
					nvgStrokeWidth(vg, 2.f);
					nvgStroke(vg);
				}
			}
		}
		// the step playing
		if (play >= 0 && play / 16 == page) {
			float x = CX0 + (play % 16) * CW;
			nvgBeginPath(vg);
			nvgRect(vg, mm2px(x), mm2px(GY0 + 1.7f), mm2px(CW), mm2px(DT * RH + 0.4f));
			nvgStrokeColor(vg, HIGHLIGHT);
			nvgStrokeWidth(vg, 1.5f);
			nvgStroke(vg);
		}
		// legend
		float ly = GY1 - 2.3f;
		cellRect(vg, CX0, ly - 0.8f, 2.f, 1.6f, genraCol());
		label(vg, CX0 + 3.f, ly, "GENRA", 1.1f, ink, NVG_ALIGN_LEFT);
		nvgBeginPath(vg);
		nvgRect(vg, mm2px(CX0 + 15.f), mm2px(ly - 0.8f), mm2px(2.f), mm2px(1.6f));
		nvgStrokeColor(vg, genraCol());
		nvgStrokeWidth(vg, 1.2f);
		nvgStroke(vg);
		label(vg, CX0 + 18.f, ly, "GENRA OFF", 1.1f, ink, NVG_ALIGN_LEFT);
		cellRect(vg, CX0 + 36.f, ly - 0.8f, 2.f, 1.6f, drawnCol());
		label(vg, CX0 + 39.f, ly, "DRAWN (height = VEL)", 1.1f, ink, NVG_ALIGN_LEFT);
		int bars = module ? module->lenBars : 4;
		label(vg, GX1 - 1.5f, ly, string::f("BAR %d/%d", page + 1, bars), 1.1f, ink, NVG_ALIGN_RIGHT);
		nvgRestore(vg);
	}
};

/** The HIT field: which hit is selected and its values. */
struct HitInfo : widget::Widget {
	SchlagDraw* module = nullptr;
	Editor* ed = nullptr;
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1 && module)
			paint(args.vg);
		Widget::drawLayer(args, layer);
	}
	void paint(NVGcontext* vg) {
		NVGcolor head = retro() ? nvgRGB(0xbe, 0xb9, 0xaf) : nvgRGB(0x8a, 0x8d, 0x99);
		NVGcolor txt = nvgRGB(0xf2, 0xef, 0xe8), sub = retro() ? nvgRGB(0xdc, 0xd7, 0xcd) : nvgRGB(0xd9, 0xdb, 0xe2);
		label(vg, 2.f, 2.8f, "HIT", 1.0f, head, NVG_ALIGN_LEFT);
		std::string a, b;
		if (ed->selT >= 0 && ed->selS >= 0) {
			const Cell& c = module->g.c[ed->selT][ed->selS];
			bool genra = !c.on;
			a = string::f("%s · BAR %d · STEP %d%s", ROW_NAMES[ed->selT], ed->selS / 16 + 1, ed->selS % 16 + 1,
			              genra ? " · GENRA" : "");
			if (genra && !c.own)
				b = c.genOff ? "switched off (click: back on)" : "as GENRA plays it (turn a knob: own values)";
			else
				b = string::f("VEL %d  TUNE %+d  DECAY %d%%  REP %d  %d%%", (int) std::round(c.vel * 100.f),
				              (int) std::round(c.tune), (int) std::round(c.decay * 100.f), c.rep,
				              (int) std::round(c.chance * 100.f));
		}
		else if (ed->selT >= 0) {
			a = string::f("%s (row: CLEAR ROW)", ROW_NAMES[ed->selT]);
			b = "click a step to draw";
		}
		else {
			a = "none selected";
			b = "click a step to draw a hit";
		}
		label(vg, 9.f, 2.8f, a, 1.25f, txt, NVG_ALIGN_LEFT);
		label(vg, 2.f, 6.8f, b, 1.15f, sub, NVG_ALIGN_LEFT);
	}
};

struct SchlagDrawWidget : ModuleWidget {
	Editor ed;

	Btn* btn(float x0, float y0, float x1, float y1, std::function<std::string()> text, std::function<bool()> on,
	         std::function<void()> action, NVGcolor col = HIGHLIGHT, float size = 1.2f) {
		Btn* b = new Btn;
		b->box.pos = mm2px(Vec(x0, y0));
		b->box.size = mm2px(Vec(x1 - x0, y1 - y0));
		b->text = text;
		b->on = on;
		b->action = action;
		b->col = col;
		b->size = size;
		addChild(b);
		return b;
	}
	static std::function<std::string()> T(const char* s) {
		std::string t = s;
		return [t]() { return t; };
	}

	SchlagDrawWidget(SchlagDraw* m) {
		setModule(m);
		ed.m = m;
		box.size = Vec(RACK_GRID_WIDTH * HP, RACK_GRID_HEIGHT);
		Face* face = new Face;
		face->module = m;
		face->ed = &ed;
		face->box.size = box.size;
		addChild(face);
		NVGcolor grey = greyOn();
		// top row
		for (int i = 0; i < 4; i++)
			btn(10.5f + i * 7.5f, 11.5f, 16.5f + i * 7.5f, 16.5f, T(string::f("%d", i + 1).c_str()),
			    [=]() { return m && m->page.load() == i; },
			    [=]() {
				    if (m && i < m->lenBars) {
					    m->page.store(i);
					    m->follow = false;
				    }
			    });
		btn(42.f, 11.5f, 66.f, 16.5f,
		    [=]() { return string::f("LEN %d BAR%s", m ? m->lenBars : 4, m && m->lenBars == 1 ? "" : "S"); }, nullptr,
		    [=]() {
			    if (!m)
				    return;
			    m->lenBars = m->lenBars == 4 ? 1 : m->lenBars * 2;
			    m->page.store(std::min(m->page.load(), m->lenBars - 1));
		    });
		btn(68.f, 11.5f, 85.f, 16.5f, T("GENRA"), [=]() { return m && m->showGenra; },
		    [=]() {
			    if (m)
				    m->showGenra = !m->showGenra;
		    },
		    grey);
		btn(87.f, 11.5f, 106.f, 16.5f, T("FOLLOW"), [=]() { return m && m->follow; },
		    [=]() {
			    if (m)
				    m->follow = !m->follow;
		    },
		    grey);
		btn(108.f, 11.5f, GX1, 16.5f, T("GRAB"), []() { return true; }, [this]() { ed.grab(); });
		// the grid
		GridView* gv = new GridView;
		gv->module = m;
		gv->ed = &ed;
		gv->box.pos = mm2px(Vec(GX0, GY0));
		gv->box.size = mm2px(Vec(CX1 - GX0, GY1 - GY0));
		addChild(gv);
		// the rows' ADD / ONLY and M
		for (int t = 0; t < DT; t++) {
			float y = GY0 + 2.f + t * RH, mx = CX1 + 1.2f;
			btn(mx, y + 0.7f, mx + 9.2f, y + RH - 0.7f, [=]() { return std::string(m && m->g.only[t] ? "ONLY" : "ADD"); },
			    [=]() { return m && m->g.only[t]; },
			    [=]() {
				    if (m) {
					    ed.push();
					    m->g.only[t] ^= 1;
				    }
			    },
			    HIGHLIGHT, 1.05f);
			btn(mx + 10.f, y + 0.7f, GX1 - 0.8f, y + RH - 0.7f, T("M"), [=]() { return m && m->g.mute[t]; },
			    [=]() {
				    if (m)
					    m->g.mute[t] ^= 1;
			    },
			    grey, 1.05f);
		}
		// knobs
		addParam(createParamCentered<GSmallKnob>(mm2px(Vec(KX[0], KY)), m, SchlagDraw::VEL_PARAM));
		addParam(createParamCentered<GSmallKnob>(mm2px(Vec(KX[1], KY)), m, SchlagDraw::CHANCE_PARAM));
		addParam(createParamCentered<GSmallKnob>(mm2px(Vec(KX[2], KY)), m, SchlagDraw::SWING_PARAM));
		addParam(createParamCentered<GSmallKnob>(mm2px(Vec(KX[0], KY2)), m, SchlagDraw::TUNE_PARAM));
		addParam(createParamCentered<GSmallKnob>(mm2px(Vec(KX[1], KY2)), m, SchlagDraw::DECAY_PARAM));
		addParam(createParamCentered<GSmallKnob>(mm2px(Vec(KX[2], KY2)), m, SchlagDraw::REP_PARAM));
		// buttons
		btn(BX, KY - 6.f, BX + 31.f, KY - 1.5f, T("COPY BAR"), nullptr, [this]() {
			if (ed.m)
				ed.copyBar();
		});
		btn(BX + 33.f, KY - 6.f, GX1, KY - 1.5f, T("PASTE"), nullptr, [this]() {
			if (ed.m)
				ed.paste();
		});
		btn(BX, KY + 0.5f, BX + 31.f, KY + 5.f, T("CLEAR ROW"), nullptr, [this]() {
			if (ed.m)
				ed.clearRow();
		});
		btn(BX + 33.f, KY + 0.5f, GX1, KY + 5.f, T("UNDO"), nullptr, [this]() { ed.doUndo(); });
		btn(BX, KY + 7.f, GX1, KY + 11.5f, T("CLEAR ALL"), []() { return true; }, [this]() {
			if (ed.m)
				ed.clearAll();
		});
		HitInfo* hi = new HitInfo;
		hi->module = m;
		hi->ed = &ed;
		hi->box.pos = mm2px(Vec(BX, KY + 13.5f));
		hi->box.size = mm2px(Vec(GX1 - BX, 9.5f));
		addChild(hi);
		// jacks
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(12.f, JY)), m, SchlagDraw::CLEAR_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(27.f, JY)), m, SchlagDraw::BAR_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(42.f, JY)), m, SchlagDraw::VEL_INPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(80.f, JY)), m, SchlagDraw::TRIG_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(108.f, JY)), m, SchlagDraw::VELO_OUTPUT));
	}

	void step() override {
		ed.watchKnobs();
		ModuleWidget::step();
	}

	void appendContextMenu(Menu* menu) override {
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("Put SCHLAG DRAW right next to SCHLAG (on its right)."));
		menu->addChild(createMenuLabel("Click: draw / select; click the selected hit: away."));
		menu->addChild(createMenuLabel("A GENRA hit: select, click again: off. Wheel: VEL."));
	}
};

} // namespace schlagdraw

Model* modelSchlagDraw = createModel<schlagdraw::SchlagDraw, schlagdraw::SchlagDrawWidget>("SchlagDraw");
