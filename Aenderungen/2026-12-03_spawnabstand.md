---
titel: Gegner erscheinen nicht mehr in oder auf anderen Gegnern
typ: behoben
modi: alle
sichtbar: nein
doku: ja
simulation: nicht-noetig
tests: Flieger, BautenP2, Flieger-Spawn-Gegenprobe, Fels-S8-Erkundung, Fronten-Fels-S8
experiment:
---

**Was:** Ein Spawnpunkt braucht Abstand zu jedem lebenden Wellengegner: Die Kapsel des neuen Gegners darf keine andere Kapsel berühren, dazu kommt eine Lücke von `Wellen.SpawnLuecke` (0,5 m, 0 = aus wie bis 0.14). Findet die Suche in zehn Versuchen keinen freien Punkt, weicht der Gegner nicht mehr an den Startpunkt der Front aus (dort steht es am dichtesten). Stattdessen wartet der Nachschub einen Takt (0,25 s) und versucht es erneut. Nach `Wellen.SpawnWarteMax` (10 s) erscheint er trotzdem. Das wird als Hilfe „Spawn im Gedränge“ gezählt, Ziel 0.

Am Wellenende steht im Log die Zeile „Spawnabstand Welle N: … verworfen, …-mal gewartet (längste Wartezeit … s), … im Gedränge gespawnt“. Jeder Gegner, der doch im Gedränge erscheint, bekommt eine eigene Zeile „Spawnabstand: … im Gedraenge gespawnt bei … neben …“.

**Warum:** Fahrplan 0.15, Schritt V1. Der Plan `Flieger` meldete auf Fels-S8 am 02.12. in einem von drei Läufen „Festgefahren versetzt 1“ (Gegenprobe `FliegerGegenprobe`, Log `FactoryGame-backup-2026.12.02-08.58.14.log`, 08:53:41 UTC). Bisher galt die Felssäule am Startpunkt der Nordwest-Front als Ursache. Die Diagnose des Gegnerhirns sagt etwas anderes:

- Ein Alpha-Spitter (`Char_SpitterForestRedAlpha_C`, Kapsel 110 cm) stand 4,9 m vom Startpunkt der Front 1 entfernt.
- Rest 339 von 353 m, 48 s im Stau hinter einem Nuklear-Hog, „steckt JA in Char_NuclearHog_C/CollisionCylinder, 1.04 m über Fuß“, „Boden begehbar NEIN“.
- Vorn kein Felsen, sondern der Hog.

Der Spitter war also in oder auf dem Hog erschienen. `SpawneGruppe` prüfte Wasser, Höhe, Klippen und den vollen Weg zur Front, aber nie die schon gespawnten Gegner. `AdjustIfPossibleButAlwaysSpawn` stellt einen Gegner im Zweifel in den anderen hinein. In Welle 45 kommen 117 Gegner, bis 20 je Sekunde an einer Front.

**Grenzen:**
- Belegt ist ein Fall mit Diagnosezeile. Die übrigen Festgefahrenen vom 02.12. (`Release` 08:30, Nachlauf, `ReleaseLang` 2-mal) stehen in Logs, die schon überschrieben sind. Ob sie dieselbe Ursache haben, zeigt erst das Testfenster.
- Geprüft wird gegen Wellengegner (`mGegner`), nicht gegen Wildtiere oder Spieler.
- Die Kapsel der Klasse kommt aus dem Klassen-Standardobjekt. Elite und Boss sind nur im Modell größer, nicht in der Kapsel.

**Stand:** Testfenster 1 (03.12., Bericht `2026-12-03_1609_Fenster-015-1.md`): wirkt. In `Flieger` (3-mal) und `BautenP2` (3-mal) wurden je Welle bis 22 Punkte im Gedränge verworfen, 0 Gegner im Gedränge gespawnt; die Gegenprobe zeigt 6. Die zwei Flieger-Läufe aus V1 und alle drei `BautenP2` ohne Festgefahrene. Restfälle mit anderer Ursache: Pfeilerfuß an der Front Nordwest (`2026-12-03_klippenfuss.md`) und ein Elite-Stinger im Bewuchs (Release-`Flieger`). Die Prüfung „kein Gegner im Gedränge“ war im Plan falsch angelegt (`max` 0 ohne `min` 0, der Standard ist `min` 1) und meldete deshalb Fehler; seit 03.12. abends korrigiert.

Ursprünglicher Prüfplan:
- `Flieger` und `BautenP2` je dreimal mit 0 Festgefahrenen und ohne „im Gedraenge gespawnt bei“.
- Dazu `Fels-S8-Erkundung` und `Fronten-Fels-S8`.
- Die Gegenprobe `Flieger-Spawn-Gegenprobe` (Lücke 0) muss mindestens einen Gegner im Gedränge zeigen.

**Changelog EN:** Enemies no longer spawn inside or on top of each other at a busy front start (one enemy got stuck on Rocky Desert north-west).

**Changelog DE:** Gegner erscheinen an einem vollen Frontstart nicht mehr in- oder aufeinander (ein Gegner blieb in der Felsenwüste im Nordwesten hängen).
