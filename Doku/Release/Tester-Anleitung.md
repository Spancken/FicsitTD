# FICSIT Tower Defense – Playtest Guide / Anleitung für Tester

> **Stand: 0.15.0 vorbereitet** (25.12.2026, `Changelog-0.15.md`: Karten-Modus, Einsatz schwerer), live ist 0.14.0 (02.12.2026). Ohne Alpha-Bezeichnung (Marius, L22). Die gültigen Regeln stehen in `..\Spielregeln.md`, das Spielerhandbuch unter https://spancken.github.io/FicsitTD/. Bei jeder Version mit sichtbaren Änderungen hier nachziehen.

*English first, Deutsch weiter unten.*

## English

**Thank you for testing!** This is still an early version. Expect rough edges.

### Requirements
- Satisfactory 1.2.5.1 or 1.2.6 (Steam or Epic), single-player or **co-op with a host** (every player needs FicsitTD 0.15.x).
- Satisfactory Mod Manager (SMM): https://smm.ficsit.app
- About 1–2 hours for a first session (waves 1–15). A full operation of 50 waves takes several hours. There is no countdown: each wave starts when you press the button.

### Install
1. **Back up your saves**: `%LOCALAPPDATA%\FactoryGame\Saved\SaveGames`.
2. In SMM create a new profile (e.g. "TD Test"), install **FICSIT Tower Defense** (SML is installed automatically). For hidden test versions use the link you received and "Show all versions".
3. Start the game from SMM.

### Play
1. **New Game**, any start location. Right after landing, a window asks how you want to play: pick **Operation** and a difficulty (“By start location” is fine), then **Let's go**. **Difficulty** stays on “By start location” unless you want a fixed one (Hard and Nightmare are untested so far, reports welcome). Since 0.14 Hard unlocks after winning an operation on Normal, Nightmare after winning on Hard; for testing, the session setting "Difficulty lock" → "All difficulties unlocked" opens everything.
2. ADA greets you; a platform and the **Defense Core** appear. Build in peace, nothing attacks before you start a wave.
3. Press **E** at the Core: Core Menu with **Start wave**, shop (quotas, gear, core repair), research overview, statistics, **Pioneer**, **Career** and **Report bug / idea**.
4. Build miners, smelters, constructors and turrets. Feed ammo by conveyor belt (Flamethrower: pipe). Turrets need power.
5. Currencies are real game items: **FICSIT Coupons** (shop, turret levels) and **Hard Drives** (research). Both go into your inventory; if it is full they wait at the Core.
6. Research new turrets, ammo and buildings in the **MAM** with Hard Drives. HUB milestones, blueprints and the AWESOME Sink are locked during an operation.
7. **Pioneer:** you earn XP and ranks yourself. In the Pioneer tab spend talent points on four roles (Marksman, Commander, Engineer, Hunter). Your strongest role is shown at the top left of the HUD. In co-op every player spends their own talents.

### Other Game Modes (0.11)
- **Endless waves:** like Operation, but waves come on a timer and never end, always from one direction. The timer counts from the start of a wave; if you are too slow, the next wave comes on top. You can build at any time. After every boss wave: 5-minute break and a bonus at the Core. When the Core falls, the run ends with your best wave.
- **Free play with defense:** regular Satisfactory with HUB and milestones, plus turrets and defense research in the MAM (paid with Coupons from the AWESOME Sink). Nothing attacks unless you start it: place a Defense Core next to an ore node and start a **drilling** in its menu (Easy, Medium, Hard). Every wave you hold gives ore; the first success per resource and level gives Hard Drives. Abort any time without penalty.
- Existing saves: `/td modus abwehr` in the chat switches to Free play with defense.
- **Also new in 0.11:** one ammo item lasts for several shots (basic 4, advanced 3, special 2); the turret window shows consumption per minute. Power Storage in the shop (Coal Power research), Miner Mk.2/Mk.3 and belts up to Mk.5 in the MAM. Turrets and defenses cannot be dismantled near the Core during a wave. Wave saves carry the session name.

