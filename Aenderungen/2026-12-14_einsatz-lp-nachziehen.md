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

**Vorhersage für die Nachmessung** (vor dem Spiellauf 15.12., `abgleich.modell_kurve`, Normal 1,25): Gewehr-Flamme fällt W12, Gewehr-Nobelisk W8, Gewehr-Tesla W16, P12-K1-Bolzen W9. Bei 1,1 wären es W31 (überlebt), W16, W31, W10 gewesen.

**Nachmessung 15.12.** (`Testberichte/2026-12-15_0731_Einsatz-Nachmessung.md`, 32 min, kein Sicherheitsnetz, keine Mod-Warnungen):

| Plan | Spiel fällt | Modell | Kern-Abweichung | Abgleich |
|---|---|---|---|---|
| Gewehr-Flamme | W9 | W12 | 5 | nein |
| Gewehr-Nobelisk | W9 | W8 | 10 | ja |
| Gewehr-Tesla | W11 | W16 | 13 | nein |
| P12-K1-Bolzen | W9 | W9 | 6 | ja |

- Gewehr-Flamme steht auf der Kippe: Der Median-Kern des Modells ist in W9 schon bei 0 %, die Median-Fallwelle liegt trotzdem bei W12.
- Gewehr-Tesla: Das Modell ist in W6–W11 zu gutmütig (Spiel 58/43/23/17/15 %, Modell 72/59/42/39/35 %).
- Je Plan nur ein Lauf bei der neuen Balance.

`abgleich.py` wertet seit 15.12. je Plan **und** Balance-Stand. Vorher mischte es die Läufe beider Stände in einen Median: Gewehr-Nobelisk ergab mit W16 bei 1,1 und W9 bei 1,25 eine „Kippe W12“.

Ergebnis: Die alten Stände bestehen weiter 4/4, die neue Balance besteht 2/4. **Die Bänder 61/40/21 % sind damit nicht bestätigt.**

**Nacheichung mit den 4 Läufen (15.12., Entscheidung Marius; nichts geschrieben):**

- Die Eingangsgrößen stimmen je Welle mit dem Spiel überein: K, Nenn-Q, Gegnerleben und Gegnerzahl. Abgeglichen mit dem Nachspiel des Modells über alle vier Pläne W1–W11; Abweichung höchstens 5 %, und das nur bei den Gegnerleben ab W8.
- `eiche_durchbruch.py --je-turmart` über alle 567 Wellen: Der Fehler sinkt nur von 17093 auf 17085. Die Werte ändern sich um weniger als 1 %, die Mehrziel-Faktoren bleiben bei 1,00.
- Gewichtet man die Wellen des aktuellen Stands 5-, 10- oder 20-fach, bleibt der mittlere Fehler dieser Wellen bei 3,7–3,8 Punkten.
- **Ursache:** Die Verlustkurve hängt nur von Q und der Turmzahl ab. Im Spiel kostet jede Welle W5–W8 fast gleich viel, 22–27 % Kern, im schlimmsten Fall 39 %. Das gilt für alle vier Pläne, egal ob Nenn-Q 0,18 (Gewehr-Tesla, 5 Türme) oder 0,29 (4 Türme). Das Modell steigt dagegen mit Q von 15 auf 30. Es ist deshalb kurz über der Schwelle zu mild (Tesla W5/W6: 15–16 statt 23–24) und darüber zu hart (W8: 30 statt 25).
- Das lässt sich nicht nacheichen, dafür muss die Form der Kurve geändert werden. Eine Möglichkeit: Bricht eine Welle durch, richtet sich der Verlust nach dem, was die Welle am Kern anrichten kann, also nach Gegnerzahl, Schaden und Takt der Gegner, und nicht weiter nach Q.
- Werkzeuge für den Vergleich (Scratchpad): `k_vergleich.py` (K/Q je Welle Spiel gegen Modell) und `eiche_gewicht.py` (Eichung mit Gewicht).

