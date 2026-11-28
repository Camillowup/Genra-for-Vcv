# GENRA Instruments – plugin for VCV Rack 2

The instruments of the GENRA family as a plugin of their own: 22 modules, most of them ports of open-source firmwares,
all in the look of GENRA TECHNO, each in its own colour. In the Rack browser they are under the brand **Genra**, next
to GENRA CHOP, GENRA TECHNO and GENRA Neon Punk. Plugin version **2.42.0** (Windows, Linux, Mac); the code is in the
folder `instruments/` of the repo Genra-for-Vcv.

![All GENRA Instruments](../docs/readme/instruments/00_overview.jpg)

| Module | Width | Colour | What it is |
|---|---|---|---|
| **K-WASUB** + **FX** | 38 / 41 HP | acid green | Modern bass synth from the FM-1 firmware K-WASUB, with effect expander |
| **GOLANA** + **FX** | 45 / 14 HP | cyan | Analog-style poly synth from the FM-1 firmware Golana, with effect expander |
| **GRUND** + **FX** | 30 / 14 HP | green | Bass voice: 10 models from upright to 808, amps, with effect expander |
| **JIANT VOICE** + **BEND** | 24 / 10 HP | red | Formant singer from the JIANT FM firmware, plus SPELL (LPC talking voice from SPELLBOX) with a bending expander |
| **JIANT ANIMAL** | 22 HP | green | Animal calls from physical models (JIANT FM) |
| **MONK** | 26 HP | saffron | Vocal synth from the FM-1 firmware MONK-1 |
| **UMLAUF** + **FX** | 54 / 39 HP | Sith red | Orbit vector synth with the engine of VADER, with expander |
| **MATH** | 22 HP | violet-pink | Bytebeat/floatbeat from the JIANT FM firmware, played (KEYS) or running freely (THRU) |
| **KURBEL** | 24 HP | dark orange | Hurdy-gurdy (and shawm) from ESTAMPIE, cranked by knob and CV |
| **SWARM** | 23 HP | petrol | Drone from a swarm of virtual radio devices (JIANT FM) |
| **LIED** | 25 HP | – | Text singer on eSpeak NG: sings lyrics in many languages |
| **CANTA** | 26 HP | coral | Japanese singing engine from MIKU-FM, with four pixel singers of its own |
| **MIAOU** | 19 HP | lilac | Toy sounds and a meow voice from MIAOU |
| **SAURUS** | 22 HP | lizard green | Creature calls from PALEOTONE |
| **FUMI** | 25 HP | indigo | Shigin accompaniment and koto from FuMi-1, with old temperaments |
| **KESSEL** + **FX** | 26 / 12 HP | drum track | Drum module with the sound engine of the LXR firmware, with effect expander |

**With GENRA TECHNO and GENRA CHOP:** the instruments follow them without cables (**right-click › Follow**: notes,
clock, reset, key and chords of a track). Without a choice an instrument takes GENRA TECHNO first, then GENRA CHOP.

> Up to 2.38.0, MATH to KESSEL FX lived in the test plugin GENRA Test, and up to GENRA 2.28 K-WASUB to ANIMAL were part
> of the GENRA plugin; GRUND and GRUND FX came over from the GENRA plugin in 2.42.0. Patches from then don't find them:
> insert them once from GENRA Instruments. User presets stay; they are in the Rack user folder under `Genra/`.

---

## Installing

Download the file for your system from [**Releases**](https://github.com/Camillowup/Genra-for-Vcv/releases)
(tags `GenraInstruments-v…`): `GenraInstruments-2.x.x-win-x64.vcvplugin` (Windows), `…-lin-x64` (Linux),
`…-mac-arm64` (Mac with Apple chip) or `…-mac-x64` (Mac with Intel). Put it into the plugins folder of the Rack user
folder (in Rack: *Help › Open user folder*, then `plugins-<system>`) and restart Rack. Windows is tested; Linux and
Mac are built but not tested yet.

Development builds: under **Actions**, the green run of *Build GENRA Instruments*, artifacts `instruments-windows`,
`instruments-linux`, `instruments-mac-arm64`, `instruments-mac-x64`.

---

## The instruments

### K-WASUB: modern bass synth (firmware by Omnipotard)

![K-WASUB](../docs/readme/instruments/kwasub.jpg)

The firmware [K-WASUB](https://github.com/Guizmoh/K-WASUB_Firmware_for_FM1) for the M-VAVE FM-1 by Omnipotard (GPL-3.0)
as a module, 38 HP, colour **acid green**. The sound is the original firmware, unchanged (`kwasub/`): it runs as a small
library of its own (`res/kwcore.*`, one copy per module) at 44.1 kHz; the module converts to Rack's rate.

- **OSC A / OSC B:** ENGINE field (click = list, mouse wheel): ANALOG, 808, CS, WAVETABLE, FM, GROWL, ADDITIVE,
  PHASE DIST, HARD SYNC. SHAPE, COLOR, EDGE, FOLD are the engine's four sound knobs (what they are called for the
  chosen engine and their value show in the display and the tooltip), LEVEL, OCT, SEMI, FINE.
- **FILTER:** type field (LP 24, LP 12, BAND, HIGH, NOTCH, VOWEL, COMB), CUTOFF, RES, DRIVE, ENV, KEY, filter envelope.
- **SUB · X:** sub, noise, X-mod · **WOBBLE:** LFO 1 in tempo (RATE = note value), DEPTH, SHAPE, DEST ·
  **AMP:** ADSR · **FX:** SAT, DELAY, VERB, GLUE (switch their effect on).
- **Presets:** the field in the header, as on GRUND: number, name, style, a dot as soon as a knob is changed. A click
  (also on the name in the display) opens the 97 factory sounds as one list (sorted by style, then name A–Z); the mouse
  wheel steps through them in that order; loading can be undone. Own presets by right-click (*Save preset as …*,
  delete, folder `Rack2/Genra/KwasubPresets`): they store the whole sound, also what no knob shows, together with the
  values of K-WASUB FX.
- **Inputs:** V/OCT, GATE, VEL (up to 4 voices, rounded to semitones), CLOCK (sets the tempo; default 16ths, in the
  menu 8ths, quarters, 24 PPQN), RESET (start of bar), CV for CUT, RES, DRIVE, ENV, A/B SHAPE and COLOR, WOB, DEPTH,
  PRESET (0–10 V over all presets), SUB, NOISE, X-MOD, ATK, REL, SAT, DELAY, VERB, GLIDE; MOD (mod wheel), PRESS
  (pressure), BEND (±5 V). **Outputs:** ENV, LFO, L, R.
- Right-click: presets (list, save, delete, folder), voices (mono, legato, poly), clock resolution. The whole sound is
  stored in the patch, also what no knob shows (LFO 2, matrix, OSC C …).

### K-WASUB FX: effect expander

![K-WASUB FX](../docs/readme/instruments/kwasub_fx.jpg)

Place it to the right of K-WASUB (LINK lights up), 41 HP: all settings of the firmware's effect rack. SATURATE (type,
amount, mix), CRUSH, CHORUS, PHASER, DELAY (type, time in tempo, feedback, tone, mix), REVERB (type, size, damping,
mix), COMPRESSOR (with PUMP and PUMP RATE), MULTIBAND, EQ (4 bands), MASTER (glue, sub boost, mono bass). Each block
with an ON button; 16 CV inputs in a row at the bottom, grouped by effect. Knobs found on both panels (SAT, DELAY,
VERB, GLUE) follow each other. Without the expander the preset's effects apply.

