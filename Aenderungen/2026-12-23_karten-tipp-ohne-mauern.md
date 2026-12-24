---
titel: Texte auf Karten verweisen nicht mehr auf Mauern
typ: behoben
modi: karten
sichtbar: ja
doku: nicht-noetig
simulation: nicht-noetig
tests: Karte-Start-Serpentine, Karte-Start-En
experiment:
---

**Was:** Auf Karten lautet der Tipp zu Phase 1 (Ansage, Wellen-Vorschau) jetzt „Hogs stürmen im Rudel durch den Graben - Bolzentürme nah am Weg halten sie auf.“ Der Hinweis beim Start nennt auf Karten auch Abwehrmauern und Tore als gesperrt, statt auf den Shop zu verweisen. In den anderen Modi bleiben die alten Texte. Der Koop-Plan `Karte-Koop-Client` prüft den neuen Tipp.

**Warum:** Der alte Tipp empfahl Mauern, der Hinweis schickte Spieler dafür in den Shop. Auf Karten sind Mauern gesperrt. Aufgefallen auf dem Foto `Karte_En_05_Welle1` (Lauf 23.12., 17:43).

**Nachweis:** Englisch `2026-12-24_0622_Karte-Start-En` grün (Hinweis, Phase, Tipp), Deutsch `2026-12-24_0655_Karten-Beute1223` grün. Beide Texte sind jetzt feste Prüfungen in `Karte-Start-En` und `Karte-Start-Serpentine`.

**Changelog EN:** On maps, the tip for the first waves and the start note no longer point to defense walls, which are locked there.

**Changelog DE:** Auf Karten verweisen der Tipp zu den ersten Wellen und der Hinweis beim Start nicht mehr auf Abwehrmauern, die dort gesperrt sind.
