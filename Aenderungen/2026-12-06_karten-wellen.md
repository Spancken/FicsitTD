---
titel: Karten – Wellen und Flieger auf dem Kartenweg
typ: neu
modi: karten
sichtbar: ja
doku: ja
simulation: nein
tests: Karte-Flieger, Karte-Pruefstand-Serpentine, Karte-Pruefstand-Gabelung, Karte-Pruefstand-Spirale
experiment:
---

**Was:** Fahrplan 0.15, Schritt K8 (Konzept-Karten-Modus 7.2/7.3). Auf einer Karte (Spielmodus 4) gilt:

- **Spawn:** Gegner erscheinen nur in den Wegzellen hinter dem Eingang (ab der Zelle hinter der Eingangszelle an der Kartenkante, die ersten 3 Zellen, `Karte.SpawnZellen`, mit 1,5 m Rand zur Zellkante, `Karte.SpawnRand`, mindestens Kapselradius + 0,3 m: ein Elite-Stinger mit 1,8 m Kapsel erschien sonst halb in der Blockwand, kam nicht aus dem NavWalking und glitt ohne Kollision an der Wand entlang). Jeder Spawnpunkt muss in einer Wegzelle auf Weghöhe liegen. Ist alles belegt und kann der Nachschub nicht warten (Einzelspawn), weicht der Gegner auf eine freie Zelle weiter den Weg hinunter aus (höchstens 8 Zellen, `Karte.SpawnZellenAusweich`), nicht an die Kartenkante.
- **Nachzügler** bleiben auf dem Kartenweg: Das Sicherheitsnetz setzt sie 30 m den Weg entlang voraus (`Karte.NachzueglerSchritt`), gemessen an der Weglänge, nicht an der Luftlinie zum Kern. Findet es keinen Kartenweg, bleibt der Gegner stehen (nie quer über die Blöcke).
- **Weg im Korridor** einmal je Welle und Eingang: Jeder Punkt des Gegnerwegs (Probe alle 50 cm) muss in einer Wegzelle liegen. Ein Punkt außerhalb ist ein Kartenfehler (Warnung im Log, Selbsttest rot).
- **Gegner neben dem Weg:** Alle 2 s prüft das Spiel, ob ein lebender Wellengegner außerhalb der Wegzellen steht (auf einem Block, unter dem Weg, neben der Karte). Ziel 0, die ersten 20 Stellen stehen als Warnung im Log.
- **Budgetfaktor je Karte** aus den Kartendaten (alle drei Karten 1,00) wirkt auf das Wellenbudget; der Planer ist sonst unverändert, 50 Wellen.
- **Flieger:** Vögel und Mantas fliegen die Flugbahn ihres Eingangs ab (Zellmitten in Flughöhe der Karte, 12 m über dem Weg, nur die Eckpunkte, am Ende das Kernfeld) statt der Luftlinie. Start knapp vor dem Eingang, 1,5 m seitlich gestreut (`Karte.FlugStreuung`); Vögel bis 2 m, Mantas 6 m über der Bahn (`Karte.FlugVersatz`, `Karte.FlugMantaVersatz`); ein Eckpunkt gilt ab 1,5 m als erreicht (`Karte.FlugWeiter`); Vögel schlingern über dem Weg nur 1 m (`Karte.FlugSchlingern`). Der Manta kreist am Wegende wie bisher am Kern.
- **Türme auf Kartenplätzen ohne Köder:** Ein Turm auf einem Kartenplatz (Block 5 m über dem Weg) bekommt keine Köder; ein geladener Spielstand räumt sie 8 s nach dem Laden weg. Gegner greifen nur Bauten an, die den Weg versperren (Konzept 6), und die Köder oben auf dem Block lockten Stinger mit dem Sprungangriff aus dem Weg (Lauf 3: Serpentine W45 Elite-Stinger 1 m in der Blockzelle (3,2), Gabelung W45 Stinger auf Blockhöhe neben dem Platz (17,4)). Die Warnung „Gegner neben dem Weg“ nennt jetzt Abstand zur Wegzelle, Kapsel, Bewegungsart und Tempo.
- Neu für Tests: `Test.KernUnverwundbar` (Kern nimmt keinen Schaden, gemessen wird weiter), `baue` mit `"plaetze": true` (verteilt die Türme gleichmäßig über die freien Turmplätze der Karte), Laufzähler für die Prüfung `Karte`: `LaufWegPruefungen`, `LaufWegAusserhalb`, `LaufSpawnKarte`, `LaufSpawnNebenWeg`, `LaufSpawnVerworfen`, `LaufSpawnAusweich`, `LaufGegnerNebenWeg`, `LaufNachzuegler`, `FlugAufBahn`, `FlugAbstandMax` (dm), `FlugAmKern`.

**Startwerte:** Alle neuen `Karte.*`-Zahlen sind Startwerte. Balance (Budgetfaktor je Karte) erst nach bestandenem `abgleich.py` und dem Karten-Simulator.

