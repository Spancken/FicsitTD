---
titel: Spielmodus 4 „Karten“ – Start, Bau am festen Ort, Kartengebiet, Laden
typ: neu
modi: karten
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Karte-Start-Serpentine, Karte-Start-Gabelung, Karte-Start-Spirale, Karte-Laden
experiment:
---

**Was:** Fahrplan 0.15, Schritt K5. Der Spielmodus 4 „Karten“ (`FicsitTD.ModusInt` = 4) ist spielbar bis zum Start des Einsatzes:

- **Startfenster:** fünfte Modus-Karte „Karten“. Darunter stehen die Kartenwahl (Serpentine, Gabelung, Spirale; nur Karten mit festem Ort und `nurEntwickler: false`) und die Stufe. „Nach Startort“ heißt hier „Nach Karte“ und nimmt den Vorschlag der Karte, höchstens die höchste freie Stufe. Das Menü „Neues Spiel“ kennt den Wert 4 mit eigenem Hilfetext.
- **Stufen-Sperre:** Karten haben eine eigene Sperre im Profil (Modus „Karten“): Hart wird frei nach einem Sieg auf Normal auf irgendeiner Karte, Albtraum nach einem Sieg auf Hart. Profilschlüssel `Karten|Karte:<Id>|<Stufe>|<Spieler>`. Medaillen und Laufbahn folgen in K9.
- **Bau:** Nach der Landung fliegt der Spieler zur Karte, wartet `Karte.BauWarte` (8 s) auf das Gelände, dann baut der Probenbauer die Karte am festen Ort (`ort` der Kartendaten) und setzt den Spieler in die Mitte des Werkhofs. Bewuchs wird auf der Karte samt `Karte.BewuchsRand` (60 m) entfernt.
- **Netz:** Der Einsatz startet erst, wenn das Netz einen vollen Weg vom ersten Eingang zum Kern trägt (gleiche Messung wie die Probe, höchstens `Karte.NetzWarteMax`). Auf einer Karte frischt der Kern das Netz im Takt `Kernplatz.NetzAuffrischTakt` auf wie auf dem Kernplatz.
- **Fronten:** Die Karteneingänge sind die Fronten, in der Reihenfolge der Daten. Aktiv ist ein Eingang ab seiner Welle (`abWelle`, Gabelung N ab Welle 11).
- **Kartengebiet statt Ring:** Auf einer Karte gibt es keinen Ring „instabiler Boden“ und keine Ringlampen. Fabrikgebäude sind im Kartengebiet samt `Karte.GebietRand` (4 m) gesperrt (Grund „Kartengebiet“ im Hologramm, neuer Disqualifier `UTDCDKartengebiet`), außerhalb überall erlaubt, also auch im Werkhof. Türme, Mauern und Logistik sind nicht betroffen. Fundamente im Kartengebiet lassen sich nicht abreißen.
- **Texte:** Starthilfe und Aufgaben (HUB, AWESOME-Shop, MAM) nennen auf einer Karte den Bauort „neben der Karte“ statt „mindestens 60 m vom Kern“. Die ADA-Ansage zum Ring kommt auf Karten nicht. Die gesprochene ADA-Begrüßung beim Einsatzstart entfällt auf Karten ebenfalls (Marius 05.12.: „Bis K11 weglassen“), weil die Aufnahme den Satz zum Bohrbeben und 60 m ohne Fabrik enthält; eine eigene Karten-Begrüßung kommt mit den Karten-Ansagen in K11. Im Log steht dann „ADA-Begruessung: auf Karten ausgelassen“.
- **Spielstand:** Der Kern speichert Karte, Version, Ursprung, Unterkante, Weg- und Blockoberkante. Nach dem Laden baut der Mod nichts neu: Der Kern setzt die Null-Bereiche aus diesen Feldern neu (Spawn-Aktoren werden nicht gespeichert) und misst das Netz erneut. Passt die Version nicht mehr zu den Daten, steht das im Log, umgebaut wird nicht.
- **Befehle:** `/td startfenster waehle <modus 0-4> <stufe 0-4> [karte]`, `/td modus` zeigt „Karten“ und lässt ein Karten-Spiel nicht auf Einsatz oder Abwehr kippen. Selbsttest: `"NeuesSpiel": {"Modus": 4, "Karte": "<Id>"}`.
- Die drei Karten sind jetzt `nurEntwickler: false`, die Probe bleibt Entwicklerkarte.

**Fabrikregel (Marius 05.12.: „A behalten“):** Das Konzept sagte „Fabrik nur im Werkhof“. Entschieden ist „Fabrik nicht im Kartengebiet“: Außerhalb der Karte darf überall gebaut werden, der Werkhof ist Empfehlung, keine Grenze. Grund: Die Ortsuche bewertet auch Knoten bis 250 m um die Karte, die sonst nicht nutzbar wären.

**Warum:** Konzept-Karten-Modus, Fahrplan-0.15 K5 (Marius 05.12.: „Ja, K5 starten“, Fabrikregel „A behalten“).

**Tests:** Paket `Karten-Modus`:
- `Karte-Start-<Karte>` je Karte: neues Spiel im Modus 4, Karte gebaut (Fundamente, Plätze, ein Kern, keine Taschen), Netz bereit vor dem Einsatz, Fronten = Eingänge, kein Ring, Wege voll und im Korridor. Dazu die Fabrikregel (im Fahrplan als `Karte-Fabrik` geplant, hier mitgeprüft, um Spielstarts zu sparen): Konstruktor auf der Karte rot mit `TDCDKartengebiet`, in der Werkhof-Mitte ohne TD-Grund, Bolzenturm auf der Karte ohne Kartengebiet-Sperre. Foto von oben.
- `Karte-Laden`: Serpentine bauen, speichern, laden; keine neue Karte, Null-Bereiche wiederhergestellt, Netz wieder bereit, Sperre gilt weiter.

**Ergebnis 05.12.:**
- `Karten-Modus` 4/4 grün (Bericht `2026-12-05_1315_Karten-Modus.md`).
- `ReleaseEn` 15/15 grün.
- `Release` 44/45: `Labyrinth` rot, weil ein Hog an einem FICSMAS-Geschenk hing. Das passierte im Einsatz, nicht auf einer Karte, und hat nichts mit dieser Änderung zu tun.

**Offen:**
- Eigene ADA-Begrüßung für Karten: K11 (bis dahin keine Begrüßung auf Karten).
- Der Fabrik-Prüfstand (`TDFabrik::BaueLinie`) stellt Maschinen ab Ring + 7 m um den Kern und kennt keinen Werkhof. Auf einer Karte gehört er in den Werkhof (K8, Balance).
- Wellen auf der Karte (Spawn am Eingang, Flieger entlang des Wegs, Budget) sind K7/K8.
- Turmplätze als einzige Bauorte für Türme sind K6.

**Changelog EN:** New game mode “Maps” (in development): pick a map and difficulty in the start window; the map is built at its fixed site, enemies come from its entrances, factory buildings go next to the map, not on it.

**Changelog DE:** Neuer Spielmodus „Karten“ (in Arbeit): Karte und Stufe im Startfenster wählen; die Karte entsteht an ihrem festen Ort, die Gegner kommen aus ihren Eingängen, Fabrikgebäude stehen neben der Karte, nicht darauf.
