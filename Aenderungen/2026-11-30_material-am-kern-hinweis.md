---
titel: Statuszeile zeigt Baumaterial, das bei vollem Inventar am Kern wartet
typ: geaendert
modi: einsatz, endlos
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Material-am-Kern
experiment:
---

**Was:** Passt gekauftes Baumaterial nicht mehr ins Inventar, merkt es sich der Kern (wie bisher, E am Kern holt es). Neu: Solange Material am Kern liegt, steht vorn in der zweiten Statuszeile „BAUMATERIAL AM KERN: N Teile (Inventar war voll) – E am Kern holt sie“. Nach dem Abholen verschwindet der Hinweis. Logzeile „Einsatz: Statuszeile zeigt N Teile Baumaterial am Kern“ bei jeder Änderung.

**Warum:** Live-Test zu zweit (27./28.11.2026): „Gekauftes Material landet bei vollem Inventar unbemerkt im Kern, man kann nicht weiterbauen.“ Der Hinweis stand bisher nur einmal im Chat, und den sieht man im Shop-Fenster kaum. Marius 30.11. (Auswahl): Blocker für 0.14, kleine Lösung mit Hinweis.

**Stand:** gebaut und im Spiel gelaufen (30.11.2026, Bericht `Testberichte/2026-11-30_0923_Blocker-0130.md` mit Foto): Kauf bei vollem Inventar → Chat „20 Teile warten am Kern“, Statuszeile „BAUMATERIAL AM KERN: 20 Teile …“, nach dem Öffnen des Kern-Menüs 0. Im Plan müssen zuerst die angebrochenen Platten- und Stangenstapel aus dem Startkit voll sein, sonst passt der Kauf noch hinein.

**Changelog EN:** Changed: if building materials you bought do not fit into your inventory, the status bar now shows them waiting at the Core until you collect them.

**Changelog DE:** Geändert: Passt gekauftes Baumaterial nicht mehr ins Inventar, zeigt die Statuszeile es am Kern an, bis du es abholst.
