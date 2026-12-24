"""Spielmessungen für Eichung und Abgleich - eine Quelle für alle Simulator-Werkzeuge (24.11.2026).

Vorher filterte jedes Eichwerkzeug (verlust_fit, verlust_fit_013, kalibriere, p12_fit, balance_kreislauf) selbst.
Hier stehen die Regeln einmal:
  - Welle gültig: Q > 0,01, mindestens ein Turm, Fabrik-Takt >= 0,95 (sonst Zeitraffer zu hoch), Munitionsmangel <= 1 s.
  - abgeschnitten: der Kern fiel in der Welle (Kern_Proz <= 0,5). Für die Fallwelle zählt sie, für die Verlustkurve nicht,
    weil der Verlust dann nur der Rest des Kerns ist.
  - Lauf: aufeinanderfolgende Zeilen desselben Plans mit steigender Welle.
  - Kernschaden je Gegnerart: Logzeilen "Kernschaden Welle N: ..." (seit 24.11.2026, TDWaveSubsystem.cpp).

  python messungen.py [--ab "2026-11-24 06:00"]    Übersicht der Läufe
"""
import argparse
import csv
import glob
import json
import os
import re

HIER = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HIER))
SAVED = os.path.join(os.environ.get("LOCALAPPDATA", ""), "FactoryGame", "Saved")
METRIKEN = os.path.join(SAVED, "FicsitTD", "Metriken.csv")
# 18.12.2026 (Abgleich, Klasse 2): Zusammensetzung jeder Welle beim Start (TDWaveSubsystem), damit das Modell die gespielten Wellen
# nachspielt statt zufälliger. Die Wellen sind je Kernort fest - ein Vergleich mit dem Median über Zufallswellen mischte den
# Unterschied der Zusammensetzung in den Modellfehler (W29: Spiel 81641 LP, Modell im Mittel 61433).
WELLENPLAENE = os.path.join(SAVED, "FicsitTD", "Wellenplaene.csv")
LOGS = os.path.join(SAVED, "Logs")
PLAENE = os.path.join(REPO, "Tests", "Plaene")
STUFEN = {0: "Erkundung", 1: "Normal", 2: "Hart", 3: "Albtraum"}
# Pläne mit festem Ausbau, die das Modell nachspielen kann
FESTE_PLAENE = ("Strat-", "P12-K")

# 14.12.2026: Balance-Stände. Ein Spiellauf vor "bis" lief mit diesen Standardwerten von TDBalance.cpp (statt der heutigen).
# Abgleich und Eichung spielen ihn damit nach. Neue Zeile oben anhängen, wenn sich Standardwerte ändern, die das Modell rechnet;
# "bis" = Zeit, ab der das neu gebaute Mod im Spiel lag (Zeitstempel der installierten DLL). Jede Zeile nennt alle Werte, die von heute abweichen.
_OHNE_EINSATZFAKTOR = {"Einsatz.Normal.LPFaktor": 1.0, "Einsatz.Hart.LPFaktor": 1.0, "Einsatz.Albtraum.LPFaktor": 1.0}   # bis 24.12.2026 gab es Einsatz.<Stufe>.LPFaktor nicht
BALANCE_STAENDE = [
    ("2026-12-13 16:00", {"Stufen.Normal.GegnerLP": 1.25, "Stufen.Normal.KernLP": 15000, "Wellen.LPJeWelleAb31": 1.5, "Wellen.NeueFrontAnteil": 1.0,   # vor der Einsatz-Balance 13.12.
                          "Stufen.Hart.GegnerLP": 1.25, "Stufen.Albtraum.GegnerLP": 1.35,
                          "Endlos.Hart.LPFaktor": 0.8, "Endlos.Albtraum.LPFaktor": 0.8148, **_OHNE_EINSATZFAKTOR}),
    ("2026-12-14 10:40:03", {"Stufen.Normal.GegnerLP": 1.1, "Stufen.Hart.GegnerLP": 1.25, "Stufen.Albtraum.GegnerLP": 1.35,  # vor 14.12. (Nacheichung ab W12)
                          "Endlos.Hart.LPFaktor": 0.8, "Endlos.Albtraum.LPFaktor": 0.8148, "Wellen.NeueFrontAnteil": 1.0, **_OHNE_EINSATZFAKTOR}),
    ("2026-12-17 13:17:57", {"Wellen.NeueFrontAnteil": 1.0, **_OHNE_EINSATZFAKTOR}),   # vor 17.12. (Marius: erste Welle einer neuen Front halb so viele)
    ("2026-12-24 10:50:14", dict(_OHNE_EINSATZFAKTOR)),   # vor 24.12. (Marius: Einsatz schwerer, 50/35/20 %)
]


