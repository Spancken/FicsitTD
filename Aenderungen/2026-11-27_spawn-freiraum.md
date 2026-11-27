---
titel: Gegner erscheinen nicht direkt an einer Klippenwand
typ: behoben
modi: alle
sichtbar: nein
doku: ja
simulation: nicht-noetig
tests: Bohrung, Pionier-P2, Front-Gras-S8, Flieger
experiment:
---

**Was:** Ein Spawnpunkt braucht Freiraum. Liegt im Umkreis von `Wellen.SpawnFreiRadius` (3 m, 0 = aus) eine Klippenwand, wird der Punkt verworfen und ein neuer gesucht (derselbe Freiraum-Test wie am Startpunkt einer Front, `KlippeNahBei`). Nach zehn Versuchen erscheint der Gegner wie bisher am Startpunkt der Front. Die Zeile „Spawnprobe: …“ nennt die Zahl der verworfenen Punkte.

**Warum:** Release-Lauf vom 27.11.2026, 16:32, Plan `Bohrung`, zweiter Lauf, Front Südwesten (0 Hängestellen am Weg, Startpunkt frei): Ein Hog erschien 35 m neben dem Startpunkt der Front, 0,2 m vor `CliffPillar_01`, und kam nie vom Fleck (Rest 325 von 326 m, Tempo 0). Das Spawnfeld ist quer zur Angriffsrichtung 40 m breit (`Wellen.SpawnBreite`), dazu 10 bis 15 m Streuung. Frontwahl und Klippenprobe prüfen nur den Startpunkt (12 m) und den Weg (6 m beidseits). In den zwei Läufen davor trat das nicht auf.

**Grenzen:** Geprüft wird in 1,5 m Höhe in acht Richtungen und nur gegen `FGCliffActor`. Ein Gegner, der mit Abstand erscheint und auf dem Weg vom Spawnpunkt zum Frontweg an einem Pfeiler hängt, wird davon nicht erfasst.

**Stand:** gebaut und im Selbsttest gelaufen (27.11.2026, Bericht `Satisfactory\Testberichte\2026-11-27_Testfenster-6.md`): Paket `Fenster-6b` (zweimal `Bohrung`, `Bohrung-Zwei-Plaetze`, `Pionier-P2`, `Front-Gras-S8`, `Flieger`, `Grundtest`) 7 von 7, kein Gegner festgefahren. Im ganzen Paket wurde genau ein Spawnpunkt an einer Klippe verworfen. Abschlusslauf `Release` danach: 30 von 31, über alle Pläne 0-mal festgefahren, 0 Abstürze, 0 Nachzügler; elf Spawnproben mit verworfenen Punkten. **Die Wirkung ist damit nicht bewiesen:** Der Fall, den die Änderung verhindern soll, trat vorher in einem von drei Läufen auf.

**Changelog EN:** –

**Changelog DE:** –
