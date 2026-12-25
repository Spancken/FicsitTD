"""Abgleich Modell gegen Spiel - Pflichtprüfung, bevor Simulator-Ergebnisse die Balance bestimmen (24.11.2026, neu 17.12.2026).

Anlass 24.11.: Der Simulator schlug 40 Start-Coupons mit 63 % mehr Gegnerleben vor, im Spiel fielen alle Läufe in W6. Seitdem gilt
(Marius 24.11.): Der Simulator stellt die Balance nur ein, wenn er die Testläufe im Spiel richtig vorhersagt.

17.12.2026 (Marius: Konzept statt Einzelregeln, Satisfactory/Notizen/Konzept-Balance-ohne-Dauertest-2026-12-17.md):
Verglichen wird nicht mehr die Fallwelle, sondern der **Kernschaden je Phase** (Summe Kernverlust_Proz über 5 Wellen).
Die Fallwelle ist ein Kipppunkt (gleicher Plan W12/W16, Modell 18 von 40 in W16, Rest W19-27) und wird nur noch angezeigt.
Damit entfallen Kippregel (14.12.), Grenze ±2 Wellen und Kern ±15 Punkte (24.11./16.12.).

Ablauf je Lauf eines festen Testplans (Strat-*, P12-K*, Messpläne Strat-*-Mess), gespielt nach der letzten Änderung seiner Plandatei:
  1. Ausbau, Forschung und Balance-Overrides aus der Plandatei (messungen.plan_ausbau), Balance- und Prüfstand-Stand der Zeit
  2. Modell spielt den Plan auf 40 Wellen-Zufällen als Messlauf (Kern fällt nicht, Schaden zählt voll), Median je Phase
  3. Spiel: Messläufe (Test.KernMesslauf) liefern alle Phasen; gefallene Normalläufe die Phasen vor der Fallwelle
  4. Gruppe = Plan (ohne -Mess), Balance-Stand, Prüfstand-Stand. Spielwert je Phase = Mittel der Läufe der Gruppe.
Bis 21.12.2026 bestanden je Gruppe: jede Phase |Spiel - Modell| <= Toleranz (heute nur Anzeige, siehe unten). Toleranz je Phase = halbe Spannweite der Streuungsmessung
(streuung.json, Paket Mess-Streuung) + SPIELRAUM; ohne Messung STANDARD_TOLERANZ.
Bis 21.12.2026 forderte das Werkzeug bei "daneben" Läufe nach ("nachmessen", höchstens 3 je Gruppe); entfallen.
Rasterläufe (Prüfstand bis 16.12. 15:45) werden nur angezeigt (Marius 17.12.), ebenso Läufe vor dem Rezeptwechsel-Fix (bis 18.12. 07:52, Marius 18.12.: breite Messbasis).

Ergebnis: Ausgabe/Abgleich/abgleich.md und abgleich_stand.json (einchecken). sim_alle_modi.py liest abgleich_stand.json
und meldet "Modell nicht bestätigt", solange der Abgleich fehlt, durchgefallen ist oder die Modellannahmen seitdem geändert wurden.

  python abgleich.py [--ab "2026-12-13 11:52:10"] [--laeufe 40]
  python abgleich.py --streuung      Streuung aus den Messläufen des heutigen Stands nach streuung.json schreiben

21.12.2026 (Marius: Konzept Abnahme angenommen, Satisfactory/Notizen/Konzept-Abnahme-Modell-2026-12-21.md):
Das Bestanden je Phase (Baustein C) ist ersetzt. Ein Wiederholungslauf trifft 96/109 Phasen, das Modell 74/109, weil es je Plan
systematisch daneben liegt (Phasenverteilung), über 15 Wellen aber so genau ist wie ein Wiederholungslauf (RMS 19,5 gegen 18,4).
  1. Summenprüfung: je Plan und Stand die Summen über 15 Wellen (BLOCK), Spiel = Mittel der Läufe, Modell = Mittel der Nachspiele.
     Fehlerband u: relativer Fehler (Modell - Spiel) / max(Spiel, BODEN), RMS über die Plan-Blöcke = u je Plan; u der Mischung =
     Wurzel(Mittel^2 + u_plan^2 / Zahl der Pläne). Liegt eine Kreuzprüfung (eiche_durchbruch.py --kreuz -> fehlerband_kreuz.json)
     zum selben Modellstand vor, gilt je Wert das Größere.
  2. Bestanden: genug Läufe, das Band der Stufen-Erfolge (Verlust x (1 +- u Mischung), erfolg_band mit BAND_SEEDS Wellen-Zufällen) ist in jeder Stufe
     höchstens 2 x ZIEL_ERFOLG_BREITE breit (halbe Breite <= ±10 Punkte), und keine Hebelprobe ist daneben.
  3. Hebelprobe: hat ein Plan gewertete Läufe in zwei Balance-Ständen, muss die Änderung der 15-Wellen-Summen im Spiel dieselbe
     Richtung haben wie im Modell und im Band liegen (Toleranz der beiden Blöcke quadratisch addiert).
  4. Phasen (5 Wellen) und Fallwelle bleiben im Bericht, nur als Anzeige. Spannung je Phase und Glückswelle werden aus den Messläufen
     guter Pläne (nicht Mono) des heutigen Stands gemessen ("spiel_kennzahlen") und von der Zielbild-Ampel gelesen.
Exit 0 bestanden, 1 nicht bestanden, 2 zu wenige Läufe.
"""
import argparse
import datetime
import hashlib
import json
import math
import os
import random
import statistics
import sys

