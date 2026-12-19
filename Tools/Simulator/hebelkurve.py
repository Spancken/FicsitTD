"""Hebelkurven und Zielbild-Ampel (17.12.2026, Konzept Balance ohne Dauertest, Bausteine A und D).

Balance wird nur an festen Hebeln eingestellt (Satisfactory/Notizen/Konzept-Balance-ohne-Dauertest-2026-12-17.md).
Je Hebel rechnet das Modell den Einsatz-Erfolg bis W50 über einen Wertebereich: aus "wie stark?" wird Ablesen statt Messreihe.
Die Zielbild-Ampel prüft dieselben Läufe gegen das Spielspaß-Zielbild (Baustein A).

  python hebelkurve.py                                   alle Standard-Hebel, Bericht nach Ausgabe/Hebel/hebelkurven.md
  python hebelkurve.py --schluessel Stufen.Albtraum.GegnerLP --werte 1.5,1.6,1.7,1.8 --stufen Albtraum
sim_alle_modi.py ruft standard_kurven() und zielbild_ampel() für jeden Simulationsbericht.
"""
import argparse
import concurrent.futures as cf
import json
import os
import random
import statistics
import sys

import strategien as st

HIER = os.path.dirname(os.path.abspath(__file__))
AUS = os.path.join(HIER, "Ausgabe", "Hebel")
STREUUNG = os.path.join(HIER, "streuung.json")
STUFEN = ("Normal", "Hart", "Albtraum")
STAND = "091"

# Baustein A, Zielbild (Marius 17.12.2026: Konzept angenommen). Erfolg je Stufe 50/35/20 % ±10 Punkte (Marius 23.11.).
ZIEL_ERFOLG = {"Normal": 0.50, "Hart": 0.35, "Albtraum": 0.20}
ZIEL_ERFOLG_BREITE = 0.10
MONO_BAND = (0.20, 0.60)
LINIE_MAX = 0.90
KOMBI_ABSTAND = 0.15
KERN_TIEF_BAND = (25.0, 60.0)
WELLE_MAX, BOSS_MAX = 25.0, 35.0
PHASE_TOLERANZ = 5.0      # Kernschaden je Phase darf so viel unter der Vorphase liegen und gilt noch als "steigt nicht ab"
STREUUNG_MAX = 15.0


def liste():
    return st.strategien(random.Random(7))[::2]


def _lauf(args):
    """Ein Massenlauf (eine Stufe, ein Hebelwert) in einem eigenen Prozess"""
    stufe, ueber = args
    erg, _ = st.massenlauf(stufe, 50, 1, seed=7, balance_ueber=ueber or None, z_ueber={"Verlauf": 1}, strategie_liste=liste(), stand=STAND)
    return erg


def rechne(auftraege, prozesse=None):
    """auftraege: Liste (Stufe, {Schlüssel: Wert}); Ergebnis in gleicher Reihenfolge"""
    if len(auftraege) == 1:
        return [_lauf(auftraege[0])]
    with cf.ProcessPoolExecutor(max_workers=prozesse or min(len(auftraege), os.cpu_count() or 4)) as ex:
        return list(ex.map(_lauf, auftraege))


def erfolg(erg):
    return sum(r["Erfolg"] for r in erg) / len(erg)


