# GENRA for VCV Rack 2

One repository, five plugins. GENRA generates whole tracks – drums, bass, melody, pads and the song around them – and
brings the instruments to play them. Each plugin lives in its own folder; the code they share is in `shared/src`.

| Plugin | Folder | What it is | Look |
|---|---|---|---|
| [**GENRA CHOP**](#genra-chop) | [`chop/`](chop/) | Hip-hop beat generator with sample chopping, 12 modules | Retro (beige, green LCD) |
| [**GENRA TECHNO**](#genra-techno) | [`techno/`](techno/) | **Discontinued (16 Dec 2026)** – generative techno and club sequencer, 11 modules | TECHNO (dark) |
| [**GENRA Instruments**](#genra-instruments) | [`instruments/`](instruments/) | 22 instruments and effect expanders | TECHNO (dark) |
| [**GENRA Neon Punk**](#genra-neon-punk) | [`neon/`](neon/) | 7 experimental synths in neon | Neon |
| [**WING-LINK**](#wing-link) | [`winglink/`](winglink/) | Bridge between Rack and a Behringer WING mixer, 8 modules | TECHNO (dark) |

GENRA CHOP and GENRA TECHNO are complete on their own: each has a main module that writes the song, a GRID to edit it,
an FX module, drums (SCHLAG, DRUM-X), three voices (GENRA MONO, FUNKE, SCHMELZ) and MAP-X for MIDI controllers.
The shared modules are the same code in both packages, each in its package's look.

**Install:** download the plugin from [**Releases**](https://github.com/Camillowup/Genra-for-Vcv/releases) – one
release per plugin (`GenraChop-v…`, `GenraTechno-v…`, `GenraInstruments-v…`, `GenraNeon-v…`, `WingLink-v…`), each with
a file for Windows (`win-x64`), Linux (`lin-x64`), Mac with Apple chip (`mac-arm64`) and Mac with Intel (`mac-x64`).
Put the `.vcvplugin` file into the plugins folder of the Rack user folder (Rack › Help › Open user folder, then
`plugins-<system>`) and restart Rack. Windows is tested; Linux and Mac are built but not tested yet. Development
builds: under **Actions**, the latest green run of a plugin's build, its artifacts.

---

## GENRA CHOP

A hip-hop beat generator in the look of an old production center: 29 styles from the 80s to the 2020s (Boom Bap to
Trap), a sample chopped onto 16 playable pads, chords and key found from the sample. Full manual:
[chop/README.md](chop/README.md).

<table>
<tr><td colspan="2"><img src="docs/readme/chop/genra_chop_main.jpg" alt="GENRA CHOP, page MAIN"></td></tr>
<tr><td colspan="2"><b>GENRA CHOP</b> – the main module. Page <b>MAIN</b>: style, key, sample and chops, and the four tracks
DRUMS, BASS, MELODY, PADS, each with NEW, LOCK and MUTE; MIDI learn for every control.</td></tr>
<tr><td colspan="2"><img src="docs/readme/chop/genra_chop_song.jpg" alt="GENRA CHOP, page SONG"></td></tr>
<tr><td colspan="2">Page <b>SONG</b>: the song arranger built in – pattern pads, the song list (intro, verse, hook, bridge,
outro), variations and MAKE SONG.</td></tr>
<tr>
<td width="50%"><img src="docs/readme/chop/grid.jpg" alt="GRID"><br><b>GRID</b> – the grid editor: drum and chop
raster, piano roll for bass, melody and pads, velocity, chance and ratchet lanes, accent and slide, solo, new track,
REC MIDI, MIDI export and import, SAVE TO PAD.</td>
<td width="50%"><img src="docs/readme/chop/fx.jpg" alt="FX"><br><b>FX</b> – two effect buses to play live, after the
SP-404: 39 effects, HALL and ECHO in detail, eight DJ pads, SCHLAG's sends without cables, tempo from GENRA CHOP.</td>
</tr>
<tr>
<td><img src="docs/readme/chop/break.jpg" alt="BREAK"><br><b>BREAK</b> – a drum break to load and mangle: cut at its
hits, every hit a drum voice; shuffle, stutter, pitch, reverse, roll.</td>
<td><img src="docs/readme/chop/kratz.jpg" alt="KRATZ"><br><b>KRATZ</b> – a scratch module with one record: scratch
with the mouse or two faders, 23 scratch patterns in time, cues, SYNC to GENRA CHOP.</td>
</tr>
<tr>
<td><img src="docs/readme/chop/schleife.jpg" alt="SCHLEIFE"><br><b>SCHLEIFE</b> – a four-track looper in step with
the clock (after the Boss RC-505): REC/DUB, UNDO, CLEAR, bars per track.</td>
<td><img src="docs/readme/chop/schlag.jpg" alt="SCHLAG"><br><b>SCHLAG</b> – sample drum machine after the Polyend
Play: 8 tracks with a WAV folder each, RANDOM rolls a sample per step, 4 knobs per track with 18 functions.</td>
</tr>
<tr>
<td><img src="docs/readme/chop/drumx.jpg" alt="DRUM-X"><br><b>DRUM-X</b> – 8 synthesized drums with A/B morph and
9 kits, for a quick start without samples.</td>
<td><img src="docs/readme/chop/mono.jpg" alt="GENRA MONO"><br><b>GENRA MONO</b> – monophonic bass synth after the
Moog Minitaur: two morphing oscillators, eight filter models, two ADSRs, LFO.</td>
</tr>
<tr>
<td><img src="docs/readme/chop/funke.jpg" alt="FUNKE"><br><b>FUNKE</b> – melody voice: 8 models (Rhodes, organ,
bell, marimba, pluck, square, saw lead, flute), glide, vibrato, lo-fi, echo, reverb.</td>
<td><img src="docs/readme/chop/schmelz.jpg" alt="SCHMELZ"><br><b>SCHMELZ</b> – string machine of the 70s/80s with a
polyphonic solo section, animate, phaser and reverb.</td>
</tr>
<tr>
<td><img src="docs/readme/chop/mapx.jpg" alt="MAP-X" width="160"><br><b>MAP-X</b> – MIDI mapper: pick a controller
and get a ready-made map for GENRA CHOP (Akai MIDImix, MPD218).</td>
<td><img src="docs/readme/chop/blank.jpg" alt="BLANK" width="160"><br><b>BLANK</b> – blank panel, 2–4 HP, with your
own name and colour; the block blinks with its track.</td>
</tr>
</table>

---

## GENRA TECHNO

> **Discontinued (16 Dec 2026):** no new releases. Its styles move into GENRA CHOP, KUGEL moves to GENRA Extras.

A generative sequencer for techno and club music: 22 styles in 8 families (Detroit, Berlin, Acid, Hard, Melodic,
House, Trance, Electro), five tracks (drums, bass, stab, lead, atmo) and a whole song made live – intro, groove, build,
drop, break, outro. Full manual: [techno/README.md](techno/README.md).

<table>
<tr><td colspan="2"><img src="docs/readme/techno/genra_techno_main.jpg" alt="GENRA TECHNO, page MAIN"></td></tr>
<tr><td colspan="2"><b>GENRA TECHNO</b> – the main module. Page <b>MAIN</b>: style, key, scale, feel and build; five
tracks with NEW, LOCK, MUTE; PERFORM keys (BUILD, DROP, BREAK, FILL), ENERGY and EVOLVE.</td></tr>
<tr><td colspan="2"><img src="docs/readme/techno/genra_techno_song.jpg" alt="GENRA TECHNO, page SONG"></td></tr>
<tr><td colspan="2">Page <b>SONG</b>: the song arranger built in – 64 pattern pads, song list, variations, MAKE SONG.</td></tr>
<tr>
<td width="50%"><img src="docs/readme/techno/grid.jpg" alt="GRID"><br><b>GRID</b> – the same grid editor as in
GENRA CHOP, with the tracks DRUMS, BASS, STAB, LEAD, ATMO.</td>
<td width="50%"><img src="docs/readme/techno/fx.jpg" alt="FX"><br><b>FX</b> – two effect buses (39 effects), HALL
and ECHO, DJ pads, SCHLAG sends; tempo from GENRA TECHNO.</td>
</tr>
<tr>
<td><img src="docs/readme/techno/mod.jpg" alt="MOD"><br><b>MOD</b> – four CV lanes that move with the song: one
movement per part and lane (rise, swell, wave, pump …), GROW for later drops.</td>
<td><img src="docs/readme/techno/kugel.jpg" alt="KUGEL"><br><b>KUGEL</b> – an XY pad with a ball that follows
physics: throw it, gravity, friction, bounce; X, Y, speed and hit out; record its way and loop it.</td>
</tr>
<tr>
<td><img src="docs/readme/techno/schlag.jpg" alt="SCHLAG"><br><b>SCHLAG</b> – sample drum machine, 8 tracks with a
WAV folder each.</td>
<td><img src="docs/readme/techno/drumx.jpg" alt="DRUM-X"><br><b>DRUM-X</b> – 8 synthesized drums, 9 kits.</td>
</tr>
<tr>
<td><img src="docs/readme/techno/mono.jpg" alt="GENRA MONO"><br><b>GENRA MONO</b> – monophonic bass synth.</td>
<td><img src="docs/readme/techno/funke.jpg" alt="FUNKE"><br><b>FUNKE</b> – melody voice with 8 models.</td>
</tr>
<tr>
<td><img src="docs/readme/techno/schmelz.jpg" alt="SCHMELZ"><br><b>SCHMELZ</b> – string machine and pads.</td>
<td><img src="docs/readme/techno/mapx.jpg" alt="MAP-X" width="160"><br><b>MAP-X</b> – ready-made maps for GENRA
TECHNO (Akai MIDImix, MPD218, Novation Launchpad X).</td>
</tr>
<tr>
<td><img src="docs/readme/techno/blank.jpg" alt="BLANK" width="160"><br><b>BLANK</b> – blank panel, 2–4 HP, with your
own name and colour; the block blinks with its track.</td>
<td></td>
</tr>
</table>

---

## GENRA Instruments

22 instruments, most of them ports of open-source firmwares, all in the TECHNO look. They follow GENRA CHOP or GENRA
TECHNO (notes, key and chords) or play on their own. Full manual: [instruments/README.md](instruments/README.md).

![All GENRA Instruments](docs/readme/instruments/00_overview.jpg)

<table>
<tr>
<td width="33%"><img src="docs/readme/instruments/kwasub.jpg" alt="K-WASUB"><br><b>K-WASUB</b> (+ FX) – modern bass
synth: 9 engines per oscillator, 7 filters, wobble on the tempo, 97 presets.</td>
<td width="33%"><img src="docs/readme/instruments/golana.jpg" alt="GOLANA"><br><b>GOLANA</b> (+ FX) – analog-style
poly synth: 2 oscillators, sub, fold, 5 filters, arpeggiator, 55 presets.</td>
<td width="33%"><img src="docs/readme/instruments/umlauf.jpg" alt="UMLAUF"><br><b>UMLAUF</b> (+ FX) – orbit vector
synth: an orbiter travels between four corners, 50 shapes or 27 simulations.</td>
</tr>
<tr>
<td><img src="docs/readme/instruments/grund.jpg" alt="GRUND"><br><b>GRUND</b> (+ FX) – bass voice: 10 models
(upright to 808), 4 amps, drive, octaver, 30 presets by style.</td>
<td><img src="docs/readme/instruments/kessel.jpg" alt="KESSEL"><br><b>KESSEL</b> (+ FX) – drum voices from the LXR
firmware: three drums, snare/clap, cymbal, hi-hat, 25 kits.</td>
<td><img src="docs/readme/instruments/monk.jpg" alt="MONK"><br><b>MONK</b> – formant vocal synth: twelve singers,
five vowels, choir, the singer drawn live.</td>
</tr>
<tr>
<td><img src="docs/readme/instruments/jiant_voice.jpg" alt="VOICE"><br><b>VOICE</b> (+ VOICE BEND) – a formant singer
with words and own lyrics; SPELL, a talking-toy voice, circuit-bent by VOICE BEND.</td>
<td><img src="docs/readme/instruments/jiant_animal.jpg" alt="ANIMAL"><br><b>ANIMAL</b> – animal calls from physical
models: birds, crickets, whistles, wings.</td>
<td><img src="docs/readme/instruments/math.jpg" alt="MATH"><br><b>MATH</b> – bytebeat and floatbeat formulas played
as an instrument or running on their own.</td>
</tr>
<tr>
<td><img src="docs/readme/instruments/kurbel.jpg" alt="KURBEL"><br><b>KURBEL</b> – hurdy-gurdy with drones, buzzing
trompette and a crank, plus a shawm; medieval temperaments.</td>
<td><img src="docs/readme/instruments/swarm.jpg" alt="SWARM"><br><b>SWARM</b> – a drone made of virtual devices
around: their addresses and clocks become notes, timbres and rhythm.</td>
<td><img src="docs/readme/instruments/lied.jpg" alt="LIED"><br><b>LIED</b> – a text singer: four lines of lyrics,
sung syllable by syllable (eSpeak NG, 12 languages).</td>
</tr>
<tr>
<td><img src="docs/readme/instruments/canta.jpg" alt="CANTA"><br><b>CANTA</b> – a singing voice for Japanese
syllables, scat and vowels, a harmony voice; four pixel singers.</td>
<td><img src="docs/readme/instruments/miaou.jpg" alt="MIAOU"><br><b>MIAOU</b> – a toy keyboard: chip piano, FM bells,
organ, banjo and a meow; a pixel cat watches the notes.</td>
<td><img src="docs/readme/instruments/saurus.jpg" alt="SAURUS"><br><b>SAURUS</b> – creature calls from a bird to a
sauropod: roar, bark, hoot, trill; twenty creatures as presets.</td>
</tr>
<tr>
<td><img src="docs/readme/instruments/fumi.jpg" alt="FUMI"><br><b>FUMI</b> – a koto with just tuning, Japanese
scales, trills and left-hand ornaments, six FM instruments.</td>
<td></td><td></td>
</tr>
</table>

---

## GENRA Neon Punk

Seven experimental synths in the neon look; they take notes, key and chords from GENRA TECHNO or GENRA CHOP.

<table>
<tr>
<td width="33%"><img src="neon/docs/panels/welle.png" alt="WELLE"><br><b>WELLE</b> – wavetable synth: 32 tables and
your own WAVs, six warps, unison, MOTION, MUTATE, FREEZE.</td>
<td width="33%"><img src="neon/docs/panels/nebel.png" alt="NEBEL"><br><b>NEBEL</b> – every note a cloud of up to
8 voices, five textures, three huge reverbs.</td>
<td width="33%"><img src="neon/docs/panels/woge.png" alt="WOGE"><br><b>WOGE</b> – scanned synthesis: a string of
masses on springs, read at the pitch of the note.</td>
</tr>
<tr>
<td><img src="neon/docs/panels/puls.png" alt="PULS"><br><b>PULS</b> – pulsar synthesis: a train of pulses with two
formants, from rhythm into tone.</td>
<td><img src="neon/docs/panels/glas.png" alt="GLAS"><br><b>GLAS</b> – an ANS synthesizer: paint on the glass, a head
plays it in time.</td>
<td><img src="neon/docs/panels/flut.png" alt="FLUT"><br><b>FLUT</b> – a tidal drone: up to six voices, a slow tide
makes it louder, brighter and denser.</td>
</tr>
<tr>
<td><img src="neon/docs/panels/kehle.png" alt="KEHLE"><br><b>KEHLE</b> – vocoder with 8 to 32 bands and seven
characters (classic, whisper, choir, talkbox …).</td>
<td></td><td></td>
</tr>
</table>

---

## WING-LINK

A bridge between VCV Rack and a Behringer WING over USB: tracks as USB audio, names, colours and icons on the WING
channels, faders, pan, sends, mute and solo in both directions. Full manual: [winglink/README.md](winglink/README.md).

![WING-LINK](docs/readme/winglink/winglink16.jpg)

**WING-LINK** – the main module: 16 tracks, MIRROR with routing, stereo pairs. **WING-LINK X** adds more WING
channels and can be chained:

![WING-LINK with two WING-LINK X](docs/readme/winglink/winglink16_x.jpg)

<table>
<tr>
<td width="33%"><img src="winglink/docs/panels/wingfx.png" alt="WING-FX"><br><b>WING-FX</b> – the WING's 16 effects
from Rack, delays in Rack's tempo.</td>
<td width="33%"><img src="winglink/docs/panels/wingeq.png" alt="WING-EQ"><br><b>WING-EQ</b> – six bands, low and high
cut of a WING channel, with the curve.</td>
<td width="33%"><img src="winglink/docs/panels/wingdyn.png" alt="WING-DYN"><br><b>WING-DYN</b> – gate and compressor
of a WING channel, with curves and envelopes.</td>
</tr>
<tr>
<td><img src="winglink/docs/panels/wingknobs.png" alt="WING-KNOBS"><br><b>WING-KNOBS</b> – the WING's custom controls
as CV: 8 knobs and 8 buttons.</td>
<td><img src="winglink/docs/panels/wingin.png" alt="WING-IN"><br><b>WING-IN</b> – audio from the WING into Rack, the
source chosen on the WING.</td>
<td><img src="winglink/docs/panels/wingrec.png" alt="WING-REC"><br><b>WING-REC</b> – every track as its own WAV, one
folder per take with markers; drives the WING's SD recorder.</td>
</tr>
</table>

---

## For developers

- Shared code in `shared/src`: GRID (`gridx/`), FX (`fxx/`), SCHLAG, DRUM-X (`jiant/`), GENRA MONO, FUNKE, SCHMELZ,
  MAP-X, Follow and the link hub; the look per package in `core/Palette.hpp` (`GENRA_LOOK` in the Makefile).
- One GitHub Actions workflow per plugin (`.github/workflows/build-*.yml`; Windows, Linux and Mac through `unix.yml`);
  it runs only when its folder or `shared/` changes. Releases: `.github/workflows/release.yml` with the notes in
  `.github/release-notes/`.
- The former plugin **GENRA** (GENRA, ABLAUF, ABLAUF MINI, MIX, STOTTER, GENRA FX, GENRA BOX) was dropped in the
  2026 rebuild; its code stays in the history (branches `dev` and `main`). How the rebuild went: `docs/UMBAU.md`.
- Panel look: `docs/DESIGN.md`.

License: GPL-3.0-only. Third-party code and its licenses: `licenses/` and the `licenses/` folder of each plugin.
