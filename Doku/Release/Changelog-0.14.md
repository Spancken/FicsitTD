# Changelog 0.14.0

> **Entwurf vom 02.12.2026, nicht veröffentlicht.** Zusammengefasst aus den Änderungszetteln in `Aenderungen\` ab 25.11.2026 (sichtbar: ja) auf dem **Endstand**. Rohliste: `python Tests\pruefe_konsistenz.py --changelog`. Nicht übernommen, weil für Spieler ohne Belang: die geänderte Mod-Beschreibung in SMM (nennt jetzt Einzelspiel und Koop) und im englischen Teil die deutschen Gebäudenamen (dort keine Änderung). Der englische Teil geht als `changelog.md` zu ficsit.app.

## English (ficsit.app)

**FICSIT Tower Defense 0.14: co-op with a host, a Career with summary windows, medals and difficulty unlocks, and a Service record.**

### New
- **Co-op with a host:** play an Operation together. The host runs the game; other players join and use the Core Menu, turret windows and the Shop, and the host checks every action. Partners see waves, fronts, the path preview, turret levels and targets, building rules and the boss bar just like the host. Only the host starts and ends the Operation.
- **Co-op rules:** rewards stay in a **depot at the Core** (withdraw up to 25 Coupons at a time). Every purchase, also in the AWESOME Shop, pays from your own inventory first, then from the depot, and goes to the player who bought it. A **ready check** before each wave (the host can start at once). Talents per player, the rank is shared. The first click takes the bonus pick. Hand weapon damage is split by the number of players. Chat and ADA speak each player's language.
- **Summary window:** every Operation and every Endless run ends with a window (waves, Core health, best wave at this core site, medals). Every drilling ends with one too (waves, yield, first reward).
- **Career:** your best wave at each core site is shown as a goal in the Core Menu and the status bar. New **Career** tab with medals per core site and difficulty and the drillings you completed, across all your saves.
- **Difficulty unlocks:** Hard unlocks after winning an Operation on Normal, Nightmare after winning on Hard. The session setting "Difficulty lock" opens everything.
- **Service record:** 24 entries across all your saves (progress, mastery per turret line in three tiers, variety, a challenge, all biomes) and a rank from Recruit to FICSIT Director, shown in the Career tab and greeted by ADA. It changes no game values.

### Changed
- Best waves now live in a player profile per platform account, with a backup copy. Endless bests count per core site and difficulty.
- The path preview only shows the fronts of the next wave, not fronts that open later.
- In co-op, gear with a limit (Rebar Gun, Blade Runners, Rifle, Nobelisk Detonator, Jetpack, Hover Pack) can be bought once per player instead of once per team.
- In co-op, host and players need the same FICSIT Tower Defense version (0.14).
- In co-op, the depot goes to the host as soon as the last partner leaves. A partner keeps their talents when they rejoin.
- Building materials you bought that do not fit into your inventory are shown in the status bar while they wait at the Core.

### Balance
- **Pioneer rank rises more slowly:** rank 16 now comes around wave 45 to 50 instead of wave 30. Existing saves keep their XP; the rank is recalculated and will be lower.

### Fixed
- Waves no longer break when no player is near the Defense Core: the Core keeps its surroundings loaded while a defense is running. Enemies used to fall through unloaded terrain.
- The next wave could stay blocked with "Core sealed off" when the paths were measured before the area around the Core had loaded. Fronts are measured again once the area has loaded, and a wave start no longer waits endlessly.
- On some core sites (seen on Rocky Desert S8), enemy pathing got lost in a gap under the Core platform and the Operation started with unchecked fronts after a two-minute wait. That space is now excluded from enemy pathing.
- Drilling and Free play with defense: fronts are now chosen so that their start is clear of cliffs, and they prefer paths that do not run along cliffs. Fewer enemies get stuck.
- In Endless, a save made while a wave start was on hold repeated the previous wave after loading.
- When a power plant switches to a better fuel, the extra power reaches the grid right away and stays correct after loading.
- The start window, bonus pick, summary windows and Core Menu fit small screens. On 16:9 screens the turret control panel no longer runs off the left edge and can be collapsed with its title bar.
- The AWESOME Shop cart shows the rising price when you add several of the same item (Coupons were already charged correctly).

### Known issues
- Co-op has only been tested with two game instances on one PC, not yet on two PCs. Dedicated servers are not supported.
- In co-op a few messages still come in the host's language (e.g. front lines at the start, the oil hint, the "Bought" line of the shop).

### Saves
- Saves from 0.13: XP stays, the Pioneer rank is recalculated. Best waves from 0.13 are taken over once, by the first account that starts 0.14 on this PC. The Service record only counts what happens after loading.

## Deutsch (README)

**0.14: Koop mit Host, Laufbahn mit Abschlussfenster, Medaillen und Stufen-Sperre, dazu die Dienstakte.**

### Neu
- **Koop mit Host:** einen Einsatz gemeinsam spielen. Der Host führt das Spiel; Mitspieler treten bei und nutzen Kern-Menü, Turmfenster und Shop, jede Aktion prüft der Host. Mitspieler sehen Wellen, Fronten, Wegvorschau, Turmlevel und Ziele, Bauregeln und den Boss-Balken wie der Host. Einsatz starten und beenden kann nur der Host.
- **Koop-Regeln:** Der Lohn bleibt im **Depot am Kern** (höchstens 25 Coupons je Abheben). Jeder Kauf, auch im AWESOME-Shop, zahlt erst aus dem eigenen Inventar, dann aus dem Depot, und geht an den, der gekauft hat. **Bereit-Abfrage** vor jeder Welle (der Host kann sofort starten). Talente je Spieler, der Rang ist gemeinsam. Wer zuerst klickt, wählt den Bonus. Der Schaden der Handwaffen wird durch die Spielerzahl geteilt. Chat und ADA sprechen die Sprache jedes Spielers.
- **Abschlussfenster:** Jeder Einsatz und jeder Endlos-Lauf endet mit einem Fenster (Wellen, Kern-Rest, Bestwert an diesem Kernplatz, Medaillen). Jede Bohrung endet ebenfalls mit einem (Wellen, Ertrag, Erstlohn).
- **Laufbahn:** Dein Bestwert an jedem Kernplatz steht als Ziel im Kern-Menü und in der Statuszeile. Neuer Reiter **Laufbahn** mit Medaillen je Kernplatz und Stufe und den geschafften Bohrungen, über alle Spielstände.
- **Stufen-Sperre:** Hart wird nach einem Einsatz-Sieg auf Normal frei, Albtraum nach einem Sieg auf Hart. Die Sitzungseinstellung „Stufen-Sperre“ gibt alles frei.
- **Dienstakte:** 24 Einträge über alle Spielstände (Fortschritt, Meisterschaft je Turmlinie in drei Stufen, Vielfalt, eine Herausforderung, alle Biome) und ein Dienstgrad vom Anwärter bis zum FICSIT-Direktor, angezeigt im Reiter Laufbahn, ADA begrüßt damit. Sie ändert keinen Spielwert.

### Geändert
- Bestwerte liegen jetzt in einem Profil je Plattformkonto, mit Sicherung. Endlos-Bestwerte gelten je Kernplatz und Stufe.
- Die Wegvorschau zeigt nur die Fronten der nächsten Welle, nicht die, die erst später dazukommen.
- Die Gebäude heißen wie im deutschen Spiel: Fabrikator, Manufaktor, Mixer, Umfüllanlage, Kohlegenerator, Treibstoffgenerator und weitere.
- Im Koop kann jeder Spieler Ausrüstung mit Höchstzahl (Armierpistole, Klingenläufer, Gewehr, Nobelisken-Zünder, Jetpack, Hover-Pack) selbst kaufen, statt einmal für den ganzen Trupp.
- Im Koop brauchen Host und Mitspieler dieselbe Version von FICSIT Tower Defense (0.14).
- Im Koop geht das Depot an den Host, sobald der letzte Mitspieler geht. Ein Mitspieler behält seine Talente, wenn er zurückkommt.
- Passt gekauftes Baumaterial nicht mehr ins Inventar, zeigt die Statuszeile es an, solange es am Kern wartet.

### Balance
- **Der Pionier-Rang steigt langsamer:** Rang 16 kommt jetzt um Welle 45 bis 50 statt bei Welle 30. Bestehende Spielstände behalten ihre XP; der Rang wird neu berechnet und ist danach niedriger.

### Behoben
- Wellen laufen auch, wenn kein Spieler in der Nähe des Abwehrkerns steht: Der Kern hält seine Umgebung geladen, solange eine Verteidigung läuft. Vorher fielen Gegner durch nicht geladenes Gelände.
- Die nächste Welle konnte mit „Kern abgeriegelt“ hängen bleiben, wenn die Wege gemessen wurden, bevor die Umgebung des Kerns geladen war. Die Fronten werden nach dem Laden neu gemessen, und der Wellenstart wartet nicht mehr endlos.
- An manchen Kernplätzen (gesehen in der Felsenwüste S8) verlief sich die Wegsuche der Gegner in einem Hohlraum unter der Kernplattform, und der Einsatz startete nach zwei Minuten Wartezeit mit ungeprüften Fronten. Der Raum gehört jetzt nicht mehr zum Wegenetz.
- Bohrung und Freies Spiel mit Abwehr: Fronten werden so gewählt, dass ihr Startpunkt frei von Klippen ist, und nehmen zuerst Wege, die nicht an Klippen entlangführen. Weniger Gegner bleiben hängen.
- Im Endlos-Modus wiederholte ein Spielstand, der gespeichert wurde, während ein Wellenstart wartete, nach dem Laden die vorige Welle.
- Wechselt ein Kraftwerk auf besseren Brennstoff, kommt die höhere Leistung sofort im Netz an und stimmt auch nach dem Laden.
- Startfenster, Bonuswahl, Abschlussfenster und Kern-Menü passen auf kleine Bildschirme. Auf 16:9-Bildschirmen läuft die Turmsteuerung nicht mehr links aus dem Bild und lässt sich über ihre Kopfleiste zuklappen.
- Der Warenkorb im AWESOME-Shop zeigt den steigenden Preis, wenn man mehrere Stück desselben Artikels hineinlegt (abgezogen wurde schon vorher richtig).

### Bekannte Probleme
- Koop ist bisher nur mit zwei Spielinstanzen auf einem Rechner getestet, nicht auf zwei Rechnern. Dedizierte Server werden nicht unterstützt.
- Im Koop kommen einige Meldungen noch in der Sprache des Hosts (z. B. Frontenzeilen beim Start, Öl-Hinweis, die Zeile „Gekauft“ des Shops).

### Spielstände
- Spielstände aus 0.13: Die XP bleiben, der Pionier-Rang wird neu berechnet. Bestwerte aus 0.13 übernimmt einmal das erste Konto, das 0.14 auf diesem Rechner startet. Die Dienstakte zählt nur, was nach dem Laden geschieht.
