---
titel: Koop – AWESOME-Shop kennt den Käufer, zahlt wie das Kern-Menü; Koop-Kleinpunkte
typ: behoben
modi: einsatz, endlos
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Koop-E5-Host, Shop
experiment:
---

**Was:**
- **F1/F2:** Der Kauf-Hook des AWESOME-Shops (`TDShop.cpp`) bestimmt den Käufer aus dem Inventar des Kaufs (`TDShopKaeufer`) und setzt ihn als handelnden Spieler (`TDNetz::FAkteur`). Prüfung, Zahlung und Wirkung laufen damit für ihn: „Festplatte abgeben“ nimmt seine Festplatte, Ausrüstung und Baumaterial landen in seinem Inventar statt im Depot.
- **L1 (Marius 30.11.: „wie Kern-Menü“):** Fehlen dem Käufer Coupons, legt der Hook den Rest vor dem Kauf aus dem Depot ins Inventar (bei Abbruch zurück). Logzeile „Depot: … zahlt N Coupons im Shop, davon … aus dem eigenen Inventar und … aus dem Depot“.
- **L2:** Die Höchstzahl gilt für „bisher + Stück im Korb“ (`KaufErlaubt` mit Stückzahl), wie im Kern-Menü.
- **L3 (Marius 30.11.: „je Spieler“):** Ausrüstung mit Höchstzahl (Armierpistole, Klingenläufer, Gewehr, Zünder, Jetpack, Hover-Pack) zählt je Spieler. `mKontingentGekauft` zählt weiter den Trupp, neu `ATDDefenseCore::mGekauftMit` die Käufe der Mitspieler unter ihrer Kennung (der Host-Anteil ist der Rest, alte Stände zählen so als Käufe des Hosts). Preis, Höchstzahl und Sichtbarkeit im Kern-Menü folgen dem Käufer (`GekauftKaeufer`); der Mitspieler bekommt seinen Stand über `ATDZustand::mGekauftJeSpieler` (`<PlayerId>|<Posten>`). Im AWESOME-Shop verschwindet der Posten erst, wenn jeder Spieler seine Höchstzahl hat. Inventar- und Handplätze bleiben beim Trupp (das Spiel schaltet sie für alle frei).
- **L4:** Bohrung starten und abbrechen nur der Host (Fernruf wie Chatbefehl).
- **L5:** Geht ein Spieler, prüft der Host die Bereit-Abfrage neu.
- **25er-Schritt:** Der Host gibt je Abheben höchstens 25 Coupons (`Depot.CouponSchritt`).
- **F9:** Im Koop sagt die Statuszeile nicht mehr „(Inventar war voll)“.
- **L20:** Die zweite Statuszeile entsteht in beiden Sprachen (`mHudZeileEn` im Zustandsträger); Ablehnungen des Shops gehen zweisprachig an alle.
- **F6:** Die Startmeldung der Bohrung geht zweisprachig an alle.

**Warum:** Gegencheck 0.14 vom 30.11.2026 (`Notizen/Gegencheck-0.14-Bericht.md`), Marius: „Alles, Blocker zuerst“. Der Shop ist ab Welle 1 der Hauptkaufweg, im Koop kaufte jeder für den Host.

**Stand:** gebaut und im Koop gelaufen (01.12.2026, `Testberichte/2026-12-01_0637_Koop.md`: Paare 1, 2, 4 grün, Paar 3 bis auf den Planfehler bei der Armierpistole; `2026-12-01_0831_Koop.md`: Paar 3 grün).Shop fest 70 m vom Kern gebaut (der Spielstand hat vor der Welle keinen Frontweg, deshalb `winkel`/`abstand` im Autotest). Der Mitspieler kauft Bolzenturm und Festplattenabgabe; die Festplatte kommt aus seinem Inventar, nicht aus dem des Hosts. **Nicht geprüft:** Kauf über das Depot bei leerem Inventar im Shop (im Kern-Menü am 30.11. grün), Blick ins Shop-Fenster des Mitspielers (Marius).

**Changelog EN:** Fixed: in co-op the AWESOME Shop now gives purchases to the player who bought them and takes their own Hard Drive when returning one; missing Coupons come from the depot at the Core.

**Changelog DE:** Behoben: Im Koop gibt der AWESOME-Shop Gekauftes an den Spieler, der gekauft hat, und „Festplatte abgeben“ nimmt dessen Festplatte; fehlende Coupons kommen aus dem Depot am Kern.