import messungen as me
import simulator as sim
import strategie_plaene as sp
import strategien as st

HIER = os.path.dirname(os.path.abspath(__file__))
AUS = os.path.join(HIER, "Ausgabe", "Abgleich")
STAND = os.path.join(HIER, "abgleich_stand.json")
STREUUNG = os.path.join(HIER, "streuung.json")
ANNAHMEN = [os.path.join(HIER, n) for n in ("strategie_annahmen.json", "annahmen.json")]
PHASE = 5                  # Wellen je Phase
SPIELRAUM = 5.0            # Prozentpunkte über der gemessenen Streuung (Konzept Baustein C)
STANDARD_TOLERANZ = 15.0   # Prozentpunkte je Phase, solange die Streuung eines Plans nicht gemessen ist
MIN_LAEUFE = 3
AB = "2026-12-13 11:52:10"   # Läufe ab hier: Spur-S-Modell, Balance-Stände in messungen.BALANCE_STAENDE vollständig
MESS = "-Mess"
BLOCK = 15                 # Wellen je Summenblock (Konzept Abnahme 21.12.2026)
BODEN = 50.0               # Punkte: kleine Summen zählen für den relativen Fehler wie diese Summe
KREUZ = os.path.join(HIER, "fehlerband_kreuz.json")
BAND_SEEDS = (7, 8, 9)     # Wellen-Zufälle für das Band der Stufen-Erfolge (ein Zufall rauscht etwa ±3 Punkte)


def annahmen_hash():
    h = hashlib.sha256()
    for p in ANNAHMEN + [os.path.join(HIER, "strategien.py"), os.path.join(HIER, "simulator.py")]:
        if os.path.exists(p):
            h.update(open(p, "rb").read())
    return h.hexdigest()


def basis(name):
    return name[:-len(MESS)] if name.endswith(MESS) else name


def plan_strategie(name):
    """Doktrin und Gabeln der Quellstrategie für Strat-Pläne (auch deren Messpläne), sonst None (FesterLauf-Standard)"""
    ablage = os.path.join(sp.bk.AUS, "strategie_plaene.json")
    name = basis(name)
    if name.startswith("Strat-") and os.path.exists(ablage):
        alle = json.load(open(ablage, encoding="utf-8"))
        e = alle.get(name)
        if e is None and name.rsplit("-", 1)[-1] in me.STUFEN.values():
            e = alle.get(name.rsplit("-", 1)[0])   # 25.12.2026: Stufenlaeufe (<Plan>-Hart-Mess) spielen die Quellstrategie des Grundplans
        if e is not None:
            return st.strategien(random.Random(7))[e["Strategie"]]
    return None


def phasen_summen(verluste, bis_welle):
    """{Phase: Summe Kernverlust} für alle vollständigen Phasen mit Wellen < bis_welle. verluste: {Welle: Prozent}"""
    aus = {}
    for p in range(1, 99):
        w = list(range((p - 1) * PHASE + 1, p * PHASE + 1))
        if w[-1] >= bis_welle:
            break
        if all(x in verluste for x in w):
            aus[p] = sum(verluste[x] for x in w)
    return aus


def modell_kurve(name, stufe, laeufe=40, stand=None, z_stand=None, feste_wellen=None):
    """Modell als Messlauf: Median-Kern je Welle (Anzeige), Median-Kernschaden je Phase, Fallwellen der Läufe.
    stand: Abweichungen des Balance-Stands, mit dem der Lauf gespielt wurde (messungen.balance_stand); Plan-Overrides gehen vor.
    z_stand: Abweichungen der Modellannahmen für den Prüfstand der Zeit (messungen.pruefstand_stand, 17.12.2026).
    feste_wellen: {Welle: (Gegner, Elite)} wie im Spiel gespielt (messungen.wellenplan_des_laufs, 18.12.2026), sonst Zufallswellen."""
    pa = me.plan_ausbau(name)
    if not pa or not pa["bis"]:
        return None
    bal = dict(stand or {})
    bal.update(pa["balance"])
    B, A, Z, katalog, phasen, K, gabeln, _ = st.lade_alles(bal)
    Z.update(z_stand or {})
    s = plan_strategie(name)
    wellen = sim.Wellen(B, katalog, phasen, A["Gegner_GrundLP"], stufe)
    kurven, ende, phasen_l, verluste = [], [], [], []
    for i in range(laeufe):
        rng_w = random.Random(7919 + i)
        if s is not None:
            L = sp.PlanLauf(s, pa["ausbau"], pa["forschung"], B, Z, K, gabeln, st.Turmwerte(B), st.Wirtschaft(B, Z), stufe)
        else:
            L = sp.FesterPlanLauf(pa["ausbau"], pa["forschung"], B, Z, K, gabeln, st.Turmwerte(B), st.Wirtschaft(B, Z), stufe)
        rng = random.Random(i)
        k, v, fall = [], {}, pa["bis"] + 1
        for n in range(1, pa["bis"] + 1):
            D = Z["WellenGrund"] + Z["WellenJe"] * (n - 1)
            zyklus = st.zyklus_min(Z, n, D)
            L.forsche(n, gabeln)
            L.baue(n, zyklus, D)
            L.verbrenne(n, zyklus, D)
            gegner, elite = feste_wellen[n] if feste_wellen and n in feste_wellen else wellen.erzeuge(n, rng_w)
            # 20.12.2026: gespielte Wellen sind schon gekuerzt (erste Welle einer neuen Front), nicht noch einmal kuerzen
            _, _, verlust = L.kampf(gegner, elite, n, rng, gekuerzt=bool(feste_wellen and n in feste_wellen))
            v[n] = verlust
            if L.kern <= 0:
                # Messlauf wie im Spiel (Test.KernMesslauf): rechnerisch gefallen, der Kern bleibt knapp über 0 und es geht weiter
                fall = min(fall, n)
                L.kern = 0.005
            k.append(max(0.0, L.kern))
            L.belohnung(n, len(gegner), elite, n % 10 == 0)
        kurven.append(k)
        ende.append(fall)
        phasen_l.append(phasen_summen(v, pa["bis"] + 1))
        verluste.append(v)
    med = [statistics.median(c[n] for c in kurven) for n in range(pa["bis"])]
    ph = {p: statistics.median(x[p] for x in phasen_l) for p in phasen_l[0]}
    vw = {n: statistics.median(x[n] for x in verluste) for n in range(1, pa["bis"] + 1)}
    return {"kern": med, "fall": statistics.median(ende), "faelle": ende, "phasen": ph, "bis": pa["bis"], "verlust": vw}