# 17.12.2026 (Front-Messung): Stände des Prüfstands (Testaufbau). Bis 16.12. 15:45 stellte TDAutotest die Türme reihum auf den
# Ring (Rasterplätze), seitdem an den Weg der aktiven Fronten. Mit Rasterplätzen stehen frühe Türme nicht einseitig zur ersten
# Front, deshalb gilt dort kein Abschlag für später geöffnete Fronten. Werte sind Modellannahmen (strategie_annahmen), keine Balance.
# 18.12.2026 (Abgleich, Klasse 2): Bis zum Prüfstand-Fix blieb ein Rezeptwechsel ohne Wirkung, wenn schon Munition im Eingang lag
# (SetRecipe verweigert das, TDAutotest zählte trotzdem "umgestellt"). Bolzen- und Gewehrtürme bekommen beim Bau Startmunition und
# schossen den ganzen Lauf ihr Standardrezept, Aufwerten mit neuem Rezept wirkte an keinem Turm (Log: "Munition Gewehrmunition" in W27
# trotz Turbo im Plan). PruefstandRezeptwechsel 0 spielt das nach (balance_kreislauf.FesterLauf.baue).
# Dritte Spalte: nur anzeigen - Läufe dieses Stands zählen nicht für bestanden, weil das Modell den Aufbau nicht nachbilden kann
# (Rasterplätze, Marius 17.12.). Den alten Rezeptwechsel bildet es genau nach, diese Läufe zählen.
PRUEFSTAND_STAENDE = [
    ("2026-12-16 15:45", {"DurchbruchAltFront": 1.0, "PruefstandRezeptwechsel": 0}, True),   # Rasterplätze
    # Rezeptwechsel ohne Wirkung (bis zur installierten DLL mit Fix). 18.12.2026 (Marius: breite Messbasis): nur anzeigen, das Modell
    # spielt diese Läufe nur näherungsweise nach (Zufallswellen, Munition aus dem Log); gewertet und geeicht wird ab dem Fix.
    ("2026-12-18 07:52:26", {"PruefstandRezeptwechsel": 0}, True),
]


def pruefstand_stand(start):
    """(Nummer, Annahmen-Abweichungen) des Prüfstands, mit dem ein Lauf ab 'start' gespielt wurde; Nummer len(PRUEFSTAND_STAENDE) = heute, {}"""
    for i, (bis, werte, _) in enumerate(PRUEFSTAND_STAENDE):
        if start < bis:
            return i, dict(werte)
    return len(PRUEFSTAND_STAENDE), {}


def pruefstand_nur_anzeigen(nr):
    """Läufe des Prüfstand-Stands nr zählen im Abgleich nicht für bestanden (dritte Spalte von PRUEFSTAND_STAENDE)"""
    return nr < len(PRUEFSTAND_STAENDE) and PRUEFSTAND_STAENDE[nr][2]


def balance_stand(start):
    """(Nummer, Abweichungen) des Balance-Stands, mit dem ein Lauf ab 'start' gespielt wurde; Nummer len(BALANCE_STAENDE) = heute, {}"""
    for i, (bis, werte) in enumerate(BALANCE_STAENDE):
        if start < bis:
            return i, dict(werte)
    return len(BALANCE_STAENDE), {}


def _zahl(x, std=0.0):
    try:
        return float(x)
    except (TypeError, ValueError):
        return std


