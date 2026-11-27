# 0.14 (E6, O1, Marius 26.11.2026): Sitzungseinstellung "Stufen-Sperre" als Notausgang - 0 gesperrt bis zum Sieg, 1 alle Stufen frei.
# Kopie der Einstellung "Stufe" (gleiche Kategorie FICSIT Tower Defense), eigene Auswahl mit zwei Werten.
# Die Anzeigetexte setzt UTDGameInstanceModule::SetzeTexte in der Spielsprache.
#
# Aufruf (Editor muss gebaut sein, Spiel und Editor geschlossen):
#   UnrealEditor-Cmd.exe FactoryGame.uproject -run=pythonscript -script="...\Scripts\create_session_allestufen.py" -unattended -nosplash
import os
import unreal

LOG = []


def log(m):
    LOG.append(str(m))
    unreal.log("FICSITTD| " + str(m))


EAL = unreal.EditorAssetLibrary
unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous(["/SML/SessionSettings", "/FicsitTD"], True)
ORDNER = "/FicsitTD/SessionSettings"
ZIEL = f"{ORDNER}/SessionSetting_AlleStufen"
try:
    if EAL.does_asset_exist(ZIEL):
        log(f"{ZIEL} gibt es schon - wird nicht ueberschrieben (zum Neuanlegen die .uasset vorher loeschen)")
        a = unreal.load_asset(ZIEL)
    else:
        a = EAL.duplicate_asset(f"{ORDNER}/SessionSetting_Stufe", ZIEL)
        if a is None:
            raise RuntimeError("Duplizieren der Einstellung fehlgeschlagen")
        a.set_editor_property("StrId", "FicsitTD.AlleStufenInt")
        a.set_editor_property("DisplayName", "Stufen-Sperre")
        a.set_editor_property("ToolTip", "Hart wird nach einem Einsatz-Sieg auf Normal frei, Albtraum nach einem Sieg auf Hart. Alle Stufen frei gibt sie ohne Sieg frei.")
        wahl = unreal.new_object(unreal.FGUserSetting_IntSelector, outer=a)
        werte = []
        for wert, name in ((0, "Gesperrt bis zum Sieg"), (1, "Alle Stufen frei")):
            e = unreal.IntegerSelection()
            e.set_editor_property("name", name)
            e.set_editor_property("value", wert)
            werte.append(e)
        wahl.set_editor_property("integer_selection_values", werte)
        wahl.set_editor_property("default_value", 0)
        wahl.set_editor_property("show_as_dropdown", True)
        a.set_editor_property("ValueSelector", wahl)
        try:
            a.set_editor_property("MenuPriority", a.get_editor_property("MenuPriority") - 1.0)
        except Exception as e:
            log(f"MenuPriority nicht gesetzt: {e}")
        EAL.save_loaded_asset(a, False)
    pruef = a.get_editor_property("ValueSelector")
    log(f"Einstellung {ZIEL}: StrId {a.get_editor_property('StrId')}, "
        f"{len(pruef.get_editor_property('integer_selection_values'))} Werte, Standard {pruef.get_editor_property('default_value')}")
except Exception as e:
    log(f"FEHLER {e}")
log("ENDE")
os.makedirs(r"E:\Modding\Logs", exist_ok=True)
with open(r"E:\Modding\Logs\create_session_allestufen.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(LOG))
