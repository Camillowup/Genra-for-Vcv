// SPDX-License-Identifier: GPL-3.0-only
// GENRA CHOP and GENRA TECHNO (GRID, FX): the look of these modules (colours, fonts, buttons, fields).
// Buttons and fields have a right-click menu (MIDI learn, set by the module widget) and blink while they learn.
#pragma once
#include "../core/Family.hpp"
// ================================================================ the panel
// Umbau 2026: shared by GENRA CHOP (RETRO, GENRA_LOOK 1) and GENRA TECHNO (TECHNO, 0) for GRID and FX: same names,
// the colours of the package's look (TECHNO: tools/panels/techno.py's table).
#if GENRA_LOOK == 1
static const NVGcolor C_GRAPH = nvgRGB(0x3b, 0x3a, 0x38), C_CREAM = nvgRGB(0xec, 0xe7, 0xda), C_RED = nvgRGB(0xc8, 0x31, 0x2b),
                      C_PAD = nvgRGB(0xb9, 0xb4, 0xa6), C_PADEDGE = nvgRGB(0x8f, 0x8a, 0x7c), C_INK = nvgRGB(0x3b, 0x3a, 0x37),
                      C_INKDIM = nvgRGB(0x77, 0x73, 0x6a), C_LCD = nvgRGB(0xa9, 0xb9, 0x8c), C_LCDINK = nvgRGB(0x24, 0x30, 0x1a),
                      C_YELLOW = nvgRGB(0xd6, 0xa6, 0x40), C_YELLOWINK = nvgRGB(0x2a, 0x24, 0x16);
// 14 Dec 2026 (dark mode): the colours stay GENRA CHOP's; palette::toLook turns them into the dark look as they are drawn.
// Ink on the case (text) and ink on a pad differ by one step from the graphite, so the dark look can tell them apart
// (text light on the dark case, the pads light grey with dark ink).
static const NVGcolor C_PADINK = nvgRGB(0x3b, 0x3a, 0x39);
#else
static const NVGcolor C_GRAPH = nvgRGB(0x2c, 0x2e, 0x36), C_CREAM = nvgRGB(0xe6, 0xe7, 0xec), C_RED = nvgRGB(0xff, 0x4a, 0x4a),
                      C_PAD = nvgRGB(0x2c, 0x2e, 0x36), C_PADEDGE = nvgRGB(0x8a, 0x8d, 0x99), C_INK = nvgRGB(0xd9, 0xdb, 0xe2),
                      C_INKDIM = nvgRGB(0x8a, 0x8d, 0x99), C_LCD = nvgRGB(0x07, 0x08, 0x0a), C_LCDINK = nvgRGB(0xe6, 0xe7, 0xec),
                      C_YELLOW = nvgRGB(0xff, 0x8c, 0x2e), C_YELLOWINK = nvgRGB(0xff, 0xff, 0xff);
static const NVGcolor C_PADINK = C_INK;
#endif
/** A colour of the RETRO drawing in the package's look: itself in RETRO; in TECHNO the warm greys become the dark,
 *  cool greys of GENRA TECHNO, the muted track colours its bright ones (alpha kept). */
