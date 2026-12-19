---
titel: Erste Welle einer neuen Front nur halb so viele Gegner
typ: balance
modi: einsatz, karten
sichtbar: ja
doku: ja
simulation: ja
tests: Strat-Gewehr-Tesla, Front-Tesla-LP110
experiment:
---

**Was:** Greift eine Front zum ersten Mal an (Normal W11 und W21, Hart W8 und W15, Albtraum W6 und W11), kommt von dort nur die Hälfte ihres Reihum-Anteils. Der Rest der Welle entfällt, die alten Fronten bekommen nicht mehr. Bosse und neu eingeführte Gegnerarten kommen wie bisher von der ältesten Front.

- Neuer Balance-Schlüssel `Wellen.NeueFrontAnteil` 0,5 (`TDBalance.cpp`), 1 = wie bisher.
- `TDWaveSubsystem.cpp`:
  - `SpawneKernWelle` lässt gleichmäßig jeden zweiten Gegner der neuen Front weg und schreibt die Logzeile `Welle N: erste Welle der neuen Front k, x von y ihrer Gegner entfallen`.
  - Die Wellenvorschau im Kern-Menü (`GetVorschau`) kürzt mit derselben Regel (`NeueFrontKuerzen`), damit Gegnerzahl, Elite und Gruppen stimmen.
  - Die Ansage der neuen Front („ACHTUNG: Ab Welle …“) sagt dazu: „Beim ersten Angriff kommen von dort nur 50 % der Gegner.“ (DE/EN).
- Simulator: `strategien.front_last` rechnet Druck und Schadensanteil je Front. `messungen.BALANCE_STAENDE` hat einen neuen Stand: Läufe vorher mit Anteil 1.
- `Tests/erzeuge_spielregeln.py`: Zeile in den Wellenwerten.

**Warum:** Marius 16.12. nach der Front-Messung: In der ersten Welle einer neuen Front kamen 24–28 von 30 Gegnern an den Kern, weil alle Türme zur alten Front standen. Erst nach bestandenem Abgleich (17.12.) entschieden, Variante „Halb so viele“ (17.12.).

**Modell (bestätigt, `abgleich.py` bestanden):** Erfolg bis W50 Normal/Hart/Albtraum

| Variante | Normal | Hart | Albtraum | Gewehr-Tesla fällt |
|---|---|---|---|---|
| heute (Anteil 1) | 55 % | 35 % | 31 % | W16 |
| **halb so viele (gewählt)** | 55 % | 41 % | 36 % | W20,5 |
| ein Viertel | 56 % | 41 % | 37 % | W22 |
| Rest an alte Fronten | 55 % | 32 % | 24 % | W16 |
| Leben 60 % / 40 % | 55 / 56 % | 34 / 40 % | 34 / 34 % | W16 / W17,5 |

Hart und Albtraum liegen damit weiter über dem Ziel 35 / 20 % vom 23.11.; das gehört zur Einsatz-Balance, nicht zu diesem Zettel.

**Simulation nachgezogen (17.12., `sim_alle_modi.py --aus Ausgabe/sim_1217b`, Abgleich weiter bestanden):** Einsatz W50/W30 Normal 55/91 %, Hart 41/75 %, Albtraum 36/65 %; Endlos unverändert (eine Front), Normal Median W28,5. Neue Bandverletzung: **Albtraum 36 % über dem Band 5–35 %** (vorher 31 %). Die übrigen Verletzungen bestanden schon vorher (Linien-Dominanz Normal, Gewehr+Flamme tot, Bohrung Schwer Bolzen L2 39). Entscheidung zu Albtraum offen (Marius).

**Nachweis:** Build grün (17.12., DLL 13:17:57). Im Spiel gemessen 17.12. 14:33, Paket `Front-Messung` (Bericht `Testberichte/2026-12-17_1458_Front-Messung.md`):

- Log in beiden Läufen: `Welle 11: erste Welle der neuen Front 2, 15 von 30 ihrer Gegner entfallen (Wellen.NeueFrontAnteil 0.50)`. Danach `Fronten Welle 11: Front 1 … 31 Gegner | Front 2 … 15 Gegner`. Ansage mit Zusatz „Beim ersten Angriff kommen von dort nur 50 % der Gegner.“
- W11 hat 46 statt 61 Gegner, W21 (dritte Front, nur im Lauf mit Leben 1,1 erreicht) 80 statt 95.
- Strat-Gewehr-Tesla (Leben 1,25): Verlust in W11 7 statt 24 Punkte, Kern vor W16 24 statt 2 %, fällt aber weiter in **W16** (Welle 16 kostet 30 Punkte).
- Front-Tesla-LP110 (Leben 1,1): W30 mit **52 %** statt 14 %. Verlust W11 9 statt 19 Punkte; der Rest des Unterschieds (W16, W27) ist Streuung.
- Keine Sicherheitsnetze, keine Mod-Warnungen, Bildrate im Mittel 107 Bilder/s.

**Abgleich danach (17.12., `E:\Modding\Logs\abgleich_1217d.txt`): nicht bestanden.**
- Der neue Lauf Strat-Gewehr-Tesla fällt im Spiel in W16, im Modell liegt der Median bei W20,5. Der Kern weicht nur 5 Punkte ab (W15 Spiel 24 / Modell 20 %, W16 0 / 1 %).
- Ursache: Das Modell steht selbst auf der Kippe. Von 40 Modellläufen fallen 18 in W16, die übrigen erst in W19–W27; mit Anteil 1 fielen 32 von 40 in W16.
- Der Median einer solchen zweigeteilten Verteilung liegt zwischen den Gipfeln, deshalb ist die Fallwelle um 4,5 daneben. Die Kippregel vom 14.12. gilt nur für Spielläufe.
- Wie der Abgleich damit umgeht, entscheidet Marius. Bis dahin gilt die Simulation oben als nicht bestätigt.

**Changelog EN:** Balance: When a new front opens, its first attack brings only half as many enemies. The announcement and the wave preview say so.

**Changelog DE:** Balance: Öffnet sich eine neue Front, kommt beim ersten Angriff nur die Hälfte der Gegner von dort. Ansage und Wellenvorschau zeigen es.
