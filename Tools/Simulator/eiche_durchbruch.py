"""Durchbruch-Verlustkurve an Spielmessungen eichen (04.12.2026, Spur S Fahrplan 0.15).

Befund Testfenster 1+2 (03.12.): Q im Modell trifft Q im Spiel, die alte Verlustkurve (VerlustQ * qv^p) aber nicht. Im Spiel bleibt der
Verlust klein, bis die Tuerme die Gegner nicht mehr schneller toeten, als sie nachkommen - dann bricht die Welle durch (P12-K1 W5: 29 von
37 Hogs am Kern, 151 Treffer, 44 % Kern). Die Schwelle waechst mit der Turmzahl (die Gegner laufen laenger durchs Feuer).

Modell (strategien.Lauf.kampf, VerlustModell "Durchbruch"):
  Q_krit  = DurchbruchA * Tuerme^DurchbruchB
  Verlust = DurchbruchGrundQ * Q^DurchbruchGrundP + DurchbruchSprung / (1 + exp(-(Q / Q_krit - 1) / DurchbruchBreite))
  danach wie bisher * VerlustBezugKernLP / Kern-LP, KernPanzer, KernSchild (seit 13.12. auch in der Eichung: kern_wirkung)
Q ist das wirksame Q des Modells (Overkill, Mehrziel), je Welle aus dem Nachspiel des Plans (Median ueber Zufaelle). Gemessen wird
der Kernverlust je Welle (messungen.py), abgeschnittene Wellen nicht. Fehlermass: kleinste Quadrate auf dem Verlust.

  python eiche_durchbruch.py [--ab "2026-12-03 11:00"] [--schreiben]
Danach Pflicht: python abgleich.py
"""
import argparse
import json
import math
import os
import random
import shutil
import statistics

import abgleich as ab
import messungen as me
import simulator as sim
import strategie_plaene as sp
import strategien as st

HIER = os.path.dirname(os.path.abspath(__file__))
ANNAHMEN = os.path.join(HIER, "strategie_annahmen.json")
PLAENE = ("P12-K1-Bolzen", "Strat-Gewehr-Tesla", "Strat-MonoBolzen", "Strat-MonoTesla-Vor-W50")
NAMEN = ("DurchbruchGrundQ", "DurchbruchGrundP", "DurchbruchSprung", "DurchbruchA", "DurchbruchB", "DurchbruchBreite")


def nachspiel(name, laeufe=15):
    """Q (wirksam) und Turmzahl je Welle im Modell, Median ueber die Zufaelle; Skala Normal-Kern"""
    pa = me.plan_ausbau(name)
    B, A, Z, katalog, phasen, K, gabeln, _ = st.lade_alles(pa["balance"])
    s = ab.plan_strategie(name)
    wellen = sim.Wellen(B, katalog, phasen, A["Gegner_GrundLP"], "Normal")
    roh = {}
    for i in range(laeufe):
        rng_w = random.Random(7919 + i)
        L = (sp.PlanLauf(s, pa["ausbau"], pa["forschung"], B, Z, K, gabeln, st.Turmwerte(B), st.Wirtschaft(B, Z), "Normal") if s
             else sp.FesterPlanLauf(pa["ausbau"], pa["forschung"], B, Z, K, gabeln, st.Turmwerte(B), st.Wirtschaft(B, Z), "Normal"))
        rng = random.Random(i)
        for n in range(1, pa["bis"] + 1):
            D = Z["WellenGrund"] + Z["WellenJe"] * (n - 1)
            zyk = st.zyklus_min(Z, n, D)
            L.forsche(n, gabeln)
            L.baue(n, zyk, D)
            L.verbrenne(n, zyk, D)
            g, e = wellen.erzeuge(n, rng_w)
            q, _, _ = L.kampf(g, e, n, rng)
            roh.setdefault(n, []).append(q)
            L.kern = max(L.kern, 1.0)   # weiterspielen: verglichen wird der Verlust je Welle, nicht der Verlauf
            L.belohnung(n, len(g), e, n % 10 == 0)
    return {n: statistics.median(v) for n, v in roh.items()}, Z["VerlustBezugKernLP"] / 15000.0


def daten(ab_zeit):
    q_modell, skala = {}, 1.0
    for name in PLAENE:
        q_modell[name], skala = nachspiel(name)
    zeilen = []
    for l in me.laeufe(me.lade_wellen(ab_zeit)):
        if l["plan"] not in q_modell:
            continue
        for w in l["wellen"]:
            q = q_modell[l["plan"]].get(w["welle"])
            if q is None or w["abgeschnitten"]:
                continue
            pz, schild = kern_wirkung(l["plan"], w["welle"])
            zeilen.append(dict(plan=l["plan"], welle=w["welle"], q=q, n=max(1, w["tuerme"]), verl=max(0.0, w["verlust"]) / skala,
                               panzer=pz, schild=schild / skala))
    return zeilen, skala


