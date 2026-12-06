---
titel: Karten – Forschung, Laden und Turmtakt für den Karten-Modus
typ: neu
modi: karten
sichtbar: ja
doku: ja
simulation: nein
tests: Karte-Forschung
experiment:
---

**Was:** Fahrplan 0.15, Schritt K7, nach `Notizen/Konzept-Karten-Forschung-2026-12-03.md`. Auf einer Karte (Spielmodus 4) gilt:

- **11 Knoten gesperrt:** Verstärkte Mauern, Stachelmauern, Tor, Lockfeuer, Funkmast, Schildgenerator, Störfeld, Reparatur- und Kampfdrohnen, Elektrozaun und Ölschlick sind auf Karten gesperrt. Sie bleiben im MAM grau sichtbar, mit dem Grund „auf Karten gesperrt“ im Titel und im Kern-Menü (neuer Zustand `ModusGesperrt`). Gesperrt wird an drei Stellen: im Zustand (`TDForschung::Zustand`), in der MAM-Abhängigkeit (`UTDWellenAbhaengigkeit`) und im Hook `CanResearchBeInitiated` als Sicherheitsnetz.
- **4 Ersatzknoten im Baum Festung**, nur auf Karten erforschbar; in den anderen Modi „nur auf Karten“:
  - **Leitsender** (4 Festplatten, ab Welle 12): Alle Türme bekommen +10 % Reichweite (`Karte.Leitsender.Reichweite`).
  - **Turmtakt I** (6, ab Welle 15, braucht Turmfertigung II): Schalter „Turmtakt“ im Turmfenster unter „Übersteuern“. Eingeschaltet gilt +25 % Feuerrate bei doppeltem Strombedarf beim Feuern (`Karte.Turmtakt.Takt1`, `Strom1`). Er gilt je Turm, wird gespeichert und lässt sich jederzeit umschalten. Turmtakt und Übersteuern multiplizieren sich.
  - **Turmtakt II** (8, ab Welle 30, braucht Turmtakt I und das Treibstoffkraftwerk): zweite Stufe, +50 % bei dreifachem Strom (`Takt2`, `Strom2`). Der Schalter schaltet reihum aus → I → II → aus.
  - **Serienfertigung** (4, ab Welle 10, braucht Turmfertigung II): Die Grundpreise der Turmkontingente (Bolzen, Gewehr, Tesla, Himmel, Flamme, Nobelisk, Singularität) sinken um 25 % (`Karte.Serienfertigung.Rabatt`). Aufschlag und Kaufzähler bleiben.
- **Laden:** Den Abschnitt Verteidigung (Mauer, Tor, Lockfeuer, Ölschlick, Elektrozaun, Funkmast, Schildgenerator, Störfeld, Drohnenplatz) gibt es auf Karten nicht: nicht im Kern-Menü, nicht im AWESOME-Shop. Ein Kauf über Fernruf oder einen alten Warenkorb wird abgelehnt. Auf Karten gibt es keine Startmauern.
- Die Teslaspule rechnet den Turmtakt in ihren eigenen Ladestrom ein (Balance `Tuerme.Teslaspule.Ladeverbrauch`).
- Koop: Die gewählte Turmtakt-Stufe läuft über den Netz-Eintrag des Turms (`FTDNetzTurm.Turmtakt`), umgeschaltet wird über den Fernruf (`Server_TurmTakt`).
- Neu für Tests: `/td turmtakt` schaltet alle Türme eine Stufe weiter. Neue `TurmWert`-Werte: `Reichweite`, `Turmtakt`, `TurmtaktWunsch`, `TurmtaktErforscht`, `TurmtaktStrom`. Neue `Spiegel`-Felder: `LadenPreis`, `LadenSichtbar`, `LadenKauf`.

**Startwerte:** Alle Zahlen (10 %, 25/50 %, 2-/3-facher Strom, 25 % Rabatt, Preise 4/6/8/4, Wellen 12/15/30/10) stammen aus dem Konzept. Abgeglichen werden sie erst mit dem Karten-Simulator (K8, nach bestandenem `abgleich.py`). Die Bedarfslücke (22 von 58 Festplatten kommen zurück) ist dort offen.

**Warum:** Konzept-Karten-Forschung, Entscheidungen F1 bis F4 (Marius 03.12.); Fahrplan-0.15 K7.

**Tests:**
- `Karte-Forschung` (neu, Paket `Karten-Modus`): Die 11 Knoten sind `ModusGesperrt`; der Funkmast ist im MAM grau und der Hook verweigert ihn. Der Leitsender ist nur „zu früh“ und mit Freigabewelle 1 frei. Mauer, Funkmast und Tor fehlen im Shop, der Mauerkauf wird abgelehnt, es gibt keine Startmauern. Serienfertigung: Gewehrturm 8 → 6 Coupons. Leitsender: Bolzenturm 45 → 49,5 m. Turmtakt I: Takt 1,25, Strom 2, der nächste Klick schaltet aus. Turmtakt II: Takt 1,5, Strom 3, danach aus. Foto des Turmfensters.

**Ergebnis 06.12.:**
- Build grün, `pruefe_mod.py` 0 Fehler, `pruefe_konsistenz --stufe schnell` 0 Fehler.
- `sim_alle_modi` Exit 3 wie vorher (Abgleich vom 04.12. nicht bestanden, Bandverletzungen unverändert). Keine Balance-Werte aus dem Simulator, der Karten-Modus ist dort noch nicht abgebildet (K8).
- `Karte-Forschung` (`Testberichte/2026-12-06_0720_Karte-Forschung.md`): **64/64 grün**, 104 s. Das Foto zeigt den Schalter „Turmtakt II: +50 % Feuerrate, 3-facher Strom“ in der Turmsteuerung, 24 MW Bedarf und 1,2 Schuss/s (1,2 s Zyklus × 1,5).
- Behoben nach dem Foto: Das Turmfenster rundete die Reichweite auf ganze Meter (49,5 → „50 m“). Jetzt zeigt es eine Nachkommastelle. Zweiter Lauf nach dem Neubau (`2026-12-06_0725`): 64/64 grün, das Foto zeigt „49.5 m“.

**Offen:**
- Simulator und Prüfstand für Karten (K8): Ersatzknoten im Karten-Modus des Simulators, Turmtakt beim Tesla (125 MW beim Aufladen), Takt-Maximum mit Übersteuern.
- Koop-Test mit zwei Instanzen (K11).

**Changelog EN:** Maps: walls and support buildings are locked in research and the shop; new map-only research Guidance Beacon (+10% range), Turret Clock I/II (switch in the turret window: more fire rate for more power) and Mass Production (cheaper turret quotas).

**Changelog DE:** Karten: Mauern und Stützbauten sind in Forschung und Laden gesperrt; neue Forschung nur für Karten: Leitsender (+10 % Reichweite), Turmtakt I/II (Schalter im Turmfenster: mehr Feuerrate für mehr Strom) und Serienfertigung (günstigere Turmkontingente).
