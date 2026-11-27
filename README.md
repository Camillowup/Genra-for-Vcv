# GENRA für VCV Rack 2

Ein Repo, fünf Plugins (Umbau 2026). Jedes Plugin liegt in seinem Ordner, der gemeinsame Code in `shared/src`.

| Plugin | Ordner | Module |
|---|---|---|
| **GENRA CHOP** | [`chop/`](chop/) | GENRA CHOP (mit Seite SONG), GRID, FX, BREAK, KRATZ, SCHLEIFE, SCHLAG, DRUM-X, GENRA MONO, FUNKE, SCHMELZ, MAP-X |
| **GENRA TECHNO** | [`techno/`](techno/) | GENRA TECHNO (mit Seite SONG), GRID, FX, MOD, KUGEL, SCHLAG, DRUM-X, GENRA MONO, FUNKE, SCHMELZ, MAP-X |
| **GENRA Instruments** | [`instruments/`](instruments/) | K-WASUB (+FX), GOLANA (+FX), UMLAUF (+FX), MONK, VOICE, VOICE BEND, ANIMAL, MATH, KURBEL, SWARM, LIED, CANTA, MIAOU, SAURUS, FUMI, KESSEL (+FX), GRUND (+FX) |
| **GENRA Neon Punk** | [`neon/`](neon/) | WELLE, NEBEL, WOGE, PULS, GLAS, FLUT, KEHLE |
| **WING-LINK** | [`winglink/`](winglink/) | WING-LINK, WING-LINK X, WING-FX, WING-EQ, WING-DYN, WING-KNOBS, WING-IN, WING-REC |

Gemeinsamer Code (`shared/src`): GRID (`gridx/`), FX (`fxx/`), SCHLAG, DRUM-X (`jiant/`), GENRA MONO, FUNKE, SCHMELZ,
MAP-X, Follow und Link-Hub, Look (`core/Palette.hpp`: GENRA CHOP im RETRO-Look, alle anderen im TECHNO-Look).

Das frühere Plugin **GENRA** (GENRA, ABLAUF, ABLAUF MINI, MIX, STOTTER, GENRA FX, GENRA BOX) ist im Umbau entfallen;
sein Code bleibt in der Geschichte des Repos (Zweige `dev` und `main`). Ablauf des Umbaus: `docs/UMBAU.md`.

Gebaut wird mit GitHub Actions (ein Ablauf pro Plugin, `.github/workflows/build-*.yml`). Lizenz: GPL-3.0-only.
