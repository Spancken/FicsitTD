"""Trefferquote der Bolzentuerme eichen (25.12.2026): BolzenFehl, BolzenFehlExp, BolzenFehlAndere, BolzenFehlQ in strategie_annahmen.json.

25.12.2026 abgelehnt: auf Normal besser, auf Hart/Albtraum schlechter (Zettel 2026-12-25_modell-stufen-gegenpruefung.md). Nicht eingetragen.

Ziel ist die gemessene Trefferquote je Welle (messungen.py, Turmbilanz.csv: Treffer je Schuss), nicht der Kernschaden. Schuesse je Ziel
und Q kommen aus dem Nachspiel des Plans (strategien.Lauf.kampf). Nur Wellen mit Armierungsbolzen: Durchschlag und Splitter treffen
mehrere Ziele, dort steigt die Quote ueber 1.

Verglichen (402 Wellen, Fehler an ausgelassenen Plaenen): nur Turmzahl 0,079; mit Andrang 0,077; mit Turm-Mix 0,074; beides 0,068.

  python eiche_bolzentreffer.py [--ab "2026-12-13 08:00"] [--schreiben]
Danach Pflicht: eiche_durchbruch.py --je-turmart (Mehrziel_Bolzenturm enthielt die mittlere Quote), dann abgleich.py
"""
import argparse
import itertools
import json
import statistics

import abgleich as ab
import eiche_durchbruch as ei
import messungen as me
import strategien as st

NAMEN = ("BolzenFehl", "BolzenFehlExp", "BolzenFehlAndere", "BolzenFehlQ")
GITTER = ([c / 100 for c in range(5, 50, 2)], [p / 20 for p in range(12, 29)], (1, 1.5, 2, 2.5, 3, 3.5, 4, 5), (.1, .2, .3, .4, .5, .8, 1.5, 1e9))


def daten(ab_zeit):
    archiv, wp, spiele, zeilen = me.sichere_fronten()[1], me.lade_wellenplaene(), {}, []
    merk, alt = {}, st.Lauf.kampf

    def kampf(self, gegner, elite, n, rng, gekuerzt=False):
        self.bolzen_lage = None
        aus = alt(self, gegner, elite, n, rng, gekuerzt)
        arten = {self.turm_munition(i, t)[0] for i, (t, _) in enumerate(self.tuerme) if t == "Bolzenturm"}
        if self.bolzen_lage and arten == {"Armierungsbolzen"}:
            merk.setdefault(n, []).append(self.bolzen_lage)
        return aus

    st.Lauf.kampf = kampf
    try:
        for l in me.laeufe(me.lade_wellen(ab_zeit)):
            if ab.basis(l["plan"]) not in ei.PLAENE:
                continue
            nr, stand = me.balance_stand(l["start"])
            pnr, zs = me.pruefstand_stand(l["start"])
            fw = me.wellenplan_des_laufs(l, wp)
            schl = (l["plan"], nr, pnr, me.wellenplan_kennung(fw))
            if schl not in spiele:
                merk.clear()
                ei.nachspiel(l["plan"], stand, laeufe=3, z_stand=zs, feste_wellen=fw)
                spiele[schl] = {n: [statistics.median(x[i] for x in v) for i in range(4)] for n, v in merk.items()}
            for w in l["wellen"]:
                b = me.archiv_der_welle(w, archiv)
                if b and "Bolzenturm" in b and w["welle"] in spiele[schl]:
                    zeilen.append(dict(plan=ab.basis(l["plan"]), welle=w["welle"], lage=spiele[schl][w["welle"]], quote=b["Bolzenturm"][2]))
    finally:
        st.Lauf.kampf = alt
    return zeilen


def modell(z, k):
    return st.bolzen_treffer(*z["lage"], dict(zip(NAMEN, k)))


def rms(zl, k):
    return (sum((modell(z, k) - z["quote"]) ** 2 for z in zl) / len(zl)) ** 0.5


def main():
    a = argparse.ArgumentParser()
    a.add_argument("--ab", default="2026-12-13 08:00")
    a.add_argument("--schreiben", action="store_true")
    a = a.parse_args()
    zl = daten(a.ab)
    k = min(itertools.product(*GITTER), key=lambda k: rms(zl, k))
    mittel = statistics.mean(z["quote"] for z in zl)
    print(f"{len(zl)} Wellen | " + ", ".join(f"{n} {v}" for n, v in zip(NAMEN, k)) + f" | RMS {rms(zl, k):.3f} (fester Mittelwert {mittel:.2f}: "
          f"{statistics.pstdev(z['quote'] for z in zl):.3f})")
    for plan in sorted({z["plan"] for z in zl}):
        teile = []
        for von, bis in ((1, 3), (4, 7), (8, 10), (11, 15), (16, 30), (31, 99)):
            v = [z for z in zl if z["plan"] == plan and von <= z["welle"] <= bis]
            if v:
                teile.append(f"W{von}-{bis} {statistics.mean(z['quote'] for z in v):.2f}/{statistics.mean(modell(z, k) for z in v):.2f}")
        print(f"  {plan:<24} Spiel/Modell " + " | ".join(teile))
    if a.schreiben:
        roh = json.load(open(ei.ANNAHMEN, encoding="utf-8"))
        q = f"eiche_bolzentreffer.py {len(zl)} Wellen mit Armierungsbolzen ab {a.ab}, gemessene Treffer je Schuss (Turmbilanz.csv)"
        for n, v in zip(NAMEN, k):
            roh[n] = {"Wert": v, "Quelle": q}
        json.dump(roh, open(ei.ANNAHMEN, "w", encoding="utf-8"), ensure_ascii=False, indent=2)
        print("geschrieben:", ei.ANNAHMEN)


if __name__ == "__main__":
    main()
