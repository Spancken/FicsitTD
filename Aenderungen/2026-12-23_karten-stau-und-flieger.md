---
titel: Karten – Gegner im Stau springen nicht mehr, Flieger bleiben auch bei langen Bildern auf der Bahn
typ: behoben
modi: alle
sichtbar: ja
doku: nicht-noetig
simulation: nicht-noetig
tests: Karte-Pruefstand-Gabelung, Karte-Pruefstand-Serpentine, Karte-Pruefstand-Spirale, Karte-Flieger, Flieger
experiment:
---

**Was:** Auf Karten zählt die Wartezeit hinter einem anderen Gegner nicht mehr als Stillstand. Das Sicherheitsnetz (8 s ohne Fortschritt, dann 10 m weiter) läuft erst ab freier Bahn. Flieger teilen lange Bilder in Schritte von höchstens 50 ms (alle Modi).

**Warum:** Karten-Paket vom 23.12.2026, 09:38. Auf der Gabelung wurde ein Nuklear-Hog versetzt, obwohl er schon wieder anlief: Sein Vordermann war gerade gefallen, geprüft wurde nur am Ende der 8 s. In `Karte-Flieger` lag ein Flieger 4,6 m neben der Bahn (Grenze 4 m), in derselben Welle gab es zwei Bilder mit gut 400 ms. Die langen Bilder erzeugt der Test selbst beim Speichern der Fotos (Phase Zeichnen, direkt nach `Karte-Flieger-Vogel` und `-Oben`), im normalen Spiel fehlen sie. Spieler merken den Flieger-Teil nur bei weniger als 20 Bildern/s. Alter Stand am 23.12. nachmittags wiederholt: 2 × Karte-Flieger, 2 × Gabelung grün, die Fehler sind also selten.

**Dazu (alle Modi):** Liegende Beute zählt in der Ausweichprobe der Gegner nicht mehr als Hindernis (wie in der Turmsicht seit 20.12.). Anlass: Lauf Karten-Stau1223, Serpentine W43, ein Nuklear-Hog stand 8 s im geraden Graben und lenkte rückwärts, obwohl 1 m voraus frei war. Im Log vom 23.12., 17:47, belegt: Gegner laufen durch Beute hindurch (Antwort Pawn 0 = ignorieren), die Ausweichprobe sucht aber nach Objekttyp und fand sie trotzdem (Objekttyp 1 = WorldDynamic). Dass bei diesem Hog wirklich Beute lag, ist nicht belegt. Das Log nennt ab jetzt das Hindernis.

**Nachweis:** Flieger: 2 × Karte-Flieger grün mit neuem Stand (17:41, größter Abstand 2,9 m und 2,7 m). Stau-Probe: 2 × Gabelung grün. Beute: Paket Karten-Beute1223 um 18:02 abgebrochen (Rechner gebraucht), bis dahin Serpentine und Gabelung grün, zweite Serpentine bis Welle 46 ohne Versetzen (Log `E:\Modding\Logs\Karten-Beute1223-abgebrochen.log`). Wiederholt am 24.12. (`2026-12-24_0655_Karten-Beute1223`): 6/6 Pläne grün, Serpentine dreimal, Gabelung und Spirale je einmal, kein Gegner versetzt.

**Changelog EN:** Fixed: enemies waiting in a queue on maps could be moved ahead.

**Changelog DE:** Behoben: Gegner im Stau konnten auf Karten nach vorn versetzt werden.
