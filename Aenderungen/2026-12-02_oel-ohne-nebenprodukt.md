---
titel: Raffinerie ohne festes Nebenprodukt – Feldrezepte Treibstoff und Schwerölrückstand, Resttreibstoff, Nebenprodukte auf der MAM-Karte
typ: geaendert
modi: einsatz, endlos, abwehr
sichtbar: ja
doku: ja
simulation: nicht-noetig
tests: Oel-Feldrezepte, Fabrik-S2
experiment:
---

**Was:**
- Zwei FICSIT-Feldrezepte in der Raffinerie (`Scripts/create_einsatz_recipes.py`, Assets `Content/Recipes/Recipe_TD_Treibstoff`, `Recipe_TD_Schweroel`), je 6 s:
  - **Treibstoff (FICSIT-Feldrezept):** 6 m³ Rohöl → 4 m³ Treibstoff (60 → 40 m³/min). Mengen wie das Spielrezept `Recipe_LiquidFuel`, nur ohne die 3 Polymerharz je Takt (30/min). Rohöl je Treibstoff bleibt gleich, der Spieler verliert nichts.
  - **Schwerölrückstand (FICSIT-Feldrezept):** 3 m³ Rohöl → 4 m³ Schwerölrückstand (30 → 40 m³/min). Mengen wie das Alternativrezept `Recipe_Alternate_HeavyOilResidue`, ohne dessen 2 Harz je Takt; genau die Annahme, mit der der Simulator schon rechnete.
- Forschung (`Scripts/create_research.py`, Assets `Content/Research/*` und `TDForschungInfo.inl` neu erzeugt):
  - Knoten **Treibstoffkraftwerk** und **Flammenwerfer** schalten das Feldrezept Treibstoff frei statt `Recipe_LiquidFuel` (im Einsatz ersetzt).
  - Knoten **Raffinerie** bringt zusätzlich das Feldrezept Schwerölrückstand und das Spielrezept **Resttreibstoff** (`Recipe_ResidualFuel`, 60 m³ Schweröl → 40 m³ Treibstoff): Der Schweröl-Rest aus Kunststoff und Gummi wird Treibstoff.
  - Knotentexte Raffinerie, Treibstoffkraftwerk, Flammenwerfer, Petrolkoks („Rückstand aus Kunststoff und Gummi“, Treibstoff hinterlässt keinen mehr) angepasst, Englisch in `uebersetzung_en.json` / `TDTexteEn.inl` (über `ergaenze_en_forschung.py`).
  - MAM-Karte „Herstellung“ nennt Nebenprodukte: neue Zeile „Nebenprodukt: … Es braucht einen Abnehmer, sonst läuft die Maschine voll und steht.“ Betroffen heute: Raketentreibstoff (1 Kompaktkohle) und ionisierter Treibstoff (2 Kompaktkohle). Die Karte des Ölschlick-Felds nannte bisher das Kunststoff-Rezept („3 m³ Rohöl ergibt 1 m³ Schwerölrückstand“, Kunststoff verschwiegen), jetzt das Feldrezept (3 → 4 m³). Resttreibstoff zählt als Nebenweg und ersetzt auf den Karten nicht den Weg aus Rohöl (`NEBENWEGE`).
- Fabrik-Prüfstand (`TDFabrikPruefstand.cpp`, `BaueTreibstoff`): baut wie der Spieler mit dem Feldrezept, das Harzlager entfällt, wenn das Rezept kein festes Produkt neben dem Treibstoff hat. Logzeile `Fabrik: Treibstoff mit Recipe_TD_Treibstoff_C (ohne Nebenprodukt)`.
- Simulator (`Tools/Simulator/strategien.py`): Rezepte Schwerölrückstand (3 → 4) und Treibstoff (6 → 4) standen schon so drin; Kommentar nennt jetzt die echten Feldrezepte. Zahlen unverändert, deshalb kein neuer Simulatorlauf nötig.
- Alte Spielstände: behalten `Recipe_LiquidFuel` (Erforschtes bleibt) und bekommen die neuen Rezepte beim Laden über das vorhandene Nachziehen (`TDForschung::GibStilleRezepte`, Logzeile „Forschung nachgezogen: …“).

**Warum:** Marius 02.12.2026, Entscheidungen 1 und 2 zu `Notizen/Konzept-Livetest-Punkte-2026-12-02.md` (Option 1A, Spielrezept Treibstoff im Einsatz ersetzen). Ursache laut Konzept 1.3: Für Polymerharz gibt es im Einsatz keinen Abnehmer (Schredder bewusst gesperrt), eine Treibstoff-Raffinerie lief nach rund 6,7 min (200 Harz / 30 je min) voll und stand. Der Schredder bleibt zu (keine Uhr in der Bauphase).

**Stand:** gebaut (Editor kompiliert), im Spiel nicht getestet. Rezept-Assets per Editor-Python erzeugt (`E:\Modding\Logs\create_einsatz_recipes.txt`), Forschung neu erzeugt (`E:\Modding\Logs\create_research.txt`: Raffinerie 9 Rezepte, Kohlekraftwerk 7, keine Warnung „Rezept fehlt“). Nicht paketiert. Offen: Dass die Raffinerie mit dem Feldrezept im Spiel dauerhaft läuft, zeigt erst `Fabrik-S2` (neue Prüfung); ein Plan für einen alten Stand mit `Recipe_LiquidFuel` fehlt (keine Spielstand-Vorlage).

**Stand 02.12. nachmittags:** paketiert, **im Log belegt**: Plan `Oel-Feldrezepte` bestanden (Paket `Livetest0212`, Bericht `Testberichte/2026-12-02_1506_Livetest0212.md`). Wartet auf Ingame-Test: Raffinerie im eigenen Spiel über mehrere Wellen.

**Changelog EN:** Refinery without leftovers: FICSIT field recipes for Fuel and Heavy Oil Residue produce no Polymer Resin, so refineries no longer clog up. Residual Fuel (Heavy Oil Residue to Fuel) comes with the Refinery research. MAM cards now name by-products.

**Changelog DE:** Raffinerie ohne Reste: FICSIT-Feldrezepte für Treibstoff und Schwerölrückstand erzeugen kein Polymerharz, Raffinerien laufen nicht mehr voll. Resttreibstoff (Schwerölrückstand zu Treibstoff) kommt mit der Forschung Raffinerie. Die MAM-Karten nennen Nebenprodukte.
