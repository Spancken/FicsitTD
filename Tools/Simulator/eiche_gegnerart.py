"""Eichung des Verlustmodells Gegnerart (21.12.2026 abends, Marius: "Ansatz je Gegnerart", nach Ablehnung der Kernzone).

Das Modell (strategien.gegnerart_verlust) rechnet je Gegner: t = EHP / Nenn-DPS aller Tuerme, Ankunft am Kern logistisch in ln t
(Schwelle je Gruppe Nah/Spitter/Stinger), Treffer je Ankoemmling H_Gruppe x t^Gamma, Schaden je Treffer aus der Balance.
Eichziele:
  - Kernverlust je Welle (Metriken.csv, wie eiche_durchbruch.py), alle Laeufe
  - Ankoemmlinge und Treffer je Gegnerart (Zeilen "Kernschaden Welle"), nur Laeufe mit Wellenplaene.csv (gespielte Wellen bekannt)
Treffer sind vom Kernpanzer unabhaengig; die LP der Zeile nicht.

--kreuz wie eiche_kernzone.py: je Laufnummer ohne diese Laeufe eichen, an ihnen die Phasen gegen die Streuungs-Toleranz pruefen,
verglichen mit dem heutigen Modell. --schreiben traegt Werte und VerlustModell "Gegnerart" ein (Sicherung unter Archiv/).

  python eiche_gegnerart.py [--ab "2026-12-03 11:00"] [--kreuz] [--schreiben]
"""
import argparse
import datetime
import glob
import json
import math
import os
import random
import shutil

import numpy as np

import abgleich as ab
import eiche_durchbruch as ei
import eiche_kernzone as ek
import messungen as me
import simulator as sim
import strategie_plaene as sp
import strategien as st

HIER = os.path.dirname(os.path.abspath(__file__))
ANNAHMEN = os.path.join(HIER, "strategie_annahmen.json")
G = st.GEGNERART_GRUPPEN
TYPEN = ("Gewehrturm", "Nobelisk-Werfer", "Flammenwerfer", "Teslaspule")   # Bolzenturm = 1 (Massstab, ein Ziel je Schuss)
# Startwerte aus der Messung 18.-21.12. (Nah: 47 % bei t 0,3-0,4 s; Spitter frueher, Stinger spaeter; 3-5 Treffer bei t 0,5 s)
NAMEN = (("GegnerartP0", 0.02, (0.0, 0.3)), ("GegnerartBreite", 0.6, (0.1, 3.0)), ("GegnerartGamma", 0.8, (0.0, 2.5))) + \
        tuple((f"GegnerartT0_{g}", t0, (0.02, 5.0)) for g, t0 in zip(G, (0.45, 0.4, 0.7))) + \
        tuple((f"GegnerartH_{g}", h, (0.3, 60.0)) for g, h in zip(G, (5.0, 6.0, 6.0))) + \
        tuple((f"GegnerartWirkung_{t}", 1.0, (0.2, 10.0)) for t in TYPEN) + (("GegnerartDelta", 0.0, (-1.0, 2.0)),)
LOG = (False, False, False) + (True,) * (6 + 4) + (False,)   # Suche in ln fuer Schwellen, Treffer und Wirkung
# Warteschlange am Kern (Gegnerart abgelehnt ohne sie: Treffer je Ankoemmling folgen nicht der eigenen Zeit t, normale Hogs am Kern
# ueberleben lange, weil die Tuerme mit den schweren beschaeftigt sind): Treffer = H_Gruppe x Tq^Gamma x t^Delta,
# Tq = Summe Ankunft x EHP der Welle / wirksame DPS (Zeit, bis die Tuerme alle Ankoemmlinge abgearbeitet haben)
WARTESCHLANGE = True
GEW_ANKUNFT = 0.3      # Prozentpunkte^2 je Art-Welle, nach Anzahl / 20 gewichtet (wie Kernzone)
GEW_TREFFER = 0.02     # (Treffer Spiel - Modell)^2 je Art-Welle


def kernschaden_je_art():
    logs = glob.glob(os.path.join(me.LOGS, "FactoryGame*.log")) + glob.glob(os.path.join(me.LOG_KOPIEN, "*FactoryGame*.log"))
    ks = {}
    for zeit, welle, arten in me.kernschaden(logs):
        o = datetime.datetime.strptime(zeit, "%Y-%m-%d %H:%M:%S").replace(tzinfo=datetime.timezone.utc).astimezone()
        ks[(o.strftime("%Y-%m-%d %H:%M:%S"), welle)] = arten
    return ks