def standard_hebel(B):
    """Hebel-Katalog (Konzept Baustein D) mit Wertebereich um den heutigen Wert. Turmwerte je Linie: über --schluessel."""
    h = []
    for s in STUFEN:
        lp = B[f"Stufen.{s}.GegnerLP"]
        h.append({"Hebel": f"Gegnerleben {s}", "Schluessel": f"Stufen.{s}.GegnerLP", "Stufen": [s],
                  "Werte": [round(lp + d, 2) for d in (-0.2, -0.1, 0.0, 0.1, 0.2)], "Jetzt": lp})
    for s in STUFEN:
        bu = B[f"Stufen.{s}.Budget"]
        h.append({"Hebel": f"Gegnerzahl {s}", "Schluessel": f"Stufen.{s}.Budget", "Stufen": [s],
                  "Werte": [round(bu * f, 3) for f in (0.9, 1.0, 1.1)], "Jetzt": bu})
    nf = B.get("Wellen.NeueFrontAnteil", 1.0)
    h.append({"Hebel": "Neue Front (Anteil der ersten Welle)", "Schluessel": "Wellen.NeueFrontAnteil", "Stufen": list(STUFEN),
              "Werte": sorted({0.25, 0.5, 0.75, 1.0, nf}), "Jetzt": nf})
    co = B["Einsatz.Start.Coupons"]
    h.append({"Hebel": "Startkapital (Coupons)", "Schluessel": "Einsatz.Start.Coupons", "Stufen": ["Normal"],
              "Werte": [max(0, co - 20), co, co + 20], "Jetzt": co})
    return h


def kurven(hebel, basis=None):
    """Hebelkurven: je Hebel, Stufe und Wert der Erfolg bis W50. basis: {Stufe: Ergebnisliste} des heutigen Stands (wird nicht neu gerechnet)."""
    basis = basis or {}
    auftraege, wo = [], []
    for i, h in enumerate(hebel):
        for s in h["Stufen"]:
            for w in h["Werte"]:
                if w == h["Jetzt"] and s in basis:
                    continue
                wo.append((i, s, w))
                auftraege.append((s, {h["Schluessel"]: w}))
    erg = rechne(auftraege) if auftraege else []
    aus = [dict(h, Kurve={s: {} for s in h["Stufen"]}) for h in hebel]
    for (i, s, w), e in zip(wo, erg):
        aus[i]["Kurve"][s][w] = round(erfolg(e), 3)
    for h in aus:
        for s in h["Stufen"]:
            if s in basis:
                h["Kurve"][s][h["Jetzt"]] = round(erfolg(basis[s]), 3)
            h["Kurve"][s] = dict(sorted(h["Kurve"][s].items()))
            ziel = ZIEL_ERFOLG.get(s)
            h.setdefault("Vorschlag", {})[s] = ablesen(h["Kurve"][s], ziel) if ziel is not None else None
    return aus


def ablesen(kurve, ziel):
    """Wert, an dem die Kurve das Ziel trifft (lineare Interpolation zwischen Nachbarn), sonst None"""
    pkt = list(kurve.items())
    for (w1, e1), (w2, e2) in zip(pkt, pkt[1:]):
        if (e1 - ziel) * (e2 - ziel) <= 0 and e1 != e2:
            return round(w1 + (ziel - e1) * (w2 - w1) / (e2 - e1), 3)
    return None


def standard_kurven(B, basis=None):
    return kurven(standard_hebel(B), basis)


def klasse(linie):
    return "Mono" if linie.startswith("Mono") else "Breit" if linie == "Breit" else "Duo"


def phasen_median(erg):
    """Median-Kernschaden je Phase (5 Wellen) über alle Läufe, die die Phase vollständig gespielt haben"""
    je = {}
    for r in erg:
        v = {x[0]: x[2] for x in r.get("Verlauf", [])}
        for p in range(1, 11):
            w = range((p - 1) * 5 + 1, p * 5 + 1)
            if all(n in v for n in w):
                je.setdefault(p, []).append(sum(v[n] for n in w))
    return {p: statistics.median(x) for p, x in sorted(je.items())}


