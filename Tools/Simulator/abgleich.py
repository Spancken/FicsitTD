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
Bestanden je Gruppe: jede Phase |Spiel - Modell| <= Toleranz. Toleranz je Phase = halbe Spannweite der Streuungsmessung
(streuung.json, Paket Mess-Streuung) + SPIELRAUM; ohne Messung STANDARD_TOLERANZ.
Daneben mit weniger als NACH_MAX Läufen: "nachmessen" - das Werkzeug fordert den Messplan an (Paket Balance-Kontrolle), keine neue Regel.
Daneben mit NACH_MAX Läufen: nicht bestanden, das Modell ist daneben (Konzept Baustein E, Klasse 2).
Rasterläufe (Prüfstand bis 16.12. 15:45) werden nur angezeigt (Marius 17.12.), ebenso Läufe vor dem Rezeptwechsel-Fix (bis 18.12. 07:52, Marius 18.12.: breite Messbasis).

Ergebnis: Ausgabe/Abgleich/abgleich.md und abgleich_stand.json (einchecken). sim_alle_modi.py liest abgleich_stand.json
und meldet "Modell nicht bestätigt", solange der Abgleich fehlt, durchgefallen ist oder die Modellannahmen seitdem geändert wurden.

  python abgleich.py [--ab "2026-12-13 11:52:10"] [--laeufe 40]
  python abgleich.py --streuung      Streuung aus den Messläufen des heutigen Stands nach streuung.json schreiben
