"""Eichung des Verlustmodells Kernzone (21.12.2026, Konzept Notizen/Konzept-Modell-Kernzone-2026-12-21.md, Marius: "Ja, umsetzen").

Das Modell (strategien.kernzone_verlust) rechnet den Kernverlust einer Welle in zwei Schritten:
  1. Ankunft: Anteil der Gegner je Front am Angriffsring, logistisch in ln Q im Anmarsch (Nenn-DPS x Anmarsch_<Typ>).
  2. Schaden je Ankoemmling: Angriffsrate x Rest-LP / (Nenn-DPS x AmKern_<Typ>), mehr gleichzeitige Ankoemmlinge teilen das Feuer.
Eichziele: Kernverlust je Welle (Metriken.csv, wie eiche_durchbruch.py) und Ankunft je Front (Fronten-Archiv, Zeilen "Fronten Welle").
Die Wirkung je Turmart startet bei der Messung (strategien.KERNZONE_MESSUNG) und hat einen Zug dorthin; Bolzenturm bleibt fest (Massstab).

--kreuz: je Plan werden die Laeufe nach Startzeit nummeriert; je Nummer ohne diese Laeufe eichen und an ihnen pruefen (Phasen gegen die
Toleranz aus streuung.json wie abgleich.py), verglichen mit dem heutigen Modell auf denselben Wellen. Angenommen wird nur, was dort besteht.
--schreiben traegt die Werte und VerlustModell "Kernzone" in strategie_annahmen.json ein (Sicherung unter Archiv/).

  python eiche_kernzone.py [--ab "2026-12-03 11:00"] [--kreuz] [--schreiben]
"""
import argparse
import json
import math
import os
import random
import shutil
import statistics

import abgleich as ab
import eiche_durchbruch as ei
import messungen as me
import simulator as sim
import strategie_plaene as sp
import strategien as st

HIER = os.path.dirname(os.path.abspath(__file__))
ANNAHMEN = os.path.join(HIER, "strategie_annahmen.json")
FREI = ("Gewehrturm", "Nobelisk-Werfer", "Flammenwerfer", "Teslaspule")   # Bolzenturm fest: Massstab der Wirkung
NAMEN = (("KernzoneP0", 0.3, (0.0, 0.8)), ("KernzoneX0", 0.5, (0.02, 10.0)), ("KernzoneBreite", 0.5, (0.05, 3.0)),
         ("KernzoneBeta", 0.3, (0.0, 1.5)), ("KernzoneRest", 0.5, (0.02, 5.0)), ("KernzoneN1", 30.0, (1.0, 1000.0)),
         ("KernAngriffSpitter", 0.5, (0.05, 3.0)), ("KernAngriffStinger", 1.2, (0.1, 5.0))) + \
        tuple((f"Anmarsch_{t}", st.KERNZONE_MESSUNG[t][0], (st.KERNZONE_MESSUNG[t][0] / 5, st.KERNZONE_MESSUNG[t][0] * 5)) for t in FREI) + \
        tuple((f"AmKern_{t}", st.KERNZONE_MESSUNG[t][1], (st.KERNZONE_MESSUNG[t][1] / 5, st.KERNZONE_MESSUNG[t][1] * 5)) for t in FREI) + \
        tuple((f"Mitwirkung_{t}", st.KERNZONE_MITWIRKUNG[t], (0.02, 1.0)) for t in st.KERNZONE_TYPEN)
NK = 8                    # die ersten NK Werte sind Kurve und Kern, danach Wirkung je Turmart
PRIOR = 2000.0            # Fehlereinheiten je ln(Wirkung / Messung)^2
ANKUNFT_GEWICHT = 0.3     # Gewicht des Ankunftsfehlers (Prozentpunkte^2, je Front nach Gegnerzahl / 20)
LAEUFE = 3


