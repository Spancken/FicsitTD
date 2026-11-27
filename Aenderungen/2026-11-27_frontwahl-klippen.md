---
titel: Frontwahl nimmt keine Front mit Klippe am Startpunkt
typ: behoben
modi: abwehr
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Bohrung
experiment:
---

**Was:**
- Die Frontwahl (`SucheFronten`) prüft jeden Kandidaten mit vollem Weg selbst mit der Klippenprobe, ohne zu sperren (`ZaehleKlippenAmWeg`): Wie viele Hängestellen liegen am Weg, und läge der Startpunkt im Schutzbereich einer Sperrfläche? Dazu der Freiraum-Test, den bisher nur das Verlegen nutzte (`KlippeNahBei`: keine Klippe im Umkreis von 12 m, `Gegner.FrontFreiRadius`).
- Drei Klassen je Richtung: Startpunkt frei; Startpunkt frei, aber mehr Hängestellen als Sperrflächen erlaubt sind (`Gegner.KlippenSperrenMax`); Klippe am Startpunkt. Je Richtung gewinnt der Abstand (nah, mittel, fern) mit der besten Klasse, bei gleicher Klasse wie bisher der kleinste Umweg. Front 1 ist die Richtung mit dem längsten Weg aus der besten vorhandenen Klasse, die übrigen folgen wie bisher nach Winkelabstand, erst aus der besseren Klasse.
- Fronten mit Klippe am Startpunkt füllen nur noch auf. In der Bohrung entfallen sie ganz, sobald es eine andere Front gibt (wie die Ersatzpunkte seit dem 17.11.: weniger Fronten, mehr Gegner je Weg).
- Die Zahl „N von 16 Richtungen begehbar“ zählt weiter alle Richtungen mit vollem Weg.
- Feste Fronten je Kernplatz (Einsatz, Endlos) bleiben unberührt.
- Ergebnis je Weg wird gemerkt, bis ein Sperrkasten dazukommt (dieselben Wege werden bei jeder Frontsuche wieder vorgeschlagen). Auf nicht fertig geladener Umgebung wird nichts gemerkt.
- Neue Logzeilen: „Frontwahl Klippen (…)“ mit den Werten je Richtung und Abstand, „Frontwahl: N Richtungen mit freiem Startpunkt … geprobt in X ms“, und je Front „… Hängestellen am Weg, Startpunkt frei“.
- Umbau ohne geändertes Verhalten: Die Abfahrt der Probenkapsel steht jetzt in `KlippenTreffer`, `ProbeWegKlippen` und das Zählen nutzen sie gemeinsam.
- Schalter `Gegner.Frontwahl.Klippen` (1; 0 = Frontwahl wie bis 0.13).
- Plan `Bohrung`: zwei neue Prüfungen („Frontwahl: “ mindestens zweimal, „schließt den Startpunkt von Front“ keinmal).

**Warum:** Befund C aus Testfenster 5 (27.11.2026), Plan `Bohrung` rot. Auswertung aller vier Läufe vor dem Bauen: Jeder der 22 bis 50 festgefahrenen Hogs hing höchstens 10 m neben einer Hängestelle, die die Klippenprobe gemeldet hatte (alle an `FGCliffActor`), und an keiner dieser Stellen lag im Umkreis von 15 m eine Sperrfläche. Zwei Gründe: Der Startpunkt der Front Osten liegt direkt an `CliffPillar_02` (12 bis 30 Hängestellen im Umkreis von 15 m), `SperreKlippe` lehnt jeden Kasten ab, der den Startpunkt einschließt, und verlegen ließ sich der Start nicht (6 bis 34 Ablehnungen je Lauf). Und die 24 Sperrflächen waren vom ersten Lauf verbraucht. Marius am 27.11.: Frontwahl zuerst, Höchstzahl je Kern als zweiter Schritt.

**Berichtigung:** Im Testbericht und im Zettel `2026-11-27_klippen-meldungen.md` stand zunächst, die Klippenprobe sehe die Pfeiler nicht (`StaticMeshActor`). Das stimmte nur für meinen verworfenen Versuch 1, der den Startpunkt 122 m weit in ein anderes Pfeilerfeld verlegt hatte. Im unveränderten Stand hängen die Gegner an Klippen, die die Probe erkennt.

**Noch nicht:**
- Höchstzahl der Sperrflächen je Kern statt je Sitzung (Schritt 2). Im Abschlusslauf hingen 17 von 22 Hogs 90 m hinter dem Start an `CliffPillar_01`, weil nur noch 4 Sperrflächen frei waren.
- Felspfeiler als `StaticMeshActor` erkennt die Probe weiter nicht. Ob das fehlt, zeigt der nächste Lauf.
- 16-mal „blockiert durch Landscape“ direkt am Startpunkt: Die Diagnose trifft dort nur den ansteigenden Boden. Vermutung: Stau hinter den Hogs an der Klippe. Nicht belegt.

**Risiken, die erst das Spiel zeigt:**
- Kosten: bis zu 48 Wege je Frontsuche, je Weg rund 500 bis 900 Kapselabfragen. Gemessen wird erst im Spiel (Logzeile „geprobt in X ms“). Danach kommen die Werte aus dem Speicher.
- Freie Kerne außerhalb der Bohrung (Kern-Verteidigung auf dem Spielstand W06) können andere Fronten bekommen als bisher, sobald dort neu gesucht wird. Geladene Spielstände behalten ihre gespeicherten Fronten.
- In sehr felsigem Gelände kann jede Richtung eine Klippe am Startpunkt haben. Dann gilt die Wahl wie bisher.

**Stand:** gebaut und **im Selbsttest belegt, in einem Lauf** (27.11.2026, Bericht `Satisfactory\Testberichte\2026-11-27_Testpaket.md`): Plan `Bohrung` bestanden, 0-mal festgefahren, kein Sicherheitsnetz, keine Hilfe; erster Lauf Front 1 Westen (16 Hängestellen, Startpunkt frei), zweiter Lauf am selben Kern Südwesten (0 Hängestellen), Osten wird ausgelassen; „schließt den Startpunkt ein“ keinmal; 20 Sperrflächen. Kosten: 41 bis 45 Wege in 107 bis 124 ms bei frischer Suche, danach 0 bis 10 ms aus dem Speicher. **Nicht belegt:** Wiederholbarkeit über mehrere Läufe, Paket `Release` mit diesem Stand (freie Kerne außerhalb der Bohrung), von Hand.

**Changelog EN:** Fixed: at drill sites next to cliffs, enemies could spawn right at a cliff wall and get stuck. Fronts are now chosen so that their starting point is clear of cliffs.

**Changelog DE:** Behoben: An Bohrplätzen neben Klippen konnten Gegner direkt an einer Felswand erscheinen und hängen bleiben. Fronten werden jetzt so gewählt, dass ihr Startpunkt frei von Klippen ist.
