---
titel: Karten im Koop – Turmplätze und Bauregeln auch beim Mitspieler
typ: behoben
modi: karten
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Karte-Koop-Host, Karte-Koop-Client
experiment:
---

**Was:** Der Mitspieler kennt jetzt die Karte des Laufs. Name, Version, Lage und Höhen der Karte und der Höchststand belegter Plätze laufen über den Zustandsträger (`ATDZustand`) und landen im Kern seines Rechners (`TDSpiegel.cpp`).

**Warum:** Diese Angaben standen nur im Kern des Hosts. Beim Mitspieler galt der Kern deshalb als normaler Kern: keine Platzmarken, kein Einrasten, Ring „instabiler Boden“ statt Kartengebiet, ein Wellenplan ohne die Eingänge der Karte.

**Selbsttest:**
- `mitspielerNach` (Host) stellt den Mitspieler auf eine Kartenzelle und gibt ihm Material.
- `mitspielerBaut` (Mitspieler) baut mit der Bau-Pistole über den Server. Mit `ohneRegel` sind die Bauregeln auf seinem Rechner aus. So zeigt der Test, ob der Server einen regelwidrigen Bau selbst ablehnt. Das ist seit 0.14 (E4) offen.
- `Teste-Koop.ps1` nimmt je Paar einen eigenen Testspielstand (`Spielstand`). `FicsitTD_Karte.sav` ist der Stand aus dem Plan `Karte-Laden`.

**Nachweis (23.12.2026, Paar 5 im Paket `Koop`, Karte Serpentine, zwei Instanzen auf einem Rechner):**
- Lauf 06:36: alles bestanden (Host 20/0, Mitspieler 24/0). 42 Plätze auf beiden Seiten, Einrasten, rote Hologramme, Bau über den Server, Bestwert zu zweit. Der Server lehnt einen regelwidrigen Bau selbst ab (Log „abgelehnt (NurPlatz)“, `BauregelVerstoesse` 0). Eine eigene Server-Prüfung ist damit nicht nötig.
- Lauf 06:42: Spielmodus Karten auf beiden Seiten, Welle 1 zu zweit abgewehrt (17 Gegner, kein Gegner neben dem Weg, Statistik auf beiden Seiten). Host 29/0, Mitspieler 34/1. Der eine Fehler war der Testplan: Die freie Kamera sucht Gegner in einer Liste, die nur der Host führt.
- Lauf 07:09 (nach dem Sprach-Fix): Host 29/0, Mitspieler 37/1, wieder nur diese Kamera. Die Schritte sind danach aus dem Mitspieler-Plan entfernt, der Plan ist seitdem nicht noch einmal gelaufen.
- Im ersten Lauf lief der Host im Standardmodus 1, weil `?loadgame=` die Sitzungseinstellungen im Kopf des Spielstands übergeht. `Starte-Koop.ps1` gibt den Modus jetzt mit.

- Lauf 24.12., 06:55 (`2026-12-24_0655_Koop`, Plan ohne die Kamera-Schritte): Host 29/0, Mitspieler 36/0, keine Warnungen.

**Offen:** spätere Wellen zu zweit, die anderen Karten im Koop, zwei echte Rechner (G4).

**Changelog EN:** Co-op on maps: the second player now sees the tower slots, towers snap to them, and the map's building rules apply on both sides.

**Changelog DE:** Koop auf Karten: Auch der Mitspieler sieht jetzt die Turmplätze, Türme rasten ein, und die Bauregeln der Karte gelten auf beiden Rechnern.
