"""Kampfmodell fuer den Karten-Modus (28.12.2026, Fahrplan-0.15 K10).

Auf einer Karte laufen die Gegner einen festen Weg entlang (8-m-Spur), die Tuerme stehen auf Plaetzen am Weg. Ob eine Welle den Kern
erreicht, haengt daran, wie viele Meter Weg im Feuer liegen - die Durchbruch-Kurve von Einsatz und Endlos (Q, Turmzahl) kennt das nicht.
Deshalb wird hier jede Welle in Zeitschritten nachgespielt: Gegner mit Tempo und Leben auf dem Weg, Tuerme mit Ort, Reichweite, Takt,
Flugzeit und Flaeche, Zielwahl "naechster Gegner" wie ATDTurretBase::SucheZiel. Geprueft gegen die Prueflaeufe Karte-Pruefstand-* und
Karte-Flieger (pruefe_kartenkampf.py): Dauer der Welle, naechste Annaeherung an den Kern, Wirkung je Turmart.

Kernschaden: geeicht am 28.12. an je einem Messlauf W1-50 auf allen drei Karten (karten_nachspiel.py). Danach unveraendert an zwei
Probelaeufen auf Hart geprueft (karten_probeplaene.py): Fallwelle auf ein bis zwei Wellen genau. Einzelne Wellen weichen stark ab.
"""
import json
import math
import os

import numpy as np

import simulator as sim
import strategien as st

ZELLE = 8.0
KARTEN = ("Serpentine", "Gabelung", "Spirale")
ORDNER = os.path.join(st.REPO, "Karten")
# Turm auf dem Block: Blockhoehe Karte.GrabenTiefe 5 m + Drehpunkt rund 3 m, Gegnermitte rund 1 m ueber dem Weg
TURMHOEHE = 7.0
REICHWEITE = {"Bolzenturm": 45.0, "Gewehrturm": 42.0, "Flammenwerfer": 20.0, "Teslaspule": 30.0, "Nobelisk-Werfer": 60.0}
# Kapselradien im Spiel (Logs Karte-Mess-* 28.12.: "Kapsel r 55", Hirn "Radius 155"); Spitter geschaetzt
KAPSEL = {"NuclearHog": 1.8, "AlphaHog": 1.25, "StingerElite": 1.8, "Johnny": 0.55, "SpitterAlpha": 1.3, "Hog": 0.55, "Spitter": 1.0,
          "Stinger": 0.84, "StingerKlein": 0.6, "Sonstige": 1.3}
KAPSEL_KLASSE = {"CliffHog": 1.55}   # zaehlt sonst zur Familie Hog
# Stellschrauben des Modells, geeicht in pruefe_kartenkampf.py (Wirkung je Turmart, Dauer)
WERTE = {"Bolzentempo": 60.0, "NobeliskFaktor": 1.0, "FlammeFaktor": 1.0, "TeslaFaktor": 1.0, "BolzenFaktor": 1.0, "GewehrFaktor": 1.0,
         "SpawnLuecke": 0.5, "Dichte": 1.1, "WolkeRadius": 1.1, "Drehen": 1, "KernPlatz": 17.0}
# 28.12.2026 (Messlaeufe Karte-Mess-*): Kombinationen und Spezialmunition wie im Mod-Code statt als Pauschale. Vorher fehlten Blitzableiter,
# Verpuffung und Hitzeriss ganz; auf der Serpentine wirkte die Teslaspule im Spiel 2- bis 3-mal so stark wie im Modell.
BLITZ_VORRAT = 8        # TDTeslaCoil.cpp TeslaBlitzVorrat
DREHT = {"Bolzenturm": 8.0, "Gewehrturm": 6.0, "Flammenwerfer": 10.0, "Nobelisk-Werfer": 80.0}   # mZielToleranz in Grad; die Teslaspule steht fest
DREHTEMPO = {"Bolzenturm": 160.0, "Gewehrturm": 220.0, "Flammenwerfer": 120.0, "Nobelisk-Werfer": 90.0}   # mTurnSpeed, Grad je s
ANLAUF = 1.35           # nach jedem Ausrichten laeuft die Produktion verzoegert an: "bereit ohne Produktion" rund 0,35 x "nicht ausgerichtet"
LINIE = 2.5             # TDBoltTurret.cpp: Durchschlag trifft bis 2,5 m neben der Schusslinie, bis 15 m hinter dem Ziel
if os.environ.get("KARTENKAMPF_WERTE"):
    WERTE.update(json.loads(os.environ["KARTENKAMPF_WERTE"]))   # nur fuer die Eichung