def zielbild_ampel(einsatz, endlos_ok=None):
    """einsatz: {Stufe: Ergebnisliste mit Verlauf}. Liefert Liste (Spielgefühl, Kennzahl, Wert, Ziel, Ampel grün/rot/offen)."""
    z = []
    for s in STUFEN:
        if s not in einsatz:
            continue
        e, ziel = erfolg(einsatz[s]), ZIEL_ERFOLG[s]
        z.append(("Stufen fühlen sich verschieden an", f"Erfolg W50 {s}", f"{e:.0%}", f"{ziel:.0%} ±{ZIEL_ERFOLG_BREITE:.0%}",
                  "grün" if abs(e - ziel) <= ZIEL_ERFOLG_BREITE + 1e-9 else "rot"))
    n = einsatz.get("Normal")
    if n:
        je = {}
        for r in n:
            je.setdefault(r["Linie"], []).append(r["Erfolg"])
        q = {l: sum(v) / len(v) for l, v in je.items()}
        mono = statistics.mean(v for l, v in q.items() if klasse(l) == "Mono")
        duo = statistics.mean(v for l, v in q.items() if klasse(l) == "Duo")
        breit = statistics.mean(v for l, v in q.items() if klasse(l) == "Breit")
        top = max(q, key=q.get)
        z.append(("Vielfalt lohnt, Mono darf scheitern", "Mono im Mittel (Normal)", f"{mono:.0%}", f"{MONO_BAND[0]:.0%}–{MONO_BAND[1]:.0%}",
                  "grün" if MONO_BAND[0] <= mono <= MONO_BAND[1] else "rot"))
        z.append(("Vielfalt lohnt, Mono darf scheitern", "stärkste Linie (Normal)", f"{top} {q[top]:.0%}", f"≤ {LINIE_MAX:.0%}",
                  "grün" if q[top] <= LINIE_MAX else "rot"))
        z.append(("Vielfalt lohnt, Mono darf scheitern", "Duo / Breit über Mono (Normal)", f"{(duo - mono) * 100:+.0f} / {(breit - mono) * 100:+.0f} Punkte",
                  f"je ≥ +{KOMBI_ABSTAND * 100:.0f}", "grün" if min(duo, breit) - mono >= KOMBI_ABSTAND - 1e-9 else "rot"))
        gut = [r for r in n if klasse(r["Linie"]) != "Mono"]
        kt = [r["KernMin"] for r in gut if r["Erfolg"]]
        if kt:
            k = statistics.median(kt)
            z.append(("Normal fordert, ist aber schaffbar", "Kern-Tiefpunkt guter Pläne (Duo/Breit, Siege, Median)", f"{k:.0f} %",
                      f"{KERN_TIEF_BAND[0]:.0f}–{KERN_TIEF_BAND[1]:.0f} %", "grün" if KERN_TIEF_BAND[0] <= k <= KERN_TIEF_BAND[1] else "rot"))
        ph = phasen_median(gut)
        abfall = [f"P{p}→P{p + 1}" for p in ph if p + 1 in ph and ph[p + 1] < ph[p] - PHASE_TOLERANZ]
        z.append(("Spannung über 50 Wellen", "Kernschaden je Phase (Median, gute Pläne)", " ".join(f"P{p} {v:.0f}" for p, v in ph.items()),
                  f"kein Abfall über {PHASE_TOLERANZ:.0f} Punkte", "grün" if not abfall else "rot (" + ", ".join(abfall) + ")"))
        normal_max = statistics.median(max((x[2] for x in r.get("Verlauf", []) if x[0] % 10), default=0) for r in gut)
        boss_max = statistics.median(max((x[2] for x in r.get("Verlauf", []) if not x[0] % 10), default=0) for r in gut)
        z.append(("Keine Glückswelle", "größter Kernschaden einer Welle (gute Pläne, Median)", f"{normal_max:.0f} / Boss {boss_max:.0f}",
                  f"≤ {WELLE_MAX:.0f} / Boss ≤ {BOSS_MAX:.0f}", "grün" if normal_max <= WELLE_MAX and boss_max <= BOSS_MAX else "rot"))
    if endlos_ok is not None:
        z.append(("Endlos trägt", "Median-Welle Endlos je Stufe", "siehe Endlos-Tabelle", "Simulator-Band", "grün" if endlos_ok else "rot"))
    if os.path.exists(STREUUNG):
        s = json.load(open(STREUUNG, encoding="utf-8")).get("plaene", {})
        werte = [v for p in s.values() for k, v in p.items() if k.startswith("P")]
        m = max(werte) if werte else None
        z.append(("Niederlage kündigt sich an", "Streuung je Phase im Spiel (Mess-Streuung, halbe Spannweite)",
                  f"höchstens ±{m:.0f}" if m is not None else "–", f"≤ ±{STREUUNG_MAX:.0f}",
                  "offen" if m is None else "grün" if m <= STREUUNG_MAX else "rot"))
    else:
        z.append(("Niederlage kündigt sich an", "Streuung je Phase im Spiel", "nicht gemessen", f"≤ ±{STREUUNG_MAX:.0f}", "offen (Paket Mess-Streuung)"))
    z.append(("Gefühl im Spiel", "Druck-Note aus Marius' Handspiel W1–15", "je Meilenstein", "passt zu den Kennzahlen", "offen (Marius)"))
    return z


