// SPDX-License-Identifier: GPL-3.0-only
// MAP-X's Ableton Link: the only file that includes the Link SDK (see LinkGlue.hpp). Built with C++14 or later
// (the Makefiles give this file its own -std); the platform comes from LINK_PLATFORM_* (set in the Makefiles).
#include "LinkGlue.hpp"
#include <ableton/Link.hpp>
#include <chrono>

namespace mapxlink {

struct Session {
	ableton::Link link;
	explicit Session(double bpm) : link(bpm) {}
};

Session* create(double bpm) { return new Session(bpm); }

void destroy(Session* s) {
	if (!s)
		return;
	s->link.enable(false);
	delete s;
}

void enable(Session* s, bool on) {
	if (s)
		s->link.enable(on);
}

bool enabled(Session* s) { return s && s->link.isEnabled(); }

void startStopSync(Session* s, bool on) {
	if (s)
		s->link.enableStartStopSync(on);
}

int peers(Session* s) { return s ? (int) s->link.numPeers() : 0; }

Frame capture(Session* s, double quantum) {
	Frame f;
	if (!s)
		return f;
	auto now = s->link.clock().micros();
	auto st = s->link.captureAudioSessionState();
	f.tempo = st.tempo();
	f.beat = st.beatAtTime(now, quantum);
	f.phase = st.phaseAtTime(now, quantum);
	f.playing = st.isPlaying();
	return f;
}

void setTempo(Session* s, double bpm) {
	if (!s)
		return;
	auto now = s->link.clock().micros();
	auto st = s->link.captureAudioSessionState();
	st.setTempo(bpm, now);
	s->link.commitAudioSessionState(st);
}

void setPlaying(Session* s, bool playing, double quantum) {
	if (!s)
		return;
	auto now = s->link.clock().micros();
	auto st = s->link.captureAudioSessionState();
	if (playing)
		st.setIsPlayingAndRequestBeatAtTime(true, now, 0.0, quantum);
	else
		st.setIsPlaying(false, now);
	s->link.commitAudioSessionState(st);
}

}  // namespace mapxlink
