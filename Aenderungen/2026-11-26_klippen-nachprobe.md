---
titel: Klippensperren stehen vor dem ersten Gegner (Nachprobe nach dem Netzumbau)
typ: behoben
modi: alle
sichtbar: nein
doku: nicht-noetig
simulation: nicht-noetig
tests: Pionier-P2, Bohrung
experiment:
---

**Was:**
- **Nachprobe:** Ist der Netzumbau für alle Klippensperren bestätigt, probt der Mod die Frontwege in der Bauphase noch einmal (`KlippenNachprobe`). Findet die Probe am verschobenen Weg eine weitere Klippe, wird sie gesperrt und der Wellenstart wartet erneut auf den Umbau. Höchstens `Gegner.KlippenNachproben` Nachproben je Bauphase (Standard 3); nicht nach einer zurückgenommenen Sperre.
- **Frühe Prüfung versucht es erneut:** Findet die Frontprüfung in der Bauphase (5 s nach Beginn) gar keinen Weg, weil das Netz noch umgebaut wird, versucht sie es alle 5 s wieder, höchstens `Gegner.FrontPruefungAufbauMax` Sekunden (Standard 120). Bisher kam sie in dieser Bauphase nicht wieder.
- **Selbsttest:** `Pionier-P2` und `Bohrung` prüfen jetzt „kein Sicherheitsnetz ausgelöst“.

**Warum:** Fund B aus dem Testfenster 4 (26.11.2026), Marius: „Ja, vor dem Release“. Im Plan `Pionier-P2` (Spielstand W06) sperrte die Probe beim Wellenstart elf Klippen, wartete 3 s auf den Umbau und startete. Der Weg führte danach an einem zwölften Pfeiler vorbei; die Probe dafür lief erst im Wellenstart selbst, die Sperre wirkte 13 s später. Diese Reihenfolge stand in allen vier Release-Logs des Tages, einmal blieb ein Hog daran hängen (zweimal „festgefahren, versetzt“, einmal Nachzügler-Versetzen). Die frühe Prüfung hätte das in der Bauphase erledigt, fand aber 5 s nach dem Laden kein Netz.

**Nicht behoben mit diesem Zettel:** Fund A (Kern weit vom Spieler, Welt am Kern nicht geladen, Gegner fallen aus der Welt). Der Plan `Bohrung` zeigt ihn jetzt als Fehler, wenn der Spieler 495 m vom Testkern startet. Lösungsweg liegt Marius vor.

**Stand:** gebaut und **im Selbsttest belegt** (Testfenster 5, 27.11.2026, Bericht `Satisfactory\Testberichte\2026-11-27_Testfenster-5.md`): In den Plänen auf dem Spielstand W06 steht „Klippen-Nachprobe 1 vor Welle 6 … 1 (oder 2) weiteren Klippe(n) vorbei – gesperrt“ vor „WELLE 6“; `Pionier-P2` besteht „kein Sicherheitsnetz ausgelöst“ in beiden Läufen des Pakets `Release` (0-mal festgefahren). **Grenze:** Im Plan `Bohrung` kann die Nachprobe nichts mehr sperren, sobald die Höchstzahl erreicht ist, und Felspfeiler aus `StaticMeshActor` sieht sie nicht (Befund C im Bericht, offen; Zettel `2026-11-27_klippen-meldungen.md`).

**Changelog EN:** –

**Changelog DE:** –
