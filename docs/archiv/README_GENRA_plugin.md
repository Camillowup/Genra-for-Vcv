# GENRA – Plugin für VCV Rack 2

Ein generativer, genreabhängiger 4-Spur-Sequencer mit MIDI-Grid, Performance-Effekten und passenden Instrumenten, alle im selben Look. Plugin-Version **2.38.0**, 15 Module, für Windows und (neu, noch ungetestet) macOS. Die Instrumente K-WASUB, GOLANA, UMLAUF, MONK, VOICE und ANIMAL sind seit 2.29.0 ein eigenes Plugin (seit 2.38.0 dazu MATH, KURBEL, SWARM, LIED, CANTA, MIAOU, SAURUS, FUMI und KESSEL), **[GENRA Instruments](instruments/README.md)** (gleiche Marke im Browser, Ordner `instruments/`). Projektstand und Entscheidungen: `PROJEKT.md`, wo welches Modul liegt: `docs/UEBERSICHT.md`, Versionsgeschichte: `CHANGELOG.md`.

| Modul | Breite | Farbe | Was es ist |
|---|---|---|---|
| **GENRA** | 58 HP | – | Generativer Sequencer: 8 Drumspuren, Bass, Melodie, Pads, 64 Genres |
| **ABLAUF** | 30 HP | gelb | Song-Arranger: 128 Pattern-Plätze mit Namen, Song-Liste, Varianten für Intro, Build, Drop … |
| **GENRA BOX** | 40 HP | – | Groovebox: GENRAs Generator mit vier Stimmen (DRUM-X, GENRA MONO, FUNKE, SCHMELZ) |
| **ABLAUF MINI** | 16 HP | gelb | Songteile auf 16 Pads für GENRA oder GENRA BOX, SONG macht einen ganzen Song |
| **GENRA Grid** | 50 HP | – | MIDI-Grid für GENRA: Drum-Raster, Piano-Roll, Velocity/Chance |
| **STOTTER** | 30 HP | – | Performance-Effekte: 16 Effekt-Pads, DJ-EQ und -Filter |
| **GENRA MONO** | 28 HP | säuregrün | Monophoner Bass-Synth nach dem Moog Minitaur, mit Presets |
| **FUNKE** | 28 HP | cyan | Melodiestimme: 8 Modelle von Rhodes bis Saw Lead |
| **SCHMELZ** | 28 HP | rosa | String Machine nach Waldorf Streichfett, für die Pads |
| **SCHLAG** | 46 HP | blau-violett | Sample-Drums nach dem Polyend Play: 8 Spuren mit WAV-Ordnern, RANDOM pro Schritt |
| **JIANT DRUM-X** | 28 HP | blau-violett | 8-spuriger Drum-Synth aus der JIANT-FM-Firmware |
| **MIX** | 28 HP | Spurfarben | 4-Kanal-Stereomixer für die GENRA-Spuren |
| **GENRA FX** | 24 HP | eisblau | Send-Effekte für MIX: Hall (Send A) und Delay im Tempo (Send B) |

Die Farben folgen GENRAs Spuren: **Drums blau-violett**, **Bass säuregrün**, **Melodie cyan**, **Pads rosa**.

---

## GENRA: der Generator

![GENRA](docs/panels/genra.png)

GENRA erfindet genretypische Loops (1/2/4/8 Takte) für **8 Drumspuren, Bass, Melodie und polyphone Pads (4 Stimmen)**, die sich eine gemeinsame Tonart und Akkordfolge teilen. **64 Genres mit 138 Varianten**, jede Spur kann ihr eigenes Genre spielen, und alle Regler wirken live.

### Genres

| Familie | Genres (Varianten) |
|---|---|
| House | House (Classic, Piano) · Deep House (Stabs, Pads) · Speed Garage (Warp, Organ) · UK Garage (4x4) · 2-Step |
| Techno | Techno (Rolling, Peak, Hypnotic) · Minimal · Acid (Classic, Double, Poly 12) · Electro (Classic, Funk, Detroit) · Trance (Uplifting, Psy) |
| Breaks & Bass | Breakbeat (Classic, Nu-Skool, Big Beat) · Jungle (Classic, Ragga, Dark) · Drum & Bass (Classic, Liquid, Neuro) · Dubstep (Deep, Heavy) · Grime (Eski, Sino) |
| Hip-Hop & Downtempo | Hip-Hop (Boom Bap) · Lo-Fi · Trap · Drill (UK) · Trip-Hop · Downtempo (Chillout, Organic) |
| Weitere | Dub (Roots, Steppers) · Synthwave (Classic, Outrun) · Ambient (Classic, Bright) |
| Afro | Afrobeat (Classic, Tony Allen, Afro-Funk) · Afrobeats (Afropop, Afro-Swing, Afro-Piano) · Amapiano (Classic, Soulful, Log Drum) · Afro House (Classic, Organic, 3-Step) |
| Techno Styles | Dub Techno (Classic, Deep Chord) · Melodic Techno (Afterlife, House) · Hard Techno (Industrial, Schranz, Rave) · Tech House (Classic, Rolling, Minimal) · Detroit Techno (Strings, Electro, Deep) |
| Latin & Club | Baile Funk (Tamborzao, 150 BPM, Volt Mix) · Reggaeton (Perreo, Clasico, Dominicano) · Footwork (Battle, Soul, Juke) · Breakcore (Amen, Gabber, Melodic) |
| House · Funky · Gqom (ab 2.24) | Progressive House (Classic, Melodic) · Organic House (Classic, Downtempo) · UK Funky (Classic, Tribal) · Bassline (Classic, Niche) · Gqom (Classic, Sgubhu) |
| Breaks & Club (ab 2.24) | Big Beat (Classic, Acid) · Breaks (Nu-Skool, Progressive) · Jersey Club (Classic, Philly) · Baltimore Club (Think, Bmore Gutter) · Phonk (Memphis, Drift) |
| Hard & Fast (ab 2.24) | Hardcore (Gabber, Happy Hardcore) · Psytrance (Full-On, Progressive Psy) · EBM (Classic, Industrial) |
| Reggae & Latin (ab 2.24) | Dancehall (Modern, Steppers) · Roots Reggae (One Drop, Rockers) · Moombahton (Classic, Moombahcore) · Cumbia (Digital, Villera) · Bossa Nova (Classic, Samba) |
| Ambient & Drone (ab 2.24) | Drone (Dark, Bright) · Dark Ambient (Classic, Ritual) · Ambient Techno (Classic, Dub) · Berlin School (Classic, Kosmische) |
| Dark (ab 2.30) | Witch House (Classic, Drag) · Darkwave (Post-Punk, Coldwave) · Dungeon Synth (Torchlit, Winter) · Industrial (Machine, Rhythmic Noise) · Horror (Suspense, Cult, Locrian) |

Die 22 Genres ab 2.24 hängen hinten an (Genre 37–58), die 5 Dark-Genres ab 2.30 ebenso (Genre 59–63); alte Patches behalten ihre Genres. Hörbeispiele (8 Takte pro Genre, ohne Rack gerendert mit GENRA-Engine, GRUND, FUNKE, SCHMELZ und einem einfachen Drum-Synth): `tools/genre_demo.cpp`.

### Bedienung

- **Global:** GENRE, BPM (interne Clock), KEY, SCALE (Auto = Genre, dazu 11 Tonleitern; ab 2.30 hinten angehängt: Locrian, Phrygian Dominant, Double Harmonic), VARIANT, COMPLEX, COLOR (Harmonik), MUTATE, SWING (relativ zum Genre jeder Spur), LENGTH (1/2/4/8 Takte).
- **Transport-Pads (ab 2.25):** **FILL** (Fill über den nächsten Takt) · **NEW ALL** (setzt ab 2.32.0 zuerst die Genre-Felder der ungesperrten Spuren aufs Hauptgenre zurück; eine Spur mit Genre-CV folgt weiter dem CV) · **RUN** (startet immer vom ersten Schritt, auch wenn GENRA schon läuft) · **STOP** · **TAP** (Tempo antippen; nur ohne Kabel an CLOCK, blinkt im Takt) · **MAKE SONG** (leuchtet, wenn ABLAUF verbunden ist: ABLAUF baut aus dem laufenden Loop einen Song; ist der Loop noch nicht auf einem Pad, wird er zuerst auf das nächste freie Pad gespeichert). GENRA steht nach dem Laden bzw. Einsetzen, bis RUN gedrückt wird oder ein ABLAUF-Song startet.
- **HARMONY** (blaugrün): NEW, LOCK, TRIG für die gemeinsame Akkordfolge, der Bass, Melodie und Pads folgen.
- **Pro Spur:** DENSITY + DENS-CV · zweiter Regler (Drums: FILL, GHOST · Bass: MOVE · Melodie: RANGE · Pads: VOICING) · OCT (Bass/Melodie/Pads) · Genre-Feld + GENRE-CV · MUTE · LOCK · NEW · TRIG.
- **Eingänge (IN):** CLOCK, RESET, RUN, NEW, FILL, MUTATE, GENRE, VARIANT, TRANSP (V/Oct), COMPLEX, COLOR, SWING, BPM, LENGTH, CHORD (poly) · pro Spur GENRE-CV, DENS-CV, TRIG · HARMONY TRIG.
- **Ausgänge pro Spur:** 8 Drum-Trigger (Höhe = Velocity) · Bass/Melodie: V/OCT, GATE, VEL, ACC, SLIDE · Pads: V/OCT + GATE (poly 4), VEL, MOD.
- **Ausgänge (OUT):** CLOCK (16tel; Rechtsklick › *Clock output*: 16tel, 8tel, Viertel oder 24 PPQN), RESET (Loop-Anfang), RUN (Gate), BAR (pro Takt), END (letzter Step), FILL (Gate während Fill/Drop), ROOT (Grundton des aktuellen Akkords, V/Oct zwischen C4 und B4), CHORD (ganzer Akkord, polyphon), **DRUMS** (alle 8 Drumspuren auf einem Poly-Kabel in GENRAs Reihenfolge, z. B. in DRUM-X; die 8 Einzelausgänge bleiben).
- **Display:** Genre und Variante, Tonart, BPM, Swing, Akkordfolge, Genre jeder Spur neben ihren Lauflichtern. Akkord anklicken = nächste Alternative, Rechtsklick = Liste, Mausrad = mehr/weniger Farbe. Akkordnamen mit # oder b passend zur Tonart.
- **Rechtsklick-Menü:** MIDI-Export/-Import, Akkord-Modus, Akkord-Vorlage, nur Akkorde neu würfeln, *Genre sets tempo* (On/Off, Standard Off: ein Genrewechsel setzt BPM auf das typische Tempo des Genres, nur ohne Kabel an CLOCK), Genre-CV-Modus, alle Spuren auf Global, Clock-Auflösung für Eingang und Ausgang, *Verbinden mit…* (Grid Editor). Ab 2.30: *Melody* (Phrasen oder freier Lauf, siehe unten), *MUTATE mode*, *MUTATE changes* und *Back to the anchor*.

**Welcher Regler steuert was?**
- **COMPLEX** → Synkopen, Hi-Hat-Rolls/Triolen, wie wild Breaks gechoppt werden, Slides der Melodie
- **MOVE** → Bassbewegung und Bass-Slides
- **FILL** → Wahrscheinlichkeit für Fill **und** Drop am Loop-Ende
- **DENSITY** (Pads) → bei Grime sind Pads standardmässig aus; über der Mitte kommen sie dazu

### Genre-Gewohnheiten, Melodie-Phrasen und MUTATE (ab 2.30)

Nach DARK-1 (Polystellarflow) hat jedes Genre ein paar eigene Gewohnheiten, **zusätzlich** zu den allgemeinen Regeln (nichts davon ersetzt sie):
- **Akkordfolgen** (Akkord-Modus *Free* bzw. *Mixed*, wenn keine Vorlage gewählt wird; nur in Moll-artigen Tonarten): die typischen Schritte des Genres (Trance i–VI–III–VII, Synthwave die andalusische Kadenz, Darkwave i–VII–VI–VII …) werden bevorzugt, der letzte Akkord führt zurück zur Tonika (Phrasenziel), wo das Genre es will kein A–B–A, verminderte Akkorde nur selten, und in Synthwave, Drum & Bass, Breaks, Drill, Cumbia und Dungeon Synth ist die V eine echte Dominante (Dur, Dominantseptime).
- **Akzente der Drums** (generierte Spuren): Kick auf der Eins betont, Backbeat voll, Offbeat-Hats laut (House, Trance) oder leise (Techno), Snare leicht nach hinten (Hip-Hop, Lo-Fi, Dub), leise Ghost-Hats auf leeren 16teln (Drum & Bass, Garage, Minimal; GHOST regelt sie mit), Flams auf Perc und Toms (Afro, Latin).
- **Song-Teile (ABLAUF):** was ein Break behält (Techno-Genres die Kick, Drum & Bass und Jungle die Hats, Industrial beides), ob die Kick im letzten Build-Takt spielt (in Dubstep, Trap, Drill, Drum & Bass … nicht: eine Lücke vor dem Drop), wie weit die Pads im Break ansteigen, und bei MAKE SONG die typische Länge eines Builds (Trance 16 Takte, Garage 4).

