"""FicsitTD: Datentabelle "Munitionsketten" aus Balance und Rezepten erzeugen (Konzept-Livetest-Punkte-2026-12-02, Abschnitt 2,
Marius 02.12.2026, Entscheidungen 4 und 5: eine Datentabelle fuer Turmfenster, MAM-Karten und Handbuch).

Je Turm und Munition: Verbrauch bei Dauerfeuer (Level 1, ohne Uebertakten), Maschinen je Turm bis zum Rohstoff, Rohstoffe je Turm,
Schaden je Schuss und Rohstoff je Schuss (Kosten/Nutzen gegen die Grundmunition des Turms).

Quellen (nur Code, keine Simulator-Schaetzungen):
  - Source/FicsitTD/Private/TDBalance.cpp: Munition.SchussJeItem.<Rezept>, Munition.<Art>.Schaden bzw. .SchadenProSekunde
  - Tools/Simulator/strategien.py: MUNITION (Stueck/min bei 1 Aktion je Stueck, aus den Turmrezepten), REZEPTE (Spielrezepte), ROH
  - Scripts/create_einsatz_recipes.py: FICSIT-Notrezept Rohbolzen (Eisenbarren -> Armierungsbolzen) ersetzt den Weg ueber die Eisenstange

Ausgaben:
  - Source/FicsitTD/Private/TDMunitionsketten.inl   (Turmfenster, ATDTurretBase::Kennwerte)
  - Scripts/munitionsketten.json                    (MAM-Karte "Kette je Turm", Scripts/create_research.py)
  - Scripts/uebersetzung_en.json                    (Englisch der MAM-Karten, danach Scripts/erzeuge_uebersetzung.py)
  - docs/index.html zwischen <!-- KETTEN-ANFANG --> und <!-- KETTEN-ENDE --> (Deutsch und Englisch)
  - Doku/Spielregeln.md zwischen denselben Marken

Aufruf: python Tests/erzeuge_munitionsketten.py            (schreibt alles)
        python Tests/erzeuge_munitionsketten.py --pruefe   (schreibt nichts; Exit 1, wenn eine Ausgabe nicht zur Balance passt)
Laeuft in pruefe_mod.py (vor jedem Build); --pruefe in pruefe_konsistenz.py.
"""
import json
import os
import re
import sys
from unittest import mock

MOD = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SIM = os.path.join(MOD, "Tools", "Simulator")
INL = os.path.join(MOD, "Source", "FicsitTD", "Private", "TDMunitionsketten.inl")
KARTEN = os.path.join(MOD, "Scripts", "munitionsketten.json")
UEBERSETZUNG = os.path.join(MOD, "Scripts", "uebersetzung_en.json")
HANDBUCH = os.path.join(MOD, "docs", "index.html")
REGELN = os.path.join(MOD, "Doku", "Spielregeln.md")
ANFANG, ENDE = "<!-- KETTEN-ANFANG -->", "<!-- KETTEN-ENDE -->"

# Flammenwerfer: Rezept je Treibstoff (Scripts/create_turret_recipes.py); die uebrigen Tuerme stehen in strategien.SCHUSS_REZEPT
FLAMME = {"Treibstoff": "Flame_Fuel", "Turbotreibstoff": "Flame_Turbo", "Raketentreibstoff": "Flame_Rocket", "Ionisiert": "Flame_Ionized"}
FLUESSIG = {"Treibstoff", "Turbotreibstoff", "Raketentreibstoff", "Ionisierter Treibstoff", "Rohöl", "Wasser", "Schwerölrückstand",
            "Salpetersäure", "Stickstoff"}
TURM_EN = {"Bolzenturm": "Bolt Turret", "Gewehrturm": "Rifle Turret", "Nobelisk-Werfer": "Nobelisk Launcher", "Flammenwerfer": "Flamethrower"}
GEB = {"Schmelzofen": ("Schmelzofen", "Smelter"), "Konstruktor": ("Konstruktor", "Constructor"), "Assembler": ("Assembler", "Assembler"),
       "Giesserei": ("Gießerei", "Foundry"), "Raffinerie": ("Raffinerie", "Refinery"), "Mischer": ("Mischer", "Blender"),
       "Fertiger": ("Fertiger", "Manufacturer")}
