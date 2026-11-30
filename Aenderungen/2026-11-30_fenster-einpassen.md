---
titel: Fenster passen auf 16:9 und schmalere Bildschirme, Turmsteuerung klappbar
typ: behoben
modi: alle
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Fenster-im-Bild, Turmfenster-Eng, Startfenster
experiment:
---

**Was:**
- Startfenster (Spielmodus und Stufe), Bonuswahl nach einer Phase oder Bosswelle und das Abschlussfenster eines Einsatzes sind fest 1180, 980 bzw. 820 Punkte breit und wurden mittig verankert. Passte das Fenster nicht auf den Bildschirm, ragte es links und rechts hinaus, und die äußeren Karten waren mit der Maus nicht erreichbar. Jetzt verkleinert eine ScaleBox das Fenster so weit, dass es mit 24 Punkten Rand ganz zu sehen ist; vergrößert wird nie (`TDUI::Mittig`).
- Turmfenster: Die „Turmsteuerung“ (Zielwahl, Bevorzugt, Übersteuern) lag links neben dem Maschinenfenster des Spiels. Auf 16:9 ist dort kein Platz (Maschinenfenster rund 1276 von 1920 Punkten, die Steuerung braucht rund 510, frei sind rund 320), sie lief links aus dem Bild. Jetzt ist ihre Kopfleiste ein Klappknopf mit „–“ (offen) und „+“ (zu). Reicht der Platz nicht, rückt sie an den Bildschirmrand, startet zugeklappt (nur die Kopfleiste, so breit wie der freie Platz) und liegt aufgeklappt mit Schatten über dem Rand des Maschinenfensters. Was der Spieler einmal wählt, gilt für alle Turmfenster bis zum Spielende. Auf breiten Bildschirmen (21:9, 32:9) bleibt sie aufgeklappt neben dem Fenster wie bisher.
- Selbsttest: neue Prüfung `KnoepfeImBild` (jeder zu sehende Knopf eines Mod-Fensters liegt ganz im Spielbild, Rolllisten zählen als Ganzes), Schritt `turmsteuerung` (klappen), `Teste-Mod.ps1 -Fenster 1920x1080` (Fensterstart in dieser Auflösung, `GameUserSettings.ini` wird vorher gesichert und danach zurückgeschrieben). Plan `Fenster-im-Bild` öffnet Kern-Menü (alle Reiter), Turmfenster (beide Zustände), Abschlussfenster und Startfenster.

**Warum:** GitHub #1 „Option Selection goes off the screen“ (25.11.2026): einige Spielmodi lagen außerhalb des Bildschirms. Live-Test zu zweit (27./28.11.), Fund A4: die Zielauswahl im Turmfenster läuft aus dem Bild. Marius 30.11.: „Fenster zum Auf- und Zuklappen, damit es passt. Sie können sich überlagern, muss aber ordentlich aussehen“, und „allgemein die Oberflächen gegen gängige Auflösungen prüfen“. Das Spiel skaliert die Oberfläche nach der Bildschirmhöhe; Full HD, WQHD und 4K haben also dieselbe Anordnung, nur das Seitenverhältnis ändert sie.

**Stand:** gebaut (30.11.2026). Nachweis: Plan `Fenster-im-Bild` in 1920×1080, 1920×1200, 3440×1440 und Marius’ 32:9. Optik (Schatten, Überlagerung) prüft Marius.

**Changelog EN:**
- Fixed: the start window, the bonus choice and the operation summary shrink to fit small screens instead of reaching past the screen edge.
- Fixed: on 16:9 screens the turret control panel (targeting, preferred targets) no longer runs off the left edge. It can now be collapsed and expanded with its title bar.

**Changelog DE:**
- Behoben: Startfenster, Bonuswahl und Einsatz-Abschluss verkleinern sich auf kleinen Bildschirmen, statt über den Rand zu ragen.
- Behoben: Auf 16:9-Bildschirmen läuft die Turmsteuerung (Zielwahl, Bevorzugt) nicht mehr links aus dem Bild. Sie lässt sich über ihre Kopfleiste auf- und zuklappen.