# 19.12.2026: Zeitfenster (von, bis, Grund) mit Experiment-Läufen, die nicht in Eichung und Abgleich gehören (lokale Zeit wie
# Metriken.csv, bis "" = offen). Ein Experiment, das Marius annimmt, wird zum Balance- oder Prüfstand-Stand und fliegt hier raus.
EXPERIMENTE = [
    # 20.12.2026: Marius hat den Stinger-Spawn-Fix (Wellen.SpawnKapselLuft 0,5, B16) angenommen. Das Fenster ab 19.12. 08:49 entfällt.
    # Kein eigener Balance- oder Prüfstand-Stand: Das Modell rechnet den Spawnpunkt nicht, ein Stand würde die Messgruppen nur teilen.
    # Läufe davor hatten den Fix aus (Balance.json SpawnKapselLuft 0 bzw. vor dem Fix), danach an; beide zählen gleich.
]


def im_experiment(zeit):
    """Grund, wenn eine Welle (lokale Zeit) in ein Experiment-Fenster fällt, sonst """""
    for von, bis, grund in EXPERIMENTE:
        if zeit >= von and (not bis or zeit < bis):
            return grund
    return ""


def lade_wellen(ab="", plaene=FESTE_PLAENE, pfad=METRIKEN):
    """Alle Wellen ab Zeitpunkt `ab` (lokale Zeit wie in Metriken.csv) der Pläne mit diesen Anfängen, ohne Experiment-Fenster"""
    aus = []
    if not os.path.exists(pfad):
        return aus
    for r in csv.DictReader(open(pfad, encoding="utf-8"), delimiter=";"):
        if r.get("Zeit", "") < ab or not r.get("Plan", "").startswith(plaene) or im_experiment(r.get("Zeit", "")):
            continue
        try:
            w = dict(zeit=r["Zeit"], plan=r["Plan"], stufe=int(r["Stufe"]), welle=int(r["Welle"]), gegner=int(r["Gegner"]),
                     elite=int(r["Elite"] or 0), lp=_zahl(r["LP"]), ehp=_zahl(r["EHP"]), k=_zahl(r["K_DPS"]), tuerme=int(r["Tuerme"] or 0),
                     q=_zahl(r["Q"]), dauer=_zahl(r["Dauer_s"]), verlust=_zahl(r["Kernverlust_Proz"]), kern=_zahl(r["Kern_Proz"]),
                     uptime=_zahl(r["Uptime_Proz"]), hungrig=_zahl(r["Hungrig_s"]), takt=_zahl(r.get("FabrikTakt_Anteil"), 1.0))
        except (KeyError, ValueError):
            continue
        # 17.12.2026 (Konzept Balance ohne Dauertest): Messplaene (*-Mess, Test.KernMesslauf) - der Kern faellt nicht, der Verlust
        # ist der volle Schaden nach dem Schild. Kern 1 LP (<= 0,5 %) heisst dort "waere gefallen", die Welle ist nicht abgeschnitten.
        w["messlauf"] = w["plan"].endswith("-Mess")
        w["abgeschnitten"] = w["kern"] <= 0.5 and not w["messlauf"]
        grund = ("kein Druck" if w["q"] <= 0.01 else "keine Türme" if w["tuerme"] <= 0 else
                 "Fabrik-Takt" if w["takt"] < 0.95 else "Munitionsmangel" if w["hungrig"] > 1 else "")
        w["gueltig"], w["grund"] = not grund, grund
        aus.append(w)
    return aus


def lade_wellenplaene(pfad=WELLENPLAENE):
    """Wellenplaene.csv -> {(Plan, Welle): [(Zeit, [(Name, LP)], Elite)]}; Spalte Gegner: "Hog=53x20,133x2|Stinger=..." (LP x Anzahl)"""
    aus = {}
    if not os.path.exists(pfad):
        return aus
    for r in csv.DictReader(open(pfad, encoding="utf-8"), delimiter=";"):
        try:
            gegner = []
            for teil in filter(None, (r["Gegner"] or "").split("|")):
                name, lps = teil.split("=", 1)
                for x in filter(None, lps.split(",")):
                    lp, anz = x.split("x")
                    gegner += [(name, float(lp))] * int(anz)
            aus.setdefault((r["Plan"], int(r["Welle"])), []).append((r["Zeit"], gegner, int(r["Elite"] or 0)))
        except (KeyError, ValueError):
            continue
    return aus