**Kurvenform umgebaut (15.12., Entscheidung Marius „Kurvenform umbauen“):**

- **Befund:** Bricht eine Welle durch, kostet sie im Spiel 6–8 s ihres vollen Schadens am Kern. Das gilt für P12, Flamme, Nobelisk und Gewehr-Tesla in W5–W8 und weitgehend unabhängig von Q. Darunter liegt der Verlust bei 0–3 s.
- **Neues `VerlustModell` „Potenzial“** (`strategien.py`, `wellen_potenzial`):
  - Verlust = Schadenspotenzial der Welle × (`DurchbruchGrundQ` · Q^`GrundP` + `DurchbruchSprung` / (1 + e^−(Q/Q_krit − 1)/`Breite`)).
  - Das Schadenspotenzial ist Σ Schaden/Takt der Gegner, Familien wie `TDGegnerHirn.cpp`, in % von 20000 LP je s.
  - Die Kurve gibt also Sekunden am Kern. Die alte Form bleibt als „Durchbruch“ wählbar.
- **Formvergleich auf 567 Wellen** (Scratchpad `form_test.py`), quadratischer Fehler:

  | Form | Fehler |
  |---|---|
  | alte Form | 17086 |
  | alte Form mit Turmart-Faktoren | 17085 |
  | Potenzial | 12934 |
  | Potenzial mit Turmart-Faktoren | 11439 |

  Zwei weitere Varianten bringen nichts mehr: nur der Sprung mal Potenzial (12978) und eine Sättigung über Q (12924).
- **Eichung `eiche_durchbruch.py --modell Potenzial --je-turmart --schreiben`, ein Durchgang:**
  - Kurve: GrundQ 0,176, GrundP 3,578, Sprung 8,667 s, A 0,278, B 0,406, Breite 0,275.
  - Mehrziel: Bolzen 0,84 → 0,615, Nobelisk 1,16 → 1,03, Flamme 0,92 → 0,912, Tesla 0,883 → 0,846.
  - Ein zweiter Durchgang driftet: Turmart-Faktoren und Schwelle tauschen sich aus, Bolzen würde auf 0,59 fallen, der Fehler sinkt nur von 11409 auf 11324. Deshalb gilt der erste. Mit frischem Q nachgerechnet trifft er schon 11409.
- **`abgleich.py`: 7/8.**
  - Alte Stände 4/4.
  - Neuer Stand: Flamme fällt W9 (Modell W8, Kern-Abweichung 2), Nobelisk W9/W8 (12), P12 W9/W9 (3).
  - Gewehr-Tesla nein: Spiel W11, Modell W26, Kern-Abweichung 14. In W1–W8 baut dieser Plan nur Bolzentürme (5 statt 4 bei P12). Im Spiel verlieren 5 Türme in W5–W8 so viel wie 4, das Modell sieht bei 5 Türmen die Schwelle knapp nicht erreicht.
  - Die älteren Gewehr-Tesla-Läufe (Stand 0) lagen bei gleichem Q bei 16–25 %, der Lauf vom 15.12. mit 20–25 % am oberen Rand. Es fehlt ein zweiter Lauf beim neuen Stand.
- **Vorhersage für Nachmessung 2** (vor dem Lauf): Flamme W8, Nobelisk W8, Tesla W26, P12 W9.
- **Nachmessung 2** (`Testberichte/2026-12-15_1946_Einsatz-Nachmessung.md`, schon auf Satisfactory 1.2.6, 32 min, kein Sicherheitsnetz, keine Mod-Warnungen):

  | Plan | Spiel fällt | Modell sagte |
  |---|---|---|
  | Flamme | W9 | W8 |
  | Nobelisk | W8 | W8 |
  | Tesla | W16 | W26 |
  | P12 | W9 | W9 |

  `abgleich.py` mit beiden Läufen: 7/8. Flamme 9,9/8 (Kern 4), Nobelisk 9,8/8 (9), P12 9,9/9 (4), Gewehr-Tesla 11,16/26 (11) nein.