Exit 0 bestanden, 1 nicht bestanden, 2 zu wenige Läufe, 3 offen (nachmessen).
"""
import argparse
import datetime
import hashlib
import json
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
NACH_MAX = 3               # so viele Läufe je Gruppe, bevor "daneben" gilt
MIN_LAEUFE = 3
AB = "2026-12-13 11:52:10"   # Läufe ab hier: Spur-S-Modell, Balance-Stände in messungen.BALANCE_STAENDE vollständig
MESS = "-Mess"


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
        e = json.load(open(ablage, encoding="utf-8")).get(name)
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
            "spiel_kern": [round(w["kern"]) for w in l["wellen"]], "modell_kern": [round(x) for x in m["kern"][:len(l["wellen"])]]}


def lade_streuung():
    return json.load(open(STREUUNG, encoding="utf-8")) if os.path.exists(STREUUNG) else {}


def toleranz(streuung, plan, p):
    s = streuung.get("plaene", {}).get(plan, {}).get(f"P{p}")
    return (s + SPIELRAUM, True) if s is not None else (STANDARD_TOLERANZ, False)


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
    urteile, nachmessen = {}, []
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
        urteil = "ok" if ok else ("nachmessen" if len(ls) < NACH_MAX else "daneben")
        heute = nr == len(me.BALANCE_STAENDE) and pnr == len(me.PRUEFSTAND_STAENDE)
        if urteil == "nachmessen" and not g["raster"] and heute:
            nachmessen.append(plan + MESS if os.path.exists(os.path.join(me.PLAENE, plan + MESS + ".json")) else plan)
        elif urteil == "nachmessen" and not g["raster"]:
            urteil = "daneben"   # alter Balance- oder Prüfstand-Stand: nachmessen geht nicht mehr, zählt wie daneben
        urteile[name] = {"urteil": urteil, "gewertet": not g["raster"], "phasen": zeilen_ph, "gemessen": gemessen, "laeufe": ls, "modell": m}

    gewertet = {n: u for n, u in urteile.items() if u["gewertet"]}
    n_laeufe = sum(len(u["laeufe"]) for u in gewertet.values())
    genug = n_laeufe >= MIN_LAEUFE
    daneben = [n for n, u in gewertet.items() if u["urteil"] == "daneben"]
    offen = [n for n, u in gewertet.items() if u["urteil"] == "nachmessen"]
    ergebnis = "zu wenige Läufe" if not genug else "nicht bestanden" if daneben else "offen (nachmessen)" if offen else "bestanden"
    bestanden = ergebnis == "bestanden"
    jetzt = datetime.datetime.now().strftime("%Y-%m-%d %H:%M")
    zeilen = [f"# Abgleich Modell gegen Spiel ({jetzt})", "",
              f"Ergebnis: **{ergebnis}** ({n_laeufe} gewertete Läufe in {len(gewertet)} Gruppen, "
              f"{sum(len(u['laeufe']) for u in urteile.values()) - n_laeufe} mit altem Prüfstand nur angezeigt, ab {a.ab}).", "",
              f"Verglichen wird der Kernschaden je Phase ({PHASE} Wellen, Summe Kernverlust in % des Kerns). Toleranz = gemessene Streuung "
              f"+ {SPIELRAUM:.0f} Punkte, ohne Streuungsmessung {STANDARD_TOLERANZ:.0f} Punkte (markiert mit *). "
              f"Die Fallwelle wird nur angezeigt (Konzept Balance ohne Dauertest, 17.12.2026).", "",
              "| Plan | Läufe | Phase: Spiel / Modell (Toleranz) | Fallwelle Spiel | Modell: gefallen bis dahin | Urteil |", "|---|---|---|---|---|---|"]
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
        wert = {"ok": "ja", "nachmessen": "nachmessen", "daneben": "**daneben**"}[u["urteil"]] + ("" if u["gewertet"] else " (nur Anzeige)")
        zeilen.append(f"| {name} | {len(u['laeufe'])} | {ph} | {faelle} | {', '.join(modell_fall)} | {wert} |")
    if nachmessen:
        zeilen += ["", "**Nachmessen** (Konzept Baustein C, bis " + str(NACH_MAX) + " Läufe je Plan): " + ", ".join(sorted(set(nachmessen)))
                   + " - am einfachsten Paket Balance-Kontrolle."]
    zeilen += ["", "## Kern je Welle (Spiel / Modell, %)", ""]
    for name, u in urteile.items():
        for e in u["laeufe"]:
            zeilen.append(f"- {name} ({e['start']}{', Messlauf' if e['messlauf'] else ''}): "
                          + " ".join(f"W{i + 1} {s}/{mo}" for i, (s, mo) in enumerate(zip(e["spiel_kern"], e["modell_kern"]))))
    zeilen += ["", "Bestanden heißt: Die Bänder von sim_alle_modi.py sind für die Balance verwendbar. Daneben: erst das Modell eichen "
               "(Konzept Baustein E, Klasse 2). Nachmessen: weitere Messläufe, keine Regeländerung."]
    os.makedirs(AUS, exist_ok=True)
    open(os.path.join(AUS, "abgleich.md"), "w", encoding="utf-8").write("\n".join(zeilen) + "\n")
    json.dump({"datum": jetzt, "bestanden": bestanden, "ergebnis": ergebnis, "laeufe": n_laeufe, "annahmen_hash": annahmen_hash(),
               "streuung_gemessen": bool(streuung), "nachmessen": sorted(set(nachmessen)),
               "hinweis": "abgleich.py (Kernschaden je Phase, 17.12.2026); sim_alle_modi.py meldet 'Modell nicht bestaetigt', solange bestanden false ist oder der Hash nicht passt",
               "plaene": {n: {"urteil": u["urteil"], "gewertet": u["gewertet"], "laeufe": len(u["laeufe"]),
                              "phasen": {f"P{p}": {"spiel": round(s, 1), "modell": round(mo, 1), "toleranz": t} for p, s, mo, d, t, _, g in u["phasen"]}}
                          for n, u in urteile.items()}},
              open(STAND, "w", encoding="utf-8"), ensure_ascii=False, indent=2)
    print("\n".join(zeilen))
    return {"bestanden": 0, "nicht bestanden": 1, "zu wenige Läufe": 2}.get(ergebnis, 3)


if __name__ == "__main__":
    sys.exit(main())
