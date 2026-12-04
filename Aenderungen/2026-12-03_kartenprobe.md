---
titel: Probe des Karten-Modus im Entwicklermodus (/td karte)
typ: intern
modi: karten
sichtbar: nein
doku: nein
simulation: nicht-noetig
tests: Karten-Probe, Karten-Probe-Gegen
experiment:
---

**Was:** Fahrplan 0.15, Schritt K3. Diese Probe misst nur, bevor der Karten-Modus gebaut wird. Es gibt keinen Modus, kein Startfenster und keine Wertung. Die Befehle sind nur im Entwicklermodus verfügbar und im Koop nur für den Host (`Source/FicsitTD/Private/TDKartenProbe.cpp`):

- `/td karte liste` zeigt die Karten aus `TDKarten.inl`.
- `/td karte vorschau <Id> [ohnenull] [bei X Y]` baut die Karte aus den Daten. Ohne Ortsangabe steht sie 20 m vor dem Spieler in +X-Richtung (`Karte.Abstand`), mit `bei X Y` an dieser Stelle in cm. Der Aufbau:
  - Bewuchs räumen.
  - Boden je Zelle messen. Der Weg liegt 50 cm über dem höchsten Bodenpunkt, Blöcke und Plätze eine Lage (4 m) höher. Darunter Fundamente bis zum Boden, höchstens `Karte.MaxLagen` = 10.
  - Bandbrücke der Probe als 1-m-Fundament auf Blockhöhe. Das ist strenger als ein Band, weil es eine begehbare Fläche ist.
  - Kern in die Mitte des Kernfelds, wenn die Welt noch keinen hat.
  - Null-Bereiche nach Konzept 7.1: je Zeile zusammenhängende Blöcke vom Boden bis über die Blockoberkante. Wegzellen bekommen einen Null-Bereich darunter und einen ab 3 m über dem Weg.
  - Danach misst die Probe alle 2 s, wann das Netz einen vollen Weg vom ersten Eingang zum Kern trägt (höchstens `Karte.NetzWarteMax` = 240 s).
- `/td karte pruefe` misst:
  - **Weg im Korridor:** je Netz (Standard und größere, wie `BerechneWeg`) und Eingang ein Weg, mit dem Filter der Gegner. „Voll“ heißt wie im Spiel (`PfadAmZiel`): kein Teilweg, oder er endet höchstens 12 m vor dem Kern; die Lücke steht im Log. Alle 50 cm wird geprüft, ob der Weg in einer Wegzelle und auf Weghöhe liegt.
  - **Kein Netz außerhalb:** je Netz und Zelle auf dem Block, unter dem Block, unter dem Weg und auf der Brücke.
  - **Kapselprobe:** die größte Kapsel (`Karte.KapselRadius`/`Karte.KapselHalbhoehe`, seit 03.12. abends 180 cm wie Elite-Stinger und Nuklear-Hog) in 1-m-Schritten entlang des Wegs im größten Netz. Gezählt wird jede Fläche außer Boden (auch eine Decke, etwa die Unterseite einer Brücke), nur Weltgeometrie, keine Gegner. Jede Stelle steht mit Zelle, Höhe über dem Weg und Bauteil im Log.
  - **Flugachse:** Zellmitten vom Eingang zum Kernfeld in Flughöhe. Gezählt werden Kugeltest (`Karte.FlugRadius`), Kurven und Kehren. Echte Flieger folgen erst in K8.
  - **Gegner der Probe:** wie viele stehen auf Blöcken, außerhalb der Karte oder am Kern.
- `/td karte gegner <Art> [n]` lässt n Gegner im Abstand von 2 s vom Eingang zum Kern laufen. Arten: hog, alphahog, klippenhog, nuklearhog, spucker, alphaspucker, roteralpha, stingerklein, stinger, elitestinger.

Jede Messung steht im Log als „Karte <Id>: …“. Der Selbsttest liest sie über die neue Prüfung `Karte` (Feld, `soll` oder `min`/`max`).

**Warum:** Konzept-Karten-Modus, Abschnitt 13 und Risiken in Abschnitt 14. Netzaufbau, Netz nur im Weg, Bandbrücke und die größte Kapsel in der engsten Kurve entscheiden über Wegbreite, Kernfeld und Flughöhe (O3), bevor Modus, Startfenster und Wertung gebaut werden.

**Gegenprobe:** `Karten-Probe-Gegen` baut dieselbe Karte ohne Null-Bereiche. Dort muss „Netz außerhalb“ anschlagen, sonst misst die Prüfung nichts.

**Grenzen:**
- Turmplätze sind noch Blöcke ohne Markierung. Markierung und Platzregel kommen in K6.
- Die Probe wird nicht gespeichert: Null-Bereiche und Messstand fehlen nach dem Laden. Eine Probe je Welt.
- Ob die Klasse `Build_Foundation_8x1_01` geladen wird, zeigt erst das Spiel (Prüfung `Bruecken`).

**Stand:** Testfenster 1 (03.12., Bericht `2026-12-03_1609_Fenster-015-1.md`): Aufbau belegt (140 Oberflächen, 22 Plätze, 1 Brücke, 33 Null-Bereiche, keine Taschen), kein Netz außerhalb, Gegenprobe schlägt an (469 Zellen), 13 Gegner gespawnt, 4 am Kern, keiner auf Blöcken. Drei Prüfungen rot, Ursachen:
- **`WegeTeil` 2, `NetzBereit` 0:** Messfehler der Probe. Sie verlangte ein Wegende höchstens 2 m vor dem Zielpunkt im Kern und suchte ohne Gegnerfilter; dieselben Gegner meldeten „Weg voll“ und erreichten den Kern. Seit 03.12. abends dieselbe Suche und Regel wie das Spiel.
- **`KapselHaenger` 3 (mit Gegnern 17 und 15):** Die Probe traf lebende Gegner und maß mit zu kleiner Kapsel. Echter Befund dahinter: Ein Elite-Stinger (Kapsel 1,8 m Halbhöhe) fuhr sich vor der Bandbrücke fest, „blockiert durch SM_Foundation_FicsitSet_8x1_01, 3,00 m über Fuß“. Unter dem 1-m-Fundament auf Blockhöhe sind nur 3 m frei, Elite-Stinger und Nuklear-Hog brauchen 3,6 m. Das Netz führt sie trotzdem hindurch. Entscheidung offen (O3, Marius).
- Neu gebaut 03.12. abends (T0), Nachweis im nächsten Testfenster.
