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

14.12.2026 (Nacheichung ab W12, Nachmessung 13.12. abends): Bis dahin lagen nur Messungen bis etwa W12 in der Eichung, Gewehr+Flamme
und Gewehr+Nobelisk gar nicht. Ab W12 rechnete das Modell bei gleichem Q bis doppelt so viel Verlust wie das Spiel, je nach Turmart
verschieden (Nobelisk-Flaechenwirkung). Deshalb:
  - alle Plaene mit festem Ausbau (PLAENE), auch Gewehr+Flamme und Gewehr+Nobelisk;
  - Laeufe frueherer Balance-Staende (messungen.BALANCE_STAENDE) werden mit der damaligen Balance nachgespielt, der Verlust auf den
    Normal-Kern der jeweiligen Zeit umgerechnet;
  - --je-turmart eicht die Faktoren Mehrziel_<Typ> mit: Q' = Q / (1 + Summe Anteil_Typ * (r_Typ - 1)), Anteil = Anteil der Turmart
    an K im Modell (strategien.Lauf.k_anteil). Geschrieben wird Mehrziel_Typ * r_Typ. Gewehr bleibt Bezug (1).
    Weil neue Mehrziel-Faktoren das Q im Nachspiel aendern, nach dem Schreiben ein zweites Mal eichen (Q ist dann frisch).
  - Grenzen fuer alle Werte: ohne sie wanderten GrundQ und GrundP gemeinsam ins Unendliche (flacher Grat im Fehler).

  python eiche_durchbruch.py [--ab "2026-12-03 11:00"] [--je-turmart] [--schreiben]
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
PLAENE = ("P12-K1-Bolzen", "Strat-Gewehr-Tesla", "Strat-MonoBolzen", "Strat-MonoTesla-Vor-W50", "Strat-Gewehr-Flamme", "Strat-Gewehr-Nobelisk")
NAMEN = ("DurchbruchGrundQ", "DurchbruchGrundP", "DurchbruchSprung", "DurchbruchA", "DurchbruchB", "DurchbruchBreite")
TYPEN = ("Bolzenturm", "Nobelisk-Werfer", "Flammenwerfer", "Teslaspule")
# Laeufe frueherer Balance-Staende mit den damaligen Werten nachspielen (14.12.: messungen.BALANCE_STAENDE statt ALT_BIS/ALT_BALANCE)
GRENZEN = [(1, 400), (0.5, 4.0), (0, 60), (0.02, 1.0), (0.0, 1.5), (0.005, 0.5)] + [(0.3, 3.0)] * len(TYPEN)


def nachspiel(name, stand, laeufe=15):
    """Je Welle: Median Q (wirksam) und Median Anteil je Turmart an K im Modell; dazu Normal-Kern-LP der Zeit.
    stand: Abweichungen des Balance-Stands (messungen.balance_stand), die Plan-Overrides gehen vor."""
    pa = me.plan_ausbau(name)
    bal = dict(stand)
    bal.update(pa["balance"])
    B, A, Z, katalog, phasen, K, gabeln, _ = st.lade_alles(bal)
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
            roh.setdefault(n, []).append((q, dict(L.k_anteil)))
            L.kern = max(L.kern, 1.0)   # weiterspielen: verglichen wird der Verlust je Welle, nicht der Verlauf
            L.belohnung(n, len(g), e, n % 10 == 0)
    werte = {n: (statistics.median(x[0] for x in v), [statistics.median(x[1].get(t, 0.0) for x in v) for t in TYPEN]) for n, v in roh.items()}
    return werte, B.get("Stufen.Normal.KernLP", 20000), B, pa


def daten(ab_zeit):
    """Zeilen je Welle; Verlust und Schild in % des Bezugskerns (VerlustBezugKernLP), wie die Kurve rechnet"""
    Z = st.lade_alles()[2]
    bezug = Z.get("VerlustBezugKernLP", 20000)
    spiele, zeilen = {}, []
    for l in me.laeufe(me.lade_wellen(ab_zeit)):
        if l["plan"] not in PLAENE:
            continue
        nr, stand = me.balance_stand(l["start"])
        alt = nr < len(me.BALANCE_STAENDE)
        if (l["plan"], nr) not in spiele:
            spiele[(l["plan"], nr)] = nachspiel(l["plan"], stand)
        werte, kern_lp, B, pa = spiele[(l["plan"], nr)]
        skala = bezug / kern_lp
        for w in l["wellen"]:
            if w["welle"] not in werte or w["abgeschnitten"]:
                continue
            q, anteil = werte[w["welle"]]
            pz, schild = kern_wirkung(B, pa, w["welle"], kern_lp)
            zeilen.append(dict(plan=l["plan"], neu=not alt, welle=w["welle"], q=q, anteil=anteil, n=max(1, w["tuerme"]),
                               verl=max(0.0, w["verlust"]) / skala, panzer=pz, schild=schild / skala))
    return zeilen


def kern_wirkung(B, pa, welle, kern_lp):
    """13.12.2026 (Spur S): Der gemessene Verlust ist nach KernPanzer und KernSchild - die Vorhersage muss beides genauso abziehen wie
    strategien.Lauf.kampf. Vorher wurde die rohe Kurve gegen Werte mit Panzer und Schild geeicht (MonoBolzen ab W5/W9) und fiel zu
    niedrig aus. Rueckgabe: Panzerfaktor (1 ohne) und Schild in % des Kerns der Zeit (0 ohne), Forschung aus dem Plan bis vor der Welle."""
    f = set()
    for a, knoten in pa["forschung"].items():
        if a < welle:
            f |= set(knoten)
    pz = B.get("Forschung.KernPanzer.Faktor", 1.3) if "KernPanzer" in f else 1.0
    schild = 100.0 * B.get("Forschung.KernSchild.Menge", 2000) / (kern_lp * pz) if "KernSchild" in f else 0.0
    return pz, schild


