// SPDX-License-Identifier: GPL-3.0-only
// The dark mode of GENRA CHOP (and GENRA Extras), 14 Dec 2026 (Bastian: "bauen"). Every module of the package can be
// drawn in its own look (RETRO) or in GENRA TECHNO's dark look:
//   - right-click › Look: "Auto (Rack's setting)" · "Light" · "Dark"; Auto follows View › "Use dark panels if available";
//   - the choice is kept in the patch (the module's JSON, key "genraLook"); the module itself does not know about it;
//   - the panel, the knobs and every SVG of the module switch to res/dark/<same name> where such a file exists;
//   - what the code draws switches through palette::setLook / palette::toLook (core/Palette.hpp).
// Used through genraModel<TModule, TModuleWidget>("Slug") instead of createModel: in GENRA TECHNO it is createModel.
#pragma once
#include "Family.hpp"
#include <map>
#include <functional>

namespace look {

/** What a module remembers: 0 auto (Rack's setting), 1 light (the package's look), 2 dark. */
struct Holder {
	int lookMode = 0;
};

/** The pairs light ↔ dark of the plugin's SVGs (res/X.svg ↔ res/dark/X.svg), loaded once from Rack's SVG cache, so the
 *  pointers are the ones the widgets hold. */
template <int N>
struct Reg {
	static std::map<window::Svg*, std::shared_ptr<window::Svg>> other;
	static bool built;
};
template <int N> std::map<window::Svg*, std::shared_ptr<window::Svg>> Reg<N>::other;
template <int N> bool Reg<N>::built = false;

template <int N>
struct DarkSet {
	static std::map<window::Svg*, bool> dark;
};
template <int N> std::map<window::Svg*, bool> DarkSet<N>::dark;

/** The part of a path under res/dark ("/knob/medium.svg"), with forward slashes, or "" if it is not there. */
inline std::string relDark(std::string path) {
	for (char& c : path)
		if (c == '\\')
			c = '/';
	size_t i = path.rfind("/res/dark/");
	return i == std::string::npos ? "" : path.substr(i + 9);
}

inline void build() {
	if (Reg<0>::built)
		return;
	Reg<0>::built = true;
	std::string dark = asset::plugin(pluginInstance, "res/dark");
	if (!system::isDirectory(dark))
		return;
	for (const std::string& path : system::getEntries(dark, 4)) {
		if (system::getExtension(path) != ".svg")
			continue;
		std::string rel = relDark(path);
		if (rel.empty())
			continue;
		// the same strings the widgets load with (asset::plugin(pluginInstance, "res/…")): the same cache entries
		std::string lightPath = asset::plugin(pluginInstance, "res" + rel);
		std::string darkPath = asset::plugin(pluginInstance, "res/dark" + rel);
		if (!system::isFile(lightPath))
			continue;
		std::shared_ptr<window::Svg> l = window::Svg::load(lightPath), d = window::Svg::load(darkPath);
		if (!l || !d)
			continue;
		Reg<0>::other[l.get()] = d;
		Reg<0>::other[d.get()] = l;
		DarkSet<0>::dark[d.get()] = true;
	}
}

/** Every SVG under `w` into the look (dark or not); the framebuffers above a changed SVG redraw. */
inline void swapTree(widget::Widget* w, bool dark) {
	if (widget::SvgWidget* sw = dynamic_cast<widget::SvgWidget*>(w)) {
		if (sw->svg) {
			window::Svg* s = sw->svg.get();
			bool isD = DarkSet<0>::dark.count(s) > 0;
			auto it = Reg<0>::other.find(s);
			if (it != Reg<0>::other.end() && isD != dark) {
				sw->svg = it->second; // same size: no wrap, nothing moves
			}
		}
	}
	if (widget::FramebufferWidget* fb = dynamic_cast<widget::FramebufferWidget*>(w))
		fb->setDirty();
	for (widget::Widget* c : w->children)
		swapTree(c, dark);
}

/** The first child of a module widget: sets the look before the module draws (both layers), switches the SVGs when the
 *  look changes. */
struct Layer : widget::TransparentWidget {
	palette::Look cur = palette::HOME;
	bool done = false;
	palette::Look want() {
		app::ModuleWidget* mw = dynamic_cast<app::ModuleWidget*>(parent);
		int mode = 0;
		if (mw && mw->module)
			if (Holder* h = dynamic_cast<Holder*>(mw->module))
				mode = h->lookMode;
		if (mode == 1)
			return palette::HOME;
		if (mode == 2)
			return palette::TECHNO;
		return settings::preferDarkPanels ? palette::TECHNO : palette::HOME;
	}
	void step() override {
		if (parent)
			box = math::Rect(math::Vec(), parent->box.size);
		palette::Look w = want();
		if (!done || w != cur) {
			build();
			cur = w;
			done = true;
			palette::setLook(cur);
			if (parent)
				swapTree(parent, cur != palette::HOME);
		}
		widget::TransparentWidget::step();
	}
	void draw(const DrawArgs& args) override { palette::setLook(cur); }
	void drawLayer(const DrawArgs& args, int layer) override { palette::setLook(cur); }
};

/** A module that remembers its look in the patch. */
template <class TModule>
struct Looked : TModule, Holder {
	json_t* toJson() override {
		json_t* r = TModule::toJson();
		if (r && lookMode)
			json_object_set_new(r, "genraLook", json_integer(lookMode));
		return r;
	}
	void fromJson(json_t* r) override {
		TModule::fromJson(r);
		if (json_t* j = json_object_get(r, "genraLook"))
			lookMode = clamp((int) json_integer_value(j), 0, 2);
	}
};

/** The menu entry (right-click): Look ›. */
inline void appendMenu(ui::Menu* menu, engine::Module* m) {
	Holder* h = dynamic_cast<Holder*>(m);
	if (!h)
		return;
	menu->addChild(new ui::MenuSeparator);
	static const char* const NAMES[3] = {"Auto (Rack: View › Use dark panels)", "Light", "Dark (GENRA TECHNO look)"};
	menu->addChild(createSubmenuItem("Look", NAMES[h->lookMode], [=](ui::Menu* sub) {
		for (int i = 0; i < 3; i++)
			sub->addChild(createCheckMenuItem(NAMES[i], "", [=]() { return h->lookMode == i; }, [=]() { h->lookMode = i; }));
	}));
}

/** The module widget with the look layer and the menu. */
template <class TWidget>
struct LookedW : TWidget {
	template <class TM>
	LookedW(TM* m) : TWidget(m) {
		this->addChildBottom(new Layer);
	}
	void appendContextMenu(ui::Menu* menu) override {
		TWidget::appendContextMenu(menu);
		appendMenu(menu, this->module);
	}
};

} // namespace look

/** createModel for the GENRA packages: in GENRA CHOP (and GENRA Extras) with the look (light / dark); else createModel.
 *  Widgets are built in the package's own look (their stored colours are the RETRO ones; palette::toLook does the rest). */
template <class TModule, class TModuleWidget>
plugin::Model* genraModel(std::string slug) {
#if GENRA_LOOK == 1
	typedef look::Looked<TModule> M;
	typedef look::LookedW<TModuleWidget> W;
	struct TModel : plugin::Model {
		engine::Module* createModule() override {
			engine::Module* m = new M;
			m->model = this;
			return m;
		}
		app::ModuleWidget* createModuleWidget(engine::Module* m) override {
			M* tm = NULL;
			if (m) {
				assert(m->model == this);
				tm = dynamic_cast<M*>(m);
			}
			palette::Look was = palette::LOOK;
			palette::setLook(palette::HOME);
			app::ModuleWidget* mw = new W(tm);
			palette::setLook(was);
			assert(mw->module == m);
			mw->setModel(this);
			return mw;
		}
	};
	plugin::Model* o = new TModel;
	o->slug = slug;
	return o;
#else
	return createModel<TModule, TModuleWidget>(slug);
#endif
}