class Karte:
    def __init__(self, name):
        d = json.load(open(os.path.join(ORDNER, name + ".json"), encoding="utf-8-sig"))
        self.name, self.d = name, d
        z = d["zellen"]
        self.zellen = z
        ort = lambda x, y: (x * ZELLE, y * ZELLE)
        kern = [(x, y) for y, r in enumerate(z) for x, c in enumerate(r) if c == "K"]
        self.kern = np.array([sum(k[0] for k in kern) / len(kern) * ZELLE, sum(k[1] for k in kern) / len(kern) * ZELLE])
        self.plaetze = [(x, y) for y, r in enumerate(z) for x, c in enumerate(r) if c == "T"]
        self.platz_ort = np.array([ort(*p) for p in self.plaetze])
        self.wege = []
        for e in d["eingaenge"]:
            start = next((x, y) for y, r in enumerate(z) for x, c in enumerate(r) if c == e["zeichen"])
            zellen = self._weg(start)
            punkte = [np.array(ort(*p)) for p in zellen] + [self.kern]
            laenge = np.concatenate([[0.0], np.cumsum([np.hypot(*(b - a)) for a, b in zip(punkte, punkte[1:])])])
            self.wege.append({"ab": int(e["abWelle"]), "punkte": np.array(punkte), "s": laenge, "laenge": float(laenge[-1])})

    def _weg(self, start):
        z, vor, rand = self.zellen, {start: None}, [start]
        while rand:
            neu = []
            for x, y in rand:
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    p = (x + dx, y + dy)
                    if p in vor or not (0 <= p[1] < len(z) and 0 <= p[0] < len(z[p[1]])) or z[p[1]][p[0]] in "#T":
                        continue
                    vor[p] = (x, y)
                    if z[p[1]][p[0]] == "K":
                        weg = []
                        while p:
                            weg.append(p)
                            p = vor[p]
                        return weg[::-1]
                    neu.append(p)
            rand = neu
        raise ValueError(f"{self.name}: kein Weg von {start}")

    def aktiv(self, n):
        return [i for i, w in enumerate(self.wege) if n >= w["ab"]]

    def ort(self, weg, s):
        w = self.wege[weg]
        return np.stack([np.interp(s, w["s"], w["punkte"][:, 0]), np.interp(s, w["s"], w["punkte"][:, 1])], axis=-1)

    def wegmeter(self, reichweite, weg):
        """Meter Weg (ohne Spawnzellen) in Reichweite je Platz"""
        w = self.wege[weg]
        s = np.arange(3 * ZELLE, w["laenge"] - 12.5, 1.0)
        o = self.ort(weg, s)
        d2 = ((self.platz_ort[:, None, :] - o[None, :, :]) ** 2).sum(-1) + TURMHOEHE ** 2
        return (d2 < reichweite ** 2).sum(1).astype(float)

    def deckt_kern(self, reichweite, weg):
        """Wahr je Platz, wenn der Turm die Stelle trifft, an der die Gegner dieses Wegs den Kern angreifen"""
        ziel = self.ort(weg, np.array([self.wege[weg]["laenge"] - 7.5]))[0]
        return ((self.platz_ort - ziel) ** 2).sum(1) + TURMHOEHE ** 2 < (reichweite - 2.0) ** 2


