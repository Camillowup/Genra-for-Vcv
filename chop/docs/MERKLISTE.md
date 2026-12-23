# Merkliste GENRA CHOP (offen)

Nur Offenes. Gebaut wird erst, wenn ausdrücklich „bauen“ kommt; vorher wird jedes Panel als Entwurf gezeigt.
Kein Release ohne ausdrückliches Okay.

**Gebaut, zu testen (GENRA CHOP 2.17.0, 02.12.2026)** – SCHLAG DRAW rechts neben SCHLAG stecken (ohne Kabel; im Panel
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
- **Neue Bass-Arten** (02.12.2026, Skizze Project-2501 `entwuerfe/chop-bass/chop_bass_modes.png`): im Bass-Dropdown
  nach FOLLOW, ROOT+5, WALK, 808 hinten anhängen: **FUNK** (das vorhandene BM_FUNK direkt wählbar), **ROLLING** (16tel
  um den Offbeat wie TECHNO), **DRILL** (808 mit Glides und Triolen-Hüpfern), **SUB** (ein langer Ton pro Akkord),
  **OCTAVE** (Achtel Grundton/Oktave). Folgen Akkorden/KEY, DENS wie bisher; alte Patches unverändert (Index bleibt).
- **Neue Drum-Grooves** (02.12.2026, Skizze `entwuerfe/chop-bass/chop_drum_grooves.png`): im Drum-Dropdown nach STYLE,
  HALF, DOUBLE, LAID BACK, DRUNK, MINIMAL hinten anhängen: **BOUNCE** (schwerer Shuffle, Triolen-Gefühl, Ghost-Snares),
  **ROLLS** (Trap-Hat-Wirbel, Kick sparsam), **BREAK** (Breakbeat, Ghost-Snares, bewegte Kick), **BUSY** (Ghost-Kicks,
  Percs, 16tel-Hats), **4/4** (Four on the floor, Snare/Clap auf 2 und 4).
- **Neue Pad-Arten** (02.12.2026, Skizze `entwuerfe/chop-bass/chop_pad_modes.png`): nach SUSTAIN, STAB, SWELL hinten
  anhängen: **PULSE** (Achtel-Pumpen, Sidechain-Gefühl), **OFFBEAT** (kurze Akkorde auf dem Offbeat), **STRUM** (Töne
  nacheinander, dann liegend), **GATE** (16tel-Gate auf liegendem Akkord), **LONG** (ein Akkord alle 2 Takte, leise).
  Alle zum Durchprobieren; was nicht gefällt, fliegt wieder raus.

Zu testen (02.12.2026, CHOP 2.15.0 / TECHNO 2.4.0): **BARS** neben STYLE – 1 Takt / 2 Takte (Takt 1 + Takt 4) / 4,
auch Mausrad und MIDI-MAP; Spurzeilen im Display folgen; eigene Spurlänge (LEN/GRID) hat Vorrang; zurück auf 4 = alles
wieder da.

Zu testen (02.12.2026, CHOP 2.16.0): **Transienten-Erkennung** – Rechtsklick › Transient detection › New / Old
umschalten und im Wellenbild vergleichen (New verteilt die Schnitte, findet auch weiche Anschläge); **NEW ALL** behält
CHOPS und MOVE; **MIDI-Export** bei BARS 1 / 2 nur diese Takte (auch GRID und Pad-Export im ABLAUF; der ABLAUF-Song
noch nicht).

Zu testen (01.12.2026, TECHNO 2.3.2 / CHOP 2.14.1): **MOTIV-DENS** – 0 = keine Melodie, langsam hineindrehen: erst
einzelne Töne und Pausen-Takte, Mitte ~5 Töne/Takt, oben dicht (TECHNO gemessen: 0 / 1.0 / 3.4 / 4.9 / 7.4 / 10.2 Töne
pro Takt bei 0 / 5 / 30 / 50 / 75 / 100 %). TECHNO erzeugt neu beim Drehen, CHOP dünnt live aus.

2.27.0 (10.12.2026): BREAK-Raster unten Stimmen (SCHLAG-Reihenfolge), Reihe 2 FREI 1–8 (Rechtsklick), grosses
Wellenfenster schneidet am Original (SNAP aus), APC Seite 3 SCHLAG DRAW – in Rack testen. GENRA TECHNO noch nicht
nachgeführt (MAP-X geteilt: beim nächsten TECHNO-Build Version + CHANGELOG).

2.26.0 (10.12.2026): Launchpad Custom 3 feste Farben, grün = aktiv (springt nicht mehr zurück), BREAK Rechtsklick auf
Pad = Stimme, PITCH nimmt Bass/Melodie/Pads mit – in Rack testen.

2.25.0 (9.12.2026): BREAK grosses Wellenfenster (Klick auf die Wellenform: Slices ziehen, Doppelklick löschen/neu, SNAP
1/16, PLAY SLICE, UNDO, Zoom) und MAP-X: BREAK auf Launchpad Custom 3 (Farbseite, Kanal 1, Noten 11–88), Custom 1 auf
Kanal 6 – in Rack testen (Farben auf Custom 3? Custom 1 geht noch? Note-Modus auf anderen Kanal stellen).

2.24.0 (9.12.2026): BREAK PERFORM (48 HP: Plätze A–D, MORPH, 8 Gesten, AUTO-CUT, PUNCH, SNARE VARY, PRINT, STRETCH/SLICE) und
MAP-X Launchpad Custom 5 / APC Seite 2 – in Rack testen (alte Patches mit BREAK laden? Gesten klickfrei? PRINT, MORPH mit
Breaks in verschiedenen Tempi, Lichter am Launchpad und APC).

2.14.0 (01.12.2026): Spuranzeige im Display (Variante A) – in Rack testen: stimmen die Spuren mit dem Gehörten
(D/B/M/P/C, stumme Spur leer, laufender Schritt), Song-Leiste unten (läuft die Marke mit, Klick auf einen Teil springt,
auch im Stillstand), Text links lesbar (lange Stilnamen werden kleiner).

2.13.0 (01.12.2026): neues Modul BLANK CHOP – in Rack testen: Rand ziehen (2/3/4 HP, auch neben anderen Modulen),
Doppelklick in die Mitte und Namen tippen (Enter), Klick/Mausrad aufs Klötzchen, Blinken mit Drums/Bass/Melodie/Pads
und Orange = Chop-Spur, Rechtsklick (Hide name, Blink, Width), Patch speichern und neu laden.

2.11.0 (30.11.2026): MOTIV statt Melodie-Modus (Feld MOTIF, VARY/DENS/RANGE/OCT/CHOP, ein Motiv pro Song, Teile
formen es, Rechtsklick › MOTIV density per part), M/L pro Spur am Panel – in Rack testen (Motive anhören, VARY/RANGE/
OCT drehen, MAKE SONG, M/L per Klick und Launchpad). Hip-Hop-Gruppe hat erst 24 Songs: mehr Hip-Hop-MIDIs würden helfen.

2.8.0 (19.11.2026): Rack-MIDI-MAP für alle Tasten und Felder, eigenes MIDI-Learn auch in BREAK und GRID – in Rack testen.

2.2.0 (12.11.2026): Umbenennung, MOVE, CLEAR, LOAD SAMPLE, MIDI learn, GENRA CHOP ABLAUF – in Rack testen.
2.3.0 (12.11.2026): GENRA CHOP FX (neu), CHOPS statt DUST, Pad-Banks A–D, STOP/PLAY grösser, Taster-Schrift passt
sich an, ABLAUF ohne RENEWS mit CLEAR / CLEAR ALL, GRID schwarze Tasten – in Rack testen.
2.4.0 (12.11.2026): WARP (Rubber Band / Signalsmith), SAMPLE, CLEAR pro Spur, MPC-Pads, Drum-Reihenfolge und
DENS-Extras, NEW ALL schneidet frisch, GRID nimmt GENRA CHOPs MIDI, FX auf 36 HP mit Einzel-I/O, DJ-Pads und OLEDs,
ABLAUF Drag & Drop und Scrollbalken – in Rack testen (WARP-Qualität und Rechenzeit, FX an WING-LINK).
2.5.0 (13.11.2026): LOOP-Modus (WARP-Leiste, ABLAUF pro Pad), DENS neu (Hats früher, Clap selten, Tamburin
seltener), Break-Stücke für Clap/Rim/PERC, FX-Effektfeld lesbar – in Rack testen (LOOP mit verschiedenen Samples und
Längen, LOOP über ABLAUF-Teile).
2.6.0 (14.11.2026): Schnitte von Hand im Wellenform-Fenster, Follow GENRA mit GENRA CHOP als Quelle (braucht GENRA /
GENRA Instruments 2.39.0), FX ohne Kabel, FX-Pegel angeglichen – in Rack testen.
2.7.0 (14.11.2026): GENRA CHOP BREAK (neu), PAT-Dropdown mit acht Chop-Pattern-Arten und Rhythmen pro Stil, Chops
nach Akkordfolge, Schnitt vor dem Anschlag und Fade am Ende, DRUMS-Groove statt KIT/BREAK/BOTH, Break aus GENRA CHOP
raus, LOOP am Pattern-Ende, ABLAUF LED/LINK – in Rack testen (BREAK mit eigenen Breaks, Hits/Loop/Chop, Replace kit,
ROLL; PAT-Arten pro Stil; Groove-Modi; LOOP-Umschalten bei laufendem Beat).
2.43.0 (23.12.2026): BREAK mit zehn Gesten, Art HIRN, Bass/Melodie live + REC, TheoryBoard in MAP-X – in Rack testen (Gesten
am Push mit Druck; TheoryBoard: Lichter, Display, Verzögerung beim Spielen, Aufnahme DAZU/ERSETZEN, STEPS mit und ohne SCHLAG DRAW).
Offen (Details in `README.md`):
- **Idee (01.12.2026): Behringer BCR32 in MAP-X** – fertige Belegung für GENRA CHOP und GENRA TECHNO, sobald Bastian
  ihn hat (32 Drückregler mit LED-Ringen, 20 Tasten): Ringe zeigen die Werte (Rückmeldung über MAP-X wie die
  Launchpad-Lichter), z. B. pro Spur DENS/VARY/OCT…, Drücken = NEW/LOCK. Skizze der Belegung zuerst.
- FX-Effekte und -Presets nach Gehör feinstimmen (Pegel sind gemessen angeglichen).
