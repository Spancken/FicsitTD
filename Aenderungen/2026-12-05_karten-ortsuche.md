---
titel: Ortsuche für die Karten (/td karte ortsuche, ort, vorschau bei ort)
typ: intern
modi: karten
sichtbar: nein
doku: nein
simulation: nicht-noetig
tests: Karten-Ort-Gras, Karten-Ort-Fels, Karten-Ort-Wald, Karten-Ort-Duene, Karte-Am-Ort-Serpentine-Gras, Karte-Am-Ort-Gabelung-Gras, Karte-Am-Ort-Spirale-Gras, Karte-Am-Ort-Serpentine-Fels, Karte-Am-Ort-Gabelung-Fels, Karte-Am-Ort-Spirale-Fels, Karte-Am-Ort-Serpentine-Duene, Karte-Am-Ort-Gabelung-Duene, Karte-Am-Ort-Spirale-Duene
experiment:
---

**Was:** Fahrplan 0.15, Schritt K4. Der vorhandene Kernplatz-Scan (`UTDKernplatz::StarteScan`, 0.68) kann jetzt auch Orte für die Karten suchen. Die Befehle gibt es nur im Entwicklermodus:

- `/td karte ortsuche <grasfelder|felsenwueste|wald|duenen>` fliegt das Biom wie `/td platz scan` in 300-m-Stationen ab und misst das 16-m-Raster (Boden, Wasser, Fels). Neu ist, dass dabei auch die Rohstoffknoten und Nester im Umkreis jeder Station gesammelt werden. Geladen ist nämlich nur die Nähe des Spielers.
- Danach gilt jeder Messpunkt als Nordwest-Ecke jeder Karte (außer `Probe`). Die Bewertung steht in `Source/FicsitTD/Private/TDKartenOrt.cpp`:
  - **Kartenfläche:** ganz gemessen, ohne Wasser, Hub höchstens `Karte.OrtHubMax` (16 m). Die Stapel reichen wie in der Probe bis zum Boden: höchstens `Karte.MaxLagen` Lagen, Graben eingerechnet. Fels in der Karte zieht 6 Punkte je Messpunkt ab.
  - **Werkhof** (Seite und Tiefe aus den Kartendaten): ganz gemessen, höchstens 10 % Wasser, Hub höchstens `Karte.WerkhofHubMax` (12 m). Fundamente sind im Spiel nicht baubar, deshalb muss der Boden selbst halbwegs eben sein.
  - **Knoten:** Ein Eisenknoten im Werkhof (mit 20 m Spiel) ist Pflicht. Kupfer, Kalk und Kohle im Werkhof geben Punkte, bis 250 m um die Kartenmitte etwas weniger. Knoten unter der Karte gehen verloren und ziehen ab.
  - **Rand** `Karte.OrtRand` (60 m) um Karte und Werkhof: Wasser und Fels ziehen ab. Nester im Gebiet samt Rand und weiteren 40 m ziehen je 8 Punkte ab.
  - **Weltrand:** Das ganze Gebiet samt Rand muss mindestens 100 m innerhalb der Spielwelt liegen.
  - **Ladequelle:** Prüft einmal je Karte, ob 350 m um das Kernfeld Karte und Werkhof abdecken. Bei allen drei Karten trifft das zu.
- Je Karte gibt es die fünf besten Orte (mindestens 300 m auseinander) im Chat und Log (`Karten-Ortsuche <Biom> <Karte> O<n>: Mitte x / y …`) und in `Saved/FicsitTD/Karten-Ortsuche-<Biom>.csv`. Zusätzlich gibt es eine Zeile je Karte mit den Ablehnungsgründen. Am Ende kehrt der Spieler an den Ausgangsort zurück.
- `/td karte ort <Karte> <1-5>` bringt den Spieler schwebend 40 m über einen Treffer.
- `/td karte vorschau <Karte> bei ort <n>` baut die Probe dort. Es bleibt bei einer Probe je Welt.
- Gesucht wird nur in Drehung 0, also achsparallel wie gezeichnet (+X Osten, +Y Süden). Die Probe kann noch nicht drehen.

