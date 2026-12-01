---
titel: Dienstakte je Rechner und nicht rückwirkend, Stufen-Sperre im Startfenster des Mitspielers, Profil aus neuerer Version geschützt
typ: behoben
modi: einsatz, endlos, abwehr
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Dienstakte, Laufbahn
experiment:
---

**Was:**
- **F4:** „Sieg in allen Biomen“ prüft jeder Rechner gegen sein eigenes Profil; der Host schickt nur das Biom des Siegs (`Biom:<Name>`).
- **F5:** Neues Feld am Kern `mAkteLauf` (1 = Lauf unter 0.14 begonnen). Läufe aus älteren Ständen zählen nur, was ab jetzt geschieht: Erster Boss nur für eine jetzt geschlagene Bosswelle, Endlos 50 nur bei Welle 50, keine Meisterschaft, keine Vielfalt.
- **L10 (Marius 30.11.: „zählt voll“):** Ein Lauf über den Notausgang „Alle Stufen frei“ zählt wie jeder andere (Freischaltung, Bestwert, Dienstakte). Der zuerst gebaute Eingriff ist wieder entfernt.
- **L11:** Das Startfenster des Mitspielers zeigt die Sperre des Hosts (`ATDZustand::mFreieStufe`).
- **L12:** Der Dienstgrad steht im Abschlussfenster.
- **L13:** ADA begrüßt auch im Freien Spiel mit Abwehr (`UTDAbwehrSubsystem::Pruefe`).
- **L8:** Ein Profil mit höherem Format (neuere Mod-Version) wird nur gelesen, nie überschrieben; eine Datei eines anderen Kontos wird dem Konto zugeordnet (Log).

**Warum:** Gegencheck 0.14. Der Notausgang ist für ein verlorenes Profil gedacht; Marius hat entschieden, dass solche Läufe voll zählen.

**Stand:** gebaut und im Spiel gelaufen (01.12.2026, Build 06:34): Release mit 44 Plänen, darunter `Dienstakte`, `Laufbahn`, `Rang-Kurve`, `Abschluss` und `Startfenster` grün (`Testberichte/2026-12-01_0829_Release.md`), Koop-Paar E6 (Abschlussfenster bei Host und Mitspieler) grün (`2026-12-01_0637_Koop.md`). **Nicht gezielt geprüft:** L11 (Sperre im Startfenster des Mitspielers) mit zwei Instanzen, Profil aus einer neueren Version.

**Changelog EN:** Fixed: the Service Record no longer awards entries from runs started before 0.14 (only what happens after loading counts), and "all biomes" now checks each player's own profile.

**Changelog DE:** Behoben: Die Dienstakte vergibt aus Läufen, die vor 0.14 begonnen wurden, nur noch, was nach dem Laden geschieht, und „alle Biome“ prüft das eigene Profil jedes Spielers.
