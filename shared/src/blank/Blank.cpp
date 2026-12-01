// SPDX-License-Identifier: GPL-3.0-only
// BLANK: a blank panel of the GENRA family (1 Dec 2026), in the look of its package (GENRA_LOOK: GENRA CHOP's RETRO or
// GENRA TECHNO's dark case). Drag its left or right edge: 2, 3 or 4 HP. Its own name down the middle (double-click to
// type it), a colour in the block at the bottom (click or mouse wheel: the next one). A track colour blinks the block
// with that track of the package's main module (drums, bass, melody/MOTIV, pads; light blue: STAB in GENRA TECHNO,
// orange: the chop in GENRA CHOP); the other colours stay lit. Width, name, colour and blink are saved with the patch.
//
// Each package compiles this through its src/shared_Blank.cpp. GENRA CHOP defines GENRA_BLANK_CHOP_HITS there and
// gives genraChopHits() (its chop track is not in the link hub's outputs).
#include "../core/Family.hpp"
#include "../Follow.hpp"
#include "../link/GenraPorts.hpp"
#include "../ui/GenraUI.hpp"
#include <cctype>

#ifdef GENRA_BLANK_CHOP_HITS
uint32_t genraChopHits(Module* m); // GENRA CHOP's GenraChop.cpp
#endif

namespace genra_blank {

static const int MIN_HP = 2, MAX_HP = 4;
static const size_t MAX_NAME = 24;

// the colours (the order is saved: only ever append)
enum Col { C_RED, C_DRUMS, C_BASS, C_MELODY, C_PADS, C_ORANGE, C_LIGHTBLUE, C_YELLOW, C_GREY, C_WHITE, NUM_COLS };
static const char* const COL_NAMES[NUM_COLS] = {"Red", "Drums", "Bass", "Melody", "Pads", "Orange",
                                                "Light blue", "Yellow", "Grey", "White"};

static NVGcolor colour(int c) {
	using namespace palette;
	switch (c) {
		case C_DRUMS: return DRUMS;
		case C_BASS: return BASS;
		case C_MELODY: return MELODY;
		case C_PADS: return PADS;
		case C_ORANGE: return pick(nvgRGB(0xff, 0x8c, 0x2a), nvgRGB(0xe0, 0x9a, 0x3a));
		case C_LIGHTBLUE: return STAB; // (2.3.1: GENRA TECHNO's STAB colour)
		case C_YELLOW: return pick(nvgRGB(0xf2, 0xd4, 0x3a), nvgRGB(0xd6, 0xb4, 0x4a));
		case C_GREY: return pick(nvgRGB(0x8a, 0x8d, 0x99), nvgRGB(0x8f, 0x8a, 0x7c));
		case C_WHITE: return pick(nvgRGB(0xe6, 0xe7, 0xec), nvgRGB(0xf2, 0xef, 0xe6));
		default: return HIGHLIGHT;
	}
}
/** The colour blinks with a track of the main module: drums, bass, melody, pads; in GENRA CHOP orange (the chop), in
 *  GENRA TECHNO light blue (STAB, its colour there; 1 Dec 2026). */
static bool isTrack(int c) {
	bool retro = palette::LOOK == palette::RETRO;
	return c == C_DRUMS || c == C_BASS || c == C_MELODY || c == C_PADS || (retro ? c == C_ORANGE : c == C_LIGHTBLUE);
}
static const char* trackName(int c) {
	switch (c) {
		case C_DRUMS: return "drums";
		case C_BASS: return "bass";
		case C_MELODY: return "melody (MOTIV)";
		case C_PADS: return "pads";
		case C_ORANGE: return "chop";
		case C_LIGHTBLUE: return "stab";
		default: return "";
	}
}

struct Blank : Module {
	enum ParamId { COLOR_PARAM, NUM_PARAMS };

	// UI thread only
	int hp = 3;
	std::string name;
	bool hideName = false;
	// both threads
	std::atomic<bool> blink{true};
	follow::Ref src; // the package's main module (found by the panel)
	// audio thread → panel
	float flash = 0.f;
	std::atomic<bool> tracking{false};
	bool lastHigh = false;
	uint32_t lastHits = 0;
	int lastCol = -1;

	Blank() {
		config(NUM_PARAMS, 0, 0, 0);
		std::vector<std::string> labels(COL_NAMES, COL_NAMES + NUM_COLS);
		configSwitch(COLOR_PARAM, 0.f, NUM_COLS - 1, 0.f, "Colour", labels);
	}
	void onRemove(const RemoveEvent& e) override { follow::gone(this); }

