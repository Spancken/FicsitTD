---
titel: Einsatz-Balance nach dem geeichten Modell (Kern 20 000 LP, Normal-Gegner-LP 1,1, ab W31 + 1,0)
typ: balance
modi: einsatz, endlos, karten
sichtbar: ja
doku: ja
simulation: ja
tests: Strat-Gewehr-Flamme, Strat-Gewehr-Nobelisk, Strat-Gewehr-Tesla, P12-K1-Bolzen
experiment:
---

**Was:** Fünf Werte in `TDBalance.cpp`:

| Schlüssel | vorher | jetzt |
|---|---|---|
| `Stufen.Normal.GegnerLP` | 1,25 | 1,1 |
| `Stufen.Normal.KernLP` | 15 000 | 20 000 |
| `Stufen.Hart.KernLP` | 15 000 | 20 000 |
| `Stufen.Albtraum.KernLP` | 15 000 | 20 000 |
| `Wellen.LPJeWelleAb31` | 1,5 | 1,0 |

Hart (Gegner-LP 1,25) und Albtraum (1,35) behalten ihre Gegner-LP. Endlos liest dieselben Stufenwerte (`Stufen.<Stufe>.GegnerLP` × `Endlos.<Stufe>.LPFaktor`, Kern-LP), aber eigene Wachstumsschlüssel. Der Karten-Modus nutzt die Stufen ebenfalls; seine Balance (Budgetfaktor und N je Karte) steht ohnehin als K10-Balance aus.

**Warum:** Die Werte vom 23.11. („Einsatz schwerer“: Normal-Gegner-LP 1,0 → 1,25, Kern 20 000 → 15 000, ab W31 0,1 → 1,5) waren am alten Modell eingestellt. Das Modell rechnete den Kern zu stark: Kern-Panzer senkte den Kern im Modell nicht, der Kern-Schild zählte 3 % statt 10 %, feste Pläne forschten zu früh (Zettel `2026-12-13_spur-s-eichung.md`). Mit dem geeichten Modell (`abgleich.py` 4/4 auf den Eichplänen) schaffte Einsatz Normal im Prüfstand nur 6 % der Läufe bis W50 (Band 30–65 %), Hart und Albtraum 0 %. Die Nachmessung 13.12. (`Einsatz-Nachmessung`) hat das im Spiel bestätigt: Gewehr-Flamme und Gewehr-Nobelisk, beide nicht in der Eichung, fielen in W7, wie das neue Modell sagte (altes Modell: überlebt bzw. W27). Marius 13.12.: „Einsatz balancieren“.

Gesucht mit Varianten nur im Speicher (Gegner-LP, Kern-LP, Budget, LP ab W31 je Stufe), Ziel aus der Entscheidung vom 23.11.: Normal etwa 50 %, Hart 35 %, Albtraum 20 %. Kern 20 000 nimmt die frühe Wand weg (ohne sie scheitern viele Läufe in W11–20). LP ab W31 1,0 statt 1,5 lässt in Phase 4–5 mehr Linien tragen.

**Simulation** (`sim_alle_modi.py`, 13.12.2026):

| Bereich | vorher | jetzt | Band |
|---|---|---|---|
| Einsatz Erkundung | 97 % | 98 % | 60–100 % |
| Einsatz Normal | 6 % | 56 % | 30–65 % |
| Einsatz Hart | 0 % | 34 % | 15–55 % |
| Einsatz Albtraum | 0 % | 14 % | 5–35 % |
| Endlos Normal (Median) | W14 | W17 | W20–60 |
| Endlos Hart | W18 | W22 | W12–45 |
| Endlos Albtraum | W13 | W15 | W8–35 |
| Bohrung Schwer, Bolzen L2 | 42 | 37 | 10–35 |

Kern-Tiefpunkt der Siege in Normal 48 % (vorher 29 %). Weiter verletzt (nicht Teil dieses Schritts, bestanden schon vorher bzw. waren vorher verdeckt):
- **Linien:** In Normal tragen Mono Gewehr, Mono Tesla, Gewehr+Tesla und Gewehr+Nobelisk über 90 % („dominiert“), Gewehr+Flamme nur 12 % („tote Kombination“). Mono Bolzen, Mono Flamme und Mono Nobelisk scheitern (Mono darf). Das ist eine Frage der Turmwerte, nicht der Stufen.
- **Endlos Normal** W17 statt ab W20, und Endlos Hart (W22) läuft weiter als Normal.
- **Bohrung Schwer** braucht 37 Bolzentürme L2 (Band bis 35).

Das Modell gilt mit 5 von 6 Plänen im `abgleich.py` (Gewehr-Nobelisk Kern 18 statt ≤ 15 Punkte, Modell bei 1–2 Türmen zu vorsichtig); `sim_alle_modi.py` endet deshalb mit Exit 3.

**Vorhersage für die Nachmessung** (vor dem Spiellauf, `abgleich.modell_kurve`, Normal): Gewehr-Flamme fällt W25, Gewehr-Nobelisk W9, Gewehr-Tesla W28, P12-K1-Bolzen W10 (Planende).

**Stand:** gebaut. Nachmessung 13.12. abends (`Testberichte/2026-12-13_1753_Einsatz-Nachmessung.md`, 68 min): Gewehr-Flamme, Gewehr-Nobelisk und Gewehr-Tesla überleben W30 (Planende; Kern 71/100/34 %), P12-K1-Bolzen fällt W9. Vorhersage war W25/W9/W28/W10. `abgleich.py` 1/4: Tesla (Kern ±12) und Bolzen passen, Flamme und Nobelisk nicht. Ursache: ab etwa W12 rechnet das Modell bei gleicher Last/Kraft (Q) deutlich mehr Kernverlust als das Spiel (Spiel Q 0,7–1,6 → 0–16 %, Modell Q 0,6–1,0 → 20–35 %); es fehlt der Term je Turmart (Flächenwirkung Flamme/Nobelisk), Eichung bisher nur bis W12. Damit sind 56/34/14 % nicht bestätigt; im Spiel ist Einsatz eher leichter. Sicherheitsnetz: Festgefahren versetzt 1 in Gewehr-Flamme und Gewehr-Nobelisk (wie MonoTesla offen). Nächster Schritt: Modell mit diesen Läufen nacheichen, dann Bänder neu prüfen.

**Changelog EN:** Balance: Operations were much harder than intended. The Core now has 20,000 HP on Normal, Hard and Nightmare (was 15,000), and enemy health grows more slowly after wave 31.

**Changelog DE:** Balance: Einsätze waren deutlich schwerer als gedacht. Der Kern hat in Normal, Hart und Albtraum jetzt 20 000 LP (vorher 15 000), und ab Welle 31 wachsen die Gegnerleben langsamer.

(14.12.: Gegner-LP Normal 1,1 wieder auf 1,25 zurück, Zettel `2026-12-14_einsatz-lp-nachziehen.md`; 0.15 war noch nicht veröffentlicht, deshalb hier aus dem Changelog genommen.)
