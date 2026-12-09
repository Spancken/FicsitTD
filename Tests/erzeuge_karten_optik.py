"""09.12. (K10 Optik): Karte-Start-* um Torbogen-Pruefung, Optik-Logzeile und Eingangsfoto ergaenzen (idempotent)."""
import json, os, sys

REPO = sys.argv[1]
for name in ("Serpentine", "Gabelung", "Spirale"):
    karte = json.load(open(os.path.join(REPO, "Karten", name + ".json"), encoding="utf-8"))
    z = karte["zellen"]
    H, W = len(z), len(z[0])
    eing = {e["zeichen"] for e in karte["eingaenge"]}
    boegen = mauern = 0
    for y in range(H):
        for x in range(W):
            if z[y][x] not in eing:
                continue
            if x in (0, W - 1):
                kante = (0, 1)
            elif y in (0, H - 1):
                kante = (1, 0)
            else:
                continue
            boegen += 1
            mauern += 1
            for s in (-1, 1):
                cx, cy = x + s * kante[0], y + s * kante[1]
                if 0 <= cx < W and 0 <= cy < H and z[cy][cx] in "#T":
                    mauern += 1
    pfad = os.path.join(REPO, "Tests", "Plaene", "Karte-Start-%s.json" % name)
    plan = json.load(open(pfad, encoding="utf-8"))
    schritte = plan["schritte"] if "schritte" in plan else plan["Schritte"]
    schritte[:] = [s for s in schritte if not s.get("_k10")]
    i = next(i for i, s in enumerate(schritte) if s.get("pruefe") == "Karte" and s.get("feld") == "Taschen") + 1
    schritte[i:i] = [
        {"_k10": 1, "pruefe": "Karte", "feld": "Torboegen", "soll": boegen, "text": "Torbogen an jedem Eingang (%d)" % boegen},
        {"_k10": 1, "pruefe": "Karte", "feld": "TorMauern", "soll": mauern, "text": "Torboegen mit %d Betonmauern" % mauern},
        {"_k10": 1, "pruefe": "LogEnthaelt", "suche": "Optik: Weg Build_Foundation_Asphalt_8x4_C, Bloecke Build_Foundation_Concrete_8x4_C, Plaetze Build_Foundation_Metal_8x4_C, Kernfeld Build_Foundation_ConcretePolished_8x4_C;",
         "min": 1, "text": "Asphalt, Beton, Riffelblech, polierter Beton ohne Ersatz"},
    ]
    j = next(i for i, s in enumerate(schritte) if s.get("foto") == "Karte-Start-%s-Oben" % name) + 1
    schritte[j:j] = [
        {"_k10": 1, "kamera": "frei", "ort": "front1", "richtungZu": "kern", "richtung": 180, "abstand": 22, "hoehe": 7,
         "blick": "front1", "blickhoehe": 2, "anheben": 0, "fov": 85},
        {"_k10": 1, "warte": 3},
        {"_k10": 1, "foto": "Karte-Start-%s-Eingang" % name},
        {"_k10": 1, "kamera": "frei", "ort": "kern", "richtungZu": "front1", "abstand": 30, "seite": 12, "hoehe": 14,
         "blick": "kern", "blickhoehe": 0, "anheben": 0, "fov": 85},
        {"_k10": 1, "warte": 3},
        {"_k10": 1, "foto": "Karte-Start-%s-Plaetze" % name},
    ]
    json.dump(plan, open(pfad, "w", encoding="utf-8"), ensure_ascii=False, indent=2)
    print(name, "Boegen", boegen, "Mauern", mauern, len(schritte), "Schritte")
