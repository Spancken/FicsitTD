---
titel: Koop – Ausrüstung mit Höchstzahl je Spieler statt je Trupp
typ: geaendert
modi: einsatz, endlos
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Koop-E5-Host, Shop
experiment:
---

**Was:** Ausrüstung mit Höchstzahl (Armierpistole, Klingenläufer, Gewehr, Nobelisken-Zünder, Jetpack, Hover-Pack) zählt im Koop je Spieler. Technik steht im Zettel `2026-11-30_gegencheck-koop-shop.md` (L3): `ATDDefenseCore::mGekauftMit`, `UTDEinsatzSubsystem::GekauftVon`/`GekauftKaeufer`, `ATDZustand::mGekauftJeSpieler`. Inventar- und Handplätze bleiben beim Trupp, weil das Spiel sie für alle freischaltet.

**Warum:** Gegencheck 0.14 L3: Kaufte der Host ein Gewehr, bekam der Mitspieler keins. Marius 30.11.: „je Spieler“.

**Stand:** gebaut und im Koop gelaufen (01.12.2026, `Testberichte/2026-12-01_0831_Koop.md`, Paar 3 Host 72/0, Mitspieler 66/0). Der Spielstand hat schon eine Armierpistole aus der Zeit vor 0.14, sie zählt für den Host: Sein Kauf wird abgelehnt („schon 1 von 1“). Der Mitspieler bekommt seine erste („kauft Armierpistole (je Spieler, jetzt 1 von 1, Trupp 2)“), eine zweite wird abgelehnt. Im ersten Lauf (06:37) erwartete der Plan noch einen Kauf des Hosts; das war ein Planfehler. **Nicht geprüft:** Anzeige der Höchstzahl im Shop des Mitspielers durch Marius.

**Changelog EN:** Changed: in co-op, equipment with a limit (Rebar Gun, Blade Runners, Rifle, Nobelisk Detonator, Jetpack, Hover Pack) can be bought once per player instead of once per team.

**Changelog DE:** Geändert: Im Koop kann jeder Spieler Ausrüstung mit Höchstzahl (Armierpistole, Klingenläufer, Gewehr, Nobelisken-Zünder, Jetpack, Hover-Pack) selbst kaufen, statt einmal für den ganzen Trupp.