inline NVGcolor LK(NVGcolor c) {
#if GENRA_LOOK == 1
	return c;
#else
	int r = (int) std::round(c.r * 255), g = (int) std::round(c.g * 255), b = (int) std::round(c.b * 255);
	auto is = [&](int R, int G, int B) { return r == R && g == G && b == B; };
	NVGcolor o = c;
	if (is(0x8a, 0x8f, 0xb8))
		o = palette::DRUMS;
	else if (is(0x9f, 0xbf, 0x5a))
		o = palette::BASS;
	else if (is(0x5f, 0xb7, 0xb0))
		o = palette::MELODY;
	else if (is(0xd5, 0x8a, 0xa6))
		o = palette::PADS;
	else if (is(0xd9, 0x56, 0x3f))
		o = palette::CHOP;
	else if (is(0xf2, 0xc9, 0x4a) || is(0xf2, 0xc9, 0x6a))
		o = nvgRGB(0xff, 0x8c, 0x2e);
	else if (is(0x3a, 0x4a, 0x2a))
		o = nvgRGB(0x8a, 0x8d, 0x99);
	else if (std::max(r, std::max(g, b)) - std::min(r, std::min(g, b)) < 0x18 && r < 0xc0) {
		// a warm grey: darker and cool (0x2c → 0x14, 0x55 → 0x2c)
		float l = (r + g + b) / (3.f * 255.f);
		float d = std::max(0.f, l * 0.62f - 0.005f);
		o = nvgRGBf(d * 0.95f, d, d * 1.18f);
	}
	o.a = c.a;
	return o;
#endif
}
#if GENRA_LOOK == 1
/** The knobs of GRID and FX: GENRA CHOP's (res/HHKnob*.svg) … */
struct UiKnob : app::SvgKnob {
	UiKnob() {
		minAngle = -0.83f * M_PI;
		maxAngle = 0.83f * M_PI;
		setSvg(Svg::load(asset::plugin(pluginInstance, "res/HHKnob.svg")));
	}
};
struct UiKnobSmall : app::SvgKnob {
	UiKnobSmall() {
		minAngle = -0.83f * M_PI;
		maxAngle = 0.83f * M_PI;
		setSvg(Svg::load(asset::plugin(pluginInstance, "res/HHKnobSmall.svg")));
	}
};
#else
/** … or the package's own (res/knob). */
struct UiKnob : GKnob {};
struct UiKnobSmall : GSmallKnob {};
#endif

/** The ring of a control that waits for MIDI learn. */
inline void learnRing(NVGcontext* vg, float w, float h) {
	float a = 0.5f + 0.5f * std::sin(8.f * (float) system::getTime());
	nvgBeginPath(vg);
	nvgRoundedRect(vg, -1.5f, -1.5f, w + 3.f, h + 3.f, 3.f);
	nvgStrokeColor(vg, nvgRGBAf(0.84f, 0.65f, 0.25f, a));
	nvgStrokeWidth(vg, 2.f);
	nvgStroke(vg);
}

/** Dark mode of GENRA CHOP (14 Dec 2026): true while a module of GENRA CHOP draws in the dark look. */
inline bool darkNow() { return palette::HOME == palette::RETRO && palette::LOOK != palette::RETRO; }
/** The waveforms: the LCD's green in GENRA CHOP; in its dark look bright and a little bolder (Bastian, 14 Dec 2026). */
inline NVGcolor waveCol() { return darkNow() ? nvgRGB(0xe8, 0xf0, 0xff) : C_LCD; }
inline float waveMin(float w) { return darkNow() ? std::max(1.1f, w) : std::max(0.6f, w); }

inline std::shared_ptr<window::Font> uiBold() { return APP->window->loadFont(asset::system("res/fonts/Nunito-Bold.ttf")); }
inline std::shared_ptr<window::Font> lcdFont() {
	return APP->window->loadFont(asset::system("res/fonts/ShareTechMono-Regular.ttf"));
}
inline void label(NVGcontext* vg, std::shared_ptr<window::Font> f, float x, float y, const std::string& s, float size,
                  NVGcolor col, int align = NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE) {
	if (!f)
		return;
	nvgFontFaceId(vg, f->handle);
	nvgFontSize(vg, size);
	nvgTextLetterSpacing(vg, 0.4f);
	nvgFillColor(vg, col);
	nvgTextAlign(vg, align);
	nvgText(vg, x, y, s.c_str(), NULL);
}
/** A label that never reaches past maxW: smaller if it has to. */
inline void labelFit(NVGcontext* vg, std::shared_ptr<window::Font> f, float x, float y, const std::string& s, float size, float maxW,
                     NVGcolor col, int align = NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE) {
	if (!f || s.empty())
		return;
	nvgFontFaceId(vg, f->handle);
	nvgFontSize(vg, size);
	nvgTextLetterSpacing(vg, 0.4f);
	float w = nvgTextBounds(vg, 0, 0, s.c_str(), NULL, NULL);
	if (w > maxW && maxW > 4.f)
		size = std::max(4.5f, size * maxW / w);
	label(vg, f, x, y, s, size, col, align);
}
inline Rect rectOf(const float* v) { return Rect(Vec(v[0], v[1]), Vec(v[2], v[3])); }

