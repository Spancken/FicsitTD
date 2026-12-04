---
titel: Offene Bonuswahl als eigenes Feld im Kern-Menü, Kern-Schild bei später Wahl
typ: behoben
modi: alle
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Bonus-Schild-Spaet, Bonus-Kern-Schild, Fenster-im-Bild
experiment:
---

**Was:**
- Die offene Bonuswahl steht im Kern-Menü als eigenes Feld unter der Kopfzeile: Titel „Bonus nach Welle N – wähle eine Karte“ (dazu die Zahl weiterer offener Wahlen), drei Karten wie im Bonusfenster (Plakette COUPONS/KERN/AUSBAU, Name, Erklärung). Vorher waren es drei orange Knöpfe in der Aktionsleiste.
- Die Aktionsleiste ist eine umbrechende Leiste (`UWrapBox`) statt einer festen Zeile.
- Ein Kern-Schild zählt bis zur nächsten Bosswelle ab max(Angebotswelle, aktuelle Welle) (`TDSchildBisWelle` in `TDEinsatz.cpp`), im Kartennamen und bei der Wahl.
- Neuer Testplan `Bonus-Schild-Spaet`: Angebot W10 offen lassen, springen vor W21, Kern-Menü öffnen (alle Knöpfe im Bild, Foto), Schild wählen, Schild bis W30.

**Warum:** Marius' Bild aus Testfenster 3 (04.12.), Kern-Menü vor W21 mit offener Wahl: Die Leiste lief rechts aus dem Kern-Menü („Mod unterstützen (Ko-fi)“ halb draußen), und die drei Karten sahen wie aktive Boni aus. Marius hat entschieden: eigenes Feld. Dabei gefunden: Offene Wahlen sammeln sich, die älteste steht vorn. Ein Schild aus dem Angebot von W10 hieß vor W21 „bis Welle 20“ und hätte nichts mehr bewirkt. `Fenster-im-Bild` hat das nicht gefunden, weil dort keine Wahl offen ist.

**Stand:** Code am 04.12. geschrieben, noch nicht gebaut (Testfenster 3 läuft). Bauen, dann `Bonus-Schild-Spaet` und `Bonus-Kern-Schild` im nächsten Fenster.

**Changelog EN:** An open bonus choice now has its own panel in the Core Menu with all three cards explained, and the button bar wraps instead of running off the window. A Core Shield picked from an older offer now lasts until the next boss wave from the moment you pick it.

**Changelog DE:** Eine offene Bonuswahl hat im Kern-Menü ein eigenes Feld mit allen drei Karten und ihrer Erklärung; die Knopfleiste bricht um, statt aus dem Fenster zu laufen. Ein Kern-Schild aus einem älteren Angebot gilt jetzt ab der Wahl bis zur nächsten Bosswelle.
