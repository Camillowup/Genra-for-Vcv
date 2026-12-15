# Umbau 2026: Genra-for-Vcv als Überordner

Stand 27.11.2026, Zweig `umbau` (main und dev bleiben unverändert, bis alles getestet ist; GENRA Test holt `src/`
weiter von main). Plan und Entscheidungen: Project-2501, `projekte/genra-umbau.md`.

## Ordner
| Ordner | Inhalt | Schritt |
| --- | --- | --- |
| `shared/` | gemeinsamer Code beider Pakete (GRID, FX, SCHLAG, DRUM-X, MONO, FUNKE, SCHMELZ, MAP-X, später MOTIV, Follow/Link) | 2 |
| `chop/` | Paket GENRA CHOP (aus Repo Genra-Chop) | 3 |
| `techno/` | Paket GENRA TECHNO (aus Repo Technogen) | 4 |
| `instruments/` | GENRA Instruments (alle 22, TECHNO-Look) | 5 |
| `neon/` | GENRA Neon Punk (aus testmodulesvcv) | 6 |
| `winglink/` | WING-LINK (aus Repo Wing-link-for-vcv-rack) | 7 |
| `res/`, `Makefile`, `plugin.json` im Hauptordner | altes Plugin GENRA (Code jetzt in `shared/src/`), wird in Schritt 8 entfernt | 8 |

## Builds
Pro Plugin ein eigener Ablauf `.github/workflows/build-<ordner>.yml`: läuft nur auf dem Zweig `umbau` und nur, wenn sich
der eigene Ordner oder `shared/` ändert; solange der Ordner leer ist, baut er nichts. Artifact: `<ordner>-windows`.
Mac nur von Hand (Actions › Run workflow). Der alte Ablauf `main.yml` läuft nur noch auf dev, main, release.
Kein Release aus den neuen Abläufen; Release erst auf Bastians „Release“.

## Fortschritt
- Schritt 1 (27.11.): Ordner und Build-Abläufe.
- Schritt 2a (27.11.): der ganze bisherige Code aus `src/` liegt jetzt in `shared/src/` (eine Stelle). Das alte Plugin
  GENRA, GENRA Instruments (`#include "../../shared/src/…"`), die Tests und die Panel-Generatoren zeigen dorthin.
  Ohne Funktionsänderung; alles übersetzt fehlerfrei (Syntaxprüfung gegen die Rack-Header).
  Hinweis: GENRA Test holt `src/` weiter vom Zweig main, dort ist nichts verschoben.
- Schritt 2b (27.11.): GENRA CHOP 2.8.0 (Stand dev des Repos Genra-Chop, Commit 50cd89b) unverändert nach `chop/`
  kopiert, mit seinen Engine-Tests im Ablauf `build-chop.yml`. Seine Kopie von `link/` bleibt vorerst; sie wird durch den
  gemeinsamen Code ersetzt, sobald die gemeinsamen Module von GENRA abgekoppelt sind. Syntaxprüfung und Engine-Tests ok.
- 2c: GENRA CHOP benutzt jetzt den gemeinsamen Link-Code (`shared/src/link`, `shared/src/Follow.cpp` über `chop/src/shared.cpp`); die eigene Kopie `chop/src/link/` ist weg. Prüfung: alle Dateien übersetzen, keine fehlenden Funktionen.
- 2d: Die gemeinsamen Module (SCHLAG, DRUM-X, MONO, FUNKE, SCHMELZ) brauchen nichts mehr vom GENRA-Hauptmodul:
  - `core/Family.hpp`: Regler, `pluginInstance`, Modelle der gemeinsamen Module (statt GENRAs `plugin.hpp`).
  - `core/GmDrums.hpp`: GM-Drum-Noten auf die acht Stimmen (vorher in GENRAs Engine).
  - Link-Hub Version 3: `SongPub` (Position, Drum-Schritte, SONG-Pad, Pad-Name). SCHLAG liest daraus statt aus der
    Genra-Klasse; GENRA CHOP füllt sie schon (Position, Drum-Schritte; SONG-Pad kommt in Schritt 3).
  - Probe: alle fünf Module zusammen mit GENRA CHOP übersetzt, keine fehlenden Funktionen.
- 2e: `core/Palette.hpp`: Farben pro Paket über `GENRA_LOOK` im Makefile (0 TECHNO, 1 RETRO; CHOP setzt 1).
  Bildschirm, Hervorhebung und Spurfarben je Look; Felder und Knöpfe bleiben in beiden dunkel.
