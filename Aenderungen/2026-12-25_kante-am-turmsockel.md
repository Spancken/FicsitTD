---
titel: Gegner bleiben nicht mehr frontal an einem Turmsockel stehen
typ: behoben
modi: einsatz, endlos, abwehr
sichtbar: ja
doku: nicht-noetig
simulation: ja
tests: Turm-im-Weg, Turm-im-Weg-Gegenprobe, Stinger-Sockel, Stinger-Sockel-Gegenprobe, Spawn-Gelaende-Lang, Bohrung, Bohrung-Klippe, Bohrung-Klippe-Gegenprobe, Bohrung-Start, Bohrung-Start-Gegenprobe
experiment:
---

**Stand 26.12., 09:30: Fassung 3 gebaut. Der Stinger am Sockel kam in vier langen Läufen nicht mehr vor (vorher 2 von 2). Nicht committet.**

**Fall:** Albtraum, Fels-S8, Welle 26: Ein Stinger steht frontal am Sockel eines Nobelisk-Werfers (X -242525,90) und wird nach 8 s versetzt. In `Spawn-Gelaende-Lang` zweimal an derselben Stelle (Läufe 12:21 und 17:32).

**Ursache (Messwerte aus beiden Meldungen):** Die Ausweichprobe meldet „Wegrichtung frei“, die Kapsel ist aber nach 0 m vom Sockel blockiert (Kante 1,34 m, Stufenhöhe 2 m). Die Probe hält die Kante für ersteigbar.

**Änderung:** Kommt ein Gegner 0,5 s nicht vom Fleck, prüft `TDHirn::StufeFrei` mit der ganzen Kapsel 1 m voraus. Ist dort eine Kante, weicht er seitlich aus. Schalter `Gegner.StufeProbe` (0 = wie vorher), nicht auf Karten. Seit Fassung 3 gilt: Besteht keine Richtung beide Proben, sucht er mit der alten Probe allein weiter und weicht damit nie schlechter aus als ohne die Kantenprobe. Neuer Zähler im Log: `Hirn: Kante - … steht seit 3 s vor …`.

**Läufe:**

| Lauf | Fassung | Ergebnis |
|---|---|---|
| 16:33 Turm-im-Weg | 1 (Stillstand über Tempo) | Gegenprobe ohne Fall, kein Beleg |
| 16:54 Turm-im-Weg, schärfer | 1 | 3 s vor einer Kante: 9 ohne Probe, 2 mit (nur Pflanzen); versetzt 1 / 0 |
| 17:32 Kante-Regression | 1 | Stinger hängt trotz Probe, Stillstand nicht erkannt (Verdacht: zittert auf der Stelle). Labyrinth, Sperren091, Front-Gras-S8 grün, **Bohrung 8 Fehler** |
| 17:54 Stinger-Sockel | 2 (Stillstand über den Ort) | Kurzplan stellt den Fall nicht nach, auch ohne Probe nicht |
| 18:08 Kante-Vergleich | 2 | in Welle 23 abgebrochen (Rechner gebraucht). Welle 17: zwei Gegner wichen an genau diesem Werfer aus; Welle 26 nicht erreicht |
| 26.12. 06:34 Kante-Vergleich | 2 | Spawn-Gelaende-Lang bestanden (30 Wellen, 0 Sicherheitsnetze). Bohrung mit Probe 8 Fehler, 2 Hogs vor einer Klippe mit „Ausweichen +0 Grad“ |
| 26.12. 07:28 Kante-Vergleich | 3 | kein Stinger am Sockel. Bohrung mit korrigiertem Testplan grün. 6 Hogs hingen an Büschen, mit und ohne Probe (eigener Zettel `buesche-als-hindernis`) |
| 26.12. 08:32 Kante-Vergleich | 3 | kein Stinger am Sockel, kein Sicherheitsnetz in Spawn-Gelaende-Lang |
| 26.12. 08:35 Kante-Vergleich | 3 + Busch-Fix | Spawn-Gelaende-Lang und Bohrung-Start grün, 0 Sicherheitsnetze. Bohrung-Klippe: 1 Hog an einer Klippe versetzt. Um 09:17 in der Wiederholung abgebrochen (Rechner gebraucht) |

**Bohrung rot war ein Fehler im Testplan, nicht im Mod:** Der Spieler stand je nach vorherigem Plan 234 bis 649 m vom Bohrer entfernt. Weit weg sind die Klippen beim ersten Messen noch nicht geladen, die Front springt nach 5 s um, und die Türme des Prüfstands stehen auf der falschen Seite. `Bohrung` stellt den Spieler jetzt an den Bohrplatz, wie im echten Spiel.

**Offen:**
1. Klippen: An einer Front unter der Klippe (Süden, Südwesten) ist Fassung 3 nicht belegt, in allen Vergleichsläufen sprang die Front nach Westen. Auch dort pendelte am 26.12. ein Hog bei vollem Tempo vor `FGCliffActor` hin und her (X -68649, Y 234264, Rest 128 m) und wurde versetzt. Ob Kantenprobe oder Überhang-Änderung daran beteiligt sind, ist nicht geklärt.
2. Auf Fels-S8 klettert vereinzelt ein Stinger neben dem Weg auf einen Felsen und stürzt ab (26.12. 07:28 Welle 16, 08:32 Welle 20). Im zweiten Fall hat die Kantenprobe dort vorher nicht eingegriffen. Im Lauf 08:35 kam es nicht vor. Ursache offen, die Sturz-Meldung nennt jetzt den Verlauf davor.

**Changelog EN:** Fixed enemies occasionally getting stuck head-on at a turret base.

**Changelog DE:** Behoben: Gegner blieben vereinzelt frontal an einem Turmsockel hängen.