def nachspiel(name, stand, z_stand=None, feste_wellen=None):
    pa = me.plan_ausbau(name)
    bal = dict(stand)
    bal.update(pa["balance"])
    B, A, Z, katalog, phasen, K, gabeln, _ = st.lade_alles(bal)
    Z.update({k: v for k, v in (z_stand or {}).items() if k == "PruefstandRezeptwechsel"})
    s = ab.plan_strategie(name)
    wellen = sim.Wellen(B, katalog, phasen, A["Gegner_GrundLP"], "Normal")
    roh = {}
    for i in range(ek.LAEUFE):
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
            roh.setdefault(n, []).append((L.kz["je"], dict(L.kz["kn"])))
            L.kern = max(L.kern, 1.0)
            L.belohnung(n, len(g), e, n % 10 == 0)
    return roh


class Daten:
    """Alle Wellen als Felder: je Gegnergruppe t, Gewicht (1/Nachspiele), Schaden je Treffer, Zeile, Art-Schluessel"""

    def __init__(self, ab_zeit):
        Z = st.lade_alles()[2]
        self.bezug = Z.get("VerlustBezugKernLP", 20000)
        ks = kernschaden_je_art()
        alt_zl = {(z["plan"], z["lauf"], z["welle"]): z for z in ei.daten(ab_zeit)}
        roh_a = json.load(open(ANNAHMEN, encoding="utf-8"))
        ei.MODELL = roh_a.get("VerlustModell", {}).get("Wert", "Potenzial")
        k_alt = [roh_a[n]["Wert"] if n in roh_a else ei.VORGABE[n] for n in ei.NAMEN]
        spiele, self.zeilen = {}, []
        felder = {g: ([], [], [], [], [], []) for g in G}  # EHP, gewicht, schaden, zeile, artschluessel, K-Zeile
        kmat = []                                           # je Welle und Nachspiel: [Bolzen+Sonstige, Gewehr, Nobelisk, Flamme, Tesla]
        art_mess = []                                       # (zeile, Art, N, n Spiel, Treffer Spiel)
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
            werte = spiele[schl]
            for w in l["wellen"]:
                alt = alt_zl.get((ab.basis(l["plan"]), l["start"], w["welle"]))
                if w["welle"] not in werte or w["abgeschnitten"] or alt is None:
                    continue
                i = len(self.zeilen)
                self.zeilen.append(dict(plan=alt["plan"], lauf=l["start"], welle=w["welle"], skala=alt["skala"], verl=alt["verl"],
                                        panzer=alt["panzer"], schild=alt["schild"], alt=ei.vorhersage(alt, k_alt)))
                k = me.kernschaden_der_welle(w, ks) if fw else None
                arten = {}
                for je, kn in werte[w["welle"]]:
                    ki = len(kmat)
                    kmat.append([sum(d for t, d in kn.items() if t not in TYPEN)] + [kn.get(t, 0.0) for t in TYPEN])
                    for art, (anz, ehps, schaden) in je.items():
                        g = st.gegnerart_gruppe(art)
                        if g is None:
                            continue
                        if art not in arten:
                            arten[art] = len(art_mess) if k is not None else -1
                            if k is not None:
                                lp_k, n_k, tr_k = k.get(art, (0.0, 0, 0))
                                art_mess.append((i, art, anz, n_k, tr_k))
                        f = felder[g]
                        for e in ehps:
                            f[0].append(e); f[1].append(1.0 / len(werte[w["welle"]])); f[2].append(schaden)
                            f[3].append(i); f[4].append(arten[art]); f[5].append(ki)
        self.f = {g: tuple(np.array(x, dtype=float if j < 3 else int) for j, x in enumerate(v)) for g, v in felder.items()}
        self.kmat = np.array(kmat, dtype=float)
        self.art = art_mess
        self.n_zeilen = len(self.zeilen)
        self.verl = np.array([z["verl"] for z in self.zeilen])
        self.panzer = np.array([z["panzer"] for z in self.zeilen])
        self.schild = np.array([z["schild"] for z in self.zeilen])
        self.am_zeile = np.array([a[0] for a in art_mess], dtype=int)
        self.am_N = np.array([a[2] for a in art_mess], dtype=float)
        self.am_n = np.array([a[3] for a in art_mess], dtype=float)
        self.am_tr = np.array([a[4] for a in art_mess], dtype=float)

    def rechne(self, k):
        """(Verlust je Zeile nach Panzer/Schild, Ankoemmlinge je Art-Messung, Treffer je Art-Messung)"""
        p0, w, gam = k[0], k[1], k[2]
        lp = np.zeros(self.n_zeilen)
        an = np.zeros(len(self.art))
        tr = np.zeros(len(self.art))
        keff = np.maximum(1.0, self.kmat @ np.array([1.0] + list(k[9:13])))
        pj, tj = {}, {}
        tq = np.zeros(len(keff))
        for j, g in enumerate(G):
            e, gw, sch, zl, ak, ki = self.f[g]
            if not len(e):
                continue
            tt = np.maximum(e / keff[ki], 1e-4)
            u = np.clip((np.log(tt) - math.log(k[3 + j])) / max(0.02, w), -60, 60)
            pj[g], tj[g] = p0 + (1 - p0) / (1 + np.exp(-u)), tt
            tq += np.bincount(ki, weights=pj[g] * tt, minlength=len(keff))
        for j, g in enumerate(G):
            e, gw, sch, zl, ak, ki = self.f[g]
            if not len(e):
                continue
            p, tt = pj[g], tj[g]
            if WARTESCHLANGE:
                h = k[6 + j] * np.maximum(tq[ki], 1e-3) ** gam * tt ** k[13]
            else:
                h = k[6 + j] * tt ** gam
            lp += np.bincount(zl, weights=gw * p * h * sch, minlength=self.n_zeilen)
            m = ak >= 0
            an += np.bincount(ak[m], weights=(gw * p)[m], minlength=len(self.art))
            tr += np.bincount(ak[m], weights=(gw * p * h)[m], minlength=len(self.art))
        v = np.maximum(0.0, 100.0 * lp / self.bezug / self.panzer - self.schild)
        return v, an, tr

    def fehler(self, k, zmaske=None):
        v, an, tr = self.rechne(k)
        zm = np.ones(self.n_zeilen) if zmaske is None else zmaske
        am = zm[self.am_zeile]
        fv = float(np.sum(zm * (self.verl - v) ** 2))
        fa = float(np.sum(am * self.am_N / 20.0 * (100.0 * (self.am_n - an) / np.maximum(1.0, self.am_N)) ** 2))
        ft = float(np.sum(am * (self.am_tr - tr) ** 2))
        return fv + GEW_ANKUNFT * fa + GEW_TREFFER * ft, (fv, GEW_ANKUNFT * fa, GEW_TREFFER * ft)


