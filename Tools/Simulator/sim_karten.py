"""Karten-Modus im Simulator (28.12.2026, Fahrplan-0.15 K10): dieselben 228 Spielweisen wie im Einsatz, aber auf den drei Karten.

  python sim_karten.py                                   alle Karten und Stufen mit budgetFaktor und lpFaktor der Kartendateien
  python sim_karten.py --lp 1.75,2.0,2.25                Kurve ueber das Gegnerleben (ersetzt den lpFaktor; --faktoren ebenso fuer das Budget)
  python sim_karten.py --aus <Ordner> --kerne 28

Wirtschaft, Forschung und Munition kommen aus strategien.Lauf, der Kampf aus kartenkampf.py (Weg, Plaetze, Reichweiten). Unterschiede zum
Einsatz wie im Mod: Plaetze begrenzt, 11 Knoten gesperrt, 4 Ersatzknoten (Leitsender, Turmtakt I/II, Serienfertigung), kein
Einsatz.<Stufe>.LPFaktor, Eingaenge aus der Karte, passiver Spieler. Tuerme stehen auf dem freien Platz mit dem meisten Weg in Reichweite
(Plaetze, die auch die Angriffsstelle am Kern treffen, zaehlen mehr), bei zwei Eingaengen zuerst am schwaecheren.

Nicht belegt: Kernschaden auf Karten (kartenkampf.py). Ergebnisse sind Vorschlaege fuer einen Bestaetigungslauf, keine Abnahme."""
import argparse
import collections
import concurrent.futures as cf
import csv
import math
import os
import random
import statistics
import sys

import numpy as np

import kartenkampf as kk
import simulator as sim
import strategien as st

GESPERRT = ("MauerMk2", "Stachelmauer", "Tor", "Lockfeuer", "Funkmast", "Schildgenerator", "Stoerfeld", "Reparaturdrohnen", "Kampfdrohnen",
            "Elektrozaun", "Oelschlick")
# Platzwahl: ein Platz, der auch die Angriffsstelle am Kern trifft, zaehlt wie so viele Meter Weg mehr. 28.12.2026: ohne das stand der
# einzige Turm in W1 so, dass er Gegner am Kern nicht erreichte, und der Kern fiel in W1 (Modellfehler, kein Kartenbefund)
KERNBONUS = float(os.environ.get("KARTEN_KERNBONUS", "40"))
ERSATZ = ("Leitsender", "Turmtakt1", "Turmtakt2", "Serienfertigung")
STUFEN = ("Erkundung", "Normal", "Hart", "Albtraum")


