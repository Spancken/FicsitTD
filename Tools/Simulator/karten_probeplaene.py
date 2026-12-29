"""Probelaeufe fuer das Kartenmodell (28.12.2026): andere Bauplaene als Karte-Mess-*, Stufe Hart, hoeheres Gegnerleben.

  python karten_probeplaene.py        Plaene Tests/Plaene/Karte-Probe-<Karte>.json, Paket Karten-Probe, Vorhersage karten_probe_vorhersage.json

Das Modell ist an Karte-Mess-* eingestellt; diese Laeufe pruefen es an Daten, die es nicht kennt. Nach der Vorhersage das Modell nicht mehr
aendern, dann mit karten_nachspiel.py --plan Karte-Probe- vergleichen. Das Gegnerleben steckt im Plan (Balance Stufen.Hart.GegnerLP), die
Kartendatei bleibt unveraendert."""
import collections
import concurrent.futures as cf
import json
import os
import statistics

import karten_messplaene as mp
import sim_karten as sk

LP = {"Spirale": 2.25, "Serpentine": 2.5}
GESEHEN = {222}   # Bauplan der Messlaeufe
mp.STUFE = "Hart"   # gilt auch in den Arbeitsprozessen, weil sie dieses Modul laden


def rechne(auftrag):
    karte, nr, was = auftrag
    D = sk.daten()
    D["karten"][karte].d["lpFaktor"] = LP[karte]
    if was is None:
        return mp.kandidat((karte, nr))
    plan, saat = was
    return mp.nachspielen((karte, D["liste"][nr], plan, saat))


def main():
    D = sk.daten()
    breit = [i for i, s in enumerate(D["liste"]) if s["Linie"] == "Breit" and i not in GESEHEN]
    vorhersage, namen = {}, []
    with cf.ProcessPoolExecutor(20) as ex:
        for karte in LP:
            eigen = D["karten"][karte].d["lpFaktor"]
            best = None
            for k in ex.map(rechne, [(karte, i, None) for i in breit]):
                if not k or len(k[3]) < 4:
                    continue
                e = list(ex.map(rechne, [(karte, k[1], (k[2], 100 + i)) for i in range(12)]))
                verlust = statistics.mean(sum(x[0] for x in v) for _, v in e)
                print(karte, k[1], dict(k[3]), f"Bodenschaden {verlust:.0f} %", flush=True)
                if best is None or abs(verlust - 200) < best[0]:
                    best = (abs(verlust - 200), k)
            _, nr, plan, zahl = best[1]
            e = list(ex.map(rechne, [(karte, nr, (plan, 500 + i)) for i in range(40)]))
            K = D["karten"][karte]
            vorhersage[karte] = {"Nr": nr, "Haelt": sum(f > 50 for f, _ in e) / len(e), "Tuerme": dict(zahl), "LP": LP[karte],
                                 **{n: [round(statistics.mean(v[w][i] for _, v in e), 2) for w in range(50)] for n, i in (("Boden", 0), ("Flieger", 1), ("Dauer_s", 3))}}
            b = [sum(x[0] + x[1] for x in v) for _, v in e]
            print("  ", karte, "Nr", nr, dict(zahl), "Summe Kernschaden je Zehnerblock:",
                  [round(sum(vorhersage[karte]["Boden"][i:i + 10]) + sum(vorhersage[karte]["Flieger"][i:i + 10])) for i in range(0, 50, 10)],
                  f"gesamt {min(b):.0f}-{max(b):.0f}, haelt {vorhersage[karte]['Haelt']:.0%}", flush=True)
            p = mp.spielplan(K, plan, f"28.12.2026 (Fahrplan-0.15 K10): Probelauf {karte} auf Hart, Gegnerleben x{LP[karte]:g} (im Plan ueber Stufen.Hart.GegnerLP), Bauplan Nr. {nr}.")
            text = json.dumps(p, ensure_ascii=False).replace("Karte-Mess-", "Karte-Probe-").replace("karten_messplaene.py", "karten_probeplaene.py")
            zwei = lambda x: f"x{int(x * 100 + 1e-6) / 100:.2f}"
            text = text.replace(zwei(1.25 * eigen), zwei(1.4 * LP[karte])).replace(f"(x{1.25 * eigen:g})", f"(x{1.4 * LP[karte]:g})")
            p = json.loads(text)
            for s in p["Schritte"]:
                if "Test.KernMesslauf" in s.get("balance", {}):
                    s["balance"]["Stufen.Hart.GegnerLP"] = round(1.4 * LP[karte] / eigen, 6)
            p["Schritte"].append({"balance": {"Stufen.Hart.GegnerLP": 1.4}, "text": "Standardwert zurueck"})
            json.dump(p, open(os.path.join(mp.TESTS, "Plaene", p["Name"] + ".json"), "w", encoding="utf-8"), ensure_ascii=False, indent=2)
            namen.append(p["Name"])
    json.dump(vorhersage, open(os.path.join(mp.HIER, "karten_probe_vorhersage.json"), "w", encoding="utf-8"), ensure_ascii=False, indent=1)
    json.dump({"Name": "Karten-Probe", "_Hinweis": "28.12.2026 (Fahrplan-0.15 K10): unabhaengige Probe des Kartenmodells (karten_probeplaene.py).", "Plaene": namen},
              open(os.path.join(mp.TESTS, "Pakete", "Karten-Probe.json"), "w", encoding="utf-8"), ensure_ascii=False, indent=2)
    print(namen)


if __name__ == "__main__":
    main()
