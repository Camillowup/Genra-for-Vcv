# GENRA CHOP – Versionsgeschichte

Was in welcher Version dazukam (neueste zuerst). Bis 2.4.0 lag GENRA CHOP im Repo von GENRA Test
(`Camillowup/testmodulesvcv`, Ordner `genra-chop/`, davor als GENRA HipHop).

### GENRA CHOP 2.43.0 (23 Dec 2026, test build, no release)
- **BREAK: ten gestures** (sketch break-gesten 4): REPEAT and REARRANGE with eight patterns each, TAPE STOP and LOOP with a
  length, REVERSE, HALFTIME, GATE, LP, HP, TUNE; pressure (Push 2, grid) sets how far. DRILL, THROW, CRUSH and the row FREE went.
  The grid's row 2 is REPEAT's patterns, the GEST jack goes to 10 V in the order above.
- **Track kind HIRN** on drums, bass, melody, pads and chops: what GENRA Hirn 2.2.0 learned for the style.
- **Bass and melody live:** MAP-X's TheoryBoard plays them on GENRA CHOP's outputs, REC writes the notes into the pattern (add
  or replace, 16ths, one UNDO).
- **MAP-X: TheoryBoard** with the pages STEPS, SPUREN, SONG, BREAK, KISTE, SPIELEN, lights and display (needs the firmware
  TBOSS + GENRA mode; plain MIDI messages, no SysEx).

### GENRA CHOP 2.42.0 (22 Dec 2026, test build, no release)
- **SCHLAG: RANDOM is new** (Bastian): the knob is the share of the steps that get another sample (0 % none, 50 % half,
  100 % all), each one from anywhere in the track's folder; the other steps keep the base sample. Before, it was the
  distance from the base sample and nearly every step changed. RND ALL: each track its own share (10-100 %). Rolls saved
  in a patch stay as they are.
- **HIRN 2.1.0** (GENRA Hirn, the test plugin) can ask KISTE for a loop that fits the tempo, put samples into SCHLAG, load
  a loop into BREAK and bring back patterns in GENRA CHOP, with UNDO.
- **MAP-PUSH, page HIRN:** STYLE, PATT, LOOP, KIT, BREAK (BPM and FOLDER went).
- **MAP-PUSH, page CHOP:** PITCH shows SEMI, no longer SEMITONES over the frame; long values shrink to their field.

### GENRA CHOP 2.41.0 (17 Dec 2026, test build, no release)
- **MAP-PUSH works without MAP-X** (Bastian: only MAP-PUSH and the Push): the pad pages SPUREN, SONG and START are
  played by MAP-PUSH itself (MAP-X's map and colours, shared/src/core/MiniPages.hpp), BREAK and KISTE go straight to
  the module. Only STEPS (the step sequencer) still needs MAP-X.
- **MAP-PUSH: the Push's own brightness** - DISPLAY sets the display's backlight, the new knob PADS the pads' and
  buttons' LEDs (SysEx); before, DISPLAY only laid a black veil over the picture.
- **MAP-PUSH: a picture of the Push on the panel** (sketch mappush_skizze2): the buttons above and under its display,
  the pages, the 64 pads and the scene column, in the colours they show right now.
- **MAP-PUSH: STOP and REC swapped** - STOP on the key Record (beside Play), REC on Stop Clip (lit while recording).
- **Fixed:** touching an encoder of the Push played a pad (SCHLAG: a drum) - its touch note was taken for a pad.
- **Fixed:** a pad clicked with the mouse at the same moment as one hit on the Push could get lost.
- **KISTE: 1|1 ◀ ▶** under BARS (sketch kiste_eins_eins): the song's 1-1 a beat or a bar (BEAT | BAR) earlier / later;
  the loop playing moves, the next loops of the song start there too. On the pad page KISTE top right, on the Push
  SHIFT + PART ◀ ▶ (page KISTE).

### GENRA CHOP 2.40.0 (17 Dec 2026, test build, no release)
- **MAP-PUSH: 11 encoder pages in a new order** (Bastian): MIX, CHOP, STIL, BREAK, KISTE, SCHLAG, SPLITTER, BEBEN, then
  FUNKE, SCHMELZ, HIRN. SHIFT + a button above the display: pages 1-8; SHIFT + a key of the scene column: pages 9-16.
- **SCHLAG and SPLITTER: a layer per track** - the button above each drum / voice goes on through its own knobs
  (SCHLAG: knobs 1-4, RANDOM, SAMPLE; SPLITTER: knobs 1-4); each keeps its layer.
- **Own pad pages** (the pads follow the page; 1/32t brings them back): SCHLAG (HIT, MUTE, SOLO, SAMPLE ◀ ▶, BASIC,
  EBENE; RND ALL and UNDO under the display), SPLITTER (HIT, LOCK, NEW, SOUND ◀ ▶, EBENE; NEW SET, UNDO, MODE, SAVE WAV
  under the display), BEBEN (SUB / BODY / TOP models and octaves, the 8 filters, FX 1-4 on and their effect, MONO /
  LEGATO / POLY, LFO SYNC, LFO target), FUNKE (the 8 models, the 8 filters, voices, echo time), SCHMELZ (the 8
  registrations, the solo sound, octave, ensemble, SPLIT, HOLD).
- **BEBEN, FUNKE, SCHMELZ: layers and presets** - the buttons above the display choose the encoders' layer (BEBEN 8,
  FUNKE 4, SCHMELZ 3); the big MASTER encoder goes through the presets (loaded when it rests), the display shows the
  preset and the layer as bars or as its envelope.
- **HIRN (GENRA Hirn, the test plugin) as page 11**: TASTE, LEARN and what it suggests on the encoders; SUGGEST, UNDO,
  LIKE, SKIP, FORGET (hold) above the display.
- **Encoders slower** (Bastian: far too fast): a stepped value moves one step every 8 ticks (SHIFT 16), a knob goes its
  whole way in about two turns (SHIFT ten times finer).
- **All white buttons lit dim**; the ones that do something brighter.

