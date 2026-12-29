"""Messplaene fuer die Karten (28.12.2026, Fahrplan-0.15 K10): je Karte ein Lauf W1-50 auf Normal mit gemessenem Kernschaden.

  python karten_messplaene.py                 Plaene Tests/Plaene/Karte-Mess-<Karte>.json, Paket Karten-Mess, Vorhersage karten_mess_vorhersage.json
  python karten_messplaene.py --nur-modell    nur Auswahl und Vorhersage zeigen

Der Modellspieler (sim_karten.KartenLauf, Linie "Breit", also alle fuenf Turmarten) baut die Karte aus. Daraus wird ein fester Plan je
Abschnitt: jeder Turm auf seinem Platz, Level und Munition je Turmart, Forschung. Derselbe Plan wird im Modell nachgespielt; die
Vorhersage je Welle liegt damit VOR dem Lauf im Spiel fest. Ausgewaehlt wird der Plan, der im Modell am ehesten auf der Kippe steht -
nur dort kommen Gegner bis zum Kern, und genau der Kernschaden ist im Modell noch nicht belegt.
Der Kern faellt im Lauf nicht (Test.KernMesslauf), der Schaden zaehlt voll (Metriken.csv, Kernverlust_Proz).
Ohne Turmtakt, Serienfertigung und Talente: der Selbsttest schaltet sie nicht ein, das Modell rechnet hier ebenso ohne sie."""
import argparse
import collections
import concurrent.futures as cf
import json
import os
import random
import statistics

import numpy as np

import kartenkampf as kk
import sim_karten as sk
import simulator as sim
import strategien as st
from strategie_plaene import REZEPT as REZEPT_EINSATZ

HIER = os.path.dirname(os.path.abspath(__file__))
TESTS = os.path.join(st.REPO, "Tests")
ABSCHNITTE = [0, 1, 2, 3, 4, 6, 8, 10, 12, 14, 16, 18, 20, 23, 26, 29, 32, 35, 38, 41, 44, 47]
STARTORT = "Grass Fields"
STUFE = "Normal"
# 28.12.2026: "ueberblick" setzt die Testfigur 35 m links / 15 m vor den Kern, dort faellt sie zu Boden. Auf der Spirale ist das der Weg: sie hielt
# die Gegner im Feuer der Tuerme auf (6 Festgefahrene, Messung unbrauchbar). Nach jedem Bild schwebt sie deshalb 60 m ueber dem Kern.
SCHWEBE = {"spielerNach": {"abstand": 0, "richtung": 0, "hoehe": 60}}
STUFEN_NR = {"Erkundung": 1, "Normal": 2, "Hart": 3, "Albtraum": 4}   # ohne Angabe nimmt das Spiel stufeVorschlag der Karte (Gabelung Hart, Spirale Albtraum)
OHNE = ("Turmtakt1", "Turmtakt2", "Serienfertigung")
VERSORGUNG = {"Bolzenturm": 200, "Gewehrturm": 200, "Nobelisk-Werfer": 200, "Flammenwerfer": 6000, "Himmelsturm": 200}
HIMMEL_LEVEL = 2
REZEPT = {**REZEPT_EINSATZ, "Raketentreibstoff": "Recipe_TD_Flame_Rocket", "Ionisiert": "Recipe_TD_Flame_Ionized"}


def wellen(D, B, saat):
    W = sim.Wellen(B, D["katalog"], D["phasen"], D["A"]["Gegner_GrundLP"], STUFE, bohrung=True)
    rng = random.Random(saat * 1009)
    return [W.erzeuge(n, rng) for n in range(1, 51)]


def werte(D, karte):
    B = dict(D["B"])
    d = D["karten"][karte].d
    B[f"Stufen.{STUFE}.GegnerLP"] *= d["lpFaktor"]
    B[f"Stufen.{STUFE}.Budget"] *= d["budgetFaktor"]
    B[f"Einsatz.{STUFE}.LPFaktor"] = 1.0
    return B


def neuer_lauf(D, B, karte, s, klasse=sk.KartenLauf):
    K = {k: v for k, v in D["K"].items() if k not in OHNE}
    L = klasse(D["karten"][karte], s, B, D["Z"], K, D["gabeln"], st.Turmwerte(B), st.Wirtschaft(B, D["Z"]), STUFE)
    L.plan_forschung = [k for k in L.plan_forschung if k not in OHNE]
    return L


