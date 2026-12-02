---
titel: Akku ruht in der Bauphase, puffert nur Spitzen in der Welle
typ: balance
modi: einsatz, endlos
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Akku-Bauphase, Akku-Bauphase-Gegenprobe
experiment:
---

**Was:**
- **Regel:** Im Einsatz und im Endlos lädt der Akku (Energiespeicher des Spiels, `AFGBuildablePowerStorage`) in der Bauphase nicht und gibt nichts ab. In der Welle hat er seinen normalen Zustand: er lädt aus echtem Überschuss und puffert Spitzen. Modus Aus, Freies Spiel (auch mit Abwehr und Bohrung), nach „Einsatz beenden“ und mit freier Welt: Akku wie im Spiel.
- **Wie Laden verhindert wird** (`FTDStrom::PflegeAkkus`, `TDStrom.cpp`; aufgerufen in `UTDWaveSubsystem::Tick`, nur Server):
  - Jeder Akku trägt in seiner Strom-Komponente eine Batterie `UFGBatteryInfo` (`UFGPowerInfoComponent::GetBatteryInfo`, `FGPowerInfoComponent.h`). Deren Schalter `SetActive(false)` nimmt sie aus der Netzrechnung des Spiels (`UFGPowerCircuitGroup` ist Friend der Batterie und rechnet mit `mIsActive`); ein inaktiver Akku soll weder laden noch entladen.
  - Beim Übergang in die Bauphase merkt sich der Mod je Akku den Zustand des Spiels (`IsActive`) und die Ladung, schaltet ihn ab und wiederholt das alle `Strom.Akku.Takt` s (0,5) – für neu gebaute Akkus und falls das Spiel ihn über den Produktionszustand des Speichers (Start der Produktion, Netzumbau) wieder einschaltet (gezählt: „vom Spiel wieder eingeschaltet“).
  - Sicherheitsnetz: Steigt die Ladung in der Bauphase trotzdem über den Merker, setzt der Mod sie zurück und zählt es („Laden N Mal gekappt“, Ziel 0). Liegt der Zähler über 0, hält `SetActive` nicht, und das Laden wurde nur gekappt – dann Ursache suchen (Rückfall laut Konzept: Kapazität 2 MWh, Option B).
  - **Entladen in der Welle:** Beim Wellenstart (sofort beim Wechsel von `mLauf`) bekommt jeder Akku seinen gemerkten Zustand zurück (`SetActive(bVorher)`), der Merker wird geleert. Damit gilt in der Welle die Regel des Spiels: Entladen ohne Grenze, Laden bis 100 MW aus Überschuss.
  - Der Zustand `mIsActive` steht nicht im Spielstand: nach dem Laden in der Bauphase schaltet der Takt den Akku innerhalb von 0,5 s ab.
- **Schalter** `Strom.AkkuNurInWelle` (1; 0 = Gegenprobe, Akku wie im Spiel), Takt `Strom.Akku.Takt` (0,5 s) in `TDBalance.cpp`.
- **Beleg im Log:** `Akku: ruht in der Bauphase - N Akkus, A aktiv, Ladung X MWh (… umgestellt, … vom Spiel wieder eingeschaltet, Laden … Mal gekappt; gesamt eingeschaltet …, gekappt …)` bzw. `Akku: im Netz - …` beim Wellenstart.
- **Erklärung für Spieler:** AWESOME-Shop-Posten und Kern-Laden „Akku“ bekommen den Satz „ruht in der Bauphase …“ (`FTDStrom::ErgaenzeBeschreibungen`, `LadenText`); die Beschreibung des Spielgebäudes bleibt unverändert (gilt auch außerhalb des Einsatzes). Die Strombilanz (Zettel `2026-12-02_strombedarf-welle.md`) rechnet den Akku mit seiner Ladung über die Wellendauer.
- **Autotest:** neue Prüfung `AkkuStand` in `TDAutotest.cpp` (`setze` MWh, `merke`, `ladung` gleich/mehr/weniger, `aktiv`, `min`); Pläne `Akku-Bauphase` (Bauphase: inaktiv, Ladung fest bei 45 MW Überschuss; Welle: aktiv, entlädt bei ladender Teslaspule; danach wieder fest) und `Akku-Bauphase-Gegenprobe` (Schalter 0: lädt in der Bauphase).

