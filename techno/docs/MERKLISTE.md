# GENRA TECHNO – Merkliste (nur Offenes)

Stand 25. Nov. 2026, nach Build 2.0.10 (dev, kein Release).

**Gebaut, zu testen (GENRA TECHNO 2.5.0, 02.12.2026)** – SCHLAG DRAW rechts neben SCHLAG stecken (ohne Kabel; im Panel
leuchtet oben rechts das Licht); Klick setzt / wählt, zweiter Klick auf den gewählten löscht bzw. schaltet GENRA aus;
GRAB stellt die Zeilen auf ONLY. Neue Dropdown-Einträge durchprobieren, Unpassendes wieder raus:
- **SCHLAG DRAW** (02.12.2026, Skizze freigegeben: Project-2501 `entwuerfe/schlag-draw/schlag_draw_chop.png`): neuer
  Expander (~26 HP) rechts an SCHLAG, ohne Kabel, in **beiden Paketen** (CHOP und TECHNO, Look nach Paket; Code in
  `shared/` wie SCHLAG).
  - Raster 8 Zeilen (KICK…PERC) × 16 Schritte; BAR 1–4 wählt den Takt, LEN 1/2/4 Takte; GENRA blendet GENRA-Schläge
    ein/aus, FOLLOW springt mit dem laufenden Takt. Klick setzt/löscht einen eigenen Schlag (Höhe = VEL).
  - Pro Zeile **ADD / ONLY** (dazu oder statt GENRA) und **M** (nur die eigenen Schläge stumm).
  - **GENRA-Schläge änderbar:** Klick schaltet einen GENRA-Schlag ab (Rahmen mit Strich), bleibt auch nach NEW bis CLEAR.
    **GRAB** übernimmt die GENRA-Schläge des aktuellen Musters in die Zeichnung (dann frei änderbar, Zeile auf ONLY).
  - Regler **VEL, CHANCE, SWING** (SWING folgt GENRA) und **TUNE (±12), DECAY, REPEAT (1–4 im Schritt)** – für den
    ausgewählten Schlag (auch GENRA-Schläge) und neue Schläge; Feld **HIT** zeigt Auswahl und Werte.
  - Tasten COPY BAR, PASTE, CLEAR ROW, UNDO, CLEAR ALL. Eingänge CLEAR, BAR, VEL; Ausgänge TRIG und VEL (poly 8).
  - Eine Zeichnung für alles, im Patch gespeichert. **Später (offen):** Zeichnung pro ABLAUF-Pad.
- **Neue ATMO-Arten** (02.12.2026, Skizze Project-2501 `entwuerfe/techno-atmo/techno_atmo_modes.png`): nach DRONE, PAD,
  HIGH DRONE hinten anhängen: **SWELL** (Akkord schwillt über 2 Takte an und ab), **GATE** (16tel-Gate auf liegendem
  Akkord), **DUB ECHO** (Offbeat-Akkord mit leiser werdenden Echos), **SHIMMER** (hohe Akkordtöne langsam nacheinander),
  **BELLS** (wenige hohe Töne, lang klingend). Folgen den Akkorden des Stils; alte Patches unverändert. Zum
  Durchprobieren. Bass, STAB, LEAD: nichts ergänzen (Bastian, 2.12.).

Zu testen (02.12.2026, TECHNO 2.4.1): **MIDI-Export folgt BARS** – bei 1 / 2 Takten nur diese Takte (Muster,
LIVE-Song, GRID, ABLAUF).

Zu testen (01.12.2026, TECHNO 2.3.2 / CHOP 2.14.1): **MOTIV-DENS** – 0 = keine Melodie, langsam hineindrehen: erst
einzelne Töne und Pausen-Takte, Mitte ~5 Töne/Takt, oben dicht (TECHNO gemessen: 0 / 1.0 / 3.4 / 4.9 / 7.4 / 10.2 Töne
pro Takt bei 0 / 5 / 30 / 50 / 75 / 100 %). TECHNO erzeugt neu beim Drehen, CHOP dünnt live aus.

Zu testen (02.12.2026, CHOP 2.15.0 / TECHNO 2.4.0): **BARS** neben STYLE – 1 Takt / 2 Takte (Takt 1 + Takt 4) / 4,
auch Mausrad und MIDI-MAP; Spurzeilen im Display folgen; eigene Spurlänge (LEN/GRID) hat Vorrang; zurück auf 4 = alles
wieder da.

