# Changelog 0.15.0

> **Stand 29.12.2026, noch nicht veröffentlicht (Release für den Abend vorgesehen).** Zusammengefasst aus den Änderungszetteln in `Aenderungen\` ab 03.12.2026 auf dem **Endstand**, Zahlen gegen Tag `v0.14.0` verglichen (nicht gegen Zwischenstände der Entwicklung). Rohliste: `python Tests\pruefe_konsistenz.py --changelog`. Schwierigkeit je Karte ist eingestellt und im Spiel belegt (29.12.). Der englische Teil geht als `changelog.md` zu ficsit.app.

## English (ficsit.app)

**FICSIT Tower Defense 0.15: Maps – a new game mode with a fixed road, turret spots and three maps.**

### New
- **Maps:** classic tower defense on a finished map. A trench is the enemies' road, turrets go on turret spots beside it, the Defense Core stands at the end. 50 waves with the turrets, ammo chains and research of an operation. Pick the map and the difficulty in the start window of a new game; after landing you fly to the map and start in the yard next to it.
- **Three maps:** Switchback (Grass Fields, one long road in three loops), Fork (Rocky Desert, a second entrance opens from wave 11) and Spiral (Dune Desert, the road winds around the Core).
- **Building on a map:** one turret per spot, the hologram snaps to it and free spots glow in build mode. Factory buildings go next to the map (locked on it and 4 m around it); belts, pipes and power poles are fine on the map. Walls and support buildings are locked there.
- **Map research:** Guidance Beacon (+10 % range for all turrets), Turret Clock I and II (switch in the turret window: +25 % fire rate at double or +50 % at triple power draw) and Mass Production (turret quotas 25 % cheaper).
- **Medals, best waves and difficulty lock for maps:** win, win with the Core above 90 %, and the map challenge (win with at most 12, 14 or 10 turret spots in use). A Maps section in the Career tab and three new Service record entries.
- **Maps in co-op:** every player sees the turret spots, and the host checks every building.
- ADA welcomes you to a map with her own briefing.
- An open bonus choice has its own panel in the Core Menu with all three cards explained.

### Balance
- **Operations:** enemies have about 20 % more health on Normal, Hard and Nightmare. The Core has 20,000 HP on these difficulties (was 15,000), and enemy health grows more slowly after wave 31. Endless waves keep their enemy health.
- When a new front opens, its first attack brings only half as many enemies. The announcement and the wave preview say so.

### Fixed
- Enemies no longer spawn inside rocks, below the terrain, or inside each other at a busy front start. Some got stuck there or fell into the water.
- Loot dropped by killed enemies no longer blocks a turret's line of sight.
- A turret close to the Core could make the enemy path count as blocked although enemies could reach the Core. A path now counts as soon as it ends within attack range of the Core, on any side.
- Enemies no longer get stuck on FICSMAS gifts, at berry and nut bushes, or head-on at a turret base.
- Stingers no longer climb steep rocks, get launched high into the air, or fall off.
- A Core Shield picked from an older bonus offer now lasts until the next boss wave from the moment you pick it.
- Co-op: wave announcements, warnings and shop messages arrive in each player's own language.

### Known issues
- The difficulty of the three maps comes from automated test runs and simulation, not yet from many real players. It may still change.
- Co-op has only been tested with two game instances on one PC, not yet on two PCs. Dedicated servers are not supported.

### Saves
- Saves from 0.14 keep working. Maps need a new game.

## Deutsch (README)

**0.15: Karten – ein neuer Spielmodus mit festem Weg, Turmplätzen und drei Karten.**

### Neu
- **Karten:** klassische Turmverteidigung auf einer fertigen Karte. Ein Graben ist der Weg der Gegner, Türme stehen auf Turmplätzen daneben, am Ende steht der Abwehrkern. 50 Wellen mit den Türmen, Munitionsketten und der Forschung aus dem Einsatz. Karte und Stufe wählst du im Startfenster eines neuen Spiels; nach der Landung fliegst du zur Karte und beginnst im Werkhof daneben.
- **Drei Karten:** Serpentine (Grasfelder, ein langer Weg in drei Schleifen), Gabelung (Felsenwüste, ab Welle 11 kommt ein zweiter Eingang dazu) und Spirale (Dünenwüste, der Weg windet sich um den Kern).
- **Bauen auf der Karte:** ein Turm je Platz, das Hologramm rastet ein, freie Plätze leuchten im Baumodus. Fabrikgebäude gehören neben die Karte (auf ihr und 4 m darum gesperrt); Bänder, Rohre und Strommasten gehen auf der Karte. Mauern und Stützbauten sind dort gesperrt.
- **Forschung für Karten:** Leitsender (alle Türme +10 % Reichweite), Turmtakt I und II (Schalter im Turmfenster: +25 % Feuerrate bei doppeltem oder +50 % bei dreifachem Strombedarf) und Serienfertigung (Turmkontingente 25 % billiger).
- **Medaillen, Bestwerte und Stufen-Sperre für Karten:** Sieg, Sieg mit Kern über 90 % und die Kartenherausforderung (Sieg mit höchstens 12, 14 oder 10 belegten Turmplätzen). Dazu ein Abschnitt Karten im Reiter Laufbahn und drei neue Einträge in der Dienstakte.
- **Karten im Koop:** Jeder Spieler sieht die Turmplätze, und der Host prüft jeden Bau.
- ADA begrüßt dich auf einer Karte mit einer eigenen Einweisung.
- Eine offene Bonuswahl hat im Kern-Menü ein eigenes Feld, das alle drei Karten erklärt.

### Balance
- **Einsatz:** Gegner haben auf Normal, Hart und Albtraum etwa 20 % mehr Leben. Der Kern hat auf diesen Stufen 20 000 LP (vorher 15 000), und ab Welle 31 wachsen die Gegnerleben langsamer. Endlos-Wellen behalten ihre Gegnerleben.
- Öffnet sich eine neue Front, kommt beim ersten Angriff nur die Hälfte der Gegner von dort. Ansage und Wellenvorschau zeigen es.

### Behoben
- Gegner entstehen nicht mehr im Fels, unter dem Gelände oder an einem vollen Frontstart ineinander. Manche blieben dort hängen oder fielen ins Wasser.
- Beute getöteter Gegner nimmt Türmen nicht mehr die Sicht.
- Ein Turm nah am Kern konnte den Weg der Gegner als versperrt gelten lassen, obwohl sie den Kern erreichten. Ein Weg zählt jetzt, sobald er in Angriffsreichweite des Kerns endet, an jeder Kernseite.
- Gegner bleiben nicht mehr an FICSMAS-Geschenken, an Beeren- und Nussbüschen oder frontal an einem Turmsockel hängen.
- Stinger klettern nicht mehr an steilen Felsen hoch, werden nicht mehr in die Luft geschleudert und stürzen nicht mehr ab.
- Ein Kern-Schild aus einem älteren Bonus-Angebot gilt jetzt ab der Wahl bis zur nächsten Bosswelle.
- Koop: Wellenansagen, Warnungen und Kaufmeldungen kommen in der Sprache jedes Spielers an.

### Bekannte Fehler
- Die Schwierigkeit der drei Karten stammt aus automatischen Testläufen und der Simulation, noch nicht von vielen echten Spielern. Sie kann sich noch ändern.
- Koop ist bisher nur mit zwei Spielinstanzen auf einem Rechner getestet, noch nicht auf zwei Rechnern. Dedizierte Server werden nicht unterstützt.

### Spielstände
- Spielstände aus 0.14 laufen weiter. Karten brauchen ein neues Spiel.