def lauf_eintrag(l, m, raster, messlauf):
    """Spielseite eines Laufs: Fallwelle (rechnerisch im Messlauf), Phasensummen bis vor die Fallwelle (Normallauf) bzw. alle"""
    wellen = {w["welle"]: w for w in l["wellen"]}
    gefallen = [w["welle"] for w in l["wellen"] if w["kern"] <= 0.5]
    fall = min(gefallen) if gefallen else (m["bis"] + 1 if l["wellen"][-1]["welle"] >= m["bis"] else None)
    if fall is None and not messlauf:
        return None   # abgebrochen, weder gefallen noch durchgespielt
    # 19.12.2026: ein Messlauf zählt auch abgebrochen (MonoTesla-Mess: in W45 blieb nur eine Manta, die keine Tesla trifft,
    # die Welle endete nie; Flamme-Mess: ab der ersten Welle mit ungeprüften Fronten abgeschnitten) - mit seinen vollständigen Phasen
    grenze = (m["bis"] + 1 if fall is not None else l["wellen"][-1]["welle"] + 1) if messlauf else fall
    ph = phasen_summen({n: w["verlust"] for n, w in wellen.items()}, grenze)
    return {"start": l["start"], "raster": raster, "messlauf": messlauf, "spiel_fall": fall, "phasen": ph, "bis_welle": l["wellen"][-1]["welle"],
            "verluste": {n: w["verlust"] for n, w in wellen.items() if n < grenze},
            "spiel_kern": [round(w["kern"]) for w in l["wellen"]], "modell_kern": [round(x) for x in m["kern"][:len(l["wellen"])]]}


def lade_streuung():
    return json.load(open(STREUUNG, encoding="utf-8")) if os.path.exists(STREUUNG) else {}


def toleranz(streuung, plan, p):
    s = streuung.get("plaene", {}).get(plan, {}).get(f"P{p}")
    return (s + SPIELRAUM, True) if s is not None else (STANDARD_TOLERANZ, False)


def block_summen(phasen):
    """{Block: Summe} aus Phasensummen ({Phase: Summe}), nur vollständige Blöcke zu BLOCK Wellen (Konzept Abnahme 21.12.2026)"""
    je = BLOCK // PHASE
    aus = {}
    for b in range(1, 20):
        ps = range((b - 1) * je + 1, b * je + 1)
        if all(p in phasen for p in ps):
            aus[b] = sum(phasen[p] for p in ps)
    return aus


def block_name(b):
    return f"W{(b - 1) * BLOCK + 1}-{b * BLOCK}"


def block_toleranz(streuung, plan, b):
    """Toleranz eines Blocks: Phasen-Toleranzen (Streuung + Spielraum) quadratisch addiert"""
    je = BLOCK // PHASE
    return math.sqrt(sum(toleranz(streuung, plan, p)[0] ** 2 for p in range((b - 1) * je + 1, b * je + 1)))


def fehlerband(paare):
    """paare: [(Plan, Block, [Spiel je Lauf], [Modell je Lauf])] -> Fehlerband (relativ). u je Plan = RMS der relativen Fehler
    (Modell - Spiel) / max(Spiel, BODEN) über die Plan-Blöcke; Mischung = Wurzel(Mittel^2 + u_plan^2 / Zahl der Pläne)."""
    rel, je = [], []
    for plan, b, s, m in paare:
        ms, mm = statistics.mean(s), statistics.mean(m)
        r = (mm - ms) / max(ms, BODEN)
        rel.append(r)
        je.append({"plan": plan, "block": block_name(b), "spiel": round(ms, 1), "modell": round(mm, 1), "rel": round(r, 3), "laeufe": len(s)})
    if not rel:
        return None
    u_plan = math.sqrt(sum(r * r for r in rel) / len(rel))
    mittel = statistics.mean(rel)
    n_pl = len({p for p, _, _, _ in paare})
    return {"plan": round(u_plan, 3), "mittel": round(mittel, 3), "mischung": round(math.sqrt(mittel ** 2 + u_plan ** 2 / n_pl), 3),
            "plaene": n_pl, "bloecke": len(rel), "je_block": je}