def wellenplan_des_laufs(l, plaene):
    """{Welle: (Gegner, Elite)} wie gespielt: je Welle die letzte Startzeile vor ihrem Ende und nach dem Ende der Welle davor.
    None, wenn eine Welle fehlt (Läufe vor dem 18.12.2026)."""
    aus, vorher = {}, None
    for w in l["wellen"]:
        kand = [x for x in plaene.get((l["plan"], w["welle"]), []) if x[0] <= w["zeit"] and (vorher is None or x[0] >= vorher)]
        if not kand:
            return None
        _, gegner, elite = max(kand, key=lambda x: x[0])
        aus[w["welle"]] = (gegner, elite)
        vorher = w["zeit"]
    return aus


def wellenplan_kennung(plan):
    """kurze Kennung eines Wellenplans (gleiche Kennung = gleiche Wellen), None ohne Plan"""
    if not plan:
        return None
    import hashlib
    return hashlib.md5(repr(sorted((n, sorted(g), e) for n, (g, e) in plan.items())).encode()).hexdigest()[:8]


_UNGEPRUEFT = re.compile(r"^\[(\d{4})\.(\d\d)\.(\d\d)-(\d\d)\.(\d\d)\.(\d\d)[^\]]*\].*Welle (\d+) startet mit ungeprueften Fronten")
_ungeprueft_cache = {}


def ungepruefte_starts(logs=None):
    """19.12.2026: Logzeilen 'Welle N startet mit ungeprueften Fronten' -> {Welle: [Startzeit lokal 'JJJJ-MM-TT hh:mm:ss']}.
    Die Logs zählen in UTC, Metriken.csv in Ortszeit."""
    import datetime
    pfade = sorted(logs or glob.glob(os.path.join(LOGS, "FactoryGame*.log")), key=os.path.getmtime)
    schl = tuple((q, os.path.getmtime(q)) for q in pfade)
    if schl in _ungeprueft_cache:
        return _ungeprueft_cache[schl]
    aus = {}
    for q in pfade:
        for zeile in open(q, encoding="utf-8", errors="replace"):
            if "ungeprueften Fronten" not in zeile:
                continue
            m = _UNGEPRUEFT.match(zeile.strip())
            if m:
                j, mo, t, h, mi, sek, welle = (int(x) for x in m.groups())
                ort = datetime.datetime(j, mo, t, h, mi, sek, tzinfo=datetime.timezone.utc).astimezone()
                aus.setdefault(welle, []).append(ort.strftime("%Y-%m-%d %H:%M:%S"))
    _ungeprueft_cache[schl] = aus
    return aus


# 20.12.2026: Wellendauer, ab der eine Welle als hängend gilt (normal bis etwa 220 s, späte MonoTesla-Wellen mit Mantas)
WELLE_HAENGT_S = 600


