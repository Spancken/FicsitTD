# FicsitTD: Spielregeln

**Die einzige gültige Beschreibung des Spiels.** Ab 0.77 gilt bei Widersprüchen zu Konzepten oder älteren Notizen dieses Dokument. Konzepte erklären, *warum* etwas so ist; hier steht, *wie* es ist.

- **Stand:** Mod-Version siehe `Mods\README.md`.
- **Zahlen:** Der Abschnitt „Zahlen“ wird vor jedem Build automatisch aus dem Code erzeugt (`Tests\erzeuge_spielregeln.py`). Alle anderen Abschnitte werden von Hand gepflegt und bei jeder Regeländerung angepasst.
- **Kennzeichnung:** *(geplant)* = beschlossen, noch nicht gebaut. *(ungetestet)* = gebaut, aber nicht im Spiel oder Selbsttest belegt.

---

## 1. Leitidee

> **Die Fabrik ernährt die Verteidigung, die Verteidigung schützt die Fabrik.**

- Türme brauchen echte Munition aus echten Produktionsketten. Sie kommt über Band oder Rohr. Dazu brauchen die Türme Strom.
- Türme verbrauchen echte Munition. Das Baumaterial der Kontingent-Gebäude kommt im Einsatz beim Kauf mit (Startkit und jeder Kontingentkauf liefern es ins Inventar, Entscheidung 02.11., bestätigt 16.11. bis zur Messung mit dem Fabrik-Prüfstand). Was nicht mehr ins Inventar passt, wartet am Kern (E am Kern holt es); *(0.14-dev, 30.11.)* solange zeigt die zweite Statuszeile „BAUMATERIAL AM KERN: N Teile“; die Fabrik liefert vor allem Munition, Strom und Freies-Spiel-Material. FICSIT-Coupons (vom Abwehrkern, im Code und Log weiter „EP“) und Festplatten (Forschung, im Code weiter „FP“) sind die Währungen. **Seit 0.10.0 sind beide echte Items des Spiels:** Coupons = `Desc_ResourceSinkCoupon` im Inventar (ist es voll, warten sie am Kern und kommen beim Öffnen des Kern-Menüs nach), Festplatten = `Desc_HardDrive` statt der früheren FICSIT-Kampfdaten. Alte Spielstände werden beim Laden umgestellt. Die Festplatten-Forschung des Spiels (Alternativrezepte) ist im Einsatz gesperrt. Der AWESOME-Schredder (bis 0.13 „AWESOME-Sink“) ist im Einsatz gesperrt (0.84.4).
- Die Wellen werden mit der Wellennummer stärker, nicht mit der Größe der Fabrik.
- Eine Niederlage löscht nie die Fabrik.

## 2. Modi

| Modus | Inhalt |
|---|---|
| **Einsatz** (Hauptmodus, **Standard für neue Spiele** seit 18.11.; **Startfenster** nach der Landung: Spielmodus und Stufe wählen, einmal je Spiel, `ATDSpielstand::mModusGewaehlt`, Schalter `Spielmodus.Startfenster`, Befehl `/td startfenster`) | fester Kernplatz je Biom, Kontingente, Coupons/Festplatten, Phasen mit Bossen. **Startkapital** 40 Coupons einmal je Einsatz, mit dem Startkit, nicht in Endlos-Wellen (`Einsatz.Start.Coupons`, 24.11., Marius: frühes Scheitern entschärfen; Stufen-LP unverändert) |
| **Endlos-Wellen** *(0.11-dev, Spielmodus 2, Marius 15.11., nach Gegencheck)* | wie Einsatz (Kernplatz, Kontingente, Coupons/Festplatten, MAM), aber Wellen **auf Zeit**, **ohne Ende**, immer aus **einer** Front. **Zeitplan je Stufe** (erste Welle / Abstand): Erkundung 10 min / 240 s, Normal 8 min / 220 s, Hart 7 min / 165 s, Albtraum 6 min / 150 s (`Endlos.<Stufe>.ErsteWelle`, `.Abstand`). Der Abstand zählt **ab Wellenbeginn** und sinkt je Welle um 1,5 s bis 90 s (`Endlos.AbstandJeWelle`, `Endlos.AbstandMin`). Budget je Welle × 0,9 (`Endlos.BudgetFaktor`), ab Welle 50 je Welle 3 % mehr Gegnerleben, zinsartig (`Endlos.LPWachstum`, `Endlos.LPWachstumAbWelle`) – sonst gibt es nach W50 keinen Druck mehr (16.11., Simulation, Fahrplan P2). **Ab Welle 60** wächst zusätzlich die Gegnerzahl je Welle um 2 bis 240 (`Endlos.MehrGegnerJeWelle`, `Endlos.MaxGesamt`) und der Elite-Anteil um 1 Prozentpunkt je Welle bis 60 % (`Endlos.EliteMax`) *(17.11., Marius)*. Ist die Welle früher erledigt, bleibt die Restzeit als Pause, mindestens 30 s (`Endlos.MinPause`). Läuft die Zeit ab, kommt die nächste Welle **obendrauf** (Reste bleiben, 5 s `Endlos.UeberlaufPause`), anhalten geht nicht. **Gegnerstrom:** 2 Gegner je Sekunde statt Pakete von 5 alle 0,25 s, große Wellen schneller, damit der Nachschub nach der Hälfte des Abstands draußen ist (`Endlos.NachschubPaket`, `.NachschubTakt`, `.StromAnteil`). **Keine Bausperre** während der Welle. **Vorziehen** („Welle vorziehen“) gibt 1 Coupon je 10 s Restzeit (`Endlos.VorziehSekundenJeCoupon`). **Nach jeder Bosswelle** mindestens 5 min Pause (`Endlos.BossPause`) und eine Bonuswahl im Kern-Menü wie im Einsatz (Abschnitt 3: drei Karten Coupons, Kern, Ausbau); nicht abgeholte Boni bleiben offen, gewählt wird zwischen den Wellen. Eine **Bosswelle im Überlauf** (Boss lebt noch) bringt keine Pause und keinen Bonus; noch nicht losgeschickter Nachschub verfällt nicht, er kommt vor der nächsten Welle, und die Uhr läuft auch, solange Nachschub aussteht. *(Nachprüfung 16.11., Marius)* **Laden und Turmlevel** gehen auch in der Welle (keine Bausperre). **Keine Spielstände je Welle** (sonst ließe sich jede Welle über das Lademenü wiederholen). *(Nachprüfung 16.11., Marius)* **Kernverlust beendet den Lauf** mit **Bestwert je Kernplatz und Stufe** im Profil des Spielers *(0.14-dev, Marius 25.11.; Werte im Selbsttest belegt am 25.11., Meldungen im Spiel noch nicht gesehen; bis 0.13 nur je Stufe – der alte Wert bleibt als „alle Orte“ erhalten und wird gezeigt, solange es am Kernplatz keinen eigenen gibt)* (ohne Wertung bei Eingriffen oder erweiterten Spieleinstellungen), kein „Welle wiederholen“. Chat: eine Sammelzeile je Welle, Countdown-Marken nur 60 und 10 s. Der Modus wird am Kern gemerkt (`mLaufEndlos`); `/td modus einsatz` ändert ein Endlos-Spiel nicht. |
| **Aus** *(Spielmodus 0, ab 0.11-dev)* | **Schutz bestehender Welten (18.11.):** Ein geladener Spielstand mit Bauten des Spielers, aber ohne Abwehrkern (z. B. eine Fabrikwelt ohne gespeicherten Modus) wird auf „Aus“ gesetzt, bevor ein Kernplatz entsteht; Hinweis im Chat (`Spielmodus.BestehendeWeltAus`). Normales Satisfactory: keine TD-Rezepte, TD-Forschungsbäume gesperrt (`UTDModusAbhaengigkeit`), kein Kernplatz, kein Knopf „Einsatz starten“. Nur der Spielmodus zählt, ein gebauter Kern nicht (Marius 15.11.). Alte Stände, deren Einsatz ohne Spielmodus lief, stellen ihn mit `/td modus einsatz` um (bleibt beim Speichern erhalten, belegt im Plan `ModusAus`). |
| **Karten** *(0.15-dev, Spielmodus 4, Fahrplan-0.15 K5–K8, 05./06.12.2026; Start, Laden, Fabrikregel, Turmplätze, Forschung und Laden im Selbsttest belegt, Wellen und Flieger (K8) gebaut, Wertung (K9) am 08.12. im Selbsttest belegt)* | Eine gebaute Karte an einem **festen Ort** der Welt (Serpentine Grasfelder, Gabelung Felsenwüste, Spirale Dünenwüste) mit festem Weg, Turmplätzen und 50 Wellen. **Start:** Im Startfenster Modus „Karten“, darunter Karte und Stufe („Nach Karte“ = Vorschlag der Karte, höchstens die höchste freie Stufe). Nach der Landung fliegt der Spieler zur Karte, der Mod baut sie (Bewuchs auf der Karte samt 60 m weg, `Karte.BewuchsRand`) und setzt ihn in den Werkhof. Der Einsatz startet erst, wenn das Netz einen vollen Weg vom ersten Eingang zum Kern trägt. **Fronten** sind die Karteneingänge, jeder ab seiner Welle (Gabelung: Nord ab Welle 11). **Kartengebiet statt Ring:** kein Ring „instabiler Boden“; Fabrikgebäude sind auf der Karte samt 4 m (`Karte.GebietRand`) gesperrt (Grund „Kartengebiet“), daneben überall erlaubt, auch im Werkhof; Logistik ist nicht betroffen; Fundamente der Karte lassen sich nicht abreißen *(Marius 05.12.: „A behalten“, der Werkhof ist Empfehlung, keine Grenze)*. **Turmplätze (K6):** Kampftürme stehen nur auf Turmplätzen, einer je Platz, auch nicht im Werkhof (Grund „Nur auf Turmplätzen“ bzw. „Platz belegt“). Über einem Platz rastet das Hologramm auf die Mitte ein, gedreht wird in 90°-Schritten. Fällt ein Turm, ist sein Platz sofort wieder frei. Im Baumodus leuchten an jedem freien Platz vier grüne Lampen, belegte sind ausgeblendet. Stützbauten (Funkmast, Schild, Lockfeuer, Drohnenplatz, Ölschlick, Störfeld, Reparaturstation, Elektrozaun) sind auf Karten gesperrt. **Forschung und Laden (K7):** Die 11 Knoten für Mauern und Stützbauten (Verstärkte Mauern, Stachelmauern, Tor, Lockfeuer, Funkmast, Schildgenerator, Störfeld, Reparatur- und Kampfdrohnen, Elektrozaun, Ölschlick) bleiben im MAM grau mit dem Grund „auf Karten gesperrt“. Dafür gibt es im Baum Festung vier Knoten nur für Karten: **Leitsender** (ab Welle 12, alle Türme +10 % Reichweite, `Karte.Leitsender.Reichweite`), **Turmtakt I** (ab Welle 15, braucht Turmfertigung II; Schalter „Turmtakt“ im Turmfenster: +25 % Feuerrate bei doppeltem Strombedarf, je Turm, jederzeit umschaltbar), **Turmtakt II** (ab Welle 30, braucht Turmtakt I und das Treibstoffkraftwerk; +50 % bei dreifachem Strom, Schalter reihum aus → I → II → aus; `Karte.Turmtakt.*`) und **Serienfertigung** (ab Welle 10, braucht Turmfertigung II; Grundpreise der Turmkontingente −25 %, `Karte.Serienfertigung.Rabatt`). In den anderen Modi sind diese vier „nur auf Karten“. Den Laden-Abschnitt Verteidigung gibt es auf Karten nicht, Startmauern auch nicht. Alle Zahlen sind Startwerte bis zum Karten-Simulator (K8). Im Kartengebiet sind Abwehrmauern, Sperren, Tore und Spiel-Fundamente, -Wände und -Rampen gesperrt, weil sie den Weg verändern würden; Bänder, Masten und Leitungen gehen auch auf den Blöcken. **Stufen-Sperre** eigene für Karten: Hart nach einem Kartensieg auf Normal, Albtraum nach einem Kartensieg auf Hart, auf irgendeiner Karte; Einsatz-Siege schalten Karten nicht frei und umgekehrt; der Notausgang gilt für beide. **Spielstand:** Der Kern merkt sich Karte und Lage; nach dem Laden wird nichts neu gebaut, die Sperrbereiche unter den Blöcken werden neu gesetzt. **Wellen und Flieger (K8):** Gegner erscheinen nur auf dem Weg, in den ersten Wegzellen hinter dem Eingang (nicht in der Eingangszelle an der Kartenkante, `Karte.SpawnZellen`; Abstand zur Blockwand mindestens 1,5 m bzw. Kapselradius + 0,3 m); ist dort alles belegt, weicht ein einzelner Gegner höchstens 8 Zellen den Weg hinunter aus. Bodengegner laufen auf der Mittellinie des Wegs von Zellmitte zu Zellmitte bis ins Kernfeld (seitlich höchstens so weit daneben, dass zur Wand 1,5 m bleiben), steigen höchstens 1 m hoch, springen höchstens 1,5 m hoch und steigen nie auf einen anderen Gegner; Geschenke auf der Karte sind für sie durchlässig. Staut sich die Welle vor dem Kernfeld, wartet jeder Gegner hinter dem, der näher am Kern steht, ohne versetzt zu werden. Nachzügler setzt das Spiel 30 m den Kartenweg entlang voraus, nie quer über die Blöcke. Vor jeder Welle prüft es, ob der Gegnerweg jedes Eingangs in den Wegzellen liegt (sonst Kartenfehler im Log). Das Wellenbudget wird mit dem Budgetfaktor der Karte multipliziert (alle drei Karten 1,00), sonst plant der Einsatz-Planer 50 Wellen wie gewohnt. Vögel und Mantas fliegen die Flugbahn ihres Eingangs: 12 m über dem Weg von Ecke zu Ecke bis zum Kernfeld, statt geradewegs zum Kern; der Manta kreist am Wegende wie sonst am Kern. Türme auf Kartenplätzen haben keine Köder: Gegner greifen sie nicht an, denn Gegner greifen nur Bauten an, die den Weg versperren (sonst sprangen Stinger auf die Blöcke zu den Türmen). **Optik (K10, Marius 09.12.):** Weg aus Asphalt, Blöcke aus Beton, Turmplätze aus Riffelblech, Kernfeld aus poliertem Beton; jeder Eingang am Kartenrand hat einen Torbogen aus Beton (Sturz über dem Weg, 4 m frei, Mauern darauf), der wie die Fundamente nicht abreißbar ist. Alle `Karte.*`-Zahlen sind Startwerte. **Wertung (K9, Marius 08.12.):** Bestwert je Karte und Stufe im Profil (Welle × 1000 plus Kern-Rest bei Sieg), getrennt vom Einsatz. Drei Medaillen je Karte und Stufe: Sieg, Sieg mit Kern über 90 % und die **Kartenherausforderung**: Sieg, bei dem zu keinem Wellenbeginn mehr als N Turmplätze gleichzeitig belegt waren (Serpentine 12, Gabelung 14, Spirale 10, Startwerte). Ein Lauf aus einem Spielstand vor K9 zählt nicht für die Herausforderung. Das Abschlussfenster zeigt Karte, Medaillen und die Herausforderung mit dem gemessenen Höchststand; der Reiter Laufbahn hat einen Abschnitt Karten (Karte × Stufe) und eine eigene Stufenreihe. Dienstakte: Gruppe Karten (siehe Zeile „Dienstakte“). |
| **Kern-Verteidigung** | freies Feld, Kern beliebig, ohne Kontingente („Sandkasten“ nur noch hierfür, Tests; ab 0.11-dev nur im Entwicklermodus von Hand) |
| **Freies Spiel mit Abwehr** *(0.12-dev, Spielmodus 3, Marius 15.11., Gegencheck Normalspiel)* | normales Satisfactory mit HUB und Meilensteinen, dazu Türme, Mauern und Abwehr-Forschung. **Leitsatz:** Die Fabrik ernährt die Verteidigung, die Verteidigung bringt Ertrag. Nichts greift an, was du nicht eingeschaltet hast. Wer verliert, verliert nur den Ertrag. **Forschung:** Ballistik, Elementar, Festung kosten Coupons statt Festplatten (10 je Festplatte, `Abwehr.CouponsJeFestplatte`); der Baum Industrie ist verborgen, seine Knoten gelten als erforscht, sobald der HUB ihre Spielrezepte freigeschaltet hat. Keine Freigabe „ab Welle“. Turmlevel mit Coupons. Kein Laden, keine Kontingente, kein Kernplatz. **Bohrung:** Abwehrkern als Tiefbohrer höchstens 30 m neben einem festen Rohstoffknoten (nur echte Knoten, keine Rohstoffbrocken *(Nachprüfung 16.11., Marius)*); vor dem Start Platzprüfung im Klartext (Knoten, begehbare Wege). *(0.13-dev, Selbsttest 22.11.)* Riegeln Wände, Fundamente oder seit N1 auch Maschinen und Türme (Sperrflächen im Gegnernetz) den Bohrer ab, startet die Bohrung nicht. Solange eine Bohrung läuft, prüft der Mod das auch vor jeder Bohrwelle und im Hologramm *(Marius 23.11.: bestätigt, wie im Endlos)*; nach der Bohrung ist die Welt wieder frei; die Meldung nennt Bau und Stelle, die Karte markiert sie. Bestehende Fabrik bleibt stehen. Stufen Leicht (Wellen 1–4, 8000 LP, 60 Erz je Welle), Mittel (15–19, 18000 LP, 120 Erz) erst nach einem Erfolg auf Leicht, Schwer (25–30 mit Boss, 24000 LP, 200 Erz) nach Mittel. Erz × Reinheit (unrein 0,5, rein 2). Nach jeder abgewehrten Bohrwelle repariert sich der Kern um 10 % (`Bohrung.Reparatur`; 16.11., Simulation, Fahrplan P3). **Erstlohn** je Rohstoff und Stufe einmal: 2/4/6 Festplatten, auf Schwer +1 Talentpunkt; wiederholbar nur Erz und Pionier-XP (60/120/200). In der Bohrung zerstörte Bauten geben ihr Baumaterial zurück, und zu Beginn jeder Bohrwelle heilen alle Verteidigungsbauten auf 100 % wie im Einsatz *(Nachprüfung 16.11., Marius)*. Wildtiere greifen die Abwehrbauten nicht an, nur die Wellengegner der Bohrung; ein zweiter Kern ist kein Ziel. Kern-Schild und Notreparatur wirken auch in der Bohrung. Bänder rüsten hier nicht automatisch auf (das macht der HUB). Die Forschung kennt hier keine Freigabe „ab Welle“, auch nicht über die Bedingung im Knoten *(Nachprüfung 16.11., Marius)*. Abbruch jederzeit ohne Strafe, bei Kernverlust endet nur der Lauf (Kern repariert sich), nach dem Laden endet eine laufende Bohrung ohne Strafe. Speichern in der Bohrungswelle gesperrt wie im Einsatz. Alte Stände: `/td modus abwehr`. Schlüssel `Bohrung.<Stufe>.*`. |
| Belagerung, Säuberung, Munitionswellen, Fabrik-Störungen | *(abgelöst 15.11. – Bedrohung aus der Fabrik passt nicht ins gemütliche Freie Spiel; aufgehoben für einen späteren eigenen harten Modus)* |
| Mehrspieler | nicht unterstützt (0.13). **0.14-dev, Koop mit Host in Arbeit. Grundlage am 26.11. im Selbsttest mit zwei Instanzen auf einem Rechner belegt (Zustand und Statuszeile beim Mitspieler, „Einsatz starten“ nur Host, „Welle starten“ vom Mitspieler); von Hand, mit zwei Rechnern und bei den Rechten für `/td` ungetestet:** *(30.11.)* Beitreten können nur Mitspieler mit FicsitTD 0.14.x (`RemoteVersionRange` `^0.14.0`, SML prüft beim Beitritt). Die Spiellogik läuft nur auf dem Rechner des Hosts. Mitspieler bekommen den Zustand übertragen (Lauf, Welle, Countdown, Kern, Kontingente, Rang) und schicken ihre Eingaben an den Host; der prüft jede Anfrage neu. **Nur der Host:** Einsatz starten und beenden, „Welle wiederholen“, Spielmodus und Stufe, Bohrung starten und abbrechen *(30.11., Gegencheck 0.14 L4)*, alle schreibenden `/td`-Befehle (Mitspieler: `/td kern status`, `/td hilfe`). Jeder Spieler: bereit melden, im Kern-Menü kaufen und abheben, Bonus wählen, Türme aufwerten, Zielwahl, eigene Talente, Wegvorschau. **Beim Mitspieler seit E4 (26.11.; im Selbsttest mit zwei Instanzen belegt: Stand von Kern, Welle, Fronten, Vorschau, Kontingent, Laden, Rang und Statistik, Türme mit Level, Zielwahl und Ziel, Boss mit Hülle und Balken, Bonusfenster, Bausperren Ring, Kontingent und Welle, kostenloses Förderband, Wegvorschau; ungetestet: Fenster von Hand, Leuchtspur, Elite, Shop-Preise und MAM-Karten, Wegprüfung im Hologramm, zwei Rechner):** Kern-Menü, Turmfenster, HUD, Wellenleiste, Boss-Balken und Bonusfenster zeigen den Stand des Hosts; Türme zeigen Level, Lebenspunkte, Zielwahl und drehen auf ihr Ziel, je Schuss eine Leuchtspur (turmeigene Effekte fehlen noch); Elite und Boss sind größer und gefärbt; Kontingent, Ring, Wellensperre und Wegprüfung gelten in seinem Hologramm; Logistik, HUB, MAM und Shop sind kostenlos; die Wellenvorschau plant jeder Rechner selbst und vergleicht sie mit dem Server (bei eigener `Balance.json` Warnung im Log). Die Knöpfe „Einsatz starten“, „Welle wiederholen“ und „Einsatz beenden“ sieht nur der Host. **Koop-Regeln seit E5 (26.11., im Selbsttest mit zwei Instanzen belegt, von Hand und auf zwei Rechnern noch nicht; Marius 25.11.):** **Depot am Kern:** Mit mehr als einem Spieler bleibt der Lohn (Coupons, Festplatten, Startkapital, Bonus) am Kern; das Kern-Menü zeigt Depot und eigenes Inventar getrennt, abgehoben wird mit „25 Coupons abheben“ (der Host gibt höchstens 25 je Abheben, `Depot.CouponSchritt`) und „Festplatten abheben“. Käufe im Kern-Menü und im AWESOME-Shop, Turmlevel und „Talente neu verteilen“ zahlen zuerst aus dem eigenen Inventar des Käufers, den Rest aus dem Depot (Reihenfolge am 26.11. abends geändert, am 27.11. im Selbsttest mit zwei Instanzen belegt; der AWESOME-Shop seit 30.11., Marius nach dem Gegencheck 0.14: „wie Kern-Menü“); gekaufte Ausrüstung und gekauftes Baumaterial bekommt der Käufer, auch im AWESOME-Shop, und „Festplatte abgeben“ nimmt die Festplatte des Käufers *(30.11., Gegencheck 0.14 F1/F2: vorher bekam der Host die Ware bzw. gab seine Festplatte ab)*. Ausrüstung mit Höchstzahl (Armierpistole, Klingenläufer, Gewehr, Nobelisken-Zünder, Jetpack, Hover-Pack) zählt je Spieler: Jeder kann sein eigenes Stück kaufen, der Preis folgt seinen eigenen Käufen; im AWESOME-Shop verschwindet der Posten erst, wenn jeder Spieler seins hat. Inventar- und Handplätze schaltet das Spiel für alle frei, sie zählen weiter für den Trupp *(30.11., Marius nach Gegencheck 0.14 L3)*; die +30 Inventarplätze ab Start bekommt damit jeder Spieler *(02.12.)*. Material zerstörter Bauten und die Biomasse je Welle liegen am Kern, wer das Kern-Menü öffnet, holt sie. Allein gilt die alte Regel (Lohn ins Inventar, Zahlung zuerst aus dem Inventar); geht der letzte Mitspieler, geht das Depot sofort ins Inventar des Hosts (höchstens 3 s später, mit Chatzeile; was nicht hineinpasst, wartet am Kern) *(01.12., Marius nach Gegencheck 0.14 L7; vorher erst beim nächsten Lohn)*. **Talente je Spieler, Rang gemeinsam:** Die Talentpunkte gelten für jeden Spieler, verteilt wird je Spieler, auch wer später kommt, hat alle Punkte des Trupps. Der Satz jedes Spielers steht im Spielstand und bleibt erhalten, wenn er nicht verbunden ist. Er ist an die Kennung des Spielers gebunden und zusätzlich unter seinem Namen gesichert: Kommt er mit neuer Kennung zurück, findet er seinen Satz über den Namen wieder (nicht, solange ein anderer anwesender Spieler gleich heißt) *(01.12., Marius nach Gegencheck 0.14 L6)*. Talente für den Spieler selbst (Schütze, Jäger, Feldreparatur, Nachschub, Übersteuern) rechnen mit seinem Satz; Talente, die auf Türme und Gegner wirken (Markierungsbonus, Sammelbefehl, Bollwerk, sichere Beute), gelten, sobald ein verbundener Spieler sie hat. Die Wellenbilanz („Trupp: …“) und die Erfahrung zählen alle Spieler zusammen. **Waffenschaden:** Der Schaden der Handwaffen an Wellengegnern wird durch die Zahl der verbundenen Spieler geteilt. **Bereit-Abfrage:** „Welle starten“ meldet mit Mitspielern nur bereit (zweiter Klick nimmt zurück); die Welle startet, wenn alle bereit sind; geht ein Spieler, prüft der Host neu, ob jetzt alle bereit sind *(30.11., L5)*. Der Host hat „Sofort starten“. Wellen auf Zeit kommen unabhängig davon. **Bonuswahl:** Wer zuerst klickt, wählt; alle sehen im Chat, wer es war, die Fenster der anderen schließen. **Sprache:** Chatzeilen an alle und ADA-Ansagen sieht jeder Spieler in seiner Sprache, Antworten des Servers auf einen Klick ebenfalls. Seit 27.11. (Niederlage und Abschlussbericht im Selbsttest mit zwei Instanzen belegt, der Rest ungetestet) auch die Zeilen zum Lauf-Ende (Niederlage, Endlos-Ende, Wertungssatz), Phasen- und Abschlussbericht und die Schlusszeile der Bohrung. Seit 30.11. (Gegencheck 0.14 F6, L20; im Spiel noch nicht gesehen) auch die zweite Statuszeile im HUD, die Ablehnungen des AWESOME-Shops und die Startmeldung der Bohrung. Noch in der Sprache des Hosts: Frontenzeilen beim Start, Versorgungswarnung, die Kaufzeile „Gekauft: …“ des Shops, Öl-Hinweis, die übrigen Zeilen der Bohrung, Frontmarke im Kompass, Sperrgründe im Hologramm. Wertung je Spielerzahl und eigenes Profil der Mitspieler: siehe Zeilen „Bestwert als Ziel“ und „Laufbahn“. Noch offen: To-do-Liste beim Mitspieler, Platzprüfung der Bohrung beim Mitspieler, Bilanz je Spieler. |
| Kern ohne Spieler in der Nähe | **0.14-dev (26.11.; am 27.11. im Selbsttest belegt: Spieler 605 m vom Kern, kein Gegner fällt oder fährt sich fest, ohne die Ladequelle 6 bis 7 Abstürze; im Koop, im Endlos, in der Bohrung und über viele Wellen ungetestet):** Solange eine Kern-Verteidigung läuft (Einsatz, Endlos, Bohrung, Überfall), hält der Kern seine Umgebung im Umkreis von 350 m selbst geladen. Wellen laufen damit auch, wenn alle Spieler woanders sind; Fronten werden erst auf vollständig geladener Umgebung gemessen, der Wellenstart wartet darauf (höchstens 60 s). Bis 0.13 fielen Gegner in diesem Fall durch nicht geladenes Gelände. Schalter `Kern.Ladequelle`. |
| Stufen-Sperre | **0.14-dev (E6, 26.11.; am 27.11. im Selbsttest belegt, von Hand ungetestet; Marius 25./26.11.):** Erkundung und Normal sind immer frei. Hart wird frei nach einem Einsatz-Sieg auf Normal, Albtraum nach einem Einsatz-Sieg auf Hart; ein Sieg an irgendeinem Kernplatz und mit beliebiger Spielerzahl gilt überall, übernommene Siege aus 0.13 zählen mit. Die Sperre gilt für Einsatz und Endlos, Endlos schaltet nichts frei. Schlägt der Startort eine gesperrte Stufe vor (Nordwald Hart, Dünen Albtraum) oder ist sie gewählt, läuft der Einsatz auf der höchsten freien; Startfenster und Chat sagen es. Im Koop zählt das Profil des Hosts; das Startfenster des Mitspielers zeigt seit 30.11. dessen Sperre (Gegencheck 0.14 L11). Notausgang: Sitzungseinstellung „Stufen-Sperre“ auf „Alle Stufen frei“ (für ein verlorenes Profil). Ein Lauf über den Notausgang zählt voll: Freischaltung, Bestwert und Dienstakte wie jeder andere *(30.11., Marius nach Gegencheck 0.14 L10)*. Ein Sieg bleibt gezählt, auch wenn später eine Niederlage mit mehr Wellen den Bestwert stellt. |
| Abschlussfenster | **0.14-dev (E6, 26.11.; am 27.11. im Selbsttest belegt, Deutsch und Englisch, auch mit zwei Instanzen; ungetestet: echter Sieg über 50 Wellen, die Stimmen hat niemand gehört, die Optik ist nicht abgenommen):** Nach Sieg und Niederlage (Einsatz) und nach dem Ende eines Endlos-Laufs öffnet sich bei jedem Spieler ein Fenster: Kernplatz, Stufe, Spielerzahl, geschaffte Wellen, Kern-Rest, Bestwert an diesem Kernplatz (neu, erster oder unverändert), Medaillen mit den neu verdienten, eine neu freigeschaltete Stufe. Läufe mit Eingriffen oder erweiterten Spieleinstellungen zeigen „ohne Wertung“. ADA spricht dazu (Sieg, Niederlage, Endlos-Ende). **Bohrung (27.11.; im Selbsttest belegt, Optik nicht abgenommen, beim Mitspieler ungetestet; Marius 27.11.):** Nach jeder geschafften oder gescheiterten Bohrung öffnet sich dasselbe Fenster mit Rohstoff, Stufe, abgewehrten Wellen, Zustand des Bohrers, Ertrag, Erstlohn, Pionier-XP und dem Hinweis, ob die Bohrung neu in der Laufbahn steht. Nicht nach einem Abbruch durch den Spieler. Schalter `Einsatz.Abschluss.Fenster`. |
| Bestwert als Ziel | **0.14-dev (E6, 26.11.; am 27.11. im Selbsttest belegt: Bestwert je Kernplatz, Stufe und Spielerzahl im Profil; ungetestet: die Anzeige in Kern-Menü und Statuszeile und die Meldung beim Überschreiten):** Kern-Menü und Statuszeile zeigen „Bestwert hier: Welle N“ für diesen Kernplatz, diese Stufe und diese Spielerzahl, jeder Spieler aus seinem eigenen Profil. Überschreitet ein gewerteter Lauf den Bestwert, kommen genau einmal je Lauf eine Chatzeile und ein ADA-Satz (nach dem Profil des Hosts; nichts beim ersten Lauf an einem Ort). Gewertet wird je Spielerzahl: es zählen die beim Ende verbundenen Spieler. |
| Laufbahn | **0.14-dev (E6, 26.11.; am 27.11. im Selbsttest belegt; Optik nicht abgenommen; das eigene Profil des Mitspielers ist im Selbsttest *nicht* belegt – beide Instanzen schreiben dasselbe Testprofil `common`, Gegencheck 0.14 U7):** Reiter „Laufbahn“ im Kern-Menü, aus dem Profil des Spielers über alle Spielstände: freie und gesperrte Stufen; je Spielerzahl ein Raster Kernplatz × Stufe mit sechs Medaillen (Welle 10, 20, 30, 40, Sieg, Sieg mit Kern über 90 %), höchster Welle und Zahl der Läufe; Endlos-Bestwerte je Kernplatz und Stufe; Erstlöhne der Bohrung dieses Spielstands; dazu seit 27.11. (Profileintrag im Selbsttest belegt, die gefüllte Liste noch nicht gesehen; Marius 27.11.) „Bohrung über alle Spielstände“ aus dem Profil: je Rohstoff und Stufe, mit der Zahl der Erfolge. Der Lohn bleibt je Spielstand. Ändert keine Spielwerte. Im Koop schreibt jeder Rechner sein eigenes Profil aus der Meldung des Servers. Die alte `Bestwerte.json` (bis 0.13, eine je Rechner) übernimmt nur das erste Konto, das 0.14 startet; eine Marke daneben nennt es, weitere Konten beginnen leer *(01.12., Marius nach Gegencheck 0.14 L9)*. |
| Dienstakte | **0.14-dev (E7, 30.11.; Marius 25.11. und 30.11., Konzept `Notizen/Konzept-Dienstakte-E7-2026-11-30.md`):** Einträge über alle Spielstände des Kontos, nur Anzeige, kein Spielwert. 24 Einträge: Fortschritt (erste Welle 1, erster Boss 1, Einsatz gewonnen 3, Sieg auf Hart 4, auf Albtraum 5, Endlos Welle 50 3 Punkte), Meisterschaft je Turmlinie Bolzen/Gewehr/Nobelisk/Tesla/Flamme in drei Stufen (Welle 20/35/50 mit mindestens 60 % des Schadens im Lauf aus der Linie; 1/2/3 Punkte; `Dienstakte.Meister.*`), Vielfalt (Sieg mit vier Linien zu je 15 %, 3), Herausforderung (Bosswelle ohne Kernschaden, 2), Sammeln (Sieg in allen vier Biomen, 3). Dienstgrad ab 0/3/8/15/25/38/50 Punkten: Anwärter, Pionier, Vorarbeiter, Schichtleiter, Werksleiter, Abteilungsleiter, FICSIT-Direktor. Neue Einträge: Karte oben in der Mitte und Chatzeile; Anzeige im Reiter Laufbahn; ADA begrüßt nach dem Laden mit dem Dienstgrad. Gezählt wird wie beim Bestwert (keine Eingriffe, kein Kreativ, keine Bohrung), nicht rückwirkend: Ein Lauf aus einem Spielstand vor 0.14 zählt nur, was ab dem Laden geschieht (die geschlagene Bosswelle, Welle 50, der Sieg), keine Meisterschaft und keine Vielfalt *(30.11., Gegencheck 0.14 F5)*. Koop: Der Host prüft, jeder Rechner schreibt sein eigenes Profil; „Sieg in allen Biomen“ prüft jeder Rechner gegen sein eigenes Profil *(30.11., F4)*. Der Dienstgrad steht auch im Abschlussfenster (L12); ADA begrüßt auch im Freien Spiel mit Abwehr (L13). **Karten (0.15-dev, K9, Marius 08.12.; im Selbsttest belegt):** drei Einträge, Karte gehalten (erster Kartensieg, 3), Kartograf (Sieg auf jeder Karte, 3; jeder Rechner prüft gegen sein eigenes Profil) und Sparsam gebaut (Kartenherausforderung erfüllt, 2). Ein Kartensieg zählt nicht für die Sieg-Einträge des Einsatzes (Sieg, Hart, Albtraum, Vielfalt, Biome); die Welleneinträge (erste Welle, erster Boss, Meisterschaft, Bosswelle ohne Kernschaden) zählen auch auf Karten. |