### GOLANA: analog-style poly synth (firmware by Gadlele)

![GOLANA](../docs/readme/instruments/golana.jpg)

The firmware [Golana](https://github.com/Gadlele/Golana) for the M-VAVE FM-1 by Gadlele (GPL-3.0, a fork of Felucca)
as a module, 45 HP, colour **cyan**. An analog synth laid out like the microKORG. The sound is the original firmware,
unchanged (`golana/`): like K-WASUB it runs as a small library of its own (`res/glcore.*`, one copy per module) at
44.1 kHz; the module converts to Rack's rate.

- **OSCILLATORS:** OSC 1 with waveform field (SAW, PULSE, TRI, SINE, MORPH), CTRL 1 (depending on the wave: a second
  saw an octave up, pulse width, folding, cross modulation, saw → square), CTRL 2 (LFO 1 on CTRL 1, e.g. PWM), DRIFT
  (analog ageing). OSC 2: wave (SAW, SQR, TRI, MIX), SEMI, TUNE, MOD (OFF, RING, SYNC, R+S).
- **MIXER:** OSC 1, OSC 2, NOISE, SUB (field: −1/−2 octaves, square, sine, saw, mix) and FOLD (wavefolder before the
  filter).
- **FILTER:** type field (LPF24, LPF12, BPF, HPF, MS20), CUTOFF, RESO, EG INT (±), KEY TRK, DIST (soft drive).
- **Display:** on the left the sound as a trace with afterglow (TRAIL), the filter curve and the notes playing; on the
  right preset, style, tempo, voice mode and arpeggio.
- **ENVELOPES:** filter EG and amp EG (ADSR). **LFO 1 · 2** (one section, LFO 1 above, LFO 2 below): wave (SAW, SQR,
  TRI, SIN, S&H), KEY SYNC (OFF, TIMBRE, VOICE), SYNC in tempo (OFF, 4 BAR … 1/32, via CLOCK), FREQ and a **RETRIG**
  input: each trigger restarts the LFO, for all voices. **VOICE:** POLY 4, MONO, LEGATO, UNISON, DETUNE, PORTA.
- **PATCH:** the firmware's four modulation routes, each source (FEG, AEG, LFO1, LFO2, VELO, KBD, MODW, MW*LFO1,
  MW*LFO2, AFTER) → destination (PITCH, OSC2, CTRL1, NOISE, CUTOFF, AMP, LFO2F) with INT. The LFOs have no depth knob of
  their own: the depth is the INT of their patch route.
- **VOICE · ARP:** fields for voice mode, arp type and rate. The narrow fields (OSCILLATORS, LFO, PATCH, VOICE · ARP)
  show only the value; the tooltip says which field it is. ARP: type (UP, DOWN, ALT1, ALT2, RANDOM, TRIGGER, ORDER,
  CONVERGE, PEDAL, DOUBLE), rate (1/32 … 1/4, in CLOCK's tempo), RANGE (1–4 octaves), SWING, ON. In the right-click
  menu: latch, key sync, gate.
- **FX · OUT:** MOD FX, DELAY, REVERB as sum knobs (as on K-WASUB); the details are in the expander. Turning one up
  switches its effect on in the expander.
- **Presets:** 55 in the field at the top right: 30 of our own and Golana's 25 factory sounds, sorted by sound (BASS,
  LEAD, PAD, KEYS, FX). Own presets by right-click (`Rack2/Genra/GolanaPresets`), with the values of GOLANA FX.
- **Inputs:** V/OCT, GATE (up to 4 voices, rounded to semitones), VEL, ACC, SLIDE, MOD (mod wheel; without a patch
  route a vibrato), CLOCK (sets the tempo; default 16ths), RESET (arp and LFOs from the start); CV for CUT, RESO,
  EG INT, CTRL 1, FOLD, LFO 1, LFO 2, AFTER (aftertouch, a patch source). **Outputs:** L, R, plus SPREAD (stereo width
  of the voices) and LEVEL.
- Right-click also: EG reset, clock resolution, Follow (melody, for pads also pad). The whole sound is stored in the
  patch.

| Style | Presets |
|---|---|
| SOUL · JAZZ · LO-FI | WARM POLY KEYS · LO-FI CHORDS · SOFT SQUARE LEAD · DUSTY BELLS |
| HOUSE · GARAGE | HOUSE ORGAN · DEEP CHORD · GARAGE STAB · DISCO BRASS |
| DUB · REGGAE | DUB SIREN · DUB CHORD ECHO · MELODICA |
| TECHNO · ELECTRO | ACID LINE · HYPNOTIC ARP · DUB TECHNO CHORD · ELECTRO SYNC LEAD · MINIMAL BLIP |
| GRIME · DUBSTEP · DRILL | GRIME SQUARE · REESE · DRILL GLIDE · WOBBLE LEAD (for the drop: GATE into RETRIG 1) |
| POP · SYNTHWAVE · TRANCE | SUPERSAW · 80S BRASS · SYNTHWAVE POLY · GLIDE LEAD · TRANCE PLUCK · UNISON LEAD |
| AMBIENT | SOFT PAD · PHASE PAD · SLOW ARP · DRONE |
| GOLANA ORIGINALS | the firmware's 25 factory sounds, from FAT BASS to SUPERSAW |

### GOLANA FX: effect expander

![GOLANA FX](../docs/readme/instruments/golana_fx.jpg)

Place it to the right of GOLANA (LINK lights up), 14 HP: **MOD FX** (type: chorus, flanger, ensemble, phaser, metal;
RATE, DEPTH), **DELAY** (type: stereo, cross, L/R; time in note values in tempo; FDBK, COLOR, MIX), **REVERB** (type:
room, spring, hall; SIZE, DAMP) and **CHAIN** (the order of the three, next to the REVERB type). Each block with an ON
button, the CV inputs at the bottom. Without the expander the preset's effects apply.

### GRUND: bass voice

![GRUND](../docs/readme/instruments/grund.jpg)

A bass voice, 30 HP, colour **green** (the bass colour). Inputs V/OCT, GATE, VEL, ACC, SLIDE, MOD; without cables via
right-click › Follow › bass.

- **MODEL** (field, click = list, mouse wheel steps; CV): UPRIGHT (plucked double bass) · ARCO (bowed double bass) ·
  FINGER (electric bass, fingers) · PICK (plectrum) · SLAP (thumb and pop) · FRETLESS (with “mwah”) · SYNTH (saw/pulse) ·
  REESE (detuned saws) · FM (2-op, DX bass) · 808 (sine with pitch drop). Strings as a Karplus-Strong model.
- **TIMBRE / BITE** depending on the model (tooltip), **BODY** (wood, cabinet), **SUB** (octave down), **MUTE** (palm:
  shorter, drier), **MONO · LEGATO**, **GLIDE** on SLIDE, **ACCENT** (with SLAP: pop).
- **AMP:** DI · FLIP-TOP · STACK · FUZZ (field), TONE (low-pass), RES, F.ENV/F.DEC, DRIVE, COMP, KEY.
- **ENVELOPE** ADSR. **FX:** CHORUS, OCTAVE (octaver), WIDTH (highs only), VERB.
- **Presets:** factory presets as one list (field at the top right, click = list, mouse wheel steps, dot = changed),
  own ones by right-click › Save preset as … (`Rack2/Genra/GrundPresets`). Presets store the FX settings too.