def vorhersage_roh(z, k):
    gq, gp, sprung, a, b, breite = k[:6]
    q = z["q"]
    if len(k) > 6:
        q /= max(0.05, 1.0 + sum(s * (r - 1.0) for s, r in zip(z["anteil"], k[6:])))
    qk = a * z["n"] ** b
    x = max(-60.0, min(60.0, (q / qk - 1.0) / max(0.005, breite)))
    return gq * q ** gp + sprung / (1.0 + math.exp(-x))


def vorhersage(z, k):
    return max(0.0, vorhersage_roh(z, k) / z.get("panzer", 1.0) - z.get("schild", 0.0))


def fehler(zl, k):
    return sum((z["verl"] - vorhersage(z, k)) ** 2 for z in zl)


def suche(zl, k, schritte, maxrunden=4000):
    best, f, runden = list(k), fehler(zl, k), 0
    while max(schritte) > 1e-3 and runden < maxrunden:
        runden += 1
        besser = False
        for i, s in enumerate(schritte):
            for d in (s, -s):
                t = list(best)
                lo, hi = GRENZEN[i]
                t[i] = min(hi, max(lo, t[i] + d))
                ft = fehler(zl, t)
                if ft < f - 1e-9:
                    best, f, besser = t, ft, True
        if not besser:
            schritte = [s / 2 for s in schritte]
    return best, f


def bericht(zl, k, titel):
    print(f"{titel}: Fehler {fehler(zl, k):.0f}")
    for name in PLAENE:
        for neu in (False, True):
            w = [z for z in zl if z["plan"] == name and z["neu"] == neu]
            if not w:
                continue
            teile = []
            for marke, ws in (("bis W12", [z for z in w if z["welle"] <= 12]), ("ab W13", [z for z in w if z["welle"] > 12])):
                if ws:
                    teile.append(f"{marke} Spiel {statistics.mean(z['verl'] for z in ws):5.1f} Modell {statistics.mean(vorhersage(z, k) for z in ws):5.1f}")
            print(f"  {name:<24} {'neu' if neu else 'alt'} {len(w):3} Wellen | " + " | ".join(teile))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ab", default="2026-12-03 11:00")
    ap.add_argument("--je-turmart", action="store_true", help="Mehrziel-Faktoren je Turmart mit eichen")
    ap.add_argument("--schreiben", action="store_true")
    a = ap.parse_args()
    roh = json.load(open(ANNAHMEN, encoding="utf-8"))
    zl = daten(a.ab)
    print(f"{len(zl)} Wellen aus {len(set(z['plan'] for z in zl))} Plaenen ab {a.ab}")
    jetzt = [roh[n]["Wert"] for n in NAMEN]
    bericht(zl, jetzt, "Stand jetzt")
    zusatz = [1.0] * len(TYPEN) if a.je_turmart else []
    bestes = None
    for start in (jetzt, [80.0, 1.8, 9.0, 0.08, 0.78, 0.05], [40.0, 2.0, 15.0, 0.12, 0.5, 0.05]):
        k, f = suche(zl, list(start) + zusatz, [20, 0.3, 5, 0.02, 0.1, 0.02] + [0.2] * len(zusatz))
        if bestes is None or f < bestes[1]:
            bestes = (k, f)
    k, f = bestes
    print("Neu: " + ", ".join(f"{n} {v:.3f}" for n, v in zip(NAMEN + tuple(f"r_{t}" for t in TYPEN), k)))
    bericht(zl, k, "Neu geeicht")
    if a.schreiben:
        shutil.copy(ANNAHMEN, os.path.join(HIER, "Archiv", "strategie_annahmen_vor_eiche_durchbruch.json"))
        quelle = (f"eiche_durchbruch.py {len(zl)} Wellen fester Plaene ab {a.ab} (messungen.py), Q aus dem Modell-Nachspiel, "
                  f"Laeufe frueherer Balance-Staende mit der damaligen Balance, Vorhersage mit KernPanzer und KernSchild 2000 LP"
                  + (", Mehrziel je Turmart mitgeeicht" if a.je_turmart else ""))
        roh["VerlustModell"] = {"Wert": "Durchbruch", "Quelle": "04.12.2026 Spur S: Kern bricht im Spiel an einer Schwelle ein, die mit der Turmzahl waechst (Testfenster 1+2)"}
        for n, v in zip(NAMEN, k):
            roh[n] = {"Wert": round(v, 3), "Quelle": quelle}
        if a.je_turmart:
            for t, r in zip(TYPEN, k[6:]):
                alt = roh[f"Mehrziel_{t}"]["Wert"]
                roh[f"Mehrziel_{t}"] = {"Wert": round(alt * r, 3), "Quelle": f"{quelle}: bisher {alt} x {r:.3f}"}
        json.dump(roh, open(ANNAHMEN, "w", encoding="utf-8"), ensure_ascii=False, indent=2)
        print("geschrieben:", ANNAHMEN, "- jetzt python abgleich.py" + (" (vorher ein zweites Mal eichen: Q ist neu)" if a.je_turmart else ""))


if __name__ == "__main__":
    main()
