"""FicsitTD 0.15 (Fahrplan-0.15 K2, Konzept-Karten-Modus Abschnitte 3, 4 und 13): eine Quelle fuer die Karten.

Liest Karten/*.json, prueft jede Karte statisch und erzeugt daraus
  Source/FicsitTD/Private/TDKarten.inl     Datentabelle fuer TDKarten.cpp (Strukturen in Public/TDKarten.h)

Aufruf:
  python Scripts/erzeuge_karten.py               pruefen und erzeugen (Exit 1 bei Kartenfehlern, dann wird nichts geschrieben)
  python Scripts/erzeuge_karten.py --pruefen     nur pruefen und vergleichen (Exit 1 bei Fehlern oder veralteter .inl)
  python Scripts/erzeuge_karten.py --selbsttest  jede Karte in Tests/Karten-kaputt muss mit ihrem erwarteten Fehler abgelehnt werden

Zellen (eine Zelle = 8 m, ein Fundament): '.' Weg, '#' Block (4 m hoeher), 'T' Turmplatz (Block mit Markierung), 'K' Kernfeld (Weg
um den Kern), ' ' Gelaende (gehoert nicht zur Karte), Eingaenge mit eigenem Grossbuchstaben (in "eingaenge" erklaert, meist 'S').
'W' (Wegfeld) ist vorerst nicht genutzt (Entscheidung 03.12.). Spalte = +X, Zeile = +Y, Zeile 0 ist die erste im Raster.
"""
import glob
import json
import os
import re
import sys
from collections import deque

MOD = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KARTEN = os.path.join(MOD, "Karten")
KAPUTT = os.path.join(MOD, "Tests", "Karten-kaputt")
INL = os.path.join(MOD, "Source", "FicsitTD", "Private", "TDKarten.inl")

BLOCK = set("#T")
GRUND = set(".#TK ")
RESERVIERT = {"W": "Zeichen 'W' (Wegfeld) ist vorerst nicht genutzt (Entscheidung 03.12.)"}
SEITEN = ("Nord", "Ost", "Sued", "West")
# 08.12. (K9, O5, Marius): eine Art fuer alle Karten - "hoechstens N Plaetze gleichzeitig belegt", zaehlt nur mit Sieg
HERAUSFORDERUNGEN = ("maxPlaetze",)
MIN_PLAETZE = 8          # Konzept 13: Mindestzahl Plaetze (nicht fuer Entwicklerkarten)
MIN_KERNFELD = 4         # Konzept 7.2: Kernfeld mindestens 4 x 4 Zellen, der Kern selbst belegt 2 x 2
MIN_FLUGHOEHE = 7.0      # m ueber dem Weg; Bloecke sind 5 m hoch (Graben, O3 04.12.)
NACHBARN4 = ((1, 0), (-1, 0), (0, 1), (0, -1))
NACHBARN8 = NACHBARN4 + ((1, 1), (1, -1), (-1, 1), (-1, -1))


def _text(d, feld, sprache):
    t = d.get(feld)
    return t.get(sprache, "").strip() if isinstance(t, dict) else ""


