---
titel: Wegvorschau zeigt nur die angekündigten Fronten
typ: geaendert
modi: einsatz, endlos
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Koop-E4-Host, Koop-E4-Client, Fels-S8-Erkundung
experiment:
---

**Was:**
- Die Wegvorschau („Wegvorschau an“ im Kern-Menü, `/td kern wege`) zeigt nur noch die Fronten der nächsten Welle. Bisher kam die Front dazu, die erst später aufgeht, mit dem Zusatz „kommt später“. Eine neue Front sagt der Mod in der Bauphase davor an; ab dann steht sie auch in der Vorschau.
- Die Vorschau trägt bei einem Teilweg dessen Länge nicht mehr als Weg der Front ein. Nur ein voller Weg setzt die Länge. Bisher machte die Vorschau eine ungeprüfte Front damit zur geprüften, für Frontwahl, Zugangsprüfung und Spielstand (gehört zu GitHub #2, Zettel `2026-11-29_feste-fronten-ersatz.md`).

**Warum:** Live-Test zu zweit (27./28.11.2026), Marius: „Man sollte nur Wege in der Vorschau sehen, die auch angekündigt sind.“ Der zweite Punkt fiel beim Lesen des Codes für GitHub #2 auf.

**Stand:** gebaut und im Spiel gelaufen (30.11.2026): `Koop-E4-Host` 35 OK, `Koop-E4-Client` 53 OK, 0 Fehler (`Testberichte/2026-11-30_Koop-E4/`); der Mitspieler bekommt vom Server zwei Wege (Nordwesten, Südosten), keinen mit „kommt später“. `Fels-S8-Erkundung` grün. **Nicht nachgesehen:** die Vorschau in der Bauphase direkt vor einer Welle, in der eine neue Front aufgeht (die Front muss dann schon in der Vorschau stehen).

**Changelog EN:** Changed: the path preview only shows the fronts of the next wave, not fronts that open later.

**Changelog DE:** Geändert: Die Wegvorschau zeigt nur die Fronten der nächsten Welle, nicht die, die erst später dazukommen.