**Länge:** Ein Einsatz über den Spielmodus hat fest **50 Wellen** (Marius 16.11.: ein Lauf darf bis ins Endgame dauern). Den Einsatz von Hand („Einsatz starten“ im Kern-Menü) mit wählbarer Länge (Kurz 20, Mittel 30, Standard 50, Endlos) gibt es nur im Entwicklermodus; ohne ihn nur einmal je Kern, wenn an ihm noch kein Einsatz lief. *(0.11-dev, Gegencheck Einsatz, Marius 16.11.)* Der Singularitätswerfer (ab Welle 51) ist deshalb nur mit der Länge „Endlos“ oder im Spielmodus Endlos-Wellen erreichbar.

**Modus und Stufe sind im Lauf fest** *(0.14-dev, Marius 25.11., im Spiel ungetestet)*: Solange ein Einsatz aktiv ist oder ein Lauf läuft, nimmt der Mod eine Änderung der Sitzungseinstellungen „Spielmodus“ und „Stufe“ zurück und meldet das im Chat. Das gilt auch im Einzelspieler; `/td modus …` und das Startfenster ändern weiter wie bisher.

**Schwierigkeit:** Erkundung, Normal, Hart, Albtraum. Sitzungseinstellung **„Stufe“** (`FicsitTD.StufeInt`, unter „Spielmodus“): 0 **nach Startort** (Standard: Grasfelder Erkundung, Felsenwüste Normal, Nordwald Hart, Dünen Albtraum), 1–4 feste Stufe an jedem Startort. Gilt für Einsatz und Endlos-Wellen. Hart und Albtraum sind **ungetestet** (nur Simulation, Auswahl und Startmeldung sagen es). *(0.11-dev, Gegencheck Einsatz, Marius 16.11.)*

**Spielzeit:** Im Einsatz gibt es keinen Countdown, jede Welle startet erst auf Knopfdruck (Marius 12.11.). Die Spielzeit hängt also nur davon ab, wie lange man zwischen den Wellen baut. Gemessen ist sie nicht.

## 3. Ablauf eines Einsatzes