def aufzeichnen(D, B, karte, s, saat):
    """Zustand vor der ersten Welle jedes Abschnitts. Der Kern wird je Welle aufgefuellt, damit jeder Plan bis W50 reicht."""
    L, wl, stand = neuer_lauf(D, B, karte, s), wellen(D, B, saat), {}
    rng = random.Random(saat)
    for n in range(1, 51):
        T = D["Z"]["WellenGrund"] + D["Z"]["WellenJe"] * (n - 1)
        zyklus = st.zyklus_min(D["Z"], n, T)
        L.forsche(n, D["gabeln"])
        L.baue(n, zyklus, T)
        if L.frei_plaetze() > 0:
            L.baue_himmelstuerme(n)
        L.verbrenne(n, zyklus, T)
        L.setze_plaetze(n)
        if n - 1 in ABSCHNITTE:
            stand[n - 1] = {"tuerme": [((t, lv), p) for (t, lv), p in zip(L.tuerme, L.platz)], "himmel": L.himmelstuerme, "erforscht": set(L.erforscht),
                            "mun": {t: L.beste_munition_fuer_wirtschaft(t)[0] for t in {t for t, _ in L.tuerme}}}
        gegner, elite = wl[n - 1]
        L.kampf(gegner, elite, n, rng)
        L.kern = max(L.kern, 80.0)
        L.belohnung(n, len(gegner), elite, n % 10 == 0)
    return stand, L.umbauten


def verdichte(karte, stand):
    """Je Abschnitt: neue Tuerme (Typ, Platz), Level und Munition je Turmart (das Level ist das gerundete Mittel der Art), Forschung"""
    schritte, stehen, belegt, level, mun, erforscht = {}, 0, set(), {}, {}, set()
    himmel = 0
    for a in ABSCHNITTE:
        z = stand[a]
        neu = z["tuerme"][stehen:]
        stehen = len(z["tuerme"])
        belegt |= {p for _, p in z["tuerme"]}
        je = collections.defaultdict(list)
        for (typ, lv), _ in z["tuerme"]:
            je[typ].append(lv)
        for typ, v in je.items():
            level[typ] = max(level.get(typ, 1), round(statistics.mean(v)))
            mun[typ] = z["mun"][typ]
        frei = sorted((i for i in range(len(karte.plaetze)) if i not in belegt), key=lambda i: np.hypot(*(karte.platz_ort[i] - karte.kern)))
        hneu = []
        while himmel < z["himmel"] and frei:
            hneu.append(frei.pop(0))
            himmel += 1
        belegt |= set(hneu)
        schritte[a] = {"neu": [(typ, p) for (typ, _), p in neu], "himmel": hneu, "level": dict(level), "mun": dict(mun),
                       "forschung": sorted(z["erforscht"] - erforscht)}
        erforscht |= z["erforscht"]
    # 28.12.2026: die Aufzeichnung muss das Level von damals haben, nicht das vom Ende (L.tuerme wird in place aufgewertet)
    if max(schritte[0]["level"].values()) > 1:
        raise SystemExit(f"{karte.name}: Tuerme vor Welle 1 schon auf Level {schritte[0]['level']}")
    return schritte


def doppelt(plan):
    """True, wenn ein Himmelsturm auf einem Platz steht, den spaeter ein Bodenturm bekommt"""
    p = [x for a in plan.values() for _, x in a["neu"]] + [x for a in plan.values() for x in a["himmel"]]
    return len(p) != len(set(p))


class PlanLauf(sk.KartenLauf):
    """fester Plan: keine Wirtschaft, volle Munition"""
    fest = None

    def turm_munition(self, i, typ):
        return next(m for m in st.MUNITION[typ] if m[0] == self.fest[typ])

    def setze_plaetze(self, n):
        pass


def nachspielen(auftrag):
    karte, s, plan, saat = auftrag
    D = sk.daten()
    B = werte(D, karte)
    L = neuer_lauf(D, B, karte, s, PlanLauf)
    wl, rng = wellen(D, B, saat), random.Random(saat * 31)
    L.tuerme, L.platz, L.erforscht, L.takt = [], [], set(), 0
    fall, kern, verlauf = 51, 100.0, []
    for n in range(1, 51):
        if n - 1 in plan:
            a = plan[n - 1]
            L.erforscht |= set(a["forschung"])
            L.platz += [p for _, p in a["neu"]]
            L.fest = a["mun"]
            L.tuerme = [(t, a["level"][t]) for t, _ in L.tuerme] + [(t, a["level"][t]) for t, _ in a["neu"]]
            L.himmelstuerme += len(a["himmel"])
        L.versorgung, L.kern = 1.0, 1e7   # Messlauf: der Kern faellt nicht, der Schaden zaehlt voll
        gegner, elite = wl[n - 1]
        vor = L.durch
        _, _, verl = L.kampf(gegner, elite, n, rng)
        flug = L.flieger_schaden(n)
        kern -= verl + flug
        if kern <= 0 and fall > 50:
            fall = n
        rep = B.get("Kern.Grundreparatur", 0.05) * 100 + (B.get("Forschung.KernNotrep.Anteil", 0.1) * 100 if "KernNotrep" in L.erforscht else 0)
        kern = min(100.0, max(0.0, kern) + rep)
        verlauf.append((round(verl, 2), round(flug, 2), L.durch - vor, L.dauer))
    return fall, verlauf


