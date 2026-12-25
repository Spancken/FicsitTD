"""Durchbruch-Verlustkurve an Spielmessungen eichen (04.12.2026, Spur S Fahrplan 0.15).

Befund Testfenster 1+2 (03.12.): Q im Modell trifft Q im Spiel, die alte Verlustkurve (VerlustQ * qv^p) aber nicht. Im Spiel bleibt der
Verlust klein, bis die Tuerme die Gegner nicht mehr schneller toeten, als sie nachkommen - dann bricht die Welle durch (P12-K1 W5: 29 von
37 Hogs am Kern, 151 Treffer, 44 % Kern). Die Schwelle waechst mit der Turmzahl (die Gegner laufen laenger durchs Feuer).

Modell (strategien.Lauf.kampf, VerlustModell "Durchbruch"):
  je aktiver Front f: Q_krit_f = DurchbruchA * n_f^DurchbruchB,  n_f = Tuerme mit Bauwelle >= Oeffnung von f
                                                                    + DurchbruchAltFront * aeltere Tuerme   (17.12.2026)
  Verlust = Mittel ueber die Fronten von DurchbruchGrundQ * Q^DurchbruchGrundP + DurchbruchSprung / (1 + exp(-(Q / Q_krit_f - 1) / DurchbruchBreite))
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

15.12.2026 (Nachmessung Gegnerleben 1,25): VerlustModell "Potenzial" - dieselbe Kurve gibt Sekunden am Kern und wird mit dem
Schadenspotenzial der Welle multipliziert (strategien.wellen_potenzial: Summe Schaden/Takt der Gegner in % des Bezugskerns je s).
Grund: Bricht eine Welle durch, kostet sie im Spiel 6-8 s ihres vollen Schadens, fast unabhaengig von Q. Mit --je-turmart Fehler
17086 -> 11439 auf 567 Wellen (alte Form: 17085). --modell waehlt die Form, Standard ist der Eintrag in strategie_annahmen.json.

17.12.2026 (Front-Messung, Marius: Zuordnung nach Bauzeit): Die Bauwelle je Turm kommt aus der Turmzahl je Welle der Messung, die
Oeffnung der Fronten aus der Balance (Stufen.Normal). DurchbruchAltFront wird mitgeeicht (ersetzt DurchbruchFrontExp).
Laeufe mit Rasterplaetzen (vor dem frontbewussten Pruefstand, messungen.PRUEFSTAND_STAENDE) rechnen mit Anteil 1: dort standen die
fruehen Tuerme nicht einseitig zur ersten Front. Der Anteil kommt damit nur aus Laeufen ab 16.12. 15:45.

20.12.2026 (Restanalyse nach dem Abgleich vom 19.12.: Mittel je Plan stimmen, Phasen nicht): Der Rest hing an keinem Merkmal der Welle
(Welle, Q, Turmzahl, Fronten, Boss), wohl aber an der Mischung: Spitter-Wellen kosteten im Spiel in allen 5 Plaenen weniger als im
Modell, Hog-Wellen mehr, viele Gegner weniger. Das Potenzial wird deshalb wirksam zusammengesetzt (strategien.potenzial_aus_teilen):
KernAngriffSpitter, KernAngriffStinger (Gewicht je Gruppe, Nahkampf = 1) und KernAngriffGedraenge (Platz am Angriffsring). Probe
auf 415 Wellen: Fehler 29 524 -> 15 689, Phasen ausserhalb der Abgleich-Toleranz 20 -> 12 von 31. Werden mit den Kurvenwerten geeicht.

21.12.2026 (Konzept Modell Mono-Linien, Marius: "Ja, A umsetzen"): --durchlass eicht je Turmart und Gegnergruppe einen Faktor
Durchlass_<Typ>_<Gruppe> auf das Grundgewicht der Gruppe (strategien.durchlass_gewichte; Gewehrturm bleibt Bezug). Dafuer zwei
Zusaetze im Fehlermass: (1) wo das Archiv den Kernschaden je Gruppe kennt (messungen.sichere_kernschaden, Logzeilen "Kernschaden
Welle N"), zaehlt auch die Aufteilung des Verlusts auf Nahkampf/Spitter/Stinger; Fliegerschaden geht dort vom gemessenen Verlust ab,
das Modell rechnet Flieger getrennt. (2) Zug zur 1: DURCHLASS_PRIOR * Summe ln(Faktor)^2, damit duenn gemessene Paare nicht ausreissen.
--kreuz prueft ehrlich: je Plan werden die Laeufe nach Startzeit nummeriert; fuer jede Nummer wird ohne diese Laeufe geeicht und an
ihnen gemessen (Phasen gegen die Toleranz aus streuung.json wie abgleich.py). Angenommen wird nur, was auch dort besteht.
21.12.2026 (Konzept Abnahme mit Fehlerband): --kreuz misst ausserdem das Fehlerband u ueber die 15-Wellen-Summen je Plan (abgleich.fehlerband)
und schreibt es nach fehlerband_kreuz.json (ohne Zusatzmodell oder mit --schreiben). Eine Modellaenderung zaehlt, wenn sie u verkleinert.

  python eiche_durchbruch.py [--ab "2026-12-03 11:00"] [--modell Durchbruch|Potenzial] [--je-turmart] [--durchlass] [--kreuz] [--schreiben]
Danach Pflicht: python abgleich.py
"""
import argparse
import datetime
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
PLAENE = ("P12-K1-Bolzen", "Strat-Gewehr-Tesla", "Strat-MonoBolzen", "Strat-MonoTesla-Vor-W50", "Strat-Gewehr-Flamme", "Strat-Gewehr-Nobelisk", "Strat-Breit",
          # 25.12.2026: Stufenlaeufe (Paket Balance-Stufen). Nur auf Normal geeicht, sagte das Modell fuer Hart je nach Eichung 12 bis 36 % Siege voraus
          "Strat-Gewehr-Nobelisk-Hart", "Strat-Gewehr-Nobelisk-Albtraum", "Strat-Gewehr-Flamme-Hart")
