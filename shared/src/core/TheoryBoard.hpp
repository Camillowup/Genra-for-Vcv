// SPDX-License-Identifier: GPL-3.0-only
// The TheoryBoard (Irijule THY333 with the firmware TBOSS + GENRA mode, 23 Dec 2026) as a controller of MAP-X. MAP-X
// only finds its MIDI ports and hands the messages over; what the board does is the main module's plugin's (GENRA CHOP:
// chop/src/theory/TheoryBoard.cpp). A plugin without one (maker() empty) has no TheoryBoard.
#pragma once
#include <rack.hpp>
#include <functional>

namespace schlagdraw {
struct SchlagDraw;
}

namespace theoryboard {

struct Board {
	virtual ~Board() {}
	/** A message of the board (audio thread). */
	virtual void midi(const rack::midi::Message& msg) = 0;
	/** Each frame (UI thread): what was pressed is done, the lights and the display follow. send: a message to the board
	 *  (three bytes); draw: SCHLAG DRAW in the rack (nullptr: none). */
	virtual void frame(rack::engine::Module* main, schlagdraw::SchlagDraw* draw, const std::function<void(uint8_t, uint8_t, uint8_t)>& send) = 0;
	/** GENRA mode is on at the board (else: hold 5 + 12). */
	virtual bool ready() = 0;
	/** The page shown, for MAP-X's display. */
	virtual std::string page() = 0;
	virtual void resend() = 0;
	virtual json_t* toJson() = 0;
	virtual void fromJson(json_t* r) = 0;
};
inline std::function<Board*()>& maker() {
	static std::function<Board*()> f;
	return f;
}

} // namespace theoryboard
