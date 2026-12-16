# GENRA TECHNO

> **Discontinued (16 Dec 2026).** GENRA TECHNO is no longer developed and will not get new releases. Its styles move
> into GENRA CHOP's main module, and KUGEL moves to GENRA Extras. The last release (2.1.1) stays available but is not
> maintained.

A VCV Rack 2 plugin by Bastian Ofner, part of the GENRA family: a generative sequencer for techno and club music – 34
styles, five tracks and a whole song made live – with the song arranger built in, a grid editor, effects, song
modulation and the instruments to play it. Plugin **GENRA TECHNO** (slug `GenraTechno`, version **2.1.1**), brand
**Genra**, part of the repo [Genra-for-Vcv](https://github.com/Camillowup/Genra-for-Vcv). The package is complete on
its own.

![GENRA TECHNO, page MAIN](../docs/readme/techno/genra_techno_main.jpg)

## The modules

| Module | What it does |
|---|---|
| **GENRA TECHNO** | The generator and player (page **MAIN**) with the song arranger built in (page **SONG**) |
| **GRID** | The editor: drum raster and piano roll, velocity, chance and ratchet lanes, loop length per track |
| **FX** | Two effect buses to play live: 39 effects, HALL and ECHO in detail, DJ pads, in GENRA TECHNO's tempo |
| **MOD** | Four CV lanes that move with the song (filter sweeps, sends, levels …) |
| **KUGEL** | An XY pad with a ball that follows physics; record its way in sync and loop it |
| **SCHLAG** | Sample drum machine after the Polyend Play: 8 tracks with a WAV folder each |
| **SCHLAG DRAW** | Expander right of SCHLAG: draw your own hits on its 8 tracks, with GENRA TECHNO's pattern |
| **SPLITTER** | Fractal drums without samples: 8 voices, every sound computed from a fractal; click for a new set |
| **BEBEN** | Bass synth with three layers (SUB, BODY, TOP), filter with eight models, LFO, four FX slots, MONO / LEGATO / POLY |
| **GENRA MONO** | Monophonic bass synth after the Moog Minitaur |
| **FUNKE** | Lead voice: 8 models (Rhodes, organ, bell, marimba, pluck, square, saw lead, flute) |
| **SCHMELZ** | String machine of the 70s/80s for the atmo track |
| **MAP-X TECHNO** | MIDI mapper for 4 controllers (MIDImix, Launchpad X, MPK mini, APC mini), LEARN, Ableton Link |
| **BLANK TECHNO** | Blank panel, 2–4 HP, with your own name and colour; the block blinks with its track |

GRID, FX and MOD connect to GENRA TECHNO without cables (automatically to the first one in the patch; right-click ›
Connect to …); the instruments follow it (right-click › Follow). Every knob, button and field can be learned with
Rack's **MIDI-MAP**. GRID, FX, SCHLAG, SPLITTER, BEBEN, GENRA MONO, FUNKE, SCHMELZ and MAP-X are the same code as in GENRA CHOP
(`shared/src`), here in GENRA TECHNO's look; the instrument colours follow the tracks (drums violet, bass green, lead
turquoise, atmo pink).

## Installing

Download the file for your system from [**Releases**](https://github.com/Camillowup/Genra-for-Vcv/releases)
(tags `GenraTechno-v…`): `GenraTechno-2.x.x-win-x64.vcvplugin` (Windows), `…-lin-x64` (Linux), `…-mac-arm64` (Mac with
Apple chip) or `…-mac-x64` (Mac with Intel). Put it into the plugins folder of the Rack user folder (Rack › Help ›
Open user folder, then `plugins-<system>`) and restart Rack. Windows is tested; Linux and Mac are built but not tested
yet.

Development builds: under **Actions**, the green run of *Build GENRA TECHNO*, artifacts `techno-windows`,
`techno-linux`, `techno-mac-arm64`, `techno-mac-x64`.

## GENRA TECHNO

- **BARS** (next to STYLE): the pattern's length – **1 bar** (bar 1 loops), **2 bars** (bar 1 and the 4th bar, which ends
  the phrase with its fill) or **4 bars**. Click = list, mouse wheel, MIDI-MAP. A track's own loop length (LEN knob, GRID) wins
  over it (polymeter); nothing is cut, switch back to 4 and all four bars are there again.
