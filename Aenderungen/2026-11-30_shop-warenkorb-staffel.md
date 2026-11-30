---
titel: Warenkorb im Shop zeigt den Staffelpreis, Turmlevel bei schnellem Klicken geprüft
typ: behoben
modi: einsatz, endlos
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Shop, Turmlevel-Klicks
experiment:
---

**Was:**
- **Shop-Warenkorb:** Legt man mehrere Stück desselben Mod-Postens in den Warenkorb, rechnet das Spiel jetzt die Preisstaffel mit (Hook auf `AFGResourceSinkSubsystem::GetCostOfSchematics`). Bisher zeigte der Korb Stück × aktuellen Preis; abgezogen wurde nach dem Kauf schon richtig die Staffel, die Coupons „sprangen“ aber erst danach. Auch die Prüfung „genug Coupons?“ des Spiels rechnet so.
- Der Ausgleich nach dem Kauf ist jetzt **gemessen**: Coupons vor dem Kauf minus Staffel-Summe minus Spiel-Artikel ist der Sollstand; zu viel oder zu wenig gleicht der Mod aus. Logzeile „Shop: Kauf … Spiel X + Staffel Y = Z Coupons (Coupons A -> B, stimmt)“. Damit zieht der Mod nicht doppelt ab, falls das Spiel den neuen Korbpreis schon selbst nimmt.
- **Turmlevel:** Der gemeldete Exploit „schnelles Klicken wertet trotz Sperre auf“ ließ sich im Code nicht finden (der Server prüft jeden Klick neu, `ATDTurretBase::LevelSperre`). Neue Prüfung `LevelKlicks` im Selbsttest: zehn Klicks im selben Bild über den Fernruf wie das Turmfenster, Plan `Turmlevel-Klicks`.

**Warum:** Live-Test zu zweit (27./28.11.2026). Marius 30.11.: „Der Exploit ist kein richtiger, da die Gutscheine korrekt abgezogen werden, aber die Ansicht ist falsch: die Coupons erhöhen sich nicht, wenn man Artikel in den Warenkorb tut, sondern erst später.“ Ein Log vom Laptop gibt es nicht.

**Grenzen:** Ob das Fenster des Shops seine Summe wirklich über `GetCostOfSchematics` holt, zeigt erst der Blick ins Fenster (Marius). Der Preis je Zeile im Korb bleibt der aktuelle Einzelpreis. Beim Mitspieler im Koop rechnet der Korb mit dem Kaufzähler, den sein Rechner kennt.

**Stand:** gebaut und im Spiel gelaufen (30.11.2026, Berichte `Testberichte/2026-11-30_0830_Shop-Level.md`, `2026-11-30_0833_Shop.md`). `ShopKorb`: 2 × Bolzenturm zeigt 14, ohne Staffel 12. Kauf: „Spiel 14 + Staffel 0 = 14 Coupons (Coupons 231 -> 217, stimmt)“ – **das Spiel nimmt beim Kauf selbst den neuen Korbpreis**; die alte, angenommene Nachbuchung hätte doppelt abgezogen, der gemessene Ausgleich ist deshalb nötig. `Turmlevel-Klicks`: zehn Klicks heben Gewehr- und Bolzenturm nur bis zum erforschten Level (2 → 3 bei Turmfertigung II, 3 → 4 nach III), danach greift die Sperre. Ein Exploit ließ sich nicht nachstellen. **Nicht geprüft:** der Blick ins Shop-Fenster (Marius) und das Turmfenster beim Mitspieler.

**Changelog EN:** Fixed: the AWESOME Shop cart now shows the rising price when you add several of the same item (the coupons were already charged correctly).

**Changelog DE:** Behoben: Der Warenkorb im AWESOME-Shop zeigt den steigenden Preis, wenn man mehrere Stück desselben Artikels hineinlegt (abgezogen wurde schon vorher richtig).
