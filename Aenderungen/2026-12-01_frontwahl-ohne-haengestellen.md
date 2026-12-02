---
titel: Frontwahl – Wege ohne Hängestellen an Klippen zuerst
typ: behoben
modi: abwehr
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Bohrung-Zwei-Plaetze, Bohrung, KZ-6-Bohrung, A6-Abwehr
experiment:
---

**Was:** `UTDWaveSubsystem` wählt die Fronten (ohne feste Fronten je Kernplatz, also in Bohrung und Freiem Spiel mit Abwehr) in vier Gruppen: Startpunkt frei und keine Hängestelle am Weg, frei mit Hängestellen bis zur Höchstzahl, frei mit mehr Hängestellen, Klippe am Startpunkt. Bisher galten die ersten beiden als eine Gruppe, und Front 1 war darin der längste Weg. Die Länge entscheidet jetzt nur noch innerhalb einer Gruppe. Die Logzeile „Frontwahl: …“ nennt zusätzlich die Zahl der Richtungen ohne Hängestelle. Schalter `Gegner.Frontwahl.OhneHaenge` (1; 0 = alt, für die Gegenprobe).

**Warum:** Release-Lauf 01.12.: Am zweiten Bohrplatz nahm Front 1 den Südwesten (286 m, 9 Hängestellen durch das Klippenfeld `CliffFormation_06`), obwohl sechs Richtungen ohne Hängestelle frei waren. Nach den ersten Sperren wichen die Gegner im selben Feld aus, neue Hängestellen kamen dazu, bis die Höchstzahl von 24 Sperren je Kern voll war (6 Stellen offen, Plan `Bohrung-Zwei-Plaetze` rot). Marius 01.12.: „Ursache an der Front“, die Höchstzahl bleibt.

**Stand:** gebaut und im Log belegt (01.12.2026, Paket `Wegbruecken`): `Bohrung-Zwei-Plaetze` zweimal ohne Sperre an der Höchstzahl, ohne offene Hängestelle und ohne Sicherheitsnetz, Front 1 am zweiten Platz jetzt Westen mit 0 Hängestellen. Der Prüfschritt „am ersten Platz wurden Klippen gesperrt“ ist nur noch Diagnose, weil die Frontwahl Klippenwege jetzt meidet; danach im Paket `Wegbruecken2` grün. `Bohrung`, `KZ-6-Bohrung` und `A6-Abwehr` sind grün. Im ganzen Paket `Release` steht der Stand noch aus.

**Changelog EN:** Fixed: enemy fronts in Drilling and Free Play with Defense now prefer paths that do not run along cliffs, so fewer enemies get stuck and fewer cliff blockers are needed.

**Changelog DE:** Behoben: Fronten in Bohrung und Freiem Spiel mit Abwehr nehmen zuerst Wege, die nicht an Klippen entlangführen. Weniger Gegner bleiben hängen, und es braucht weniger Klippensperren.
