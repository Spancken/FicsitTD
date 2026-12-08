---
titel: Karten – Wertung, Medaillen, Laufbahn, Dienstakte und Stufen-Sperre
typ: neu
modi: karten
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Karte-Wertung, Karte-Stufensperre, Laufbahn, Abschluss, Dienstakte
experiment:
---

**Was:** Fahrplan 0.15, Schritt K9 (Ziel Z9). Ein Lauf auf einer Karte (Spielmodus 4) wird wie ein Einsatz gewertet, aber getrennt:

- **Profil:** Schlüssel `Karten|Karte:<Id>|<Stufe>|<Spieler>`, Wertung Welle × 1000 plus Kern-Rest bei Sieg, wie im Einsatz. Ein Kartenlauf schaltet keine Einsatz-Stufe frei und umgekehrt.
- **Kartenherausforderung** (Marius 08.12.: „Höchstens N Plätze“): Jede Karte hat in ihren Daten eine Herausforderung `maxPlaetze` mit einer Zahl N (`Karten/<Name>.json`, Feld `herausforderung` mit `art` und `wert`, geprüft von `erzeuge_karten.py --pruefen`). Erfüllt ist sie mit einem **Sieg**, bei dem zu keinem Wellenbeginn mehr als N Turmplätze gleichzeitig belegt waren. Gemessen wird zu jedem Wellenbeginn (`TDKartenPlaetze::Zaehle`, in der Welle wird nicht gebaut), der Höchststand steht am Kern (`mKartePlaetzeMax`, im Spielstand). Läufe aus einem Spielstand vor K9 haben keinen Messwert (−1) und zählen nie für die Herausforderung. Im Profil zählt der Eintrag die erfüllten Läufe (`Herausforderung`).
- **Medaillen auf Karten:** drei statt sechs: SIEG, KERN 90 % (Sieg mit Kern über 90 %), HERAUSFORDERUNG (mit Tooltip der Bedingung). Wellen-Medaillen gibt es auf Karten nicht.
- **Abschlussfenster:** Titel „SIEG – Karte gehalten“, Zeile „Karte“ statt Kernplatz, „erster Bestwert auf dieser Karte“, das Medaillenfeld der Karte, eine Zeile HERAUSFORDERUNG mit Bedingung, gemessenem Höchststand und „GESCHAFFT“ bzw. „(zählt nur mit Sieg)“; eine neu freie Stufe heißt „Stufe X ist jetzt auf Karten frei“. Neue Medaillen nennt es wie bisher.
- **Laufbahn:** zwei Stufenreihen EINSATZ und KARTEN mit je eigener Sperre und Hinweis; ein Abschnitt „Karten – <Spieler>“ mit Raster Karte × Stufe für alle Startkarten (auch leer), je Feld Medaillen, höchste Welle, Kern und Läufe.
- **Dienstakte** (Marius 08.12.: „Drei neue Einträge“): neue Gruppe „Karten“ mit **Karte gehalten** (erster Kartensieg, 3 Punkte), **Kartograf** (Sieg auf jeder Startkarte, 3 Punkte; geprüft gegen das eigene Profil jedes Rechners wie „Alle Biome“) und **Sparsam gebaut** (Kartenherausforderung erfüllt, 2 Punkte). Ein Kartensieg zählt nicht für die Sieg-Einträge des Einsatzes (Einsatz gewonnen, Hart, Albtraum, Vielfalt, Biome); die Welleneinträge (Erste Abwehr, Erster Boss, Meisterschaft je Turmlinie, Boss ohne Kernschaden) zählen auch auf Karten.
- **Stufen-Sperre Karten** (seit K5 im Code, jetzt sichtbar und belegt): Hart nach einem Kartensieg auf Normal, Albtraum nach einem Kartensieg auf Hart, auf irgendeiner Karte. Der Notausgang „Alle Stufen frei“ gilt für beide Sperren.
- **Koop:** Die Herausforderung rechnet jeder Rechner aus denselben Kartendaten und dem Höchststand aus der Lauf-Ende-Meldung des Servers (`Multi_LaufEnde` mit `PlaetzeMax`).

**Warum:** Fahrplan 0.15 K9, Entscheidungen Marius 08.12. (Auswahldialog: Kartenherausforderung „Höchstens N Plätze“, Dienstakte „Drei neue Einträge“). Ohne Wertung hatten Karten keinen Grund, eine Karte wieder zu spielen; die Herausforderung belohnt Spezialisierung statt Vollbau (Turmlinien-Ziel).

