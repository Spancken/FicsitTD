---
titel: Release-Prozess mit mehreren Themen und Koop in G2, Mod-Beschreibung und Tester-Anleitung auf 0.14
typ: geaendert
modi: alle
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Grundtest
experiment:
---

**Was:**
- **U13:** `Notizen/Release-Prozess.md`: Ein Minor-Release darf mehrere Themen haben, wenn jedes eigene Pläne in G2 hat. `Tools/Pipeline.ps1` führt ab Stufe Voll den Koop-Lauf (`Teste-Koop.ps1 -Paket Koop`) als G2-Schritt aus.
- **L22:** Beschreibung in `FicsitTD.uplugin` ohne „alpha“, mit Einzel- und Koop-Spiel.
- **U12:** `Doku/Release/Tester-Anleitung.md` auf 0.14 (Abschnitt „Neu in 0.14“, Koop in Voraussetzungen und bekannten Problemen).

**Warum:** Gegencheck 0.14 U12, U13, L22. Marius 01.12.: Regel ändern statt Ausnahme, Beschreibung ohne „alpha“.

**Stand:** geschrieben (01.12.2026). Die Pipeline mit Koop-Schritt ist nicht gelaufen.

**Changelog EN:** Changed: the mod description now names single-player and co-op with a host.

**Changelog DE:** Geändert: Die Mod-Beschreibung nennt Einzelspiel und Koop mit Host.