**Warum:** Marius 02.12.2026, Entscheidung 11 zu `Notizen/Konzept-Livetest-Punkte-2026-12-02.md` (Abschnitt 5.4–5.6, Option A): In der Bauphase ohne Uhr lud der Akku umsonst voll und gab alles in der Welle ab (100 MWh in einer W30-Welle ≈ 4000 MW, ersetzt rund 53 Kohlekraftwerke) und unterlief den Stromzweig vom 23.11.

**Simulation:** nicht nötig für die Prüfstraße, aber **Lücke**: Der Simulator kennt den Akku gar nicht (kein Treffer für Akku/PowerStorage/Battery in `Tools/Simulator`), vor und nach dieser Änderung. Er rechnete also nie mit dem Bauphasen-Akku; Balance-Aussagen zum Akku brauchen ein eigenes Modell (Konzept 5.7).

**Stand:** gebaut (Editor kompiliert), im Spiel nicht getestet. Ungeprüft: ob die Netzrechnung des Spiels `SetActive(false)` in beide Richtungen beachtet (kein Laden **und** kein Entladen) und ob das Spiel die Batterie zwischen zwei Takten selbst wieder einschaltet – beides zeigen die Zähler in der Logzeile „Akku: …“ und der Plan `Akku-Bauphase`. Ob die Anzeige im Akku-Fenster des Spiels in der Bauphase „Leerlauf“ zeigt, ist offen. Nicht paketiert.

**Stand 02.12. nachmittags:** paketiert. Der Plan `Akku-Bauphase` fand zwei Fehler, beide behoben: (1) ein frisch gebauter Akku war beim Einschlafen noch nicht aktiv, der Mod stellte beim Wellenstart diesen Stand wieder her → in der Welle aus, Sicherung 14-mal. Jetzt `SetActive(bVorher || IsProducing())`. (2) Am Wellenende ging der Akku 24 ms nach dem Ende in Ruhe, während die Teslaspule ihren letzten Schuss noch mit 125 MW lud → Sicherung. Jetzt deckt ein entladender Akku die laufende Spitze noch zu Ende, höchstens `Strom.Akku.Nachlauf` s (10, Zähler „Nachlauf nach Wellenende“ in der Logzeile). Ohne Akku in der Welt steht keine Akku-Zeile mehr im Log. **Im Log belegt** (Nachlauf `Livetest0212c`, 15:39): Bauphase inaktiv mit fester Ladung, Welle aktiv und entlädt 65 MW gegen die Teslaspule, danach wieder Ruhe, keine Sicherung. **Ungeklärt:** `Akku-Bauphase-Gegenprobe` (Schalter 0) bleibt rot – auch ohne Regel lädt der Akku im Prüfstand-Aufbau nicht (aktiv, Laden bis 100 MW erlaubt, Netz 60 MW Kapazität bei 15 MW Verbrauch, Akku-Eingang 0 MW; zweimal gemessen), einmal mit Sicherung ohne erkennbare Ursache. Damit ist nicht belegt, dass die Regel ein Laden verhindert, das sonst stattfände. Wartet auf Ingame-Test: Akku in Marius' Fabrik – Ladung in der Bauphase fest, in der Welle Entladung. `AkkuStand` schreibt jetzt Netzwerte und Ladeleistung mit.

**Changelog EN:** Balance: in operations and Endless the Power Storage rests while building (no charging, no discharging) and only buffers peaks during waves – power plants have to carry the wave's average load.

**Changelog DE:** Balance: Im Einsatz und im Endlos ruht der Akku in der Bauphase (kein Laden, kein Entladen) und puffert nur Spitzen in der Welle – die Kraftwerke müssen den Mittelwert der Welle tragen.
