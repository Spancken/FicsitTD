---
titel: Koop nur mit derselben Version 0.14, Release-Pakete um die 0.14-Pläne erweitert
typ: geaendert
modi: alle
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Grundtest
experiment:
---

**Was:**
- `RemoteVersionRange` in `FicsitTD.uplugin` von `^0.9.0` auf `^0.14.0`: Der Host lässt nur Mitspieler mit FicsitTD 0.14.x beitreten (SML prüft beim Beitritt, seit SML 3.9 auch umgekehrt). Mit `^0.9.0` hätte ein 0.13-Spieler einem 0.14-Host beitreten können, obwohl Zustand und Fernruf erst mit 0.14 da sind. Neue Konsistenzregel (Stufe Release): Die Spanne muss auf Haupt- und Nebenversion der eigenen Version festgelegt sein.
- Paket `Release` (G2) um die 0.14-Pläne erweitert: Startfenster, Bestwerte, Laufbahn, Abschluss, Kern-Fern, Bohrung-Zwei-Plaetze, Fels-S8-Erkundung, Fenster-im-Bild, Material-am-Kern, Strom-Wechsel, Turmlevel-Klicks (42 Pläne). `ReleaseEn` um Startfenster, Laufbahn, Abschluss, Fenster-im-Bild (14 Pläne).
- Neu `Tests/Teste-Koop.ps1` mit Paket `Koop` (Paare E4, E4-Boss, E5, E6; bei drei davon spricht der Mitspieler Englisch): je Paar zwei Instanzen auf diesem Rechner, Logs und Fotos je Lauf, Sammelbericht.

**Warum:** Fahrplan 0.14, Etappe E9 („`RemoteVersionRange` passend setzen, Konsistenzregel dazu“, „Paket Koop“); Marius 30.11.: „wir bereiten jetzt alles vor“.

**Stand:** Konsistenz Stufe Release prüft die Spanne (erfüllt). Die Pakete sind noch nicht gelaufen (G2 folgt nach E7/E8).

**Changelog EN:** Changed: in co-op, host and players need the same FICSIT Tower Defense version (0.14).

**Changelog DE:** Geändert: Im Koop brauchen Host und Mitspieler dieselbe Version von FICSIT Tower Defense (0.14).
