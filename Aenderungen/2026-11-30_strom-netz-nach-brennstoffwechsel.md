---
titel: Mehr Strom durch besseren Brennstoff kommt sofort im Netz an
typ: behoben
modi: einsatz, endlos, abwehr
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Strom-Wechsel, Energie
experiment:
---

**Was:** Wechselt ein Kraftwerk den Brennstoff (z. B. Kohle → Kompaktkohle), setzt der Mod die neue Leistung (Stromzweig, `TDStrom.cpp`). Bisher nur am Kraftwerk (`mPowerProduction`, das zeigt das Maschinenfenster), nicht an seiner Strom-Komponente, mit der das Netz rechnet. Das Spiel setzt die nur beim Start der Produktion – deshalb kam die höhere Leistung erst nach Ab- und Anstecken der Leitung an. Jetzt zieht der Mod die Kapazität im Netz sofort nach (`SetDynamicProductionCapacity` bzw. `SetBaseProduction`, je nachdem, was das Kraftwerk nutzt). Logzeile „Strom: Netz-Kapazitaet … alt -> neu MW“.
- Selbsttest: neue Prüfung `StromNetz` (Fenster gegen Netz je laufendem Kraftwerk), Plan `Strom-Wechsel` (echter Biomasse- und Kohlestrom, Leistung im laufenden Betrieb ändern). Der Plan `Energie` maß nur den Fensterwert und blieb deshalb grün.

**Warum:** Live-Test zu zweit (27./28.11.2026): „Kraftwerk mit neuer Kohle zeigt 100 MW, im Netz kommt erst nach Ab- und Anstecken der Leitung mehr an.“ Marius 30.11. (Auswahl): Blocker für 0.14.

**Stand:** gebaut und im Spiel gelaufen (30.11.2026, Bericht `Testberichte/2026-11-30_0923_Blocker-0130.md`): Kohlekraftwerk mit nachgestelltem Start 75/75 MW (Fenster/Netz), Leistung im Betrieb auf 100 → Netz 100 („Netz-Kapazitaet … 75 -> 100 MW (dynamisch)“), zurück 75/75. `Energie` grün. **Nicht nachgewiesen:** der echte Brennstoffwechsel an einem Netz mit Verbrauchern – der Aufbau wie Fabrik-S2 scheitert derzeit am instabilen Boden um den Kern (Fund im Fahrplan). Das sieht Marius in G4.

**Changelog EN:** Fixed: when a power plant switches to a better fuel, the extra power now reaches the grid right away (before, you had to reconnect the power line).

**Changelog DE:** Behoben: Wechselt ein Kraftwerk auf besseren Brennstoff, kommt die höhere Leistung sofort im Netz an (bisher erst nach Umstecken der Leitung).