/** Rack MIDI-MAP for our buttons and fields (2.8): the button / field is a ParamWidget with a param of its own
 * (map(): appended after the module's knobs). A value over half presses the button; a field goes through its list
 * (0..1) and takes the entry when the knob rests for 0.3 s. A click touches the param (MIDI-MAP learns it). Values
 * set by the code (a patch, undo) do nothing: the module bumps a counter in dataFromJson. */
struct MapCtl {
	const float* rect;
	const char* name;
};

/** A button in the look (label in the button): press calls `act`; `lit` shows a toggle's state. */
struct HHButton : app::ParamWidget {
	std::string text;
	NVGcolor col = C_GRAPH, textCol = C_CREAM;
	std::function<void()> act, release;
	std::function<bool()> lit, learning;
	std::function<NVGcolor()> colOf, textColOf; // colours that change (else col / textCol)
	std::function<void(ui::Menu*)> rightMenu;
	float fontSize = 9.5f;
	int symbol = 0; // 1 play triangle, 2 stop square (before the text)
	bool down = false;
	float lastV = 0.f;
	bool primed = false;
	const uint32_t* code = nullptr;
	uint32_t seenCode = 0;
	void map(engine::Module* m, int id, const uint32_t* jsonCode) {
		module = m;
		paramId = id;
		code = jsonCode;
	}
	void step() override {
		ParamWidget::step();
		if (!module || paramId < 0 || paramId >= (int) module->params.size())
			return;
		float v = module->params[paramId].getValue();
		uint32_t c = code ? *code : 0;
		if (primed && c == seenCode) {
			if (v >= 0.5f && lastV < 0.5f && act)
				act();
			if (v < 0.5f && lastV >= 0.5f && release)
				release();
		}
		primed = true;
		seenCode = c;
		lastV = v;
	}
	void onEnter(const EnterEvent& e) override {}
	void onLeave(const LeaveEvent& e) override {}
	void onDoubleClick(const DoubleClickEvent& e) override { e.consume(this); }
	void draw(const DrawArgs& args) override {
		bool on = lit && lit();
		NVGcolor c = colOf ? colOf() : col;
		if (down)
			c = nvgLerpRGBA(c, nvgRGB(0, 0, 0), 0.25f);
		nvgBeginPath(args.vg);
		nvgRoundedRect(args.vg, 0, 0, box.size.x, box.size.y, 2.4f);
		nvgFillColor(args.vg, c);
		nvgFill(args.vg);
		if (on) {
			nvgBeginPath(args.vg);
			nvgRoundedRect(args.vg, 1.f, 1.f, box.size.x - 2.f, box.size.y - 2.f, 2.f);
			nvgStrokeColor(args.vg, nvgRGB(0xff, 0xe0, 0x8a));
			nvgStrokeWidth(args.vg, 1.6f);
			nvgStroke(args.vg);
		}
		float tx = box.size.x / 2;
		// the label always fits: smaller when it would reach past the button (with a little edge)
		float fs = fontSize;
		std::shared_ptr<window::Font> font = uiBold();
		if (font && !text.empty()) {
			nvgFontFaceId(args.vg, font->handle);
			nvgFontSize(args.vg, fs);
			nvgTextLetterSpacing(args.vg, 0.4f);
			float tw = nvgTextBounds(args.vg, 0, 0, text.c_str(), NULL, NULL);
			float avail = box.size.x - 8.f - (symbol ? 9.f : 0.f);
			if (tw > avail && avail > 4.f)
				fs = std::max(5.f, fs * avail / tw);
		}
		if (symbol) {
			nvgFontFaceId(args.vg, uiBold()->handle);
			nvgFontSize(args.vg, fs);
			nvgTextLetterSpacing(args.vg, 0.4f);
			float tw = nvgTextBounds(args.vg, 0, 0, text.c_str(), NULL, NULL);
			float x0 = (box.size.x - tw - 9.f) / 2, y = box.size.y / 2;
			nvgBeginPath(args.vg);
			if (symbol == 1) {
				nvgMoveTo(args.vg, x0, y - 3.2f);
				nvgLineTo(args.vg, x0 + 5.5f, y);
				nvgLineTo(args.vg, x0, y + 3.2f);
				nvgClosePath(args.vg);
			}
			else
				nvgRect(args.vg, x0, y - 2.7f, 5.4f, 5.4f);
			nvgFillColor(args.vg, C_CREAM);
			nvgFill(args.vg);
			tx = x0 + 9.f + tw / 2;
		}
		label(args.vg, uiBold(), tx, box.size.y / 2 + 0.5f, text, fs, textColOf ? textColOf() : textCol);
		if (learning && learning())
			learnRing(args.vg, box.size.x, box.size.y);
		ParamWidget::draw(args);
	}
	void onButton(const ButtonEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && e.action == GLFW_PRESS) {
			if (module && paramId >= 0 && (e.mods & RACK_MOD_MASK) == 0)
				ParamWidget::onButton(e); // touch the param (MIDI-MAP learns it)
			down = true;
			if (act)
				act();
			e.consume(this);
		}
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT && e.action == GLFW_PRESS && rightMenu) {
			rightMenu(createMenu());
			e.consume(this);
		}
	}
	void onDragEnd(const DragEndEvent& e) override {
		down = false;
		if (release)
			release();
	}
};