class KartenLauf(st.Lauf):
    def __init__(self, karte, *a, **k):
        super().__init__(*a, **k)
        self.karte, self.platz, self.takt = karte, [], 0
        self.durch = 0
        plan = [k for k in self.plan_forschung if k not in GESPERRT]
        # Ersatzknoten: guter Spieler nimmt sie, sobald die Turmlinie steht (nach Turmfertigung II bzw. III)
        for knoten, nach in (("Serienfertigung", "Turmfertigung2"), ("Leitsender", "Serienfertigung"), ("Turmtakt1", "Turmfertigung3"), ("Turmtakt2", "Turmfertigung4")):
            if knoten in self.K and nach in plan:
                for v in reversed(self.K[knoten]["vor"]):
                    if v not in plan:
                        plan.insert(plan.index(nach) + 1, v)
                plan.insert(max(plan.index(x) for x in [nach] + self.K[knoten]["vor"]) + 1, knoten)
        self.plan_forschung = plan

    def frei_plaetze(self):
        return min(len(self.karte.plaetze), self.grenze) - len(self.tuerme) - self.himmelstuerme

    def gebaeude_ok(self, geb):
        # in baue() die Bedingung fuer "noch ein Turm": auf der Karte zaehlt auch der freie Platz
        return super().gebaeude_ok(geb) and (self.nur_fabrik or self.frei_plaetze() > self.reserve_himmel)

    nur_fabrik, reserve_himmel, grenze, umbauten = True, 0, 999, 0

    def stelle_munition_um(self, *a):
        self.nur_fabrik = True
        r = super().stelle_munition_um(*a)
        self.nur_fabrik = False
        return r

    def baue(self, n, zyklus, D):
        self.nur_fabrik = False
        self.reserve_himmel = 3 if n >= 38 and self.himmelstuerme < 3 else 0
        if "Turmtakt1" in self.erforscht:
            # Turmtakt nur, wenn Strom und Munition dafuer bezahlbar sind (hoechstens die Haelfte der Coupons)
            for stufe in ((2, 1) if "Turmtakt2" in self.erforscht else (1,)):
                if stufe <= self.takt:
                    break
                alt, self.takt = self.takt, stufe
                bed, strom = self.bedarf(self.tuerme, zyklus, D)
                if self.kosten(self.fehlende_kontingente(self.fabrik(bed, strom, n)[0])) <= self.ep * 0.5:
                    break
                self.takt = alt
        super().baue(n, zyklus, D)
        # Plaetze voll: der Spieler ersetzt zwischen den Wellen fruehe Tuerme, die nicht zu seiner Linie gehoeren (niedrigstes Level zuerst)
        while self.frei_plaetze() <= self.reserve_himmel and self.versorgung >= 1.0 and self.ep > 60:
            fremd = [i for i, (t, _) in enumerate(self.tuerme) if t not in self.s["Gewichte"]]
            if not fremd or not any(t in self.s["Gewichte"] for t in self.frei_typen()):
                break
            i = min(fremd, key=lambda j: self.tuerme[j][1])
            alt, zahl = self.tuerme[i], len(self.tuerme)
            self.tuerme = self.tuerme[:i] + self.tuerme[i + 1:]
            platz = self.platz.pop(i) if i < len(self.platz) else None
            super().baue(n, zyklus, D)
            if len(self.tuerme) < zahl:
                # neuer Turm nicht bezahlbar: der alte bleibt stehen
                self.tuerme = self.tuerme[:i] + [alt] + self.tuerme[i:]
                if platz is not None:
                    self.platz.insert(i, platz)
                break
            self.umbauten += 1
        self.nur_fabrik = True

    def bedarf(self, tuerme, zyklus, D):
        bed, strom = super().bedarf(tuerme, zyklus, D)
        if self.takt:
            f = 1 + self.B.get(f"Karte.Turmtakt.Takt{self.takt}", 0.25 * self.takt)
            bed = type(bed)({k: v * f for k, v in bed.items()})
            strom *= self.B.get(f"Karte.Turmtakt.Strom{self.takt}", 1.0 + self.takt)
        return bed, strom

    def preis(self, g):
        p = super().preis(g)
        if g in st.TURM_TYPEN and "Serienfertigung" in self.erforscht:
            p = sim.runde(p * (1 - self.B.get("Karte.Serienfertigung.Rabatt", 0.25)))
        return p

    def setze_plaetze(self, n):
        """neue Tuerme auf den freien Platz mit dem meisten Weg in Reichweite; zwei Eingaenge: der schwaechere zuerst"""
        frei = [i for i in range(len(self.karte.plaetze)) if i not in self.platz]
        wege = self.karte.aktiv(n)
        while len(self.platz) < len(self.tuerme) and frei:
            typ, lv = self.tuerme[len(self.platz)]
            r = kk.REICHWEITE[typ]
            m = {w: _wegmeter(self.karte, r, w) for w in wege}
            deck = {w: sum(_wegmeter(self.karte, kk.REICHWEITE[self.tuerme[j][0]], w)[p] for j, p in enumerate(self.platz)) for w in wege}
            w = min(wege, key=lambda x: deck[x])
            # der erste Turm eines Eingangs deckt den Kern mit ab
            kern = self.karte.deckt_kern(r, w)
            if not deck[w] and any(kern[q] for q in frei):
                i = max((q for q in frei if kern[q]), key=lambda q: m[w][q])
                self.platz.append(i)
                frei.remove(i)
                continue
            i = max(frei, key=lambda q: (m[w][q], sum(m[x][q] for x in wege)))
            self.platz.append(i)
            frei.remove(i)

    def kampf(self, gegner, elite, n, rng, gekuerzt=False):
        self.panzer_anwenden()
        self.setze_plaetze(n)
        B = self.B
        wege = self.karte.aktiv(n)
        if len(wege) > 1 and any(self.karte.wege[w]["ab"] == n > 1 for w in wege):
            # erste Welle eines neuen Eingangs: nur Wellen.NeueFrontAnteil seiner Gegner
            behalte = 1 - (1 - B.get("Wellen.NeueFrontAnteil", 1.0)) / len(wege)
            gegner = [g for i, g in enumerate(gegner) if int((i + 1) * behalte) > int(i * behalte)]
        lp_ges = sum(l for _, l in gegner) or 1.0
        reich = 1 + (B.get("Karte.Leitsender.Reichweite", 0.1) if "Leitsender" in self.erforscht else 0.0)
        takt = 1 + (B.get(f"Karte.Turmtakt.Takt{self.takt}", 0.25 * self.takt) if self.takt else 0.0)
        tuerme, kn, ehp = [], 0.0, 0.0
        for i, (typ, lv) in enumerate(self.tuerme[:len(self.platz)]):
            dokt = self.doktrin_aktiv() and self.s["Doktrin"] == typ
            best = None
            for m in [self.turm_munition(i, typ)] if typ != "Teslaspule" else self.munition(typ):
                art = m[3] or st.ART[typ]
                f = (self.versorgung if typ != "Teslaspule" else 1.0) * takt
                if typ == "Teslaspule" and "Hochspannung" in self.erforscht:
                    f *= B.get("Tuerme.Teslaspule.Hochspannung", 1.3)
                wirk = self.tw.dps(typ, lv, m, dokt, self.s["Gabel"]) * f * sum(l * sim.resistenz(B, art, name) for name, l in gegner) / lp_ges
                if best is None or wirk > best[0]:
                    best = (wirk, m, art, f)
            x, y = self.karte.plaetze[self.platz[i]]
            tuerme.append(kk.turmdaten(self.tw, typ, lv, best[1], best[2], dokt, self.s["Gabel"], (x * 8.0, y * 8.0), B, reich, best[3]))
        kn = sum(t["dps"] for t in tuerme) or 1e-6
        for name, l in gegner:
            ehp += l / max(0.05, sum(t["dps"] * sim.resistenz(B, t["art"], name) for t in tuerme) / kn)
        self.q_nenn, self.k_nenn = ehp / (kn * 60), kn
        panzer = B.get("Forschung.KernPanzer.Faktor", 1.3) if "KernPanzer" in self.erforscht else 1.0
        rest = self.kern / 100.0 * self.kern_lp * panzer + (B.get("Forschung.KernSchild.Menge", 2000) if "KernSchild" in self.erforscht else 0.0)
        e = kk.simuliere(self.karte, tuerme, gegner, n, B, np.random.default_rng(rng.randrange(1 << 30)), kern_lp=max(1.0, rest),
                         kombos=kk.kombos_aus(self.erforscht))
        self.durch += e["durch"]
        self.dauer = e["dauer"]
        schaden = e["schaden"]
        self.schild_rest = 0.0
        if "KernSchild" in self.erforscht:
            schild = B.get("Forschung.KernSchild.Menge", 2000)
            self.schild_rest = max(0.0, schild - schaden)
            schaden = max(0.0, schaden - schild)
        verlust = 100.0 * schaden / (self.kern_lp * panzer)
        self.kern -= verlust
        self.kern_min = min(self.kern_min, self.kern)
        return self.q_nenn, kn, verlust

    schild_rest = 0.0

    def flieger_schaden(self, n):
        """28.12.2026 (Karte-Mess-Serpentine W43-50: Flieger 549-1917 LP, Kernverlust 0): der Kernschild faengt auch Voegel und Saeure ab,
        soweit die Bodengegner ihn nicht verbraucht haben. KernPanzer hebt die Hoechst-LP, der Verlust in Prozent sinkt entsprechend"""
        lp = super().flieger_schaden(n) / 100.0 * self.kern_lp
        panzer = self.B.get("Forschung.KernPanzer.Faktor", 1.3) if "KernPanzer" in self.erforscht else 1.0
        return 100.0 * max(0.0, lp - self.schild_rest) / (self.kern_lp * panzer)


