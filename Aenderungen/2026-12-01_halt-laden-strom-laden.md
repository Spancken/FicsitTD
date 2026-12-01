---
titel: Laden – gehaltener Wellenstart wiederholt keine Welle, Kraftwerksleistung stimmt nach dem Laden und beim Mitspieler
typ: behoben
modi: einsatz, endlos, abwehr
sichtbar: ja
doku: nicht-noetig
simulation: nicht-noetig
tests: Halt-Laden, Halt-Laden-Gegenprobe, Strom-Wechsel
experiment:
---

**Was:**
- **L15:** `UTDWaveSubsystem::SpeichereLauf` speichert im Aufbau einen Countdown von mindestens 1 s. Ein gehaltener Start (Countdown 0, z. B. „Core sealed off“) sah im Spielstand wie eine laufende Welle aus; nach dem Laden kam die vorige Welle noch einmal. Betroffen sind nur Läufe mit ablaufendem Countdown (Endlos, Kern-Verteidigung): Der 10-s-Takt speichert beim Nulldurchgang, danach hält der Start. Im Einsatz setzt „Welle starten“ den Countdown ohne Speichern auf 0, dort trat der Fehler nicht auf (erster Lauf 01.12.). Der Stand zum Wellenstart behält „Welle läuft“ (Countdown ≤ 0), die Untergrenze gilt nur für den gehaltenen Start. Schalter `Lauf.HaltSpeichertAufbau` (1; 0 = alt, für die Gegenprobe). Pläne `Halt-Laden` (Endlos, Welle 3 vorgezogen, Ring um den Kern, Countdown läuft ab, Start hält, speichern, laden: weiter mit Welle 3) und `Halt-Laden-Gegenprobe` (alter Stand: Welle 2).
- **L21:** `FTDStrom::Pflege` gleicht die Netz-Kapazität jedes laufenden Kraftwerks ab, auch wenn sich die Leistung nicht ändert. `mPowerProduction` steht nicht im Spielstand, die Kapazität schon; ein Stand mit erhöhter Kapazität, geladen im Modus Aus, blieb sonst zu hoch. Neu `FTDStrom::PflegeAnzeige`: Beim Mitspieler rechnet die Anzeige des Maschinenfensters die Leistung aus der übertragenen Kapazität zurück. `Strom-Wechsel` speichert und lädt jetzt bei 100 MW.

**Warum:** Gegencheck 0.14 L15 und L21, beide aus dem Code bestätigt (Spielstand-Felder). Marius 01.12.: L15 „Plan bauen, dann beheben“, L21 „vor 0.14 prüfen und beheben“.

**Stand:** gebaut und im Log belegt (01.12.2026). L21: `Strom-Wechsel` grün im Paket `Restpunkte014` (nach dem Laden Fenster und Netz 75 MW, Logzeile „abgeglichen nach dem Laden“). L15: im Paket `FelsS8Messung` (14:01) `Halt-Laden` grün (weiter mit Welle 3) und `Halt-Laden-Gegenprobe` grün (alter Stand: Welle 2 noch einmal) – Ursache und Korrektur belegt. Die Anzeige beim Mitspieler (L21) ist in keinem Plan geprüft.

**Changelog EN:** Fixed: in Endless, a save made while a wave start was on hold repeated the previous wave after loading. Generator output from better fuels is correct after loading and in the co-op partner's machine window.

**Changelog DE:** Behoben: Im Endlos-Modus wiederholte ein Spielstand, der gespeichert wurde, während ein Wellenstart wartete, nach dem Laden die vorige Welle. Die Kraftwerksleistung durch bessere Brennstoffe stimmt nach dem Laden und im Maschinenfenster des Mitspielers.
