"""08.12. (K9): erzeugt Tests/Plaene/Karte-Wertung.json und Karte-Stufensperre.json und das Paket Karten-Wertung."""
import json
import os
import sys

REPO = sys.argv[1]
PLAENE = os.path.join(REPO, "Tests", "Plaene")
PAKETE = os.path.join(REPO, "Tests", "Pakete")

KOPF = {
    "Spielstand": "Autotest_FicsitTD_T2",
    "Quelle": "FicsitTD_T2.sav",
    "ErweiterteEinstellungen": True,
    "WarteNachLaden": 20,
}


def version():
    return {"pruefe": "Version", "soll": "{VERSION}", "text": "richtige Mod-Version geladen"}


def melde(platz, stufe, wert, sieg=False, herausforderung=False, modus="Karten", hinweis=None):
    s = {"profil": "melde", "modus": modus, "platz": platz, "stufe": stufe, "wert": wert}
    if sieg:
        s["sieg"] = True
    if herausforderung:
        s["herausforderung"] = True
    if hinweis:
        s["_Hinweis"] = hinweis
    return s


def frei(soll, karten, text):
    return {"pruefe": "FreieStufe", "karten": karten, "soll": soll, "text": text}


def fenster(daten, medaillen, foto, text):
    d = dict(daten)
    d["medaillen"] = medaillen
    return [
        {"_Hinweis": text, "abschluss": d},
        {"warte": 2},
        {"pruefe": "Abschlussfenster", "soll": 1, "text": text + ": Fenster offen"},
        {"foto": foto},
        {"schliesse": True},
        {"warte": 1},
        {"pruefe": "Abschlussfenster", "soll": 0, "text": "Fenster wieder zu"},
    ]


wertung = dict(Name="Karte-Wertung", **KOPF)
wertung["_Hinweis"] = (
    "08.12.2026 (Fahrplan 0.15 K9, Ziel Z9): Bestwert unter Karte:<Id>, drei Medaillen je Karte und Stufe (Sieg, Kern ueber 90 %, "
    "Kartenherausforderung nur mit Sieg), Abschlussfenster mit Karte statt Kernplatz, Dienstakte-Gruppe Karten (erste Karte, "
    "alle Karten, Herausforderung), Reiter Laufbahn mit Abschnitt Karten. Alles im Testprofil. Mit -Sprache en laeuft derselbe Plan auf Englisch."
)
wertung["MaxMinuten"] = 8
s = [version(), {"_Hinweis": "im Selbsttest bleibt das Fenster sonst zu", "balance": {"Einsatz.Abschluss.Fenster": 2}}, {"profil": "leeren"}]
# leeres Raster
s += [
    {"oeffne": "Kern"}, {"warte": 2}, {"kernansicht": 6}, {"warte": 2},
    {"foto": "KarteWertung_1_Laufbahn_leer"},
    {"pruefe": "LogEnthaelt", "suche": "0 Karten-Eintraege, freie Kartenstufe", "min": 1, "text": "Laufbahn mit leerem Karten-Raster gebaut"},
    {"schliesse": True},
]
# Bestwert und Medaillen
s += [
    melde("Karte:Serpentine", 1, 23000, hinweis="Niederlage in Welle 24 auf der Serpentine"),
    {"pruefe": "Bestwert", "modus": "Karten", "platz": "Karte:Serpentine", "stufe": 1, "soll": 23000, "text": "Bestwert unter Karte:Serpentine"},
    {"pruefe": "Bestwert", "modus": "Einsatz", "platz": "Karte:Serpentine", "stufe": 1, "soll": 0, "text": "Karten vermischen sich nicht mit dem Einsatz"},
    {"pruefe": "Medaillen", "modus": "Karten", "platz": "Karte:Serpentine", "stufe": 1, "welle": 23, "sieg": False, "herausforderung": False,
     "text": "Niederlage: keine Medaille"},
    melde("Karte:Gabelung", 1, 31000, herausforderung=True, hinweis="Niederlage mit wenigen Plaetzen: Herausforderung zaehlt nur mit Sieg"),
    {"pruefe": "Medaillen", "modus": "Karten", "platz": "Karte:Gabelung", "stufe": 1, "herausforderung": False, "text": "Herausforderung ohne Sieg zaehlt nicht"},
    melde("Karte:Serpentine", 1, 50095, sieg=True, hinweis="Sieg mit Kern 95 %, zu viele Plaetze"),
    {"pruefe": "Medaillen", "modus": "Karten", "platz": "Karte:Serpentine", "stufe": 1, "welle": 50, "sieg": True, "siegkern": 90, "herausforderung": False,
     "text": "Sieg und Kern ueber 90 %, Herausforderung noch offen"},
    melde("Karte:Serpentine", 1, 50070, sieg=True, herausforderung=True, hinweis="zweiter Sieg mit Herausforderung, Kern 70 %"),
    {"pruefe": "Medaillen", "modus": "Karten", "platz": "Karte:Serpentine", "stufe": 1, "welle": 50, "sieg": True, "siegkern": 95, "herausforderung": True,
     "text": "alle drei Medaillen, Kern bleibt bei 95 %"},
    {"pruefe": "Bestwert", "modus": "Karten", "platz": "Karte:Serpentine", "stufe": 1, "soll": 50095, "text": "Bestwert bleibt der bessere Sieg"},
]
# Abschlussfenster
s += fenster({"modus": "Karten", "platz": "Karte:Serpentine", "stufe": 1, "welle": 50, "gesamt": 50, "kern": 95, "sieg": True, "neu": True,
              "vorher": 23, "freiVorher": 1, "freiJetzt": 2, "plaetze": 11, "herausforderung": True}, 3,
             "KarteWertung_2_Abschluss_Sieg", "Kartensieg mit Herausforderung (11 von 12): drei Medaillen neu, Hart auf Karten frei")
