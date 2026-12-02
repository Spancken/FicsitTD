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
- Transparency: the turret window now shows consumption for the Flamethrower too (m³/min and how many turrets a pipe feeds), uses your best researched belt instead of Mk.1, lists the chain per turret (machines and raw resources) and what the last wave really used. MAM nodes with ammo have a "Chain per turret" card with cost and benefit per shot, and the manual has a table of all ammo chains.
- Pipeline Pump Mk.1 unlocks with the Coal-Powered Generator, Mk.2 with the Refinery. Like pipes they are free, need no quota and no power, and can be built near the Core.
- Your rifle fires armor-piercing and incendiary rounds, your Rebar Gun fires piercing rebars.
- New "Getting started" steps: until wave 3 of every new operation the status bar walks you from the first Miner on iron to your first MAM research, and each step ticks itself off as your world fulfils it. Turn it off in the Core Menu or with /td starthilfe aus; in co-op every player sees it.
- Turret window, build menu and shop now show the power a defense building draws during waves; at wave start the Core checks every power grid (peak of the wave against power plants and Power Storage) and warns in chat with the missing MW before the fuse trips.

### Changed
- Best waves now live in a player profile per platform account, with a backup copy. Endless bests count per core site and difficulty.
- The path preview only shows the fronts of the next wave, not fronts that open later.
- In co-op, gear with a limit (Rebar Gun, Blade Runners, Rifle, Nobelisk Detonator, Jetpack, Hover Pack) can be bought once per player instead of once per team.
- In co-op, host and players need the same FICSIT Tower Defense version (0.14).
- In co-op, the depot goes to the host as soon as the last partner leaves. A partner keeps their talents when they rejoin.
- Building materials you bought that do not fit into your inventory are shown in the status bar while they wait at the Core.
- After every boss wave you now pick from three cards – Coupons that grow with the phase (80 after wave 10, 140 after wave 40), a Core card (full heal and +15 % max HP, or a Core shield until the next boss) and an upgrade card that changes from boss to boss (level or quota credit worth 1.5× the Coupons, Power Shards, +10 % damage for your strongest turret line, or Hard Drives). The offer is fixed when the boss falls, reloading does not reroll it, and in co-op everyone sees the same cards. The bonus window now names the correct two Talent Points.
- Every player now starts an operation or Endless run with 30 extra inventory slots; inventory slots are no longer sold in the Core shop or the AWESOME Shop (hand slots still are). Old saves keep what they bought and are topped up to +30.
- Refinery without leftovers: FICSIT field recipes for Fuel and Heavy Oil Residue produce no Polymer Resin, so refineries no longer clog up. Residual Fuel (Heavy Oil Residue to Fuel) comes with the Refinery research. MAM cards now name by-products.

### Balance
- **Pioneer rank rises more slowly:** rank 16 now comes around wave 45 to 50 instead of wave 30. Existing saves keep their XP; the rank is recalculated and will be lower.
- In operations and Endless the Power Storage rests while building (no charging, no discharging) and only buffers peaks during waves – power plants have to carry the wave's average load.

