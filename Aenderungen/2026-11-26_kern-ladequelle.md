---
titel: Der Kern lädt seine Umgebung selbst (Wellen laufen auch, wenn kein Spieler am Kern steht)
typ: behoben
modi: alle
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Kern-Fern, Bohrung
experiment:
---

**Was:**
- **Ladequelle am Kern** (`TDKernLadung.cpp`): Solange die Kern-Verteidigung läuft (Einsatz, Endlos, Bohrung, Überfall), hängt am Kern eine Ladequelle der Engine (`UWorldPartitionStreamingSourceComponent`) mit eigenem Radius (`Kern.Ladequelle.Radius`, Standard 350 m; die Fronten liegen bis 250 m entfernt, das Navigationsnetz des Kerns reicht 320 m). Nur auf dem Server. Endet der Lauf oder wird der Kern abgebaut, wird sie entfernt.
- **Fronten nur von fertiger Umgebung:** Misst `SucheFronten` auf einer nicht fertig geladenen Umgebung, merkt es sich das. Sobald alle Kacheln im Radius aktiv sind (`Kern.Ladequelle.Ruhe`, Standard 3 s, und das Netz ruhig), werden die Fronten neu gemessen; Klippenprobe und frühe Prüfung laufen danach noch einmal. Ändern sich die Fronten, kommt die Zeile „Fronten neu bestimmt“.
- **Wellenstart wartet:** Die Welle startet erst, wenn die Umgebung geladen ist und die Fronten darauf gemessen sind (höchstens `Kern.Ladequelle.WarteMax`, Standard 60 s; danach Warnung im Log und Start wie bisher).
- **Schalter:** `Kern.Ladequelle` (1 = an, 0 = Verhalten bis 0.13).
- **Messzeilen im Log:** „Kern-Umgebung: Ladequelle am Kern an …“, „… geladen nach N s“, „… kein Spieler im Laderadius (nächster N m), Umgebung geladen, Speicher N MB“ (alle 10 s), „… Fronten nach dem Laden neu gemessen“.
- **Selbsttest:** Schritt `spielerNach` (setzt den Spieler in einem Abstand zum Kern ab, er schwebt dort; `"kern"` holt ihn zurück). Pläne `Kern-Fern` (Spieler 600 m weg, Welle 6 läuft ohne ihn, kein Sicherheitsnetz) und `Kern-Fern-Aus` (Gegenprobe mit ausgeschalteter Ladequelle, erwartet rot).

**Warum:** Fund A aus dem Testfenster 4 (26.11.2026), Marius: „Ja, vor dem Release“ und „Ja, A1 bauen“. Das Spiel lädt die Welt in Kacheln um die Spieler. Im Plan `Bohrung` stand der Spieler nach dem Neustart 495 m statt 229 m vom Testkern: 61 statt 100 Weltobjekte, keine Klippensperre, andere Fronten mit kürzeren Wegen, 40-mal „aus der Welt gefallen“ (das Sicherheitsnetz setzte die Gegner zurück). Im Koop ist das ein echter Fall, wenn der Host woanders unterwegs ist, ebenso bei Wellen auf Zeit. Die Alternative „Welle wartet, bis ein Spieler am Kern steht“ hätte Wellen auf Zeit angehalten.

**Nicht bekannt, zu messen im Testfenster 5:** Speicher und Bildzeit, wenn der Spieler weit weg ist (zwei geladene Gebiete); wie lange das Laden dauert; ob die Abfrage „alle Kacheln aktiv“ der Engine in Satisfactory zuverlässig fertig meldet (sonst wartet jeder Wellenstart 60 s und warnt – das zeigt jeder Plan mit „keine Warnungen“); ob 600 m im Spielstand W06 reichen, damit die Umgebung ohne Ladequelle entladen wird (Gegenprobe).

**Stand:** gebaut und **im Selbsttest belegt** (Testfenster 5, 27.11.2026, Bericht `Satisfactory\Testberichte\2026-11-27_Testfenster-5.md`): Gegenprobe `Kern-Fern-Aus` (Spieler 605 m vom Kern, Ladequelle aus) 6 bis 7 Abstürze und 2 Festgefahrene; `Kern-Fern` mit Ladequelle 0 und 0, kein Sicherheitsnetz, die Umgebung bleibt geladen; beide Pläne zweimal gelaufen. Bildzeit in Welle 6 mit und ohne Ladequelle gleich. Paket `Release`: außerhalb des Plans `Bohrung` 0 Abstürze und 0 Festgefahrene (26.11.: 40 und 4). Der Wellenstart wartete nur im Plan `Netzumbau`, 0,1 s. **Nicht belegt:** Koop (Host woanders, Mitspieler am Kern), Endlos, Bohrung und Überfall mit Spieler weit weg, Speicher über viele Wellen. **Folge:** Im Plan `Bohrung` ist das Gelände jetzt geladen und zeigt ein Pfeilerfeld, in dem Gegner hängen bleiben (Befund C im Bericht, offen; Zettel `2026-11-27_klippen-meldungen.md`).

**Changelog EN:** Waves no longer break when no player is near the Defense Core: the Core now keeps its surroundings loaded while a defense is running. Enemies used to fall through unloaded terrain.

**Changelog DE:** Wellen laufen jetzt auch sauber, wenn kein Spieler in der Nähe des Abwehrkerns steht: Der Kern hält seine Umgebung geladen, solange eine Verteidigung läuft. Vorher fielen Gegner durch nicht geladenes Gelände.
