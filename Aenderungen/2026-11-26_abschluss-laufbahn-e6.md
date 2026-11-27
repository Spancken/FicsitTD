---
titel: Abschlussfenster, Bestwert als Ziel, Laufbahn und Stufen-Sperre
typ: neu
modi: einsatz, endlos
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Laufbahn, Abschluss, Koop-E6-Host, Koop-E6-Client, Bestwerte, Startfenster
experiment:
---

**Was:**
- **Profil** (`UTDProfil`): Der Sieg bleibt am Eintrag stehen (Felder `Siege`, `SiegKern`). Bis E5 stand er nur am Bestwert; eine spätere Niederlage mit mehr Wellen hätte ihn überschrieben. Dazu `Eintraege()` (alle Bestwerte aufgeschlüsselt), `BesteWelle()`, `HatSieg()`, `HoechsteFreieStufe()`. Ein Einsatz-Bestwert mit Kern-Rest zählt als Sieg, auch übernommen aus 0.13.
- **Stufen-Sperre** (Marius 25.11., O1 bis O3 am 26.11.): Hart nach einem Einsatz-Sieg auf Normal, Albtraum nach einem Sieg auf Hart, an irgendeinem Kernplatz. `UTDKernplatz::GewaehlteStufe` deckelt Auswahl und Startort auf die höchste freie Stufe (`FreieStufe`), für Einsatz und Endlos; im Koop zählt das Profil des Hosts. Das Startfenster zeigt gesperrte Stufen grau mit Grund und nennt das Geschaffte, der Chat sagt die Deckelung an. Notausgang: neue Sitzungseinstellung „Stufen-Sperre“ (`FicsitTD.AlleStufenInt`, Asset `SessionSetting_AlleStufen`, Skript `Scripts/create_session_allestufen.py`).
- **Lauf-Ende an alle Rechner:** `ATDZustand::Multi_LaufEnde` meldet jedes Ende von Einsatz und Endlos (auch ohne Wertung). Der Host hat sein Profil schon geschrieben, jeder Mitspieler schreibt das Ereignis in sein eigenes. Gewertet wird je Spielerzahl (beim Ende verbundene Spieler; bis E5 immer 1).
- **Abschlussfenster** (`UTDAbschlussFenster`, nach dem Muster des Bonusfensters): Sieg mit orangem Kopf, Niederlage und Endlos-Ende dunkel; Kernplatz, Stufe, Spielerzahl, Wellen, Kern, Bestwert, Medaillen mit den neu verdienten, neu freigeschaltete Stufe. Schalter `Einsatz.Abschluss.Fenster` (0 nie, 1 im Spiel, 2 auch im Selbsttest).
- **Bestwert als Ziel:** „Bestwert hier: Welle N“ im Kopf des Kern-Menüs und in der Statuszeile (`BestwertHierText`, aus dem Profil des jeweiligen Rechners). Überschreitet ein gewerteter Lauf den Bestwert, kommt genau einmal je Lauf eine Chatzeile mit ADA-Satz (`PruefeBestwertUeberschritten`, Merker `mBestwertGemeldet` im Spielstand am Kern).
- **Reiter Laufbahn** im Kern-Menü (Ansicht 6): Stufen frei/gesperrt, je Spielerzahl ein Raster Kernplatz × Stufe mit sechs Medaillen (Welle 10, 20, 30, 40, Sieg, Kern über 90 %), Endlos-Bestwerte, Erstlöhne der Bohrung dieses Spielstands.
- **ADA:** vier neue Sätze `Sieg`, `Niederlage`, `EndlosEnde`, `Bestwert` (DE und EN) mit Stimme (acht neue Sounds `SW_TD_ADA_*`; `Erzeuge-ADA-Ansagen.ps1 -Nur …` erzeugt jetzt gezielt einzelne Ansagen, die 54 vorhandenen Sounds sind unverändert).
- **Selbsttest:** Schritte `abschluss` (Fenster mit festen Daten), `laufende` (Lauf-Ende an alle, nur Server), `sitzung` (Sitzungseinstellung setzen); Prüfungen `FreieStufe`, `GewaehlteStufe`, `Medaillen`, `Abschlussfenster`; `schliesse` schließt auch das Abschlussfenster. Im Selbsttest ist die Sperre aus (Messpläne auf Hart und Albtraum laufen weiter), Pläne schalten sie mit `Selbsttest.StufenSperre` ein. Pläne `Laufbahn`, `Abschluss`, `Koop-E6-Host`, `Koop-E6-Client`, Paket `Fenster-5`.