**Warum:** Konzept-Karten-Modus 5 B (Entscheidung Marius 03.12.: eigene Orte, gesucht mit dem vorhandenen Scan). Satisfactory hat nur eine Welt, also braucht jede Karte einen festen Ort mit ebener Fläche und echten Knoten für den Werkhof.

**Tests:**
- Paket `Karten-Orte` mit den Plänen `Karten-Ort-Gras`, `-Fels`, `-Wald` und `-Duene`.
- Jeder Plan startet ein neues Spiel im Biom, ruft die Ortsuche auf und wartet auf `Karten-Ortsuche <Biom> fertig`.
- Danach fotografiert er je Karte die zwei besten Orte von oben, nur das Gelände ohne Bau. Das ist die Vorauswahl für O4.
- Fehlt in einem Biom ein Ort für eine Karte, ist das ein Befund, kein Fehler.

**Offen:**
- Die Bewertungsgewichte sind ein erster Wurf, belegt nur durch die Läufe vom 05.12.

**Orte fest (O4, Marius 05.12.: „Vorschlag übernehmen“):** Je Biom eine Karte. Die Werte stehen in `ort` der Kartendaten:

| Karte | Biom | x | y | z |
|---|---|---|---|---|
| Serpentine | Grasfelder | -88800 | 195200 | 2372 |
| Gabelung | Felsenwüste | -257600 | -54400 | 149 |
| Spirale | Dünenwüste | 281600 | -134400 | 4967 |

- x/y ist die Mitte der Kartenfläche, wie `ortsuche` sie meldet und `vorschau … bei ort` sie nimmt.
- z ist die Weg-Oberkante aus dem grünen Probebau am 05.12.
- Die Drehung ist 0.
- Bei der Gabelung hat die Bodenmessung einen Pilz als Boden genommen, deshalb liegt z um etwa 2,6 m zu hoch. Der Probebau dort war trotzdem grün.
- Bisher nutzt noch kein Code `Ort`. Das kommt mit K5 (Modus 4).

**Wasser (05.12., Ursache):** Im ersten Lauf schlug die Wassererkennung nie an (Randwasser überall 0 %), ein Spirale-Ort lag halb im Meer. Wasser ist im Spiel ein Volumen (`AFGWaterVolume`), das der Sichtstrahl nicht trifft. Jetzt zählt ein Messpunkt als Wasser, wenn der Punkt 1 m über dem Boden in einem Wasservolumen liegt. Das gilt auch für `/td platz scan`.

**Stand:**
- **05.12., Paket `Karten-Orte`:** 4/4 grün (18 min). Wasser noch blind, Fotos zeigen nur Gelände.
- **05.12., Paket `Karten-Am-Ort`:** 9/9 grün (51 min). Mit dem Wasser-Fix gebaut und belegt: Wasserpunkte Gras 586, Fels 3698, Düne 2399 (vorher 0).
- **Ergebnis je Karte und Biom am besten Ort:**
  - alle Fundamente gebaut, Plätze wie in den Daten, 0 Taschen, Stapel höchstens 5 Lagen
  - Netz nach 2–4 s bereit, Weg im Korridor, kein Netz außerhalb, Flugachse frei
  - 8 von 8 Probegegnern am Kern
- **Bilder:** `Satisfactory/Bilder/Karten-Orte/Am-Ort-Oben.jpg` und `Am-Ort-Schraeg.jpg`.
- **Nebenbefunde:**
  - Die Knotenzahl schwankt zwischen Läufen leicht (Streaming), damit auch die Rangfolge. Für feste Orte ist das egal.
  - `BP_Shroom_01` (Pilz, Fels) zählt bei der Bodenmessung als Boden.
  - Ein Knoten (`NodeMeshActor`) unter einer Blockzelle hebt in der Düne die Blöcke um 7 m.
  - Die Kapsel streift Kehren an 16–69 Stellen, kein Gegner hängt (Entscheidung „so lassen“).