/** A field with a value: click opens the list, the mouse wheel steps through it. */
struct HHField : app::ParamWidget {
	std::function<std::string()> value;
	std::function<int()> count, current;
	std::function<std::string(int)> item;
	std::function<void(int)> choose;
	std::function<bool()> learning;
	std::function<void(ui::Menu*)> rightMenu;
	bool light = false; // dark mode (14 Dec 2026): a light grey field with dark writing (the tracks' types, Transient)
	const uint32_t* code = nullptr;
	float seen = -1.f;
	uint32_t seenCode = 0;
	double movedAt = 0.0;
	int want = -1;
	void map(engine::Module* m, int id, const uint32_t* jsonCode) {
		module = m;
		paramId = id;
		code = jsonCode;
	}
	void step() override {
		ParamWidget::step();
		if (!module || paramId < 0 || paramId >= (int) module->params.size() || !count || !choose)
			return;
		float v = module->params[paramId].getValue();
		uint32_t c = code ? *code : 0;
		if (c != seenCode || seen < 0.f) {
			seenCode = c;
			seen = v;
			want = -1;
			return;
		}
		double now = system::getTime();
		if (std::fabs(v - seen) > 1e-5f) {
			seen = v;
			int n = count();
			if (n > 0) {
				want = clamp((int) std::round(v * (n - 1)), 0, n - 1);
				movedAt = now;
			}
		}
		if (want >= 0 && now - movedAt >= 0.3) {
			if (!current || current() != want)
				choose(want);
			want = -1;
		}
	}
	void onEnter(const EnterEvent& e) override {}
	void onLeave(const LeaveEvent& e) override {}
	void onDoubleClick(const DoubleClickEvent& e) override { e.consume(this); }
	void draw(const DrawArgs& args) override {
		if (learning && learning())
			learnRing(args.vg, box.size.x, box.size.y);
		bool lit = light && darkNow();
		if (lit) {
			nvgBeginPath(args.vg);
			nvgRoundedRect(args.vg, 0, 0, box.size.x, box.size.y, 2.4f);
			nvgFillColor(args.vg, nvgRGB(0xb4, 0xb8, 0xc2));
			nvgFill(args.vg);
		}
		std::string v = value ? value() : "";
		nvgSave(args.vg);
		nvgIntersectScissor(args.vg, 0, 0, box.size.x - 9.f, box.size.y);
		// smaller when it would not fit (GENRA CHOP 2.11.0: Transient / PAT next to the chop track's M and L)
		labelFit(args.vg, uiBold(), 5.f, box.size.y / 2 + 0.5f, v, 9.5f, box.size.x - 15.f, lit ? nvgRGB(0x17, 0x18, 0x1d) : C_CREAM,
		         NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		nvgRestore(args.vg);
		// the arrow
		float x = box.size.x - 6.f, y = box.size.y / 2;
		nvgBeginPath(args.vg);
		nvgMoveTo(args.vg, x - 2.6f, y - 1.3f);
		nvgLineTo(args.vg, x + 2.6f, y - 1.3f);
		nvgLineTo(args.vg, x, y + 1.7f);
		nvgClosePath(args.vg);
		nvgFillColor(args.vg, C_RED);
		nvgFill(args.vg);
		ParamWidget::draw(args);
	}
	void onButton(const ButtonEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && e.action == GLFW_PRESS && count) {
			if (module && paramId >= 0 && (e.mods & RACK_MOD_MASK) == 0)
				ParamWidget::onButton(e); // touch the param (MIDI-MAP learns it)
			ui::Menu* menu = createMenu();
			int n = count(), cur = current ? current() : -1;
			for (int i = 0; i < n; i++)
				menu->addChild(createCheckMenuItem(item(i), "", [=]() { return cur == i; }, [=]() { choose(i); }));
			e.consume(this);
		}
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT && e.action == GLFW_PRESS && rightMenu) {
			rightMenu(createMenu());
			e.consume(this);
		}
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		if (!count || !current)
			return;
		int n = count();
		int d = e.scrollDelta.y > 0 ? -1 : (e.scrollDelta.y < 0 ? 1 : 0);
		if (d && n > 0)
			choose(clamp(current() + d, 0, n - 1));
		e.consume(this);
	}
};