- **CV:** MODEL, TIMBRE, BITE, CUT (1 V/oct), MUTE, DRIVE, SUB, ATK, REL. **Outputs:** ENV, L, R (L only: mono).

| Style | Presets (model) |
|---|---|
| FUNK · SOUL · DISCO | MOTOWN P-BASS (FINGER) · FUNK SLAP (SLAP) · DISCO PICK (PICK) · FRETLESS SING (FRETLESS) |
| JAZZ · LO-FI · TRIP-HOP | JAZZ UPRIGHT (UPRIGHT) · WALKING BASS (UPRIGHT) · LO-FI FINGER (FINGER) · ARCO DARK (ARCO) |
| DUB · REGGAE | DUB ROOTS (FINGER) · STEPPERS SUB (SYNTH) |
| HOUSE · GARAGE | DEEP HOUSE (SYNTH) · ORGAN BASS (FM) · 2-STEP SUB (808) |
| TECHNO | TECHNO ROLL (SYNTH) · RUMBLE (808) · HARD RUMBLE (808) · HYPNOTIC PLUCK (SYNTH) · OFFBEAT SUB (SYNTH) · DUB TECHNO (SYNTH) · INDUSTRIAL (FM) |
| DRUM'N'BASS · JUNGLE | REESE (REESE) · NEURO REESE (REESE) · JUNGLE SUB (808) |
| HIP-HOP · TRAP · DRILL | 808 BOOM (808) · DRILL SLIDE (808) · BOOM BAP (UPRIGHT) |
| DUBSTEP · GRIME | GRIME SQUARE (SYNTH) · GROWL (FM) |
| ROCK · POP | ROCK PICK (PICK) · 80S DX BASS (FM) |

### GRUND FX: effect expander

![GRUND FX](../docs/readme/instruments/grund_fx.jpg)

14 HP, dock it to the right of GRUND (LINK lights up). Five sections, each with an on/off button and its CV input right
in the section: **COMP** (THRESH, RATIO, ATK, REL, sidechain input SC: a kick ducks the bass, GR meter) · **DRIVE**
(TUBE, FET, FUZZ, CRUSH; TONE, MIX) · **EQ** (HPF 20–200 Hz, LOW, MID, HIGH ±12 dB) · **CHORUS** (RATE, DEPTH) ·
**VERB** (SIZE, DAMP, PRE). By default chorus and reverb only work on the highs (context menu); the bass stays mono.
The settings belong to GRUND: without the expander the presets sound the same; when docked, the expander takes
GRUND's values.

### MONK: the twelve singers

![MONK](../docs/readme/instruments/monk.jpg)

The vocal synthesizer (26 HP) from the FM-1 firmware [MONK-1](https://github.com/charlesvestal/fm1-monk) (Charles
Vestal, GPL-3.0), whose sound is [MonkSynth](https://github.com/JonET/monksynth) (Jonathan Taylor, MIT; a homage to
Delay Lama). FOF formant synthesis: per period a grain of three decaying formant sines plus breath, five vowels
OO–OH–AH–EH–EE. Colour: **saffron**.

- **Display:** on the left the singer sings (drawings of our own): the mouth forms the vowel (OO, OH, AH, EH, EE), the
  brows rise with the volume, with BOLT the antenna glows too; without sound he blinks now and then and practises
  vowels. On the right name, note, voices, whether the voice is edited, vowel chips (click sets VOWEL), PRESS and ENV.
  Rack shows the knob values on hover.
- **Singer field** in the header (click = list, mouse wheel = step): the twelve singers: **BOLT** (tin tenor, a robot),
  **CROAK** (swamp bass, a frog), **DIVA** (opera star), **HOOT** (night alto, an owl), **ZORP** (space soprano, an
  alien), **BONES** (grave crooner, a skeleton), **SPIKE** (desert ballad, a cactus), **BLUB** (deep-sea baritone, a
  whale), **LOOP** (tape looper, a cassette), **LUNA** (lullaby moon), **SPORE** (forest choir, a mushroom),
  **EMBER** (fire belter, a dragon). A singer loads its voice onto all knobs. Also by SINGER CV (0–10 V) and the
  right-click menu, which also has *Voice as shipped*.
- **SING · CHOIR** (each with CV, ±5 V = the whole knob range): VOWEL, HEAD (vocal tract in cm), BREATH, GLIDE, VOICES
  (unison 1–10), DETUNE (cents), SPREAD (head sizes of the voices), TUNE (±12 semitones).
- **PRESS** (lamps VOWEL · PITCH · BOTH · INV): where the PRESS input (aftertouch, 0–10 V) acts; DEPTH how far, VEL how
  strongly VEL sets the volume, LEVEL.
- **ENVELOPE** ATK DEC SUS REL (up to 5 s), **VIBRATO · ECHO** DEPTH, RATE, ECHO (amount), TIME, FDBK (new; fixed at
  50 % in the original).
- **In/out:** V/OCT (C4 = 0 V), GATE, VEL, PRESS, SINGER · ENV (0–10 V), DRY (mono without echo), L, R. Monophonic like
  the original: GATE starts the note; V/OCT under a held gate glides without a new attack (GLIDE).
- With MIDI: a MIDI-CV module → V/OCT, GATE, VEL and AFT → PRESS.

### UMLAUF: orbit vector synth (engine of VADER)

![UMLAUF](../docs/readme/instruments/umlauf.jpg)

The engine of [VADER](https://github.com/sunskiefer/VADER) (L'Cronx, MIT) as a module, 54 HP, colour **Sith red**. A
point, the **orbiter**, travels on a path in a square; each of the four corners plays a sound, and where the orbiter
is decides how much you hear of each corner. The engine runs at 44.1 kHz as in the original (`vader/`, apart from a
few marked changes, see `vader/README-UMLAUF.md`); the module converts to Rack's rate.

- **Display:** the square with path, orbiter, sub-orbit point and the balls of the modes; next to it shape, mode,
  clock and each corner's share, on the right the live names of M1–M8 (otherwise the corners' engines).
- **ORBIT · MODE:** SHAPE (15 built-in shapes, USER = a file of your own, 35 maths shapes), SPEED, SIZE, ROTATE,
  3D SPIN, 3D TILT (for cube, icosahedron, OBJ), SUB SIZE, SUB SPEED, ENV>SIZE (the envelope opens or closes the
  path). MODE: PATH (the shape) or one of 26 simulations (CHASE, KEPLER, LORENZ, PENDULUM, BOIDS, MEDUSA, THUNDER …);
  M1–M8 are their knobs, the names are in the display.
- **CORNER A–D:** ENGINE: SYNTH (VADER's two overtone generators with 32 spectra each and BLEND: MIX, AM, PM, AM+PM,
  PD, RING, FOLD), the 14 voices ANALOG, TRIO, WAVE, CHIP, MACRO, WHEEL, VOICE, NOISE, TONE, METAL, BAZZ, DRONE,
  TEXTURE, FX, or WAV (a sample). Knobs 1–5 change with the engine; the mini display shows their names (SYNTH: GEN 1,
  GEN 2, BLEND, B.MODE, G2 TUNE · voices: their four sound knobs + LIMIT · WAV: START, END, LENGTH, LIMIT). Below:
  FILTER (LP12, LP24, BP, HP, LADDER), ON (after the blend, on GEN 1 or GEN 2), CUTOFF, RES, OCT, LEVEL. Click the mini
  display: engine and sample choice.
