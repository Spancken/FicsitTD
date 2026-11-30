---
titel: Fabrik-Prüfstand baut außerhalb des Rings „instabiler Boden“
typ: intern
modi: einsatz
sichtbar: nein
doku: nein
simulation: nicht-noetig
tests: Fabrik-Ring, Fabrik-F1, Fabrik-F3-Endlos, Fabrik-F4-Bohrung
experiment:
---

**Was:** Der Fabrik-Prüfstand (`TDFabrikPruefstand.cpp`) setzt Fabrikgebäude jetzt mindestens Ring + 7 m vom Kern (`TDPruefRing`, aus `Einsatz.Ring.Radius`): Erzkette (Schmelzöfen, Stangen- und Bolzen-Konstrukteure), Lager und Biomasse-Brenner. Liegt der Erzknoten dafür zu nah, weicht die Kette 25 m zur Seite aus. Logistik (Bänder, Splitter, Masten) und die Türme bleiben, wo sie waren. Neuer Plan `Fabrik-Ring` (Anfang von Fabrik-S2).

**Warum:** Fund 30.11.2026: Seit 0.13 (Kern-Zugang K2) sperrt der Ring Fabrikgebäude näher als 60 m am Kern. Der Prüfstand stammt von davor und baute Konstrukteure ab 33 m, das Lager bei 36 m, die Brenner bei 46 m – „gesperrt (Boden)“, der Kern fiel in Welle 1. Betraf alle `Fabrik-*`-Pläne und damit G3.

**Erster Lauf** (30.11.2026, `Testberichte/2026-11-30_1105_Fabrik-Ring.md`): Beide Bolzenketten stehen (je 60 Bolzen/min, 25 m seitlich), Biomasse 4 Brenner 120 MW, Kohle 2 Kraftwerke 150 MW, keine Bausperre mehr. **Noch rot:** Strom und Munition – Welle 1 113 s ohne Strom (Brenner liefen erst spät an), zwei Sicherungsauslösungen, ab Welle 4 Munitionsnot, Kern fiel in Welle 5. Ursache offen; am 17.11. liefen gute Läufe ohne Stromausfall, einzelne hatten schon damals Sicherungsauslösungen.

**Nachtrag 30.11. mittags:** Die zwei Bolzenketten versorgten die Türme als zusammenhängende Hälften, und die Türme stehen im Kreis ab Front 1. Eine Kette musste deshalb die ganze Frontseite tragen: „Munition je Turm 5 / 5 / 5 / 5 / 0 / 0 / 0 / 0“. Jetzt versorgen die Ketten die Türme abwechselnd (Kette 1 die Türme 1, 3, 5, 7, Kette 2 die Türme 2, 4, 6, 8), dazu Zwischenstücke alle 45 m auf den langen Bändern zum Verteilbaum. Der Kern fiel trotzdem in Welle 4 (`Testberichte/2026-11-30_1149_Fabrik-Ring.md`; Munitionsnot 0 / 0 / 8 / 59 %, Maschinen 93 bis 100 %). **Das ist kein neuer Fehler:** Fabrik-S2 war nie grün. Alle fünf Läufe am 17.11. hatten 9 bis 11 Fehler, der Kern fiel in Welle 4 (`2026-11-17_1228_Fenster1117d.md`: Munitionsnot 89 %). Auch F1 fiel schon am 22.11. auf 0.12.0 in Welle 8 (`2026-11-22_1047_N1-Regression.md`). Behoben ist mit diesem Zettel nur die Bausperre durch den Ring. Ob der Prüfstand auf Normal (seit 23.11. schwerer) überhaupt bis Welle 10 kommen kann, ist eine Frage der Balance und des Prüfstand-Ausbaus und kein Mod-Fehler.

**G3-Paket `Fabrik` mit dem Ring-Fix (30.11., `Testberichte/2026-11-30_1227_Fabrik.md`, 35 min):** Alles wird gebaut, keine Warnungen des Mods, Bildrate im Mittel 94 Bilder/s. `Fabrik-F4-Bohrung` bestanden. `Fabrik-F1` Kern fällt in Welle 7 (22.11.: Welle 8), `Fabrik-F3-Endlos` in Welle 15. **In beiden Läufen herrscht in keiner Welle Munitionsnot (0 %),** die Türme haben am Ende 3 bis 100 Schuss vorrätig. Die Versorgung über echte Bänder funktioniert also; es fehlt an Feuerkraft (4 bzw. 6 Bolzentürme auf Stufe 1 gegen das seit 23.11. schwerere Normal). Wie der Prüfstand darauf reagieren soll, entscheidet Marius.

**Türme aufrüsten wie ein Spieler (Marius 30.11.: „Türme aufrüsten wie Spieler“):** F1 und F3 folgen jetzt der Modellstrategie `Strat-MonoBolzen` (sie kam am 25.11. mit geschenkter Munition bis Welle 22): dieselbe Forschung zu denselben Wellen, F3 ab Welle 12 auf Stufe 3. F1 hat 9 Türme an einem vollen Knoten (60 Bolzen/min; die Strategie hat 10 ab Welle 9, 9 ergibt einen gleichmäßigen 3×3-Baum). F3 hat 12 Türme an zwei vollen Ketten (120 Bolzen/min, Band Mk2) und das Ziel Welle 20 statt 40. Vereinfachung: Alle Türme stehen ab Welle 1, weil der Prüfstand eine Linie nicht erweitern kann. Neue Prüfungen in beiden Plänen: keine Bausperre, Linie ohne Bandfehler. `Fabrik-Ring` ist nur noch eine Bauprobe (zwei Ketten, Biomasse, Netz) ohne Wellen.

**Stand:** gebaut und im Spiel gelaufen (30.11.2026, `Testberichte/2026-11-30_1338_Fabrik.md`, 41 min, und `2026-11-30_1342_Fabrik-Ring.md`): **alles bestanden.** F1 bis Welle 10, Kern-Tiefpunkt 69 % (Welle 6); F3 bis Welle 20, Tiefpunkt 77 % (Welle 5); F4 Bohrung Leicht geschafft. In keiner Welle Munitionsnot, am Ende 31 bis 43 Schuss je Turm in F1 und 100 in F3, keine Bausperre, keine Warnungen. Offen bleibt Fabrik-S2 (Biomasse-Strom an der Grenze: 116 von 120 MW, Sicherung) als eigenes Thema; S2 ist in keinem Paket.

**Changelog EN:** –

**Changelog DE:** –
