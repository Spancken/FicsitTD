"""Messpläne für den Abgleich ohne Kipppunkt (17.12.2026, Konzept Balance ohne Dauertest, Baustein B).

Aus einem festen Strategie-Plan (Strat-*) wird <Plan>-Mess: derselbe Ausbau, dazu der Schalter Test.KernMesslauf.
Der Kern nimmt Schaden, heilt und lädt den Schild wie sonst, fällt aber nicht (TDDefenseCore::ApplyTDDamage); der volle Schaden
je Welle steht in Metriken.csv (Kernverlust_Proz). Damit erreicht jeder Lauf das Planende und jede Welle liefert einen Messwert.

Dazu die Pakete:
  Balance-Kontrolle   je Referenzplan ein Messlauf  (Bestätigungslauf nach einer Klasse-1-Änderung, etwa 35 min)
  Mess-Streuung       je Referenzplan drei Messläufe (einmalig, für Tools/Simulator/streuung.json, etwa 100 min)
  Mess-Basis          je weiterem Eichplan zwei Messläufe (18.12.2026, Marius: breite Messbasis für eiche_durchbruch.py, etwa 150 min)

Nach jedem Neuerzeugen der Strat-Pläne (strategie_plaene.py) erneut ausführen.
  python erzeuge_messplaene.py
"""
import copy
import json
import os

HIER = os.path.dirname(os.path.abspath(__file__))
TESTS = os.path.join(os.path.dirname(os.path.dirname(HIER)), "Tests")
PLAENE = os.path.join(TESTS, "Plaene")
PAKETE = os.path.join(TESTS, "Pakete")
REFERENZ = ["Strat-Gewehr-Tesla", "Strat-Gewehr-Nobelisk"]   # Konzept 17.12., Baustein E
# 18.12.2026 (Marius: breite Messbasis): die übrigen Eichpläne von eiche_durchbruch.py mit echter Munition und Wellenprotokoll messen.
# P12-K1-Bolzen fehlt bewusst: nur bis W10, ohne Schritt 'td kern stop'; Bolzen deckt Strat-MonoBolzen ab.
MESSBASIS = ["Strat-MonoBolzen", "Strat-Gewehr-Flamme", "Strat-MonoTesla-Vor-W50"]
# 24.12.2026 (Marius: ein Lauf mit allen Turmarten, bevor Turmwerte geändert werden): Plan aus
# strategie_plaene.py --nur Breit --laeufe 20 --je-art 1 --ohne-paket
BREIT = ["Strat-Breit"]
# 25.12.2026: Alle Eichlaeufe liefen auf Normal, Hart und Albtraum waren Hochrechnung (Siegquote Hart je nach Eichung 12 bis 36 %).
# Diese Messlaeufe pruefen das Modell auf den schweren Stufen. Name <Plan>-<Stufe>-Mess, damit sie nicht in die Eichung (Normal) geraten.
STUFENLAEUFE = [("Strat-Gewehr-Nobelisk", "Hart"), ("Strat-Gewehr-Nobelisk", "Albtraum"), ("Strat-Gewehr-Flamme", "Hart")]
ENDUNG = "-Mess"
SCHALTER = {"Test.KernMesslauf": 1}
# 21.12.2026 (MonoTesla-Mess 21.12. 07:41, Zeitlimit in W45): ab Flieger.Manta.AbWelle (45) kreist ein Manta um den Kern, den kein
# Bodenturm trifft. Im Messlauf faellt der Kern nicht, die Welle endet nie. Messplaene ohne Himmelsturm enden deshalb vor dieser Welle;
# die Flieger rechnet das Modell getrennt (strategien.Lauf.flieger_schaden).
MANTA_AB = 45


def basisname(name):
    """Strat-Gewehr-Tesla-Mess -> Strat-Gewehr-Tesla"""
    return name[:-len(ENDUNG)] if name.endswith(ENDUNG) else name


