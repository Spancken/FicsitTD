---
titel: Gegner bleiben nicht mehr an Beeren- und Nussbüschen hängen
typ: behoben
modi: einsatz, endlos, abwehr
sichtbar: ja
doku: nicht-noetig
simulation: nicht-noetig
tests: Bohrung-Klippe, Bohrung-Klippe-Gegenprobe, Bohrung-Start, Bohrung-Start-Gegenprobe
experiment:
---

**Stand 26.12., 09:30: zweite Korrektur gebaut (08:34). In sechs Bohrungsläufen hing kein Gegner mehr an einem Busch; zweimal stand ein Hog kurz vor einem Beerenbusch und wich aus. Der Nussbusch-Fleck vom Lauf davor (X -73450, Y 234100) meldete sich nicht mehr. Nicht committet.**

**Fall:** Bohrung, Front Westen: Hogs stehen vor `BP_NutBush_C` oder `BP_BerryBush_C` und werden nach 8 s versetzt (26.12. 07:28: 6 Hogs). In alten Logs ebenso, der Fehler ist älter als die Kantenprobe.

**Ursachen:**
1. Die Ausweichprobe übersprang seit dem 23.12. alles Sammelbare (`AFGItemPickup`), gedacht für liegende Beute. Büsche gehören zur selben Klasse, halten den Körper aber auf. Jetzt wird nur übersprungen, was die Kapsel durchlässt.
2. Danach hingen um 08:32 noch 3 Hogs („Ausweichen +0 Grad“, blockiert nach 0,0 m): Der Busch hängt über, die angehobene Tastkapsel steckt schon am Start darin, damit galt jede Richtung als versperrt. Jetzt zählt ein Hindernis, in dem die Kapsel am Start steckt, nur noch für Richtungen, die weiter hineinführen. Das gilt auch für überhängende Felsen.

**Prüfung im Plan:** „kein Gegner hängt an einem Beeren- oder Nussbusch“ (Ziel 0).

**Changelog EN:** Fixed enemies getting stuck at berry and nut bushes.

**Changelog DE:** Behoben: Gegner blieben an Beeren- und Nussbüschen hängen.
