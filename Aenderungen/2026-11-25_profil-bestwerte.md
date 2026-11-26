---
titel: Profil des Spielers, Bestwerte je Kernplatz und Stufe
typ: geaendert
modi: einsatz, endlos
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Bestwerte, P12-K1-Bolzen
experiment:
---

**Was:**
- Neues Profil des Spielers über alle Spielstände (`UTDProfil`, `Saved\FicsitTD\<Konto>\Profil.json`, ein Unterordner je Plattformkonto). Es ändert keine Spielwerte.
- Bestwerte von Einsatz und Endlos liegen jetzt im Profil. Jeder Eintrag trägt Mod-Version, Datum, Zahl der Läufe und Spielerzahl (bis Koop immer 1).
- **Endlos-Bestwert je Kernplatz und Stufe** statt nur je Stufe. Der alte Wert bleibt als „alle Orte“ erhalten und wird gezeigt, solange es am Kernplatz keinen eigenen gibt.
- Sicheres Schreiben: Zwischendatei, Umbenennen, eine Sicherung (`Profil.bak.json`). Eine unlesbare Datei lädt die Sicherung, die kaputte Datei wird aufgehoben.
- Die alte `Saved\FicsitTD\Bestwerte.json` wird einmal übernommen und bleibt liegen.
- Alle Einträge gehen durch eine Funktion (`UTDProfil::Melde`), damit Koop später nur diesen einen Aufruf über das Netz schicken muss.
- Selbsttest: Läuft ein Autotest im Prozess, gilt das Testprofil `Saved\FicsitTD\Profil-Test`. Neue Schritte `profil` (leeren, alt, kaputt, melde) und Prüfungen `Bestwert`, `ProfilPfad`.
- Version 0.14.0.

**Warum:** Fahrplan 0.14, Etappe E2 (Marius 25.11.2026: Profil je Konto, Endlos-Bestwert je Kernplatz und Stufe, alte Bestwerte behalten, eigene Wertung je Spielerzahl). Bis 0.13 schrieb der Code den Endlos-Bestwert nur je Stufe, entschieden war am 15.11. „je Startgebiet“ und so stand es im Handbuch (Bericht B1). Der Selbsttest schrieb in die echte Bestwert-Datei (einziger Eintrag vom Testvormittag des 24.11.). Abweichung vom Bericht B1, Frage 14: Nur der Selbsttest weicht ins Testprofil aus, nicht der Entwicklermodus – auf dem Entwicklungsrechner liegt `Entwickler.txt` dauerhaft, sonst bekäme Marius im Handspiel nie einen Bestwert. Läufe mit Entwickler-Eingriffen bleiben wie bisher ohne Wertung.

**Stand:** gebaut und im Selbsttest belegt (Testfenster 2, 25.11.2026, Bericht `Satisfactory\Testberichte\2026-11-25_Testfenster-2-Profil.md`): Plan `Bestwerte` bestanden, ein echter gewerteter Lauf schreibt ins Testprofil, die echte `Bestwerte.json` bleibt unverändert. Fund im Fenster: Das Konto kam zuerst als „lokal“ heraus (`GetSaveDirectoryPath()` endet ohne Konto); jetzt aus `CreateAbsolutePath`, gemessen der Steam-ID-Ordner. Regression Paket `Release` am 26.11.: alles bestanden (31 Pläne). **Nicht belegt:** das echte Profil im normalen Spiel (Übernahme der echten Datei), die Anzeige im Kern-Menü und die neuen Endlos-Meldungen, ein Konto ohne Steam.

**Changelog EN:** Personal bests now live in a player profile per platform account (`Saved\FicsitTD\<account>\Profil.json`) with a backup copy; Endless bests are kept per core site and difficulty, older bests are carried over.

**Changelog DE:** Bestwerte liegen jetzt in einem Profil je Plattformkonto mit Sicherung; Endlos-Bestwerte gelten je Kernplatz und Stufe, alte Bestwerte werden übernommen.
