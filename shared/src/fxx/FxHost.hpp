// SPDX-License-Identifier: GPL-3.0-only
// FX (Umbau 2026): what the shared FX (Fx.cpp, base: GENRA CHOP FX) takes from its package: the names of its sources
// and the main module it takes from without cables (sound at IN, clock and reset). Each package: FxHost.cpp.
//   GENRA CHOP:   IN, KICK, SNR, CH, OH, BASS, MEL, PADS; sound from CHOP L/R (+ BREAK), clock and reset
//   GENRA TECHNO: IN, KICK, SNR, CH, OH, BASS, LEAD, ATMO; clock and reset (GENRA TECHNO makes no sound itself)
#pragma once
#include "../core/Family.hpp"
#include <cstdint>

namespace fxh {

extern const char* const SRC_NAMES[8];
extern const char* const PANEL; // res/…svg
/** The ways the sound at IN can come without a cable (0: off, cables only). */
int audioKinds();
const char* audioKindName(int i);
/** Bumped when a main module goes (the audio thread checks its copy then). */
uint32_t epoch();
bool alive(Module* h);
/** UI thread: the main module chosen (linkedId), else the first one; nullptr if none. */
Module* find(int64_t linkedId);
/** Audio thread: the sound of the main module (kind >= 1), in volts. */
void audio(Module* h, int kind, float& L, float& R);
float clockOut(Module* h);
float resetOut(Module* h);
/** The menu of the main modules in the patch. */
void appendHostItems(ui::Menu* sub, int64_t* linkedId);

} // namespace fxh
