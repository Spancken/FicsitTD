# 16.12.2026: Pruefstand-Turmplaetze gegen den Gegnerweg (Fels-S8, Front 1 Nordwest). Aufruf: python platz_abdeckung.py
"""Wie viel Gegnerweg (Front 1, Nordwesten) erreicht jeder Turm an seinem Pruefstand-Platz?
Raster wie TDAutotest.cpp (Aussen/Innen), Weg = Gerade vom Kern Richtung Front 1, 14 m (Angriff) bis 200 m."""
import json, math, os

PLAENE = r"E:\Modding\SatisfactoryModLoader\Mods\FicsitTD\Tests\Plaene"
AUSSEN = [(20, 0), (-20, 0), (0, 20), (0, -20), (20, 20), (-20, -20), (20, -20), (-20, 20), (10, 20), (-10, -20), (20, 10), (-20, -10),
          (-10, 20), (10, -20), (-20, 10), (20, -10)]
INNEN = [(0, 12), (0, -12), (12, 0), (-12, 0), (12, 12), (-12, -12), (12, -12), (-12, 12)]
RW = {"Bolzenturm": 45, "Gewehrturm": 42, "Flammenwerfer": 20, "Teslaspule": 30, "Nobelisk-Werfer": 60}
L4RW = {"Bolzenturm": .15, "Gewehrturm": .15, "Flammenwerfer": .15, "Nobelisk-Werfer": .15}
d = (-17587.0, -15910.0)
n = math.hypot(*d); d = (d[0] / n, d[1] / n)


def abdeckung(p, r):
    """Weglaenge (m) zwischen 14 und 200 m vor dem Kern, die im Kreis um p liegt; dazu: erreicht den Angriffspunkt 14 m?"""
    drin = 0.0
    for i in range(140, 2000):
        s = i / 10
        q = (d[0] * s, d[1] * s)
        if math.hypot(q[0] - p[0], q[1] - p[1]) <= r:
            drin += 0.1
    return drin


for name in ("Strat-Gewehr-Flamme", "Strat-Gewehr-Nobelisk", "Strat-Gewehr-Tesla", "P12-K1-Bolzen"):
    pf = os.path.join(PLAENE, name + ".json")
    if not os.path.exists(pf):
        print("fehlt", name); continue
    p = json.load(open(pf, encoding="utf-8-sig"))
    a = i = 0
    zeilen = []
    summe = 0.0
    for s in p["Schritte"]:
        if "baue" not in s:
            continue
        typ = s["baue"]
        if typ not in RW:
            continue
        for _ in range(int(s.get("anzahl", 1))):
            if s.get("ring") == "innen":
                pos = INNEN[min(i, len(INNEN) - 1)]; i += 1
            else:
                pos = AUSSEN[min(a, len(AUSSEN) - 1)]; a += 1
            r = RW[typ] * (1 + (L4RW.get(typ, 0) if int(s.get("level", 1)) >= 4 else 0)) * (1.1 if typ == "Teslaspule" and int(s.get("level", 1)) >= 2 else 1)
            ab = abdeckung(pos, r)
            summe += ab
            zeilen.append(f"{typ[:6]}L{s.get('level',1)}@{pos}:{ab:.0f}m")
    print(f"== {name}: {len(zeilen)} Tuerme")
    print("   " + "  ".join(zeilen))
