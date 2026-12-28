---
titel: Einsatz schwerer (Gegnerleben Normal 1,5, Hart 1,5, Albtraum 1,6), andere Modi unverändert
typ: balance
modi: einsatz
sichtbar: ja
doku: ja
simulation: ja
tests: Gegnerleben-Einsatz, Gegnerleben-Endlos, Gegnerleben-Karte, Gegnerleben-Bohrung, Strat-Gewehr-Tesla-Mess, Strat-Gewehr-Nobelisk-Mess, Strat-Breit-Mess
experiment:
---

**Was:** Neuer Faktor `Einsatz.<Stufe>.LPFaktor` in `TDBalance.cpp`. Er wirkt nur im Einsatz (`UTDWaveSubsystem::EinsatzLPFaktor`).

| Stufe | Grundwert `Stufen.<Stufe>.GegnerLP` (unverändert) | neuer Faktor | Gegnerleben im Einsatz |
|---|---|---|---|
| Erkundung | 0,7 | 1 | 0,7 |
| Normal | 1,25 | 1,2 | 1,5 (vorher 1,25) |
| Hart | 1,4 | 1,0714 | 1,5 (vorher 1,4) |
| Albtraum | 1,5 | 1,0667 | 1,6 (vorher 1,5) |

Endlos, Bohrung und Karten rechnen ohne den Faktor und bleiben gleich schwer. Der Faktor zählt nicht zum Wellenwachstum; Handwaffen und Fliegerschaden ändern sich nicht. Neue Logzeile je Welle: `Gegnerleben Welle N (Modus, Stufe): x…`.

**Abweichung vom Vorschlag:** Der Vorschlag wollte den Grundwert erhöhen und jeden anderen Modus ausgleichen. Das Ergebnis im Einsatz ist gleich, aber es braucht nur einen Faktor statt drei Ausgleiche. Mantas in Endlos und auf Karten bleiben damit ebenfalls gleich.

**Warum:** Nach dem Abgleich vom 21.12. war der Einsatz in der Simulation zu leicht. Marius hat den Vorschlag am 24.12. angenommen (Ziel 50 / 35 / 20 % Siege).

**Simulation** (`sim_alle_modi.py`, 24.12.2026 10:53, Modell bestätigt, nicht im Spiel gemessen):

| Einsatz | vorher | jetzt | Ziel |
|---|---|---|---|
| Normal | 66 % | 44 % | 50 % ±10 |
| Hart | 50 % | 34 % | 35 % ±10 |
| Albtraum | 32 % | 20 % | 20 % ±10 |

- Endlos und Bohrung: Ausgabe zeilengleich mit dem Lauf vor der Änderung. Karten rechnet der Simulator noch nicht (K10).
- Weiter verletzt: „keine Linie dominiert“, jetzt nur noch Gewehr+Tesla (96 %, vorher vier Linien bei 100 %).
- „Breit“ liegt 10 Punkte unter Mono. Turmwerte bleiben, bis ein Lauf mit allen Turmarten gemessen ist.

**Werkzeug:** `strategie_plaene.py --je-art N` verlangt N Türme je Turmart, `--ohne-paket` lässt das Paket Strategie stehen. Neu: Plan `Strat-Breit` (17 Türme, alle fünf Arten, Modell: fällt um W22), Paket `Balance-Breit` (etwa 18 min), Paket `Gegnerleben-Modi` (etwa 15 min).

**Nachweis im Spiel (24.12., gebaut 10:50):**
- `2026-12-24_1716_Gegnerleben-Modi` 4/4 grün: Einsatz 1,5 / 1,5 / 1,6, Endlos 1,0, Karte 1,25, Bohrung 1,25.
- `2026-12-24_1751_Balance-Kontrolle` und `2026-12-24_1809_Balance-Breit` ohne Fehler durchgelaufen.

**Abgleich 24.12. 18:11: nicht bestanden.** Die Siegquoten oben sind damit vorläufig (`sim_alle_modi.py` Exit 3).
- Drei von vier Hebelproben passen. Daneben: Gewehr+Nobelisk W1–15, Änderung im Spiel +97, im Modell +56 (Toleranz ±35).
- Fehlerband des Modells ±6 % je Stufe, damit Normal 45–52 %, Hart 27–42 %, Albtraum 20–28 % (Rechnung mit drei Wellen-Zufällen).
- Das Modell unterschätzt W4–7 in allen drei Läufen. Kernverlust Spiel / Modell: Breit 95 / 51, Gewehr+Nobelisk 111 / 88, Gewehr+Tesla 67 / 54.
- Ein Hog (20 LP) überlebt den ersten Bolzen (48 Schaden) jetzt ab W4 statt ab W5. Das passt zeitlich zum Sprung in W4 (Gewehr+Tesla 1 → 14, Gewehr+Nobelisk 4 → 19 Punkte); als Ursache der Modellabweichung noch nicht bewiesen.
- Rechnerisch fiele der Kern in W12 (Gewehr+Tesla), W7 (Gewehr+Nobelisk) und W10 (Breit). Die festen Pläne stehen bis W8 mit 4–5 Bolzentürmen da; sie prüfen das Modell, nicht die Siegquote.

**Turmarten im Breit-Lauf** (Schaden/s je Turm, W26–30, alle Level 3): Bolzen 20 (Armierungsbolzen), Flamme 44, Nobelisk 63, Gewehr 72 (Brandmunition), Tesla 81. Ein Lauf, unterschiedliche Munition; Flamme stand nur fünf Wellen.

**Changelog EN:** Operations are harder than in 0.14: enemies have about 20 % more health on Normal, Hard and Nightmare.

**Changelog DE:** Der Einsatz ist schwerer als in 0.14: Gegner haben auf Normal, Hart und Albtraum etwa 20 % mehr Leben.

**Berichtigt am 25.12.:** Hier standen für Hart und Albtraum etwa 7 %. Das war der Schritt gegenüber dem Entwicklungsstand davor. Spieler vergleichen mit 0.14: Hart 1,25 auf 1,5, Albtraum 1,35 auf 1,6.
