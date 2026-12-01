---
titel: Koop – Fenster, Türme und Bauregeln beim Mitspieler
typ: neu
modi: alle
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Koop-E4-Host, Koop-E4-Client, Koop-E4-Boss-Host, Koop-E4-Boss-Client
experiment:
---

**Was:**
- **Spiegel statt zweitem Anzeige-Weg:** Der Zustand des Servers landet beim Mitspieler in denselben Objekten, aus denen der Host liest (Wellen-Subsystem, Einsatz-Subsystem, Abwehrkern, Türme; neue Datei `TDSpiegel.cpp`). Kern-Menü, Turmfenster, HUD, Wellenleiste und Boss-Balken rufen dadurch auf jedem Rechner dieselben Funktionen auf. Der eigene HUD-Zweig für Mitspieler aus E3 ist entfallen.
- **Zustandsträger erweitert** (`ATDZustand`): Stand des Kerns (gekaufte Kontingente, Talente, Rang-Erfahrung, Statistik der Wellen, Laufende, offene Bonuswahl, Kernplatz), Stand der laufenden Welle (Gegner je Art, Boss, Wellenbeginn als Serverzeit, Fronten, Schaden je Turmart), Türme, Rollen der Gegner, Lebensadern für die Wegprüfung, Prüfsumme des Wellenplans.
- **Türme beim Mitspieler:** Level, Lebenspunkte, Zielwahl, Ziel, Abschüsse, Schusszähler, Lampe und Übersteuern kommen gesammelt über den Zustandsträger (Gebäude des Spiels schlafen im Netz, solange niemand ihr Fenster offen hat). Drehen, Lampe, Stufenteile und eine Leuchtspur je übertragenem Schuss rechnet der Rechner des Mitspielers.
- **Gegner-Rollen:** Elite und Boss sind beim Mitspieler größer, mit Hülle und Tönung (`ZeigeRolle`, derselbe Code wie beim Spawnen auf dem Server).
- **Wellenvorschau:** Jeder Rechner plant die Welle selbst mit derselben Saat (Kernort vom Server in voller Genauigkeit). Eine Prüfsumme vergleicht den Plan mit dem des Servers; weicht er ab, steht eine Warnung im Log (Ursache meist eine eigene `Balance.json`).
- **Bauregeln beim Mitspieler:** Kontingent, Ring „instabiler Boden“, Wellensperre, Sink-, MAM- und Blaupausen-Sperre und die Wegprüfung laufen im Hologramm des Mitspielers mit dem Zustand des Servers. Belegte Kontingente zählt der Server. Ringsignale erscheinen im Baumodus auch beim Mitspieler.
- **Server-Nachweis:** Lehnt der Server das Hologramm eines Mitspielers ab, steht „Bauregel (Server): …“ im Log. Nach jedem Bau prüft der Server nach; ein Bau trotz Regel zählt als „Bauregel-Nachprüfung (Server)“ (Ziel 0).
- **Kosten und Freigaben:** Logistik, HUB, MAM und Shop sind im Einsatz auch beim Mitspieler kostenlos; Shop-Preise und MAM-Statuskarten werden auf seinem Rechner nachgeführt.
- **Wegvorschau:** Die Wege rechnet der Server (`Server_Wege`), gezeigt werden sie am Kern des Spielers, der sie anfordert. Im Einzelspieler derselbe Weg.
- **Kern-Menü:** „Einsatz starten“, „Welle wiederholen“, „Neu starten“ und „Einsatz beenden“ sieht nur der Host.
- **Bonusfenster** öffnet beim Mitspieler, sobald eine neue Bonuswahl offen ist.
- **Wellenstart hält:** Ist der Start ausgelöst, die Welle wartet aber noch auf Fronten oder Wegenetz, steht in HUD und Kern-Menü „Welle N startet – Wege werden geprüft“ statt „bereit“ (Befund Testfenster 2; gilt auch im Einzelspieler).
- **Selbsttest:** Prüfung `Spiegel` (liest, was die Fenster dieses Rechners lesen), Fernruf-Schritte `Wege`, `TurmZielwahl`, `TurmLevel`, `KorbKaufen`, Wartebedingung `TurmZiel`, `WelleAbgewehrt` mit `welle` (Befund Testfenster 2). Pläne `Koop-E4-Host` und `Koop-E4-Client`, für die Boss-Welle `Koop-E4-Boss-Host` und `Koop-E4-Boss-Client`. Plan-Feld `Bildrate` begrenzt die Bilder je Sekunde einer Instanz (Befund Testfenster 3: ohne Grenze bekommt die Instanz im Hintergrund rund 2 Bilder je Sekunde).
- **Korrekturen aus Testfenster 3:** Die Statistik der Wellen wird beim Mitspieler immer übernommen (eine wiederholte Welle ersetzt ihren Eintrag bei gleicher Zahl und Nummer; er sah die alte Welle). Die Bonuswahl über den Fernruf antwortet „ok“, sobald eine offene Wahl eingelöst ist, auch wenn danach noch eine weitere offen ist (vorher „ohne Wirkung“).