def nachspiel(name, stand, z_stand=None, feste_wellen=None):
    """Je Welle die Kennzahlen des Kernzone-Modells (Liste ueber LAEUFE Nachspiele), Normal-Kern-LP, Balance, Plan"""
    pa = me.plan_ausbau(name)
    bal = dict(stand)
    bal.update(pa["balance"])
    B, A, Z, katalog, phasen, K, gabeln, _ = st.lade_alles(bal)
    Z.update({k: v for k, v in (z_stand or {}).items() if k == "PruefstandRezeptwechsel"})
    s = ab.plan_strategie(name)
    wellen = sim.Wellen(B, katalog, phasen, A["Gegner_GrundLP"], "Normal")
    roh = {}
    for i in range(LAEUFE):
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
            g, e = feste_wellen[n] if feste_wellen and n in feste_wellen else wellen.erzeuge(n, rng_w)
            L.kampf(g, e, n, rng)
            roh.setdefault(n, []).append({k: v for k, v in L.kz.items() if k in ("ehp", "n", "kn", "s", "tuerme", "oe")})
            L.kern = max(L.kern, 1.0)
            L.belohnung(n, len(g), e, n % 10 == 0)
    return roh, B.get("Stufen.Normal.KernLP", 20000), B, pa


def daten(ab_zeit):
    """Zeilen je Welle wie eiche_durchbruch.daten, dazu Kennzahlen je Nachspiel, Ankunft je Front (Archiv) und die Vorhersage des
    heutigen Modells auf derselben Welle (Vergleich in der Kreuzpruefung)"""
    roh_a = json.load(open(ANNAHMEN, encoding="utf-8"))
    Z = st.lade_alles()[2]
    bezug = Z.get("VerlustBezugKernLP", 20000)
    archiv = me.sichere_kernschaden()
    fronten, _ = me.sichere_fronten()
    alt_zl = {(z["plan"], z["lauf"], z["welle"]): z for z in ei.daten(ab_zeit)}
    ei.MODELL = roh_a.get("VerlustModell", {}).get("Wert", "Potenzial")
    k_alt = [roh_a[n]["Wert"] if n in roh_a else ei.VORGABE[n] for n in ei.NAMEN]
    spiele, zeilen = {}, []
    wplaene = me.lade_wellenplaene()
    for l in me.laeufe(me.lade_wellen(ab_zeit)):
        if ab.basis(l["plan"]) not in ei.PLAENE:
            continue
        nr, stand = me.balance_stand(l["start"])
        pnr, z_stand = me.pruefstand_stand(l["start"])
        if me.pruefstand_nur_anzeigen(pnr):
            continue
        fw = me.wellenplan_des_laufs(l, wplaene)
        schl = (l["plan"], nr, pnr, me.wellenplan_kennung(fw))
        if schl not in spiele:
            spiele[schl] = nachspiel(l["plan"], stand, z_stand=z_stand, feste_wellen=fw)
        werte, kern_lp, B, pa = spiele[schl]
        skala = bezug / kern_lp
        bauwellen = []
        for w in sorted(l["wellen"], key=lambda w: w["welle"]):
            bauwellen = bauwellen[:max(0, w["tuerme"])] + [w["welle"]] * max(0, w["tuerme"] - len(bauwellen))
            alt = alt_zl.get((ab.basis(l["plan"]), l["start"], w["welle"]))
            if w["welle"] not in werte or w["abgeschnitten"] or alt is None:
                continue
            oe = ei.oeffnung(B, w["welle"])
            nf = st.front_tuerme(bauwellen, oe, Z.get("DurchbruchAltFront", 1.0))
            gek = bool(fw and w["welle"] in fw)
            _, c = st.front_last(len(nf), [i for i, o in enumerate(oe) if i > 0 and o == w["welle"] > 1], B, gek)
            fr = me.archiv_der_welle(w, fronten)
            zeilen.append(dict(plan=alt["plan"], lauf=l["start"], welle=w["welle"], skala=skala, verl=alt["verl"], panzer=alt["panzer"],
                               schild=alt["schild"], kz=werte[w["welle"]], nf=nf, c=c, bezug=bezug,
                               fronten=fr if fr and len(fr) == len(nf) else None, alt=ei.vorhersage(alt, k_alt)))
    return zeilen


_Z_GRUND = {}


def z_aus(k):
    if not _Z_GRUND:
        _Z_GRUND.update(st.lade_alles()[2])
    Z = dict(_Z_GRUND)
    Z.update({n: v for (n, _, _), v in zip(NAMEN, k)})
    return Z


