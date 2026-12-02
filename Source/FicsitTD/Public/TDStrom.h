#pragma once

#include "CoreMinimal.h"

class AFGBuildablePowerStorage;

/** 02.12.2026 (Marius, Entscheidung 6): Strombilanz eines Netzes mit FICSIT-Abwehr-Bauten (Spitze in der Welle gegen Angebot) */
struct FICSITTD_API FTDStromNetz
{
	int32 Id = -1;               // Netz-Nummer des Spiels (nur fuer das Log, aendert sich beim Umbau)
	int32 Bauten = 0;            // Abwehr-Bauten mit Strombedarf im Netz
	float BautenSpitze = 0.f;    // ihr Bedarf in der Welle (MW, mit Uebertakten)
	float BautenJetzt = 0.f;     // ihr Verbrauch gerade (MW)
	float Fabrik = 0.f;          // uebriger Verbrauch gerade (Netzverbrauch - BautenJetzt)
	float Kraftwerke = 0.f;      // Leistung der Kraftwerke mit Brennstoff (MW)
	int32 KraftwerkeZahl = 0;
	float AkkuMWh = 0.f;         // gespeicherte Energie aller Akkus im Netz
	float AkkuMW = 0.f;          // davon je Sekunde der Welle verfuegbar (AkkuMWh * 3600 / Wellendauer)
	float Wellendauer = 0.f;     // angenommene Dauer der Welle in s
	/** Verbraucher je Bauart: Name (Spielsprache des Servers, wie GetTurmAnzeige) -> (Anzahl, MW in der Welle) */
	TMap<FString, FVector2f> JeArt;
	float Spitze() const { return BautenSpitze + Fabrik; }
	float Angebot() const { return Kraftwerke + AkkuMW; }
	float Fehlt() const { return Spitze() - Angebot(); }
	/** groesste Verbraucher, z. B. "Teslaspule x2 250 MW, Elektrozaun x20 40 MW" (Namen in der aktuellen Sprache) */
	FString VerbraucherText(int32 Hoechstens = 3) const;
};

/** 02.12.2026 (Marius, Entscheidung 11): Merker eines Akkus, den der Mod in der Bauphase ruhen laesst */
struct FTDAkkuMerker
{
	float Speicher = 0.f;        // Ladung beim Einschlafen (MWh) - mehr darf es in der Bauphase nicht werden
	bool bVorher = true;         // Zustand des Spiels vor dem Einschlafen (wird beim Aufwachen wiederhergestellt)
};

struct FICSITTD_API FTDAkkuZustand
{
	/** ruhende Akkus (AFGBuildablePowerStorage; als AActor, damit der Header ohne die Spielklasse auskommt) */
	TMap<TWeakObjectPtr<AActor>, FTDAkkuMerker> Ruhend;
	bool bRuht = false;          // zuletzt angewendete Regel
	int32 Gekappt = 0;           // Sicherheitsnetz: so oft lag die Ladung in der Bauphase ueber dem Merker (Ziel 0)
	int32 Geweckt = 0;           // so oft hatte das Spiel einen ruhenden Akku wieder eingeschaltet (Messwert)
	int32 Meldungen = 0;         // Logzeilen mit Messwerten in dieser Phase (hoechstens 5)
	double NachlaufSeit = -1.0;  // 02.12.: Weltzeit, seit der ein entladender Akku nach Wellenende noch im Netz bleibt (-1 = keiner)
	int32 Nachlaeufe = 0;        // so oft durfte ein Akku nach Wellenende die letzte Spitze noch decken (Messwert)
};

/** 23.11.2026 (Marius, Stromzweig): Leistung der Kraftwerke je Brennstoff (TDStrom.cpp). Friend von AFGBuildableGenerator
 *  (Config/AccessTransformers.ini), damit mPowerProduction je Kraftwerk gesetzt werden kann. */