**Melodie als Phrasen:** Lead- und Sparse-Melodien sind ein Motiv über einen Takt und daraus eine Periode über vier Takte: das Motiv, eine Antwort, die offen bleibt (endet auf der 5), das Motiv eine Terz höher, ein Schluss auf dem Grundton (danach eine Pause). Takte 5–8 noch einmal, die Antwort variiert und das Motiv eine Quint höher (der Höhepunkt). Rechtsklick › *Melody* › *Free walk (before 2.30)* stellt den alten freien Lauf ein (gilt für neu gewürfelte Melodien).

**MUTATE um einen Anker:** Der Anker ist das Pattern vor MUTATE, also was zuletzt gewürfelt, bearbeitet oder von ABLAUF geladen wurde. Rechtsklick › *MUTATE mode*: *Drift* (wie bisher: die Änderungen summieren sich), *Orbit* (jede Runde: der Anker, neu verändert – das Pattern entfernt sich nie weit) oder *Pulse* (abwechselnd verändert und der Anker selbst). *MUTATE changes*: alles, nur Rhythmus (Drums), nur Töne (Bass, Melodie) oder nur Harmonie (Akkorde, Pads). *Back to the anchor* holt das Pattern vor MUTATE zurück.

### Genre pro Spur, Swing und CV

- **Genre-Feld pro Spur:** Klick öffnet das Menü: *Global (folgt GENRE)* oder ein eigenes Genre, nach Familien sortiert, mit Varianten. Der Wechsel greift am nächsten Taktanfang (Feld und Display zeigen „…“). Ein eigenes Genre-Feld würfelt die Spur auch bei LOCK neu – die Auswahl ist ein bewusster Befehl. Der globale GENRE-Regler ändert nur Spuren auf *Global*.
- **GENRE-CV pro Spur:** Mit Kabel wählt die Spannung das Genre der Spur, die Variante kommt aus dem Feld (falls gleiches Genre) oder vom VARIANT-Regler. Rechtsklick-Menü → *Genre-CV-Eingänge*: 0–10 V über alle 64 Genres oder 1/12 V pro Genre (Halbtöne – ein Keyboard über MIDI-CV wählt Genres per Taste, C = House). *Genre CV 0–10 V range*: Patches von vor 2.24 verteilen die 0–10 V weiter über die ersten 37 Genres (gleiche Spannung = gleiches Genre wie bisher); neue Module und *All 64 genres* nehmen alle.
- **Swing pro Spur:** Jede Spur swingt wie das Genre, das sie spielt (Lo-Fi-Melodie über geradem Techno). SWING verschiebt alle gemeinsam. Gilt auch für den MIDI-Export.
- **CV-Eingänge** VARIANT, COMPLEX, COLOR, SWING (0–10 V, zum Regler addiert), BPM (10 BPM pro Volt), LENGTH, DENS-CV pro Spur, FILL (Trigger: Fill/Drop am Loop-Ende).

### Szenen (bis 2.10.0)

Die 8 Szenen-Plätze sind seit 2.11.0 entfernt, das Panel ist dadurch 58 statt 64 HP breit. Patterns speichern und Songs bauen übernimmt jetzt **ABLAUF**. In alten Patches gespeicherte Szenen werden beim Laden ignoriert, Kabel an SCENE CV und NEXT fallen weg.

### NEW, LOCK und Genre-Merkmale

- **NEW pro Spur + TRIG-Eingang:** würfelt nur Drums, Bass, Melodie oder Pads neu – auch wenn LOCK an ist (LOCK schützt nur vor NEW ALL, Genrewechsel und MUTATE).
- **VARIANT:** Spielart des Genres; Name im Display und beim Darüberfahren. Wechsel greift wie GENRE am nächsten Taktanfang.
- **SLIDE-Ausgänge** (Bass, Melodie): 10 V zu Beginn eines Glides, z. B. für Portamento am VCO oder einen Slew-Limiter. Das Gate bleibt dabei durchgehend offen (303-Stil).
- **Genre-Merkmale:** 2-Takt-Raster (Drill), Hi-Hat-Rolls/Triolen, Break-Chops (Jungle, D&B, Breakbeat), Drops und Breaks am Loop-Ende (Speed Garage, Jungle, Grime), Humanize (Lo-Fi, Hip-Hop, Trip-Hop), Polymeter-Bass (Acid Poly 12), zweite 303-Linie (Acid), genre-eigene Fills.
- **MIDI:** Export als Typ-1-Datei (Drums Kanal 10/GM, Bass 1, Melodie 2, Pads 3, Swing inklusive, exakte Länge und Akkordfolge). Import spielt notengenau ab.

> v2-Patches werden übernommen (Spuren stehen dann auf *Global*). Patches aus v1 laden, aber das Pattern wird neu erzeugt, und die Genre-Nummern sind neu sortiert.

---

## GENRA Grid Editor: das MIDI-Grid

![Grid Editor](docs/panels/genra_grid_piano.png)

Das MIDI-Grid zu GENRA (50 HP): Hier bearbeitest du den erzeugten Loop Note für Note – Drum-Raster, Piano-Roll für Bass, Melodie und Pads, Velocity- und Chance-Spur.

