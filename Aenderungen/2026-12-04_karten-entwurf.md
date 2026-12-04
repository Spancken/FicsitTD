---
titel: Drei Startkarten als Daten (Serpentine, Gabelung, Spirale), Entwurf abgenommen
typ: intern
modi: karten
sichtbar: nein
doku: nein
simulation: nicht-noetig
tests: keine
experiment:
---

**Was:** Neu sind `Karten/Serpentine.json`, `Karten/Gabelung.json` und `Karten/Spirale.json`. Erzeugt werden sie mit `Scripts/entwerfe_karten.py`: Die Wege sind als Linien angegeben, Blöcke liegen rundherum, Turmplätze schachbrettartig auf den Blöcken, die an Weg oder Kernfeld grenzen. Daraus erzeugt `erzeuge_karten.py` die `TDKarten.inl`. Alle drei bestehen die statische Prüfung.

| Karte | Raster | Weg | Plätze | Eingänge | Werkhof | Herausforderung |
|---|---|---|---|---|---|---|
| Serpentine (leicht) | 18 × 12 | 424 m, drei Schleifen | 42 | S ab W1 | Süd | höchstens 12 Plätze |
| Gabelung (mittel) | 20 × 12 | 216 m und 224 m, treffen sich vor dem Kern | 41 | S ab W1, N ab W11 | Süd | höchstens 14 Plätze |
| Spirale (schwer) | 12 × 12 | 312 m, eine Runde um das Kernfeld, dann hinein | 40 | S ab W1 | Ost | höchstens 10 Plätze |

**Warum:** Marius hat am 04.12. entschieden, erst die Karten zu zeichnen, dann die Orte zu suchen (K4), dann den Modus zu bauen (K5). Der erste Entwurf der Spirale lief zweimal um das Kernfeld (584 m, 51 Plätze). Weil ein langer Weg eine Karte leichter macht, hat Marius die Fassung mit einer Runde gewählt. Schwer bleibt sie durch die inneren Plätze, die nur über den Weg hinweg zu beliefern sind.

**Offen:**
- Alle drei Karten sind vorerst `nurEntwickler` und ohne `ort`. Die Orte kommen aus K4.
- Budgetfaktor 1,0 als Platzhalter, festgelegt erst nach Simulator-Abgleich (K10).
- Optik (Asphalt, Beton, Platz-Markierung) kommt in K10.
- Gelten weiter: Kehren um eine Blockreihe (Entscheidung Marius 04.12.), Kernfeld 4 × 4.

**Stand:** Daten erzeugt am 04.12., statische Prüfung grün. Im Spiel nicht gebaut.
