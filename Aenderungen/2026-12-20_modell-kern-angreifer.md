---
titel: Modell - wirksame Angreifer am Kern (Gegnergruppe, Gedränge am Angriffsring)
typ: intern
modi: einsatz, karten
sichtbar: nein
doku: nicht-noetig
simulation: ja
tests: Strat-Gewehr-Tesla-Mess, Strat-Gewehr-Nobelisk-Mess, Strat-MonoBolzen-Mess, Strat-Gewehr-Flamme-Mess, Strat-MonoTesla-Vor-W50-Mess
experiment:
---

**Was:** Klasse 2 (Modell), kein Spielcode. Der Abgleich vom 19.12. war nicht bestanden: Die Mittel je Plan stimmten, die Verteilung auf die Phasen nicht.

- **Restanalyse** (415 Wellen aus 5 Plänen, alle mit Wellenprotokoll):
  - Der Rest Spiel − Modell hängt an keinem Merkmal der Welle: Welle, Q, Potenzial, Turmzahl, Fronten, Boss, Welle nach dem Boss, alle |r| ≤ 0,10.
  - Auch die beste denkbare Funktion nur von Q erklärt viel weniger (Fehler 129 040) als das heutige Modell (29 524).
  - Eine LP-Gewichtung des Potenzials („die Zähen kommen durch“) hilft nicht (29 313 bis 46 409).
  - Klares Muster aber in der Mischung der Welle, in allen 5 Plänen gleich: **Spitter-Wellen** kosten im Spiel weniger als im Modell (MonoBolzen −16 je Welle gegen +9 ohne Spitter, Tesla −7,5 gegen −1). **Hog-Wellen** kosten mehr. **Viele Gegner und viel Elite** kosten weniger (Tesla r = −0,55 bzw. −0,60).
- **Ursache im Modellaufbau:** Das Modell nahm an, beim Durchbruch greife die ganze Welle mit vollem Schaden den Kern an. Zwei Annahmen fehlten:
  - Spitter bleiben im Fernkampfabstand stehen, im Feuer der Türme am Kern.
  - Am Angriffsring (12,5 m, Umfang etwa 80 m) haben nur begrenzt viele Gegner gleichzeitig Platz.
- **Neu im Simulator:**
  - `strategien.wellen_potenzial_teile` teilt das Potenzial in Nahkampf, Spitter und Stinger und zählt die Gegner.
  - `potenzial_aus_teilen` gewichtet je Gruppe (`KernAngriffSpitter`, `KernAngriffStinger`, Nahkampf = 1) und begrenzt die wirksamen Angreifer auf N0 · (1 − e^(−n/N0)) (`KernAngriffGedraenge` = N0).
  - `Lauf.kampf` und `eiche_durchbruch.py` rechnen beide damit. Die drei Werte werden mit der Kurve geeicht.

**Nachweis:**

- Probe vor dem Einbau (`kern_angreifer.py`, Scratchpad), jede Variante neu geeicht, Phasen außerhalb der Abgleich-Toleranz:

  | Variante | Fehler | Phasen außerhalb |
  |---|---|---|
  | heute | 29 524 | 20 von 31 |
  | nur Gruppe | 20 378 | 19 |
  | nur Gedränge | 19 601 | 12 |
  | beides | 15 689 | 12 |

- `eiche_durchbruch.py --je-turmart --schreiben`, danach ein zweiter Durchgang (15 436 → 15 420, nicht geschrieben, ausgereizt). Logs `E:\Modding\Logs\eiche_angreifer_1220*.txt`.
- Geschriebene Werte:
  - Spitter 0,47, Stinger 1,22, Gedränge 59 Angreifer
  - GrundQ 6,6, GrundP 2,66, Sprung 8,55, A 0,169, B 0,565, Breite 0,23, AltFront 1,0 (Grenze)
  - Mehrziel × Bolzen 0,92, Nobelisk 1,12, Tesla 0,94
  - Sicherung: `Archiv/strategie_annahmen_vor_eiche_durchbruch.json`
- Abgleich 20.12. 13:24 (`E:\Modding\Logs\abgleich_1220.txt`): weiter **nicht bestanden**, aber Phasen daneben 20 → 11 von 31.

  | Gruppe | Phasen daneben | Einzelwerte (Spiel/Modell) |
  |---|---|---|
  | Gewehr-Flamme | 3 → 0 | **bestanden** |
  | Gewehr-Tesla | 2 → 2 | P5 14/22, P6 13/27; vorher 14/34, 13/47 |
  | Gewehr-Nobelisk | 3 → 2 | P1 50/65, P4 66/48 |
  | MonoBolzen | 5 → 3 | P4 48/39; P5 229/194 und P6 347/393, P5+P6 zusammen 576/587 |
  | MonoTesla-Vor-W50 | 7 → 4 | P3 26/11, P4 33/17, P5 27/21, P7 65/82 |

**Offen (Rest nach diesem Schritt):**

