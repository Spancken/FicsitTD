---
titel: Gegner entstehen nicht mehr unter der Landschaft (Stürze ins Wasser auf Fels-S8)
typ: behoben
modi: einsatz, endlos, abwehr
sichtbar: ja
doku: nicht-noetig
simulation: nicht-noetig
tests: Spawn-Gelaende, Spawn-Gelaende-Lang, Spawn-Gelaende-Gegenprobe
experiment:
---

**Was:** Der Spawn verwirft Punkte unter der Landschaft (`Wellen.SpawnGelaende` 1, 0 = aus). Zahl und Stärke der Gegner ändern sich nicht, nur ihr Startplatz.

**Ursache:** Auf Albtraum startet Front 1 (Nordwesten) am Kernplatz Fels-S8 näher am Kern als auf Normal. In das 80 m breite Spawnfeld ragt dort eine Felsplatte (`FGCliffActor`), die 1 bis 5 m unter der Landschaft steckt. Sie trägt ein eigenes Stück Wegenetz mit Weg zur Front. Der Spawn prüfte nur Höhe (höchstens 4 m neben der Front), Weg, Wasser und Platz für den Körper. Hogs entstanden deshalb unter dem Boden, liefen unter der Erde los, fielen am Ende der Platte ins Leere und schwammen 75 m unter ihrer Kolonne, bis das Sicherheitsnetz sie versetzte.

**Belege im Spiel (25.12.2026, Fels-S8, Albtraum):**

| Lauf | Prüfung | Spawns unter dem Gelände | Stürze |
|---|---|---|---|
| Gegenprobe 1, W1–8 | aus | 3 | 2 (beide Hogs dort entstanden, 0,7 und 1,2 m tief) |
| Gegenprobe 2, W1–8 | aus | 0 | 0 |
| `Spawn-Gelaende` viermal, W1–8 | an | 0 | 0 |
| `Spawn-Gelaende-Lang`, W1–30 | an | 0 (31 Meldungen über verworfene Punkte, 6 Gegnerarten) | 0 |

- Höhenkarte der Stelle: 1459 von 14641 Messpunkten (60 × 60 m) haben ein verstecktes Netz, nächster Punkt 17 m neben dem Frontstart.
- Berichte: `2026-12-25_1137_Spawn-Gelaende`, `2026-12-25_1221_Spawn-Gelaende-Lang`. Vorher: `2026-12-25_1025_Kante-S8`, `2026-12-25_1054_Kante-S8`.
- Die zweite Gegenprobe traf die Platte zufällig nicht, ihr Prüfpunkt ist deshalb rot. Die Gegenprobe steht nicht im Paket.

**Widerlegte Vermutungen (wieder ausgebaut):** Sturz über eine Felskante am Weg (die Probe fand am Frontweg keinen Abgrund), Wegdrängen durch die Ausweichlogik der Engine (ohne sie mehr Stürze), Kantensperre (hielt nicht zuverlässig und ließ Gegner hängen).

**Neu im Log:** `Spawnplatz: … Punkte unter dem Gelaende verworfen`, `Spawn unter dem Gelaende: …` (Ziel 0), `Sturz: …` (Gegner fällt ohne Boden, Ziel 0). Messbefehl `/td kern hoehen X Y Z [halbe Breite m] [Raster m]`: Boden, Netz und Frontwege als CSV nach `Saved\FicsitTD`.

**Offen:**
- Im langen Lauf klemmte ein Stinger an einem Nobelisk-Werfer 43 m vor dem Kern und wurde versetzt (`Festgefahren versetzt 1`). Andere Ursache, nicht untersucht.
- Der Spitter aus Welle 28 vom Morgenlauf ist nicht einzeln nachgewiesen. Im langen Lauf wurden auch für Spitter Punkte unter dem Gelände verworfen.
- Andere Kernplätze sind nicht vermessen. Die Prüfung gilt dort genauso.

**Changelog EN:** Fixed enemies occasionally spawning below the terrain and falling into the water.

**Changelog DE:** Behoben: Gegner entstanden vereinzelt unter dem Gelände und fielen ins Wasser.
