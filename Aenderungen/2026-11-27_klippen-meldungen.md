---
titel: Klippensperre meldet offene Hängestellen und den Grund, wenn ein Startpunkt nicht verlegt wird
typ: intern
modi: alle
sichtbar: nein
doku: nicht-noetig
simulation: nicht-noetig
tests: Bohrung, Pionier-P2
experiment:
---

**Was (nur Meldungen, kein geändertes Verhalten):**
- Bleibt eine Hängestelle der Klippenprobe offen, weil `Gegner.KlippenSperrenMax` (24) erreicht ist, steht das in einer Sammelzeile je Frontprüfung („Frontprüfung Welle N: X Hängestellen an Klippen bleiben offen“). Bisher kam eine Zeile je Stelle, im Plan `Bohrung` 444 in einem Lauf.
- Die Nachprobe meldet dann „keine weitere Sperre möglich, X Hängestellen bleiben offen“ statt „Frontwege ohne weitere Klippe“.
- Neuer Zähler bei den Hilfen im Testbericht: „Klippe offen (Höchstzahl)“.
- Die Zeile „… schließt den Startpunkt von Front N ein – nicht gesperrt“ nennt den Grund: kein Eckpunkt des Frontwegs hinter der Sperre und weiter als 150 m vom Kern, oder der Frontweg ist nicht gemerkt (nach dem Laden eines Spielstands sind es 0 Wegpunkte).

**Warum:** Testfenster 5 (27.11.2026), Paket `Release`, Plan `Bohrung` rot: 50-mal „festgefahren, versetzt“ im zweiten Bohrungslauf am selben Kern. Die alten Meldungen zeigten weder, dass die Höchstzahl erreicht war, noch warum der Startpunkt an der Klippe stehen blieb.

**Zwei Korrekturversuche, beide verworfen und zurückgenommen:**
1. Startpunkt entlang des Frontwegs in 4-m-Schritten verlegen (statt nur auf Eckpunkte): Der Start von Front 1 (Osten) wanderte 122 m weit auf 155 m an den Kern, mitten in ein Feld aus Felspfeilern. 25-mal festgefahren statt 50-mal, meist an `StaticMeshActor/CliffPillar_01_Front`. Diese Pfeiler sieht die Klippenprobe nicht (sie prüft nur `FGCliffActor`).
2. Sperrflächen je Lauf abräumen und Fronten nach dem Netzumbau neu messen (Annahme: die Sperren des ersten Laufs lenken den zweiten auf eine andere Front): Der zweite Lauf wählte trotzdem Osten, 48-mal festgefahren. Die Annahme war falsch.

**Offener Befund:** Am Testplatz der Bohrung (Kalkstein bei −61337/228043) liegt der Startpunkt der Front Osten direkt an einer Klippenwand. Die Frontwahl nimmt die Front mit dem längsten vollen Weg zuerst; schon wenige Meter Unterschied im Netz kippen die Reihenfolge (erster Lauf Westen 345 m vor Osten 325 m, zweiter Lauf Osten 315 m vor Westen 310 m). Kommt Osten zuerst, bleiben die Gegner am Start und unterwegs hängen. Der Zähler der Sperren läuft außerdem über die ganze Sitzung und über alle Kerne. Bis 0.13 fiel das im Test nicht auf, weil die Welt am Kern oft nicht geladen war.

**Berichtigung (27.11.2026 nachmittags, Auswertung aller vier Läufe):** Die Aussage aus Versuch 1, die Klippenprobe sehe die Pfeiler nicht, gilt nur für das Pfeilerfeld, in das Versuch 1 den Start verlegt hatte. Im unveränderten Stand hing jeder festgefahrene Hog höchstens 10 m neben einer Hängestelle, die die Probe gemeldet hatte (alle an `FGCliffActor`). Gesperrt wurde nicht, weil der Kasten den Startpunkt eingeschlossen hätte oder die Höchstzahl verbraucht war. Marius hat daraufhin entschieden: Frontwahl zuerst (Zettel `2026-11-27_frontwahl-klippen.md`), Höchstzahl je Kern als zweiter Schritt, Pfeiler erkennen erst, wenn ein Lauf zeigt, dass es fehlt.

**Stand:** gebaut am 27.11.2026 und im Log belegt: Sammelzeile, Nachprobe und Grund am Startpunkt stehen im Log der Pakete `Fenster-5c` und `Release` (Abschlusslauf: „Frontprüfung Welle 1: 59 Hängestellen an Klippen bleiben offen – Höchstzahl 24 Sperren erreicht“, „Klippen-Nachprobe 1 vor Welle 1: keine weitere Sperre möglich“), der Testbericht zeigt die Hilfe „Klippe offen (Höchstzahl) 488“. Der Plan `Bohrung` bleibt rot (22-mal festgefahren im zweiten Lauf), das ist der offene Befund.

**Changelog EN:** –

**Changelog DE:** –
