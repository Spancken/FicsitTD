---
titel: Gegner klettern nicht mehr auf Felsen, werden nicht mehr hochgeschleudert und pendeln nicht mehr vor Hindernissen
typ: behoben
modi: einsatz, endlos, abwehr
sichtbar: ja
doku: nicht-noetig
simulation: ja
tests: Stinger-Fels, Stinger-Fels-Gegenprobe, Bohrung-Klippe, Bohrung-Seite-Gegenprobe, Spawn-Gelaende-Lang, Turm-an-Rampe, Turm-an-Rampe-Gegenprobe
experiment:
---

**Stand 28.12.: alle acht Punkte gebaut (27.12. 18:23). Auf diesem Stand grün: Release 45 von 45 (`2026-12-28_0936_Release`, keiner versetzt, kein Sturz, kein Hub, kein Pendeln), Kapsel-Hub (`2026-12-27_1935`), Turm-an-Rampe-Neu und Koop-Paar 3 (`2026-12-28_0936_Koop`). Nicht im Spiel belegt, weil der Fall nicht auftrat: Punkt 4 (Geschenke) und Punkt 7.**

**Stand 27.12., 15:05: die ersten sechs Punkte gebaut und im Spiel gelaufen. Release-Lauf mit allen Punkten (`2026-12-27_1502_Release`): 45 von 45 grün, keiner versetzt, kein Sturz, kein Hub. Der Lauf davor (12:41, Punkt 1 bis 5) war 44 von 45, rot nur Front-Gras-S8 (Ursache Punkt 6).**

**1. Stinger steigt neben dem Weg auf einen Felsen und stürzt ab** (Fels-S8). Die Wege sind für Stufen bis 90 cm geplant, der Körper steigt aber 2 bis 3 m hoch. Er verlässt damit seinen Weg und findet oben keinen zurück. Jetzt steigt kein Gegner höher als 1 m (`Gegner.StufeMax`, 0 = wie im Spiel).

**2. Gegner pendelt mit vollem Tempo vor einem Hindernis.** Die Ausweichseite wurde alle 0,25 s neu gewählt. Jetzt bleibt er auf seiner Seite, bis er vorbei ist, und wechselt höchstens einmal (`Gegner.SeiteHalten`, 0 = wie vorher).

**3. Gegner peilt an seinem Weg vorbei auf einen Fels.** Er folgt dem Weg seitlich versetzt (Reihenbreite) und 6 m voraus. Hogs hingen zweimal an derselben Stelle vor `SeaRock_03` (26.12. und 27.12. im Lauf mit altem Verhalten). Der seitliche Versatz war dort 0, es bleibt die Peilung 6 m voraus, die Ecken des Weges abschneidet. Kommt er 2 s nicht voran, folgt er dem Weg jetzt genau (`Gegner.WegGenau`, 0 = wie vorher).

**4. Alpha-Hog hängt an einem Geschenk.** Geschenke sind für Gegner durchlässig (Entscheidung 03.12.), gesucht wurden sie aber nur einmal je Kernort. Später gefallene zählen jetzt ab dem Erscheinen dazu.

**5. Stinger wird bis zu 340 m hochgeschleudert** (Fels-S8 27.12. Welle 29, schon am 11.11. zweimal: 170 und 380 m). Die Stinger des Spiels dürfen auf Flächen bis 90 Grad gehen. Die Engine rechnet den Schritt auf einer Schräge als waagerechten Schritt geteilt durch den senkrechten Anteil der Flächennormalen (`ComputeGroundMovementDelta`). An einer fast senkrechten Wand wird daraus ein Sprung von bis zu 70 m in einem Bild. Jetzt gilt für alle die Grenze des Wegenetzes, 50 Grad (`Gegner.NeigungMax`, 0 = wie im Spiel). Dazu sind Gegnerkapseln auch außerhalb der Karten keine Rampe mehr (`Gegner.KapselUnbegehbar`), wie auf den Karten seit 07.12.

**6. Gegner kehren auf freiem Weg um** (Gras-S8, Gassäulen). Um jede Gassäule liegt ein Auslösekasten für den Gasschaden (`BP_GasPillar_*/OverlapBox`). Er hält niemanden auf, die Hindernisprobe fragt aber nach Objektart und zählte ihn als Wand. Bis zur Stufengrenze (Punkt 1) tastete die Probe meist darüber hinweg, danach nicht mehr. Hindernis ist jetzt nur, was die Kapsel nach den Kollisionsregeln der Bewegung aufhält (`Gegner.NurEchteHindernisse`, 0 = altes Verhalten).

**7. Gegner wird nach einem Angriff auf den Kern versetzt** (gebaut 27.12. 15:49, im Spiel noch nicht belegt). Drängt ihn das Gewühl nach dem Angriff wieder über 40 m Restweg, lief die Stillstandsuhr dort weiter, wo sie vor dem Angriff stand. Jetzt beginnt sie neu (`Gegner.UhrNachAngriff`, 0 = wie vorher). Greift das, steht `Hirn: Uhr` im Log. In den Läufen danach (Englisch, Balance-Kontrolle, Koop) kam der Fall nicht vor. Die Vermutung ist damit weder belegt noch widerlegt.