def suche(d, k, zmaske=None, maxrunden=600):
    best = list(k)
    f = d.fehler(best, zmaske)[0]
    schritte = [0.4 if lg else 0.25 * (hi - lo) for (_, _, (lo, hi)), lg in zip(NAMEN, LOG)]
    runden = 0
    while max(schritte) > 2e-4 and runden < maxrunden:
        runden += 1
        besser = False
        for i, s in enumerate(schritte):
            lo, hi = NAMEN[i][2]
            for sg in (1, -1):
                t = list(best)
                t[i] = t[i] * math.exp(sg * s) if LOG[i] else t[i] + sg * s
                t[i] = min(hi, max(lo, t[i]))
                ft = d.fehler(t, zmaske)[0]
                if ft < f - 1e-9:
                    best, f, besser = t, ft, True
                    break
        if not besser:
            schritte = [s / 2 for s in schritte]
    return best, f


def eiche(d, start, zmaske=None):
    bestes = None
    for faktor in (1.0, 0.6, 1.6):
        k = list(start)
        for j in range(3):
            k[3 + j] *= faktor
        k, f = suche(d, k, zmaske)
        if bestes is None or f < bestes[1]:
            bestes = (k, f)
    return bestes


def phasen(d, vorher, idx, streuung):
    zl = [dict(d.zeilen[i], v=vorher[i]) for i in idx]
    return ek.phasen(zl, lambda z: z["v"], streuung)


