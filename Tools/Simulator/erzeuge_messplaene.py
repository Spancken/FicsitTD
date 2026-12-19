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
ENDUNG = "-Mess"
SCHALTER = {"Test.KernMesslauf": 1}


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
    m["Schritte"] = schritte
    return m


def main():
    for b in REFERENZ + MESSBASIS:
        m = messplan(b)
        ziel = os.path.join(PLAENE, m["Name"] + ".json")
        text = json.dumps(m, ensure_ascii=False, indent=2)
        # 18.12.2026: nur bei geändertem Inhalt schreiben. abgleich.py verwirft Läufe, die älter sind als die Plandatei.
        if os.path.exists(ziel) and open(ziel, encoding="utf-8-sig").read() == text:
            print("Plan", m["Name"], "unverändert")
            continue
        open(ziel, "w", encoding="utf-8").write(text)
        print("Plan", m["Name"])
    mess = [b + ENDUNG for b in REFERENZ]
    pakete = {
        "Balance-Kontrolle": ("Konzept Balance ohne Dauertest (17.12.2026), Baustein E: Bestätigungslauf nach einer Balance-Änderung, "
                              "je Referenzplan ein Messlauf bis W30. Etwa 35 min. Danach python Tools\\Simulator\\abgleich.py.", mess),
        "Mess-Streuung": ("Konzept Balance ohne Dauertest (17.12.2026), Baustein C: einmalig je Referenzplan drei Messläufe bis W30, "
                     "danach python Tools\\Simulator\\abgleich.py --streuung. Etwa 100 min.", mess * 3),
        "Mess-Basis": ("Breite Messbasis (18.12.2026, Marius): je weiterem Eichplan zwei Messläufe mit echter Munition und Wellenprotokoll "
                       "(Gewehr-Flamme und MonoBolzen bis W30, MonoTesla bis W50). Etwa 150 min. Danach python Tools\\Simulator\\abgleich.py "
                       "--streuung, eiche_durchbruch.py --je-turmart, abgleich.py.", [b + ENDUNG for b in MESSBASIS for _ in range(2)]),
    }
    for name, (hinweis, plaene) in pakete.items():
        json.dump({"Name": name, "_Hinweis": hinweis, "Plaene": plaene}, open(os.path.join(PAKETE, name + ".json"), "w", encoding="utf-8"),
                  ensure_ascii=False, indent=2)
        print("Paket", name, len(plaene), "Läufe")


if __name__ == "__main__":
    main()
