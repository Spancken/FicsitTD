---
titel: Simulator - Abnahme des Modells mit Fehlerband (Summen über 15 Wellen, Ampel grün/gelb/rot, Hebelprobe)
typ: intern
modi: einsatz, karten
sichtbar: nein
doku: nicht-noetig
simulation: ja
tests: Strat-Gewehr-Tesla-Mess, Strat-Gewehr-Nobelisk-Mess, Strat-MonoBolzen-Mess, Strat-Gewehr-Flamme-Mess, Strat-MonoTesla-Vor-W50-Mess
experiment:
---

**Was:** Nur Werkzeuge, kein Spielcode. Umsetzung des Konzepts `Satisfactory/Notizen/Konzept-Abnahme-Modell-2026-12-21.md`, von Marius am 21.12. angenommen. Ersetzt das Bestanden je Phase (Baustein C vom 17.12.).

- **`abgleich.py`:**
  - Summenprüfung über 15 Wellen je Plan. Daraus das Fehlerband u: je Plan und für die Mischung der Stufe.
  - Band der Stufen-Erfolge bei Verlust ×(1 ± u), gerechnet mit 3 Wellen-Zufällen. Der Verlust wird über die Kern-LP verschoben.
  - Linien-Band für die Ampel und eine automatische Hebelprobe zwischen zwei Balance-Ständen.
  - Spiel-Kennzahlen (Spannung je Phase, Glückswelle) aus den Messläufen guter Pläne.
  - Phasen und Fallwelle nur noch als Anzeige; „nachmessen“ entfällt. Exit 0/1/2.
- **`eiche_durchbruch.py --kreuz`** schreibt das Fehlerband außerhalb der Eichung nach `fehlerband_kreuz.json`. Der Abgleich nimmt je Wert das Größere.
- **`hebelkurve.py`, `sim_alle_modi.py`:**
  - Ampel und Hebelkurven legen das Band aus dem Abgleich um ihre Mitte.
  - Ampel grün = ganzes Band im Ziel, gelb = Mitte im Ziel, rot = Mitte außerhalb.
  - „Ziel bei“ nennt die Werte für die Bandränder.
  - Spannung je Phase und Glückswelle kommen aus dem Spiel.
- **Paket `Balance-Kontrolle`:** Hinweis um die Hebelprobe ergänzt.

**Warum:** Drei Umbauten des Verlustmodells (Durchlass, Kernzone, Gegnerart) kamen nicht über 74/109 Phasen. Ein Wiederholungslauf desselben Plans trifft 96/109. Der Modellfehler ist also systematisch je Plan, im Mittel ±0. Über 15 und 30 Wellen ist das Modell im RMS so genau wie ein Wiederholungslauf. Die Balance braucht Summen und Hebel, keine 5-Wellen-Form.

**Nachweis:**

- Kreuzprüfung 21.12. (`kreuz_fehlerband_1221.txt`): u je Plan 14,5 %, Mischung 6,6 %, Mittel +0,8 %. In der Eichung 13,8 % / 6,2 %.
- Abgleich 21.12. (`abgleich_abnahme4_1221.txt`): bestanden, 19 gewertete Läufe. Erfolg bei Verlust ×(1+u) / ×1 / ×(1−u): Normal 68 / 70 / 72 %, Hart 40 / 51 / 53 %, Albtraum 31 / 36 / 41 %.
- Mit der ursprünglichen Regel „höchstens 10 Punkte je Seite“ fiel Hart knapp durch. Danach auf die halbe Bandbreite umgestellt, von Marius am 22.12. bestätigt.
- **Offen:** `sim_alle_modi.py` brach am 21.12. ohne Ausgabe ab (Exit 4, Ursache unbekannt). Ampel und Hebelkurven mit Band sind noch nicht geprüft.

**Changelog EN:** –

**Changelog DE:** –