# 20.12.2026: die letzten drei setzen das wirksame Potenzial zusammen (strategien.potenzial_aus_teilen; nur Kurvenform Potenzial)
NAMEN = ("DurchbruchGrundQ", "DurchbruchGrundP", "DurchbruchSprung", "DurchbruchA", "DurchbruchB", "DurchbruchBreite", "DurchbruchAltFront",
         "KernAngriffSpitter", "KernAngriffStinger", "KernAngriffGedraenge")
VORGABE = {"KernAngriffSpitter": 1.0, "KernAngriffStinger": 1.0, "KernAngriffGedraenge": 5000.0}   # ohne Eintrag: wie vor dem 20.12.
NK = len(NAMEN)   # danach folgen mit --je-turmart die Faktoren r_Typ
TYPEN = ("Bolzenturm", "Nobelisk-Werfer", "Flammenwerfer", "Teslaspule")
# 21.12.2026: Durchlass je Turmart und Gegnergruppe (--durchlass), Reihenfolge Typ x Gruppe wie strategien.DURCHLASS_*
DL_NAMEN = tuple(f"Durchlass_{t}_{g}" for t in st.DURCHLASS_TYPEN for g in st.DURCHLASS_GRUPPEN)
DL_GRENZE = (0.2, 5.0)
DURCHLASS_PRIOR = 2000.0   # Fehlereinheiten je ln(Faktor)^2 (Faktor 2 kostet etwa 960)
FAMILIE_GEWICHT = 1.0      # Gewicht des Fehlers der Aufteilung je Gruppe gegen den Gesamtfehler
JE_TURMART = False         # main() setzt die Schalter; danach folgen in k die r_Typ, dann die Durchlass-Faktoren
DURCHLASS = False
# Laeufe frueherer Balance-Staende mit den damaligen Werten nachspielen (14.12.: messungen.BALANCE_STAENDE statt ALT_BIS/ALT_BALANCE)
ANGRIFF_GRENZEN = [(0.0, 2.0), (0.0, 2.0), (2.0, 5000.0)]
GRENZEN = [(1, 400), (0.5, 4.0), (0, 60), (0.02, 1.0), (0.0, 1.5), (0.005, 0.5), (0.0, 1.0)] + ANGRIFF_GRENZEN + [(0.3, 3.0)] * len(TYPEN)
# Potenzial: GrundQ und Sprung in Sekunden am Kern
GRENZEN_POT = [(0.0, 200), (0.5, 8.0), (0, 30), (0.02, 1.0), (0.0, 1.5), (0.005, 0.5), (0.0, 1.0)] + ANGRIFF_GRENZEN + [(0.3, 3.0)] * len(TYPEN)
STARTS = {"Durchbruch": ([80.0, 1.8, 9.0, 0.08, 0.78, 0.05, 0.216, 1.0, 1.0, 5000.0], [40.0, 2.0, 15.0, 0.12, 0.5, 0.05, 0.5, 1.0, 1.0, 5000.0]),
          "Potenzial": ([5.2, 4.0, 7.2, 0.104, 0.79, 0.33, 0.216, 0.5, 1.0, 40.0], [0.3, 3.0, 8.5, 0.27, 0.42, 0.28, 0.5, 0.5, 1.2, 60.0],
                        [8.4, 2.4, 7.7, 0.14, 0.67, 0.23, 1.0, 0.5, 1.2, 50.0], [1.2, 4.7, 28.0, 0.49, 0.26, 0.23, 1.0, 0.35, 1.2, 43.0])}
