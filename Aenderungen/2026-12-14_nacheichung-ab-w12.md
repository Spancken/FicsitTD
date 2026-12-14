---
titel: Simulator - Nacheichung ab W12 (Durchbruch-Kurve mit allen Läufen, Mehrziel je Turmart)
typ: intern
modi: alle
sichtbar: nein
doku: nein
simulation: abgleich
tests: keine
experiment:
---

**Was:** Die Durchbruch-Kurve und die Faktoren `Mehrziel_<Typ>` sind an allen 458 Wellen der festen Pläne ab 03.12. neu geeicht (`eiche_durchbruch.py`).

1. **Alle Pläne:** Gewehr+Flamme und Gewehr+Nobelisk sind jetzt in der Eichung. Sie waren bisher gar nicht drin. Läufe vor der Einsatz-Balance (13.12. 16:00) spielt das Modell mit der damaligen Balance nach (`ALT_BALANCE`: Gegner-LP 1,25, Kern 15 000). Ihr Verlust wird auf den Kern der jeweiligen Zeit umgerechnet.
2. **Faktor je Turmart:** `--je-turmart` eicht die Mehrziel-Faktoren mit. Q' = Q / (1 + Σ Anteil_Typ × (r_Typ − 1)). Den Anteil jeder Turmart an K liefert das Modell (`strategien.Lauf.k_anteil`, neu). Danach läuft ein zweiter Durchgang mit frischem Q.
3. **Grenzen:** Alle Werte haben jetzt Grenzen, dazu kommt eine Höchstzahl an Runden. Ohne sie wanderten GrundQ und GrundP gemeinsam ins Unendliche, und die Suche endete nicht.

Neue Werte:

| Wert | vorher | neu |
|---|---|---|
| `DurchbruchGrundQ` | 79,476 | 58,441 |
| `DurchbruchGrundP` | 1,789 | 1,830 |
| `DurchbruchSprung` | 9,137 | 7,466 |
| `DurchbruchA` | 0,080 | 0,099 |
| `DurchbruchB` | 0,784 | 0,785 |
| `DurchbruchBreite` | 0,005 | 0,005 |
| `Mehrziel_Nobelisk-Werfer` | 0,86 | 1,254 |
| `Mehrziel_Flammenwerfer` | 1,02 | 0,966 |
| `Mehrziel_Teslaspule` | 1,04 | 0,902 |
| `Mehrziel_Bolzenturm` | 1,08 | 0,867 |

Der Fehler (Quadratsumme über die Wellen) sinkt von 18 251 auf 12 497. Mittlerer Kernverlust je Welle ab W13, Spiel gegen Modell:

| Plan | Spiel | vorher | neu |
|---|---|---|---|
| Gewehr+Nobelisk | 9,3 | 22,2 | 9,1 |
| Gewehr+Flamme | 11,4 | 19,9 | 12,2 |
| Gewehr+Tesla | 5,2 | 7,0 | 6,0 |
| MonoBolzen | 10,6 | 9,8 | 10,7 |
| MonoTesla | 7,2 | 6,9 | 6,3 |

Die Annahmen von vorher liegen in `Tools/Simulator/Archiv/strategie_annahmen_vor_nacheichung_w12_2026-12-14.json`.

Geprüft und verworfen:
- **Breite ≥ 0,1 / 0,2** (weicher Übergang an der Schwelle): Fehler 13 262 / 13 275.
- **Bolzen fest auf den alten Wert:** Fehler 16 555.
- **Grund-Term ÷ Türme^c:** die Suche wählt c = 0, bringt also nichts.

**Warum:** Spur S (Fahrplan 0.15). Die Nachmessung vom 13.12. abends (`Testberichte/2026-12-13_1753_Einsatz-Nachmessung.md`) ergab im Abgleich nur 1/4. Ab etwa W12 rechnete das Modell bei gleichem Q bis doppelt so viel Verlust wie das Spiel, und die Abweichung hing an der Turmart. Die Nobelisk-Flächenwirkung war unterschätzt. Die Eichung kannte bisher nur Wellen bis etwa W12 (P12-K1 und Gewehr-Tesla fallen früh).

**Stand:** Nachweis ohne Spiel. `abgleich.py` 14.12.: **3 von 4**, also nicht bestanden.

| Plan | Fallwelle Spiel / Modell | Kern-Abweichung | ok |
|---|---|---|---|
| Strat-Gewehr-Flamme | 31 / 31 | 6 | ja |
| Strat-Gewehr-Nobelisk | 31 / 14 | 40 | nein |
| Strat-Gewehr-Tesla | 31 / 31 | 5 | ja |
| P12-K1-Bolzen | 9 / 10 | 7 | ja |

Zu Gewehr-Nobelisk:
- Das Spiel stand in W16 auf **1 %** Kern (Verlust 58,6 % in dieser Welle), danach hat sich der Kern erholt. Im Modell fällt der Plan in allen 40 Zufallsläufen in W14/15.
- Über W1–16 rechnet das Modell 271 Punkte Verlust, das Spiel hatte 237, also etwa 2 Punkte zu viel je Welle. Das liegt vor allem an W2–3 (2 Bolzen) und W12–16 (6 Türme, Kern-Schild noch nicht erforscht).
- Ein einzelner Lauf auf der Kippe reicht nicht als Urteil. Nötig sind weitere Läufe von `Strat-Gewehr-Nobelisk`. Fällt das Spiel dort um W14–16, passt das Modell.

Bis dahin gilt die Balance-Regel weiter: Balance-Änderungen erst nach bestandenem Abgleich.