**8. Gegner pendelt auf einer Rampe vor der Plattform** (behoben 27.12., Fund aus dem Koop-Test 17:07). Die Hindernisprobe tastet waagerecht. Auf einer Rampe trifft sie die Seitenfläche der Plattform und meldet eine Wand, obwohl die Rampe oben mündet. Seit der Stufengrenze von 1 m (`Gegner.StufeMax`) tastet sie niedriger, deshalb trat es erst mit der neuen Lenkung gehäuft auf. Meldet die Probe jetzt „versperrt“, prüft eine zweite dieselbe Strecke dem Boden nach (`Gegner.ProbeFolgtBoden`, 0 = wie vorher). Nachgestellt mit `Turm-an-Rampe` (Spielstand T2, Wellen 11 bis 16), je drei Läufe, versetzte Gegner: alte Lenkung 1, neue Lenkung 12, mit Korrektur 0.

Punkte 1 bis 3 und 8 gelten nicht für den Karten-Modus (dort ist die Stufe schon seit 06.12. auf 1 m begrenzt). Punkte 5 und 6 gelten überall.

**Zähler im Log (Ziel 0):** `Hirn: Aufstieg`, `Hirn: Pendeln`, `Hirn: Hub` (in einem Bild mehr als 2 m gehoben), dazu die Lenkspur in der Meldung „festgefahren“.

**Lauf 11:24 (Punkte 1 und 2, Paket Kletter-Pendel, je einmal alt und neu):**

| | alt | neu |
|---|---|---|
| Fels-S8, Wellen 15–22: auf Felsen gestiegen | 1 | 0 |
| steht seit 3 s vor einer Kante | 24 | 3 |
| pendelt (fast alle im Gedränge am Kern) | 54 | 7 |
| versetzt | 1 (Geschenk) | 0 |
| Bohrung, drei Läufe: versetzt | 0 | 1 (`SeaRock_03`, andere Front als im alten Lauf) |

Zwei Zähler waren zu streng und sind berichtigt: „Aufstieg“ schlug bei sechs Hogs auf einer Kuppe an (die Weglinie läuft darunter durch), „Pendeln“ zählte das Gedränge am Kern mit.

**Lauf 27.12., 07:35 (alle Punkte, Paket Kletter-Pendel, je einmal alt und neu):**

| | alt | neu |
|---|---|---|
| Fels-S8, Wellen 15–22: steht seit 3 s vor einer Kante | 28 | 4 |
| auf Felsen gestiegen | 0 (gestern 1) | 0 |
| Fels-S8 und Bohrung: versetzt | 1 (`SeaRock_03`) | 0 |

Der Bericht zeigt zwei Fehler: Die Prüfung auf Seitenwechsel ließ keinen einzigen zu. Beide Gegner kamen ohne Hilfe weiter. Der Zähler darf deshalb jetzt bis 3 gehen, das Versetzen bleibt hart auf 0.

**Offen, ohne Eingriff:** An der Bohrung (Westfront, X -68600, Y 233600) führt der Weg unter einem Felsbogen durch. Drei Hogs schnitten die Ecke davor ab, standen 2 bis 4 s, liefen über den Bogen und fielen dahinter rund 6 m. Sie kamen ohne Hilfe an.

**Läufe zu Punkt 5 (Zähler `Hirn: Hub`):**

| Lauf | alt | neu | 30 lange Wellen |
|---|---|---|---|
| 27.12. 09:35, nur Kapseln unbegehbar | 14 (bis 70 m) | 4 (bis 43 m) | 12, dazu 1 Sturz und 1 Gegner versetzt |
| 27.12. 10:22, dazu Neigung 50 Grad | 11 (bis 21 m) | 1 (2,9 m, Bildruckler von 1,2 s) | 0, kein Sturz, keiner versetzt |

Der zweite Lauf (`2026-12-27_1104_Kapsel-Hub`) ist ganz grün.

**Läufe zu Punkt 6 (Aufbau wie `Front-Gras-S8`, Läufe mit Hängern an den Gassäulen):**

| Einstellung | Läufe mit Hängern |
|---|---|
| alte Probe, Stufe 1 m (Release 12:41, Diag-Gras 13:01 und 13:24) | 5 von 7 |
| alte Probe, Stufe 2,5 m oder ohne Grenze | 0 von 4 |
| neue Probe, Stufe 1 m | 0 von 6, auch kein Pendeln |

Offen: In einem der 6 neuen Läufe (und damit ein roter Plan) versetzte das Sicherheitsnetz einen Alpha-Spucker im Gedränge am Kern, 41 m Restweg, knapp über der 40-m-Grenze des Netzes. Er hatte den Kern schon beschossen. Keine Gassäule beteiligt. Gleichartige Fälle (41 bis 54 m Restweg, meist Spucker) stehen schon in älteren Protokollen, zum Beispiel MonoTesla_095c bis 095m. Vermutung, nicht belegt: Die Stillstandsuhr läuft weiter, wenn ein Gegner nach einem Angriff am Kern wieder über die 40-m-Grenze gedrängt wird.

**Geschenke:** Der Fall trat in diesem Lauf nicht auf, Punkt 4 ist gebaut, aber nicht im Spiel belegt.

**Changelog EN:** Fixed stingers climbing steep rocks, being launched high into the air or falling off, and enemies running back and forth in front of rocks or getting stuck on freshly dropped FICSMAS gifts.

**Changelog DE:** Behoben: Stinger kletterten an steilen Felsen hoch, wurden dabei in die Luft geschleudert oder stürzten ab. Gegner liefen vereinzelt vor Felsen hin und her oder blieben an frisch gefallenen FICSMAS-Geschenken hängen.