_WM = {}


def _wegmeter(karte, r, w):
    k = (karte.name, r, w)
    if k not in _WM:
        _WM[k] = karte.wegmeter(r, w) + KERNBONUS * karte.deckt_kern(r, w)
    return _WM[k]


_D = {}


def daten():
    if not _D:
        B, A, Z, katalog, phasen, K, gabeln, _ = st.lade_alles(None, "091")
        K = {k: v for k, v in K.items() if k not in GESPERRT}
        _D.update(B=B, A=A, Z=Z, katalog=katalog, phasen=phasen, K=K, gabeln=gabeln, liste=st.strategien(random.Random(7))[::2],   # wie sim_alle_modi.py: 228 von 456
                 
                  karten={k: kk.Karte(k) for k in kk.KARTEN})
    return _D


def ein_lauf(auftrag):
    karte, stufe, budget, lp, nr, saat, grenze, ersatz = auftrag
    D = daten()
    B = dict(D["B"])
    B[f"Stufen.{stufe}.GegnerLP"] *= lp           # lpFaktor der Karte, auch fuer Mantas (UTDWaveSubsystem::ModusLPFaktor)
    B[f"Einsatz.{stufe}.LPFaktor"] = 1.0           # 28.12.2026: gilt nur im Einsatz, steckte hier noch im Manta-Leben
    W = sim.Wellen({**B, f"Stufen.{stufe}.Budget": B[f"Stufen.{stufe}.Budget"] * budget}, D["katalog"], D["phasen"], D["A"]["Gegner_GrundLP"], stufe, bohrung=True)
    rng = random.Random(saat * 1009)
    wellen = [W.erzeuge(n, rng) for n in range(1, 51)]
    Z, s = D["Z"], D["liste"][nr]
    L = KartenLauf(D["karten"][karte], s, B, Z, D["K"], D["gabeln"], st.Turmwerte(B), st.Wirtschaft(B, Z), stufe)
    L.grenze = grenze
    if not ersatz:
        L.plan_forschung = [k for k in L.plan_forschung if k not in ERSATZ]
    r2 = random.Random(saat * 31 + nr * 7)
    verlauf, ende = [], 50
    for n in range(1, 51):
        T = Z["WellenGrund"] + Z["WellenJe"] * (n - 1)
        zyklus = st.zyklus_min(Z, n, T)
        L.forsche(n, D["gabeln"])
        L.baue(n, zyklus, T)
        if L.frei_plaetze() > 0:
            L.baue_himmelstuerme(n)
        L.verbrenne(n, zyklus, T)
        gegner, elite = wellen[n - 1]
        vor = L.durch
        q, k, verl = L.kampf(gegner, elite, n, r2)
        fl = L.flieger_schaden(n)
        L.kern -= fl
        L.kern_min = min(L.kern_min, L.kern)
        verlauf.append((n, round(q, 3), round(verl, 1), round(fl, 1), len(L.tuerme), L.durch - vor))
        if L.kern <= 0:
            ende = n
            break
        L.belohnung(n, len(gegner), elite, n % 10 == 0)
        if n % 10 == 0:
            L.talent_vergeben()
    return {"Karte": karte, "Stufe": stufe, "Budget": budget, "LP": lp, "Grenze": grenze, "Ersatz": ersatz, "Saat": saat, "Nr": nr, "Linie": s["Linie"], "Erfolg": L.kern > 0, "Welle": ende,
            "KernMin": max(0.0, L.kern_min), "Tuerme": len(L.tuerme), "Himmel": L.himmelstuerme, "Belegt": len(L.tuerme) + L.himmelstuerme,
            "Level": statistics.mean(l for _, l in L.tuerme), "EP_Rest": L.ep, "Umbauten": L.umbauten, "Verlauf": verlauf}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--karten", default=",".join(kk.KARTEN))
    ap.add_argument("--stufen", default="Normal,Hart,Albtraum")
    ap.add_argument("--faktoren", default="", help="Budgetfaktoren; leer = Wert der Kartendatei")
    ap.add_argument("--lp", default="", help="Faktoren auf das Gegnerleben; leer = lpFaktor der Kartendatei")
    ap.add_argument("--jede", type=int, default=1, help="nur jede n-te Spielweise (schneller Ueberblick)")
    ap.add_argument("--saat", default="7", help="Wellenfolgen, z. B. 7,8")
    ap.add_argument("--grenze", default="999", help="hoechstens N Plaetze belegt (Herausforderung), z. B. 12,16")
    ap.add_argument("--ohne-ersatz", action="store_true", help="ohne Leitsender, Turmtakt, Serienfertigung")
    ap.add_argument("--kerne", type=int, default=28)
    ap.add_argument("--aus", default="")
    a = ap.parse_args()
    auf = []
    for k in a.karten.split(","):
        f = [float(x) for x in a.faktoren.split(",")] if a.faktoren else [kk.Karte(k).d["budgetFaktor"]]
        lps = [float(x) for x in a.lp.split(",")] if a.lp else [kk.Karte(k).d["lpFaktor"]]
        auf += [(k, s, b, l, nr, int(z), int(g), not a.ohne_ersatz) for s in a.stufen.split(",") for b in f for l in lps for g in a.grenze.split(",") for z in a.saat.split(",") for nr in range(0, len(daten()["liste"]), a.jede)]
    with cf.ProcessPoolExecutor(a.kerne) as ex:
        erg = list(ex.map(ein_lauf, auf, chunksize=2))
    gruppen = collections.OrderedDict()
    for r in erg:
        gruppen.setdefault((r["Karte"], r["Stufe"], r["Budget"], r["LP"], r["Grenze"]), []).append(r)
    print("| Karte | Stufe | Budget | LP | Grenze | Siege | bis W30 | Scheitern (Median) | Kern-Tief Siege | belegte Plaetze | Mono / Paar / Breit | staerkste, schwaechste Linie |")
    print("|---" * 12 + "|")
    med = lambda x: statistics.median(x) if x else float("nan")
    for (k, s, b, l, g), rr in gruppen.items():
        q = lambda f: (lambda x: f"{sum(y['Erfolg'] for y in x) / len(x):.0%}" if x else "-")([r for r in rr if f(r["Linie"])])
        je = collections.defaultdict(list)
        for r in rr:
            je[r["Linie"]].append(r["Erfolg"])
        je = sorted((sum(v) / len(v), n) for n, v in je.items())
        print(f"| {k} | {s} | {b:g} | {l:g} | {g if g < 999 else "-"} | {sum(r['Erfolg'] for r in rr) / len(rr):.0%} | {sum(r['Welle'] > 30 or r['Erfolg'] for r in rr) / len(rr):.0%} "
              f"| {med([r['Welle'] for r in rr if not r['Erfolg']]):.0f} | {med([r['KernMin'] for r in rr if r['Erfolg']]):.0f} % | {med([r['Belegt'] for r in rr]):.0f} "
              f"| {q(lambda n: n.startswith('Mono'))} / {q(lambda n: '+' in n)} / {q(lambda n: n == 'Breit')} | {je[-1][1]} {je[-1][0]:.0%}, {je[0][1]} {je[0][0]:.0%} |")
    if a.aus:
        os.makedirs(a.aus, exist_ok=True)
        with open(os.path.join(a.aus, "sim_karten.csv"), "w", encoding="utf-8", newline="") as f:
            w = csv.DictWriter(f, fieldnames=list(erg[0]), delimiter=";")
            w.writeheader()
            w.writerows(erg)
    return 0


if __name__ == "__main__":
    sys.exit(main())
