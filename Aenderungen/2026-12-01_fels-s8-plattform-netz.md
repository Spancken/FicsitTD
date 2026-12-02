---
titel: Kernplatz – keine Netz-Tasche mehr unter der Plattform (Befund D)
typ: behoben
modi: einsatz, endlos
sichtbar: ja
doku: nicht-noetig
simulation: nicht-noetig
tests: Fels-S8-Netz, Fels-S8-Erkundung, Sperren091, Halt-Laden
experiment:
---

**Was:**
- **Sperre unter der Plattform:** `TDSperrePlattformTasche` legt nach dem Bau der Kernplattform einen Null-Bereich ins Navigationsnetz. Er ist eine unsichtbare Box ohne Kollision (`UBoxComponent` als dynamisches Hindernis, `UNavArea_Null`), 47 × 47 m, von 30 m bis 0,6 m unter der Oberkante. Die Oberfläche und die Rampen bleiben begehbar, darunter entsteht kein Netz mehr. Mitte und Oberkante kommen aus dem Kern, deshalb setzt der Kern die Sperre nach dem Laden 3 s nach `BeginPlay` neu, wenn sein Lauf einen Kernplatz hat (`mLaufPlatz`). Beim Ende des Kerns wird sie abgeräumt. Logzeilen „Kernplatz <Id>: Plattform-Tasche gesperrt (…)“ und „… nach dem Laden gesperrt (…)“. Schalter `Kernplatz.TascheSperren` (1; 0 = keine, Gegenprobe).
- **Messung:** Findet der Kernplatz nach dem Bau keinen vollen Weg aus 100 m zum Kern, und einmal beim Start, misst er die Plattform-Bauteile im Navigations-Octree (Logzeilen „Kernplatz Bauteile im Netz …“). Der Neueintrag der Bauteile hat nichts bewirkt und steht auf 0 (`Kernplatz.NetzBauteileAuffrischen`, nur messen).

**Warum:** Befund D (27.11.: 4 von 12 Starts auf Fels-S8 ohne Anbindung). Marius 01.12.: „vor 0.14 beheben“, am Abend „Tasche sperren“.

**Ursache (gemessen 01.12.2026):**
- Die Plattform war in allen Starts angebunden. Rampen und Fundamente stehen in Fehl- und Erfolgsstarts gleich im Octree. Zur Probe gesetzte Wegbrücken (Navigations-Links je Rampe) lagen im Fehlstart im Netz, der Weg vom Brückenfuß auf die Plattform war voll. Sie haben nichts geändert und sind wieder ausgebaut.
- In etwa einem Drittel der Starts entstand unter der Plattform zwischen den Fundamenten eine Netz-Tasche, 1,8 m unter der Oberkante. Die Wegsuche läuft hinein, weil die Tasche direkt unter dem Ziel liegt, und stößt an ihre Knotengrenze (`Wege.SuchKnoten` 8192, im Fehlstart über 300-mal in 2 min). Jeder Weg endete deshalb 17 m vor dem Kern. Auch die Teilwege der Gegner in den Erfolgsstarts („Suchgrenze, endet 18 m vor dem Kern“) kamen von dort.
- Frühere Ansätze (mehrfach neu erzeugen 23.11., Messzeilen 27.11., Neueintrag und Wegbrücken 01.12.) gingen von fehlenden Rampen aus und konnten nicht wirken.

**Stand:** gebaut und im Log belegt (01.12.2026, Paket `PlattformTasche`): sechsmal `Fels-S8-Netz` grün (vorher 5 von 14 und 4 von 6 Starts ohne Anbindung), verbunden nach 16 bis 18 s, keine Wegsuche an der Knotengrenze. `Fels-S8-Erkundung`, `Sperren091` und `Halt-Laden` (Sperre nach dem Laden auf Gras-S8) sind grün. Andere Kernplätze sind nur über `Halt-Laden` (Gras-S8) und das Paket `Release` abgedeckt.

**Changelog EN:** Fixed: on some Core sites (seen on Rocky Desert S8), enemy pathing got lost in a gap under the Core platform; the Operation then waited two minutes and started with unchecked fronts. The space under the platform is now excluded from enemy pathing.

**Changelog DE:** Behoben: An manchen Kernplätzen (gesehen in der Felswüste S8) verlief sich die Wegsuche der Gegner in einem Hohlraum unter der Kernplattform. Der Einsatz wartete dann zwei Minuten und startete mit ungeprüften Fronten. Der Raum unter der Plattform gehört jetzt nicht mehr zum Wegenetz.
