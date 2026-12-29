"""Prueft das Karten-Kampfmodell (kartenkampf.py) gegen die Prueflaeufe Karte-Pruefstand-* und Karte-Flieger.

  python pruefe_kartenkampf.py [--ab 2026-12-20] [--kerne 12]     Tabelle je Karte und Wellengruppe, Exit 1 bei verfehlten Grenzen

Vergleich je gespielter Welle (Gegnerliste aus Wellenplaene.csv): Dauer der Welle, naechste Annaeherung an den Kern (Luftlinie) und Wirkung
je Turmart (Schaden je Sekunde / Nenn-DPS, Turmbilanz.csv). Wellen ab 10, davor sind die Zeiten zu kurz zum Messen."""
import argparse
import concurrent.futures as cf
import csv
import glob
import json
import os
import statistics
import sys

import numpy as np

import kartenkampf as kk
import messungen as me
import strategien as st

BERICHTE = r"D:\OneDrive\Claude\Claude Modding\Satisfactory\Testberichte"
SAVED = os.path.join(me.SAVED, "FicsitTD")
NAME = {"Stinger_Child": "Char_Stinger_Child_C", "Johnny": "Char_CaveStinger_Johnny_C"}


def plan_tuerme(plan):
    p = json.load(open(os.path.join(st.REPO, "Tests", "Plaene", plan + ".json"), encoding="utf-8-sig"))
    karte = p["NeuesSpiel"]["Karte"]
    return karte, [(s["baue"], int(s["level"]), int(s["anzahl"])) for s in p["Schritte"] if "baue" in s and s.get("plaetze")]


def lade(ab):
    wellen = {}
    for r in csv.DictReader(open(os.path.join(SAVED, "Wellenplaene.csv"), encoding="utf-8"), delimiter=";"):
        if r["Plan"].startswith(("Karte-Pruefstand", "Karte-Flieger")) and r["Zeit"] >= ab:
            g = []
            for teil in r["Gegner"].split("|"):
                n, rest = teil.split("=")
                for x in rest.split(","):
                    l, z = x.split("x")
                    g += [(n, float(l))] * int(z)
            wellen.setdefault((r["Plan"], int(r["Welle"])), []).append((r["Zeit"], g))
    bilanz = me.sichere_fronten([])[1]
    aus, gesehen = [], set()
    for f in sorted(glob.glob(os.path.join(BERICHTE, "*Metriken.csv"))):
        for r in csv.DictReader(open(f, encoding="utf-8-sig"), delimiter=";"):
            pl, w = r.get("Plan") or "", int(r["Welle"])
            if (pl, w) not in wellen or (pl, r["Zeit"]) in gesehen or r["Zeit"] < ab:
                continue
            gesehen.add((pl, r["Zeit"]))
            vor = [x for x in wellen[(pl, w)] if x[0] <= r["Zeit"]]
            if not vor or len(vor[-1][1]) != int(r["Gegner"]):
                continue
            b = me.archiv_der_welle({"zeit": r["Zeit"], "welle": w}, bilanz) if False else next(
                (v for (z, bw), v in bilanz.items() if bw == w and abs(sek(z) - sek(r["Zeit"])) <= 5), {})
            aus.append({"zeit": r["Zeit"], "plan": pl, "welle": w, "gegner": vor[-1][1], "dauer": float(r["Dauer_s"]), "nah": float(r["Naechste_m"]),
                        "k": float(r["K_DPS"]), "bilanz": {t: x[3] for t, x in b.items()}})
    return aus


def sek(z):
    d, u = z.split(" ")
    h, m, s = u.split(":")
    j, mo, t = d.split("-")
    return ((int(j) * 372 + int(mo) * 31 + int(t)) * 24 + int(h)) * 3600 + int(m) * 60 + int(s)


_C = {}


def rechne(e):
    if not _C:
        B, A, Z, katalog, phasen, K, gabeln, q = st.lade_alles(None, "091")
        _C.update(B=B, tw=st.Turmwerte(B))
    B, tw = _C["B"], _C["tw"]
    name, auf = plan_tuerme(e["plan"])
    karte = _C.setdefault(name, kk.Karte(name))
    platz = kk.pruefstand_plaetze(karte, auf)
    tuerme = [kk.turmdaten(tw, typ, lv, st.MUNITION[typ][0], st.MUNITION[typ][0][3] or st.ART[typ], False, {}, (p[0] * 8.0, p[1] * 8.0), B)
              for typ, lv, p in platz if typ != "Himmelsturm"]
    # Prueflauf: 200 l Treibstoff je Welle und Flammenwerfer = 3 Flammen (Log "3 Schuss"), kein Rohr angeschlossen
    r = kk.simuliere(karte, tuerme, e["gegner"], e["welle"], B, np.random.default_rng(e["welle"]), unverwundbar=True, schuss_max={"Flammenwerfer": 3})
    r["k"] = sum(t["dps"] for t in tuerme)
    return r


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ab", default="2026-12-20")
    ap.add_argument("--bis", default="2099")
    ap.add_argument("--kerne", type=int, default=12)
    a = ap.parse_args()
    daten = [e for e in lade(a.ab) if e["welle"] >= 10 and e["zeit"] < a.bis]
    with cf.ProcessPoolExecutor(a.kerne) as ex:
        erg = list(ex.map(rechne, daten))
    print(f"{len(daten)} Wellen ab {a.ab}")
    print("| Plan | Wellen | n | Dauer Spiel / Modell | naechste m Spiel / Modell | " + " | ".join(st.TURM_TYPEN) + " |")
    print("|---" * 10 + "|")
    gut = True
    for plan in sorted({e["plan"] for e in daten}):
        for von, bis in ((10, 12), (20, 22), (30, 32), (43, 46), (49, 50)):
            idx = [i for i, e in enumerate(daten) if e["plan"] == plan and von <= e["welle"] <= bis]
            if not idx:
                continue
            md = lambda f: statistics.mean(f(i) for i in idx)
            ds, dm = md(lambda i: daten[i]["dauer"]), md(lambda i: erg[i]["dauer"])
            ns, nm = md(lambda i: daten[i]["nah"]), md(lambda i: erg[i]["naechste"])
            sp = []
            for t in st.TURM_TYPEN:
                j = [i for i in idx if t in daten[i]["bilanz"] and t in erg[i]["wirkung"]]
                sp.append(f"{statistics.mean(daten[i]['bilanz'][t] for i in j):.2f} / {statistics.mean(erg[i]['wirkung'][t] for i in j):.2f}" if j else "-")
            if von >= 30 and (abs(dm / ds - 1) > 0.2 or abs(nm - ns) > 12):
                gut = False
            print(f"| {plan[6:]} | W{von}-{bis} | {len(idx)} | {ds:.0f} / {dm:.0f} | {ns:.0f} / {nm:.0f} | " + " | ".join(sp) + " |")
    print("K_DPS Spiel / Modell:", {e["plan"][6:]: (e["k"], round(r["k"])) for e, r in zip(daten, erg)})
    print("GEPRUEFT" if gut else "GRENZEN VERFEHLT (Dauer +-20 %, Naehe +-12 m ab W30)")
    return 0 if gut else 1


if __name__ == "__main__":
    sys.exit(main())