- **Inputs:** V/OCT, GATE (polyphonic, up to 16 voices), VEL, CLOCK (tempo and bar for arpeggiator, synced paths,
  delay; default 16ths), RESET, X/Y (move the orbiter by hand, ±5 V), CV for SHAPE, MODE, SPEED, SIZE, ROT, SUB,
  M1–M4, levels A–D, VOL, cutoff A–D and knob 1 of each corner.
- **Outputs:** X, Y (where the orbiter is, ±5 V), WT A–D (each corner's share, 0–10 V), ENV, A–D (each corner on its
  own, dry), L, R.
- **Folders:** on first start UMLAUF creates `Rack2/Genra/Umlauf/`: `Samples` (your own WAVs, also in subfolders) and
  `Shapes` (VADER's 7 example shapes; add your own SVG, OBJ, PNG, JPG). VADER's example samples are not included (they
  come from commercial sample packs).
- **Samples folder:** right-click › *Choose the samples folder…* picks a folder of your own, for example your sample
  library, as in SCHLAG. It applies to all patches on this computer (stored in `Rack2/Genra/umlauf.json`); nothing is
  copied; subfolders are read too. The patch stores each corner's path inside this folder: on another computer it
  plays again as soon as the folder is set there. If a sample is missing, the mini display shows NO SAMPLE.
- **Presets:** the field in the header as on GRUND (number, name, style, dot for changed knobs; click = list by sound:
  BASS, LEAD, PAD, KEYS, FX; the mouse wheel steps; loading can be undone). 28 factory sounds of our own, then VADER's
  22 presets sorted into the same groups (the six sample presets need your own WAVs). Own presets by right-click
  (*Save preset as …*, delete, folder `Rack2/Genra/UmlaufPresets`): the whole state of the engine including UMLAUF FX.

| Style | Presets |
|---|---|
| TECHNO | HYPNO STAB, WAREHOUSE DRONE, ACID ORBIT, RAVE CHORD |
| HOUSE · DEEP | DEEP CHORD, ORGAN HOUSE, GARAGE PLUCK, DISCO STRINGS |
| DUB · DUB TECHNO | DUB TECHNO CHORD, DUB SKANK, MELODICA, SPACE ECHO |
| AMBIENT · DRONE | GLACIER PAD, TIDAL DRONE, CHOIR CLOUD, TEXTURE FIELD |
| BASS | SUB ORBIT, REESE ORBIT, FM BASS, WOBBLE ORBIT |
| KEYS · LEADS | ORBIT E-PIANO, SYNC LEAD, CHIP ARP, BELL TREE |
| CINEMATIC · FX | LORENZ STORM, BOIDS SWARM, THUNDER RISER, DARK HORIZON |
| VADER | INIT ORBIT, GLASS STAR, DARK FIGURE … SAMPLE TEXTURES (22) |

- **Right-click:** presets, pick or load the shape file for USER, per corner engine, sample and playback (one shot,
  loop 1–4 bars), open folders, rescan, clock resolution, delay in time.
- One timbre per module (VADER's timbre B, layer/split, isn't here: for layers use two UMLAUFs).

### UMLAUF FX: expander

![UMLAUF FX](../docs/readme/instruments/umlauf_fx.jpg)

Place it to the right of UMLAUF (LINK lights up), 39 HP. ENVELOPE (ADSR) · VOICE (UNISON 1/2/4/8, VOICES 8/16, DETUNE,
GLIDE, OCTAVE, VELOCITY, vibrato and tremolo with rate) · ARPEGGIATOR (ON, LATCH, direction UP/DOWN/U·D/RND/ORDER/CHORD,
RATE in time, OCT, LENGTH, STEPS, HUMAN and 16 step buttons in a row: a click switches OFF → ON → ACCENT → TIE) · FX ·
MASTER (DRIVE, CHORUS with rate, DELAY with TIME and FEEDBACK, REVERB with SIZE, M.RES = resonance of all corner
filters, VOLUME) · 20 CV inputs. When docked, the knobs take the current sound; without the expander the preset's
values apply.

### JIANT voices: VOICE and ANIMAL

| VOICE | ANIMAL | VOICE BEND |
|---|---|---|
| ![VOICE](../docs/readme/instruments/jiant_voice.jpg) | ![ANIMAL](../docs/readme/instruments/jiant_animal.jpg) | ![VOICE BEND](../docs/readme/instruments/jiant_voicebend.jpg) |

Sound generators from the firmware of [JIANT FM](https://github.com/juanjiant-bit/JIANT) (Juan Jiant, a fork of
[Felucca](https://github.com/hugelton/Felucca), GPL-3.0), each in a colour of its own: **VOICE red**, **ANIMAL green**
(DRUM-X, the third one, is part of GENRA CHOP and GENRA TECHNO). The display shows the firmware's drawing on the left
(vocal tract, creature), preset and settings on the right.

- **VOICE** (24 HP): formant singer. Preset field in the header (15 presets from JIANT + 3 for SPELL); in ENGINE the
  fields **LANG** (OFF sings vowels, ES/EN/JA sing words, **SPELL** is the LPC talking voice from SPELLBOX) and
  **SPELL** (SING / LETTER / SPEAK); in PLAY the field **LYRIC** (TEXT, W1–W16 or S1–S8); the text field at the bottom of
  the display takes a text of your own (up to 63 characters). All fields: click = list, mouse wheel = step. Each new
  note sings the next syllable, WORD ↺ restarts the text. 8 sound knobs with CV; their names change with LANG.
- **SPELL** (in VOICE, English only, one voice): in the field SPELL **SING** (one word on the note; the vowel holds with
  the gate), **LETTER** (each key its letter, A on F3) or **SPEAK** (reads the text in the lyrics field, the next words
  per note). Knobs: POS, WORD/LETTER/WORDS, ARTIC, SHIFT, SPEED, TONE, MONO, LOOP. The word lights up turquoise letter
  by letter.
- **VOICE BEND** (10 HP, to the right of VOICE): circuit bending for SPELL. BEND (button or gate at ON) switches it on;
  CLOCK, CORRUPT, STUTTER, CRUSH each with CV. The display shows whether a VOICE is on the left and set to SPELL, and the
  four values as bars.
- **ANIMAL** (22 HP): animal calls from physical models. Field **MODE** in PLAY (CMOS, PULSE, WHSTL, WING, GLOTT),
  preset field in the header (24 presets), 7 sound knobs with CV; their names change with MODE.
- **Both (VOICE, ANIMAL):** CALL plays a note without cables (also by a gate at the CALL input), POLY · MONO · LEGATO by
  clicking the lamps, envelope ATK–REL, FX DIST–REVERB, V/OCT, GATE, VEL polyphonic, LEVEL and a stereo output (only L
  patched = mono).
- Presets are also in the right-click menu.

---

### MATH

![MATH](../docs/readme/instruments/math.jpg)

The MATH engine from the FM-1 firmware **JIANT FM** by Juan Jiant: bytebeat and floatbeat. The music is a formula of
time; sounds, rhythms and melodies come out of it.

**Display:** on the left the engine's creature (the firmware's drawing), on the right preset, settings, tempo and the
first knob values.

**Header:** the **preset field** (12 factory presets; click = list, mouse wheel = step; also by right-click › Preset).

**ENGINE:** at the top the fields **WAVE** (BYTE / FLOAT) and **CHIP** (4BIT, 4B/2, 8BIT or FULL, 1BIT); every field
reacts to the mouse wheel too.

**PLAY:**
- **CALL**: with KEYS plays C4, with THRU starts the formula from the beginning.
- **PLAY**:
  - **KEYS**: played like a normal instrument. V/OCT is the pitch, GATE on = note, with the envelope.
  - **THRU**: the formula runs by itself, without a gate, like an oscillator or loop. V/OCT shifts the pitch without
    restarting the formula. Sustain is always full.
- **VOICE**: POLY, MONO, LEGATO.
- **LEVEL**.

**ENGINE** (each with a CV input, ±5 V = ± half the range):
- **ALGO**: which formula (B01 … with BYTE, F01 … with FLOAT).
- **VAR**: changes the formula.
- **MOTION**: how fast the slow parts (rhythm, melody) develop. From the middle on **SYNC**: rhythm and melody run in
  time with CLOCK, the note only changes the pitch.
- **GRIT** (with FLOAT **FEEDBK**), **BEND**.
- **LOOP**: at 0 the formula develops freely; turned up it is folded into a short, steady sound.

**ENVELOPE** and **FX** as on VOICE and ANIMAL.

**Jacks at the bottom:** V/OCT · GATE · VEL, **CLOCK · RESET**, L/R.
- **CLOCK**: tempo and bar for MOTION SYNC. Default 16ths; by right-click › Clock input also 8ths, quarters or 24 PPQN.
  Without a clock, time runs on at the last tempo (120 BPM at first).
- **RESET**: sets the song position to the start; with THRU the formula restarts too.
- **Without cables:** right-click › Follow. Notes, clock and reset then come straight from GENRA TECHNO or GENRA CHOP.

### KURBEL

![KURBEL](../docs/readme/instruments/kurbel.jpg)

The hurdy-gurdy from the FM-1 firmware **ESTAMPIE** (GHOULBOX's GURDY engine), plus the shawm. A melody string, two
drone strings (root and fifth), the buzzing trompette and a wooden body.

**Display:** on the left the wheel with the strings. The wheel turns with the crank (with COUP CRANK) or steadily while
a note sounds; the melody string glows, the trompette flashes at each stroke. On the right preset, settings, tempo or
crank.

**ENGINE:** at the top the fields **ENGINE** (WHEEL / REED: hurdy-gurdy / shawm) and **TEMP**, the temperament
**EQUAL, PYTH, MEAN, JUST** (equal, Pythagorean, meantone, just; counted from the drone). All fields: click = list,
mouse wheel = step.

**Header and PLAY:**
- **Preset field** and **CALL**: 8 factory sounds (Hurdy Gurdy, Drone Wheel, Dance Gurdy, Trompette, Vielle, Bagpipe,
  Trotto Gurdy, Shawm). Also by right-click › Preset.
- **RING** (button with light): the drone strings ring on through the rests, like on a real hurdy-gurdy.
- **DRONE**: key of the drone strings (C to B), also the root of the temperament.
- **COUP**: the wrist strokes that kick off the buzz: HOLD (always), 1/4, 1/8, 1/8T, 1/16 in CLOCK's tempo, or
  **CRANK**.
- **CRANK**: how fast it is cranked (revolutions per minute, shown next to it). Applies with COUP CRANK: the speed is
  the bow pressure (volume, brightness); still = silent. A quick jerk upwards is a stroke (the buzz sets in hard).
- **LEVEL**.

**ENGINE** (each with CV): with WHEEL **DLVL** (drone), **5TH** (fifth), **WHL** (wheel pressure; with CRANK: how fast
for full pressure), **BUZZ** (buzz), **BODY**, **WOBL** (unsteadiness of the wheel). With REED names and functions
change (INT2, INT3, DTN, CUT, RES, PW of the shawm); the display changes with them.

**Jacks at the bottom:** V/OCT · GATE · VEL (one melody string: a new note under a held gate glides), **CLOCK · RESET**
(tempo of the strokes; RESET restarts the strokes of a held note), **CRANK** (CV, added to the knob: 1 V = 24 rpm),
**BUZZ** (trigger: a stroke, with COUP CRANK), L/R. Without cables: right-click › Follow.

**Cranking without a gate** (off by default): switch on right-click › *Crank plays without a gate*. Then with COUP CRANK
KURBEL plays by itself as long as it is cranked: drones and melody string on the DRONE note (C3 …), with V/OCT on its
note. A gate plays the V/OCT note as usual. The setting is stored in the patch.

**CALL**: plays the melody string while pressed (on V/OCT, without a cable D4), for a quick try.

**Crank tempo**: 90 rpm (the default) give full bow pressure at every WHL setting; below that it gets quieter down to
silent.

### SWARM

![SWARM](../docs/readme/instruments/swarm.jpg)

The swarm from the JIANT firmware: every device nearby is a voice. Here without real Bluetooth: the devices are
**virtual** and send made-up radio packets to the unchanged engine. Their address is the note, the manufacturer the
sound family (glass/bells, reed, wood), the data bytes the FM modulator, the send interval the rhythm (its wobble a
vibrato), the signal strength the closeness, the radio channel the place in the stereo image. On top a lead voice
plays a melody in tempo; it follows the changes in closeness.

**Display:** on the left the swarm as the firmware draws it (each device a dot, lines to the loudest, FAR … NEAR at the
bottom). On the right preset, PLAY, number of devices, key, closeness as a bar, tempo.

**Header:** the preset field (SWARM, SWARM PLUCK, SWARM CHOIR; mouse wheel = step). **PLAY:** **NEW** (a new swarm: all
devices new), **PLAY** THRU (hums all the time) or KEYS (playable: the gate is the note, its voltage the volume, a short
ramp against clicks), **VOICES** (1–8 devices), **LEVEL**.

**ENGINE** (each with CV): PLUCK, FM, IMAGE, DRIFT, OCTAVE, CHAOS. **AIR:** BUSY (how often they send), MOVE (they
wander around, come and go), NEAR (how close they are). **FX:** DIST, CHORUS, DELAY, REVERB.

**Jacks at the bottom:** V/OCT (transposes, C4 = original pitch) · GATE · VEL, CLOCK · RESET (the grid of the lead
voice), **NEAR** (CV, added to the knob), **ARRIVE** (trigger: a new device arrives), **NEW** (trigger: new swarm), L/R.
Right-click: Follow, clock input, root and scale of the devices' notes, preset. The swarm is stored in the patch.

### LIED

![LIED](../docs/readme/instruments/lied.jpg)

A text singer (25 HP): type up to four lines of lyrics right onto the panel, **eSpeak NG** speaks them and LIED sings
them syllable by syllable on the notes of V/OCT. Each gate sings the next syllable, the vowel holds while the gate is
open, and on release the rest of the syllable comes (e.g. the “cht” of “Nacht”).

**Display:** on the left line and syllable, the sung syllable large with its sounds (eSpeak's phonetic spelling), in
the middle the spectrum of its vowel (the formants), on the right language · voice, the note and STEP. “…” means
eSpeak is just speaking a changed line.

**Header:** the **preset field** (16 factory sounds, e.g. POP LEAD, SOUL DIVA, MONK CHANT, ANGEL CHOIR, ROBOT, WHISPER,
DUB ECHO, SPOKEN). A preset sets voice and knobs; text, language and STEP stay. Also by right-click › Preset.

**LYRICS:**
- Four lines; click right into them and type. A **hyphen** splits syllables where you want (“sin-gen”); without hyphens
  LIED splits by eSpeak's sounds (one syllable per vowel). The syllable sounding lights up.
- Click a **line number** = this line is sung (the bar on the left shows it). Also from outside by the **LINE** CV
  (0–2.5 V line 1, 2.5–5 V line 2 …). On a line change it starts at the first syllable.
- **STEP**: **SYLL** (each gate a syllable), **WORD** (each gate a whole word, the last vowel holds), **FREE** (one
  gate sings the whole line in one go, V/OCT stays live).
- **RESTART**: back to the first syllable (like the RESET input). **NEXT**: skip a syllable (like the NEXT input).
  After the last syllable it starts again from the beginning.

**VOICE:**
- **Language**: German, English, English US, French, Spanish, Italian, Dutch, Portuguese, Swedish, Polish, Finnish,
  Latin. **Voice**: KLATT 1–6, MALE 1/3/6, FEMALE 1/3/5, CROAK, WHISPER.
- **FORMANT** (with CV): smaller / bigger singer without the pitch changing. **BREATH** (with CV): breathiness.
  **BRIGHT**: brighter / darker. **ROUGH**: rough, unsteady voice. **CHOIR** (with CV): three more singers, slightly
  detuned and offset, left and right.

**SING:** **SPEED** (with CV): how fast the consonants come (0.5 to 2 times). **VOWEL** (with CV): how long the vowel
holds; fully right as long as the gate, fully left as spoken. **GLIDE**: glide to the next note. **ACCENT**: how much an
ACC gate lifts the note (louder, brighter).

**VIBRATO:** DEPTH, RATE, DELAY (sets in softly after the delay). The **MOD** input adds more vibrato (like a mod
wheel).

**FX:** **ECHO** (dotted eighths in CLOCK's tempo, ping-pong), **FDBK**, **VERB** (with CV), **LO-FI**.

**Jacks:** V/OCT · GATE · VEL · ACC · SLIDE · MOD, then CLOCK · RESET; LINE, NEXT, FORMANT, BREATH, SPEED, VOWEL, CHOIR,
VERB; outputs **SYLL** (trigger at each sung syllable), **END** (trigger at the last syllable of the line), L/R (only L
patched: mono sum). **SLIDE**: a gate with SLIDE high sings no new syllable; the vowel glides on to the new note
(melisma). Without cables: right-click › Follow (e.g. the melody track); by right-click also the clock input (16ths,
8ths, quarters, 24 PPQN).

**How it sounds:** eSpeak is formant speech synthesis, not a recording of a singer; it sounds more like a robot or
vocoder than a real voice. Most natural: a KLATT or FEMALE voice, some vibrato, CHOIR and reverb. Text and settings are
stored in the patch.

### CANTA

![CANTA](../docs/readme/instruments/canta.jpg)

The singing voice from the FM-1 firmware **MIKU-FM** (26 HP): a formant voice singing Japanese syllables (morae). Only
the voice; MIKU-FM's band (chords, bass, drums) and its sequencer are not included – GENRA TECHNO or GENRA CHOP do
that. Each gate sings the next syllable of the lyrics; a new note under a held gate glides.

**Display:** on the left the singer of the language (pixel figures of our own, nothing from MIKU-FM): **KIKO** (JAPAN),
**MOMO** (ANIMAL), **NANA** (SCAT), **SORA** (VOWEL). She opens her mouth according to the vowel and blinks; with
**DANCE** she takes a step on every beat (in time with CLOCK, otherwise at each gate). Next to her, large, the syllable
sounding. In the middle preset, language · character · harmony. On the right the **lyrics line**: the syllable that
sounds next or now lights up. **Click** it to open the editor (also right-click › Edit the lyrics…); Enter takes it.

**Lamps:**
- In PLAY the style: **JAPAN** (the text as written), **ANIMAL** (animal-sound babble while the gate is open, with small
  pitch jumps), **SCAT** (da ba bi do … in CLOCK's eighths), **VOWEL** (only the text's vowels), plus **DANCE** (on/off).
- In VOICE **DEEP, LOW, MID, YOUNG, TINY**: the size of the voice (formants).

**Lyrics** (MIKU-FM's spelling, in romaji): syllables with hyphens, words with spaces: `ka-ze ni no-ru`. `_` holds the
vowel (without consonant), `/` is a rest, `|` the end of a phrase (rests are skipped when singing), `!` after a syllable
attacks it anew. Valid are MIKU-FM's 72 syllables (a i u e o, ka … n, ga … po, sha, ja, rya); an error shows in red,
then the old text stays. After the last syllable it starts again.

**Header:**
- **Preset field** (mouse wheel = step): 12 presets of our own (KIKO, HANA, YUME, DUET, ROBO, SASAYAKI, MOMO, KUMA,
  NANA, BEBOP, SORA, CHOIR), each with language, sound and lyrics. LEVEL and LYRICS/SYLLABLE stay. Right-click ›
  *Presets keep the lyrics*: your own text stays even when the preset changes.
- **CALL**: sings while pressed (on V/OCT, without a cable G4).
- **LYRICS**: **FOLLOW** (each gate the next syllable) or **FIXED** (always the SYLLABLE).
- **SYLLABLE**: the syllable for FIXED (list of all 72).
- **HARMONY**: a second voice at an interval (OFF, −12, +3, +4, +5, +7, +12), with a character of its own and slightly
  detuned; **MIX** its volume. **LEVEL**.

**VOICE** (each with CV, ±5 V = ± half the range): **BREATH** (breathiness), **BRIGHT**, **GLIDE** (glide to the new
note, 0–500 ms), **TENSE** (soft ↔ pressed, centre neutral), **FRY** (vocal fry), **WHISPR** (whisper), **FORMNT**
(fine shift of the formants, centre neutral), **HUMAN** (small unsteadiness in pitch and vibrato; 0 = machine-exact).
**SHAPE:** ATK, REL, **SCOOP** (the attack comes from below), **VIB** (vibrato depth). **FX:** CHORUS, DELAY (dotted
eighths in tempo), REVERB, DRIVE.

**Jacks at the bottom:** V/OCT · GATE · VEL, **CLOCK · RESET** (tempo for SCAT, delay and DANCE; RESET jumps to the
start of the text), **SYL** (CV 0–10 V: with FOLLOW where in the text the next gate sings, with FIXED which syllable),
**NEXT** (trigger: the next syllable at once, tied), L/R (only L patched: mono). Without cables: right-click › Follow.
Right-click also: clock input (16ths, 8ths, quarters, 24 PPQN) and *A new pitch under a held gate sings the next
syllable* (tied syllables with sequencers that keep the gate open). Text and settings are stored in the patch.

### MIAOU

![MIAOU](../docs/readme/instruments/miaou.jpg)

The toy keyboard from the FM-1 firmware **MIAOU** (19 HP): five sounds, polyphonic (up to 16 voices over a poly cable).
Only the sounds and the little speaker; MIAOU's rhythms, nursery songs, recorder, arpeggiator and sequencer are not
included – GENRA TECHNO or GENRA CHOP do that.

**Display:** on the left a pixel cat of our own (nothing from MIAOU): its eyes follow the last note (low left, high
right), it blinks now and then, and when meowing its mouth opens. **Click** it = a short meow. On the right the sound,
PAW on/off, the last note, the speaker and 27 keys (C3–D5) that light up when played.

**Header:**
- **PAW**: all keys meow (latches, lights up); press again = back to the sound.
- **SOUND** (the field at the top, mouse wheel = step): **PIANO** (chip piano), **BELLS** (FM bells), **ORGAN** (square
  organ), **BANJO** (plucked string, Karplus-Strong), **MEOW** (a voice through three moving formants: m-i-a-ou).
  **LEVEL**.

**TOY** (each with CV, ±5 V = ± half the range): **DECAY** (decay and release, 25–400 %), **TONE** (brightness: filter
of piano and organ, bell brightness, banjo pluck), **MEOW** (length of the meow, 0.2–1.55 s), **SWOOP** (how far the
meow goes up and down), **BRTH** (breath), **KITTEN** (formants in semitones: higher = younger cat; +3 is MIAOU's own
kitten), **SPEAKER** (the toy speaker: no bass, soft highs, slightly driven, 8 bit; 0 = clean). Centre or default = as
in MIAOU. **FX:** CHORUS, DELAY (330 ms, ping-pong), REVERB (room).

**Jacks at the bottom:** V/OCT · GATE · VEL (polyphonic), **PAW** (gate: meows while high), **SOUND** (CV, 2 V per
sound, added to the switch), L/R (only L patched: mono). Without cables: right-click › Follow.

### SAURUS

![SAURUS](../docs/readme/instruments/saurus.jpg)

The creature calls from the FM-1 firmware **PALEOTONE** (the SAURUS engine, 22 HP): a growling throat through three
formants, from a little bird to a sauropod. Each note is a call: pitch, mouth and volume follow the shape of the call
over LEN.

**Display:** on the left one of eight pixel creatures of our own (T-REX, RAPTOR, LONGNECK, CRESTED, PTEROSAUR, FRILLED,
TOAD, GIANT APE), depending on the preset; it opens its jaws while the call is loud. With the KEYS kit it shows the
creature of the last key played. On the right preset, creature · call · voice and the shape of the call (pitch green,
mouth dashed), with a line where the call is now.

**Header:**
- **Preset field** (mouse wheel = step): 21 factory sounds (Brachio Call, Tyrant Roar, Raptor Bark … Compy Pack, plus
  CALL KIT). Also by right-click › Preset.
- **CALL** (button with light): a call while pressed (on V/OCT, without a cable C3; with the kit the creatures in turn).
- **TYPE**: the shape of the call: HOLD (as played), BELLOW, ROAR, BARK, HOOT, TRILL, CHIRP, MOAN, HISS, SNORT, **KEYS**
  (the kit: from C2 each key one of the 20 creatures, with its own settings; the knobs shift them all, centre = as they
  are).
- **VOICE**: POLY, MONO, LEGATO. **LEVEL**.

**THROAT** (each with CV, ±5 V = ± half the range): **SIZE** (size of the animal: deep throat), **SWOOP** (how far the
pitch moves in the call), **LEN** (length of the call), **GROWL** (growl, roughness), **BRTH** (breath), **MOUTH** (how
wide the mouth opens), **WILD** (each call a little different). **ENVELOPE** ATK DEC SUS REL, **FX** DIST, CHORUS,
DELAY, REVERB.

**Jacks at the bottom:** V/OCT · GATE · VEL (polyphonic), **CALL** (trigger: a call as long as LEN), **TYPE** (CV, added
to the switch: 1 V per call shape), L/R (only L patched: mono). Without cables: right-click › Follow; while SAURUS
follows, the delay runs in its tempo (otherwise 120 BPM). No CLOCK/RESET.

### FUMI

![FUMI](../docs/readme/instruments/fumi.jpg)

The shigin accompaniment from the FM-1 firmware **FuMi-1** (25 HP), after the Suiko ST-50: koto and related sounds on a
6-operator FM engine, tuned like the original. FuMi-1's looper is not included.

**Sounds:** FuMi-1's six instruments of its own: **Koto Pluck** (爪音), **Koto Ring** (響), **Koto Warm** (名残),
**Harp** (箜篌), **Hyoshigi** (拍子木) and **Mokugyo** (木魚). FuMi-1's 15 community DX7 sounds (patches.fm) are not
included: their authors give no license, so they are not passed on here.

**Display:** on the left the sound's Japanese name, large, with reading; on the right name, number,
**本数 · 三 · temperament · scale**, the ST-50's 16 keys (mi fa la ti do three times and a high mi; the roots
highlighted dark, what sounds lights up), the number of voices and which ornaments are on (颪: oroshi set).

**Header:**
- **Preset field** (mouse wheel = step): the instrument (also right-click › Instrument).
- **KEY** (field): the 本数 (S4 … S1 = 水4 … 水1, then 1 … 12本; with 1本 三 = A3).
- **TUNING**: **EQUAL** (equal temperament), **SUIKO** (the ST-50's just tuning, measured from recordings: fa −20.8,
  do −16 cents), **KOTO** (pure fifths), **USER** (equal, shifted by Fine).
- **SCALE**: **IN** (mi fa la ti do), **YŌ** (fa and do a semitone higher), **MIN'YŌ** (a whole tone higher).
- **VOICE**: **MONO** (last note, gliding) or **POLY** (8 voices). **LEVEL**.

**SOUND** (each with CV, ±5 V = ± half the range): **YOIN** (余韻, decay after the gate, 20 ms to 8 s), **RATE** (trill
tempo), **VIB** (vibrato depth), **FEEL** (trill: 0 = even like a machine, 100 = in pairs like a hand), **ORO** (oroshi:
the gated trill starts slowly and speeds up), **CHAR** (sound character), **REV** (plate reverb).

**HANDS** (button and gate jack per ornament): **VIB** and **TRILL** latch (vibrato or trill always on); their gate
switches the ornament while high (TRILL then with oroshi). **DAMP** (all notes off at once), **HARD** (the next notes
struck hard), **OSHI** (押し手: sounding notes a whole tone up while held), **HIKI** (引き色: each new note dips briefly
after the attack), **ATO** (後押し: each new note is pushed up a semitone shortly after the attack) act while pressed or
while the gate is high.

**Jacks at the bottom:** V/OCT · GATE · VEL (polyphonic), **BEND** (above +1 V the springy bend upwards, below −1 V
downwards), **KEY** (CV 1 V/oct: each semitone a step in the 本数), L/R (only L patched: mono). Without cables:
right-click › Follow. V/OCT plays chromatically; the temperament (SUIKO, KOTO) applies to every note; right-click ›
*Snap V/OCT to the scale* snaps to the notes of the scale. Right-click also: **Fine** (±50 cents) and **A4**
(430–445 Hz).

### KESSEL

| KESSEL | KESSEL FX |
|---|---|
| ![KESSEL](../docs/readme/instruments/kessel.jpg) | ![KESSEL FX](../docs/readme/instruments/kessel_fx.jpg) |

A drum module with the sound engine of the open-source firmware of the **LXR** by Erica Synths (26 HP; not by Erica
Synths, only their free engine). Six voices: three drum voices (kick, rim, tom), snare, cymbal and hi-hat. Colour of the
drum track.

**Tracks in the order of GENRA TECHNO / GENRA CHOP:** KICK, SNARE, (free), RIM, HAT CL, HAT OP, TOM, CYM. The clap plays
the snare (on the LXR the clap is the snare with **REPEAT**), so its slot stays free. HAT CL and HAT OP are one voice
(the open one is choked by the closed one); HAT OP has its own DEC.

**Track buttons:** pick the track the knobs below show, and play it. They light up at each hit.

**VOICE · <track>:** oscillator by dropdown (the mouse wheel works), **TUNE** (large), plus per voice: drum voices
**FM · FM FREQ · CLICK · P.AMT · P.DEC**, snare **NOISE · N.FREQ · REPEAT** (0 = snare, higher = clap) **· P.AMT ·
P.DEC**, cymbal **FM · FM FREQ · REPEAT · FM 2 · FREQ 2**, hi-hat **FM · FM FREQ · CLICK · FM 2 · FREQ 2**; **PAN**.
**FILTER · AMP:** filter type by dropdown, **CUTOFF** (large), **RES**, **DRIVE**, **LEVEL**, **ATK**, **DEC**,
**FX SEND** (how much of the voice goes into KESSEL FX).

**KIT · MASTER:** for all voices **TUNE** (±24 semitones), **DECAY**, **TONE** (all cutoffs), **DRIVE**, **ACCENT**
(how much quieter the hits without ACC are when ACC is patched), **FX** (all sends), **VOLUME**.

**Kits:** 25 factory kits by style in the field at the top (click: list, mouse wheel: next), your own via right-click ›
Save preset as. A dot after the name: changed. NEW on GENRA TECHNO or GENRA CHOP can load a kit for the genre (Follow).

**Jacks:** **DRUMS** (the 8 drum triggers, polyphonic; height = velocity) **· VEL · ACC**, then **CLOCK · RESET** (the
tempo for KESSEL FX's delay), CV for **TUNE** (1 V/oct), **DECAY, TONE, DRIVE, FX, VOL**. At the bottom the individual
track outputs (dry, mono) and **L/R**. Without cables: right-click › Follow (drums, clock, reset).

#### KESSEL FX

Expander to the right of KESSEL (12 HP): **one** effect from the LXR's effect bus, fed by the FX SEND knobs: **DELAY**,
**PING PONG**, **REVERB**, **TUBE**, **FOLD**, **RAT**, **RING MOD**, plus our own **BIT CRUSH** and **DJ FILTER**
(below the centre low-pass, above it high-pass). Choice by dropdown (the mouse wheel works), **MIX** (large), **ON**,
four knobs whose labels change with the effect. With a clock (from KESSEL or its own CLOCK jack) **TIME** picks note
values for the delay (1/32 to 1/4). **MOD · OUT:** the destination of the CV input by dropdown, **DEPTH**, **LEVEL**
(return). Jacks: **CLOCK, CV, IN L/R** (outside audio into the effect), outputs **L/R**: the return alone; if they are
not patched, the return goes into KESSEL's mix.

## Shoutouts 🙌

### Juan Jiant – VOICE, DRUM-X, ANIMAL

A very special thanks to **[Juan Jiant](https://github.com/juanjiant-bit)**! His firmware
[JIANT FM](https://github.com/juanjiant-bit/JIANT) is behind VOICE, DRUM-X and ANIMAL – the singing vocal tract, the kit
colony of little creatures and the animal calls from physical models are his ideas and his work. Without his open code
(GPL-3.0) these voices wouldn't exist in this plugin. Gracias, Juan – check out his repo and leave him a star! ⭐

### Omnipotard – K-WASUB

A big thank you to **[Omnipotard (Guizmoh)](https://github.com/Guizmoh)**! His firmware
[K-WASUB](https://github.com/Guizmoh/K-WASUB_Firmware_for_FM1) for the M-VAVE FM-1 is the complete sound of the K-WASUB
module: the bass engines and effects run here as his unchanged code (GPL-3.0). K-WASUB grew out of his KAWA and builds
on the FM-1 platform by Leo Kuroshita (Hügelton Instruments). Merci, Omnipotard – check out his repo and leave a star! ⭐

### Gadlele – GOLANA

Thanks to **[Gadlele](https://github.com/Gadlele)**! His firmware [Golana](https://github.com/Gadlele/Golana) turns the
M-VAVE FM-1 into an analog synth in the spirit of the microKORG – with sub oscillator, drift, wavefolder, MS-20 filter,
arpeggiator and the screen that draws the sound. The GOLANA module runs his unchanged code (GPL-3.0); Golana builds on
Felucca by Leo Kuroshita (Hügelton Instruments). Check out his repo and leave a star! ⭐

### L'Cronx – UMLAUF

A huge thank you to **[L'Cronx](https://github.com/sunskiefer)**! UMLAUF is the engine of his vector synth
[VADER](https://github.com/sunskiefer/VADER) for Akai Force and MPC: four sound sources in the corners of a square and
the orbiter circling through them on a shape, morphing the sound as it goes. The idea, the engine and the shapes are his
work, and thanks to his open code (MIT) they now run in VCV Rack too. Thank you, L'Cronx – check out VADER and leave him
a star! ⭐

---

## License and credits

GPL-3.0-only (see `LICENSE`).
- **VOICE, ANIMAL:** [JIANT FM](https://github.com/juanjiant-bit/JIANT) by Juan Jiant, a fork of
  [Felucca](https://github.com/hugelton/Felucca) – GPL-3.0
- **VOICE SPELL, VOICE BEND:** [SPELLBOX](https://github.com/pjac1810/spellbox) by pjac1810 (LPC talking voice, data made
  with espeak-ng, word choice after wordfreq) – GPL-3.0, see `licenses/SPELLBOX-LICENSING.md`
- **MONK:** sound engine ported from [MONK-1](https://github.com/charlesvestal/fm1-monk) by Charles Vestal – GPL-3.0;
  DSP [MonkSynth](https://github.com/JonET/monksynth) by Jonathan Taylor – MIT. The singer drawings are our own.
- **K-WASUB:** [K-WASUB](https://github.com/Guizmoh/K-WASUB_Firmware_for_FM1) by Omnipotard – GPL-3.0 (`kwasub/`)
- **UMLAUF:** [VADER](https://github.com/sunskiefer/VADER) by L'Cronx – MIT (`vader/`)
- **GOLANA:** [Golana](https://github.com/Gadlele/Golana) by Gadlele, a fork of
  [Felucca](https://github.com/hugelton/Felucca) – GPL-3.0 (`golana/`); inside it DaisySP and Rings (MIT) and instrument
  samples by Versilian Studios (CC0)
- **MATH, SWARM:** JIANT FM (see above). **KURBEL:** ESTAMPIE. **LIED:** eSpeak NG (GPL-3.0). **CANTA:** MIKU-FM.
  **MIAOU:** MIAOU. **SAURUS:** PALEOTONE. **FUMI:** FuMi-1. **KESSEL:** the open-source LXR firmware by Erica Synths.

All license texts of the third-party parts are in the plugin folder under `licenses/` (overview: `licenses/README.md`).

Also included: in VADER the LXRXXL-ZYNTH voices, code by Mutable Instruments (MIT), stb_image (public domain/MIT) and the
FM algorithm table of music-synthesizer-for-android (Apache 2.0). The wavetables of the LXR02 firmware that VADER uses
for TONE, METAL and BAZZ are not included (their license forbids commercial use): UMLAUF computes similar tables itself
(`tools/umlauf_wavetables.py`).
