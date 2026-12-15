# Changelog

## 2.13.0 (15 Dec 2026, test build, no release)

- **BEBEN** (bass synth, three layers, four FX slots) is now part of GENRA TECHNO (it was a test plugin of its own,
  GENRA Beben VCV). 2.0.1: no clicks on a restrike, DRIVE › FUZZ with a rounded, antialiased edge.
- **DRUM-X moved to the new plugin GENRA Extras** (same module, same slug).
- **MAP-X** (shared with GENRA CHOP, as in GENRA CHOP 2.32.0): SCHLEIFE's keys are gone (MPD218 bank B free, the
  Launchpad's Custom 2: PLAY and STOP stay). MAP-X is the shared code as in GENRA CHOP 2.32.0: its changes since
  GENRA TECHNO 2.12.0 come along.

## 2.12.0 (10 Dec 2026, test build, no release)

- **MAP-X TECHNO:** shared with GENRA CHOP: the Launchpad's Custom 3 (GENRA CHOP BREAK) only sends on / off now.

## 2.11.0 (9 Dec 2026, test build, no release)

- **MAP-X TECHNO, Launchpad X:** Custom 1 (tracks) is on **channel 6** now (channel 1 belongs to GENRA CHOP BREAK's
  grid on Custom 3, Novation's lighting page). Set up the Launchpad's Custom 1 on channel 6 (Components).

## 2.10.0 (8 Dec 2026, test build, no release)

- **New module SPLITTER (fractal drums).** Eight voices in GENRA's order without samples: every sound is computed from
  a Julia set, whose picture is on the panel. A click on the big fractal grows a new set (the voices with LOCK stay), a
  click on a voice's small fractal a new sound for that voice (right-click: lock, save this sound as WAV); UNDO goes
  back. ROLE / FREE (key in MIX): every voice keeps its role, or anything goes. Four knobs per voice with a function each
  (dropdown or mouse wheel: LEVEL, TUNE, DECAY, SNAP, NOISE, MORPH, CUTOFF, DRIVE, BITS, CRUSH, PAN, SPREAD, CHANCE), CV 1–4
  per knob row, LEVEL, ACCENT, SWING. Presets in the header (factory sets by style, user presets), **SAVE WAV** writes
  the set as eight WAV files into a folder of its own (the folder once by the Windows window, right-click: another).
  Plays GENRA TECHNO's drums without cables (Follow), TRIG jacks, V/OCT + GATE; single outs, POLY out, stereo out.

## 2.9.0 (8 Dec 2026, test build, no release)

- **Page SONG, for MIDI-MAP (APC mini mk2):** **UNDO PART** takes back the pad the last part key made (up to 6 steps;
  the part's pad before it plays on), **CLEAR SONG** empties the whole page – all 64 pads and the song list – to start
  anew (GENRA TECHNO plays on; UNDO brings it back). No keys on the panel; on the APC beside OUTRO.

## 2.8.1 (6 Dec 2026, test build, no release)

- **MAP-X, APC mini mk2:** TAPE STOP in MAKE SONG's place (all eight FX DJ pads in the square).

## 2.8.0 (6 Dec 2026, test build, no release)

- **FX: the effect on every channel's own out.** A source set to bus 1 or 2 now comes out of its own jack with that
  bus's effect (the kick with the effect at KICK): every source gets the bus's effect of its own, with the bus's
  settings. RETURN and MIX stay as they were. Costs only while an effect runs (about 0.3 % of a core each).
- **FX: BASS in stereo**, in and out (BASS L / BASS R; the jacks right of it move one place). Only BASS L plugged: mono
  as before.

## 2.7.0 (6 Dec 2026, test build, no release)

- **Part keys (page SONG, MAP-X):** the first press plays the pattern as that part with the **same notes** (a pad of the
  part, shaped only, or the one there is); pressed while the part plays, a new variant (bass, stab, atmo as the part asks),
  **locked tracks stay**.
- **MAKE SONG** builds the missing parts without new notes: the song is the pattern you have, shaped part by part.
- **MAP-X, APC mini mk2:** the square top right – the six part keys, seven FX DJ pads (ECHO OUT, STUTTER 1/4, 1/8, 1/16,
  BACKSPIN, LOW CUT, HIGH CUT; held) and MAKE SONG.
- **MAP-X SYNC** reconnects every MIDI input of the package at once (MAP-X, SCHLAG, GRID): Rack keeps a device open
  while one module still listens, so SCHLAG holding the MPK mini kept SYNC from really reconnecting.

## 2.6.1 (5 Dec 2026, test build, no release)

- **MAP-X:** the Launchpad's lights go to the right output again (Rack adds a number to each MIDI name on Windows; MAP-X
  found no match and took the DAW port). LIGHT has a menu: the output in use, or choose one yourself; NO OUT when there
  is none. MPK mini: knobs CC 21-28 work too (newer MPK mini 3). The display says NO SCHLAG DRAW when a Custom 4 pad
  comes but no SCHLAG DRAW of the same package is in the rack.

## 2.6.0 (5 Dec 2026, test build, no release)

- **MAP-X rebuilt (16 HP):** four places at once, each with DEVICE, MAP (AUTO, FREE or ready-made) and LIGHT;
  ready-made maps for Akai MIDImix, Novation Launchpad X (Custom 4: a step sequencer for SCHLAG DRAW), Akai MPK mini MK3
  (knobs = SCHLAG RANDOM) and Akai APC mini mk2 (Custom 1 with colours; faders and buttons free for LEARN). The MPD218
  map is gone (learn it on a FREE place). MAPS SAVE / LOAD, SYNC, right-click › Show map (picture per controller, SAVE
  PICTURE as SVG).
- **MAP-X LINK:** Ableton Link (tempo both ways, start/stop, quantum, peers and beat on a little screen). Ableton Link
  3.1.5 is fetched at build time (`tools/fetch_link.sh`), GPL-2.0-or-later, licences in `licenses/`.
- **SCHLAG DRAW:** steps can be set from MAP-X (Launchpad Custom 4).

## 2.5.0 (2 Dec 2026, test build, no release)

- **New module SCHLAG DRAW**, the expander right of SCHLAG: draw hits of your own on SCHLAG's 8 tracks that play with
  GENRA TECHNO's pattern (ADD / ONLY per row), switch GENRA TECHNO's hits off or give them values of their own, GRAB
  them into the drawing; per hit VEL, CHANCE, TUNE, DECAY, REPEAT; swing as GENRA TECHNO. Also in GENRA CHOP.
- **New ATMO types:** SWELL (a chord every two bars; the MOD output swells with it, patch it to a VCA or filter), GATE
  (the chord cut in 16ths), DUB ECHO (a chord on the offbeat, its echoes thinning out), SHIMMER (high chord tones one
  after another), BELLS (a few high notes ringing long).

## 2.4.1 (2 Dec 2026, test build, no release)

- **MIDI export follows BARS:** at 1 bar only that bar is written, at 2 bars bar 1 and bar 4 (as it plays); a track in
  its own LEN as before. Pattern, LIVE song, GRID and ABLAUF exports alike.

## 2.4.0 (2 Dec 2026, test build, no release)

- **BARS** (a field next to STYLE): the pattern's length, 1, 2 or 4 bars. 1 bar loops bar 1; 2 bars play bar 1 and the
  4th bar (it ends the phrase: the fill, MOTIV's close). A track's own LEN wins (polymeter). Nothing is cut – back to
  4 and the four bars are there. Also by mouse wheel and MIDI-MAP; the lanes in the display follow it. Old patches: 4.

## 2.3.2 (1 Dec 2026, test build, no release)

- **MOTIV: DENS over the whole range.** DENS at 0 is no melody at all; turned up it brings single notes (some bars
  rest: question and answer), about 5 notes a bar in the middle, 10 and more at the top. The rhythms are picked close to
  that (no more dense runs at a low DENS) and thinned to it, offbeats first.

## 2.3.1 (1 Dec 2026, test build, no release)

- **MOTIV:** notes beyond the motif's range move by octaves into it instead of being clamped to its edge (a clamped
  note could leave the scale; as GENRA CHOP 2.11.0).
- **BLANK TECHNO:** **light blue** blinks with STAB (STAB's colour in GRID and the other modules), orange stays lit.

## 2.3.0 (1 Dec 2026, test build, no release)

- **MOTIV (2.2.x, branch motiv) and the Launchpad lights (2.1.2–2.1.4) together** in one build (branch umbau).
- **New module BLANK TECHNO:** a blank panel in GENRA TECHNO's look. Drag its left or right edge: 2, 3 or 4 HP.
  Double-click the middle (or right-click › Name) and type its name; it runs down the panel and shrinks when long.
  Click or turn the mouse wheel on the block at the bottom for the next colour (10: red, drums, bass, melody, pads,
  orange, light blue, yellow, grey, white; also in the right-click menu). A track colour blinks the block with that
  track of GENRA TECHNO (orange: STAB); the other colours stay lit. Right-click: Hide name, Blink with its track, Width.
  Width, name, colour and blink are saved with the patch.

## 2.2.1 (28 Nov 2026, test build on the branch motiv, no release)

- MOTIV stays **one motif through the whole song**: the variations of the page SONG (MAKE SONG, the VARIATION keys) no
  longer make a new lead for BUILD, DROP and BREAK; the parts shape the same motif as it plays. A song made with 2.2.0
  keeps its pads: MAKE SONG again for the new behaviour. EVOLVE still changes a few notes, as on every track.
- Display on MAIN: the track lanes smaller (top right), < PART / PART > back in the middle, and the **song along the
  bottom** again (the sections in their colours, where the song is); a click on a part jumps there (LIVE song and SONG
  mode alike), the line above says where a click goes.

## 2.2.0 (28 Nov 2026, test build on the branch motiv, no release)

- **MOTIV** in place of the LEAD: the fourth track makes motifs from rules learned from a MIDI collection of 383 songs
  in eight groups (HOUSE, RAVE & TRANCE, MELODIC & SYNTH, DARK & SYNTHPOP, HIP-HOP & BIG BEAT, REGGAE, LATIN, AMBIENT;
  statistics only, no song is copied). Four bars: MOTIF, ANSWER, SEQUENCE, CLOSE (on the root). The field **MOTIF**
  picks the group (AUTO: the style's) and shows the motif's number; **VARY** (how far answer and sequence leave the
  motif), **DENS**, **RANGE** and **OCT** turn the same motif; NEW makes a new one, LOCK keeps it. The song shapes it:
  sparse in the intro, rising in the build, high in the drop, only fragments and long notes in the break, shorter in
  the outro, the outro ends on the root. Right-click › MOTIV density per part (0 %: that part without the motif).
  The LEAD outputs, GRID, the page SONG and the MIDI export carry MOTIV. LOOP and LEN of the LEAD are off the panel.
- **Track lanes in the display** (as in the old GENRA): the 16 steps of the bar that plays for each track, the step
  that plays framed; beside them the part that plays (large), bar, key, tempo and swing. The timeline left the display
  (it is on the page SONG).
- **Page SONG larger**: a taller timeline with the bars of every part, the song list in larger type (three rows, where
  the song is in the top line), larger pads and texts, and the track lanes under SONG MODE.
- **Timeline click jumps**: while the song plays, a click on a part in the timeline jumps there at the next bar (the
  part frames yellow until then); stopped, a click picks the row as before. NEXT still steps on.

## 2.1.4 (30 Nov 2026, test build, no release)

- **The Launchpad X lights up:** MAP-X sends GENRA TECHNO's states to the pads: PLAY green while running,
  PATTERN/LIVE blue in LIVE, MUTE red, LOCK and LOCK ALL yellow. Right-click on MAP-X: on / off.

## 2.1.3 (30 Nov 2026, test build, no release)

- Shared code: the Follow menu of the instruments says **Follow GENRA CHOP / TECHNO** in every package; list fields
  shrink their text when it would not fit.

## 2.1.2 (29 Nov 2026, test build, no release)

- MAP-X: the Launchpad X has a ready-made map for GENRA CHOP too (the same pads); MAP-X switches by itself to the main
  module in the rack. More mappings at once (160 targets).

## 2.1.1 (27 Nov 2026, test build, no release)

- Page SONG: PATTERNS and VARIATION swapped. The pattern pads are large now (lower row, number and name), VARIATION
  sits narrow beside the song list; the small hints larger or shorter.
- MAP-X is called **MAP-X TECHNO** and works with GENRA TECHNO and GENRA CHOP (its own package first, each with its
  ready-made map).

## 2.1.0 (27 Nov 2026, test build, no release) – Umbau 2026, step 4

- GENRA TECHNO has a page **SONG** (tabs MAIN | SONG): ABLAUF is part of the main module now (pads, song rows, the
  jacks NEXT, PAD CV, ROW CV, END, ROW, PART, BUILD, DROP, PHRASE). The module ABLAUF is gone.
- **GRID** is the grid of GENRA CHOP GRID now (one code for both packages), in GENRA TECHNO's look, on the tracks DRUMS,
  BASS, STAB, LEAD, ATMO: selection, copy / paste, nudge, VEL / CHANCE / RATCHET lanes, ALL / SCALE / USED rows,
  ONE / GHOST / ALL 5, SNAP (scale, chord), MIDI export and import, SOLO, NEW TRACK, the lock, ACCENT, SLIDE, RATCHET
  and **SAVE TO PAD** (onto the page SONG). FOLLOW CHORDS: locked tracks go with a new scale too. An edited track is
  locked (NEW leaves it, GEN makes it new). Old patches: the GRID's own settings start fresh.
- New module **GENRA TECHNO FX**: GENRA CHOP FX in GENRA TECHNO's look (39 effects on two buses, HALL, ECHO, DJ pads,
  SCHLAG sends without cables), sources IN, KICK, SNR, CH, OH, BASS, LEAD, ATMO; clock and reset from GENRA TECHNO.
- KUGEL: BALL X / BALL Y as parameters (MIDI-MAP, MAP-X). SCHLAG, DRUM-X, GENRA MONO, FUNKE, SCHMELZ and MAP-X are part
  of the package (GENRA TECHNO's look). MAP-X: the Launchpad's ABLAUF keys go to the page SONG.

## 2.0.10 (25 Nov 2026, test build, no release)

- GENRA TECHNO: a hidden button for controllers, **PATTERN / LIVE SONG** (parameter after the fields): each press
  switches between PATTERN and LIVE SONG, as the two buttons on the panel do. It is read in the audio thread, so a
  short press from a mapper (GENRA MAP-X, MIDI-MAP) is never lost. GENRA MAP-X 2.2.0 puts it on a pad of the MPD218.

## 2.0.9 (19 Nov 2026, test build, no release)

- New module **GENRA TECHNO KUGEL** (24 HP): an XY pad with a ball that follows physics (after the modwave's Kaoss
  Physics). GRAVITY, TILT (endless, 360°), FRICTION, MASS, BOUNCE; WALL BOUNCE / WRAP / STICK / SLIDE / ROUND; RANGE
  −10…0 V, ±5 V, 0…10 V; KICK, HOLD, GATE / VEL, PUSH X / Y; outputs X, Y, SPEED, HIT. REC records the ball's way on the
  next bar for 1, 2, 4 or 8 bars, LOOP plays it back in sync. Time from CLK (resolution by right-click), from the GENRA it
  follows (Follow GENRA through the link hub) or its own 120 BPM. 20 presets; MIDI-MAP on everything.

## 2.0.8 (19 Nov 2026, test build, no release)

- MAIN is now **PATTERN**: the pattern in a loop (8 bars again and again; MUTATE and EVOLVE change it). BUILD, DROP and
  BREAK play their part for 8 bars over it, then the loop goes on (they no longer leave it for the song).
- ABLAUF in PATT: a pad loops as its own part (BREAK 2 as a break), with PLAY in ABLAUF and PLAY on GENRA TECHNO alike;
  another pad from the next bar. PLAY no longer jumps to SONG while PATT is chosen; in SONG it plays the rows.
- MIDI-MAP turns the fields too: STYLE, KEY, SCALE, FEEL, BUILD and the five TYPEs, ABLAUF's SONG FORM, MOD's TARGET and
  BARS (the field shows the entry at once and takes it when the knob rests for 0.3 s).

## 2.0.7 (19 Nov 2026, test build, no release)

- MIDI-MAP can press every button of the four modules (not the pads): PLAY, STOP, MAIN, LIVE SONG, NEW and LOCK per
  track, NEW ALL, LOCK ALL, MUTE, BUILD, DROP, BREAK, FILL, MUTATE, PREV, NEXT, UNDO; in ABLAUF PLAY, STOP, LOOP, PATT,
  SONG, TAKE LIVE, MAKE SONG, DJ, BANK, VARIATION, INSERT, DELETE, COPY, CLEAR, UNDO; in GRID REC, the tracks, SOLO, VIEW,
  ACCENT, SLIDE, SNAP, FOLLOW, UNDO, REDO, CLEAR, COPY, PASTE, NEW; in MOD GROW, CHORD, FREEZE, UNI/BI. A value over half
  presses the button once, as a click does.
- MOD: the PRESET field can be learnt by MIDI-MAP; a knob goes through the presets (it chooses when the knob rests).

## 2.0.6 (18 Nov 2026, test build, no release)

- Two new families with 12 styles: BASS (DUBSTEP, RIDDIM, DRUM & BASS, LIQUID DNB, NEUROFUNK, JUNGLE, HALFTIME) and
  GARAGE (UK GARAGE, 2-STEP, SPEED GARAGE, BASSLINE, FUTURE GARAGE). Bass music gets to its first drop early.
- New field **FEEL** under the display: AUTO (the style's), FULL or HALF (the backbeat on 3). A new feel makes new drums.
- New drum types HALF-TIME, DNB TWO-STEP, AMEN CHOPS, UK 2-STEP and bass types WOBBLE, REESE, BASSLINE.
- The FAM field is gone: STYLE shows family and style, its list has the families as submenus (with the tempo).
- SWING up to 66 %.

## 2.0.5 (18 Nov 2026, test build, no release)

- MOD: the table is turned. Columns are the song's sections (from ABLAUF or the LIVE song), rows the lanes A–D. A cell
  takes its part's movement unless set for that one section (marked). New movements IN, IN SEC and IN × SEC; jacks IN A–D
  beside the rows and ten section jacks (INTRO, GROOVE 1/2, BUILD 1/2, DROP 1/2, BREAK 1/2, OUTRO), named bright when
  the song has the section, grey and struck out when not. Click: the list; wheel: next; wheel on the head: more sections.
  The display draws what comes in from outside. Outputs on the right, PART is now PART OUT.
- ABLAUF: a timeline of the song over the whole width; the selected row is framed, a click picks a row. ROW CV 0–10 V
  spans all the rows (shown by the frame). RST while stopped goes back to the first row.
- GENRA TECHNO: MAIN and LIVE SONG under STOP and PLAY. KEY and SCALE show the pattern that plays.
- RUN can be a gate (right-click), on GENRA TECHNO and ABLAUF.
- A pattern sent while one pad plays does not land on the next one. In PATT mode edits go onto the pad loaded last.
- A link to a GENRA TECHNO that is gone falls back to the first one; the LINK light is orange then.
- Patterns from older (smaller) saves load instead of being dropped.

## 2.0.4 (18 Nov 2026, test build, no release)

- ABLAUF: a **TRANSPORT** section beside the jacks RUN, RST and NEXT: PATT / SONG, PLAY, STOP, LOOP. The SONG section
  keeps the rows: ROW, PAD, BARS, PART over the whole width, INSERT, DELETE, UNDO. LOOP is greyed out in PATT mode.
- Colours of the keys in all four modules: PLAY is dark and green while it plays; NEW, NEW ALL, NEW TRACK, MAKE SONG
  and TAKE LIVE are orange; the chosen mode (MAIN / LIVE SONG, PATT / SONG) is blue; DROP looks like BUILD and BREAK.
- One UNDO for GENRA TECHNO and GRID (REDO in GRID); it brings back style, key, scale, types, tempo and swing too.
- LOCK: a locked track is never made new (NEW, NEW TRACK, the NEW input, a new TYPE, ABLAUF's variations as well).
- While ABLAUF's song plays, edits by hand go onto the pad that plays (they were lost at the next row).
- ABLAUF: PAD, BARS and PART show the selected row after MAKE SONG, TAKE LIVE, DELETE and UNDO; ROW turns only over
  the rows there are; UNDO also takes the knobs PAD / BARS / PART and the right-click Build and GROW.
- Press twice: GRID CLEAR and ABLAUF DELETE (like CLEAR ALL and TAKE LIVE).
- Randomize leaves tempo, song length, the LEN knobs, ABLAUF's knobs and GRID's note knobs alone.
- LEN back on 0 gives the track its length from before at once. Reset also resets SCALE and the DJ intro.

## 2.0.3 (18 Nov 2026, test build, no release)

- ABLAUF: new key **TAKE LIVE** beside MAKE SONG. Press twice (SURE?): ABLAUF takes GENRA TECHNO's LIVE song as it is
  planned now. The pads are cleared, every section gets a pad of its own with the pattern GENRA TECHNO plays (INTRO 1,
  GROOVE 1, BUILD 1, DROP 1, … DROP 2 …), the song rows are the sections as they are (bars, part, build, the bigger later
  drops), DJ IN/OUT as in the LIVE song, and ABLAUF goes to SONG. It sounds the same; now every section can be changed on
  its own pad. UNDO brings back what was there. (EVOLVE and PERFORM jumps are played live and are not taken over.)
- The FORM field is narrower: it shows the form's name, the list its length too.

## 2.0.2 (16 Nov 2026, test build, no release)

- The choices under the display are narrower: FAM, STYLE, KEY, the new **SCALE** and BUILD. SCALE: AUTO (the style's),
  MINOR, DORIAN, PHRYGIAN, MAJOR, HARM. MINOR, MIXOLYDIAN, LYDIAN. A new scale keeps rhythm and key: every note keeps its
  degree, locked tracks stay as they are. GRID's SNAP and SCALE view use it too.
- **Follow GENRA**: the instruments of GENRA and GENRA Instruments (from their 2.40.0) can follow GENRA TECHNO without
  cables: DRUMS, BASS, LEAD (as melody), ATMO (as pads) and, new, **Stab (GENRA TECHNO)**. NEW ALL, NEW of a track and
  a new style load a preset for the style in the instruments that follow (Presets follow GENRA).

## 2.0.1 (16 Nov 2026, test build, no release)

- MAIN | LIVE SONG in the display: MAIN (the default, also after NEW ALL) plays the drop in a loop, all tracks, so you
  hear the theme first; LIVE SONG plays the whole song.
- The timeline in the display is a scroll bar: click a part (or a place in it) and the song goes there at the end of
  the bar (to the start of that 8-bar phrase). < PART and PART > step a part back or on.
- Shorter LIVE intro (16 bars) and the elements come in faster; the long DJ intro and outro (32 bars, drums only) are
  a right-click option now. ABLAUF's forms with DJ IN/OUT keep the long ones.

## 2.0.0 (16 Nov 2026, test build, no release)

- First version: GENRA TECHNO, GENRA TECHNO GRID, GENRA TECHNO ABLAUF, GENRA TECHNO MOD.