def pruefstand_plaetze(karte, auftraege):
    """Plaetze wie der Selbsttest ("plaetze": true): Anzahl gleichmaessig ueber die freien Plaetze in Zellreihenfolge"""
    frei, aus = list(karte.plaetze), []
    for typ, level, anzahl in auftraege:
        for i in range(anzahl):
            # TDAutotest.cpp: Liste der freien Plaetze gilt fuer den ganzen Auftrag
            if i == 0:
                liste = list(frei)
            p = liste[min(len(liste) - 1, int((i + 0.5) * len(liste) / anzahl))]
            if p in frei:
                frei.remove(p)
                aus.append((typ, level, p))
    return aus


def simuliere(karte, tuerme, gegner, n, B, rng, kern_lp=20000.0, unverwundbar=False, dt=0.25, max_s=400.0, lp_faktor=1.0, schuss_max=None, kombos=()):
    """tuerme: Liste von dict(typ, ort (x, y), reichweite, dps, takt, treffer, art, ziele, radius, folge) aus turmdaten().
    gegner: [(Name, LP)]. Rueckgabe dict: dauer, naechste (m Luftlinie zum Kern), schaden (LP am Kern), durch (Ankoemmlinge),
    wirkung {Typ: Schaden / (Nenn-DPS x Dauer)}. kombos: freigeschaltete Kombinationen (kombos_aus()). schuss_max {Typ: Schuesse je Turm und Welle} (Munition im Prueflauf)"""
    N = len(gegner)
    reihe = rng.permutation(N)
    fam = [st.gegner_familie(gegner[i][0]) for i in reihe]
    lp = np.array([gegner[i][1] * lp_faktor for i in reihe], float)
    tempo = np.array([B.get(f"Gegner.{f}.Tempo", 7.0) for f in fam]) * (1 + rng.uniform(-1, 1, N) * B.get("Wellen.BreiteTempo", 0.12))
    schaden = np.array([B.get(f"Gegner.{f}.Schaden", 25.0) / max(0.1, B.get(f"Gegner.{f}.Takt", 1.5)) for f in fam])
    reich = np.array([B.get(f"Gegner.{f}.Reichweite", 3.5) for f in fam])
    kapsel = np.array([next((r for k, r in KAPSEL_KLASSE.items() if k in gegner[i][0]), KAPSEL.get(f, 1.3)) for i, f in zip(reihe, fam)])
    aktive = karte.aktiv(n)
    weg = np.array([aktive[i % len(aktive)] for i in range(N)])
    ziel_s = np.array([karte.wege[w]["laenge"] for w in weg]) - np.maximum(6.0, reich + 4.0)
    querversatz = np.zeros(N)
    streuung = 4.0 - np.maximum(B.get("Karte.SpawnRand", 1.5), kapsel + 0.3)
    luecke, zellen_start = WERTE["SpawnLuecke"], int(B.get("Karte.SpawnZellen", 3))
    # Resistenzen je Turmart einmal vorab
    arten = sorted({t["art"] for t in tuerme} | {"Gift", "Explosion", "Durchschlag"})
    res = {a: np.array([sim.resistenz(B, a, gegner[i][0]) for i in reihe]) for a in arten}
    T = len(tuerme)
    tort = np.array([t["ort"] for t in tuerme], float).reshape(T, 2)
    r2 = np.array([t["reichweite"] ** 2 for t in tuerme])
    bereit = rng.uniform(0, 0.5, T)
    blick = rng.uniform(-math.pi, math.pi, T)
    unausgerichtet, schuesse, treffer = np.zeros(T), np.zeros(T), np.zeros(T)
    s = np.full(N, -1.0)
    ort = np.full((N, 2), 1e6)
    da = np.zeros(N, bool)
    lebt = np.ones(N, bool)
    naechster, t, naechste = 0, 0.0, 1e9
    fluege, kern_schaden, ankunft = [], 0.0, np.zeros(N, bool)
    dran, folge_k = np.zeros(N, bool), np.zeros(N)   # am Kern angekommen, Reihenfolge
    wolken = []                                   # [Ort, Radius, Schaden je s, Rest s, naechster Takt, Turm]
    bolzen_bis, brand_bis = np.full(N, -1.0), np.full(N, -1.0)
    bolzen_dauer, brand_dauer = B.get("Kombo.Blitzableiter.Dauer", 5.0), B.get("Kombo.Hitzeriss.Dauer", 3.0)
    leiter, hitze, verpuffung = "Blitzableiter" in kombos, "Hitzeriss" in kombos, "Verpuffung" in kombos
    summe = np.zeros(T)
    schuss_rest = None if schuss_max is None else {k: schuss_max[tu["typ"]] for k, tu in enumerate(tuerme) if tu["typ"] in schuss_max}
    max_da = int(B.get("Wellen.MaxGleichzeitig", 60))
    paket = int(B.get("Wellen.NachschubPaket", 5))
    ax = {i: karte.wege[i] for i in range(len(karte.wege))}

    def treffe(k, ziele, d, art):
        """Schaden d (Feld oder Zahl) an Ziele"""
        ziele = ziele[lebt[ziele]]
        if not ziele.size:
            return
        r = res[art][ziele]
        if hitze and art in ("Kugel", "Durchschlag"):
            r = np.where(brand_bis[ziele] > t, np.maximum(r, 1.0), r)   # Hitzeriss: brennender Panzer schuetzt nicht
        if art == "Feuer":
            brand_bis[ziele] = t + brand_dauer
        w = np.minimum(lp[ziele], d * r)
        lp[ziele] -= d * r
        summe[k] += float(w.sum())
        treffer[k] += ziele.size
        lebt[ziele[lp[ziele] <= 0]] = False

    while t < max_s:
        # Nachschub: je Schritt ein Paket, hoechstens max_da lebend, nur wenn in den Spawnzellen Platz ist
        for _ in range(paket):
            if naechster >= N or int((da & lebt).sum()) >= max_da:
                break
            i = naechster
            # wie UTDWaveSubsystem::SpawneGruppe: bis zu 10 Versuche in den ersten drei Zellen hinter dem Eingang, laengs und quer gestreut,
            # Abstand der Kapseln mindestens Wellen.SpawnLuecke; ohne Platz wartet der ganze Nachschub einen Takt
            nahe = np.nonzero(da & lebt & (weg == weg[i]) & (s < 40.0))[0]
            frei = False
            for _v in range(10):
                neu_s = 8.0 * rng.integers(1, zellen_start + 1) + rng.uniform(-1, 1) * streuung[i]
                neu_q = rng.uniform(-1, 1) * streuung[i]
                if not (np.hypot(s[nahe] - neu_s, querversatz[nahe] - neu_q) < kapsel[nahe] + kapsel[i] + luecke).any():
                    frei = True
                    break
            if not frei:
                break
            querversatz[i] = neu_q
            s[i], da[i] = neu_s, True
            naechster += 1
        akt = da & lebt
        if naechster >= N and not akt.any():
            break
        s[akt] = np.minimum(s[akt] + tempo[akt] * dt, ziel_s[akt])
        for w in aktive:
            m = akt & (weg == w)
            if m.any():
                ort[m] = karte.ort(w, s[m])
                ort[m, 0] += querversatz[m]
        d_kern = np.hypot(ort[akt, 0] - karte.kern[0], ort[akt, 1] - karte.kern[1])
        if d_kern.size:
            naechste = min(naechste, float(d_kern.min()))
        # Platz am Kern (28.12., "Kern-Gegner: ... Angriff 6 Anlauf 17"): je Zugang greifen nur so viele an, wie nebeneinander passen; die
        # anderen stehen dahinter im Anlauf und bekommen weiter Feuer
        am_kern = np.zeros(N, bool)
        for w in aktive:
            da_k = np.nonzero(akt & (weg == w) & (dran | (s >= ziel_s - 0.01)))[0]
            if not da_k.size:
                continue
            neu_k = da_k[~dran[da_k]]
            dran[neu_k] = True
            folge_k[neu_k] = np.arange(neu_k.size) + folge_k.max() + 1
            da_k = da_k[np.argsort(folge_k[da_k])]
            breite = np.cumsum(2 * kapsel[da_k])
            vorn = breite <= max(WERTE["KernPlatz"], 2 * kapsel[da_k[0]])
            am_kern[da_k[vorn]] = True
            s[da_k] = ziel_s[da_k] - np.where(vorn, 0.0, np.maximum(0.0, breite - WERTE["KernPlatz"]) / 8.0 * 3.0)
        ankunft |= am_kern
        kern_schaden += float(schaden[am_kern].sum()) * dt
        if not unverwundbar and kern_schaden >= kern_lp:
            break
        # Geschosse in der Luft
        if fluege:
            rest = []
            for f_ in fluege:
                an, k, ziel, vor = f_
                if an > t:
                    rest.append(f_)
                    continue
                tu, da_lebt = tuerme[k], da & lebt
                d, art, nah = tu["treffer"], tu["art"], WERTE["Dichte"]
                if tu["typ"] == "Nobelisk-Werfer":
                    # das Geschoss wird bis zum Einschlag nachgefuehrt (TDNobeliskLauncher.cpp); ist das Ziel tot, gilt der Vorhaltepunkt
                    mitte = ort[ziel].copy() if lebt[ziel] else vor
                    for m in range(1 + tu["streu"]):
                        # Streu: jede Teilladung schlaegt bis 5 m neben der ersten ein, je Ladung voller Schaden
                        o = mitte if m == 0 else mitte + rng.uniform(-5.0, 5.0, 2)
                        z = np.nonzero(da & lebt & (((ort - o) ** 2).sum(1) <= tu["radius"] ** 2))[0]
                        if z.size:
                            treffe(k, z, d, art)
                    if tu["gas"]:
                        wolken.append([mitte, tu["radius"] / WERTE["Dichte"] * WERTE["WolkeRadius"], tu["gas"], tu["gasdauer"], t + 1.0, k])
                    continue
                zp = ort[ziel].copy()
                treffe(k, np.array([ziel]), d, art)
                bolzen_bis[ziel] = t + bolzen_dauer
                andere = np.nonzero(da_lebt)[0]
                andere = andere[andere != ziel]
                if not andere.size:
                    continue
                if tu["linie"]:
                    # Durchschlag: Gegner nahe der Schusslinie, naechste zur Muendung zuerst (raeumlich, der Turm steht hoeher)
                    von = np.array([*tort[k], TURMHOEHE])
                    r_ = np.array([*zp, 0.0]) - von
                    r_ /= np.linalg.norm(r_) or 1.0
                    ende = np.linalg.norm(np.array([*zp, 0.0]) - von) + 15.0
                    q = np.concatenate([ort[andere], np.zeros((len(andere), 1))], axis=1) - von
                    laengs = np.clip(q @ r_, 0.0, ende)
                    auf = np.nonzero(np.linalg.norm(q - laengs[:, None] * r_, axis=1) < LINIE)[0]
                    auf = auf[np.argsort(np.linalg.norm(q[auf], axis=1))]
                    for zz, f in zip(andere[auf], tu["linie"]):
                        treffe(k, np.array([zz]), d * f, art)
                d2z = ((ort[andere] - zp) ** 2).sum(1)
                if tu["flaeche"]:
                    treffe(k, andere[d2z < (tu["flaeche"][1] * nah) ** 2], tu["flaeche"][0], "Explosion")
                if tu["splitter"]:
                    anzahl, schad, rad = tu["splitter"]
                    treffe(k, andere[d2z < (rad * nah) ** 2][:anzahl], schad, art)
            fluege = rest
        for w_ in wolken:
            if w_[4] <= t:
                w_[4] += 1.0
                w_[3] -= 1.0
                treffe(w_[5], np.nonzero(da & lebt & (((ort - w_[0]) ** 2).sum(1) <= w_[1] ** 2))[0], w_[2], "Gift")
        wolken = [w_ for w_ in wolken if w_[3] > 0]
        idx = np.nonzero(da & lebt)[0]
        if idx.size and T:
            d2 = ((tort[:, None, :] - ort[None, idx, :]) ** 2).sum(-1) + TURMHOEHE ** 2
            for k, tu in enumerate(tuerme):
                toleranz = DREHT.get(tu["typ"]) if WERTE["Drehen"] else None
                if bereit[k] > t and toleranz is None:
                    continue
                reihe_k = np.where((d2[k] < r2[k]) & lebt[idx], d2[k], np.inf)
                j = int(reihe_k.argmin())
                if not np.isfinite(reihe_k[j]):
                    continue
                ziel = idx[j]
                if toleranz is not None:
                    # Kanzel dreht mit fester Geschwindigkeit zum naechsten Gegner; bis dahin steht die Produktion (BereitZumProduzieren)
                    soll = math.atan2(ort[ziel, 1] - tort[k, 1], ort[ziel, 0] - tort[k, 0])
                    ab = (soll - blick[k] + math.pi) % (2 * math.pi) - math.pi
                    schritt = math.radians(DREHTEMPO[tu["typ"]]) * dt
                    zeit = max(0.0, abs(ab) - math.radians(toleranz)) / math.radians(DREHTEMPO[tu["typ"]])
                    blick[k] += max(-schritt, min(schritt, ab))
                    if zeit > 0:
                        verlust = min(dt, zeit)
                        unausgerichtet[k] += verlust
                        bereit[k] = max(bereit[k], t - dt) + verlust * ANLAUF   # t - dt: der angebrochene Schritt zaehlt mit
                    if bereit[k] > t:
                        continue
                if schuss_rest is not None and k in schuss_rest:
                    if schuss_rest[k] <= 0:
                        continue
                    schuss_rest[k] -= 1
                bereit[k] = max(bereit[k], t - dt) + tu["takt"]
                schuesse[k] += 1
                typ, dist = tu["typ"], math.sqrt(d2[k][j])
                if typ == "Bolzenturm":
                    fluege.append((t + dist / WERTE["Bolzentempo"], k, ziel, None))
                elif typ == "Nobelisk-Werfer":
                    flug = min(3.5, max(0.8, dist / 22.0))
                    vor = karte.ort(weg[ziel], np.array([min(s[ziel] + tempo[ziel] * flug, ziel_s[ziel])]))[0]
                    fluege.append((t + flug, k, ziel, vor))
                elif typ == "Teslaspule":
                    d, akt_z, getroffen, i_, extra = tu["treffer"], ziel, set(), 0, 0
                    leitet = leiter and not tu["ueberlast"]
                    while i_ < min(tu["ziele"] + extra, BLITZ_VORRAT):
                        i_ += 1
                        getroffen.add(int(akt_z))
                        vorort = ort[akt_z].copy()
                        treffe(k, np.array([akt_z]), d, tu["art"])
                        # Feinde ist im Mod die Liste vom Beginn des Schusses, HatBolzen gilt auch fuer eben Getoetete nicht (IsAliveAndWell)
                        ka = np.array([i for i in idx if lebt[i] and int(i) not in getroffen])
                        if not ka.size:
                            break
                        dd = ((ort[ka] - vorort) ** 2).sum(1)
                        spr = tu["radius"] * WERTE["Dichte"]
                        if leitet:
                            mit = np.where(bolzen_bis[ka] > t, dd, np.inf)
                            b = int(mit.argmin())
                            if mit[b] < (spr * B.get("Kombo.Blitzableiter.Reichweite", 1.5)) ** 2:
                                akt_z, extra = ka[b], extra + 1   # ungeschwaecht und ein Sprung mehr
                                continue
                        b = int(dd.argmin())
                        if dd[b] >= spr ** 2:
                            break
                        akt_z = ka[b]
                        d *= tu["sprung"]
                elif typ == "Flammenwerfer":
                    r3 = ort[idx] - tort[k]
                    v = np.concatenate([r3, np.full((len(idx), 1), -TURMHOEHE)], axis=1)
                    v /= np.linalg.norm(v, axis=1, keepdims=True)
                    im = (v @ v[j] >= tu["cos"]) & (d2[k] < (tu["reichweite"] + 2.0) ** 2) & lebt[idx]
                    ziele_f = idx[im]
                    treffe(k, ziele_f, tu["treffer"], tu["art"])
                    if verpuffung and wolken:
                        # Verpuffung: das restliche Gas brennt auf einen Schlag, x1,5 als Explosion, 1,2-facher Radius
                        bleibt = []
                        for w_ in wolken:
                            if (((ort[ziele_f] - w_[0]) ** 2).sum(1) <= w_[1] ** 2).any():
                                z = np.nonzero(da & lebt & (((ort - w_[0]) ** 2).sum(1) <= (1.2 * w_[1]) ** 2))[0]
                                treffe(w_[5], z, w_[2] * max(w_[3], 1.0) * B.get("Kombo.Verpuffung.Faktor", 1.5), "Explosion")
                            else:
                                bleibt.append(w_)
                        wolken = bleibt
                else:
                    treffe(k, np.array([ziel]), tu["treffer"], tu["art"])
        t += dt
    wirkung = {}
    for typ in {x["typ"] for x in tuerme}:
        nenn = sum(x["dps"] for x in tuerme if x["typ"] == typ)
        wirkung[typ] = sum(summe[k] for k, x in enumerate(tuerme) if x["typ"] == typ) / (nenn * max(t, 1.0))
    return {"dauer": t, "naechste": naechste, "schaden": kern_schaden, "durch": int(ankunft.sum()), "wirkung": wirkung,
            "rest": int((lebt).sum()), "je_turm": [(x["typ"], schuesse[k], treffer[k], float(summe[k])) for k, x in enumerate(tuerme)], "unausgerichtet": {typ: float(np.mean([unausgerichtet[k] for k, x in enumerate(tuerme) if x["typ"] == typ])) / max(t, 1.0) for typ in wirkung}}


