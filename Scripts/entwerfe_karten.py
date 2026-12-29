# Entwurf der drei Startkarten (K10-Entwurf, 04.12.2026, von Marius abgenommen): Wegzellen als Linien, Bloecke rundherum,
# Turmplaetze schachbrettartig auf Bloecken, die an Weg oder Kernfeld grenzen. Schreibt Karten/<Id>.json.
# Aufruf: python Scripts/entwerfe_karten.py Karten  (danach python Scripts/erzeuge_karten.py). Ueberschreibt die drei Karten.
import json, sys, os

ZIEL = sys.argv[1]


def raster(b, h, wege, kern, eingaenge):
    g = [["#"] * b for _ in range(h)]
    for (x0, y0, x1, y1) in wege:
        for y in range(min(y0, y1), max(y0, y1) + 1):
            for x in range(min(x0, x1), max(x0, x1) + 1):
                g[y][x] = "."
    kx, ky = kern
    for y in range(ky, ky + 4):
        for x in range(kx, kx + 4):
            g[y][x] = "K"
    for z, (x, y) in eingaenge.items():
        g[y][x] = z
    for y in range(h):
        for x in range(b):
            if g[y][x] != "#" or (x + y) % 2 == 0:
                continue
            nb = [(x + dx, y + dy) for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))]
            if any(0 <= a < b and 0 <= c < h and g[c][a] in ".K" for a, c in nb):
                g[y][x] = "T"
    return ["".join(r) for r in g]


KARTEN = {
    "Serpentine": dict(
        b=18, h=12, kern=(8, 7), ein={"S": (0, 1)},
        wege=[(1, 1, 15, 1), (15, 2, 15, 2), (1, 3, 15, 3), (1, 4, 1, 4), (1, 5, 15, 5), (15, 6, 15, 6), (12, 7, 15, 7)],
        name=("Serpentine", "Switchback"),
        text=("Ein Eingang, ein langer Weg in drei Schleifen. Die Plätze zwischen zwei Bahnen sehen den Weg doppelt.",
              "One entrance, one long road in three loops. Slots between two lanes see the road twice."),
        werkhof=("Sued", 12), herausforderung=("maxPlaetze", 12), stufe=1, abwelle={"S": 1}),
    "Gabelung": dict(
        b=20, h=12, kern=(8, 7), ein={"S": (0, 1), "N": (19, 1)},
        wege=[(1, 1, 7, 1), (7, 2, 7, 2), (1, 3, 7, 3), (1, 4, 1, 4),
              (12, 1, 18, 1), (12, 2, 12, 2), (12, 3, 18, 3), (18, 4, 18, 4),
              (1, 5, 18, 5), (9, 6, 9, 6)],
        name=("Gabelung", "Fork"),
        text=("Zwei Eingänge, ab Welle 11 kommt der zweite dazu. Beide Wege treffen sich vor dem Kern an einer Engstelle.",
              "Two entrances, the second one opens from wave 11. Both roads meet at a choke point in front of the core."),
        werkhof=("Sued", 12), herausforderung=("maxPlaetze", 14), stufe=2, abwelle={"S": 1, "N": 11}),
    "Spirale": dict(
        b=12, h=12, kern=(4, 4), ein={"S": (0, 1)},
        wege=[(1, 1, 10, 1), (10, 2, 10, 10), (1, 10, 9, 10), (1, 3, 1, 9), (2, 3, 3, 3), (3, 4, 3, 4)],
        name=("Spirale", "Spiral"),
        text=("Der Weg läuft einmal um das Kernfeld herum und dann hinein. Die inneren Plätze sehen Weg und Kern, sind aber nur über den Weg hinweg zu beliefern.",
              "The road circles the core field once, then turns in. Inner slots see road and core but can only be supplied across the road."),
        werkhof=("Ost", 12), herausforderung=("maxPlaetze", 10), stufe=3, abwelle={"S": 1}),
}

for kid, k in KARTEN.items():
    z = raster(k["b"], k["h"], k["wege"], k["kern"], k["ein"])
    art, wert = k["herausforderung"]
    d = {
        "_Hinweis": "04.12.2026 (Fahrplan-0.15, K10-Entwurf vor K4): Fassung nach Marius' Abnahme 04.12. (Spirale nur eine Runde), Raster erzeugt mit Scripts/entwerfe_karten.py (Wege als Linien, Plaetze schachbrettartig an Weg und Kernfeld). Ort folgt in K4, bis dahin nur Entwickler.",
        "id": kid, "version": 1, "nurEntwickler": True,
        "name": {"de": k["name"][0], "en": k["name"][1]},
        "beschreibung": {"de": k["text"][0], "en": k["text"][1]},
        "ort": None, "wellen": 50, "stufeVorschlag": k["stufe"], "wegbreite": 1, "flughoehe": 12, "budgetFaktor": 1.0, "lpFaktor": 1.0,
        "zellen": z,
        "eingaenge": [{"zeichen": e, "abWelle": k["abwelle"][e]} for e in k["ein"]],
        "werkhof": {"seite": k["werkhof"][0], "zellen": k["werkhof"][1]},
        "herausforderung": {"art": art, "wert": wert},
    }
    with open(os.path.join(ZIEL, kid + ".json"), "w", encoding="utf-8", newline="\n") as f:
        f.write(json.dumps(d, ensure_ascii=False, indent=2).replace('",\n    "', '",\n    "') + "\n")
    print(kid, f"{k['b']} x {k['h']}")
    for r in z:
        print("   ", r)
