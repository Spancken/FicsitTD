---
titel: Bonus nach dem Boss - drei Karten aus drei Kategorien, Angebot festgeschrieben
typ: geaendert
modi: einsatz, endlos
sichtbar: ja
doku: ja
simulation: ja
tests: Bonus-Karten, Bonus-Kern-Schild
experiment:
---

**Was:**
- **Drei Karten je Boss** (`TDEinsatz.cpp`, `BieteEndlosBonusAn`, `LegeBonusAngebotFest`, `BonusName`/`BonusText`, `WaehleEndlosBonus`): Karte 0 **Coupons** steigend 60 + 20 × Phase (W10 80, W20 100, W40 140, Endlos W50 160; `Bonus.Coupons.Basis`, `.JePhase`), Karte 1 aus dem **Kern-Pool**, Karte 2 aus dem **Ausbau-Pool**. Gilt gleich für den Phasenabschluss im Einsatz (`Phasenabschluss`) und die Bosspause im Endlos-Modus (`TDWaveSubsystem.cpp`, beide rufen `BieteEndlosBonusAn`).
  - Kern-Pool: 0 „Kern voll heilen, Maximum +15 %“ (`Einsatz.Bonus.KernMax` 0,1 → **0,15**, heilt jetzt voll), 1 „Kern-Schild 2000 bis Welle N“ (zu jedem Wellenstart bis einschließlich der nächsten Bosswelle, `Bonus.Kern.Schild`, `ATDDefenseCore::LadeSchild`; nur angeboten ohne Forschung Kern-Schild).
  - Ausbau-Pool: 0 **Level-Gutschrift** und 1 **Kontingent-Gutschrift** über `Bonus.Zweckfaktor` 1,5 × die Coupon-Karte (W10: 120) – zweckgebunden, deshalb mehr wert; die Level-Gutschrift zahlt Turmlevel vor den Coupons (`ZahleEP(..., bTurmlevel)`, Turmfenster zeigt „N Coupons (Gutschrift G)“), die Kontingent-Gutschrift erstattet Kontingent-Käufe aus Kern-Menü, `/td kaufe` und AWESOME-Shop (`WirkeKauf`) bis zu ihrem Betrag; 2 **3 Energie-Splitter** (`Bonus.Splitter`, ins Inventar bzw. an den Kern); 3 **Linien-Schwerpunkt** +10 % Schaden für die Turmlinie mit dem höchsten Schadensanteil der Wellen der Phase (aus `mStatistik`), alle zusammen höchstens +20 % je Lauf (`Bonus.Linie.Schaden`, `.Max`; wirkt in `ATDTurretBase::SchadenBonus` über `LinienFaktor`); 4 **+5 Festplatten** (`Bonus.Festplatten`), nur wenn ein erforschbarer Knoten mehr kostet, als im Inventar und Depot liegt.
- **Angebot festgeschrieben** (`ATDDefenseCore::mBonusAngebot`, je offene Wahl vier Zahlen: Welle, Kern-Karte, Ausbau-Karte, Linie): gewürfelt beim Boss mit einem Startwert aus Kernplatz, Wellensaat, Kernort und Welle, gespeichert im Spielstand – Neuladen bringt kein neues Angebot. Offene Wahlen sammeln sich wie bisher, jede mit ihrem Angebot. Alte Stände ohne Angebot: Kern-Karte 0 und Festplatten (wie bisher), Coupons nach der letzten Bosswelle. Logzeilen `Bonusangebot W10: Karten Coupons 80, Kern 0, Ausbau 0 (Linie -), ... festgeschrieben` und `Bonus 2 gewaehlt: <Karte> (...)`.
- **Koop:** Angebot und Gutschriften gehen über `ATDZustand` (`mBonusAngebot`, `mGutschriftLevel`, `mGutschriftKontingent`) in den Kern des Mitspielers – alle sehen dieselben Karten; wer zuerst klickt, wählt (bestehende Logik `UTDFernruf::Server_BonusWaehlen`). Im Spiel mit zwei Instanzen nicht geprüft.
- **Fenster** (`TDKernTerminal.cpp`, `UTDBonusFenster`): je Karte eine Plakette in Versalien (COUPONS / KERN / AUSBAU, hellgraue Platte, dunkle Schrift wie `TXUI_Label`), Name und Beschreibung aus dem Angebot. Die Knöpfe im Kern-Menü zeigen die Karten der offenen Wahl.
- **Nebenfund behoben:** Das Bonusfenster sagte „einen Talentpunkt“, seit 23.11. sind es zwei – der Text nimmt jetzt `Pionier.PunkteJeBoss`.
- **`Endlos.Bonus.Kern`** (0,3) war nie im Code; mit `Endlos.Bonus.Coupons` und `Endlos.Bonus.Festplatten` bleibt er in der Tabelle nur, damit alte `Balance.json` keine Warnung „unbekannter Schlüssel“ bringen (Kommentar in `TDBalance.cpp`). Der Simulator führt statt seiner jetzt `Bonus.Coupons.*` als Pflichtschlüssel (`sim_alle_modi.py`).
- **Simulator** (`sim_modi.py`, Endlos): Coupon-Karte steigend, Kern-Karte heilt voll und hebt das Maximum um `Einsatz.Bonus.KernMax`. Schild- und Ausbau-Karten sind **nicht modelliert**; der Einsatz-Simulator (`strategien.py`) kennt die Bonuswahl weiterhin nicht.
- **Selbsttest:** `Test.Bonus.Kern` / `Test.Bonus.Ausbau` (−1 = Zufall) erzwingen eine Karte; neue Prüfung `Bonus` in `TDAutotest.cpp` (offene Wahlen, Angebote, Gutschriften, Schild, Linie); Pläne `Bonus-Karten` (Level-Gutschrift, Festschreibung über Speichern/Laden, Fotos Bonusfenster und Kern-Menü, Gutschrift zahlt Turmlevel) und `Bonus-Kern-Schild` (Schild-Karte, Linien-Erkennung, Schild beim nächsten Wellenstart).

