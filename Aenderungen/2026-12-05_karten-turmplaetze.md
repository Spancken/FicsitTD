---
titel: Karten – Turmplätze mit Einrasten, Belegung und Platzmarken
typ: neu
modi: karten
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Karte-Plaetze, Karte-Start-Serpentine, Karte-Start-Gabelung, Karte-Start-Spirale
experiment:
---

**Was:** Fahrplan 0.15, Schritt K6. Auf einer Karte (Spielmodus 4) gelten Turmplätze:

- **Ein Turm je Platz:** Ein Kampfturm (Bolzen, Gewehr, Flamme, Tesla, Nobelisk, Himmelsturm, Singularität) steht nur auf einem freien Turmplatz (`T` in den Kartendaten, auf Blockhöhe ± `Karte.PlatzHoehe` 2 m). Sonst ist das Hologramm rot: „Nur auf Turmplätzen“ (`UTDCDNurTurmplatz`) oder „Platz belegt“ (`UTDCDPlatzBelegt`). Das gilt überall, auch im Werkhof.
- **Einrasten:** Über einem Platz springt das Turm-Hologramm auf die Platzmitte, die Drehung rastet in 90°-Schritten (Hook nach `AFGFactoryHologram::SetHologramLocationAndRotation`, Schalter `Karte.Einrasten`).
- **Belegung:** ergibt sich aus den Türmen, die auf den Plätzen stehen (höchstens alle 0,5 s neu gelesen). Fällt ein Turm, ist sein Platz sofort frei. Die Nachprüfung auf dem Server (`Bauregel-Nachpruefung`) prüft die Platzregel bei jedem neuen Bau mit.
- **Stützbauten** (Funkmast, Schild, Lockfeuer, Drohnenplatz, Ölschlick, Störfeld, Reparaturstation, Elektrozaun) sind auf Karten überall gesperrt: „Auf Karten vorerst gesperrt“ (`UTDCDKarteGesperrt`, Konzept-Entscheidung 6).
- **Kartengebiet:** Abwehrmauern, Sperren, Tore, Dimensionslager und Spiel-Fundamente, -Wände und -Rampen sind im Kartengebiet (+ `Karte.GebietRand`) gesperrt, weil sie den Weg im Graben verändern würden (`UTDCDKarteNurTuerme`). Logistik (Bänder, Masten, Leitungen) bleibt erlaubt, auch auf den Blöcken. Fabrikgebäude regelt weiter K5 (`UTDCDKartengebiet`).
- **Platzmarken:** Im Baumodus leuchten an jedem freien Platz vier grüne Lampen in den Ecken (Lampenkopf der Statuslampe, `Karte.MarkenGroesse`, `Karte.MarkenEcke`), belegte Plätze sind ausgeblendet. Sie ersetzen auf Karten die Ringsignale. Schalter `Karte.Marken`; für Tests zeigt `Einsatz.Ring.SignaleImmer` sie dauerhaft.

**Annahme (von Marius am 05.12. bestätigt):** Der Fahrplan nennt „Mauern, Sperren, Tore, Zäune“. Spiel-Fundamente, -Wände und -Rampen im Kartengebiet sind mitgesperrt, weil sie im Graben den Weg genauso verändern würden.

**Warum:** Konzept-Karten-Modus, Entscheidungen 5 und 6; Fahrplan-0.15 K6.

**Tests:**
- `Karte-Plaetze` (neu, Paket `Karten-Modus`): Einrasten 2,5 m neben der Mitte, rot auf Block, Weg und im Werkhof, Turm bauen → Platz belegt, zweiter Turm rot, Funkmast rot (Werkhof und Platz), Abwehrmauer und Fundament im Graben rot, Bandmast auf dem Block erlaubt, Platzmarken 41 von 42 sichtbar (Foto), Turm fällt → Platz frei und wieder bebaubar, keine Nachprüfungs-Verstöße.
- `Karte-Start-*`: Der Bolzenturm-Schritt prüft jetzt Einrasten auf Platz (1,0) und „nur auf Turmplätzen“ im Werkhof.
- Neue Autotest-Bausteine: `hologramm` mit `zelle`, `versatz`, `einrasten`; `baue` mit `zelle`; `raeume` (Turm auf einem Platz fällt); Prüfung `Turmplaetze` (`plaetze`, `belegt`, `frei`).

**Ergebnis 05.12.:**
- Erster Lauf `Karten-Modus` (`2026-12-05_1717`): 4/5. Rot war „zweiter Turm auf belegtem Platz“: Der Bodenstrahl traf den stehenden Turm, das Hologramm lag zu hoch und meldete „Nur auf Turmplätzen“. Seitdem gilt über einem belegten Platz jede Höhe als „Platz belegt“, und das Hologramm rastet auch dann auf die Mitte ein.
- `Karte-Plaetze` (`2026-12-05_1724`): 29/29 grün, Platzmarken im Nahfoto sichtbar.
- Regression `Release` (`2026-12-05_1859`): 44/45. `Labyrinth` ist diesmal grün. Rot ist `Neustart` Schritt 13: Die frühe Frontprüfung sah einen Teilweg, während das Netz umgebaut wurde („Netz im Umbau 1, 386 Aufträge“). Derselbe Fehler trat schon am 27.11. auf (`2026-11-27_1845_Release`, 441 Aufträge), also vor K6. Neustart ist kein Kartenplan.

**Offen:**
- Koop: Die Kartenfelder des Kerns (Karte, Ursprung, Blockhöhe) kommen beim Mitspieler noch nicht an. Sein Hologramm kennt die Plätze deshalb nicht. Ob der Server sein Hologramm ablehnt, ist ungetestet; die Nachprüfung protokolliert Verstöße. Spiegel der Kartenfelder und Zwei-Instanzen-Test gehören zu K11 (Koop).
- Der Prüfstand (`TDFabrik`, `baue` mit Ring) kennt keine Plätze; Karten-Prüfstand mit Plätzen ist K8.

**Changelog EN:** Maps: turrets go on turret spots only – one per spot, the hologram snaps to the spot, free spots glow in build mode; support buildings are locked on maps for now.

**Changelog DE:** Karten: Türme stehen nur auf Turmplätzen – einer je Platz, das Hologramm rastet ein, freie Plätze leuchten im Baumodus; Stützbauten sind auf Karten vorerst gesperrt.
