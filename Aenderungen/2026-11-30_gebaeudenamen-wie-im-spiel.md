---
titel: Deutsche Gebäudenamen wie im Spiel (Fabrikator, Manufaktor, Mixer, Umfüllanlage, ...)
typ: geaendert
modi: alle
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Grundtest
experiment:
---

**Was:** Auf Deutsch nennt der Mod die Gebäude des Spiels jetzt so wie das deutsche Spiel (`CommunityResources/Docs/de.json`, 1.2.5.1): Assembler → Fabrikator, Fertiger → Manufaktor, Mischer → Mixer, Abfüller → Umfüllanlage, Kohlekraftwerk → Kohlegenerator, Treibstoffkraftwerk → Treibstoffgenerator, Flüssigkeitspuffer → Flüssigkeitsspeicher, Akku → Energiespeicher, Wasserpumpe → Wasserextraktor, Förderanlage → Quellenextraktor; im Laden auch Lager → Lagercontainer, Verbinder → Förderband-Fusionator. Bisher stand in Rezepttexten teils „Fabrikator (Assembler)“, im Laden „Assembler“.
- Neue Funktion `TDSprache::SpielNamen`: Wendungen mit anderem Artikel zuerst („braucht das Kohlekraftwerk“ → „braucht den Kohlegenerator“), dann ganze Wörter; Teile von Pfaden und Klassennamen bleiben unberührt.
- Wirkt im deutschen Durchlauf über die Asset-Texte (Forschung, Rezepte, Gegenstände; zusammen mit der Umlautkorrektur), auf die Forschungstexte im Kern-Menü (`TDForschung::Anzeige`) und auf die Laden-Namen (`TDAnzeige`).
- Schlüssel bleiben (Spielstand, Balance-Datei, Laufprotokoll), ebenso die deutschen Asset-Texte selbst – an ihnen hängt die englische Tabelle. Englisch bleibt unverändert, bis auf „Resource Well Extractor“ statt „Resource Well“ im Laden.

**Warum:** Live-Test zu zweit (27./28.11.2026): „Beschreibungen einheitlich (Assembler und Fabrikator).“ Marius 30.11. (Auswahl): Blocker für 0.14, Namen wie im Spiel.

**Grenzen:** Handbuch (`docs/index.html`) und Spielregeln nennen noch die alten Namen; das zieht G6 nach. C++-Texte mit diesen Namen gab es keine (geprüft per Suche über alle `TDT`/`TDF`).

**Stand:** gebaut, im Spiel gelaufen (30.11.2026, `Grundtest` und vier weitere Pläne grün, Bericht `Testberichte/2026-11-30_0905_Blocker-0130.md`): „Sprache: Deutsch, 146 Asset-Texte auf Umlaute und Gebaeudenamen des Spiels korrigiert (Assembler -> Fabrikator)“. Die Zeile steht in jedem deutschen Lauf. Den Blick ins Kern-Menü (Laden, Forschung) macht Marius.

**Changelog EN:** Changed: the German texts now use the same building names as the German game (no change in English).

**Changelog DE:** Geändert: Die Gebäude heißen wie im deutschen Spiel: Fabrikator, Manufaktor, Mixer, Umfüllanlage, Kohlegenerator, Treibstoffgenerator und weitere.