**Werte:** alle neuen Zahlen **vorläufig, Simulator-Abgleich offen** (`abgleich.py` nicht gelaufen, Projektregel 24.11.): `Bonus.Coupons.Basis` 60, `.JePhase` 20, `Bonus.Zweckfaktor` 1,5, `Bonus.Kern.Schild` 2000, `Bonus.Splitter` 3, `Bonus.Festplatten` 5, `Bonus.Linie.Schaden` 0,1, `Bonus.Linie.Max` 0,2, `Einsatz.Bonus.KernMax` 0,15.

**Warum:** Marius 02.12.2026, Entscheidungen 9 (drei Kategorien mit wechselnden Karten, Angebot festgeschrieben) und 10 (Coupon-Karte steigend 60 + 20 × Phase) zu `Notizen/Konzept-Livetest-Punkte-2026-12-02.md` Abschnitt 5; Nebenfunde 2 und 3 dort.

**Stand:** gebaut (Editor kompiliert), im Spiel nicht getestet. Nicht paketiert. Offen: Kontingent-Gutschrift, Splitter-, Linien- und Festplatten-Karte haben keinen eigenen Plan (mit `Test.Bonus.Ausbau` 1/2/3/4 im Plan `Bonus-Karten` nachstellbar); Koop mit zwei Instanzen nicht geprüft; alte Stände mit Kern-Bonusstufen bekommen je Stufe jetzt +15 % statt +10 %.

**Stand 02.12. nachmittags:** paketiert, **im Log belegt**: Pläne `Bonus-Karten` und `Bonus-Kern-Schild` bestanden (`Livetest0212`), Foto `Bonusfenster_DreiKarten` zeigt Coupons/Kern/Ausbau. Wartet auf Ingame-Test: Zahlen und Wahlgefühl; Simulator-Abgleich der Werte offen.

**Simulation 02.12. abends** (`sim_alle_modi.py`, Exit 3 wie bisher): Endlos Hart Median W76,5 statt W24, Endlos Normal W19 statt W20 (Band W20–W60), Albtraum W18,5 statt W17. Ursache im Modell: Steht der Kern beim Boss unter `EndlosBonusKernUnter`, nimmt das Modell die Kern-Karte, und die heilt jetzt voll. Auf Hart fällt der Kern öfter unter die Schwelle, deshalb läuft Hart länger als Normal. Ob das Spiel sich so verhält, zeigt erst der Abgleich (Spur S); keine Balance-Änderung ohne bestandenen Abgleich.

**Changelog EN:** After every boss wave you now pick from three cards – Coupons that grow with the phase (80 after wave 10, 140 after wave 40), a Core card (full heal and +15 % max HP, or a Core shield until the next boss) and an upgrade card that changes from boss to boss (level or quota credit worth 1.5× the Coupons, Power Shards, +10 % damage for your strongest turret line, or Hard Drives). The offer is fixed when the boss falls, reloading does not reroll it, and in co-op everyone sees the same cards. The bonus window now names the correct two Talent Points.

**Changelog DE:** Nach jeder Bosswelle wählst du aus drei Karten – Coupons, die mit der Phase wachsen (80 nach Welle 10, 140 nach Welle 40), eine Kern-Karte (voll heilen und +15 % Maximum oder ein Kern-Schild bis zum nächsten Boss) und eine Ausbau-Karte, die von Boss zu Boss wechselt (Level- oder Kontingent-Gutschrift über das 1,5-Fache, Energie-Splitter, +10 % Schaden für die stärkste Turmlinie oder Festplatten). Das Angebot steht fest, sobald der Boss fällt, Neuladen würfelt nicht neu, im Koop sehen alle dieselben Karten. Das Bonusfenster nennt jetzt richtig zwei Talentpunkte.