### New in 0.15
- **Maps, a new game mode:** classic tower defense on a finished map with 50 waves. Three maps: **Switchback** (Grass Fields, one long road in three loops), **Fork** (Rocky Desert, a second entrance opens from wave 11) and **Spiral** (Dune Desert, the road winds around the Core). Only in a **new game**: pick “Maps”, a map and a difficulty in the start window. After landing you fly to the map and start in the yard next to it.
- **On a map** turrets only go on the marked turret spots, one per spot; the hologram snaps to the spot and free spots glow green in build mode. The factory goes next to the map: factory buildings are locked on it and 4 m around it, belts, pipes and power poles are fine. Walls and support buildings are locked, the road stays as it is.
- **Map research:** Guidance Beacon (+10 % range), Turret Clock I and II (switch in the turret window: more fire rate for more power) and Mass Production (cheaper turret quotas).
- **Map medals:** win, win with the Core above 90 %, and win with at most 12 (Switchback), 14 (Fork) or 10 (Spiral) turret spots in use. Maps have their own difficulty lock.
- **Harder operations:** enemies have about 20 % more health than in 0.14 on Normal, Hard and Nightmare. In return the Core has 20,000 HP, enemy health grows more slowly after wave 31, and a new front sends only half of its enemies in its first wave.
- **Fixes:** enemies no longer spawn inside rocks or below the terrain, loot on the ground no longer blocks a turret's view, and co-op announcements arrive in each player's language.
- Questions on maps: Which map and difficulty did you play, and how far did you get? Did you run out of turret spots, of Coupons or of ammo first? Was there enough room for the factory next to the map? Was it clear where you may build? Did any enemy get stuck on the road, and where? Did you use the Turret Clock?
- Questions on operations: Is Normal still fair with the higher enemy health? In which wave did it break?

### New in 0.14
- **Co-op with a host:** play an operation together. Everyone needs FicsitTD 0.14; the host's PC runs the game logic. Wave rewards stay in a **depot at the Core**; everyone withdraws what they want to spend, purchases pay from your own inventory first, then from the depot. When the last partner leaves, the depot goes straight to the host. "Start wave" marks you ready; the wave starts when everyone is ready (the host can start right away). Gear with a limit (e.g. Rebar Gun, Jetpack) can be bought once per player. Talents are per player, the rank is shared.
- **Career:** a window after every win, loss and Endless run (waves, Core health, your best wave here, medals). New **Career** tab in the Core Menu with medals per core site and difficulty over all your saves. Hard unlocks after a win on Normal, Nightmare after a win on Hard. Best waves from 0.13 are taken over once (by the first account that starts 0.14 on this PC). Every drilling also ends with a summary window (waves, yield, first reward).
- **Service record:** 24 entries (first boss, wins, mastery per turret line, variety, challenges) and a service rank from Recruit to FICSIT Director. Display only, no game values. Old saves only count what happens after loading.
- **Fixes:** turret controls fold in on 16:9 screens, building names as in the game, saves made while a wave start was held continue with the same wave, generator output stays right after loading, waves also run when nobody is near the Core. The path preview shows only the fronts of the next wave. The Pioneer rank rises more slowly (rank 16 around wave 45 to 50).
- Questions: Did you play co-op? Was the depot clear, and did the ready check work for you? Did the Career tab and the service record motivate you to play another site or difficulty? In co-op: did any texts come in the wrong language, and did you play on one PC or on several?