**Warum:** Fahrplan 0.14, Etappe E6 (Marius 26.11.2026: „Erst E6 bauen“), Ziele Z7 „Jeder Lauf hat ein Ende und ein Ziel“ und Z8 „Geschafftes bleibt sichtbar und zählt“.

**Festlegungen, von Marius am 27.11.2026 entschieden (Auswahldialog):**
1. Medaillen stehen je Kernplatz, Stufe und Spielerzahl; als Sieg mit Kern über 90 % zählt der beste Kern-Rest eines Sieges. **Bestätigt.**
2. Die Meldung „Neuer Bestwert“ im Lauf richtet sich nach dem Profil des Hosts und kommt nicht beim ersten Lauf an einem Ort. **Bestätigt.**
3. Für die Wertung je Spielerzahl zählen die beim Ende verbundenen Spieler. **Bestätigt.**
4. Endlos schaltet keine Stufe frei (aus O2), hat aber ein Abschlussfenster. Die Bohrung hat bisher keines. **Geändert: Die Bohrung bekommt nach jeder Bohrung ein Abschlussfenster (Stufe, Erz, Erstlohn). Noch nicht gebaut.**
5. Die Erstlöhne der Bohrung in der Laufbahn kommen aus dem Spielstand, nicht aus dem Profil. **Geändert: Das Profil merkt sich zusätzlich, welche Rohstoffe und Stufen je in irgendeinem Spielstand geschafft wurden, die Laufbahn zeigt beides; der Lohn bleibt je Spielstand. Noch nicht gebaut.**
6. Im Selbsttest ist die Stufen-Sperre aus, außer ein Plan schaltet sie ein. **Bestätigt.**

**Noch nicht:**
- Abschlussfenster nach jeder Bohrung (Marius 27.11.), Texte Deutsch und Englisch, eigener Plan.
- Erfolge der Bohrung über alle Spielstände im Profil und in der Laufbahn (Marius 27.11.), neues Feld im Profil, eigener Plan.
- Handbuch und Mod-Seite (`docs/`): kommen mit den Release-Dokumenten.
- Meldung „Neuer Bestwert“ je Mitspieler nach dessen eigenem Profil.
- Ein Sieg über 50 Wellen auf dem echten Weg ist in keinem Plan (zu lang); der Plan `Abschluss` zeigt das Sieg-Fenster mit festen Daten und prüft den echten Weg mit einer Niederlage.

**Stand:** gebaut und **im Selbsttest belegt** (Testfenster 5, 27.11.2026, Bericht `Satisfactory\Testberichte\2026-11-27_Testfenster-5.md`): `Laufbahn` 45, `Abschluss` 30 (Deutsch und Englisch) und `Bestwerte` 29 Schritte ohne Fehler; mit zwei Instanzen `Koop-E6-Host` 17 und `Koop-E6-Client` 16 Prüfschritte ohne Fehler (Mitspieler Englisch, eigenes Profil aus der Meldung des Servers, Abschlussfenster auf beiden Rechnern, auch nach einer echten Niederlage). Im Fenster korrigiert: „1 Lauf“ statt „1 Läufe“. **Nicht belegt:** echter Sieg über 50 Wellen; Anzeige „Bestwert hier: Welle N“ in Kern-Menü und Statuszeile und die Meldung „Neuer Bestwert“ im laufenden Einsatz (belegt sind nur die Werte im Profil); die Stimmen hat niemand gehört; die Optik hat Marius als Foto, abgenommen ist nichts; zwei echte Rechner. **Offen:** Beim englischen Mitspieler kommen die Niederlagen-Zeile im Chat und die Zeile des Abschlussberichts auf Deutsch (Befund F im Bericht). Die sechs Festlegungen hat Marius am 27.11. entschieden: vier bestätigt, zwei geändert (Abschlussfenster der Bohrung, Bohr-Erfolge im Profil; beides noch nicht gebaut). Im Spielordner liegt wieder 0.13.0.

**Changelog EN:** New: every Operation and Endless run now ends with a summary window. Your best wave at each core site is shown as a goal in the Core Menu and HUD. New "Career" tab with medals per core site and difficulty. Hard unlocks after winning an Operation on Normal, Nightmare after winning on Hard (session setting "Difficulty lock" opens everything).

**Changelog DE:** Neu: Jeder Einsatz und jeder Endlos-Lauf endet mit einem Abschlussfenster. Dein Bestwert an jedem Kernplatz steht als Ziel im Kern-Menü und im HUD. Neuer Reiter „Laufbahn“ mit Medaillen je Kernplatz und Stufe. Hart wird nach einem Einsatz-Sieg auf Normal frei, Albtraum nach einem Sieg auf Hart (die Sitzungseinstellung „Stufen-Sperre“ gibt alles frei).