### GENRA CHOP 2.39.0 (17 Dec 2026, test build, no release)
- **MAP-PUSH: the pages and the pads follow each other** (Bastian's test of 2.38):
  - PAGE ◀ ▶ (or SHIFT + a button) takes the pads along: MIX and STIL → the new pad page **START**, SCHLAG and SPLITTER →
    the step sequencer in DRUMS, CHOP → the chops, BREAK → BREAK, KISTE → KISTE; BEBEN leaves them.
  - The pad page (the column right of the pads) takes the display along: START and SPUREN → MIX, the chops → CHOP,
    BREAK → BREAK, KISTE → KISTE; STEPS and SONG leave it.
  - **New pad page START** (1/32, the column's lowest key): the APC mini's page 1 pad for pad - the tracks with NEW per
    track and NEW ALL, top right the parts INTRO … OUTRO, UNDO PART, CLEAR SONG and the FX DJ pads. Only on the Push
    (the Launchpad Minis keep their five pages).
- **MAP-PUSH: the display's new look** (sketch Project-2501 `entwuerfe/push2/push2_display_rahmen_ring_alle.png`): the
  buttons' names in rounded frames (the active one in the page's colour), the picture and each encoder in a thin frame
  with the name in its edge, a small ring beside each knob's value; MIX and STIL with a large ring per knob. The
  encoder last turned lights its frame for a moment.
- **KISTE: GENERATE STEMS** in the head of STEMS - the only way to split the loop (with its key on the Minis / the
  Push and right-click); turning a STEMS knob or pressing MUTE no longer starts it. Dim without stems, blinking (with
  the percentage) while splitting, lit when they are there. MIDI-MAP can map it.
- **KISTE: the split takes at most half the cores, at low priority** (2.35 took all but one: Rack crackled while it ran).

### GENRA CHOP 2.38.0 (17 Dec 2026, test build, no release)
- **New module MAP-PUSH**: the Ableton Push 2 as GENRA CHOP's master controller (User mode; Ableton Live closed),
  after the sketches in Project-2501 `entwuerfe/push2`:
  - **8 encoder pages** (PAGE ◀ ▶ or SHIFT + a button above the display): MIX (DENS and the tracks' kinds, NEW and CLEAR
    on the buttons), CHOP (MUTATE … CHOP LVL; LOAD, NEW ALL, LOCK, ROOT), STIL (ERA, STYLE, KEY, WARP MODE, the tracks'
    second knobs), SCHLAG (the 8 drums; layers LEVEL / RANDOM / SAMPLE / knobs 2-4 on the buttons, RND ALL, UNDO),
    BREAK (MANGLE and PERFORM; the 8 gestures held on the buttons), KISTE (POSITION, BARS, PITCH, LEVEL, the stems;
    NEXT, LOOP, BACK, KEEP, PART ◀ ▶, PART | LOOP, SPLIT), BEBEN (SUB, BODY, TOP, CUTOFF, RESO, FLT ENV, DRIVE, GLIDE),
    SPLITTER (the 8 voices; NEW SET, UNDO, MODE).
  - Always: TEMPO = BPM, SWING = SWING, PLAY, STOP, RECORD, UNDO, NEW (NEW ALL).
  - **The pads**: the column right of them chooses the page - 1/4 … 1/16 the Launchpad Minis' pages STEPS, SPUREN,
    SONG, BREAK, KISTE (MAP-X plays them on a free place as if a Mini were there; the buttons under the display are the
    Mini's top row), 1/16t (and the encoder page CHOP) the 64 chops of GENRA CHOP, banks A-D as 4 × 4 each, with velocity.
  - **The display** (USB through WinUSB with the driver Ableton Live installs; Windows): the buttons' names on top, under them GENRA CHOP's waveform with its cuts, BREAK's
    chops in their drums' colours, KISTE's record with the loop, SCHLAG's samples, SPLITTER's fractals, BEBEN's layers
    and filter; the 8 encoders' names and values at the bottom. The module shows the picture small, the MIDI and USB
    state and a BRIGHTNESS knob. Untested with the hardware.
- MAP-X: takes MAP-PUSH's Push 2 as a Launchpad Mini on its last free place.

### GENRA CHOP 2.37.0 (17 Dec 2026, test build, no release)
- **KISTE, ◀ ▶** (sketch 3): large, in a column right of the pictures in the display, centred; right under them the
  switch **PART | LOOP**: PART goes from part to part (verse › chorus), LOOP plays the next loop from exactly where the
  one playing ends (◀: the one before) - gap by gap through the whole song, at the length BARS gives.
- **KISTE, BEAT | BAR** moved out of the display, under POSITION. Fixes: with BARS = PART, clicking BEAT / BAR made
  KISTE jump between the parts (the click also chose a part in the record).
- **KISTE, a PAD remembers its song**: while a PAD plays, LOOP and ◀ ▶ go on in that PAD's song (it is read again;
  archive records stay in the cache while a PAD needs them). Older PADS: as before (the record dug last).
- **MAP-X, the Minis' page KISTE**: the top row PART ◀, PART ▶, NEXT, the switch PART | LOOP, LOOP (the bottom row
  stays); row 7 **CLEAR PAD** (hold it and press a PAD: that PAD is empty) and **CLEAR ALL** (hold it a moment: all
  PADS empty; it blinks while held).
- **SPLITTER, dark look**: the eight small fractals take the dark look's blue too (they stayed green).
- **Font rule** on all panels (CHOP, BREAK, GRID, FX, SCHLAG, SPLITTER, MONO, FUNKE, SCHMELZ, MAP-X): printed text at
  least 1.8 mm, labels under knobs and jacks 2.0 mm, same widths (where it got tight, the letters moved closer).
  The CHOP mode field says **Trans** (the menu still says Transient).

### GENRA CHOP 2.36.0 (17 Dec 2026, test build, no release)
- **ERA TECHNO**: the styles of GENRA TECHNO (discontinued) live on in GENRA CHOP, appended after LEFTFIELD (saved
  style numbers stay): Detroit Classic, Detroit Soul, Hypnotic, Minimal, Dub Techno, Warehouse, Acid Techno, Acid House,
  Hard Techno, Industrial, Schranz, Melodic Techno, Progressive House, Peak Time, Tech House, Deep House, Chicago House,
  Trance, Progressive Trance, Psytrance, Electro, Breaks, Dubstep, Riddim, Drum & Bass, Liquid DnB, Neurofunk, Jungle,
  Halftime, UK Garage, 2-Step, Speed Garage, Bassline (33; Future Garage is in LEFTFIELD already). Their tempo, swing,
  scale and harmony are GENRA TECHNO's; drums, bass, melody and pads are played by GENRA CHOP's own kinds. 70 styles.
- **PITCH**: the names follow it too: the key in the display, the chords on the pads, in GRID and its slots (the sound
  has moved with PITCH since 2.26.0).
- **MAP-X**: the page SONG of the Launchpad Minis (and Custom 2 of the Launchpad X) has **PLAY** and **STOP** again,
  bottom left (PLAY lit while it runs). GENRA TECHNO's ready-made map is gone from the menu and from SHOW MAP.

### GENRA CHOP 2.35.0 (16 Dec 2026, test build, no release)
- **KISTE in GENRA CHOP's look** (sketch 12): light (cream, graphite bands, the Akai red; GENRA | KISTE) and dark
  (KISTE | GENRA CHOP, turquoise); right-click › **Look** as on the other modules. Every printed text at least 1.8 mm,
  the labels under knobs, buttons and jacks 2.0 mm. The mute gate jacks are called M DR, M BS, M VO, M OT.
- KISTE's **display turned round**: on top the loop (wave or the four stems, chords, play line; to look at), below the
  whole record with its parts as tiles (the one playing lit) in the larger area: click there.
- KISTE: **PART ◀ / PART ▶** in the display (left of BEAT / BAR): a part back / on; mappable (MIDI-MAP, MAP-X).
- KISTE: **FOLDER as deep as the folders go** (genre › region › artist › album …, each level with *All of …*);
  **Dig only in a folder …** (right-click or the FOLDER menu: any folder, e.g. an album, not added to the index);
  **drop a song** (MP3, WAV, FLAC) on KISTE and it plays at once; drop a folder and KISTE digs only there.
- KISTE: the **stems use all cores** but one (the four models side by side, and each model's pieces in threads; the
  same model htdemucs_ft).
- **MAP-X: KISTE's page on the Launchpad Minis** (the 5th key of the page column; sketch Project-2501
  entwuerfe/mapx/minis_kiste_seite3.png, from the bottom): navigation, pads and stem mutes (only once split, SPLIT
  STEMS splits), pads and Follow KISTE / RECEIVE (GENRA CHOP), BARS and KILL, SYNC and the tempo reading, FIND.
