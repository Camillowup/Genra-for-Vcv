# Merkliste GENRA CHOP (offen)

Nur Offenes. Gebaut wird erst, wenn ausdrücklich „bauen“ kommt; vorher wird jedes Panel als Entwurf gezeigt.
Kein Release ohne ausdrückliches Okay.

**Nächster Bau (gesammelt, erst auf „bauen“):**
- **MOTIV-DENS über den ganzen Bereich** (gesammelt 01.12.2026, Bastian): **DENS 0 = gar keine Melodie**, dann
  stufenlos hineindrehen bis voll. Unten sehr sparsam (1–2 Töne pro Takt, einzelne Takte leer = Pausen, Frage und
  Antwort), Mitte etwa wie heute bei 0 (4–5 Töne), oben dicht (10+). Auswahl der gelernten Rhythmen enger um den
  Zielwert (heute Gauss mit Breite 3 → dichte 8–12-Ton-Rhythmen auch bei DENS 0; Hip-Hop im Schnitt ~4 Töne/Takt),
  1-Ton-Rhythmen erlauben, Schlusston im 4. Takt nur, wenn DENS es zulässt. Gilt für `pickRhythm()` in
  techno/src/tg/Motiv.cpp und chop/src/hh/Motiv.cpp (am besten gleich als gemeinsamer Code).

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
Offen (Details in `README.md`):
- **Idee (01.12.2026): Behringer BCR32 in MAP-X** – fertige Belegung für GENRA CHOP und GENRA TECHNO, sobald Bastian
  ihn hat (32 Drückregler mit LED-Ringen, 20 Tasten): Ringe zeigen die Werte (Rückmeldung über MAP-X wie die
  Launchpad-Lichter), z. B. pro Spur DENS/VARY/OCT…, Drücken = NEW/LOCK. Skizze der Belegung zuerst.
- FX-Effekte und -Presets nach Gehör feinstimmen (Pegel sind gemessen angeglichen).
- Der PITCH-Regler verschiebt die Chops, aber noch nicht die erkannten Akkorde für Bass und Pads.
