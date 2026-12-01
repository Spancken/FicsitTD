---
titel: Koop – Depot sofort zum Host, alte Bestwerte nur ins erste Konto, Talente auch unter dem Namen
typ: geaendert
modi: einsatz, endlos, abwehr
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Koop-E5-Host, Bestwerte
experiment:
---

**Was:**
- **L7:** `UTDEinsatzSubsystem::AktualisiereToDo` (alle 3 s auf dem Server) merkt, wenn das Depot endet (letzter Mitspieler weg), und gibt Coupons und Festplatten vom Kern sofort ins Inventar des Hosts (Logzeile „Depot: kein Mitspieler mehr“, Chatzeile).
- **L9:** `UTDProfil::UebernimmAlt` schreibt neben die alte `Bestwerte.json` eine Marke `Bestwerte.uebernommen.txt` mit dem Konto. Ein anderes Konto übernimmt danach nichts und beginnt leer. Testschritt `"profil": "alt"` mit `"fremdesKonto": true`.
- **L6:** Talente der Mitspieler stehen zusätzlich unter `Name:<Spielername>|<Zweig>`. Fehlt unter der Kennung ein Satz, gilt der unter dem Namen und wird beim nächsten Lernen unter die Kennung umgehängt – nicht, solange ein anderer anwesender Spieler mit anderer Kennung gleich heißt.

**Warum:** Gegencheck 0.14 L6, L7, L9. Marius 01.12.: Depot „sofort zum Host“, Bestwerte „nur erstes Konto“, Talente „vor 0.14 absichern“.

**Stand:** gebaut und im Log belegt (01.12.2026). L9: `Bestwerte` mit fremdem Konto grün (`Restpunkte014`). L7: `Koop` alle vier Paare grün, Koop-E5-Host 74/0 mit dem Depot-Schritt. Der Kennungswechsel (L6) lässt sich mit zwei Instanzen nicht nachstellen und bleibt ungeprüft.

**Changelog EN:** Changed: in co-op, the depot at the Core goes to the host as soon as the last partner leaves. Best waves from before 0.14 are taken over only by the first account on a PC. A co-op partner keeps their talents when they rejoin with a new player ID.

**Changelog DE:** Geändert: Im Koop geht das Depot am Kern an den Host, sobald der letzte Mitspieler geht. Bestwerte von vor 0.14 übernimmt nur das erste Konto eines Rechners. Ein Mitspieler behält seine Talente, wenn er mit neuer Spieler-Kennung zurückkommt.
