---
titel: Modell eichen - Munition wie gespielt, Prüfstand-Rezeptwechsel, gespielte Wellen nachspielen
typ: intern
modi: einsatz, karten
sichtbar: nein
doku: ja
simulation: ja
tests: Strat-Gewehr-Tesla-Mess, Strat-Gewehr-Nobelisk-Mess
experiment:
---

**Was:** Klasse 2 nach dem nicht bestandenen Abgleich vom 18.12. (Marius: „Erst Modell eichen“). Drei Ursachen, je an der Stelle behoben, an der sie entstehen.

- **Munition im Modell (Simulator):**
  - `balance_kreislauf.REZEPT_MUNITION` kannte nur sechs Turmrezepte. Bei einem unbekannten Rezept behielt der Modell-Turm seine bisherige Munition: Gas-Nobelisk, Zielsuch-, Brand- und Turbomunition fielen so unter den Tisch.
  - Folge im Gewehr-Nobelisk-Plan ab W17: Nenn-DPS im Modell 609, im Spiel 512, weil das Modell Nobelisk mit 150 Schaden rechnete statt Gas mit 20.
  - Jetzt baut sich die Tabelle aus `strategien.SCHUSS_REZEPT` und enthält alle Rezepte.
- **Rezeptwechsel im Prüfstand (Mod, C++):**
  - `UFGBuildableManufacturer::SetRecipe` verweigert den Wechsel, solange Munition im Eingang liegt. Im Log steht dann „SetRecipe … failed because the input inventory has not been cleared“.
  - `TDAutotest` hat den Wechsel trotzdem als „umgestellt“ gezählt. Bolzen- und Gewehrtürme bekommen beim Bau Startmunition und schossen deshalb den ganzen Lauf ihr Standardrezept, Aufwerten mit neuem Rezept wirkte an keinem Turm.
  - Beleg: Bilanz W27 „Gewehrturm Level 4, Munition Gewehrmunition“, obwohl der Plan Turbo vorsieht.
  - Neu: `ATDTurretBase::WechsleRezeptTest` leert den Eingang wie ein Spieler, setzt das Rezept, prüft es und legt die Startmunition des neuen Rezepts ein. `baue` und `aufwerten` zählen nur echte Wechsel; scheitert einer, ist der Schritt rot.
- **Modell spielt den alten Prüfstand nach (Simulator):**
  - `messungen.PRUEFSTAND_STAENDE` hat einen neuen Stand: bis zur DLL vom 18.12. 07:52:26 gilt `PruefstandRezeptwechsel 0`.
  - In diesem Stand behält jeder Modell-Turm, was er im Spiel wirklich geschossen hat. `FesterLauf` führt die Munition dafür je Turm, `kampf` fragt sie über `turm_munition` ab.
  - Neue dritte Spalte „nur anzeigen“ je Stand. Bisher galt jeder ältere Prüfstand-Stand als „Rasterplätze“, die neuen Messläufe wären aus der Wertung gefallen. Jetzt sind nur die Rasterplätze „nur anzeigen“.
  - Alte Stände: „nachmessen“ zählt dort wie „daneben“.
- **Gespielte Wellen nachspielen (Mod + Simulator):**
  - Die Wellen sind je Kernort fest (`PlanFuer`). Bisher verglich der Abgleich sie mit dem Median über 40 Zufallswellen, das mischte den Aufbau-Unterschied in den Modellfehler (W29: Spiel 81641 LP, Modell im Mittel 61433).
  - Neu schreibt `TDWaveSubsystem` zum Wellenstart `Saved/FicsitTD/Wellenplaene.csv`: Art, LP je Gegner und Anzahl, dazu Elite.
  - `abgleich.py` und `eiche_durchbruch.py` spielen Läufe mit diesem Protokoll mit genau diesen Wellen nach, eigene Gruppe je Wellenplan („Wellen wie gespielt“). Ohne Protokoll (Läufe vor dem 18.12.) bleibt es bei Zufallswellen.
- **Eichung (`eiche_durchbruch.py`):**
  - Messpläne (`*-Mess`) gehören jetzt zu ihrem Plan, vorher fielen sie aus der Eichung.
  - Das Nachspiel nutzt den Prüfstand-Stand der Zeit.
  - Zweimal mit `--je-turmart --schreiben` geeicht (966 Wellen aus 6 Plänen).

**Warum:** Der Abgleich vom 18.12. fiel bei W16 (Faktor 1,7) und bei Nobelisk W24–W27 durch. Die Nenn-DPS des Modells wich beim Nobelisk um 48,5 je Werfer ab. Ein Abgleich prüft nur dann das Modell, wenn das Modell dasselbe spielt wie der Prüfstand, mit gleicher Munition und gleichen Wellen.