- **BEBEN in GENRA CHOP's look**: light (cream, graphite, only the bass green) and dark; no colour per layer any more,
  only the green. The font rule as on KISTE; for that BEBEN is **44 HP** (was 33): in an old patch move the module
  next to it if they overlap.

### GENRA CHOP 2.34.0 (16 Dec 2026, test build, no release)
- **KISTE** (the crate digger, 51 HP) is now a module of GENRA CHOP (it was the test plugin GENRA Kiste 2.3.0): a record
  from the Internet Archive or your music folder, a loop in time (FIND, BARS / PART, POSITION, AUTO / ½ / ×2, REVERSE),
  the record's key and chords, stems with Demucs on request (model downloaded once), 8 pads, isolator, COLOR, vinyl.
  Its settings, folder indexes and stem model (Rack user folder `GenraKiste/`) stay; patches with the old KISTE need
  it taken from GENRA CHOP. Only in GENRA CHOP for now (not in GENRA TECHNO).
- **Follow KISTE** (right-click, under Sample): *LOOP + HARMONY* – each new loop from KISTE becomes the sample (cut and
  analysed anew, bass, melody and pads with it); *HARMONY* – only KISTE's key: bass, melody and pads anew at each new
  loop, your chops stay. *Receive the loop from KISTE* still loads it once.
