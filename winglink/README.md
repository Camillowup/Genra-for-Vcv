# WING-LINK for VCV Rack

A bridge from VCV Rack to the Behringer **WING** (built and tested with the WING COMPACT) over **one USB cable**, in the
look of GENRA TECHNO. Plugin version **2.11.0**, 8 modules: WING-LINK, WING-LINK X, WING-FX, WING-EQ, WING-DYN,
WING-KNOBS, WING-IN, WING-REC.

![WING-LINK](../docs/readme/winglink/winglink16.jpg)

- **WING-LINK**: 16 tracks, with **SYNC** (Rack › WING) and **MIRROR** (WING › Rack, routing included).
  **WING-LINK X**: 8 more tracks, chainable (up to 4, so up to 48 channels). **WING-FX**: the WING's 16 effects.
  **WING-EQ**: EQ and filters of a channel. **WING-DYN**: gate and compressor of a channel. **WING-KNOBS**: the WING's
  custom controls as CV. **WING-IN**: audio from the WING into Rack. **WING-REC**: every track as a WAV in Rack, plus
  the WING's SD cards.
- All the other modules connect **by themselves** when there is only one WING-LINK in the patch. Otherwise
  right-click › *Connect to WING-LINK*, or dock them (X to the right of WING-LINK, FX to its left).