/** The module: nb buttons and nf fields for MIDI-MAP (the widget names them from its tables; only ever append). */
inline void configMapCtls(engine::Module* m, int firstBtn, int nb, int firstFld, int nf) {
	for (int i = 0; i < nb; i++) {
		m->configButton(firstBtn + i, string::f("Button %d (for MIDI-MAP)", i + 1));
		m->paramQuantities[firstBtn + i]->randomizeEnabled = false;
	}
	for (int i = 0; i < nf; i++) {
		m->configParam(firstFld + i, 0.f, 1.f, 0.f, string::f("Field %d (for MIDI-MAP)", i + 1), " %", 0.f, 100.f);
		m->paramQuantities[firstFld + i]->randomizeEnabled = false;
		m->paramQuantities[firstFld + i]->resetEnabled = false;
	}
}
/** The widget, once the panel is built: every button and field at a rect of the tables gets its param. */
inline void mapCtls(widget::Widget* mw, engine::Module* m, int firstBtn, const MapCtl* b, int nb, int firstFld, const MapCtl* f,
                    int nf, const uint32_t* code) {
	if (!m)
		return;
	for (int i = 0; i < nb; i++)
		if (engine::ParamQuantity* q = m->paramQuantities[firstBtn + i])
			q->name = std::string(b[i].name) + " (a button: MIDI-MAP can press it)";
	for (int i = 0; i < nf; i++)
		if (engine::ParamQuantity* q = m->paramQuantities[firstFld + i])
			q->name = std::string(f[i].name) + " select (for MIDI-MAP: a knob goes through the list)";
	for (widget::Widget* w : mw->children) {
		if (HHButton* x = dynamic_cast<HHButton*>(w)) {
			for (int i = 0; i < nb; i++)
				if (x->box.pos.equals(rectOf(b[i].rect).pos) && x->box.size.equals(rectOf(b[i].rect).size))
					x->map(m, firstBtn + i, code);
		}
		else if (HHField* y = dynamic_cast<HHField*>(w)) {
			for (int i = 0; i < nf; i++)
				if (y->box.pos.equals(rectOf(f[i].rect).pos) && y->box.size.equals(rectOf(f[i].rect).size))
					y->map(m, firstFld + i, code);
		}
	}
}