def vorhersage(z, Z):
    v = statistics.mean(st.kernzone_verlust(kz, Z, z["nf"], z["c"], z["bezug"])[0] for kz in z["kz"])
    return max(0.0, v / z["panzer"] - z["schild"])


def teilfehler(zl, k):
    Z = z_aus(k)
    fv = fa = 0.0
    for z in zl:
        fv += (z["verl"] - vorhersage(z, Z)) ** 2
        if z["fronten"]:
            p = [statistics.mean(x) for x in zip(*(st.kernzone_ankunft(kz, Z, z["nf"], z["c"]) for kz in z["kz"]))]
            for (g, am, _), pf in zip(z["fronten"], p):
                if g > 0:
                    fa += g / 20.0 * (100.0 * (am / g - pf)) ** 2
    fp = sum(math.log(v / d) ** 2 for (_, d, _), v in zip(NAMEN[NK:], k[NK:]))   # Wirkung und Mitwirkung: Zug zur Messung
    return fv, ANKUNFT_GEWICHT * fa, PRIOR * fp


def fehler(zl, k):
    return sum(teilfehler(zl, k))


def suche(zl, k, maxrunden=400):
    best, f = list(k), fehler(zl, k)
    schritte = [0.3 * (hi - lo) / 4 for _, _, (lo, hi) in NAMEN]
    runden = 0
    while max(s / (hi - lo) for s, (_, _, (lo, hi)) in zip(schritte, NAMEN)) > 2e-4 and runden < maxrunden:
        runden += 1
        besser = False
        for i, s in enumerate(schritte):
            for d in (s, -s):
                t = list(best)
                lo, hi = NAMEN[i][2]
                t[i] = min(hi, max(lo, t[i] + d))
                ft = fehler(zl, t)
                if ft < f - 1e-9:
                    best, f, besser = t, ft, True
                    break
        if not besser:
            schritte = [s / 2 for s in schritte]
    return best, f


def eiche(zl, start):
    bestes = None
    for p0, x0 in ((None, None), (0.2, 0.3), (0.4, 1.0)):
        k = list(start)
        if p0 is not None:
            k[0], k[1] = p0, x0
        k, f = suche(zl, k)
        if bestes is None or f < bestes[1]:
            bestes = (k, f)
    return bestes


def phasen(zl, vorher, streuung):
    """(Phasen in Toleranz, Phasen gesamt, Liste daneben) mit vorher(z) in % des Bezugskerns"""
    laeufe = {}
    for z in zl:
        laeufe.setdefault((z["plan"], z["lauf"]), []).append(z)
    drin = ges = 0
    daneben = []
    for (plan, lauf), zs in sorted(laeufe.items()):
        je = {}
        for z in zs:
            p = (z["welle"] - 1) // ab.PHASE + 1
            s, m, n = je.get(p, (0.0, 0.0, 0))
            je[p] = (s + z["verl"] * z["skala"], m + vorher(z) * z["skala"], n + 1)
        for p, (s, m, n) in sorted(je.items()):
            if n < ab.PHASE:
                continue
            tol, _ = ab.toleranz(streuung, plan, p)
            ges += 1
            if abs(s - m) <= tol:
                drin += 1
            else:
                daneben.append(f"{plan} {lauf[5:16]} P{p} {s:.0f}/{m:.0f} (±{tol:.0f})")
    return drin, ges, daneben


def bericht(zl, k, titel):
    Z = z_aus(k)
    fv, fa, fp = teilfehler(zl, k)
    print(f"{titel}: Fehler Verlust {fv:.0f}, Ankunft {fa:.0f}, Zug {fp:.0f} | heutiges Modell Verlust "
          f"{sum((z['verl'] - z['alt']) ** 2 for z in zl):.0f}")
    for plan in sorted({z["plan"] for z in zl}):
        zp = [z for z in zl if z["plan"] == plan]
        for lo, hi in ((1, 10), (11, 20), (21, 30), (31, 99)):
            zz = [z for z in zp if lo <= z["welle"] <= hi]
            if not zz:
                continue
            s = sum(z["verl"] * z["skala"] for z in zz)
            m = sum(vorhersage(z, Z) * z["skala"] for z in zz)
            a = sum(z["alt"] * z["skala"] for z in zz)
            ank = [(am / g, statistics.mean(x)) for z in zz if z["fronten"]
                   for (g, am, _), x in zip(z["fronten"], zip(*(st.kernzone_ankunft(kz, Z, z["nf"], z["c"]) for kz in z["kz"]))) if g]
            at = (f" | am Kern Spiel {100 * statistics.mean(x for x, _ in ank):3.0f} % Modell {100 * statistics.mean(y for _, y in ank):3.0f} %"
                  if ank else "")
            print(f"  {plan:24} W{lo}-{min(hi, 50)}: Verlust Spiel {s:6.0f} Kernzone {m:6.0f} heute {a:6.0f}{at}")


