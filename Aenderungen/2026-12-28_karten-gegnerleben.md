---
titel: Karten – eigenes Gegnerleben je Karte (Serpentine 2,5, Gabelung 1,15, Spirale 2,25)
typ: balance
modi: karten
sichtbar: ja
doku: ja
simulation: ja
tests: Gegnerleben-Karte, Karte-Mess-Serpentine, Karte-Mess-Gabelung, Karte-Mess-Spirale, Karte-Flieger, Karte-Pruefstand-Serpentine, Karte-Pruefstand-Gabelung, Karte-Pruefstand-Spirale
experiment:
---

**Was:** Jede Karte hat in ihrer Datei (`Karten/<Id>.json`) einen Wert `lpFaktor`. Er multipliziert das Leben aller Gegner auf dieser Karte, auch das der Mantas: Serpentine 2,5, Gabelung 1,15, Spirale 2,25 (bis 29.12.: 2,0 / 1,0 / 2,0). Auf Karten zählt das Nachzügler-Netz die Wartezeit hinter einem Vordermann nicht mehr als Stillstand (`PruefeNachzuegler`). Im Code liefert ihn `UTDWaveSubsystem::ModusLPFaktor` (vorher `EinsatzLPFaktor`). Einsatz, Endlos und Bohrung rechnen wie bisher. Der Faktor zählt nicht zum Wellenwachstum, Fliegerschaden und Handwaffen ändern sich also nicht. `budgetFaktor` bleibt überall 1,0, die Herausforderung bei 12 / 14 / 10 Plätzen.

**Warum:** Fahrplan 0.15, K10 (Marius 28.12.: „Ja, einbauen“). Vorher war die mittlere Karte die schwerste. Mehr Budget half kaum, weil eine Welle höchstens 120 Gegner hat. Rechnung in `Tools/Simulator/sim_karten.py`. Am 29.12. nach zwei Probeläufen angehoben (Marius: „Neue Werte nehmen“); berechnete Siege auf Normal/Hart/Albtraum: Serpentine 77/59/49, Gabelung 67/43/40, Spirale 72/47/16 %.

**Tests:**
- `Gegnerleben-Karte` erwartet auf der Serpentine jetzt 3,125 (1,25 × 2,5), ebenso `Karte-Start-En`.
- `Karte-Pruefstand-*` und `Karte-Flieger` teilen den Grundwert durch den `lpFaktor` ihrer Karte, damit die Gegner so viel Leben haben wie in den früheren Läufen. Alle vier Pläne setzen am Ende die heutigen Standardwerte zurück (Hart 1,4, Albtraum 1,5).
- Neues Paket `Karten-Mess`: je Karte ein Lauf W1–50 auf Normal mit allen Turmarten und gemessenem Kernschaden. Pläne und Vorhersage erzeugt `Tools/Simulator/karten_messplaene.py`; die Vorhersage steht vor dem Lauf in `karten_mess_vorhersage.json`.

**Stand:** Die Werte vom 29.12. und die Netz-Korrektur sind gebaut und im Spiel belegt: Paket `Karten-Werte` 7/7 bestanden, 0 Sicherheitsnetze (Bericht `2026-12-29_0931_Karten-Werte`). Das Folgende gilt für die Werte 2,0 / 1,0 / 2,0, am 28.12.2026 im Spiel gelaufen: Der Faktor wirkt (Welle 1 auf Normal × 2,5 / 1,25 / 2,5), die angepassten älteren Karten-Pläne sind grün. Die Siegquoten sind weiter Schätzungen: Die Serpentine ist im Spiel deutlich leichter als im Modell (W32 9,7 % statt 99,9 % Kernschaden), die Gabelung liegt in der Summe nah, die erste Spirale-Messung war ungültig (Testfigur stand im Weg), die Wiederholung ist gültig. Das Kartenmodell ist danach korrigiert (Kombos, Drehzeit, Nachschubregel, Kapselradien, Platz am Kern, Kernschild gegen Flieger; Vergleich mit `karten_nachspiel.py`) und mit zwei Probeläufen auf Hart bestätigt (Paket `Karten-Probe`). Es rechnet für die eingebauten Werte Serpentine 84/83/79, Gabelung 72/64/66, Spirale 84/68/59 % (Normal/Hart/Albtraum). Offen: Auf der Serpentine wurde ein in der Schlange wartender Klippen-Hog als Nachzügler versetzt, auf der Spirale klemmte einer an einer Innenecke.

**Changelog EN:** Maps: each map has its own enemy health. Enemies on Switchback and Spiral have more than twice as much health, on Fork 15 % more. Enemies waiting in line in front of the Core are no longer moved.

**Changelog DE:** Karten: Jede Karte hat ein eigenes Gegnerleben. Auf Serpentine und Spirale haben Gegner mehr als doppelt so viel Leben, auf der Gabelung 15 % mehr. Gegner, die vor dem Kern in der Schlange warten, werden nicht mehr versetzt.