def markdown_kurven(kurven_liste):
    z = ["## Hebelkurven (Erfolg bis W50 je Wert, Modell)", "",
         "Je Hebel der Einsatz-Erfolg über den Wertebereich, heutiger Wert **fett**. „Ziel bei“ ist der Wert, an dem die Kurve das "
         "Stufenziel trifft (zwischen zwei Rechenpunkten abgelesen). Konzept Balance ohne Dauertest, Baustein D.", ""]
    for h in kurven_liste:
        z += [f"### {h['Hebel']} (`{h['Schluessel']}`)", "", "| Stufe | " + " | ".join((f"**{w:g}**" if w == h["Jetzt"] else f"{w:g}") for w in h["Werte"]) + " | Ziel bei |",
              "|---|" + "---|" * (len(h["Werte"]) + 1)]
        for s in h["Stufen"]:
            k = h["Kurve"][s]
            v = h["Vorschlag"].get(s)
            ziel = f"{v:g} ({ZIEL_ERFOLG[s]:.0%})" if v is not None else f"außerhalb ({ZIEL_ERFOLG[s]:.0%})"
            z.append(f"| {s} | " + " | ".join(f"{k[w]:.0%}" if w in k else "–" for w in h["Werte"]) + f" | {ziel} |")
        z.append("")
    return z


def markdown_ampel(ampel):
    z = ["## Zielbild-Ampel (Baustein A)", "", "| Spielgefühl | Kennzahl | Wert | Ziel | Ampel |", "|---|---|---|---|---|"]
    z += [f"| {a} | {b} | {c} | {d} | {'**' + e + '**' if e.startswith('rot') else e} |" for a, b, c, d, e in ampel]
    return z + [""]


def main():
    ap = argparse.ArgumentParser(description="FicsitTD Hebelkurven (Konzept Balance ohne Dauertest)")
    ap.add_argument("--schluessel", help="ein Balance-Schlüssel statt der Standard-Hebel")
    ap.add_argument("--werte", help="Werte, kommagetrennt")
    ap.add_argument("--stufen", default=",".join(STUFEN))
    a = ap.parse_args()
    try:
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    except Exception:
        pass
    B = st.lade_alles(stand=STAND)[0]
    if a.schluessel:
        werte = [float(x) for x in a.werte.split(",")]
        hebel = [{"Hebel": a.schluessel, "Schluessel": a.schluessel, "Stufen": a.stufen.split(","), "Werte": werte, "Jetzt": B.get(a.schluessel)}]
        k = kurven(hebel)
        z = markdown_kurven(k)
    else:
        basis = dict(zip(STUFEN, rechne([(s, {}) for s in STUFEN])))
        k = standard_kurven(B, basis)
        z = markdown_ampel(zielbild_ampel(basis)) + markdown_kurven(k)
    os.makedirs(AUS, exist_ok=True)
    open(os.path.join(AUS, "hebelkurven.md"), "w", encoding="utf-8").write("# FicsitTD Hebelkurven\n\n" + "\n".join(z) + "\n")
    json.dump(k, open(os.path.join(AUS, "hebelkurven.json"), "w", encoding="utf-8"), ensure_ascii=False, indent=2)
    print("\n".join(z))
    return 0


if __name__ == "__main__":
    sys.exit(main())
