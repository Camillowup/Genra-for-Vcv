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
