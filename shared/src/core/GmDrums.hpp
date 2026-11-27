// SPDX-License-Identifier: GPL-3.0-only
// General MIDI drum notes on the eight drum voices of the family (KICK SNARE CLAP RIM CHAT OHAT TOM PERC), for every
// module that takes drum notes (SCHLAG, GRID). Umbau 2026: out of GENRA's engine (genra/Midi.cpp), so the shared
// modules need nothing of GENRA.
#pragma once

namespace gmdrums {

enum Voice { KICK, SNARE, CLAP, RIM, CHAT, OHAT, TOM, PERC, NUM_VOICES };

/** The voice a note plays: GM drum notes (35..81) by their sound, other notes from C of each octave (C kick, C# snare
 * ... G perc). */
inline int voiceOf(int note) {
	if (note >= 35 && note <= 81) {
		switch (note) {
			case 35: case 36: return KICK;
			case 38: case 40: return SNARE;
			case 39: return CLAP;
			case 37: return RIM;
			case 42: case 44: return CHAT;
			case 46: return OHAT;
			case 41: case 43: case 45: case 47: case 48: case 50: return TOM;
			default: return PERC;
		}
	}
	int pc = ((note % 12) + 12) % 12;
	return pc < NUM_VOICES ? pc : PERC;
}

} // namespace gmdrums