MODELL = "Durchbruch"   # main() setzt die gewaehlte Form


def nachspiel(name, stand, laeufe=15, z_stand=None, feste_wellen=None, stufe="Normal"):
    """Je Welle: Median Q (wirksam) und Median Anteil je Turmart an K im Modell; dazu Normal-Kern-LP der Zeit.
    stand: Abweichungen des Balance-Stands (messungen.balance_stand), die Plan-Overrides gehen vor.
    z_stand: Annahmen des Prüfstands der Zeit (messungen.pruefstand_stand), 18.12.2026: Rezeptwechsel wie gespielt.
    feste_wellen: {Welle: (Gegner, Elite)} wie gespielt (messungen.wellenplan_des_laufs, 18.12.2026), sonst Zufallswellen.
    stufe: 25.12.2026, die Läufe auf Hart und Albtraum (Paket Balance-Stufen) spielen mit ihrer Stufe nach."""
    pa = me.plan_ausbau(name)
    bal = dict(stand)
    bal.update(pa["balance"])
    B, A, Z, katalog, phasen, K, gabeln, _ = st.lade_alles(bal)
    Z.update({k: v for k, v in (z_stand or {}).items() if k == "PruefstandRezeptwechsel"})
    s = ab.plan_strategie(name)
    wellen = sim.Wellen(B, katalog, phasen, A["Gegner_GrundLP"], stufe)
    roh = {}
    for i in range(laeufe):
        rng_w = random.Random(7919 + i)
        L = (sp.PlanLauf(s, pa["ausbau"], pa["forschung"], B, Z, K, gabeln, st.Turmwerte(B), st.Wirtschaft(B, Z), stufe) if s
             else sp.FesterPlanLauf(pa["ausbau"], pa["forschung"], B, Z, K, gabeln, st.Turmwerte(B), st.Wirtschaft(B, Z), stufe))
        rng = random.Random(i)
        for n in range(1, pa["bis"] + 1):
            D = Z["WellenGrund"] + Z["WellenJe"] * (n - 1)
            zyk = st.zyklus_min(Z, n, D)
            L.forsche(n, gabeln)
            L.baue(n, zyk, D)
            L.verbrenne(n, zyk, D)
            g, e = feste_wellen[n] if feste_wellen and n in feste_wellen else wellen.erzeuge(n, rng_w)
            q, _, _ = L.kampf(g, e, n, rng)
            # 20.12.2026: Potenzial in Teilen (Nahkampf, Spitter, Stinger, Anzahl), die Eichung setzt es mit KernAngriff* zusammen
            roh.setdefault(n, []).append((q, dict(L.k_anteil), st.wellen_potenzial_teile(B, g, Z.get("VerlustBezugKernLP", 20000))))
            L.kern = max(L.kern, 1.0)   # weiterspielen: verglichen wird der Verlust je Welle, nicht der Verlauf
            L.belohnung(n, len(g), e, n % 10 == 0)
    werte = {n: (statistics.median(x[0] for x in v), [statistics.median(x[1].get(t, 0.0) for x in v) for t in TYPEN],
                 tuple(statistics.median(x[2][i] for x in v) for i in range(4))) for n, v in roh.items()}
    return werte, B.get(f"Stufen.{stufe}.KernLP", 20000), B, pa


