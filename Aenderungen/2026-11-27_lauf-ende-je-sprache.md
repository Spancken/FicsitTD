---
titel: Koop – Lauf-Ende-Zeilen und Berichte in der Sprache jedes Spielers
typ: behoben
modi: alle
sichtbar: nein
doku: ja
simulation: nicht-noetig
tests: Koop-E6-Host, Koop-E6-Client
experiment:
---

**Was:** Diese Chatzeilen des Servers gehen jetzt in beiden Sprachen an alle Rechner, jeder zeigt seine Fassung:
- Niederlage im Einsatz („NIEDERLAGE: Der Abwehrkern ist in Welle …“) samt dem Wertungssatz darin („Ohne Wertung …“, „Neuer Bestwert …“).
- Ende eines Endlos-Laufs („ENDE: …“) samt Wertungssatz.
- Der Wertungssatz in der Sieg-Zeile (die Zeile selbst war schon zweisprachig, der eingesetzte Satz nicht).
- Phasenabschluss alle 10 Wellen und Abschlussbericht („Wellen 1–10: … Gegner abgewehrt …“, „Schaden je Turmart …“).
- Schlusszeile der Bohrung (geschafft, gescheitert, abgebrochen, Erstlohn, Pionier-XP, Ertrag).
- „Einsatz beendet.“ und „Kern-Verteidigung beendet: der Abwehrkern wurde abgebaut.“

**Wie:** `StoppeLauf` und `BohrungEnde` nehmen einen zweisprachigen Text (`FTDZwei`). `WerteEinsatzAus` und `WerteEndlosAus` liefern den Wertungssatz zweisprachig; das Profil wird weiter nur einmal geschrieben, zweimal gebaut wird nur der Text. Neu `PhasenBerichtZwei` (baut den Bericht je Sprache einmal, `PhasenBericht` liest nur) und `FTDZwei::Jetzt()` (Fassung für die gerade geltende Sprache, zum Einsetzen in einen `TD_ZWEI`-Ausdruck). Die Logzeilen bleiben in der Sprache des Hosts. Der Entwicklerbefehl zum Abbrechen schickt weiter einen einsprachigen Text.

**Warum:** Befund F aus Testfenster 5 (27.11.2026): Auf dem Foto des englischen Mitspielers standen die Niederlagen-Zeile und die Zeile des Abschlussberichts auf Deutsch. `StoppeLauf` bekam den fertigen Satz in der Sprache des Hosts. Regel „alles zweisprachig, jeder in seiner Sprache“ (Marius 25.11.).

**Noch in der Sprache des Hosts:** der Rohstoffname in der Schlusszeile der Bohrung (kommt aus dem Spiel des Hosts), Frontenzeilen beim Start, Versorgungswarnung, Shop-Zeilen, Öl-Hinweis, die übrigen Zeilen der Bohrung, Statuszeile des Servers im HUD, Frontmarke im Kompass, Sperrgründe im Hologramm.

**Stand:** gebaut und **im Selbsttest mit zwei Instanzen belegt** (27.11.2026, Bericht `Satisfactory\Testberichte\2026-11-27_Testpaket.md`): `Koop-E6-Host` 19 und `Koop-E6-Client` 19 Prüfschritte ohne Fehler; Mitspieler liest „DEFEAT: The Defense Core fell in wave 10 of 30. Not ranked: …“ und „Waves 1–10: 0 enemies repelled, …“ ohne deutsche Fassung, der Host die deutschen Zeilen ohne englische. **Nicht belegt:** Endlos-Ende, Sieg, Phasenabschluss und Schlusszeile der Bohrung beim Mitspieler; `Release` und `ReleaseEn` mit diesem Stand; zwei echte Rechner.

**Changelog EN:** –

**Changelog DE:** –