- **Gewehr-Tesla offen:** Der Plan hat in W5–W8 fünf Bolzentürme L2 (K 200), P12/Flamme/Nobelisk vier (K 160). Im Spiel verliert er je Welle trotzdem ungefähr so viel wie die Pläne mit vier Türmen. Vermutung: Der fünfte Turm steht schlecht. Prüfen ließ sich das nicht, weil der Schusszähler im Log nur für den ersten Turm steht. **Die Bänder sind deshalb noch nicht freigegeben.**
- **16.12. Ursache Gewehr-Tesla gefunden: der Prüfstand stellt Türme ohne Blick auf die Front.** `TDAutotest.cpp` setzt Türme nach einem festen Ring-Raster (20 m, Reihenfolge O, W, N, S, dann Diagonalen), egal woher die Gegner kommen. Auf Fels-S8 kommt Front 1 (W1–W10 allein aktiv) aus Nordwest. Abgedeckter Gegnerweg (14–200 m vor dem Kern) je Turm (Skript `platz_abdeckung.py`, Gerade Kern→Front):

  | Plan | Türme mit Weg ≥ 40 m | Türme mit Weg ≤ 6 m |
  |---|---|---|
  | Gewehr-Tesla | Bolzen 2, Bolzen 4, Gewehr (-20,-20), Gewehr (-10,-20), Tesla (-20,-10) | 5. Bolzen 3 m, Tesla 4 m, Tesla 0 m, Gewehr 6 m |
  | Gewehr-Flamme | Bolzen 2, Bolzen 4, Gewehr (-20,-20) | Gewehr 0 m, Gewehr 6 m, Flamme 0 m |
  | Gewehr-Nobelisk | Bolzen 2, Bolzen 4, Gewehr ×2 56 m, Nobelisk ×3 40–75 m | Gewehr 0 m |

  Gleicher Turm, gleiche Stufe: 0 bis 75 m Weg, je nach Platz. Das Modell kennt keine Plätze. Tesla (30 m Reichweite) leidet am stärksten: von 5 Spulen erreichen nur 2 den Weg nennenswert. Ein guter Spieler stellt Türme an den Weg (Regel „Prüfstand wie guter Spieler“). **Die Abweichung ist ein Fehler im Testaufbau, nicht im Modell.** Entscheidung Marius steht aus: Prüfstand frontbewusst bauen (dann neu messen und neu eichen) oder Platzlage in der Eichung herausrechnen.
- **16.12. Marius: Prüfstand frontbewusst.** Gebaut in `TDAutotest.cpp` (Schritt `baue`): Türme (`ATDTurretBase`) nehmen den freien Ringplatz mit dem meisten Weg der aktiven Fronten in ihrer Reichweite (Balance `Tuerme.<Typ>.Reichweite` plus Level-Boni), Gleichstand nach der alten Rasterreihenfolge. Belegte Plätze stehen jetzt in einer Bitmaske (`mBelegtAussen`, `mBelegtInnen`) statt in einem Zähler. Das Log nennt je Turm Platz, Wegmeter und Zahl der aktiven Fronten (`Autotest: <Typ> auf Ringplatz ...`). `"platzwahl": "raster"` behält die alte Reihenfolge; andere Bauten, `ring: weg`, `winkel`, `zelle` und `plaetze` bleiben unverändert.
  - **Erwartung vor Nachmessung 3** (16.12., Modell unverändert, also wie vor Nachmessung 2): Flamme W8, Nobelisk W8, Tesla W26, P12 W9. Mit frontbewusstem Prüfstand sollte das Spiel gleich gut oder besser abschneiden, am meisten Tesla (3 von 5 Spulen standen abseits). P12 (nur 4 Bolzen, Plätze O/W/N/S) ändert sich am wenigsten.
  - Folge: Alle bisherigen Einsatz-Messungen sind mit dem alten Raster entstanden. Nach dem Testfenster (Nachmessung der 4 Pläne) wird neu verglichen und, wo nötig, auf den neuen Daten neu geeicht.