### Fixed
- Waves no longer break when no player is near the Defense Core: the Core keeps its surroundings loaded while a defense is running. Enemies used to fall through unloaded terrain.
- The next wave could stay blocked with "Core sealed off" when the paths were measured before the area around the Core had loaded. Fronts are measured again once the area has loaded, and a wave start no longer waits endlessly.
- On some core sites (seen on Rocky Desert S8), enemy pathing got lost in a gap under the Core platform and the Operation started with unchecked fronts after a two-minute wait. That space is now excluded from enemy pathing.
- Drilling and Free play with defense: fronts are now chosen so that their start is clear of cliffs, and they prefer paths that do not run along cliffs. Fewer enemies get stuck.
- In Endless, a save made while a wave start was on hold repeated the previous wave after loading.
- When a power plant switches to a better fuel, the extra power reaches the grid right away and stays correct after loading.
- The start window, bonus pick, summary windows and Core Menu fit small screens. On 16:9 screens the turret control panel no longer runs off the left edge and can be collapsed with its title bar.
- The AWESOME Shop cart shows the rising price when you add several of the same item (Coupons were already charged correctly).
- The "Report a bug" text box is now readable (dark field, light text).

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
- Transparenz: Das Turmfenster zeigt den Verbrauch jetzt auch beim Flammenwerfer (m³/min und wie viele Türme ein Rohr versorgt), rechnet mit deiner besten erforschten Bandstufe statt Mk1, nennt die Kette je Turm (Maschinen und Rohstoffe) und was die letzte Welle wirklich verbraucht hat. MAM-Knoten mit Munition haben eine Karte „Kette je Turm“ mit Kosten und Nutzen je Schuss, und das Handbuch hat eine Tabelle aller Munitionsketten.
- Pipeline-Pumpe Mk1 kommt mit dem Kohlekraftwerk, Mk2 mit der Raffinerie. Wie Rohre sind sie kostenlos, brauchen kein Kontingent und keinen Strom und dürfen nah am Kern stehen.
- Dein Gewehr verschießt panzerbrechende und Brandpatronen, deine Armierpistole Durchschlagbolzen.
- Neue Starthilfe: Bis Welle 3 jedes neuen Einsatzes führt dich die Statusleiste vom ersten Miner auf Eisen bis zur ersten MAM-Forschung, jeder Schritt hakt sich selbst ab, sobald deine Welt ihn erfüllt. Abschalten im Kern-Menü oder mit /td starthilfe aus; im Koop sieht sie jeder Spieler.
- Turmfenster, Baumenü und Laden zeigen jetzt den Strombedarf der Abwehr-Bauten in der Welle; beim Wellenstart prüft der Kern jedes Stromnetz (Spitze der Welle gegen Kraftwerke und Akkus) und warnt im Chat mit den fehlenden MW, bevor die Sicherung fliegt.

### Geändert
- Bestwerte liegen jetzt in einem Profil je Plattformkonto, mit Sicherung. Endlos-Bestwerte gelten je Kernplatz und Stufe.
- Die Wegvorschau zeigt nur die Fronten der nächsten Welle, nicht die, die erst später dazukommen.
- Die Gebäude heißen wie im deutschen Spiel: Fabrikator, Manufaktor, Mixer, Umfüllanlage, Kohlegenerator, Treibstoffgenerator und weitere.
- Im Koop kann jeder Spieler Ausrüstung mit Höchstzahl (Armierpistole, Klingenläufer, Gewehr, Nobelisken-Zünder, Jetpack, Hover-Pack) selbst kaufen, statt einmal für den ganzen Trupp.
- Im Koop brauchen Host und Mitspieler dieselbe Version von FICSIT Tower Defense (0.14).
- Im Koop geht das Depot an den Host, sobald der letzte Mitspieler geht. Ein Mitspieler behält seine Talente, wenn er zurückkommt.
- Passt gekauftes Baumaterial nicht mehr ins Inventar, zeigt die Statuszeile es an, solange es am Kern wartet.
- Nach jeder Bosswelle wählst du aus drei Karten – Coupons, die mit der Phase wachsen (80 nach Welle 10, 140 nach Welle 40), eine Kern-Karte (voll heilen und +15 % Maximum oder ein Kern-Schild bis zum nächsten Boss) und eine Ausbau-Karte, die von Boss zu Boss wechselt (Level- oder Kontingent-Gutschrift über das 1,5-Fache, Energie-Splitter, +10 % Schaden für die stärkste Turmlinie oder Festplatten). Das Angebot steht fest, sobald der Boss fällt, Neuladen würfelt nicht neu, im Koop sehen alle dieselben Karten. Das Bonusfenster nennt jetzt richtig zwei Talentpunkte.
- Jeder Spieler startet Einsatz und Endlos jetzt mit 30 zusätzlichen Inventarplätzen; Inventarplätze gibt es nicht mehr im Kern-Laden und im AWESOME-Shop (Handplätze weiterhin). Alte Spielstände behalten ihre gekauften Plätze und werden auf +30 ergänzt.
- Raffinerie ohne Reste: FICSIT-Feldrezepte für Treibstoff und Schwerölrückstand erzeugen kein Polymerharz, Raffinerien laufen nicht mehr voll. Resttreibstoff (Schwerölrückstand zu Treibstoff) kommt mit der Forschung Raffinerie. Die MAM-Karten nennen Nebenprodukte.