def messplan(basis):
    p = json.load(open(os.path.join(PLAENE, basis + ".json"), encoding="utf-8-sig"))
    m = copy.deepcopy(p)
    m["Name"] = basis + ENDUNG
    m["_Hinweis"] = (f"Messlauf von {basis} (Konzept Balance ohne Dauertest 17.12.2026): gleicher Ausbau, Kern fällt nicht "
                     f"(Test.KernMesslauf), Schaden je Welle zählt voll. Erzeugt von Tools\\Simulator\\erzeuge_messplaene.py.")
    schritte = []
    for s in p["Schritte"]:
        if isinstance(s, dict) and s.get("pruefe") == "KernLebt":
            continue   # im Messlauf immer wahr, die rechnerische Fallwelle wertet abgleich.py
        schritte.append(s)
        if isinstance(s, dict) and s.get("befehl") == "td kern stop":
            schritte.append({"balance": dict(SCHALTER)})
    if not any(isinstance(s, dict) and "balance" in s and "Test.KernMesslauf" in s["balance"] for s in schritte):
        raise SystemExit(f"{basis}: Schritt 'td kern stop' fehlt, Schalter nicht gesetzt")
    if not any(isinstance(s, dict) and s.get("baue") == "Himmelsturm" for s in schritte):
        letzte = max((i for i, s in enumerate(schritte) if isinstance(s, dict) and int(s.get("wellenlauf", 0)) >= MANTA_AB), default=None)
        if letzte is not None:
            erste = min(i for i, s in enumerate(schritte) if isinstance(s, dict) and int(s.get("wellenlauf", 0)) >= MANTA_AB)
            schritte[erste] = dict(schritte[erste], wellenlauf=MANTA_AB - 1)
            schritte = [s for i, s in enumerate(schritte) if not (erste < i <= letzte and isinstance(s, dict) and "wellenlauf" in s)]
            m["_Hinweis"] += f" Ohne Himmelsturm bis W{MANTA_AB - 1}: ab W{MANTA_AB} trifft kein Turm den Manta, im Messlauf endete die Welle nie."
    m["Schritte"] = schritte
    return m


def stufenplan(basis, stufe):
    """Messplan von basis auf einer anderen Stufe, mit Pruefung, dass die Stufe wirklich gesetzt ist"""
    m = messplan(basis)
    m["Name"] = f"{basis}-{stufe}{ENDUNG}"
    m["_Hinweis"] = m["_Hinweis"].replace(f"Messlauf von {basis} ", f"Messlauf von {basis} auf Stufe {stufe} ")
    start = [i for i, s in enumerate(m["Schritte"]) if isinstance(s, dict) and s.get("befehl") == "td einsatz start normal 50"]
    if len(start) != 1:
        raise SystemExit(f"{basis}: Schritt 'td einsatz start normal 50' {len(start)}x gefunden")
    m["Schritte"][start[0]:start[0] + 1] = [{"befehl": f"td einsatz start {stufe.lower()} 50"},
                                           {"pruefe": "LogEnthaelt", "suche": f"gestartet ({stufe}", "min": 1, "text": f"Stufe {stufe} wirklich gesetzt"}]
    return m


def nur_gekuerzt(alt, neu):
    """21.12.2026: True, wenn der neue Plan der alte ist, nur mit frueherem Ende (bis zum ersten Wellenlauf, der sich aendert, gleich,
    danach fehlen nur Wellenlaeufe). abgleich.py verwirft Laeufe, die aelter sind als die Plandatei; die Wellen vor dem Schnitt
    liefen aber mit demselben Plan und bleiben gueltig."""
    a, n = alt.get("Schritte", []), neu.get("Schritte", [])
    i = 0
    while i < min(len(a), len(n)) and a[i] == n[i]:
        i += 1
    if i == len(n):
        return True
    if not (isinstance(n[i], dict) and "wellenlauf" in n[i] and isinstance(a[i], dict) and "wellenlauf" in a[i]
            and int(n[i]["wellenlauf"]) < int(a[i]["wellenlauf"])):
        return False
    rest_a = [s for s in a[i + 1:] if not (isinstance(s, dict) and "wellenlauf" in s)]
    return rest_a == n[i + 1:]


