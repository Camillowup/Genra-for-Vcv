# GENRA NEON PUNK

Plugin **GENRA Neon Punk** (slug `GenraNeon`, version **2.3.0**), part of the repo
[Genra-for-Vcv](https://github.com/Camillowup/Genra-for-Vcv).

| | | |
|---|---|---|
| ![WELLE](docs/panels/welle.png) | ![NEBEL](docs/panels/nebel.png) | ![WOGE](docs/panels/woge.png) |
| ![PULS](docs/panels/puls.png) | ![GLAS](docs/panels/glas.png) | ![FLUT](docs/panels/flut.png) |
| ![KEHLE](docs/panels/kehle.png) | | |

The neon modules of the GENRA family for VCV Rack (brand **Genra**), in their own look: **NEON-TERRAIN** – dark violet
glass, pink to cyan neon, a glitch title, knobs with glowing value arcs, hexagon jacks in coloured groups. All labels and
menus are in English; the module names stay German.

| Module | What it is |
| --- | --- |
| **WELLE** (34 HP) | Wavetable synth. The table is a neon mountain range on the display; the frame that plays is its glowing ridge. |
| **NEBEL** (35 HP) | Cluster universe. Every note becomes a cloud of up to 8 voices; the display is a galaxy, the voices its stars. |
| **WOGE** (44 HP) | Scanned synthesis. A string of masses moves slowly; a scan head reads its shape as the wave. |
| **PULS** (44 HP) | Pulsar synthesis. A train of pulses with two formants: a rhythm when slow, a tone when fast. |
| **GLAS** (44 HP) | ANS synthesizer. Paint on the glass with the mouse; a head plays the picture in time. |
| **FLUT** (44 HP) | Tidal drone. Up to six voices on the chord, breathing with a slow tide. |
| **KEHLE** (24 HP) | Vocoder. Your voice into MOD, a synth into CAR or the built-in carrier; a little figure sings along. |

All follow **GENRA TECHNO** and **GENRA CHOP** without cables (right-click › Follow; presets change with the genre),
take MIDI-MAP on every knob, button, field and the preset field, and have many CV inputs (no built-in LFO: patch one).
Below, “GENRA” means the GENRA TECHNO or GENRA CHOP the module follows.

## Installing

Download the file for your system from [**Releases**](https://github.com/Camillowup/Genra-for-Vcv/releases)
(tags `GenraNeon-v…`): `GenraNeon-2.x.x-win-x64.vcvplugin` (Windows), `…-lin-x64` (Linux), `…-mac-arm64` (Mac with
Apple chip) or `…-mac-x64` (Mac with Intel). Put it into the plugins folder of the Rack user folder (Rack › Help ›
Open user folder, then `plugins-<system>`) and restart Rack. Windows is tested; Linux and Mac are built but not tested
yet. Development builds: under **Actions**, the green run of *Build GENRA Neon Punk*, artifacts `neon-windows`,
`neon-linux`, `neon-mac-arm64`, `neon-mac-x64`.

## WELLE

- **Two oscillators.** The FOLDER/TABLE field picks a folder and a table; **TABLE** turns through the tables of the
  folder (it stops at the end), **POSITION** through the frames of the table, **WARP** bends the phase or the wave
  (BEND, SYNC, PWM, MIRROR, FOLD, CRUSH). OSC A has OCT, OSC B TUNE.
- **32 built-in tables** in five folders: BASIC, DIGITAL, VOCAL, TECHNO (ACID, STAB, DUB CHORD, REESE, HOOVER, RAVE
  ORGAN, METALLIC, INDUSTRIAL), TEXTURE. Each has 64 frames and band-limited copies, so high notes do not alias.
- **Your own wavetables:** SET ROOT FOLDER … once (a Windows folder window), then every folder below it with WAV files
  shows up in the field (sub folders too). LOAD WAV … picks a single file. Common wavetable WAVs work (frames of 2048
  samples one after the other, 16/24/32-bit or float; a `clm ` chunk with another frame size is read).
- **FILTER:** GENRA's eight filter models, CUTOFF, RES, ENV, DRIVE, KEY, F.ATK, F.DEC.
- **MOTION / FX:** SCAN moves the position in time (RATE: 8 bars … 1/32, with CLOCK or GENRA), P.ENV with the filter
  envelope; CHORUS, ping-pong DELAY (time in the context menu), REVERB.
- **MIX:** A / B, SUB, UNISON (1–7), SPREAD. **VOICE:** POLY / MONO / LEGATO, GLIDE (on GENRA's SLIDE), ACCENT.
- **MUTATE** makes new tables for A and B from the building blocks, **FREEZE** holds the frame, **UNDO** takes back the
  last MUTATE / INIT, **INIT** goes back to a plain sound. MUTATE and FREEZE have trigger inputs.
- **LEVEL** sets the output (not part of the presets). Outputs: ENV, MOTION (±5 V), L, R.

## NEBEL

- **GENERATOR:** WAVETABLE, ANALOG, ADDITIVE, MODAL, STRING – TIMBRE, MORPH, OCT.
- **CLUSTER:** the chord (MINOR 9 … WHOLE TONE, CHAOS), SPREAD over the octaves, VOICES (1–8), DETUNE, CHAOS, DRIFT,
  STRUM (the voices one after the other), ACCENT.
- **CHORD PANEL / GENRA:** with GENRA the notes that come in (GENRA's chord on the pad track) make the cluster.
- **TEXTURE:** SHIMMER, GRAIN, DUST, SMEAR, FOLD – AMOUNT, COLOR, DENSITY, WIDTH.
- **SPACE:** three reverbs, NEBULA (shimmer cloud), HALL, VOID (endless dark) – SIZE, DECAY, MIX, TONE.
- **ORBIT:** RATE and DEPTH turn the voices in the stereo field in time; MACRO gives more of everything; GLIDE.
- **BIG BANG** throws a new cluster, **FREEZE** holds it, UNDO, INIT. IN L/R send other sounds through texture and space.
- **LEVEL** sets the output (not part of the presets). Outputs: ENV, ORBIT (±5 V), L, R.

## WOGE

- **STRING:** MASS, TENSION, DAMP, CENTER – 24 masses on springs, moving about 1500 times a second; every voice has
  its own string.
- **EXCITE:** HAMMER, PLUCK, NOISE, BOW (as long as the gate is held) or AUDIO (EXC IN pushes the string); POSITION and
  FORCE. **STRIKE** hits every sounding string.
- **SCAN:** PATH (LINEAR, LOOP, BOUNCE, SPIRAL), WIDTH (how much of the string is read), DRIFT (that part wanders, in time).
- **FILTER** (ladder, CUTOFF, RES, DRIVE), envelope, POLY 4 / MONO / LEGATO, GLIDE, ACCENT. **FREEZE** holds the strings.
- Outputs: ENV, SHAPE (the middle of the string, ±5 V), L, R.

## PULS

- **PULSE:** CLOCK (note values 1/1 … 1/64, in time), FREE (0.25 Hz … 2 kHz: a rhythm turns into a tone) or NOTE (the
  pulse rate follows V/OCT: an instrument; the mask then cuts the tone in 16ths). F1 and F2: the two formants (in
  CLOCK / FREE V/OCT moves them).
- **PULSARET:** the wave (SINE … NOISE), the window (GAUSS, EXPO, REV EXPO, HANN, RECT), DUTY, SKEW.
- **MASK:** 16 steps; EUCLID, RANDOM, BURST, ALL or EDIT (click the steps), DENS, ROT, PROB, **NEW**.
- **SPACE:** SPREAD (pulses left and right), JITTER (time and formant), TAIL. Filter, envelope, voice mode.
- Outputs: ENV, PULSE (a trigger for every pulse that plays), L, R.

## GLAS

- **The glass:** paint with the mouse – pitch goes up, time across. Left button: the tool (PEN, SPRAY, LINE, ERASE),
  right button: erase. SIZE, **SNAP** (strokes land on the notes of SCALE). The picture is saved with the patch.
- **BANK:** pictures to start from (CHOIR, DRONE, BELLS, NOISE, GLISS, PULSE, AURORA); **NEW** paints a new one,
  **CLEAR** wipes the glass, **REC** paints the spectrum of IN at the head.
- **PLAY:** 1 … 32 bars in time, FORWARD / BACKWARD / PING-PONG, SPEED, POS (with POS CV patched the CV moves the head).
- **TONE:** SCALE (FREE, CHROMATIC, MAJOR, MINOR, DORIAN, PENTATONIC, **GENRA KEY**: the key of the notes GENRA plays,
  **GENRA CHORD**: the notes held now), LOW, RANGE, TILT. SCALE works when the picture plays, SNAP when you paint.
- **SPACE:** SPREAD, BLUR, SHIMMER. DRONE (plays all the time) or GATE (while a note is held; V/OCT transposes).
- Outputs: ENV, BRIGHT (how much the head plays, 0–10 V), L, R.

## FLUT

- **VOICES:** 1–6 voices (the clouds) on the chord that comes in (one note makes its own chord), OCT, SPREAD over the
  octaves (NEW: a new voicing), DRIFT, MORPH (glide into the next chord), SUB one or two octaves below.
- **TIDE:** SYNC (1 … 128 bars) or FREE (2 s … 10 min) with TIME; DEPTH (how much the tide changes loudness, brightness
  and density), PHASE, SKEW.
- **TEXTURE:** GLASS, REED, CHOIR, BOWED, DUST; BRIGHT, GRIT, BREATH. **SPACE:** BLOOM, WIDTH, HAZE (IN L/R go in too).
- SWELL, FADE, LEVEL; DRONE or GATE; **FREEZE** holds tide, drift and chord.
- Outputs: TIDE (0–10 V), SUB, POLY (the voices), L, R.

## Presets

WELLE has 32 factory presets, NEBEL 24, WOGE 18, PULS 16, GLAS 12, FLUT 14, sorted by style (the styles match GENRA's genres). Every preset is levelled by
the engine test (`test/neon_test.cpp`): it plays each one and sets its gain, so they are even – not too hot, not too
quiet: no preset reaches the output limiter in normal playing. A preset change mutes for a few milliseconds, so it
does not click. Own presets: right-click › Save preset as …

## KEHLE

**KEHLE** (24 HP) is a neon vocoder in the NEON-TERRAIN look. Until 2.3.0 it was a test plugin of its own (GENRA
Kehle); now it is part of GENRA Neon Punk.

### Patching
- **MOD**: the voice. Your microphone comes in through Rack's *Audio* module (choose your audio interface, take the
  input your mic is on) and goes from there into MOD. CANTA or LIED work too.
- **CAR L / CAR R**: the carrier, a synth that will speak (SCHMELZ, WELLE …). CAR R unplugged: the left one.
- Nothing in CAR: the **built-in carrier** (CARRIER field: SAW CHORD, PULSE, STRINGS, NOISE) plays the notes on
  **V/OCT + GATE** (polyphonic: chords). Follow (right-click) plays the pads of GENRA TECHNO or GENRA CHOP. Nothing patched at all: a
  C minor chord, so it speaks right away.

### Controls
- **CHARACTER** (seven): CLASSIC (robot), WHISPER (noise carrier, a ghost), CHOIR (detuned voices with vibrato and a wide
  chorus), METAL (ring-modulated bands, tin can), GLASS (very narrow singing bands, crystal), SHIFT (FORMANT over
  ±2 octaves: monster to mouse), TALKBOX (fewer, softer
  bands, a driven carrier).
- **BANDS** 8–32 · **FORMANT** moves the carrier's bands (±1 octave, SHIFT ±2) · **RESO** narrower bands ·
  **SIBIL** the hiss of S, T, F comes through as noise (only on real S sounds, not on sung vowels) · **OCT** and **ENSEMBLE** for the carrier.
- **ATTACK / RELEASE** of the band envelopes · **DRY** the voice itself in the output · **LEVEL** (not in a preset).
- **FREEZE** the bands stand still: the vowel you are singing stays · **HOLD** the built-in carrier keeps the last
  chord after the gates close · **UNDO / INIT**.
- CV under the knobs: FORMANT, RESO, SIBIL, ENSEMBLE, RELEASE, DRY; a trigger input toggles FREEZE.
- Outputs: **ENV** (how loud the voice is, 0–10 V), **L / R**.
- The display: the bands as a neon landscape, and a figure for each character that sings along with your voice.
- A soft gate on MOD and smoothed band envelopes keep it clean while you sing.
- 16 factory presets (ROBOT, CHOIR, WHISPER, FX), your own presets, MIDI-MAP on every control.

## Build

```
make RACK_DIR=/path/to/Rack-SDK dist   # the shared parts come from ../shared/src
g++ -O2 -std=c++11 -I. test/neon_test.cpp -o neon_test && ./neon_test     # the engine test, no Rack needed
g++ -O2 -std=c++11 -I. test/kehle_test.cpp -o kehle_test && ./kehle_test  # KEHLE's engine test
```

Panels: `tools/neon_panel.py real` (KEHLE: `tools/kehle_panel.py`) writes `res/*.svg` and `src/*/…Layout.hpp`; `preview` writes `docs/panels/`.
GitHub Actions builds Windows, Linux and Mac on every change (`.github/workflows/build-neon.yml`). License: GPL-3.0-only.