def laeufe(wellen, starts=None):
    """Wellen in Läufe gruppieren: neuer Lauf bei anderem Plan oder nicht steigender Welle.
    19.12.2026 (Mess-Basis, Gewehr-Flamme-Mess: ein Turm schloss ab W21 den letzten Weg, alle Fronten ungeprüft, 178 Nachzügler
    versetzt): ein Lauf endet für Eichung und Abgleich vor der ersten Welle, die mit ungeprüften Fronten startete - dort spielte
    der Prüfstand nicht wie ein guter Spieler. starts: ungepruefte_starts() (Standard: aus den Spiel-Logs)."""
    aus = []
    for w in wellen:
        if not aus or aus[-1]["plan"] != w["plan"] or w["welle"] <= aus[-1]["wellen"][-1]["welle"]:
            aus.append({"plan": w["plan"], "stufe": w["stufe"], "start": w["zeit"], "wellen": []})
        aus[-1]["wellen"].append(w)
    starts = ungepruefte_starts() if starts is None else starts
    for l in aus:
        vorher = None
        for i, w in enumerate(l["wellen"]):
            if any(z <= w["zeit"] and (vorher is None or z >= vorher) for z in starts.get(w["welle"], [])):
                l["abgeschnitten_ab"] = w["welle"]
                l["wellen"] = l["wellen"][:i]
                break
            vorher = w["zeit"]
    # 20.12.2026 (Nobelisk-Mess 19.12. 09:18, W1 1914 s und 191 % Kernverlust): eine Welle, die weit länger lief als jede normale,
    # hing - dort stand ein Hog 14 m vor dem Kern und kein Turm sah ihn ("Sicht verdeckt durch BP_ItemPickup_Spawnable_C", liegende
    # Beute). Wie bei ungeprüften Fronten endet der Lauf für Eichung und Abgleich vor dieser Welle.
    for l in aus:
        for i, w in enumerate(l["wellen"]):
            if w["dauer"] > WELLE_HAENGT_S:
                l["abgeschnitten_ab"] = min(l.get("abgeschnitten_ab", w["welle"]), w["welle"])
                l["haengt_ab"] = w["welle"]
                l["wellen"] = l["wellen"][:i]
                break
    aus = [l for l in aus if l["wellen"]]
    for l in aus:
        letzte = l["wellen"][-1]
        l["gefallen"] = letzte["abgeschnitten"]
        l["fallwelle"] = letzte["welle"] if letzte["abgeschnitten"] else None
    return aus


_KS = re.compile(r"^\[(\d{4})\.(\d\d)\.(\d\d)-(\d\d)\.(\d\d)\.(\d\d)[^\]]*\].*Kernschaden Welle (\d+): (.*)$")
_TEIL = re.compile(r"(\S+) (\d+) LP von (\d+) Gegnern \((\d+) Treffer\)")


def kernschaden(logs=None):
    """Logzeilen 'Kernschaden Welle N' -> Liste (Zeit UTC 'JJJJ-MM-TT hh:mm:ss', Welle, {Art: (LP, Gegner, Treffer)})"""
    aus = []
    for p in sorted(logs or glob.glob(os.path.join(LOGS, "FactoryGame*.log")), key=os.path.getmtime):
        for zeile in open(p, encoding="utf-8", errors="replace"):
            m = _KS.match(zeile.strip())
            if m:
                j, mo, t, h, mi, s, welle, rest = m.groups()
                arten = {a: (float(lp), int(g), int(tr)) for a, lp, g, tr in _TEIL.findall(rest)}
                aus.append((f"{j}-{mo}-{t} {h}:{mi}:{s}", int(welle), arten))
    return aus


# 21.12.2026 (Konzept Modell Mono-Linien, Marius: "Ja, A umsetzen"): Kernschaden je Gegnergruppe dauerhaft sichern. Das Spiel behält
# nur rund 10 Logs; das Archiv sammelt die Zeilen "Kernschaden Welle N" aus allen noch vorhandenen Logs (Spiel-Logs und Kopien unter
# E:\Modding\Logs) und wächst mit jedem Aufruf. Zeit in Ortszeit wie Metriken.csv.
KERNSCHADEN_ARCHIV = os.path.join(SAVED, "FicsitTD", "Kernschaden.csv")
LOG_KOPIEN = r"E:\Modding\Logs"
GRUPPEN = ("Nah", "Spitter", "Stinger", "Flieger")


def kern_gruppe(art):
    """Familie aus der Kernschaden-Zeile (UTDWaveSubsystem::OptikFamilie) -> Gruppe des Modells (wellen_potenzial_teile)"""
    if "Spitter" in art:
        return "Spitter"
    if "Stinger" in art:
        return "Stinger"
    if art in ("Manta", "Vogel") or "Flieger" in art or "Bird" in art:
        return "Flieger"
    return "Nah"


