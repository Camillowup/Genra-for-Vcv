# GENRA Extras

A VCV Rack 2 plugin of the GENRA family: the modules that are not part of the main packages GENRA CHOP and GENRA
TECHNO, so that those stay small.

| Module | What it does |
|---|---|
| **KRATZ** | A scratch module with one record: scratch with the mouse, two faders, 23 scratch patterns in time, SYNC and TUNE to GENRA |
| **SCHLEIFE** | A four-track looper in step with the clock (after the Boss RC-505) |
| **DRUM-X** | 8 synthesized drums from Juan Jiant's JIANT FM firmware with A/B morph and 9 kits |

They follow GENRA CHOP or GENRA TECHNO without cables, like the modules of the packages. Look: GENRA CHOP's; right-click
› **Look** switches to the dark look (Auto follows Rack's View › "Use dark panels if available").

## Build

From the folder `extras/` of the repo (it needs `../shared`, `../jiantcore` and `../jiant.tar.gz`):

    make RACK_DIR=/path/to/Rack-SDK dist

## Licence

GPL-3.0-only. DRUM-X's engine: see `licenses/JIANT-Felucca-LICENSING.md`.