**Nachweis:**

- Nenn-DPS je Welle Modell gegen Spiel (Gewehr-Nobelisk): W16 385/385, W17 512/512, W21 519/520, W26 752/752. Vorher 472/709 und 1594 mit der vollen Tabelle, 609 mit der alten.
- Wirkgrad je Turmart im Spiel (Schaden im Spiel geteilt durch Modell-Wirk-DPS × Wellendauer):

  | Turmart | Wirkgrad |
  |---|---|
  | Gewehr | 0,44–0,54 |
  | Bolzen | 0,38–0,50 |
  | Tesla | 0,17–0,27 |
  | Gas-Nobelisk | 0,24–0,37 |

  Das Modell überschätzt Flächen- und Kettenschaden. Das gleichen die geeichten `Mehrziel_<Typ>` aus.
- Eichung: Fehler 47654 → 40439. Gewehr-Nobelisk ab W13: Spiel 19,9, Modell 20,6 (vorher 13,2).
  - Neue Annahmen: DurchbruchGrundQ 6,74, GrundP 2,42, Sprung 5,06, A 0,044, B 1,35, Breite 0,26, AltFront 0,48.
  - Mehrziel: Bolzen 0,739, Nobelisk 0,677 (vorher 0,961), Flamme 0,716, Tesla 0,85.
  - Vorher-Stand: `Tools/Simulator/strategie_annahmen_vor_eiche_durchbruch.json` (schreibt das Werkzeug) und git.
- Abgleich 08:20 (`E:\Modding\Logs\abgleich_1218c.txt`): **nicht bestanden**, aber deutlich näher.
  - Nobelisk P4 97/78 und P5 125/109 jetzt in der Toleranz (vorher 56 und 89). Offen sind Nobelisk P1 57/69 und P3 89/104, Tesla P3 45/56 und P4 70/38 (W16).
  - Ob W16 und die frühen Wellen am Wellenaufbau liegen, zeigen erst Messläufe mit Wellenprotokoll.
- Build grün (zweimal, Prüfung 0 Fehler), DLL 18.12. 07:52:26.
- Im Spiel noch **nicht** belegt: Rezeptwechsel (Log „Rezept gewechselt auf …“, Bilanz „Munition Turbomunition“), `Wellenplaene.csv`, Abgleich mit „Wellen wie gespielt“. Dafür Paket `Mess-Streuung` (etwa 100 min). Danach `abgleich.py --streuung` und `abgleich.py`, weil der neue Prüfstand-Stand neue Streuung braucht.
- Simulation nachgezogen (`sim_alle_modi.py --aus Ausgabe/sim_1218`, meldet „Modell nicht bestätigt“). Laut Hebelkurven mit den neuen Annahmen trifft Normal 43 % (Ziel 50 % bei Gegnerleben 1,076, heute 1,25). Hart liegt bei 24 % (Ziel 35 % bei 1,296), Albtraum bei 18 % (Ziel 20 % bei 1,465). Der Vorschlag Albtraum 1,66 vom 17.12. ist damit hinfällig. Balance-Änderungen erst nach bestandenem Abgleich.

**Testfenster 18.12. nachmittags (Paket `Mess-Streuung`, 6 Läufe, Bericht `Testberichte/2026-12-18_1601_Mess-Streuung.md`):**

- Rezeptwechsel im Spiel belegt: „Rezept gewechselt auf Recipe_TD_Gun_Brand_C“, kein gescheiterter Wechsel. Bilanz: Gewehre schießen Brand-, Zielsuch- und Turbomunition. Nenn-DPS Modell = Spiel in jeder Welle (W27 1594/1594 und 2189/2189).
- Wellenprotokoll belegt: `Wellenplaene.csv` hat alle 180 Wellen. Die Wellen eines Plans streuen um 1 bis 3 Gegner (Spitter-Variante, Nachzügler).
  - Deshalb gruppiert `abgleich.py` jetzt nach Plan und Stand (`gruppen_modell`), nicht mehr nach exakter Kennung. Jeder Lauf hat weiter sein eigenes Nachspiel, die Modellseite der Gruppe ist der Mittelwert. Mit der exakten Kennung kam keine Streuung zustande.
- Die 4 roten Prüfungen sind alle „Sicherheitsnetz Festgefahren versetzt“ (1 bis 3 Stinger je Lauf). Der Ort liegt etwa 300 m vor dem Kern (X −262 000, Y −139 000/−140 800, Klippe). Das gab es dort schon am 17.12. (Front-Messung, Mess-Streuung), es hat also nichts mit dieser Änderung zu tun. Offen als eigener Punkt.
- Streuung neu (`streuung.json`, neuer Prüfstand-Stand):
  - Tesla P1–P6: 1,7 / 7,4 / 6,3 / 1,9 / 3,1 / 1,4
  - Nobelisk P1–P6: 8,1 / 12,5 / 6,3 / 5,5 / 10,3 / 5,3
