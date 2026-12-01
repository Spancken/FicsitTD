---
titel: Koop – Spielregeln (Depot, Talente je Spieler, Bereit-Abfrage, Sprache je Spieler)
typ: neu
modi: alle
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Koop-E5-Host, Koop-E5-Client
experiment:
---

**Was:**
- **Der handelnde Spieler** (`TDNetz::Akteur`, gesetzt in jedem Aufruf des Fernrufs): Kauf, Abheben, Talent und Material gelten für den Spieler, der geklickt hat – sein Inventar, seine Talente. Ohne Auftrag (Wellenlohn, Takt) ist es wie bisher der erste Spieler, also der Host. Im Einzelspieler ändert sich nichts.
- **Depot am Kern** (Marius 25.11.: „Depot am Kern, jeder hebt ab“): Mit mehr als einem Spieler bleibt der Lohn (Coupons, Festplatten, Startkapital, Bonus) am Kern liegen. Im Kern-Menü stehen Depot und eigenes Inventar getrennt; Knöpfe „25 Coupons abheben“ und „Festplatten abheben“. Käufe im Kern-Menü, Turmlevel und „Talente neu verteilen“ zahlen zuerst aus dem eigenen Inventar des Käufers, den Rest aus dem Depot (Marius 26.11. abends; bis dahin gebaut: erst Depot). Gekauftes Baumaterial bekommt der Käufer. Material zerstörter Bauten und die Biomasse je Welle liegen am Kern; wer das Kern-Menü öffnet, holt sie. Allein wandert der Lohn wie bisher gleich ins Inventar; gezahlt wird in beiden Fällen zuerst aus dem Inventar.
- **Talente je Spieler, Rang gemeinsam** (Marius 25.11.): Die Talentpunkte (Bosswellen, Bohrung) gelten für jeden Spieler, verteilt wird je Spieler. Der Host nutzt den bisherigen Satz am Kern, jeder weitere Spieler einen Satz unter seiner Kennung (`mTalenteMit`, im Spielstand, bleibt für abwesende Spieler erhalten). Wer später kommt, hat sofort alle Punkte des Trupps frei. Wirkungen auf den Spieler selbst (Schütze, Jäger, Feldreparatur, Nachschub, Schnellladen, Übersteuern) rechnen mit seinen Talenten; Wirkungen auf Türme und Gegner (Markierungsbonus, Sammelbefehl, Bollwerk, sichere Beute, springende Markierung) gelten, sobald ein verbundener Spieler das Talent hat. Rangboni bekommen alle Spieler. Der Mitspieler bekommt seinen Satz über den Fernruf (nur an ihn repliziert).
- **Waffenschaden durch die Spielerzahl** (Marius 25.11.): Der Schaden der Handwaffen an Wellengegnern wird durch die Zahl der verbundenen Spieler geteilt. Die Hinrichtung (Jäger 5) bleibt ein sicherer Abschuss.
- **Bereit-Abfrage** (Marius 25.11.): Mit Mitspielern meldet „Welle starten“ nur bereit (zweiter Klick nimmt zurück). Sind alle verbundenen Spieler bereit, startet die Welle. Der Host hat den Knopf „Sofort starten“ (`Server_WelleErzwingen`). Chatzeile bei jeder Meldung. Der Countdown der Wellen auf Zeit läuft unabhängig davon weiter.
- **Bonuswahl: wer zuerst klickt** (Marius 25.11.): Chatzeile „… hat den Bonus gewählt“. Das Bonusfenster der anderen Spieler schließt von selbst; ein späterer Klick bekommt die Antwort „Ein anderer Spieler hat den Bonus schon gewählt“.
- **Sprache je Spieler** (Marius 25.11.: „jeder in seiner Sprache“):
  - Chatzeilen an alle gehen in beiden Sprachfassungen an die Spieler (`TD_ZWEI`, `TDChat::AnAlle`, `ATDZustand::Multi_Chat`); jeder Rechner zeigt seine. Umgestellt sind 80 Zeilen: Wellenstart und -ende, Lohn, Boss, Phasen, Kern-Zugang, Pionier, Kernplatz, Bereit-Meldungen.
  - ADA: Der Server schickt den Schlüssel der Ansage (`Multi_Ada`), jeder Rechner spricht und schreibt sie in seiner Sprache.
  - Antworten des Servers auf einen Klick (Zeile im Kern-Menü und Turmfenster) baut der Server in der Sprache des Mitspielers; der meldet sie beim Beitritt (`Server_Sprache`).
- **Kern-Menü:** „Freies Bauen“ sieht nur noch der Host (Befund Testfenster 3).
- **Selbsttest:** Fernruf-Schritte `DepotAbheben`, `WelleErzwingen`, `TalentLernen`, `TalenteNeu`; Schritte `depot` und `talentpunkte`; Prüfung `Chat`; Spiegel-Felder `Depot`, `DepotFP`, `EigeneCoupons`, `EigeneFP`, `TalentStufe`, `TalentPunkte`, `TruppStufe`, `BereitZahl`, `Bereit`, `Spieler`; Wartebedingung `Pruefung` (wartet, bis eine Prüfung besteht – so stimmen sich Host- und Mitspieler-Plan ab). Pläne `Koop-E5-Host` und `Koop-E5-Client` (Host Deutsch, Mitspieler Englisch). Die Host-Pläne aus E3 und E4 melden sich jetzt selbst bereit.

