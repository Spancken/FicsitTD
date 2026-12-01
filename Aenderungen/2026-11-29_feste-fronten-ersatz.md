---
titel: Feste Fronten ohne Weg werden ersetzt, eine ungeprüfte Front riegelt den Kern nicht ab
typ: behoben
modi: einsatz, endlos
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Fels-S8-Erkundung, KZ-1-Einsatz, KZ-4-Wegpruefung
experiment:
---

**Was:**
- **K1, feste Fronten:** Die festen Fronten je Kernplatz sind auf Normal vermessen. Hat ein Eintrag auf der gespielten Stufe auf keinem Abstand einen vollen Weg und ist das Netz fertig, nimmt die Front die nächste Richtung mit vollem Weg, die nicht neben einer anderen festen Front liegt. Logzeile „Fronten fest: Front N r=… hat auf Stufe … keinen vollen Weg – ersetzt durch r=… d=…“. Ist das Netz noch nicht fertig, bleibt es wie bisher (ungeprüft, die Neusuche kommt). Schalter `Gegner.FesteFrontenErsatz` (1; 0 = wie bis 0.13).
- **K2, Zugangsprüfung:** Nur eine Front mit geprüftem Weg kann ein Bau versperren. Bei einer Front ohne geprüften Weg (gespeichert mit Weg 0) gilt ein Bau am Ende ihres Teilwegs nicht als Abriegelung: Die Frontprüfung vor der Welle bestimmt die Fronten neu, statt sie zu behalten, und der Wellenstart hält höchstens `KernZugang.WarteOhneBau` (20 s) statt ohne Frist. Logzeile „KernZugang: Front N hat keinen geprüften Weg – … gilt nicht als Abriegelung“.

**Warum:** GitHub #2 vom 29.11.2026 (fremder Spieler, 0.13.0, Einsatz auf Erkundung): Welle 19 startete nicht, das Kern-Menü zeigte „Core sealed off (map)“, das Spiel stand alle 5 s für 2 s, auch nach dem Laden. Der Screenshot zeigt Fels-S8 mit „2. Southeast (unchecked) · 3. Southwest (unchecked)“ und dauerhaft „Paths are still being checked“. Ablauf nach dem Code: Auf Erkundung liegen die Kandidaten 50 m weiter draußen als auf Normal, für Südosten gibt es dort keinen vollen Weg; die Front kommt ungeprüft in den Lauf und wird mit Weg 0 gespeichert. Ab Welle 15 ist sie aktiv. Vor jeder Welle findet die Frontprüfung nur einen Teilweg, die Zugangsprüfung trifft am Ende des Teilwegs einen Bau des Spielers und hält ihn für die Sperre; die Fronten bleiben, der Wellenstart wartet ohne Frist und prüft alle 5 s neu (bis zu 17 Wegsuchen). Bis Welle 18 stand dort offenbar kein Bau, dann schon.

**Folgen für bestehende Spielstände:** Ein Spielstand wie der aus #2 läuft wieder an: Der Start hält höchstens 20 s, die Frontprüfung sucht die Fronten neu und ersetzt Südosten (K1), sobald das Netz fertig ist. Die Fronten dieses Laufs ändern sich damit; die Wegvorschau zeigt die neuen.

**Grenzen:** Hat auf einem Platz keine Richtung einen vollen Weg (Fels-S8, wenn die Plattform nicht ans Netz angebunden ist, Befund D vom 27.11.), gibt es keinen Ersatz; dann bleibt es beim alten Verhalten mit K2 als Schutz. Das Einfrieren während des Haltens (bis 20 s) ist nicht behoben.

**Korrektur der Ursache (30.11.2026, Messung im Spiel):** Der Satz „für Südosten gibt es auf Erkundung keinen vollen Weg“ stimmt nicht. Im Plan `Fels-S8-Erkundung` läuft die erste Frontwahl, solange das Netz noch wächst: 3 von 4, Südosten ungeprüft. 5 s später misst die Kern-Ladequelle nach und findet 4 von 4, ohne Ersatz. Diese Nachmessung gibt es erst seit 0.14 (`c802538`, 26.11., Fund A). In 0.13.0 blieb das Ergebnis der ersten Messung stehen und kam mit Weg 0 in den Spielstand; das ist die eigentliche Ursache von #2, im Entwicklungsstand also schon behoben. K1 ist damit ein zweites Netz für den Fall, dass eine feste Front auch auf fertigem Netz keinen Weg hat; im Test griff es nie. **Alte Spielstände:** Beim Laden kommen die Fronten fest aus dem Spielstand (`mFrontenStabil`), eine ungeprüfte Front bleibt ungeprüft. Für sie wirkt nur K2.

**Stand:** gebaut und im Spiel gelaufen (30.11.2026, Bericht `Testberichte/2026-11-30_0618_GH2.md`, alle vier Pläne bestanden): `Fels-S8-Erkundung` 4 von 4 mit vollem Weg, `KZ-4-Wegpruefung` und `KZ-1-Einsatz` grün (eine echte Abriegelung durch einen Bau hält weiter). Die Gegenprobe (`Fels-S8-Erkundung-Gegenprobe`, Ersatz aus) zeigt ebenfalls 4 von 4 und sagt deshalb nichts über K1. **Nicht nachgewiesen:** K2 mit einer ungeprüften Front und einem Bau am Ende ihres Teilwegs (der eigentliche Fall von #2); dafür fehlt ein Plan, der einen Spielstand mit ungeprüfter Front herstellt.

**Changelog EN:** Fixed: a front could stay unchecked when the paths were measured before the area around the Core had finished loading; a building near the end of its path was then taken for a blockade, and the next wave never started ("Core sealed off"). Fronts are now measured again once the area has loaded, an unchecked front no longer counts as a blockade, and a wave start no longer waits endlessly on fronts or cliffs.

**Changelog DE:** Behoben: Eine Front konnte ungeprüft bleiben, wenn die Wege gemessen wurden, bevor die Umgebung des Kerns fertig geladen war; ein Bau am Ende ihres Wegs galt dann als Abriegelung, und die nächste Welle startete nie („Kern abgeriegelt“). Die Fronten werden jetzt nach dem Laden der Umgebung neu gemessen, eine ungeprüfte Front gilt nicht mehr als Abriegelung, und der Wellenstart wartet nicht mehr endlos auf Fronten oder Klippen.
