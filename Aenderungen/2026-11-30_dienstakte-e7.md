---
titel: Dienstakte – Einträge, Meisterschaften und Dienstgrad über alle Spielstände
typ: neu
modi: einsatz, endlos
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Dienstakte
experiment:
---

**Was:** Neu ist die Dienstakte im Profil des Kontos (über alle Spielstände, nur Anzeige, kein Spielwert):
- **24 Einträge** in fünf Gruppen: Fortschritt (erste Welle, erster Boss, Sieg, Sieg auf Hart, Sieg auf Albtraum, Endlos Welle 50), Meisterschaft je Turmlinie (Bolzen, Gewehr, Nobelisk, Tesla, Flamme; Welle 20/35/50 mit mindestens 60 % des Schadens im Lauf aus der Linie, Stufe I bis III), Vielfalt (Sieg mit vier Linien zu je 15 %), Herausforderung (Bosswelle ohne Kernschaden), Sammeln (Sieg in allen vier Biomen). Schwellen in der Balance-Tabelle (`Dienstakte.*`).
- **Dienstgrad** aus der Summe der Punkte: Anwärter, Pionier, Vorarbeiter, Schichtleiter, Werksleiter, Abteilungsleiter, FICSIT-Direktor.
- **Einblendung**: Karte oben in der Mitte (6 s, mehrere nacheinander) und Chatzeile; beim Aufstieg „Neuer Dienstgrad“.
- **Reiter Laufbahn**: oben Dienstgrad mit Balken bis zum nächsten, darunter alle Einträge je Gruppe (erreicht orange, offen grau), Bedingung und Datum beim Überfahren mit der Maus.
- **ADA** begrüßt nach dem Laden einmal mit dem Dienstgrad (Chatzeile).
- **Wertung wie der Bestwert:** Läufe mit Eingriffen, im Kreativmodus und Bohrungen zählen nicht. Nicht rückwirkend: Alle starten bei null.
- **Koop:** Der Server prüft und schickt neue Einträge an alle Verbundenen (`ATDZustand::Multi_Dienstakte`), jeder Rechner schreibt sein eigenes Profil und blendet ein, was bei ihm neu ist.
- Technik: `TDDienstakte.h/.cpp` (Katalog, Regeln, Meldeweg, Karte `UTDAktenKarte`), Profil-Ereignisart `Dienstakte` (`UTDProfil::Melde`, `Akte`, `AkteDatum`), Prüfung am Wellenende (`UTDEinsatzSubsystem::WelleBeendet`) und am Laufende (`SendeLaufEnde`). Selbsttest-Schritt `dienstakte` (regeln, lauf, melde), Plan `Dienstakte`.

**Warum:** Fahrplan 0.14, Etappe E7, Ziel Z9; Entscheidungen Marius 25.11. (nur Anzeige, Titel, ADA; drei Meisterschaftsstufen bei 60 %) und 30.11. (Konzept `Notizen/Konzept-Dienstakte-E7-2026-11-30.md`: Katalog klein, Karte und Chat, im Reiter Laufbahn, nicht rückwirkend).

**Grenzen:** Die Meisterschafts-Schwellen (20/35/50) sind noch nicht mit ausgewerteten Läufen abgeglichen (vor dem Release). Die Begrüßung ist eine Chatzeile von ADA, keine Sprachaufnahme.

**Stand:** gebaut und im Spiel gelaufen (30.11.2026): Plan `Dienstakte` Deutsch grün (`Testberichte/2026-11-30_1019_Dienstakte.md`, 26 Schritte: Regeln, Melden, kein Eintrag doppelt, Aufstieg zum Pionier, ADA-Begrüßung, Fotos von Karte und Laufbahn) und Englisch grün (`2026-11-30_1024_Dienstakte.md`; im ersten englischen Lauf nannte die Logzeile den Dienstgrad englisch, jetzt immer deutsch). **Nicht geprüft:** zwei Instanzen (Koop), echter Lauf ohne Eingriffe bis zu einer Meisterschaft, Optik durch Marius.

**Changelog EN:** New: Service Record – 24 entries across all your saves (progress, mastery per turret line in three tiers, variety, a challenge, all biomes), a rank from Recruit to FICSIT Director, shown in the Career tab and greeted by ADA. It changes no game values.

**Changelog DE:** Neu: Dienstakte – 24 Einträge über alle Spielstände (Fortschritt, Meisterschaft je Turmlinie in drei Stufen, Vielfalt, eine Herausforderung, alle Biome), ein Dienstgrad vom Anwärter bis zum FICSIT-Direktor, angezeigt im Reiter Laufbahn, ADA begrüßt damit. Sie ändert keinen Spielwert.
