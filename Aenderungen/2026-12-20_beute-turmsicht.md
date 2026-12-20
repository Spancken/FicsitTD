---
titel: Liegende Beute nimmt Türmen nicht mehr die Sicht
typ: behoben
modi: alle
sichtbar: ja
doku: nicht-noetig
simulation: nicht-noetig
tests: Karte-Pruefstand-Serpentine, Karte-Pruefstand-Gabelung, Karte-Pruefstand-Spirale, Grundtest, Flieger
experiment:
---

**Was:** Die Sichtprüfung der Türme (`TDSichtFrei` in `TDTurretBase.cpp`) übergeht jetzt liegende Gegenstände (`AFGItemPickup`), so wie schon Kreaturen und Logistik.

**Warum:** Getötete Gegner lassen Beute fallen (`TDLaufProtokoll`, `AFGItemPickup_Spawnable`). Diese Gegenstände galten bisher als Hindernis.
- Im Messlauf Gewehr-Nobelisk am 19.12. um 09:18 stand ein Hog 14 m vor dem Kern. Der Bolzenturm meldete 377 Mal „kein Ziel … Sicht verdeckt durch BP_ItemPickup_Spawnable_C“.
- Welle 1 lief deshalb 1914 s und kostete 191 % Kern.
- Kürzer kam es seit dem 18.12. in fast jedem Log vor, 3 bis 9 Meldungen je Lauf.
- Für Eichung und Abgleich endet ein solcher Lauf vor der hängenden Welle (`messungen.WELLE_HAENGT_S`, Zettel `2026-12-20_modell-kern-angreifer.md`).

**Nachweis:** Paket `Testpaket-Karten`. Grün heißt: alle Pläne bestanden und keine Zeile „Sicht verdeckt durch BP_ItemPickup“ im Log.

**Changelog EN:** Loot dropped by killed enemies no longer blocks a turret's line of sight. Before, an enemy standing behind loot near the core could go unseen for a whole wave.

**Changelog DE:** Beute getöteter Gegner nimmt Türmen nicht mehr die Sicht. Vorher konnte ein Gegner hinter liegender Beute am Kern eine ganze Welle lang unbemerkt bleiben.