### Balance
- **Der Pionier-Rang steigt langsamer:** Rang 16 kommt jetzt um Welle 45 bis 50 statt bei Welle 30. Bestehende Spielstände behalten ihre XP; der Rang wird neu berechnet und ist danach niedriger.
- Im Einsatz und im Endlos ruht der Akku in der Bauphase (kein Laden, kein Entladen) und puffert nur Spitzen in der Welle – die Kraftwerke müssen den Mittelwert der Welle tragen.

### Behoben
- Wellen laufen auch, wenn kein Spieler in der Nähe des Abwehrkerns steht: Der Kern hält seine Umgebung geladen, solange eine Verteidigung läuft. Vorher fielen Gegner durch nicht geladenes Gelände.
- Die nächste Welle konnte mit „Kern abgeriegelt“ hängen bleiben, wenn die Wege gemessen wurden, bevor die Umgebung des Kerns geladen war. Die Fronten werden nach dem Laden neu gemessen, und der Wellenstart wartet nicht mehr endlos.
- An manchen Kernplätzen (gesehen in der Felsenwüste S8) verlief sich die Wegsuche der Gegner in einem Hohlraum unter der Kernplattform, und der Einsatz startete nach zwei Minuten Wartezeit mit ungeprüften Fronten. Der Raum gehört jetzt nicht mehr zum Wegenetz.
- Bohrung und Freies Spiel mit Abwehr: Fronten werden so gewählt, dass ihr Startpunkt frei von Klippen ist, und nehmen zuerst Wege, die nicht an Klippen entlangführen. Weniger Gegner bleiben hängen.
- Im Endlos-Modus wiederholte ein Spielstand, der gespeichert wurde, während ein Wellenstart wartete, nach dem Laden die vorige Welle.
- Wechselt ein Kraftwerk auf besseren Brennstoff, kommt die höhere Leistung sofort im Netz an und stimmt auch nach dem Laden.
- Startfenster, Bonuswahl, Abschlussfenster und Kern-Menü passen auf kleine Bildschirme. Auf 16:9-Bildschirmen läuft die Turmsteuerung nicht mehr links aus dem Bild und lässt sich über ihre Kopfleiste zuklappen.
- Der Warenkorb im AWESOME-Shop zeigt den steigenden Preis, wenn man mehrere Stück desselben Artikels hineinlegt (abgezogen wurde schon vorher richtig).
- Das Feld „Fehler melden“ ist jetzt lesbar (dunkles Feld, helle Schrift).

### Bekannte Probleme
- Koop ist bisher nur mit zwei Spielinstanzen auf einem Rechner getestet, nicht auf zwei Rechnern. Dedizierte Server werden nicht unterstützt.
- Im Koop kommen einige Meldungen noch in der Sprache des Hosts (z. B. Frontenzeilen beim Start, Öl-Hinweis, die Zeile „Gekauft“ des Shops).

### Spielstände
- Spielstände aus 0.13: Die XP bleiben, der Pionier-Rang wird neu berechnet. Bestwerte aus 0.13 übernimmt einmal das erste Konto, das 0.14 auf diesem Rechner startet. Die Dienstakte zählt nur, was nach dem Laden geschieht.
