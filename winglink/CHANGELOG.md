# WING-LINK – Änderungen

## 2.13.0 (17. Dez. 2026, Zweig `umbau`, kein Release)

- **Fehler 1 behoben:** Umbenennen traf mit „Link Customization to Source“ die USB-Quelle (bei Stereo-Paaren auch den
  Nachbarkanal). Kanäle, die Racks Audio über USB bekommen, werden jetzt einmal entkoppelt (clink aus); Name, Farbe und
  Icon gehen an den Kanal selbst. Kanäle auf eigenen WING-Eingängen bleiben, wie sie sind.
- **Fehler 2 behoben:** WING-LINK X zeigt seine Kanäle richtig (4 Stereo-Paare: CH 13 – 16 · 4 ST statt CH 13 – 20).
- **Fehler 3 behoben:** SYNC (auch am X) schickt keine alten USB-Nummern aus einem früheren MIRROR mehr, sondern nimmt
  die, die die WING jetzt hat.
- **Fehler 4 behoben:** Die rechte Spur eines Stereo-Paars folgt der linken (eigener WING-Eingang ja/nein) und schickt
  wieder Audio.
- **Fehler behoben:** Eine Spur per Rechtsklick auf einen anderen Kanal nimmt Name, Farbe und Icon mit an die WING.
- **Schrift** nach der Regel (mind. 1,8 mm, unter Reglern und Buchsen 2,0 mm) auf allen WING-Panels; über SYNC / MIRROR
  „TO WING“ / „FROM WING“.

## 2.12.0 (1. Dez. 2026, Zweig `umbau`, kein Release)

- **WING-LINK X hat einen eigenen SYNC** (Rack › WING, nur seine 8 Spuren: Namen, Farben, Icons, USB-Routing,
  Stereo-Paare), mit Lämpchen; MIRROR rückt nach rechts – beides sitzt wie am Hauptmodul. Per MIDI-MAP lernbar.
- **Fehler behoben:** Ein eingefügter WING-LINK X zog die Fader an der WING auf seine 0 dB. Jetzt übernehmen neu
  erscheinende Spuren die Werte der WING (alles wird neu gelesen, nichts von ihnen geht zuerst hinaus).
- **WING-EQ:** Die Punkte im Display lassen sich ziehen – links/rechts FREQ, hoch/runter GAIN, Mausrad Q, Doppelklick
  0 dB, Shift fein, Strg+Z macht es rückgängig; beim Ziehen steht der Wert im Display (z. B. BAND 2 · 1.2 kHz ·
  +4.5 dB). Steckt ein Kabel an GAIN / FREQ des Bands, geht diese Richtung nicht.
- **WING-EQ:** Die SHV-Taster sind weg, LOW und HIGH sind Shelf; Peak nur per Rechtsklick (LOW / HIGH as a peak).
- **WING-EQ und WING-DYN** folgen neu eingefügt dem an der WING angewählten Kanal (SELECT); gespeicherte Patches
  behalten ihre Einstellung.

## 2.11.0 (27. Nov. 2026, Zweig `umbau`, kein Release)

- **Stereo-Paare**: Schalter **ST** zwischen zwei Spuren (1|2, 3|4 …, auf WING-LINK und WING-LINK X). An: die zwei
  Spuren sind ein Stereo-Kanal der WING mit einem Fader (z. B. Spur 9 + 10 = CH 9 ← USB 9/10). Jede Spur behält ihre
  Regler und ihre Buchse (AUDIO L / AUDIO R), gelinkt bewegen sich alle zusammen. Ein Display über beide Spuren mit
  STEREO und „L + R LINKED“. Die Spuren danach rücken auf (die WING zählt das Paar als einen Kanal). ST aus: wieder
  zwei Mono-Spuren. **SYNC** stellt an der WING die USB-Quelle auf Stereo und den Kanal darauf. Per MIDI-MAP lernbar.
- **MIRROR** erkennt Stereo-Kanäle der WING und macht daraus Paare.
- **WING-LINK X** hat einen eigenen **MIRROR** (nur seine 8 Spuren).

## 2.10.0 (27. Nov. 2026, Zweig `umbau`, kein Release)

- **WING-LINK hat 16 Spuren** (63 HP). SD-Karten und TRACKS sitzen weiter rechts.
- Neue Taste **MIRROR** (WING › RACK) neben **SYNC** (RACK › WING): liest alles von der WING neu (Namen, Farben,
  Icons, Fader, Mutes …) und übernimmt das **Routing**: Kanäle auf USB bekommen ihren Ton aus Rack über genau diesen
  USB-Eingang; Kanäle auf einem eigenen Eingang der WING (LCL, A, B, C, AES …) **behalten ihn** – ihre AUDIO-Buchse
  wird nicht gesendet, SYNC lässt sie in Ruhe. Rechtsklick › USB channels hebt das wieder auf.
- Im Strip-Display steht die Quelle: „CH 3 · USB 3“, „CH 13 · LCL 1“ (blau: behält den eigenen Eingang). Die
  Hauptanzeige z. B. „AUDIO → USB 1–12 · CH 13–16 FROM WING INPUTS“.
