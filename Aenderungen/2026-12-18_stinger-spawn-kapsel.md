---
titel: Spawnpunkt nur mit Platz für die echte Kapsel (Stinger steckt im Fels, B16)
typ: behoben
modi: alle
sichtbar: nein
doku: nicht-noetig
simulation: nicht-noetig
tests: Stinger-Spalt, Strat-Gewehr-Tesla-Mess, Strat-Gewehr-Nobelisk-Mess
experiment:
---

**Was:**
- `UTDWaveSubsystem::SpawneGruppe` prüft jeden Spawnpunkt zusätzlich mit der echten Kapsel der Gegnerklasse (`KapselOhnePlatz`). Die Kapsel steht auf dem Netzpunkt, ihr Boden `Wellen.SpawnKapselLuft` (0,5 m) darüber, ihre Oberkante auf voller Kapselhöhe. Berührt sie dabei Welt (`WorldStatic`, also Fels und Landschaft), wird der Punkt verworfen und der nächste Versuch gezogen.
- Logzeile `Spawnprobe Kapsel: <Klasse> xN, n Punkte ohne Platz für die Kapsel (r, h, ab … cm über dem Netz) verworfen: <Hindernis> xK`.
- `Wellen.SpawnKapselLuft` 0 schaltet die Probe aus (Gegenprobe wie vor dem 18.12.).
- Diagnose: Die Festgefahren-Zeile im NavWalking nennt jetzt `Kapsel im Fels JA/nein (Modell)`. Das bisherige „freier Platz ja“ war mit der Kollision des NavWalking gemessen, die Fels ignoriert, und stand deshalb immer auf „ja“.
- Messbefehl `/td kern spalt X Y Z [X Y Z …]`: Er listet für jede Stelle die Flächen senkrecht über und unter dem Punkt, die Lage jedes Netzes und ob eine Stinger-Kapsel über dem Netzpunkt im Fels steckt (Logzeile `Spaltprobe`).

**Warum:** Befund B16, offen seit 17.11. In 4 von 6 Messläufen am 18.12. löste „Festgefahren versetzt“ aus, insgesamt 11 Fälle seit 17.12.:
- Immer `Char_Stinger_C` (einmal `Char_SpitterForestSmall_C`), im Spawnfeld der Front Nordwesten auf Fels-S8, 300–345 m vor dem Kern.
- Etwa 10 s nach dem Erscheinen ohne Fortschritt, `MOVE_NavWalking`, Tempo 850/850.
- Die Orte liegen 8–30 m vom Startpunkt entlang der Spawnlinie, mehrfach direkt an `CliffPillar_01` („vorn: Hindernis … in 0,0 m“).

Erste Herleitung vom 18.12. Den Überhang hat die Spaltprobe am 19.12. widerlegt (siehe unten). Richtig daran bleibt, dass die Kapsel im Fels steckt und das NavWalking nicht verlassen kann:
- „Boden 2 m voraus ab Fuss +1,0 … +1,3 m“: Die Füße des Stingers liegen gut einen Meter unter der Felsoberfläche, die Kapselmitte auf Höhe des Bodens.
- Der Spitter am selben Ort steht auf der Landschaft und stößt nach vorn an eine Fläche von `CliffPillar_01` mit Normale nach unten (Z −0,94), 1,47 m über dem Fuß. Das ist die Unterseite eines Überhangs.
- Die Netze des Spiels sind für Agenten mit 1,44 m Höhe gebaut (`DefaultEngine.ini`: Default und Alpha `AgentHeight=144`), der Stinger ist 2,56 m hoch (Kapsel 84/128). Unter dem flach auslaufenden Fuß des Pfeilers liegt deshalb Netz, auf das die Kapsel nicht passt. 2,56 − 1,44 = 1,12 m entspricht der gemessenen Einsinktiefe.
- Der Spawn setzt den Gegner auf einen Netzpunkt + 1,5 m. Die bisherigen Klippenprüfungen (Strahlen in 1,5 m und 0,5 m Höhe, Fußsperre) laufen unter dem Überhang durch bzw. starten im Fels und sehen ihn nicht.
- Der Stinger beginnt im NavWalking (ohne Weltkollision). Die Engine lässt ihn dort nur heraus, wenn `FindTeleportSpot` mit normaler Kollision einen freien Platz findet (`TryToLeaveNavWalking`). Im Fels gelingt das nicht, deshalb meldete die Diagnose seit dem 18.11. „nach Umschalten MOVE_NavWalking“.

