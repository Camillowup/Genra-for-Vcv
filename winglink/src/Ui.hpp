// SPDX-License-Identifier: GPL-3.0-only
// The look of the GENRA plugin (colours, fonts, text, lit buttons, a text field in a display), for WING-LINK.
#pragma once
#include "plugin.hpp"
#include <blendish.h>

namespace wlui {

static const NVGcolor WHITE = nvgRGB(0xf2, 0xf3, 0xf7), TXT = nvgRGB(0xd9, 0xdb, 0xe2), DIM = nvgRGB(0x8a, 0x8d, 0x99),
                      FAINT = nvgRGB(0x5d, 0x60, 0x6b), OFF = nvgRGB(0x2a, 0x2b, 0x33), DARK = nvgRGB(0x07, 0x08, 0x0a),
                      ACCENT = nvgRGB(0xff, 0x6b, 0x5b), OK = nvgRGB(0xb8, 0xf2, 0x3a), WARN = nvgRGB(0xff, 0xd8, 0x4a),
                      BAD = nvgRGB(0xff, 0x4f, 0x4f);

inline Vec mm(const float* p) { return mm2px(Vec(p[0], p[1])); }

inline std::shared_ptr<window::Font> boldFont() {
	return APP->window->loadFont(asset::system("res/fonts/Nunito-Bold.ttf"));
}
inline std::shared_ptr<window::Font> monoFont() {
	return APP->window->loadFont(asset::system("res/fonts/ShareTechMono-Regular.ttf"));
}

/** Text at a baseline; align NVG_ALIGN_LEFT / CENTER / RIGHT. Returns the advance (px). */
inline float text(NVGcontext* vg, const std::shared_ptr<window::Font>& f, float x, float y, const std::string& s,
                  float size, NVGcolor c, int align = NVG_ALIGN_LEFT, float spacing = 0.4f) {
	if (!f || f->handle < 0 || s.empty())
		return 0.f;
	nvgFontFaceId(vg, f->handle);
	nvgFontSize(vg, size);
	nvgTextLetterSpacing(vg, spacing);
	nvgTextAlign(vg, align | NVG_ALIGN_BASELINE);
	nvgFillColor(vg, c);
	return nvgText(vg, x, y, s.c_str(), nullptr) - x;
}

/** The light of a lit button, in a fixed colour. */
template <int R, int G, int B>
struct ColorLight : GrayModuleLightWidget {
	ColorLight() { addBaseColor(nvgRGB(R, G, B)); }
};

/** A text field drawn into a dark display: no box, the display's font, a colour of its own. */
struct DisplayTextField : app::LedDisplayTextField {
	float fontSize = 8.f;
	int align = BND_CENTER;
	DisplayTextField() {
		bgColor = nvgRGBA(0, 0, 0, 0);
		color = WHITE;
		textOffset = Vec(0, -3.5f);  // blendish puts the baseline 14 px below y and 4 px in
		multiline = false;
	}
	void drawLayer(const DrawArgs& args, int layer) override {
		nvgScissor(args.vg, RECT_ARGS(args.clipBox));
		if (layer == 1) {
			std::shared_ptr<window::Font> font = APP->window->loadFont(fontPath);
			if (font && font->handle >= 0) {
				bndSetFont(font->handle);
				NVGcolor hl = color;
				hl.a = 0.5f;
				int begin = std::min(cursor, selection);
				int end = (this == APP->event->selectedWidget) ? std::max(cursor, selection) : -1;
				if (text.empty() && this != APP->event->selectedWidget)
					bndIconLabelCaret(args.vg, textOffset.x, textOffset.y, box.size.x - 2 * textOffset.x, box.size.y,
					                  -1, FAINT, fontSize, placeholder.c_str(), hl, -1, -1);
				else
					bndIconLabelCaret(args.vg, textOffset.x, textOffset.y, box.size.x - 2 * textOffset.x, box.size.y,
					                  -1, color, fontSize, text.c_str(), hl, begin, end);
				bndSetFont(APP->window->uiFont->handle);
			}
		}
		Widget::drawLayer(args, layer);
		nvgResetScissor(args.vg);
	}
	int getTextPosition(math::Vec mousePos) override {
		std::shared_ptr<window::Font> font = APP->window->loadFont(fontPath);
		if (!font || font->handle < 0)
			return 0;
		bndSetFont(font->handle);
		int pos = bndIconLabelTextPosition(APP->window->vg, textOffset.x, textOffset.y, box.size.x - 2 * textOffset.x,
		                                   box.size.y, -1, fontSize, text.c_str(), mousePos.x, mousePos.y);
		bndSetFont(APP->window->uiFont->handle);
		return pos;
	}
};


// ---------------------------------------------------------------- MIDI-MAP for drawn controls (Umbau 2026)
/** A momentary button over a drawn control: a param of its own, so Rack's MIDI-MAP can learn it (click it while
 *  MIDI-MAP learns). act() runs on the UI thread when the param goes high: a click or a mapped MIDI button. */
struct MapButton : app::ParamWidget {
	std::function<void()> act;
	widget::Widget* under = nullptr; // right-click: the drawn control's own menu
	bool was = false;
	void draw(const DrawArgs& args) override {}
	void step() override {
		engine::ParamQuantity* q = getParamQuantity();
		bool on = q && q->getValue() > 0.5f;
		if (on && !was && act)
			act();
		was = on;
		ParamWidget::step();
	}
	void onButton(const ButtonEvent& e) override {
		engine::ParamQuantity* q = getParamQuantity();
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && q) {
			if (e.action == GLFW_PRESS) {
				APP->scene->rack->setTouchedParam(this);
				q->setValue(1.f);
			}
			else if (e.action == GLFW_RELEASE)
				q->setValue(0.f);
			e.consume(this);
			return;
		}
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT && under) {
			under->onButton(e);
			return;
		}
		ParamWidget::onButton(e);
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && getParamQuantity())
			getParamQuantity()->setValue(0.f);
		ParamWidget::onDragEnd(e);
	}
};
/** A field (a list behind a menu) over a drawn control: a param 0..1 goes through the list; a mapped knob picks the
 *  entry when it rests for 0.3 s. A click opens the control's own menu (and lets MIDI-MAP learn the field). Values the
 *  code sets (a patch loading: *code bumped) do nothing. */
struct MapList : app::ParamWidget {
	std::function<int()> count;
	std::function<void(int)> apply;
	widget::Widget* under = nullptr; // the drawn control (its menu)
	const uint32_t* code = nullptr;
	uint32_t seenCode = 0;
	float last = -1.f, rest = 0.f;
	bool pend = false, seen = false;
	void draw(const DrawArgs& args) override {}
	void step() override {
		engine::ParamQuantity* q = getParamQuantity();
		if (q) {
			float v = q->getValue();
			uint32_t c = code ? *code : 0;
			if (!seen || c != seenCode) {
				seen = true, seenCode = c, last = v, pend = false;
			}
			else if (v != last) {
				last = v, pend = true, rest = 0.f;
			}
			if (pend && (rest += APP->window->getLastFrameDuration()) > 0.3f) {
				pend = false;
				int n = count ? count() : 0;
				if (n > 0 && apply)
					apply(clamp((int) std::round(v * (n - 1)), 0, n - 1));
			}
		}
		ParamWidget::step();
	}
	void onButton(const ButtonEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT && e.action == GLFW_PRESS) {
			if (getParamQuantity())
				APP->scene->rack->setTouchedParam(this);
			if (under)
				under->onButton(e);
			e.consume(this);
			return;
		}
		ParamWidget::onButton(e);
	}
};
}  // namespace wlui