def lade_kreuz():
    """Fehlerband aus der Kreuzprüfung (eiche_durchbruch.py --kreuz), nur zum heutigen Modellstand, sonst None"""
    if not os.path.exists(KREUZ):
        return None
    k = json.load(open(KREUZ, encoding="utf-8"))
    return k if k.get("annahmen_hash") == annahmen_hash() else None


def spiel_kennzahlen(gruppen):
    """Messläufe guter Pläne (nicht Mono) im heutigen Balance- und Prüfstand-Stand: Median-Kernschaden je Phase, Median des größten
    Kernschadens einer Welle (ohne und mit Boss). Für die Zielbild-Ampel (Konzept Abnahme 4.4)."""
    import hebelkurve as hk
    ls = [e for (plan, nr, pnr, _wk), g in gruppen.items() if nr == len(me.BALANCE_STAENDE) and pnr == len(me.PRUEFSTAND_STAENDE)
          and not g["raster"] and hk.klasse(plan.replace("Strat-", "")) != "Mono" for e in g["laeufe"] if e["messlauf"]]
    if not ls:
        return None
    je = {}
    for e in ls:
        for p, v in e["phasen"].items():
            je.setdefault(p, []).append(v)
    wm = [max((v for n, v in e["verluste"].items() if n % 10), default=0.0) for e in ls]
    bm = [max(v for n, v in e["verluste"].items() if not n % 10) for e in ls if any(not n % 10 for n in e["verluste"])]
    return {"laeufe": len(ls), "phasen": {str(p): round(statistics.median(v), 1) for p, v in sorted(je.items())},
            "welle_max": round(statistics.median(wm), 1), "boss_max": round(statistics.median(bm), 1) if bm else None}


def summen_pruefung(gruppen, streuung):
    """Je gewerteter Gruppe und Block: Spiel- und Modellsumme je Lauf (Nachspiel desselben Laufs), Toleranz, Spiel gegen Spiel"""
    zeilen = []
    for (plan, nr, pnr, wk), g in gruppen.items():
        if g["raster"]:
            continue
        je = {}
        for e, m in zip(g["laeufe"], g["modelle"]):
            sb, mb = block_summen(e["phasen"]), block_summen(m["phasen"])
            for b in sb:
                if b in mb:
                    je.setdefault(b, ([], []))
                    je[b][0].append(sb[b])
                    je[b][1].append(mb[b])
        for b, (s, m) in sorted(je.items()):
            loo = [statistics.mean(s[:i] + s[i + 1:]) - s[i] for i in range(len(s))] if len(s) >= 2 else []
            zeilen.append({"plan": plan, "nr": nr, "pnr": pnr, "block": b, "spiel": s, "modell": m, "toleranz": block_toleranz(streuung, plan, b),
                           "loo": loo})
    return zeilen


def hebelprobe(summen):
    """Pläne mit gewerteten Läufen in zwei Balance-Ständen: Änderung der Blocksummen Spiel gegen Modell (jüngste zwei Stände)"""
    aus = []
    plaene = {}
    for z in summen:
        plaene.setdefault(z["plan"], {}).setdefault(z["nr"], {})[z["block"]] = z
    for plan, staende in plaene.items():
        if len(staende) < 2:
            continue
        a, b = sorted(staende)[-2:]
        for blk in sorted(set(staende[a]) & set(staende[b])):
            za, zb = staende[a][blk], staende[b][blk]
            ds = statistics.mean(zb["spiel"]) - statistics.mean(za["spiel"])
            dm = statistics.mean(zb["modell"]) - statistics.mean(za["modell"])
            tol = math.sqrt(za["toleranz"] ** 2 + zb["toleranz"] ** 2)
            richtung = ds * dm > 0 or abs(ds) <= tol
            aus.append({"plan": plan, "von": a, "nach": b, "block": block_name(blk), "spiel": round(ds, 1), "modell": round(dm, 1),
                        "toleranz": round(tol, 1), "ok": bool(richtung and abs(dm - ds) <= tol)})
    return aus


def erfolg_band(u_misch, u_plan):
    """Erfolg je Stufe (Hebelkurven-Läufe, BAND_SEEDS Wellen-Zufälle) bei Verlust x (1 + u), x 1 und x (1 - u): {Stufe: (lo, mitte, hi)};
    dazu die Linien-Kennzahlen der Zielbild-Ampel (Normal, u je Plan) als Abstand zur Mitte: {Kennzahl: (d_lo, d_hi)}"""
    import hebelkurve as hk
    import strategien as st_
    B = st_.lade_alles(stand=hk.STAND)[0]
    faelle = [(s, f) for s in hk.STUFEN for f in (1 + u_misch, 1.0, 1 - u_misch)] + [("Normal", 1 + u_plan), ("Normal", 1 - u_plan)]
    auftraege = [(s, hk.mit_fehler(B, s, {}, f), seed) for s, f in faelle for seed in BAND_SEEDS]
    erg = hk.rechne(auftraege)
    je = [sum(erg[i * len(BAND_SEEDS):(i + 1) * len(BAND_SEEDS)], []) for i in range(len(faelle))]
    stufen = {s: tuple(round(hk.erfolg(je[i * 3 + k]), 3) for k in range(3)) for i, s in enumerate(hk.STUFEN)}
    mitte = je[hk.STUFEN.index("Normal") * 3 + 1]
    km, klo, khi = (hk.linien_kennzahlen(x) for x in (mitte, je[-2], je[-1]))
    werte = lambda k: {"mono": k[0], "top": k[2], "abstand": min(k[3], k[4]) - k[0], "kern_tief": k[5]}
    wm, wl, wh = werte(km), werte(klo), werte(khi)
    linien = {n: (round(wl[n] - wm[n], 3), round(wh[n] - wm[n], 3)) for n in wm if None not in (wm[n], wl[n], wh[n])}
    return stufen, linien