- (Im Nachtrag unten widerlegt, kein Front-Effekt.) Wo eine neue Front öffnet (Normal W11 und W21), verliert das Spiel mehr als das Modell: MonoTesla P3/P4 +15/+16, Nobelisk P4 +18, MonoBolzen P4 +9. Spät verliert es weniger (Tesla P5/P6, MonoTesla P7). `DurchbruchAltFront` steht an der Grenze 1,0. Das spricht für eine Abdeckung der neuen Front, die nach dem Öffnen erst wächst; heute zählt sie nur nach der Bauwelle.
- MonoBolzen P5/P6: Das Spiel bricht eine Welle früher zusammen, die Summe stimmt. MonoBolzen und MonoTesla haben nur je 2 Läufe, ihre Streuung (halbe Spannweite aus 2 Läufen) ist unsicher. Der Abgleich sagt „nachmessen“.

**Nachtrag 20.12. nachmittags (Marius: „Frontöffnung analysieren“):**

- **Fehler gefunden und behoben:** Das Spiel protokolliert eine Welle erst, nachdem die erste Welle einer neuen Front gekürzt ist (`Wellenplaene.csv` aus `mGegner`).
  - Beim Nachspielen dieser Wellen halbierte `Lauf.kampf` die neue Front ein zweites Mal.
  - `eiche_durchbruch.py` kannte die Aufteilung auf die Fronten (`front_last`) gar nicht.
  - Jetzt bekommt `front_last` den Schalter `gekuerzt`: Die vorhandenen Gegner werden auf die Fronten verteilt (alte F/(F−1+Anteil), neue Anteil·F/(F−1+Anteil)).
  - `abgleich.py` und die Eichung rechnen gespielte Wellen damit. Zufallswellen werden wie bisher gekürzt.
- **Vermutung widerlegt:** Ein eigener Front-Effekt ist nicht zu sehen.
  - Rest je Welle nach Wellen seit Öffnung der jüngsten Front, über alle Pläne: erste Welle einer Front −6 (F1), −1,8 (F2), −1,2 (F3), danach ohne Richtung um 0.
  - Die Variante „Abdeckung der neuen Front wächst nach dem Öffnen“ bringt fast nichts (15 536 → 15 368). Sie wandert an die Grenzen (alt0 1, alt1 3).
  - Die Ausreißer in W11–20 (MonoTesla P3/P4) sind etwa 3 Punkte je Welle. Sie fallen nur auf, weil die Toleranz aus 2 Läufen geschätzt ist (±6/±9).
- **Neu geeicht mit der Korrektur:**
  - Fehler 15 567 → 15 505, zweiter Durchgang 15 498 (nicht geschrieben).
  - Werte: Spitter 0,50, Stinger 1,23, Gedränge 54, GrundQ 8,0, GrundP 2,50, Sprung 8,1, A 0,154, B 0,617, Breite 0,23.
  - Logs `E:\Modding\Logs\eiche_front_1220*.txt`.
- **Abgleich 20.12. 14:02** (`abgleich_1220b.txt`): nicht bestanden, 12 von 31 Phasen daneben.

  | Gruppe | Ergebnis |
  |---|---|
  | Gewehr-Flamme | besteht |
  | Gewehr-Tesla | 3 Phasen daneben, P4–P6 |
  | Gewehr-Nobelisk | 3 Phasen daneben, P1, P3, P4 |
  | MonoBolzen | 3 Phasen daneben, P4–P6 |
  | MonoTesla | 3 Phasen daneben, P3, P4, P7 |

  Simulation nachgezogen (rc 3, Modell nicht bestätigt).
- **Was bleibt:**
  - Spät (W26–35) verliert das Spiel weniger als das Modell (Tesla P5/P6, MonoTesla P7).
  - MonoBolzen bricht eine Welle früher zusammen.
  - Nobelisk W16 (erste Welle nach dem Boss) bleibt teurer.
  - Für MonoBolzen und MonoTesla verlangt der Abgleich weitere Läufe.
  - Neue Messläufe zählen aber erst, wenn über den Stinger-Spawn-Fix entschieden ist: Das Experiment-Fenster in `messungen.py` ist seit 19.12. 08:49 offen.

**Nachtrag 20.12. 14:30 (Marius: „Fix annehmen“, Stinger-Spawn):** Experiment-Fenster geschlossen, drei Läufe vom 19.12. zählen jetzt (Gewehr-Tesla, Gewehr-Flamme; Gewehr-Nobelisk 09:18 nicht). Neue Regel in `messungen.laeufe`: Ein Lauf endet vor der ersten Welle über `WELLE_HAENGT_S` = 600 s. Im Nobelisk-Lauf 19.12. 09:18 hing W1 1914 s mit 191 % Kernverlust: Ein Hog stand 14 m vor dem Kern, kein Turm sah ihn („Sicht verdeckt durch BP_ItemPickup_Spawnable_C“, liegende Beute). Mit dieser Welle sprang die Eichung auf Fehler 47 800 (verworfen, Annahmen aus `Archiv/` zurück). Ohne sie: Streuung neu, Eichung 475 Wellen Fehler 16 565 (geschrieben), Abgleich 12 von 31 daneben wie vorher, Simulation rc 3. Ursache im Spiel (Sichtprüfung `TDSichtFrei` wertet Beute als Hindernis) ist noch offen.
