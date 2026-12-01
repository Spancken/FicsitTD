---
titel: Gebäudenamen vollständig wie im Spiel, Umlaute mit richtiger Großschreibung, Kern-Menü passt sich an
typ: behoben
modi: alle
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Fenster-im-Bild, Turmfenster-Eng
experiment:
---

**Was:**
- **F7:** Die Umlautkorrektur der Asset-Texte unterscheidet Groß- und Kleinschreibung („Für“ am Satzanfang bleibt groß); die Ersetzung der Gebäudenamen greift nur bei großgeschriebenen Wörtern.
- **L17:** AWESOME-Sink → AWESOME-Schredder, Lager → Lagercontainer, Verbinder → Förderband-Fusionator, Druckregler/Druckerzeuger → Quellenkompressor, Ressourcenbrunnen → Rohstoffquelle (Shop-Assets, Öl-Hinweis, Kern-Menü).
- **L18:** Das Kern-Menü (feste Breite 1440) verkleinert sich, wenn es nicht passt (ScaleBox wie die übrigen Fenster).
- **L19:** Die Turmsteuerung misst die Unterkante der Statuszeile, statt fest 66 Punkte zu nehmen.

**Warum:** Gegencheck 0.14 (F7, L17–L19).

**Stand:** gebaut und im Spiel gelaufen (01.12.2026): `Turmfenster-Eng` bei 1920×1080 grün – die Turmsteuerung rückt an den Rand (links frei 329, gebraucht 490), startet zugeklappt, ein Klick auf die Kopfleiste klappt sie auf (Fotos `Testberichte/2026-12-01_0637_Fenster/`). `Fenster-im-Bild` grün in diesem Lauf und im Release. **Nicht geprüft:** die ScaleBox des Kern-Menüs bei 5:4 und großer Oberflächen-Skalierung; die Optik der aufgeklappten Turmsteuerung beurteilt Marius.

**Changelog EN:** Fixed: the Core Menu now shrinks to fit small or unusual screens, and the turret control panel no longer covers a two-line status bar.

**Changelog DE:** Behoben: Das Kern-Menü verkleinert sich auf kleinen oder ungewöhnlichen Bildschirmen, und die Turmsteuerung verdeckt keine zweizeilige Statuszeile mehr; die deutschen Gebäudenamen entsprechen jetzt überall dem Spiel.