def spielplan(karte, plan, text):
    name = f"Karte-Mess-{karte.name}"
    s = [{"pruefe": "Version", "soll": "{VERSION}", "text": "richtige Mod-Version geladen"},
         {"warteBis": "Pruefung", "pruefe": "LogEnthaelt", "suche": f"Karte {karte.name}: Netz bereit nach", "min": 1, "zeit": 360, "text": "Karte gebaut, Netz bereit"},
         {"warteBis": "EinsatzAktiv", "max": 120}, {"balance": {"Test.KernMesslauf": 1}, "text": "Kern faellt nicht, Schaden zaehlt voll"},
         {"befehl": "td einsatz frei an"}, {"stromfrei": True}, {"versorgung": VERSORGUNG}]
    lp = 1.25 * karte.d["lpFaktor"]
    # zwei Stellen, abgeschnitten: die dritte rundet das Spiel (float) anders als Python, z. B. 1,4375
    pruefe_lp = {"pruefe": "LogEnthaelt", "suche": f"Gegnerleben Welle 1 (Karte, {STUFE}): x{int(lp * 100 + 1e-6) / 100:.2f}", "min": 1, "text": f"Gegnerleben der Karte wirkt (x{lp:g})"}
    level, mun = {}, {}
    for a in ABSCHNITTE:
        z = plan[a]
        if a:
            s.append({"wellenlauf": a, "zeitraffer": 4, "max": 600})
        if a == 1:   # gleich nach Welle 1 pruefen, damit eine falsche Stufe sofort auffaellt
            s.append(pruefe_lp)
        s += [{"erforsche": k} for k in z["forschung"]]
        for typ in sorted(z["level"]):
            if typ in level and (level[typ] != z["level"][typ] or mun[typ] != z["mun"][typ]):
                s.append({"aufwerten": typ, "level": z["level"][typ], "rezept": REZEPT[z["mun"][typ]]})
        level, mun = dict(z["level"]), dict(z["mun"])
        s += [{"baue": typ, "anzahl": 1, "level": level[typ], "zelle": list(karte.plaetze[p]), "rezept": REZEPT[mun[typ]]} for typ, p in z["neu"]]
        s += [{"baue": "Himmelsturm", "anzahl": 1, "level": HIMMEL_LEVEL, "zelle": list(karte.plaetze[p]), "rezept": "Recipe_TD_Flak_Shoot"} for p in z["himmel"]]
        if a in (0, 20, 44):
            s += [{"ueberblick": True}, {"foto": f"{name}_W{a:02d}"}, SCHWEBE]
    s += [{"wellenlauf": 50, "zeitraffer": 4, "max": 600}, {"ueberblick": True}, {"foto": f"{name}_W50"},
          {"pruefe": "Karte", "feld": "LaufGegnerNebenWeg", "soll": 0, "text": "kein Gegner neben dem Weg"},
          {"pruefe": "Sicherheitsnetze", "text": "kein Sicherheitsnetz ausgelöst (Versetzen, Absturz, 0 LP)"},
          {"pruefe": "KeineWarnungen", "text": "keine Warnungen oder Fehler des Mods im Log"}]
    return {"Name": name, "_Hinweis": text + " Erzeugt von Tools\\Simulator\\karten_messplaene.py.", "NeuesSpiel": {"Startort": STARTORT, "Modus": 4, "Stufe": STUFEN_NR[STUFE], "Karte": karte.name},
            "ErweiterteEinstellungen": False, "WarteNachLaden": 45, "MaxMinuten": 60, "Schritte": s}


