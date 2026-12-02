---
titel: Eigene Munition für Gewehr und Armierpistole des Spielers
typ: neu
modi: alle
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Spielermunition
experiment:
---

**Was:** Panzerbrechende Patronen und Brandpatronen gehen ins Gewehr, Durchschlagbolzen in die Armierpistole. `TDSpielerMunitionFreischalten` (`TDPionier.cpp`) trägt sie per Reflexion in `AFGWeapon::mAllowedAmmoClasses` ein, an der Klasse und an vorhandenen Waffen, beim Weltstart und alle 5 s auf jedem Rechner. Der Handschaden (`HandFaktor`) liest beim Gewehr die geladene Munition (`mCurrentAmmunitionClass`): panzerbrechend als Durchschlag, Brand als Feuer ohne Nachbrennen, Durchschlagbolzen mit eigenem Schadenswert. Schalter `Pionier.EigeneMunition` (1; 0 = wie bis 0.13).

**Warum:** Live-Test 02.12., Punkt 2 (Marius): „Munitions-Upgrades sollen durch den Spieler schießbar sein“.

**Stand:** paketiert, **im Log belegt**: Plan `Spielermunition` bestanden (`Livetest0212`, Logzeile „Spielermunition: N Eintraege …“). Wartet auf Ingame-Test: Nachladen und Schießen mit den eigenen Patronen und Bolzen, Schaden am Gegner.

**Changelog EN:** New: your rifle fires armor-piercing and incendiary rounds, your Rebar Gun fires piercing rebars.

**Changelog DE:** Neu: Dein Gewehr verschießt panzerbrechende und Brandpatronen, deine Armierpistole Durchschlagbolzen.
