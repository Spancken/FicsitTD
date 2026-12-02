---
titel: Starthilfe - Schrittliste in der Statusleiste bis Welle 3
typ: neu
modi: einsatz, endlos
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Starthilfe, Starthilfe-Schalter
experiment:
---

**Was:**
- **Schrittliste im bestehenden HUD-Block** (Konzept Option T1; `TDEinsatz.cpp`, `StarthilfeZeile`, aufgerufen in `AktualisiereToDo` alle 3 s): In jedem neuen Einsatz (auch Endlos) steht über der Aufgabe bzw. „Noch baubar“ eine eigene Zeile `STARTHILFE n/11: <offener Schritt>  ·  danach: <nächster Schritt>`; ist der offene Schritt erst nach einer Welle dran: `STARTHILFE n/11: Wehre Welle N ab - danach: …`.
- **11 Schritte**, jeder hakt sich am Weltzustand selbst ab und bleibt erledigt (`ATDDefenseCore::mStarthilfe`, Bit je Schritt, im Spielstand): 1 HUB steht, 2 Miner auf einem Eisenerz-Vorkommen, 3 eine Maschine stellt Eisenbarren her, 4 eine Maschine stellt Armierungsbolzen her (Rohbolzen oder Spielrezept), 5 ein Bolzenturm hat ein verbundenes Eingangsband, 6 ein Bolzenturm hat Strom, 7 Welle 1 gestartet, 8 AWESOME-Shop steht, 9 Bolzenturm oder Miner im Laden/Shop gekauft, 10 MAM steht, 11 ein MAM-Knoten erforscht. Shop-Schritte ab `Einsatz.Shop.AbWelle`, MAM und Forschung ab `Einsatz.Mam.AbWelle` geschafften Wellen.
- **Ende** nach `Einsatz.Starthilfe.BisWelle` (3) geschafften Wellen oder wenn alle 11 erledigt sind, mit einer Chatzeile (Deutsch/Englisch). Logzeilen: `Starthilfe: Schritt N offen (n/11 erledigt)` bei jedem Wechsel, `Starthilfe: Schritt N erledigt (<Text>)`, `Starthilfe beendet: n von 11 Schritten erledigt, W Wellen geschafft`.
- **Abschaltbar:** Knopf „Starthilfe: an/aus“ im Kern-Menü (sichtbar, solange die Starthilfe läuft; neuer Fernruf `Server_Starthilfe`, Aktion `ETDAktion::Starthilfe`, gilt für alle Spieler, gespeichert am Kern `mStarthilfeAus`), Chatbefehl `/td starthilfe aus|an` (Host), für alle Spiele `Einsatz.Starthilfe` 0. Abgeschaltet wird nichts abgehakt und keine Zeile gezeigt; wieder an hakt sofort nach.
- **Koop:** Der Host wertet aus, die Zeile kommt in beiden Sprachen mit der HUD-Zeile (`mHudZeile`/`mHudZeileEn`) beim Mitspieler an; Schalterstand über `ATDZustand` (`mStarthilfeAus`, `mStarthilfeEnde`).
- **Selbsttest:** neue Prüfung `Starthilfe` (erledigte Schritte, Ende, Zeile in der HUD) und Fernruf-Schritt `Starthilfe` (`"an"`) in `TDAutotest.cpp`; Pläne `Starthilfe` (alle 11 Schritte über HUB, Fabrik-Linie, Strom, Welle 1, Shop-Kauf, Welle 2, MAM, Forschung; Fotos der HUD) und `Starthilfe-Schalter` (Gegenprobe: aus = keine Zeile, nichts abgehakt; Foto Kern-Menü mit Schalter, Knöpfe im Bild; Chatbefehl).
- Neue ADA-Sätze gibt es nicht (Konzept: optional für Schritte 2 und 5); die Ansagen für HUB, Shop und MAM bleiben.

**Warum:** Marius 02.12.2026, Entscheidungen 7 (Schritte im HUD-Block) und 8 (in jedem neuen Einsatz bis Welle 3, abschaltbar) zu `Notizen/Konzept-Livetest-Punkte-2026-12-02.md` Abschnitt 4: Der Einstieg nannte die Sondergebäude, aber nicht, wie man den ersten Turm versorgt.

**Stand:** gebaut (Editor kompiliert), im Spiel nicht getestet. Nicht paketiert. Offen: Ob das Bauen der HUB per Autotest-`baue` (Handelsposten direkt gesetzt) im Spiel klappt, zeigt erst der Plan; die Statusleiste wird während der Starthilfe eine Zeile höher (Turmsteuerung misst die Statusleiste, L19) – im Spiel ansehen; Koop mit zwei Instanzen nicht geprüft.

**Stand 02.12. nachmittags:** paketiert, **im Log belegt**: `Starthilfe-Schalter` bestanden (`Livetest0212`), `Starthilfe` bestanden im Nachlauf `Livetest0212b` (alle 11 Schritte, Zeile verschwindet). Planänderung: Die HUB steht jetzt 80 m vom Kern (`winkel`/`abstand`); ohne setzte der Prüfstand sie auf die Plattform und nahm dem Kern das Netz, Welle 1 hing (Lauf 15:06). Wartet auf Ingame-Test: Tutorial-Gefühl, HUD-Höhe.

**Changelog EN:** New "Getting started" steps: until wave 3 of every new operation the status bar walks you from the first Miner on iron to your first MAM research, and each step ticks itself off as your world fulfils it. Turn it off in the Core Menu or with /td starthilfe aus; in co-op every player sees it.

**Changelog DE:** Neue Starthilfe: Bis Welle 3 jedes neuen Einsatzes führt dich die Statusleiste vom ersten Miner auf Eisen bis zur ersten MAM-Forschung, jeder Schritt hakt sich selbst ab, sobald deine Welt ihn erfüllt. Abschalten im Kern-Menü oder mit /td starthilfe aus; im Koop sieht sie jeder Spieler.