def daten(ab_zeit, plaene=None):
    """Zeilen je Welle; Verlust und Schild in % des Bezugskerns (VerlustBezugKernLP), wie die Kurve rechnet.
    plaene: andere Pläne als PLAENE (25.12.2026, Stufenläufe), sonst die Eichpläne"""
    Z = st.lade_alles()[2]
    archiv = me.sichere_kernschaden()   # 21.12.2026: Kernschaden je Gegnergruppe, wo ein Log die Welle noch kennt
    bezug = Z.get("VerlustBezugKernLP", 20000)
    spiele, zeilen = {}, []
    wplaene = me.lade_wellenplaene()   # 18.12.2026: gespielte Wellen nachspielen, wo protokolliert
    for l in me.laeufe(me.lade_wellen(ab_zeit)):
        # 18.12.2026: Messplaene (*-Mess, unverwundbarer Kern) gehoeren zum Plan - bis dahin fielen sie aus der Eichung
        if ab.basis(l["plan"]) not in (plaene or PLAENE):
            continue
        nr, stand = me.balance_stand(l["start"])
        alt = nr < len(me.BALANCE_STAENDE)
        pnr, z_stand = me.pruefstand_stand(l["start"])   # 17.12.2026: Rasterplaetze -> DurchbruchAltFront fest
        if me.pruefstand_nur_anzeigen(pnr):
            continue   # 18.12.2026 (Marius: breite Messbasis): geeicht wird nur auf Laeufe, die auch im Abgleich zaehlen
        fw = me.wellenplan_des_laufs(l, wplaene)
        stufe = me.STUFEN.get(l["stufe"], "Normal")
        schl = (l["plan"], stufe, nr, pnr, me.wellenplan_kennung(fw))
        if schl not in spiele:
            spiele[schl] = nachspiel(l["plan"], stand, z_stand=z_stand, feste_wellen=fw, stufe=stufe)
        werte, kern_lp, B, pa = spiele[schl]
        skala = bezug / kern_lp
        bauwellen = []
        for w in sorted(l["wellen"], key=lambda w: w["welle"]):
            # 17.12.2026: Bauwelle je Turm aus der Turmzahl der Messung (neue Tuerme stehen ab der Welle, in der sie zuerst zaehlen)
            bauwellen = bauwellen[:max(0, w["tuerme"])] + [w["welle"]] * max(0, w["tuerme"] - len(bauwellen))
            if w["welle"] not in werte or w["abgeschnitten"]:
                continue
            q, anteil, pot = werte[w["welle"]]
            pz, schild = kern_wirkung(B, pa, w["welle"], kern_lp)
            verl = max(0.0, w["verlust"]) / skala
            ks, gruppen = me.kernschaden_der_welle(w, archiv), None
            if ks and sum(ks.values()) > 0:
                # 21.12.2026: Anteile Nah/Spitter/Stinger am Bodenschaden; Flieger gehen vom Verlust ab (Modell rechnet sie getrennt)
                ges = sum(ks.values())
                verl *= 1.0 - ks["Flieger"] / ges
                boden = ges - ks["Flieger"]
                gruppen = [ks[g] / boden for g in st.DURCHLASS_GRUPPEN] if boden > 0 else None
            zeilen.append(dict(plan=ab.basis(l["plan"]), lauf=l["start"], skala=skala, neu=not alt, welle=w["welle"], q=q, anteil=anteil, bau=list(bauwellen), oeff=oeffnung(B, w["welle"], stufe), alt_fest=z_stand.get("DurchbruchAltFront"), pot=pot,
                               verl=verl, gruppen=gruppen, panzer=pz, schild=schild / skala,
                               # 20.12.2026: Aufteilung auf die Fronten wie im Kampf (front_last), gespielte Wellen sind schon gekuerzt
                               neu_anteil=B.get("Wellen.NeueFrontAnteil", 1.0), gekuerzt=bool(fw and w["welle"] in fw)))
    return zeilen


def oeffnung(B, welle, stufe="Normal"):
    """17.12.2026: wie strategien.Lauf.front_oeffnung (Eichplaene laufen auf Normal): je in dieser Welle
    aktiver Front die erste Welle, in der sie angreift."""
    neu = int(B.get(f"Stufen.{stufe}.NeueFrontAbWelle", 11))
    aus = []
    for m in range(1, welle + 1):
        z = max(1, min(4, int(B.get(f"Stufen.{stufe}.FrontenStart", 1)) + (m >= neu) + (m >= 2 * neu - 1)))
        aus += [m] * (z - len(aus))
    return aus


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