- Abgleich 16:03 **nicht bestanden**: Mit echter Munition verliert das Spiel spät weniger Kern als das Modell. Tesla mit gespielten Wellen P4 49/39, P5 14/22, P6 13/31; Nobelisk P1 50/69, P3 69/88, P5 58/81.
  - Wirkgrad der Gewehr-Spezialmunition: Brand 0,36–0,38, Turbo 0,35, Zielsuch 0,48 bei Standard 0,25–0,42. Ein eigener Munitionsfehler ist das also nicht.
- Eichung auf alle Läufe: Fehler 45132 → 44771, nicht geschrieben (bringt nichts).
- Probe-Eichung nur auf die 6 neuen Läufe (geschrieben, Abgleich gerechnet, danach wiederhergestellt): Fehler 4695 → 2542. Nobelisk mit gespielten Wellen besteht in allen 6 Phasen, die alten Gruppen mit altem Balance-Stand bleiben grün.
  - Daneben bleiben Tesla W16–W20 (P4 49/37, P6 13/24) und die Läufe mit altem Prüfstand.
  - Werte: GrundQ 12,9, AltFront 1,0 (Grenze), Mehrziel Tesla 0,61. Auf 2 Plänen ist das zu schmal, Flamme und Bolzen sind kaum belegt.
  - Ergebnis in `E:\Modding\Logs\abgleich_1218_probe_nurneu.md`, gültig sind weiter die Annahmen der Eichung vom Vormittag.

**Marius 18.12. abends: „Breite Messbasis“. Vorbereitet:**

- `messungen.PRUEFSTAND_STAENDE`: Läufe vor dem Rezeptwechsel-Fix (bis 18.12. 07:52:26) zählen im Abgleich nur noch als Anzeige, so wie am 17.12. die Rasterläufe. `eiche_durchbruch.py` eicht nur noch auf Läufe, die im Abgleich zählen.
- `abgleich.py`: Gruppen mit altem Prüfstand heißen „[Prüfstand bis …]“, nur echte Rasterläufe „[Rasterplätze]“. Vorher trugen beide denselben Namen und überschrieben sich gegenseitig in der Liste (sichtbar: 27 statt 35 angezeigte Läufe).
- `erzeuge_messplaene.py`: neue Messpläne `Strat-MonoBolzen-Mess`, `Strat-Gewehr-Flamme-Mess`, `Strat-MonoTesla-Vor-W50-Mess` und Paket `Mess-Basis` (je zwei Läufe, etwa 150 min).
  - P12-K1-Bolzen fehlt bewusst: Der Plan geht nur bis W10 und hat keinen Schritt „td kern stop“. Bolzen deckt MonoBolzen ab.
  - Der Generator schreibt eine Plandatei nur noch, wenn sich ihr Inhalt ändert. Das Neuschreiben hatte die heutigen Messläufe aus dem Abgleich geworfen, weil der Abgleich Läufe verwirft, die älter sind als die Plandatei. Die Zeit der beiden Dateien ist auf 17.12. 17:00 zurückgesetzt, ihr Inhalt war unverändert.
- Abgleich danach: 6 gewertete Läufe in 2 Gruppen, nicht bestanden (Werte wie 16:03).
- Nächster Schritt: Testfenster `Mess-Basis`. Danach `abgleich.py --streuung`, `eiche_durchbruch.py --je-turmart`, `abgleich.py`; anschließend Tesla W16–20 gezielt.
- Testfenster 18.12. abends (`Mess-Basis`, mit vorübergehender `Balance.json` `Wellen.SpawnKapselLuft = 0`, damit der Spawn-Fix der Stinger-Session aus ist; im Log belegt):
  - Vollständig gelaufen: MonoBolzen-Mess ×2, Gewehr-Flamme-Mess ×1.
  - Der zweite Flamme-Lauf ist halb durch, weil Marius den Rechner brauchte. Abgebrochen, `Balance.json` und `Autotest.json` gelöscht.
  - Ein erster Start mit Spawn-Fix (MonoBolzen, etwa 16:57) wurde nach wenigen Minuten abgebrochen. Er gehört nicht in die Auswertung, ebenso wenig der halbe Flamme-Lauf.
  - Offen: Flamme-Mess ×1, MonoTesla-Vor-W50-Mess ×2 (etwa 100 min, wieder mit `SpawnKapselLuft = 0`, solange der Spawn-Fix nicht abgenommen ist).