- **WING-LINK X** bleibt 8 Spuren (33 HP) und ist **verkettbar**: bis zu 4 nebeneinander, jedes nimmt die nächsten 8
  Kanäle (bis 48). Anzeige „LINKED · X 1 OF 2“.
- Nur die benutzten Audio-Kanäle werden umgerechnet (bis 48).
- WING-REC: Spuren 1–16 sind jetzt die 16 von WING-LINK.
- Achtung alte Patches: Parameter-Nummern von WING-LINK haben sich verschoben (16 Spuren); MIDI-MAP-Zuordnungen von
  WING-LINK neu lernen. Kanalwahl der Spuren wird übernommen (alte X-Spuren werden zu 17–24).

## 2.9.0 (27. Nov. 2026, Umbau 2026 Schritt 7, Zweig `umbau`, kein Release)

- Zieht in den Überordner **Genra-for-Vcv** (`winglink/`).
- **MIDI-MAP** für alles, was bisher nur klickbar war (neue Parameter, hinten angehängt): WING-LINK die beiden SD-Karten
  und STEP von START CH; WING-LINK und WING-LINK X pro Spur Farbe und Symbol (nächste/r); WING-REC die grosse REC-Taste;
  WING-FX die Effekt-Wahl jedes Platzes (ein Feld: ein Regler geht durch die Liste) und STEP der Plätze; WING-IN die
  Quelle jedes USB-Ausgangs (ein Feld). Lernen: in MIDI-MAP auf „lernen“, dann den Teil anklicken.
- **WING-REC** synchronisiert jetzt mit **GENRA TECHNO** oder **GENRA CHOP** (statt GENRA und ABLAUF): die Aufnahme
  beginnt mit ihrem Start (ihr Takt läuft) und endet mit dem Stopp; Marker bei jeder neuen Song-Zeile der Seite SONG.

## 2.8.0

Neues Modul **WING-REC** (Rekorder): jede Spur von WING-LINK, X und WING-IN (oder IN 1–16) als eigene WAV in Rack und
die SD-Karten der WING (WING-LIVE) mit einem REC; SYNC zu GENRA (RUN/STOP), Marker per MARK und bei jedem ABLAUF-Song-
Teil, Stereo-Paare (ST, von der WING übernommen), pro Aufnahme ein Ordner mit `Markers.txt` und Ableton-Live-12-Set;
SD-Transport, Marker, Sessions, Play-Modus; SPLIT zerlegt eine SD-Session in eine WAV pro Spur.
Noch nicht an der WING geprüft.

WING-LINK: fragt für WING-REC zusätzlich ab, ob die Quelle eines Kanals stereo ist, und mehr vom SD-Rekorder
(Marker, Sessions).

## 2.7.0

Fehler behoben und Rechenzeit gespart; an Bedienung und Aussehen ändert sich nichts. Noch nicht an der WING getestet.

Fehler:
- **Initialize / Randomize** schicken nichts mehr an die WING: Randomize lässt alle Regler, die zur WING gehören, in
  Ruhe (WING-LINK, X, FX, EQ, DYN); nach Initialize werden die Werte der WING neu gelesen statt 0 dB / Mute aus gesendet.
- **CV auf einem Fader, EQ- oder FX-Regler** hält die Abfragen nicht mehr auf (Namen, Solo, Sends, FX, SD-Status):
  ein Wert geht nur noch hinaus, wenn er sich – gerundet wie die WING ihn nimmt (0,1 dB …) – geändert hat, und eine
  Abfrage, die 100 ms wartet, kommt zuerst dran.
- Eine Fehlermeldung der WING landet bei der Abfrage, zu der sie gehört (vorher manchmal beim letzten Befehl).
- WING-IN: nach dem Entfernen und Wieder-Einfügen spielt kein alter Rest aus dem Puffer.
- Zahlen an die WING immer mit Dezimalpunkt, auch wenn ein DAW-Host (Rack als Plugin) auf Komma umstellt.
- Audio-Thread: keine Texte mehr für das MIDI-Log, solange nicht geloggt wird; kein Warten auf die Anzeige (Mutex);
  keine neuen Einträge in der Namensliste; zwei Datenrennen zwischen Engine und Anzeige beseitigt (Log, Modellnamen
  von WING-DYN).

Rechenzeit:
- Namen, Farben, Icons und Quellen der Kanäle werden alle 6 s abgefragt (vorher alle 1,5 s); Fader, Sends, Solo, FX,
  EQ, DYN wie bisher.
- Der Steuertakt richtet sich nach der Abtastrate (bei 96 / 192 kHz nicht mehr doppelt / vierfach so oft).
- Lichter von WING-FX, -EQ, -DYN im Steuertakt statt pro Sample; kleinere Ersparnisse im Steuertakt und bei WING-IN.
- Anzeige: die EQ-Kurve wird nur neu gerechnet, wenn sich ein Regler bewegt hat; Name / Farbe / Icon je Kanalzug
  einmal pro Bild geholt.
- Beim Verbinden werden die FX-Plätze nicht mehr mehrfach abgefragt.
