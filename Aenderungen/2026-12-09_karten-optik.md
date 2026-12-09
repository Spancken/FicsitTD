---
titel: Karten – Asphalt, Beton, Riffelblech-Plätze und Torbögen
typ: neu
modi: karten
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Karte-Start-Serpentine, Karte-Start-Gabelung, Karte-Start-Spirale, Karte-Laden, Karte-Plaetze, Karte-Forschung, Karte-Flieger
experiment:
---

**Was:** Fahrplan 0.15, Schritt K10, Teil Optik (Marius 09.12. per Auswahldialog: „Riffelblech + Torbogen“). Die Karte baut ihre Fundamente nicht mehr überall aus dem FICSIT-Fundament:

- **oberste Lage je Zellart:** Weg Asphalt (`Build_Foundation_Asphalt_8x4`), Blöcke Beton (`Build_Foundation_Concrete_8x4`), Turmplätze Riffelblech (`Build_Foundation_Metal_8x4`), Kernfeld polierter Beton (`Build_Foundation_ConcretePolished_8x4`). Darunter, bis zum Boden, Beton. Die vier Platzlampen im Baumodus bleiben.
- **Torbogen an jedem Eingang am Kartenrand:** ein 1-m-Betonfundament als Sturz über der Eingangszelle (Oberkante auf Blockhöhe, darunter 4 m frei wie unter einer Bandbrücke) und drei Betonmauern (`Build_Wall_Concrete_8x4`) auf Sturz und Nachbarblöcken, bündig mit der Kartenkante. Der Weg bleibt offen, Sturz und Mauern liegen in den Null-Bereichen über Weg und Blöcken.
- **Abriss:** Auch die Mauern der Torbögen lassen sich im Kartengebiet nicht abreißen (wie die Fundamente).
- Fehlt im Spiel eine Klasse, baut die Karte mit dem FICSIT-Fundament bzw. der FICSIT-Mauer weiter und schreibt eine Warnung.

**Warum:** Konzept Karten-Modus 3.4: nur Spielmaterial, der Platz soll sofort erkennbar sein, die Gegner sollen nicht aus dem Nichts kommen. Bisher war die ganze Karte eine einheitliche FICSIT-Fläche.

**Tests:**
- `Karte-Start-*` (erweitert, erzeugt mit `Tests/erzeuge_karten_optik.py`): Feld `Torboegen` = Zahl der Eingänge am Rand (Serpentine 1, Gabelung 2, Spirale 1), `TorMauern` (3/6/3), Logzeile „Optik: Weg Build_Foundation_Asphalt_8x4_C, Bloecke …“ ohne Ersatz, Fotos „Eingang“ und „Plaetze“ je Karte.
- Paket `Karten-Optik` (neu): Karten-Modus-Pläne und `Karte-Flieger` (Flieger starten am Torbogen vorbei).

**Ergebnis 09.12.:** Build grün, Paket `Karten-Optik` (`Testberichte/2026-12-09_0634_Karten-Optik.md`) **7/7 Pläne grün**, keine Warnungen, Bildrate im Mittel 103. Torbögen 1/2/1 mit 3/6/3 Mauern, alle vier Fundamentklassen ohne Ersatz geladen. `Karte-Flieger` grün (Vögel und Manta starten am Torbogen vorbei), `Karte-Laden` grün (nichts doppelt gebaut). Fotos je Karte: „Oben“ zeigt Asphaltweg, helle Betonblöcke, dunkle Riffelblech-Plätze und das polierte Kernfeld klar getrennt; „Eingang“ zeigt die Öffnung in der Betonmauer an der Kartenkante.

**Offen:**
- Optik-Abnahme durch Marius (G4); Warnstreifen-Decals nur, falls die Plätze nicht deutlich genug sind.
- Budgetfaktor und Herausforderung je Karte erst nach Spur S (Marius 09.12.: „Erst Spur S abschließen“).

**Changelog EN:** Maps: roads are asphalt, blocks concrete, turret slots grip metal and the core field polished concrete; every entrance has a concrete gate.

**Changelog DE:** Karten: Weg aus Asphalt, Blöcke aus Beton, Turmplätze aus Riffelblech, Kernfeld aus poliertem Beton; jeder Eingang hat einen Torbogen aus Beton.
