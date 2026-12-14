---
titel: Einsatz-Gegnerleben nach der Nacheichung ab W12 (Normal 1,25, Hart 1,4, Albtraum 1,5)
typ: balance
modi: einsatz, endlos, karten
sichtbar: ja
doku: ja
simulation: ja
tests: Strat-Gewehr-Flamme, Strat-Gewehr-Nobelisk, Strat-Gewehr-Tesla, P12-K1-Bolzen
experiment:
---

**Was:** Sechs Werte in `TDBalance.cpp`.

| Schlüssel | vorher | jetzt |
|---|---|---|
| `Stufen.Normal.GegnerLP` | 1,1 | 1,25 |
| `Stufen.Hart.GegnerLP` | 1,25 | 1,4 |
| `Stufen.Albtraum.GegnerLP` | 1,35 | 1,5 |
| `Endlos.Normal.LPFaktor` | 0,8 | 0,8 (unverändert) |
| `Endlos.Hart.LPFaktor` | 0,8 | 0,7143 |
| `Endlos.Albtraum.LPFaktor` | 0,8148 | 0,7333 |

Endlos rechnet `Stufen.<Stufe>.GegnerLP` × `Endlos.<Stufe>.LPFaktor`. Die Faktoren halten Endlos bei den Werten vom 23.11. („Endlos beim Alten“): Normal 1,0, Hart 1,0, Albtraum 1,1. Normal war seit dem 13.12. versehentlich bei 0,88 (1,1 × 0,8) und ist damit wieder bei 1,0. Der Karten-Modus nutzt die Stufen ebenfalls; seine eigene Balance (K10) steht weiter aus.

**Warum:** Mit dem nachgeeichten Modell (Zettel `2026-12-14_nacheichung-ab-w12.md`, `abgleich.py` 4/4 mit Kippregel) war der Einsatz zu leicht: 74 / 54 / 46 % Siege bei den Bändern 30–65 / 15–55 / 5–35 %. Marius hat am 14.12. aus den durchgespielten Varianten 1,25 / 1,4 / 1,5 gewählt.

Albtraum kippt steil:

| Albtraum | Siege |
|---|---|
| 1,35 | 46 % |
| 1,45 | 33 % |
| 1,5 | 21 % |
| 1,6 | 7 % |

**Simulation** (`sim_alle_modi.py`, 14.12.2026, Modell bestätigt):

| Bereich | vorher | jetzt | Band |
|---|---|---|---|
| Einsatz Erkundung | 98 % | 98 % | 60–100 % |
| Einsatz Normal | 74 % | 61 % | 30–65 % |
| Einsatz Hart | 54 % | 40 % | 15–55 % |
| Einsatz Albtraum | 46 % | 21 % | 5–35 % |
| Endlos Normal (Median) | W17,5 | W18 | W20–60 |
| Endlos Hart | W19 | W19 | W12–45 |
| Endlos Albtraum | W14 | W14 | W8–35 |
| Bohrung Schwer, Bolzen L2 | 39 | 44 | 10–35 |

Weiter verletzt:

- **Linien:** Auf Normal liegen Mono Gewehr, Mono Tesla, Gewehr+Tesla und Gewehr+Nobelisk bei 100 % (Regel „keine Linie dominiert“ verletzt). Mono Bolzen und Mono Flamme liegen bei 0 %, Gewehr+Flamme bei 33 %. Das ist eine Frage der Turmwerte, nicht der Stufen.
- **Endlos Normal:** W18. Ursache ist eine Modellannahme, siehe unten.
- **Bohrung Schwer:** 44 Bolzentürme L2 (Band bis 35).

**Endlos-Bonuswahl im Modell (Marius 14.12.):**
- `sim_modi.py` heilt nach dem Boss auch dann, wenn der Kern beim nächsten Boss nach dem Trend der letzten 5 Wellen unter `EndlosBonusPrognoseUnter` (20 %) läge.
- Die Regel greift (Gewehr+Tesla heilt in W10), ändert den Median aber kaum.

Die eigentliche Ursache liegt bei `BauzeitSpeicherSekunden`:
- Der Modell-Spieler nimmt höchstens 300 s ungenutzte Bauzeit mit. Bei 117 s je Gebäude reicht das für höchstens 3 Gebäude je Zyklus.
- Der erste Gewehrturm samt Munitionskette braucht mehr. Deshalb baut der Modell-Spieler in Endlos ab W5 nichts mehr, obwohl Coupons (bis 140) und Bauzeit (bis 430 s) da sind.
- Nur Tesla braucht keine Kette. Daher kommt die Dominanz von Mono Tesla (W86–94).

Gegenrechnung mit anderem Bauzeit-Speicher:

| Bauzeit-Speicher | Normal | Hart | Albtraum |
|---|---|---|---|
| 300 s (heute) | W18 | W19 | W14 |
| 600 s | W31,5 | W24 | W16 |
| 1200 s | W63 | W24 | W16 |

Die Annahme ist nicht gemessen. **Marius 14.12.: 600 s.** Damit (`sim_alle_modi.py`, Modell bestätigt):

| Endlos | 300 s | 600 s | Band |
|---|---|---|---|
| Erkundung | W53 | W83 | ab W30 |
| Normal | W18 | W31,5 | W20–60 |
| Hart | W19 | W24 | W12–45 |
| Albtraum | W14 | W16 | W8–35 |

Endlos liegt damit in allen Stufen im Band. Mono Tesla bleibt vorn (Normal W87, dahinter Gewehr+Tesla W74, Mono Gewehr W44), Gewehr+Nobelisk und Mono Nobelisk enden früh (W16/W17). Verletzt bleiben nur die Linien im Einsatz und Bohrung Schwer (44).

**Abgleich und Eichung mit Balance-Ständen:**
- `messungen.BALANCE_STAENDE` nennt je Zeitraum die damaligen Standardwerte.
- `abgleich.py` und `eiche_durchbruch.py` spielen jeden Messlauf damit nach.
- Vorher warf `abgleich.py` bei jeder Änderung an `TDBalance.cpp` alle Messläufe weg (Standard „ab der letzten Änderung“). `eiche_durchbruch.py` kannte nur einen alten Stand (`ALT_BIS`).
- Der zweite Stand gilt bis 14.12. 10:40:03 (DLL dieses Builds installiert). `abgleich.py` danach: bestanden 4/4.

**Stand:** gebaut, im Spiel noch nicht gemessen.

**Changelog EN:** Balance: Enemies on Hard (×1.4, was ×1.25) and Nightmare (×1.5, was ×1.35) have more health, so the difficulty levels are further apart. Endless waves keep their difficulty.

(Gegenüber 0.14 bleibt Normal bei × 1,25; der Zwischenstand 1,1 vom 13.12. war nie veröffentlicht.)

**Changelog DE:** Balance: Gegner haben in Hart (× 1,4 statt × 1,25) und Albtraum (× 1,5 statt × 1,35) mehr Leben, die Stufen liegen damit weiter auseinander. Die Endlos-Wellen bleiben, wie sie sind.