**Tests:**
- `Karte-Wertung` (neu, 72 Schritte): leere Laufbahn, Bestwert und Medaillen je Fall (3/1/0/0), vier Abschlussfenster mit Fotos (Sieg mit Herausforderung, Sieg ohne, Niederlage, alter Lauf ohne Messwert), Dienstakte-Prüfung für 12/13 Plätze, Niederlage und −1, kein Einsatz-Eintrag aus einem Kartenlauf, Kartograf erst nach dem dritten Kartensieg, gefüllte Laufbahn mit Knöpfen im Bild, keine Warnungen.
- `Karte-Stufensperre` (neu, 32 Schritte): Einsatzsiege schalten Karten nicht frei, Kartenniederlage nichts, Kartensieg Normal → Hart nur auf Karten, Hart → Albtraum, Laufbahn-Log, Notausgang für beide.
- Regression im Paket `Karten-Wertung`: `Laufbahn`, `Abschluss`, `Dienstakte`.

**Ergebnis 08.12.:**
- Build grün, `pruefe_mod.py` 0 Fehler, `erzeuge_karten.py --pruefen` grün (8/8 kaputte Karten abgelehnt), `pruefe_konsistenz --stufe schnell` 0 Fehler.
- Lauf 1 (`Testberichte/2026-12-08_1652_Karten-Wertung.md`): **5/5 Pläne grün** beim ersten Lauf, keine Warnungen. Das Foto des Abschlussfensters zeigt „SIEG – Karte gehalten“, drei Medaillen, „Gewinnen mit höchstens 12 Turmplätzen gleichzeitig belegt – in diesem Lauf höchstens 11 belegt: GESCHAFFT“ und „Stufe Hart ist jetzt auf Karten frei“. Raster und Kartenstufen der Laufbahn lagen unter dem Bildausschnitt.
- Dafür neuer Autotest-Schritt `{"kernrolle": 0..1}` (rollt die Listen im offenen Kern-Menü). Lauf 2 (`Testberichte/2026-12-08_1712_Karten-Wertung.md`), mit `Karte-Pruefstand-Serpentine` im Paket: **6/6 Pläne grün**, 13 min, Bildrate im Mittel 79. Fotos: Stufenreihen EINSATZ (Hart, Albtraum gesperrt) und KARTEN (alle frei) getrennt; Raster „Karten – allein“ mit Serpentine Normal alle drei Medaillen, Gabelung und Spirale nur Sieg.
- Englisch (`Testberichte/2026-12-08_1715_Karte-Wertung.md`, `-Sprache en`): grün; Fotos zeigen „VICTORY – Map held“, „Win with at most 12 turret slots in use at once – this run used at most 11: DONE“, „Difficulty Hard is now unlocked on maps“ und das Raster „Maps – solo“ (Fork, Switchback, Spiral) mit WON / CORE 90 % / CHALLENGE.
- Echter Kartenlauf (Prüfstand Serpentine, alle 42 Plätze bebaut): zu jedem Wellenbeginn „Karte: Welle N beginnt mit 42 von 42 Turmplaetzen belegt“, am Ende „Lauf Karte:Serpentine endet mit hoechstens 42 Plaetzen gleichzeitig belegt, Herausforderung 12 -> nicht erfuellt“ und die Abschlusszeile „Plaetze hoechstens 42, Herausforderung offen“ (der Prüfstand läuft ohne Wertung).

**Offen:**
- Ein echter Kartensieg **mit** erfüllter Herausforderung ist nur mit festen Daten belegt (Abschluss, Profil, Dienstakte); ein sparsamer Prüfstand-Lauf kommt mit K10.
- Die Dienstakte schreibt bei Welleneinträgen auf Karten „(Einsatz)“ ins Log (nur Logtext).
- Die Zahl N je Karte ist ein Startwert (Serpentine 12, Gabelung 14, Spirale 10; Werte aus den Kartendaten) bis zum Karten-Prüfstand mit sparsamem Bau.
- Optik von Abschlussfenster und Laufbahn nicht abgenommen; Koop mit zwei Instanzen in K11.

**Changelog EN:** Maps: own best scores, three medals (Victory, Core 90%, Map Challenge: win with at most N turret slots in use), a Maps section in the Career tab, three new Service Record entries and a separate difficulty lock for maps.

**Changelog DE:** Karten: eigene Bestwerte, drei Medaillen (Sieg, Kern 90 %, Kartenherausforderung: Sieg mit höchstens N belegten Turmplätzen), Abschnitt Karten im Reiter Laufbahn, drei neue Einträge in der Dienstakte und eine eigene Stufen-Sperre für Karten.