- **Audio**: what goes into the AUDIO jacks lands directly on the WING's USB inputs. WING-LINK is an audio output of
  its own (like Rack's Audio module); no Audio-16 module needed.
- **Control** over USB MIDI, both ways: fader, pan, mute, solo and two sends (FX 1 / FX 2 to buses of your choice).
- **Name, colour and icon** of each track are set on the panel and go straight to the WING channel.
- **CV**: move fader, pan and sends by CV (the faders move along, on the WING too). Outputs: fader as 0–10 V and mute
  as a gate.

![WING-LINK with two WING-LINK X](../docs/readme/winglink/winglink16_x.jpg)

## Installing

Download the file for your system from [**Releases**](https://github.com/Camillowup/Genra-for-Vcv/releases)
(tags `WingLink-v…`):

| System | File |
|---|---|
| Windows | `WingLink-2.x.x-win-x64.vcvplugin` |
| Linux | `WingLink-2.x.x-lin-x64.vcvplugin` |
| Mac with Apple chip (M1 …) | `WingLink-2.x.x-mac-arm64.vcvplugin` |
| Mac with Intel | `WingLink-2.x.x-mac-x64.vcvplugin` |

1. Copy the file into the plugins folder of the Rack user folder (in Rack: *Help › Open user folder*, then
   `plugins-win-x64`, `plugins-lin-x64`, `plugins-mac-arm64` or `plugins-mac-x64`). Delete an older
   `WingLink-…vcvplugin` file and the `WingLink` folder there first.
2. Restart Rack.

Windows is tested; Linux and Mac are built but not tested yet. On a Mac the WING needs no driver; pick *Core Audio* ›
*WING* as the audio device in WING-LINK.

**Development builds:** every push builds. Under **Actions** open the green run of *Build WING-LINK* and download
`winglink-windows`, `winglink-linux`, `winglink-mac-arm64` or `winglink-mac-x64` under **Artifacts**. GitHub deletes
these after 90 days; releases stay.

## Setting up (once)

1. **Driver** (Windows only): install the WING's Windows ASIO driver from behringer.com, restart the PC.
2. **Connect the WING by USB.**
3. **On the WING**:
   - *Setup › USB Audio*: **48 channels** (by default WING-LINK sends track 1 → USB 1 and so on).
   - *Setup › Remote › MIDI Remote Control*: for **USB**, allow channel control (fader/mute/pan), **SYSEX** and FX
     control. Without SysEx only fader, mute and pan work (coarser); names, colours, icons, solo, sends and MIRROR
     don't.
4. **In Rack**: *Engine › Sample rate* **48 kHz**. Drag WING-LINK into the rack: it finds the WING by itself (MIDI and
   audio, ASIO first). The display shows whether everything is connected.
5. Set START CH to the channels where Rack's sound should land, switch on **ST** for the stereo pairs you want, then
   press **SYNC**: WING-LINK sets the source of these channels to the matching USB inputs (stereo where ST is on) and
   sends names, colours and icons. If the routing on the desk already fits (a snapshot, an earlier SYNC), a new
   WING-LINK takes it over by itself – no SYNC needed. If it doesn't fit, the display says
   **WING ROUTING ≠ RACK · SYNC OR MIRROR** in yellow.
6. Or the other way round: set it all up on the WING and press **MIRROR** – WING-LINK takes it over.

## In Ableton Live (Rack Pro as a plugin)

- Ableton gets the audio interface (WING ASIO). In WING-LINK pick the driver **DAW** for audio: the tracks go to the
  plugin outputs 1–16 (display: *AUDIO → DAW 1–16 (to WING USB …)*). In Ableton route each output n to WING output n
  (audio track: *Audio From* = Rack track, channel 3/4 …; *Audio To* = Ext. Out).
- WING-LINK still opens MIDI directly: in Ableton switch off Track/Sync/Remote for the WING's MIDI ports (Windows lets
  only one program open a MIDI port). Ableton doesn't pass SysEx to plugins, so the DAW MIDI driver doesn't work.

## Operation

- **SYNC** (Rack › WING): sends names, colours, icons and the USB routing to the WING, then reads fader, pan, mute,
  solo and sends back from the WING.
- **MIRROR** (WING › Rack): reads everything from the WING again – names, colours, icons, faders, mutes – and takes over
  the routing: a channel on USB gets its sound from Rack through exactly that USB input; a stereo channel becomes a
  stereo pair. Channels on the WING's own inputs (e.g. CH 13–16 on LCL 1–4) **keep them**: their AUDIO jack stays
  free and SYNC leaves them alone (right-click › USB channels undoes that). Each WING-LINK X has a SYNC and a MIRROR
  of its own for its 8 tracks (in the same places as on WING-LINK); SYNC and MIRROR on WING-LINK take the whole chain.
- A WING-LINK X put in takes the WING's values for its tracks (nothing of it is sent first).
- **Stereo pairs (ST)**: the switch **ST** between two tracks (1|2, 3|4 …) makes them one stereo channel on the WING
  with one fader (source two USB inputs, e.g. USB 9/10). In Rack the jacks become **AUDIO L** and **AUDIO R**; both
  tracks keep their controls and move together. One display spans both tracks (STEREO, L + R LINKED). The tracks after
  a pair move up one WING channel. ST off: two mono tracks again.
- **Track display**: name, colour, icon, the WING channel and where it takes its signal from
  (“CH 3 · USB 3”, “CH 13 · LCL 1”, “WING CH 9 · USB 9/10”).
- **START CH − / +** pages the **view**: which WING channels the faders, knobs and displays show (CH 41–48 are AUX 1–8
  on the WING). The sound of the AUDIO jacks stays where it is: **SYNC** sets it (from the channel START CH is on when
  you press it). **STEP** next to START CH: − / + jump by 8 (default) or by 1 channel (click or right-click).
- **WING-LINK X**: 8 more tracks, chainable up to 4 (dock them to the right). Each takes the next WING channels; its
  own START CH pages it on its own. The display shows its place: *LINKED · X 1 OF 2*.
- **Assign a track freely**: right-click a track's display › *WING channel*: *Auto* (follows START CH) or a fixed
  channel, aux, bus, main, matrix or DCA. Fixed tracks stay put when START CH moves (• in the display). On bus, main
  and matrix FX 1 / FX 2 are grey, on DCA also PAN and SOLO; AUDIO only works on channels and aux.
- **Names, colours and icons belong to the WING channel** and go both ways: named on the desk, it shows in Rack; named
  in Rack (Enter or wait a moment), it goes to the desk. If the channel is linked to its source on the desk (default),
  the WING shows the source's name/colour/icon (e.g. USB 1) – then WING-LINK reads and writes there.
- Click a track's **colour bar**: next colour. Click the **icon** (large, left of the name): next icon group.
  Right-click the track: all colours and icons. **Name**: click into it and type (max. 16 characters, ASCII only).
- **SD recorder** (WING-LIVE card): click one of the two cards at the top to start or stop recording on SD 1 or SD 2.
  Red = recording with the running time, otherwise the free time. **TRACKS 8 / 16**: how many tracks the WING records.
- When it connects, WING-LINK takes the WING's positions (the WING wins). If the WING rejects something, its message
  shows in the display for a moment (and in the right-click menu).
- Right-click the module: audio device, USB channels, MIDI ports by hand, buses for FX 1 / FX 2, read everything again.
- **MIDI-MAP**: every control can be learned with Rack's MIDI-MAP, also the SD cards, STEP, colour and icon per track,
  ST and MIRROR.

## WING-FX

![WING-FX](docs/panels/wingfx.png)

- Below the effect name a **small graphic**, live from the knobs: reverb tail, echoes, LFO, EQ curve, curve …
- Shows 4 FX slots; **SLOTS − / +** pages through FX 1–16, by 1 or 4 slots (**STEP**, click).
- Right-click one of the four parameter knobs: which parameter of the effect it turns (saved per effect).
- **Pick an effect**: click the model › *PREMIUM* (reverb, delay, modulation, pitch – FX 1–8 only) or *STANDARD* (EQ,
  dynamics, amps …).
- **ON**, **MIX** and four parameters per effect (the names change with the effect), all both ways and by CV (0–10 V).
- **Tempo**: *SYNC on*: the delays take Rack's tempo (CLOCK IN or TAP). *SYNC off*: the tempo comes from the WING (tap
  it there), CLOCK OUT passes it on to Rack. Resolution of CLOCK IN / OUT by right-click (default 16ths).