def kern_wirkung(name, welle):
    """13.12.2026 (Spur S): Der gemessene Verlust ist nach KernPanzer und KernSchild - die Vorhersage muss beides genauso abziehen wie
    strategien.Lauf.kampf. Vorher wurde die rohe Kurve gegen Werte mit Panzer und Schild geeicht (MonoBolzen ab W5/W9) und fiel zu
    niedrig aus. Rueckgabe: Panzerfaktor (1 ohne) und Schild in % des Kerns (0 ohne), Forschung aus dem Plan bis vor dieser Welle."""
    pa = me.plan_ausbau(name)
    B = st.lade_alles(pa["balance"])[0]
    f = set()
    for a, knoten in pa["forschung"].items():
        if a < welle:
            f |= set(knoten)
    pz = B.get("Forschung.KernPanzer.Faktor", 1.3) if "KernPanzer" in f else 1.0
    schild = 100.0 * B.get("Forschung.KernSchild.Menge", 2000) / (B.get("Stufen.Normal.KernLP", 15000) * pz) if "KernSchild" in f else 0.0
    return pz, schild


def vorhersage_roh(z, k):
    gq, gp, sprung, a, b, breite = k
    qk = a * z["n"] ** b
    x = max(-60.0, min(60.0, (z["q"] / qk - 1.0) / max(0.005, breite)))
    return gq * z["q"] ** gp + sprung / (1.0 + math.exp(-x))


def vorhersage(z, k):
    return max(0.0, vorhersage_roh(z, k) / z.get("panzer", 1.0) - z.get("schild", 0.0))


def fehler(zl, k):
    return sum((z["verl"] - vorhersage(z, k)) ** 2 for z in zl)


def suche(zl, k, schritte):
    best, f = list(k), fehler(zl, k)
    while max(schritte) > 1e-3:
        besser = False
        for i, s in enumerate(schritte):
            for d in (s, -s):
                t = list(best)
                t[i] = max(0.001, t[i] + d)
                ft = fehler(zl, t)
                if ft < f:
                    best, f, besser = t, ft, True
        if not besser:
            schritte = [s / 2 for s in schritte]
    return best, f


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ab", default="2026-12-03 11:00")
    ap.add_argument("--schreiben", action="store_true")
    a = ap.parse_args()
    zl, skala = daten(a.ab)
    print(f"{len(zl)} Wellen aus {len(set(z['plan'] for z in zl))} Plaenen ab {a.ab}")
    bestes = None
    for a0 in (0.04, 0.08, 0.12):
        for b0 in (0.5, 0.8, 1.0):
            k, f = suche(zl, [40.0, 2.0, 15.0, a0, b0, 0.05], [10, 0.5, 5, 0.02, 0.2, 0.02])
            if bestes is None or f < bestes[1]:
                bestes = (k, f)
    k, f = bestes
    print("Neu: " + ", ".join(f"{n} {v:.3f}" for n, v in zip(NAMEN, k)) + f" | Fehler {f:.0f}")
    for name in PLAENE:
        w = [z for z in zl if z["plan"] == name]
        if w:
            print(f"  {name:<26} {len(w):3} Wellen, Spiel {statistics.mean(z['verl'] for z in w) * skala:5.1f} %, "
                  f"Modell {statistics.mean(vorhersage(z, k) for z in w) * skala:5.1f} %")
    if a.schreiben:
        roh = json.load(open(ANNAHMEN, encoding="utf-8"))
        shutil.copy(ANNAHMEN, os.path.join(HIER, "Archiv", "strategie_annahmen_vor_eiche_durchbruch.json"))
        quelle = f"eiche_durchbruch.py {len(zl)} Wellen fester Plaene ab {a.ab} (messungen.py), Q aus dem Modell-Nachspiel (FesterPlanLauf), Vorhersage mit KernPanzer und KernSchild 2000 LP"
        roh["VerlustModell"] = {"Wert": "Durchbruch", "Quelle": "04.12.2026 Spur S: Kern bricht im Spiel an einer Schwelle ein, die mit der Turmzahl waechst (Testfenster 1+2)"}
        for n, v in zip(NAMEN, k):
            roh[n] = {"Wert": round(v, 3), "Quelle": quelle}
        json.dump(roh, open(ANNAHMEN, "w", encoding="utf-8"), ensure_ascii=False, indent=2)
        print("geschrieben:", ANNAHMEN, "- jetzt python abgleich.py")


if __name__ == "__main__":
    main()