# Englische Namen (Glossar Scripts/glossar_en.md, Spielnamen aus en-US.json)
EN = {"Eisenerz": "Iron Ore", "Kupfererz": "Copper Ore", "Kohle": "Coal", "Schwefel": "Sulfur", "Rohquarz": "Raw Quartz", "Caterium-Erz": "Caterium Ore",
      "Bauxit": "Bauxite", "Rohöl": "Crude Oil", "Wasser": "Water", "Stickstoff": "Nitrogen Gas", "Energiesplitter": "Power Shard",
      "Eisenbarren": "Iron Ingot", "Kupferbarren": "Copper Ingot", "Eisenplatte": "Iron Plate", "Eisenstange": "Iron Rod", "Schraube": "Screws",
      "Draht": "Wire", "Kabel": "Cable", "Kupferblech": "Copper Sheet", "Stahlbarren": "Steel Ingot", "Stahlrohr": "Steel Pipe",
      "Armierungsbolzen": "Rebar Bolt", "Durchschlagbolzen": "Piercing Bolt", "Quarzkristall": "Quartz Crystal", "Caterium-Barren": "Caterium Ingot",
      "Turbodraht": "Quickwire", "Schwerölrückstand": "Heavy Oil Residue", "Rauchschwaches Pulver": "Smokeless Powder", "Aluminiumbarren": "Aluminum Ingot",
      "Aluminiumgehäuse": "Aluminum Casing", "Explosivbolzen": "Explosive Rebar", "Streubolzen": "Shatter Rebar", "Schockbolzen": "Stun Rebar",
      "Gewehrmunition": "Rifle Ammo", "Zielsuchmunition": "Homing Rifle Ammo", "Turbomunition": "Turbo Rifle Ammo", "Panzermunition": "Armor-Piercing Rifle Ammo",
      "Brandmunition": "Incendiary Rifle Ammo", "Schwarzpulver": "Black Powder", "Nobelisk": "Nobelisk", "Gas-Nobelisk": "Gas Nobelisk",
      "Puls-Nobelisk": "Pulse Nobelisk", "Streu-Nobelisk": "Cluster Nobelisk", "Treibstoff": "Fuel", "Kompaktkohle": "Compacted Coal",
      "Petrolkoks": "Petroleum Coke", "Turbotreibstoff": "Turbofuel", "Raketentreibstoff": "Rocket Fuel", "Salpetersäure": "Nitric Acid",
      "Ionisierter Treibstoff": "Ionized Fuel"}


def zahl(v, stellen=2, en=False):
    t = f"{round(v, stellen):.{stellen}f}".rstrip("0").rstrip(".")
    return t if en else t.replace(".", ",")


def lade():
    text = open(os.path.join(MOD, "Source", "FicsitTD", "Private", "TDBalance.cpp"), encoding="utf-8-sig").read()
    # erster Eintrag gilt (die Tabelle in TDBalance.cpp nimmt beim Fuellen den ersten, spaetere Doppel sind Fehler der Tabelle)
    B = {}
    for k, v in re.findall(r'\{\s*TEXT\("([^"]+)"\),\s*([-0-9.]+)f?\s*\}', text):
        B.setdefault(k, float(v))
    if SIM not in sys.path:
        sys.path.insert(0, SIM)
    import strategien as st
    rezepte = dict(st.REZEPTE)
    # Einsatz: das FICSIT-Notrezept Rohbolzen ist ab Start frei (create_einsatz_recipes.py), der Weg ueber die Eisenstange nicht
    sys.modules.setdefault("unreal", mock.MagicMock())
    src = open(os.path.join(MOD, "Scripts", "create_einsatz_recipes.py"), encoding="utf-8").read()
    ns = {}
    exec(src[:src.index("def menge(")], ns)
    roh = next((r for r in ns["REZEPTE"] if r[0] == "Rohbolzen"), None)
    if roh:
        rezepte["Armierungsbolzen"] = ("Konstruktor", roh[4], {"Eisenbarren": roh[1][0][1]}, roh[2][1])
    return B, st, rezepte