- On the WING also allow **FX control** for USB under *Setup › Remote › MIDI Remote Control*.

## WING-EQ

![WING-EQ](docs/panels/wingeq.png)

- The **standard EQ (STD)** of a WING channel: LOW, BAND 1–4, HIGH with GAIN, FREQ and Q, LOW and HIGH as shelves
  (a peak by right-click), plus the channel's **LO CUT** and **HI CUT**. All both ways.
- At the top the **curve**, computed from the knobs; each band a coloured dot. **Drag a dot**: left / right FREQ,
  up / down GAIN; mouse wheel on it: Q; double-click: 0 dB; Shift: fine; Ctrl+Z undoes. While dragging, the display
  shows the band's values. (A cable at the band's GAIN or FREQ: that direction stays with the cable.)
- **Channel**: a new WING-EQ follows the channel picked with **SELECT** on the WING. Click the display: follow a track
  of WING-LINK, follow SELECT, or pick a channel; ◀ ▶ pages through CH 1–40 and AUX 1–8.
- **ON** switches the EQ, **FLAT** sets all gains to 0 dB.
- **CV**: GAIN ±5 V = ±15 dB, FREQ / Q / LO CUT / HI CUT 0–10 V, EQ ON as a gate.
- If the channel uses another EQ model on the WING (SOUL, E88 …), the display warns: WING-EQ only controls the STD EQ.

## WING-DYN

![WING-DYN](docs/panels/wingdyn.png)

- **Gate** (THRESH, RANGE, ATT, HOLD, REL, ACC) and **compressor** (THRESH, RATIO, GAIN, MIX, KNEE, ATT, HOLD, REL,
  PEAK/RMS, LIN/LOG, AUTO) of a channel, both ways. Channel as in WING-EQ (track, SELECT, ◀ ▶).
- Two pictures from the knobs: the curve (IN → OUT) and the course in time.
- **CV** 0–10 V over the whole range, GATE ON / COMP ON as gates. Patched CV wins over the WING.
- Only the STD models **GATE** and **COMP**; with another model the display warns.

## WING-KNOBS

![WING-KNOBS](docs/panels/wingknobs.png)

- 8 knobs and 8 buttons of the WING as CV: knobs 0–10 V, buttons as gates (10 V), each with LEVEL.
- On the WING set the custom control to **MIDI CC, channel 6, 7 or 8** (WING-LINK uses the other channels itself);
  buttons may send notes too.
- Learning: click a slot (it blinks), then move the knob / press the button on the WING. Right-click a slot: learn
  again, forget, rename.

## WING-IN

![WING-IN](docs/panels/wingin.png)

- 8 USB outputs of the WING (**USB n OUT**, WING → computer) as 8 strips with level, meter and output (±5 V).
  ◀ ▶ picks the block (USB 1–8 OUT, 9–16 OUT …).