def main():
    for m in [messplan(b) for b in REFERENZ + MESSBASIS + BREIT] + [stufenplan(b, s) for b, s in STUFENLAEUFE]:
        ziel = os.path.join(PLAENE, m["Name"] + ".json")
        text = json.dumps(m, ensure_ascii=False, indent=2)
        # 18.12.2026: nur bei geändertem Inhalt schreiben. abgleich.py verwirft Läufe, die älter sind als die Plandatei.
        if os.path.exists(ziel) and open(ziel, encoding="utf-8-sig").read() == text:
            print("Plan", m["Name"], "unverändert")
            continue
        alt = json.load(open(ziel, encoding="utf-8-sig")) if os.path.exists(ziel) else None
        zeit = os.path.getmtime(ziel) if alt else None
        open(ziel, "w", encoding="utf-8").write(text)
        if alt and nur_gekuerzt(alt, m):
            os.utime(ziel, (zeit, zeit))   # frühere Läufe bleiben gültig (nur das Ende ist weg)
            print("Plan", m["Name"], "gekürzt, Zeitstempel behalten")
        else:
            print("Plan", m["Name"])
    mess = [b + ENDUNG for b in REFERENZ]
    pakete = {
        "Balance-Kontrolle": ("Konzept Balance ohne Dauertest (17.12.2026), Baustein E: Bestätigungslauf nach einer Balance-Änderung, "
                              "je Referenzplan ein Messlauf bis W30. Etwa 35 min. Danach python Tools\\Simulator\\abgleich.py. Seit 21.12.2026 (Konzept "
                              "Abnahme mit Fehlerband): Der Abgleich macht daraus die Hebelprobe (Änderung der 15-Wellen-Summen gegenüber dem alten "
                              "Balance-Stand, Spiel gegen Modell), rechnet das Fehlerband neu und misst Spannung je Phase und Glückswelle für die Zielbild-Ampel.", mess),
        "Mess-Streuung": ("Konzept Balance ohne Dauertest (17.12.2026), Baustein C: einmalig je Referenzplan drei Messläufe bis W30, "
                     "danach python Tools\\Simulator\\abgleich.py --streuung. Etwa 100 min.", mess * 3),
        "Mess-Basis": ("Breite Messbasis (18.12.2026, Marius): je weiterem Eichplan zwei Messläufe mit echter Munition und Wellenprotokoll "
                       "(Gewehr-Flamme und MonoBolzen bis W30, MonoTesla bis W50). Etwa 150 min. Danach python Tools\\Simulator\\abgleich.py "
                       "--streuung, eiche_durchbruch.py --je-turmart, abgleich.py.", [b + ENDUNG for b in MESSBASIS for _ in range(2)]),
    }
    pakete["Balance-Breit"] = ("Alle Turmarten (24.12.2026, Marius): ein Messlauf bis W30 mit Bolzen, Gewehr, Nobelisk, Tesla und Flamme, "
                               "bevor Turmwerte geändert werden. Etwa 18 min.", [b + ENDUNG for b in BREIT])
    pakete["Balance-Stufen"] = ("Messläufe auf Hart und Albtraum (25.12.2026): prüft das auf Normal geeichte Modell auf den schweren Stufen. "
                                "Etwa 55 min.", [f"{b}-{s}{ENDUNG}" for b, s in STUFENLAEUFE])
    for name, (hinweis, plaene) in pakete.items():
        json.dump({"Name": name, "_Hinweis": hinweis, "Plaene": plaene}, open(os.path.join(PAKETE, name + ".json"), "w", encoding="utf-8"),
                  ensure_ascii=False, indent=2)
        print("Paket", name, len(plaene), "Läufe")


if __name__ == "__main__":
    main()
