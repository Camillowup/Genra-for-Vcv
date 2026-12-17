// SPDX-License-Identifier: GPL-3.0-only
// GENRA Extras (slug GenraExtras, 14 Dec 2026): KRATZ, SCHLEIFE and DRUM-X, out of GENRA CHOP and GENRA TECHNO so that
// the packages stay small. Same code as before (KRATZ and SCHLEIFE from GENRA CHOP, DRUM-X from shared/src/jiant), in
// GENRA CHOP's look with its dark mode; they follow GENRA CHOP or GENRA TECHNO without cables.
#pragma once
#include <rack.hpp>

using namespace rack;

extern Plugin* pluginInstance;
extern Model* modelKratz;
extern Model* modelSchleife;
extern Model* modelKugel; // 2.1.0 (17 Dec 2026): from GENRA TECHNO, which is discontinued