def bericht(d, k, titel):
    v, an, tr = d.rechne(k)
    _, (fv, fa, ft) = d.fehler(k)
    alt = np.array([z["alt"] for z in d.zeilen])
    print(f"{titel}: Fehler Verlust {fv:.0f} (heute {float(np.sum((d.verl - alt) ** 2)):.0f}), Ankunft {fa:.0f}, Treffer {ft:.0f}")
    for plan in sorted({z["plan"] for z in d.zeilen}):
        for lo, hi in ((1, 10), (11, 20), (21, 30), (31, 99)):
            ix = [i for i, z in enumerate(d.zeilen) if z["plan"] == plan and lo <= z["welle"] <= hi]
            if not ix:
                continue
            sk = np.array([d.zeilen[i]["skala"] for i in ix])
            am = [j for j, a in enumerate(d.art) if a[0] in set(ix)]
            at = ""
            if am:
                at = (f" | am Kern Spiel {100 * d.am_n[am].sum() / d.am_N[am].sum():3.0f} % Modell {100 * an[am].sum() / d.am_N[am].sum():3.0f} %"
                      f", Treffer {d.am_tr[am].sum():5.0f}/{tr[am].sum():5.0f}")
            print(f"  {plan:24} W{lo}-{min(hi, 50)}: Verlust Spiel {np.sum(d.verl[ix] * sk):6.0f} Gegnerart {np.sum(v[ix] * sk):6.0f} "
                  f"heute {np.sum(alt[ix] * sk):6.0f}{at}")
    je = {}
    for j, a in enumerate(d.art):
        x = je.setdefault(a[1], [0, 0, 0, 0, 0])
        x[0] += a[2]; x[1] += a[3]; x[2] += an[j]; x[3] += a[4]; x[4] += tr[j]
    for art, (N, n, pa, t, pt) in sorted(je.items(), key=lambda x: -x[1][3]):
        print(f"    {art:13} am Kern Spiel {100 * n / N:3.0f} % Modell {100 * pa / N:3.0f} % | Treffer Spiel {t:6.0f} Modell {pt:6.0f}")


def kreuz(d, start):
    nummer = {}
    for plan in {z["plan"] for z in d.zeilen}:
        for i, lauf in enumerate(sorted({z["lauf"] for z in d.zeilen if z["plan"] == plan})):
            nummer[(plan, lauf)] = i
    nr = np.array([nummer[(z["plan"], z["lauf"])] for z in d.zeilen])
    alt = [z["alt"] for z in d.zeilen]
    streuung = ab.lade_streuung()
    sa = sn = sg = 0
    for f in sorted(set(nr)):
        aus = [i for i in range(d.n_zeilen) if nr[i] == f]
        if len(aus) == d.n_zeilen:
            continue
        k, _ = eiche(d, start, zmaske=(nr != f).astype(float))
        v, _, _ = d.rechne(k)
        da, g, _ = phasen(d, alt, aus, streuung)
        dn, _, daneben = phasen(d, list(v), aus, streuung)
        sa, sn, sg = sa + da, sn + dn, sg + g
        print(f"  Laufnummer {f + 1}: {len(aus)} Wellen ausgelassen | Phasen in Toleranz heute {da}/{g}, Gegnerart {dn}/{g}")
        for x in daneben:
            print(f"      daneben: {x}")
    print(f"Kreuzpruefung: Phasen in Toleranz heute {sa}/{sg}, Gegnerart {sn}/{sg}")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--ab", default="2026-12-03 11:00")
    ap.add_argument("--kreuz", action="store_true")
    ap.add_argument("--schreiben", action="store_true")
    a = ap.parse_args()
    d = Daten(a.ab)
    print(f"{d.n_zeilen} Wellen, {len(d.art)} Art-Wellen mit Kernschaden je Art, "
          f"{sum(len(d.f[g][0]) for g in G)} Gegner-Eintraege")
    roh = json.load(open(ANNAHMEN, encoding="utf-8"))
    start = [roh[n]["Wert"] if n in roh else v for n, v, _ in NAMEN]
    bericht(d, start, "Startwerte")
    k, f = eiche(d, start)
    print("Geeicht: " + ", ".join(f"{n} {v:.3f}" for (n, _, _), v in zip(NAMEN, k)))
    bericht(d, k, "Geeicht")
    v, _, _ = d.rechne(k)
    alle = list(range(d.n_zeilen))
    streuung = ab.lade_streuung()
    print(f"Phasen in Toleranz (in der Eichung): heute {phasen(d, [z['alt'] for z in d.zeilen], alle, streuung)[0]}, "
          f"Gegnerart {phasen(d, list(v), alle, streuung)[0]} von {phasen(d, list(v), alle, streuung)[1]}")
    if a.kreuz:
        kreuz(d, start)
    if a.schreiben:
        os.makedirs(os.path.join(HIER, "Archiv"), exist_ok=True)
        shutil.copy(ANNAHMEN, os.path.join(HIER, "Archiv", "strategie_annahmen_vor_eiche_gegnerart.json"))
        quelle = f"eiche_gegnerart.py {d.n_zeilen} Wellen ab {a.ab} (Ansatz je Gegnerart 21.12.2026)"
        for (n, _, _), x in zip(NAMEN, k):
            roh[n] = {"Wert": round(x, 4), "Quelle": quelle}
        roh["VerlustModell"] = {"Wert": "Gegnerart", "Quelle": quelle}
        json.dump(roh, open(ANNAHMEN, "w", encoding="utf-8"), ensure_ascii=False, indent=2)
        print("geschrieben:", ANNAHMEN)


if __name__ == "__main__":
    main()