def sichere_kernschaden(logs=None, pfad=KERNSCHADEN_ARCHIV):
    """Kernschaden-Zeilen aller vorhandenen Logs ins Archiv übernehmen. Rückgabe {(Zeit lokal, Welle): {Gruppe: LP}}"""
    import datetime
    archiv = {}
    if os.path.exists(pfad):
        for r in csv.DictReader(open(pfad, encoding="utf-8"), delimiter=";"):
            archiv[(r["Zeit"], int(r["Welle"]))] = {g: float(r[g]) for g in GRUPPEN}
    if logs is None:
        logs = glob.glob(os.path.join(LOGS, "FactoryGame*.log")) + glob.glob(os.path.join(LOG_KOPIEN, "*FactoryGame*.log"))
    neu = 0
    for zeit_utc, welle, arten in kernschaden(logs):
        ort = datetime.datetime.strptime(zeit_utc, "%Y-%m-%d %H:%M:%S").replace(tzinfo=datetime.timezone.utc).astimezone()
        schl = (ort.strftime("%Y-%m-%d %H:%M:%S"), welle)
        if schl in archiv:
            continue
        g = {x: 0.0 for x in GRUPPEN}
        for art, (lp, _, _) in arten.items():
            g[kern_gruppe(art)] += lp
        archiv[schl] = g
        neu += 1
    if neu:
        os.makedirs(os.path.dirname(pfad), exist_ok=True)
        with open(pfad, "w", encoding="utf-8", newline="") as f:
            w = csv.writer(f, delimiter=";")
            w.writerow(("Zeit", "Welle") + GRUPPEN)
            for (zeit, welle), g in sorted(archiv.items()):
                w.writerow((zeit, welle) + tuple(round(g[x], 1) for x in GRUPPEN))
    return archiv


def kernschaden_der_welle(w, archiv, spanne_s=20):
    """{Gruppe: LP} der Kernschaden-Zeile, die zur Metrik-Zeile w gehört (gleiche Welle, Zeit höchstens spanne_s auseinander), sonst None.
    Die Zeile entsteht im selben Aufruf wie die Metrik (TDWaveSubsystem, Wellenende)."""
    import datetime
    t = datetime.datetime.strptime(w["zeit"], "%Y-%m-%d %H:%M:%S")
    best = None
    for d in range(-spanne_s, spanne_s + 1):
        z = (t + datetime.timedelta(seconds=d)).strftime("%Y-%m-%d %H:%M:%S")
        if (z, w["welle"]) in archiv and (best is None or abs(d) < best[0]):
            best = (abs(d), archiv[(z, w["welle"])])
    return best[1] if best else None


# 21.12.2026 (Konzept Modell Kernzone, Marius: "Ja, umsetzen"): dazu die Zeilen "Fronten Welle N" (Gegner, am Kern, Kernschaden je
# Front; Eichziel der Ankunft) und je Turmart die Zusammenfassung der "Bilanz Welle N"-Zeilen (Uptime, Treffer je Schuss, Wirkung je
# Nenn-DPS; Startwerte der Wirkung im Anmarsch und am Kern). Gleiche Zeitregel wie das Kernschaden-Archiv.
FRONTEN_ARCHIV = os.path.join(SAVED, "FicsitTD", "Fronten.csv")
TURMBILANZ_ARCHIV = os.path.join(SAVED, "FicsitTD", "Turmbilanz.csv")
_ZEIT = r"^\[(\d{4})\.(\d\d)\.(\d\d)-(\d\d)\.(\d\d)\.(\d\d):\d+\]\[\s*\d+\]LogFicsitTD: "
_FR = re.compile(_ZEIT + r"Fronten Welle (\d+): (.*)")
_FR1 = re.compile(r"Front (\d+) [^:]+: (\d+) Gegner, (\d+) am Kern, Kernschaden (\d+) LP, Turmschaden (\d+)")
_BI = re.compile(_ZEIT + r"Bilanz Welle (\d+): (\S+) \[.*?: (\d+) Schuss, (\d+) Treffer, \d+ Schaden, ([\d.]+) Schaden/s .*?Nenn ([\d.]+) DPS, Uptime (\d+) %")


