---
titel: Strombedarf in der Welle sichtbar, Strombilanz je Netz beim Wellenstart
typ: neu
modi: einsatz, endlos, abwehr
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Strom-Bilanz, Strom-Bilanz-Gegenprobe
experiment:
---

**Was:**
- **Welche Bauten:** Alle Abwehr-Bauten (`ATDTurretBase`: Türme, Elektrozaun, Teslaspule, Störfeld, Lockfeuer, Ölschlick, Drohnenplatz, Himmelsturm, Singularität) ziehen ihren Strom beim Produzieren, und produziert wird nur mit Ziel/Arbeit (`BereitZumProduzieren`) – also in der Welle. Ausnahmen mit Dauerbetrieb: Funkmast und Schildgenerator (`BereitZumProduzieren` immer, neue virtuelle Methode `ATDTurretBase::StromNurInWelle()` = false in `TDBautenErweitert.h`). Teslaspule: 15 MW Grundlast, 125 MW beim Aufladen. Das Tor (`TDGate`, dauernd 2 MW) ist keine Turm-Baute und zählt zur Fabriklast.
- **Am Bau** (`TDStrom.cpp`, neu `FTDStrom::Bedarf`, `BedarfText`, `BedarfKurz`, `LadenText`):
  - Turmfenster, Zeile „Strom“: „ja · 2 MW nur in der Welle, Bauphase 0 MW“ bzw. „… dauernd“ (mit Übertakten und Akkubank; `TDTurretBase.cpp` Kennwerte).
  - Baumenü und AWESOME-Shop: Die Beschreibung der Baute (CDO `AFGBuildable::mDescription` und `Desc_*::mDescription`) und des Shop-Postens (`UFGSchematic::mDescription`) bekommt eine Zeile „Strombedarf: …“ / „Power demand: …“ (`FTDStrom::ErgaenzeBeschreibungen`, in `TDWorldModule.cpp` je Welt: erst entfernen, dann `TDSprache::UebersetzeAssets`, dann neu anhängen – die Übersetzungstabelle braucht die Asset-Texte unverändert). Ein Hinweis im Hologramm selbst ist nicht dazugekommen: Hologramm-Texte gibt es im Mod nur als Bausperre (Disqualifier), die würde den Bau verhindern.
  - Kern-Laden: unter dem Preis „Strom in der Welle: 2 MW (Bauphase 0 MW)“ (`TDKernTerminal.cpp`); dafür neu `UTDEinsatzSubsystem::BauKlasseFuer` (Laden-Schlüssel → Gebäudeklasse und Beschreibung).
- **Bilanz je Netz** (`UTDWaveSubsystem::PruefeStrombilanz`, `FTDStrom::Bilanz`): Spitze = Bedarf aller Abwehr-Bauten beim Arbeiten (ohne Standby) + übriger Verbrauch des Netzes jetzt (Statistik des Spiels minus Abwehr-Bauten = Fabrik) gegen Angebot = Kraftwerke mit Brennstoff (`GetPowerProductionCapacity`, Brennstoff-Kraftwerke nur mit Brennstoff) + Akku-Abgabe (gespeicherte MWh × 3600 / Wellendauer, Wellendauer = `Strom.Bilanz.DauerGrund` 50 + `Strom.Bilanz.DauerJeWelle` 1,34 × Welle).
  - Wann: mit der Versorgungsprüfung (`PruefeVersorgung`: Einsatz beim Wellenstart, Endlos bei der 60-s-Marke) und mit der frühen Frontprüfung in der Bauphase (einmal je Bauphase).
  - Beleg: Logzeile je Netz `Strombilanz W<n> (<Anlass>): Netz <id>: Spitze … (Abwehr … [Teslaspule x2 250 MW, …], Fabrik …), Kraftwerke … (<Zahl>), Akku … MWh = … MW bei … s Welle -> reicht, Reserve … MW | FEHLT … MW`.
  - Fehlt mehr als `Strom.Bilanz.Toleranz` (1 MW): Chat-Warnung über `Ansage` (DE/EN über `TD_ZWEI`) mit den größten Verbrauchern, Spitze, Abwehr/Fabrik, Kraftwerken, Akku und Fehlbetrag. Kein Spam: je Welle und Netz einmal, erneut nur bei geändertem Fehlbetrag (5-MW-Stufen, `mStromGemeldet`, je Lauf zurückgesetzt).
  - Schalter `Strom.Bilanz.Aktiv`.
- **Autotest:** Pläne `Strom-Bilanz` (2 Teslaspulen + 2 Zäune an 60 MW: FEHLT, genau eine Warnung) und `Strom-Bilanz-Gegenprobe` (2 Bolzentürme + 2 Zäune: reicht, keine Warnung). Neue Schritt-Option `"fabrikListe": true` für `baue` (Spielgebäude für `netz`).

**Warum:** Marius 02.12.2026, Entscheidung 6 zu `Notizen/Konzept-Livetest-Punkte-2026-12-02.md` (Abschnitt 3, Option 3A + 3B): Bedarf am Bau (Fenster, Hologramm/Baumenü, Shop) und Bilanz beim Wellenstart. Vorher meldete die Versorgung „alle haben Strom“, die Sicherung flog erst in der Welle.

**Simulation:** nicht nötig – reine Anzeige und Warnung, keine Spielwerte geändert. Der Simulator rechnet Strom ohnehin nicht je Netz.

**Stand:** gebaut (Editor kompiliert), im Spiel nicht getestet. Offen/ungeprüft: ob die Statistik des Spiels (`FPowerCircuitStats::PowerConsumed`) in der Bauphase zeitnah ist (Statistik-Takt des Spiels); ob das Baumenü die ergänzte Beschreibung zeigt (Gebäude-Beschreibungen kommen aus der Baute, wenn `mUseDisplayNameAndDescription` aus ist – beide Felder werden gesetzt); Netznamen im Chat sind die größten Verbraucher (die Netz-Nummer des Spiels steht nur im Log). Die Warnung kommt im Chat; ein eigenes HUD-Feld gibt es nicht. Nicht paketiert.

**Stand 02.12. nachmittags:** paketiert, **im Log belegt**: `Strom-Bilanz-Gegenprobe` bestanden (`Livetest0212`), `Strom-Bilanz` bestanden im Nachlauf `Livetest0212b`. Planänderung: 1 statt 2 Teslaspulen – 2 × 15 MW Grundlast lösten die Sicherung schon in der Bauphase aus, solange erst einer der zwei Brenner lief (Kapazität 30 MW, Lauf 15:06). Das gilt im Spiel genauso; der Mod ändert daran nichts.

**Changelog EN:** Turret window, build menu and shop now show the power a defense building draws during waves; at wave start the Core checks every power grid (peak of the wave against power plants and Power Storage) and warns in chat with the missing MW before the fuse trips.

**Changelog DE:** Turmfenster, Baumenü und Laden zeigen jetzt den Strombedarf der Abwehr-Bauten in der Welle; beim Wellenstart prüft der Kern jedes Stromnetz (Spitze der Welle gegen Kraftwerke und Akkus) und warnt im Chat mit den fehlenden MW, bevor die Sicherung fliegt.