**Warum:** Fahrplan-0.15 K8, Ziele Z6 (Gegner bleiben auf dem Weg) und Z8 (Flieger folgen dem Weg).

**Tests:** neues Paket `Karten-Wellen`:
- `Karte-Flieger`: Serpentine, 20 Bolzentürme auf Plätzen, Sprung auf Welle 45, Kern unverwundbar. Welle 45 läuft zuerst ohne Himmelsturm, bis ein Flieger den Kern über die Flugbahn erreicht; danach zwei Himmelstürme westlich am Kernfeld (7,8)/(7,10). Flieger auf der Bahn, Abstand zur Wegachse höchstens 4 m, Kern erreicht, Himmelsturm trifft, kein Gegner und kein Spawn neben dem Weg.
- `Karte-Pruefstand-<Karte>` für Serpentine, Gabelung, Spirale: alle Turmplätze besetzt (Level 4, sechs Turmarten), Strom frei, Munition gestellt, Kern unverwundbar, Gegner-LP × 0,5. Wellenabschnitte 1–4, 10–12, 20–22, 30–32, 43–46, 49–50. Weg im Korridor bei jeder Wellenprüfung, Spawn nur auf dem Weg, kein Gegner neben dem Weg, keine Nachzügler ohne Kartenweg, Flieger auf der Bahn, keine Sicherheitsnetze, keine Warnungen.

**Ergebnis 06.12.:** Z8 erfüllt, Z6 noch nicht.
- Lauf 3 (`Testberichte/2026-12-06_0908_Karten-Wellen.md`, vor Köder- und Spawnrand-Änderung): Prüfstand Serpentine und Spirale **grün**, Gabelung 3 Fehler (ein Stinger in W45 auf Blockhöhe neben dem Platz (17,4)), Karte-Flieger 3 Fehler (Elite-Stinger in der Blockzelle (3,2); `FlugAmKern` 0, weil die Himmelstürme alle Flieger vorher abschossen).
- Lauf 5 (`2026-12-06_0956_Karten-Wellen.md`, Build 6 mit allen Änderungen): 11 Fehler. Karte-Flieger nur noch 1 (Festgefahren 1): 20 Bolzentürme gebaut, Flieger erreichen den Kern (`FlugAmKern` 1 nach 8 s, am Ende 7), danach beide Himmelstürme gebaut, 16 Treffer, Vögel abgeschossen, kein Gegner neben dem Weg, `FlugAbstandMax` 29 dm. Auf allen drei Prüfständen: Weg im Korridor bei jeder Prüfung (`LaufWegAusserhalb` 0), Spawn nie neben dem Weg (`LaufSpawnNebenWeg` 0), Nachzügler 0, Flieger höchstens 2,4 m neben der Wegachse. Rot sind:
  - **Elite-Stinger im NavWalking** (Serpentine W45, Gabelung W50): Kapsel r 1,8 m, 0,8–1,25 m in der Blockwand, Bewegung NavWalking (ohne Kollision). Die Engine verlässt NavWalking nur mit freiem Platz; trotz Spawnrand ≥ Kapselradius + 0,3 m bleibt er darin.
  - **Stinger springt auf den Block** (Spirale W30): läuft im Modus Walking auf der Blockoberkante (5 m über dem Weg), danach Sturz. Der Graben von 5 m reicht für Stinger-Sprünge nicht immer (Konzept 7.2: „Sprünge über 4 m Kante“).
  - **Festgefahren 10 auf der Gabelung** (W45–W50): große Gegner (Nuklear-Hog, Elite-Stinger, r 1,8 m) an der Kehre des Nordwegs (13,1), „blockiert durch Fundament“ bzw. durch ein Geschenk (`BP_GiftBundle`). In Lauf 3 dort 0. Möglicher Zusammenhang: Der engere Spawnrand für große Gegner verdoppelt die Ausweich-Spawns (Serpentine 12 → 26, Gabelung 6 → 16), die Ausweichzellen reichen bis an die Kehre.
- Regression `Flieger` im Einsatz (`2026-12-06_1001_Flieger.md`): **grün**.

**Offen:**
- Techniker-Wirkung je Lauf (reparierte LP, Bollwerk, Nachschub, Übersteuern; K1-F3) misst der Prüfstand noch nicht.
- Koop: Budgetfaktor und Flugbahn hängen am Kartenstand des Hosts (Spiellogik nur dort); Test mit zwei Instanzen in K11.

**Changelog EN:** Maps: enemies spawn on the road behind the entrance and stay on the road; birds and mantas follow the road from their entrance instead of flying straight to the Core.

**Changelog DE:** Karten: Gegner erscheinen auf dem Weg hinter dem Eingang und bleiben auf dem Weg; Vögel und Mantas folgen dem Weg ihres Eingangs, statt geradewegs zum Kern zu fliegen.
