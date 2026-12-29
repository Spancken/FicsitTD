"""Spielt die echten Wellen der Messlaeufe Karte-Mess-* im Kampfmodell nach: gleiche Gegner, gleicher Bauplan, gleiche Forschung (28.12.2026).

  python karten_nachspiel.py [--karten Serpentine,Gabelung] [--ab "2026-12-28 13:20"] [--saaten 10] [--kerne 10]

Anders als pruefe_kartenmess.py (Vorhersage mit gewuerfelten Wellen) bleibt so nur der Fehler des Kampfmodells uebrig. Quelle sind
Wellenplaene.csv und Metriken.csv im Spielstand-Ordner, je Karte der letzte Lauf ab --ab. Reine Anzeige, kein Urteil."""
import argparse
import concurrent.futures as cf
import csv
import json
import os
import random
import re
import statistics

import kartenkampf as kk
import karten_messplaene as mp
import messungen as me
import sim_karten as sk
import strategien as st

ORDNER = os.path.join(me.SAVED, "FicsitTD")
BLOECKE = ((1, 10), (11, 20), (21, 30), (31, 40), (41, 50))


def letzter_lauf(datei, karte, ab, kodierung, vor="Karte-Mess-"):
    """Zeilen des letzten Laufs dieser Karte: beginnt mit der letzten Welle 1"""
    z = [r for r in csv.DictReader(open(os.path.join(ORDNER, datei), encoding=kodierung), delimiter=";")
         if r["Plan"] == vor + karte and r["Zeit"] >= ab]
    start = max((i for i, r in enumerate(z) if int(r["Welle"]) == 1), default=0)
    return {int(r["Welle"]): r for r in z[start:]}


def gegner(zeile):
    g = []
    for teil in zeile["Gegner"].split("|"):
        name, rest = teil.split("=")
        for x in rest.split(","):
            lp, zahl = x.split("x")
            g += [(name, float(lp))] * int(zahl)
    return g


def bauplan(karte, vor="Karte-Mess-"):
    """aus dem gespielten Testplan je Abschnitt: neue Tuerme, Level, Munition, Forschung"""
    k, rezept = kk.Karte(karte), {v: a for a, v in mp.REZEPT.items()}
    leer = lambda: {"neu": [], "himmel": 0, "level": {}, "mun": {}, "forschung": []}
    p, w, level, mun = {0: leer()}, 0, {}, {}
    for s in json.load(open(os.path.join(st.REPO, "Tests", "Plaene", f"{vor}{karte}.json"), encoding="utf-8-sig"))["Schritte"]:
        if "wellenlauf" in s:
            w = s["wellenlauf"]
            p[w] = leer()
        a = p[w]
        if "erforsche" in s:
            a["forschung"].append(s["erforsche"])
        if s.get("aufwerten"):
            level[s["aufwerten"]], mun[s["aufwerten"]] = s["level"], rezept[s["rezept"]]
        if s.get("baue") == "Himmelsturm":
            a["himmel"] += 1
        elif "baue" in s:
            level[s["baue"]], mun[s["baue"]] = s["level"], rezept[s["rezept"]]
            a["neu"].append((s["baue"], k.plaetze.index(tuple(s["zelle"]))))
        a["level"], a["mun"] = dict(level), dict(mun)
    return p


def modellspieler(karte, vor):
    """Nummer des Modellspielers und Stufe aus dem Testplan. Die Gabelungen (Tesla Kettenblitz oder Ueberlast, Nobelisk Gas oder Puls) haengen
    daran; bis 28.12.2026 abends galt hier immer Nr. 216, der Probelauf Spirale (Ueberlast) lag dadurch 25 % zu niedrig"""
    s = json.load(open(os.path.join(st.REPO, "Tests", "Plaene", f"{vor}{karte}.json"), encoding="utf-8-sig"))
    nr = int(re.search(r"(?:Modellspieler|Bauplan) Nr\. (\d+)", s["_Hinweis"])[1])
    return nr, {v: k for k, v in mp.STUFEN_NR.items()}[s["NeuesSpiel"]["Stufe"]]


def lauf(auftrag):
    karte, ab, saat, vor = auftrag
    D = sk.daten()
    nr, mp.STUFE = modellspieler(karte, vor)
    B = mp.werte(D, karte)
    L = mp.neuer_lauf(D, B, karte, D["liste"][nr], mp.PlanLauf)
    wellen, p = letzter_lauf("Wellenplaene.csv", karte, ab, "utf-8", vor), bauplan(karte, vor)
    L.tuerme, L.platz, L.erforscht, L.takt = [], [], set(), 0
    rng, aus = random.Random(saat), {}
    for n in range(1, 51):
        if n - 1 in p:
            a = p[n - 1]
            L.erforscht |= set(a["forschung"])
            L.platz += [q for _, q in a["neu"]]
            L.fest = a["mun"]
            L.tuerme = [(t, a["level"][t]) for t, _ in L.tuerme] + [(t, a["level"][t]) for t, _ in a["neu"]]
            L.himmelstuerme += a["himmel"]
        if n in wellen:
            L.versorgung, L.kern = 1.0, 1e7   # Messlauf: Munition voll, Kern faellt nicht
            boden = L.kampf(gegner(wellen[n]), 0, n, rng)[2]
            aus[n] = (boden, L.flieger_schaden(n), L.dauer)
    return karte, aus


def main():
    a = argparse.ArgumentParser()
    a.add_argument("--karten", default=",".join(kk.KARTEN))
    a.add_argument("--ab", default="2026-12-28 13:20")
    a.add_argument("--saaten", type=int, default=10)
    a.add_argument("--kerne", type=int, default=10)
    a.add_argument("--plan", default="Karte-Mess-", help="Anfang des Plannamens, z. B. Karte-Probe-")
    a = a.parse_args()
    karten = a.karten.split(",")
    with cf.ProcessPoolExecutor(a.kerne) as ex:
        erg = list(ex.map(lauf, [(k, a.ab, s, a.plan) for k in karten for s in range(a.saaten)]))
    for k in karten:
        ist, laeufe = letzter_lauf("Metriken.csv", k, a.ab, "utf-8-sig", a.plan), [x for q, x in erg if q == k]
        if not laeufe or not ist:
            print(f"{k}: kein Lauf")
            continue
        verlust = lambda w: float(ist[w]["Kernverlust_Proz"])
        wellen = [w for w in sorted(laeufe[0]) if w in ist]
        print(f"\n{k}: Lauf ab {ist[wellen[0]]['Zeit']}\n| Welle | Kernschaden Spiel % | Modell % (Spanne), mit Fliegern | Dauer Spiel / Modell s |\n|---|---|---|---|")
        je = {w: [x[w][0] + x[w][1] for x in laeufe] for w in wellen}
        for w in wellen:
            if verlust(w) >= 0.5 or statistics.mean(je[w]) >= 0.5:
                print(f"| {w} | {verlust(w):.1f} | {statistics.mean(je[w]):.1f} ({min(je[w]):.0f}-{max(je[w]):.0f}) "
                      f"| {float(ist[w]['Dauer_s']):.0f} / {statistics.mean(x[w][2] for x in laeufe):.0f} |")
        print("Summen Spiel / Modell: " + ", ".join(
            f"W{von}-{bis} {sum(verlust(w) for w in wellen if von <= w <= bis):.0f} / {sum(statistics.mean(je[w]) for w in wellen if von <= w <= bis):.0f}"
            for von, bis in BLOECKE))


if __name__ == "__main__":
    main()