def _ortszeit(j, mo, t, h, mi, s):
    import datetime
    u = datetime.datetime(int(j), int(mo), int(t), int(h), int(mi), int(s), tzinfo=datetime.timezone.utc)
    return u.astimezone().strftime("%Y-%m-%d %H:%M:%S")


def sichere_fronten(logs=None):
    """Fronten- und Turmbilanz-Zeilen aller vorhandenen Logs ins Archiv. Rückgabe (fronten, turmbilanz):
    fronten {(Zeit lokal, Welle): [(Gegner, am Kern, Kernschaden LP) je Front]},
    turmbilanz {(Zeit lokal, Welle): {Typ: (Türme, Uptime %, Treffer je Schuss, Wirkung je Nenn-DPS)}}"""
    fronten, bilanz = {}, {}
    if os.path.exists(FRONTEN_ARCHIV):
        for r in csv.DictReader(open(FRONTEN_ARCHIV, encoding="utf-8"), delimiter=";"):
            fronten.setdefault((r["Zeit"], int(r["Welle"])), {})[int(r["Front"])] = (int(r["Gegner"]), int(r["AmKern"]), float(r["Kernschaden"]))
    if os.path.exists(TURMBILANZ_ARCHIV):
        for r in csv.DictReader(open(TURMBILANZ_ARCHIV, encoding="utf-8"), delimiter=";"):
            bilanz.setdefault((r["Zeit"], int(r["Welle"])), {})[r["Typ"]] = (int(r["Tuerme"]), float(r["Uptime"]), float(r["TrefferJeSchuss"]), float(r["WirkungJeNenn"]))
    alt_f, alt_b = set(fronten), set(bilanz)
    if logs is None:
        logs = glob.glob(os.path.join(LOGS, "FactoryGame*.log")) + glob.glob(os.path.join(LOG_KOPIEN, "*FactoryGame*.log"))
    for p in logs:
        roh = {}   # Bilanz-Zeilen einer Welle stehen vor der Fronten-Zeile mit gleicher Zeit (Wellenende)
        for zeile in open(p, encoding="utf-8", errors="replace"):
            m = _BI.match(zeile)
            if m:
                zeit, welle = _ortszeit(*m.groups()[:6]), int(m.group(7))
                typ, schuss, treffer, sps, nenn, up = m.groups()[7:]
                a = roh.setdefault((zeit, welle), {}).setdefault(typ, [0, 0.0, 0, 0, 0.0, 0.0])
                a[0] += 1; a[1] += float(up); a[2] += int(schuss); a[3] += int(treffer); a[4] += float(sps); a[5] += float(nenn)
                continue
            m = _FR.match(zeile)
            if m:
                zeit, welle = _ortszeit(*m.groups()[:6]), int(m.group(7))
                if (zeit, welle) not in alt_f:
                    fronten[(zeit, welle)] = {int(n): (int(g), int(k), float(ks)) for n, g, k, ks, _ in _FR1.findall(m.group(8))}
        for schl, typen in roh.items():
            if schl not in alt_b:
                bilanz[schl] = {t: (a[0], a[1] / a[0], a[3] / max(1, a[2]), a[4] / max(0.1, a[5])) for t, a in typen.items()}
    if set(fronten) != alt_f:
        os.makedirs(os.path.dirname(FRONTEN_ARCHIV), exist_ok=True)
        with open(FRONTEN_ARCHIV, "w", encoding="utf-8", newline="") as f:
            w = csv.writer(f, delimiter=";")
            w.writerow(("Zeit", "Welle", "Front", "Gegner", "AmKern", "Kernschaden"))
            for (zeit, welle), fr in sorted(fronten.items()):
                for n, (g, k, ks) in sorted(fr.items()):
                    w.writerow((zeit, welle, n, g, k, round(ks, 1)))
    if set(bilanz) != alt_b:
        with open(TURMBILANZ_ARCHIV, "w", encoding="utf-8", newline="") as f:
            w = csv.writer(f, delimiter=";")
            w.writerow(("Zeit", "Welle", "Typ", "Tuerme", "Uptime", "TrefferJeSchuss", "WirkungJeNenn"))
            for (zeit, welle), typen in sorted(bilanz.items()):
                for t, (n, up, tps, rel) in sorted(typen.items()):
                    w.writerow((zeit, welle, t, n, round(up, 1), round(tps, 3), round(rel, 4)))
    fronten = {k: [v[n] for n in sorted(v)] for k, v in fronten.items()}
    return fronten, bilanz


