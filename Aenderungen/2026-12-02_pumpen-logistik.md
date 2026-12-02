---
titel: Pipeline-Pumpen Mk1/Mk2 freigeschaltet – kostenlos, ohne Kontingent, ohne Strom, im Ring erlaubt
typ: neu
modi: einsatz, endlos
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Pumpen, Pumpen-ModusAus
experiment:
---

**Was:**
- **Freischaltung** (`Scripts/create_research.py`): Pipeline-Pumpe Mk1 (`Recipe_PipelinePump`, 20 m Förderhöhe) mit dem Knoten **Kohlekraftwerk** (W3, dort kommen auch die Rohre her), Mk2 (`Recipe_PipelinePumpMK2`, 50 m) mit dem Knoten **Raffinerie** (W15). Knotentexte nennen die Pumpen („kostenlos, ohne Strom“), Englisch in `uebersetzung_en.json`.
- **Logistik** (`TDEinsatz.cpp`, `UTDEinsatzSubsystem::IstLogistik`): erfasst jetzt `AFGBuildablePipelineAttachment`, die gemeinsame Basisklasse von Kreuzung, Pumpe und Ventil. Folgen über die vorhandenen Regeln: Baurezept ohne Zutaten (`Kostenlos` → `AktualisiereGratisRezepte`), kein Fabrikgebäude (`IstFabrikgebaeude`), also im 60-m-Ring „instabiler Boden“ baubar, keine Sperrfläche im Gegnernetz (`TDBauSperren.cpp`). Ein Kontingent hatten Pumpen nie (`Schluessel` gibt für sie nichts zurück).
- **Ohne Strom** (`TDEinsatz.cpp`, `TDPumpenOhneStrom` / `TDPumpenStromZurueck`): Ansatz ohne Hook. Das Spiel entscheidet über `AFGBuildableFactory::RunsOnPower()` = `mPowerConsumption > 0` (Header `FGBuildableFactory.h`). Das Ventil ist dieselbe Klasse `AFGBuildablePipelinePump` mit `mPowerConsumption` 0 und arbeitet ohne Anschluss (Spieldaten `de.json`). Der Mod setzt deshalb im Einsatz und im Endlos `mPowerConsumption` per Reflexion auf 0, am CDO von `Build_PipelinePump_C` und `Build_PipelinePumpMK2_C` (neue Pumpen) und an jeder vorhandenen Pumpe (der Instanzwert steht nicht im Spielstand und kommt beim Laden vom CDO), dazu `SetTargetConsumption(0)` am Strom-Info, falls schon verbunden. Das läuft in `AktualisiereGratisRezepte` mit (Start, Laden, Takt, beim Mitspieler über `TDSpiegel`). Originalwerte (4 bzw. 8 MW) merkt sich der Prozess wie die Gratis-Rezepte; `StelleRezepteWiederHer` (Modus Aus, Einsatz-Ende, Weltwechsel) stellt CDO und Pumpen zurück. Logzeilen `Einsatz: Pipeline-Pumpen ohne Strom - …` und `Einsatz: Strombedarf von … Pumpenklassen und … Pumpen wiederhergestellt`. Verworfen: Hook auf `Factory_HasPower` (heißer Pfad aller Maschinen, die Pumpe stünde weiter mit 4/8 MW im Netz).
- **Autotest:** neue Prüfungen `Pumpen` (Kosten, Strombedarf von Klasse und Pumpen in der Welt, Logistik, Kontingent; `erwartet` false = Spielregel) in `TDAutotest.cpp`; Pläne `Pumpen` (Freischaltung, `Bausperre` 40 m ohne Sperre, Logzeile) und `Pumpen-ModusAus` (Rückstellung).

**Warum:** Marius 02.12.2026, Entscheidung 3 zu `Notizen/Konzept-Livetest-Punkte-2026-12-02.md` (Option P1, „kostenlos und ohne Stromverbrauch“). Öl liegt 0,8–2,4 km vom Kern (23.11., Option D), Wasser für die Kohle muss schon ab W3 über Höhen; Pumpen sind Teil der Leitung und folgen „Logistik ist frei“ (Spielregeln §4).

**Stand:** gebaut (Editor kompiliert), im Spiel nicht getestet. Ungeprüft und im Spiel nachzuweisen: dass eine Pumpe ohne Strombedarf auch wirklich fördert. Die Annahme stützt sich darauf, dass das Spiel ohne `RunsOnPower()` „hat Strom“ meldet (so arbeitet das Ventil); der Code dazu liegt nur als Binärdatei vor. Der Plan `Pumpen` baut keine Pumpe an eine Leitung (Handtest oder Prüfstand mit Pumpe nötig). Nicht paketiert.

**Stand 02.12. nachmittags:** paketiert, **im Log belegt**: Pläne `Pumpen` und `Pumpen-ModusAus` bestanden (`Livetest0212`). Wartet auf Ingame-Test: dass eine Pumpe ohne Strom an einer Leitung wirklich fördert (kein Plan baut eine Pumpe an eine Leitung).

**Changelog EN:** New: Pipeline Pump Mk.1 unlocks with the Coal-Powered Generator, Mk.2 with the Refinery. Like pipes they are free, need no quota and no power, and can be built near the Core.

**Changelog DE:** Neu: Pipeline-Pumpe Mk1 kommt mit dem Kohlekraftwerk, Mk2 mit der Raffinerie. Wie Rohre sind sie kostenlos, brauchen kein Kontingent und keinen Strom und dürfen nah am Kern stehen.
