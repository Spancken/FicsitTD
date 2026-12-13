---
titel: Simulator - Spur S geeicht (Kern-Panzer, Kern-Schild, Forschung fester Pläne)
typ: intern
modi: alle
sichtbar: nein
doku: nein
simulation: abgleich
tests: keine
experiment:
---

**Was:** Drei Modellfehler im Simulator behoben, dann die Durchbruch-Kurve neu geeicht.

1. **Kern-Panzer** (`strategien.Lauf.panzer_anwenden`): Im Spiel hebt KernPanzer nur die Höchst-LP (`TDDefenseCore::GetTDMaxHealth` × 1,3), die aktuellen LP bleiben. Der Kern fällt beim Erforschen auf 77 %. Im Modell blieb er stehen.
2. **Kern-Schild** (`strategien.Lauf.kampf`): Statt fest 3 % zieht das Modell jetzt `Forschung.KernSchild.Menge` (2000 LP) in % des Kerns ab, wie `TDDefenseCore::LadeSchild`. Das sind 10,3 % je Welle mit Panzer. `SchildProzent` ist nicht mehr in Gebrauch.
3. **Forschung fester Pläne** (`strategie_plaene.FesterPlanLauf`, genutzt von `abgleich.py` und `eiche_durchbruch.py`): Forschung gilt ab der Welle nach dem Abschnitt, in dem der Plan sie erforscht. `bk.FesterLauf` zog alles bis Abschnitt + 5 vor. Bei MonoTesla stand KernNotrep (Plan: nach W4) so schon ab W1 bereit.
4. **Eichung** (`eiche_durchbruch.kern_wirkung`): Die Vorhersage zieht Panzer und Schild ab wie das Modell. Der gemessene Verlust ist nach beidem; vorher wurde die rohe Kurve dagegen geeicht.

Neue Werte (334 Wellen, 18 Läufe ab 03.12. 11:00): `DurchbruchGrundQ` 79,476, `GrundP` 1,789, `Sprung` 9,137, `A` 0,080, `B` 0,784, `Breite` 0,005. Fehler 23 494 → 7 577 (Quadratsumme). Sicherung der alten Annahmen: `Tools/Simulator/Archiv/strategie_annahmen_vor_spur_s_2026-12-13.json`.

**Warum:** Spur S (Fahrplan 0.15). Messung 09.12. (`Testberichte/2026-12-09_0800_Spur-S-Messung.md`): `abgleich.py` nicht bestanden, Kern MonoBolzen 24 und MonoTesla 22 Punkte daneben. Das Modell war in W1–W12 zu gutmütig. Nach der Ursache gesucht, statt einen weiteren Term je Turmart anzupassen: Die Abweichung kam aus Panzer, Schild und vorgezogener Forschung, nicht aus der Kampfkurve.

**Stand:** Nachweis ohne Spiel. `abgleich.py` 13.12.: **bestanden**, 4 von 4 (5 Läufe ab 06.12. 16:36):

| Plan | Fallwelle Spiel / Modell | Kern-Abweichung |
|---|---|---|
| P12-K1-Bolzen | 8 / 8 | 6 |
| Strat-Gewehr-Tesla | 10 / 8 | 5 |
| Strat-MonoBolzen | 22, 22 / 23 | 11 |
| Strat-MonoTesla-Vor-W50 | 37 / 38 | 8 |

Vorher 2 von 4 (24 und 22 Punkte). Restfehler: MonoBolzen W6–W12 liegt im Modell noch 15–30 Punkte über dem Spiel (6 Türme verlieren im Spiel 12–17 % je Welle). Im Mittel bleibt das in der Grenze. Mit nur einem bis zwei Läufen je Plan ist das Ergebnis knapp belegt; der nächste Messlauf prüft es mit.

**Folge für die Bänder:** `sim_alle_modi.py` mit dem geeichten Modell (13.12.): Einsatz Normal Erfolg W50 **6 %** (vorher 36 %, Band 30–65 %), Hart 0 % (vorher 23 %), Albtraum 0 % (vorher 14 %), Erkundung 97 %; Endlos Normal W14 (vorher W15, Band W20–W60); Bohrung Schwer Bolzen L2 braucht 42 Türme (Band 10–35). Das Modell sagt damit: Der Einsatz ist im Spiel deutlich schwerer als geplant. Das ist eine Balance-Frage für Marius, keine Änderung in diesem Zettel.

**Nachmessung 13.12. (Marius:** „Erst nachmessen“, Paket `Einsatz-Nachmessung`, `Testberichte/2026-12-13_0735_Einsatz-Nachmessung.md`, 28 min): Gewehr-Flamme und Gewehr-Nobelisk waren nicht in der Eichung. Vorhersage vor dem Lauf: neues Modell Fall W7 bzw. W6, altes Modell überlebt bzw. W27. Spiel: beide fallen in **W7**. Dazu Gewehr-Tesla W8 (Modell 8) und P12-K1 W8 (Modell 8). Die Fallwellen treffen damit bei allen 6 Plänen; der Einsatz ist im Spiel wirklich so schwer, wie das neue Modell sagt. `abgleich.py` mit 9 Läufen: 5 von 6 Plänen ok, Gewehr-Nobelisk Kern 18 Punkte (Grenze 15): Mit 1–2 Türmen (W1–W3) ist das Modell zu pessimistisch (2 Türme, Q 0,21: Modell 19 % Verlust, Spiel 7 %), weil die Durchbruch-Schwelle bei sehr wenigen Türmen zu niedrig liegt.