- **Verbindung:** direkt links oder rechts neben GENRA setzen (LINK-LED leuchtet). Oder im Rechtsklick-Menü *Verbinden mit…* ein beliebiges GENRA im Patch wählen.
- **TRACK:** Spur wählen. **VIEW:** BAR (erster sichtbarer Takt), ZOOM (1/2/4/8 Takte), PITCH (Tonbereich), AUTO SCROLL (Ansicht läuft mit).
- **Drums:** Klick setzt/löscht einen Schlag, Ziehen malt bzw. radiert, Mausrad = Velocity, Rechtsklick = Roll 2–4×, Velocity, Löschen. Klick auf den Stimmennamen wählt die Stimme der Velocity-Spur.
- **Piano-Roll:** Klick setzt eine Note (Länge LEN, Velocity VEL), Ziehen am rechten Rand ändert die Länge, Ziehen der Note verschiebt sie, Doppelklick löscht. Rechtsklick: Akzent, Slide, Velocity. Tonleitertöne sind heller, Akkordtöne blaugrün hinterlegt, die Akkordfolge steht darüber.
- **Zeilen (ab 2.34.0, Chips rechts in der Kopfzeile, nur Piano-Roll):** **ALL** zeigt jeden Halbton (wie bisher), **SCALE** nur die Töne der Tonart (die Zeilen dazwischen fallen weg, die übrigen werden grösser), **USED** nur die Tonhöhen, auf denen die Spur Noten hat (eine leere Spur zeigt SCALE). Akkordtöne bleiben hinterlegt.
- **Ansicht (ab 2.34.0, Chips ganz rechts in der Kopfzeile):** **ONE** – eine Spur wie bisher. **GHOST** – die bearbeitete Spur voll, die anderen Tonspuren (Bass, Melodie, Pads) als blasse Umrisse in ihren Farben dahinter, zum Abstimmen (nicht anklickbar; der Tonbereich ist drei Oktaven gross, PITCH verschiebt ihn). **ALL 4** – alle vier Spuren als Streifen untereinander, jede in ihrem eigenen Tonbereich; Klick auf einen Streifen = diese Spur bearbeiten (weiss umrandet), Doppelklick = sie gross in ONE öffnen. In ALL 4 wird nichts gezeichnet oder gelöscht. Beide Einstellungen werden im Patch gespeichert.
- **SNAP:** AUS / SCALE / CHORD für neue und verschobene Noten; mit Shift gedrückt: alle Noten der Spur einrasten.
- **CHORD FOLLOW:** bearbeitete Noten folgen neuen Akkorden (HARMONY NEW): Grundtöne werden zum neuen Grundton, alle anderen Töne wandern in der Tonleiter mit.
- **CHANCE:** Wahrscheinlichkeit neuer Noten (Regler). Jede Note/jeder Schlag kann eine eigene Wahrscheinlichkeit haben und „nur jeden 2. Durchlauf“ spielen (Rechtsklick). Solche Noten sind gestrichelt und zeigen ihren Wert. Die untere Spur schaltet per Klick auf „VEL“/„CHANCE“ um – dort zieht man Velocity bzw. Chance mit der Maus.
- **Mehrfachauswahl:** Shift + Ziehen = Rahmen, Strg + Klick = Note an-/abwählen, Strg+A = alles. Ausgewählte Noten zusammen ziehen; Pfeile ↑↓ = Tonhöhe (Shift: Oktave; Drums: Stimme), ←→ = Position (Shift: ein Takt); Entf = löschen; Strg+C / Strg+V = kopieren / an der Mausposition einfügen; Strg+D = dahinter duplizieren; Esc = Auswahl aufheben. Mausrad und Rechtsklick-Menü wirken auf die ganze Auswahl.
- **EDIT:** UNDO, REDO (64 Schritte), COPY/PASTE BAR (erster sichtbarer Takt), CLEAR TRACK, GEN TRACK (Spur wieder generativ).
- **Eigene Länge pro Spur und pro Drum-Stimme (ab 2.23.0):** Am Ende jeder Drum-Zeile bzw. der Piano-Roll sitzt eine gelbe Endmarke mit Griff (bei Spuren, die dem Loop folgen, erscheint sie beim Darüberfahren am Loop-Ende). Griff ziehen = Länge in Schritten (1 bis Loop-Länge); die Spur/Stimme läuft dann in diesem Zyklus, z. B. Rim alle 7, Hi-Hat alle 12 Schritte gegen einen 32er-Loop. Dahinter ist das Raster abgedunkelt und zeigt die Wiederholungen blasser (dort wird nichts bearbeitet). Mit jedem Loop-Durchlauf und bei jedem Pattern-Wechsel beginnt der Zyklus wieder bei Schritt 1. Doppelklick auf den Griff oder bis ans Loop-Ende ziehen = folgt wieder dem Loop. Die Kopfzeile fasst zusammen: „LEN 32 · RIM 7 · C.HAT 12“ bzw. „LEN 28 STEPS“. Die Längen gehören zum Pattern (ABLAUF-Pads, Patch); eine neu generierte Spur (GEN, NEW) folgt wieder dem Loop. Der MIDI-Export (GENRA, Grid, ABLAUF-Song und -Pads) schreibt genau die Loop-Länge, jede Stimme in ihrem Zyklus; im ABLAUF-Song beginnt jede Zeile wieder bei Schritt 1.
- **Swing pro Spur und pro Drum-Stimme (ab 2.25.0):** Rechts neben dem Raster sitzt pro Drum-Zeile bzw. oben für die Piano-Spur ein Swing-Badge. Hoch/runter ziehen = eigener Swing 50–75 % (gelb), Doppelklick = wieder global („SW -“: Genre-Swing mit dem SWING-Regler; beim Darüberfahren steht der aktuelle Wert da). So swingen z. B. die Hats mit 62 %, während Kick und Snare gerade bleiben. Der Swing gehört zum Pattern (ABLAUF-Pads, Patch, bleibt bei NEW) und steckt im MIDI-Export.
- **Nudge:** Alt + ← / → verschiebt die ausgewählten Noten/Schläge (sonst die unter der Maus) um 1/24 Schritt, höchstens 11/24 in jede Richtung. Verschobene Noten sind leicht versetzt gezeichnet; GENRA spielt sie genau so (ohne Zufall), der MIDI-Export schreibt die verschobenen Ticks. UNDO nimmt es zurück. Bei Pads gilt ein Nudge für den ganzen Akkord.
- **Spurwerkzeuge (Rechtsklick im Raster › Track tools):** wirken auf die Auswahl, sonst auf die ganze Spur (im eigenen Zyklus): eine Stufe nach links/rechts rotieren, umkehren, doppelt/halb so schnell, ±1 Tonleiterstufe transponieren (Piano-Spuren), Velocity ±15 % zufällig, Velocity angleichen. Jedes Werkzeug ist ein UNDO-Schritt und macht die Spur „bearbeitet“.
- **Auf das ABLAUF-Pad speichern:** Ist GENRA mit ABLAUF verbunden, zeigt die Kopfzeile das Pad, das gerade spielt (z. B. „A5 · DROP 1“). Rechtsklick im Raster › *Save to pad A5* oder Strg+S speichert, was GENRA spielt, auf dieses Pad – wie *Overwrite with GENRA* in ABLAUF (Name, Teil und Familie bleiben, UNDO in ABLAUF). Ohne bekanntes Pad ist der Eintrag ausgegraut.
- **REC MIDI:** Der REC-Taster (rot) nimmt Noten vom MIDI-Eingang auf (Rechtsklick › *MIDI input*: Gerät und Kanal). Solange REC an ist und GENRA läuft, landen die Noten in der gewählten Spur an der Abspielposition: auf den nächsten Schritt gerundet, die Länge bis Note-Off, Velocity wie gespielt, zu den vorhandenen Noten dazu (Overdub; Bass und Melodie: eine Note pro Schritt). Drums nach der GM-Belegung wie beim MIDI-Import (Noten ausserhalb 35–81 ab C jeder Oktave: C Kick, C# Snare, D Clap, D# Rim, E C.Hat, F O.Hat, F# Tom, G Perc); Piano-Spuren folgen SNAP. Eine REC-Sitzung ist ein UNDO-Schritt. Die Kopfzeile zeigt „● REC“; die LED blinkt, solange GENRA steht.
- **MIDI (Rechtsklick):** *Export as MIDI file* speichert alle vier Spuren wie bei GENRA, *Export … only* nur die gewählte Spur; *Import MIDI file…* wie bei GENRA.
- **Was „bearbeitet“ heisst:** Sobald du etwas änderst, spielt die Spur feste Noten – genau das, was vorher zu hören war, plus deine Änderungen. DENSITY/COMPLEX wirken dann nicht mehr auf diese Spur, FILL (Fills und Drops) und Humanize schon. MUTATE verändert auch bearbeitete Spuren – LOCK schützt sie vor MUTATE und NEW ALL.

---

## ABLAUF: Patterns speichern, Songs bauen

![ABLAUF](docs/panels/ablauf.png)

Song-Arranger für GENRA, 30 HP. Verbindung wie beim Grid Editor: links oder rechts neben GENRA setzen (LINK-LED leuchtet) oder im Rechtsklick-Menü *Verbinden mit…* ein beliebiges GENRA im Patch wählen.

**Patterns (rechts):** 128 Plätze in den Banks A–D, je 8 × 4 Pads. Ein **leeres Pad antippen** speichert, was GENRA gerade spielt (alle Spuren, Akkorde, Spur-Genres, Länge). Einen belegten Platz überschreiben: Rechtsklick aufs Pad › *Overwrite with GENRA* (Name, Teil und Farbe bleiben). **COPY**: erst Quelle, dann Ziel. **CLEAR**, dann ein Pad: löscht den Platz. **CLR ALL** zweimal drücken: leert alle 128 Pads (die Song-Liste bleibt, UNDO holt sie zurück). Einzelne Banks leeren: Rechtsklick › Clear bank A–D. Im Modus **PATT** spielt ein angetipptes Pad, sobald das laufende Pattern zu Ende ist (ab 2.33.0, vorher am nächsten Takt; bei gestopptem GENRA sofort). So beginnt das neue Pad oben in seinem Loop, und der Verlauf eines Teils (Auftakt im Break, Wirbel im Build) läuft ganz durch, wie bei ABLAUF MINI. Die Pads haben die Farbe ihres Song-Teils; der Balken oben zeigt die **Familie**: die Farbe des GENRA-Originals, aus dem das Pad kommt (GENRA 1 orange, GENRA 2 hellgrau, dann türkis, gelbgrün, magenta, blau, gold, lila). Die kleinen Balken unten zeigen, welche Spuren etwas spielen. Weisser Rahmen = läuft, gestrichelt = kommt als Nächstes dran. Rechtsklick aufs Pad: umbenennen, Abschnitt setzen, in den Song einfügen, *Overwrite with GENRA*, als MIDI exportieren, löschen. **Doppelklick** aufs Pad: umbenennen.

**Namen:** Jedes Pad kann einen Namen tragen (bis 8 Zeichen, A–Z, 0–9, Leerzeichen, -). Ein Pattern von GENRA auf einem leeren Pad heisst automatisch **GENRA 1**, das nächste **GENRA 2** usw.; jedes beginnt eine Familie mit eigener Farbe. Varianten aus den Teil-Tastern und von MAKE SONG gehören zur Familie ihres Ausgangs-Patterns und heissen nach ihrem Teil, pro Familie fortlaufend nummeriert (aus GENRA 1: INTRO 1, INTRO 2, BREAK 1 …; aus GENRA 2 beginnt es wieder bei INTRO 1). COPY nimmt Name und Familie mit, Umbenennen ändert die Familie nicht. Umbenennen: Doppelklick oder Rechtsklick aufs Pad › Namen tippen, Enter (UNDO macht es rückgängig); *Clear name* entfernt ihn. Der Name steht auf dem Pad, in der Song-Liste und in der Zeile unter den Pads.

**Varianten: „das Pattern ist super – mach mir ein Intro“.** Ein Taster pro Song-Teil (INTRO, VERSE, BUILD, DROP, BREAK, OUTRO) macht aus dem laufenden Pattern eine Variante auf dem nächsten freien Pad und spielt sie zum Anhören ab. Jeder weitere Druck legt eine neue Variante auf das nächste freie Pad (die vorige bleibt), immer aus dem ursprünglichen Pattern – auch die anderen Teile kommen aus diesem, solange eine seiner Varianten läuft. Ist die Bank voll, geht es in den folgenden Banks weiter; sind alle 128 Pads belegt, steht ein Hinweis in der Zeile unter den Pads. **RE-ROLL D B M P** wählt, welche Spuren neues Material bekommen; die anderen bleiben exakt (so bleiben die Teile verwandt). Akkorde bleiben immer gleich. Ein Klick schaltet weiter: *Keep* (dunkel) → *Re-roll* (farbig) → **Vary** (ab 2.30, farbiger Rahmen) → *Keep*. **Vary:** Hat der Teil schon eine Variante (z. B. BREAK 1), wird die neue daraus abgeleitet und nur leicht verändert, statt neu gewürfelt – ein Teil, der wiederkommt, klingt wie er selbst (Stimmen, die der Teil weglässt, bleiben weg). Ohne vorhandene Variante wirkt Vary wie Re-roll.
- **INTRO:** Drums sparsam (Snare/Clap erst ab der Hälfte, Hats auf Achteln, Toms/Perc weg, leise beginnend), Bass setzt zur Hälfte ein – bei jedem Druck zufällig mit gebundenen Grundtönen, der ausgedünnten Original-Linie oder als Puls –, Melodie dünn, Pads präsenter.
- **Bass-Art festlegen:** Rechtsklick › *Break bass* bzw. *Intro bass*: *Random (each press)* (Standard) oder eine feste Art; wird im Patch gespeichert. Gilt, wenn RE-ROLL B an ist (sonst bleibt der Bass exakt).
- **VERSE:** Groove etwas leichter, Melodie lässt Platz (bleibt generiert, folgt den Reglern).
- **BUILD:** Snare-Wirbel Viertel → Achtel → 16tel → 32tel, lauter werdend, 16tel-Hats in der zweiten Hälfte; im letzten Takt Kick auf Vierteln und eine Lücke auf dem letzten Schlag, der Bass fällt weg, die Melodie im letzten Viertel eine Oktave höher.
- **DROP:** dichter, Bass auf der Eins (bleibt generiert, folgt den Reglern).
- **BREAK:** keine Kick (ab 2.30 behalten Techno-Genres ihre Kick, Drum & Bass und Jungle ihre Hats, Industrial beides), leise Hats, Pads im Vordergrund (wie weit, bestimmt das Genre), kurzer Snare-Auftakt am Ende. Der Bass wechselt bei jedem Druck zufällig zwischen fünf Arten: lange Grundtöne · ausgedünnte Original-Linie (nur auf 1 und 3 und bei Akkordwechseln, kürzer, leiser) · Puls (kurze Grundtöne auf Vierteln oder Achteln, ab und zu eine Oktave höher) · Dub-Offbeats (einzelne Töne neben dem Schlag, Grundton oder Quinte, viel Platz) · Bass raus (nur ein kurzer Auftakt auf dem letzten Schlag).
- **OUTRO:** dünnt Takt für Takt aus, im letzten Takt nur noch Kick (und Pads).

**MAKE SONG** (unten im Song-Fenster) baut aus dem gewählten Pad einen ganzen Song in der **SONG FORM** daneben: Ausgangspunkt ist das GENRA-Original seiner Familie. Jeder Teil der Form nimmt eine vorhandene Variante der Familie (die mit der kleinsten Nummer; kommt ein Teil zweimal vor, eine andere) oder wird wie mit den Teil-Tastern neu gebaut (RE-ROLL gilt; mit **Vary** wird das zweite Auftreten eines Teils aus dem ersten abgeleitet) und auf das nächste freie Pad gelegt. Ab 2.30 nimmt ein BUILD die typische Länge des Genres, wo es eine hat (Trance, Psytrance, Melodic Techno, Progressive House 16 Takte · Garage, Grime, Bassline, Jersey/Baltimore Club, Footwork 4 · Dubstep, Drum & Bass, Jungle 8). Die Song-Liste wird ersetzt; UNDO nimmt alles in einem Schritt zurück (Liste und neue Pads). Ohne verbundenes GENRA nimmt MAKE SONG nur vorhandene Varianten, für fehlende spielt das Original. **SONG FORM**: *AUTO* wählt die Form, die zum Genre des Patterns passt (das Feld zeigt welche), Klick öffnet die Liste, Mausrad blättert:

| Form | Genres (bei AUTO) | Aufbau (Takte) |
|---|---|---|
| HOUSE · TECHNO | House, Deep House, Tech House, Afro House, Progressive House, Organic House, Techno, Minimal, Acid, Detroit, Melodic, Hard, Dub Techno, Hardcore, EBM, Industrial | INTRO 16 · VERSE 16 · BUILD 8 · DROP 32 · BREAK 16 · BUILD 8 · DROP 32 · OUTRO 16 |
| TRANCE · SYNTHWAVE | Trance, Psytrance, Synthwave, Electro, Darkwave | INTRO 16 · VERSE 16 · BUILD 8 · DROP 16 · BREAK 16 · BUILD 16 · DROP 32 · OUTRO 16 |
| GARAGE | UK Garage, 2-Step, Speed Garage, UK Funky, Bassline | INTRO 16 · VERSE 16 · BUILD 8 · DROP 16 · BREAK 8 · VERSE 16 · BUILD 8 · DROP 16 · OUTRO 16 |
| BASS MUSIC | Dubstep, Grime, Breakbeat, Big Beat, Breaks, Jersey Club, Baltimore Club | INTRO 16 · BUILD 8 · DROP 16 · BREAK 16 · BUILD 8 · DROP 16 · OUTRO 8 |
| JUNGLE · DNB | Jungle, Drum & Bass, Footwork, Breakcore | INTRO 32 · BUILD 8 · DROP 32 · BREAK 16 · BUILD 8 · DROP 32 · OUTRO 16 |
| HIP-HOP | Hip-Hop, Lo-Fi, Trap, Drill, Trip-Hop, Phonk, Witch House | INTRO 4 · VERSE 16 · DROP 8 · VERSE 16 · DROP 8 · BREAK 4 · DROP 8 · OUTRO 4 |
| AFRO · LATIN | Afrobeat, Afrobeats, Amapiano, Gqom, Baile Funk, Reggaeton, Dancehall, Moombahton, Cumbia, Bossa Nova | INTRO 8 · VERSE 16 · DROP 16 · VERSE 16 · BREAK 8 · DROP 16 · OUTRO 8 |
| DUB · DOWNTEMPO · AMBIENT | Dub, Roots Reggae, Downtempo, Ambient, Drone, Dark Ambient, Ambient Techno, Berlin School, Dungeon Synth, Horror | INTRO 8 · VERSE 16 · BREAK 16 · VERSE 16 · BREAK 16 · OUTRO 8 |

**Teile über die ganze Zeile (ab 2.28.0):** INTRO, BUILD, BREAK und OUTRO laufen ihren Verlauf über die Länge der Song-Zeile ab, nicht über den Loop. Ein 1-Takt-Loop als BREAK in einer 16-Takt-Zeile spielt also nicht 16-mal den Auftakt, sondern: die erste Hälfte ohne Drums (Pads, Melodie, Bass-Grundtöne), dann kommen Hats und Percussion leise zurück, der Snare-Auftakt nur auf dem letzten Schlag der Zeile. BUILD: ein einziger Wirbel über die Zeile (Viertel → Achtel → 16tel → 32tel auf dem letzten Schlag), im letzten Takt Kick auf Vierteln, Bass raus, die Lücke vor dem Drop. INTRO baut sich über die Zeile auf (Bass und Melodie ab der Mitte), OUTRO dünnt sich über die Zeile aus. Ausserhalb eines Songs (PATT) gilt derselbe Verlauf über den Loop. VERSE- und DROP-Zeilen ab 16 Takten bekommen am Ende jeder 8-Takt-Phrase einen Fill; MAKE SONG setzt FILL auf VERSE- und DROP-Zeilen vor einem anderen Teil. Der MIDI-Export des Songs schreibt denselben Verlauf. Teile aus älteren Versionen haben den Verlauf noch im Loop: MAKE SONG bzw. die Teil-Taster neu drücken.

**MIDI-Export pro Pad:** Rechtsklick aufs Pad › *Export as MIDI* (alle vier Spuren) oder *Export drums / bass / melody / pads only*; Dateiname z. B. `A5-DROP-1-bass.mid`. Das Pad muss dafür nicht laufen.

INTRO, BUILD, BREAK und OUTRO werden als exakte Noten gebaut (auch im Grid Editor bearbeitbar); VERSE und DROP bleiben generiert und bringen nur Dichte-Versätze mit, die zu GENRAs Reglern addiert werden, solange das Pattern läuft.

**Song (links):** eine Liste von Zeilen: Pattern (mit Familienfarbe und Name) · Takte · Fill · Abschnitt. **Pad in die Liste ziehen:** zwischen zwei Zeilen fallen lassen fügt eine neue Zeile ein (Länge und Abschnitt vom Pad, eine gelbe Linie zeigt wo), auf eine Zeile fallen lassen ersetzt deren Pattern. Oder Pad antippen, dann **INSERT**: neue Zeile nach der gewählten. **ROW** wählt die Zeile (oder Klick in die Liste, Mausrad), **PATTERN**, **BARS** (1–32) und **PART** (Farbskala um den Regler) ändern sie, **FILL** setzt einen Fill am Ende der Zeile. Spuren stummschalten geht an GENRA, am MIX oder an den Instrumenten (Zeilen aus älteren Patches mit stummen Spuren bleiben so, sie tragen ein kleines M). Unten in der Liste: Takte und Spieldauer aus GENRAs Tempo, z. B. *BAR 37 / 92 · 1:12 / 2:59*. **DELETE** entfernt die Zeile, **UNDO** macht Schritte rückgängig (auch Strg+Z). Rechtsklick auf eine Zeile: CV A / CV B, duplizieren, löschen. Rechtsklick aufs Modul › *Export song as MIDI*: der ganze Song in einer Datei; *Export song – drums / bass / melody / pads only*: nur diese Spur (Zeilen hintereinander mit ihren Takten, Fills und stummen Spuren, Kanäle wie bei GENRA, ein Marker pro Zeile mit ihrem Namen). Der grosse Schalter **PATT | SONG** wählt den Modus (Klick auf eine Hälfte, die aktive leuchtet gelb). **PLAY**, **STOP** und **LOOP** sind grosse Pads wie bei GENRA (ab 2.27.1): PLAY leuchtet grün, solange der Song bzw. GENRA läuft, STOP blinkt rot, LOOP leuchtet gelb, wenn es an ist. Im Modus **SONG** startet **PLAY** ab der gewählten Zeile, auch während der Song läuft (Neustart von dort), GENRA wechselt taktgenau; im Modus **PATT** startet PLAY das gewählte Pad von vorn. **STOP** lässt die Markierung auf der Zeile stehen, die gerade lief; **STOP** ein zweites Mal setzt sie an den Song-Anfang; **LOOP** wiederholt den Song, sonst stoppt er am Ende. **Wechsel PATT ↔ SONG (ab 2.36.0):** Von SONG auf PATT spielt GENRA das laufende Pattern einfach weiter, so wie es gerade klingt (mit den Mutes und dem Fill der Song-Zeile). Zurück auf SONG, während GENRA läuft: am Ende des laufenden Patterns geht der Song ohne Neustart weiter, mit der Zeile, die vor dem Wechsel auf PATT lief. Ein in PATT angetipptes Pad, das noch wartet, fällt dabei weg. **RUN und STOP an GENRA (ab 2.36.0):** Steht ABLAUF auf SONG, startet RUN an GENRA den Song wie PLAY an ABLAUF (ab der gewählten Zeile; der RUN-Eingang schaltet Start/Stopp), und STOP an GENRA wirkt wie STOP an ABLAUF: einmal hält an, die Markierung bleibt; zweimal setzt sie an den Song-Anfang. Auf PATT bleibt alles wie bisher.

**Eingänge:** RUN (Trigger: Play/Stop), RESET (Song an den Anfang), NEXT (nächste Zeile am nächsten Takt bzw. nächstes Pattern am Ende des Patterns), PATT CV (0–10 V über die 128 Plätze, Pattern-Modus, springt am Ende des Patterns), ROW CV (0–10 V über die Song-Liste, springt am nächsten Takt).
**Ausgänge:** END (Trigger am Song-Ende und beim Wiederholen), ROW (Trigger bei jeder neuen Zeile), BUILD und DROP (Gates, solange ein Build bzw. Drop läuft – auch im Pattern-Modus), POS (Song-Position 0–10 V), CV A / CV B (Werte der laufenden Zeile).

GENRA zeigt im Display den laufenden Song-Teil, seine MUTE-Lampen leuchten gedimmt für Spuren, die ABLAUF stummschaltet.

---

## GENRA BOX: die Groovebox (ab 2.31.0)

![GENRA BOX](docs/panels/genra_box.png)

GENRAs Generator und vier Stimmen in einem Modul (40 HP). Die Box ist intern ein GENRA: GRID, ABLAUF, ABLAUF MINI,
MIDI-Export und Follow GENRA funktionieren mit ihr wie mit GENRA. Spezifikation: `docs/GENRA_BOX.md`.

- **Spalten** in GENRAs Reihenfolge: **DRUM-X** (Kits), **GENRA MONO** (Bass), **FUNKE** (Melodie), **SCHMELZ** (Pads).
- **Genre:** Feld im Kopf (Familie › Genre › Variante). Pro Spur unter PATTERN ein eigenes Genre-Feld („= MAIN“ folgt
  dem Kopf, sonst eigenes Genre, Feld farbig mit „OWN“). Wechsel greift am Taktanfang.
- **BPM im Display:** ziehen oder Mausrad, Doppelklick = typisches Tempo des Genres, Rechtsklick = eintippen. Mit Kabel
  in CLOCK zeigt es das gemessene Tempo und „EXT“.
- **Generator:** KEY, COLOR, SWING, LENGTH (1/2/4/8 Takte), **MUTATE** (wie bei GENRA: verändert das Pattern um seinen
  Anker, Modus und Umfang im Rechtsklick-Menü, „Back to the anchor“), NEW ALL, LOCK, RUN, SOUND.
- **PATTERN pro Spur:** Genre-Feld, DENSITY, zweiter Regler (FILL · MOVE · VOICING · RANGE), **NEW** (würfelt die Spur
  neu) und **HOLD** (das Preset bleibt beim Würfeln).
- **SOUND pro Spur:** Preset-Feld (Klick = Liste nach Stil, Mausrad blättert), zwei Makros (DRUM-X TUNE/DECAY,
  MONO CUTOFF/RESO, FUNKE BRIGHT/SPACE, SCHMELZ MOTION/SPACE; Mitte = Preset wie es ist), LEVEL (75 % = 0 dB), MUTE.
- **SOUND-Taster:** an = NEW ALL bzw. NEW einer Spur würfelt auch das Preset (nicht bei HOLD). Standard ist **Same
  genre**: ein Preset, dessen Stil zum Genre der Spur passt (Hip-Hop auf der Bass-Spur + NEW = neue Bass-Noten und ein
  Hip-Hop-Bass). Umstellbar per Rechtsklick aufs Panel (All genres / Same genre) oder pro Spur aufs Preset-Feld.
- **Grosse Instrumente:** Folgt ein Instrument einer Spur der Box (Rechtsklick › Follow GENRA › GENRA BOX), schweigt die
  eigene Stimme dieser Spur; das Preset-Feld zeigt „› NAME“ und die Presets des grossen Instruments. NEW mit SOUND
  würfelt auch dessen Preset (über den Link-Hub, auch zwischen den beiden Plugins).
- **DUCK:** die Kick drückt Bass und Pads (3 ms an, 150 ms zurück), 0 = aus.
- **Ausgänge:** **CLOCK** (Auflösung im Rechtsklick-Menü › Clock output), NOTES (poly 6: Bass, Melodie, 4 Pad-Stimmen),
  GATES (gleiche Belegung), DRUMS (poly 8 wie GENRA), Spur-Ausgänge stereo (ein gestecktes Kabel nimmt die Spur aus der
  Summe), MASTER, Summe L/R (weich begrenzt). Steckt nur L (bei Summe oder Spur), kommt dort die Mono-Summe.
- **MIDI:** Rechtsklick › Export (alle Spuren oder eine), Import.

## ABLAUF MINI: Songteile auf 16 Pads (ab 2.31.0)

![ABLAUF MINI](docs/panels/ablauf_mini.png)

16 HP, verbindet sich mit GENRA oder GENRA BOX (angedockt oder Rechtsklick › Connect to…, LINK leuchtet). Pro GENRA
treibt immer nur ein ABLAUF (gross oder MINI). Die Pads speichern nur die Noten (Pattern, Spur-Genres, Länge), keine Klänge.

ABLAUF MINI folgt den Regeln des grossen ABLAUF (ab 2.31.1):

- **PARTS:** INTRO · VERSE · BUILD · DROP · BREAK · OUTRO. Jeder Druck macht sofort eine neue Variante auf dem nächsten
  freien Pad und spielt sie (3× BUILD = BUILD 1, 2, 3). Die Variante kommt aus dem Pattern, das gerade spielt; spielt eine
  Variante, die du gerade gemacht hast, kommt die nächste aus demselben Original davor. Ist noch nichts gespeichert, wird
  das spielende Pattern zuerst ROOT.
- **Pads (4 × 4):** Leeres Pad antippen = speichert, was gerade spielt (Pad 01 als ROOT, sonst „GENRA n“; jedes bekommt
  seine eigene Familie mit eigener Zählung). Belegtes Pad antippen = springt am Ende des Patterns dorthin. Weiss
  umrandet: läuft bzw. als Nächstes dran.
- **DR · BA · ME · PA** schalten reihum **Keep → Re-roll → Vary** (wie beim grossen ABLAUF): Keep = die Spur bleibt
  exakt wie in ROOT (dunkel), Re-roll = neu gewürfelt (leuchtet), Vary = gibt es den Teil schon, entsteht die neue
  Variante aus der letzten, ein wenig verändert (atmet); sonst wie Re-roll.
- **SONG** (= MAKE SONG): ein Song in der Songform des Genres aus der Familie des Pads, das gerade spielt (sonst ROOT).
  Wie beim grossen ABLAUF nimmt er zuerst die Varianten, die schon da sind (BUILD 1, beim zweiten Mal BUILD 2 …), und
  macht nur die fehlenden neu auf freie Pads (nach DR · BA · ME · PA; BUILD so lang wie das Genre ihn mag). Sind die Pads
  voll, spielt dort das Original. Dann spielt der Song der Reihe nach, jeder Teil über seine Länge, am Ende stoppt er
  (END). Nochmal SONG = Stopp. Ein Pad von Hand oder NEXT verlässt den Song, RESET startet ihn von vorn. UNDO holt die
  Pads von vorher zurück. Das Display zeigt „SONG 3/9 › DROP 1“. Das MAKE-SONG-Pad an GENRA bzw. der Box macht dasselbe
  aus dem laufenden Loop.
- **Rechtsklick › Break bass / Intro bass:** wie der Bass in einem neuen BREAK bzw. INTRO klingt (Long roots, Thinned
  line, Pulse, Dub offbeats, Bass out bzw. Legato roots, Thinned line, Pulse; Standard Random, bei jedem Druck neu).
- **UNDO** (32 Schritte), **CLEAR** und dann das Pad (Rechtsklick aufs Pad: Clear pad).
- **NEXT** (Trigger): das nächste belegte Pad, **RESET**: zurück zu ROOT – beides am Ende des Patterns.
  **DROP** (Gate, solange ein DROP-Pad läuft), **END** (Trigger am Pattern- bzw. Song-Ende).
- **MIDI:** Rechtsklick aufs Pad › Export pad, Rechtsklick aufs Modul › Export all pads bzw. Export the song (ein Marker
  pro Teil). Wie beim grossen ABLAUF ohne Dateidialog direkt in den MIDI-Export-Ordner.

## STOTTER: Performance-Effekte

![STOTTER](docs/panels/stotter.png)

DJ-Effektpad nach dem Perform-Modus des Polyend Play und Akai Flex Beat, 30 HP, im Farbsystem des GENRA-Hauptmoduls.
Stereo-Effekt: z. B. GENRAs Drums oder MIX-Ausgang hinein, CLOCK von GENRA.

- **16 Pads** in vier Reihen (Farben der GENRA-Spuren): STUTTER 1/4 … 1/32 · TIME (Halftime, Reverse, Tape Stop,
  Scratch) · GATE (1/8, 1/16, Trance, Pump) · FX (Echo Out, Freeze, Bitcrush, Rearrange). Jedes Pad spielt ein Muster
  über einen Takt (das Display zeigt es mit Laufbalken). **4 Bänke** A–D, je 16 Pads.
- **PERFORM:** LOOP (läuft bis zum nächsten Pad, dasselbe Pad stoppt), 1-SHOT (ein Takt, dann zurück), HOLD (solange
  gedrückt; LATCH: Druck startet, nächster stoppt), QUANT (Start auf 1/16 … 1 Takt oder sofort), MIX, KILL.
- **EDIT-Streifen:** P1–P3 stellen das laufende Pad ein (mit EDIT: das angetippte, ohne es zu spielen), < > wählen den
  Effekt des Pads, INIT setzt es zurück. Alle Pads werden im Patch gespeichert.
- **EQ** wie ein DJ-Isolator (Linkwitz-Riley, −∞ … +6 dB): GAIN, HIGH, MID, LOW, FREQ (Mitte 200 Hz … 5 kHz), KILL LO/MID/HI,
  PRE FX (vor oder nach den Effekten). **FILTER:** links Tiefpass, rechts Hochpass, Mitte aus; RESO, DRIVE, INTENSITY
  (100 %: Pads wie eingestellt, weniger: weicher, mehr: härter).
- **REC 1 BAR:** nimmt den nächsten Takt auf und spielt ihn statt des Eingangs als Loop. **TAP** ohne Clock.
- **Eingänge:** IN L/R, CLOCK, RESET (Auflösung im Menü wie GENRA), PADS (poly Gates, Kanal 1 = Pad 1), FILT CV, INT CV,
  KILLS (poly: Low, Mid, High). **MIDI** im Rechtsklick-Menü: Noten C1–D#2 spielen die Pads, MIDI learn.

---

## Follow GENRA: verbinden ohne Kabel

Alle Instrumente mit GENRA-Leiste (MONO, FUNKE, GRUND, SCHMELZ, DRUM-X, SCHLAG und die Instrumente aus GENRA Instruments: K-WASUB, GOLANA, UMLAUF, MONK, VOICE, ANIMAL) können eine GENRA-Spur ohne Kabel übernehmen: **Rechtsklick › Follow GENRA** › Bass, Melody oder Pad (DRUM-X und SCHLAG: Drums; ein neues SCHLAG folgt den Drums von selbst). Darunter wählst du, welches GENRA („Automatic“ nimmt das einzige bzw. erste im Patch). Dann kommen V/OCT, GATE, VEL, ACC, SLIDE, MOD sowie CLOCK und RESET direkt von GENRA, soweit das Instrument die Buchse hat und die Spur das Signal liefert (MOD nur bei Pad, ACC/SLIDE nur bei Bass und Melody).

- **Die Leiste zeigt es an:** Die Linie über den Buchsen ist gedimmt gedruckt. Kommt ein Signal von GENRA, leuchtet das Segment über dieser Buchse in der Spurfarbe (CLOCK/RESET weiss) und flackert bei jeder Note kurz auf.
- **Ein Kabel hat immer Vorrang:** Steckt ein Kabel in einer Buchse, gilt das Kabel, das Segment darüber geht aus. Alle Buchsen bleiben, andere Sequenzer und Module funktionieren wie bisher.

**Presets nach Genre (ab 2.31.0):** NEW bei GENRA (NEW ALL oder NEW einer Spur) wählt für die Instrumente, die der Spur
folgen, ein Preset passend zum Genre (Rechtsklick auf GENRA › **NEW picks presets**: Off / All genres / **Same genre**,
Standard Same genre = das Genre der Spur). Geht mit GENRA MONO, GRUND, FUNKE, SCHMELZ und DRUM-X (Kits, ohne Stil:
immer alle). Abschaltbar am Instrument: Follow GENRA › „Presets follow GENRA“. GRUND, FUNKE, SCHMELZ und GENRA MONO
haben dafür seit 2.31.0 für jedes Genre mindestens ein Preset (rund 160 neue, eingemessen wie die anderen). Der Stil
wird so verglichen: zuerst der ganze Genre-Name (z. B. „Lo-Fi“, „2-Step“), dann einzelne Wörter, aber nie der Name eines
anderen Genres („Witch House“ ist kein House).

**MIX:** **Rechtsklick › CH 1–4 input from** › Off, **Auto** oder ein Instrument aus dem Patch (auch STOTTER). „Auto“ nimmt das Instrument, das der Spur des Kanals folgt (CH 1 Drums, CH 2 Bass, CH 3 Melody, CH 4 Pad). Der Name der Quelle steht dann im Kanal statt „CH n“; steckt ein Kabel in IN L/R, wird er dunkel mit „CABLE“. **DUCK from › GENRA KICK** lässt DUCK ohne Kabel der Kick folgen. Die Verbindung klingt wie ein Kabel (auch ein Kabel verzögert in Rack um ein Sample); Effekte dazwischen (z. B. STOTTER) werden wie gewohnt verkabelt oder im MIX als Quelle gewählt. **RETURN A/B from › GENRA FX** (Grundeinstellung „Auto“) holt die Ausgänge von GENRA FX ohne Kabel in die Returns; über RET und SND leuchten dann eisblaue Segmente, über den Returns steht „‹ GENRA FX“.

## GENRA FX: Hall und Delay für die Sends (ab 2.22.0)

![GENRA FX](docs/panels/genra_fx.png)

Die Send-Effekte für MIX, 24 HP, eisblau: **REVERB** bearbeitet IN A (MIX SEND A) und gibt OUT A aus, **DELAY** bearbeitet IN B (MIX SEND B) und gibt OUT B aus. Beide geben nur das Effektsignal aus (Send/Return), stereo; ein Signal nur an IN L geht auf beide Seiten.

- **Ohne Kabel:** Das Tempo kommt von GENRA (Rechtsklick › *Follow GENRA*, an; der SYNC-Balken oben leuchtet). Ohne GENRA gilt das freie Tempo (Rechtsklick › *Free tempo*). IN A und IN B nehmen die Sends des MIX und von SCHLAG (Rechtsklick › *Input A/B from* › Auto; beide zusammen), und MIX nimmt OUT A/B in RETURN A/B (dort Rechtsklick › *RETURN A/B from*). Eisblaue Segmente über den Buchsen zeigen es an beiden Enden; ein Kabel hat immer Vorrang.
- **REVERB** (ein eigener FDN-Hall mit 8 Leitungen): Typ-Feld **HALL · ROOM · PLATE · SPACE** (Klick = Liste, Mausrad), daneben die Hallzeit. **DECAY** (0,1–30 s, gemessen wie eingestellt), **SIZE**, **PRE-DELAY** (0–250 ms), **DAMP** (hell … dunkel), **WIDTH**, **SHIMMER** (eine Oktave darüber im Nachhall), **LEVEL**. **FREEZE** (Taster oder Gate) hält den Nachhall endlos, der Eingang ist dann zu.
- **DELAY:** Zeit-Feld: 1/32 … 1/1 gerade, punktiert oder triolisch im Tempo, oder **FREE** in ms (Klick = alle Werte in einer Liste); daneben die Zeit in ms. **TIME** wählt die Teilung (bzw. die ms), **FEEDBACK** bis 110 % (Selbstoszillation, gezähmt), **TONE** (dunkel … dünn), **TAPE** (Leiern und Sättigung wie ein Bandecho; Zeitwechsel gleiten), **DUCK** (das Echo tritt zurück, solange gespielt wird), **WIDTH**, **LEVEL**, **STEREO / PING-PONG**.
- **CV:** DECAY und FREEZE (Gate) beim Hall, TIME und FDBK beim Delay (je ±5 V).
- **Display:** Tempo und Quelle (FROM GENRA oder FREE), woher A und B kommen, zwei Pegelanzeigen.

## MIDI-Export ohne Dateidialog (ab 2.21.0)

GENRA, GRID und ABLAUF speichern MIDI-Dateien direkt, ohne Speichern-Dialog (der Dialog konnte mit manchen ASIO-Treibern die Audio-Engine anhalten). Ziel ist der Ordner **Dokumente › Midi Files from Genra**; Dateinamen wie `2026-11-08_genra.mid`, `2026-11-08_song-bass.mid` – gibt es den Namen schon, kommt `-2`, `-3` … dazu, nichts wird überschrieben. Das Modul zeigt kurz „Saved: <Datei>“. Rechtsklick › *MIDI export folder…* wählt einen anderen Ordner (gilt für alle GENRA-Module, gespeichert in `Rack2/Genra/plugin-settings.json`), *Open MIDI export folder* öffnet ihn. Der MIDI-**Import** behält seinen Dateidialog.

## Lautstärke der Presets (ab 2.21.0)

Alle Werks-Presets von GRUND, GENRA MONO, K-WASUB, FUNKE, GOLANA und SCHMELZ (auch die Pads) sind auf ähnliche Lautheit eingemessen, jedes Preset trägt seinen eigenen, unsichtbaren Ausgangspegel (in Patches und eigenen Presets gespeichert). Am Ausgang jedes dieser Instrumente sitzt ein Sicherheitslimiter: bis 6 V unverändert, darüber weich begrenzt auf höchstens 8 V. **Ab 2.34.0** sind die Presets von SCHMELZ, FUNKE, GRUND und GENRA MONO so eingemessen, dass ihre Spitzen unter 6 V bleiben, auch wenn sich Akkorde beim Wechsel überlappen: der Limiter greift im normalen Spiel nicht mehr ein, nichts verzerrt im Ausklang. Dafür sind sie etwas leiser als vorher (SCHMELZ etwa 1 V RMS, rund 4 dB leiser; FUNKE rund 2,5 dB, GRUND rund 2 dB, MONO kaum; Presets mit spitzen Anschlägen etwas mehr). Lauter machen: VOL am Instrument oder am MIX. Ausgleichen der Spuren gegeneinander: am MIX.

## Instrumente

Das passende Set zu GENRA: **GENRA MONO** oder **GRUND** für den Bass, **FUNKE** für die Melodie, **SCHMELZ** für die Pads, **SCHLAG** (Samples) oder **DRUM-X** (Synth) für die Drums – zusammengeführt im **MIX**. Weitere Instrumente (K-WASUB, GOLANA, UMLAUF, MONK, VOICE, ANIMAL, MATH, KURBEL, SWARM, LIED, CANTA, MIAOU, SAURUS, FUMI, KESSEL) bringt das zweite Plugin **[GENRA Instruments](instruments/README.md)** mit; sie folgen GENRA genauso ohne Kabel.

**Die GENRA-Leiste (ab 2.13.0):** Jedes Instrument nimmt GENRAs Spur-Ausgänge an derselben Stelle auf – unten links, gleich beschriftet, in derselben Reihenfolge: **V/OCT · GATE · VEL · ACC · SLIDE · MOD** auf einer Fläche mit einer Linie in der Spurfarbe, rechts daneben **CLOCK · RESET** (graue Linie). Was ein Instrument nicht braucht, lässt es weg; die Reihenfolge bleibt. Alle Buchsen sind normale Ein- und Ausgänge, also auch mit anderen VCV-Modulen nutzbar. Neu dafür: MOD an SCHMELZ (auf Crescendo, Animate oder Tone, Rechtsklick-Menü), ACC und SLIDE an K-WASUB, RESET an FUNKE, DRUMS-Eingang an DRUM-X; bei MONO heissen SYNC und RETRIG jetzt CLOCK und RESET, bei FUNKE VIB jetzt MOD. Alle Module haben dieselben dunklen Regler (`res/knob/`).

> SCHMELZ, MIX, K-WASUB und UMLAUF entstanden im eigenen Repo `CamilloGF/vcv-synthis` (Plugin GENRA SYNTHIS) und sind seit 2.6.0 Teil des GENRA-Plugins. Ihre Modul-Slugs sind gleich geblieben; Patches, die sie aus dem GENRA-SYNTHIS-Plugin geladen haben, müssen sie neu einsetzen. Das GENRA-SYNTHIS-Plugin am besten deinstallieren, sonst stehen die Module doppelt im Browser.

### GENRA MONO: Bass-Synth nach dem Moog Minitaur

| | |
|---|---|
| ![GENRA MONO](docs/panels/genra_mono.png) | ![Preset-Liste](docs/panels/genra_mono_presets.png) |

Monophoner Synth (28 HP, Stand 2.10.0) im Look von MONK und den JIANT-Stimmen, Farbe **säuregrün** (GENRAs Bass-Farbe, wie K-WASUB).

- **Oszillatoren:** pro VCO WAVE (stufenlos Dreieck → Sägezahn → Rechteck → schmaler Puls), TUNE (±12 Halbtöne, fein um die Mitte – zum leichten Verstimmen) und LEVEL (hohe Pegel übersteuern das Filter); GLIDE; ACCENT (wie stark ACC wirkt).
- **Filter:** Klick auf das Feld öffnet die Liste, das Mausrad blättert: LADDER 24 (Moog, Standard, Bass bleibt bei Resonanz erhalten), LADDER 12, DIODE (303), MS-20, SVF LP/BP/HP (Oberheim SEM), OTA (Juno). CUTOFF, RES, EG AMT (bipolar), DRIVE, KEY TRK.
- **Hüllkurven:** Filter- und Amp-ADSR mit analogen Kurven (1 ms … 10 s).
- **LFO:** RATE (0,05–50 Hz), TRI/SQR, Stärke auf Tonhöhe und Filter. **RESET** (früher RETRIG) startet die Welle neu (z. B. GENRAs GATE). **CLOCK** (früher SYNC): Steckt eine Clock, läuft der LFO im Takt und RATE wählt den Notenwert (4 Takte … 1/32, auch punktiert und triolisch, im Tooltip); Clock-Auflösung im Rechtsklick-Menü, Standard 16tel wie GENRA.
- **STEREO:** WIDTH verteilt die beiden VCOs leicht nach links und rechts und legt einen feinen Chorus auf die Höhen; unter 150 Hz bleibt der Bass immer mono. Ohne Kabel in R ist L der Mono-Ausgang.
- **Eingänge:** V/OCT (0 V = C4), GATE, VEL, **ACC**, **SLIDE** – in derselben Reihenfolge wie GENRAs Bass-Ausgänge – und CV für CUT (1 V/Okt.), RES, DRIVE, RATE (1 V/Okt.; mit CLOCK: 1 V = 2 Notenwerte), VCA, EXT (externes Audio durchs Filter). **Ausgänge:** L, R.
- **ACC:** Eine akzentuierte Note (ACC beim Notenstart über 1 V) wird lauter und bekommt mehr Filterhüllkurve, wie bei der 303. **SLIDE:** Ist der Eingang gesteckt, gleitet MONO nur, solange SLIDE anliegt (Gleitzeit GLIDE, bei 0 eine kurze 303-Gleitzeit); die Hüllkurven starten dabei nicht neu, weil GENRA das Gate offen hält. Ohne Kabel wirkt GLIDE wie bisher auf jede Note.
- Oszillatoren und Filter laufen mit 2-facher Überabtastung.
- **Presets (ab 2.9.0):** Feld oben im Kopf – Klick öffnet die Liste, das Mausrad blättert. Die Werks-Presets stehen als eine Liste untereinander (ab 2.41.0 ohne Untermenüs nach Stil). Ein grüner Punkt hinter dem Namen zeigt, dass seit dem Laden ein Regler bewegt wurde. Eigene Presets: Rechtsklick → *Save preset as …* (Name, Enter), sie liegen in `Rack2/Genra/MonoPresets/` und erscheinen unter USER.

### FUNKE: Melodiestimme

![FUNKE](docs/panels/funke.png)

Die Stimme für GENRAs Melodiespur, 28 HP (bis 2.32: 30 HP), Farbe **cyan** (GENRAs Melodiefarbe). Die Eingänge passen zu GENRAs
Melodie-Ausgängen: V/OCT, GATE, VEL, ACC, SLIDE und CLOCK.

- **MODEL** (Feld: Klick öffnet die Liste, Mausrad blättert; CV-Eingang, übernommen bei jeder neuen Note):
  RHODES (FM-Tine) · ORGAN (Zugriegel, M1) · BELL (FM-Glocke) · MARIMBA · PLUCK (Karplus-Strong) · SQUARE (Puls,
  Grime) · SAW LEAD (drei verstimmte Sägen) · FLUTE (Sinus mit Atem).
- **TIMBRE / BITE** je nach Modell, z. B. Rhodes: Helligkeit und Bark der Tine / Hammeranschlag; Square: Pulsbreite /
  Tonhöhen-Blip im Anschlag; Pluck: Saite hell und lang / Anschlag hell. Der Tooltip nennt die Bedeutung fürs aktuelle Modell.
- **WIDTH** (Stereobreite), **SUB** (Sinus eine Oktave tiefer), **MONO · LEGATO · POLY** (8 Stimmen; bei POLY
  klingen auch mit einem einzelnen GENRA-Kabel die Ausklänge übereinander).
- **GLIDE** auf GENRAs SLIDE (ohne SLIDE-Kabel in MONO/LEGATO auf jeder Note, LEGATO auch zwischen gehaltenen Noten),
  **ACCENT**: was ACC bewirkt (lauter, mehr Filterhüllkurve, mehr Biss).
- **FILTER:** die acht Filter von GENRA MONO (LADDER 24/12, DIODE, MS-20, SVF LP/BP/HP, OTA) im Feld wie bei MONO,
  CUTOFF, RES, ENV (bipolar), KEY, eigene Filterhüllkurve F.ATK/F.DEC, DRIVE.
- **ENVELOPE** ADSR, **VIBRATO** DEPTH/RATE/DELAY (setzt nach DELAY langsam ein).
- **FX:** LO-FI (Bandeiern, weniger Bits und Samples), CHORUS, ECHO im Takt (1/16, 1/8, 1/8D, 1/4 von CLOCK; ohne
  Clock 120 BPM; Pingpong, FDBK), VERB. CLOCK-Auflösung im Kontextmenü (Standard 16tel wie GENRA).
- **CV:** MODEL, TIMBRE, BITE, CUT (1 V/Okt.), RES, MOD (Vibrato-Tiefe wie ein Modrad, früher VIB), RESET (Tempo neu messen), ECHO, LO-FI, ATK, REL.
  **Ausgänge:** ENV (Hüllkurve der neuesten Note), L, R (nur L gesteckt: mono).
- **Presets:** ab Werk nach Klang in BASS, LEAD, PAD, KEYS, FX (ab 2.41.0; Feld oben rechts, Klick = Liste, Mausrad blättert, Punkt = verändert), eigene
  über Rechtsklick → Save preset as … (`Rack2/Genra/FunkePresets`), dort auch Delete user preset und Open user preset
  folder. Laden lässt sich rückgängig machen; der Patch merkt sich den Namen.

| Stil | Presets (Modell) |
|---|---|
| SOUL · JAZZ · LO-FI | CLASSIC RHODES (RHODES) · NEO SOUL KEYS (RHODES) · LO-FI KEYS (RHODES) · JAZZ ORGAN (ORGAN) · VIBES (MARIMBA) |
| HOUSE · GARAGE | M1 ORGAN (ORGAN) · GARAGE BELL (BELL) · DEEP CHORD STAB (SAW LEAD) · FILTER HOUSE STAB (SAW LEAD) |
| DUB · REGGAE | DUB SKANK (ORGAN) · DUB MELODICA (FLUTE) |
| TECHNO · ELECTRO | ACID LEAD (SQUARE) · HYPNOTIC BLIP (MARIMBA) · DETROIT STRINGS (SAW LEAD) · DUB TECHNO STAB (SAW LEAD) · ELECTRO ZAP (SQUARE) |
| GRIME · DUBSTEP · DRILL | GRIME PULSE (SQUARE) · DRILL BELL (BELL) · DUBSTEP PLUCK (PLUCK) |
| POP · SYNTHWAVE · TRANCE | SUPERSAW (SAW LEAD) · 80S POLY (SAW LEAD) · KALIMBA (PLUCK) · FLUTE SOLO (FLUTE) |
| AMBIENT | AMBIENT BELLS (BELL) · SPACE RHODES (RHODES) · AIR PAD (FLUTE) |

### GRUND: Bassstimme

![GRUND](instruments/docs/panels/grund.png)

Die Stimme für GENRAs Bassspur, 30 HP, Farbe **grün** (GENRAs Bassfarbe). Eingänge wie bei FUNKE: V/OCT, GATE, VEL,
ACC, SLIDE, MOD; ohne Kabel über Rechtsklick → Follow GENRA → Bass.

- **MODEL** (Feld, Klick = Liste, Mausrad blättert; CV): UPRIGHT (Kontrabass gezupft) · ARCO (Kontrabass gestrichen) ·
  FINGER (E-Bass mit Fingern) · PICK (Plektrum) · SLAP (Daumen und Pop) · FRETLESS (mit „Mwah“) · SYNTH (Säge/Puls) ·
  REESE (verstimmte Sägen) · FM (2-Op, DX-Bass) · 808 (Sinus mit Pitch-Drop). Saiten als Karplus-Strong-Modell.
- **TIMBRE / BITE** je nach Modell (Tooltip), **BODY** (Holz, Box), **SUB** (Oktave tiefer), **MUTE** (Handballen:
  kürzer, trockener), **MONO · LEGATO**, **GLIDE** auf SLIDE, **ACCENT** (bei SLAP: Pop).
- **AMP:** DI · FLIP-TOP · STACK · FUZZ (Feld), TONE (Tiefpass), RES, F.ENV/F.DEC, DRIVE, COMP, KEY.
- **ENVELOPE** ADSR. **FX:** CHORUS, OCTAVE (Oktaver), WIDTH (nur die Höhen), VERB.
- **Presets:** ab Werk als eine Liste (ab 2.41.0; Feld oben rechts, Klick = Liste, Mausrad blättert, Punkt = verändert),
  eigene über Rechtsklick → Save preset as … (`Rack2/Genra/GrundPresets`). Presets speichern auch die FX-Einstellungen.
- **CV:** MODEL, TIMBRE, BITE, CUT (1 V/Okt.), MUTE, DRIVE, SUB, ATK, REL. **Ausgänge:** ENV, L, R (nur L: mono).

| Stil | Presets (Modell) |
|---|---|
| FUNK · SOUL · DISCO | MOTOWN P-BASS (FINGER) · FUNK SLAP (SLAP) · DISCO PICK (PICK) · FRETLESS SING (FRETLESS) |
| JAZZ · LO-FI · TRIP-HOP | JAZZ UPRIGHT (UPRIGHT) · WALKING BASS (UPRIGHT) · LO-FI FINGER (FINGER) · ARCO DARK (ARCO) |
| DUB · REGGAE | DUB ROOTS (FINGER) · STEPPERS SUB (SYNTH) |
| HOUSE · GARAGE | DEEP HOUSE (SYNTH) · ORGAN BASS (FM) · 2-STEP SUB (808) |
| TECHNO | TECHNO ROLL (SYNTH) · RUMBLE (808) · HARD RUMBLE (808) · HYPNOTIC PLUCK (SYNTH) · OFFBEAT SUB (SYNTH) · DUB TECHNO (SYNTH) · INDUSTRIAL (FM) |
| DRUM'N'BASS · JUNGLE | REESE (REESE) · NEURO REESE (REESE) · JUNGLE SUB (808) |
| HIP-HOP · TRAP · DRILL | 808 BOOM (808) · DRILL SLIDE (808) · BOOM BAP (UPRIGHT) |
| DUBSTEP · GRIME | GRIME SQUARE (SYNTH) · GROWL (FM) |
| ROCK · POP | ROCK PICK (PICK) · 80S DX BASS (FM) |

### GRUND FX: Effekt-Expander

![GRUND FX](instruments/docs/panels/grund_fx.png)

14 HP, rechts an GRUND andocken (LINK leuchtet). Fünf Sektionen, jede mit Ein/Aus-Taster und ihrem CV-Eingang direkt
in der Sektion: **COMP** (THRESH, RATIO, ATK, REL, Sidechain-Eingang SC: eine Kick duckt den Bass, GR-Anzeige) ·
**DRIVE** (TUBE, FET, FUZZ, CRUSH; TONE, MIX) · **EQ** (HPF 20–200 Hz, LOW, MID, HIGH ±12 dB) · **CHORUS** (RATE,
DEPTH) · **VERB** (SIZE, DAMP, PRE). Chorus und Reverb wirken standardmässig nur auf die Höhen (Kontextmenü), der Bass
bleibt mono. Die Einstellungen gehören zu GRUND: Ohne Expander klingen die Presets gleich, beim Andocken übernimmt der
Expander GRUNDs Werte.

### SCHMELZ: String Machine

![SCHMELZ](docs/panels/schmelz.png)

String Machine im Geist der 70er/80er (Vorbild: Waldorf Streichfett), 28 HP (bis 2.32: 32 HP), Farbe **rosa** (GENRAs Pad-Farbe). Zwei Klangteile, je bis
16 Stimmen, dazu Effekte.

- **Strings:** REGISTRATION überblendet stufenlos BASS · CELLO · VIOLA · VIOLIN · BRASS · ORGAN · CHOIR · SYNTH (ab 2.17
  von tief nach hoch; vorher stand BASS in der Mitte).
  CRESC (Einschwingen 3 ms … 6 s), RELEASE (10 ms … 8 s), TONE (dunkel … hell). OCT: BASE · BOTH · 8VA.
  ENS: OFF · ENS (Ensemble, drei modulierte Verzögerungen wie bei den String-Ensembles) · E+C (Ensemble + Chorus) ·
  CHO (Chorus); ENS DEPTH.
- **Solo:** SOUND überblendet BASS · E-PIANO · CLAVI · SYNTH · BELL. ATTACK, DECAY (zugleich Release), SUSTAIN,
  TREMOLO mit T.RATE (Stereo), VEL (Anschlagsempfindlichkeit), SUSTAIN-Taster (hält die Solo-Noten wie ein Pedal).
  SPLIT (LAYER · LOW · HIGH, Splitpunkt C4) gilt, wenn das Solo über die Strings-Eingänge spielt.
- **Effects · Master:** BALANCE Strings/Solo, ANIMATE (LFO bewegt die Registration) mit A.RATE, PHASER (nur Strings)
  mit P.RATE, REVERB mit SIZE, VOLUME.
- **Eingänge:** Strings V/OCT, GATE, VEL · Solo V/OCT, GATE, VEL (alle polyphon; ohne Solo-GATE spielt das Solo die
  Strings-Noten) · CV für REG (polyphon, pro Stimme), CRESC, REL, TONE, ENS, OCT, SOUND, DECAY, TREM, BAL, ANIM, VERB
  (0–10 V zum Regler addiert; ENS und OCT schalten in Stufen).
- **Ausgänge:** ENV (Strings-Hüllkurve, polyphon, 0–10 V), STR (Strings mit Ensemble, ohne Phaser/Hall), SOLO
  (trocken), L, R.
- **Mit GENRA:** PADS (V/OCT + GATE, poly) → Strings, MELODY → Solo, MOD → REG oder ANIM.
- **Presets:** ab Werk nach Klang in BASS, LEAD, PAD, KEYS, FX, wie bei FUNKE (Feld oben rechts; eigene in `Rack2/Genra/SchmelzPresets`).

| Stil | Presets (Registration) |
|---|---|
| STRING MACHINE CLASSICS | SOLINA DREAM (VIOLIN) · CRUMAR STRINGS (VIOLA) · ANALOG CELLO (CELLO) · STRING + BRASS (VIOLIN) · PHASED STRINGS (VIOLIN) |
| HOUSE · GARAGE · DISCO | DISCO STRINGS (VIOLIN) · DEEP HOUSE PAD (ORGAN) · GARAGE CHORDS (ORGAN) · PIANO HOUSE STAB (ORGAN) |
| AMBIENT · LO-FI · TRIP-HOP | AMBIENT CLOUD (CHOIR) · LO-FI TAPE PAD (VIOLA) · TRIP-HOP NOIR (CELLO) · EP + STRINGS (VIOLA) · GLASS CHOIR (CHOIR) |
| TECHNO · DUB TECHNO | DUB TECHNO CHORD (SYNTH) · DETROIT PAD (SYNTH) · DARK DRONE (BASS) · HYPNOTIC SWEEP (CHOIR) |
| DUB · REGGAE | DUB ORGAN PAD (ORGAN) |
| GRIME · DRILL · DUBSTEP | GRIME STRINGS (VIOLIN) · DRILL CHOIR (CHOIR) |
| POP · SYNTHWAVE · TRANCE | SYNTHWAVE PAD (SYNTH) · TRANCE SWELL (SYNTH) · CINEMATIC (CELLO) · ANALOG BRASS (BRASS) |

### SCHLAG: Sample-Drums nach dem Polyend Play (ab 2.26.0)

![SCHLAG](docs/panels/schlag.png)

Eine Sample-Drum-Maschine für GENRAs Drumspur, 46 HP, blau-violett. Keine Pad-Matrix: die Schläge kommen von GENRA (bearbeitet im GRID), von den TRIG-Buchsen, über V/OCT + GATE oder MIDI IN. Acht Spuren in GENRAs Reihenfolge (KICK, SNARE, CLAP, RIM, C.HAT, O.HAT, TOM, PERC), jede spielt WAV-Dateien aus einem eigenen Ordner.

- **Sample wählen:** Klick auf eine Spur im Display öffnet das Windows-Dateifenster: durch die Ordner klicken, eine WAV-Datei wählen. Sie wird das Grund-Sample, ihr Ordner ist der Ordner der Spur; **SAMPLE** blättert im Ordner. Das Fenster startet im Ordner der Spur bzw. im **Haupt-Ordner** (Root). Den Root wählst du beim ersten Klick im Ordnerfenster; ändern jederzeit per Rechtsklick › *SAMPLE ROOT FOLDER › Choose another root folder …* (gilt für alle Patches auf diesem PC). Im Rechtsklick-Menü stehen unter *SAMPLES* auch die acht Spuren zum Wählen. Patches merken sich den Ordner relativ zum Root, auf einem anderen PC reicht derselbe Aufbau unter einem anderen Root. Fehlt ein Ordner, steht MISSING im Display, die Spur bleibt stumm. WAV in jeder Samplerate, 8–32 Bit oder Float, mono oder stereo, bis 30 s und 512 Dateien pro Ordner. Hinweis: Wie beim MIDI-Import ist das ein Windows-Fenster; mit manchen ASIO-Treibern kann es die Audio-Engine kurz anhalten.
- **RANDOM** (wie der Randomizer des Play, nur aus dem Ordner der Spur) ist ein **Endlos-Regler** ohne Zeiger (ab 2.29.1): in der Mitte steht der Wert in Prozent, der Bogen aussen zeigt ihn auch. Jeder Schritt beim Drehen (1 %, mit Strg feiner) würfelt sofort für jeden Schritt ein Sample aus dem Ordner, nach rechts mehr, nach links weniger; der Wert bestimmt, wie weit es vom Grund-Sample weg sein darf (wenig: Nachbarn, viel: der ganze Ordner). Bei **0 %** bleibt er stehen: alle Schritte spielen wieder das Grund-Sample. Mausrad: 5 % pro Raste, Doppelklick: 0 %. Eine ganze Drehung ist ein UNDO-Schritt. Das Ergebnis bleibt stehen, bis du wieder drehst. Die Schrittleiste im Display zeigt den laufenden Takt: violett = Schlag mit Grund-Sample, gelb = gewürfeltes Sample, weisser Rahmen = Position. **BASIC** (pro Spur und im MASTER für alle) setzt zurück (RANDOM auf 0 %), **RND ALL** gibt jeder der 8 Spuren einen eigenen Zufallswert zwischen 10 und 100 % und würfelt sie damit neu (ab 2.32.0; jeder Druck ergibt eine neue Mischung), **UNDO** nimmt das letzte Würfeln / BASIC zurück, samt den RANDOM-Werten (auch Strg+Z). Der RND-Eingang würfelt per Trigger (mono: alle, polyphon: Kanal n = Spur n).
- **Vier Regler pro Spur mit Dropdown** (Klick auf das Feld): SOUND – Level, Pan, Tune (±24 Halbtöne), Microtune (±100 Cent), Start, End (End vor Start = rückwärts), Attack, Decay · SPACE – Send A, Send B · TONE – Cutoff (DJ-Filter: links Tiefpass, rechts Hochpass), Resonance, Drive, Bits · PLAY – Repeat Type (18 Arten wie beim Play: Straight, Fade, Raise, Pong, Arp Down/Up, Tank, Alien, Echo, Your Crush, Glitter, Effectron, To And From, Round Trip, Octaves, Game Over, Down And Up; nach Gehör nachgebaut), Repeat Grid (2 Hits | 1 Step … 16 Hits | 8 Steps), Chance (Always, 90–10 %, Play N / Skip M, Skip N / Play M über die Durchläufe), Action (Random Sample, Note, Octave Up, Microtune, Cutoff, Repeat, Start, End oder Humanize – würfelt bei jedem Schlag neu; steht Action auf Play Step, entscheidet Chance, ob der Schlag spielt, sonst ob die Action greift). Beim Drehen zeigt das Feld den Wert. Eine Funktion, die schon auf einem anderen Regler der Spur liegt, tauscht den Platz.
- **M / S** pro Spur (Mute gelb, Solo grün), **CHOKE** an der O.HAT: die geschlossene Hat schneidet die offene ab (Grundeinstellung an).
- **MASTER:** ACCENT (wie viel lauter ein Schlag mit ACC ist), LEVEL, **MIDI IN** (Klick: Gerät und Kanal; Noten nach General MIDI auf die Spuren, ausserhalb ab C jeder Oktave wie beim GRID), RND ALL, UNDO, BASIC, **PRINT › ABLAUF**: die gewürfelten Samples bleiben beim ABLAUF-Pad, das GENRA gerade spielt; startet GENRA dieses Pad wieder, kommen sie zurück (gespeichert im SCHLAG, pro Pad-Nummer). Ein fester Limiter sitzt am Ausgang. Eingebaute Effekte gibt es keine.
- **Kits** (Feld im Kopf): Ordner, Grund-Samples und Regler aller Spuren speichern und laden, „Init knobs“ setzt die Regler zurück und lässt die Samples. KIT-Eingang: nächstes Kit.
- **Buchsen:** GENRA-Leiste DRUMS (poly 8) · V/OCT · GATE · VEL · ACC · CLOCK · RESET, dazu RND, KIT, **CV 1–4** (eine pro Reglerreihe, polyphon: Kanal n = Spur n, mono: alle Spuren, ±5 V = ± halber Bereich), pro Spur TRIG und OUT (mono, trocken, mit Level, ohne Pan; die Spur bleibt im Mix), L/R (ohne Kabel in den MIX), **SEND A** und **SEND B** je L/R – ohne Kabel nimmt GENRA FX sie zusammen mit den Sends des MIX (Rechtsklick › *Sends to GENRA FX*; ein Kabel in der Send-Buchse hat Vorrang).
- **MIDI-Aufnahme im GRID:** GRIDs MIDI-Eingang steht auf **Auto** und übernimmt das Gerät von SCHLAGs MIDI IN. Mit REC im GRID spielst du SCHLAG übers Pad und nimmst gleichzeitig ins Pattern auf (Kopfzeile „MIDI ‹ SCHLAG“). Auto aus (Rechtsklick im GRID) = Gerät von Hand.

### JIANT DRUM-X

| VOICE | DRUM-X | ANIMAL |
|---|---|---|
| ![VOICE](instruments/docs/panels/jiant_voice.png) | ![DRUM-X](docs/panels/jiant_drumx.png) | ![ANIMAL](instruments/docs/panels/jiant_animal.png) |

DRUM-X ist einer von drei Klangerzeugern aus der Firmware von [JIANT FM](https://github.com/juanjiant-bit/JIANT) (Juan Jiant, ein Fork von [Felucca](https://github.com/hugelton/Felucca), GPL-3.0), im GENRA-Look und jeweils in einer eigenen Farbe: **VOICE rot**, **DRUM-X blau-violett** (GENRAs Drum-Farbe), **ANIMAL grün**. Das Display zeigt links die Zeichnung der Firmware (Vokaltrakt, Kit-Kolonie, Kreatur), rechts Preset bzw. Kit und die Einstellungen.

- **DRUM-X** (28 HP): 8 synthetische Drum-Spuren mit Varianten A/B und MORPH, 9 Kits (Kit-Feld im Kopf: anklicken = Liste, Mausrad = blättern). Unter dem Display die acht Pads: anschlagen und die Spur für SOUND wählen (PITCH … COLOR, A | B im Titel von SOUND); unter jedem Pad sein **LVL** und sein **TRIG**-Eingang. MASTER: MORPH, DLY, REV, LVL. 7 Kit-Makros mit CV. Unten DRUMS (GENRA), V/OCT + GATE nach General MIDI, ACC, die CVs und die Ausgänge (8 Einzelausgänge, Mix L/R).
- Presets bzw. Kits gibt es auch im Rechtsklick-Menü. Alte Patches mit den einzelnen Plugins *JiantVoice*, *JiantDrumX*, *JiantAnimal* finden die Module hier nicht automatisch – dort einmal neu einsetzen.

### MIX: 4-Kanal-Stereomixer

![MIX](docs/panels/mix.png)

Mixer für die vier GENRA-Spuren, 28 HP. Jeder Kanal in der Farbe seiner Spur (DRUMS blau-violett, BASS säuregrün, MELODY
cyan, PADS rosa), der Master dunkel.

- **Pro Kanal:** IN L/R (R unbelegt = L; polyphone Eingänge werden summiert), HIGH/LOW (Kuhschwanz-EQ bei 6 kHz /
  120 Hz, ±12 dB), SEND A und SEND B (beide nach dem Fader), DUCK (wie stark der Kanal beim Duck-Trigger zurückgeht), PAN (Balance),
  LEVEL (0,75 = 0 dB, voll = +5 dB) mit Pegelanzeige, MUTE und SOLO (beleuchtet). CV: LVL (0–10 V, wie ein VCA),
  PAN (±5 V).
- **Master:** DUCK (Tiefe) und TIME (20 ms … 1 s, Erholzeit) – den KICK-Ausgang von GENRA in die DUCK-Buchse stecken,
  dann pumpen die anderen Spuren mit. zwei Effektwege A und B: SEND A/B (Pegel der Ausgänge SND A L/R bzw. SND B L/R) und RET A/B (Pegel der Rückwege
  RET A L/R bzw. RET B L/R, R unbelegt = L), z. B. A für Hall, B für Delay. WIDTH
  (Mono … doppelt breit), DRIVE (Sättigung), MASTER mit Stereo-Pegelanzeige, OUT L/R (weicher Limiter ab 8 V).

---

## Shoutouts 🙌

Ohne diese Leute und ihren offenen Code gäbe es einige Stimmen in GENRA und GENRA Instruments nicht.

### Juan Jiant – VOICE, DRUM-X, ANIMAL

Ein ganz besonderer Dank an **[Juan Jiant](https://github.com/juanjiant-bit)**! Seine Firmware [JIANT FM](https://github.com/juanjiant-bit/JIANT) steckt hinter VOICE, DRUM-X und ANIMAL – der singende Vokaltrakt, die Kit-Kolonie aus kleinen Kreaturen und die Tierrufe aus physikalischen Modellen sind seine Ideen und seine Arbeit. Ohne seinen offenen Code (GPL-3.0) gäbe es die drei Stimmen in diesem Plugin nicht. Gracias, Juan – schaut euch sein Repo an und lasst ihm einen Stern da! ⭐

---

## Installation

### Windows

**Fertige Version (empfohlen):** Unter [**Releases**](https://github.com/Camillowup/Genra-for-Vcv/releases) die neueste `Genra-2.x.x-win-x64.vcvplugin` herunterladen, dazu `GenraInstruments-…-win-x64.vcvplugin` für die Instrumente aus GENRA Instruments.

1. Die Datei nach `%LOCALAPPDATA%\Rack2\plugins-win-x64\` kopieren (in Rack: *Help › Open user folder*, dort `plugins-win-x64`). Ältere `Genra-2.x-…vcvplugin`-Dateien und den Ordner `Genra` dort vorher löschen.
2. Rack neu starten.

**Testversion aus der Entwicklung:** Jeder Push baut automatisch (4–6 Minuten). Unter **Actions** den grünen Lauf öffnen → unten bei **Artifacts** `genra-windows` (und `genra-instruments-windows`) laden → Zip entpacken → wie oben installieren. Diese Builds löscht GitHub nach 90 Tagen; Releases bleiben.

### macOS (neu ab 2.31.1, noch ungetestet)

Für den Mac gibt es zwei Dateien pro Plugin: **`…-mac-arm64.vcvplugin`** für Macs mit Apple-Chip (M1 und neuer) und
**`…-mac-x64.vcvplugin`** für ältere Intel-Macs. Die Datei in den Plugin-Ordner des Rack-Benutzerordners kopieren (in
Rack: *Help › Open user folder*, dort `plugins-mac-arm64` bzw. `plugins-mac-x64`), Rack neu starten. Testversionen: Mac-Builds
laufen nur beim Release oder von Hand (**Actions** › *Run workflow*), dann bei **Artifacts** `genra-mac-arm64` /
`genra-instruments-mac-arm64` (bzw. `-x64`).

Es ist dasselbe Plugin wie unter Windows, aus demselben Code: gleiche Module, gleiche Version, Patches laufen auf beiden
Systemen.

> 🍎 **Tester für Apple-Geräte gesucht!** Die Mac-Versionen werden automatisch gebaut, aber noch niemand hat sie auf
> einem echten Mac ausprobiert. Wenn du einen Mac mit VCV Rack 2 hast: Plugins installieren, ein paar Module laden
> (vor allem DRUM-X, VOICE, ANIMAL, K-WASUB, GOLANA, UMLAUF, Follow GENRA zwischen den beiden Plugins, MIDI-Export) und
> in einem [Issue](https://github.com/Camillowup/Genra-for-Vcv/issues) kurz schreiben, was geht und was nicht
> (Mac-Modell, macOS- und Rack-Version, bei Problemen Rack › *Help › Open user folder* › `log.txt`). Danke!

### Neue Version veröffentlichen

**Neue Version veröffentlichen:** Versionsnummer in `plugin.json` erhöhen (Hauptversion bleibt 2), testen, `main` auf den Branch `release` pushen. Der Workflow baut, legt den Tag `v<Version>` an und veröffentlicht den Release mit allen `.vcvplugin`-Dateien (GENRA und GENRA Instruments, je für Windows, Mac arm64 und Mac x64; die Version von GENRA Instruments steht in `instruments/plugin.json`). Entwickelt wird auf `dev`, `main` wird einmal am Tag aktualisiert.

---

## Projektstruktur

```
src/genra/Engine.hpp/.cpp   Theorie, Akkorde, Generierung, Auswertung pro Step
src/genra/Genres.cpp        64 Genres / 138 Varianten (Wahrscheinlichkeitsraster), Tonleitern, Genre-Gewohnheiten
src/genra/Midi.cpp          MIDI-Export/-Import
src/genra/Store.cpp         Speicherformat (pattern3) + Übernahme von v2-Patches
src/genra/Edit.cpp          Bearbeiten: Einfrieren, Noten schreiben, Chord Follow, Snap, Copy/Paste
src/genra/GenraModule.hpp   GENRA-Moduldefinition (auch vom Editor genutzt)
src/grid/GenraGrid.cpp     Grid-Editor-Modul
src/genra/Arranger.hpp/.cpp Song-Teile für ABLAUF (Intro, Build, … aus einem Pattern), ohne Rack testbar (test/test_ablauf.cpp)
src/ablauf/           ABLAUF: Modul (Ablauf.cpp), Frontplatte aus tools/panels/ablauf_panel.py (real | preview <datei.png>)
res/GenraGrid.svg     Frontplatte des Editors (tools/panels/grid_panel.py real)
src/genra/Genra.cpp         Rack-Modul, Display, Menüs
res/Genra.svg         Frontplatte (tools/panels/genra_panel.py real), Vorschau: tools/panels/genra_panel.py preview <datei.svg>
tools/panels/panellib.py     gemeinsame Panel-Bausteine (GENRA-Leiste)
src/jiant/            JIANT DRUM-X (Modul, Kern-Lader, gemeinsamer Look JiantUI.hpp – auch für VOICE/ANIMAL in instruments/)
jiantcore/            die drei Firmware-Kerne als eigene kleine Bibliotheken (res/*core.dll beim Build; voice/animal für instruments/)
jiant.tar.gz          Firmware-Quellen von JIANT FM (beim ersten Build nach jiant/ entpackt)
res/JiantDrumX.svg    Frontplatte (tools/panels/jiant_panel.py real, schreibt auch VOICE/ANIMAL nach instruments/res)
src/mono/             GENRA MONO: Modul (GenraMono.cpp), Klang-Engine (MonoDsp.hpp, ohne Rack testbar), Presets (MonoPresets.hpp)
res/GenraMono.svg     Frontplatte (tools/panels/mono_panel.py real), Vorschau: tools/panels/mono_panel.py preview <datei.png> <Rack> [menu|presets]
src/funke/            FUNKE: Modul (Funke.cpp), Klang-Engine (FunkeDsp.hpp, ohne Rack testbar), Presets (FunkePresets.hpp), Frontplatte: tools/panels/funke_panel.py
src/ui/GenraUI.hpp    GENRA-Look (Farben, Schriften, Lampenreihe), auch für die Instrumente in instruments/
src/Follow.*, src/link/ kabellose Verbindungen (Follow GENRA, MIX, GENRA FX), über beide Plugins (Link-Hub: link/Hub.hpp)
instruments/          das zweite Plugin GENRA Instruments: K-WASUB, GOLANA, UMLAUF, MONK, VOICE, ANIMAL, MATH … KESSEL samt Kernen,
                      Firmware (kwasub/, golana/), VADER (vader/), Frontplatten (res/) und eigenem Makefile
src/ui/PresetBank.hpp Presets für FUNKE und SCHMELZ (Liste, Header-Feld, User-Presets, Kontextmenü)
src/schmelz/          SCHMELZ: Modul, Klang-Engine (SchmelzDsp.hpp, ohne Rack testbar), Presets (SchmelzPresets.hpp)
src/mix/              MIX: Modul und Engine (MixDsp.hpp, ohne Rack testbar)
src/stotter/          STOTTER (Modul, Engine StotterDsp.hpp, Layout aus tools/panels/stotter_panel.py)
src/schlag/           SCHLAG (Modul Schlag.cpp, Klang/WAV ohne Rack testbar: SchlagDsp.hpp, test/test_schlag.cpp; Frontplatte tools/panels/schlag_panel.py)
res/Schmelz.svg …     Frontplatten: tools/panels/schmelz_panel.py, mix_panel.py … (jeweils real | preview <datei.png> <Rack-Quellen>);
                      die Werkzeuge der Instrumente (kwasub_panel.py, umlauf_panel.py, golana_panel.py …) schreiben nach instruments/
test/                 Engine- und MIDI-Tests (g++, ohne Rack); instruments/test: kwcore_test.c, glcore_test.c, vader_test.c (gcc), siehe Workflow
```

## Lizenz und Credits

GPL-3.0-only (siehe `LICENSE`). Die Credits der Instrumente in GENRA Instruments: [instruments/README.md](instruments/README.md).
- **DRUM-X:** [JIANT FM](https://github.com/juanjiant-bit/JIANT) von Juan Jiant, ein Fork von [Felucca](https://github.com/hugelton/Felucca) – GPL-3.0
- **Genre-Gewohnheiten und die Dark-Genres (2.30):** nach [DARK-1](https://github.com/sparky480v/Dark-1) von Polystellarflow (ein Fork von PERF-1 von deamonSLINKY, HYP-1 von RedtailWorks, AMB-1 von Charles Vestal) – GPL-3.0-only. Ideen (ohne Code): MUTATE-Modi nach JIANT FM, Melodie-Perioden nach [Makohai](https://github.com/delirioux/makohai) (delirioux), VARY nach DEVELOP in [Tessera](https://github.com/Rastapopolix/tessera) (Theo Dainis).

Alle Lizenztexte der Fremdteile liegen im Plugin-Ordner unter `licenses/` (Übersicht: `licenses/README.md`).