def kombos_aus(erforscht):
    """freigeschaltete Kombinationen wie TDKombo::Aktiv"""
    k = set()
    if "Teslaspule" in erforscht:
        k.add("Blitzableiter")
    if "Flammenwerfer" in erforscht:
        k.add("Hitzeriss")
        if "GasNobelisk" in erforscht:
            k.add("Verpuffung")
    return k


def turmdaten(tw, typ, level, mun, art, dokt, gabel, ort, B, reichweite=1.0, faktor=1.0):
    """Ein Turm fuer simuliere(): Schaden je Ausloesung, Takt, Reichweite, Flaeche. faktor: Versorgung, Turmtakt usw. (auf den Schaden)"""
    d = tw.dps(typ, level, mun, dokt, gabel, einzel=True) * faktor
    r = B.get(f"Tuerme.{typ}.Reichweite", REICHWEITE[typ]) * (1 + tw.bonus(typ, level, "Reichweite")) * reichweite
    t = {"typ": typ, "ort": ort, "reichweite": r, "dps": d, "art": art, "radius": 0.0, "ziele": 1, "linie": None,
         "flaeche": None, "splitter": None, "streu": 0, "gas": 0.0, "gasdauer": 0.0, "ueberlast": False}
    tb = 1 + tw.bonus(typ, level, "Takt")
    if typ == "Gewehrturm":
        t["takt"] = 0.25
        t["treffer"] = d * 0.25 * WERTE["GewehrFaktor"]
    elif typ == "Flammenwerfer":
        t["takt"] = 1.0
        k = "Munition." + mun[1]
        nach = 1 + tw.bonus(typ, level, "Nachbrennen")
        brand = B.get(k + ".Nachbrennen", 0) * nach * round(B.get(k + ".NachbrennDauer", 0) * nach)
        t["treffer"] = (d + brand * d / max(1.0, B[k + ".SchadenProSekunde"])) * WERTE["FlammeFaktor"]
        t["cos"] = math.cos(math.radians(15.0 * (1 + tw.bonus(typ, level, "Kegel")) * B.get(k + ".Kegel", 1.0) * WERTE["Dichte"]))
    elif typ == "Teslaspule":
        t["takt"] = st.ZYKLUS[typ] / tb
        t["treffer"] = d * t["takt"] * WERTE["TeslaFaktor"]
        ueber = t["ueberlast"] = gabel.get("Tesla") == "Ueberlast"
        t["ziele"] = 1 if ueber else int(1 + B.get("Munition.Tesla.Spruenge", 3) + round(tw.bonus(typ, level, "Spruenge")) + (3 if gabel.get("Tesla") == "Kettenblitz" else 0))
        t["sprung"], t["radius"] = B.get("Munition.Tesla.SprungFaktor", 0.35), B.get("Munition.Tesla.Sprungweite", 8.0)
    elif typ == "Nobelisk-Werfer":
        t["takt"] = st.ZYKLUS[typ] / tb
        t["treffer"] = d * t["takt"] * WERTE["NobeliskFaktor"]
        if mun[0] == "Streu":
            t["streu"] = int(B.get("Munition.Nobelisk.Streu.Streu", 5))
        if mun[0] == "Gas":
            t["gas"] = t["treffer"] * B.get("Munition.Nobelisk.Gas.GasSchaden", 20) / max(1.0, B.get("Munition.Nobelisk.Gas.Schaden", 20))
            t["gasdauer"] = B.get("Munition.Nobelisk.Gas.GasDauer", 10)
        t["radius"] = B.get("Munition." + mun[1] + ".Radius", 6.0) * (1 + tw.bonus(typ, level, "Radius"))
        t["radius"] *= WERTE["Dichte"]
    else:
        t["takt"] = st.ZYKLUS[typ] / tb
        t["treffer"] = d * t["takt"] * WERTE["BolzenFaktor"]
        p, weitere, f = "Munition.Bolzen.", 0, 0.6
        je = t["treffer"] / max(1.0, B[p + ("Armierungsbolzen" if p + mun[0] + ".Schaden" not in B else mun[0]) + ".Schaden"])
        if mun[0] == "Durchschlagbolzen":
            weitere, f = int(B.get(p + "Durchschlagbolzen.WeitereZiele", 2)), B.get(p + "Durchschlagbolzen.Folgeschaden", 0.5)
        if mun[0] == "Explosivbolzen":
            t["flaeche"] = (B.get(p + "Explosivbolzen.Flaechenschaden", 60) * je, B.get(p + "Explosivbolzen.Radius", 4.5))
        if mun[0] == "Streubolzen":
            t["splitter"] = (int(B.get(p + "Streubolzen.Splitter", 3)), B.get(p + "Streubolzen.Splitterschaden", 25) * je, B.get(p + "Streubolzen.Splitterradius", 6.0))
        weitere += round(tw.bonus(typ, level, "Durchschlag"))   # Level 4: ein Gegner mehr
        t["linie"] = [f ** (i + 1) for i in range(weitere)] or None
    return t