def pruefe(d, datei=None):
    """Gibt (fehler, info) zurueck. fehler ist eine Liste von Texten; info enthaelt Zaehler fuer Tabelle und Log."""
    f = []
    info = {}
    # ---- Pflichtfelder
    kid = d.get("id")
    if not isinstance(kid, str) or not re.fullmatch(r"[A-Za-z][A-Za-z0-9]*", kid or ""):
        f.append(f"id fehlt oder ist kein Name aus Buchstaben und Ziffern ({kid!r})")
        kid = kid if isinstance(kid, str) else "?"
    if datei and os.path.splitext(os.path.basename(datei))[0] != kid:
        f.append(f"id '{kid}' passt nicht zum Dateinamen {os.path.basename(datei)}")
    if not isinstance(d.get("version"), int) or d["version"] < 1:
        f.append("version fehlt (ganze Zahl ab 1)")
    for feld in ("name", "beschreibung"):
        for sprache in ("de", "en"):
            if not _text(d, feld, sprache):
                f.append(f"{feld}.{sprache} fehlt (Karten sind zweisprachig)")
    if not isinstance(d.get("wellen"), int) or not 1 <= d["wellen"] <= 100:
        f.append("wellen fehlt oder liegt nicht zwischen 1 und 100")
    if not isinstance(d.get("stufeVorschlag"), int) or not 0 <= d["stufeVorschlag"] <= 3:
        f.append("stufeVorschlag fehlt (0 Erkundung bis 3 Albtraum)")
    wegbreite = d.get("wegbreite")
    if not isinstance(wegbreite, int) or wegbreite < 1:
        f.append("wegbreite fehlt (Zellen, ab 1)")
        wegbreite = 1
    if not isinstance(d.get("flughoehe"), (int, float)) or d["flughoehe"] < MIN_FLUGHOEHE:
        f.append(f"flughoehe fehlt oder unter {MIN_FLUGHOEHE:g} m (Bloecke sind 5 m hoch)")
    if not isinstance(d.get("budgetFaktor"), (int, float)) or not 0.2 <= d["budgetFaktor"] <= 5:
        f.append("budgetFaktor fehlt oder liegt nicht zwischen 0,2 und 5")
    if not isinstance(d.get("lpFaktor"), (int, float)) or not 0.2 <= d["lpFaktor"] <= 5:
        f.append("lpFaktor (Gegnerleben) fehlt oder liegt nicht zwischen 0,2 und 5")
    werkhof = d.get("werkhof") or {}
    if werkhof.get("seite") not in SEITEN or not isinstance(werkhof.get("zellen"), int) or werkhof["zellen"] < 1:
        f.append(f"werkhof braucht seite ({'/'.join(SEITEN)}) und zellen (ab 1)")
    her = d.get("herausforderung") or {}
    if her.get("art") not in HERAUSFORDERUNGEN or not isinstance(her.get("wert"), (int, float)):
        f.append(f"herausforderung braucht art ({'/'.join(HERAUSFORDERUNGEN)}) und wert")
    ort = d.get("ort")
    if ort is not None and not all(isinstance(ort.get(k), (int, float)) for k in ("x", "y", "z", "drehung")):
        f.append("ort braucht x, y, z und drehung (oder null, solange K4 keinen Ort gefunden hat)")
    if ort is None and not d.get("nurEntwickler"):
        f.append("ort fehlt (nur Entwicklerkarten duerfen ohne Ort sein)")

    # ---- Raster
    zellen = d.get("zellen")
    if not isinstance(zellen, list) or not zellen or not all(isinstance(z, str) for z in zellen):
        f.append("zellen fehlt (Liste von Textzeilen)")
        return f, info
    breite, hoehe = len(zellen[0]), len(zellen)
    if breite == 0 or any(len(z) != breite for z in zellen):
        f.append("Raster nicht rechteckig: " + ", ".join(f"Zeile {y} hat {len(z)}" for y, z in enumerate(zellen) if len(z) != breite)
                 + f" (erwartet {breite})")
        return f, info
    info.update(breite=breite, hoehe=hoehe)

    # ---- Eingaenge
    eing = d.get("eingaenge")
    zeichen_eing = {}
    if not isinstance(eing, list) or not eing:
        f.append("eingaenge fehlt (mindestens einer)")
        eing = []
    for e in eing:
        z = e.get("zeichen") if isinstance(e, dict) else None
        if not isinstance(z, str) or len(z) != 1 or not z.isupper() or z in GRUND or z in RESERVIERT:
            f.append(f"Eingang mit ungueltigem Zeichen {z!r} (ein Grossbuchstabe ausser T, K, W)")
            continue
        if z in zeichen_eing:
            f.append(f"Eingang '{z}' doppelt erklaert")
        if not isinstance(e.get("abWelle"), int) or e["abWelle"] < 1:
            f.append(f"Eingang '{z}': abWelle fehlt (ab 1)")
        zeichen_eing[z] = e
    if eing and not any(isinstance(e, dict) and e.get("abWelle") == 1 for e in eing):
        f.append("kein Eingang ab Welle 1")

    def art(x, y):
        return zellen[y][x] if 0 <= x < breite and 0 <= y < hoehe else None

    for y, zeile in enumerate(zellen):
        for x, c in enumerate(zeile):
            if c in GRUND or c in zeichen_eing:
                continue
            f.append(RESERVIERT.get(c, f"unbekanntes Zeichen '{c}'") + f" bei ({x},{y})")
    for z in zeichen_eing:
        orte = [(x, y) for y in range(hoehe) for x in range(breite) if zellen[y][x] == z]
        if not orte:
            f.append(f"Eingang '{z}' steht nicht im Raster")
        elif not _zusammenhaengend(set(orte)):
            f.append(f"Eingang '{z}' besteht aus getrennten Stuecken")
    if f:
        return f, info

    def ist_weg(x, y):
        c = art(x, y)
        return c is not None and (c in ".K" or c in zeichen_eing)

    weg = {(x, y) for y in range(hoehe) for x in range(breite) if ist_weg(x, y)}
    kern = {(x, y) for (x, y) in weg if zellen[y][x] == "K"}
    eingang = {(x, y) for (x, y) in weg if zellen[y][x] in zeichen_eing}

    # ---- Kernfeld: ein volles Rechteck, mindestens 4 x 4
    if not kern:
        f.append("kein Kernfeld (K)")
        return f, info
    kx0, kx1 = min(x for x, _ in kern), max(x for x, _ in kern)
    ky0, ky1 = min(y for _, y in kern), max(y for _, y in kern)
    if len(kern) != (kx1 - kx0 + 1) * (ky1 - ky0 + 1):
        f.append(f"Kernfeld ist kein volles Rechteck ({kx0},{ky0} bis {kx1},{ky1})")
    if kx1 - kx0 + 1 < MIN_KERNFELD or ky1 - ky0 + 1 < MIN_KERNFELD:
        f.append(f"Kernfeld zu klein: {kx1 - kx0 + 1} x {ky1 - ky0 + 1} Zellen (mindestens {MIN_KERNFELD} x {MIN_KERNFELD})")
    info.update(kern=(kx0, ky0, kx1 - kx0 + 1, ky1 - ky0 + 1))

    # ---- Weg haengt am Kernfeld (Abstand in Zellen zum Kernfeld)
    abstand = {p: 0 for p in kern}
    offen = deque(kern)
    while offen:
        x, y = offen.popleft()
        for dx, dy in NACHBARN4:
            n = (x + dx, y + dy)
            if n in weg and n not in abstand:
                abstand[n] = abstand[(x, y)] + 1
                offen.append(n)
    getrennt = sorted(weg - set(abstand))
    if getrennt:
        f.append(f"{len(getrennt)} Wegzellen ohne Verbindung zum Kernfeld, z. B. bei {getrennt[0]}")
        return f, info

    # ---- Baum: kein Nicht-Weg-Stueck ist ringsum von Weg eingeschlossen (sonst gaebe es zwei Wege um es herum)
    draussen = set()
    offen = deque()
    for y in range(-1, hoehe + 1):
        for x in range(-1, breite + 1):
            if x in (-1, breite) or y in (-1, hoehe):
                draussen.add((x, y))
                offen.append((x, y))
    while offen:
        x, y = offen.popleft()
        for dx, dy in NACHBARN8:
            n = (x + dx, y + dy)
            if 0 <= n[0] < breite and 0 <= n[1] < hoehe and n not in weg and n not in draussen:
                draussen.add(n)
                offen.append(n)
    insel = sorted((x, y) for y in range(hoehe) for x in range(breite) if (x, y) not in weg and (x, y) not in draussen)
    if insel:
        f.append(f"Schleife im Weg: {len(insel)} Zellen ringsum von Weg eingeschlossen, z. B. bei {insel[0]} - der Weg muss ein Baum zum Kern sein")

    # ---- Sackgassen: Enden des Wegs (kein Nachbar weiter vom Kern) muessen Eingaenge sein
    enden = {p for p in weg - kern
             if not any((p[0] + dx, p[1] + dy) in weg and abstand[(p[0] + dx, p[1] + dy)] > abstand[p] for dx, dy in NACHBARN4)}
    for gruppe in _gruppen(enden):
        if not any(p in eingang or any((p[0] + dx, p[1] + dy) in eingang for dx, dy in NACHBARN4) for p in gruppe):
            f.append(f"Sackgasse ohne Eingang bei {min(gruppe)}")

    # ---- Weg nach aussen geschlossen (nur Eingaenge duerfen am Rand oder am Gelaende liegen)
    for (x, y) in sorted(weg - eingang):
        if x in (0, breite - 1) or y in (0, hoehe - 1) or any(art(x + dx, y + dy) == " " for dx, dy in NACHBARN4):
            f.append(f"Weg offen zum Gelaende bei ({x},{y})")
            break

    # ---- Wegbreite
    if wegbreite == 1:
        for (x, y) in sorted(weg):
            quadrat = {(x, y), (x + 1, y), (x, y + 1), (x + 1, y + 1)}
            if quadrat <= weg and not quadrat <= kern:
                f.append(f"Weg breiter als wegbreite 1 bei ({x},{y})")
                break

    # ---- Turmplaetze
    plaetze = [(x, y) for y in range(hoehe) for x in range(breite) if zellen[y][x] == "T"]
    ohne = [p for p in plaetze if not any((p[0] + dx, p[1] + dy) in weg for dx, dy in NACHBARN4)]
    if ohne:
        f.append(f"{len(ohne)} Turmplaetze ohne Weg daneben, z. B. bei {ohne[0]}")
    if len(plaetze) < MIN_PLAETZE and not d.get("nurEntwickler"):
        f.append(f"nur {len(plaetze)} Turmplaetze (mindestens {MIN_PLAETZE})")
    if her.get("art") == "maxPlaetze" and isinstance(her.get("wert"), (int, float)) and her["wert"] >= len(plaetze):
        f.append(f"Herausforderung maxPlaetze {her['wert']:g} ist keine (die Karte hat {len(plaetze)} Plaetze)")

    # ---- Probe: Bandbruecken ueber den Graben (von Block zu Block, gerade, dazwischen nur Weg)
    bruecken = (d.get("probe") or {}).get("bandbruecken", [])
    for b in bruecken:
        if not (isinstance(b, list) and len(b) == 4 and all(isinstance(v, int) for v in b)):
            f.append(f"Bandbruecke {b!r}: erwartet [x1, y1, x2, y2]")
            continue
        x1, y1, x2, y2 = b
        if (x1 != x2) == (y1 != y2):
            f.append(f"Bandbruecke {b}: nicht gerade")
            continue
        if art(x1, y1) not in BLOCK or art(x2, y2) not in BLOCK:
            f.append(f"Bandbruecke {b}: Enden muessen auf Bloecken liegen")
            continue
        schritte = max(abs(x2 - x1), abs(y2 - y1))
        mitte = [(x1 + (x2 - x1) * i // schritte, y1 + (y2 - y1) * i // schritte) for i in range(1, schritte)]
        if not mitte or any(p not in weg for p in mitte):
            f.append(f"Bandbruecke {b}: dazwischen muss Weg liegen")

    # ---- Zaehler
    laenge = {}
    for z in zeichen_eing:
        orte = [p for p in eingang if zellen[p[1]][p[0]] == z]
        laenge[z] = max(abstand[p] for p in orte) if orte else 0
    info.update(plaetze=len(plaetze), wegzellen=len(weg), bloecke=sum(r.count("#") for r in zellen), laenge=laenge,
                eingaenge=[(z, zeichen_eing[z]["abWelle"]) for z in sorted(zeichen_eing, key=lambda k: (zeichen_eing[k]["abWelle"], k))],
                bruecken=[b for b in bruecken if isinstance(b, list) and len(b) == 4])
    return f, info


def _gruppen(punkte):
    rest, gruppen = set(punkte), []
    while rest:
        start = rest.pop()
        g, offen = {start}, deque([start])
        while offen:
            x, y = offen.popleft()
            for dx, dy in NACHBARN4:
                n = (x + dx, y + dy)
                if n in rest:
                    rest.discard(n)
                    g.add(n)
                    offen.append(n)
        gruppen.append(g)
    return gruppen


def _zusammenhaengend(punkte):
    return len(_gruppen(punkte)) <= 1


def _c(s):
    return 'TEXT("' + s.replace("\\", "\\\\").replace('"', '\\"') + '")'


def erzeuge(karten):
    zeilen = ["// Erzeugt von Scripts/erzeuge_karten.py aus Karten/*.json (Fahrplan-0.15 K2). Nicht von Hand aendern.",
              "// Strukturen in Public/TDKarten.h, Zugriff ueber TDKarten:: in TDKarten.cpp.",
              "#pragma once", ""]
    eingaenge, bruecken, tabelle = [], [], []
    for d, info in karten:
        erster_e, erste_b = len(eingaenge), len(bruecken)
        for z, ab in info["eingaenge"]:
            eingaenge.append(f"\t{{ TEXT('{z}'), {ab}, {info['laenge'][z]} }},")
        for x1, y1, x2, y2 in info["bruecken"]:
            bruecken.append(f"\tFIntRect({x1}, {y1}, {x2}, {y2}),")
        ort = d.get("ort") or {}
        kx, ky, kb, kh = info["kern"]
        her = d["herausforderung"]
        tabelle += [
            "\t{",
            f"\t\t{_c(d['id'])}, {d['version']}, {'true' if d.get('nurEntwickler') else 'false'},",
            f"\t\t{_c(d['name']['de'])}, {_c(d['name']['en'])},",
            f"\t\t{_c(d['beschreibung']['de'])},",
            f"\t\t{_c(d['beschreibung']['en'])},",
            f"\t\t{info['breite']}, {info['hoehe']}, {_c(''.join(d['zellen']))},",
            f"\t\t{d['wellen']}, {d['stufeVorschlag']}, {d['wegbreite']}, {float(d['flughoehe']):.1f}f, {float(d['budgetFaktor']):.2f}f, {float(d['lpFaktor']):.2f}f,",
            f"\t\t{_c(d['werkhof']['seite'])}, {d['werkhof']['zellen']}, {_c(her['art'])}, {float(her['wert']):.1f}f,",
            f"\t\t{'true' if d.get('ort') else 'false'}, FVector({float(ort.get('x', 0)):.1f}f, {float(ort.get('y', 0)):.1f}f, {float(ort.get('z', 0)):.1f}f), {float(ort.get('drehung', 0)):.1f}f,",
            f"\t\t{info['plaetze']}, {info['wegzellen']}, {info['bloecke']}, FIntRect({kx}, {ky}, {kx + kb}, {ky + kh}),",
            f"\t\t{erster_e}, {len(info['eingaenge'])}, {erste_b}, {len(info['bruecken'])}",
            "\t},"]
    zeilen += ["static const FTDKartenEingang TDKartenEingaenge[] = {"] + eingaenge + ["\t{ TEXT(' '), 0, 0 }   // Ende", "};", ""]
    zeilen += ["static const FIntRect TDKartenBruecken[] = {"] + bruecken + ["\tFIntRect(0, 0, 0, 0)   // Ende", "};", ""]
    zeilen += ["static const FTDKartenDaten TDKartenTabelle[] = {"] + tabelle + ["};", ""]
    return "\n".join(zeilen)


def lade_alle(ordner=KARTEN):
    karten, fehler = [], []
    for datei in sorted(glob.glob(os.path.join(ordner, "*.json"))):
        try:
            d = json.load(open(datei, encoding="utf-8"))
        except (OSError, ValueError) as e:
            fehler.append(f"{os.path.basename(datei)}: kein gueltiges JSON ({e})")
            continue
        f, info = pruefe(d, datei)
        fehler += [f"{os.path.basename(datei)}: {t}" for t in f]
        if not f:
            karten.append((d, info))
    return karten, fehler


def selbsttest():
    """Jede Datei in Tests/Karten-kaputt traegt "_erwartet" (Teiltext des Fehlers) und muss genau daran scheitern."""
    dateien = sorted(glob.glob(os.path.join(KAPUTT, "*.json")))
    schlecht = []
    for datei in dateien:
        d = json.load(open(datei, encoding="utf-8"))
        erwartet = d.get("_erwartet", "")
        f, _ = pruefe(d, datei)
        if not erwartet or not any(erwartet in t for t in f):
            schlecht.append(f"{os.path.basename(datei)}: erwartet '{erwartet}', bekommen {f or 'keinen Fehler'}")
    for s in schlecht:
        print("FEHLER", s)
    print(f"Karten-Selbsttest: {len(dateien) - len(schlecht)} von {len(dateien)} kaputten Karten richtig abgelehnt")
    return 1 if schlecht or not dateien else 0


def main():
    if "--selbsttest" in sys.argv:
        return selbsttest()
    karten, fehler = lade_alle()
    for t in fehler:
        print("FEHLER", t)
    if fehler:
        print(f"Karten: {len(fehler)} Fehler - TDKarten.inl nicht erzeugt")
        return 1
    if not karten:
        print("Karten: keine Karte in Karten/")
        return 1
    inl = erzeuge(karten)
    for d, info in karten:
        print(f"Karte {d['id']} v{d['version']}: {info['breite']} x {info['hoehe']} Zellen, {info['wegzellen']} Weg, {info['plaetze']} Plaetze, "
              + ", ".join(f"Eingang {z} ab W{ab} {info['laenge'][z] * 8} m" for z, ab in info["eingaenge"]))
    alt = open(INL, encoding="utf-8").read() if os.path.exists(INL) else ""
    if "--pruefen" in sys.argv:
        print("Karten: TDKarten.inl " + ("aktuell" if alt == inl else "veraltet (python Scripts\\erzeuge_karten.py)"))
        return 0 if alt == inl else 1
    if alt != inl:
        open(INL, "w", encoding="utf-8", newline="\r\n").write(inl)
    print(f"Karten: {len(karten)} Karten -> {INL}{'' if alt != inl else ' (unveraendert)'}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