def gewichte(z, k):
    """21.12.2026: Gewicht je Gruppe (Nah, Spitter, Stinger) wie strategien.durchlass_gewichte, aus den Anteilen je Turmart der Zeile"""
    w_sp, w_st = k[7], k[8]
    grund = (1.0, w_sp, w_st)
    if not DURCHLASS:
        return grund
    m = k[NK + (len(TYPEN) if JE_TURMART else 0):]
    rest = max(0.0, 1.0 - sum(z["anteil"]))
    return tuple(grund[gi] * (rest + sum(a * m[ti * 3 + gi] for ti, a in enumerate(z["anteil"]))) for gi in range(3))


def vorhersage_roh(z, k):
    gq, gp, sprung, a, b, breite, alt, w_sp, w_st, n0 = k[:NK]
    q = z["q"]
    if JE_TURMART:
        q /= max(0.05, 1.0 + sum(s * (r - 1.0) for s, r in zip(z["anteil"], k[NK:NK + len(TYPEN)])))
    nf = st.front_tuerme(z["bau"], z["oeff"], alt if z.get("alt_fest") is None else z["alt_fest"])
    # 20.12.2026: Aufteilung auf die Fronten wie strategien.Lauf.kampf (vorher fehlte front_last hier ganz)
    erste = [i for i, o in enumerate(z["oeff"]) if i > 0 and o == z["welle"] > 1]
    fa, _ = st.front_last(len(nf), erste, {"Wellen.NeueFrontAnteil": z.get("neu_anteil", 1.0)}, z.get("gekuerzt", False))
    v = 0.0
    for nt, af in zip(nf, fa):
        qk = a * max(1.0, nt) ** b
        qf = q * af
        x = max(-60.0, min(60.0, (qf / qk - 1.0) / max(0.005, breite)))
        v += af * (gq * qf ** gp + sprung / (1.0 + math.exp(-x))) / len(nf)
    if MODELL != "Potenzial":
        return v
    g_nah, g_sp, g_st = gewichte(z, k)
    return v * st.potenzial_aus_teilen(z["pot"], g_sp, g_st, n0 if n0 < 5000 else None, g_nah)


def vorhersage(z, k):
    return max(0.0, vorhersage_roh(z, k) / z.get("panzer", 1.0) - z.get("schild", 0.0))


def aufteilung(z, k):
    """21.12.2026: Anteile des vorhergesagten Bodenschadens je Gruppe (Gewicht x Potenzial der Gruppe; das Gedraenge wirkt auf alle gleich)"""
    g = gewichte(z, k)
    teile = [g[i] * z["pot"][i] for i in range(3)]
    s = sum(teile)
    return [t / s for t in teile] if s > 0 else [1 / 3] * 3


def fehler(zl, k):
    f = 0.0
    for z in zl:
        v = vorhersage(z, k)
        f += (z["verl"] - v) ** 2
        if DURCHLASS and z.get("gruppen") and MODELL == "Potenzial":
            f += FAMILIE_GEWICHT * sum((z["verl"] * s - v * m) ** 2 for s, m in zip(z["gruppen"], aufteilung(z, k)))
    if DURCHLASS:
        f += DURCHLASS_PRIOR * sum(math.log(max(1e-6, x)) ** 2 for x in k[NK + (len(TYPEN) if JE_TURMART else 0):])
    return f


def suche(zl, k, schritte, maxrunden=4000):
    best, f, runden = list(k), fehler(zl, k), 0
    while max(schritte) > 1e-3 and runden < maxrunden:
        runden += 1
        besser = False
        for i, s in enumerate(schritte):
            for d in (s, -s):
                t = list(best)
                lo, hi = grenzen()[i]
                t[i] = min(hi, max(lo, t[i] + d))
                ft = fehler(zl, t)
                if ft < f - 1e-9:
                    best, f, besser = t, ft, True
        if not besser:
            schritte = [s / 2 for s in schritte]
    return best, f


