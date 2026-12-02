---
titel: Fehler-melden-Feld lesbar (dunkles Feld, helle Schrift)
typ: behoben
modi: alle
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Melden
experiment:
---

**Was:** Das Textfeld im Kern-Menü unter „Fehler melden / Idee“ (`mMeldeText` in `TDKernTerminal.cpp`) bekommt einen eigenen Stil: eingelassenes dunkles Feld (`TDUI::Feld`), Rahmen grau, beim Tippen orange, Schrift hell (`TDUI::Hell`, 14 px), Innenabstand 8/6.

**Warum:** Live-Test 02.12., Punkt 1 (Marius): „Text grau auf grau“ im Melde-Fenster.

**Stand:** paketiert, **im Log belegt**: Plan `Melden` bestanden (`Livetest0212`), Foto `Melden.jpg` zeigt das dunkle Feld mit lesbarem Platzhalter. Wartet auf Ingame-Test: getippter Text (das Foto zeigt nur den Platzhalter).

**Changelog EN:** Fix: the "Report a bug" text box is now readable (dark field, light text).

**Changelog DE:** Fix: Das Feld „Fehler melden“ ist jetzt lesbar (dunkles Feld, helle Schrift).
