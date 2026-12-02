---
titel: Inventar +30 ab Start, Inventarplätze nicht mehr im Laden
typ: geaendert
modi: einsatz, endlos
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Inventar-Start
experiment:
---

**Was:**
- **Start** (`TDEinsatz.cpp`, `UTDEinsatzSubsystem::GibStartInventar`): Jeder Einsatz und jeder Endlos-Lauf schaltet beim Start (`Starte`) **+30 Inventarplätze** frei (`AFGUnlockSubsystem::UnlockInventorySlots`, Balance `Einsatz.Inventar.Start` 30). Die Startmeldung nennt es („Startausstattung: +30 Inventarplätze für jeden Spieler“).
- **Koop:** Das Spiel führt die Zahl der Inventarplätze einmal je Welt (wie die HUB-Meilensteine) und gibt sie jedem Spieler, auch später beitretenden. Das war schon die Regel für gekaufte Plätze (Gegencheck 0.14 L3, Spielregeln §3 Koop). Im Spiel mit zwei Instanzen nicht geprüft.
- **Alte Spielstände** (Aufruf auch in `Lade`): Gezählt wird, was der Mod schon gegeben hat (neues Spielstandfeld `ATDDefenseCore::mInventarPlus`) und was im Laden gekauft war (`mKontingentGekauft["Inventarplätze"]` × Paket 5). Es kommt nur die Differenz bis 30 dazu, weggenommen wird nichts: Wer 6 × 5 = 30 gekauft hat, bekommt 0; wer 2 Käufe hatte, bekommt 20. Der Merker bleibt über „Einsatz beenden“ und Neustart (dort setzt `Beende` die Kaufzähler zurück), damit nichts doppelt kommt. Beim Laden mit neuen Plätzen erklärt eine Chatzeile die Änderung. Logzeile `Einsatz: Startinventar +N Plaetze (Ziel 30, frueher gekauft G, schon gegeben B), jetzt P Plaetze je Spieler`.
- **Laden:** Der Posten „Inventarplätze“ verschwindet aus Kern-Laden (`LadenZeilen`), AWESOME-Shop (`ShopSichtbar` über `SpielerPostenSichtbar`) und der Textliste `/td laden`; ein Kauf (z. B. `/td kaufe`) wird mit Begründung abgelehnt (`KaufErlaubt`). Eintrag, Shop-Asset `Shop_TD_Inventarplaetze` und Balance-Schlüssel `Einsatz.Laden.Inventarplätze.*` bleiben für alte Spielstände; die Laden-Tabelle der Spielregeln blendet ihn aus (`erzeuge_spielregeln.py`, `GESTRICHEN`). **Handplätze bleiben im Laden.**
- **Autotest:** neue Prüfungen `InventarPlaetze` (Plätze des Spiels, Inventargröße, `mInventarPlus` mit `plus`) und `LadenPosten` (Kern-Laden, AWESOME-Shop, Kaufgrund) in `TDAutotest.cpp`; Plan `Inventar-Start` (neuer Einsatz +30, Posten weg, Handplatz da; über die Balance einen Stand mit fehlenden Plätzen nachgestellt: Ziel 40 → +10 nach dem Laden, wieder 30 → +0 und nichts weggenommen).

**Warum:** Marius 02.12.2026, Entscheidung 12 zu `Notizen/Konzept-Livetest-Punkte-2026-12-02.md`: „Inventar +30 ab Start, Inventarplätze raus aus dem Shop – noch in 0.14“.

**Stand:** gebaut (Editor kompiliert), im Spiel nicht getestet. Offen: ein echter alter Stand mit gekauften Plätzen ist in keinem Plan (keine Spielstand-Vorlage); Sonderfall alter Stand, der vor 0.14 Plätze gekauft und danach „Einsatz beenden“ + Neustart (nur Entwicklermodus) hatte: Kaufzähler sind dort schon gelöscht, der Stand bekäme +30 zusätzlich. Nicht paketiert.

**Stand 02.12. nachmittags:** paketiert, **im Log belegt**: Plan `Inventar-Start` bestanden im Nachlauf `Livetest0212b` (15:25): +30 beim Start, nach Speichern/Laden +0, Posten weder im Laden noch im Shop. Planänderung: Der Teil „Ziel 40 → +10 nach dem Laden“ ist entfallen, weil die Balance beim Laden neu eingelesen wird (Prüfstand-Wert weg, Lauf 15:06). Der Ergänzungsfall bleibt ungeprüft.

**Changelog EN:** Every player now starts an operation or Endless run with 30 extra inventory slots; inventory slots are no longer sold in the Core shop or the AWESOME Shop (hand slots still are). Old saves keep what they bought and are topped up to +30.

**Changelog DE:** Jeder Spieler startet Einsatz und Endlos jetzt mit 30 zusätzlichen Inventarplätzen; Inventarplätze gibt es nicht mehr im Kern-Laden und im AWESOME-Shop (Handplätze weiterhin). Alte Spielstände behalten ihre gekauften Plätze und werden auf +30 ergänzt.
