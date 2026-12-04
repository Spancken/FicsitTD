---
titel: Kein Spawn und kein Frontstart mehr am flachen Fuß eines Felspfeilers
typ: behoben
modi: alle
sichtbar: nein
doku: ja
simulation: nicht-noetig
tests: Endlos-Lang, Flieger, BautenP2, Fronten-Fels-S8, Fels-S8-Erkundung, Bohrung, Pionier-P2, Front-Gras-S8
experiment:
---

**Was:** Die Prüfung „Klippe in der Nähe“ (`KlippeNahBei`) hat einen zweiten Kranz aus 8 Strahlen in `Gegner.KlippeFussHoehe` (0,5 m über dem Boden, 0 = aus wie bis 0.14). Dort zählt nur eine Klippenfläche, die steiler ist als `Gegner.KlippenProbe.Neigung` (45 Grad). So sperrt ansteigender, begehbarer Felsboden keinen Punkt. Die Prüfung gilt an drei Stellen:
- für den Spawnpunkt (`Wellen.SpawnFreiRadius`, 3 m),
- für den Startpunkt bei der Frontwahl (`Gegner.FrontFreiRadius`, 12 m; nicht bei festen Fronten je Kernplatz),
- für den Wegpunkt, auf den ein Frontstart verlegt wird.

**Warum:** Fahrplan 0.15, Schritt V1, Testfenster 1 (03.12., Bericht `2026-12-03_1609_Fenster-015-1.md`). Mit Spawnabstand erschien kein Gegner mehr im Gedränge; die Gegenprobe ohne Spawnabstand zeigte es 6-mal. Trotzdem gab es auf Fels-S8 weiter Festgefahrene:
- `Endlos-Lang`, Front 1 Nordwesten (Startpunkt -262478, -140878): 5-mal versetzt, alle 6 bis 11 m vom Startpunkt.
- Die Diagnose des Spitters und des Klippen-Hogs: „1 m voraus blockiert durch FGCliffActor/CliffPillar_02, 0,41 bzw. 0,59 m über Fuß, Neigung 51 bis 73 Grad“, Weg frei.
- Bei den beiden Stingern: „Boden begehbar NEIN“, Boden 2 m voraus 1,1 m höher, also auf dem Fuß des Pfeilers.

Der Pfeiler läuft unten flach aus. Die Strahlen in 1,5 m Höhe gingen über diesen Fuß hinweg, deshalb galten der Startpunkt und die Spawnpunkte daneben als frei. Die Klippensperre lehnt den Pfeiler ab, weil er den Startpunkt der Front einschließt („nicht gesperrt“). Damit ist die vermutete Felssäule aus dem Fahrplan doch eine zweite Ursache, neben dem Spawn im Gedränge (`2026-12-03_spawnabstand.md`).

**Grenzen:**
- Fels-S8 hat feste Fronten. Der Startpunkt Nordwesten bleibt deshalb, wo er ist. Die Änderung hält nur die Spawnpunkte vom Pfeilerfuß fern. Ob das reicht oder ob der Startpunkt verlegt werden muss, zeigt `Endlos-Lang`.
- Bei Plätzen ohne feste Fronten kann sich die Frontwahl ändern, denn mehr Startpunkte gelten jetzt als „Klippe am Start“. Das prüft die Regression `Release`.
- Der Elite-Stinger im Release-Lauf `Flieger` (W45, 1-mal) hing erst im Bewuchs (19 Pflanzen geräumt) und dann 260 m vom Kern entfernt. Er stand nicht an einem Frontstart und wird hiervon nicht erfasst.

**Stand:**
- Gebaut 03.12. abends (T0). Gegenprobe: `Gegner.KlippeFussHoehe` 0.
- Testfenster 2 (`2026-12-03_2102_Fenster-015-2.md`):
  - `Endlos-Lang`: 1 Festgefahrener statt 5.
  - Release grün, Frontwahl unverändert.
- Rest: 3 Gegner in 4 langen Läufen. Sie spawnen nicht mehr am Fuß, laufen aber im Spawnfeld daran entlang.
- Nächster Schritt: Netz am Pfeilerfuß sperren, siehe Fahrplan 0.15 (Entscheidung Marius 03.12. abends).

**Changelog EN:** Enemies no longer spawn right next to the flared base of a rock pillar, where large ones got stuck (Rocky Desert north-west).

**Changelog DE:** Gegner erscheinen nicht mehr direkt am flachen Fuß eines Felspfeilers, an dem große Gegner hängen blieben (Felsenwüste Nordwest).
