---
titel: Kernplatz – Messung der Plattform-Bauteile im Navigationsnetz (Befund D, Ursache offen)
typ: geaendert
modi: einsatz, endlos
sichtbar: nein
doku: nicht-noetig
simulation: nicht-noetig
tests: Fels-S8-Netz, Fels-S8-Erkundung
experiment:
---

**Was:** Findet der Kernplatz nach dem Bau keinen vollen Weg aus 100 m zum Kern, und einmal beim Start des Einsatzes, misst er die Plattform mit 24 senkrechten Strahlen (Plattform, Rampenring, Ecken). Je getroffener Komponente schreibt er die Eintragsbedingungen der Engine (Besitzer fertig angemeldet, Besitzer hält sie für netzwirksam, Relevanz gecacht/jetzt, kann wirken, angemeldet) und ob sie im Navigations-Octree steht und dort im Gebiet gefunden wird (Logzeilen „Kernplatz Bauteile im Netz nach N s“ und „… beim Start“). Mit dem Schalter `Kernplatz.NetzBauteileAuffrischen` (1; 0 = nur messen) berechnet er die Navigationsgrenzen der Instanzen neu (`PartialNavigationUpdates`) und meldet eine fehlende Komponente neu an.

**Warum:** Befund D (27.11.: 4 von 12 Starts auf Fels-S8 ohne Anbindung). Marius 01.12.: „vor 0.14 beheben“. Vermutet war ein fehlender oder veralteter Octree-Eintrag der Lightweight-Bauteile.

**Befund 01.12.2026 (drei Läufe, 14 Starts auf Fels-S8, 5 ohne Anbindung):**
- Die Vermutung ist widerlegt. Rampen (`SM_Foundation_FicsitSet_Ramp_8x2_01`, 24 Instanzen) und Fundamente (`SM_Foundation_FicsitSet_8x4_01`, 36 Instanzen) stehen in Fehl- und Erfolgsstarts gleich im Octree und im Gebiet, mit allen Eintragsbedingungen erfüllt. Die Komponenten gehören dem `AbstractInstanceManager`.
- In den Fehlstarts liegt der Kern auf dem Netz (Plattform oben vernetzt). Die Wege von außen enden in allen Richtungen 17 m vor dem Kern auf −1,8 m: unter der Plattform, im Gelände zwischen den Fundamenten. Die Rampen verbinden Plattform und Umgebung nicht. Neu-Erzeugen des Gebiets alle 20 s ändert in 120 s nichts.
- Bau der Plattform in allen Starts gleich (Fundamente, 24 Rampen 8x2, 4 Ecken, gleiche Höhen).
- Die Korrektur (neu eintragen) hat nichts bewirkt. Das ist nach 23.11. (mehrfach neu erzeugen) und 27.11. (Messzeilen) der dritte erfolglose Ansatz; Ursache offen, Entscheidung bei Marius.

**Stand:** gebaut und im Log gemessen (01.12.2026, Pakete `Restpunkte014`, `FelsS8Messung` zweimal). Befund D nicht behoben.

**Changelog EN:** –

**Changelog DE:** –