## Zu testen in Rack
- 2.3.1 (01.12.2026): MOTIV – Töne ausserhalb des Umfangs jetzt um Oktaven verschoben (klingt die LEAD sauber in der
  Tonleiter?); BLANK TECHNO: Hellblau blinkt mit STAB, Orange leuchtet ruhig. Offen bleibt: `MotivRules.hpp` als eine
  gemeinsame Kopie nach `shared/` (techno und chop/src/hh sind gleich bis auf den Kopf).
- 2.3.0 (01.12.2026): MOTIV-Zweig und Launchpad-Lichter in einem Build (Zweig `umbau`) – läuft beides wie vorher?
  Neues Modul BLANK TECHNO: Rand ziehen (2/3/4 HP), Doppelklick und Namen tippen (Enter), Klick/Mausrad aufs
  Klötzchen, Blinken mit Drums/Bass/Melodie/Pads und Hellblau = STAB (ab 2.3.1), Rechtsklick (Hide name, Blink, Width), Patch
  speichern und neu laden.
- 2.2.1: MAKE SONG neu drücken – läuft im BUILD, DROP und BREAK jetzt dasselbe Motiv? Display MAIN: kleine Spuranzeige
  oben rechts, Song-Leiste unten, Klick auf einen Teil springt (LIVE und SONG), < PART / PART > in der Mitte.
- 2.2.0 (Zweig `motiv`, Testbuild): MOTIV statt LEAD – klingen die Motive besser als die alte LEAD-Spur? Feld MOTIF
  (AUTO und die 8 Gruppen, Mausrad, MIDI-MAP), NEW/LOCK, VARY, DENS, RANGE, OCT drehen dasselbe Motiv; die Teile
  (INTRO sparsam, BUILD steigt, DROP hoch, BREAK lange Töne, OUTRO kürzer und Schluss auf dem Grundton); Rechtsklick ›
  MOTIV density per part; LEAD-Ausgänge, GRID, SAVE TO PAD, MIDI-Export. Spuranzeige im Display (läuft der Step mit?
  stimmt sie mit dem Gehörten?). Seite SONG: grössere Zeitleiste, Liste mit drei Zeilen, Pads, Spuranzeige unter SONG
  MODE; Klick in die Zeitleiste springt am nächsten Takt (nur im SONG-Modus, während der Song läuft).
- 2.0.10: versteckte Taste PATTERN / LIVE SONG mit GENRA MAP-X 2.2.0 (MPD218 Bank A, Pad 14): jeder Druck schaltet um,
  auch nachdem mit der Maus umgeschaltet wurde. Dazu alle Tasten über MAP-X (MAP-X hält sie, solange das Pad gedrückt
  ist): kommt jeder Druck an?

## Später
- MOTIV: Quelle FOLDER (eigener MIDI-Ordner, aus Plan 23.11.), KEY-Modus (ein Ton pro Trigger) – im Hauptmodul noch
  nicht drin. Neunte Gruppe Liquid Drum and Bass, sobald MIDIs da sind (tools/motiv_regeln.json, tools/motiv_rules.py).
  Danach MOTIV und die Spuranzeige auch in GENRA CHOP (eigene Skizze zuerst).
- Falls MAP-X-Drücke trotzdem verloren gehen: die Tasten aller vier Module (TButton) im Audioteil auswerten statt im
  Zeichnen (`step()`), wie bei GENRA; dann reicht auch ein kurzer Druck von MIDI-MAP oder anderen Mappern.
- 2.0.9 KUGEL: Ball werfen (ziehen und loslassen), GRAVITY/TILT (Endlos-Regler, Pfeil im Pad), FRICTION, MASS, BOUNCE,
  die fünf WALL-Arten, RANGE an X/Y/SPEED, SMOOTH, HIT; KICK, HOLD, GATE/VEL, PUSH X/Y; REC startet am nächsten Takt,
  LOOP spielt synchron (mit GENRA und GENRA TECHNO per Follow, mit CLK in 16tel/8tel/Vierteln/24 PPQN, ohne beides
  120 BPM), RESET setzt auf Takt 1; Presets; MIDI-MAP auf Regler, Felder, Tasten, Preset; Loop bleibt im Patch gespeichert.