	/** One of the main module's outputs (as of the last frame), channel ch, at or above 1 V. */
	bool high(int outputId, int ch, int64_t frame) {
		const float* v = follow::genraFrame(src, outputId, frame);
		return v && v[ch] >= 1.f;
	}

	void process(const ProcessArgs& args) override {
		int c = clamp((int) std::round(params[COLOR_PARAM].getValue()), 0, NUM_COLS - 1);
		Module* main = src.to.load();
		bool on = blink.load() && main && isTrack(c);
		if (c != lastCol) {
			lastCol = c;
			lastHigh = false;
			flash = 0.f;
#ifdef GENRA_BLANK_CHOP_HITS
			lastHits = main ? genraChopHits(main) : 0;
#endif
		}
		if (on) {
			bool hit = false;
#ifdef GENRA_BLANK_CHOP_HITS
			if (c == C_ORANGE) {
				uint32_t h = genraChopHits(main);
				hit = h != lastHits;
				lastHits = h;
			} else
#endif
			{
				bool g = false;
				int64_t f = args.frame;
				namespace gp = genraports;
				switch (c) {
					case C_DRUMS:
						for (int i = 0; i < gp::NUM_DRUM_OUTPUTS && !g; i++)
							g = high(gp::DRUM_OUTPUT + i, 0, f);
						break;
					case C_BASS: g = high(gp::BASS_GATE_OUTPUT, 0, f); break;
					case C_MELODY: g = high(gp::MEL_GATE_OUTPUT, 0, f); break;
					case C_PADS:
						for (int i = 0; i < 4 && !g; i++)
							g = high(gp::PAD_GATE_OUTPUT, i, f);
						break;
					case C_LIGHTBLUE: // GENRA TECHNO's STAB (a source without it: nothing)
						for (int i = 0; i < 4 && !g; i++)
							g = high(gp::STAB_GATE_OUTPUT, i, f);
						break;
					default: break;
				}
				// drum triggers are short: any new trigger (rise) lights it, a held gate does not re-light it
				hit = g && !lastHigh;
				lastHigh = g;
			}
			if (hit)
				flash = 1.f;
			else
				flash = std::max(0.f, flash - args.sampleTime / 0.16f);
		}
		tracking.store(on, std::memory_order_relaxed);
	}

	json_t* dataToJson() override {
		json_t* o = json_object();
		json_object_set_new(o, "hp", json_integer(hp));
		json_object_set_new(o, "name", json_string(name.c_str()));
		json_object_set_new(o, "hideName", json_boolean(hideName));
		json_object_set_new(o, "blink", json_boolean(blink.load()));
		return o;
	}
	void dataFromJson(json_t* o) override {
		if (json_t* j = json_object_get(o, "hp"))
			hp = clamp((int) json_integer_value(j), MIN_HP, MAX_HP);
		if (json_t* j = json_object_get(o, "name"))
			name = json_string_value(j) ? json_string_value(j) : "";
		if (json_t* j = json_object_get(o, "hideName"))
			hideName = json_boolean_value(j);
		if (json_t* j = json_object_get(o, "blink"))
			blink = json_boolean_value(j);
	}
	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		name.clear();
		hideName = false;
		blink = true;
	}
};

// ---------------------------------------------------------------- panel
static std::string upper(const std::string& s) {
	std::string u = s;
	for (char& ch : u)
		ch = (char) std::toupper((unsigned char) ch);
	return u;
}

static void text(NVGcontext* vg, int font, float x, float y, const char* s, float size, NVGcolor c, float spacing = 0.f) {
	nvgFontFaceId(vg, font);
	nvgFontSize(vg, size);
	nvgTextLetterSpacing(vg, spacing);
	nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	nvgFillColor(vg, c);
	nvgText(vg, x, y, s, nullptr);
}

/** The block at the bottom, in mm: centre y, half width / height. */
static const float BLOCK_Y = 119.3f, BLOCK_HW = 1.6f, BLOCK_HH = 0.7f;

struct Face : widget::TransparentWidget {
	Blank* module = nullptr;
	int previewCol = 0; // in the module browser
	std::string previewName;

