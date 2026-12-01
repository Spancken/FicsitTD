---
titel: Koop-Grundlage – Client-Schutz, Befehlsweg, replizierter Zustand
typ: neu
modi: alle
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Koop-E3-Host, Koop-E3-Client, E3-Einzel-Knopf
experiment:
---

**Was:**
- **Client-Schutz:** eine gemeinsame Prüfung `TDNetz::IstClient` und das Makro `TD_NUR_SERVER` an 60 Einstiegen der Spiellogik (Einsatz, Wellen, Bohrung, Pionier, Türme). Auf dem Rechner eines Mitspielers tut die Spiellogik nichts mehr; jede Stelle meldet sich einmal im Log („Client-Schutz: …“).
- **Befehlsweg:** neues Remote Call Object `UTDFernruf` mit einem Aufruf je Aktion (Kern öffnen, Einsatz starten, Welle starten, Korb kaufen, Bonus wählen, Bohren, Bohrung abbrechen, Welle wiederholen, Neustart, Einsatz beenden, Freies Bauen, Testsprung, Talent lernen, Talente neu, Turmlevel, Übersteuern, Zielwahl). Kern-Menü, Turmfenster und Bonusfenster rufen die Subsysteme nicht mehr selbst auf; der Server prüft jede Anfrage neu und antwortet dem Spieler mit einer Zeile. Im Einzelspieler ist es derselbe Weg, Aufruf und Antwort laufen im Klick durch.
- **Rechte:** Einsatz starten und beenden, „Welle wiederholen“ nur der Host; Neustart, Freies Bauen und Testsprung nur der Host im Entwicklermodus; schreibende `/td`-Befehle nur der Host (Mitspieler: `/td kern status`, `/td hilfe`); `/welle` und `/mauer` nur der Host.
- **Replizierter Zustand:** neues Subsystem `ATDZustand` (`SpawnOnServer_Replicate`). Der Server sammelt viermal je Sekunde Einsatz, Lauf, Welle, Wellenzahl, Stufe, Modus, Endlos, Countdown-Ende als Serverzeit, Kern und Kern-LP, Laufende, offene Bonuswahl, Rang, am Kern wartende Coupons und Festplatten, Spielerzahl, Kontingente, Wellenzeile und zweite HUD-Zeile.
- **HUD des Mitspielers:** entsteht auf seinem Rechner aus diesem Zustand (Welle, Kern, Rang, Spielerzahl, zweite Zeile).
- **Modus und Stufe im Lauf fest:** Eine Änderung der Sitzungseinstellungen während eines Laufs wird zurückgenommen und im Chat gemeldet. Gilt auch im Einzelspieler; Startfenster und `/td modus` ändern weiter wie bisher.
- Selbsttest: Schritt `fernruf`, Prüfungen `FernAntwort` und `Zustand`, Wartebedingungen `Mitspieler`, `ZustandWelle`, `ZustandAufbau`; Pläne `Koop-E3-Host` und `Koop-E3-Client` (zwei Instanzen) und `E3-Einzel-Knopf` (Einzelspieler, klickt „Welle starten“ im Kern-Menü).
- `UTDEinsatzSubsystem::SetzeAbwehrKern` aus dem Header in die Quelldatei (Include-Reihenfolge).

**Warum:** Fahrplan 0.14, Etappe E3 (Marius 26.11.2026: „E3 Koop-Grundlage“). Messfenster 1 am 25.11.: Ein Klick des Mitspielers auf „Einsatz starten“ startete einen Einsatz nur auf seinem Rechner (Schatten-Einsatz), und vom Mod sah er nichts. Entscheidungen vom 25.11.: Host wählt Modus und Stufe, im Lauf fest; `/td` schreibend nur Host; „Welle wiederholen“ nur Host.

**Noch nicht in dieser Etappe:** Das Kern-Menü und das Turmfenster zeigen beim Mitspieler noch den leeren Stand seiner Subsysteme (E4). Türme, Lebenspunkte und Gegner-Rollen replizieren noch nicht (E4). Lohn, Kauf und Talente gehen weiter an den Host (Depot, Talente je Spieler: E5). Die Texte des Servers kommen in der Sprache des Hosts an (E5). 23 Stellen nehmen „den Spieler“ weiter als ersten Controller; die Antwort je Stelle steht im Fahrplan.

**Stand:** gebaut und im Selbsttest belegt (Testfenster 2, Teil Koop, 26.11.2026, Bericht `Satisfactory\Testberichte\2026-11-26_Testfenster-2-Koop.md`). Zwei Instanzen auf einem Rechner: `Koop-E3-Host` 25 Prüfschritte, `Koop-E3-Client` 24, ohne Fehler und ohne Warnung des Mods (Zustand kommt an, Statuszeile des Mitspielers, „Einsatz starten“ vom Mitspieler abgelehnt, kein Schatten-Einsatz, „Welle starten“ vom Mitspieler startet die Welle des Hosts). Einzelspieler: `E3-Einzel-Knopf` 28 Schritte (Klick auf „Welle starten“ im Kern-Menü geht über den Fernruf), Paket `Release` 31 von 31 Plänen. **Nicht belegt:** die übrigen Knöpfe von Kern-Menü, Turmfenster und Bonusfenster über den neuen Weg, Klicks eines Mitspielers von Hand, Rechte bei `/td` eines Mitspielers, Modus und Stufe im Lauf fest (nicht ausgelöst), zwei echte Rechner. Uncommittet; im Spielordner liegt wieder 0.13.0.

**Changelog EN:** New: Co-op – play an Operation together. The host runs the game; other players join and use the Core Menu, turret windows and the Shop, and the host checks every action.

**Changelog DE:** Neu: Koop – einen Einsatz gemeinsam spielen. Der Host führt das Spiel; Mitspieler treten bei und nutzen Kern-Menü, Turmfenster und Shop, jede Aktion prüft der Host.