Frühere Anläufe am selben Ort griffen nicht, weil sie nur das Netz (Insel im Alpha-Netz, 18.11.) oder Wände in Strahlhöhe (Klippenfuß, Fußsperre, 03./04.12.) betrachteten, nicht die Höhe über dem Punkt.

**Gegenprobe ohne Fix (18.12. abends, Paket `Mess-Basis` der Eich-Session mit `Wellen.SpawnKapselLuft = 0`):**
- Drei Läufe (MonoBolzen-Mess ×2, Gewehr-Flamme-Mess ×1) mit zwei Festgefahrenen, beide `Char_Stinger_C` an der Front Nordwesten, Rest 300/302 m, `MOVE_NavWalking`.
- Die neue Diagnose zeigt beide Male `Kapsel im Fels JA`. Die Kapsel steckt also tatsächlich in der Welt, und die Engine kann das NavWalking deshalb nicht verlassen (2 von 2).
- Erstes Hindernis ist beide Male die **Landschaft** (`LandscapeHeightfieldCollisionComponent_13`), nicht `CliffPillar_01`. Die Diagnose nennt nur den ersten Treffer. Ob zusätzlich ein Überhang des Pfeilers im Spiel ist oder das Netz dort gut einen Meter unter der Landschaftsoberfläche liegt, ist damit offen. Die Erklärung „Überhang“ oben ist deshalb noch nicht bestätigt.
- Rest der Gegenprobe (19.12. früh, MonoTesla-Vor-W50-Mess ×2, ebenfalls ohne Fix): kein Fall dieser Art. Kein Gegner im `MOVE_NavWalking`, keine Zeile `Kapsel im Fels`, nichts an der Stelle Nordwesten. Das Log hat trotzdem 16 und 19 Festgefahrene, aber anderer Art:
  - Je ein Stinger im `MOVE_Falling` hoch in der Luft (Z 66 786 und 22 342, „2 m voraus KEIN Boden“). Das ist ein eigener Befund, nicht dieser Zettel.
  - Alle übrigen gehen (`MOVE_Walking`) im Gedränge 40–47 m vor dem Kern in Welle 45. Laut Eich-Session hängt die Welle dort an einer Manta über dem Kern.
- Die zwei Gewehr-Flamme-Mess der Eich-Session (19.12. früh, ohne Fix): je ein Stinger im `MOVE_NavWalking` an der Front Nordwesten (Rest 322 m und 301 m), beide `Kapsel im Fels JA`. Erstes Hindernis einmal `CliffPillar_02`, einmal die Landschaft.
- **Summe ohne Fix: 4 Fälle in 7 Läufen, alle 4 mit `Kapsel im Fels JA`.**