- **Schritt 2 erledigt.** Weiter mit Schritt 3 (GENRA CHOP).

## Schritt 3: GENRA CHOP (27. Nov. 2026)
Skizzen für SONG-Seite, GRID und FX: Project-2501 `entwuerfe/genra-chop-umbau/` (von Bastian freigegeben).
- 3a: SCHLAG, DRUM-X, MONO, FUNKE, SCHMELZ in GENRA CHOP (`chop/src/shared_*.cpp` binden `shared/src` ein). Retro-Panels
  aus den dunklen Vorlagen in `res/` mit `tools/panels/retro.py` (schreibt `chop/res/*.svg` und `chop/res/knob/`):
  gleiche Positionen, also gelten die Layout-Header weiter. **Ändert sich ein Panel der Vorlage, retro.py neu laufen lassen.**
  Farben im Code über `core/Palette.hpp` (Bildschirm, Spurfarben, `palette::onScreen`, `palette::inLook` für Lichter).
  DRUM-X-Kern (`drumcore`) baut das CHOP-Makefile wie GENRA Instruments.
- 3b: KRATZ und SCHLEIFE nach `chop/src/kratz`, `chop/src/schleife` (nur CHOP); MAP-X nach `shared/src/mapx` (beide Pakete).
  Dunkle Vorlagen `res/Kratz.svg`, `res/Schleife.svg`, `res/MapX.svg`, Skripte in `tools/panels/`.
- 3c: Seite SONG im Hauptmodul: `ChopAblauf.cpp` ist nur noch die Engine (gehört GENRA CHOP: `songNew` …) und baut die Seite
  (`buildSongPage`). Parameter ab `PAGE_PARAM` (Seite, SONG-Tasten, Feld, PATT/SONG, 16 Pattern-Pads, Songzeile, GO).
  ABLAUF als Modul, `res/ChopAblauf.svg`, `tools/ablauf_panel.py` entfernt.
- 3d: GRID (52 HP): RATCHET-Spur, SOLO (`GenraChop::solo`), NEW TRACK (feste Spur: „gesperrt“, GEN gibt frei), Schloss,
  STEP (ACCENT, SLIDE, RATCHET), SAVE TO PAD (`songSaveToPad`). GRID bleibt vorerst in `chop/src`; nach `shared/` zieht es
  mit Schritt 4, wenn TECHNO dazukommt.
- 3e: FX (46 HP): HALL/ECHO (`fx::SpaceDetail`, Standardwerte klingen wie vorher; Test in `test/fx_test.cpp`), SCHLAGs
  Sends ohne Kabel, Tempo standardmässig vom Hauptmodul. Wie GRID: nach `shared/` mit Schritt 4.
- 3f: MAP-X: fertige Belegung für GENRA CHOP (`chopTable`), mit `GENRA_LOOK == 1` automatisch; IDs mit `static_assert`
  in `GenraChop.cpp` abgesichert.
- Version 2.9.0. Erster Build: Push ohne `[skip ci]` (Ablauf `build-chop.yml`).

## Schritt 4: GENRA TECHNO (27. Nov. 2026)
- 4a: Technogen `dev` (2.0.10) nach `techno/` kopiert; die eigene Link-Kopie ist weg (`techno/src/shared.cpp`, gemeinsame
  Knöpfe über `core/Family.hpp`); GENRA TECHNO füllt `SongPub` (Position, Drum-Schritte) für SCHLAG.
- 4b: SCHLAG, DRUM-X, MONO, FUNKE, SCHMELZ, MAP-X in GENRA TECHNO (`techno/src/shared_*.cpp`). TECHNO-Panels aus den
  dunklen Vorlagen mit `tools/panels/techno.py` (Kopf wie TECHNO, Felder in der Modulfarbe; FUNKE türkis wie LEAD, MAP-X rot).
  FUNKE ist jetzt überall türkis (`FUNKE_RGB` 5fe0c8). KUGEL: BALL X / BALL Y als Parameter (schmale Streifen am Rand des
  Feldes zum Lernen in MIDI-MAP; Regler bewegen die Kugel, losgelassen fliegt sie weiter).