**Warum:** Fahrplan 0.14, Etappe E4 (Marius 26.11.2026: „Ja“ zu E4). Nach E3 sah der Mitspieler nur die Statuszeile; Kern-Menü und Turmfenster zeigten den leeren Stand seiner Subsysteme, Türme standen still, Bauregeln und Kosten galten bei ihm nicht.

**Noch nicht in dieser Etappe:**
- Turmeigene Schusseffekte beim Mitspieler (Flammenkegel, Blitze, Wurfbahn, Laufdrehung): Sie hängen an der Schusslogik des Servers. Der Mitspieler sieht eine Leuchtspur in der Farbe der Schadensart.
- To-do-Liste und ADA-Ansagen beim Mitspieler; Texte des Servers in der Sprache des Hosts (E5).
- Kauf im Kern-Menü zahlt weiter aus dem Inventar des Hosts, Lohn und Talente gehen an den Host (Depot und Talente je Spieler: E5). Das Konto im Menü des Mitspielers zeigt seine eigenen Coupons.
- Bohrung (Freies Spiel mit Abwehr): Platzprüfung, Knoten und Erstlohn zeigt nur der Host; der Mitspieler bekommt den Grund als Antwort.
- Tor, Reichweitenkreise und Wegmarken anderer Spieler.
- Ob der Server einen regelwidrigen Bau eines Mitspielers zurücknimmt: Fenster 3 hat das nicht beantwortet. Die Nachprüfung zählte 0, aber kein Plan hat einen Bau am Hologramm des Mitspielers vorbei versucht. Die Nachprüfung zählt weiter nur.
- Der Knopf „Freies Bauen“ im Kern-Menü ist beim Mitspieler noch sichtbar (vorgemerkt für E5).

**Stand:** gebaut und **im Selbsttest belegt** (Testfenster 3, 26.11.2026, zwei Instanzen auf einem Rechner; Bericht `Satisfactory\Testberichte\2026-11-26_Testfenster-3-Koop.md`).
- Welle 11: Host 33 Prüfschritte, Mitspieler 53, ohne Fehler und ohne Warnung des Mods. Auf beiden Seiten gleich: Fronten, Wellenvorschau samt Prüfsumme, Kontingent, Laden, Rang, Statistik. Beim Mitspieler: 6 von 6 Türmen übernommen, Bausperren „Boden“, „Kontingent“ und „Welle“ im Hologramm, Förderband ohne Zutaten, Ringsignale, Wegvorschau vom Server, Zielwahl hin und zurück, Turm mit Ziel. Host 16,8 ms je Bild mit laufender Sammlung.
- Boss-Welle 10: Host 22, Mitspieler 26, ohne Fehler. 18 von 18 Türmen, Boss mit Hülle, Boss-Balken, Bonusfenster auf beiden Seiten, Bonuswahl vom Mitspieler.
- Einzelspieler: Paket `Release` 31 von 31, `E3-Einzel-Knopf` 28 von 28.
- **Nicht belegt:** Fenster von Hand am Mitspieler, Leuchtspur und Turmdrehung als Bild, Elite beim Mitspieler (Wellen 10 und 11 haben keine), Shop-Preise und MAM-Karten, rotes Hologramm durch die Wegprüfung, Ringsignale im Baumodus als Bild, Server-Prüfung eines fremden Hologramms, Trennen und Zurückkommen, Speichern und Laden mit Mitspieler, zwei echte Rechner.

**Changelog EN:** New: co-op players see waves, fronts, the path preview, turret levels and targets, building rules and the boss bar just like the host.

**Changelog DE:** Neu: Mitspieler sehen Wellen, Fronten, Wegvorschau, Turmlevel und Ziele, Bauregeln und den Boss-Balken genau wie der Host.