def kette(st, rezepte, item, rate):
    """wie strategien.kette, aber mit den Rezepten des Einsatzes; Maschinen je Produkt (Bruchteile), Rohstoffe je Minute"""
    masch, roh = {}, {}

    def brauche(i, r):
        if r <= 1e-9:
            return
        if i in st.ROH:
            roh[i] = roh.get(i, 0.0) + r
            return
        geb, t, zut, aus = rezepte[i]
        masch[i] = masch.get(i, 0.0) + r / (aus * 60 / t)
        for z, m in zut.items():
            brauche(z, r * m / aus)
    brauche(item, rate)
    return masch, roh


def tabelle():
    B, st, rezepte = lade()
    zeilen = []
    for turm in ("Bolzenturm", "Gewehrturm", "Nobelisk-Werfer", "Flammenwerfer"):
        grund = None
        for m in st.MUNITION[turm]:
            name, key, forschung, _, item, verbrauch1 = m
            rezept = FLAMME.get(name) if turm == "Flammenwerfer" else st.SCHUSS_REZEPT.get((turm, name))
            if not rezept or item not in rezepte:
                continue
            schuss = max(1.0, B.get("Munition.SchussJeItem." + rezept, 1.0))
            rate = verbrauch1 / schuss
            masch, roh = kette(st, rezepte, item, rate)
            fl = item in FLUESSIG
            schaden = B.get(f"Munition.{key}.SchadenProSekunde" if fl else f"Munition.{key}.Schaden")
            roh_je_schuss = {k: v / (rate * schuss) for k, v in roh.items()}
            z = {"turm": turm, "munition": item, "rezept": rezept, "forschung": forschung, "schuss": int(schuss), "stueck_min": round(rate, 4),
                 "fluessig": fl, "maschinen": [(i, rezepte[i][0], round(n, 4)) for i, n in sorted(masch.items(), key=lambda p: -p[1])],
                 "roh": [(k, round(v, 4)) for k, v in sorted(roh.items(), key=lambda p: -p[1])], "schaden": schaden,
                 "roh_je_schuss": [(k, round(v, 4)) for k, v in sorted(roh_je_schuss.items(), key=lambda p: -p[1])]}
            if grund is None:
                grund = z
            z["grund"] = grund["munition"] if grund is not z else ""
            z["grund_schaden"] = grund["schaden"]
            z["grund_roh"] = grund["roh_je_schuss"]
            zeilen.append(z)
    return zeilen


def einheit(z, en=False):
    return "m³" if z["fluessig"] else ("items" if en else "Stück")


def masch_text(z, en=False, faktor=1.0):
    return " · ".join(f"{zahl(n * faktor, 2, en)} {GEB[g][1 if en else 0]} ({EN[i] if en else i})" for i, g, n in z["maschinen"])


def roh_text(liste, en=False, faktor=1.0, je_min=True):
    teile = []
    for k, v in liste:
        menge = zahl(v * faktor, 2, en) + (" m³" if k in FLUESSIG else "")
        teile.append(f"{menge} {EN[k] if en else k}" + ("/min" if je_min else ""))
    return " · ".join(teile)