- **16.12. Nachmessung 3** (frontbewusster Prüfstand, `Testberichte/2026-12-16_1636_Einsatz-Nachmessung.md`, 33 min, keine Mod-Warnungen, kein Sicherheitsnetz). Ein erster Versuch um 15:48 brach nach Plan 1 ab: Absturz der Engine beim Kartenwechsel (`AsyncLoadingThread.IsAsyncLoadingPackages()`, kein Mod-Code im Stapel). Dazu kamen Balance-Warnungen aus der Platzwahl (Level-Reichweite-Schlüssel ohne Standard); die Platzwahl nimmt den Levelbonus jetzt über `LevelWertBis` am Klassen-Standardobjekt. Die Platzwahl wirkt wie geplant: Jeder Turm erreicht 50–96 m Gegnerweg.

  | Plan | Spiel fällt (N2 / N3) | Modell |
  |---|---|---|
  | Flamme | W9 / W9, W12 | W8 |
  | Nobelisk | W8 / W8 | W8 |
  | Tesla | W16 / W12 | W26 |
  | P12 | W9 / W9 | W9 |

  - **Die Platzlage war nicht die Ursache.** W1–W10 verlaufen fast gleich wie mit dem alten Raster. Gewehr-Tesla fällt in W12, also vor der ersten Spule (sie kommt erst in W13).
  - **Neue Ursache: zweite Front.** Ab W11 (Normal, `NeueFrontAbWelle` 11) kommen die Gegner aus zwei Richtungen. Im Spiel bricht der Kern dort ein (W10→W11: 28→16 bzw. 31→7), das Modell verliert nur 12 Punkte. Nur Gewehr-Tesla überlebt bis W11, deshalb fiel es nur dort auf. Die Durchbruchschwelle `Q_krit = A · Türme^B` kennt keine Fronten.
  - `abgleich.py` mit allen 9 Läufen seit 15.12.: 3/4, nur Gewehr-Tesla nein (Spiel 16, 12; Modell 26).
  - Trockenprobe (`strategien.py`, neuer Schalter `DurchbruchFrontExp` c, wirksame Turmzahl = Türme / Fronten^c, Standard 0 = unverändert): c = 0,5 → Tesla fällt W16, c = 1 → W13 (Kern W11 18 %, Spiel 16 / 7 %). Die anderen Pläne fallen vor W11 und bleiben gleich. Hart (zweite Front ab W8) und Albtraum (ab W6) träfe der Term früher. **Entscheidung Marius steht aus:** c übernehmen (welcher Wert), dann Abgleich und Bänder neu.
- **16.12. abends Marius: c = 1.** Eingetragen (`strategie_annahmen.json` `DurchbruchFrontExp` 1,0), `eiche_durchbruch.py` rechnet die Schwelle jetzt genauso (`wirksame_tuerme`).
  - Abgleich nur aktueller Stand (9 Läufe ab 15.12. 19:00): **bestanden 4/4** (Tesla 16, 12 / Modell 13, Kern 6).
  - Abgleich Standardzeitraum (20 Läufe ab 13.12., auch Stand Gegnerleben 1,1): **nicht bestanden 5/8**. Die drei Gewehr-Pläne des alten Stands überlebten im Spiel bis W31 trotz zweiter und dritter Front (W11 kostete dort 0–13 Punkte), das Modell lässt sie mit c = 1 in W13–W23 fallen. c = 0: 7/8 (nur Tesla aktuell nein), c = 0,5 und 0,75: beide Stände nein.
  - Neu geeicht mit Front-Term (2 Durchgänge, trocken bewertet): alter Stand 4/4, aktueller 2/4 (Flamme und Tesla überleben im Modell), GrundQ läuft gegen 0, GrundP an die Grenze. Verworfen, Annahmen zurück auf c = 1 mit den bisherigen Werten.
  - **Schluss:** Ein Front-Faktor allein erklärt nicht beide Stände. Bei Gegnerleben 1,1 hatten die Türme Reserve, bei 1,25 kippt W11. Was im Spiel an der zweiten Front passiert (welche Türme treffen dort, wie viele Gegner kommen durch), ist nicht gemessen. `abgleich_stand.json` steht auf nicht bestanden, Bänder nicht neu gerechnet.
