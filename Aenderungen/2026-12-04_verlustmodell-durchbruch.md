---
titel: Simulator - Kernverlust als Durchbruch statt glatter Kurve
typ: intern
modi: alle
sichtbar: nein
doku: nein
simulation: abgleich
tests: keine
experiment:
---

**Was:** `strategien.Lauf.kampf` rechnet den Kernverlust mit `VerlustModell` „Durchbruch“: kleiner Grundverlust `DurchbruchGrundQ · Q^DurchbruchGrundP` plus eine Stufe `DurchbruchSprung`, sobald Q die Schwelle `DurchbruchA · Türme^DurchbruchB` überschreitet (Breite `DurchbruchBreite`). Streuung und Ausreißer der alten Kurve entfallen in diesem Modell. Neues Werkzeug `Tools/Simulator/eiche_durchbruch.py` eicht die sechs Werte an `messungen.py` (Q aus dem Modell-Nachspiel je Plan) und schreibt sie mit Quelle nach `strategie_annahmen.json` (Sicherung in `Archiv/`). Die alte Kurve bleibt abrufbar, wenn `VerlustModell` fehlt.

**Warum:** Spur S im Fahrplan 0.15. In Testfenster 1+2 (03.12.) traf das Modell-Q das Spiel-Q, der Verlust aber nicht: Im Spiel bricht eine Welle an einer Schwelle durch (P12-K1 W5: 29 von 37 Hogs am Kern, 44 % Kern), darunter bleibt der Verlust klein. Mit der alten Kurve bestand kein Plan den Abgleich, MonoTesla fiel im Modell W51 statt W37.

**Stand:** Nachweis ohne Spiel (Simulator). 04.12. `abgleich.py --ab "2026-12-03 11:00"`: P12-K1 ja (Fallwelle 9 gegen 8/8), Gewehr-Tesla ja (11 gegen 11/9), MonoTesla ja (39 gegen 38/37), MonoBolzen nein (Fallwelle 24 gegen 22/22 ok, Kern im Mittel 18 statt ≤ 15 Punkte). Vorher 0 von 4. Die Bänder bleiben gesperrt (Pipeline: Modell nicht bestätigt). Offen: MonoBolzen W5–8 zu mild, W9–12 zu streng; braucht die Läufe aus Testfenster 3.