- Skizzen TECHNO (Seite SONG, GRID, FX): Project-2501 `entwuerfe/genra-techno-umbau/`, von Bastian freigegeben.
- 4c: Seite SONG in GENRA TECHNO: `TechnoAblauf.cpp` ist die Engine (gehört GENRA TECHNO: `songNew` …) und die Seite
  (`SongPage`, Teile an den Plätzen aus `tools/song_layout.py` → `src/TechnoSongLayout.hpp`). ABLAUFs Regler, Tasten und
  Feld sind Parameter von GENRA TECHNO ab `S_ROW_PARAM` (61), dazu LIVE und die Seite. Buchsen NEXT, PAD CV, ROW CV, END,
  ROW, PART, BUILD, DROP, PHRASE. ABLAUF als Modul entfernt. MAP-X: Launchpad-Tasten für ABLAUF gehen auf die Seite SONG.
  Version 2.1.0.
- 4d: **GRID und FX gemeinsam** (Plan Punkt 4 und 5): `shared/src/gridx/` (Grid.cpp aus CHOP GRID, `GridX.hpp`:
  eigenes Muster `gx::Pattern`, Spurarten DRUM/MONO/POLY/SLOT, `Pack` je Paket, `Host` zum Hauptmodul) und
  `shared/src/fxx/` (Fx.cpp aus CHOP FX, FxEngine, `FxHost.hpp`). Je Paket `src/GridHost.cpp` und `src/FxHost.cpp`
  (CHOP: Umwandlung `hh::Pattern`; TECHNO: `tg::Pattern`, Sperre = bearbeitet, SAVE TO PAD auf die Seite SONG,
  FOLLOW CHORDS = gesperrte Spuren gehen beim Tonleiterwechsel mit). `ChopUI.hpp`/`MidiLearn.hpp` nach `shared/src/ui`
  (Farben je Look, `LK()` für die festen Farben, `UiKnob`). TECHNO GRID (alt) entfernt; GENRA TECHNO FX neu (`TechnoFx`).
  Panels: `chop/tools/grid_panel.py` und `fx_panel.py` mit `--techno` (Farbtabelle `tools/panels/retro2techno.py` aus
  den freigegebenen Skizzen). Layout-Kopf gemeinsam (`gridx/GridLayout.hpp`, `fxx/FxLayout.hpp`). CHOP 2.9.1, TECHNO 2.1.0.
- 5: **GENRA Instruments 2.42.0**: GRUND und GRUND FX aus dem Plugin GENRA nach `instruments/src/grund` (Panels
  `instruments/res`, Test `instruments/test/grund_test.cpp`, aus GENRA entfernt). Alle 22 Panels im Look von GENRA
  TECHNO: `tools/panels/instruments.py` (wie `techno.py`: Kopf mit grossem Namen, rotem Strich, „GENRA INSTRUMENTS“,
  Untertitel; Felder in der Instrumentfarbe; Inhalt bleibt, Layout-Köpfe gültig; Markierung, damit es nur einmal läuft).
  K-WASUB und UMLAUF ebenso (die Probe-Skizzen waren nur die Richtung). Bilder `instruments/docs/panels/`.
  **Follow nur noch GENRA CHOP und GENRA TECHNO** (`Follow.hpp` `isSource`; automatisch zuerst das Hauptmodul des eigenen
  Pakets, Menü „Follow GENRA TECHNO / CHOP“).
- 6: **GENRA Neon Punk 2.3.0** in `neon/` (aus testmodulesvcv, Zweig `neon-punk`, Stand 2.2.0): gemeinsamer Code direkt aus
  `shared/src` (kein `make genra-src`), Regler in `neon/res/knob`. **KEHLE** dazu (aus `genra-kehle/` 2.1.0, gleiche
  `src/neon`-Teile, schon im NEON-TERRAIN-Look), **GLANZ** raus (Code, Panel, Panelskript). Tests `neon_test` und
  `kehle_test` im Build. Slug bleibt `GenraNeon`.
- 7: **WING-LINK 2.9.0** in `winglink/` (aus `wing-link-for-vcv-rack`, main 2.8.0). MIDI-MAP-Lücken geschlossen (Entscheid
  27.11.): `Ui.hpp` `MapButton` (Taste über einem gezeichneten Teil) und `MapList` (Feld: Regler durch die Liste, nach
  0,3 s Ruhe; Klick öffnet das Menü und lässt MIDI-MAP lernen). Neue Parameter hinten: WING-LINK `SD_PARAM` ×2,
  `CHSTEP_PARAM`, `COL_PARAM`/`ICON_PARAM` ×8; WING-LINK X `XSTEP_PARAM`, `COL`/`ICON` ×8; WING-FX `MODEL_PARAM` ×4,
  `STEP_PARAM`; WING-IN `SRC_PARAM` ×8; WING-REC: die grosse REC-Taste ist jetzt `REC_PARAM`. WING-REC folgt GENRA
  TECHNO / CHOP (Takt = läuft, BAR, „New song row“ = Marker). Tests `test_proto`, `test_rec` im Build.
