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
| `src/`, `res/` usw. im Hauptordner | altes Plugin GENRA, wird in Schritt 8 entfernt | 8 |

## Builds
Pro Plugin ein eigener Ablauf `.github/workflows/build-<ordner>.yml`: läuft nur auf dem Zweig `umbau` und nur, wenn sich
der eigene Ordner oder `shared/` ändert; solange der Ordner leer ist, baut er nichts. Artifact: `<ordner>-windows`.
Mac nur von Hand (Actions › Run workflow). Der alte Ablauf `main.yml` läuft nur noch auf dev, main, release.
Kein Release aus den neuen Abläufen; Release erst auf Bastians „Release“.