def kandidat(auftrag):
    karte, nr = auftrag
    D = sk.daten()
    s, B = D["liste"][nr], werte(D, karte)
    stand, umbau = aufzeichnen(D, B, karte, s, 7)
    plan = verdichte(D["karten"][karte], stand)
    if umbau or doppelt(plan):
        return None
    zahl = collections.Counter(t for a in plan.values() for t, _ in a["neu"])
    return karte, nr, plan, zahl


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--nur-modell", action="store_true")
    ap.add_argument("--kerne", type=int, default=12)
    ap.add_argument("--saaten", type=int, default=24)
    a = ap.parse_args()
    D = sk.daten()
    breit = [i for i, s in enumerate(D["liste"]) if s["Linie"] == "Breit"]
    vorhersage, namen = {}, []
    with cf.ProcessPoolExecutor(a.kerne) as ex:
        alle = [k for k in ex.map(kandidat, [(k, i) for k in kk.KARTEN for i in breit]) if k]
        for karte in kk.KARTEN:
            best = None
            for _, nr, plan, zahl in [k for k in alle if k[0] == karte]:
                if len(zahl) < 5:
                    continue
                e = list(ex.map(nachspielen, [(karte, D["liste"][nr], plan, 100 + i) for i in range(a.saaten)]))
                quote = sum(f > 50 for f, _ in e) / len(e)
                verlust = statistics.mean(sum(x[0] for x in v) for _, v in e)
                print(f"  {karte} Nr. {nr}: {dict(zahl)}, haelt {quote:.0%}, Bodenschaden am Kern {verlust:.0f} %", flush=True)
                w = (abs(quote - 0.5), abs(verlust - 200))   # bei Gleichstand maessiger Schaden: genug zum Messen, keine ueberrannte Karte
                if best is None or w < best[0]:
                    best = (w, nr, plan, zahl, quote, e)
            if best is None:
                raise SystemExit(f"{karte}: kein brauchbarer Plan")
            _, nr, plan, zahl, quote, e = best
            # Vorhersage mit anderen Wellenfolgen als die Auswahl
            e = list(ex.map(nachspielen, [(karte, D["liste"][nr], plan, 500 + i) for i in range(2 * a.saaten)]))
            quote = sum(f > 50 for f, _ in e) / len(e)
            fall = sorted(f for f, _ in e if f <= 50)
            K = D["karten"][karte]
            text = (f"28.12.2026 (Fahrplan-0.15 K10): Messlauf {karte} auf {STUFE}, W1-50, alle fünf Turmarten ({sum(zahl.values())} Türme, Modellspieler Nr. {nr}), "
                    f"Gegnerleben der Karte x{K.d['lpFaktor']:g}. Der Kern fällt nicht (Test.KernMesslauf), sein Schaden zählt voll. "
                    f"Vorhersage: hält in {quote:.0%} der Fälle, sonst Fall im Median in W{fall[len(fall) // 2] if fall else '-'}.")
            print(text)
            vorhersage[karte] = {"Nr": nr, "Haelt": quote, "Fall": fall, "Tuerme": dict(zahl),
                                 "Boden": [round(statistics.mean(v[n][0] for _, v in e), 2) for n in range(50)],
                                 "BodenMin": [min(v[n][0] for _, v in e) for n in range(50)], "BodenMax": [max(v[n][0] for _, v in e) for n in range(50)],
                                 "Flieger": [round(statistics.mean(v[n][1] for _, v in e), 2) for n in range(50)],
                                 "Dauer_s": [round(statistics.mean(v[n][3] for _, v in e)) for n in range(50)],
                                 "Durch": [round(statistics.mean(v[n][2] for _, v in e), 1) for n in range(50)]}
            print("   Bodenschaden je Welle (%):", {n + 1: x for n, x in enumerate(vorhersage[karte]["Boden"]) if x >= 0.5})
            print(f"   Dauer aller Wellen: {sum(vorhersage[karte]['Dauer_s']) / 60:.0f} min Spielzeit, laengste {max(vorhersage[karte]['Dauer_s'])} s")
            if not a.nur_modell:
                p = spielplan(K, plan, text)
                json.dump(p, open(os.path.join(TESTS, "Plaene", p["Name"] + ".json"), "w", encoding="utf-8"), ensure_ascii=False, indent=2)
                namen.append(p["Name"])
    if not a.nur_modell:
        json.dump({"_Hinweis": "Vorhersage der Karten-Messlaeufe, vor dem Lauf im Spiel gerechnet (karten_messplaene.py). Schaden je Welle in Prozent der Kern-LP.", **vorhersage},
                  open(os.path.join(HIER, "karten_mess_vorhersage.json"), "w", encoding="utf-8"), ensure_ascii=False, indent=1)
        json.dump({"Name": "Karten-Mess", "_Hinweis": "28.12.2026 (Fahrplan-0.15 K10): je Karte ein Messlauf W1-50 auf Normal mit gemessenem Kernschaden. Prüft das Karten-Modell "
                   "(sim_karten.py) an der Stelle, die noch nicht belegt ist.", "Plaene": namen}, open(os.path.join(TESTS, "Pakete", "Karten-Mess.json"), "w", encoding="utf-8"),
                  ensure_ascii=False, indent=2)
        print("Paket Karten-Mess", namen)


if __name__ == "__main__":
    main()
