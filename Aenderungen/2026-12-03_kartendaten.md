---
titel: Kartendaten mit statischer Prüfung (Grundlage Karten-Modus)
typ: intern
modi: karten
sichtbar: nein
doku: nein
simulation: nicht-noetig
tests: keine
experiment:
---

**Was:** Fahrplan 0.15, Schritt K2. Karten für den Spielmodus 4 „Karten“ haben eine einzige Quelle: `Karten/<Id>.json`. `Scripts/erzeuge_karten.py` prüft jede Karte statisch und erzeugt daraus `Source/FicsitTD/Private/TDKarten.inl`. Diese Tabelle liest der Code über `TDKarten::` (`Public/TDKarten.h`, `Private/TDKarten.cpp`). `pruefe_mod.py` ruft den Generator bei jedem Build auf. Ist eine Karte fehlerhaft, bricht der Build ab.

Raster: `.` Weg, `#` Block, `T` Turmplatz, `K` Kernfeld, Leerzeichen Gelände, Großbuchstabe Eingang. Eine Zelle ist 8 m groß. `W` (Wegfeld) wird abgelehnt, solange Wegfelder zurückgestellt sind (Entscheidung 03.12.).

Geprüft wird:
- Pflichtfelder, beide Sprachen für Name und Beschreibung, Id gleich Dateiname.
- Raster rechteckig, nur bekannte Zeichen, Eingänge erklärt und im Raster, einer davon ab Welle 1.
- Kernfeld als volles Rechteck von mindestens 4 × 4.
- Der ganze Weg hängt am Kernfeld.
- Der Weg ist ein Baum: keine Schleife (keine von Weg eingeschlossene Zelle) und keine Sackgasse (jedes Wegende ist ein Eingang).
- Der Weg liegt nur an Eingängen am Rand oder am Gelände.
- Bei Wegbreite 1 gibt es kein 2 × 2 aus Weg außerhalb des Kernfelds.
- Jeder Turmplatz grenzt an den Weg. Spielkarten haben mindestens 8 Plätze, und die Herausforderung „maxPlaetze“ liegt unter der Zahl der Plätze.
- Bandbrücken der Probe verlaufen gerade von Block zu Block über Weg.

Die erste Karte ist `Probe` (nur Entwicklermodus, ohne Ort) für `/td karte vorschau` aus K3. Sie hat 14 × 10 Zellen, 22 Plätze, 240 m Weg, die engste Kurve und eine Bandbrücke.

**Selbsttest:** `python Scripts\erzeuge_karten.py --selbsttest`. Jede Karte in `Tests/Karten-kaputt` trägt `_erwartet` und muss genau an diesem Fehler scheitern: Schleife, Platz ohne Weg, fehlendes EN, Raster nicht rechteckig, Sackgasse, Kernfeld zu klein, Weg offen, Wegfeld. Am 03.12. scheitert jede genau an ihrem einen Fehler. Die gemeinsame Grundkarte besteht die Prüfung ohne Fehler. `--pruefen` vergleicht nur. Ein zweiter Lauf erzeugt die `.inl` bytegleich.

**Grenzen:** Ob ein Weg im Spiel begehbar ist (Navigationsnetz, Kurven, Flughöhe), zeigt erst die Probe in K3. Die statische Prüfung kennt nur das Raster.

**Stand:** T0, gebaut (siehe Pipeline-Bericht), im Spiel noch nicht genutzt. Spieler sehen davon nichts, bis K3/K4 die Karten bauen.