def kreuz(zl, start):
    nummer = {}
    for plan in {z["plan"] for z in zl}:
        for i, lauf in enumerate(sorted({z["lauf"] for z in zl if z["plan"] == plan})):
            nummer[(plan, lauf)] = i
    streuung = ab.lade_streuung()
    alt_d = neu_d = ges = 0
    for f in sorted(set(nummer.values())):
        aus = [z for z in zl if nummer[(z["plan"], z["lauf"])] == f]
        ein = [z for z in zl if nummer[(z["plan"], z["lauf"])] != f]
        if not aus or not ein:
            continue
        k, _ = suche(ein, start)
        Z = z_aus(k)
        d_alt, g, _ = phasen(aus, lambda z: z["alt"], streuung)
        d_neu, _, daneben = phasen(aus, lambda z: vorhersage(z, Z), streuung)
        alt_d, neu_d, ges = alt_d + d_alt, neu_d + d_neu, ges + g
        print(f"  Laufnummer {f + 1}: {len(aus)} Wellen ausgelassen | Phasen in Toleranz heute {d_alt}/{g}, Kernzone {d_neu}/{g}")
        for x in daneben:
            print(f"      daneben: {x}")
    print(f"Kreuzpruefung: Phasen in Toleranz heute {alt_d}/{ges}, Kernzone {neu_d}/{ges}")
    return alt_d, neu_d, ges


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--ab", default="2026-12-03 11:00")
    ap.add_argument("--kreuz", action="store_true")
    ap.add_argument("--schreiben", action="store_true")
    a = ap.parse_args()
    zl = daten(a.ab)
    print(f"{len(zl)} Wellen aus {len({z['plan'] for z in zl})} Plaenen, davon {sum(1 for z in zl if z['fronten'])} mit Ankunft je Front")
    roh = json.load(open(ANNAHMEN, encoding="utf-8"))
    start = [roh[n]["Wert"] if n in roh else v for n, v, _ in NAMEN]
    bericht(zl, start, "Startwerte")
    if a.kreuz:
        kreuz(zl, start)
    k, f = eiche(zl, start)
    print("Geeicht: " + ", ".join(f"{n} {v:.3f}" for (n, _, _), v in zip(NAMEN, k)))
    bericht(zl, k, "Geeicht")
    d, g, _ = phasen(zl, lambda z: vorhersage(z, z_aus(k)), ab.lade_streuung())
    d0, _, _ = phasen(zl, lambda z: z["alt"], ab.lade_streuung())
    print(f"Phasen in Toleranz (alle Laeufe, in der Eichung): heute {d0}/{g}, Kernzone {d}/{g}")
    if a.schreiben:
        os.makedirs(os.path.join(HIER, "Archiv"), exist_ok=True)
        shutil.copy(ANNAHMEN, os.path.join(HIER, "Archiv", "strategie_annahmen_vor_eiche_kernzone.json"))
        quelle = f"eiche_kernzone.py {len(zl)} Wellen ab {a.ab} (Konzept Modell Kernzone 21.12.2026)"
        for (n, _, _), v in zip(NAMEN, k):
            roh[n] = {"Wert": round(v, 4), "Quelle": quelle}
        roh["VerlustModell"] = {"Wert": "Kernzone", "Quelle": quelle}
        json.dump(roh, open(ANNAHMEN, "w", encoding="utf-8"), ensure_ascii=False, indent=2)
        print("geschrieben:", ANNAHMEN)


if __name__ == "__main__":
    main()