def suche_schnell(zl, k, maxrunden=80):
    """25.12.2026: Levenberg-Marquardt mit Grenzen, gleiches Fehlermass wie suche() ohne Durchlass (kleinste Quadrate auf dem Verlust).
    suche() brauchte mit 7 Plaenen ueber 20 min je Kreuzpruefung, diese Suche Sekunden. Werte an der Grenze bleiben dort, solange der
    Fehler nach aussen faellt."""
    import numpy as np
    lo, hi = (np.array(x, float) for x in zip(*grenzen()))
    ziel = np.array([z["verl"] for z in zl])
    rest = lambda x: ziel - np.array([vorhersage(z, x) for z in zl])
    x = np.clip(np.array(k, float), lo, hi)
    r = rest(x)
    f, lam = r @ r, 1e-2
    for _ in range(maxrunden):
        J = np.empty((len(r), len(x)))
        for i in range(len(x)):
            h = 1e-4 * max(1e-2, abs(x[i]))
            h = -h if x[i] + h > hi[i] else h
            y = x.copy()
            y[i] += h
            J[:, i] = (rest(y) - r) / h
        g, alt, besser = J.T @ r, f, False
        frei = ~(((x <= lo) & (g > 0)) | ((x >= hi) & (g < 0)))
        A = J[:, frei].T @ J[:, frei]
        for _ in range(10):
            s = np.zeros_like(x)
            s[frei] = np.linalg.lstsq(A + lam * np.diag(np.diag(A) + 1e-9), -g[frei], rcond=None)[0]
            y = np.clip(x + s, lo, hi)
            ry = rest(y)
            if ry @ ry < f:
                x, r, f, lam, besser = y, ry, ry @ ry, lam / 3, True
                break
            lam *= 4
        if not besser or alt - f < 1e-6 * alt:
            break
    return [float(v) for v in x], float(f)


def grenzen():
    g = (GRENZEN_POT if MODELL == "Potenzial" else GRENZEN)[:NK]
    if JE_TURMART:
        g = g + [(0.3, 3.0)] * len(TYPEN)
    if DURCHLASS:
        g = g + [DL_GRENZE] * len(DL_NAMEN)
    return g


def namen():
    return NAMEN + (tuple(f"r_{t}" for t in TYPEN) if JE_TURMART else ()) + (DL_NAMEN if DURCHLASS else ())


def eiche(zl, jetzt, alle_starts=True):
    """beste Suche ueber den Stand jetzt und die festen Starts; Zusatzwerte (r_Typ, Durchlass) beginnen bei 1"""
    zusatz = [1.0] * (len(namen()) - NK)
    starts = (jetzt[:NK],) + (STARTS[MODELL] if alle_starts else ())
    bestes = None
    for i, start in enumerate(starts):
        voll = list(start) + (list(jetzt[NK:]) if i == 0 and len(jetzt) > NK else zusatz)
        voll = [min(hi, max(lo, v)) for v, (lo, hi) in zip(voll, grenzen())]
        k, f = (suche(zl, voll, [20, 0.3, 5, 0.02, 0.1, 0.02, 0.1, 0.2, 0.2, 20.0] + [0.2] * len(zusatz)) if DURCHLASS
                else suche_schnell(zl, voll))
        if bestes is None or f < bestes[1]:
            bestes = (k, f)
    return bestes


def phasen_urteil(zl, k, streuung):
    """21.12.2026 (--kreuz): je Lauf Phasensummen Spiel/Modell in % des Kerns der Zeit, gegen die Toleranz wie abgleich.py.
    Rueckgabe (Phasen innerhalb, Phasen gesamt, Liste der Abweichungen)."""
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
            je[p] = (s + z["verl"] * z["skala"], m + vorhersage(z, k) * z["skala"], n + 1)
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