	int col() const {
		return module ? clamp((int) std::round(module->params[Blank::COLOR_PARAM].getValue()), 0, NUM_COLS - 1) : previewCol;
	}
	void draw(const DrawArgs& args) override {
		NVGcontext* vg = args.vg;
		using namespace palette;
		bool retro = LOOK == RETRO;
		float W = box.size.x, H = box.size.y, Wmm = W / mm2px(1.f);
		NVGcolor txt = retro ? GRAPHITE : nvgRGB(0xe6, 0xe7, 0xec);
		NVGcolor sub = retro ? nvgRGB(0x77, 0x73, 0x6a) : nvgRGB(0x8a, 0x8d, 0x99);
		// the case
		nvgBeginPath(vg);
		nvgRect(vg, 0, 0, W, H);
		nvgFillColor(vg, CASE);
		nvgFill(vg);
		nvgBeginPath(vg);
		nvgRect(vg, 0.5f, 0.5f, W - 1.f, H - 1.f);
		nvgStrokeColor(vg, retro ? nvgRGB(0xbe, 0xb7, 0xa5) : nvgRGB(0x2c, 0x2e, 0x36));
		nvgStrokeWidth(vg, 1.f);
		nvgStroke(vg);
		auto f = genra_ui::boldFont();
		if (!f || f->handle < 0)
			return;
		bool narrow = Wmm < 12.f;
		// the head: GENRA, the red bar, the package
		text(vg, f->handle, W / 2, mm2px(6.5f), "GENRA", mm2px(narrow ? 2.1f : 2.6f), txt);
		nvgBeginPath(vg);
		nvgRect(vg, W / 2 - mm2px(2.2f), mm2px(8.4f), mm2px(4.4f), mm2px(0.6f));
		nvgFillColor(vg, HIGHLIGHT);
		nvgFill(vg);
		text(vg, f->handle, W / 2, mm2px(11.0f), retro ? "CHOP" : "TECHNO", mm2px(narrow ? 1.45f : 1.8f), sub, 0.3f);
		NVGcolor c = colour(col());
		// RETRO: the dark plate at the bottom (as the jack block of the CHOP modules)
		if (retro) {
			nvgBeginPath(vg);
			nvgRoundedRect(vg, mm2px(1.f), mm2px(112.f), W - mm2px(2.f), mm2px(14.5f), mm2px(0.8f));
			nvgFillColor(vg, GRAPHITE);
			nvgFill(vg);
		}
		// the name, bottom to top, and the line in its colour beside it
		std::string n = module ? (module->hideName ? std::string() : upper(module->name)) : previewName;
		if (!n.empty()) {
			float size = mm2px(std::min(Wmm * 0.62f, 9.f));
			float maxLen = mm2px(80.f);
			nvgFontFaceId(vg, f->handle);
			nvgTextLetterSpacing(vg, 0.f);
			float len = 0.f;
			for (int k = 0; k < 40; k++) {
				nvgFontSize(vg, size);
				len = nvgTextBounds(vg, 0, 0, n.c_str(), nullptr, nullptr);
				if (len <= maxLen || size < mm2px(2.f))
					break;
				size *= 0.94f;
			}
			float cy = mm2px(60.f);
			float capH = size * 0.7f;                         // the letters' height (across the panel when turned)
			float gap = mm2px(0.8f), line = mm2px(0.7f);
			float x0 = W / 2 - (capH + gap + line) / 2;        // the name and its line, centred together
			nvgSave(vg);
			nvgTranslate(vg, x0 + capH / 2, cy);
			nvgRotate(vg, -M_PI / 2);
			text(vg, f->handle, 0, 0, n.c_str(), size, txt);
			nvgRestore(vg);
			nvgBeginPath(vg);
			nvgRect(vg, x0 + capH + gap, cy - len / 2, line, len);
			nvgFillColor(vg, c);
			nvgFill(vg);
		}
		// the block, dim while it waits for its track
		bool track = module && module->tracking.load(std::memory_order_relaxed);
		NVGcolor b = c;
		if (track)
			b = nvgLerpRGBA(retro ? GRAPHITE : CASE, c, 0.35f);
		nvgBeginPath(vg);
		nvgRoundedRect(vg, W / 2 - mm2px(BLOCK_HW), mm2px(BLOCK_Y - BLOCK_HH), mm2px(2 * BLOCK_HW), mm2px(2 * BLOCK_HH),
		               mm2px(0.3f));
		nvgFillColor(vg, b);
		nvgFill(vg);
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		// the lit block (in the light layer: it glows when the room is dark)
		if (layer == 1 && module && module->tracking.load(std::memory_order_relaxed)) {
			float a = module->flash;
			if (a <= 0.01f)
				return;
			NVGcontext* vg = args.vg;
			NVGcolor c = colour(col());
			float W = box.size.x;
			Vec m(W / 2, mm2px(BLOCK_Y));
			NVGpaint glow = nvgRadialGradient(vg, m.x, m.y, mm2px(1.f), mm2px(4.f), nvgTransRGBAf(c, 0.45f * a),
			                                  nvgTransRGBAf(c, 0.f));
			nvgBeginPath(vg);
			nvgRect(vg, m.x - mm2px(5.f), m.y - mm2px(5.f), mm2px(10.f), mm2px(10.f));
			nvgFillPaint(vg, glow);
			nvgFill(vg);
			nvgBeginPath(vg);
			nvgRoundedRect(vg, m.x - mm2px(BLOCK_HW), m.y - mm2px(BLOCK_HH), mm2px(2 * BLOCK_HW), mm2px(2 * BLOCK_HH),
			               mm2px(0.3f));
			nvgFillColor(vg, nvgTransRGBAf(c, a));
			nvgFill(vg);
		}
		Widget::drawLayer(args, layer);
	}
};