def karte(z, en=False):
    """MAM-Karte "Kette je Turm" (Titel, Text) - nur Balance-Werte und Rezepte"""
    turm = TURM_EN[z["turm"]] if en else z["turm"]
    mun = EN[z["munition"]] if en else z["munition"]
    e = einheit(z, en)
    if en:
        titel = f"Chain per turret: {mun}"
        t = [f"Sustained fire, level 1: {zahl(z['stueck_min'], 2, True)} {e}/min per {turm}" + ("" if z["fluessig"] else f" ({z['schuss']} shots per item).")
             + ("." if z["fluessig"] else ""),
             f"Per turret: {masch_text(z, True)}.", f"Raw resources per turret: {roh_text(z['roh'], True)}."]
        if z["schaden"] is not None:
            art = "damage per second" if z["fluessig"] else "damage per shot"
            vergleich = f" ({EN[z['grund']]}: {zahl(z['grund_schaden'], 1, True)})" if z["grund"] and z["grund_schaden"] is not None else ""
            t.append(f"Benefit: {zahl(z['schaden'], 1, True)} {art}{vergleich}; extra effects in the node text.")
        if not z["fluessig"]:
            vergleich = f" ({EN[z['grund']]}: {roh_text(z['grund_roh'], True, je_min=False)})" if z["grund"] else ""
            t.append(f"Cost per shot: {roh_text(z['roh_je_schuss'], True, je_min=False)}{vergleich}.")
        t.append(f"The turret window scales this with level, overclocking and your {'pipe' if z['fluessig'] else 'belt'} tier and shows what the last wave really used.")
    else:
        titel = f"Kette je Turm: {mun}"
        t = [f"Dauerfeuer, Level 1: {zahl(z['stueck_min'])} {e}/min je {turm}" + ("." if z["fluessig"] else f" ({z['schuss']} Schuss je Stück)."),
             f"Je Turm: {masch_text(z)}.", f"Rohstoffe je Turm: {roh_text(z['roh'])}."]
        if z["schaden"] is not None:
            art = "Schaden pro Sekunde" if z["fluessig"] else "Schaden je Schuss"
            vergleich = f" ({z['grund']}: {zahl(z['grund_schaden'], 1)})" if z["grund"] and z["grund_schaden"] is not None else ""
            t.append(f"Nutzen: {zahl(z['schaden'], 1)} {art}{vergleich}; Zusatzwirkung im Knotentext.")
        if not z["fluessig"]:
            vergleich = f" ({z['grund']}: {roh_text(z['grund_roh'], je_min=False)})" if z["grund"] else ""
            t.append(f"Kosten je Schuss: {roh_text(z['roh_je_schuss'], je_min=False)}{vergleich}.")
        t.append(f"Das Turmfenster rechnet das mit Level, Übertakten und deiner {'Rohrstufe' if z['fluessig'] else 'Bandstufe'} um und zeigt, was die letzte Welle wirklich verbraucht hat.")
    return titel, "\n".join(t)


def f_lit(v):
    """C++-Gleitkommazahl: 25 -> 25.f, 0.8333 -> 0.8333f"""
    t = f"{v:.4f}".rstrip("0")
    return t + "f"


def c_str(t):
    return 'TEXT("' + t.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n") + '")'


def inl(zeilen):
    o = ["// Automatisch erzeugt von Tests/erzeuge_munitionsketten.py aus TDBalance.cpp, Tools/Simulator/strategien.py (Rezepte) und",
         "// Scripts/create_einsatz_recipes.py (Rohbolzen). Nicht von Hand aendern - Skript laufen lassen (laeuft auch in pruefe_mod.py).",
         "// Werte je Turm bei Dauerfeuer, Level 1, ohne Uebertakten; das Turmfenster skaliert sie mit dem echten Verbrauch.",
         "struct FTDMunitionsKette { const TCHAR* Rezept; const TCHAR* Turm; float StueckMin; bool bFluessig; };",
         "/** Art 0 = Maschine (Anzahl je Turm), 1 = Rohstoff (je Minute und Turm) */",
         "struct FTDKettenTeil { const TCHAR* Rezept; int32 Art; float JeTurm; const TCHAR* De; const TCHAR* En; };",
         "static const FTDMunitionsKette TDMunitionsKetten[] = {"]
    for z in zeilen:
        o.append(f"\t{{ {c_str(z['rezept'])}, {c_str(z['turm'])}, {f_lit(z['stueck_min'])}, {'true' if z['fluessig'] else 'false'} }},")
    o += ["};", "static const FTDKettenTeil TDKettenTeile[] = {"]
    for z in zeilen:
        for i, g, n in z["maschinen"]:
            o.append(f"\t{{ {c_str(z['rezept'])}, 0, {f_lit(n)}, {c_str(GEB[g][0] + ' (' + i + ')')}, {c_str(GEB[g][1] + ' (' + EN[i] + ')')} }},")
        for k, v in z["roh"]:
            m3 = "m³ " if k in FLUESSIG else ""
            o.append(f"\t{{ {c_str(z['rezept'])}, 1, {f_lit(v)}, {c_str(m3 + k)}, {c_str(m3 + EN[k])} }},")
    o += ["};", ""]
    return "\n".join(o)