- **16.12. Marius: zweite Front messen.** Gebaut: Jeder Wellengegner merkt sich seine Front (`UTDWaveSubsystem::FrontVon`, gesetzt beim Nachschub-Spawn). Kernschaden (`ATDDefenseCore::ApplyTDDamage`) und Turmschaden (`FBilanz::SchadenFront`) werden je Front gezählt. Am Wellenende schreibt das Log `Fronten Welle N: Front k <Richtung>: Gegner, am Kern, Kernschaden, Turmschaden` und `Turmschaden je Front Welle N` je Turm mit Platz relativ zum Kern. Paket `Front-Messung` = Strat-Gewehr-Tesla (Gegnerleben 1,25) + `Front-Tesla-LP110` (gleicher Plan mit `balance` Stufen.Normal.GegnerLP 1,1, nicht im Abgleich). Bericht `Testberichte/2026-12-16_1743_Front-Messung.md`.

  | | Gegnerleben 1,25 | 1,1 |
  |---|---|---|
  | Kern fällt | W16 | W29 |
  | Kernschaden W1–W10 | 17220 LP | 12690 LP |
  | W11 Front 1 NW: am Kern / Gegner | 12 / 31 | 18 / 31 |
  | W11 Front 2 SO: am Kern / Gegner | 24 / 30 | 23 / 30 |
  | W11 Kernschaden | 4560 LP | 5310 LP |
  | W16 Kernschaden | 3940 LP | 4570 LP |
  | Front 2 am Kern ab W18 | – | 0–6 je Welle |

  - **Mechanismus:** Alle Türme aus W1–W10 stehen auf der Nordwest-Seite, also zu Front 1. Gegner der neuen Front erreichen ihren Bereich erst in Kernnähe. Die Türme schießen fast gleich viel auf beide Fronten (W11: Bolzen 480–624 je Front), aber an Front 2 erst, wenn die Gegner schon am Kern stehen: 80 % kommen durch.
  - Spulen, die nach W11 frontbewusst gebaut werden, stehen auf der Südost-Seite (20, x) und treffen fast nur Front 2 und 3 (W21: Spule (20, 20) 0 / 4530 / 0). Danach kommen dort kaum noch Gegner durch.
  - **Gegnerleben 1,1 hält nicht wegen W11**, sondern weil der Kern mit mehr Reserve in W11 kommt und bis zu den Spulen durchhält. Bei 1,25 fiel er in W16, als die zweite und dritte Spule gerade gebaut werden.
  - Folgerung für das Modell: Nicht die Zahl der Fronten zählt, sondern **wann ein Turm gebaut wurde**. Türme, die vor einer Front standen, decken sie nur in Kernnähe. Türme, die danach gebaut werden, verteilen sich auf alle Fronten. `DurchbruchFrontExp` (alle Türme gleich geteilt) bildet das nicht ab.
  - **Entscheidung Marius 16.12.:** Prüfstand stellt neue Türme an die Front mit der geringsten Abdeckung; Simulator ordnet Türme nach Bauzeit zu (ersetzt `DurchbruchFrontExp`); Abgleich bleibt ein Lauf, ±2 Wellen; erste Welle einer neuen Front wird schwächer, erst nach bestandenem Abgleich.
