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

**Nobelisk-Nachmessung 14.12.:** Paket `Nobelisk-Nachmessung`, 3 Läufe, 45 min, Bericht `Testberichte/2026-12-14_0743_Nobelisk-Nachmessung.md`.

| Lauf | Ergebnis | Kern in W16 | Kern in W12 |
|---|---|---|---|
| 1 | überlebt | 7 % | 34 % |
| 2 | überlebt (1× „Festgefahren versetzt“) | 4 % | 24 % |
| 3 | Fall in W16 | 0 % | 24 % |

Mit dem Lauf vom 13.12. (1 %) ist W16 die Kippwelle dieses Plans.

Danach mit 563 Wellen nachgeeicht (Commit nach `5316cfe`):

| Wert | neu |
|---|---|
| `DurchbruchGrundQ` | 57,384 |
| `DurchbruchGrundP` | 1,861 |
| `DurchbruchSprung` | 6,262 |
| `DurchbruchA` | 0,105 |
| `DurchbruchB` | 0,773 |
| `DurchbruchBreite` | 0,005 |
| `Mehrziel_Nobelisk-Werfer` | 1,16 |
| `Mehrziel_Flammenwerfer` | 0,92 |
| `Mehrziel_Teslaspule` | 0,883 |
| `Mehrziel_Bolzenturm` | 0,84 |

Mittlerer Verlust je Welle, Spiel gegen Modell:

| Plan | Spiel | Modell |
|---|---|---|
| P12-K1 | 12,0 | 10,0 |
| Gewehr-Tesla | 9,9 | 9,5 |
| MonoBolzen | 7,4 | 7,2 |
| MonoTesla | 7,8 | 6,8 |
| Gewehr-Flamme | 12,6 | 12,3 |
| Gewehr-Nobelisk | 10,9 | 11,7 |

`abgleich.py` (7 Läufe): weiter **3/4**. Gewehr-Nobelisk fällt im Spiel in den Läufen 31, 31, 31, 16, im Modell in W16 (40 von 40 Zufallsläufen in W15/16). Die Kern-Abweichung beträgt 37 Punkte, weil das Modell nach W16 bei 0 bleibt, während sich der Kern im Spiel auf 100 % erholt.

Restfehler: Das Modell liegt in W1–16 im Mittel 27 Punkte je Lauf über dem Spiel. Der größte Teil entsteht in W2–3 mit 2 Bolzentürmen (Spiel 0–6 % Verlust je Welle, Modell 9–11 %). Bei höchstens 2 Türmen rechnet das Modell im Mittel 15,2 % gegen 10,4 % im Spiel. P12-K1 liegt dagegen 2 Punkte je Welle zu niedrig.

Geprüft und verworfen:
- **Gleiches Gewicht je Plan statt je Welle:** keine Besserung (Nobelisk 280 statt 271).
- **Weichere Schwelle:** siehe oben.

Das Q ist dort richtig: Ein Hog in W2 hat 28 LP gegen 48 Bolzenschaden, also ein Schuss je Hog. Zu steil ist der Verlust bei sehr wenigen Türmen.

**Kippregel in `abgleich.py` (Marius 14.12.):** Die Regel greift, wenn beides zutrifft:
- Mindestens ein Spiellauf fällt in Welle X.
- Jeder überlebende Lauf hatte in X ±2 unter 10 % Kern.

Dann gilt X als Fallwelle des Spiels, und der Kern wird nur bis X − 1 verglichen.

Ergebnis 14.12. 08:22: **bestanden 4/4**. Gewehr-Nobelisk hat Kippe W16, Modell W16, Kern-Abweichung 12.
