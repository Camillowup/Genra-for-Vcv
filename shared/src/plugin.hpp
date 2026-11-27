#pragma once
#include "core/Family.hpp"

// the knobs, pluginInstance and the shared modules: core/Family.hpp (Umbau 2026); here only what is GENRA's own
extern Model* modelGenra;
extern Model* modelGenraGrid;
extern Model* modelDrumX;
extern Model* modelGenraMono;
extern Model* modelSchmelz;
extern Model* modelFunke;
extern Model* modelMix;
extern Model* modelStotter;
extern Model* modelAblauf;
extern Model* modelGrund;
extern Model* modelGrundFx;
extern Model* modelGenraFx;
extern Model* modelSchlag;
extern Model* modelGenraBox;
extern Model* modelAblaufMini;
/** GENRA or a module built on it (GENRA BOX): GRID, ABLAUF and Follow work with both. */
inline bool isGenraModel(Model* m) { return m && (m == modelGenra || m == modelGenraBox); }