- 2.0.8: PATTERN (statt MAIN) als Schleife; ABLAUF auf PATT: Pad antippen, PLAY in ABLAUF oder im Hauptmodul – das Pad
  läuft als sein Teil (BREAK 2 als Break), anderes Pad am nächsten Takt; BUILD/DROP/BREAK 8 Takte über der Schleife;
  Felder (STYLE, KEY, SCALE, FEEL, BUILD, TYPE, SONG FORM, MOD TARGET/BARS) per MIDI-MAP.
- 2.0.7: MIDI-MAP auf PLAY, STOP, NEW, LOCK, REC usw. lernen und drücken; MOD-PRESET mit einem Regler.
- 2.0.6: Familien BASS und GARAGE (12 Stile) nach Gehör, FEEL AUTO/FULL/HALF, STYLE-Liste mit Untermenüs, Wobble- und
  Reese-Bass mit GENRA-Bässen, Swing bis 66 %.
- 2.0.5: MOD-Tabelle mit Abschnitten als Spalten (Klick, Mausrad, Kopf blättert), IN / IN SEC / IN × SEC mit LFO,
  Abschnitts-Buchsen (Namen hell/grau, Tooltip), gestrichelte Linie im Display; ABLAUF-Zeitleiste (Klick, Rahmen),
  ROW CV 0–10 V über alle Zeilen, RST im Stillstand; MAIN/LIVE SONG unter PLAY; KEY/SCALE folgen dem Pattern;
  RUN als Gate; PATT-Änderungen aufs letzte Pad; LINK orange beim Rückfall; alte Patches laden.
- 2.0.4: ABLAUF-TRANSPORT (LOOP grau in PATT), Farben (PLAY grün, NEW orange, Modus blau), ein UNDO für Hauptmodul + GRID
  (auch KEY/STYLE), LOCK schützt vor jedem Neu-Erzeugen, Änderungen im SONG-Modus bleiben auf dem Pad, zweimal drücken
  bei GRID CLEAR / ABLAUF DELETE, Randomize, LEN auf 0, Reset.
- 2.0.3: ABLAUF TAKE LIVE (zweimal drücken): Pads pro Abschnitt, Zeilen wie im LIVE-Song, klingt gleich; UNDO; FORM-Feld lesbar.
- 2.0.2: SCALE-Dropdown (Wechsel behält Rhythmus), Follow mit GENRA/GENRA Instruments 2.40.0 (Bass, Melody, Pad, Drums, Stab), Presets folgen dem Stil.
- 2.0.1: MAIN-Loop beim Start, LIVE SONG, Klick in die Zeitleiste (Sprung am Taktende), < PART / PART >, kürzeres Intro.
- Hauptmodul allein: PLAY, LIVE-Song läuft durch (Intro bis Outro), Builds hörbar verschieden, PERFORM, FILL, MUTE/LOCK.
- GRID: Noten setzen/löschen/ziehen, END-Marke, Lanes, UNDO/REDO, REC über MIDI.
- ABLAUF: Pad speichern, Varianten, MAKE SONG, SONG + PLAY, LOOP, Export.
- MOD: Matrix, Song-View, Ausgänge an einem Filter; ohne Hauptmodul über CLK/PART.
- Schriftgrösse im Display bei 100 % Zoom (Entscheid nach dem Test).

## Für später (entschieden, noch nicht gebaut)

- **Idee (01.12.2026): Behringer BCR32 in MAP-X** – fertige Belegung für GENRA CHOP und GENRA TECHNO, sobald Bastian
  ihn hat (32 Drückregler mit LED-Ringen, 20 Tasten): Ringe zeigen die Werte (Rückmeldung über MAP-X wie die
  Launchpad-Lichter), z. B. pro Spur DENS/VARY/OCT…, Drücken = NEW/LOCK. Skizze der Belegung zuerst.

- KUGEL: versteckte Parameter BALL X / BALL Y, damit man den Ball mit einem XY-Pad oder Joystick am Controller führen
  kann (beim Loslassen fliegt er mit Schwung weiter).

- Weitere Module: GENRA TECHNO CHORD, danach GENRA TECHNO ACID.
- Look kann später noch geändert werden (vorerst dunkler GENRA-Look mit Spurfarben).
