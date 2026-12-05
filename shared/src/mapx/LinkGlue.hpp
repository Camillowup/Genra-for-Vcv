// SPDX-License-Identifier: GPL-3.0-only
// MAP-X's Ableton Link (5 Dec 2026): a thin wall around Ableton's Link SDK (GPL-2.0-or-later, fetched at build time by
// tools/fetch_link.sh into shared/dep/link), so that MapX.cpp (C++11) never sees its headers (C++14 and asio).
// LinkGlue.cpp is the only file that includes them.
#pragma once
#include <cstdint>

namespace mapxlink {

struct Session; // the Link instance (opaque)

/** UI thread: a new Link instance at this tempo (not yet enabled). Starts Link's own threads. */
Session* create(double bpm);
/** UI thread: leaves the session and stops Link's threads. */
void destroy(Session* s);
/** UI thread: join / leave the Link session of the network. */
void enable(Session* s, bool on);
bool enabled(Session* s);
/** UI thread: share start and stop with the others (Live's "Start Stop Sync"). */
void startStopSync(Session* s, bool on);
/** Any thread: how many others are in the session. */
int peers(Session* s);

/** What the audio thread reads and writes in one go. */
struct Frame {
	double tempo = 120.0;  // BPM of the session
	double beat = 0.0;     // the beat now (on the session's time line)
	double phase = 0.0;    // 0 .. quantum: where in the bar (quantum) now is
	bool playing = false;  // the session's transport (start / stop sync)
};

/** Audio thread: the session now. quantum: beats per bar (1, 2, 4, 8). */
Frame capture(Session* s, double quantum);
/** Audio thread: a new tempo for everyone. */
void setTempo(Session* s, double bpm);
/** Audio thread: start (beat 0 of the bar now) or stop for everyone (with start / stop sync on). */
void setPlaying(Session* s, bool playing, double quantum);

}  // namespace mapxlink