- 8a: **Plugin GENRA entfernt** (Zweig `umbau`): `shared/src/{genra,grid,mix,stotter,ablauf,genrafx,box}`,
  `shared/src/plugin.*`, `Makefile`, `plugin.json`, `main.yml`, ihre Panels (`res/`, `tools/panels`, `docs/panels`) und
  Tests. `GenraFxDsp.hpp` (Hall/Delay von MIAOU) nach `instruments/src/miaou/`. Instruments nehmen `core/Family.hpp`.
  Die Tests der gemeinsamen Module (MONO, SCHMELZ, FUNKE, SCHLAG, Klanggruppen) laufen im TECHNO-Build. `README.md` neu
  (Überblick), das alte nach `docs/archiv/`. Code bleibt in `dev`/`main`.
- MAP-X: findet beide Hauptmodule (das eigene Paket zuerst), Namen MAP-X CHOP / MAP-X TECHNO (27.11., Entscheid Bastian). Gebaut wird mit der nächsten Änderung.
- Seite SONG v2 gebaut (TECHNO 2.1.1), MAP-X CHOP/TECHNO gebaut (CHOP 2.9.2), 27.11.
- WING-LINK 2.10.0 (27.11., Skizze freigegeben): Hauptmodul 16 Spuren (`NSM`), MIRROR (WING › RACK, auch Routing; Kanäle auf
  WING-Eingängen behalten ihre Quelle: `Strip::keep`, eigene USB-Nummer `Strip::usb`), WING-LINK X verkettbar (`xMods[4]`, bis 48).
- WING-LINK 2.11.0 (27.11., Skizzen freigegeben): ST-Paare (`ST_PARAM` je Paar, angehängt; `slotCache`: ein Paar zählt als ein WING-Kanal; SYNC setzt `io.in.USB.n.mode=ST`), MIRROR erkennt Stereo (`M_MODE` immer abgefragt), WING-LINK X mit eigenem `MIRROR_PARAM`.
- 28.11.: Builds für Linux (x64) und Mac (Intel x64, Apple arm64) neben Windows, für alle fünf Plugins (`.github/workflows/unix.yml`, von jedem build-*.yml aufgerufen; Mac x64 per CROSS_COMPILE auf macos-latest). Alle 20 Builds grün; Linux/Mac ungetestet. Releases noch nicht.
- 28.11.: **Release** auf Bastians „Release“: je Plugin ein GitHub-Release in Genra-for-Vcv (GenraChop-v2.9.2, GenraTechno-v2.1.1, GenraInstruments-v2.42.0, GenraNeon-v2.3.0, WingLink-v2.11.0), je 4 Dateien. Ausgelöst über `.github/RELEASE` (Tags lassen sich aus der Sitzung nicht pushen), Ablauf `.github/workflows/release.yml`, Texte in `.github/release-notes/`.
- 01.12.: Zweig `motiv` (GENRA TECHNO 2.2.1, MOTIV) in `umbau` zusammengeführt (Bastians Wahl). Neues gemeinsames Modul **BLANK** (`shared/src/blank/Blank.cpp`, Slug `GenraBlank`, BLANK CHOP / BLANK TECHNO): ziehbar 2–4 HP, Name per Doppelklick, 10 Farben (Parameter, nur hinten anhängen), Blinken mit der Spur der Farbe über den Link-Hub; Orange = STAB (TECHNO) bzw. Chop-Spur (CHOP, `genraChopHits()` in GenraChop.cpp). Ohne SVG-Panel, alles gezeichnet. GENRA CHOP 2.13.0, GENRA TECHNO 2.3.0.
- 01.12. (2): GENRA CHOP 2.14.0 – Spuranzeige und Song-Leiste im Display (`HHLcd`, `publishLanes()` im Audioteil, `songStrip()`/`songJumpRow()` in ChopAblauf.cpp). GENRA TECHNO 2.3.1 – MOTIV `fold` statt Klemmen; BLANK: in TECHNO blinkt Hellblau (= STAB-Farbe) mit STAB, in CHOP Orange mit der Chop-Spur.
- 05.12.: **MAP-X neu** (Skizzen freigegeben, Bastians „bauen“): 4 Plätze (`NDEV`) mit GERÄT/BELEGUNG/LICHT, fertige Belegungen MIDImix, Launchpad X (Custom 4 = Step-Raster für SCHLAG DRAW über `SchlagDraw::tap()`/`look()`), MPK mini (CC 70–77 = SCHLAG RANDOM), APC mini mk2 (Kopie Custom 1 mit Farben, Rest frei); MPD 218 entfernt. MAPS SAVE/LOAD (Datei `.mapx.json`), SYNC, Show map (`MapXShow.hpp`, Bild als SVG). LINK unten: Ableton Link 3.1.5 (`shared/src/mapx/LinkGlue.*`, beim Bauen geholt von `tools/fetch_link.sh` nach `shared/dep/link`, C++14 nur für LinkGlue). Panel 16 HP. GENRA CHOP 2.18.0, GENRA TECHNO 2.6.0.
- 06.12.: Teil-Tasten neu (Bastian): erster Druck = laufendes Pattern als Teil mit denselben Noten (CHOP `makeVariation`: `makePart` mit Maske 0, sonst vorhandenes Pad; TECHNO `partKey`/`makeVariant(.., fresh=false)`), nochmal bei laufendem Teil = neue Variante, LOCK beachtet (CHOP `renewMask()`). MAKE SONG ohne neue Noten. APC-Quadrat oben rechts: Teile, FX-DJ-Pads (T_FX, `FX_DJ`), MAKE SONG. SYNC: `shared/src/core/MidiCycle.hpp` (MAP-X, SCHLAG, GRID gemeinsam neu verbinden). GENRA CHOP 2.19.0, GENRA TECHNO 2.7.0.
- 06.12. (2): FX: jede Quelle auf Bus 1/2 bekommt eine eigene Kopie des Bus-Effekts (`sbus[SOURCES][2]`, Bus(18), Einstellungen vom Bus), der Einzelausgang trägt den Effekt; RETURN und MIX wie bisher. BASS stereo (BASSR_INPUT / BASSR_OUTPUT hinten angehängt; Panel `chop/tools/fx_panel.py`). GENRA CHOP 2.20.0, GENRA TECHNO 2.8.0.
- 06.12. (3): GENRA CHOP 2.21.0: 8 Stile LEFTFIELD (`E_LEFT`, Styles.cpp, NUM_STYLES 37, angehängt), BREAK mit Build-up (`shapePart`/`shapeBar` in hh/Song.cpp, Test angepasst), Spur-Änderungen ins laufende Pad (`GenraChop::markEdit`, `ChopAblauf::syncEdits`), APC TAPE STOP statt MAKE SONG. Testbuilds nur Windows (unix.yml: linux und mac nur mit Eingabe `linux`). GENRA TECHNO 2.8.1.