- **Styles** in ten families (the STYLE list has them as submenus; the field shows family and style): DETROIT (Classic, Soul), BERLIN (Hypnotic, Minimal, Dub Techno, Warehouse, Peak Time),
  ACID (Acid Techno, Acid House), HARD (Hard Techno, Industrial, Schranz), MELODIC (Melodic Techno, Progressive House),
  HOUSE (Tech House, Deep House, Chicago House), TRANCE (Trance, Progressive Trance, Psytrance), ELECTRO (Electro,
  Breaks), BASS (Dubstep, Riddim, Drum & Bass, Liquid DnB, Neurofunk, Jungle, Halftime), GARAGE (UK Garage, 2-Step,
  Speed Garage, Bassline, Future Garage). Every style has its own harmony: STATIC (one chord), MODAL (two chords) or PROGRESSION (a chord every bar).
- **KEY and SCALE**: SCALE is AUTO (the style's) or MINOR, DORIAN, PHRYGIAN, MAJOR, HARM. MINOR, MIXOLYDIAN, LYDIAN; a new
  scale keeps the rhythm, every note keeps its degree (locked tracks stay).
- **FEEL**: AUTO (the style's), FULL (backbeat on 2 and 4) or HALF (on 3, half-time); a new feel makes new drums
  (not when DRUMS is locked). New drum types HALF-TIME, DNB TWO-STEP, AMEN CHOPS, UK 2-STEP; bass types WOBBLE, REESE,
  BASSLINE. SWING goes up to 66 % (garage).
- **Five tracks**: DRUMS (8 voices in GENRA's order: kick, snare, clap, rim, closed hat, open hat, tom, perc), BASS,
  STAB (poly 4), LEAD and ATMO (poly 4). Per track: a TYPE (e.g. ACID 303, DUB CHORD, HYPNO LOOP), DENS, a flavour
  knob (GROOVE, ACID, DUB, LOOP, MOVE), LEN (the track's own loop length in 16ths: polymeter), NEW, LOCK and MUTE.
  ATMO types: DRONE, PAD, HIGH DRONE, SWELL (the MOD output swells with the chord, every two bars), GATE (16th gate),
  DUB ECHO (offbeat chord with thinning echoes), SHIMMER (high chord tones one after another), BELLS.
- **MOTIV** (2.2.0, test build) in place of the LEAD: motifs made from rules learned from 383 MIDI songs in eight
  groups (field MOTIF: AUTO or a group), four bars MOTIF, ANSWER, SEQUENCE, CLOSE; VARY, DENS, RANGE and OCT turn the
  same motif. The song shapes it (sparse intro, rising build, high drop, long notes in the break, the outro ends on the
  root); right-click › MOTIV density per part.
- **Track lanes** in the display: the 16 steps of the bar that plays for each track, beside the part that plays.
- **Better patterns**: for every track the generator makes several candidates and keeps the one the rules like best
  (kick and bass apart, enough repetition, chord tones on the strong beats …).
- **PATTERN** (was MAIN; the default, and after NEW ALL): the pattern in a loop, all tracks, 8 bars again and again (as a
  drop, or as the part of the SONG pad picked in PATT: BREAK 2 as a break). MUTATE and EVOLVE change it; BUILD, DROP,
  BREAK play their part for 8 bars over it. Work on the theme here (NEW, LOCK, TYPE, DENS …), then switch to the song.
- **LIVE SONG**: unless the page SONG plays its song (SONG mode), GENRA TECHNO makes the whole song itself: intro, groove,
  build, drop, break, build, drop, outro, as long as LENGTH says (2–12 minutes). One element changes every 8 bars.
  Right-click › DJ intro and outro: 32 bars, drums only (else a 16-bar intro).
- **The timeline** in the display: click a part (or a place in it) and the song goes there at the end of the bar;
  < PART and PART > step through the parts.
- **Builds** (BUILD: AUTO picks what the style likes, or choose one): snare roll, kick, hat roll, arp, stutter, strip,
  poly, cut, none, fake. The second build and drop are bigger (GROW: longer, faster rolls, a moment of silence before
  the drop, more percussion, the lead an octave up in melodic styles).
- **PERFORM**: BUILD, DROP and BREAK go there at the start of the next phrase (8 bars); hold the key to stay in that
  part. FILL plays a fill at the end of the bar. NEW ALL, MUTATE, LOCK (all tracks), UNDO.
- **LOCK** keeps a track as it is: NEW, NEW ALL, NEW TRACK, the NEW input, MUTATE, EVOLVE, a new TYPE and the SONG
  page's variations leave it alone (a TYPE chosen while locked comes with the next NEW). Edits by hand and KEY still act.
- **UNDO** (here and in GRID, one memory for both) also brings back style, key, scale, types, tempo and swing.
- **Colours of the keys**: orange makes something new, green plays, blue is the chosen mode.
- **ENERGY** thins out or fills up hats, ghosts and percussion; **EVOLVE** changes one track a little every 8 bars.
- **Outputs**: 8 drum triggers (level = velocity), BASS and LEAD (V/OCT, GATE, VEL, ACC, SLIDE), STAB (V/OCT and
  GATE poly 4, VEL), ATMO (V/OCT and GATE poly 4, MOD), CLK, RST, BAR, DUCK (a sidechain envelope on every kick) and
  RISE (0–10 V over a build).
- **Inputs**: CLK (16ths), RST, RUN, NEW, BUILD, DROP, ENERGY and EVOLVE CV.
- Right-click: export the pattern or the LIVE song as MIDI (into the MIDI folder of the GENRA plugins).
- **Follow**: the instruments of the package and of GENRA Instruments follow GENRA TECHNO without cables (right-click
  on the instrument › Follow): Drums, Bass, Melody (= LEAD), Pad (= ATMO) or Stab. With "Presets follow" on, NEW and a
  new style load a preset for the style.

## Page SONG

![GENRA TECHNO, page SONG](../docs/readme/techno/genra_techno_song.jpg)

The song arranger is part of GENRA TECHNO: press **SONG** in the header (**MAIN** goes back).

- **PATTERNS** (the large pads at the bottom, bank button in the header): tap an empty pad to store what GENRA TECHNO
  plays; tap a pad to load it (PATT mode). Each pad shows its number and name. Right-click a pad: MIDI export. The pads
  can be learned with MIDI-MAP.
- **VARIATION** (narrow, next to the song list): INTRO … OUTRO makes a variant of the last pattern for that part on the
  next free pad (press again: another one). FORM + **MAKE** builds a song in a club form from the pads; **TAKE** (press
  twice) takes GENRA TECHNO's LIVE song: one pad per section with the pattern it plays, the rows as in the LIVE song
  (UNDO: back). **DJ**: intro and outro drums only. **COPY** (from, to), **CLEAR** (then a pad), **CLEAR ALL** (press
  twice; UNDO brings it back).
- **SONG**: the rows (pad, bars, part, build). Pick a row; PAD, BARS and PART change it; INSERT puts the last pad after
  it, DELETE (press twice), UNDO. PLAY plays the song from the selected row (SONG mode), STOP stops, LOOP repeats the
  selected row.
- While the song plays, edits in GENRA TECHNO and GRID (NEW, KEY, notes …) go onto the pad that plays, so they are
  there again the next time the song comes to it. EXPORT SONG / EXPORT PAD write MIDI.
- **Jacks** on GENRA TECHNO: inputs NEXT, PAD CV, ROW CV; outputs END, ROW, PART (0–5 V), BUILD (gate), DROP, PHRASE.

## GRID

![GRID](../docs/readme/techno/grid.jpg)

The shared grid editor (the same code as GENRA CHOP's GRID) on the tracks DRUMS, BASS, STAB, LEAD, ATMO (STAB and ATMO
as chords).

- Drum raster and piano roll; click sets / selects a note, drag paints, double-click deletes; selection, copy / paste,
  nudge, keyboard shortcuts.
- Lanes VEL, CHANCE and **RATCHET** under the roll; rows ALL / SCALE / USED; views ONE / GHOST / ALL 5; SNAP to the
  scale or the chord.
- **SOLO** plays only this track. **NEW TRACK** rolls the track anew; **GEN TRACK** makes it generative again.
- **The lock:** an edited track is locked – NEW leaves it, GEN makes it new. **FOLLOW CHORDS**: locked tracks go with a
  new scale too (off: they stay).
- **STEP:** ACCENT, SLIDE and a RATCHET knob for the selected notes. Each track can have its own loop length (polymeter).
- **SAVE TO PAD** stores the pattern on the next free pad of the page SONG. MIDI export and import (right-click).
- UNDO / REDO; REC writes MIDI notes at the playing step (right-click › MIDI input).

## FX

![FX](../docs/readme/techno/fx.jpg)

Two effect buses to play live, after the SP-404: 39 effects in six groups, quick keys, eight DJ pads, a DJ filter, and
the areas **HALL** (TYPE, FREEZE, PRE, DAMP, WIDTH, SHIMMER) and **ECHO** (TIME, PING-PONG, TONE, TAPE, DUCK, WIDTH).
Sources IN, KICK, SNR, CH, OH, BASS, LEAD, ATMO, each with its own output and a selector DRY / 1 / 2 / 1+2; RET 1, RET 2
and MIX outputs. Clock and reset come from GENRA TECHNO without cables; SCHLAG's SEND A/B go to bus 1/2 without cables.
GENRA TECHNO makes no sound itself: patch the instruments' outputs into FX. The full list of effects is in the
[GENRA CHOP manual](../chop/README.md#fx-two-effect-buses-for-live-playing-46-hp).

## MOD

![MOD](../docs/readme/techno/mod.jpg)

Four lanes (A–D). The table MOVE PER SECTION has the song's sections as columns (9 shown; the mouse wheel on the head
pages) and the lanes as rows. A cell takes its part's movement unless it is set for that one section (a white dot).
Movements: OFF, LOW, MID, HIGH, RISE, FALL, SWELL, FADE, WAVE, PUMP, WANDER, STEPS, JUMP, DIP and from outside IN (the
lane's jack IN A–D), IN SEC (the section's jack) and IN × SEC (both multiplied). A click opens the list (with "Like every
…" and "This for every …"); the mouse wheel steps through it. Below are ten section jacks: INTRO, GROOVE 1/2, BUILD 1/2,
DROP 1/2, BREAK 1/2, OUTRO (a third section of a part uses its "2"). Their names are bright in the part's colour when the
song has the section, grey and struck out when not (a cable there does nothing); the tooltip says the row and bars. The
display draws what comes in from outside as a line. Per lane: DEPTH, SMOOTH, TARGET, BARS, UNI (0–10 V) / BI (±5 V).
GROW: later drops bigger; CHORD: a little lift on every chord change; FREEZE: hold. Presets in the head. Outputs A–D,
PHRASE, PART OUT and BAR on the right. Without a GENRA TECHNO the table has the six parts.

MOD follows the song GENRA TECHNO plays: the SONG page's when it is in SONG mode, else the LIVE song. Without a GENRA
TECHNO it counts its CLK input (16ths) and takes the part from PART (0–5 V). The display shows the whole song, the
four lanes over it and where the song is.

## KUGEL

![KUGEL](../docs/readme/techno/kugel.jpg)

An XY pad with a ball, after the Kaoss Physics of the Korg modwave. Drag the ball with the mouse and let go to throw it.

- **PHYSICS:** GRAVITY (0–2 g), TILT (an endless knob: the direction gravity pulls, 0° is down, all 360°), FRICTION,
  MASS (heavier: kicks and pushes move it less), BOUNCE (how much speed it keeps at a wall).
- **WALL:** BOUNCE (it bounces off), WRAP (out on one side, in on the other), STICK (it stays at the wall until a kick),
  SLIDE (it slides along the wall), ROUND (a round arena).
- **RANGE** of X, Y and SPEED: −10…0 V, ±5 V or 0…10 V. SMOOTH glides them. HIT: a trigger at every wall.
- **KICK** throws the ball in a random direction (FORCE: how hard); a GATE does the same, VEL sets the strength.
  **HOLD** holds it where it is. PUSH X / PUSH Y (±5 V) push it.
- **REC** records the ball's way: it starts on the next bar and runs LOOP LEN bars (1, 2, 4 or 8), then **LOOP** plays it
  back in sync (press LOOP to go back to the free ball, again to play the loop). RESET starts the loop again at bar 1.
  The REC jack works like the key; right-click on REC: clear the loop.
- **Time:** from the CLK jack (16ths; right-click › Clock input: 8ths, quarters or 24 PPQN), else from the GENRA it
  follows (right-click › Follow: GENRA TECHNO or GENRA CHOP, automatically the first one; LINK lights up),
  else its own clock at 120 BPM. Following a GENRA, the ball is also kicked by one of its tracks (right-click › Kick
  from: drums (the kick), bass, melody, pads, stab or nothing). A cable in CLK or GATE always wins.
- Presets in the head (PINBALL, SUPERBALL, MOON, BILLIARD, RAIN, ORBIT …). MIDI-MAP can turn every knob and field,
  press the four keys, go through the presets and move the ball (BALL X / BALL Y).

## The instruments

| | |
|---|---|
| ![SCHLAG](../docs/readme/techno/schlag.jpg) | **SCHLAG** – sample drum machine after the Polyend Play: 8 tracks with a WAV folder each, RANDOM rolls a sample per step, 4 knobs per track with 18 functions, SEND A/B to FX without cables. |
| ![SPLITTER](../docs/readme/techno/splitter.jpg) | **SPLITTER** – fractal drums without samples, after the idea of the app Fractal Bits: every sound of its 8 voices is computed from a Julia set, whose picture is on the panel. Click the big fractal for a new set (LOCK keeps a voice; UNDO goes back), a voice's fractal for a new sound for that voice. ROLE keeps every voice in its role, FREE lets anything out. 4 knobs per voice with 13 functions, presets, SAVE WAV writes the set as 8 WAV files (right-click: the folder). |
| | **BEBEN** – bass synth with three layers (SUB, BODY, TOP), filter with eight models and its own envelope, LFO with three targets, four FX slots, MONO / LEGATO / POLY (4 voices), SUB out. DRUM-X is in the plugin GENRA Extras since 2.13.0. |
| ![GENRA MONO](../docs/readme/techno/mono.jpg) | **GENRA MONO** – monophonic bass synth after the Moog Minitaur: two morphing oscillators, eight filter models, two ADSRs, LFO. |
| ![FUNKE](../docs/readme/techno/funke.jpg) | **FUNKE** – lead voice: 8 models, glide, vibrato, lo-fi, echo, reverb. |
| ![SCHMELZ](../docs/readme/techno/schmelz.jpg) | **SCHMELZ** – string machine with a polyphonic solo section, animate, phaser and reverb. |

They follow GENRA TECHNO without cables (right-click › Follow › the track).

## MAP-X TECHNO

![MAP-X](../docs/readme/techno/mapx.jpg)

MIDI mapper for up to **four controllers at once** (16 HP). Each place has DEVICE (any MIDI input), MAP (AUTO from the
device's name, FREE, or a ready-made map) and LIGHT (sends the states back to the pads; its menu shows the output, or choose one). Ready-made maps for GENRA CHOP
and GENRA TECHNO (it finds both, its own package first):
- **Akai MIDImix** (factory settings).
- **Novation Launchpad X**: Custom 1 tracks (**channel 6**, since 2.11.0), Custom 2 song (channel 2), Custom 3 is
  GENRA CHOP BREAK's grid (channel 1, fixed colours, green = active), **Custom 4 a step sequencer for SCHLAG DRAW** (8 drum rows KICK at the top … PERC × 8 steps, steps 1–8 / 9–16 follow
  the bar; the pads light with the hits and a running light).
- **Akai MPK mini MK3:** knobs CC 70–77 or 21–28 = SCHLAG RANDOM per track; the pads play SCHLAG through its own MIDI input.
- **Akai APC mini mk2** (in its normal session mode): the 8×8 pads are Custom 1 of the Launchpad, with colours; the
  square top right holds the six part keys, seven FX DJ pads and MAKE SONG. The 9 faders, the 8 buttons below and the
  8 on the right are free for LEARN.

Any other controller works on a FREE place: **LEARN**, move a control, click a parameter (or the other way round).
CLEAR, UNDO and the four MODE lamps (ONCE, TOGGLE, HOLD, STEP) as before. **MAPS › SAVE / LOAD** keeps your own
mappings in a file for other patches; **SYNC** reconnects all controllers (and SCHLAG's and GRID's MIDI inputs). Right-click › **Show map**: a window with a
tab per place, the controller as a picture with what each control does (own mappings live, the control pressed lights
up, the CHOP or TECHNO map), and SAVE PICTURE (SVG).

**LINK** (at the bottom): Ableton Link. LINK ON joins Live and other Link apps on the network; the main module's BPM
follows (and turning BPM in the rack changes it for all), START ON also starts and stops together, BAR = 1/2/4/8 is the
quantum. The little screen shows the peers, the tempo and the beat. No cables. Ableton Link is GPL-2.0-or-later
(see `licenses/`).

## BLANK TECHNO

![BLANK](../docs/readme/techno/blank.jpg)

A blank panel in GENRA TECHNO's look. **Drag its left or right edge** for 2, 3 or 4 HP. **Double-click** the middle to
type its name (right-click › Name works too); long names get smaller. **Click or turn the mouse wheel on the block** at
the bottom for the next colour: red, drums, bass, melody, pads, orange, light blue, yellow, grey, white. A track colour
**blinks** the block with that track of GENRA TECHNO (light blue: STAB, its colour in GRID); the other colours stay lit. Right-click: Hide name,
Blink with its track, Width. Copy name and colour to another BLANK with right-click › Preset › Copy / Paste.

## Building

GitHub Actions builds Windows, Linux and Mac (`.github/workflows/build-techno.yml`; Actions › the latest run ›
Artifacts). By hand, from the folder `techno/` of the repo (it needs `../shared` and `../jiant.tar.gz`):
`make RACK_DIR=/path/to/Rack-SDK SLUG=GenraTechno dist`. The engine has its own test:
`g++ -std=c++11 test/tg_test.cpp src/tg/Engine.cpp`.

## License

GPL-3.0-only. The shared code is in `../shared/src` (same author, same license).

## SCHLAG DRAW

**SCHLAG DRAW** (expander, put it right next to SCHLAG, on its right; no cables): a grid of SCHLAG's 8 tracks ×
16 steps (LEN 1, 2 or 4 bars; BAR 1–4 shows a bar, FOLLOW goes with the bar playing) to draw hits of your own that
SCHLAG plays with the GENRA TECHNO's pattern. Per row **ADD** (as well) or **ONLY** (instead of the GENRA TECHNO's hits),
**M** mutes the drawn hits. The GENRA TECHNO's hits show in grey (GENRA button): click one to select it, click again to
switch it off (click once more: back on); turn a knob while it is selected and it plays with values of its own.
**GRAB** takes the hits heard into the drawing and sets those rows to ONLY. Click an empty step: a new hit; click the
selected hit: away; mouse wheel: its VEL. Knobs **VEL, CHANCE, TUNE (±12), DECAY (× SCHLAG's), REPEAT (1–4 in the
step)** for the selected hit (or the next ones drawn), **SWING** (middle: as the GENRA TECHNO, measured from its hits).
COPY BAR / PASTE, CLEAR ROW (the selected row; click a row's name), UNDO, CLEAR ALL. Inputs CLEAR, BAR (next bar on
the screen), VEL (0–10 V: level of the drawn hits); outputs TRIG and VEL (poly 8) of the drawn hits.
