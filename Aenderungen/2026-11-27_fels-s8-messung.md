---
titel: Messzeile und Messplan für das Netz um die Kernplattform (Fels-S8)
typ: intern
modi: einsatz, endlos
sichtbar: nein
doku: nicht-noetig
simulation: nicht-noetig
tests: Fels-S8-Netz
experiment:
---

**Was (nur Messung, kein geändertes Verhalten):**
- `WarteNetzFuerEinsatz` schreibt alle 2 s, solange kein voller Weg aus 100 m zum Kern führt, eine Zeile „Kernplatz Netz-Messung nach N s“: Punkte auf dem Netz, ob das Netz umbaut, offene Aufträge, und je Richtung „voll“, „Teilweg, endet X m vor dem Kern“ oder „kein Weg“.
- Plan `Fels-S8-Netz`: neues Spiel in der Felsenwüste, wartet auf den Start des Einsatzes und prüft, ob die Plattform ohne Neuaufbau des Netzes verbunden war. Paket `Fels-S8-Messung`: derselbe Plan sechsmal in einem Spielstart.

**Warum:** Befund D aus Testfenster 5 (Marius 27.11.: „im nächsten Fenster messen“). Auf Fels-S8 ist das Netz um die Kernplattform manchmal nach 60 s nicht verbunden, zuletzt in zwei von zwei Release-Läufen, am 24.11. in zwei von drei. Die Ursache ist offen; bekannt ist nur, dass die Wegsuche 17 m vor dem Kern endet.

**Erste Messung (27.11.2026, Paket `Fenster-6`, sechs Starts):** zwei von sechs ohne Anbindung. In beiden blieb die Plattform die ganzen 120 s unverbunden: Aus allen acht Richtungen endet der Weg 17 m vor dem Kern (zwei Richtungen 72 und 83 m). Das Netz baut bis Sekunde 38 um (346 Aufträge beim ersten Blick), danach ruht es, und das Neu-Erzeugen alle 20 s ändert nichts. Die Plattform ist in allen sechs Starts gleich gebaut (dieselbe Zeile „Kernplatz Fels-S8 gebaut“). Nach 120 s startet der Einsatz trotzdem, mit ungeprüften Fronten und der Warnung „nur noch einen Teilweg“. Für Spieler heißt das: zwei Minuten Wartezeit und danach Fronten ohne geprüften Weg. Meine Zwischenmeldung, die Warnung komme nur aus dem Testplan `Sperren091`, war falsch.

**Zweite Messrunde (27.11.2026, Paket `Fels-S8-Messung`, sechs Starts):** wieder zwei von sechs ohne Anbindung. In beiden liegt der Kern auf dem Netz (Höhe +0,0 m), die Plattform hat also oben ein eigenes Netz. Die Wege von außen enden 17 m vor dem Kern auf Höhe −1,8 m, also am Boden unter der Plattform. Die Rampen verbinden die beiden Ebenen in diesen Starts nicht, das Netz am Boden läuft unter den Fundamenten durch. Beim ersten Blick (16 s) stehen 346 bis 354 Aufträge für den Netzumbau an. Mit dem Startort des Spielers hängt es nicht zusammen (rot bei 140 m und bei 391 m vom Startgebiet).

**Offen:** warum die Rampen in diesen Starts im Netz fehlen. Nächster Schritt: beim Bau der Plattform festhalten, wie viele Netz-Aufträge anstehen, und prüfen, ob Rampen und Fundamente im Navigations-Octree stehen; als Korrektur kommen in Frage, die Plattform erst zu bauen, wenn das Netz ruht, oder die Bauteile nach dem Bau ausdrücklich im Octree zu aktualisieren. Marius entscheidet.

**Stand:** gebaut und gelaufen (27.11.2026, Bericht `Satisfactory\Testberichte\2026-11-27_Testfenster-6.md`): zwölf Starts, vier ohne Anbindung. Die Messung steht, die Ursache nicht.

**Changelog EN:** –

**Changelog DE:** –