## Schritt 5: Dark Mode, GENRA Extras, BEBEN (14./15. Dez. 2026)

- **Dark Mode von GENRA CHOP** (Skizzen Project-2501 `entwuerfe/dark-mode/`): jedes Modul per Rechtsklick › Look:
  Auto (Rack › View › „Use dark panels if available“), Hell, Dunkel; im Patch gespeichert. Technik:
  `shared/src/core/Look.hpp` (`genraModel<>` statt `createModel<>`; in GENRA TECHNO ist es `createModel`), die SVGs
  wechseln nach `res/dark/<gleicher Name>` (`tools/panels/dark.py`), was der Code zeichnet über
  `palette::setLook`/`palette::toLook` (Tabelle RETRO → dunkel in `Palette.hpp`). Tinte auf dem Gehäuse `#3b3a37`
  (wird hell), Tinte auf Pads `C_PADINK` `#3b3a39` (bleibt dunkel), Graphit `#3b3a38` (wird dunkelgrau).
- **GENRA Extras** (`extras/`, Slug `GenraExtras`, Ablauf `build-extras.yml`): KRATZ, SCHLEIFE, DRUM-X aus GENRA CHOP
  bzw. TECHNO (gleiche Modul-Slugs). Ihre Panels schreibt `tools/panels/retro.py` (Liste `EXTRAS`).
- **BEBEN** aus GENRA Test nach `shared/src/beben/` (GENRA CHOP und TECHNO), 2.0.1 (Declick „Geist“, FUZZ gerundet +
  ADAA); Panel `tools/panels/beben_panel.py chop|techno`. In GENRA CHOP vorerst das dunkle Panel in beiden Looks
  (RETRO-Panel wartet auf Skizze/Freigabe).
- **MAP-X:** SCHLEIFE-Tasten raus; SONG-Seite der Minis neu (Teile unten links).