1. **Start:** neues Spiel, Sitzungseinstellungen, Kategorie „FICSIT Tower Defense“, **Spielmodus „Einsatz“** (seit 0.10.1 Auswahl `FicsitTD.ModusInt`: 0 Aus, 1 Einsatz, ab 0.11-dev 2 Endlos-Wellen, ab 0.12-dev 3 Freies Spiel mit Abwehr, ab 0.15-dev 4 Karten; vorher Ankreuzbox `FicsitTD.TowerDefense`, wird weiter gelesen). Der Hilfetext erklärt jeden Modus auf Deutsch oder Englisch. Weitere Modi kommen als weitere Werte dazu.
   - Der Mod wählt einen von drei festen Kernplätzen im Startbiom.
   - Dort baut er eine Plattform aus Spielfundamenten (6 × 6, 1 m erhöht, Rampenring mit Ecken) und räumt den Bewuchs in 60 m Umkreis.
   - Dann setzt er den Abwehrkern, startet den Einsatz und spielt die ADA-Begrüßung (Deutsch/Englisch).
   - *(0.12-dev, Marius 16.11.)* ADA meldet sich zu Beginn der Bauphase vor einer Welle mit neuer Gegnerart oder Boss mit einem kurzen Satz (Stimme + ADA-Zeile im Chat, je Lauf einmal, ab W60 ein kurzer Satz je Bosswelle; `TDAda.cpp`, abschaltbar `ADA.Ansagen 0`). Gilt in allen Modi mit Wellen, auch in der Bohrung. *(24.11., Marius: Option D)* Im Einsatz zusätzlich einmal der Hinweis „Hogs brauchen zwei Bolzen“ vor der ersten Welle, in der ein Hog mehr LP hat als der stärkste Bolzenturm je Treffer Schaden macht (Normal mit Bolzen L2: W5, Hog 53 gegen 48). Ab dann verpufft ein großer Teil des Bolzenschadens als Overkill (`TDAda::PruefeBolzenSchwelle`).
