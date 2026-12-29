"""Vergleicht die Karten-Messlaeufe im Spiel (Plaene Karte-Mess-*) mit der vorher gespeicherten Vorhersage (karten_mess_vorhersage.json).

  python pruefe_kartenmess.py [--datei <Metriken.csv>]     ohne Angabe: neuester Bericht mit einem Karte-Mess-Plan

Zeigt je Welle Kernschaden (% der Kern-LP) und Dauer, Spiel gegen Modell. Das Skript urteilt nicht ueber bestanden, es ist reine Anzeige."""
import argparse
import csv
import glob
import json
import os

BERICHTE = r"D:\OneDrive\Claude\Claude Modding\Satisfactory\Testberichte"
HIER = os.path.dirname(os.path.abspath(__file__))
GRUPPEN = ((1, 10), (11, 20), (21, 30), (31, 40), (41, 50))


def zeilen(datei):
    return [r for r in csv.DictReader(open(datei, encoding="utf-8-sig"), delimiter=";") if (r.get("Plan") or "").startswith("Karte-Mess-")]


def main():
    a = argparse.ArgumentParser()
    a.add_argument("--datei")
    a = a.parse_args()
    dateien = [a.datei] if a.datei else sorted(glob.glob(os.path.join(BERICHTE, "*Metriken.csv")), key=os.path.getmtime, reverse=True)
    datei = next((f for f in dateien if zeilen(f)), None)
    if not datei:
        raise SystemExit("Kein Bericht mit einem Karte-Mess-Plan gefunden")
    print("Bericht:", datei)
    vorhersage = json.load(open(os.path.join(HIER, "karten_mess_vorhersage.json"), encoding="utf-8"))
    for karte, v in vorhersage.items():
        r = {int(x["Welle"]): x for x in zeilen(datei) if x["Plan"] == "Karte-Mess-" + karte} if isinstance(v, dict) else {}
        if not r:
            continue
        zahl = lambda w, s: float(r[w][s].replace(",", "."))
        print(f"\n{karte}: {len(r)} Wellen, letzte {max(r)}")
        print("Welle | Kernschaden Spiel | Modell | Dauer Spiel | Modell | naechste m | Munitionsnot s")
        for w in sorted(r):
            ist, soll = zahl(w, "Kernverlust_Proz"), v["Boden"][w - 1]
            if ist >= 0.5 or soll >= 0.5 or w % 10 == 0:
                print(f"{w:5} | {ist:17.1f} | {soll:6.1f} | {zahl(w, 'Dauer_s'):11.0f} | {v['Dauer_s'][w - 1]:6.0f} | {zahl(w, 'Naechste_m'):10.1f} | {zahl(w, 'Hungrig_s'):.0f}")
        for von, bis in GRUPPEN:
            g = [w for w in r if von <= w <= bis]
            if g:
                print(f"  W{von}-{bis}: Kernschaden Spiel {sum(zahl(w, 'Kernverlust_Proz') for w in g):.0f} %, Modell {sum(v['Boden'][w - 1] for w in g):.0f} %;"
                      f" Dauer Spiel {sum(zahl(w, 'Dauer_s') for w in g):.0f} s, Modell {sum(v['Dauer_s'][w - 1] for w in g):.0f} s")


if __name__ == "__main__":
    main()
