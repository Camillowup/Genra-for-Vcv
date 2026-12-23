# GENRA CHOP

A hip-hop beat generator for VCV Rack 2, styled after a classic production center (beige case, grey pads, red, green
LCD): 70 styles from the 80s to the 2020s, LEFTFIELD and TECHNO, a sample chopped onto 16 playable pads, chords and key found from the
sample, and a whole song around it. Plugin **GENRA CHOP** (slug `GenraChop`, version **2.9.2**), brand **Genra**, part
of the repo [Genra-for-Vcv](https://github.com/Camillowup/Genra-for-Vcv). The package is complete on its own: song,
editor, effects, drums, three voices and a MIDI mapper.

![GENRA CHOP, page MAIN](../docs/readme/chop/genra_chop_main.jpg)

## The modules

| Module | What it does |
|---|---|
| **GENRA CHOP** | The generator and player, with the page **SONG** (pattern pads, song list, variations, MAKE SONG) |
| **GRID** | The grid editor: drum and chop raster, piano roll, velocity, chance and ratchet lanes |
| **FX** | Two effect buses to play live (after the SP-404), 39 effects, HALL and ECHO in detail, DJ pads |
| **BREAK** | A drum break to load and mangle: cut at its hits, every hit a drum voice |
| **SCHLAG** | Sample drum machine after the Polyend Play: 8 tracks with a WAV folder each |
| **SCHLAG DRAW** | Expander right of SCHLAG: draw your own hits on its 8 tracks, with GENRA CHOP's pattern |
| **SPLITTER** | Fractal drums without samples: 8 voices, every sound computed from a fractal; click for a new set |
| **BEBEN** | Bass synth with three layers (SUB, BODY, TOP), filter with eight models, LFO, four FX slots, MONO / LEGATO / POLY |
| **GENRA MONO** | Monophonic bass synth after the Moog Minitaur |
| **FUNKE** | Melody voice: 8 models (Rhodes, organ, bell, marimba, pluck, square, saw lead, flute) |
| **SCHMELZ** | String machine of the 70s/80s with a polyphonic solo section |
| **MAP-X CHOP** | MIDI mapper for 4 controllers (MIDImix, Launchpad X, MPK mini, APC mini), LEARN, Ableton Link |
| **MAP-PUSH** | The Ableton Push 2 as master controller: 11 encoder pages (with layers and presets), own pad pages for SCHLAG, SPLITTER, BEBEN, FUNKE, SCHMELZ, the pads (chops, START or the Minis' pages via MAP-X; pages and pads follow each other), its display (Windows) |
| **BLANK CHOP** | Blank panel, 2–4 HP, with your own name and colour; the block blinks with its track |
| **KISTE** | Crate digger: a record from the Internet Archive or your music folder, a loop in time, its key, chords and stems; GENRA CHOP follows it |

GRID, FX, BREAK and the instruments connect to GENRA CHOP without cables (automatically to the only one in the patch;
otherwise right-click › Connect to … or Follow). Every knob, button and field can be learned with Rack's **MIDI-MAP**.
GRID, FX, SCHLAG, SPLITTER, BEBEN, GENRA MONO, FUNKE, SCHMELZ and MAP-X are the same code as in GENRA TECHNO
(`shared/src`), here in GENRA CHOP's retro look.

**Dark mode:** every module can also be drawn in GENRA TECHNO's dark look: right-click › **Look** › Auto (follows
Rack's View › "Use dark panels if available"), Light or Dark. The choice is kept in the patch.

**KRATZ** (scratch), **SCHLEIFE** (looper) and **DRUM-X** (drum synth) are in the plugin **GENRA Extras** since
GENRA CHOP 2.32.0 (same modules; they still follow GENRA CHOP).

## Installing

Download the file for your system from [**Releases**](https://github.com/Camillowup/Genra-for-Vcv/releases)
(tags `GenraChop-v…`): `GenraChop-2.x.x-win-x64.vcvplugin` (Windows), `…-lin-x64` (Linux), `…-mac-arm64` (Mac with
Apple chip) or `…-mac-x64` (Mac with Intel). Put it into the plugins folder of the Rack user folder (Rack › Help ›
Open user folder, then `plugins-<system>`) and restart Rack. Windows is tested; Linux and Mac are built but not tested
yet.

Development builds: under **Actions**, the green run of *Build GENRA CHOP*, artifacts `chop-windows`, `chop-linux`,
`chop-mac-arm64`, `chop-mac-x64`.

## Building it yourself

With the [VCV Rack SDK](https://vcvrack.com/manual/PluginDevelopmentTutorial) (Rack 2; on Windows in MSYS2 MINGW64),
from the folder `chop/` of the repo (it needs `../shared` and `../jiant.tar.gz`):

```
make RACK_DIR=/path/to/Rack-SDK SLUG=GenraChop dist
```

The finished plugin is then in `dist/`. The libraries for WARP are in `dep/`; KISTE's stems (demucs.cpp, `dep/demucs`)
need Eigen (MSYS2: `mingw-w64-x86_64-eigen3`; elsewhere `make EIGEN_DIR=/path/to/eigen3`). The engine tests run without Rack (see
`.github/workflows/build-chop.yml`).

## License

GPL-3.0 (`LICENSE`). Third-party code: Rubber Band Library (GPL-2.0-or-later) and Signalsmith Stretch / Linear (MIT);
origin and license texts in `licenses/`.

## Operation

**Header:** **MAIN | SONG** switch the page (the page SONG is described below). STOP and PLAY: STOP halts and jumps to bar 1 (pressing STOP twice also cuts off the
chops still ringing), PLAY starts at bar 1 (when nothing is patched into the RUN input). **BPM**, **SWING** (50 %
straight to 75 %) and **CHOP** (volume of the chops). The break has a module of its own, **BREAK** (see below).

**Display:** on the left the part, the style, tempo, key (a `*` means: set by hand), swing, bar and the sample (name,
number of chops) or the progress of the analysis. On the right the **track lanes**: the 16 steps of the bar that plays
for D (drums), B (bass), M (MOTIV), P (pads) and C (chop) – so you see at a glance whether a track plays anything (if
not: NEW). Along the bottom the **song** of the page SONG; click a part to jump there.

**BARS** (next to STYLE): the pattern's length – **1 bar** (bar 1 loops), **2 bars** (bar 1 and the 4th bar, which ends
the phrase with its fill) or **4 bars**. Click = list, mouse wheel, MIDI-MAP. A track's own loop length (GRID, LEN) wins
over it (polymeter); nothing is cut, switch back to 4 and all four bars are there again.

**ERA / STYLE / KEY:** click = list, mouse wheel = scroll. 70 styles by decade:
- **80s:** Electro Rap, Old School Boom Bap, Golden Age, Miami Bass, New Jack Swing
- **90s:** East Coast Boom Bap, Jazz Rap, Dark NY, G-Funk, West Coast Funk, Memphis, Dirty South
- **2000s:** Soul Chop, Dilla Wonky, Neptunes Timbaland, Crunk, Abstract, Snap
- **2010s:** Trap, Chicago Drill, UK Drill, Cloud Rap, Lo-Fi Hip-Hop, Ratchet, Grimy Revival
- **2020s:** Drumless, Rage, Plugg Pluggnb, Drift Phonk
- **LEFTFIELD:** Trip-Hop, Future Garage, Glitch-Hop, Chillstep, Braindance, Drill 'n' Bass, Breakcore, Ambient Techno
- **TECHNO** (2.36.0, from GENRA TECHNO): Detroit Classic, Detroit Soul, Hypnotic, Minimal, Dub Techno, Warehouse, Acid Techno,
  Acid House, Hard Techno, Industrial, Schranz, Melodic Techno, Progressive House, Peak Time, Tech House, Deep House,
  Chicago House, Trance, Progressive Trance, Psytrance, Electro, Breaks, Dubstep, Riddim, Drum & Bass, Liquid DnB,
  Neurofunk, Jungle, Halftime, UK Garage, 2-Step, Speed Garage, Bassline

A new style sets BPM and swing to its own values and re-rolls everything (UNDO takes it back). **KEY Auto** takes the
key from the sample; setting a key by hand re-rolls chords, bass, melody and pads.

**Pads (1–64):** 16 pads on the panel (laid out like on the MPC: 1–4 in the bottom row, 13–16 at the top),
below them **Banks A–D** (click selects; a bank without chops is shown faded). Each pad is one chop of the sample,
labelled with the detected chord (red = set by hand, HIT = no pitch; long chord names get smaller so they fit on the
pad). **Click** plays the pad. **Right-click:** Lock (stays put on NEW and MUTATE), Reverse, Pitch (−12 to +12) and
Chord (as detected, none, or by hand). At the bottom of the pad: L = Lock, R = Reverse, pitch.
Playable via MIDI (right-click › MIDI input; C1 = pad 1 up to pad 64, with velocity; the banks don't change anything
on the controller).

**CHOP:**
- **MODE:** Transient (cut at the hits) or Equal (equal-length slices). Changing it re-slices. Transient spreads its
  cuts over the whole sample and also finds soft attacks; right-click › *Transient detection › Old* gives the old way
  (only the strongest hits, wherever they are) to compare.
  Every transient cut sits right before its hit (on the quietest point just ahead), so no chop starts with its hit
  bitten off; every chop fades out over its last 5 ms (SAVE too), so nothing clicks.
- **PAT** (the dark red field next to MODE): the kind of chop pattern. **AUTO** (the style chooses),
  **ORDER** (the chops as in the sample, each as long as it is), **STABS** (short hits on a rhythm), **CALL+RESP**
  (bars 1 and 3 call, bars 2 and 4 answer with other chops), **HOLD** (a few long chops, a chord per bar), **MELODY**
  (one chop plays a little tune in the key), **HALF ORIG** (one bar as in the sample, the next turned round),
  **SPARSE** (one or two chops a bar, room for the voice). Changing it re-rolls only the chop track. Every style has
  chop rhythms of its own (boom bap off the beat, trap sparse and long, soul chop quick changes, lo-fi calm, funk 16th
  syncopation, drill 3-3-2 …) and likes other kinds. The chops follow the style's chord progression: per bar the
  chops whose detected chord fits are chosen (pitched to fit in styles that pitch); stabs take chops with a clear
  chord before bare little fragments.
- **CHOPS** (replaces DUST): how many chops, 4 to 64 (default 16). When the knob stops moving for a moment,
  the sample is re-sliced (like a new MODE: the chop pattern is re-rolled). If Transient finds fewer hits, the longest
  slices are halved; whatever is still missing stays empty (the display shows the count).
- **MUTATE:** how much of the chop track changes every four bars (0 = fixed).
- **PITCH:** all chops together, in semitones, and with them bass, melody and pads (since 2.26.0; also in the MIDI export). (DUST is gone: vinyl, bits and dust live in GENRA CHOP FX.)
- **MOVE:** shifts the start of the chop you last tapped (mouse or MIDI) by ±250 ms and snaps to the nearest zero
  crossing. The chop before it ends where the moved one begins. In the waveform window the chop gets a yellow frame;
  the knob always shows the value of the tapped pad. UNDO takes back one turn. A new sample or a new MODE resets all
  shifts to 0. Hold Ctrl for finer steps.
- **LOAD SAMPLE** (yellow, to the right of the waveform window): load a WAV (Windows dialog, opens in the root folder:
  right-click › Sample root folder). Or drag the WAV file onto the module. The analysis runs in the background: chops,
  a chord per chop, key. Without a sample the display shows the last step (read, analysed, handed over, in use) or the
  error; the same is written to Rack's `log.txt`.
- **Cut by hand in the waveform window**: **drag a chop line** to move that cut (it snaps to the quietest
  point nearby, so it does not click; while dragging a yellow line shows "CHOP n"); **double-click on a line** = that
  chop goes (it merges into the one before); **double-click elsewhere** = a new chop there (up to 64). Chords and key
  are found anew, the pattern keeps playing (its pad numbers follow when a chop goes or comes). **UNDO** takes an edit
  back. With WARP the original is cut along, so warping again keeps the edit. Turning CHOPS cuts the sample fresh
  (the edits go). Without a sample a click in the window loads one; with a sample a click no longer loads (use LOAD
  SAMPLE).
- **Follow:** the instruments of the package and of GENRA Instruments (SCHLAG, DRUM-X, GENRA MONO, FUNKE, SCHMELZ,
  GRUND, K-WASUB …) follow GENRA CHOP without cables: right-click on the instrument › Follow › the track. They get drums,
  bass, melody, pads, clock and reset.
- **SAMPLE** (bottom left of the waveform window, lined up with STOP / PLAY below): plays the whole sample
  (as it sounds after WARP), a yellow line runs along in the waveform window; press again = stop.
- **WARP** (the strip below the waveform window): fits the sample to the tempo of the beat (only the
  sample, not the break). **WARP** switches it on / off. **Mode:** AUTO (chooses by itself: many tonal chops = TONE,
  otherwise BEATS), **BEATS** (each chop stays unchanged and just moves to its new position: punchy, no artefacts;
  like Ableton's "Beats"), **TONE** (real time-stretching, pitch is kept). The display shows "87 > 92 BPM" (detected
  tempo > tempo of the beat); **x2** and **/2** correct the detected tempo if it was found at half or double speed.
  Top right in the waveform window, **RUBBER | SIGNAL**: which stretcher TONE uses (Rubber Band R3: best quality, about
  1 s of computation for a 6 s sample; Signalsmith Stretch: faster). If BPM changes, the sample is re-warped after a
  short pause (in the background; the chops and the pattern stay).
- **LOOP** (right in the WARP strip): the whole sample plays as a loop in time instead of the chop
  pattern. It starts with PLAY on bar 1 and starts again every LOOP length; its speed always fits that length
  exactly, so it never drifts away from the beat. Switching LOOP on also switches WARP on. The field next to it: the
  length, **AUTO** (from the sample's length at the tempo playing, 1, 2, 4, 8 or 16 bars) or set by hand. The chop
  pattern rests while LOOP is on (cleanly: chops still ringing or already queued go quiet too), the pads
  can still be played on top. pressed while the beat plays, LOOP comes in (or goes) with the end of the
  pattern; until then the button blinks. LOOP is stored with the pattern: the page SONG
  keeps it per pad, so one part can loop and the next one chop. The waveform window shows "LOOP 4 BARS" and a
  line where the loop is.
- **REC:** what you play on the pads (mouse or MIDI) lands on the next step of the chop track (one UNDO step per
  recording).
- **CLEAR:** short press = the whole chop pattern empty (sample, chops and the other tracks stay). **Hold CLEAR and
  tap pads** = delete only the hits of those pads. Both can be undone with UNDO, even while the beat is running.
- **LOCK:** locks the chords of the four bars (NEW re-rolls everything else).
- **ROOT:** hold = root note of the key for comparison (through the chop output).
- **UNDO:** up to eight steps back (before every NEW, CLEAR, recording, MOVE turn, style and sample change).
- **SAVE:** saves the chops as WAV files into a folder (no file dialog; default
  `Documents/Chops from Genra/<date>_<sample>/`). Right-click: with the pads' pitch and reverse, or raw (default).
- **NEW ALL:** everything new (also via the NEW input). CHOPS and MOVE stay as set (5 chops stay 5). The chop track no longer has its own NEW: bass and melody follow
  the chops anyway.

**Tracks:** each has a field for the playing style, **DENS** (density), **NEW** and **CLEAR**: empties the
track, the chords stay; NEW or NEW ALL fills it again.
- **DRUMS:** the **groove** (instead of KIT / BREAK / BOTH): **STYLE** (as the style plays), **HALF**
  (half-time: snare on the 3, heavier), **DOUBLE** (double-time: kick and snare twice as fast, hats on 16ths),
  **LAID BACK** (snare and hats a little late), **DRUNK** (Dilla-like, everything a little off except the kick),
  **MINIMAL** (only kick, snare and hat), **BOUNCE** (heavy shuffle, ghost snares), **ROLLS** (trap hat rolls, a sparse
  kick), **BREAK** (breakbeat kick, ghost snares), **BUSY** (ghost kicks, percs, 16th hats), **4/4** (four on the
  floor). Changing it re-rolls the drums. **CHOP** = MIDI chop (repeat, stutter, skip,
  reverse beats). turning **DENS** to the right adds style-typical extras on
  voices the style leaves empty: rim ghosts, tambourine/shaker on PERC (syncopated for trap), open hats for funk and
  trap, clap on the snare, a tom fill at the end of bar 4. the **hi-hats** come early (from about 30–40 %:
  boom bap gets quiet ghost hats between the eighths, trap its 16ths and rolls sooner, an open hat into bar 1 more
  often); the **clap** only comes now and then (on bar 2 and / or 4, from about 80 %; styles with their own clap
  keep it); the **tambourine** is rarer and quieter (from about 75 %).
- **BASS:** FOLLOW (style, follows the chords of the chops), ROOT+5, WALK, 808, FUNK (G-funk), ROLLING (16ths round
  the offbeat), DRILL (808 with glides, bouncing), SUB (one long note per chord), OCTAVE (8ths root / octave). **OCT** instead of CHOP (no MIDI chop).
  DENS fully left: root notes only (at least two per bar); to the right, pickups before the snare, octave jumps, runs
  into the next chord and 16th ghosts are added. Root notes ring until just before the next one (East Coast stays
  short and punchy).
- **MELODY:** STAB, LEAD, ARP, RIFF; **CHOP** = MIDI chop. Where a chop comes in, the melody steps back.
- **HIRN** (a kind of its own on all five tracks, the chops too): plays what GENRA Hirn learned for this style (patterns you kept);
  without a HIRN in the rack, or before it knows any, as the style plays.
- **PADS:** SUSTAIN, STAB, SWELL (MOD output rises), PULSE (pumping 8ths), OFFBEAT (short chords on the "and"), STRUM
  (the tones one after another), GATE (a held chord cut in 16ths), LONG (one soft chord every two bars); **CHOP** =
  MIDI chop.

**Jacks:** CLK (16ths; 24 / 48 PPQN in the menu), RST, RUN, NEW. Drums: 8 triggers (voltage = velocity),
in the order **Kick, Snare, CH, OH, Clap, Rim, Tom, Perc**; CLK, RST, BAR (trigger on every downbeat). Bass and melody: V/OCT, GATE, VEL, ACC, SLIDE.
Pads: V/OCT and GATE poly 4, VEL, MOD. Chop L/R.

**Right-click:** load sample, **Receive the loop from KISTE** (the loop GENRA Kiste plays, copied into the patch's folder), chop folder, **Export MIDI** (the bars as BARS plays them: 4, bar 1 + bar 4, or bar 1; five tracks: drums on
channel 10 with GM notes, bass, melody, pads, chop with pad 1 = C1, pitch as pitch bend ±12, reverse as CC 20;
no file dialog, into the MIDI folder shared by all GENRA modules), MIDI input, clock resolution, MIDI control.

## MIDI control

- **Rack's MIDI-MAP:** every knob, button and field of all modules can be learned with Rack's own MIDI-MAP module
  (click the control while MIDI-MAP learns, then move the controller). A knob mapped to a field steps through the list
  and takes the entry after 0.3 s of rest; the pads and the song row of the page SONG can be learned too.
- **MAP-X CHOP:** up to four controllers with ready-made maps for GENRA CHOP (Akai MIDImix, Launchpad X, MPK mini,
  APC mini), LEARN for any other, Ableton Link. MAP-X CHOP also works with GENRA TECHNO (its own package first).
  The two Launchpad Minis: the right column is the page (STEPS, SPUREN, SONG, BREAK, **KISTE**). KISTE's page, from
  the bottom: PART ◀ ▶, NEXT, LOOP, BACK, KEEP, REVERSE, SPLIT STEMS · PADS 1–4 and MUTE of the four stems (only once
  split) · PADS 5–8, Follow KISTE LOOP / HARMONY / OFF, RECEIVE LOOP · BARS FOLLOW / 1 / 2 / 4 / PART, KILL LOW / MID /
  HIGH · SYNC and the tempo reading · FIND; the top two rows are free.
- **MIDI learn of its own** (GENRA CHOP): right-click the module › *MIDI control* › Controller 1–3, then right-click a
  control › *MIDI learn*. Absolute CC or endless encoders (auto-detected); stored per controller on this computer
  (`<Rack user folder>/Genra/chop-midi-map.json`); *Mappings*, *Export mappings*, *Import mappings…* in the menu. A note
  learned as a button no longer plays a chop pad.

## GRID: the grid editor (52 HP)

![GRID](../docs/readme/chop/grid.jpg)

Edits the pattern of GENRA CHOP note by note. **Connection:** place it directly to the left or right of GENRA CHOP
(LINK lights up green) or right-click › *Connect to…*.

- **TRACK:** DRUMS (grid, 8 voices), BASS, MEL, PADS (piano roll), CHOP (grid, as many rows as the sample has chops,
  at least 16, with chord). The black keys on the left of the piano roll are black.
- **VIEW:** BAR (first visible bar), ZOOM (1/2/4 bars), PITCH (note range of the piano roll, remembered per track),
  AUTO (view follows playback). Top right: **ALL / SCALE / USED** (which note rows) and **ONE / GHOST / ALL 5**
  (one track; the other pitched tracks faded behind it; all five as strips, click selects, double-click opens).
- **New in the shared GRID:** a **RATCHET** lane under VEL and CHANCE (rolls per step), **SOLO** per track, **NEW TRACK**
  (re-roll one track), a **lock** on tracks you edited, a **STEP** area with **ACCENT**, **SLIDE** and a RATCHET knob
  for the selected notes, and **SAVE TO PAD** (stores the pattern on the next free pad of the page SONG).
- **NOTES:** VEL, LEN, CHANCE for new notes. **SNAP** switches OFF / SCALE / CHORD (with Shift: snap the whole
  track). **FOLLOW:** edited bass, melody and pad notes move along with new chords.
- **EDIT:** UNDO, REDO (64 steps), COPY / PASTE BAR (first visible bar), CLEAR TRACK, GEN TRACK (track generative
  again), **REC** (notes from the MIDI input at the play position; right-click › MIDI input; if nothing
  is selected there, the GRID uses GENRA CHOP's MIDI input).
- **Grid (drums, chop):** click sets / deletes, drag paints / erases, mouse wheel = velocity. Clicking a row name
  selects the voice for the VEL/CHANCE lane.
- **Piano roll:** click sets a note (drag right = length), drag a note = move, right edge = length, double-click
  deletes. Scale notes are brighter, chord notes greenish, the chords are shown above.
- **Right-click on notes:** roll 2–4× (drums, chop), accent, slide, pitch and reverse (chop), velocity, chance,
  "only every 2nd pass", delete; **Track tools** (rotate, reverse, double / half speed, transpose,
  velocity random / equal).
- **Keys (mouse over the grid):** Shift + drag = box select, Ctrl + click = select / deselect, Ctrl+A / C / V / D,
  Del, arrows (Shift: octave / bar), Alt + ←/→ = nudge 1/24 step, Ctrl+Z / Ctrl+Y.
- **Own length and own swing:** drag the yellow end marker (per drum voice or per track, double-click = back to the
  loop); drag the swing fields on the right up/down (double-click = back to global).
- **Edited:** the first change to a track turns whatever DENS is currently showing into fixed notes. DENS then no
  longer affects that track and NEW ALL leaves it alone; GEN TRACK makes it generative again.
- **MIDI (right-click):** export (all tracks or only the selected one, no file dialog), import a MIDI file
  (tracks by name or channel: 10 drums, 1 bass, 2 melody, 3 pads, 4 chop).

## Page SONG: store patterns, build songs

![GENRA CHOP, page SONG](../docs/readme/chop/genra_chop_song.jpg)

The song arranger is built into GENRA CHOP: press **SONG** in the header (**MAIN** goes back). On SONG the 16 pads
become pattern pads (banks A–D), the LCD shows the song, the song list sits on the right with INSERT, DELETE, CLEAR,
CLR ALL, UNDO and MIDI, and VARIATION with MAKE SONG next to it. PLAY / STOP play the song on this page. One sample per
song: the pads store patterns, not samples.

- **PATTERNS:** 64 slots, banks **A–D** with 4 × 4 pads each. **Tapping an empty pad** stores what GENRA CHOP is
  currently playing (**GENRA 1**, **GENRA 2** … – each starts a family, with a bar at the top in its colour). Tapping
  a used pad selects it; in **PATT** mode it plays at the end of the current pattern (dashed = waiting, white =
  playing; immediately if GENRA CHOP is stopped). Right-click: name (type, Enter), part, insert into the song,
  *Overwrite with GENRA CHOP*, export as MIDI, delete. The pads can be learned with MIDI-MAP. The line below the pads shows the selected pad and messages.
- **VARIATION** (INTRO, VERSE, HOOK, BRIDGE, BREAK, OUTRO): makes a variant of the family's original (from the selected
  pad; if the running pattern isn't stored yet, it is stored first) on the next free pad (**HOOK 1**, **HOOK 2** …)
  and starts playing it. **Every press makes a new pattern** on the next free pad. Bass,
  melody and pads get new notes; drums and the chop track stay those of the original (only shaped by the part), the
  chords always stay.
  - **INTRO:** thinner drums (no toms/percussion, hats on 8ths, kick on 1 and 3), pads up front, thin melody;
    across the song row: first half without bass, melody and snare, first quarter also without kick.
  - **VERSE:** room for the vocal: chops quieter and slightly fewer, melody leaves gaps (DENS still applies).
  - **HOOK:** chop track fuller (empty beats repeat the previous chop), clap on the snare, fuller melody,
    louder pads.
  - **BRIDGE:** halftime (kick on the one and late in the bar, snare on three), every second chop reversed,
    long bass root notes.
  - **BREAK:** drums out except quiet hats (which are also missing in the first half of the row), the sample carries
    it; the bass changes with every press: long root notes, thinned out or gone; snare pickup at the end of the row.
  - **OUTRO:** thins out across the row (melody, then hats, then bass and snare), in the last bar only kick, chop,
    pads.
- **CLEAR | CLR ALL:** **CLEAR**, then tap a pad = that pad emptied (CLEAR lights red
  until a pad is tapped; pressing CLEAR again cancels). Press **CLEAR ALL** twice (blinks for 2.5 s after the first
  press) = all 64 pads emptied; the song list stays (its rows play nothing until the pads are filled again). **UNDO**
  brings both back.
- **SONG:** the song list (row: pattern, bars, F = transition at the end). Click selects, mouse wheel scrolls,
  right-click: bars, transition on/off, pattern = selected pad, up/down, duplicate, delete. At the bottom: bars and
  play time.
  A pad stores whether GENRA CHOP plays **LOOP** (a red **L** top right on the pad); right-click on a pad ›
  **LOOP** switches it for that pad. So a song can loop the sample in the intro and chop it in the verse.
  **Drag a pad into the list** to insert it there (a red line shows the spot), **drag a row** to move it.
  Long songs get a **scroll bar** on the right (click or drag); when dragging to the top or bottom edge the list
  scrolls by itself.
  **INS** inserts the selected pad after the selected row, **DEL** deletes the row, **UNDO** takes steps back (pads
  and list), **MIDI** writes the whole song as MIDI (no file dialog, one marker per row).
- **PATT | SONG:** the mode. **PLAY** in SONG plays from the selected row (if GENRA CHOP is already running: from the
  next bar), in PATT the selected pad. **STOP** halts, STOP twice = back to the start of the song. Right-click ›
  *Loop the song*.
- **MAKE SONG** builds a song from the family of the selected pad in the **FORM** next to it (AUTO = the style's
  form): existing variants are used, missing ones are built; the HOOK returns as the same one. Before every change of
  part MAKE SONG sets a transition. UNDO takes everything back in one step.

| Form | Styles with AUTO | Structure (bars) |
|---|---|---|
| BOOM BAP | Golden Age, East Coast, Jazz Rap, Dark NY, Soul Chop, Grimy Revival | INTRO 4 · VERSE 16 · HOOK 8 · VERSE 16 · HOOK 8 · BRIDGE 8 · HOOK 8 · OUTRO 4 |
| OLD SCHOOL | Electro Rap, Old School, Miami Bass | INTRO 8 · VERSE 16 · HOOK 4 · VERSE 16 · HOOK 4 · BREAK 8 · VERSE 16 · HOOK 4 · OUTRO 8 |
| WEST COAST | New Jack, G-Funk, West Coast Funk, Neptunes, Ratchet | INTRO 8 · VERSE 16 · HOOK 8 · VERSE 16 · HOOK 8 · BRIDGE 8 · HOOK 8 · OUTRO 8 |
| SOUTH · CRUNK | Memphis, Dirty South, Crunk, Snap | INTRO 8 · HOOK 8 · VERSE 16 · HOOK 8 · VERSE 16 · HOOK 8 · BREAK 4 · HOOK 8 · OUTRO 4 |
| TRAP · DRILL | Trap, Chicago Drill, UK Drill, Cloud Rap | INTRO 8 · HOOK 8 · VERSE 16 · HOOK 8 · VERSE 16 · BRIDGE 8 · HOOK 8 · OUTRO 4 |
| SHORT (2020s) | Rage, Plugg, Drift Phonk | INTRO 4 · HOOK 8 · VERSE 16 · HOOK 8 · OUTRO 4 |
| BEAT TAPE | Dilla Wonky, Abstract, Lo-Fi, Drumless | INTRO 4 · VERSE 8 · HOOK 8 · VERSE 8 · BREAK 4 · HOOK 8 · OUTRO 4 |

- **Transitions** (last bar of a row with F; plus a light fill every 8 bars in long VERSE and HOOK rows):
  **trap-like styles** (808, hat rolls) roll the hats into the next part; before the HOOK, 808 and kick stop on the
  last beat and the chop runs backwards into it as a riser. **Boom bap and the rest:** snare fill, tom fill or stop
  (only the sample on the last beat; before a BREAK always the stop).
- GENRA CHOP shows the part that is currently playing in its display.
- **Jacks** (on GENRA CHOP): ROW CV (0–10 V across the song list, from the next bar), PAD CV (0–10 V across the 64 pads,
  at the end of the pattern), NEXT / PREV (next / previous row or pad); outputs END (end of song) and ROW (every new
  row).
- **How it plays:** on the last 16th of every bar the song decides in the audio thread what the next bar is; a new row
  restarts the loop at step 1. So a hanging file dialog can't make a row come in late.

## FX: two effect buses for live playing (46 HP)

![FX](../docs/readme/chop/fx.jpg)

Modelled on the SP-404, in GENRA CHOP's retro look; the same code as GENRA TECHNO's FX. The tracks come in individually
and go out individually again (intended for WING-LINK with the Behringer WING: one fader per track), the effects sit on
their own returns. New in the shared FX: the areas **HALL** (TYPE, FREEZE, PRE, DAMP, WIDTH, SHIMMER) and **ECHO**
(TIME, PING-PONG, TONE, TAPE, DUCK, WIDTH) for the bus with reverb or echo, SCHLAG's **SEND A/B** on bus 1/2 without
cables, and the tempo from GENRA CHOP.

- **Inputs (8 sources):** IN L/R, KICK, SNR, CH, OH, BASS, MEL L/R, PADS L/R (for stereo: L only = mono to both).
  Above each source a **selector DRY / 1 / 2 / 1+2**: where it goes (click = next, mouse wheel, right-click = list).
  No level knobs: the mixing desk does the levels.
- **Outputs:** below each input its output. Plus **RET 1 L/R**, **RET 2 L/R** and **MIX L/R** (everything together).
  - An effect that **adds something** (echoes, reverb) leaves the source dry on its own output and puts only what it
    adds onto the return.
  - An effect that **changes the sound** (filter, vinyl, looper, stops …) crossfades the source from its own output
    over to the return on FX ON, and back again on FX OFF.
- **Header:** **IN** and **OUT** (level, up to +6 dB; above about 8 V the output soft-clips), **PRESET** (whole
  setups; the buses stay off until you play them), **ROUTE**: 1 > 2 (what bus 1 does goes on through bus 2; "1+2" then
  means: through both), 2 > 1, 1 + 2 (side by side).
- **BUS 1 / BUS 2:** the **effect field** (click = list in six groups, mouse wheel = scroll), **CTRL 1–3**, each with
  a small **OLED display** above it (as on the MPC X: what the knob does and its value), their CV jacks below.
  **FX ON:** tap = on / off, hold = only while held. A bus is selected by clicking its title (red line), its effect
  field, FX ON or one of its knobs.
- **Quick keys (8):** put their effect on the selected bus and switch it on (tap = stays on, hold = only while held).
  Right-click: which effect, back to the factory assignment. Factory: FILTER+DRIVE, RESONATOR, DELAY, ISOLATOR,
  LOOPER, STOPPER, VINYL, REVERB.
- **DJ pads (8):** act on **all outputs** while you hold them. Factory: ECHO OUT, STUTTER 1/4, 1/8, 1/16, TAPE STOP,
  BACKSPIN, LOW CUT, HIGH CUT. **Right-click:** any effect from the list, *Copy settings from BUS 1 / 2* (the bus's
  effect and CTRL positions), back to the factory pad.
- **DJ FILTER:** one knob for all outputs: left low-pass, right high-pass, centre = off.
- **Jacks at the bottom in two rows:** **CLK** (16ths; without a clock the tempo from the menu, default 90 BPM),
  **RST**, per bus **CV 1–3** (±5 V = ± half the knob travel), **ON** (gate) and **FX** (0–10 V across the effect
  list).
- **MIDI:** Rack's MIDI-MAP for every control; MIDI learn as on GENRA CHOP (right-click; controller in the module menu).

**The effects** (CTRL 1 · CTRL 2 · CTRL 3):

| Group | Effect | CTRL 1 · 2 · 3 |
|---|---|---|
| TEXTURE | VINYL SIM | NOISE (crackle, hiss) · WOW · AGE (thinner, duller) |
| | CASSETTE SIM | SAT · WOBBLE (wow and flutter) · TONE (duller, noise) |
| | LO-FI | BITS (16 down to 3) · RATE (sample rate down to 1/40) · TONE |
| | WOW & FLUTTER | DEPTH · RATE · MIX |
| | RADIO | BAND (300–3000 Hz) · WIDTH · DIRT (distortion, noise) |
| | DUST | CRACKLE · HISS · POPS (added to the signal) |
| | WARP | DEPTH · SPEED · MIX (warped record: one sag per revolution) |
| FILTER | FILTER+DRIVE | CUTOFF · RESO · DRIVE (low-pass) |
| | SUPER FILTER | CUTOFF · RESO · SWEEP (over one bar, in tempo) |
| | ISOLATOR | LOW · MID · HIGH (fully left = gone, centre = 0 dB, right up to +6 dB) |
| | RESONATOR | TUNE (C2–C4, root, fifth, octave) · RING · MIX |
| | TALK FILTER | VOWEL (A–E–I–O–U) · RESO · MIX |
| | AUTO WAH | SENS · RANGE · RESO |
| | LOW CUT · HIGH CUT | TIME (sweep from FX ON) · RANGE · RESO |
| DRIVE | SATURATOR | DRIVE · TONE · MIX |
| | FUZZ | FUZZ · TONE · LEVEL |
| | WAVEFOLDER | FOLD · BIAS · MIX |
| | COMPRESSOR | AMOUNT (threshold, ratio) · SPEED (right = pumps) · MIX (parallel) |
| | GATER | RATE (1/4–1/32) · DEPTH · SMOOTH |
| SPACE | DELAY · TAPE ECHO · PING PONG · REVERSE DELAY | TIME (1/32 to 1 bar, also triplet / dotted) · FEEDBACK · MIX |
| | REVERB | SIZE · TONE · MIX |
| MOD | CHORUS | RATE · DEPTH · MIX |
| | FLANGER · PHASER | RATE · DEPTH · FEEDBACK |
| | RING MOD | FREQ (20–2000 Hz) · WOBBLE · MIX |
| | TREMOLO / PAN | RATE · DEPTH · PAN (0 = tremolo, right = auto-pan) |
| | VIBRATO | RATE · DEPTH · MIX |
| PERFORM | LOOPER | LENGTH (1/32 to 1 bar, fully right FREEZE) · SPEED (×0.5 to ×2) · MIX |
| | SCATTER | AMOUNT · SLICE (1/16, 1/8, 1/4) · MIX: pieces of the last bar shuffled, some reversed |
| | STOPPER | PATTERN (8 rhythms) · DEPTH · SMOOTH: rhythmic stops |
| | TAPE STOP | TIME · CURVE · MIX: slows down to a standstill |
| | BACKSPIN | TIME · SPEED · MIX: record spun backwards |
| | TAPE START | TIME · CURVE · MIX: starts up from standstill, then live again |
| | DOWNER | TIME · DEPTH (down to −24 semitones) · MIX: slowly pulls down |
| | SUB OCTAVER | SUB · TONE · OCT (−1 or −2 octaves) |

- **LOOPER** as on the SP-404: from FX ON one pass runs live and is recorded at the same time, then it repeats;
  **FREEZE** holds a quarter of a second smoothly (two crossfaded heads). The stops and spins restart on every FX ON
  (also via a quick key).
- **Echoes and reverb ring out after FX OFF**; the other effects fade in and out smoothly in 8 ms; changing the effect
  crossfades in 5 ms.
- **CPU:** a bus that is off and silent sleeps (only the recording of the last few seconds for the looper and spins
  is computed). Only the selected effect is computed; filter coefficients only when a knob moves (checked every 16
  samples). The distortions use a cheaper smoothing (antiderivative anti-aliasing) instead of oversampling.
  In the test (48 kHz) a running effect costs less than 0.2 % of one CPU core (vinyl, reverb and saturator the most).
- **Without cables** (right-click): **Sound at IN from GENRA CHOP** (off, CHOP L/R, or CHOP + BREAK) and
  **Clock and reset from GENRA CHOP**; which GENRA CHOP (automatic: the only / first one). A cable in IN L/R, CLK or
  RST always wins. A yellow segment over the jack shows what comes without a cable.
- **Levels:** at their default settings the effects are about as loud as the dry signal (a level trim per
  effect, measured in `test/fx_test.cpp`); LOW CUT, TAPE STOP and BACKSPIN are quieter on purpose, echoes and reverb
  add on top. The presets "Spaced Out" and "Robot Talk" were tamed a little.

## BREAK: a drum break to load, mangle and perform (48 HP)

![BREAK](../docs/readme/chop/break.jpg)

A break (WAV) is cut at its hits (at most 16 chops), every chop gets a drum voice (kick, snare, CH, OH, clap, rim,
tom, perc, found from the sound: lows, brightness, decay, level), and it plays: on the drums of GENRA CHOP (or on the
eight trigger inputs), as a loop in time, or as its own pattern, mangled on the way. Without a break of your own it
plays its own: **GENRA FUNK BREAK** (two bars of funk at 96 BPM, made inside the module, free of anyone's rights).

**Connection:** next to GENRA CHOP (or next to GRID or FX sitting next to GENRA CHOP) it connects without cables (else
the only GENRA CHOP in the patch, or right-click › Connect to…). It then gets the drum hits, the step and the tempo;
NEW ALL and every change of part on the page SONG roll its pattern too (unless LOCK). A cable at CLK or at a
trigger input wins.

**Header:** **TUNE** (±12 semitones, plus the PITCH input in V/OCT), **DRIVE** (saturation on the mix), **LEVEL**.

**Display:** the break (name, chops, tempo; with WARP "96>92 BPM"), the way it plays and the mix, which chops play
kick, snare, CH and OH, the connection and the bar.

**PLAY:** **Hits** (every drum hit of GENRA CHOP or at a trigger input plays its voice's chop), **Loop** (the break
runs in time, 16th by 16th; the MANGLE knobs act on every step), **Chop** (a pattern of its own: the chops where they
sit in the break, bars 2 and 4 a little varied). **MIX:** **Layer with kit** (GENRA CHOP's triggers play on) or
**Replace kit** (where the break plays, GENRA CHOP's triggers stay silent; with Loop and Chop all of them).

**Waveform:** the break with the chop lines in their voices' colours, the yellow line shows what plays. **Click it**
(with a break loaded) and it opens **large over the panel**, always the original break (unwarped, so a cut stays on
the hit it is dropped on): drag a cut line to move it, double-click a line to remove
that chop, double-click beside one for a new chop (16 at most), **SNAP 1/16** puts cuts on the 16th grid of the break's
bars, **PLAY SLICE** plays the chop clicked last, **UNDO** takes back the last cut edit, the mouse wheel zooms (drag
the wave to move along). **X** or a click beside it closes it; the voices keep their chops. Below it:
**LOAD BREAK** (or drop the WAV onto the module), **Transient / Equal**, **WARP** (the break stretched to the tempo,
BEATS: every hit moves to its place), the tempo, **x2** and **/2**, **CHOPS** (4 to 16; when the knob rests a moment
the break is cut anew).

**Pads and voices:** 16 pads (1–8 at the bottom, 9–16 on top), each plays its chop; a coloured tag shows which voice
it plays for. **Assign a voice:** tap the voice's button (e.g. KICK), it lights up, then tap the pad with the chop.
Or **right-click a pad**: "Pad N plays" KICK / SNARE / CH / OH / CLAP / RIM / TOM / PERC / None (one pad per
voice: the voice leaves its old pad), and FREE 1–8 (which of the grid's FREE pads plays it). **Right-click on a voice:** mute (dark red), pick a chop from the list, all voices found again from the sound. Under
every voice its **level**.

**PATTERN:** **LOCK** (the pattern stays through NEW ALL and the song's parts; the NEW button here still rolls),
**UNDO** (up to 16 steps), **CLEAR** (pattern empty: Chop is silent, Hits and Loop play unmangled), **COPY** /
**PASTE** (also between two BREAK modules), **SAVE** (the chops as WAVs, their voice in the name, into the chop
folder). **ROLL** (hold, also at the ROLL input): repeats the last hit in time while held (pattern and hits rest
meanwhile); **RATE** next to it: 1/8, 1/8T, 1/16, 1/16T, 1/32, 1/32T, 1/64 (can be turned during the roll).

**MANGLE:** the pattern has dice for every step; the knobs say how much of it acts, live: **PITCH** (hits detuned:
−12, −7, −5, −3, +3, +5, +7, +12), **DECAY** (how long a chop rings, 10–100 %; in Loop it turns into a gate),
**STUTTER** (hits 2–4 times in their step, also at the STUT input), **SHUFFLE** (a hit swaps for a similar chop; in
Loop the step jumps whole beats; every bar's one stays). **NEW** rolls anew, **REVERSE** (on: single hits backwards).

**Slots A–D** (in the row under the waveform): four breaks. Click a slot to show it; LOAD BREAK (or a WAV dropped on
the module) loads into it, right-click empties it. The waveform, the pads and the voices are the shown slot's. With more
than one slot in use, all of them are warped to the tempo (x2 and /2 per slot). **STRETCH / SLICE** (next to WARP, per
slot): SLICE is not stretched, only its hits are moved (gaps when the tempo is slower).

**PERFORM:**
- **Gestures** (hold; since 2.43.0 ten): **REPEAT** and **REARRANGE** each play one of eight patterns (their field picks it:
  REPEAT straight, triplet, faster, slower, fade, up, down, pan; REARRANGE mirror, bounce, halves, threes, snares, kicks, skip, scatter), **TAPE STOP** (its field: how
  long until it stands, 1/2 BEAT … 2 BARS), **LOOP** (the last bit once more and again, its length in its field), **REVERSE**
  (every beat the beat before it, backwards), **HALFTIME** (half as fast), **GATE** (in ROLL's RATE), **LP** and **HP** (the lows
  or the highs stay), **TUNE** (the pitch falls, down to an octave). LP, HP and TUNE follow the finger's pressure; without pressure they go all the way in a bar.
  They start on the next 16th (right-click › *Gestures at once*); several held chain in the order pressed.
- **MORPH:** left: only the break shown; right: every step can come from any slot (the slot per step stays until NEW).
- **AUTO-CUT:** a layer over the pattern that cuts in on some steps (jumps, stutters, reverses, repeats); 0 = off.
- **PUNCH:** every hit shorter, with a short fade. **SNARE VARY:** stutters and rolls of a snare (or clap) take other snares
  of the break, as a drummer would.
- **PRINT:** records the next bars from bar 1 (as many as the break has, 1–4), saves them as a WAV in the chop folder and
  loads them into a free slot (all used: the one after the shown one). Press again to cancel.
- **The grid** (right-click › *MIDI input*, or MAP-X CHOP's Launchpad X Custom 3 / APC mini page 2), from the bottom
  left, 8 per row (own MIDI input): notes 36–43 the voices KICK, SNARE, RIM, CLAP, CH, OH, TOM, PERC (each plays its
  chop, velocity), 44–51 REPEAT's eight patterns (held), 52–59 REVERSE, HALFTIME, GATE, LOOP, TAPE STOP, LP, HP, TUNE (held, velocity and polyphonic aftertouch = how far), 60–67 slots A–D,
  PRINT, SNARE VARY, NEW, LOCK, 68–75 ROLL (held), UNDO, WARP, x2, /2, STRETCH/SLICE, LOOP FIX, REVERSE, 76–82 ROLL's
  RATE, 84–91 AUTO-CUT 0–7, 92–99 MORPH 1–8.

**Jacks:** CLK (16ths), RST; eight trigger inputs (voltage = velocity; without a cable GENRA CHOP's drums); PITCH
(V/OCT), STUT (gate), ROLL (gate), NEW (trigger). Eight outputs, one voice per jack (mono), and MIX L/R. For GENRA
CHOP FX without cables: "Sound at IN from GENRA CHOP › CHOP + BREAK" takes the break along. PERFORM: **MORPH**, **CUT**
(CV, ±5 V = ± half the knob), **GEST** (held while the voltage stays: 1 V REPEAT, 2 REARRANGE, 3 REVERSE, 4 TAPE STOP, 5 HALFTIME, 6 GATE, 7 LOOP, 8 LP, 9 HP, 10 TUNE).

## SCHLAG, SPLITTER, BEBEN, GENRA MONO, FUNKE, SCHMELZ: the instruments

| | |
|---|---|
| ![SCHLAG](../docs/readme/chop/schlag.jpg) | **SCHLAG** – sample drum machine after the Polyend Play: 8 tracks with a WAV folder each, RANDOM rolls a sample per step, 4 knobs per track with 18 functions, SEND A/B to FX without cables. |
| ![SPLITTER](../docs/readme/chop/splitter.jpg) | **SPLITTER** – fractal drums without samples, after the idea of the app Fractal Bits: every sound of its 8 voices is computed from a Julia set, whose picture is on the panel. Click the big fractal for a new set (LOCK keeps a voice; UNDO goes back), a voice's fractal for a new sound for that voice. ROLE keeps every voice in its role, FREE lets anything out. 4 knobs per voice with 13 functions, presets, SAVE WAV writes the set as 8 WAV files (right-click: the folder). |

**SCHLAG DRAW** (expander, put it right next to SCHLAG, on its right; no cables): a grid of SCHLAG's 8 tracks ×
16 steps (LEN 1, 2 or 4 bars; BAR 1–4 shows a bar, FOLLOW goes with the bar playing) to draw hits of your own that
SCHLAG plays with the GENRA CHOP's pattern. Per row **ADD** (as well) or **ONLY** (instead of the GENRA CHOP's hits),
**M** mutes the drawn hits. The GENRA CHOP's hits show in grey (GENRA button): click one to select it, click again to
switch it off (click once more: back on); turn a knob while it is selected and it plays with values of its own.
**GRAB** takes the hits heard into the drawing and sets those rows to ONLY. Click an empty step: a new hit; click the
selected hit: away; mouse wheel: its VEL. Knobs **VEL, CHANCE, TUNE (±12), DECAY (× SCHLAG's), REPEAT (1–4 in the
step)** for the selected hit (or the next ones drawn), **SWING** (middle: as the GENRA CHOP, measured from its hits).
COPY BAR / PASTE, CLEAR ROW (the selected row; click a row's name), UNDO, CLEAR ALL. Inputs CLEAR, BAR (next bar on
the screen), VEL (0–10 V: level of the drawn hits); outputs TRIG and VEL (poly 8) of the drawn hits.
| | **BEBEN** – bass synth with three layers: SUB (sine, 808, triangle, square sub, clean FM), BODY (analog, reese, acid, upright, e-bass, pick, slap) and TOP (FM growl, wavetable, wobble, formant, noise, hoover); filter with eight models and its own envelope, LFO with three targets, four FX slots, MONO / LEGATO / POLY (4 voices), SUB out. |
| ![GENRA MONO](../docs/readme/chop/mono.jpg) | **GENRA MONO** – monophonic bass synth after the Moog Minitaur: two morphing oscillators, eight filter models, two ADSRs, LFO. |
| ![FUNKE](../docs/readme/chop/funke.jpg) | **FUNKE** – melody voice: 8 models (Rhodes, organ, bell, marimba, pluck, square, saw lead, flute), glide, vibrato, lo-fi, echo, reverb. |
| ![SCHMELZ](../docs/readme/chop/schmelz.jpg) | **SCHMELZ** – string machine of the 70s/80s with a polyphonic solo section, animate, phaser and reverb. |

They follow GENRA CHOP without cables (right-click › Follow › the track) and have a subtle track colour in the retro
look: drums blue-violet, bass green, melody turquoise, pads pink.

## MAP-X CHOP

![MAP-X](../docs/readme/chop/mapx.jpg)

MIDI mapper for up to **five controllers at once** (16 HP). Each place has DEVICE (any MIDI input), MAP (AUTO from the
device's name, FREE, or a ready-made map) and LIGHT (sends the states back to the pads; its menu shows the output, or choose one). Ready-made maps for GENRA CHOP
and GENRA TECHNO (it finds both, its own package first):
- **Akai MIDImix** (factory settings).
- **Novation Launchpad X**: Custom 1 tracks (**channel 6**, since 2.25.0), Custom 2 song (channel 2), **Custom 3 BREAK
  PERFORM** (channel 1, notes 11–88 as in Programmer mode; each pad with a fixed colour of its own, **green = active**:
  the slot chosen, gestures held, the pad playing, RATE, AUTO-CUT, MORPH …), **Custom 4 a step sequencer for SCHLAG DRAW** (channel 4; 8 drum rows
  KICK at the top … PERC × 8 steps, steps 1–8 / 9–16 follow the bar; the pads light with the hits and a running light).
  Custom pages only know off and on (their own colour / their "on colour"); Novation's lighting page shows the colours
  sent, but it pulls the Launchpad back to itself with every light, so it is not used. Note mode listens on channel 1
  by default: set it elsewhere (hold Note, the two bottom rows are channels 1–16; e.g. 16).
- **Akai MPK mini MK3:** knobs CC 70–77 or 21–28 = SCHLAG RANDOM per track; the pads play SCHLAG through its own MIDI input.
- **Akai APC mini mk2** (in its normal session mode): the 8×8 pads are Custom 1 of the Launchpad, with colours; the
  square top right holds the six part keys, seven FX DJ pads and MAKE SONG. **The top button on the right switches to
  page 2: the BREAK PERFORM grid** (as on the Launchpad's Custom 3, with colours; the button lights on page 2), **the
  second one page 3: SCHLAG DRAW's steps** (as on the Launchpad's Custom 4: KICK at the top … PERC, the half of the bar
  that plays; a pad sets or clears a hit). Pressing the lit button again: page 1. The 9 faders, the 8 buttons below and
  the other 6 on the right are free for LEARN.

- **TheoryBoard** (Irijule THY333) with the firmware **TBOSS + GENRA mode** (fork, folder `genra-theoryboard` in
  Camillowup/testmodulesvcv). Hold **C + 5** (the first root button and the first mode button) at the board: GENRA mode on, again: TBOSS as usual. MAP-X takes the board's playing
  port by itself. The pads' four outer columns are the same on every page: left NEW, MUTE, LOCK, CLEAR of drums, bass, melody, pads;
  right INTRO VERSE HOOK BRIDGE · BREAK OUTRO PATT ◀ ▶ · HIRN SUGGEST UNDO LIKE SKIP · NEW ALL, LOCK ALL, MAIN/SONG, REC. The
  root buttons pick the page: **C STEPS** (four drums × 16 steps, SCHLAG DRAW's or without it GENRA CHOP's own; at the right the
  drums, BAR 1–4, DRUMS UP/DOWN, FOLLOW, LEN; M1–M7 COPY, PASTE, GRAB, CLEAR ALL, ADD/ONLY, MUTE ROW, CLEAR ROW), **C# SPUREN**
  (chop track, WARP, FX, the chops 1–32), **D SONG**, **D# BREAK**, **E KISTE**, **F SPIELEN** (left the bass, right the melody,
  only the key's notes, a row an octave; REC records them into the pattern; M1–M4 octaves, M5 add / replace, M6 SAVE TO PATT).
  U1–U3 PLAY, STOP, UNDO. The middle: ▲ ▼ BPM, ◀ ▶ what the display shows, NEW/MUTE/LOCK CHOP, LOCK CHORDS, WARP /2 · WARP · x2,
  seven FX (held). The display names what a button did.

Any other controller works on a FREE place: **LEARN**, move a control, click a parameter (or the other way round).
CLEAR, UNDO and the four MODE lamps (ONCE, TOGGLE, HOLD, STEP) as before. **MAPS › SAVE / LOAD** keeps your own
mappings in a file for other patches; **SYNC** reconnects all controllers (and SCHLAG's and GRID's MIDI inputs). Right-click › **Show map**: a window with a
tab per place, the controller as a picture with what each control does (own mappings live, the control pressed lights
up, the CHOP or TECHNO map), and SAVE PICTURE (SVG).

**LINK** (at the bottom): Ableton Link. LINK ON joins Live and other Link apps on the network; the main module's BPM
follows (and turning BPM in the rack changes it for all), START ON also starts and stops together, BAR = 1/2/4/8 is the
quantum. The little screen shows the peers, the tempo and the beat. No cables. Ableton Link is GPL-2.0-or-later
(see `licenses/`).

## BLANK CHOP

![BLANK](../docs/readme/chop/blank.jpg)

A blank panel in the retro look. **Drag its left or right edge** for 2, 3 or 4 HP. **Double-click** the middle to type
its name (right-click › Name works too); long names get smaller. **Click or turn the mouse wheel on the block** at the
bottom for the next colour: red, drums, bass, melody, pads, orange, light blue, yellow, grey, white. A track colour
**blinks** the block with that track of GENRA CHOP (orange: the chop track); the other colours stay lit. Right-click:
Hide name, Blink with its track, Width. Copy name and colour to another BLANK with right-click › Preset › Copy / Paste.

## KISTE: the crate digger (51 HP)

**KISTE** – a crate digger for VCV Rack in GENRA CHOP's look (51 HP; right-click › Look: Auto / Light / Dark). Press NEXT and KISTE pulls a record, finds a good
loop of 1, 2 or 4 bars (or a whole part of the song) and plays it in time. Inspired by the plugin DIG by Ramzoid.

![KISTE](docs/panels/kiste.png)

**With GENRA CHOP:** right-click GENRA CHOP › **Receive the loop from KISTE** loads the loop KISTE plays as the sample
(the record's tempo, its stems as mixed, e.g. without drums), or **Follow KISTE**: *LOOP + HARMONY* (each new loop from
KISTE as the sample, cut and analysed anew) or *HARMONY* (only KISTE's key: bass, melody and pads anew at each new
loop, your chops stay). KISTE came from the plugin GENRA Test (GENRA Kiste) on 16 Dec 2026: patches with the old KISTE
need it taken from GENRA CHOP; its settings, folder indexes and the stem model (Rack user folder `GenraKiste/`) stay.

### Crates
- **ARCHIVE** – the Internet Archive (public search and downloads, no login). Right-click › *Online search* turns it off.
- **LOCAL** – your own music folder (right-click › *Local folder*). It is scanned once in the background; a scan that
  stopped goes on where it was. Genre and year come from the MP3 tags (ID3), else from folder and file names. Each
  folder keeps its own index, so switching back to one chosen before needs no scan. **FOLDER** (in SEARCH) picks a part
  of it, as deep as your folders go (e.g. `Hip-Hop` › `USA` › an artist › an album; each level with *All of …* on
  top), without a new scan.
- **One folder only:** right-click › *Dig only in a folder …* (or the FOLDER menu): any folder, e.g. one album; KISTE
  digs only there and does not add it to the index. *Back to the whole crate* (or any FOLDER entry) ends it.
- **Drop a song** (MP3, WAV, FLAC) on KISTE: it plays exactly that song at once (as NEXT). Drop a folder: KISTE digs
  only there.
- **BOTH** – either; if one finds nothing, the other.
- Nothing matches GENRE and DECADE: the filter opens (first the decade, then the genre) and the display says so.
- The next record is fetched in the background, so NEXT is quick. **KEEP** copies the record into the keep folder
  (default `D:\Samples\KISTE`); kept records count as part of LOCAL (not the WAV loops in `Loops`).

### Panel
- **Display** – on top the loop (its wave, or the four stems, with the chords and the play line; to look at), below the
  whole record with its parts as tiles (A, B, C …; the one playing lit) and the loop's place. **Click in the record**:
  the loop there, with BARS = PART the part clicked. **◀ ▶** (bottom right, left of BEAT / BAR): PART back / on, also
  for MIDI-MAP and MAP-X.
- **DIG** – NEXT (new record), LOOP (another place in the same record), BACK (one step back), KEEP.
  **POSITION** moves the loop through the song, its length kept (on beats or bars: the BEAT / BAR button in the
  display; with PART from part to part). **BARS**: FOLLOW / 1 / 2 / 4 / PART (a whole part of the song: verse,
  chorus …). **REVERSE** plays it backwards. **FIND**: GROOVE (drums with music), BREAK (drums, little music), MUSIC
  (little or no drums), ANY, VOCAL (singing; rough), NO DRUMS (none at all), BASS (the bass in front). The tempo
  reading **AUTO / ½ / 1× / ×2**: the record in half or double time; AUTO takes the one nearer the tempo playing, so
  big stretches are avoided.
- **SEARCH** – GENRE, DECADE, FOLDER, SOURCE, RARE (well known … the deep end).
- **PADS** – 8 pads keep loops. An empty pad keeps the loop playing, a full one plays its loop (from the next beat,
  in time). Right-click a pad: keep the loop playing there instead, save its loop as WAV (raw: the record's tempo, no
  effects; as heard: the tempo now with EQ, COLOR, VINYL) into `KEEP\Loops`, clear it. The pads are saved with the patch.
  Right-click the module › *Clear all pads*.
- **STEMS** – DRUMS, BASS, VOCAL, OTHER: a level knob and MUTE each. Turning one (or right-click › *Split this loop
  now*) splits the loop playing with Demucs v4 (fine-tuned) in the background; the display shows the progress, then the
  loop as four lanes. The model (~340 MB) is downloaded once: right-click › *Download the stem model*. Split loops stay
  for BACK (the last 10) and on the pads (with the patch). Right-click a MUTE: save that stem as WAV; the module: all
  four (`KEEP\Stems`). Splitting uses all cores but one (the four models side by side, each model's pieces in
  threads).
- **EQ** – a DJ isolator: LOW / MID / HIGH (left: gone, middle: flat, right: +6 dB) with KILL buttons and gate inputs.
- **COLOR** – FILTER (DJ: left low pass, right high pass, middle off), DRIVE (tape), CRUSH (MPC60 … SP-1200 … broken),
  PUNCH (compressor).
- **TEMPO · PLAY** – the SYNC tabs: STRETCH (tempo changes, pitch stays), REPITCH (like a record player), SLICE (each
  16th starts in place), FREE (the record's own tempo). PITCH (semitones), START (fine, ±1 beat), VINYL, LEVEL.

### Display
The whole record with its parts as coloured blocks (alike parts share a letter; `?` marks the guessed chorus) and the
loop's place; under it the loop with its bars and chords. On the right: artist, title, year, genre, source, the tempo,
the key and which loop or part plays.

**Click** in the whole record: the loop jumps there (on bars; BEAT: on beats); with BARS = PART the part clicked
plays. POSITION goes back to the middle.

### Time
- Right-click › **Follow GENRA**: tempo, BARS and start/stop from GENRA CHOP or GENRA TECHNO, without cables.
- Else the **CLOCK** input (16ths, as GENRA's clock) with RESET; else the record's own tempo.
- **GATE**: the loop is heard while the gate is high and keeps running in time. **RETRIG** starts the loop again
  (right-click: at once, on the next beat, on the next bar). **VEL**: level.
- Changing BARS, FIND, POSITION or the tempo reading: the same record, cut again from the next beat.

### Jacks
In: PAD 1–8 (play a full pad), GATE, VEL, CLOCK, RESET, RETRIG, NEXT, LOOP, POS (±5 V: POSITION's range), START,
PITCH (1 V/oct),
K LOW / K MID / K HIGH (kill gates), M DRUM / M BASS / M VOX / M OTH (stem mute gates). Out: DRUMS, BASS, VOCAL,
OTHER (each stem; stereo as 2 channels), L, R.

## Not in yet (to-do list)


## Technical notes

- `src/hh/Core.*`: the generator (four bars of 16 steps, five tracks; DENS and MIDI chop are computed live from the
  base), `src/hh/Styles.cpp`: the 70 styles, `src/hh/Chop.*`: WAV read/write, slicing (spectral flux),
  12-tone fingerprint per chop, chords (template matching), key (Krumhansl profiles). Testable without Rack:
  `test/hh_test.cpp` (runs as part of the build).
- `src/hh/Song.*`: parts, song forms, progression across the row and transitions (also in the test).
- `src/GenraChopModule.hpp`: the module (with the exchange interface for GRID), `src/GenraChop.cpp`: its panel,
  `src/ChopAblauf.cpp`: the page SONG, `src/ChopUI.hpp`: shared look, `src/MidiLearn.hpp`: MIDI learn, `src/Export.*`:
  MIDI file (whole songs too) and folders.
- Shared with GENRA TECHNO (`../shared/src`): GRID (`gridx/`, host `src/GridHost.cpp`), FX (`fxx/`, the 39 effects,
  host `src/FxHost.cpp`; tested without Rack in `test/fx_test.cpp`), SCHLAG, SPLITTER, BEBEN (`beben/`; click test
  `test/beben_click_test.cpp`), GENRA MONO, FUNKE, SCHMELZ, MAP-X; compiled here through `src/shared_*.cpp` with `GENRA_LOOK=1` (the retro look).
- `src/warp/Stretch.*`: WARP with Rubber Band (R3) or Signalsmith Stretch, both unmodified in `dep/`; origin and
  licenses in `licenses/` (Rubber Band GPL-2.0-or-later, Signalsmith MIT). Tempo detection in `src/hh/Chop.*`
  (`findTempo`, in the test).
- `tools/chop_panel.py` writes `res/GenraChop.svg`, the knobs and `src/GenraChopLayout.hpp`; checks that no text
  overlaps.
- BREAK: `src/hh/Break.*` (pattern and dice, voices from the sound, its own break; in the test),
  `src/ChopBreak.cpp` (module and panel); `tools/break_panel.py` writes `res/ChopBreak.svg` and
  `src/ChopBreakLayout.hpp`.
- The dark mode: `../shared/src/core/Look.hpp` (the menu, the switch of the SVGs) and `palette::toLook`
  (`../shared/src/core/Palette.hpp`); the dark panels in `res/dark/` (`../tools/panels/dark.py`).
