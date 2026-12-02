---
titel: Munitionsketten - eine Datentabelle für Turmfenster, MAM-Karten und Handbuch; Turmfenster mit Bandstufe, Flüssigkeit und letzter Welle
typ: neu
modi: alle
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Munitionsketten
experiment:
---

**Was:**
- **Generator** `Tests/erzeuge_munitionsketten.py`: je Turm und Munition (Bolzen, Gewehr, Nobelisk, Flammenwerfer; 18 Zeilen) Verbrauch bei Dauerfeuer auf Level 1 (Stück bzw. m³/min, `Munition.SchussJeItem.*` aus `TDBalance.cpp`, Turmrezepte aus der Simulator-Tabelle `MUNITION`), Maschinen je Turm bis zum Rohstoff und Rohstoffe je Turm (Rezepte `strategien.REZEPTE`, Armierungsbolzen über das FICSIT-Notrezept Rohbolzen aus `create_einsatz_recipes.py`), Schaden je Schuss bzw. pro Sekunde (`Munition.<Art>.Schaden`/`SchadenProSekunde`) und Rohstoff je Schuss gegen die Grundmunition des Turms. Nur Balance-Werte und Rezepte, keine Simulator-Schätzungen (Feueranteil). Schreibt:
  - `Source/FicsitTD/Private/TDMunitionsketten.inl` (Turmfenster),
  - `Scripts/munitionsketten.json` (MAM-Karte) und die englischen Kartentexte in `Scripts/uebersetzung_en.json` (danach `erzeuge_uebersetzung.py` → `TDTexteEn.inl`),
  - Handbuch `docs/index.html` (Abschnitt Türme, Tabelle „Munitionsketten je Turm“ Deutsch/Englisch) und `Doku/Spielregeln.md` (§ 6, „Munitionsketten je Turm“), jeweils zwischen `<!-- KETTEN-ANFANG -->` und `<!-- KETTEN-ENDE -->`.
  - Läuft in `pruefe_mod.py` (vor jedem Build); `--pruefe` in `pruefe_konsistenz.py` (neue Prüfung: Fehler, wenn eine Ausgabe nicht mehr zu Balance und Rezepten passt).
- **Turmfenster** (`ATDTurretBase::Kennwerte`):
  - Verbrauchszeile auch beim **Flammenwerfer**: „6,0 m³/min bei Dauerfeuer · Rohr Mk1 (300 m³/min) trägt 50 Türme“ (Rohr Mk2 600 m³/min, sobald erforscht).
  - **Höchste erforschte Bandstufe** statt fest Mk1 (Band Mk1–6: 60/120/270/480/780/1200 pro Minute, `TraegerStufe` über `AFGRecipeManager`).
  - Neue Zeile **„Kette je Turm“**: Maschinen und Rohstoffe aus der Tabelle, auf den echten Verbrauch (Level, Takt, Übertakten) umgerechnet.
  - Neue Zeile **„Letzte Welle“** (Marius, Entscheidung 5): tatsächlich verbrauchte Menge der letzten Welle (Zyklen × Menge je Zyklus, Stück bzw. m³), pro Minute und Sekunden mit Ziel ohne Munition (`MerkeLetzteWelle` am Wellenende, `TDWaveSubsystem.cpp`), Logzeile `Letzte Welle <Turm> ...`. Koop: Messung im `FTDNetzTurm`. Nicht im Spielstand – nach dem Laden erst ab der nächsten Welle.
- **MAM-Karten** (`Scripts/create_research.py`, `herstellungs_karten`): je Munitionsrezept eines Knotens eine Karte „Kette je Turm: <Munition>“ mit Verbrauch, Maschinen, Rohstoffen, Nutzen (Schaden gegen die Grundmunition) und Kosten (Rohstoff je Schuss). Forschungs-Assets mit dem vorhandenen Skript neu erzeugt (17 Karten an 17 Knoten; `TDForschungListe/Voraussetzungen/Info.inl` unverändert; Sicherung der alten Assets unter `E:\Modding\Backup\Research_vor_Ketten_1202`).
- **Selbsttest:** `ATDTurretBase::TestWert` kennt `VerbrauchMin`, `TuermeJeBand`, `KettenFaktor`, `LetzteWelle`, `LetzteMenge`, `LinienFaktor`; Plan `Munitionsketten` (Bolzenturm 12,5/min, Band Mk2 → 9,6 Türme, Flammenwerfer 6 m³/min, Rohr Mk1 → 50 Türme, Tabelle = Turmfenster auf Level 1, Messung nach Welle 1, Fotos der Turmfenster, Knöpfe im Bild).

**Warum:** Marius 02.12.2026, Entscheidungen 4 (eine Datentabelle für Turmfenster, MAM-Karten und Handbuch) und 5 (Turmfenster zusätzlich „letzte Welle gemessen“) zu `Notizen/Konzept-Livetest-Punkte-2026-12-02.md` Abschnitt 2; Nebenfund 5 dort (Flammenwerfer ohne Verbrauchszeile, immer Band Mk1).

**Stand:** gebaut (Editor kompiliert), im Spiel nicht getestet. Nicht paketiert. Offen: Die Verbrauchswerte je Munition stammen aus der Simulator-Tabelle `MUNITION` (dort aus den Turmrezepten abgeleitet); der Plan prüft sie nur für Armierungsbolzen und Treibstoff gegen das Spiel. Die Kartentexte nennen beim Flammenwerfer „Bandstufe“ (gemeint: Rohrstufe). Dass das Turmfenster auf 16:9 mit den zwei neuen Zeilen noch passt, zeigt `Turmfenster-Eng`/`KnoepfeImBild` erst im Spiel.

**Stand 02.12. nachmittags:** paketiert, **im Log belegt**: Plan `Munitionsketten` bestanden (`Livetest0212`), Fotos Turmfenster Bolzen/Flamme/Letzte Welle. Wartet auf Ingame-Test: Lesbarkeit im Turmfenster.

**Changelog EN:** Transparency: the turret window now shows consumption for the Flamethrower too (m³/min and how many turrets a pipe feeds), uses your best researched belt instead of Mk.1, lists the chain per turret (machines and raw resources) and what the last wave really used. MAM nodes with ammo have a "Chain per turret" card with cost and benefit per shot, and the manual has a table of all ammo chains.

**Changelog DE:** Transparenz: Das Turmfenster zeigt den Verbrauch jetzt auch beim Flammenwerfer (m³/min und wie viele Türme ein Rohr versorgt), rechnet mit deiner besten erforschten Bandstufe statt Mk1, nennt die Kette je Turm (Maschinen und Rohstoffe) und was die letzte Welle wirklich verbraucht hat. MAM-Knoten mit Munition haben eine Karte „Kette je Turm“ mit Kosten und Nutzen je Schuss, und das Handbuch hat eine Tabelle aller Munitionsketten.