def kreuz(zl, jetzt):
    """21.12.2026: je Laufnummer (Reihenfolge der Starts im Plan) ohne diese Laeufe eichen und an ihnen pruefen"""
    nummer = {}
    for plan in {z["plan"] for z in zl}:
        for i, lauf in enumerate(sorted({z["lauf"] for z in zl if z["plan"] == plan})):
            nummer[(plan, lauf)] = i
    streuung = ab.lade_streuung()
    alt_drin = neu_drin = gesamt = 0
    vorher = []   # 21.12.2026 (Konzept Abnahme): Vorhersage ohne die eigenen Laeufe, fuer das Fehlerband
    for f in sorted(set(nummer.values())):
        aus = [z for z in zl if nummer[(z["plan"], z["lauf"])] == f]
        ein = [z for z in zl if nummer[(z["plan"], z["lauf"])] != f]
        if not aus or not ein:
            continue
        # 25.12.2026: alle Starts (vorher nur der Stand jetzt; dasselbe Modell bekam so 10,2 oder 13,2 % je nach Startwert)
        k, _ = eiche(ein, jetzt, alle_starts=not DURCHLASS)
        vorher += [(z, vorhersage(z, k)) for z in aus]
        d_alt, g, _ = phasen_urteil(aus, jetzt, streuung)
        d_neu, _, daneben = phasen_urteil(aus, k, streuung)
        alt_drin, neu_drin, gesamt = alt_drin + d_alt, neu_drin + d_neu, gesamt + g
        print(f"  Laufnummer {f + 1}: {len(aus)} Wellen ausgelassen | Phasen in Toleranz bisher {d_alt}/{g}, neu {d_neu}/{g}"
              f" | Fehler bisher {fehler(aus, jetzt):.0f}, neu {fehler(aus, k):.0f}")
        for x in daneben:
            print(f"      daneben: {x}")
    print(f"Kreuzpruefung: Phasen in Toleranz bisher {alt_drin}/{gesamt}, neu {neu_drin}/{gesamt}")
    fb = fehlerband_aus(vorher)
    ein_fb = fehlerband_aus([(z, vorhersage(z, jetzt)) for z in zl])
    if fb:
        print(f"Fehlerband ({ab.BLOCK}-Wellen-Summen je Plan): ausserhalb der Eichung u je Plan {fb['plan']:.1%}, Mischung {fb['mischung']:.1%}, "
              f"Mittel {fb['mittel']:+.1%}" + (f" | in der Eichung (Stand jetzt) {ein_fb['plan']:.1%} / {ein_fb['mischung']:.1%}" if ein_fb else ""))
    return fb