- **17.12. Platzwahl „schwächste Front zuerst“ gebaut** (`TDAutotest.cpp`, Schritt `baue` auf dem Ring): Je aktiver Front (aktiv = für die kommende Welle, also schon in der Bauphase mit der Ansage) zählt der Prüfstand die Wegmeter, die stehende Türme mit ihrer echten Reichweite schon abdecken. Ein neuer Turm nimmt den freien Platz mit dem meisten Weg der schwächsten Front; gleich viel → meister Weg aller Fronten; erreicht kein Platz die schwächste Front, gilt die Summe. Logzeile `Autotest: <Turm> auf Ringplatz (x, y): … schwaechste Front k (m davon, Abdeckung vorher a/b m)`. Mit einer Front ändert sich nichts. Hinweis: Gewehr-Tesla baut zwischen den Gewehrtürmen und der ersten Spule nichts; die Wirkung auf W11 zeigt erst die Messung.
- **17.12. Front-Messung mit neuer Platzwahl, abgebrochen** (Marius brauchte den Rechner): Lauf 1 (Gewehr-Tesla, Gegnerleben 1,25) fertig, Lauf 2 (1,1) abgebrochen, kein Bericht. Platzwahl im Log belegt: alle Türme ab W12 gehen an Front 2 (Südosten), z. B. erste Spule (20, 20) mit 54 m an Front 2 bei Abdeckung vorher 551/119 m. Kern fällt wieder in **W16**. W11: Front 2 27 von 30 am Kern (2820 LP), Front 1 14 von 31. Die sieben alten Türme decken 119 m Weg von Front 2 ab (Kernnähe), das reicht nicht. Lauf 2 fehlt noch.
- **17.12. Front-Messung mit neuer Platzwahl, beide Läufe** (Bericht `Testberichte/2026-12-17_0929_Front-Messung.md`, 26 min):

  | | 1,25 alt (16.12.) | 1,25 neu | 1,1 alt (16.12.) | 1,1 neu |
  |---|---|---|---|---|
  | Kern fällt | W16 | W16 | W29 | **überlebt W30 (14 %)** |
  | Kernschaden W1–W10 | 17220 LP | 17730 LP | 12690 LP | 13890 LP |
  | W11 Front 2 SO: am Kern / Gegner | 24 / 30 | 24 / 30 | 23 / 30 | 28 / 30 |
  | W11 Kernschaden | 4560 LP | 4890 LP | 5310 LP | 3870 LP |
  | Front 2 am Kern ab W18 | – | – | 0–6 | 0–11 |

  - Die Platzwahl ändert W11 nicht: Zwischen den Gewehrtürmen (W8) und der ersten Spule (nach W12) baut der Plan nichts, die Lücke an Front 2 bleibt (24–28 von 30 am Kern). Das bestätigt die Annahme für das Modell: Türme, die vor einer Front standen, decken sie nur in Kernnähe.
  - Bei 1,1 verteilt die Platzwahl die späteren Türme auf alle drei Fronten (ab W21 z. B. Gewehr (20, −20) mit 66 m an Front 3). Der Lauf hält bis W30, zwei Wellen länger als am 16.12.; das liegt innerhalb der Streuung (±2), die Richtung passt.
  - Lauf 1,1 hatte ein Sicherheitsnetz: **Festgefahren versetzt 1** (Ziel 0, Ursache nicht untersucht).
  - Nächster Schritt: Simulator mit Turmzuordnung nach Bauzeit, Eichung aus den `Turmschaden je Front`-Zeilen der Läufe 16./17.12., dann Abgleich beider Stände.


**Changelog EN:** Balance: Enemies on Hard (×1.4, was ×1.25) and Nightmare (×1.5, was ×1.35) have more health, so the difficulty levels are further apart. Endless waves keep their difficulty.

(Gegenüber 0.14 bleibt Normal bei × 1,25; der Zwischenstand 1,1 vom 13.12. war nie veröffentlicht.)