**19.12.: Mess-Basis fertig gemessen, geeicht, Abgleich**

- Testfenster 19.12. (wieder mit `Wellen.SpawnKapselLuft = 0`): Gewehr-Flamme-Mess ×3, MonoTesla-Vor-W50-Mess ×2.
- Befund Flamme: Ab W21 haben alle Fronten nur noch Teilwege, die Wellen starten ungeprüft, 178 Nachzügler werden versetzt. Das passiert in allen drei Läufen gleich (auch am 18.12.).
  - Ursache: Der Prüfstand setzt nach W20 den Flammenwerfer auf Ringplatz (12, −12), 17 m vom Kern. Dessen Netzsperre (4,3 × 4,3 m) schließt auf Fels-S8 den letzten Weg aufs Kernplateau. Vorher 4 von 4 Fronten mit vollem Weg, danach 0 von 4. Die Wegsuche endet 12 m vor dem Kern.
  - Die Prüfung vor dem Wellenstart sieht „KernZugang Unpassierbar“, findet aber keinen Bau als Sperre („unbekannt“) und startet die Welle trotzdem.
  - `TDAutotest.cpp`: Die Platzwahl des Prüfstands prüft jetzt jeden Ringplatz wie das Hologramm (`WuerdeAbriegeln` mit dem Freiraum des Turms) und überspringt ihn, wenn er den letzten Weg schließen würde. Gebaut und im Spiel gelaufen, **greift hier aber nicht**: Die Wegprüfung hält den Platz für frei. Ein Spieler bekäme dort also auch kein rotes Hologramm, das ist ein Spielfehler.
  - Vermutete Lücke in `TDLebensadern.cpp`: Die Wegprüfung lässt die letzten 14 m vor dem Kern aus (`KernZugang.WegpruefungKernFrei`) und rechnet nur 0,6 m Rand, das Netz hält aber den Körperradius der Gegner Abstand zur Sperre. Noch nicht im Spiel nachgewiesen.
- Befund MonoTesla: In W45 bleibt eine Manta 30 m über dem Kern, keine Teslaspule trifft sie. Im Messlauf fällt der Kern nicht, die Welle endet nie, das Testskript bricht nach 12 min Stillstand ab. W1–44 sind gemessen.
- `messungen.py`:
  - Ein Lauf endet für Eichung und Abgleich vor der ersten Welle, die mit ungeprüften Fronten startete (Logzeile „startet mit ungeprueften Fronten“, `ungepruefte_starts`). Dort hat der Prüfstand nicht wie ein guter Spieler gebaut. Betrifft nur die Flamme-Läufe (bis W20).
  - `EXPERIMENTE`: Zeitfenster mit Experiment-Läufen, die nicht in Eichung und Abgleich gehören. Ab 19.12. 08:49 läuft das Paket `Stinger-Spalt` mit Spawn-Fix (noch nicht angenommen).
- `abgleich.py`: Ein abgebrochener Messlauf zählt mit seinen vollständigen Phasen (vorher fiel er ganz heraus). Anzeige „bis W.. gemessen“.
- Streuung neu: MonoBolzen 2 Läufe, Gewehr-Flamme 5 (P1–P4), MonoTesla-Vor-W50 2 (P1–P8), dazu Tesla und Nobelisk.
- Eichung auf alle gültigen Läufe (415 Wellen aus 5 Plänen): Fehler 183 267 → 29 422, **geschrieben**. GrundQ 6,29, GrundP 1,69, Sprung 4,43, A 0,043, B 1,25, Breite 0,005 (untere Grenze, Übergang wird zur Stufe), AltFront 0,95, Mehrziel Bolzen 1,22, Nobelisk 0,82, Flamme 1,0 (nicht bestimmbar), Tesla 0,73. Sicherung: `strategie_annahmen_vor_eiche_durchbruch.json` im Archiv.
  - Zweiter Durchgang: 29 619 → 29 472, nicht geschrieben (ausgereizt).
- Abgleich 19.12. **nicht bestanden** (15 gewertete Läufe in 5 Gruppen, `E:\Modding\Logs\abgleich_1219.txt`):
  - Tesla W16–20 (P4) passt jetzt: 49/51. Daneben P5 14/34, P6 13/47.
  - Nobelisk P3 69/89, P4 66/45, P6 10/23. MonoBolzen P1, P2, P4–P6. Flamme P1, P2, P4. MonoTesla P1–P4, P6–P8.
  - Je Plan stimmen die Mittel (bis W12 und ab W13 je höchstens 2 Punkte daneben), die Verteilung auf die Phasen nicht. Das ist eine Frage des Modellaufbaus, nicht der Zahlenwerte.
