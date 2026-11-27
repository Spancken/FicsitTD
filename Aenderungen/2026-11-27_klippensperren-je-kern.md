---
titel: Höchstzahl der Klippensperren gilt je Kern
typ: behoben
modi: alle
sichtbar: nein
doku: ja
simulation: nicht-noetig
tests: Bohrung, Bohrung-Zwei-Plaetze
experiment:
---

**Was:** Die Höchstzahl der Sperrflächen an Klippen (`Gegner.KlippenSperrenMax`, 24) gilt je Abwehrkern. Bisher lief ein Zähler über die ganze Sitzung und über alle Kerne. `WaehleKlippenZaehler` stellt den Zähler auf den Kern des Laufs um, die Stände der anderen Kerne bleiben in `mKlippenJeKern`. Gesetzte Sperrflächen bleiben wie bisher stehen. Logzeile beim Umstellen: „Klippensperre: Zähler je Kern – an diesem Kern bisher N, am vorigen M“.

**Warum:** Schritt 2 zu Befund C aus Testfenster 5 (Marius 27.11.: Frontwahl zuerst, dann Höchstzahl je Kern). Eine Bohrung am Testplatz verbraucht 16 bis 20 der 24 Sperrflächen. Der nächste Bohrplatz in derselben Sitzung bekam keine mehr: Im Abschlusslauf von Testfenster 5 hingen 17 Hogs 90 m hinter dem Start an einer gemeldeten, aber nicht gesperrten Stelle („59 Hängestellen bleiben offen – Höchstzahl 24 erreicht“).

**Grenzen:** Ein neu gesetzter Kern am selben Platz zählt neu, die alten Sperrflächen wirken dort weiter. Die Rücknahme einer Sperre läuft über einen Timer und zieht vom Zähler des dann aktuellen Kerns ab.

**Stand:** gebaut und **im Selbsttest belegt** (27.11.2026, Bericht `Satisfactory\Testberichte\2026-11-27_Testfenster-6.md`): Plan `Bohrung-Zwei-Plaetze` zweimal bestanden. Am zweiten Bohrplatz derselben Sitzung meldet der Mod „Zähler je Kern – an diesem Kern bisher 0, am vorigen 20“, sperrt dort weitere Klippen (34 Sperrflächen im ganzen Plan), keine Sperre scheitert an der Höchstzahl, kein Sicherheitsnetz. `Bohrung` als Regression viermal gelaufen, dreimal bestanden; der vierte Lauf war rot wegen eines Hogs, der direkt an einer Klippe erschien (Zettel `2026-11-27_spawn-freiraum.md`).

**Changelog EN:** –

**Changelog DE:** –
