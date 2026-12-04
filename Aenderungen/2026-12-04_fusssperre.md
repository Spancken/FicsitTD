---
titel: Netz am Klippenfuß im Spawnfeld der Front gesperrt
typ: behoben
modi: alle
sichtbar: nein
doku: ja
simulation: nicht-noetig
tests: Endlos-Lang, Strat-MonoBolzen, Strat-MonoTesla-Vor-W50, Fronten-Fels-S8, Fels-S8-Erkundung, Bohrung, Bohrung-Zwei-Plaetze, BautenP2
experiment:
---

**Was:** `UTDWaveSubsystem::SperreFussAmStart`. Läuft einmal je Startpunkt einer Front, in der Frontprüfung vor der Welle (direkt nach der Klippenprobe des Frontwegs):
- Das Spawnfeld wird im Raster abgegangen: quer zur Front `Wellen.SpawnBreite` + 15 m, längs ±`Gegner.FussSperre.Tiefe` (15 m), Schritt `Gegner.FussSperre.Raster` (4 m).
- An jedem Rasterpunkt mit ebenem Boden auf Höhe des Startpunkts gehen 8 waagerechte Strahlen in `Gegner.KlippeFussHoehe` (0,5 m) ab.
- An jeder Klippenfläche, die steiler ist als `Gegner.KlippenProbe.Neigung`, kommt ein Null-Kasten ins Netz:
  - halbe Breite `Gegner.FussSperre.Radius` (2 m), höchstens `Gegner.FussSperre.Max` (64) Kästen;
  - um den Startpunkt bleiben `Gegner.FussSperre.StartFrei` (3 m) frei;
  - der Kasten ist dynamisch, gehört der Klippe und wird nicht gespeichert.
- Eine Logzeile „Fusssperre Front N: … Stellen … gesperrt“ nennt die Zahl der Kästen und die Klippenmodelle.
- `Gegner.FussSperre.Radius` 0 schaltet die Sperre aus.

**Warum:** Testfenster 2 (`2026-12-03_2102_Fenster-015-2.md`). Nach dem Klippenfuß-Fix (`2026-12-03_klippenfuss.md`) spawnte auf Fels-S8 kein Gegner mehr am Pfeilerfuß. Trotzdem hingen in vier langen Läufen noch 3 Gegner 4–12 m vom Startpunkt der Front Nordwest am Fuß von `CliffPillar_02` („1 m voraus blockiert, 0,3–0,4 m über Fuß“):
- Endlos-Lang W26
- Strat-MonoBolzen W4
- Strat-MonoTesla W29

Sie laufen im 40 m breiten Spawnfeld am Fuß entlang. Die Klippenprobe fährt nur den Frontweg ab. Die Klippensperre lehnt den Pfeiler ab, weil der feste Startpunkt in dessen Kasten liegt.

Marius hat am 03.12. abends entschieden: Nur der Fuß wird gesperrt. Startpunkt, Weglänge und P12-Messbasis bleiben.

**Grenzen:**
- Die Kästen nehmen nur einen 2-m-Streifen am Fuß aus dem Netz. Große Gegner (Kapsel bis 1,8 m) können ihn noch streifen.
- Ob ein Frontweg durch eine enge Stelle am Fuß dadurch abreißt, prüft die Frontprüfung vor jeder Welle wie bisher. Dann würde die Front neu gewählt, was die Regression zeigen muss.
- Der Stinger (W25, „Boden begehbar NEIN“) und der Spucker (W27) in Strat-MonoTesla standen weiter nördlich. Ob sie dieselbe Ursache haben, ist offen.

**Stand:** Gebaut am 04.12. (T0). In den Testfenstern 3 und 4 aktiv: Front 1 bekommt 10 Kästen, die Logzeile prüft `Endlos-Lang`.

**Testfenster 4 (04.12., zwei Läufe `Endlos-Lang`):**
- Versetzt wurden 5 bzw. 1 Gegner. In Fenster 3 waren es 3, in Fenster 2 vor der Fußsperre 1.
- Fast alle versetzten Gegner sind Stinger mit vollem Tempo (850/850, `MOVE_NavWalking`), „vorn frei“, Boden eben. Sie stecken also nicht an einer Wand, sondern laufen und kommen nicht voran.
- Orte wiederholen sich:
  - (−263300 … −263660, −138000), etwa 30 m vom Startpunkt (CliffPillar_01, flach)
  - (−262045, −139866), etwa 11 m vom Startpunkt
  - (−261848, −141329), etwa 8 m vom Startpunkt
- Verdacht, nicht belegt: Ein Stinger im NavWalking kommt an der Kante eines Null-Kastens nicht weiter.
- **Diagnose nachgerüstet:** Die Logzeile nennt jetzt die Lage jedes Kastens (`| Stellen (x, y, z) …`). Damit lässt sich im nächsten Fenster der Abstand der versetzten Stinger zu den Kästen ausrechnen.