**Changelog DE:** Balance: Gegner haben in Hart (× 1,4 statt × 1,25) und Albtraum (× 1,5 statt × 1,35) mehr Leben, die Stufen liegen damit weiter auseinander. Die Endlos-Wellen bleiben, wie sie sind.
- **17.12. Simulator: Turmzuordnung nach Bauzeit** (ersetzt `DurchbruchFrontExp`):
  - `strategien.py`: Jeder Turm bekommt seine Bauwelle (`Lauf.turm_bauwellen`, gestempelt beim ersten Kampf). Die Durchbruchschwelle gilt je aktiver Front: `n_f` = Türme, die ab Öffnung der Front gebaut wurden, plus `DurchbruchAltFront` × ältere Türme (`front_tuerme`). Der Verlust ist das Mittel der Kurve über die Fronten. Mit einer Front ist das die bisherige Kurve.
  - `messungen.PRUEFSTAND_STAENDE`: Läufe vor 16.12. 15:45 hatten Rasterplätze (frühe Türme nicht einseitig zur ersten Front), dort rechnet das Modell mit Anteil 1. `abgleich.py` wertet sie als eigene Gruppe „[Rasterplätze]“, `eiche_durchbruch.py` eicht den Anteil nur aus den frontbewussten Läufen.
  - Erste Eichung ohne diese Trennung trieb den Anteil auf 1,0 (kein Effekt): Die vielen Rasterläufe zeigen keinen Fronteffekt. Mit Trennung: **`DurchbruchAltFront` 0,437**, Fehler 13763 auf 694 Wellen (vorher mit c = 1: 22220). Geometrie Fels-S8 (119/551 m) wäre 0,22; alte Türme treffen Front 2 also etwas besser als ihr Wegmaß, weil sie am Kern noch schießen.
  - Abgleich (Standardzeitraum ab 13.12., 23 Läufe): **11 von 12 Gruppen ok**, vorher 4 von 8. Gewehr-Tesla frontbewusst: Spiel 12, 16, 16, 16, Modell 16. Alter Stand (1,1) alle ok. Nicht ok nur **Gewehr-Tesla [Rasterplätze] aktueller Stand** (15.12., Spiel W11 und W16, Modell W26): bekannter Testaufbau-Fehler (16.12.: von 5 Spulen erreichten nur 2 den Weg), das Modell kennt keine Plätze. `abgleich_stand.json` stand deshalb zunächst auf nicht bestanden.
- **17.12. Marius: Rasterläufe nur anzeigen.** `abgleich.py` wertet nur Läufe mit frontbewusstem Prüfstand; Rasterläufe stehen als „[Rasterplätze] … (nur Anzeige)“ im Bericht. Ergebnis: **bestanden**, 8 gewertete Läufe (Flamme 9/12 → 9, Nobelisk 8 → 8, Tesla 12/16/16/16 → 16, P12 9 → 9), 15 nur angezeigt.
  - `sim_alle_modi.py` (Bänder jetzt verwendbar): Einsatz Normal/Hart/Albtraum Erfolg W50 **55 / 35 / 31 %** (W30: 89 / 67 / 56 %), Endlos Normal Median W28,5. Bandverletzungen: Normal „keine Linie dominiert“ (Mono Gewehr, Mono Tesla, Gewehr+Tesla, Gewehr+Nobelisk), „keine tote Kombination“ (Gewehr+Flamme), Bohrung Schwer Bolzen L2 39 (Band 10–35, bekannt).
  - Konsistenz voll: nur noch die 2 bekannten Zettel (Karten-Forschung, Karten-Wellen); „Simulation nicht nachgezogen“ ist weg.
  - Nächster Schritt laut Entscheidung 16.12.: Vorschlag „erste Welle einer neuen Front schwächer“ (Wie offen: Anzahl oder Leben, wie stark).
- **17.12. Marius: erste Welle einer neuen Front „halb so viele“** – umgesetzt in Zettel `2026-12-17_neue-front-erste-welle.md`.