def karten_json(zeilen):
    aus = {}
    for z in zeilen:
        # auch die Grundmunition: die Knoten Gewehrturm, Nobelisk-Werfer und Flammenwerfer schalten ihr Turmrezept frei
        # (Armierungsbolzen gehoert zu keinem Knoten - die Karte wird dann nur nicht benutzt)
        td, tt = karte(z)
        ed, et = karte(z, True)
        aus["Recipe_TD_" + z["rezept"]] = {"titel": td, "text": tt, "titel_en": ed, "text_en": et}
    return aus


def handbuch_block(zeilen):
    h = ['  <h3 style="margin-top:22px"><span class="en">Ammo chains per turret</span><span class="de">Munitionsketten je Turm</span></h3>',
         '  <p class="en">Generated from the balance values and recipes (Tests/erzeuge_munitionsketten.py). Sustained fire at level 1 without overclocking; '
         'in a wave a turret fires only while it has a target. The turret window scales the numbers with level, overclocking and your belt tier and also shows what the last wave really used. '
         'Rebar Bolts use the FICSIT emergency recipe (Iron Ingot to Rebar Bolt in the Constructor).</p>',
         '  <p class="de">Erzeugt aus den Balance-Werten und Rezepten (Tests/erzeuge_munitionsketten.py). Dauerfeuer auf Level 1 ohne Übertakten; '
         'in der Welle feuert ein Turm nur, solange er ein Ziel hat. Das Turmfenster rechnet die Zahlen mit Level, Übertakten und deiner Bandstufe um und zeigt zusätzlich, was die letzte Welle wirklich verbraucht hat. '
         'Armierungsbolzen über das FICSIT-Notrezept Rohbolzen (Eisenbarren zu Armierungsbolzen im Konstruktor).</p>',
         '  <div class="scroll"><table>',
         '    <thead><tr><th><span class="en">Turret</span><span class="de">Turm</span></th><th><span class="en">Ammo</span><span class="de">Munition</span></th>'
         '<th><span class="en">Shots per item</span><span class="de">Schuss je Stück</span></th><th><span class="en">Use per minute</span><span class="de">Verbrauch pro Minute</span></th>'
         '<th><span class="en">Machines per turret</span><span class="de">Maschinen je Turm</span></th><th><span class="en">Raw resources per turret</span><span class="de">Rohstoffe je Turm</span></th>'
         '<th><span class="en">Damage</span><span class="de">Schaden</span></th></tr></thead>', '    <tbody>']
    for z in zeilen:
        schaden_de = "–" if z["schaden"] is None else zahl(z["schaden"], 1) + ("/s" if z["fluessig"] else "")
        schaden_en = "–" if z["schaden"] is None else zahl(z["schaden"], 1, True) + ("/s" if z["fluessig"] else "")
        schuss = "–" if z["fluessig"] else str(z["schuss"])
        h.append(f'      <tr><td><span class="en">{TURM_EN[z["turm"]]}</span><span class="de">{z["turm"]}</span></td>'
                 f'<td><span class="en">{EN[z["munition"]]}</span><span class="de">{z["munition"]}</span></td><td>{schuss}</td>'
                 f'<td><span class="en">{zahl(z["stueck_min"], 2, True)} {einheit(z, True)}</span><span class="de">{zahl(z["stueck_min"])} {einheit(z)}</span></td>'
                 f'<td><span class="en">{masch_text(z, True)}</span><span class="de">{masch_text(z)}</span></td>'
                 f'<td><span class="en">{roh_text(z["roh"], True)}</span><span class="de">{roh_text(z["roh"])}</span></td>'
                 f'<td><span class="en">{schaden_en}</span><span class="de">{schaden_de}</span></td></tr>')
    h += ['    </tbody>', '  </table></div>']
    return "\n".join(h)