- Click a strip's source: an input of the WING (LOCAL, AUX, A, B, C, SC, USB IN) or a channel, aux, bus, main or matrix
  (PRE/POST, L+R/L/R). Channels and buses go through the user signals **USR 1–8** (strip 1 = USR 1 …). **SYNC** writes
  the routing to the WING; on loading WING-LINK reads it back.
- The audio comes through WING-LINK's audio device; it needs inputs for that (set enough USB channels on the WING).
- Naming: **USB n IN** = Rack → WING (WING-LINK), **USB n OUT** = WING → Rack (WING-IN).

## WING-REC

![WING-REC](docs/panels/wingrec.png)

Records every track as its own WAV in Rack and drives the WING's SD cards (WING-LIVE) – both with one REC.

- **Targets RACK / SD 1 / SD 2** (top): where the next take goes. The big **REC** starts all of them at once; REC again
  or **STOP** ends it.
- **SYNC on**: REC only arms (blinks); the take starts with RUN of GENRA TECHNO or GENRA CHOP (already running: on the
  next bar) and ends with its STOP – every WAV starts on the one. Without them, the inputs **RUN** (gate) and
  **CLOCK** (16ths) do it. **SYNC off**: REC starts at once.
- **Tracks**: 1–16 from WING-LINK, 17–24 from WING-IN (so with the WING's effects), without cables. A cable in
  **IN 1–16** takes over the track. Click a track: the red dot goes off, it is not recorded.
- **ST** under a pair: the two become one stereo WAV. If the source is stereo on the WING, WING-REC switches it by
  itself (as soon as the WING reports it); the button changes it at any time.
- **MARK** (button, trigger): a marker. In addition every new song part of the SONG page of GENRA TECHNO / GENRA CHOP
  sets a marker with its name (INTRO 1, DROP 1 …; right-click: can be switched off). Markers land as cue points in the
  WAVs (Reaper and Audacity read them) and on the SD card (numbered).
- **Folder**: pick it once by right-click (default: `Rack2/WING-REC`). One subfolder per take,
  `date time genre`, with `01 Kick.wav` … (24 bit, by right-click 32-bit float), `Markers.txt` (bar, time, name) and an
  **Ableton set** (Live 12) with all tracks, the tempo and the markers as locators.
- **SD CARDS**: CARD picks card 1, 2 or both for PLAY / PAUSE / STOP, markers ◀ ▶, MODE (PLAY, A→B, LOOP) and SESSION
  (open a session; the card must be stopped). TRACKS: how many tracks the cards record (8 / 16 / 32). After the stop
  the SD session gets a name (date, genre).
- **SPLIT**: pick the folder of an SD session (with `00000001.WAV` …) – WING-REC splits the multichannel files into one
  mono WAV per track (`01 SD 1.wav` …) in a new folder in the recording folder.
- Jacks: triggers **REC, STOP, MARK, SD PLAY** (play/stop of the picked card), gates **REC** and **SD PLAY**.
- Not checked on a WING yet: the SD commands (markers, sessions, play mode, session names) and the Ableton set.

## Good to know

- Connected displays glow green.
- A Rack Audio module already running on the WING (e.g. for monitoring on USB 1–2) doesn't disturb, as long as it uses
  other USB channels than WING-LINK.
- If you change the USB channel count or the sample rate on the WING, USB disconnects for a moment; WING-LINK connects
  again by itself.
- Not checked on a real WING yet: the order of the colours, solo by remote, the MIDI port name of the WING COMPACT, ON
  of the effects (it goes through the WING's insert switch). Feedback welcome in the issues.

## Building

With GitHub Actions (`.github/workflows/build-winglink.yml`; Windows, Linux and Mac on every change of `winglink/` or
`shared/`). Releases come from `.github/workflows/release.yml`. Panels: `tools/panels/winglink_panel.py real` and
`tools/panels/wingfx_panel.py real` (write `res/*.svg` and the layout headers), preview with `preview OUT.png RACK`.
The effect list: `tools/fx_models.py` writes `src/WingFxModels.hpp` from `tools/data/wing_fx_params.json`.

Where things are: `docs/UEBERSICHT.md`; open wishes: `docs/MERKLISTE.md`.

License: GPL-3.0. Protocol after Patrick-Gilles Maillot's “WING Remote Protocols”.