s += fenster({"modus": "Karten", "platz": "Karte:Spirale", "stufe": 2, "welle": 50, "gesamt": 50, "kern": 60, "sieg": True, "neu": True,
              "vorher": 0, "freiVorher": 2, "freiJetzt": 3, "plaetze": 17, "herausforderung": False}, 1,
             "KarteWertung_3_Abschluss_ohne_Herausforderung", "Kartensieg auf Hart mit 17 Plaetzen: nur Sieg neu, Herausforderung verfehlt")
s += fenster({"modus": "Karten", "platz": "Karte:Gabelung", "stufe": 1, "welle": 31, "gesamt": 50, "kern": 0, "sieg": False, "neu": True,
              "vorher": 12, "freiVorher": 1, "freiJetzt": 1, "plaetze": 9, "herausforderung": False}, 0,
             "KarteWertung_4_Abschluss_Niederlage", "Niederlage mit 9 Plaetzen: keine Medaille, Hinweis 'zaehlt nur mit Sieg'")
s += fenster({"modus": "Karten", "platz": "Karte:Serpentine", "stufe": 1, "welle": 50, "gesamt": 50, "kern": 98, "sieg": True, "neu": True,
              "vorher": 50, "siegVorher": True, "siegKernVorher": 95, "herausforderungVorher": True, "freiVorher": 2, "freiJetzt": 2,
              "plaetze": 10, "herausforderung": True}, 0,
             "KarteWertung_5_Abschluss_alles_schon_da", "Sieg mit allem, was schon da war: keine neue Medaille")
s.append({"pruefe": "LogEnthaelt", "suche": "Herausforderung erfuellt, Fenster gezeigt", "min": 2,
          "text": "Abschluss-Log nennt Plaetze und Herausforderung"})
# Dienstakte
s += [
    {"dienstakte": "karte", "platz": "Karte:Serpentine", "sieg": True, "plaetze": 12,
     "erwartet": ["Karten.ErsterSieg", "Karten.Herausforderung", "KartenSieg:Karte:Serpentine"], "text": "Kartensieg mit genau 12 Plaetzen: erste Karte und Herausforderung"},
    {"dienstakte": "karte", "platz": "Karte:Serpentine", "sieg": True, "plaetze": 13,
     "erwartet": ["Karten.ErsterSieg"], "nicht": ["Karten.Herausforderung"], "text": "13 Plaetze auf der Serpentine: keine Herausforderung"},
    {"dienstakte": "karte", "platz": "Karte:Spirale", "sieg": False, "plaetze": 5,
     "nicht": ["Karten.ErsterSieg", "Karten.Herausforderung"], "text": "Niederlage: nichts aus dem Laufende"},
    {"dienstakte": "karte", "platz": "Karte:Spirale", "sieg": True, "plaetze": -1,
     "erwartet": ["Karten.ErsterSieg"], "nicht": ["Karten.Herausforderung"], "text": "Lauf vor K9 (nicht gemessen): keine Herausforderung"},
    {"dienstakte": "lauf", "modus": "Karten", "stufe": 2, "sieg": True, "schaden": {"Bolzenturm": 100},
     "nicht": ["Fortschritt.Sieg", "Fortschritt.SiegHart"], "text": "Kartensieg zaehlt nicht fuer die Einsatz-Eintraege"},
    {"dienstakte": "melde", "schluessel": ["Karten.ErsterSieg", "KartenSieg:Karte:Serpentine"], "erwartet": ["Karten.ErsterSieg"],
     "nicht": ["Karten.AlleKarten"], "text": "nur die Serpentine gewonnen: nicht alle Karten"},
    melde("Karte:Gabelung", 1, 50040, sieg=True, hinweis="Sieg auf der Gabelung"),
    melde("Karte:Spirale", 1, 50050, sieg=True, hinweis="Sieg auf der Spirale"),
    {"dienstakte": "melde", "schluessel": ["Karten.Herausforderung", "KartenSieg:Karte:Spirale"],
     "erwartet": ["Karten.ErsterSieg", "Karten.Herausforderung", "Karten.AlleKarten"], "text": "alle drei Karten gewonnen: Kartograf"},
    {"pruefe": "LogEnthaelt", "suche": "Kartensiege auf 3 von 3 Karten", "min": 1, "text": "alle Karten gegen das eigene Profil geprueft"},
    {"warte": 1.5},
    {"foto": "KarteWertung_6_Dienstakte"},
    {"warte": 12, "_text": "Karten der Dienstakte laufen ab"},
]
# Laufbahn gefuellt
s += [
    {"oeffne": "Kern"}, {"warte": 2}, {"kernansicht": 6}, {"warte": 2},
    {"foto": "KarteWertung_7_Laufbahn_gefuellt"},
    {"kernrolle": 1}, {"warte": 1},
    {"foto": "KarteWertung_8_Laufbahn_Karten"},
    {"pruefe": "LogEnthaelt", "suche": "3 Karten-Eintraege, freie Kartenstufe", "min": 1, "text": "Laufbahn mit drei Karten-Eintraegen gebaut"},
    {"pruefe": "KnoepfeImBild", "min": 1, "text": "Kern-Menue mit Karten-Abschnitt: alle Knoepfe im Bild"},
    {"schliesse": True},
    {"pruefe": "KeineWarnungen", "text": "keine Warnungen oder Fehler des Mods im Log"},
]
wertung["Schritte"] = s