def archiv_der_welle(w, archiv, spanne_s=20):
    """Eintrag eines Archivs {(Zeit lokal, Welle): ...} zur Metrik-Zeile w (gleiche Welle, Zeit höchstens spanne_s auseinander)"""
    return kernschaden_der_welle(w, archiv, spanne_s)


def plan_ausbau(name):
    """Ausbau und Forschung eines Testplans wie in den Plänen geschrieben: {Abschnitt: [(Typ, Anzahl, Level, Rezept)]}.
    Abschnitt = letzte gespielte Welle vor dem Schritt (0 = vor Welle 1). Anzahl 0 = vorhandene Türme aufwerten.
    Dazu Balance-Overrides des Plans (Schritt "balance") und die höchste Welle."""
    p = os.path.join(PLAENE, name + ".json")
    if not os.path.exists(p):
        return None
    plan = json.load(open(p, encoding="utf-8-sig"))
    ausbau, forschung, balance, ab, bis = {}, {}, {}, 0, 0
    fabrik_typ = {"Bolzen": ("Bolzenturm", "Recipe_TD_Shoot_SpikedRebar"), "Gewehr": ("Gewehrturm", "Recipe_TD_Gun_Standard"),
                  "Nobelisk": ("Nobelisk-Werfer", "Recipe_TD_Nobelisk_Explosive"), "Tesla": ("Teslaspule", "Recipe_TD_Tesla_Discharge"),
                  "Flamme": ("Flammenwerfer", "Recipe_TD_Flame_Fuel")}
    for s in plan.get("Schritte", []):
        if not isinstance(s, dict):
            continue
        if "wellenlauf" in s:
            ab = bis = int(s["wellenlauf"])
        elif "baue" in s:
            ausbau.setdefault(ab, []).append((s["baue"], int(s.get("anzahl", 1)), int(s.get("level", 1)), s.get("rezept", "")))
        elif "aufwerten" in s:
            ausbau.setdefault(ab, []).append((s["aufwerten"], 0, int(s.get("level", 1)), s.get("rezept", "")))
        elif "fabrik" in s and s["fabrik"] in fabrik_typ:
            typ, rez = fabrik_typ[s["fabrik"]]
            ausbau.setdefault(ab, []).append((typ, int(s.get("tuerme", 1)), int(s.get("level", 1)), rez))
        elif "erforsche" in s:
            forschung.setdefault(ab, []).append(s["erforsche"])
        elif "balance" in s and ab == 0:
            balance.update(s["balance"])
    return {"ausbau": ausbau, "forschung": forschung, "balance": balance, "bis": bis}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ab", default="")
    ap.add_argument("--sichern", action="store_true", help="nur Kernschaden-Zeilen der Logs ins Archiv übernehmen (Teste-Mod.ps1, 21.12.2026)")
    a = ap.parse_args()
    if a.sichern:
        print(f"Kernschaden-Archiv: {len(sichere_kernschaden())} Wellen ({KERNSCHADEN_ARCHIV})")
        fr, bi = sichere_fronten()
        print(f"Fronten-Archiv: {len(fr)} Wellen, Turmbilanz: {len(bi)} Wellen")
        return
    ls = laeufe(lade_wellen(a.ab))
    for l in ls:
        g = sum(w["gueltig"] for w in l["wellen"])
        print(f"{l['start']} {l['plan']:<28} {STUFEN.get(l['stufe'], '?'):<9} Wellen {len(l['wellen']):2} (gültig {g:2}), "
              + (f"gefallen in W{l['fallwelle']}" if l["gefallen"] else f"bis W{l['wellen'][-1]['welle']} überstanden"))
    print(f"{len(ls)} Läufe; Kernschaden-Zeilen im Log: {len(kernschaden())}")


if __name__ == "__main__":
    main()
