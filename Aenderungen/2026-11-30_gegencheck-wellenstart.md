---
titel: Wellenstart wartet nicht mehr endlos, Zugangsprüfung urteilt genauer
typ: behoben
modi: einsatz, endlos, abwehr
sichtbar: nein
doku: nicht-noetig
simulation: nicht-noetig
tests: Fels-S8-Erkundung, KZ-1-Einsatz, KZ-4-Wegpruefung
experiment:
---

**Was:**
- **F3:** Das Warten auf geprüfte Fronten (`Gegner.FrontenWarteMax`) und auf den Netzumbau nach Klippensperren (`Gegner.KlippenWarteMax`) läuft je Welle höchstens einmal (`mFrontenWarteFertig`, `mKlippenWarteFertig`). Hielt danach die Zugangsprüfung, begann das Warten im nächsten Bild von vorn, und die Frist der Zugangsprüfung lief nie ab.
- **L14:** Stößt die Wegsuche an die Knotengrenze (`Wege.SuchKnoten`) und endet der Teilweg mehr als `KernZugang.SuchgrenzeNah` (100 m) vor dem Kern, gilt er nicht als Sperre (`NetzNichtBereit`, „Suchgrenze“). Ein echter geschlossener Ring am Kern erreicht die Grenze ebenfalls (die Suche läuft das ganze Außenfeld ab), sein Teilweg endet aber am Ring – das zeigte der erste Nachtest (KZ-1-Einsatz rot mit der Regel ohne Abstand). Eine ungeprüfte Front wird schon je Front entschärft, damit eine echte Sperre an einer geprüften Front nicht verdeckt wird.
- **L16:** Findet die Prüfung vor der Welle einen vollen Weg, wird eine bisher ungeprüfte Front geprüft (Weglänge geschrieben).

**Warum:** Gegencheck 0.14 (F3 aus dem Code gelesen; dieselbe Lage wie GitHub #2). Die Regel bleibt: Ein erkannter Bau hält den Start ohne Frist, alles andere höchstens kurz.

**Stand:** gebaut und im Spiel gelaufen (01.12.2026, `Testberichte/2026-12-01_0829_Release.md`): `KZ-1-Einsatz` bis `KZ-6-Bohrung`, `Labyrinth`, `Flieger` und die Bohrungspläne grün. `Fels-S8-Erkundung` rot, aber nicht durch diese Änderung: Das Netz der Kernplatz-Plattform reichte nicht bis zum Kern (Teilweg endet 17 m davor, „Netz nach 120 s“, danach 0 von 4 Fronten). Das trat in 2 von 6 Fels-S8-Bauten des Laufs auf (in `Flieger` half ein späterer Neuversuch), am 30.11. in 0 von 6. Das ist der bekannte Befund D (Fahrplan 0.14, Messung 27.11.: 4 von 12 Starts ohne Anbindung, die Rampen verbinden nicht), Ursache weiter offen. Ein Plan, der einen Stand mit gehaltenem Start lädt, fehlt noch.

**Changelog EN:** – (steht im Zettel `2026-11-29_feste-fronten-ersatz.md`)

**Changelog DE:** –