def gruppen_modell(ms):
    """Modellseite einer Gruppe: ein Nachspiel je Lauf (eigene Wellen) oder dasselbe Zufallsmodell für alle; Phasen und Kern gemittelt"""
    eindeutig = list({id(m): m for m in ms}.values())
    if len(eindeutig) == 1:
        return eindeutig[0]
    bis = min(m["bis"] for m in eindeutig)
    phasen = {p: statistics.mean(m["phasen"][p] for m in eindeutig) for p in eindeutig[0]["phasen"] if all(p in m["phasen"] for m in eindeutig)}
    return {"kern": [statistics.mean(m["kern"][n] for m in eindeutig) for n in range(bis)], "fall": statistics.median(m["fall"] for m in eindeutig),
            "faelle": [f for m in eindeutig for f in m["faelle"]], "phasen": phasen, "bis": bis,
            "verlust": {n: statistics.mean(m["verlust"][n] for m in eindeutig) for n in range(1, bis + 1)}}


def schreibe_streuung(gruppen):
    """--streuung: halbe Spannweite je Phase aus den Messläufen des heutigen Balance- und Prüfstand-Stands (mindestens 2 Läufe)"""
    plaene = {}
    for (plan, nr, pnr, _wk), g in gruppen.items():
        if nr != len(me.BALANCE_STAENDE) or pnr != len(me.PRUEFSTAND_STAENDE):
            continue
        ls = [e for e in g["laeufe"] if e["messlauf"]]
        if len(ls) < 2:
            continue
        # je Phase alle Läufe, die sie ganz gespielt haben (ein abgebrochener Lauf nimmt den anderen nicht die letzte Phase)
        alle_p = sorted(set.union(*(set(e["phasen"]) for e in ls)))
        plaene[plan] = {f"P{p}": round((max(w) - min(w)) / 2, 1) for p in alle_p
                        for w in [[e["phasen"][p] for e in ls if p in e["phasen"]]] if len(w) >= 2}
        plaene[plan]["laeufe"] = len(ls)
    if not plaene:
        print("Keine Messläufe mit mindestens 2 Wiederholungen im heutigen Stand (Paket Mess-Streuung).")
        return 2
    json.dump({"datum": datetime.datetime.now().strftime("%Y-%m-%d %H:%M"), "hinweis": "abgleich.py --streuung: halbe Spannweite des "
               "Kernschadens je Phase (Prozentpunkte) über die Messläufe eines Plans im selben Stand. Toleranz = Wert + SPIELRAUM.",
               "plaene": plaene}, open(STREUUNG, "w", encoding="utf-8"), ensure_ascii=False, indent=2)
    print(json.dumps(plaene, ensure_ascii=False, indent=2))
    return 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ab", default=AB, help=f"nur Läufe ab dieser lokalen Zeit (Metriken.csv); Standard {AB}")
    ap.add_argument("--laeufe", type=int, default=40, help="Wellen-Zufälle je Modellplan")
    ap.add_argument("--streuung", action="store_true", help="Streuung aus den Messläufen nach streuung.json schreiben")
    a = ap.parse_args()
    # 14.12.2026: Läufe früherer Balance-Stände spielt das Modell mit den damaligen Werten nach (messungen.BALANCE_STAENDE).
    alle = me.laeufe(me.lade_wellen(a.ab))
    wplaene = me.lade_wellenplaene()
    gruppen, cache = {}, {}
    for l in alle:
        pfad = os.path.join(me.PLAENE, l["plan"] + ".json")
        if not os.path.exists(pfad):
            continue
        geaendert = datetime.datetime.fromtimestamp(os.path.getmtime(pfad)).strftime("%Y-%m-%d %H:%M:%S")
        if l["start"] < geaendert:
            continue   # gespielt mit einer älteren Fassung des Plans
        if not any(w["tuerme"] > 0 for w in l["wellen"]):
            continue   # Aufbau fehlgeschlagen (keine Türme), kein Modellfall
        if l["wellen"][0]["welle"] != 1:
            continue   # Plan startet nicht bei Welle 1 (Sprung), Kernverlauf nicht vergleichbar
        stufe = me.STUFEN.get(l["stufe"], "Normal")
        nr, stand = me.balance_stand(l["start"])
        pnr, z_stand = me.pruefstand_stand(l["start"])
        pa = me.plan_ausbau(l["plan"])
        messlauf = l["plan"].endswith(MESS) or bool(pa and pa["balance"].get("Test.KernMesslauf"))
        # Messplan und Normalplan teilen Ausbau und Modell; der Messschalter ändert am Modell nichts
        # 18.12.2026: Läufe mit protokollierten Wellen spielt das Modell mit genau diesen Wellen nach. Die gespielten Wellen eines
        # Plans streuen um 1-3 Gegner (Spitter-Variante, Nachzügler), deshalb je Lauf ein eigenes Nachspiel, aber eine Gruppe je
        # Plan und Stand; die Modellseite der Gruppe ist der Mittelwert der Nachspiele (gruppen_modell).
        fw = me.wellenplan_des_laufs(l, wplaene)
        wk = me.wellenplan_kennung(fw)
        schl = (basis(l["plan"]), stufe, nr, pnr, wk)
        if schl not in cache:
            cache[schl] = modell_kurve(l["plan"], stufe, a.laeufe, stand, z_stand, fw)
        m = cache[schl]
        if m is None:
            continue
        # 17.12.2026 (Marius: Rasterläufe nur anzeigen): Läufe mit Rasterplätzen zählen nicht für bestanden
        raster = me.pruefstand_nur_anzeigen(pnr)
        e = lauf_eintrag(l, m, raster, messlauf)
        if e is None:
            continue
        g = gruppen.setdefault((basis(l["plan"]), nr, pnr, wk is not None), {"modelle": [], "laeufe": [], "raster": raster})
        g["modelle"].append(m)
        g["laeufe"].append(e)
    for g in gruppen.values():
        g["modell"] = gruppen_modell(g["modelle"])
    if a.streuung:
        return schreibe_streuung(gruppen)

    streuung = lade_streuung()
    # Anzeige: Phasen (5 Wellen) je Gruppe wie bis zum 21.12.2026, ohne Einfluss auf das Ergebnis (Konzept Abnahme 4.1)
    urteile = {}
    for (plan, nr, pnr, wie_gespielt), g in gruppen.items():
        m, ls = g["modell"], g["laeufe"]
        zeilen_ph, ok, gemessen = [], True, True
        for p in sorted(m["phasen"]):
            werte = [e["phasen"][p] for e in ls if p in e["phasen"]]
            if not werte:
                continue
            spiel = statistics.mean(werte)
            tol, gem = toleranz(streuung, plan, p)
            gemessen &= gem
            d = spiel - m["phasen"][p]
            zeilen_ph.append((p, spiel, m["phasen"][p], d, tol, len(werte), gem))
            ok &= abs(d) <= tol
        if not zeilen_ph:
            continue
        name = plan if nr == len(me.BALANCE_STAENDE) else f"{plan} (Stand bis {me.BALANCE_STAENDE[nr][0][:16]})"
        if pnr == 0:
            name += " [Rasterplätze]"
        elif pnr < len(me.PRUEFSTAND_STAENDE):
            name += f" [Prüfstand bis {me.PRUEFSTAND_STAENDE[pnr][0][:16]}]"
        name += " [Wellen wie gespielt]" if wie_gespielt else ""
        urteile[name] = {"urteil": "ok" if ok else "daneben", "gewertet": not g["raster"], "phasen": zeilen_ph, "gemessen": gemessen, "laeufe": ls, "modell": m}

    gewertet = {n: u for n, u in urteile.items() if u["gewertet"]}
    n_laeufe = sum(len(u["laeufe"]) for u in gewertet.values())
    genug = n_laeufe >= MIN_LAEUFE

    # 21.12.2026 (Konzept Abnahme): Summenprüfung, Fehlerband, Band der Stufen-Erfolge, Hebelprobe
    import hebelkurve as hk
    summen = summen_pruefung(gruppen, streuung)
    fb_ein = fehlerband([(z["plan"], z["block"], z["spiel"], z["modell"]) for z in summen])
    kreuz = lade_kreuz()
    fb = dict(fb_ein) if fb_ein else None
    if fb:
        fb["quelle"] = "Nachspiel der gewerteten Läufe (in der Eichung)"
        if kreuz:
            for k in ("plan", "mischung"):
                fb[k] = max(fb[k], kreuz[k])
            fb["mittel"] = kreuz["mittel"] if abs(kreuz["mittel"]) > abs(fb["mittel"]) else fb["mittel"]
            fb["quelle"] += f", Kreuzprüfung vom {kreuz['datum']} (je Wert das Größere)"
        else:
            fb["quelle"] += ", ohne Kreuzprüfung zum heutigen Modell (eiche_durchbruch.py --kreuz)"
    band, linien_band = erfolg_band(fb["mischung"], fb["plan"]) if fb and genug else ({}, {})
    # halbe Bandbreite (hi - lo) / 2 gegen das halbe Zielband: "Band schmaler als das Zielband" (Konzept 4.1). Nicht je Seite, weil
    # die Mitte selbst rauscht (21.12.: Hart 40 / 51 / 53 %, unten 10,5 und oben 2 Punkte bei 13 Punkten Breite)
    breit = {s: (max(lo, mi, hi) - min(lo, mi, hi)) / 2 for s, (lo, mi, hi) in band.items()}
    band_ok = bool(band) and all(x <= hk.ZIEL_ERFOLG_BREITE + 1e-9 for x in breit.values())
    proben = hebelprobe(summen)
    proben_ok = all(p["ok"] for p in proben)
    sk = spiel_kennzahlen(gruppen)
    loo = [x for z in summen for x in z["loo"]]
    mod = [statistics.mean(z["modell"]) - s for z in summen for s in z["spiel"] if len(z["spiel"]) >= 2]
    rms = lambda xs: math.sqrt(sum(x * x for x in xs) / len(xs)) if xs else None

    ergebnis = ("zu wenige Läufe" if not genug or not fb else "bestanden" if band_ok and proben_ok else "nicht bestanden")
    bestanden = ergebnis == "bestanden"
    jetzt = datetime.datetime.now().strftime("%Y-%m-%d %H:%M")
    gruende = []
    if fb and genug and not band_ok:
        gruende.append("Band der Stufen-Erfolge breiter als ±" + f"{hk.ZIEL_ERFOLG_BREITE:.0%}: "
                       + ", ".join(f"{s} ±{x:.0%}" for s, x in breit.items() if x > hk.ZIEL_ERFOLG_BREITE + 1e-9))
    if not proben_ok:
        gruende.append("Hebelprobe daneben (Modell eichen, Klasse 2)")
    zeilen = [f"# Abgleich Modell gegen Spiel ({jetzt})", "",
              f"Ergebnis: **{ergebnis}**" + (f" ({'; '.join(gruende)})" if gruende else "")
              + f". {n_laeufe} gewertete Läufe in {len(gewertet)} Gruppen, "
              f"{sum(len(u['laeufe']) for u in urteile.values()) - n_laeufe} mit altem Prüfstand nur angezeigt, ab {a.ab}.", "",
              "Verfahren: Konzept Abnahme mit Fehlerband (21.12.2026). Verglichen werden die Summen des Kernschadens über "
              f"{BLOCK} Wellen je Plan. Daraus folgt das Fehlerband u des Modells. Bestanden heißt: Mit Verlust ±u ist das Band des "
              f"Erfolgs jeder Stufe höchstens ±{hk.ZIEL_ERFOLG_BREITE:.0%} breit (halbe Breite), und keine Hebelprobe ist daneben. Phasen (5 Wellen) und Fallwelle "
              "stehen nur zur Anzeige im Bericht.", ""]
    if fb:
        zeilen += ["## Fehlerband", "",
                   f"- u je Plan (Linienklassen): **±{fb['plan']:.0%}**, Mittel {fb['mittel']:+.0%}, u der Mischung (Stufen-Erfolg): **±{fb['mischung']:.0%}**",
                   f"- {fb['bloecke']} Blöcke aus {fb['plaene']} Plänen; Quelle: {fb['quelle']}"]
        if loo and mod:
            zeilen.append(f"- Je Lauf über {BLOCK} Wellen (Blöcke mit mindestens 2 Läufen): Modell gegen Lauf RMS {rms(mod):.1f} Punkte, "
                          f"Spiel gegen die übrigen Läufe desselben Plans RMS {rms(loo):.1f} Punkte")
        zeilen += ["", f"| Stufe | Erfolg bei Verlust x(1+u) / x1 / x(1-u) ({len(BAND_SEEDS)} Wellen-Zufälle) | halbe Breite | Ziel |", "|---|---|---|---|"]
        for s, (lo, mi, hi) in band.items():
            zeilen.append(f"| {s} | {lo:.0%} / {mi:.0%} / {hi:.0%} | ±{breit[s]:.0%} | {hk.ZIEL_ERFOLG[s]:.0%} ±{hk.ZIEL_ERFOLG_BREITE:.0%} |")
        if linien_band:
            namen = {"mono": "Mono im Mittel", "top": "stärkste Linie", "abstand": "Duo/Breit über Mono", "kern_tief": "Kern-Tiefpunkt guter Pläne"}
            zeilen += ["", "Linienklassen (Normal, Verlust ±u je Plan), Abstand zur Mitte: "
                       + ", ".join(f"{namen.get(k, k)} {lo * (1 if k == 'kern_tief' else 100):+.0f} / {hi * (1 if k == 'kern_tief' else 100):+.0f}"
                                   for k, (lo, hi) in linien_band.items()) + " (Punkte)"]
        zeilen += ["", f"## Summen über {BLOCK} Wellen je Plan (Spiel = Mittel der Läufe, Modell = Mittel der Nachspiele)", "",
                   "| Plan | Stand | Block | Läufe | Spiel | Modell | Abweichung | Toleranz (Anzeige) |", "|---|---|---|---|---|---|---|---|"]
        for z in summen:
            s_, m_ = statistics.mean(z["spiel"]), statistics.mean(z["modell"])
            zeilen.append(f"| {z['plan']} | {z['nr']} | {block_name(z['block'])} | {len(z['spiel'])} | {s_:.0f} | {m_:.0f} | "
                          f"{m_ - s_:+.0f} ({(m_ - s_) / max(s_, BODEN):+.0%}) | ±{z['toleranz']:.0f}{'' if abs(m_ - s_) <= z['toleranz'] else ' **!**'} |")
    zeilen += ["", "## Hebelprobe (Änderung zwischen zwei Balance-Ständen)", ""]
    if proben:
        zeilen += ["| Plan | Stand | Block | Spiel | Modell | Toleranz | Urteil |", "|---|---|---|---|---|---|---|"]
        zeilen += [f"| {p['plan']} | {p['von']} → {p['nach']} | {p['block']} | {p['spiel']:+.0f} | {p['modell']:+.0f} | ±{p['toleranz']:.0f} | "
                   f"{'ok' if p['ok'] else '**daneben**'} |" for p in proben]
    else:
        zeilen.append("Noch keine: Kein Plan hat gewertete Läufe in zwei Balance-Ständen. Die erste Balance-Kontrolle nach einer Hebel-Änderung liefert sie.")
    zeilen += ["", "## Spiel-Kennzahlen für die Zielbild-Ampel (Messläufe guter Pläne, heutiger Stand)", ""]
    if sk:
        zeilen.append(f"- {sk['laeufe']} Messläufe. Kernschaden je Phase (Median): " + " ".join(f"P{p} {v:.0f}" for p, v in sk["phasen"].items())
                      + f". Größter Kernschaden einer Welle (Median): {sk['welle_max']:.0f}, Boss "
                      + (f"{sk['boss_max']:.0f}" if sk["boss_max"] is not None else "–"))
    else:
        zeilen.append("Keine Messläufe guter Pläne im heutigen Stand.")
    zeilen += ["", "## Phasen je Gruppe (nur Anzeige)", "",
               f"Kernschaden je Phase ({PHASE} Wellen), Toleranz = gemessene Streuung + {SPIELRAUM:.0f} Punkte, ohne Streuungsmessung "
               f"{STANDARD_TOLERANZ:.0f} Punkte (*).", "",
               "| Plan | Läufe | Phase: Spiel / Modell (Toleranz) | Fallwelle Spiel | Modell: gefallen bis dahin | Phasen |", "|---|---|---|---|---|---|"]
    for name, u in urteile.items():
        m = u["modell"]
        ph = "; ".join(f"P{p} {s:.0f}/{mo:.0f} (±{t:.0f}{'' if g else '*'})" + ("" if abs(d) <= t else " **!**")
                       for p, s, mo, d, t, _, g in u["phasen"])
        faelle = ", ".join(("bis W%d gemessen" % e["bis_welle"] if e["spiel_fall"] is None else "W%d" % e["spiel_fall"] if e["spiel_fall"] <= m["bis"] else "überlebt")
                           + (" (Messlauf)" if e["messlauf"] else "")
                           for e in u["laeufe"])
        modell_fall = []
        for e in u["laeufe"]:
            x = e["spiel_fall"]
            if x is None:
                modell_fall.append("-")
                continue
            modell_fall.append(f"{sum(f <= x for f in m['faelle'])}/{len(m['faelle'])}" if x <= m["bis"] else f"{sum(f > m['bis'] for f in m['faelle'])}/{len(m['faelle'])} überleben")
        wert = u["urteil"] + ("" if u["gewertet"] else " (alter Prüfstand)")
        zeilen.append(f"| {name} | {len(u['laeufe'])} | {ph} | {faelle} | {', '.join(modell_fall)} | {wert} |")
    zeilen += ["", "## Kern je Welle (Spiel / Modell, %)", ""]
    for name, u in urteile.items():
        for e in u["laeufe"]:
            zeilen.append(f"- {name} ({e['start']}{', Messlauf' if e['messlauf'] else ''}): "
                          + " ".join(f"W{i + 1} {s}/{mo}" for i, (s, mo) in enumerate(zip(e["spiel_kern"], e["modell_kern"]))))
    zeilen += ["", "Bestanden heißt: Die Bänder von sim_alle_modi.py und die Hebelkurven sind mit dem Fehlerband für die Balance verwendbar "
               "(Zielbild-Ampel grün/gelb/rot). Nicht bestanden: erst das Modell eichen (Konzept Balance ohne Dauertest, Baustein E, Klasse 2); "
               "eine Modelländerung zählt, wenn sie u in der Kreuzprüfung verkleinert."]
    os.makedirs(AUS, exist_ok=True)
    open(os.path.join(AUS, "abgleich.md"), "w", encoding="utf-8").write("\n".join(zeilen) + "\n")
    json.dump({"datum": jetzt, "bestanden": bestanden, "ergebnis": ergebnis, "gruende": gruende, "laeufe": n_laeufe, "annahmen_hash": annahmen_hash(),
               "streuung_gemessen": bool(streuung),
               "hinweis": "abgleich.py (Konzept Abnahme mit Fehlerband, 21.12.2026); sim_alle_modi.py meldet 'Modell nicht bestaetigt', solange "
                          "bestanden false ist oder der Hash nicht passt; hebelkurve.py liest fehlerband und spiel_kennzahlen",
               "fehlerband": fb, "erfolg_band": {s: {"lo": lo, "mitte": mi, "hi": hi} for s, (lo, mi, hi) in band.items()},
               "linien_band": {k: {"lo": lo, "hi": hi} for k, (lo, hi) in linien_band.items()},
               "hebelprobe": proben, "spiel_kennzahlen": sk,
               "plaene": {n: {"urteil_phasen": u["urteil"], "gewertet": u["gewertet"], "laeufe": len(u["laeufe"]),
                              "phasen": {f"P{p}": {"spiel": round(s, 1), "modell": round(mo, 1), "toleranz": t} for p, s, mo, d, t, _, g in u["phasen"]}}
                          for n, u in urteile.items()}},
              open(STAND, "w", encoding="utf-8"), ensure_ascii=False, indent=2)
    print("\n".join(zeilen))
    return {"bestanden": 0, "nicht bestanden": 1, "zu wenige Läufe": 2}[ergebnis]


if __name__ == "__main__":
    sys.exit(main())