**Spaltprobe (19.12., Plan `Stinger-Spalt`, 13 Stellen der bisherigen Fälle):**
- Die begehbare Fläche ist an allen Stellen die Oberseite der Pfeiler `CliffPillar_01/02` (Normale Z 0,97–1,00). Die Landschaft liegt 1,27–1,28 m tiefer **unter** dem Pfeiler, nicht darüber.
- Alle drei Netze liegen auf der Pfeileroberseite (+0,1 … +0,7 m über dem Messpunkt), und dort passt die Stinger-Kapsel (13 × „frei“). Einen Überhang über diesem Netz gibt es also nicht, die Erklärung oben ist so nicht richtig.
- Die festgefahrenen Stinger standen dagegen mit der Kapselmitte auf Höhe der Pfeileroberseite, also mit den Füßen auf der Landschaft 1,3 m tiefer, **im Pfeiler**. Daher kommt der Treffer „Landschaft“ (Füße) bzw. „CliffPillar“ (Körper).
- Woher der Punkt im Pfeiler kommt: Die Spawnprobe verwarf in den zwei Läufen mit Fix 391 Punkte, 275 davon an `CliffPillar_01/02`, darunter 6 Stinger-Punkte. Der Zufallspunkt im Spawnfeld landet also regelmäßig an Stellen, an denen die Kapsel in den Pfeiler ragt (Pfeilerrand, Netz auf der Landschaft am Fuß). Welche der beiden Lagen es genau ist, lässt die Logzeile offen, sie nennt keine Koordinaten. Für den Fix ist das gleich, er prüft gegen alles in `WorldStatic`.

**Mit Fix (19.12., Paket `Stinger-Spalt`, Strat-Gewehr-Tesla-Mess und Strat-Gewehr-Nobelisk-Mess):**
- `festgefahren bei`: **0** in beiden Läufen (Nordwesten war beide Male Front 1).
- Spawnprobe: 296 Zeilen, 391 verworfene Punkte (Hog 156, CliffHog 112, AlphaHog 105, Spitter 12, Stinger 6). Hindernisse: CliffPillar_02 147, CliffPillar_01 128, Landschaft 60, Felsbrocken/Kakteen/Palmen 42, CliffPillar_06 6.
- Der Nobelisk-Lauf hatte einen Fehler „Welle 1 hängt (500 s)“. Ursache ist nicht der Spawn: Ein Hog stand regulär 10 m vor dem Kern, und der Bolzenturm meldete „Sicht verdeckt durch BP_ItemPickup_Spawnable_C“. Das ist ein liegengebliebener Gegenstand, ein eigener Befund für die Turm-Sicht.

**Grenzen:**
- Die Probe gilt nur für den Spawnpunkt. Ein Gegner, dessen Weg später unter einen Überhang führt, wird davon nicht erfasst. Dafür gibt es weiter die Klippensperre beim Festhängen (`SperreKlippe`); bisher gab es dort keine Fälle.
- Alle Versuche verworfen: Der Gegner erscheint wie bisher an der Front selbst (Zähler „an der Front selbst“ in der Spawnprobe-Zeile).
- Warum der Stinger im NavWalking trotz vollem Tempo nicht vorankommt, ist nicht weiter untersucht. Mit der Ursache am Spawn entfällt der Zustand.

**Stand:** Gebaut 18.12., im Spiel belegt 19.12.: ohne Fix 4 Fälle in 7 Läufen (4/4 Kapsel im Fels), mit Fix 0 in 2 Läufen. Die Stichprobe mit Fix ist klein. Die weiteren Messläufe der Eich-Session mit Fix zählen mit, Ziel bleibt 0. Bericht `Satisfactory\Testberichte\2026-12-19_0934_Stinger-Spalt.md`. Im Plan `Stinger-Spalt` ist die Prüfung „IM FELS min 1“ nach der Messung auf „max 0“ gedreht (Netz auf der Pfeileroberseite ist frei). Nicht committet.

**Changelog EN:** Large enemies no longer spawn where their body overlaps rock or terrain and they got stuck (Rocky Desert north-west).

**Changelog DE:** Große Gegner erscheinen nicht mehr an Stellen, an denen ihr Körper in Fels oder Gelände steckt und sie hängen blieben (Felsenwüste Nordwest).

**Angenommen 20.12.2026 (Marius: „Fix annehmen“):** `Wellen.SpawnKapselLuft` 0,5 bleibt Standard. Das Experiment-Fenster in `Tools/Simulator/messungen.py` (ab 19.12. 08:49) entfällt, Messläufe mit Fix zählen in Eichung und Abgleich. Kein eigener Prüfstand-Stand, weil das Modell den Spawnpunkt nicht rechnet.