### New in 0.13
- **AWESOME Shop:** after wave 1 ADA asks you to build the game's AWESOME Shop (free, one per operation). From then on quotas, gear, core repairs and Hard Drives are bought there in six sections (Turrets, Defense, Production, Power, Logistics, Pioneer and Core); the Core stops selling. Base game shop items are hidden during an operation.
- **Getting started (order since 0.13):** first ADA asks for the HUB, after wave 1 for the shop, after wave 2 for the MAM. The second line of the status bar shows the current task (replaces the mod's To-do block).
- **Boss waves:** a window with the phase report and three bonus cards; two Talent Points per boss wave, including wave 50 (10 in an operation).
- The core platform cannot be dismantled during an operation.
- Questions: Did you find the shop category? Were the prices clear? Did ADA's task lines help?
- **Core access:** if your buildings seal off the Core, the wave (or the drilling) does not start; the blocking spot is on the map. A building that would close the last path is red in the hologram. Defense walls may close it.
- **Unstable ground:** no factory buildings within 60 m of the Core during an operation and in Endless waves (checked at the building's outline).
- Enemies walk around machines and turrets instead of getting stuck on them.
- In build mode, small orange lights mark the 60 m ring; when a building would close the last path, green lights show that path.
- **MAM research tree untangled:** the Industry tree has six entry points (manufacturing, copper, belts, power, sulfur, quartz) and no forced chain: Belt Mk.2 no longer needs copper, the Refinery hangs on Coal Power, Sulfur brings Black Powder. Bolt and Tesla lines open from wave 3, the Rifle Turret from wave 5. Shield Generator and Jammer Projector are no longer a branch.
- **Return Hard Drives:** in the AWESOME Shop (Pioneer and Core) you can trade a spare Hard Drive for 12 Coupons (operation and Endless).
- **Free play with defense:** the other side of a research branch can be researched too, at double the Coupon price.
- Questions on research: On your first MAM visit after wave 2, did you have to pick a line? Did you ever have to research something you did not want? Were Hard Drives left over, and what would you have spent them on?
- Questions: Was it clear why a wave did not start? Did the red hologram ever block something you did not expect?
- **Harder difficulty:** on Normal, Hard and Nightmare enemies have more health and gain it faster per wave; the Core on Normal has 20,000 HP (since 0.15). Every operation starts with 40 FICSIT Coupons for your first turrets. Endless waves keep their difficulty. Questions: Is Normal still fair, and do Hard and Nightmare feel like a real challenge? What did you buy with the 40 Coupons, and were the first waves still tense? When ADA said the Hogs now take two bolts, did you know what to do?
- **Flyers** (a flock of birds from wave 43, acid-spitting Mantas from wave 45) and a harder second half (enemy health grows faster from wave 31). Hand weapons start weaker and grow stronger. Questions: Did the second half still feel dangerous? Did you notice the flyers in time?
- **New Power tree:** coal, oil and (after wave 50) nuclear power in their own MAM tree, nothing locks anything out. Better fuels give every generator more output: Compacted Coal 100 MW, Petroleum Coke 125 MW, Turbofuel 325 MW, Rocket Fuel 400 MW. Questions: Did you build up one power line or mix coal and oil? Did the Tesla Coil feel too strong with cheaper power?
- **Fixes from the review:** a core sealed off by an old save is reported shortly after loading; the core menu's research tab is in English; handing in a Hard Drive also works without Coupons.

### What we want to know
- How far did you get (wave), how long did it take, which turrets did you use?
- Ammo per item: how many turrets does one miner, chain or belt feed for you? Did you run out of ammo, and in which wave?
- Endless waves: is the timer too hectic or too relaxed? At which wave did it break, and why (turrets, ammo, enemy type)?
- Free play with defense: did the drilling feel worth it? Was it clear where to place the Core?
- Fun (1–5), difficulty per section (waves 1–10, 11–20, 21–30, 31+), was it clear what to do?
- Did the Pioneer matter? Which role did you pick?
- Bugs: what happened, at which wave, screenshot if possible. Easiest: **Report bug / idea** in the Core Menu.
- Please fill in the feedback form: <link>

### Logs (for bugs)
**Report bug / idea** opens a prefilled GitHub issue and a folder with log and screenshot. Otherwise in SMM: **Help → Generate debug info** and send the zip, or copy `%LOCALAPPDATA%\FactoryGame\Saved\Logs\FactoryGame.log` **before** restarting the game, plus the folder `%LOCALAPPDATA%\FactoryGame\Saved\FicsitTD`.

### Known issues
Full list in the handbook: https://spancken.github.io/FicsitTD/#issues (section "Known issues"). The most important:
- No dedicated server. Co-op has so far been tested with two game instances on one PC, not yet on two PCs.
- Balance is not final (tough spots around waves 10–16, the Core's remaining health varies a lot).
- Enemies sometimes get stuck on rock pillars; they are moved automatically after a while.
- Coupons stay in your inventory after an operation ends.

---

## Deutsch

**Danke fürs Testen!** Das ist noch eine frühe Version, es wird noch hakeln.

### Voraussetzungen
- Satisfactory 1.2.5.1 oder 1.2.6 (Steam oder Epic), allein oder **im Koop mit Host** (alle Spieler brauchen FicsitTD 0.15.x).
- Satisfactory Mod Manager (SMM): https://smm.ficsit.app
- Etwa 1–2 Stunden für die erste Runde (Wellen 1–15). Ein ganzer Einsatz mit 50 Wellen dauert mehrere Stunden. Es gibt keinen Countdown: Jede Welle startet erst auf Knopfdruck.

### Installation
1. **Spielstände sichern**: `%LOCALAPPDATA%\FactoryGame\Saved\SaveGames`.
2. In SMM ein neues Profil anlegen (z. B. „TD Test“), **FICSIT Tower Defense** installieren (SML kommt automatisch mit). Bei versteckten Testversionen den zugeschickten Link und „Alle Versionen anzeigen“ nutzen.
3. Spiel aus SMM starten.

### Spielen
1. **Neues Spiel**, beliebiger Startort. Direkt nach der Landung fragt ein Fenster, wie du spielen willst: **Einsatz** und eine Stufe wählen („Nach Startort“ passt), dann **Los geht's**. **Stufe** bleibt auf „Nach Startort“, außer du willst eine feste (Hart und Albtraum sind noch ungetestet, Rückmeldungen erwünscht). Seit 0.14 wird Hart nach einem Einsatz-Sieg auf Normal frei, Albtraum nach einem Sieg auf Hart; zum Testen gibt die Sitzungseinstellung „Stufen-Sperre“ → „Alle Stufen frei“ alles frei.
2. ADA begrüßt dich, Plattform und **Abwehrkern** entstehen. In Ruhe bauen, vor dem ersten Wellenstart greift nichts an.
3. **E** am Kern öffnet das Kern-Menü: **Welle starten**, Laden (Kontingente, Ausrüstung, Kernreparatur), Forschungsübersicht, Statistik, **Pionier**, **Laufbahn** und **Fehler melden / Idee**.
4. Miner, Schmelzöfen, Konstruktoren und Türme bauen. Munition per Förderband (Flammenwerfer per Rohr). Türme brauchen Strom.
5. Die Währungen sind echte Items des Spiels: **FICSIT-Coupons** (Laden, Turmlevel) und **Festplatten** (Forschung). Beide landen im Inventar; ist es voll, warten sie am Kern.
6. Neue Türme, Munition und Bauten im **MAM** mit Festplatten erforschen. HUB-Meilensteine, Blaupausen und der AWESOME-Sink sind im Einsatz gesperrt.
7. **Pionier:** Du sammelst selbst XP und Ränge. Im Reiter Pionier verteilst du Talentpunkte auf vier Rollen (Schütze, Kommandant, Techniker, Jäger). Die stärkste Rolle steht oben links im HUD. Im Koop verteilt jeder Spieler seine eigenen Talente.

### Weitere Spielmodi (0.11)
- **Endlos-Wellen:** wie Einsatz, aber die Wellen kommen auf Zeit, enden nie und kommen immer aus einer Richtung. Die Uhr zählt ab Wellenbeginn; bist du zu langsam, kommt die nächste Welle obendrauf. Bauen geht jederzeit. Nach jeder Bosswelle: 5 Minuten Pause und ein Bonus am Kern. Fällt der Kern, endet der Lauf mit deinem Bestwert.
- **Freies Spiel mit Abwehr:** normales Satisfactory mit HUB und Meilensteinen, dazu Türme und Abwehr-Forschung im MAM (bezahlt mit Coupons aus dem AWESOME-Sink). Nichts greift an, was du nicht startest: Stell einen Abwehrkern neben einen Erzknoten und starte in seinem Menü eine **Bohrung** (Leicht, Mittel, Schwer). Jede gehaltene Welle bringt Erz, der erste Erfolg je Rohstoff und Stufe Festplatten. Abbrechen geht jederzeit ohne Strafe.
- Bestehende Spielstände: `/td modus abwehr` im Chat stellt auf Freies Spiel mit Abwehr um.
- **Außerdem neu in 0.11:** Ein Stück Munition reicht für mehrere Schuss (Grund 4, Stufe 2 drei, Spezial 2); das Turmfenster zeigt den Verbrauch pro Minute. Akku im Laden (Forschung Kohlekraft), Miner Mk2/Mk3 und Bänder bis Mk5 im MAM. Türme und Abwehrbauten lassen sich während der Welle am Kern nicht abreißen. Wellen-Spielstände tragen den Namen des Spiels.

### Neu in 0.15
- **Karten, ein neuer Spielmodus:** klassische Turmverteidigung auf einer fertigen Karte mit 50 Wellen. Drei Karten: **Serpentine** (Grasfelder, ein langer Weg in drei Schleifen), **Gabelung** (Felsenwüste, ab Welle 11 kommt ein zweiter Eingang dazu) und **Spirale** (Dünenwüste, der Weg windet sich um den Kern). Nur in einem **neuen Spiel**: Im Startfenster „Karten“, eine Karte und eine Stufe wählen. Nach der Landung fliegst du zur Karte und beginnst im Werkhof daneben.
- **Auf der Karte** stehen Türme nur auf den markierten Turmplätzen, einer je Platz; das Hologramm rastet ein, freie Plätze leuchten im Baumodus grün. Die Fabrik gehört neben die Karte: Auf ihr und 4 m darum sind Fabrikgebäude gesperrt, Bänder, Rohre und Strommasten gehen. Mauern und Stützbauten sind gesperrt, der Weg bleibt, wie er ist.
- **Forschung auf Karten:** Leitsender (+10 % Reichweite), Turmtakt I und II (Schalter im Turmfenster: mehr Feuerrate für mehr Strom) und Serienfertigung (günstigere Turmkontingente).
- **Medaillen auf Karten:** Sieg, Sieg mit Kern über 90 % und Sieg mit höchstens 12 (Serpentine), 14 (Gabelung) oder 10 (Spirale) belegten Turmplätzen. Karten haben eine eigene Stufen-Sperre.
- **Einsatz schwerer:** Gegner haben auf Normal, Hart und Albtraum etwa 20 % mehr Leben als in 0.14. Dafür hat der Kern 20 000 LP, ab Welle 31 wachsen die Gegnerleben langsamer, und eine neue Front schickt in ihrer ersten Welle nur die Hälfte ihrer Gegner.
- **Fehlerbehebungen:** Gegner entstehen nicht mehr im Fels oder unter dem Gelände, liegende Beute nimmt Türmen nicht mehr die Sicht, und Ansagen im Koop kommen in der Sprache jedes Spielers an.
- Fragen zu den Karten: Welche Karte und Stufe hast du gespielt, und wie weit kamst du? Was ging zuerst aus: Turmplätze, Coupons oder Munition? War neben der Karte genug Platz für die Fabrik? War klar, wo du bauen darfst? Blieb ein Gegner auf dem Weg hängen, und wo? Hast du den Turmtakt benutzt?
- Fragen zum Einsatz: Ist Normal mit den höheren Gegnerleben noch fair? In welcher Welle kippte es?

### Neu in 0.14
- **Koop mit Host:** einen Einsatz zusammen spielen. Alle brauchen FicsitTD 0.14; die Spiellogik läuft beim Host. Der Wellenlohn bleibt in einem **Depot am Kern**; jeder hebt ab, was er ausgeben will, Käufe zahlen zuerst aus dem eigenen Inventar, dann aus dem Depot. Geht der letzte Mitspieler, bekommt der Host das Depot sofort. „Welle starten“ meldet bereit; die Welle startet, wenn alle bereit sind (der Host kann sofort starten). Ausrüstung mit Höchstzahl (z. B. Armierpistole, Jetpack) kann jeder Spieler einmal kaufen. Talente gelten je Spieler, der Rang ist gemeinsam.
- **Laufbahn:** ein Fenster nach jedem Sieg, jeder Niederlage und jedem Endlos-Lauf (Wellen, Kern-Rest, Bestwert hier, Medaillen). Neuer Reiter **Laufbahn** im Kern-Menü mit Medaillen je Kernplatz und Stufe über alle Spielstände. Hart wird nach einem Sieg auf Normal frei, Albtraum nach einem Sieg auf Hart. Bestwerte aus 0.13 werden einmal übernommen (vom ersten Konto, das 0.14 auf diesem Rechner startet). Auch jede Bohrung endet mit einem Abschlussfenster (Wellen, Ertrag, Erstlohn).
- **Dienstakte:** 24 Einträge (erster Boss, Siege, Meisterschaft je Turmlinie, Vielfalt, Herausforderungen) und ein Dienstgrad vom Anwärter bis zum FICSIT-Direktor. Nur Anzeige, keine Spielwerte. Alte Spielstände zählen nur, was nach dem Laden geschieht.
- **Fehlerbehebungen:** Die Turmsteuerung klappt auf 16:9-Bildschirmen ein, Gebäudenamen wie im Spiel, Spielstände aus einem gehaltenen Wellenstart machen mit derselben Welle weiter, die Kraftwerksleistung stimmt nach dem Laden, Wellen laufen auch, wenn niemand am Kern ist. Die Wegvorschau zeigt nur die Fronten der nächsten Welle. Der Pionier-Rang steigt langsamer (Rang 16 um Welle 45 bis 50).
- Fragen: Habt ihr im Koop gespielt? War das Depot klar, und hat die Bereit-Abfrage funktioniert? Haben Laufbahn und Dienstakte dich gereizt, einen anderen Kernplatz oder eine andere Stufe zu spielen? Im Koop: Kamen Texte in der falschen Sprache, und habt ihr auf einem oder auf mehreren Rechnern gespielt?

### Neu in 0.13
- **AWESOME-Shop:** Nach Welle 1 bittet ADA dich, den AWESOME-Shop des Spiels zu bauen (kostenlos, einer je Einsatz). Ab dann kaufst du Kontingente, Ausrüstung, Kernreparatur und Festplatten dort in sechs Bereichen (Türme, Verteidigung, Produktion, Strom, Logistik, Pionier und Kern); der Kern verkauft nicht mehr. Artikel des Grundspiels sind im Einsatz ausgeblendet.
- **Einstieg (Reihenfolge seit 0.13):** Zuerst bittet ADA um die HUB, nach Welle 1 um den Shop, nach Welle 2 um das MAM. Die zweite Zeile der Statusleiste zeigt die aktuelle Aufgabe (statt des Blocks in der To-do-Liste).
- **Bosswellen:** ein Fenster mit Phasenbericht und drei Bonus-Karten; zwei Talentpunkte je Bosswelle, auch für Welle 50 (10 im Einsatz).
- Die Kernplattform lässt sich im Einsatz nicht abreißen.
- Fragen: Hast du die Shop-Kategorie gefunden? Waren die Preise klar? Haben ADAs Aufgaben geholfen?
- **Kern-Zugang:** Riegeln deine Bauten den Kern ab, startet die Welle (oder die Bohrung) nicht; die Sperrstelle steht auf der Karte. Ein Bau, der den letzten Weg schließen würde, ist im Hologramm rot. Abwehrmauern dürfen schließen.
- **Instabiler Boden:** Im Einsatz und im Endlos keine Fabrikgebäude in 60 m um den Kern (geprüft am Umriss des Gebäudes).
- Gegner laufen um Maschinen und Türme herum, statt an ihnen hängen zu bleiben.
- Im Baumodus zeigen kleine orange Leuchtsignale den 60-m-Ring; würde ein Bau den letzten Weg schließen, zeigen grüne Signale diesen Weg.
- **MAM-Baum entflochten:** Der Industrie-Baum hat sechs Einstiege (Fertigung, Kupfer, Bänder, Strom, Schwefel, Quarz) und keine Pflichtkette mehr. Band Mk2 braucht kein Kupfer mehr, die Raffinerie hängt am Kohlekraftwerk, Schwefel bringt Schwarzpulver. Bolzen- und Tesla-Linie gehen ab Welle 3, der Gewehrturm ab Welle 5. Schildgenerator und Störfeld-Projektor sind keine Gabelung mehr.
- **Festplatten abgeben:** Im AWESOME-Shop (Pionier und Kern) tauschst du eine übrige Festplatte gegen 12 Coupons (Einsatz und Endlos).
- **Freies Spiel mit Abwehr:** Die andere Seite einer Forschungs-Gabelung ist dort auch erforschbar, zum doppelten Coupon-Preis.
- Fragen zur Forschung: Musstest du dich beim ersten MAM-Besuch nach Welle 2 für eine Linie entscheiden? Musstest du je etwas erforschen, das du nicht wolltest? Lagen Festplatten herum, und wofür hättest du sie gern ausgegeben?
- Fragen: War klar, warum eine Welle nicht startete? Hat das rote Hologramm etwas gesperrt, das du nicht erwartet hast?
- **Mehr Herausforderung:** In Normal, Hart und Albtraum haben Gegner mehr Leben und legen je Welle schneller zu; der Kern hat in Normal 20 000 LP. Ab 0.15 haben Gegner im Einsatz noch einmal etwa 20 % mehr Leben. Jeder Einsatz beginnt mit 40 FICSIT-Coupons für die ersten Türme. Endlos-Wellen behalten ihre Schwierigkeit. Fragen: Ist Normal noch fair, und fühlen sich Hart und Albtraum wie eine echte Herausforderung an? Was hast du mit den 40 Coupons gekauft, und waren die ersten Wellen noch spannend? Als ADA sagte, dass Hogs jetzt zwei Bolzen brauchen: War klar, was zu tun ist?
- **Flieger** (Vogelschwarm ab Welle 43, Säure spuckende Mantas ab Welle 45) und eine schwerere zweite Hälfte (Gegnerleben wachsen ab Welle 31 schneller). Handwaffen sind anfangs schwächer und werden stärker. Fragen: War die zweite Hälfte noch gefährlich? Hast du die Flieger rechtzeitig bemerkt?
- **Neuer Baum Energie:** Kohle, Öl und (nach Welle 50) Kernkraft in einem eigenen MAM-Baum, nichts wird ausgeschlossen. Bessere Brennstoffe geben jedem Kraftwerk mehr Leistung: Kompaktkohle 100 MW, Petrolkoks 125 MW, Turbotreibstoff 325 MW, Raketentreibstoff 400 MW. Fragen: Hast du eine Stromlinie ausgebaut oder Kohle und Öl gemischt? War die Teslaspule mit billigerem Strom zu stark?
- **Fehlerbehebungen aus dem Gegencheck:** Ein abgeriegelter Kern aus einem alten Spielstand meldet sich kurz nach dem Laden. Der Forschungsreiter im Kern-Menü ist auf Englisch. Festplatten lassen sich auch ohne Coupons abgeben.

### Was wir wissen wollen
- Bis zu welcher Welle, wie lange, welche Türme?
- Munition je Stück: Wie viele Türme versorgt bei dir ein Miner, eine Kette, ein Band? Ging die Munition aus, und in welcher Welle?
- Endlos-Wellen: Ist die Uhr zu hektisch oder zu ruhig? In welcher Welle kippte es, und woran lag es (Türme, Munition, Gegnerart)?
- Freies Spiel mit Abwehr: Hat sich die Bohrung gelohnt? War klar, wo der Kern hin muss?
- Spaß (1–5), Schwierigkeit je Abschnitt (W1–10, 11–20, 21–30, ab 31), war klar, was zu tun ist?
- Hat der Pionier etwas ausgemacht? Welche Rolle hast du gewählt?
- Fehler: was, in welcher Welle, möglichst mit Screenshot. Am einfachsten über **Fehler melden / Idee** im Kern-Menü.
- Bitte den Rückmeldebogen ausfüllen: <Link>

### Logs (bei Fehlern)
**Fehler melden / Idee** öffnet ein ausgefülltes GitHub-Issue und einen Ordner mit Log und Bildschirmfoto. Sonst in SMM: **Hilfe → Debug-Infos erzeugen** und die Zip schicken, oder `%LOCALAPPDATA%\FactoryGame\Saved\Logs\FactoryGame.log` **vor** dem Neustart kopieren, dazu den Ordner `%LOCALAPPDATA%\FactoryGame\Saved\FicsitTD`.

### Bekannte Probleme
Vollständige Liste im Handbuch: https://spancken.github.io/FicsitTD/#issues (Abschnitt „Bekannte Fehler“). Die wichtigsten:
- Kein dedizierter Server. Koop ist bisher mit zwei Spielinstanzen auf einem Rechner getestet, noch nicht auf zwei Rechnern.
- Balance nicht fertig (enge Stellen um Welle 10–16, Kern-LP am Ende schwanken stark).
- Gegner bleiben selten an Felspfeilern hängen und werden nach einer Weile automatisch versetzt.
- Coupons bleiben nach dem Einsatz im Inventar.
