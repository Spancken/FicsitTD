"""Hebelkurven und Zielbild-Ampel (17.12.2026, Konzept Balance ohne Dauertest, Bausteine A und D).

Balance wird nur an festen Hebeln eingestellt (Satisfactory/Notizen/Konzept-Balance-ohne-Dauertest-2026-12-17.md).
Je Hebel rechnet das Modell den Einsatz-Erfolg bis W50 über einen Wertebereich: aus "wie stark?" wird Ablesen statt Messreihe.
Die Zielbild-Ampel prüft dieselben Läufe gegen das Spielspaß-Zielbild (Baustein A).

  python hebelkurve.py                                   alle Standard-Hebel, Bericht nach Ausgabe/Hebel/hebelkurven.md
  python hebelkurve.py --schluessel Einsatz.Albtraum.LPFaktor --werte 1.0,1.05,1.1,1.15 --stufen Albtraum
sim_alle_modi.py ruft standard_kurven() und zielbild_ampel() für jeden Simulationsbericht.

21.12.2026 (Konzept Abnahme mit Fehlerband, Satisfactory/Notizen/Konzept-Abnahme-Modell-2026-12-21.md, angenommen):
Das Modell gilt mit einem gemessenen Fehlerband u (abgleich.py -> abgleich_stand.json "fehlerband"). Kurven und Ampel rechnen
zusätzlich mit Verlust x (1 - u) und x (1 + u), über die Kern-LP der Stufe (kein Eingriff ins Modell). Mischung der Stufe: u der
Mischung; Linienklassen (Mono, Duo, Breit): u je Plan. Ampel grün = ganzes Band im Ziel, gelb = Mitte im Ziel, Band ragt
hinaus (Bestätigungslauf entscheidet), rot = Mitte außerhalb. Spannung je Phase und Glückswelle kommen aus den Messläufen des
Spiels (abgleich_stand.json "spiel_kennzahlen"), nicht aus dem Modell.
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
ABGLEICH_STAND = os.path.join(HIER, "abgleich_stand.json")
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
    stufe, ueber = args[:2]
    seed = args[2] if len(args) > 2 else 7   # 21.12.2026: weitere Wellen-Zufälle für das Fehlerband (abgleich.erfolg_band)
    erg, _ = st.massenlauf(stufe, 50, 1, seed=seed, balance_ueber=ueber or None, z_ueber={"Verlauf": 1}, strategie_liste=liste(), stand=STAND)
    return erg


def rechne(auftraege, prozesse=None):
    """auftraege: Liste (Stufe, {Schlüssel: Wert}); Ergebnis in gleicher Reihenfolge"""
    if len(auftraege) == 1:
        return [_lauf(auftraege[0])]
    with cf.ProcessPoolExecutor(max_workers=prozesse or min(len(auftraege), os.cpu_count() or 4)) as ex:
        return list(ex.map(_lauf, auftraege))


def erfolg(erg):
    return sum(r["Erfolg"] for r in erg) / len(erg)


def lade_abgleich():
    return json.load(open(ABGLEICH_STAND, encoding="utf-8")) if os.path.exists(ABGLEICH_STAND) else {}


def lade_fehlerband():
    """Fehlerband des Modells aus dem letzten Abgleich: {"mischung": u, "plan": u, ...} (relativ), sonst None"""
    fb = lade_abgleich().get("fehlerband")
    return fb if fb and fb.get("mischung") is not None else None


def mit_fehler(B, stufe, ueber, f):
    """Verlust x f über die Kern-LP der Stufe (Konzept Abnahme 4.2): Balance-Overrides für einen Lauf"""
    if f == 1.0:
        return ueber
    u = dict(ueber or {})
    k = f"Stufen.{stufe}.KernLP"
    u[k] = u.get(k, B.get(k, 20000.0)) / f
    return u


def lade_band():
    """Bandbreiten aus dem letzten Abgleich (abgleich.erfolg_band, 3 Wellen-Zufälle): {"stufen": {Stufe: (d_lo, d_hi)},
    "linien": {Kennzahl: (d_lo, d_hi)}, "u": Fehlerband} als Abstand zur Mitte, sonst None. Ampel und Hebelkurven legen diese
    Abstände um ihre eigene Mitte, statt verrauschte Einzelläufe am Bandrand zu rechnen."""
    ab_ = lade_abgleich()
    eb, fb = ab_.get("erfolg_band"), ab_.get("fehlerband")
    if not eb or not fb:
        return None
    return {"stufen": {s: (v["lo"] - v["mitte"], v["hi"] - v["mitte"]) for s, v in eb.items()},
            "linien": {k: (v["lo"], v["hi"]) for k, v in (ab_.get("linien_band") or {}).items()}, "u": fb}


def standard_hebel(B):
    """Hebel-Katalog (Konzept Baustein D) mit Wertebereich um den heutigen Wert. Turmwerte je Linie: über --schluessel."""
    h = []
    for s in STUFEN:
        # 24.12.2026: der Hebel des Einsatzes ist Einsatz.<Stufe>.LPFaktor (Stufen.<Stufe>.GegnerLP gilt auch fuer Endlos, Bohrung, Karten)
        lp = B[f"Einsatz.{s}.LPFaktor"]
        h.append({"Hebel": f"Gegnerleben {s}", "Schluessel": f"Einsatz.{s}.LPFaktor", "Stufen": [s],
                  "Werte": sorted({round(lp + d, 4) for d in (-0.15, -0.075, 0.0, 0.075, 0.15)}), "Jetzt": round(lp, 4)})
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


def kurven(hebel, basis=None, band=None):
    """Hebelkurven: je Hebel, Stufe und Wert der Erfolg bis W50. basis: {Stufe: Ergebnisliste} des heutigen Stands (wird nicht neu gerechnet).
    band: lade_band() (21.12.2026, Konzept Abnahme): je Wert zusätzlich Kurve + Bandabstand der Stufe ("lo", "hi") und die Werte,
    an denen die Bandränder das Ziel treffen. Annahme: Die Bandbreite hängt im Wertebereich nicht vom Hebelwert ab."""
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
        if band:
            h["FehlerBand"] = band["u"]["mischung"]
        for s in h["Stufen"]:
            if s in basis:
                h["Kurve"][s][h["Jetzt"]] = round(erfolg(basis[s]), 3)
            h["Kurve"][s] = dict(sorted(h["Kurve"][s].items()))
            ziel = ZIEL_ERFOLG.get(s)
            h.setdefault("Vorschlag", {})[s] = ablesen(h["Kurve"][s], ziel) if ziel is not None else None
            d = band["stufen"].get(s) if band else None
            if d:
                h.setdefault("Band", {})[s] = {w: {"lo": round(max(0.0, e + d[0]), 3), "hi": round(min(1.0, e + d[1]), 3)} for w, e in h["Kurve"][s].items()}
                if ziel is not None:
                    # mehr Verlust (lo) braucht einen kleineren Hebelwert fuer dasselbe Ziel: Ziel - d auf der Mittelkurve ablesen
                    h.setdefault("VorschlagBand", {})[s] = [ablesen(h["Kurve"][s], ziel - d[0]), ablesen(h["Kurve"][s], ziel - d[1])]
    return aus


def ablesen(kurve, ziel):
    """Wert, an dem die Kurve das Ziel trifft (lineare Interpolation zwischen Nachbarn), sonst None"""
    pkt = list(kurve.items())
    for (w1, e1), (w2, e2) in zip(pkt, pkt[1:]):
        if (e1 - ziel) * (e2 - ziel) <= 0 and e1 != e2:
            return round(w1 + (ziel - e1) * (w2 - w1) / (e2 - e1), 3)
    return None


def standard_kurven(B, basis=None, band=None):
    return kurven(standard_hebel(B), basis, band)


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


def ampel3(mitte, lo, hi, a, b):
    """21.12.2026 (Konzept Abnahme 4.2): grün = ganzes Band in [a, b], gelb = nur die Mitte, rot = Mitte außerhalb. Ohne Band zweistufig."""
    eps = 1e-9
    if lo is None or hi is None:
        return "grün" if a - eps <= mitte <= b + eps else "rot"
    lo, hi = min(lo, hi, mitte), max(lo, hi, mitte)
    if a - eps <= lo and hi <= b + eps:
        return "grün"
    return "gelb (Band ragt hinaus, Bestätigungslauf)" if a - eps <= mitte <= b + eps else "rot"


def linien_kennzahlen(n):
    """Normal-Ergebnisse -> (Mono-Mittel, stärkste Linie, deren Erfolg, Duo-Mittel, Breit-Mittel, Kern-Tiefpunkt guter Pläne oder None)"""
    je = {}
    for r in n:
        je.setdefault(r["Linie"], []).append(r["Erfolg"])
    q = {l: sum(v) / len(v) for l, v in je.items()}
    mono = statistics.mean(v for l, v in q.items() if klasse(l) == "Mono")
    duo = statistics.mean(v for l, v in q.items() if klasse(l) == "Duo")
    breit = statistics.mean(v for l, v in q.items() if klasse(l) == "Breit")
    top = max(q, key=q.get)
    kt = [r["KernMin"] for r in n if klasse(r["Linie"]) != "Mono" and r["Erfolg"]]
    return mono, top, q[top], duo, breit, (statistics.median(kt) if kt else None)


def _band_text(mitte, lo, hi, fmt):
    if lo is None or hi is None:
        return fmt(mitte)
    lo, hi = min(lo, hi), max(lo, hi)
    return f"{fmt(mitte)} ({fmt(lo)}–{fmt(hi)})"


def zielbild_ampel(einsatz, endlos_ok=None, band=None, spiel=None):
    """einsatz: {Stufe: Ergebnisliste mit Verlauf}. Liefert Liste (Spielgefühl, Kennzahl, Wert, Ziel, Ampel grün/gelb/rot/offen).
    band: lade_band() (Fehlerband des Modells als Abstände zur Mitte, 21.12.2026), spiel: abgleich_stand.json "spiel_kennzahlen" (Messläufe)."""
    z = []
    pct = lambda x: f"{x:.0%}"
    for s in STUFEN:
        if s not in einsatz:
            continue
        e, ziel = erfolg(einsatz[s]), ZIEL_ERFOLG[s]
        b = (band or {}).get("stufen", {}).get(s)
        lo, hi = (max(0.0, e + b[0]), min(1.0, e + b[1])) if b else (None, None)
        z.append(("Stufen fühlen sich verschieden an", f"Erfolg W50 {s}" + (" (Band: Verlust ±u Mischung)" if b else ""),
                  _band_text(e, lo, hi, pct), f"{ziel:.0%} ±{ZIEL_ERFOLG_BREITE:.0%}",
                  ampel3(e, lo, hi, ziel - ZIEL_ERFOLG_BREITE, ziel + ZIEL_ERFOLG_BREITE)))
    n = einsatz.get("Normal")
    if n:
        mono, top, top_e, duo, breit, kt = linien_kennzahlen(n)
        lb = (band or {}).get("linien")
        dl = lambda k, x: (None, None) if not lb or k not in lb or x is None else (x + lb[k][0], x + lb[k][1])
        ab_m = min(duo, breit) - mono
        (m_lo, m_hi), (t_lo, t_hi), (a_lo, a_hi), (k_lo, k_hi) = dl("mono", mono), dl("top", top_e), dl("abstand", ab_m), dl("kern_tief", kt)
        r_lo = (m_lo, None, t_lo, None, None, k_lo)
        r_hi = (m_hi, None, t_hi, None, None, k_hi)
        zusatz = " (Band: Verlust ±u je Plan)" if lb else ""
        z.append(("Vielfalt lohnt, Mono darf scheitern", "Mono im Mittel (Normal)" + zusatz, _band_text(mono, r_lo[0], r_hi[0], pct),
                  f"{MONO_BAND[0]:.0%}–{MONO_BAND[1]:.0%}", ampel3(mono, r_lo[0], r_hi[0], *MONO_BAND)))
        z.append(("Vielfalt lohnt, Mono darf scheitern", "stärkste Linie (Normal)" + zusatz,
                  f"{top} " + _band_text(top_e, r_lo[2], r_hi[2], pct), f"≤ {LINIE_MAX:.0%}", ampel3(top_e, r_lo[2], r_hi[2], -1.0, LINIE_MAX)))
        ab_lo, ab_hi = a_lo, a_hi
        z.append(("Vielfalt lohnt, Mono darf scheitern", "Duo / Breit über Mono (Normal)" + zusatz,
                  f"{(duo - mono) * 100:+.0f} / {(breit - mono) * 100:+.0f} Punkte" + (f" (kleinerer Abstand {min(ab_lo, ab_hi) * 100:+.0f} bis {max(ab_lo, ab_hi) * 100:+.0f})" if ab_lo is not None else ""),
                  f"je ≥ +{KOMBI_ABSTAND * 100:.0f}", ampel3(ab_m, ab_lo, ab_hi, KOMBI_ABSTAND, 10.0)))
        if kt is not None:
            z.append(("Normal fordert, ist aber schaffbar", "Kern-Tiefpunkt guter Pläne (Duo/Breit, Siege, Median)" + zusatz,
                      _band_text(kt, r_lo[5], r_hi[5], lambda x: f"{x:.0f} %"), f"{KERN_TIEF_BAND[0]:.0f}–{KERN_TIEF_BAND[1]:.0f} %",
                      ampel3(kt, r_lo[5], r_hi[5], *KERN_TIEF_BAND)))
    # 21.12.2026 (Konzept Abnahme 4.4): Spannungsbogen und Glückswelle aus den Messläufen des Spiels, nicht aus dem Modell
    # (das Modell trifft 5-Wellen-Phasen systematisch schlechter als ein Wiederholungslauf: 13,5 gegen 8,2 Punkte RMS)
    if spiel and spiel.get("phasen"):
        ph = {int(p): v for p, v in spiel["phasen"].items()}
        abfall = [f"P{p}→P{p + 1}" for p in sorted(ph) if p + 1 in ph and ph[p + 1] < ph[p] - PHASE_TOLERANZ]
        quelle = f"Spiel, {spiel.get('laeufe', '?')} Messläufe guter Pläne"
        z.append(("Spannung über 50 Wellen", f"Kernschaden je Phase (Median, {quelle})", " ".join(f"P{p} {v:.0f}" for p, v in sorted(ph.items())),
                  f"kein Abfall über {PHASE_TOLERANZ:.0f} Punkte", "grün" if not abfall else "rot (" + ", ".join(abfall) + ")"))
        wm, bm = spiel.get("welle_max"), spiel.get("boss_max")
        z.append(("Keine Glückswelle", f"größter Kernschaden einer Welle (Median, {quelle})",
                  f"{wm:.0f} / Boss {bm:.0f}" if bm is not None else f"{wm:.0f} / Boss –",
                  f"≤ {WELLE_MAX:.0f} / Boss ≤ {BOSS_MAX:.0f}", "grün" if wm <= WELLE_MAX and (bm is None or bm <= BOSS_MAX) else "rot"))
    else:
        z.append(("Spannung über 50 Wellen", "Kernschaden je Phase (Messläufe des Spiels)", "nicht gemessen", f"kein Abfall über {PHASE_TOLERANZ:.0f} Punkte",
                  "offen (Balance-Kontrolle, dann abgleich.py)"))
        z.append(("Keine Glückswelle", "größter Kernschaden einer Welle (Messläufe des Spiels)", "nicht gemessen", f"≤ {WELLE_MAX:.0f} / Boss ≤ {BOSS_MAX:.0f}",
                  "offen (Balance-Kontrolle, dann abgleich.py)"))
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
         "Stufenziel trifft (zwischen zwei Rechenpunkten abgelesen). Konzept Balance ohne Dauertest, Baustein D."]
    if any(h.get("FehlerBand") for h in kurven_liste):
        u = next(h["FehlerBand"] for h in kurven_liste if h.get("FehlerBand"))
        z[-1] += (f" In Klammern das Fehlerband des Modells (Verlust ±{u:.0%}, Konzept Abnahme 21.12.2026); „Ziel bei“ nennt in Klammern "
                  "die Werte, an denen die Ränder das Ziel treffen.")
    z.append("")
    for h in kurven_liste:
        z += [f"### {h['Hebel']} (`{h['Schluessel']}`)", "", "| Stufe | " + " | ".join((f"**{w:g}**" if w == h["Jetzt"] else f"{w:g}") for w in h["Werte"]) + " | Ziel bei |",
              "|---|" + "---|" * (len(h["Werte"]) + 1)]
        for s in h["Stufen"]:
            k = h["Kurve"][s]
            bd = h.get("Band", {}).get(s, {})
            v = h["Vorschlag"].get(s)
            ziel = f"{v:g} ({ZIEL_ERFOLG[s]:.0%})" if v is not None else f"außerhalb ({ZIEL_ERFOLG[s]:.0%})"
            vb = h.get("VorschlagBand", {}).get(s)
            if vb:
                ziel += " [" + " – ".join(f"{x:g}" if x is not None else "außerhalb" for x in vb) + "]"
            zellen = []
            for w in h["Werte"]:
                if w not in k:
                    zellen.append("–")
                elif w in bd:
                    zellen.append(f"{k[w]:.0%} ({min(bd[w].values()):.0%}–{max(bd[w].values()):.0%})")
                else:
                    zellen.append(f"{k[w]:.0%}")
            z.append(f"| {s} | " + " | ".join(zellen) + f" | {ziel} |")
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
    band = lade_band()
    if a.schluessel:
        werte = [float(x) for x in a.werte.split(",")]
        hebel = [{"Hebel": a.schluessel, "Schluessel": a.schluessel, "Stufen": a.stufen.split(","), "Werte": werte, "Jetzt": B.get(a.schluessel)}]
        k = kurven(hebel, band=band)
        z = markdown_kurven(k)
    else:
        basis = dict(zip(STUFEN, rechne([(s, {}) for s in STUFEN])))
        k = standard_kurven(B, basis, band)
        z = markdown_ampel(zielbild_ampel(basis, band=band, spiel=lade_abgleich().get("spiel_kennzahlen"))) + markdown_kurven(k)
    os.makedirs(AUS, exist_ok=True)
    open(os.path.join(AUS, "hebelkurven.md"), "w", encoding="utf-8").write("# FicsitTD Hebelkurven\n\n" + "\n".join(z) + "\n")
    json.dump(k, open(os.path.join(AUS, "hebelkurven.json"), "w", encoding="utf-8"), ensure_ascii=False, indent=2)
    print("\n".join(z))
    return 0


if __name__ == "__main__":
    sys.exit(main())