2. **Aufbauphase:** Ohne Zeitdruck. Die Welle startet mit dem Knopf „Welle starten“ im Kern-Menü (oder `/td kern weiter`); beim Start meldet der Kern im Chat Türme ohne Munition oder Strom (die Meldung hält die Welle nicht auf). Gebaut wird mit dem Startkontingent und mit gekauften Kontingenten. Meilensteine am HUB sind im Einsatz gesperrt, neue Technik gibt es nur im MAM. Blaupausen sind im Einsatz nicht erlaubt (Marius 12.11.).
3. **Welle:**
   - Die Gegner kommen aus 1–3 Fronten und laufen auf Navigationswegen zum Kern.
   - Zu Beginn heilen alle Verteidigungsbauten auf 100 %.
   - Im Verteidigungsfeld (120 m um den Kern) ist das Bauen aller Gebäude mit Kontingent gesperrt, also auch Splitter, Verbinder, Lager, Puffer und Generatoren. Bänder, Rohre und Stromleitungen darf man weiter bauen (Marius 12.11.; Fundamente hat der Spieler im Einsatz nicht, siehe unten). Der Laden ist in der Welle zu, Turmlevel und Talente gehen.
   - Während der Welle kann nicht gespeichert werden, auch der Autosave ruht. Sonst ließe sich Beute durch Laden wiederholen.
   - Die Welle endet, wenn alle Gegner tot sind. Nachzügler werden versetzt oder entfernt.
   - **Kern-Zugang (0.13-dev, Marius 21.11., Selbsttest 22.11.)**: Vor jeder Welle prüft der Mod, ob jede aktive Front den Kern erreicht.
     - Riegeln Bauten den Kern ab, startet die Welle nicht. Das gilt im Einsatz, im Endlos und zwischen Bohrwellen.
     - Erkannt werden Wände, Fundamente, Maschinen und Türme. Maschinen und Türme bekommen dafür im Umkreis von 250 m eine unsichtbare Sperrfläche im Netz der Gegner (`Gegner.BauSperren*`, 0.13-dev N1). Die Gegner laufen um sie herum statt hinein. Ausnahme ist das Ölschlick-Feld: Es ist zum Drüberlaufen da und bekommt keine Sperrfläche (`Gegner.SlickBegehbar`, 23.11.).
     - Die Sperrstelle steht auf der Karte („Kern abgeriegelt: …“) und im Chat mit Bau, Abstand und Richtung, alle 30 s wiederholt.
     - HUD und Kern-Menü zeigen „wartet: Kern abgeriegelt“. Ist wieder ein Weg frei, startet die Welle.
     - TD-Mauern, Sperren, Tore und Zäune dürfen den Weg schließen, denn die Gegner greifen sie an.
     - **Seit 29.11. (GitHub #2, gebaut, im Spiel ungetestet):** Nur eine Front mit geprüftem Weg kann ein Bau versperren. Hat eine aktive Front keinen geprüften Weg, gilt ein Bau am Ende ihres Teilwegs nicht als Abriegelung; der Start hält dann höchstens 20 s (`KernZugang.WarteOhneBau`), und die Fronten werden neu bestimmt.
     - Abgerissen wird nie etwas.
     - Ohne erkannten Bau (Gelände) wartet der Start höchstens 20 s (`KernZugang.*`).
     - Die eigene Kernplattform riegelt nie ab. Endet der Weg an einem ihrer Fundamente, ist das Netz noch nicht fertig (Fels-S8 braucht nach dem Bau bis 95 s). Das zählt als Netzumbau: Die Ladeprüfung versucht es erneut, der Wellenstart wartet höchstens `KernZugang.WarteNetz`. Beim Bau des Kernplatzes frischt der Mod das Netz um die Plattform alle 20 s auf, bis aus 100 m ein voller Weg zum Kern führt, höchstens 120 s lang (`Kernplatz.NetzAuffrischTakt`, `Kernplatz.NetzWarteSekunden`).
     - **Labyrinthe (23.11., Gegencheck Konzept Frage 5):** Ringe und Gänge aus Abwehrmauern mit Lücken sind erlaubt, die Gegner laufen den ganzen Umweg. Die Wegsuche prüft dafür bis zu 8192 Knoten (`Wege.SuchKnoten`, die Engine hat 2048). Mit der Engine-Grenze gab sie bei drei Ringen auf und meldete „Durchbrechbar“ (Selbsttest `Labyrinth`).
   - **Instabiler Boden (0.13-dev K2, Marius 21.11.):** Im Einsatz und im Endlos lassen sich in 60 m um den Kern (Marius 22.11., vorher 40 m) keine Fabrikgebäude des Spiels bauen (Maschinen, Lager, Generatoren, MAM, Shop, HUB; `Einsatz.Ring.Radius`). Das Hologramm sagt „Boden instabil“. Bauten des Mods (Türme, Mauern, Stützbauten) und Logistik gehen. Was schon steht, bleibt stehen.
   - **Wegprüfung beim Bauen (0.13-dev K4):** Solange ein Kern läuft, ist ein Bau, der den letzten Weg der Gegner zum Kern schließen würde, im Hologramm rot („Würde den letzten Weg zum Kern schließen“). Grundlage sind 16 Wege aus 16 Richtungen (120 m). Das gilt auch für Türme. Abwehrmauern, Sperren, Tore und Zäune dürfen schließen.
   - **Klippenprobe (ab 0.11-dev):** Seit 23.11. läuft sie mit der Frontprüfung schon 5 s nach Beginn der Bauphase (`Gegner.FrontPruefungAufbau`), damit Wegvorschau und Frontmarker den echten Weg zeigen. Beim Wellenstart prüft sie noch einmal. Vor jeder Welle fährt eine Gegner-Kapsel (Radius und Halbhöhe 70 cm) jeden vollen Frontweg in 2-m-Schritten ab. Klippen mit Flächen steiler als 45 Grad, an denen sie hängen bleibt, werden vorab aus dem Navigationsnetz genommen (`Gegner.KlippenProbe*`, höchstens `Gegner.KlippenSperrenMax` = 24 je Abwehrkern; bis 27.11. je Sitzung, die Umstellung ist im Selbsttest mit zwei Bohrplätzen belegt). Nach dem Netzumbau planen marschierende Gegner ihren Weg neu. Liegt die Hängestelle am Startpunkt einer Front, wird der Startpunkt entlang des Frontwegs hinter die Sperrfläche verlegt (`Gegner.FrontVerlegen`, 16.11.). Seit 23.11. nur auf einen Wegpunkt mit Freiraum: Im Umkreis von 12 m darf keine Klippe stehen (`Gegner.FrontFreiRadius`). Vorher landete der Start von Gras-S8 Front 1 mitten in einem Klippenfeld, und große Gegner (Kapsel bis 1,8 m, die Probe prüft mit 70 cm) blieben dort hängen. **Frontwahl mit Klippenprobe (0.14-dev, 27.11.; im Selbsttest in einem Lauf belegt: Plan `Bohrung` ohne Festgefahrene; außerhalb der Bohrung ungetestet):** Wo die Fronten nicht je Kernplatz feststehen (Bohrung, Kern-Verteidigung), prüft schon die Frontwahl jeden Kandidaten mit der Probe, ohne zu sperren. Eine Front, deren Startpunkt an einer Klippe liegt (Klippe im Umkreis von 12 m oder Hängestelle im Schutzbereich des Startpunkts), wird nur noch gewählt, wenn es keine andere gibt, in der Bohrung dann gar nicht; Wege mit mehr Hängestellen, als Sperrflächen erlaubt sind, kommen nach den übrigen (`Gegner.Frontwahl.Klippen`). **Seit 01.12. (im Selbsttest belegt mit `Bohrung-Zwei-Plaetze`):** Wege ganz ohne Hängestelle kommen vor Wegen mit Hängestellen, die Länge entscheidet nur innerhalb dieser Gruppen (`Gegner.Frontwahl.OhneHaenge`). Anlass: Am zweiten Bohrplatz nahm Front 1 den längsten Weg durch ein Klippenfeld, und die 24 Sperren je Kern reichten nicht. Anlass: Im Testplan `Bohrung` lag der Startpunkt einer Front direkt an einer Felswand, die Gegner fuhren sich am Spawn fest. **Freiraum am Spawnpunkt (27.11.; im Selbsttest gelaufen, kein Gegner festgefahren, Wirkung nicht bewiesen):** Gegner erscheinen in einem 40 m breiten Feld quer zur Front (`Wellen.SpawnBreite`); ein Punkt mit einer Klippenwand im Umkreis von 3 m wird verworfen (`Wellen.SpawnFreiRadius`). **Klippenfuß (0.15-dev, 03.12. abends; im Selbsttest gelaufen, Testfenster 2: Endlos-Lang 1 statt 5 Festgefahrene):** Diese Freiraum-Prüfung (Spawnpunkt, Startpunkt bei der Frontwahl, verlegter Startpunkt) sucht auch in 0,5 m Höhe nach steilen Klippenflächen (`Gegner.KlippeFussHoehe`, 0 = aus). Anlass: Felspfeiler laufen unten flach aus; auf Fels-S8 blieben große Gegner am Fuß von `CliffPillar_02` neben dem Startpunkt der Nordwest-Front hängen, die Strahlen in 1,5 m gingen darüber hinweg. **Fußsperre im Spawnfeld (0.15-dev, 04.12.; gebaut, im Spiel noch nicht getestet):** Vor der ersten Welle einer Front wird ihr Spawnfeld (quer 40 m plus 15 m, längs ±15 m) im 4-m-Raster abgetastet, in 0,5 m Höhe. An jeder steilen Klippenfläche kommt ein kleiner Kasten (2 m) ins Navigationsnetz, über den kein Weg führt. Um den Startpunkt selbst bleiben 3 m frei (`Gegner.FussSperre.*`, Radius 0 = aus). Anlass: Nach dem Klippenfuß-Fix spawnten auf Fels-S8 keine Gegner mehr am Pfeilerfuß, sie liefen aber im Spawnfeld daran entlang und blieben hängen (Testfenster 2: 3 in 4 langen Läufen). Die Klippensperre greift dort nicht, weil der feste Startpunkt im Kasten des Pfeilers liegt. **Abstand zu anderen Gegnern beim Spawn (0.15-dev, 03.12.; im Selbsttest belegt, Testfenster 1: 0 Gegner im Gedränge, Gegenprobe 6):** Ein Spawnpunkt braucht Abstand zu jedem lebenden Wellengegner, die Kapseln dürfen sich nicht berühren, dazu 0,5 m Lücke (`Wellen.SpawnLuecke`, 0 = aus). Ist am Start kein Platz frei, wartet der Nachschub, statt an den Startpunkt der Front auszuweichen; nach 10 s erscheint der Gegner trotzdem (`Wellen.SpawnWarteMax`, gezählt als Hilfe „Spawn im Gedränge“). Anlass: Auf Fels-S8 stand ein Alpha-Spitter 48 s im Kollisionszylinder eines Nuklear-Hogs, 5 m vom Startpunkt der Nordwest-Front, bis ihn das Sicherheitsnetz versetzte.
   - **Feste Fronten je Kernplatz (ab 0.11-dev, 18.11., Marius):** Jeder der 12 festen Kernplätze hat vier feste Fronten (Richtung und Abstand, gemessen auf Normal, Tabelle `TDFesteFronten`), in der Reihenfolge, in der sie aufgehen. Auf anderen Stufen gilt der Abstand der Stufe; hat er keinen vollen Weg, nimmt die Front den nächsten Abstand derselben Richtung. **Seit 29.11. (GitHub #2, gebaut, im Spiel ungetestet):** Hat keiner der drei Abstände einen vollen Weg und ist das Netz fertig, nimmt die Front die nächste Richtung mit vollem Weg, die nicht neben einer anderen festen Front liegt (`Gegner.FesteFrontenErsatz`). Fehlt einer festen Front noch der Weg (Netz nicht geladen), sucht die Prüfung vor der Welle neu, der Start wartet bis zu 30 s (`Gegner.FrontenWarteMax`), sonst zählt das Sicherheitsnetz „Fronten ungeprüft“. Gras-S8 Front 1 ist seit 24.11. r14 nah statt r13 fern; der Weg von r13 lief durch eine Schlucht. Messen lassen sich Kandidaten mit `Test.FrontR1..4`/`Test.FrontD1..4`, ohne neuen Build. Kerne ohne festen Platz (Bohrung, Entwickler) wählen wie bisher: zuerst der längste geprüfte Weg, dann größter Winkelabstand. Schalter `Gegner.FesteFronten`. **Wegvorschau (seit 29.11., Live-Test Marius, im Spiel ungetestet):** zeigt nur die Fronten der nächsten Welle; eine neue Front erscheint erst, wenn sie in der Bauphase davor angesagt ist.
   - **Weltobjekte am Weg (ab 0.11-dev):** Erzvorkommen, Steinknoten, Krabbennester, Nuss- und Beerenbüsche und (seit 04.12.) FICSMAS-Geschenke bis 400 m um den Kern stehen als Sperrfläche im Navigationsnetz, die Wege führen um sie herum. Seit 18.11. laufen Wellengegner durch diese Objekte hindurch, wenn sie deren Kante streifen. Vorher blieben sie an der Kante hängen und mussten versetzt werden (`Gegner.HindernisseDurchlaufen`). Die Geschenke bleiben liegen und lassen sich weiter einsammeln. Anlass: Im Dezember hingen zwei Hogs an einem Geschenk (Testfenster 2).
4. **Nach der Welle:**
   - Es gibt Coupons, Festplatten und Biomasse.
   - Der Kern repariert sich (Grundreparatur, mit Forschung mehr).
   - Beute liegt am Boden oder kommt nach 60 s an den Kern.
   - Der Mod speichert einen Spielstand vor und nach jeder Welle, mit dem Namen des Spiels davor (`<Sitzung>_TD_W<n>_Start/_Ende`, seit 0.11-dev; vorher `FicsitTD_W<n>_…` für alle Spiele gemeinsam), nach dem Sieg in Welle 50 vermutlich nicht. Endlos-Modus und Bohrung speichern keine Stände je Welle. Der Stand vom Wellenstart merkt sich selbst, welche Welle er wiederholt.
   - **Chat (17.11., Marius: nur das Wichtigste):** am Wellenende eine Sammelzeile (Coupons, Festplatten, Kern, zerstörte Bauten, beste Türme, dein Anteil), Details im Kern-Menü (Statistik). Der Bauhinweis kommt nur in den ersten drei Wellen. Wichtige Warnungen (Kern unter 50 %, neue Front, Boss) und ADA bleiben eigene Zeilen (`Chat.Sammelzeile`).
   - **Phasenabschluss** nach Welle 10, 20, 30, 40: *(0.11-dev, Gegencheck Einsatz, Marius 16.11.)* Kurzbericht im Chat (Gegner, tiefster Kernstand, Coupons, Festplatten, Schadensanteil je Turmart) und eine Bonuswahl im Kern-Menü, drei Karten aus drei Kategorien *(0.14, Marius 02.12.2026, Entscheidungen 9/10; Werte vorläufig, Simulator-Abgleich offen)*: **Coupons** 60 + 20 × Phase (W10 80, W20 100, W40 140; `Bonus.Coupons.Basis`, `.JePhase`), eine **Kern-Karte** (Kern voll heilen und Maximum dauerhaft +15 % für den Lauf, `Einsatz.Bonus.KernMax`; ohne Forschung Kern-Schild auch „Kern-Schild 2000 zu jedem Wellenstart bis zum nächsten Boss“, `Bonus.Kern.Schild`) und eine **Ausbau-Karte** (Level-Gutschrift bzw. Kontingent-Gutschrift über 1,5 × die Coupon-Karte, `Bonus.Zweckfaktor` – Karten mit festem Zweck sind mehr wert als freie Coupons; 3 Energie-Splitter `Bonus.Splitter`; Linien-Schwerpunkt +10 % Schaden für die Turmlinie mit dem höchsten Schadensanteil der Phase, alle zusammen höchstens +20 % je Lauf, `Bonus.Linie.*`; +5 Festplatten `Bonus.Festplatten`, nur wenn ein erforschbarer Knoten mehr kostet, als man hat). Die Level-Gutschrift zahlt Turmlevel vor den Coupons; die Kontingent-Gutschrift erstattet Kontingent-Käufe (Kern-Menü, `/td kaufe`, AWESOME-Shop) bis zu ihrem Betrag. Das **Angebot wird beim Boss festgelegt** (Startwert aus Kernplatz, Wellensaat, Ort und Welle) und im Spielstand gespeichert – Neuladen bringt kein neues; Koop: alle sehen dieselben Karten, wer zuerst klickt, wählt. Selbsttest: `Test.Bonus.Kern`, `Test.Bonus.Ausbau` erzwingen eine Karte. `Endlos.Bonus.*` sind seit 02.12. ohne Wirkung (nur für alte Balance-Dateien) (offene Boni sammeln sich, jede mit ihrem eigenen Angebot, gewählt wird zwischen den Wellen, Schalter `Einsatz.Phasenabschluss`). Ein Frühstart-Bonus kommt bewusst nicht in den Einsatz.
5. **Niederlage:** Der Kern fällt auf 0 LP, die Fabrik bleibt. Das Kern-Menü bietet **Welle wiederholen** (lädt `<Sitzung>_TD_W<n>_Start`, nur einen Stand dieses Spiels) oder **Einsatz beenden** (keine Kontingente und Sperren mehr, Kern voll und abreißbar; die Welt bleibt frei zum Weiterbauen, in diesem Spielstand startet nie wieder ein Einsatz, auch nicht nach Abriss des Kerns – Merkmal `mEinsatzBeendet` im Spielstand *(Nachprüfung 16.11., Marius)*). Die Kernreparatur im Laden ist dann gesperrt. **„Neu starten“ gibt es für Spieler nicht mehr**: Es behielt Coupons, Turmlevel und Forschung und zahlte alle Wellen noch einmal. Ein neuer Lauf ist ein neues Spiel. *(0.11-dev, Gegencheck Einsatz, Marius 16.11.)* (Im Entwicklermodus bleibt der Knopf für Selbsttests.)
6. **Sieg:** Alle 50 Wellen sind überstanden (in der Kern-Verteidigung: alle Wellen der gewählten Länge). Danach im Kern-Menü: Einsatz beenden.
7. **Abschlussbericht und Bestwert:** *(0.11-dev, Gegencheck Einsatz, Marius 16.11.)* Nach Sieg und Niederlage kommt ein Bericht über den ganzen Lauf (wie der Phasenbericht) und ein **Bestwert je Kernplatz und Stufe** im **Profil des Spielers** (Welle × 1000, beim Sieg plus Kern-Rest in Prozent). **Profil (0.14-dev, Marius 25.11.; im Selbsttest belegt am 25.11., das echte Profil im Handspiel und die Anzeige noch nicht):** `Saved\FicsitTD\<Konto>\Profil.json` auf dem Rechner des Spielers, ein Unterordner je Plattformkonto wie bei den Spielständen. Es gilt über alle Spielstände, ändert keine Spielwerte und führt je Eintrag Mod-Version, Datum und Spielerzahl (eigene Wertung je Spielerzahl, bis Koop immer 1). Geschrieben wird über eine Zwischendatei mit einer Sicherung (`Profil.bak.json`); ist die Datei unlesbar, lädt die Mod die Sicherung und hebt die kaputte Datei auf. Die alte `Saved\FicsitTD\Bestwerte.json` (bis 0.13) wird einmal übernommen und bleibt liegen. Selbsttests schreiben in `Saved\FicsitTD\Profil-Test`, nie ins echte Profil. Ein Lauf mit Eingriffen (Testsprung, `/gib`, `/td fuellen`, Freies Bauen …, gezählt am Kern `mLaufEingriffe`) oder mit den erweiterten Spieleinstellungen des Spiels bleibt ohne Wertung *(Nachprüfung 16.11., Marius)*. Ein Sieg nach „Welle wiederholen“ zählt voll.
8. **Nur im Entwicklermodus:** *(0.11-dev, Gegencheck Einsatz, Marius 16.11.)* Testsprung „zu Welle N“ in der Wellenleiste (jede übersprungene Welle wurde voll belohnt), **Freies Bauen** (Kontingente und Sperren aus; alte Stände schalten es beim Laden ab) und „Neu starten“. Das Startkit gibt es je Kern nur einmal, auch über „Einsatz beenden“ hinweg.

## 4. Kontingente und Laden

- **Begrenzt sind Produktions- und Verteidigungsgebäude**, je Typ. Logistik ist frei: Bänder, Lifte, Rohre, Stromleitungen, *(0.14-dev, 02.12.)* Pipeline-Pumpen Mk1/Mk2 und Ventile (Basisklasse `AFGBuildablePipelineAttachment` in `IstLogistik`: kostenlos, kein Kontingent, im Ring um den Kern baubar, keine Sperrfläche; Pumpen ohne Strombedarf, siehe §7 Energie). Fundamente, Wände und Rampen des Grundspiels sind im Einsatz und im Endlos nicht baubar: ihre Rezepte hängen an HUB-Meilensteinen, die gesperrt sind, und der Shop verkauft sie nicht (Marius 21.11., A5 Nr. 1, Probe `Rezeptprobe` 21.11.: 0 Rezepte). Splitter (auch Smart/Programmierbar), Verbinder, Lager und Flüssigkeitspuffer haben ein Kontingent und stehen nicht im Startkontingent, nur im Laden (Marius 02.11.). Das Abwägen zwischen neuer Fertigung und neuen Türmen ist gewollt (Marius, 05.11.).
- **Laden** im Kern-Menü: Ein Kontingent kostet Coupons, und der Preis steigt mit jedem Kauf. Dazu gibt es Spielerausrüstung und Kernreparatur. Seit 0.9.4 ist der Laden nach Kategorien geordnet (Türme, Verteidigung, Produktion, Strom, Logistik, Pionier, Kern), jede zum Einklappen. Noch nicht Erforschtes ist ausgeblendet, unten steht „N weitere im MAM erforschbar“. Turmlevel kauft man nicht im Laden, sondern im Turmfenster.
- **Spielerausrüstung und Kern im Laden** (kein Kontingent, wirkt sofort; Preise in der Laden-Tabelle unten). Ein Posten verschwindet, sobald das Maximum gekauft ist.
  - Inventarplätze: *(0.14-dev, Marius 02.12.)* nicht mehr im Laden (Kern-Menü und AWESOME-Shop). Dafür startet jeder Einsatz und jeder Endlos-Lauf mit **+30 Inventarplätzen** (`Einsatz.Inventar.Start`). Das Spiel führt die Zahl einmal je Welt, sie gilt für jeden Spieler, auch im Koop und für spätere Mitspieler. Alte Spielstände: früher gekaufte Plätze (Käufe × 5) zählen mit, es gibt insgesamt +30 und nie weniger als vorher; der Kern merkt sich die gegebenen Plätze (`mInventarPlus`), auch über „Einsatz beenden“ und Neustart. Bis 0.13: +5 je Kauf, höchstens 6 Käufe.
  - Handplatz: +1 je Kauf, höchstens 3.
  - Armierpistole, Klingenläufer, Gewehr, Nobelisken-Zünder: je einmal, fester Preis. Kaufbar, sobald Bolzenturm (ab Start), Fabrikator, Gewehrturm bzw. Caterium freigeschaltet sind.
  - Klingenläufer hat man ab Start; der Laden bietet sie nur als Ersatz an, wenn man keine mehr hat (weder im Inventar noch angelegt) *(0.12, C9)*.
  - Nobelisken-Zünder ab der Forschung Caterium, mit 10 Nobelisken (`Einsatz.Laden.Nobelisken-Zünder.Beigabe`). Danach „Nobelisken“: 5 Stück je Kauf, jeder Kauf 20 % teurer. Damit lassen sich Felsen über Rohstoffknoten sprengen, ohne die Nobelisk-Kette *(0.12, C14)*.
  - Kernreparatur: +25 % Kern-LP je Kauf, jeder Kauf 50 % teurer. Nur sichtbar, wenn der Kern beschädigt ist.
- **AWESOME-Shop als Laden** *(0.12 E4, Marius 14. und 21.11.)*: Nach Welle 1 (`Einsatz.Shop.AbWelle`, bis 21.11. nach Welle 2) kommt das Rezept des Shops, kostenlos, Kontingent 1. Er verkauft in sechs Bereichen *(22.11., Handspiel H5: vorher eine Kategorie „FICSIT-Abwehr“)*: Türme, Verteidigung, Produktion, Strom, Logistik, Pionier und Kern, darin Kontingente, Ausrüstung bzw. Kern und Festplatten alle Posten der Ladenliste: Kontingente mit Baumaterial, Ausrüstung, Handplätze (Inventarplätze seit 02.12. nicht mehr, siehe oben), Kernreparatur und die **Festplatte** (40 Coupons, Aufschlag 0,25 = jede weitere 10 teurer, nur im Shop). Preis wie am Kern: `Grund × (1 + Aufschlag × Käufe)`; bei mehreren Stück in einem Kauf gilt die Staffel. *(0.14-dev, 30.11.)* Der Warenkorb zeigt sie schon beim Hineinlegen (bis dahin Stück × aktuellen Preis, abgezogen wurde aber schon die Staffel); nach dem Kauf gleicht der Mod den Coupon-Stand gemessen auf die Staffel ab. Ein Posten ist sichtbar, solange der Einsatz läuft, er erforscht ist und seine Höchstzahl nicht erreicht. Sobald ein Shop steht, verkauft der Kern nicht mehr (`Einsatz.Shop.KernBisShop`), das Kern-Menü zeigt dann einen Hinweis und die Kontingente. Wahrheit sind die Kaufzähler am Kern (`mKontingentGekauft`); alte Stände behalten ihre Preise.
- **AWESOME-Shop im Einsatz** *(0.12, Marius 21.11., A5 Nr. 1)*: Bei aktivem Einsatz oder Endlos blendet der Shop alle Artikel des Spiels aus (Fundamente, Wände, Fabrikwagen, Deko) und lehnt ihren Kauf ab (`Einsatz.Shop.SpielArtikelSperren`). Bauteile des Spiels sind im Einsatz damit weder baubar noch kaufbar. Im Freien Spiel mit Abwehr bleibt der Shop unverändert.
- **Bonusfenster** *(0.12, Marius 21.11., C11; Karten seit 02.12.2026)*: Nach jeder Bosswelle öffnet sich ein Fenster mit Phasenbericht und den drei Karten des Angebots (Plakette COUPONS, KERN, AUSBAU), dazu „Später wählen“; die Wahl bleibt im Kern-Menü offen (`Einsatz.Bonus.Fenster`). Dort steht sie seit 04.12.2026 als eigenes Feld „Bonus nach Welle N – wähle eine Karte“ unter der Kopfzeile, mit denselben drei Karten samt Erklärung und der Zahl weiterer offener Wahlen; die Knopfleiste darunter bricht um, statt aus dem Fenster zu laufen. Die älteste offene Wahl steht vorn. Ein Kern-Schild aus einer später gewählten Karte gilt bis zur nächsten Bosswelle ab der Welle, in der gewählt wird (vorher ab der Angebotswelle, ein alter Schild war damit wertlos). Das Fenster nennt die Talentpunkte aus der Balance (`Pionier.PunkteJeBoss`, 2) – bis 01.12. stand dort fälschlich „ein Talentpunkt“.
- **Einstieg** *(0.13, Marius 22.11.: „dann baut sich alles logisch auf“; vorher 0.12 E5 MAM → Shop)*: Zu Beginn Aufgabe „Baue die HUB“ (Strom aus den Biomasse-Brennern, Wiedereinstiegspunkt), nach Welle 1 „Baue den AWESOME-Shop“ (Kontingente), nach Welle 2 „Baue das MAM“ (`Einsatz.Mam.AbWelle`, Festplatten), je einmal im Chat und von ADA mit Stimme angesagt (Deutsch/Englisch, einmal je Kern), in der HUD-Zeile, solange das Gebäude fehlt.
- **Starthilfe** *(0.14, Marius 02.12.2026, Entscheidungen 7/8)*: In jedem neuen Einsatz zeigt die Statusleiste bis Welle 3 (`Einsatz.Starthilfe.BisWelle`) eine Schrittliste mit 11 Schritten: 1 HUB, 2 Miner auf Eisenerz, 3 Schmelzofen auf Eisenbarren, 4 Konstruktor auf Armierungsbolzen (Rohbolzen), 5 Bolzenturm per Förderband verbunden, 6 Strom am Bolzenturm, 7 Welle gestartet, 8 AWESOME-Shop (nach Welle 1), 9 zweiter Bolzenturm oder Miner gekauft, 10 MAM (nach Welle 2), 11 erste Forschung. Angezeigt werden der offene Schritt und der nächste („STARTHILFE 3/11: …  ·  danach: …“). Jeder Schritt hakt sich am Weltzustand selbst ab (Host wertet aus, gespeichert am Kern) und bleibt erledigt; Logzeilen `Starthilfe: Schritt N erledigt` / `Starthilfe beendet`. Ende nach Welle 3 oder wenn alle erledigt sind. Abschalten: Knopf „Starthilfe: an/aus“ im Kern-Menü (gilt für alle Spieler, über den Fernruf), `/td starthilfe aus|an`, für alle Spiele `Einsatz.Starthilfe` 0. Koop: die Zeile kommt mit der HUD-Zeile beim Mitspieler an (Deutsch/Englisch je Rechner). Neue ADA-Sätze gibt es dafür nicht.
- **HUD-Statusleiste** *(0.12, Marius 21.11., C15)*: oben links Welle, Kern, Coupons, Festplatten, Rang; zweite Zeile „Noch baubar: …“ oder die Aufgabe „Baue den AWESOME-Shop“. Der Notizblock der To-do-Liste bekommt keinen Block mehr (das Spiel liest ihn nur beim Laden); `Einsatz.ToDo.Block` = 1 stellt ihn wieder her.
- **Kernplattform** *(0.12, Marius 21.11., A5 Nr. 6)*: Fundamente und Rampen der Plattform (bis 36 m um den Kern, `Einsatz.Plattform.Radius`) lassen sich im Einsatz nicht abreißen (`Einsatz.Plattform.AbrissSperren`). Ohne Rampen erreicht kein Gegner den Kern (Testfenster 1).
- **Pionier** (Reiter im Kern-Menü; Umbau nach `Notizen\Analyse-Spieler-und-Pionier-2026-11-12.md`: P0/P1 seit 0.9.6, P2 seit 0.9.7, P3/P4 seit 0.9.8):
  - **XP je Welle (0.9.8 halbiert):** 20 + 3 × N, +10 bei vollem Kern, jede zehnte Welle doppelt (`Pionier.XPWelle`, `XPJeWelle`, `XPKernVoll`). Dazu Leistungs-XP: 2 je Prozent Anteil am Wellenschaden (`Pionier.XPJeProzent`; der Anteil zählt höchstens bis `Pionier.XPAnteilKappe`, Standard 100 = ohne Kappe *(0.12, Regler für C10)*) und 1 je 200 reparierte LP (`Pionier.XPJeReparatur`). Eigener Abschuss 3 XP, Elite 10, Boss 50, wenn der Spieler den Gegner in den letzten 5 s getroffen hat. Assist 1 XP.
  - **Rang (0.9.8, Kurve 0.14-dev E8 vom 30.11.):** Schwelle je Rang 5 + 50 × Rang (`Pionier.XPGrund`, `XPSchritt`, bis 0.13 20): Rang 2 bei 55 XP (nach Welle 2), 3 bei 160, 4 bei 315, 5 bei 520, Rang 16 bei 6075 XP; höchstens Rang 16 (`Pionier.MaxRang`). Wer nur baut, hat bei Welle 50 Rang 15, wer mitkämpft (etwa +25 % XP) Rang 16 um Welle 45 (Marius 30.11.: „Mitte“). Bis 0.13 kam Rang 16 schon bei Welle 30. Alte Spielstände behalten ihre XP, der Rang wird neu berechnet und ist danach niedriger. **Talentpunkte (0.12, Marius 21.11., C10):** nur noch aus geschafften Bosswellen (`Pionier.PunkteJeBoss` 2 seit 23.11., vorher 1; Einsatz und Endlos, mit der Bonuswahl) und aus der Bohrung, zusammen höchstens 15 (`Pionier.MaxPunkte` *(Nachprüfung 16.11.)*). Der Rang bringt nur noch die Boni; `Pionier.TalenteAusRang` 1 stellt die alte Regel (ein Punkt je Rang) wieder her. Im Einsatz gibt es so bis Welle 40 acht Punkte, mit Welle 50 zehn. Alle 3 Ränge gibt es +10 LP und +3 % Lauftempo (`Pionier.RangBonusAlle`, `RangBonus.LP`, `RangBonus.Tempo`). Rang und Talente hängen am Spielstand (seit 0.12-dev `ATDSpielstand`) und bleiben auch nach dem Einsatz. Talente neu verteilen kostet 20 Coupons.
  - **Vier Rollen-Zweige mit je 5 Stufen (0.9.8, P3/P4, Marius 12.11.):** Im Einsatz gibt es 10 Punkte *(seit 23.11.: 2 je Bosswelle, auch für Welle 50; `Pionier.PunkteJeBoss`)*. Das reicht für zwei Zweige ganz oder drei zur Hälfte, Stufe 5 ist also erreichbar. Jede Stufe ist eine Fähigkeit, keine reine Prozentzahl. Der Reiter zeigt je Zweig die Wirkung der letzten Welle.
    - **Schütze** (Handwaffen): 1 Kopftreffer ×1,5 · 2 Schnellladen (Nachladen doppelt so schnell) · 3 Durchschlag (nächster Gegner dahinter bis 6 m, halber Schaden) · 4 Munition sparen (jeder vierte Treffer kostet nichts) · 5 Sprengmantel (jeder fünfte Treffer explodiert mit vollem Trefferschaden in 4 m).
    - **Kommandant** (Türme lenken): 1 Zielmarkierung · 2 markierte Gegner nehmen +15 % Turmschaden · 3 stirbt ein markierter Gegner, springt die Markierung auf den nächsten in 10 m · 4 Sammelbefehl (Türme in 30 m schießen 5 s auf dein Ziel) · 5 Übersteuern wirkt auf alle Türme in 20 m.
    - **Techniker** (Bauten halten): 1 Feldreparatur (Bauten in 8 m heilen 5 % LP je Sekunde, 300 LP je Eisenplatte) · 2 Feldreparatur doppelt so schnell · 3 Übersteuern (Knopf im Turmfenster, 10 s +50 % Takt, danach 60 s Pause) · 4 Nachschub (Türme in 20 m ohne Munition bekommen 10 Stück aus deinem Inventar) · 5 Bollwerk (einmal je Welle fällt ein Bau nicht, sondern hält mit halben LP).
    - **Jäger** (Elite und Boss): 1 Schaden an Elite und Boss ×1,5 · 2 selbst erlegte Elite oder Boss: Festplatten und Coupons fallen sicher · 3 Schwachstelle (ein getroffener Boss nimmt 5 s +25 % von allen Türmen) · 4 Boss-Balken zeigt Resistenzen und deinen Anteil · 5 Hinrichtung (Elite unter 15 % LP stirbt beim nächsten Treffer von dir).
  - Die alten Zweige Armierpistole/Gewehr/Nobelisk/Überleben/Mobilität gibt es seit 0.9.8 nicht mehr. Markierung und Jäger-Bonus wirken nur noch mit dem passenden Talent.
  - **Optik (0.10.0, Marius 14.11.):** Der Reiter Pionier zeigt je Rolle einen Kopf mit Spiel-Icon und Stufenplakette und je Stufe eine Kachel mit Icon (gelernt orange, lernbar mit orangem Rahmen, gesperrt gedämpft). Die HUD-Zeile zeigt Symbol und Namen der stärksten Rolle(n). Sichtbare Fähigkeiten an Türmen: Feldreparatur grüner Strahl, Sammelbefehl oranger Strahl zum Ziel, Übersteuern orangener Puls am Turmkopf, Bollwerk helles Aufblitzen.
  - **Handwaffen treffen wie die Türme (0.9.6):** Armierpistole, Gewehr und Nobelisken nutzen den Munitionswert der Turm-Tabelle (Armierungsbolzen 40, Gewehrmunition 12, Nobelisk 150, bessere Munition entsprechend) statt des Spielwerts. Dazu gelten die Resistenzen der Gegner und ein Zuwachs mit der Welle. *Seit 23.11. (Gegencheck Konzept B2, Marius: früh dämpfen, spät stärken):*
    - Der Zuwachs ist dreimal so groß wie der LP-Zuwachs der Welle (`Pionier.WellenAnteil` 3, vorher 0,5).
    - Dafür bekommen Armierpistole, Gewehr und Nobelisk nur 0,3, 0,35 und 0,5 des Tabellenwerts (`Pionier.HandFaktor.*`).
    - **Eigene Munition in der Hand** *(0.14, Live-Test 02.12.2026, Punkt 2)*: Das Gewehr nimmt panzerbrechende Patronen (Schaden als Durchschlag) und Brandpatronen (Feuer, ohne Nachbrennen), die Armierpistole Durchschlagbolzen – mit dem Wert aus der Turm-Tabelle wie oben. Schalter `Pionier.EigeneMunition` (1; 0 = nur Spielmunition wie bis 0.13).
    - Im Prüfstand liegt der Anteil des Spielers damit über den ganzen Lauf bei etwa 12 % (8–24 %). Vorher waren es 29 % in den ersten Wellen und 4 % ab Welle 31.
    - Das Gewehr gibt es erst nach der Forschung Gewehrturm im Shop. Ziel (Marius 12.11.): Ein aktiver Spieler leistet 10–20 % des Wellenschadens, etwa wie ein guter Turm; die Balance bleibt für den passiven Spieler eingestellt.
  - **Bilanz:** Spielerschaden, Anteil am Wellenschaden und Abschüsse stehen in der Meldung nach jeder Welle („Du: …“), im Log („Pionier Welle N“) und in `Metriken.csv` (`Spieler_Schaden`, `Spieler_Anteil_Proz`, seit 0.9.7 auch `Spieler_Assists`, `Spieler_Markbonus`).
  - **Zielmarkierung (0.9.7, P2; seit 0.9.8 nur mit Kommandant 1, Bonus mit Kommandant 2):** Jeder Spielertreffer markiert den Gegner 6 s (`Pionier.Markierung.Dauer`), sichtbar als blaues Licht über ihm. Alle Türme machen an markierten Gegnern +15 % Schaden (`Pionier.Markierung.Bonus` 1,15). Zielwahl „Markierte zuerst“ (neu) nimmt sie vor allen anderen, „Elite und Boss zuerst“ direkt nach dem Boss. Erledigt ein Turm einen markierten Gegner, ist das ein Assist: 1 XP (`Pionier.XPAssist`), Zähler im Wellenbericht.
  - **Jäger (0.9.7, P2; seit 0.9.8 Talent Jäger 1 und 2):** Spielerschaden an Eliten und Bossen ×1,5 (`Pionier.Jaeger.Faktor`). Erlegt der Spieler eine Elite oder einen Boss (Treffer in den letzten 5 s), fallen Festplatten und Coupons sicher (`Pionier.Jaeger.SichereBeute`).
  - Wellengegner greifen den Spieler nie an (Marius 12.11.).
- **Abreißen** gibt den Platz im Kontingent zurück. **Während einer Welle** ist Abreißen im Verteidigungsfeld gesperrt, genau wie das Bauen (*0.11-dev, Marius 17.11.*): Ein Notabriss rettete sonst Turmlevel, die bei der Zerstörung verloren gehen. Wird ein Gebäude in der Welle zerstört, ist das Kontingent danach wieder frei, und das Baumaterial kommt ins Inventar (bei vollem Inventar wartet es am Kern).

## 5. Wellen und Gegner

- **Phasen zu je 10 Wellen**, Boss in Welle 10, 20, 30, 40, 50. Bosswellen haben 60 % des normalen Gegnerbudgets plus den Boss (`Wellen.BossBudget`):
  1. Hogs, ab Welle 7 auch der Klippen-Hog (Marius 08.11.; im Gegnerkatalog und im Phasentext des Spiels steht er bei Phase 4)
  2. Stinger (die ersten in Welle 13)
  3. Spucker Wald
  4. Wüsten- und Wasserspucker
  5. Nuklear-Hog und Johnny
- **Flieger (seit 23.11., Marius: „Flieger bauen“; Spezifikation-Endgame E5; seit 25.11. Vögel und Mantas statt fliegender Krabben, Marius: „das soll was Realistisches sein“):**
  - Modelle und Animationen sind Spiel-Assets: der rote Vogel und der Manta. Sie fliegen ohne Netz über Mauern und greifen nie den Spieler oder die Fabrik an.
  - **Bodentürme treffen sie nicht**, der **Himmelsturm** und die Handwaffen schon.
  - Die Welle endet erst, wenn alle Flieger weg sind.
  - **Vogelschwarm** ab Welle `Flieger.AbWelle` 43:
    - Je Welle `Flieger.Anzahl` 6 plus `Flieger.JeWelle` 0,5 je Welle ab 43, × Budget der Stufe, höchstens `Flieger.Max` 24.
    - Sie verteilen sich auf die Fronten, starten 6–10 m hoch und fliegen schlingernd mit 14 m/s zum Kern, mindestens 5 m über Grund.
    - Am Kern richten sie `Flieger.KernSchaden` 15 × (1 + 0,25 × Wellenzuwachs) an und verschwinden. Ein Treffer tötet einen Vogel.
    - Erste Welle mit Vögeln: Ansage „FLIEGER!“.
  - **Mantas** ab Welle `Flieger.Manta.AbWelle` 45:
    - Je Welle `Flieger.Manta.Anzahl` 1 plus 0,25 je Welle ab 45, × Budget, höchstens 6.
    - Leben: `Flieger.Manta.LP` 1500 × LP der Stufe, wächst ab W45 wie bei den Bodengegnern.
    - Sie fliegen in 18 m Höhe an und kreisen in 30 m Abstand um den Kern. Alle 3 s spucken sie Säure, Schaden 10 × (1 + 0,25 × Wellenzuwachs).
    - Abgeschossen trudeln sie zu Boden.
    - Erster Manta: Ansage „MANTAS!“.
  - *Noch nicht gebaut* (Spezifikation E5): Nester und Luftabwehr-Munition je Turmlinie.
- **Fronten:** Zu Beginn gibt es eine. Weitere kommen laut Stufentabelle dazu (Normal ab Welle 11 und 21).
- **Elite:** 2,5-fache LP, größer, eingefärbt. **Boss:** groß, mit Lebensbalken.
- **Zielwahl der Gegner:** Sie greifen an, was ihnen den Weg versperrt (Mauern). Gedränge am Kern (20 m, 3 s) führt zum Angriff auf den Kern.

## 6. Türme

- **Technik:** Türme sind Maschinen. Ein Produktionszyklus ist eine Aktion: Schuss, Magazin, Entladung oder 1 s Flamme. Maschinenfenster, Rezeptwahl, Strom und Übertakten kommen vom Spiel.
- **Munition je Item *(17.11., Marius, P10)*:** Ein Stück Munition reicht für mehrere Aktionen (`Munition.SchussJeItem.<Rezept>`): Grundmunition 4 (Armierungsbolzen, Nobelisk), Stufe 2 3 (Durchschlag-, Schock-, Streubolzen, Gas-/Puls-/Streu-Nobelisk), Stufe 3 2 (Explosivbolzen, Flak-Kanister, Ficsonium); Gewehr in Magazinen je Stück 3 / 2 / 2 / 2 / 1 (Standard, Zielsuch, Panzerbrechend, Brand, Turbo); Kampfdrohne 4 Einsätze je Ladung; Treibstoff unverändert. Ein Produktionszyklus ist eine Ladung: Er dauert so lange wie die Aktionen daraus, die Aktionen verteilen sich über den Zyklus, beim Gewehr fließen die Schüsse laufend ins Magazin (Dauerfeuer, solange Munition kommt). So zeigt auch das Maschinenfenster den echten Verbrauch. Ziel: ein voller Mk1-Eisenknoten trägt 4–5 Bolzentürme mit Grundmunition, eine kleine Kette 1–2. Startmunition, Pionier-Nachschub zählen Schuss und werden durch die Aktionen je Stück geteilt. Das Turmfenster zeigt „1 Stück = N Schuss · Stück/min bei Dauerfeuer · Band MkN trägt X Türme“ mit der höchsten erforschten Bandstufe *(seit 02.12.2026; vorher fest Mk1)*, beim Flammenwerfer „m³/min bei Dauerfeuer · Rohr MkN trägt X Türme“ (Rohr Mk2 mit der Raffinerie). Dazu *(0.14, Marius 02.12.2026, Entscheidungen 4/5)* die Zeile **„Kette je Turm“** (Maschinen und Rohstoffe je Turm aus der erzeugten Tabelle „Munitionsketten“ unten, auf Level, Takt und Übertakten umgerechnet) und **„Letzte Welle“** (tatsächlich verbrauchte Menge der letzten Welle, Stück bzw. m³ pro Minute und Sekunden mit Ziel ohne Munition; nach dem Laden erst ab der nächsten Welle). Die MAM-Knoten mit Munition haben eine Karte „Kette je Turm: <Munition>“ (Verbrauch, Maschinen, Rohstoffe, Schaden und Rohstoff je Schuss gegen die Grundmunition).
- **Munitionsleitern:** Jede Stufe braucht eine Zutat mehr und kann mehr. Welche Munition ein Turm verschießt, wählt man über das Rezept im Maschinenfenster.
- **Schadensarten:** Durchschlag (Bolzen), Kugel (Gewehr), Feuer (Flamme), Strom (Tesla, Schockbolzen), Explosion (Nobelisk, Flächenschaden des Explosivbolzens; sein Haupttreffer zählt als Durchschlag), Gift (Gas-Nobelisk). Nachbrennen des Flammenwerfers stapelt im Dauerstrahl: jede Flammensekunde plant den Nachbrand für BrennDauer × (1 + L4-Bonus) s, also bei Treibstoff und Raketentreibstoff 3-fach, Turbotreibstoff 4-fach, ionisiertem Treibstoff 5-fach, auf Level 4 jeweils × 1,5 (`TDFlameTurret.cpp`, Prüfung 12.11.). Wie gut sie gegen welche Gegner wirken, steht in der Resistenztabelle unten.
- **Turmlevel 1–5:** Bezahlt wird mit Coupons im Turmfenster. Jedes Level ist am Modell sichtbar.
  - Level 2 gibt es mit dem Turm.
  - Level 3 und 4 kommen mit Turmfertigung II und III.
  - Level 5 (Meisterfähigkeit) kommt mit Turmfertigung IV, bei der Doktrin-Linie schon mit Turmfertigung III.
  - Meisterfähigkeiten (laut MAM-Text Turmfertigung IV): Bolzenturm Doppellauf, Gewehrturm Gurttrommel (+25 % Feuerrate, seit 17.11.; vorher Dauerfeuer, das seit P10 Standard ist), Nobelisk-Werfer Salvenkopf (drei Nobelisken je Salve), Teslaspule Spannungsfeld, Flammenwerfer Feuerteppich, Himmelsturm Sperrfeuer, Singularitätswerfer Ereignishorizont.
- **Zielwahl je Turm:** nächster zum Turm, nächster zum Kern, wenigste LP, meiste LP, Elite/Boss zuerst, markierte zuerst (0.9.7), dazu eine bevorzugte Gegnerfamilie. Beides steht im Turmfenster in der „Turmsteuerung“ links neben dem Maschinenfenster. *(0.14-dev, 30.11.)* Ihre Kopfleiste klappt sie auf und zu. Auf Bildschirmen, die schmaler als etwa 21:9 sind (16:9, 16:10), reicht der Platz links nicht: Sie rückt an den Bildschirmrand, startet zugeklappt und liegt aufgeklappt über dem Rand des Maschinenfensters. Die Wahl gilt für alle Turmfenster bis zum Spielende.
- **Sichtlinie:** Fundamente, Rampen, Träger und Treppen nehmen keine Sicht. Mauern und alle Maschinen des Spiels (Fabrik vor den Türmen) nehmen Sicht. Eigene Verteidigung, Kreaturen und Logistik nehmen keine Sicht. *(seit 0.77, Maschinen bestätigt 12.11.)*
- **Übertakten:** Energie-Splitter im Maschinenfenster, bis 250 % Takt. Die Munition reicht dann kürzer, der Strom steigt. Im TD-Spiel ist das immer freigeschaltet.
- **Strom:** Ohne Netz lädt kein Turm nach. Der Gewehrturm verschießt bei Stromausfall noch sein geladenes Magazin. Die Teslaspule braucht 15 MW Grundlast und 125 MW beim Aufladen (seit 0.80, `Tuerme.Teslaspule.Ladeverbrauch`, vorher 75), mit Akkubank die Hälfte. Gegen Lastspitzen gibt es den Akku im Laden (ab der Forschung Kohlekraft).
  - **Strombedarf in der Welle** *(0.14-dev, Marius 02.12., Entscheidung 6 zu `Notizen/Konzept-Livetest-Punkte-2026-12-02.md`)*: Alle Abwehr-Bauten sind Maschinen und ziehen ihren Strom beim Produzieren, und produziert wird nur mit Ziel oder Arbeit – also in der Welle (Elektrozaun 2 MW bei Gegnern in 15 m, Teslaspule 125 MW beim Aufladen, Störfeld 80 MW, Lockfeuer 5 MW, Ölschlick 2 MW, Drohnenplatz 30 MW, Türme 6–25 MW, Singularitätswerfer 150 MW; Werte aus `Scripts/setup_turret_blueprint.py`). Funkmast (15 MW) und Schildgenerator (60 MW) produzieren dauernd und ziehen auch in der Bauphase. Das **Turmfenster** zeigt in der Zeile „Strom“ den Bedarf in der Welle und in der Bauphase (mit Übertakten), die **Gebäudebeschreibung im Baumenü** und der **Posten im AWESOME-Shop** bekommen eine Zeile „Strombedarf: …“, der **Kern-Laden** zeigt sie unter dem Preis (`FTDStrom::BedarfText`, `LadenText`). Das Tor (2 MW) zieht dauernd und zählt zur Fabriklast.
  - **Strombilanz je Netz** *(0.14-dev, 02.12.)*: beim Wellenstart (mit der Versorgungsprüfung; im Endlos bei der 60-s-Marke) und mit der frühen Frontprüfung in der Bauphase rechnet der Kern je Stromnetz mit Abwehr-Bauten: **Spitze** = Bedarf aller Abwehr-Bauten beim Arbeiten (ohne Standby) + übriger Verbrauch des Netzes jetzt (Fabrik) gegen **Angebot** = Kraftwerke mit Brennstoff + Akku-Abgabe (gespeicherte MWh × 3600 / Wellendauer, Wellendauer = `Strom.Bilanz.DauerGrund` 50 s + `Strom.Bilanz.DauerJeWelle` 1,34 s × Welle). Logzeile `Strombilanz W<n> (<Anlass>): Netz …` je Netz; fehlen mehr als `Strom.Bilanz.Toleranz` (1 MW), kommt eine Warnung im Chat (Deutsch/Englisch) mit den größten Verbrauchern, Spitze, Kraftwerken, Akku und Fehlbetrag. Je Welle und Netz einmal, noch einmal nur bei geändertem Fehlbetrag (5-MW-Stufen). Schalter `Strom.Bilanz.Aktiv`.
  - **Akku ruht in der Bauphase** *(0.14-dev, Marius 02.12., Entscheidung 11)*: Im Einsatz und im Endlos lädt der Akku in der Bauphase nicht und gibt nichts ab; in der Welle puffert er Spitzen und lädt aus echtem Überschuss. Grund: Die Bauphase hat im Einsatz keine Uhr – ein Akku lud dort umsonst voll und ersetzte in einer W30-Welle rund 50 Kohlekraftwerke. Umsetzung: `UFGBatteryInfo::SetActive(false)` je Akku beim Übergang in die Bauphase und alle `Strom.Akku.Takt` s (0,5); die Ladung wird festgehalten und darf in der Bauphase nicht steigen (Sicherheitsnetz, gezählt in der Logzeile „Akku: …“, Ziel 0). Beim Wellenstart bekommt jeder Akku seinen Zustand zurück. Modus Aus, Freies Spiel (auch mit Abwehr und Bohrung), nach „Einsatz beenden“ und mit freier Welt gilt der Akku des Spiels. Schalter `Strom.AkkuNurInWelle` (1, 0 = Gegenprobe). Im Spiel noch nicht nachgemessen; der Simulator kennt den Akku nicht.
- **Kombos (Standard seit 0.84, Schalter `Kombo.Aktiv`):** sieben Wechselwirkungen, je mit Ansage beim ersten Mal und Zähler im Turmfenster. Im MAM steht jede Kombo als Karte an ihrem Knoten.
  - Blitzableiter: Tesla springt bevorzugt auf Gegner mit steckendem Bolzen.
  - Hitzeriss: brennende Gegner verlieren die Panzerung gegen Kugel und Durchschlag.
  - Verpuffung: eine Flamme entzündet die Gaswolke des Gas-Nobelisken.
  - Ölbrand *(0.9.1)*: Flammenwerfer, Brandmunition, Feuerteppich oder ein Lockfeuer in 12 m entzünden das nasse Ölschlick-Feld. Es brennt 5 s mit 20 Schaden/s, wer hindurchläuft, brennt 3 s mit 10/s nach (`Tuerme.Oelschlick.Nachbrennen`, `NachbrennDauer`, `Tuerme.Lockfeuer.Zuendradius`).
  - Engstelle *(0.9.1)*: Steht das Ziel eines Bolzenturms in 12 m um ein Tor, durchschlägt der Bolzen einen Gegner mehr (`Kombo.Engstelle.Radius`, `Ziele`).
  - Sammelpunkt *(0.9.1)*: Gegner, die das Lockfeuer festhält, nehmen 25 % mehr Explosionsschaden (`Kombo.Sammelpunkt.Faktor`).
  - Leiter *(0.9.1)*: Ein Elektrozaun in Reichweite einer Teslaspule leitet jede Entladung an bis zu 3 Gegner, die ihn berühren (4 m, 30 % Schaden; `Kombo.Leiter.*`).
- **Bremsen (0.9.1):** Tesla-Feld, Ölschlick, Störfeld und Singularität stapeln nicht mehr „letzte gewinnt“. Bis zu drei laufen nebeneinander, es wirkt die stärkste; endet sie, greift die nächste.
- **Strahlenschutz (0.11-dev, Marius 16.11.):** Das Munitionslager der Türme ist abgeschirmt, radioaktive Munition (Ficsonium im Singularitätswerfer, Uran) strahlt nur beim Transport (`Tuerme.Abgeschirmt`). Die Forschung Singularität schaltet zusätzlich Hazmat-Anzug und Iod-Filter des Spiels frei (alle Modi; im Einsatz ist der HUB gesperrt).
- **Anschlüsse (Optik-Durchgang 16.11.2026):** Türme und Bauten tragen den Bandeingang (`SM_Input_01`) und den Rohreingang (`SM_Pipe_InPut_01`) des Spiels. Strom kommt über einen **Anschlusskasten im Sockel**, die Statuslampe ist ein **Lampenkopf `SM_TD_StatusLight` auf der Lampenkonsole**. Wand-Stromdose und Original-Lampenmast entfallen. Die Lage aller Anbauten kommt aus `Modelle\Anbauten.json` (`TDAnbauten.inl`). Die Sockel von Gewehr-, Nobelisk- und Flammenturm sind 1,65 m höher, Bolzen- und Himmelsturm 0,65 m, damit der Bandeingang in die Wand passt.
- **Himmelsturm (0.9.3, ungetestet):** In den sechs Rohren stecken sichtbare Flak-Kanister. Je Schuss verschwindet einer, nach `Tuerme.Himmelsturm.Nachladen` (1,5 s) gleitet ein neuer hinein.
- **Flammenwerfer (0.9.3, ungetestet):** Der Strahl besteht aus wandernden Feuerwolken (Flipbook, `Effekte.Flamme.*`).

### Munitionsketten je Turm *(0.14, Marius 02.12.2026, Entscheidung 4)*

<!-- KETTEN-ANFANG -->

*Automatisch erzeugt von `Tests\erzeuge_munitionsketten.py` aus `TDBalance.cpp` und den Rezepten (Simulator `strategien.py`, Rohbolzen aus `create_einsatz_recipes.py`). Dauerfeuer, Level 1, ohne Übertakten. Nicht von Hand ändern.*

| Turm | Munition | Schuss je Stück | Verbrauch/min | Maschinen je Turm | Rohstoffe je Turm | Schaden | Rohstoff je Schuss |
|---|---|---|---|---|---|---|---|
| Bolzenturm | Armierungsbolzen | 4 | 12,5 Stück | 0,83 Konstruktor (Armierungsbolzen) · 0,42 Schmelzofen (Eisenbarren) | 12,5 Eisenerz/min | 40 | 0,25 Eisenerz |
| Bolzenturm | Durchschlagbolzen | 3 | 16,67 Stück | 1,11 Assembler (Durchschlagbolzen) · 1,11 Konstruktor (Armierungsbolzen) · 0,83 Schmelzofen (Eisenbarren) · 0,83 Konstruktor (Schraube) · 0,56 Konstruktor (Eisenstange) | 25 Eisenerz/min | 32 | 0,5 Eisenerz |
| Bolzenturm | Schockbolzen | 3 | 16,67 Stück | 1,11 Assembler (Schockbolzen) · 1,11 Assembler (Durchschlagbolzen) · 1,11 Konstruktor (Armierungsbolzen) · 0,83 Schmelzofen (Eisenbarren) · 0,83 Konstruktor (Schraube) · 0,56 Konstruktor (Eisenstange) · 0,28 Konstruktor (Turbodraht) · 0,22 Schmelzofen (Caterium-Barren) | 25 Eisenerz/min · 10 Caterium-Erz/min | 59 | 0,5 Eisenerz · 0,2 Caterium-Erz |
| Bolzenturm | Streubolzen | 3 | 16,67 Stück | 1,11 Assembler (Streubolzen) · 1,11 Assembler (Durchschlagbolzen) · 1,11 Konstruktor (Armierungsbolzen) · 0,83 Schmelzofen (Eisenbarren) · 0,83 Konstruktor (Schraube) · 0,56 Konstruktor (Eisenstange) · 0,37 Konstruktor (Quarzkristall) | 25 Eisenerz/min · 13,89 Rohquarz/min | 43 | 0,5 Eisenerz · 0,28 Rohquarz |
| Bolzenturm | Explosivbolzen | 2 | 25 Stück | 1,67 Assembler (Explosivbolzen) · 1,67 Assembler (Durchschlagbolzen) · 1,67 Konstruktor (Armierungsbolzen) · 1,25 Schmelzofen (Eisenbarren) · 1,25 Konstruktor (Schraube) · 0,83 Konstruktor (Eisenstange) · 0,62 Raffinerie (Rauchschwaches Pulver) · 0,42 Assembler (Schwarzpulver) · 0,16 Raffinerie (Schwerölrückstand) | 37,5 Eisenerz/min · 6,25 Kohle/min · 6,25 Schwefel/min · 4,69 m³ Rohöl/min | 30 | 0,75 Eisenerz · 0,12 Kohle · 0,12 Schwefel · 0,09 m³ Rohöl |
| Gewehrturm | Gewehrmunition | 3 | 8 Stück | 0,8 Konstruktor (Kupferblech) · 0,53 Assembler (Gewehrmunition) · 0,53 Schmelzofen (Kupferbarren) · 0,53 Konstruktor (Eisenstange) · 0,27 Schmelzofen (Eisenbarren) | 16 Kupfererz/min · 8 Eisenerz/min | 12 | 0,67 Kupfererz · 0,33 Eisenerz |
| Gewehrturm | Zielsuchmunition | 2 | 7,5 Stück | 0,75 Assembler (Zielsuchmunition) · 0,75 Konstruktor (Kupferblech) · 0,5 Assembler (Gewehrmunition) · 0,5 Schmelzofen (Kupferbarren) · 0,5 Konstruktor (Eisenstange) · 0,25 Schmelzofen (Eisenbarren) · 0,12 Konstruktor (Turbodraht) · 0,1 Schmelzofen (Caterium-Barren) | 15 Kupfererz/min · 7,5 Eisenerz/min · 4,5 Caterium-Erz/min | 20 | 1 Kupfererz · 0,5 Eisenerz · 0,3 Caterium-Erz |
| Gewehrturm | Panzermunition | 2 | 12 Stück | 1,2 Konstruktor (Kupferblech) · 0,8 Assembler (Panzermunition) · 0,8 Assembler (Gewehrmunition) · 0,8 Schmelzofen (Kupferbarren) · 0,8 Konstruktor (Eisenstange) · 0,4 Schmelzofen (Eisenbarren) · 0,3 Konstruktor (Stahlrohr) · 0,2 Gießerei (Stahlbarren) | 24 Kupfererz/min · 21 Eisenerz/min · 9 Kohle/min | 13 | 1 Kupfererz · 0,88 Eisenerz · 0,38 Kohle |
| Gewehrturm | Brandmunition | 2 | 12 Stück | 1,2 Konstruktor (Kupferblech) · 0,8 Assembler (Brandmunition) · 0,8 Assembler (Gewehrmunition) · 0,8 Schmelzofen (Kupferbarren) · 0,8 Konstruktor (Eisenstange) · 0,4 Schmelzofen (Eisenbarren) | 24 Kupfererz/min · 12 Eisenerz/min · 6 Schwefel/min | 10 | 1 Kupfererz · 0,5 Eisenerz · 0,25 Schwefel |
| Gewehrturm | Turbomunition | 1 | 9,6 Stück | 0,96 Konstruktor (Kupferblech) · 0,64 Assembler (Turbomunition) · 0,64 Assembler (Gewehrmunition) · 0,64 Schmelzofen (Kupferbarren) · 0,64 Konstruktor (Eisenstange) · 0,48 Gießerei (Aluminiumbarren) · 0,32 Schmelzofen (Eisenbarren) · 0,08 Konstruktor (Aluminiumgehäuse) | 19,2 Kupfererz/min · 14,4 Bauxit/min · 9,6 Eisenerz/min · 7,2 Kohle/min | 15 | 2 Kupfererz · 1,5 Bauxit · 1 Eisenerz · 0,75 Kohle |
| Nobelisk-Werfer | Nobelisk | 4 | 3,75 Stück | 0,38 Assembler (Nobelisk) · 0,25 Assembler (Schwarzpulver) · 0,19 Konstruktor (Stahlrohr) · 0,12 Gießerei (Stahlbarren) | 9,38 Kohle/min · 5,62 Eisenerz/min · 3,75 Schwefel/min | 150 | 0,62 Kohle · 0,38 Eisenerz · 0,25 Schwefel |
| Nobelisk-Werfer | Gas-Nobelisk | 3 | 5 Stück | 0,5 Assembler (Gas-Nobelisk) · 0,5 Assembler (Nobelisk) · 0,33 Assembler (Schwarzpulver) · 0,25 Konstruktor (Stahlrohr) · 0,17 Gießerei (Stahlbarren) | 15 Schwefel/min · 12,5 Kohle/min · 7,5 Eisenerz/min | 20 | 1 Schwefel · 0,83 Kohle · 0,5 Eisenerz |
| Nobelisk-Werfer | Puls-Nobelisk | 3 | 5 Stück | 0,5 Assembler (Puls-Nobelisk) · 0,5 Assembler (Nobelisk) · 0,44 Konstruktor (Quarzkristall) · 0,33 Assembler (Schwarzpulver) · 0,25 Konstruktor (Stahlrohr) · 0,17 Gießerei (Stahlbarren) | 16,67 Rohquarz/min · 12,5 Kohle/min · 7,5 Eisenerz/min · 5 Schwefel/min | 90 | 1,11 Rohquarz · 0,83 Kohle · 0,5 Eisenerz · 0,33 Schwefel |
| Nobelisk-Werfer | Streu-Nobelisk | 3 | 5 Stück | 1 Assembler (Nobelisk) · 1 Assembler (Schwarzpulver) · 0,67 Assembler (Streu-Nobelisk) · 0,5 Konstruktor (Stahlrohr) · 0,5 Raffinerie (Rauchschwaches Pulver) · 0,33 Gießerei (Stahlbarren) · 0,12 Raffinerie (Schwerölrückstand) | 30 Kohle/min · 15 Schwefel/min · 15 Eisenerz/min · 3,75 m³ Rohöl/min | 225 | 2 Kohle · 1 Schwefel · 1 Eisenerz · 0,25 m³ Rohöl |
| Flammenwerfer | Treibstoff | – | 6 m³ | 0,15 Raffinerie (Treibstoff) | 9 m³ Rohöl/min | 80/s | – |
| Flammenwerfer | Turbotreibstoff | – | 4 m³ | 0,21 Raffinerie (Turbotreibstoff) · 0,13 Assembler (Kompaktkohle) · 0,12 Raffinerie (Treibstoff) | 7,2 m³ Rohöl/min · 3,2 Kohle/min · 3,2 Schwefel/min | 120/s | – |
| Flammenwerfer | Raketentreibstoff | – | 4 m³ | 0,13 Raffinerie (Turbotreibstoff) · 0,08 Assembler (Kompaktkohle) · 0,07 Raffinerie (Treibstoff) · 0,04 Mischer (Raketentreibstoff) · 0,01 Mischer (Salpetersäure) · 0,01 Schmelzofen (Eisenbarren) · 0,01 Konstruktor (Eisenplatte) | 4,32 m³ Rohöl/min · 1,92 Kohle/min · 1,92 Schwefel/min · 1,6 m³ Stickstoff/min · 0,4 m³ Wasser/min · 0,2 Eisenerz/min | 140/s | – |
| Flammenwerfer | Ionisierter Treibstoff | – | 3 m³ | 0,1 Raffinerie (Turbotreibstoff) · 0,07 Raffinerie (Ionisierter Treibstoff) · 0,06 Assembler (Kompaktkohle) · 0,05 Raffinerie (Treibstoff) · 0,03 Mischer (Raketentreibstoff) · 0,01 Mischer (Salpetersäure) · 0,01 Schmelzofen (Eisenbarren) · 0,01 Konstruktor (Eisenplatte) | 3,24 m³ Rohöl/min · 1,44 Kohle/min · 1,44 Schwefel/min · 1,2 m³ Stickstoff/min · 0,3 m³ Wasser/min · 0,19 Energiesplitter/min · 0,15 Eisenerz/min | 160/s | – |

<!-- KETTEN-ENDE -->

## 6a. Bauten (Stand 0.9.3; was davon belegt ist, steht in Abschnitt 10)

- **Takt:** Schildgenerator, Funkmast, Störfeld-Projektor, Lockfeuer und Ölschlick-Feld laufen fest mit 100 %. Untertakten würde sie fast kostenlos machen (0.9.6).

- **Abwehrkern:** 16 × 16 m, rund 31 m hoch (seit 0.9.3 doppelt so groß). 16 Köder im Ring mit 9,4 m Abstand, daran greifen die Gegner an.
- **Tor:** 8 m breit mit 4 × 4 m Öffnung. Spieler und Fahrzeuge kommen durch, Gegner nicht. **Seit 0.9.3** braucht es 2 MW (`Bauten.Tor.Strom`). **Ohne Strom bleibt es während der Welle offen**, die Sperre im Navigationsnetz fällt weg und Kreaturen laufen durch (`Bauten.Tor.OhneStromOffen`). Statuslampe: grün mit Strom, gelb ohne Strom in der Bauphase, rot ohne Strom in der Welle.
- **Lockfeuer:** Köder. Sind Gegner in 40 m, öffnen die Klappen, Horn und Leuchte laufen, und 15 s lang gehen alle Gegner in 40 m zum Lockfeuer statt zum Kern. Danach 30 s Pause. Verbraucht Kohle per Band. Kombos: Sammelpunkt (Explosionen in der Nähe +25 %), entzündet Ölschlick in 12 m. Seit 0.9.3 symmetrisch: Leuchte mittig, Horn dreht um die Mastmitte.
- **Ölschlick-Feld:** 8 × 8 m, begehbar. Solange Öl fließt, bremst es. Angezündet brennt es 5 s, seit 0.9.3 mit sichtbaren Flammen über der ganzen Fläche (`Effekte.Oelbrand.*`). Anschluss über ein Pumpenhaus am Rand mit Original-Rohrflansch, Ventil auf dem Dach.
- **Elektrozaun:** seit 0.9.3 ohne Mauer, nur Pfosten, Schaltkästen und leuchtende Drähte. Für Gegner weiter ein Hindernis; wer angreift, bekommt einen Stromschlag. Seit 0.12 nimmt jeder Zaun 2 Kabel: eine Zaunreihe lässt sich vom Mast aus von Zaun zu Zaun verketten (`Bauten.Elektrozaun.Kabel`, C13).
- **Radar (Funkmast):** Türme in 30 m +10 % Reichweite. **Seit 0.9.3:** Rohstoffvorkommen in 150 m werden wie beim Ressourcenscanner angezeigt (`Tuerme.Funkmast.RessourcenRadius`). 30 s vor jeder Welle bis zu ihrem Ende markiert er jede aktive Front auf Karte und Kompass mit Welle, Gegnerarten und Anzahl; blau mit „FLIEGER!“, wenn Flieger kommen (`Tuerme.Funkmast.Vorwarnung`). Nur mit Strom.
- **Schildgenerator:** Kuppel mit 20 m Radius, schluckt Schaden an Bauten (nicht am Kern), 3000 Schild, gebrochen 20 s Ladezeit, sonst 5 %/s nach 5 s ohne Treffer.
- **Störfeld-Projektor** (seit 0.13 keine Gabelung mehr mit dem Schildgenerator): bremst alle Gegner in 15 m auf 60 % Tempo, solange er läuft (1 reanimiertes SAM je 60 s, 80 MW).
- **Drohnenplatz (seit 0.9.3, ersetzt die Reparaturstation):** Gabelung in der Festung ab Welle 40, Reparaturdrohnen **oder** Kampfdrohnen. 2 Drohnen auf Level 1, 3 auf Level 2, 4 auf Level 3 (Level mit Coupons im Gebäudefenster wie bei den Türmen, 0.9.6). Ein Rezeptzyklus ist ein Einsatz: Die Drohne steigt auf, fliegt in 15 m Höhe zum Ziel in 40 m, arbeitet und landet wieder.
  - Reparaturdrohnen: 2 Eisenplatten = 840 LP, 1 verstärkte Platte = 3150 LP für den am stärksten beschädigten Bau.
  - Kampfdrohnen: 2 Gewehrmunition je Einsatz, 3 s lang alle 0,35 s 25 Schaden (`Tuerme.Drohnenplatz.*`).
- **Gestrichen (0.9.3):** Dimensionslager und Reparaturstation sind nicht mehr erforschbar und nicht im Laden. Bereits gebaute bleiben in alten Spielständen erhalten. Ihre Balance-Schlüssel gibt es noch, in den Zahlentabellen sind sie (wie die Panzersperre) ausgeblendet.

## 7. Forschung (MAM)

- **5 Bäume** *(seit 0.13, 23.11.: Energie neu)*: Industrie, Energie, Ballistik, Elementar, Festung, alle ab Start im MAM. Jeder Baum wächst aus mehreren Wurzeln: Industrie seit 0.13 (A6, Marius 22.11.) aus sechs Einstiegen ohne Pflichtkette, nämlich Assembler (Fertigung), Kupfer, Förderband Mk2, Raffinerie (braucht das Kohlekraftwerk aus Energie), Schwefel und Quarz; Energie aus Kohlekraftwerk, Treibstoffkraftwerk und Kernkraft; Ballistik aus Durchschlagbolzen, Gewehrturm, Nobelisk-Werfer und Himmelsturm; Elementar aus Teslaspule und Flammenwerfer; Festung aus Kern-Panzerung, Verstärkten Mauern und Turmfertigung II. Alle anderen Knoten hängen mit einer Linie an einem Elternknoten.
- **Sichtbarkeit:** Ein Knoten zeigt sein Icon erst, wenn sein Elternknoten erforscht ist; vorher ist er ein grauer Platzhalter. Knoten mit Voraussetzung aus einem anderen Baum (z. B. Ballistik braucht den Assembler, Elementar das Kohlekraftwerk) bleiben grau, bis sie erfüllt ist.
- **Infokarten je Knoten:** „Herstellung“ (Zutaten, Maschine, Stück pro Minute, Zutaten der Zutaten, Ziel-Turm), „Bauen“ (Baukosten) und „Vorher“ (nötige Forschung und Freigabe-Welle).
- **Bezahlt wird nur mit Festplatten** (seit 0.10.0, vorher FICSIT-Kampfdaten). Der Preis richtet sich nach der Freigabe-Welle des Knotens (Preisstufen ab Welle 0, 5, 15, 25, 35). Insgesamt gibt es bewusst mehr Knoten, als FP hereinkommen.
- **Freigabe-Welle:** Ein Knoten ist erst ab einer bestimmten Welle erforschbar. Er erbt die Welle von seinen Eltern und Voraussetzungen. Der Status steht im Knotentitel.
- **Gabelungen:** Bei jedem Paar ist nur eine Seite je Einsatz erforschbar. Das ist endgültig. Gabelungen: Streubolzen/Schockbolzen, Zielsuch/Panzerbrechend (beide ab Welle 10), Gas-/Puls-Nobelisk, Kettenblitz/Überlast, Reparatur-/Kampfdrohnen, Kern-Schild/Kern-Geschütz, Doktrin. Schildgenerator und Störfeld-Projektor sind seit 0.13 keine Gabelung mehr.
  - **Freies Spiel mit Abwehr** *(0.13, A6 Entscheidung 8)*: Dort sperrt eine gewählte Seite die andere nicht. Die Gegenseite kostet das Doppelte in Coupons (`Abwehr.GabelFaktor` 2).
- **Einstieg (0.13, A6):** Die erste Forschung ist vor Welle 3 möglich. Kohlekraftwerk, Teslaspule und Durchschlagbolzen sind ab Welle 3 frei (vorher 5 bzw. 6) und kosten damit 3 Festplatten. Der Gewehrturm kommt ab Welle 5 (Marius 22.11. abends: in der Simulation bremste er ab Welle 3 die Mischlinien). Beim ersten Besuch reicht es für genau eine der billigen Linien (Bolzen oder Tesla). Kettenblitz und Überlast ab Welle 6, Caterium und Panzerbrechend ab Welle 10.
- **Gebäudenamen** *(0.14-dev, 30.11.)*: Auf Deutsch heißen die Gebäude des Spiels wie im deutschen Spiel (Fabrikator, Manufaktor, Mixer, Umfüllanlage, Kohlegenerator, Treibstoffgenerator, Flüssigkeitsspeicher, Energiespeicher, Wasserextraktor, Quellenextraktor, Lagercontainer, Förderband-Fusionator; `TDSprache::SpielNamen`). Schlüssel in Balance, Spielstand und diesen Spielregeln bleiben die alten (z. B. `Einsatz.Laden.Assembler`).
- **Energie und Brennstoffe** *(0.13, Marius 23.11., `Notizen/Konzept-Stromzweig-2026-11-23.md`)*: drei Strom-Linien ohne Sperre. Kohle und Öl gehen gleichzeitig.
  - **Kohle:** Kohlekraftwerk (W3), Kompaktkohle-Feuerung (W10, braucht Schwefel), Petrolkoks-Feuerung (W20, braucht die Raffinerie).
  - **Öl:** Treibstoffkraftwerk (W15, braucht die Raffinerie), Turbo-Feuerung (W25), Raketen-Feuerung (W35, braucht Mischtechnik).
  - **Raffinerie ohne festes Nebenprodukt** *(0.14-dev, Marius 02.12., `Notizen/Konzept-Livetest-Punkte-2026-12-02.md` Option 1A)*: Für Polymerharz gibt es im Einsatz keinen Abnehmer (Schredder gesperrt), die Raffinerie mit dem Spielrezept Treibstoff lief nach rund 7 min voll und stand. Deshalb zwei FICSIT-Feldrezepte (Raffinerie, 6 s): **Treibstoff** 60 m³ Rohöl → 40 m³ Treibstoff je Minute (wie das Spielrezept, ohne die 30 Harz) mit den Knoten Treibstoffkraftwerk und Flammenwerfer, statt des Spielrezepts `Recipe_LiquidFuel`; **Schwerölrückstand** 30 m³ Rohöl → 40 m³ Schweröl je Minute (wie das Alternativrezept, ohne die 20 Harz) mit dem Knoten Raffinerie. Dazu mit der Raffinerie das Spielrezept **Resttreibstoff** (60 m³ Schweröl → 40 m³ Treibstoff): Der Schweröl-Rest aus Kunststoff und Gummi wird Treibstoff. Alte Spielstände behalten `Recipe_LiquidFuel` und bekommen die neuen Rezepte beim Laden dazu (siehe „Alte Spielstände“). Die MAM-Karte „Herstellung“ nennt Nebenprodukte jetzt mit (z. B. Kompaktkohle beim Raketentreibstoff).
  - **Pipeline-Pumpen** *(0.14-dev, Marius 02.12.)*: Mk1 (20 m Förderhöhe) mit dem Kohlekraftwerk (W3), Mk2 (50 m) mit der Raffinerie (W15). Kostenlos, ohne Kontingent und **ohne Strombedarf**: Im Einsatz und im Endlos setzt der Mod den Leistungsbedarf der Pumpen auf 0 (wie beim Ventil des Spiels), sie brauchen keinen Anschluss und belasten kein Netz. Außerhalb des Einsatzes (Modus Aus, nach „Einsatz beenden“) gilt wieder der Wert des Spiels (4 bzw. 8 MW).
  - **Öl an den Kernplätzen (Marius 23.11. abends, Option D):** Das Öl bleibt, wo das Spiel es hat. Gemessen ist die Luftlinie zum nächsten Rohöl-Vorkommen: Wald 0,8–1,1 km, Felsenwüste 1,2–1,9 km, Dünenwüste 1,3–1,9 km, Grasfelder 2,2–2,4 km (`/td oel`). Beim Einsatzstart meldet der Mod Entfernung und Richtung zum nächsten Vorkommen und zur nächsten Ölquelle, wenn die näher liegt (`UTDKernplatz::OelHinweis`). Keine Ölkanister im Shop, kein Ölknoten am Kern.
  - **Kernkraft:** Kernkraft (W51) und Plutonium-Brennstab (W56). Im Laden gibt es dafür Atomkraftwerk und Teilchenbeschleuniger.
  - **Mod-Regel:** Bessere Brennstoffe geben jedem Kraftwerk mehr MW: Leistung = Grundleistung × `Strom.<Brennstoff>.Faktor` (Werte unter „Zahlen“). Der Brennstoff verbrennt entsprechend schneller (Brenndauer = Energie / Leistung). Je MW bleibt der bessere Brennstoff also sparsamer, und man braucht weniger Kraftwerke. *(0.14-dev, 30.11.)* Die neue Leistung kommt beim Brennstoffwechsel sofort im Netz an; bis dahin zeigte nur das Kraftwerksfenster sie, das Netz erst nach Umstecken der Leitung.
  - Gilt im Einsatz, im Endlos und im Freien Spiel mit Abwehr, nicht im Modus Aus (`TDStrom.cpp`, alle `Strom.Takt` s). Turbotreibstoff, Raketentreibstoff und ionisierter Treibstoff aus dem Flammenwerfer-Zweig geben ihren Strombonus genauso.
  - **Freies Spiel mit Abwehr:** Der Baum Energie ist dort wie Industrie verborgen, der HUB vergibt die Kraftwerke.
- **Alte Spielstände:** Beim Laden bekommt jeder erforschte FicsitTD-Knoten alle Rezepte, die er im heutigen Baum freischaltet (z. B. Schwarzpulver jetzt am Schwefel). Erforschtes bleibt erforscht.
- **Festplatte abgeben** *(0.13, A6 E7)*: Im AWESOME-Shop (Bereich Pionier und Kern) gibt man eine Festplatte gegen 12 Coupons ab (Schlüssel `Einsatz.Laden.Festplatte.Rueckgabe`). Der Shop zeigt 1 Coupon als Preis, der kommt mit zurück. Nur im Einsatz und im Endlos-Modus. Kaufen (ab 40) und Abgeben (12) hintereinander lohnt nie.
- **Doktrin:** Eine Turmlinie wird zur Hauptlinie. Sie bekommt mehr Schaden, billigere Level und Level 5 früher. **Heute** ist sie eine Gabelung mit fünf Seiten und endgültig. **Beschlossen:** wechselbar im Kern-Menü, einmal je Einsatz für 50 Coupons *(geplant, ohne Termin)*.
- **Kern-Forschung (Festung):**
  - Kern-Panzerung: Kern-LP × 1,3.
  - Notreparatur: Nach jeder abgewehrten Welle repariert sich der Kern um 10 % seiner LP.
  - Gabelung Kern-Schild oder Kern-Geschütz. Der Schild fängt in jeder Welle die ersten 2000 Schaden am Kern ab und lädt sich zum Start der nächsten Welle neu. Das Geschütz schießt alle 1,5 s einen Bolzen mit 60 Schaden auf den nächsten Gegner in 30 m.
- **Belohnungen** im MAM zeigen nur echte Freischaltungen. Die Schuss-Rezepte der Türme kommen still mit dem Knoten.
- **Bänder und Lifte** rüsten nach der Forschung Band Mk2/Mk3/Mk4/Mk5 automatisch auf (Mk4 ab W25 mit Schwerindustrie, Mk5 ab W30; Mk6 gibt es nicht, er braucht Ficsit). **Miner Mk2** (ab W25, nach Band Mk4; der Schlüssel `Forschung.MinerMk2.AbWelle` steht seit 0.13 auch auf 25) und **Miner Mk3** (ab W35, mit Mischtechnik) im Industrie-Baum; gekauft wird weiter das Kontingent Miner, das Baumaterial kommt passend zur höchsten Miner-Stufe mit *(17.11., Marius, P10)*.

## 8. Beute

- **Heute:**
  - Festplatten (bis 0.9.8 Kampfdaten), Coupons und Munition mit einer Chance je Gegnerstufe.
  - Energie-Splitter: 2 je Boss, Eliten mit 5 % Chance einen *(ungetestet)*.
- **Beschlossen** *(geplant, ohne Termin)*:
  - Eliten lassen **Energieschnecken** fallen, der Spieler stellt die Splitter selbst her.
  - Phasen-Bosse lassen einen **Somersloop** fallen, für einen Turm mit Doppelschuss.
  - Festplatten als Beute sollen wegfallen (heute noch normal 2 %, Elite 15 %, Boss 100 %, `Loot.Kampfdaten.*`) – noch nicht umgesetzt.

## 9. Kennzahlen

- **Druckquote Q** = effektive Gegner-LP (EHP) / (Abwehrkapazität K × 60 s).
  - EHP ist die Summe der Gegner-LP, geteilt durch die mittlere Schadenswirkung der aufgestellten Türme gegen den jeweiligen Gegner (Resistenzen).
  - K ist die Summe der Nenn-DPS aller Türme.
  - Q = 1 heißt: Die Türme bräuchten bei vollem Feuer 60 s für die ganze Welle.
  - Zielbänder: Normal 0,55–0,75, Boss bis etwa 1,0. Die Bänder werden im Prüfstand neu festgelegt; Methode offen (Fahrplan P12).
- **Weitere Kennzahlen im Log** (`Metriken.csv`, `Wirtschaft.csv`): Kernverlust, knappste Annäherung, Uptime, Overkill, Munitionsmangel mit Ziel, Zeit ohne Strom, EP und FP je Welle.

## 10. Belegung je System

Stand 16.11.2026 (Mod 0.11-dev; Berichte `Testberichte\2026-11-16_*`). Die langen Läufe sind Selbsttests im Prüfstand: Der Plan baut die Türme selbst, Strom und Munition werden gestellt, gebaut wird frei. Sie belegen Kampf und Balance, nicht die Fabrik dahinter. Berichte in `Testberichte\`, Zusammenfassung in `Mods\README.md`.

| System | Stand |
|---|---|
| Handspiel Einsatz (Bolzen, Gewehr) | im Spiel bis Welle 11 bestätigt (Marius) |
| Neues Spiel mit Kernplatz, Speichern, Laden | im Spiel bestätigt; Selbsttest „Neustart“ seit 0.77 |
| Forschung 2.0, Gabelungen, Doktrin, stille Rezepte, Übertakten | Selbsttest bestätigt |
| Turm-Paare Gewehr + Tesla, Gewehr + Flamme, Gewehr + Nobelisk bis Welle 30 | Selbsttest (Release090, 08.11.): alle drei bis W30, Kern-Tiefstand W10–16 38–68 %. Balance084 (11.11., Pläne R7): Gewehr-Tesla, Gewehr-Flamme und Mono-Nobelisk bestehen; Gewehr-Nobelisk fällt in W16, Mono-Bolzen in W22, Mono-Tesla R7 in W15 |
| Mono-Tesla bis Welle 50 (alle fünf Phasen und Bosse) | Selbsttest mehrfach 09.–11.11.: erreicht W50 (einziger Fehler meist die Prüfung „kein Sicherheitsnetz“), Kern am Ende je nach Lauf 30–100 % |
| Kombos | alle sieben im Selbsttest ausgelöst: Blitzableiter, Hitzeriss, Verpuffung (0.84.6), Ölbrand, Engstelle, Sammelpunkt (Pruefung091b), Leiter (LeiterE3, 48-mal) |
| Bauten | Selbsttest: Ölschlick bremst und brennt, Störfeld bremst, Drohnenplatz (2 Drohnen, 30 Einsätze), Sink-Sperre (`Bausperre`). Elektrozaun gebaut, aber 0 Schläge. Tor mit Strom, Radar, Anschlüsse, Himmelsturm-Kanister *(ungetestet)* |
| Englisch | Selbsttest Release090en bis W30; die 0.9.4-Texte im englischen Spiel nicht angesehen |
| Statistik, Pionier, Spielerausrüstung, ADA-Anlässe außer Begrüßung | kein Nachweis gefunden |
| Offen | Stufen außer Normal (Hart und Albtraum 16.11. nur per Simulation eingestellt, im Spiel als „ungetestet“ markiert), 11 von 12 Kernplätzen, Laden mitten in der Welle, Phasenabschluss und Bestwert im Einsatz, Schaden der Flieger am Kern in einem vollen Lauf (Vogelschwarm und Mantas selbst: Selbsttest `Flieger` 30/30 am 25.11., gespawnt, angesagt, vom Himmelsturm abgeschossen) |

---


## Sprache und Entwicklermodus (0.9.0)

- **Sprache:** Alle Spieltexte folgen der Spielsprache: Deutsch bei deutscher Spielsprache, sonst Englisch. C++-Texte stehen zweisprachig am Aufruf (`TDT`/`TDF`, `TDSprache.h`), Asset-Texte ersetzt der Mod beim Laden der Welt über `Scripts/uebersetzung_en.json`. Logs, CSV und Balance-Schlüssel bleiben deutsch. Testschalter: `-TDSprache=en|de`.
- **Entwicklermodus:** Test- und Diagnosebefehle (`/td` außer `ada`, `kern status|weiter`, `baender`; `/welle`, `/mauer`) nur mit `%LOCALAPPDATA%\FactoryGame\Saved\FicsitTD\Entwickler.txt` oder `-TDEntwickler`. Ebenso die reinen Mess-Hooks für die Ruckel-Analyse (Tick-Zeiten von Bewegung, Skelett, Kreatur und jedem Actor-Tick, *ab 0.10.2*): ohne Entwicklermodus nicht angemeldet, das Log meldet „Mess-Hooks (Tick-Zeiten): aus“.
- **Balance-Datei:** Der Mod legt keine `Balance.json` mehr an, damit Updates der Standardwerte beim Spieler ankommen. Vorlage: `Balance-Standard.json`.

## Zahlen

<!-- ZAHLEN-ANFANG -->
*Automatisch erzeugt von `Tests\erzeuge_spielregeln.py` aus `TDBalance.cpp` und `create_research.py`. Nicht von Hand ändern.*

### Schwierigkeitsstufen

| Wert | Erkundung | Normal | Hart | Albtraum |
|---|---|---|---|---|
| Gegnerbudget × | 0,6 | 1 | 1,1 | 1,1 |
| Gegner-LP × | 0,7 | 1,25 | 1,4 | 1,5 |
| Kern-LP | 30000 | 20000 | 20000 | 20000 |
| Aufbau bis Welle 1 (s, nur Kern-Verteidigung; Einsatz ohne Uhr) | 1800 | 1200 | 900 | 600 |
| Aufbau zwischen Wellen (s, nur Kern-Verteidigung) | 900 | 600 | 480 | 360 |
| Fronten zu Beginn | 1 | 1 | 1 | 1 |
| neue Front ab Welle | 16 | 11 | 8 | 6 |
| Elite ab Welle | 18 | 16 | 7 | 5 |

### Wellen

- Budget = Stufe × (12 + 5 × N + 0,15 × N²)
- Gegner-LP × (1 + 0,28 × (N − 1)) bis Welle 31, danach + 1 je weitere Welle; Elite-LP × 2,5
- Endlos-Wellen: Zuwachs 0,25 statt 0,28 je Welle, Gegner-LP zusätzlich × Erkundung 1 / Normal 0,8 / Hart 0,7143 / Albtraum 0,7333
- Nur im Einsatz: Gegner-LP zusätzlich × Erkundung 1 / Normal 1,2 / Hart 1,0714 / Albtraum 1,0667 (Endlos, Bohrung und Karten ohne diesen Faktor)
- Nur auf Karten: Gegner-LP zusätzlich × Serpentine 2,5 / Gabelung 1,15 / Spirale 2,25
- Bosswellen: Gegnerbudget × 0,6 plus Boss
- höchstens 60 gleichzeitig, 120 je Welle (Nachschub alle 0,25 s je 5)
- Erste Welle einer neuen Front: von dort kommt nur der Anteil 0,5 ihrer Gegner, der Rest entfällt (die Ansage nennt es)
- Standardlänge eines Einsatzes: 50 Wellen

| Gegnerart | ab Welle |
|---|---|
| Hog | 0 |
| AlphaHog | 5 |
| KlippenHog | 7 |
| StingerKlein | 13 |
| Stinger | 15 |
| Spucker | 21 |
| RoterSpucker | 25 |
| AlphaSpucker | 28 |
| WuestenSpucker | 33 |
| RoterAlphaSpucker | 34 |
| WuestenAlpha | 35 |
| WasserSpucker | 36 |
| WasserAlpha | 37 |
| EliteStinger | 38 |
| NuklearHog | 41 |
| Johnny | 46 |

| Phase | Bosse | Boss-LP × |
|---|---|---|
| 1 | 1 | 8 |
| 2 | 1 | 25 |
| 3 | 1 | 15 |
| 4 | 1 | 15 |
| 5 | 2 | 2 |

### Strom je Brennstoff

| Kraftwerk | Brennstoff | Faktor | MW |
|---|---|---|---|
| Kohlekraftwerk | Kohle | 1 | 75 |
| Kohlekraftwerk | Kompaktkohle | 1,3333 | 100 |
| Kohlekraftwerk | Petrolkoks | 1,6667 | 125 |
| Treibstoffkraftwerk | Treibstoff | 1 | 250 |
| Treibstoffkraftwerk | Biotreibstoff | 1 | 250 |
| Treibstoffkraftwerk | Turbotreibstoff | 1,3 | 325 |
| Treibstoffkraftwerk | Raketentreibstoff | 1,6 | 400 |
| Treibstoffkraftwerk | Ionisiert | 2 | 500 |
| Atomkraftwerk | Uran | 1 | 2500 |
| Atomkraftwerk | Plutonium | 1,3 | 3250 |
| Atomkraftwerk | Ficsonium | 1 | 2500 |

### Belohnung je Welle

- **Coupons** = 8 + 2 × N, +5 bei vollem Kern bzw. +2 ab 75 %; Bosswelle × 2 + 20
- **Festplatten** (Forschung, seit 0.10.0 die Festplatte des Spiels) = 2, +1 bei Kern ab 75 %, +3 im Boss
- Biomasse 100; Kern-Grundreparatur 5 % je Welle

| Beute | Normal | Elite | Boss |
|---|---|---|---|
| Festplatten (Chance) | 0,02 | 0,15 | 1 |
| Coupons (Chance) | 0,03 | 0,5 | 1 |
| Munition (Chance) | 0,08 | 0,4 | 0 |
| Splitter (Chance) | 0 | 0,05 | 1 |

### Laden (Kontingente)

Preis = Grundpreis × (1 + Aufschlag × bisher gekauft); Paket = Gebäude je Kauf.

| Eintrag | Grundpreis | Aufschlag | Paket | Start |
|---|---|---|---|---|
| Abfueller | 8 | 0,4 | 1 | 0 |
| Akku | 10 | 0,4 | 1 | 0 |
| Armierpistole | 6 | 0 | 1 | 0 |
| Assembler | 8 | 0,4 | 1 | 0 |
| Atomkraftwerk | 40 | 0,6 | 1 | 0 |
| Biomassegenerator | 6 | 0,4 | 1 | 1 |
| Bolzenturm | 4 | 0,3 | 1 | 1 |
| Drohnenplatz | 14 | 0,5 | 1 | 0 |
| Elektrozaun | 5 | 0,3 | 1 | 0 |
| Fertiger | 14 | 0,5 | 1 | 0 |
| Festplatte | 40 | 0,25 | 1 | 0 |
| Festplattenabgabe | 0 | 0 | 1 | 0 |
| Flammenturm | 8 | 0,3 | 1 | 0 |
| Fluessigkeitspuffer | 3 | 0,3 | 1 | 0 |
| Foerderanlage | 6 | 0,4 | 3 | 0 |
| Funkmast | 8 | 0,5 | 1 | 0 |
| Gewehr | 10 | 0 | 1 | 0 |
| Gewehrturm | 6 | 0,3 | 1 | 0 |
| Giesserei | 8 | 0,4 | 1 | 0 |
| Handplatz | 8 | 0,5 | 1 | 0 |
| Himmelsturm | 10 | 0,4 | 1 | 0 |
| Hover-Pack | 24 | 0 | 1 | 0 |
| Jetpack | 16 | 0 | 1 | 0 |
| Kernreparatur | 15 | 0,5 | 25 | 0 |
| Klingenläufer | 8 | 0 | 1 | 0 |
| Kohlekraftwerk | 14 | 0,6 | 1 | 0 |
| Konstruktor | 4 | 0,3 | 1 | 1 |
| Lager | 4 | 0,5 | 1 | 0 |
| Lockfeuer | 4 | 0,4 | 1 | 0 |
| Mauer | 3 | 0,2 | 5 | 5 |
| Miner | 6 | 0,5 | 1 | 1 |
| Mischer | 10 | 0,5 | 1 | 0 |
| Nobelisk-Werfer | 10 | 0,3 | 1 | 0 |
| Nobelisken | 5 | 0,2 | 5 | 0 |
| Nobelisken-Zünder | 12 | 0 | 1 | 0 |
| Oelpumpe | 6 | 0,4 | 1 | 0 |
| Oelschlick | 4 | 0,3 | 1 | 0 |
| Raffinerie | 8 | 0,4 | 1 | 0 |
| Schildgenerator | 12 | 0,5 | 1 | 0 |
| Schmelzofen | 4 | 0,3 | 1 | 1 |
| Singularitaet | 20 | 0,6 | 1 | 0 |
| Splitter | 2 | 0,2 | 2 | 0 |
| Stoerfeld | 14 | 0,5 | 1 | 0 |
| Teilchenbeschleuniger | 40 | 0,6 | 1 | 0 |
| Teslaspule | 10 | 0,4 | 1 | 0 |
| Tor | 4 | 0,3 | 1 | 0 |
| Treibstoffkraftwerk | 8 | 0,4 | 1 | 0 |
| Verbinder | 2 | 0,2 | 2 | 0 |
| Wasserpumpe | 4 | 0,3 | 1 | 0 |

### Türme

| Turm | Reichweite (m) | LP |
|---|---|---|
| Bolzenturm | 45 | 3000 |
| Gewehrturm | 42 | 3000 |
| Teslaspule | 30 | 3000 |
| Flammenwerfer | 20 | 3000 |
| Nobelisk-Werfer | 60 | 3000 |

Turmlevel kosten 8 / 15 / 25 / 40 Coupons (Level 2–5). Doktrin: Schaden +25 %, Level −25 %.

| Level-Wirkung | Wert |
|---|---|
| Bolzenturm.L2.Schaden | 0,2 |
| Bolzenturm.L3.Takt | 0,25 |
| Bolzenturm.L4.Durchschlag | 1 |
| Bolzenturm.L4.Reichweite | 0,15 |
| Flammenwerfer.L2.Schaden | 0,2 |
| Flammenwerfer.L3.Kegel | 0,5 |
| Flammenwerfer.L4.Nachbrennen | 0,5 |
| Flammenwerfer.L4.Reichweite | 0,15 |
| Gewehrturm.L2.Schaden | 0,2 |
| Gewehrturm.L3.Takt | 0,3 |
| Gewehrturm.L4.Magazin | 1 |
| Gewehrturm.L4.Reichweite | 0,15 |
| Gewehrturm.L5.Takt | 0,25 |
| Himmelsturm.L2.Schaden | 0,2 |
| Himmelsturm.L3.Takt | 0,25 |
| Himmelsturm.L4.Reichweite | 0,15 |
| Nobelisk-Werfer.L2.Schaden | 0,2 |
| Nobelisk-Werfer.L3.Takt | 0,25 |
| Nobelisk-Werfer.L4.Radius | 0,2 |
| Nobelisk-Werfer.L4.Reichweite | 0,15 |
| Preis2 | 8 |
| Preis3 | 15 |
| Preis4 | 25 |
| Preis5 | 40 |
| Singularitaet.L2.Schaden | 0,2 |
| Singularitaet.L3.Takt | 0,2 |
| Singularitaet.L4.Reichweite | 0,15 |
| Teslaspule.L2.Reichweite | 0,1 |
| Teslaspule.L3.Schaden | 0,2 |
| Teslaspule.L3.Spruenge | 1 |
| Teslaspule.L4.Takt | 0,3 |

### Munition

| Schlüssel | Wert |
|---|---|
| Bolzen.Armierungsbolzen.Schaden | 40 |
| Bolzen.Betaeubungsbolzen.Betaeubung | 3 |
| Bolzen.Betaeubungsbolzen.Schaden | 59 |
| Bolzen.Durchschlagbolzen.Folgeschaden | 0,5 |
| Bolzen.Durchschlagbolzen.Schaden | 32 |
| Bolzen.Durchschlagbolzen.WeitereZiele | 2 |
| Bolzen.Explosivbolzen.Flaechenschaden | 87 |
| Bolzen.Explosivbolzen.Radius | 4,5 |
| Bolzen.Explosivbolzen.Schaden | 30 |
| Bolzen.Streubolzen.Schaden | 43 |
| Bolzen.Streubolzen.Splitter | 3 |
| Bolzen.Streubolzen.Splitterradius | 6 |
| Bolzen.Streubolzen.Splitterschaden | 43 |
| Nobelisk.Gas.GasDauer | 10 |
| Nobelisk.Gas.GasSchaden | 20 |
| Nobelisk.Gas.Radius | 6 |
| Nobelisk.Gas.Schaden | 20 |
| Nobelisk.Nobelisk.Radius | 6 |
| Nobelisk.Nobelisk.Schaden | 150 |
| Nobelisk.Nuke.Radius | 25 |
| Nobelisk.Nuke.Schaden | 2000 |
| Nobelisk.Puls.Betaeubung | 2 |
| Nobelisk.Puls.Radius | 8 |
| Nobelisk.Puls.Schaden | 90 |
| Nobelisk.Streu.Radius | 4 |
| Nobelisk.Streu.Schaden | 225 |
| Nobelisk.Streu.Streu | 5 |
| Patronen.Brand.BrandSchaden | 9 |
| Patronen.Brand.Magazin | 15 |
| Patronen.Brand.Schaden | 10 |
| Patronen.Brand.SchussProSekunde | 6 |
| Patronen.Panzerbrechend.Magazin | 15 |
| Patronen.Panzerbrechend.Schaden | 13 |
| Patronen.Panzerbrechend.SchussProSekunde | 6 |
| Patronen.Standard.Magazin | 15 |
| Patronen.Standard.Schaden | 12 |
| Patronen.Standard.SchussProSekunde | 6 |
| Patronen.Turbo.Magazin | 75 |
| Patronen.Turbo.Schaden | 15 |
| Patronen.Turbo.SchussProSekunde | 12 |
| Patronen.Zielsuch.Magazin | 20 |
| Patronen.Zielsuch.Schaden | 20 |
| Patronen.Zielsuch.SchussProSekunde | 5 |
| Reparatur.Eisenplatte | 800 |
| Reparatur.Stahltraeger | 2000 |
| Reparatur.VerstaerktePlatte | 3000 |
| SchussJeItem.Drohne_Kampf | 4 |
| SchussJeItem.Drohne_Reparatur | 1 |
| SchussJeItem.Drohne_ReparaturVerstaerkt | 1 |
| SchussJeItem.Feld_SAM | 1 |
| SchussJeItem.Flak_Shoot | 2 |
| SchussJeItem.Flame_Biofuel | 1 |
| SchussJeItem.Flame_Fuel | 1 |
| SchussJeItem.Flame_Ionized | 1 |
| SchussJeItem.Flame_Rocket | 1 |
| SchussJeItem.Flame_Turbo | 1 |
| SchussJeItem.Funk_Strom | 1 |
| SchussJeItem.Gun_Brand | 2 |
| SchussJeItem.Gun_Homing | 2 |
| SchussJeItem.Gun_Panzer | 2 |
| SchussJeItem.Gun_Standard | 3 |
| SchussJeItem.Gun_Turbo | 1 |
| SchussJeItem.Lure_Coal | 1 |
| SchussJeItem.Lure_CompactedCoal | 1 |
| SchussJeItem.Nobelisk_Cluster | 3 |
| SchussJeItem.Nobelisk_Explosive | 4 |
| SchussJeItem.Nobelisk_Gas | 3 |
| SchussJeItem.Nobelisk_Nuke | 1 |
| SchussJeItem.Nobelisk_Pulse | 3 |
| SchussJeItem.Repair_IronPlate | 1 |
| SchussJeItem.Repair_Reinforced | 1 |
| SchussJeItem.Repair_SteelBeam | 1 |
| SchussJeItem.Schild_Strom | 1 |
| SchussJeItem.Shoot_Durchschlag | 3 |
| SchussJeItem.Shoot_Explosive | 2 |
| SchussJeItem.Shoot_SpikedRebar | 4 |
| SchussJeItem.Shoot_Spreadshot | 3 |
| SchussJeItem.Shoot_Stunshot | 3 |
| SchussJeItem.Singularitaet_Ficsonium | 2 |
| SchussJeItem.Slick_HeavyOil | 1 |
| SchussJeItem.Tesla_Discharge | 1 |
| SchussJeItem.Zaun_Strom | 1 |
| Tesla.Schaden | 300 |
| Tesla.Spruenge | 3 |
| Tesla.SprungFaktor | 0,35 |
| Tesla.Sprungweite | 8 |
| Treibstoff.Biotreibstoff.Betaeubung | 0 |
| Treibstoff.Biotreibstoff.Kegel | 1,4 |
| Treibstoff.Biotreibstoff.NachbrennDauer | 2 |
| Treibstoff.Biotreibstoff.Nachbrennen | 8 |
| Treibstoff.Biotreibstoff.SchadenProSekunde | 35 |
| Treibstoff.Ionisiert.AlsStrom | 1 |
| Treibstoff.Ionisiert.Betaeubung | 0,3 |
| Treibstoff.Ionisiert.Kegel | 1 |
| Treibstoff.Ionisiert.NachbrennDauer | 5 |
| Treibstoff.Ionisiert.Nachbrennen | 25 |
| Treibstoff.Ionisiert.SchadenProSekunde | 160 |
| Treibstoff.Raketentreibstoff.Betaeubung | 0 |
| Treibstoff.Raketentreibstoff.Kegel | 0,75 |
| Treibstoff.Raketentreibstoff.NachbrennDauer | 3 |
| Treibstoff.Raketentreibstoff.Nachbrennen | 20 |
| Treibstoff.Raketentreibstoff.SchadenProSekunde | 140 |
| Treibstoff.Treibstoff.Betaeubung | 0 |
| Treibstoff.Treibstoff.Kegel | 1 |
| Treibstoff.Treibstoff.NachbrennDauer | 3 |
| Treibstoff.Treibstoff.Nachbrennen | 10 |
| Treibstoff.Treibstoff.SchadenProSekunde | 80 |
| Treibstoff.Turbotreibstoff.Betaeubung | 0 |
| Treibstoff.Turbotreibstoff.Kegel | 0,9 |
| Treibstoff.Turbotreibstoff.NachbrennDauer | 4 |
| Treibstoff.Turbotreibstoff.Nachbrennen | 15 |
| Treibstoff.Turbotreibstoff.SchadenProSekunde | 120 |

### Resistenzen (Schadensfaktor)

| Familie | Durchschlag | Kugel | Feuer | Strom | Explosion | Gift |
|---|---|---|---|---|---|---|
| Hog | 1 | 0,75 | 1 | 1 | 1,25 | 1 |
| Krabbe | 0,8 | 1,3 | 1 | 1,3 | 1 | 1 |
| Spitter | 1 | 1 | 1,3 | 0,85 | 1 | 1 |
| Stinger | 0,8 | 1,25 | 1,2 | 1,2 | 0,85 | 1 |
| WasserSpitter | 1 | 1 | 0,8 | 1,3 | 1 | 1 |
| WuestenSpitter | 1 | 1,2 | 0,75 | 1 | 1 | 1 |

### Forschung (MAM)

Preis aus der Phase der effektiven Freigabe-Welle (Eltern und Voraussetzungen eingerechnet).

| Baum | Knoten | Name | ab Welle | Festplatten | Gabelung mit |
|---|---|---|---|---|---|
| Industrie | Assembler | Assembler und Eisenteile | 0 | 3 |  |
| Industrie | Kupfer | Kupferverarbeitung | 0 | 3 |  |
| Industrie | BandMk2 | Förderband Mk2 | 0 | 3 |  |
| Industrie | Munitionspuffer | Munitionspuffer | 0 | 3 |  |
| Industrie | Giesserei | Gießerei und Stahl | 0 | 3 |  |
| Industrie | BandMk3 | Förderband Mk3 | 10 | 4 |  |
| Industrie | Raffinerie | Raffinerie und Öl | 15 | 6 |  |
| Industrie | Schwefel | Schwefel | 5 | 4 |  |
| Industrie | Quarz | Quarzverarbeitung | 10 | 4 |  |
| Industrie | Caterium | Caterium | 10 | 4 |  |
| Industrie | Bauxit | Bauxit und Aluminium | 25 | 8 |  |
| Industrie | Schwerindustrie | Schwerindustrie | 25 | 8 |  |
| Industrie | Mischtechnik | Mischtechnik | 35 | 10 |  |
| Industrie | BandMk4 | Förderband Mk4 | 25 | 8 |  |
| Industrie | BandMk5 | Förderband Mk5 | 30 | 8 |  |
| Industrie | MinerMk2 | Miner Mk2 | 25 | 8 |  |
| Industrie | MinerMk3 | Miner Mk3 | 35 | 10 |  |
| Energie | Kohlekraft | Kohlekraftwerk | 3 | 3 |  |
| Energie | Kompaktkohle | Kompaktkohle-Feuerung | 10 | 4 |  |
| Energie | Petrolkoks | Petrolkoks-Feuerung | 20 | 6 |  |
| Energie | Treibstoffkraft | Treibstoffkraftwerk | 15 | 6 |  |
| Energie | TurboFeuerung | Turbo-Feuerung | 25 | 8 |  |
| Energie | RaketenFeuerung | Raketen-Feuerung | 35 | 10 |  |
| Energie | Kernkraft | Kernkraft | 51 | 10 |  |
| Energie | Plutonium | Plutonium-Brennstab | 56 | 10 |  |
| Ballistik | Durchschlagbolzen | Durchschlagbolzen | 3 | 3 |  |
| Ballistik | Gewehrturm | Gewehrturm | 5 | 4 |  |
| Ballistik | Explosivbolzen | Explosivbolzen | 25 | 8 |  |
| Ballistik | Streubolzen | Streubolzen | 10 | 4 | Schockbolzen |
| Ballistik | Zielsuchmunition | Zielsuchmunition | 10 | 4 | Panzerbrechend |
| Ballistik | Panzerbrechend | Panzerbrechende Munition | 10 | 4 | Zielsuchmunition |
| Ballistik | NobeliskWerfer | Nobelisk-Werfer | 10 | 4 |  |
| Ballistik | Schockbolzen | Schockbolzen | 10 | 4 | Streubolzen |
| Ballistik | Brandmunition | Brandmunition | 15 | 6 |  |
| Ballistik | GasNobelisk | Gas-Nobelisk | 15 | 6 | PulsNobelisk |
| Ballistik | PulsNobelisk | Puls-Nobelisk | 15 | 6 | GasNobelisk |
| Ballistik | Turbomunition | Turbomunition | 25 | 8 |  |
| Ballistik | StreuNobelisk | Streu-Nobelisk | 25 | 8 |  |
| Ballistik | Himmelsturm | Himmelsturm | 35 | 10 |  |
| Ballistik | Singularitaet | Singularitätswerfer | 51 | 10 |  |
| Elementar | Teslaspule | Teslaspule | 3 | 3 |  |
| Elementar | Kettenblitz | Kettenblitz | 6 | 4 | Ueberlast |
| Elementar | Ueberlast | Überlast | 6 | 4 | Kettenblitz |
| Elementar | Akkubank | Akkubank | 15 | 6 |  |
| Elementar | Hochspannung | Hochspannung | 25 | 8 |  |
| Elementar | Flammenwerfer | Flammenwerfer | 15 | 6 |  |
| Elementar | Turbotreibstoff | Turbotreibstoff | 25 | 8 |  |
| Elementar | Raketentreibstoff | Raketentreibstoff | 35 | 10 |  |
| Elementar | Plasmaflamme | Plasmaflamme | 38 | 10 |  |
| Elementar | Oelschlick | Ölschlick-Feld | 15 | 6 |  |
| Elementar | Elektrozaun | Elektrozaun | 12 | 4 |  |
| Festung | KernPanzer | Kern-Panzerung | 0 | 3 |  |
| Festung | KernNotrep | Notreparatur | 0 | 3 |  |
| Festung | MauerMk2 | Verstärkte Mauern | 6 | 4 |  |
| Festung | Reparaturdrohnen | Reparaturdrohnen | 40 | 10 | Kampfdrohnen |
| Festung | Kampfdrohnen | Kampfdrohnen | 40 | 10 | Reparaturdrohnen |
| Festung | KernSchild | Kern-Schild | 8 | 4 | KernGeschuetz |
| Festung | KernGeschuetz | Kern-Geschütz | 10 | 4 | KernSchild |
| Festung | Turmfertigung2 | Turmfertigung II | 10 | 4 |  |
| Festung | Stachelmauer | Stachelmauern | 12 | 4 |  |
| Festung | Turmfertigung3 | Turmfertigung III | 20 | 6 |  |
| Festung | DoktrinBolzen | Doktrin: Bolzenturm | 15 | 6 | DoktrinGewehr, DoktrinNobelisk, DoktrinTesla, DoktrinFlamme |
| Festung | DoktrinGewehr | Doktrin: Gewehrturm | 15 | 6 | DoktrinBolzen, DoktrinNobelisk, DoktrinTesla, DoktrinFlamme |
| Festung | DoktrinNobelisk | Doktrin: Nobelisk-Werfer | 15 | 6 | DoktrinBolzen, DoktrinGewehr, DoktrinTesla, DoktrinFlamme |
| Festung | DoktrinTesla | Doktrin: Teslaspule | 15 | 6 | DoktrinBolzen, DoktrinGewehr, DoktrinNobelisk, DoktrinFlamme |
| Festung | DoktrinFlamme | Doktrin: Flammenwerfer | 15 | 6 | DoktrinBolzen, DoktrinGewehr, DoktrinNobelisk, DoktrinTesla |
| Festung | Turmfertigung4 | Turmfertigung IV: Meisterstufe | 30 | 8 |  |
| Festung | Tor | Tor | 6 | 4 |  |
| Festung | Lockfeuer | Lockfeuer | 8 | 4 |  |
| Festung | Funkmast | Funkmast | 12 | 4 |  |
| Festung | Schildgenerator | Schildgenerator | 25 | 8 |  |
| Festung | Stoerfeld | Störfeld-Projektor | 35 | 10 |  |
| Festung | Leitsender | Leitsender | 12 | 4 |  |
| Festung | Turmtakt1 | Turmtakt I | 15 | 6 |  |
| Festung | Turmtakt2 | Turmtakt II | 30 | 8 |  |
| Festung | Serienfertigung | Serienfertigung | 10 | 4 |  |

Alle Knoten zusammen: 454 FP.

<!-- ZAHLEN-ENDE -->