/** The block: click or wheel for the next colour (right-click: the module menu). */
struct Block : widget::OpaqueWidget {
	Blank* module = nullptr;
	void step(int d) {
		if (!module)
			return;
		int c = clamp((int) std::round(module->params[Blank::COLOR_PARAM].getValue()), 0, NUM_COLS - 1);
		module->params[Blank::COLOR_PARAM].setValue((float) (((c + d) % NUM_COLS + NUM_COLS) % NUM_COLS));
	}
	void onButton(const ButtonEvent& e) override {
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) {
			step(1);
			e.consume(this);
			return;
		}
		OpaqueWidget::onButton(e);
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		if (e.scrollDelta.y != 0.f) {
			step(e.scrollDelta.y < 0.f ? 1 : -1);
			e.consume(this);
			return;
		}
		OpaqueWidget::onHoverScroll(e);
	}
};

/** The name, typed in a field (in the menu, from a double-click or the right-click menu). */
struct NameField : ui::TextField {
	Blank* module = nullptr;
	NameField() {
		box.size.x = 160.f;
		placeholder = "Name";
	}
	void onChange(const ChangeEvent& e) override {
		if (text.size() > MAX_NAME) {
			text.resize(MAX_NAME);
			cursor = std::min(cursor, (int) text.size());
			selection = std::min(selection, (int) text.size());
		}
		if (module)
			module->name = text;
		ui::TextField::onChange(e);
	}
	void onSelectKey(const SelectKeyEvent& e) override {
		if (e.action == GLFW_PRESS && (e.key == GLFW_KEY_ENTER || e.key == GLFW_KEY_KP_ENTER)) {
			if (ui::MenuOverlay* o = getAncestorOfType<ui::MenuOverlay>())
				o->requestDelete();
			e.consume(this);
			return;
		}
		ui::TextField::onSelectKey(e);
	}
};

static NameField* addNameField(Menu* menu, Blank* module) {
	NameField* f = new NameField;
	f->module = module;
	f->text = module->name;
	f->selectAll();
	menu->addChild(f);
	return f;
}

/** A drag handle on the left or right edge: 2, 3 or 4 HP (as VCV's own Blank). */
struct Handle : widget::OpaqueWidget {
	Blank* module = nullptr;
	bool right = false;
	Vec dragPos;
	Rect original;
	void onDragStart(const DragStartEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;
		dragPos = APP->scene->rack->getMousePos();
		if (ModuleWidget* mw = getAncestorOfType<ModuleWidget>())
			original = mw->box;
	}
	void onDragMove(const DragMoveEvent& e) override {
		ModuleWidget* mw = getAncestorOfType<ModuleWidget>();
		if (!mw || !module)
			return;
		float dx = APP->scene->rack->getMousePos().x - dragPos.x;
		Rect box = original, old = mw->box;
		float w = right ? original.size.x + dx : original.size.x - dx;
		w = std::round(w / RACK_GRID_WIDTH) * RACK_GRID_WIDTH;
		w = clamp(w, MIN_HP * RACK_GRID_WIDTH, MAX_HP * RACK_GRID_WIDTH);
		box.size.x = w;
		if (!right)
			box.pos.x = original.pos.x + original.size.x - w;
		mw->box = box;
		if (!APP->scene->rack->requestModulePos(mw, box.pos))
			mw->box = old;
		module->hp = clamp((int) std::round(mw->box.size.x / RACK_GRID_WIDTH), MIN_HP, MAX_HP);
	}
};

struct BlankWidget : ModuleWidget {
	Face* face = nullptr;
	Block* block = nullptr;
	Handle* left = nullptr;
	Handle* rightH = nullptr;
	float searchTimer = 0.f;

