---
titel: Karten-Probe misst den obersten festen Boden, feste Probenstelle, Hügel-Probe
typ: intern
modi: karten
sichtbar: nein
doku: nein
simulation: nicht-noetig
tests: Karten-Probe, Karten-Probe-Huegel, Karten-Probe-Gegen
experiment:
---

**Was:**
- **Bodenmessung der Probe:** Es zählt der oberste feste Treffer, nicht mehr zuerst die Landschaft. Bewuchs zählt weiter nicht, die Neigung zählt auch nicht mehr, denn eine Felsflanke steht genauso im Weg.
- **Plan `Karten-Probe`:** baut die Karte an fester Stelle (`bei -74000 217477`, wie in Testfenster 1 und 2) statt 20 m vor dem Spieler.
- **Neuer Plan `Karten-Probe-Huegel`:** baut dieselbe Probe an der Stelle aus Testfenster 3 (`bei -65026 241082`). Weg, Netz und Gegner müssen dort genauso bestehen; die Stapeltiefe ist nur ein Messwert.

**Warum:** In Testfenster 3 (04.12.) lag die Probe an einer anderen Stelle. Der Spieler stand nach dem Laden woanders, deshalb lag auch die Karte 20 m vor ihm woanders. Auf dem Foto steckt die Karte halb in einem grasbewachsenen Felshügel. Die Bodenmessung nahm die Landschaft unter dem Felsmodell und übersah den Hügel. Folgen:
- Eingang S verschüttet, Netz nach 242 s nicht bereit, Weg endet 61 m vor dem Kern.
- 3 Gegner auf Blöcken, keiner am Kern.
- Ein Hindernis in der Flugachse.

Die Gegenprobe an anderer Stelle hatte nach 6 s Netz. Mit dem 5-m-Graben hat das nichts zu tun: An der alten Stelle war der Weg in Fenster 2 mit 4 m voll.

**Stand:** Gebaut am 04.12. (T0). Testfenster 4 (04.12.):
- `Karten-Probe-Huegel`: grün. Die Karte liegt jetzt auf dem Hügel (Weg-Oberkante −1214 statt −2245), Netz nach 12 s bereit, alle Wege voll, 0 Gegner auf Blöcken, Flugachse frei.
- `Karten-Probe` an der festen Stelle: alles grün bis auf **21 Taschen**. In Fenster 1 und 2 waren es dort 0.
  - Die neue Messung findet an dieser Stelle einen Punkt 4,4 m über der Landschaft (Weg-Oberkante 1217 statt 774, Geländeunterschied 38,2 statt 33,7 m).
  - Die ganze Karte steigt mit. Die tiefsten Zellen reichen mit 10 Lagen nicht mehr bis zum Boden.
  - Auf dem Foto ist an der Stelle nur Grasland zu sehen. Welches Objekt den Punkt liefert, steht noch nicht im Log.
- **Diagnose nachgerüstet:** Die Probe loggt jetzt den höchsten Bodenpunkt mit Zelle und Objekt (`Boden: hoechster Punkt … von <Actor>/<Komponente>`). Danach wird entschieden, ob dieses Objekt nicht als Boden zählen soll oder ob `Karte.MaxLagen` steigen muss.

**Testfenster 5 (04.12., nach den Karten-Plänen abgebrochen) und Fix:**
- Die Diagnose zeigt die Ursache der 21 Taschen: `FGCliffActor` in Blockzelle (0,4) am Kartenrand, 4,4 m über der Landschaft.
- **Behoben:** Die Weg-Oberkante richtet sich jetzt nur nach den Wegzellen. Blockzellen brauchen den Boden nur unterhalb der Blockoberkante: Weg-Oberkante = max(höchster Wegboden + 0,5 m, höchster Blockboden + 0,5 m − Grabentiefe). Ein Fels unter einem Block steckt jetzt im Block, statt die ganze Karte anzuheben. Die Logzeile nennt, ob Weg oder Block die Höhe bestimmt.
- Gebaut am 04.12. (T0), im Spiel noch nicht nachgewiesen.