class FICSITTD_API FTDStrom
{
public:
	/** Faktor des Brennstoffs (Strom.<Brennstoff>.Faktor); 1, wenn FICSIT-Abwehr aus ist oder der Brennstoff unbekannt */
	static float Faktor(const UClass* Brennstoff, const UObject* WorldContext);
	/** Alle Brennstoff-Kraftwerke der Welt auf ihre Leistung setzen; Rueckgabe: Zahl der geaenderten Kraftwerke */
	static int32 Pflege(UWorld* World);
	/** 01.12. L21: beim Mitspieler die Anzeige (mPowerProduction, nicht repliziert) aus der replizierten Netz-Kapazitaet nachziehen */
	static int32 PflegeAnzeige(UWorld* World);
	/** Selbsttest: naechstes Brennstoff-Kraftwerk zu Ort befuellen, Brennstoff laden, Pflege laufen lassen.
	 *  Rueckgabe: Leistung (GetPowerProductionCapacity) in MW, -1 ohne Kraftwerk */
	static float TestBefuelle(UWorld* World, const FVector& Ort, UClass* Brennstoff, int32 Menge, FString& OutText);

	// ---- 02.12.2026 (Marius, Entscheidung 6): Strombedarf in der Welle sichtbar ----
	/** Strombedarf einer Bauklasse des Mods (Turm, Zaun, Schild ...): Welle = beim Arbeiten (Feuern, Laden), Ruhe = sonst.
	 *  false, wenn die Klasse keine Abwehr-Baute mit Strom ist. bNurWelle: zieht den Bedarf nur in der Welle (nicht Funkmast/Schild). */
	static bool Bedarf(const UClass* BauKlasse, const UObject* WorldContext, float& OutWelle, float& OutRuhe, bool& bNurWelle);
	/** Ein Satz fuer Baumenue, Shop und Kern-Laden in der aktuellen Sprache, leer ohne Strombedarf */
	static FString BedarfText(const UClass* BauKlasse, const UObject* WorldContext);
	/** Kern-Laden (Kontingent): kurze Zeile zum Laden-Schluessel, z. B. "Strom in der Welle: 2 MW (Bauphase 0 MW)"; Akku: Regel; sonst leer */
	static FString LadenText(const FString& Key);
	/** Zeile "Strom" im Turmfenster: Bedarf eines gebauten Turms (mit Uebertakten), z. B. "8 MW nur in der Welle, Bauphase 0 MW" */
	static FString BedarfKurz(const class ATDTurretBase* Turm);
	/** Beschreibungen der Abwehr-Bauten (Baumenue: Gebaeude-Beschreibung, AWESOME-Shop: Posten) um die Strombedarfs-Zeile ergaenzen.
	 *  bEntfernen: nur die eigene Zeile wieder entfernen (vor TDSprache::UebersetzeAssets, die die Asset-Texte als Schluessel braucht).
	 *  Rueckgabe: Zahl geaenderter Texte. */
	static int32 ErgaenzeBeschreibungen(bool bEntfernen);
	/** Bilanz je Netz mit mindestens einer Abwehr-Baute mit Strombedarf. Wellendauer in s fuer die Akku-Abgabe. */
	static TArray<FTDStromNetz> Bilanz(UWorld* World, float Wellendauer);
	/** angenommene Dauer der Welle N (Strom.Bilanz.DauerGrund + Strom.Bilanz.DauerJeWelle x N, P12-Fit W1-30) */
	static float Wellendauer(int32 Welle);

	// ---- 02.12.2026 (Marius, Entscheidung 11): Akku ruht in der Bauphase ----
	/** bRuhen: alle Akkus der Welt aus dem Netz nehmen (UFGBatteryInfo::SetActive(false): kein Laden, kein Entladen) und ihre
	 *  Ladung festhalten; sonst den Zustand des Spiels wiederherstellen. Rueckgabe: Zahl der Akkus, deren Zustand sich aenderte. */
	static int32 PflegeAkkus(UWorld* World, bool bRuhen, FTDAkkuZustand& Zustand);
	/** Selbsttest/Log: "N Akkus, aktiv A, Ladung X MWh" */
	static FString AkkuBericht(UWorld* World, int32* OutZahl = nullptr, int32* OutAktiv = nullptr, float* OutSpeicher = nullptr);
};