	BlankWidget(Blank* m) {
		setModule(m);
		box.size = Vec(RACK_GRID_WIDTH * (m ? m->hp : 3), RACK_GRID_HEIGHT);
		face = new Face;
		face->module = m;
		face->previewName = "BLANK";
		face->previewCol = C_RED;
		addChild(face);
		block = new Block;
		block->module = m;
		addChild(block);
		left = new Handle;
		left->module = m;
		addChild(left);
		rightH = new Handle;
		rightH->module = m;
		rightH->right = true;
		addChild(rightH);
		layout();
	}
	void layout() {
		face->box.size = box.size;
		block->box.pos = Vec(0, mm2px(BLOCK_Y - 4.f));
		block->box.size = Vec(box.size.x, mm2px(8.f));
		float hw = 5.f;
		left->box = Rect(Vec(0, 0), Vec(hw, box.size.y));
		rightH->box = Rect(Vec(box.size.x - hw, 0), Vec(hw, box.size.y));
	}
	Blank* blank() { return dynamic_cast<Blank*>(module); }

	void step() override {
		Blank* m = blank();
		if (m) {
			float w = RACK_GRID_WIDTH * m->hp;
			if (box.size.x != w)
				box.size.x = w;
			// find the package's main module (twice a second; its own package first)
			searchTimer -= APP->window->getLastFrameDuration();
			if (searchTimer <= 0.f) {
				searchTimer = 0.5f;
				Module* want = nullptr;
				if (m->blink.load()) {
					Module* now = m->src.to.load();
					if (now && follow::isSource(now))
						want = now;
					for (int pass = 0; pass < 2 && !want; pass++) {
						bool chopFirst = palette::LOOK == palette::RETRO;
						bool wantChop = (pass == 0) == chopFirst;
						for (int64_t id : APP->engine->getModuleIds()) {
							Module* o = APP->engine->getModule(id);
							if (wantChop ? follow::isGenraChop(o) : follow::isGenraTechno(o)) {
								want = o;
								break;
							}
						}
					}
				}
				if (want != m->src.to.load())
					follow::point(m->src, m, want);
			}
		}
		layout();
		ModuleWidget::step();
	}

	void onDoubleClick(const DoubleClickEvent& e) override {
		Blank* m = blank();
		// the middle of the panel (between the head and the block): type the name
		Vec p = APP->scene->rack->getMousePos().minus(box.pos);
		if (m && p.y > mm2px(14.f) && p.y < mm2px(110.f)) {
			Menu* menu = createMenu();
			menu->addChild(createMenuLabel("Name (Enter: done)"));
			NameField* f = addNameField(menu, m);
			APP->event->setSelectedWidget(f);
			e.consume(this);
			return;
		}
		ModuleWidget::onDoubleClick(e);
	}

	void setWidth(int hp) {
		Blank* m = blank();
		if (!m)
			return;
		Rect old = box, nb = box;
		nb.size.x = RACK_GRID_WIDTH * hp;
		box = nb;
		if (!APP->scene->rack->requestModulePos(this, nb.pos))
			box = old;
		m->hp = clamp((int) std::round(box.size.x / RACK_GRID_WIDTH), MIN_HP, MAX_HP);
	}

	void appendContextMenu(Menu* menu) override {
		Blank* m = blank();
		if (!m)
			return;
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("Name"));
		addNameField(menu, m);
		menu->addChild(createBoolPtrMenuItem("Hide name", "", &m->hideName));
		menu->addChild(new MenuSeparator);
		menu->addChild(createIndexSubmenuItem(
		    "Colour", std::vector<std::string>(COL_NAMES, COL_NAMES + NUM_COLS),
		    [=]() { return clamp((int) std::round(m->params[Blank::COLOR_PARAM].getValue()), 0, NUM_COLS - 1); },
		    [=](size_t i) { m->params[Blank::COLOR_PARAM].setValue((float) i); }));
		int c = clamp((int) std::round(m->params[Blank::COLOR_PARAM].getValue()), 0, NUM_COLS - 1);
		std::string what = isTrack(c) ? std::string("blinks with the ") + trackName(c) + " of " + palette::MAIN_NAME
		                              : std::string("this colour stays lit");
		menu->addChild(createCheckMenuItem("Blink with its track", what, [=]() { return m->blink.load(); },
		                                   [=]() { m->blink = !m->blink.load(); }));
		menu->addChild(new MenuSeparator);
		BlankWidget* self = this;
		menu->addChild(createIndexSubmenuItem(
		    "Width", {"2 HP", "3 HP", "4 HP"}, [=]() { return (size_t) (m->hp - MIN_HP); },
		    [=](size_t i) { self->setWidth(MIN_HP + (int) i); }));
	}
};

} // namespace genra_blank

Model* modelBlank = createModel<genra_blank::Blank, genra_blank::BlankWidget>("GenraBlank");
