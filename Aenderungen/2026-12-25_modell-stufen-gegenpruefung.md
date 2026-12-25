---
titel: Simulator - Modell auf Hart und Albtraum geprüft, Kreuzprüfung unabhängig vom Startwert
typ: intern
modi: einsatz
sichtbar: nein
doku: nicht-noetig
simulation: ja
tests: Strat-Gewehr-Tesla-Mess, Strat-Gewehr-Nobelisk-Mess, Strat-Breit-Mess, Strat-Gewehr-Nobelisk-Hart-Mess, Strat-Gewehr-Nobelisk-Albtraum-Mess, Strat-Gewehr-Flamme-Hart-Mess
experiment:
---

**Was:** Nur Werkzeuge und Messpläne, kein Spielcode, keine Balance-Werte. Anlass: Das Modell unterschätzte am 24.12. die Wellen 4–7, der Abgleich war nicht bestanden.

**Ergebnis:** Der Modellstand vom 21.12. bleibt unverändert (`strategie_annahmen.json`, `fehlerband_kreuz.json` ohne Änderung). Das Gegnerleben 1,5 / 1,5 / 1,6 trifft auf allen Stufen das Ziel:

| Einsatz | Simulation (25.12. 09:31) | mit Fehlerband | Ziel |
|---|---|---|---|
| Normal | 44 % | 42–47 % | 50 % ±10 |
| Hart | 34 % | 28–37 % | 35 % ±10 |
| Albtraum | 20 % | 17–22 % | 20 % ±10 |

**Abgleich 25.12. 09:31 formal nicht bestanden** (28 Läufe): Drei von vier Hebelproben passen. Gewehr+Nobelisk W1–15 liegt einen Punkt über der Toleranz (Spiel +91, Modell +55, erlaubt ±35). `sim_alle_modi.py` deshalb Exit 3.

**Messungen im Spiel (25.12.):**
- `2026-12-25_0751_Balance-Kontrolle` und `2026-12-25_0810_Balance-Breit` (Normal): bestanden. Der große Fehler in W4–7 beim Breit-Plan war Streuung (24.12. Kernverlust 95, 25.12. 53, Modell 52).
- `2026-12-25_0927_Balance-Stufen` (neu, Hart und Albtraum, 58 min): Messung vollständig, ein Prüffehler (siehe unten).
- Bis dahin war das Modell nur auf Normal geeicht und geprüft.

Kernverlust über 15 Wellen, Spiel / Modellstand vom 21.12. (diese Läufe steckten in keiner Eichung):

| Lauf | W1–15 | W16–30 |
|---|---|---|
| Gewehr+Nobelisk Hart | 355 / 392 | 332 / 367 |
| Gewehr+Flamme Hart | 306 / 299 | 211 / 233 |
| Gewehr+Nobelisk Albtraum | 501 / 436 | 537 / 421 |

Auf Albtraum kostet das Spiel in diesem einen Lauf 13 bis 22 % mehr als das Modell. Albtraum ist also eher etwas schwerer als 20 %.

**Geprüfte und nicht übernommene Änderungen** (Regel vor der Messung aufgeschrieben, `E:\Modding\Logs\eichung_1225\REGEL_vor_Messung_Stufen.md`):

| Modellstand | Normal, Kreuzprüfung u je Plan | Hart/Albtraum, Fehler | Siege Hart laut Modell |
|---|---|---|---|
| Stand 21.12. (bleibt) | – | **12,7 %** | 36 % |
| derselbe, neu geeicht mit den Läufen vom 24./25.12. | 13,2 % | 19,0 % | 16 % |
| mit gemessener Trefferquote der Bolzen | 11,2 % | 22,5 % | 12 % |

- Mit den Stufenläufen in der Eichung: alte Form u 15,3 %, mit Trefferquote 17,7 %. Beide schlechter als der Stand vom 21.12. an ungesehenen Läufen (8, 9 und 13 %).
- Das Modell mit Trefferquote hätte den Abgleich auf Normal bestanden. Es wurde nicht genommen, weil es auf Hart am weitesten daneben liegt.
- Befund aus der Turmbilanz, unabhängig vom Modell: Bolzen fliegen, und mehrere Türme feuern auf dasselbe Ziel. Stirbt es, sind die Bolzen in der Luft verloren. Ein Turm trifft mit jedem Schuss, fünf Türme gegen Hogs in W4–6 mit 63 bis 82 %.

**Werkzeuge:**
- `eiche_durchbruch.py --kreuz` sucht jetzt von allen festen Starts. Vorher begann die Suche nur beim aktuellen Stand; dasselbe Modell bekam je nach Startwert 10,2 oder 13,2 %.
- Neue Suche `suche_schnell` (Sekunden statt über 20 min), gleiches Fehlermaß. `--durchlass` nutzt weiter die alte Suche.
- Nachspiel und Fronten rechnen mit der Stufe des Laufs. `Strat-Breit` und die Stufenläufe gehören zu den Eichplänen.
- `erzeuge_messplaene.py`: Pläne `<Plan>-<Stufe>-Mess` und Paket `Balance-Stufen` (58 min).
- `eiche_bolzentreffer.py` und `strategien.bolzen_treffer`: abgelehnt, ohne Einträge `BolzenFehl*` unwirksam.

**Nebenfund, behoben:** Im Albtraum-Lauf (Fels-S8, Front 1 Nordwesten) lagen vier Gegner im Wasser, rund 75 m unter ihrer Kolonne (drei Hogs in W1, W4 und W5, ein Spitter in W28). Ursache: Spawn unter der Landschaft, siehe `2026-12-25_spawn-unter-gelaende.md`. Das Sicherheitsnetz versetzte sie. Einzelne Versetzungen gab es schon in sieben Berichten seit dem 13.12., dort ist die Ursache nicht geprüft.