- **Aus dem Testfenster 4 (26.11.):**
  - Spieler-Kennung für die Talente: Client-Identität des Spiels (`GetClientIdentity().OfflineId`), Rückfall Spielername. `AFGPlayerState::GetUserID()` bricht ohne gültiges Online-Konto mit einer Assertion ab (Host stürzte beim Beitritt ab).
  - Spielerzahl: Der Server zählt die verbundenen Controller, der Mitspieler liest die Zahl des Servers (`ATDZustand::mSpieler`). Die Spielerliste des Spielstands enthält beim Mitspieler auch Abwesende.
  - Kern-Menü: Depot-Knöpfe in eigener Zeile, Kontozeile zweizeilig („Depot: …“ / „Du: …“), Laden und Kontingent bauen sich neu, sobald sich Konto oder Käufe ändern (`ListenStand`), englisch „cancel“ statt „withdraw“ beim Zurücknehmen der Bereit-Meldung.
  - Bonuszeile mit Mitspielern: „… ins Depot am Kern (jetzt N)“ statt „Konto N“.
  - Selbsttest: Frist der Wartebedingung `Pruefung` heißt `zeit`.

**Warum:** Fahrplan 0.14, Etappe E5 (Marius 26.11.2026: „Ja, E5 bauen“), Ziel Z5 „Koop-Regeln gelten“. Nach E4 zahlte jeder Kauf aus dem Inventar des Hosts, Lohn und Talente gingen an den Host, jeder Spieler konnte die Welle allein starten, und alle Texte des Servers kamen in der Sprache des Hosts.

**Noch in der Sprache des Hosts** (bekannte Lücke, Texte entstehen in mehreren Schritten): Frontenzeilen beim Start, Versorgungswarnung, Phasen- und Abschlussbericht, Shop-Zeilen, Öl-Hinweis, Zeilen der Bohrung, Befehle für Entwickler, Statuszeile des Servers im HUD und Sperrgründe im Hologramm.

**Noch nicht in dieser Etappe:**
- Bilanz je Spieler: Die Wellenbilanz („Trupp: … Schaden“) und die Erfahrung zählen den ganzen Trupp.
- AWESOME-Shop: Coupons dafür hebt jeder selbst ab; die Mindestpreis-Hilfe des Mods bei der Festplatten-Abgabe rechnet weiter mit dem Host.
- Geht der letzte Mitspieler, gilt wieder die Regel für einen Spieler: Beim nächsten Lohn oder Öffnen des Kern-Menüs wandert das Depot ins Inventar des Hosts.
- Wertung je Spielerzahl, Profil der Mitspieler (E6).

**Stand:** gebaut und **im Selbsttest belegt** (Testfenster 4, 26.11.2026, Bericht `Satisfactory\Testberichte\2026-11-26_Testfenster-4-Koop.md`): zwei Instanzen, Host Deutsch und Mitspieler Englisch, `Koop-E5-Host` 61 und `Koop-E5-Client` 58 Prüfschritte ohne Fehler (Depot, Abheben, Kauf aus dem Depot, Talente je Spieler, Waffenschaden geteilt, Bereit-Abfrage, Übersteuern nur Host, Chatzeilen und Antworten je Sprache, Lohn ins Depot); `Koop-E4-Boss-*` ohne Fehler (ADA je Sprache, Bonuswahl mit Chatzeile); `Koop-E4-*` ohne Fehler; Einzelspieler `Release` 31 von 31, `E3-Einzel-Knopf` 28 von 28, `ReleaseEn`: alles bestanden (10 Pläne in 15 min, `2026-11-26_1735_ReleaseEn.md`). **Nicht belegt:** dauerhafte Kennung mit echten Plattformkonten (im Test war die Client-Identität leer, die Talente standen unter dem Spielernamen), Bonusfenster schließt beim anderen Spieler, Wirkung der Talente eines Mitspielers im Kampf, Knöpfe von Hand, Depot beim Weggang des letzten Mitspielers, später Beitritt, drei und mehr Spieler, Wellen auf Zeit mit Bereit-Meldung, zwei echte Rechner. Im Spielordner liegt wieder 0.13.0. **Nachtrag Testfenster 5 (27.11.2026):** neue Bezahl-Reihenfolge mit zwei Instanzen belegt, `Koop-E5-Host` 63 und `Koop-E5-Client` 66 Prüfschritte ohne Fehler: erster Kauf „zahlt 8 Coupons, davon 8 aus dem eigenen Inventar und 0 aus dem Depot (50 bleiben am Kern)“, zweiter „9 Coupons, davon 2 aus dem eigenen Inventar und 7 aus dem Depot (43 bleiben am Kern)“.

**Nach dem Testfenster 4 geändert, im Spiel noch nicht belegt (26.11. abends):** Bezahl-Reihenfolge im Koop „erst Inventar, dann Depot“ (`NimmCoupons`). Die Pläne `Koop-E5-Host` und `Koop-E5-Client` prüfen das mit zwei Käufen: der erste (8 Coupons) geht ganz aus den abgehobenen 10, der zweite (9) nimmt die letzten 2 aus dem Inventar und 7 aus dem Depot. Kompiliert, Nachweis im Testfenster 5.

**Changelog EN:** New: co-op rules – rewards stay in a depot at the Core (withdraw up to 25 Coupons at a time); every purchase, also in the AWESOME Shop, pays from your own inventory first and then from the depot; talents per player; a ready check before each wave (the host can start at once); the first click takes the bonus choice; weapon damage is split by the number of players; chat and ADA speak each player's language.

**Changelog DE:** Neu: Koop-Regeln – der Lohn bleibt im Depot am Kern (höchstens 25 Coupons je Abheben); jeder Kauf, auch im AWESOME-Shop, zahlt erst aus dem eigenen Inventar, dann aus dem Depot; Talente je Spieler; Bereit-Abfrage vor jeder Welle (der Host kann sofort starten); wer zuerst klickt, wählt den Bonus; der Waffenschaden wird durch die Spielerzahl geteilt; Chat und ADA sprechen die Sprache jedes Spielers.
