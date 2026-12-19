---
titel: Weg zum Kern gilt bis in den Angriffsring, Wegprüfung zeigt alle offenen Kernseiten
typ: behoben
modi: alle
sichtbar: ja
doku: nicht-noetig
simulation: nicht-noetig
tests: Strat-Gewehr-Flamme-Mess, KZ-1-Einsatz, KZ-2-Maschinen, KZ-3-Ring, KZ-4-Wegpruefung, KZ-6-Bohrung
experiment:
---

**Was:**
- `UTDWaveSubsystem::PfadAmZiel`: Ein Weg zum Kern gilt auch dann als voll, wenn er im Angriffsring endet, also höchstens `Kern.AngriffsAbstand` + 2,5 m (zusammen 12,5 m) von der Kernmitte, an beliebiger Kernseite, Höhe wie bisher ±8 m. Vorher musste er bis auf 12,1 m an einen einzigen Netzpunkt an einer Kernseite heran.
  - Die 2,5 m sind die kleinste Gegnerreichweite (kleiner Stinger), ohne Körperradius gerechnet. Aus dem Ring greift jeder Gegner den Kern an (Hirn: `Kern.AngriffsAbstand` + Reichweite).
  - Eigener Wert in der Standardtabelle: `Kern.AngriffsRing` = 12,5 m (`Kern.AngriffsAbstand` + 2,5).
  - Gilt überall, wo der Mod „Weg zum Kern“ prüft: Gegnerhirn, Frontwahl, Prüfung vor der Welle (K1), Frontprüfung, Lebensadern, Testlauf, Kartenprobe.
- Lebensadern (Wegprüfung beim Bauen, `TDLebensadern.cpp`): Jede der 16 Adern sucht zuerst die Kernseite ihrer Richtung (9 m vor der Mitte). Nur ohne vollen Weg dorthin sucht sie wie bisher den Netzpunkt an der Kernmitte. So zeigen die Adern alle offenen Kernseiten und teilen sich nicht mehr die letzte Gasse zu einem Punkt.
- Wegprüfung: Der Freibereich vor dem Kern ist jetzt der Angriffsring (12,5 m) statt fest 14 m. Der Schlüssel `KernZugang.WegpruefungKernFrei` entfällt, die Wegprüfung liest `Kern.AngriffsRing`. Ein Bau 12,5–14 m vor dem Kern, der den Weg in den Ring schließt, macht das Hologramm rot.
- Prüfstand (`TDAutotest`): Die Platzwahl am Ring überspringt Plätze, an denen das Hologramm rot wäre (`WuerdeAbriegeln` mit dem Freiraum des Turms). Logzeile „nicht auf Ringplatz … wuerde den letzten Weg zum Kern schliessen“.

**Warum:** Mess-Basis 18./19.12., alle drei Läufe `Strat-Gewehr-Flamme-Mess` auf Fels-S8:
- Nach Welle 20 setzt der Prüfstand einen Flammenwerfer auf Ringplatz (12, −12), 17 m vor den Kern.
- Danach endet jeder Weg „12 m vor dem Kern“ an der Suchgrenze (3353-mal). Alle Fronten haben nur noch Teilwege, K1 meldet „Unpassierbar, Sperre unbekannt“, die Wellen 21–30 starten ungeprüft. 184 Gegner stehen mit „Weg VERSPERRT“ am Spawn und werden als Nachzügler versetzt.
- Der Kern nahm in W21–27 trotzdem Schaden: Die Gegner kommen an ihn heran.
- Ursache: Das Wegende liegt bei (+9,0 / −8,1) m, 12,1 m von der Mitte, an der Südost-Ecke des 16-m-Kerns. Die Türme am 12-m-Ring schließen den Gang um den Kern, die Gegner kommen nicht an die Seite mit dem Zielpunkt. Der Zielpunkt ist der Netzpunkt nächst der Kernmitte und liegt nur an einer Seite. Der Weg galt deshalb als versperrt, obwohl die Gegner von der Ecke aus angreifen.
- Die Wegprüfung beim Bauen konnte das nicht sehen. Sie prüft nur, ob ein Bau alle Wege kappt, und der Flammenwerfer kappte keinen: Der Weg an die Ecke blieb offen.

**Bekannte Folge:** Eine Mauer enger als 12,5 m um die Kernmitte (bis gut 4 m vor der Kernkante) zählt nicht mehr als Sperre. Die Gegner greifen von außen über sie hinweg an, das tun sie im Hirn schon bisher. Die Pläne bauen Mauerringe ab 14 m.

**Nachweis:** 19.12.2026, Paket `Angriffsring`: 9 von 9 Plänen bestanden (41 min, Bericht `Testberichte/2026-12-19_1729_Angriffsring.md`).
- `Strat-Gewehr-Flamme-Mess` (Fels-S8): Der Flammenwerfer steht wieder auf Ringplatz (12, −12), danach bis Welle 30 jede Prüfung „Frei“, Suchgrenze 0, kein „Unpassierbar“, keine ungeprüfte Front, 0 Nachzügler. Am 19.12. früh waren es 3353 Suchgrenze-Meldungen, 184 versetzte Nachzügler und 661 VERSPERRT-Zeilen.
- Zwei einzelne „Weg VERSPERRT“-Zeilen des Hirns (Welle 5 und 15, vor dem Flammenwerfer) ohne Folgen; kein Sicherheitsnetz ausgelöst.
- Lebensadern: im Mittel 0,04–0,44 ms je Weg, längster 1,17 ms.
- Regression Kern-Zugang: KZ-1 bis KZ-6, Grundtest, EinsatzPhase und Bohrung bestanden.
- Die Wegprüfung beim Bauen musste keinen Ringplatz ablehnen (keine Meldung „nicht auf Ringplatz“).

**Changelog EN:** A turret close to the core made the enemy path count as blocked even though enemies could reach the core. Waves then started unchecked and enemies stood still at their spawn. A path now counts as soon as it ends within attack range of the core, on any side.

**Changelog DE:** Ein Turm nah am Kern ließ den Weg der Gegner als versperrt gelten, obwohl sie den Kern erreichten. Wellen starteten dann ungeprüft, Gegner blieben am Startpunkt stehen. Ein Weg zählt jetzt, sobald er in Angriffsreichweite des Kerns endet, an jeder Kernseite.