def regeln_block(zeilen):
    r = ["", "*Automatisch erzeugt von `Tests\\erzeuge_munitionsketten.py` aus `TDBalance.cpp` und den Rezepten (Simulator `strategien.py`, "
         "Rohbolzen aus `create_einsatz_recipes.py`). Dauerfeuer, Level 1, ohne Übertakten. Nicht von Hand ändern.*", "",
         "| Turm | Munition | Schuss je Stück | Verbrauch/min | Maschinen je Turm | Rohstoffe je Turm | Schaden | Rohstoff je Schuss |", "|---|---|---|---|---|---|---|---|"]
    for z in zeilen:
        schaden = "–" if z["schaden"] is None else zahl(z["schaden"], 1) + ("/s" if z["fluessig"] else "")
        r.append(f"| {z['turm']} | {z['munition']} | {'–' if z['fluessig'] else z['schuss']} | {zahl(z['stueck_min'])} {einheit(z)} | {masch_text(z)} | "
                 f"{roh_text(z['roh'])} | {schaden} | {'–' if z['fluessig'] else roh_text(z['roh_je_schuss'], je_min=False)} |")
    return "\n".join(r) + "\n"


def ersetze(text, block, datei):
    if ANFANG not in text or ENDE not in text:
        raise SystemExit(f"{datei}: Marken {ANFANG} / {ENDE} fehlen")
    a = text.index(ANFANG) + len(ANFANG)
    return text[:a] + "\n" + block + "\n" + text[text.index(ENDE):]


def ziele(zeilen):
    """Datei -> erwarteter Inhalt (uebersetzung_en.json: nur die Kartenpaare werden ergaenzt bzw. ersetzt)"""
    aus = {INL: inl(zeilen), KARTEN: json.dumps(karten_json(zeilen), ensure_ascii=False, indent=1, sort_keys=True) + "\n"}
    aus[HANDBUCH] = ersetze(open(HANDBUCH, encoding="utf-8").read(), handbuch_block(zeilen), "docs/index.html")
    aus[REGELN] = ersetze(open(REGELN, encoding="utf-8").read(), regeln_block(zeilen), "Doku/Spielregeln.md")
    tab = json.load(open(UEBERSETZUNG, encoding="utf-8"))
    for k in karten_json(zeilen).values():
        tab[k["titel"]] = k["titel_en"]
        tab[k["text"]] = k["text_en"]
    aus[UEBERSETZUNG] = json.dumps(tab, ensure_ascii=False, indent=2) + "\n"   # Format wie ergaenze_en_forschung.py (kleiner Diff)
    return aus


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    pruefe = "--pruefe" in sys.argv
    zeilen = tabelle()
    anders = []
    for datei, soll in ziele(zeilen).items():
        # .inl mit BOM wie die anderen erzeugten Tabellen (TDTexteEn.inl, TDForschungInfo.inl): Umlaute in TEXT("...")
        kodierung = "utf-8-sig" if datei == INL else "utf-8"
        ist = open(datei, encoding=kodierung).read() if os.path.exists(datei) else None
        if datei == UEBERSETZUNG and ist is not None:
            # Format der Datei nicht vergleichen, nur ob die Paare drin sind
            if all(json.loads(ist).get(k) == v for k, v in json.loads(soll).items() if k in {x for c in karten_json(zeilen).values() for x in (c["titel"], c["text"])}):
                continue
        elif ist == soll:
            continue
        anders.append(os.path.relpath(datei, MOD))
        if not pruefe:
            open(datei, "w", encoding=kodierung, newline="\n").write(soll)
    if pruefe:
        if anders:
            print("Munitionsketten: passen nicht zur Balance/zu den Rezepten: " + ", ".join(anders) + " (python Tests/erzeuge_munitionsketten.py)")
            return 1
        print(f"Munitionsketten: {len(zeilen)} Zeilen, alle Ausgaben aktuell")
        return 0
    print(f"Munitionsketten: {len(zeilen)} Zeilen" + (", neu geschrieben: " + ", ".join(anders) if anders else ", unverändert"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