def fehlerband_aus(paare_z):
    """[(Zeile, Vorhersage in % des Bezugskerns)] -> abgleich.fehlerband ueber die Blocksummen je Plan (Spiel und Modell je Lauf)"""
    laeufe = {}
    for z, v in paare_z:
        s, m = laeufe.setdefault((z["plan"], z["lauf"]), ({}, {}))
        s[z["welle"]] = z["verl"] * z["skala"]
        m[z["welle"]] = v * z["skala"]
    je = {}
    for (plan, _), (s, m) in laeufe.items():
        sb, mb = ab.block_summen(ab.phasen_summen(s, 999)), ab.block_summen(ab.phasen_summen(m, 999))
        for b in sb:
            x = je.setdefault((plan, b), ([], []))
            x[0].append(sb[b])
            x[1].append(mb[b])
    return ab.fehlerband([(p, b, s, m) for (p, b), (s, m) in sorted(je.items())])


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
    ap.add_argument("--modell", choices=("Durchbruch", "Potenzial"), help="Kurvenform (Standard: VerlustModell der Annahmen)")
    ap.add_argument("--durchlass", action="store_true", help="Durchlass je Turmart und Gegnergruppe mit eichen (21.12.2026)")
    ap.add_argument("--kreuz", action="store_true", help="Kreuzpruefung: je Laufnummer ohne diese Laeufe eichen, an ihnen pruefen")
    ap.add_argument("--schreiben", action="store_true")
    a = ap.parse_args()
    roh = json.load(open(ANNAHMEN, encoding="utf-8"))
    global MODELL, JE_TURMART, DURCHLASS
    JE_TURMART, DURCHLASS = a.je_turmart, a.durchlass
    alt_modell = roh.get("VerlustModell", {}).get("Wert", "Durchbruch")
    MODELL = a.modell or alt_modell
    zl = daten(a.ab)
    print(f"Kurvenform {MODELL}" + (f" (bisher {alt_modell}: 'Stand jetzt' rechnet die alten Werte in der neuen Form)" if MODELL != alt_modell else ""))
    print(f"{len(zl)} Wellen aus {len(set(z['plan'] for z in zl))} Plaenen ab {a.ab}")
    # Stand jetzt: Kurvenwerte, r_Typ 1 (Mehrziel steckt schon im Q), Durchlass wie eingetragen
    jetzt = ([roh[n]["Wert"] if n in roh else VORGABE[n] for n in NAMEN] + ([1.0] * len(TYPEN) if JE_TURMART else [])
             + ([roh[n]["Wert"] if n in roh else 1.0 for n in DL_NAMEN] if DURCHLASS else []))
    print(f"davon mit Kernschaden je Gruppe: {sum(1 for z in zl if z.get('gruppen'))} Wellen")
    bericht(zl, jetzt, "Stand jetzt")
    kreuz_fb = kreuz(zl, jetzt) if a.kreuz else None
    k, f = eiche(zl, jetzt)
    print("Neu: " + ", ".join(f"{n} {v:.3f}" for n, v in zip(namen(), k)))
    bericht(zl, k, "Neu geeicht")
    if a.schreiben:
        shutil.copy(ANNAHMEN, os.path.join(HIER, "Archiv", "strategie_annahmen_vor_eiche_durchbruch.json"))
        quelle = (f"eiche_durchbruch.py {len(zl)} Wellen fester Plaene ab {a.ab} (messungen.py), Q aus dem Modell-Nachspiel, "
                  f"Laeufe frueherer Balance-Staende mit der damaligen Balance, Vorhersage mit KernPanzer und KernSchild 2000 LP"
                  + (", Mehrziel je Turmart mitgeeicht" if a.je_turmart else ""))
        roh["VerlustModell"] = ({"Wert": "Potenzial", "Quelle": "15.12.2026 Nachmessung Gegnerleben 1,25: beim Durchbruch kostet eine Welle 6-8 s ihres vollen Schadens am Kern, fast unabhaengig von Q - Kurve gibt Sekunden, mal Schadenspotenzial der Welle"}
                                if MODELL == "Potenzial" else
                                {"Wert": "Durchbruch", "Quelle": "04.12.2026 Spur S: Kern bricht im Spiel an einer Schwelle ein, die mit der Turmzahl waechst (Testfenster 1+2)"})
        for n, v in zip(NAMEN, k):
            roh[n] = {"Wert": round(v, 3), "Quelle": quelle}
        if DURCHLASS:
            for n, v in zip(DL_NAMEN, k[NK + (len(TYPEN) if JE_TURMART else 0):]):
                roh[n] = {"Wert": round(v, 3), "Quelle": f"{quelle}, Durchlass je Turmart und Gegnergruppe (Konzept Modell Mono-Linien 21.12.2026)"}
        if a.je_turmart:
            for t, r in zip(TYPEN, k[NK:NK + len(TYPEN)]):
                alt = roh[f"Mehrziel_{t}"]["Wert"]
                roh[f"Mehrziel_{t}"] = {"Wert": round(alt * r, 3), "Quelle": f"{quelle}: bisher {alt} x {r:.3f}"}
        json.dump(roh, open(ANNAHMEN, "w", encoding="utf-8"), ensure_ascii=False, indent=2)
        print("geschrieben:", ANNAHMEN, "- jetzt python abgleich.py" + (" (vorher ein zweites Mal eichen: Q ist neu)" if a.je_turmart else ""))
    if kreuz_fb and (a.schreiben or (MODELL == alt_modell and not JE_TURMART and not DURCHLASS)):
        # 21.12.2026 (Konzept Abnahme): Fehlerband der Kreuzpruefung fuer abgleich.py, gueltig fuer den Modellstand nach diesem Lauf
        json.dump(dict(kreuz_fb, datum=datetime.datetime.now().strftime("%Y-%m-%d %H:%M"), annahmen_hash=ab.annahmen_hash(),
                       hinweis=f"eiche_durchbruch.py --kreuz ab {a.ab}: je Laufnummer ohne diese Laeufe geeicht, an ihnen die {ab.BLOCK}-Wellen-Summen "
                               "je Plan verglichen (Konzept Abnahme 21.12.2026). abgleich.py nimmt je Wert das Groessere aus diesem und dem eigenen Band."),
                  open(ab.KREUZ, "w", encoding="utf-8"), ensure_ascii=False, indent=2)
        print("Fehlerband der Kreuzpruefung geschrieben:", ab.KREUZ)


if __name__ == "__main__":
    main()
