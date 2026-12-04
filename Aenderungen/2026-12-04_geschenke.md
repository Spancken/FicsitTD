---
titel: FICSMAS-Geschenke halten Gegner nicht mehr auf
typ: behoben
modi: alle
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: BautenP2, Endlos-Lang
experiment:
---

**Was:** `GiftBundle` steht jetzt in der Liste der Weltobjekte am Weg (`TDWaveSubsystem.cpp`, neben Erz, Steinknoten, Krabbennestern, Nuss- und Beerenbüschen). Die Geschenkbündel stehen damit als Sperrfläche im Netz, und Wellengegner laufen hindurch, wenn sie eins streifen (`Gegner.HindernisseDurchlaufen`). Das Geschenk bleibt liegen und lässt sich weiter einsammeln.

**Warum:** Testfenster 2, BautenP2 im zweiten Lauf, W5 und W6: Zwei Hogs hingen bei -259504, -124705 an `BP_GiftBundle_C/SM_Gift_01`. Das ist ein Geschenk aus dem FICSMAS-Ereignis des Spiels, das im Dezember in der Welt liegt. Marius hat am 03.12. abends entschieden: Die Gegner laufen durch, die Geschenke bleiben.

**Grenzen:**
- Erfasst ist nur `BP_GiftBundle_C`, das im Log aufgetaucht ist.
- Andere Ereignis-Objekte (z. B. Geschenkbäume) sind nicht geprüft.
- Wie alle Weltobjekte gilt das nur bis 400 m um den Kern (`Gegner.HindernisRadius`).

**Stand:** Gebaut am 04.12. (T0), im Spiel noch nicht getestet. Ob die Geschenke erfasst sind, zeigt die Logzeile „Hindernisse: … Weltobjekte“.

**Changelog EN:** Enemies no longer get stuck on FICSMAS gifts lying in the world; the gifts stay and can still be picked up.

**Changelog DE:** Gegner bleiben nicht mehr an FICSMAS-Geschenken in der Welt hängen; die Geschenke bleiben liegen und lassen sich weiter einsammeln.