sperre = dict(Name="Karte-Stufensperre", **KOPF)
sperre["_Hinweis"] = (
    "08.12.2026 (Fahrplan 0.15 K9, Ziel Z9, Entscheidung 11a): eigene Stufen-Sperre fuer Karten in drei Faellen (leer, nach Kartensieg "
    "Normal und Hart, Notausgang) und die Gegenprobe: Einsatz-Siege schalten auf Karten nichts frei, Kartensiege nichts im Einsatz. Alles im Testprofil."
)
sperre["MaxMinuten"] = 5
t = [version(), {"_Hinweis": "im Selbsttest ist die Sperre sonst aus", "balance": {"Selbsttest.StufenSperre": 1}}, {"profil": "leeren"}]
t += [
    frei(1, True, "leeres Profil: auf Karten nur Erkundung und Normal"),
    frei(1, False, "leeres Profil: im Einsatz nur Erkundung und Normal"),
    melde("Gras-S8", 1, 50090, sieg=True, modus="Einsatz", hinweis="Gegenprobe: Einsatz-Sieg auf Normal"),
    melde("Fels-S3", 2, 50080, sieg=True, modus="Einsatz", hinweis="Gegenprobe: Einsatz-Sieg auf Hart"),
    frei(3, False, "Einsatz: Albtraum frei"),
    frei(1, True, "Gegenprobe: Einsatz-Siege schalten auf Karten nichts frei"),
    melde("Karte:Serpentine", 1, 30000, hinweis="Kartenniederlage auf Normal"),
    frei(1, True, "eine Kartenniederlage schaltet nichts frei"),
    {"profil": "leeren"},
    melde("Karte:Serpentine", 1, 50095, sieg=True, hinweis="Kartensieg auf Normal"),
    frei(2, True, "nach einem Kartensieg auf Normal ist Hart auf Karten frei"),
    frei(1, False, "Gegenprobe: ein Kartensieg schaltet im Einsatz nichts frei"),
    melde("Karte:Gabelung", 2, 50060, sieg=True, hinweis="Kartensieg auf Hart, andere Karte"),
    frei(3, True, "ein Kartensieg auf Hart (irgendeine Karte) gibt Albtraum auf Karten frei"),
    frei(1, False, "Einsatz bleibt gesperrt"),
    {"oeffne": "Kern"}, {"warte": 2}, {"kernansicht": 6}, {"warte": 2},
    {"kernrolle": 0.4}, {"warte": 1},
    {"foto": "KarteStufen_Laufbahn"},
    {"pruefe": "LogEnthaelt", "suche": "freie Stufe 1, 0 Bohr-Erfolge im Profil, 2 Karten-Eintraege, freie Kartenstufe 3", "min": 1,
     "text": "Laufbahn zeigt beide Sperren getrennt"},
    {"schliesse": True},
    {"profil": "leeren"},
    {"_Hinweis": "Notausgang gilt fuer beide Sperren", "sitzung": {"FicsitTD.AlleStufenInt": 1}},
    frei(3, True, "Notausgang: auf Karten alle Stufen frei"),
    frei(3, False, "Notausgang: im Einsatz alle Stufen frei"),
    {"sitzung": {"FicsitTD.AlleStufenInt": 0}},
    frei(1, True, "Notausgang aus: Karten wieder gesperrt"),
    {"pruefe": "KeineWarnungen", "text": "keine Warnungen oder Fehler des Mods im Log"},
]
sperre["Schritte"] = t

for plan in (wertung, sperre):
    pfad = os.path.join(PLAENE, plan["Name"] + ".json")
    with open(pfad, "w", encoding="utf-8") as f:
        json.dump(plan, f, ensure_ascii=False, indent=2)
        f.write("\n")
    print(pfad, len(plan["Schritte"]), "Schritte")
