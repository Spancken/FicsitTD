---
titel: Balance ohne Dauertest - Messlauf, Abgleich je Phase, Hebelkurven
typ: intern
modi: einsatz, karten
sichtbar: nein
doku: ja
simulation: ja
tests: Strat-Gewehr-Tesla-Mess, Strat-Gewehr-Nobelisk-Mess
experiment:
---

**Was:** Umsetzung des Konzepts `Satisfactory/Notizen/Konzept-Balance-ohne-Dauertest-2026-12-17.md` (Marius 17.12.: „Ja, umsetzen“).

- **Messlauf im Spiel (Baustein B):** Neuer Balance-Schlüssel `Test.KernMesslauf` (Standard 0, `TDBalance.cpp`).
  - Mit 1 nimmt der Abwehrkern Schaden, Schild und Heilung wie sonst, fällt aber nicht. Er bleibt bei 1 LP (`TDDefenseCore::ApplyTDDamage`).
  - Die Welle, in der er gefallen wäre, steht einmal im Log: `Messlauf: Abwehrkern … waere in Welle N gefallen`.
  - `Metriken.csv` `Kernverlust_Proz` zählt im Messlauf den vollen Schaden nach dem Schild (`mMessSchadenNachSchild`), nicht die Differenz der Lebenspunkte. Dazu kommt je Welle die Logzeile `Messlauf Welle N: Kernschaden nach Schild …`.
  - Für Spieler hat das keine Wirkung. Nur Testpläne setzen den Schlüssel.
- **Messpläne und Pakete:** `Tools/Simulator/erzeuge_messplaene.py` erzeugt:
  - `Strat-Gewehr-Tesla-Mess` und `Strat-Gewehr-Nobelisk-Mess`: gleicher Ausbau wie die Strat-Pläne, dazu der Schalter, ohne Prüfung `KernLebt`.
  - Paket `Balance-Kontrolle`: je Plan ein Messlauf, etwa 35 min. Das ist der Bestätigungslauf nach einer Zahl an einem Hebel.
  - Paket `Mess-Streuung`: je Plan drei Messläufe, etwa 100 min, einmalig.
  - Das bisherige Paket `Streuung` (Referenzpläne) bleibt unverändert.
- **`abgleich.py` neu (Baustein C):**
  - Verglichen wird der Kernschaden je Phase (5 Wellen) zwischen dem Mittel der Spielläufe und dem Median des Modells, statt der Fallwelle.
  - Toleranz je Phase = halbe Spannweite der Mess-Streuung (`streuung.json`, `abgleich.py --streuung`) + 5 Punkte. Ohne Messung gelten 15 Punkte.
  - Daneben mit weniger als 3 Läufen heißt „nachmessen“ (Exit 3, das Werkzeug nennt die Pläne). Daneben mit 3 Läufen heißt „nicht bestanden“: Das Modell muss geeicht werden.
  - Das Modell spielt den Plan als Messlauf. Gefallene alte Läufe zählen mit den vollständigen Phasen vor ihrer Fallwelle. Messpläne und Normalpläne teilen sich eine Gruppe.
  - Fallwelle und Kippe werden nur noch angezeigt (mit dem Anteil der Modellläufe, die bis dahin fallen).
- **Hebelkurven und Zielbild-Ampel (Bausteine A und D):**
  - `Tools/Simulator/hebelkurve.py` rechnet je Hebel den Erfolg bis W50 über einen Wertebereich, parallel auf allen Kernen.
  - Die Hebel sind: Gegnerleben je Stufe, Gegnerzahl je Stufe, `Wellen.NeueFrontAnteil`, Startkapital. Dazu kommt der Wert, an dem die Kurve das Stufenziel trifft.
  - Die Zielbild-Ampel prüft dieselben Läufe gegen Baustein A.
  - `sim_alle_modi.py` setzt beides in jeden Bericht (`--ohne-hebel` spart etwa 1 min). Die Ampel ändert den Exit-Code nicht.

**Warum:** Marius 17.12. nach dem dritten durchgefallenen Abgleich: kein „200 mal durchtesten“ und keine Kette kleiner Regelfragen. Die Fallwelle ist ein Kipppunkt. Derselbe Plan fiel im Spiel in W12/W16/W16/W16 und im Modell zu 18 von 40 in W16, der Rest in W19–27. Eine Prüfung gegen diesen Punkt fällt zufällig durch. Der Kernschaden je Phase ist dagegen stetig. Er ist mit einem unverwundbaren Kern in jedem Lauf vollständig messbar.

**Abgelöst:** die Prüfregeln vom 24.11. (Fallwelle ±2, Kern ±15 Punkte), vom 14.12. (Kippregel) und vom 16.12. (±2 Wellen, Streuung so lassen).

**Nachweis:**

- `python abgleich.py` (neu) mit den vorhandenen Läufen ab 13.12.: bestanden, 9 gewertete Läufe in 5 Gruppen, alle Phasen in der Standardtoleranz 15. Der Lauf vom 17.12. (Gewehr-Tesla, Anteil 0,5) liegt bei P1 26/36, P2 66/67, P3 42/49. Vorher fiel er an der Fallwelle durch (W16 gegen Modell-Median 20,5).
- `python hebelkurve.py`: 78 s. Gegnerleben Albtraum trifft 20 % bei 1,66 (heute 1,5 → 36 %), Hart 35 % bei 1,45, Normal 50 % bei 1,39.
- Ampel heute rot:
  - Albtraum 36 %
  - stärkste Linie Mono Gewehr 100 % auf Normal
  - Breit 25 Punkte unter Mono
  - Kernschaden je Phase fällt P1→P2 und P9→P10
  - größte Einzelwelle guter Pläne 32 Punkte (Ziel ≤ 25)
- Build grün (Editor + Paketieren).
- Messlauf im Spiel belegt (17./18.12., 7 Läufe Gewehr-Tesla-Mess/Gewehr-Nobelisk-Mess, Paket `Balance-Kontrolle` 18.12. zweimal grün): Log „Messlauf: Abwehrkern … waere in Welle N gefallen, laeuft weiter“, alle Läufe spielen 30 Wellen.
- Korrektur 17.12.: `erzeuge_messplaene.py` schrieb die geänderten Schritte nicht zurück (`m["Schritte"] = schritte` fehlte), der erste Lauf hatte keinen Schalter. Korrektur 18.12.: `--streuung` wertet jede Phase über alle Läufe aus, die sie ganz gespielt haben (ein abgebrochener Lauf strich vorher P6), der Stern „ohne Streuungsmessung“ gilt je Phase.
- Streuung 18.12. (`streuung.json`, halbe Spannweite): Gewehr-Tesla P1–P6 5,9/7,0/2,8/6,0/1,8/9,3 Punkte (4 Läufe), Gewehr-Nobelisk 3,0/4,4/5,9/17,5/12,2/21,2 (3 Läufe).
- Abgleich 18.12. (`E:\Modding\Logs\abgleich_1218b.txt`): **nicht bestanden**. Gewehr-Tesla P4 70/41 (±11), Gewehr-Nobelisk P1 57/70 (±8), P4 97/56 (±22), P5 125/89 (±17). Je Welle: W16 Spiel 38 gegen Modell 22 (Tesla) und 72 gegen 42 (Nobelisk), Nobelisk W24/W26 Spiel 0 gegen 11/15 und W25/W27 Spiel 51/50 gegen 33/24. Alle anderen Wellen liegen innerhalb ±8. Nach Baustein E ist das Klasse 2 (Modell eichen).