- KISTE: **a click in the whole record** (the display's top) plays the loop there; with BARS = PART the part clicked
  (with eight or nine parts POSITION alone was too coarse).

### GENRA CHOP 2.33.0 (16 Dec 2026, test build, no release)
- **Receive the loop from KISTE** (right-click, under Sample): GENRA Kiste's crate digger keeps the loop it plays ready
  (the record's own tempo; with its stems as mixed in KISTE, e.g. without drums). GENRA CHOP copies it into the patch's
  folder and loads it like a sample of its own: chops, WARP, key and chords for bass, melody and pads as usual. The menu
  shows which record is waiting.

### GENRA CHOP 2.32.0 (15 Dec 2026, test build, no release)
- **Dark mode:** every module of GENRA CHOP can also be drawn in GENRA TECHNO's dark look. Right-click › **Look**:
  Auto (follows Rack's View › "Use dark panels if available"), Light or Dark; kept in the patch. In the dark look the
  pads are light grey with dark writing, the waveforms bright and a little bolder, the fields of the tracks' types
  (STYLE / FOLLOW / MOTIV / SUSTAIN) and Transient light grey (sketches Project-2501 entwuerfe/dark-mode).
- **BEBEN** (the bass synth with three layers and four FX slots) is now part of GENRA CHOP and GENRA TECHNO (it was a
  test plugin of its own, GENRA Beben VCV). New in 2.0.1: no more clicks when a note strikes a sounding voice (the old
  note fades out in ~4 ms, the new one starts from silence; LEGATO unchanged); DRIVE › FUZZ with a slightly rounded,
  antialiased edge. GENRA MONO stays. For now BEBEN keeps its dark panel in both looks.
- **KRATZ, SCHLEIFE and DRUM-X moved to the new plugin GENRA Extras** (same modules, same slugs; old patches need the
  modules taken from GENRA Extras). The drums of GENRA CHOP: SCHLAG, BREAK, SPLITTER.
- **MAP-X:** SCHLEIFE's keys are gone (MPD218 bank B free; the Launchpad's Custom 2 and the Minis' page SONG).
  **The Minis' page SONG new** (sketch Project-2501 entwuerfe/mapx/minis_song_ohne_schleife.png): bottom left the parts
  (row 4 VAR INTRO VERSE HOOK BRIDGE, row 3 VAR BREAK OUTRO, MAKE SONG, GO), bottom right the 16 pattern pads, on top
  row 8 the banks, PATT/SONG, SONG LOOP and row 7 the edit keys (INSERT … UNDO).

### GENRA CHOP 2.31.0 (14 Dec 2026, test build, no release)
- **BREAK: eight breaks A-H** (was A-D). Only the shown one plays; the others wait in memory (MORPH mixes them in).
  Old patches load as before (their breaks in A-D).
- **BREAK panel:** WARP and STRETCH / SLICE are one field: WARP OFF / STRETCH / SLICE (with two breaks or more it is
  always warped). The row moved left, the buttons A-H fit in.
- **BREAK grid new** (Mini BREAK page, APC page 2, BREAK's own MIDI input; sketch Project-2501
  entwuerfe/break-perform/break_neu_mini.png), bottom to top:
  1-2 the pads (violet), 3 BREAK A-H (green = shown, blue = loaded), 4 the gestures (cyan), 5 CUT, 6 MORPH (pink),
  7 LOOP FIX, ROLL (hold), SNARE VARY, REVERSE, two free, UNDO (blue as on the SONG page), LOCK, 8 RATE and NEW.
  WARP, x2, /2, STRETCH / SLICE and PRINT are only on the panel now.
- **SCHLAG DRAW: the writing about 1.6 times larger** (sketch Project-2501
  entwuerfe/schlag-draw/schlag_draw_schrift_vergleich.png), same width.

### GENRA CHOP 2.30.0 (13 Dec 2026, test build, no release)
- **MAP-X, the Minis' pages SPUREN and SONG in colour** (sketches Project-2501 entwuerfe/mapx/minis_farben.png,
  mini_song.png) instead of the APC's greys (that lit almost white):
  - SPUREN: each track its GENRA colour (DRUMS violet, BASS green, MELODY cyan, PADS pink, CHOP yellow): NEW bright,
    MUTE / LOCK / CLEAR dim (MUTE on red, LOCK on yellow); PLAY green, REC red, NEW ALL orange, MAIN/SONG blue.
  - SONG: each part its colour (INTRO cyan, VERSE green, HOOK yellow, BRIDGE violet, BREAK pink, OUTRO red); **the
    pattern pads in the colour of their part** (an original orange; dim = holds a pattern, bright = plays, dark = empty);
    PATT/SONG and SONG LOOP magenta, MAKE SONG white, CLEAR and CLR ALL red, UNDO light blue, SCHLEIFE's REC/DUB red.
- GENRA CHOP tells MAP-X which part each pattern pad of the bank holds (nothing on the panel).

### GENRA CHOP 2.29.0 (12 Dec 2026, test build, no release)
- **MAP-X: each Launchpad Mini chooses its page** with the top four keys of its right column (sketch Project-2501
  entwuerfe/mapx/minis_seiten.png): **STEPS** (the step sequencer), **SPUREN** and **SONG** (the Launchpad X's Custom 1
  and 2: same pads, same functions, each pad in its colour, the states lit), **BREAK** (BREAK PERFORM's grid, as the APC's
  page 2). E.g. APC = the main page, Mini 1 = BREAK, Mini 2 = SONG.
  - Both Minis on STEPS: 16 steps. One alone: 8 steps; ◀ ▶ (or its bar key T1–T4 again) shows the other half, FOLLOW
    goes with the half that plays.
  - The MUTE keys of SCHLAG's tracks on Mini 2's right column are gone (the column is the page now).
- **DRUMS follows BARS:** SCHLAG DRAW's length follows GENRA CHOP's BARS (1/2/4), so no empty bars come after the ones
  drawn.
- MAP-X: the light output chosen by hand is found again after plugging devices in or out (Rack's number after the name
  is ignored); Windows' new port names ("… (Port 2)") count as the second port.

### GENRA CHOP 2.28.1 (10 Dec 2026, test build, no release)
- **MAP-X: no SysEx to the Launchpad Minis by itself any more.** Sent at the start, it stopped all MIDI of Rack on Windows
  (no lights, nothing received from any controller). Put the Minis in Programmer mode on the device: hold **Session**, tap
  the **orange** button on the right (after every power-on). MAP-X then sets the colours, as on the APC. The SysEx stays as
  a test in the right-click menu.

### GENRA CHOP 2.28.0 (10 Dec 2026, test build, no release)
- **MAP-X: a fifth place** (the panel keeps its height; the display is a little smaller). The MPK mini is put aside: a new
  MAP-X no longer gives it a place (its map stays in the MAP list).
- **MAP-X: two Launchpad Mini mk3 = a step sequencer of 16 steps × 8 rows** (sketch Project-2501
  entwuerfe/mapx/minis_step16.png). MAP-X puts the Minis in **Programmer mode** itself (no Components needed) and sets
  every colour. Mini 1 = steps 1–8, Mini 2 = steps 9–16 (right-click › Swap the Minis). On a patch without Minis in its
  places, MAP-X gives them free places once (else the MPK mini's).
  - Top of Mini 1: ▲ ▼ octave (CHOP: the next 8 chops), ◀ ▶ bar, **DRUMS, BASS, MELODY, PADS**.
  - Top of Mini 2: **T1–T4** (the bars of BARS: white = on the pads, blinking = playing), **FOLLOW**, **CHOP**,
    **CLEAR** (the drawing / the track), **UNDO**.
  - **DRUMS:** the rows are SCHLAG DRAW's (KICK … PERC, each its colour), as Custom 4; Mini 2's right column = SCHLAG's
    MUTE per track.
  - **BASS, MELODY, PADS:** the rows are eight tones of the key from its root (the root rows faintly lit); a pad sets or
    removes a 1/16 note **directly in the pattern** (GRID shows it). **Long notes:** hold a pad, press one further right
    in the row (across both Minis too). **CHOP:** the rows are chops 1–8 (▲ ▼: 9–16).
  - BARS 2 shows bar 1 and bar 4 (what plays).

### GENRA CHOP 2.27.0 (10 Dec 2026, test build, no release)
- **BREAK's grid (Launchpad Custom 3, APC page 2, own MIDI input):** the bottom row plays the **voices** in SCHLAG's
  order KICK, SNARE, RIM, CLAP, CH, OH, TOM, PERC (each its chop, at its jack); the second row is **FREE 1–8**, a chop
  each (right-click a pad › FREE 1–8; at first chops 1–8, kept in the patch).
- **BREAK's big waveform:** always shows and cuts the original break (unwarped): WARP moved the cuts made on the warped
  wave elsewhere. SNAP 1/16 is off at first.
- **MAP-X CHOP, APC mini mk2: page 3 = SCHLAG DRAW's steps** (as the Launchpad's Custom 4), on the second scene button;
  the lit button again = page 1.

### GENRA CHOP 2.26.0 (10 Dec 2026, test build, no release)
- **MAP-X CHOP, Launchpad X Custom 3:** a normal Custom page now (channel 1, notes 11–88), each pad with a fixed colour
  of its own (slots and MORPH purple, gestures cyan, pads peach, CUT orange …), **green = active**. Novation's lighting
  page showed the colours sent but pulled the Launchpad back to Custom 3 with every light (from any page). The Launchpad
  was set up for this. The APC's page 2 keeps its real colours.
- **BREAK: right-click a pad** = which voice it plays (KICK, SNARE, CH, OH, CLAP, RIM, TOM, PERC, None); one pad per voice.
- **PITCH** moves bass, melody and pads with the chops (also in the MIDI export): the music stays in tune with them.

### GENRA CHOP 2.25.0 (9 Dec 2026, test build, no release)
- **BREAK: the waveform large.** Click the waveform (with a break loaded): it opens over the panel. Drag a cut line to
  move it, double-click a line to remove that chop, double-click beside one for a new chop (16 at most); **SNAP 1/16**
  (cuts on the 16th grid of the break's bars), **PLAY SLICE** (the chop clicked last), **UNDO**, mouse wheel = zoom
  (drag the wave to move along). X or a click beside it closes it. The voices keep their chops.
- **MAP-X CHOP, Launchpad X:** BREAK PERFORM moved to **Custom 3**, Novation's lighting page ("Factory Custom Mode 4",
  global channel 1, notes 11–88): only such a page shows the colours sent to it (tested: pages with colours of their own
  or another channel only know off and on, so Custom 5 was all green). **Custom 1 is on channel 6 now** (channel 1 is
  BREAK's). The Launchpad was set up for this (Custom 1 channel 6, Custom 3 lighting page, Custom 5 Bass Performer
  again). Note mode listens on channel 1 too: set its channel elsewhere on the Launchpad (hold Note).

### GENRA CHOP 2.24.0 (9 Dec 2026, test build, no release)
- **BREAK: PERFORM (48 HP, was 36).** Everything BREAK had stays (pads, voices, PATTERN, MANGLE, LOOP FIX, every jack);
  old patches load with their break in slot A.
  - **Four breaks, A–D:** click a slot, then LOAD BREAK (or drop a WAV). The waveform and the pads show the slot
    chosen; right-click a slot to empty it. With more than one slot in use, every slot is warped to the tempo
    (x2 and /2 per slot). **STRETCH / SLICE** per slot: SLICE moves only the hits (not stretched; gaps when slower).
  - **MORPH:** left only the break shown, right every step from any slot (the dice stay until NEW).
  - **Eight gestures**, held (panel, MIDI or the GEST jack, 1–8 V): REPEAT, DRILL (the hit stays, the bit after it
    repeats), REVERSE, TAPE STOP, HALFTIME, GATE, THROW (cut hits into a big room, the room rings out), CRUSH. They wait
    for the next 16th (right-click: at once), several chain in the order pressed, velocity = how hard; their rate is
    ROLL's RATE (or CC 1 at the own MIDI input). None of them clicks (test/break_fx_test.cpp).
  - **AUTO-CUT:** a layer over the pattern (0 = off) that cuts in: jumps, stutters, reverses, repeats.
    **PUNCH:** every hit shorter with a short fade. **SNARE VARY:** stutters and rolls take other snares of the break.
  - **PRINT:** records the next bars (as many as the break has) from bar 1, saves them as a WAV in the chop folder and
    loads them into a free slot (all used: the one after the shown one). Press again to cancel.
  - New jacks **MORPH**, **CUT** (CV), **GEST**; right-click › **MIDI input**: notes 36–99 play the grid below.
- **MAP-X CHOP: the PERFORM grid** on the **Launchpad X Custom 5** (channel 5, notes 36–99) and on the **APC mini mk2
  page 2** (its top scene button switches the page): pads 1–16, the gestures, A–D, PRINT, SNARE VARY, NEW, LOCK, ROLL,
  UNDO, WARP, x2, /2, STRETCH/SLICE, LOOP FIX, REVERSE, the roll rate, AUTO-CUT 0–7 and MORPH 1–8, with lights.

### GENRA CHOP 2.23.0 (8 Dec 2026, test build, no release)
- **New module SPLITTER (fractal drums).** Eight voices in GENRA's order without samples: every sound is computed from
  a Julia set, whose picture is on the panel. A click on the big fractal grows a new set (the voices with LOCK stay), a
  click on a voice's small fractal a new sound for that voice (right-click: lock, save this sound as WAV); UNDO goes
  back. ROLE / FREE (key in MIX): every voice keeps its role, or anything goes. Four knobs per voice with a function each
  (dropdown or mouse wheel: LEVEL, TUNE, DECAY, SNAP, NOISE, MORPH, CUTOFF, DRIVE, BITS, CRUSH, PAN, SPREAD, CHANCE), CV 1–4
  per knob row, LEVEL, ACCENT, SWING. Presets in the header (factory sets by style, user presets), **SAVE WAV** writes
  the set as eight WAV files into a folder of its own (the folder once by the Windows window, right-click: another).
  Plays GENRA CHOP's drums without cables (Follow), TRIG jacks, V/OCT + GATE; single outs, POLY out, stereo out.

### GENRA CHOP 2.22.0 (8 Dec 2026, test build, no release)
- **BREAK: LOOP FIX.** Makes a clean loop from an inexact break when it is loaded: it starts on the first strong hit,
  ends after 1 / 2 / 4 / 8 bars (field BARS) by the break's tempo, the rest is cut away, ~10 ms crossfade at the seam.
  The loop's tempo is set so it is exactly those bars (WARP then stretches it onto GENRA CHOP's tempo). **START** and
  **END** (middle: automatic) move the marks S and E up to a beat either way, onto a hit near there. The waveform shows
  the cut parts greyed (CUT), the display's third line the correction. Saved with the patch; MIDI-MAP and LEARN.
- **Page SONG, for MIDI-MAP (APC mini mk2):** **UNDO PART** takes back the pad the last part button made (up to 6
  steps; the part's pad before it plays on), **CLEAR SONG** empties the whole page – all 64 pads and the song list –
  to start anew (GENRA CHOP plays on; UNDO brings it back). No keys on the panel; on the APC beside OUTRO.

### GENRA CHOP 2.21.0 (6 Dec 2026, test build, no release)
- **8 new styles, ERA LEFTFIELD:** Trip-Hop, Future Garage, Glitch-Hop, Chillstep, Braindance, Drill 'n' Bass, Breakcore,
  Ambient Techno.
- **BREAK builds up:** the kick stays on the one, open hats and claps come in, then a snare roll that gets denser and
  louder (trap styles: a hat roll), the last beat silent before the next part. BRIDGE stays the calm half-time part.
- **Page SONG:** a track made anew while a part pad or a song row plays (NEW, NEW ALL, a track's kind, the style, GRID)
  goes onto that pad, shaped as its part – before, the page sent the old pattern again at the next bar. UNDO on the
  page takes it back.
- **MAP-X, APC mini mk2:** TAPE STOP in MAKE SONG's place (all eight FX DJ pads in the square).
- Test builds make only the Windows file; Linux and Mac come with a release.

### GENRA CHOP 2.20.0 (6 Dec 2026, test build, no release)
- **FX: the effect on every channel's own out.** A source set to bus 1 or 2 now comes out of its own jack with that
  bus's effect (the kick with the effect at KICK): every source gets the bus's effect of its own, with the bus's
  settings. RETURN and MIX stay as they were. Costs only while an effect runs (about 0.3 % of a core each).
- **FX: BASS in stereo**, in and out (BASS L / BASS R; the jacks right of it move one place). Only BASS L plugged: mono
  as before.

### GENRA CHOP 2.19.0 (6 Dec 2026, test build, no release)
- **Part keys (page SONG, MAP-X):** the first press plays the pattern as that part with the **same notes** (a pad of the
  part, shaped only, or the one there is); pressed while the part plays, a new variation – bass, melody and pads anew,
  **locked tracks stay** (before, LOCK was ignored here).
- **MAKE SONG** builds the missing parts without new notes: the song is the pattern you have, shaped part by part.
- **MAP-X, APC mini mk2:** the square top right – the six part keys, seven FX DJ pads (ECHO OUT, STUTTER 1/4, 1/8, 1/16,
  BACKSPIN, LOW CUT, HIGH CUT; held) and MAKE SONG.
- **MAP-X SYNC** reconnects every MIDI input of the package at once (MAP-X, SCHLAG, GRID): Rack keeps a device open
  while one module still listens, so SCHLAG holding the MPK mini kept SYNC from really reconnecting.

### GENRA CHOP 2.18.1 (5 Dec 2026, test build, no release)
- **MAP-X:** the Launchpad's lights go to the right output again (Rack adds a number to each MIDI name on Windows; MAP-X
  found no match and took the DAW port). LIGHT has a menu: the output in use, or choose one yourself; NO OUT when there
  is none. MPK mini: knobs CC 21-28 work too (newer MPK mini 3). The display says NO SCHLAG DRAW when a Custom 4 pad
  comes but no SCHLAG DRAW of the same package is in the rack.

### GENRA CHOP 2.18.0 (5 Dec 2026, test build, no release)
- **MAP-X rebuilt (16 HP):** four places at once, each with DEVICE, MAP (AUTO, FREE or ready-made) and LIGHT;
  ready-made maps for Akai MIDImix, Novation Launchpad X (Custom 4: a step sequencer for SCHLAG DRAW), Akai MPK mini MK3
  (knobs = SCHLAG RANDOM) and Akai APC mini mk2 (Custom 1 with colours; faders and buttons free for LEARN). The MPD218
  map is gone (learn it on a FREE place). MAPS SAVE / LOAD, SYNC, right-click › Show map (picture per controller, SAVE
  PICTURE as SVG).
- **MAP-X LINK:** Ableton Link (tempo both ways, start/stop, quantum, peers and beat on a little screen). Ableton Link
  3.1.5 is fetched at build time (`tools/fetch_link.sh`), GPL-2.0-or-later, licences in `licenses/`.
- **SCHLAG DRAW:** steps can be set from MAP-X (Launchpad Custom 4).

### GENRA CHOP 2.17.0 (2 Dec 2026, test build, no release)
- **New module SCHLAG DRAW**, the expander right of SCHLAG: draw hits of your own on SCHLAG's 8 tracks that play with
  GENRA CHOP's pattern (ADD / ONLY per row), switch GENRA CHOP's hits off or give them values of their own, GRAB them
  into the drawing; per hit VEL, CHANCE, TUNE, DECAY, REPEAT; swing as GENRA CHOP. Also in GENRA TECHNO.
- **New bass kinds:** FUNK (the G-funk bass, now to choose), ROLLING (16ths round the offbeat), DRILL (808 with glides
  and a bouncing rhythm), SUB (one long note per chord), OCTAVE (8ths, root and octave).
- **New drum grooves:** BOUNCE (heavy shuffle, ghost snares), ROLLS (trap hat rolls, a sparse kick), BREAK (breakbeat
  kick, ghost snares), BUSY (ghost kicks, percs, 16th hats), 4/4 (four on the floor).
- **New pad kinds:** PULSE (pumping 8ths), OFFBEAT (short chords on the "and"), STRUM (the tones one after another,
  then held), GATE (a held chord cut in 16ths), LONG (one soft chord every two bars).
- All to try out; old patches keep their choice.

### GENRA CHOP 2.16.0 (2 Dec 2026, test build, no release)
- **New transient detection.** Before, only the strongest attacks counted, wherever they were, so the cuts could all
  land close together (e.g. all in the last third) and chop 1 got half the sample. Now the cuts are spread: the sample
  is split in as many parts as there are chops, each part first gets its best attack, the strongest of the rest fill
  up; and soft attacks (swells that only grow louder) are found by the level too. To compare: right-click ›
  **Transient detection › New / Old** (switching cuts the loaded sample again). Saved with the patch; old patches load
  with Old and sound as before, a new GENRA CHOP starts with New.
- **NEW ALL keeps CHOPS and MOVE.** It no longer sets CHOPS back to 16 and MOVE to 0: 5 chops stay 5 chops. Also NEW at
  the jack. LOCK CHOP as before.
- **MIDI export follows BARS:** at 1 bar only that bar is written, at 2 bars bar 1 and bar 4 (as it plays); a track in
  its own length as before. Also the export from GRID and of a pad in ABLAUF (not the ABLAUF song).

### GENRA CHOP 2.15.0 (2 Dec 2026, test build, no release)
- **BARS** (a field next to STYLE): the pattern's length, 1, 2 or 4 bars. 1 bar loops bar 1; 2 bars play bar 1 and the
  4th bar (it ends the phrase: the fill, MOTIV's close). A track's own length in GRID wins. Nothing is cut – back to 4
  and the four bars are there. Also by mouse wheel and MIDI-MAP; the lanes in the display follow it. Old patches: 4.

### GENRA CHOP 2.14.1 (1 Dec 2026, test build, no release)
- **MOTIV: DENS over the whole range.** DENS at 0 is no melody at all; turned up the motif's first note comes first,
  then the first notes of the other bars (bars 2 and 3 rest low down), then the beats, at the top the full, dense motif
  (it is now made denser so the top end has something to add).

### GENRA CHOP 2.14.0 (1 Dec 2026, test build, no release)
- **Track lanes and the song in the display** (as GENRA TECHNO 2.2.1; sketch variant A): the text on the left (part,
  style, tempo, key, swing, bar, sample), on the right the 16 steps of the bar that plays per track (D drums, B bass,
  M MOTIV, P pads, C chop; muted tracks empty, the step that plays as a dark column), along the bottom the song of the
  page SONG (its rows in their parts, HOOK dark, VERSE middle; the row that plays framed, a mark where it is). A click
  on a part of the song jumps there (at once when stopped, else from the next bar; switches to SONG mode).

### GENRA CHOP 2.13.0 (1 Dec 2026, test build, no release)
- **New module BLANK CHOP:** a blank panel in the retro look. Drag its left or right edge: 2, 3 or 4 HP. Double-click
  the middle (or right-click › Name) and type its name; it runs down the panel and shrinks when long. Click or turn the
  mouse wheel on the block at the bottom for the next colour (10: red, drums, bass, melody, pads, orange, light blue,
  yellow, grey, white; also in the right-click menu). A track colour blinks the block with that track of GENRA CHOP
  (orange: the chop track); the other colours stay lit. Right-click: Hide name, Blink with its track, Width. Width,
  name, colour and blink are saved with the patch.

### GENRA CHOP 2.12.0 (30 Nov 2026, test build, no release)
- **The Launchpad X lights up:** MAP-X sends GENRA CHOP's states to the pads (Custom 1 and 2): PLAY green while
  running, MUTE red, LOCK / LOCK ALL / LOCK CHORDS yellow, REC red, MAIN/SONG, PATT/SONG, SONG LOOP and the bank blue,
  the pattern pads yellow (bright: plays, dim: holds a pattern). Off states get a dim colour of their own. Right-click on
  MAP-X: on / off. (GENRA CHOP shows the states as lights for MAP-X; nothing changes on its panel.)
- MAP-X: SONG LOOP on pad 98 (where GENRA TECHNO has LOOP); pad 97 is free for GENRA CHOP.

### GENRA CHOP 2.11.0 (30 Nov 2026, test build, no release)
- **MOTIV** in place of the melody's mode (as GENRA TECHNO's MOTIV): the melody is a motif of four bars (motif,
  answer, sequence, close on the root) made from the rules learned from Bastian's MIDI collection (8 groups; AUTO:
  HIP-HOP & BIG BEAT). The track is called MOTIV; field **MOTIF** (group and the motif's number), **VARY** (large: how
  far answer and sequence leave the motif), **DENS** (live, as before), small **RANGE**, **OCT** and **CHOP** (MIDI
  chop). VARY / RANGE / OCT turn the same motif; NEW rolls a new one.
- **One motif through the song:** the song parts (variations, MAKE SONG) never roll the melody again, they shape it:
  INTRO only the notes on the beats, VERSE leaves room, HOOK full and up an octave when low, BREAK one held note a bar,
  OUTRO motif and answer only. Right-click › **MOTIV density per part** (0-100 % per part).
- **M and L on the panel:** MUTE and LOCK of every track as small keys in the track headers (CHOP: next to its title),
  red / yellow when on; a muted track fades a little. MAP-X and MIDI-MAP switch the same.
- Fields shrink their text when it would not fit.
- Instruments: the Follow menu says **Follow GENRA CHOP / TECHNO** in every package.

### GENRA CHOP 2.10.0 (29 Nov 2026, test build, no release)
- **MUTE and LOCK per track** (DRUMS, BASS, MELODY, PADS, CHOP) as parameters for MIDI-MAP and MAP-X: MUTE silences the
  track (the chop track and its LOOP too; pads played by hand still sound), LOCK keeps the track through NEW ALL, a new
  style and the NEW jack (NEW of the track itself still rolls it; LOCK CHOP also keeps the cut). New buttons for
  controllers: **NEW CHOP**, **LOCK ALL** (again: all free), **SONG LOOP**. Saved with the patch.
- **MAP-X CHOP: Novation Launchpad X** – the same pads and Custom Modes as for GENRA TECHNO, columns 1-5 the five tracks.
  Custom 1 (channel 1): PLAY STOP UNDO LOCK-CHORDS NEW-ALL MAIN/SONG REC SAMPLE, NEW / MUTE / LOCK / CLEAR per track,
  LOCK ALL, WARP x2 /2 LOOP. Custom 2 (channel 2): SCHLEIFE bottom left, the 16 pattern pads bottom right, the page SONG
  on top (edit, the six parts, MAKE SONG, GO, banks A-D, PATT/SONG, SONG LOOP). MAP-X switches by itself to the main
  module in the rack.

### GENRA CHOP 2.9.2 (Umbau 2026, noch nicht veröffentlicht)
- MAP-X heisst jetzt **MAP-X CHOP** und arbeitet mit GENRA CHOP und GENRA TECHNO (zuerst das eigene Paket, je mit seiner
  fertigen Belegung).

### GENRA CHOP 2.9.1 (Umbau 2026, Schritt 4, noch nicht veröffentlicht)
- GRID und FX sind jetzt ein gemeinsamer Code mit GENRA TECHNO (`shared/src/gridx`, `shared/src/fxx`); am Panel ändert
  sich nichts. Der MIDI-Export des GRID heisst jetzt „Chop Grid …“.

### GENRA CHOP 2.9.0 (Umbau 2026, Zweig `umbau`, noch nicht veröffentlicht)
- **GENRA CHOP ist jetzt ein ganzes Paket** im Überordner `Genra-for-Vcv` (`chop/`), mit dem gemeinsamen Code der
  GENRA-Familie (`shared/`). Alte Patches laden für diesen Umbau nicht mehr vollständig (Regel ausgesetzt).
- **Seite SONG im Hauptmodul:** Tasten MAIN | SONG oben neben PLAY. ABLAUF ist kein eigenes Modul mehr: auf SONG werden
  die 16 Pads zu Pattern-Pads (Bank A–D), das LCD zeigt den Song, rechts Songliste, INSERT/DELETE/CLEAR/CLR ALL/UNDO/MIDI
  und VARIATION mit MAKE SONG. PLAY/STOP spielen auf SONG den Song. Pads und Songzeile per MIDI-MAP lernbar. Neue
  Buchsen ROW CV, PAD CV, NEXT, PREV, END, ROW.
- **GRID (52 HP):** Spur RATCHET unter VEL und CHANCE, SOLO, NEW TRACK, Schloss bei festen Spuren, Bereich STEP mit
  ACCENT, SLIDE und Regler RATCHET, SAVE TO PAD (auf das nächste freie Pad der Seite SONG).
- **FX (46 HP):** Bereiche HALL (TYPE, FREEZE, PRE, DAMP, WIDTH, SHIMMER) und ECHO (TIME, PING-PONG, TONE, TAPE, DUCK,
  WIDTH) aus GENRA FX, für den Bus mit Hall bzw. Echo. SCHLAGs SEND A/B ohne Kabel auf Bus 1/2. Tempo vom Hauptmodul.
- **Neu im Paket (Retro-Look, Spurfarben):** SCHLAG, DRUM-X, GENRA MONO, FUNKE, SCHMELZ, MAP-X (mit fertiger Belegung
  für GENRA CHOP: MIDImix, MPD218 Bank A, B = SCHLEIFE, C = SONG-Pads), KRATZ und SCHLEIFE.

### GENRA CHOP 2.8.0
- **Rack-MIDI-MAP für alle Tasten und Felder** in allen fünf Modulen (CHOP, ABLAUF, BREAK, FX, GRID): in MIDI-MAP auf
  die Taste oder das Feld klicken, dann den Controller bewegen. Ein Knopf drückt die Taste (wie ein Klick), ein Regler
  blättert durch das Feld (es übernimmt nach 0,3 s Ruhe). ABLAUF: auch PATT / SONG. Jede Taste und jedes Feld hat dafür
  einen eigenen Parameter (nach den Reglern). Pads, Listen, Wellenform und GRID-Editor bleiben aussen vor.
- **Eigenes MIDI-Learn auch in BREAK und GRID** (wie in CHOP, ABLAUF und FX): Rechtsklick auf Taste, Feld oder Regler →
  lernen; Controller im Rechtsklick-Menü des Moduls.

### GENRA CHOP 2.7.0
- **GENRA CHOP BREAK (neu, 36 HP):** ein Drum-Break zum Reinladen und Verwursten. Schnitt an den Schlägen (bis 16
  Chops), jede Drum-Stimme aus dem Klang erkannt (oder von Hand: Stimme antippen, dann Pad); spielt auf die Drums von
  GENRA CHOP (ohne Kabel) oder die acht Trigger-Eingänge (**Hits**), als Loop im Takt (**Loop**) oder als eigenes
  Pattern (**Chop**); MIX: zum Kit dazu oder statt des Kits. MANGLE: PITCH, DECAY, STUTTER, SHUFFLE über die Würfel
  des Patterns, NEW, REVERSE. PATTERN: LOCK, UNDO, CLEAR, COPY, PASTE, SAVE, ROLL mit RATE (1/8 bis 1/64, Triolen).
  WARP (BEATS), TUNE, DRIVE, LEVEL, acht Einzelausgänge, MIX L/R, CV für Pitch, Stutter, Roll, NEW. NEW ALL und die
  Teile im ABLAUF würfeln mit (ausser mit LOCK). Eigener Break dabei (GENRA FUNK BREAK, im Modul erzeugt).
- **GENRA CHOP:**
  - **PAT** neben MODE: acht Arten von Chop-Pattern (AUTO, ORDER, STABS, CALL+RESP, HOLD, MELODY, HALF ORIG, SPARSE);
    eigene Chop-Rhythmen pro Stil-Familie, AUTO wählt nach Stil. ORDER spielt jeden Chop so lang, wie er ist (kein
    Zerhacken mehr, ausser bei den losen Stilen wie Dilla).
  - Die Chops folgen der Akkordfolge des Stils (pro Takt der passende Chop, bei pitchenden Stilen passend verstimmt);
    Stabs nehmen Chops mit klarem Akkord vor blossen Kurz-Schnipseln.
  - Schnitt genau vor dem Anschlag (Transient), 5 ms Fade am Chop-Ende (auch beim SAVE).
  - **DRUMS:** Groove statt KIT / BREAK / BOTH: STYLE, HALF, DOUBLE, LAID BACK, DRUNK, MINIMAL.
  - **Break entfernt** (BREAK-Regler, Buchsen BRK L/R, Laden im Menü): dafür GENRA CHOP BREAK. Alte Patches laden
    (der Break wird ignoriert, Kabel an BRK L/R fallen weg).
  - **LOOP:** bei laufendem Beat erst am Ende des Patterns an oder aus (der Taster blinkt bis dahin); die Chops
    verstummen sauber (auch schon geplante oder noch klingende).
- **GENRA CHOP ABLAUF:** die grüne LED überschneidet sich nicht mehr mit „LINK“.
- **GENRA CHOP FX:** „CHOP + BREAK“ nimmt den Break von GENRA CHOP BREAK.

### GENRA CHOP 2.6.0
- **GENRA CHOP:** Schneiden von Hand im Wellenform-Fenster: Chop-Linie ziehen (rastet an der leisesten Stelle ein),
  Doppelklick auf eine Linie = Chop weg, Doppelklick daneben = neuer Chop; Akkorde und Tonart neu, Pad-Nummern im
  Pattern rücken mit, UNDO nimmt es zurück, mit WARP wird das Original mitgeschnitten. Klick lädt nur noch ohne Sample.
- **Follow GENRA:** GENRA CHOP meldet sich am Link-Hub der GENRA-Plugins an (Kopie von `link/` aus dem GENRA-Repo) und
  legt seine Spuren im Ausgangs-Layout von GENRA ab; die GENRA-Instrumente (ab GENRA 2.39.0) können ihm folgen.
- **GENRA CHOP FX:** ohne Kabel von GENRA CHOP (Sound an IN: CHOP L/R oder CHOP + BREAK; Clock und Reset), Rechtsklick;
  gelbe Segmente über IN L/R, CLK, RST; Kabel gewinnt. Pegelausgleich pro Effekt (bei Grundeinstellung etwa so laut
  wie trocken, im FX-Test gemessen und geprüft); Presets „Spaced Out“ und „Robot Talk“ leiser.
- **Mac:** Build für Intel und Apple Silicon.

### GENRA CHOP 2.5.0
- **GENRA CHOP:**
  - **LOOP** (rechts in der WARP-Leiste): das ganze Sample läuft als Loop im Takt (Start bei Takt 1, neu nach jeder
    LOOP-Länge, Tempo genau auf die Länge, schaltet WARP mit ein); daneben die Länge AUTO / 1 / 2 / 4 / 8 / 16 Takte.
    Das Chop-Pattern pausiert, die Pads bleiben spielbar; „LOOP n BARS“ und Laufzeile im Wellenform-Fenster. LOOP wird
    mit dem Pattern gespeichert. WARP-Leiste dafür schmaler eingeteilt.
  - **Drums / DENS:** Hi-Hats früher und mehr (Ghost-Hats ab etwa 30–40 %, Trap-16tel und Rolls früher, offene Hat vor
    Takt 1 öfter); Clap-Layer nur noch ab und zu (Takt 2 / 4, ab etwa 80 %); Tamburin seltener und leiser (ab etwa
    75 %). Kick, Snare, Rim-Ghosts und Tom-Fill unverändert.
  - **Break (BREAK / BOTH):** Clap, Rim und PERC bekommen keine snareähnlichen Stücke mehr, sondern hellere oder keine.
- **GENRA CHOP ABLAUF:** jedes Pad merkt sich LOOP (rotes **L** auf dem Pad), Rechtsklick › LOOP schaltet es um.
- **GENRA CHOP FX:** die Effekt-Felder von BUS 1 / 2 haben wieder einen dunklen Grund (Schrift lesbar).

### GENRA CHOP 2.4.0
- **GENRA CHOP:**
  - **WARP** (Leiste unter dem Wellenform-Fenster): das Sample ans Tempo des Beats anpassen, Modus AUTO / BEATS /
    TONE, Tempo-Anzeige „87 > 92 BPM“ mit x2 und /2, oben rechts im Wellenform-Fenster RUBBER | SIGNAL (Rubber Band R3
    oder Signalsmith Stretch). Nur das Sample, nicht der Break; ein neues BPM warpt nach kurzer Pause neu.
  - **SAMPLE** spielt das ganze Sample (nochmal = Stopp), mit Laufzeile im Wellenform-Fenster.
  - **CLEAR pro Spur** neben NEW (Akkorde bleiben).
  - **Pads in MPC-Reihenfolge** (1–4 unten); lange Akkordnamen werden kleiner.
  - **Drums:** Reihenfolge Kick, Snare, CH, OH, Clap, Rim, Tom, Perc (Ausgänge und GRID); DENS bringt stiltypische
    Extras (Rim-Ghosts, Tamburin/Shaker, offene Hats, Clap-Layer, Tom-Fill in Takt 4).
  - **NEW ALL** schneidet frisch: CHOPS auf 16, MOVE zurück, neuer Schnitt im eingestellten MODE.
- **GENRA CHOP GRID:** ohne eigenen MIDI-Eingang nimmt REC den von GENRA CHOP.
- **GENRA CHOP FX** neu auf **36 HP**: acht Quellen einzeln rein (IN L/R, KICK, SNR, CH, OH, BASS, MEL L/R, PADS L/R)
  mit Wähler DRY / 1 / 2 / 1+2, jede einzeln wieder raus, dazu RET 1 L/R, RET 2 L/R und MIX L/R (für WING-LINK am X).
  OLED-Displays über den Reglern, CV darunter, Buchsen in zwei Reihen; acht DJ-Pads (halten = wirkt auf alle
  Ausgänge, Rechtsklick: jeder Effekt oder *Copy settings from BUS*), DJ FILTER, acht Schnelltasten; neue Effekte
  LOW CUT und HIGH CUT (39). 2.3.0-Patches mit GENRA CHOP FX laden die Kabel nicht mehr richtig.
- **GENRA CHOP ABLAUF:** die Hinweiszeile unter den Pads passt in ihr Feld; Pads per Drag & Drop in die Song-Liste
  (rote Linie zeigt die Stelle), Zeilen per Ziehen verschieben, Scrollbalken und Auto-Scroll am Rand.
- **Mac:** Rubber Band baut auch auf macOS (dort ohne `sincos`).
- **Fremder Code:** Rubber Band Library 4.0.0 (GPL-2.0-or-later) und Signalsmith Stretch / Linear (MIT) in `dep/`,
  Herkunft und Lizenzen in `licenses/`.

### GENRA CHOP 2.3.0
- **GENRA CHOP FX** (neu, 22 HP): zwei Effekt-Busse zum Live-Spielen nach Vorbild SP-404, 37 Effekte in sechs Gruppen
  (TEXTURE, FILTER, DRIVE, SPACE, MOD, PERFORM), CTRL 1–3 pro Bus, FX ON (antippen = an/aus, halten = solange
  gehalten), sechs frei belegbare Schnelltasten, 20 Presets, ROUTE 1>2 / 2>1 / parallel, Tempo von einer 16tel-Clock,
  CV, MIDI learn. Kabelloses Verbinden ist vorbereitet (noch nicht drin). Engine-Test `test/fx_test.cpp` im Build.
- **GENRA CHOP:** DUST ist weg, an seiner Stelle **CHOPS** (4 bis 64 Chops, ruht der Regler, wird neu geschnitten);
  Pads in **Banks A–D** (64 Chops, MIDI C1 = Pad 1 bis Pad 64); MODE nur noch Transient / Equal; **STOP und PLAY
  grösser** (14,6 × 8,4 mm). Alte 2.2.0-Patches laden (CHOPS startet dann bei 16).
- **Taster-Schrift** passt sich in allen drei bisherigen Modulen automatisch an (LOAD SAMPLE ragte hinaus).
- **GENRA CHOP ABLAUF:** VARIATION RENEWS weg (jeder Druck auf einen Teil = neues Pattern; Bass, Melodie, Pads neu,
  Drums und Chop vom Original); darunter **CLEAR** (dann ein Pad) und **CLEAR ALL** (zweimal), UNDO holt zurück.
- **GENRA CHOP GRID:** schwarze Tasten links schwarz; das Chop-Raster hat so viele Zeilen wie Chops (mind. 16).

### GENRA CHOP 2.2.0
- **Umbenannt:** GENRA HipHop heisst **GENRA CHOP** (Slug `GenraChop`, Ordner `genra-chop/`), der Grid-Editor
  **GENRA CHOP GRID**. Alte Test-Patches laden nicht mehr.
- **MOVE** (Startpunkt des zuletzt angetippten Chops), **CLEAR** (ganzes Chop-Pattern; halten + Pad = nur dieses Pad),
  **LOAD SAMPLE** gross und gelb neben dem Wellenform-Fenster, der NEW der Chop-Spur ist weg.
- **MIDI learn** für alle Regler, Taster und Felder; pro Controller und Computer gespeichert, bis zu drei Controller,
  Encoder-Erkennung, Export/Import.
- **GENRA CHOP ABLAUF** (neu, 26 HP): 64 Pattern-Pads, Varianten INTRO bis OUTRO, Song-Liste, MAKE SONG in sieben
  Hip-Hop-Formen, Übergänge nach Stil, Song-MIDI-Export.
- Fehler: KEY von Hand würfelte nur den Bass neu statt Bass, Melodie und Pads.
