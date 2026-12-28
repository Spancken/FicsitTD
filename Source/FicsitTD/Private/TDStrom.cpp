// 23.11.2026 (Marius, Stromzweig, Notizen/Konzept-Stromzweig-2026-11-23.md): bessere Brennstoffe geben jedem Kraftwerk mehr MW.
// Leistung = Grundleistung des Kraftwerks (CDO, z. B. Kohlekraftwerk 75 MW) x Strom.<Brennstoff>.Faktor (TDBalance.cpp).
// Gilt nur, wenn FICSIT-Abwehr aktiv ist (Einsatz, Endlos, Freies Spiel mit Abwehr) - im Modus Aus bleibt das Spiel unveraendert.
// Der Brennstoff verbrennt entsprechend schneller (das Spiel rechnet Brenndauer = Energie / Leistung), je MW bleibt der Vorteil
// des besseren Brennstoffs erhalten.
#include "TDStrom.h"
#include "FicsitTDModule.h"
#include "TDBalance.h"
#include "TDKernplatz.h"
#include "FGBuildableSubsystem.h"
#include "Buildables/FGBuildableGenerator.h"
#include "Buildables/FGBuildableGeneratorFuel.h"
#include "Resources/FGItemDescriptor.h"
#include "FGInventoryComponent.h"
#include "FGPowerInfoComponent.h"
// 02.12.2026 (Marius, Entscheidungen 6 und 11): Strombedarf sichtbar, Strombilanz je Netz, Akku ruht in der Bauphase
#include "TDSprache.h"
#include "TDTurretBase.h"
#include "TDTeslaCoil.h"
#include "TDEinsatz.h"
#include "TDShop.h"
#include "FGPowerCircuit.h"
#include "FGSchematic.h"
#include "Buildables/FGBuildablePowerStorage.h"
#include "EngineUtils.h"

namespace
{
	struct FTDBrennstoff
	{
		const TCHAR* Klasse;      // Name der Deskriptor-Klasse
		const TCHAR* Schluessel;  // Strom.<Schluessel>.Faktor
	};
	const FTDBrennstoff TDBrennstoffe[] = {
		{ TEXT("Desc_Coal_C"), TEXT("Kohle") },
		{ TEXT("Desc_CompactedCoal_C"), TEXT("Kompaktkohle") },
		{ TEXT("Desc_PetroleumCoke_C"), TEXT("Petrolkoks") },
		{ TEXT("Desc_LiquidFuel_C"), TEXT("Treibstoff") },
		{ TEXT("Desc_LiquidBiofuel_C"), TEXT("Biotreibstoff") },
		{ TEXT("Desc_LiquidTurboFuel_C"), TEXT("Turbotreibstoff") },
		{ TEXT("Desc_RocketFuel_C"), TEXT("Raketentreibstoff") },
		{ TEXT("Desc_IonizedFuel_C"), TEXT("Ionisiert") },
		{ TEXT("Desc_NuclearFuelRod_C"), TEXT("Uran") },
		{ TEXT("Desc_PlutoniumFuelRod_C"), TEXT("Plutonium") },
		{ TEXT("Desc_FicsoniumFuelRod_C"), TEXT("Ficsonium") },
	};

	const TCHAR* TDSchluesselFuer(const UClass* Brennstoff)
	{
		if (!Brennstoff)
		{
			return nullptr;
		}
		const FString Name = Brennstoff->GetName();
		for (const FTDBrennstoff& B : TDBrennstoffe)
		{
			if (Name == B.Klasse)
			{
				return B.Schluessel;
			}
		}
		return nullptr;
	}
}

float FTDStrom::Faktor(const UClass* Brennstoff, const UObject* WorldContext)
{
	if (!Brennstoff || TDBalance::Wert(TEXT("Strom.Aktiv"), 1.f) <= 0.f || (WorldContext && !UTDKernplatz::ModAktiv(WorldContext)))
	{
		return 1.f;
	}
	const TCHAR* Schluessel = TDSchluesselFuer(Brennstoff);
	return Schluessel ? FMath::Max(0.1f, TDBalance::Wert(FString::Printf(TEXT("Strom.%s.Faktor"), Schluessel), 1.f)) : 1.f;
}

int32 FTDStrom::Pflege(UWorld* World)
{
	AFGBuildableSubsystem* Bauten = World ? AFGBuildableSubsystem::Get(World) : nullptr;
	if (!Bauten)
	{
		return 0;
	}
	const bool bAktiv = TDBalance::Wert(TEXT("Strom.Aktiv"), 1.f) > 0.f && UTDKernplatz::ModAktiv(World);
	TArray<AFGBuildableGeneratorFuel*> Kraftwerke;
	Bauten->GetTypedBuildable<AFGBuildableGeneratorFuel>(Kraftwerke);
	int32 Geaendert = 0;
	for (AFGBuildableGeneratorFuel* K : Kraftwerke)
	{
		if (!K)
		{
			continue;
		}
		const AFGBuildableGenerator* Vorlage = K->GetClass()->GetDefaultObject<AFGBuildableGenerator>();
		AFGBuildableGenerator* G = K;
		const float Grund = Vorlage ? Vorlage->mPowerProduction : G->mPowerProduction;
		UClass* Brennstoff = K->GetCurrentFuelClass().Get();
		if (bAktiv && !Brennstoff)
		{
			continue;   // zwischen zwei Brennstoff-Einheiten: Wert behalten (sonst springt die Leistung und das Log laeuft voll)
		}
		const float Soll = bAktiv ? Grund * Faktor(Brennstoff, nullptr) : Grund;
		const bool bLeistungNeu = !FMath::IsNearlyEqual(G->mPowerProduction, Soll, 0.01f);
		if (bLeistungNeu)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Strom: %s mit %s: %.0f -> %.0f MW (Grund %.0f MW)"), *K->GetClass()->GetName(),
				Brennstoff ? *Brennstoff->GetName() : TEXT("-"), G->mPowerProduction, Soll, Grund);
			G->mPowerProduction = Soll;
			++Geaendert;
		}
		// 30.11. (Live-Test, Marius: "Kraftwerk mit neuer Kohle zeigt 100 MW, im Netz kommt erst nach Ab- und Anstecken der Leitung
		// mehr an"): das Fenster liest mPowerProduction, das Netz die Kapazitaet der Strom-Komponente. Die setzt das Spiel nur beim
		// Start der Produktion (neu anstecken). Darum hier dieselbe Kapazitaet nachziehen, die das Kraftwerk gerade nutzt.
		// 01.12. L21 (Gegencheck 0.14): nicht nur bei geaenderter Leistung - mPowerProduction steht nicht im Spielstand (nach dem Laden
		// wieder die Grundleistung), die Kapazitaet schon. Ein Stand mit erhoehter Kapazitaet, geladen im Modus Aus, blieb so zu hoch.
		if (UFGPowerInfoComponent* Info = K->GetPowerInfo())
		{
			const float Neu = K->GetPowerProductionCapacity();
			const float Dynamisch = Info->GetDynamicProductionCapacity();
			const float Basis = Info->GetBaseProduction();
			const float Ist = Dynamisch > 0.f ? Dynamisch : Basis;
			if (Ist > 0.f && !FMath::IsNearlyEqual(Ist, Neu, 0.5f))
			{
				if (Dynamisch > 0.f)
				{
					Info->SetDynamicProductionCapacity(Neu);
				}
				else
				{
					Info->SetBaseProduction(Neu);
				}
				UE_LOG(LogFicsitTD, Log, TEXT("Strom: Netz-Kapazitaet %s %.0f -> %.0f MW (%s%s)"), *K->GetName(), Ist, Neu,
					Dynamisch > 0.f ? TEXT("dynamisch") : TEXT("fest"), bLeistungNeu ? TEXT("") : TEXT(", abgeglichen nach dem Laden"));
				Geaendert += bLeistungNeu ? 0 : 1;
			}
		}
	}
	return Geaendert;
}

int32 FTDStrom::PflegeAnzeige(UWorld* World)
{
	// 01.12. L21 (Gegencheck 0.14): mPowerProduction wird nicht repliziert - das Maschinenfenster beim Mitspieler zeigte die
	// Grundleistung. Die Kapazitaet der Strom-Komponente kommt vom Server; daraus die Leistung zurueckrechnen (Uebertakten bleibt drin).
	AFGBuildableSubsystem* Bauten = World ? AFGBuildableSubsystem::Get(World) : nullptr;
	if (!Bauten)
	{
		return 0;
	}
	TArray<AFGBuildableGeneratorFuel*> Kraftwerke;
	Bauten->GetTypedBuildable<AFGBuildableGeneratorFuel>(Kraftwerke);
	int32 Geaendert = 0;
	for (AFGBuildableGeneratorFuel* K : Kraftwerke)
	{
		UFGPowerInfoComponent* Info = K ? K->GetPowerInfo() : nullptr;
		if (!Info)
		{
			continue;
		}
		const float Kapazitaet = Info->GetDynamicProductionCapacity() > 0.f ? Info->GetDynamicProductionCapacity() : Info->GetBaseProduction();
		if (Kapazitaet <= 0.f)
		{
			continue;   // laeuft nicht: Anzeige behalten
		}
		AFGBuildableGenerator* G = K;
		const AFGBuildableGenerator* Vorlage = K->GetClass()->GetDefaultObject<AFGBuildableGenerator>();
		const float Grund = Vorlage ? Vorlage->mPowerProduction : G->mPowerProduction;
		const float Vorher = G->mPowerProduction;
		G->mPowerProduction = Grund;
		const float BeiGrund = K->GetPowerProductionCapacity();
		const float Soll = BeiGrund > 0.f ? Grund * Kapazitaet / BeiGrund : Vorher;
		G->mPowerProduction = Soll;
		if (!FMath::IsNearlyEqual(Vorher, Soll, 0.5f))
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Strom (Mitspieler): Anzeige %s %.0f -> %.0f MW (Netz-Kapazitaet %.0f MW vom Server)"), *K->GetName(), Vorher, Soll, Kapazitaet);
			++Geaendert;
		}
	}
	return Geaendert;
}

float FTDStrom::TestBefuelle(UWorld* World, const FVector& Ort, UClass* Brennstoff, int32 Menge, FString& OutText)
{
	AFGBuildableSubsystem* Bauten = World ? AFGBuildableSubsystem::Get(World) : nullptr;
	if (!Bauten || !Brennstoff)
	{
		OutText = TEXT("kein Bau-Subsystem oder Brennstoff");
		return -1.f;
	}
	TArray<AFGBuildableGeneratorFuel*> Kraftwerke;
	Bauten->GetTypedBuildable<AFGBuildableGeneratorFuel>(Kraftwerke);
	AFGBuildableGeneratorFuel* Naechstes = nullptr;
	// zuerst leere Kraftwerke (je Brennstoff ein eigenes), dann das naechste
	for (int32 Runde = 0; Runde < 2 && !Naechstes; ++Runde)
	{
		for (AFGBuildableGeneratorFuel* K : Kraftwerke)
		{
			if (!K || !K->GetFuelInventory() || (Runde == 0 && !K->GetFuelInventory()->IsEmpty()))
			{
				continue;
			}
			if (!Naechstes || FVector::DistSquared(K->GetActorLocation(), Ort) < FVector::DistSquared(Naechstes->GetActorLocation(), Ort))
			{
				Naechstes = K;
			}
		}
	}
	if (!Naechstes || !Naechstes->GetFuelInventory())
	{
		OutText = TEXT("kein Brennstoff-Kraftwerk");
		return -1.f;
	}
	const int32 Rein = Naechstes->GetFuelInventory()->AddStack(FInventoryStack(Menge, Brennstoff), true);
	Naechstes->LoadFuel();   // Friend (AccessTransformers.ini): sonst laedt das Kraftwerk erst, wenn das Netz Strom abnimmt
	Pflege(World);
	const float MW = Naechstes->GetPowerProductionCapacity();
	OutText = FString::Printf(TEXT("%s: %d %s eingelegt, Brennstoff %s, %.0f MW"), *Naechstes->GetClass()->GetName(), Rein, *Brennstoff->GetName(),
		Naechstes->GetCurrentFuelClass() ? *Naechstes->GetCurrentFuelClass()->GetName() : TEXT("-"), MW);
	return MW;
}

// ---------------------------------------------------------------------------------------------------------------------------------
// 02.12.2026 (Marius, Entscheidung 6 zu Notizen/Konzept-Livetest-Punkte-2026-12-02.md, Abschnitt 3): Strombedarf in der Welle sichtbar.
// Abwehr-Bauten sind Maschinen (ATDTurretBase): sie ziehen ihren Strom beim Produzieren, und produziert wird nur mit Ziel/Arbeit -
// also in der Welle. In der Bauphase zeigt das Netz deshalb nur die Ruhelast, und die Sicherung fliegt erst in der Welle.
// Ausnahmen: Funkmast und Schildgenerator produzieren dauernd (StromNurInWelle false), die Teslaspule hat 15 MW Grundlast.
// ---------------------------------------------------------------------------------------------------------------------------------

namespace
{
	/** Kennung der eigenen Zeile in Beschreibungen (beide Sprachen), damit sie beim naechsten Laden wieder entfernt werden kann */
	const TCHAR* const TDStromZeileDe = TEXT("\n\nStrombedarf: ");
	const TCHAR* const TDStromZeileEn = TEXT("\n\nPower demand: ");
	const TCHAR* const TDAkkuZeileDe = TEXT("\n\nAkku im Einsatz: ");
	const TCHAR* const TDAkkuZeileEn = TEXT("\n\nPower Storage in operations: ");

	/** Text ohne eine frueher angehaengte eigene Zeile */
	FString TDStromOhneZeile(const FString& Text)
	{
		int32 Schnitt = INDEX_NONE;
		for (const TCHAR* Kennung : { TDStromZeileDe, TDStromZeileEn, TDAkkuZeileDe, TDAkkuZeileEn })
		{
			const int32 Pos = Text.Find(Kennung, ESearchCase::CaseSensitive, ESearchDir::FromEnd);
			if (Pos != INDEX_NONE && (Schnitt == INDEX_NONE || Pos < Schnitt))
			{
				Schnitt = Pos;
			}
		}
		return Schnitt == INDEX_NONE ? Text : Text.Left(Schnitt);
	}

	/** FText-Feld mDescription eines CDO neu setzen: eigene Zeile entfernen und (wenn nicht leer) die neue anhaengen */
	bool TDStromSetzeBeschreibung(UClass* Klasse, UClass* Basis, const FString& Zeile)
	{
		if (!Klasse || !Basis || !Klasse->IsChildOf(Basis))
		{
			return false;
		}
		FTextProperty* Feld = FindFProperty<FTextProperty>(Basis, TEXT("mDescription"));
		UObject* CDO = Klasse->GetDefaultObject();
		if (!Feld || !CDO)
		{
			return false;
		}
		const FString Alt = Feld->GetPropertyValue_InContainer(CDO).ToString();
		const FString Neu = TDStromOhneZeile(Alt) + Zeile;
		if (Neu == Alt)
		{
			return false;
		}
		Feld->SetPropertyValue_InContainer(CDO, FText::FromString(Neu));
		return true;
	}
}

bool FTDStrom::Bedarf(const UClass* BauKlasse, const UObject* WorldContext, float& OutWelle, float& OutRuhe, bool& bNurWelle)
{
	OutWelle = OutRuhe = 0.f;
	bNurWelle = true;
	if (!BauKlasse || !BauKlasse->IsChildOf(ATDTurretBase::StaticClass()))
	{
		return false;
	}
	const ATDTurretBase* Vorlage = BauKlasse->GetDefaultObject<ATDTurretBase>();
	if (!Vorlage || !Vorlage->RunsOnPower())
	{
		return false;
	}
	// CDO: ohne Welt, also ohne Forschung (Akkubank) und ohne Uebertakten - der Grundwert des Baus
	OutWelle = Vorlage->GetDefaultProducingPowerConsumption();
	OutRuhe = Vorlage->GetIdlePowerConsumption();
	bNurWelle = Vorlage->StromNurInWelle();
	return OutWelle > 0.f || OutRuhe > 0.f;
}

FString FTDStrom::BedarfText(const UClass* BauKlasse, const UObject* WorldContext)
{
	float Welle = 0.f, Ruhe = 0.f;
	bool bNurWelle = true;
	if (!Bedarf(BauKlasse, WorldContext, Welle, Ruhe, bNurWelle))
	{
		return FString();
	}
	if (BauKlasse->IsChildOf(ATDTeslaCoil::StaticClass()))
	{
		return TDF(TEXT("%.0f MW beim Aufladen in der Welle (mit Akkubank %.0f MW), sonst %.0f MW Grundlast. Die Strombilanz beim Wellenstart rechnet mit der Spitze."),
			TEXT("%.0f MW while charging during waves (%.0f MW with Battery Bank), otherwise %.0f MW idle. The power check at wave start counts the peak."),
			Welle, Welle * TDBalance::Wert(TEXT("Forschung.Akkubank.Faktor"), 0.5f), Ruhe);
	}
	if (!bNurWelle)
	{
		return TDF(TEXT("%.0f MW dauernd, auch in der Bauphase."), TEXT("%.0f MW constantly, also while building."), Welle);
	}
	return TDF(TEXT("%.0f MW, nur wenn er arbeitet (in der Welle, Gegner in Reichweite); in der Bauphase %.0f MW. Die Strombilanz beim Wellenstart rechnet mit der Spitze."),
		TEXT("%.0f MW, only while working (during waves, enemies in range); %.0f MW while building. The power check at wave start counts the peak."),
		Welle, Ruhe);
}

FString FTDStrom::LadenText(const FString& Key)
{
	UClass* BauKlasse = UTDEinsatzSubsystem::BauKlasseFuer(Key);
	if (!BauKlasse)
	{
		return FString();
	}
	if (BauKlasse->IsChildOf(AFGBuildablePowerStorage::StaticClass()))
	{
		return TDBalance::Wert(TEXT("Strom.AkkuNurInWelle"), 1.f) > 0.f
			? TDT(TEXT("ruht in der Bauphase, puffert nur Spitzen in der Welle"), TEXT("rests while building, only buffers peaks during waves"))
			: FString();
	}
	float Welle = 0.f, Ruhe = 0.f;
	bool bNurWelle = true;
	if (!Bedarf(BauKlasse, nullptr, Welle, Ruhe, bNurWelle))
	{
		return FString();
	}
	if (!bNurWelle)
	{
		return TDF(TEXT("Strom: %.0f MW dauernd"), TEXT("Power: %.0f MW constantly"), Welle);
	}
	// 27.12.2026: kurz halten - die Zeile steht im Kern-Laden links neben den Knoepfen (rund 250 Pixel)
	return TDF(TEXT("Strom: Welle %.0f MW, Bauphase %.0f MW"), TEXT("Power: waves %.0f MW, building %.0f MW"), Welle, Ruhe);
}

FString FTDStrom::BedarfKurz(const ATDTurretBase* Turm)
{
	if (!Turm || !Turm->RunsOnPower())
	{
		return FString();
	}
	// gebauter Turm: mit Uebertakten und Forschung (Teslaspule: Akkubank)
	const float Welle = Turm->GetProducingPowerConsumption();
	const float Ruhe = Turm->GetIdlePowerConsumption();
	if (!Turm->StromNurInWelle())
	{
		return TDF(TEXT("%.0f MW dauernd"), TEXT("%.0f MW constantly"), Welle);
	}
	return TDF(TEXT("%.0f MW nur in der Welle, Bauphase %.0f MW"), TEXT("%.0f MW only during waves, %.0f MW while building"), Welle, Ruhe);
}

int32 FTDStrom::ErgaenzeBeschreibungen(bool bEntfernen)
{
	int32 Geaendert = 0;
	for (const FString& Key : UTDEinsatzSubsystem::LadenSchluessel())
	{
		UClass* Beschreibung = nullptr;
		UClass* BauKlasse = UTDEinsatzSubsystem::BauKlasseFuer(Key, &Beschreibung);
		FString Zeile;
		bool bNurShop = false;
		if (BauKlasse && BauKlasse->IsChildOf(AFGBuildablePowerStorage::StaticClass()))
		{
			// Akku des Spiels: nur der Shop-Posten (den gibt es nur im Einsatz), die Beschreibung des Spiels bleibt unberuehrt
			bNurShop = true;
			if (!bEntfernen && TDBalance::Wert(TEXT("Strom.AkkuNurInWelle"), 1.f) > 0.f)
			{
				Zeile = (TDSprache::Englisch() ? TDAkkuZeileEn : TDAkkuZeileDe) + TDT(
					TEXT("ruht in der Bauphase (kein Laden, kein Entladen) und puffert nur Lastspitzen in der Welle. Kraftwerke müssen den Mittelwert der Welle tragen."),
					TEXT("rests while building (no charging, no discharging) and only buffers peaks during waves. Power plants must carry the wave's average load."));
			}
		}
		else if (!bEntfernen && BauKlasse)
		{
			const FString Satz = BedarfText(BauKlasse, nullptr);
			if (!Satz.IsEmpty())
			{
				Zeile = (TDSprache::Englisch() ? TDStromZeileEn : TDStromZeileDe) + Satz;
			}
		}
		if (!bNurShop && (bEntfernen || !Zeile.IsEmpty()))
		{
			// Baumenue: Gebaeude-Beschreibungen nehmen den Text der Baute (mUseDisplayNameAndDescription aus), sonst den eigenen
			Geaendert += TDStromSetzeBeschreibung(BauKlasse, AFGBuildable::StaticClass(), Zeile) ? 1 : 0;
			Geaendert += TDStromSetzeBeschreibung(Beschreibung, UFGItemDescriptor::StaticClass(), Zeile) ? 1 : 0;
		}
		if (bEntfernen || !Zeile.IsEmpty())
		{
			Geaendert += TDStromSetzeBeschreibung(TDShop::Posten(Key), UFGSchematic::StaticClass(), Zeile) ? 1 : 0;
		}
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Strom: Beschreibungen %s (%d Texte geaendert)"), bEntfernen ? TEXT("ohne Strombedarfs-Zeile") : TEXT("mit Strombedarf in der Welle"), Geaendert);
	return Geaendert;
}

float FTDStrom::Wellendauer(int32 Welle)
{
	return FMath::Max(10.f, TDBalance::Wert(TEXT("Strom.Bilanz.DauerGrund"), 50.f) + TDBalance::Wert(TEXT("Strom.Bilanz.DauerJeWelle"), 1.34f) * FMath::Max(1, Welle));
}

FString FTDStromNetz::VerbraucherText(int32 Hoechstens) const
{
	TArray<TPair<FString, FVector2f>> Liste;
	for (const TPair<FString, FVector2f>& P : JeArt)
	{
		Liste.Emplace(P.Key, P.Value);
	}
	Liste.Sort([](const TPair<FString, FVector2f>& A, const TPair<FString, FVector2f>& B) { return A.Value.Y > B.Value.Y; });
	TArray<FString> Teile;
	for (int32 i = 0; i < Liste.Num() && i < Hoechstens; ++i)
	{
		Teile.Add(FString::Printf(TEXT("%s x%d %.0f MW"), *Liste[i].Key, FMath::RoundToInt(Liste[i].Value.X), Liste[i].Value.Y));
	}
	if (Liste.Num() > Hoechstens)
	{
		Teile.Add(TEXT("..."));
	}
	return FString::Join(Teile, TEXT(", "));
}

TArray<FTDStromNetz> FTDStrom::Bilanz(UWorld* World, float Dauer)
{
	TArray<FTDStromNetz> Netze;
	if (!World)
	{
		return Netze;
	}
	TMap<UFGPowerCircuit*, int32> Index;
	// 1. Abwehr-Bauten mit Strombedarf je Netz: Spitze = Bedarf beim Arbeiten (mit Uebertakten), Standby zaehlt nicht
	for (TActorIterator<ATDTurretBase> It(World); It; ++It)
	{
		ATDTurretBase* T = *It;
		UFGPowerInfoComponent* Info = T && T->RunsOnPower() ? T->GetPowerInfo() : nullptr;
		UFGPowerCircuit* Netz = Info ? Info->GetPowerCircuit() : nullptr;
		if (!Netz || T->IsProductionPaused())
		{
			continue;
		}
		int32* I = Index.Find(Netz);
		if (!I)
		{
			FTDStromNetz Neu;
			Neu.Id = Netz->GetCircuitID();
			Neu.Wellendauer = Dauer;
			I = &Index.Add(Netz, Netze.Add(Neu));
		}
		FTDStromNetz& N = Netze[*I];
		const float Spitze = FMath::Max(T->GetProducingPowerConsumption(), T->GetIdlePowerConsumption());
		++N.Bauten;
		N.BautenSpitze += Spitze;
		N.BautenJetzt += Info->GetActualConsumption();
		const TSubclassOf<UFGItemDescriptor> Desc = T->GetBuiltWithDescriptor();
		const FString Name = Desc ? UFGItemDescriptor::GetItemName(Desc).ToString() : T->GetClass()->GetName();
		FVector2f& Art = N.JeArt.FindOrAdd(Name);
		Art.X += 1.f;
		Art.Y += Spitze;
	}
	if (Netze.Num() == 0)
	{
		return Netze;
	}
	// 2. Verbrauch des ganzen Netzes jetzt (Statistik des Spiels): was nicht von den Abwehr-Bauten kommt, ist Fabrik
	for (const TPair<UFGPowerCircuit*, int32>& P : Index)
	{
		FPowerCircuitStats Stat;
		P.Key->GetStats(Stat);
		FTDStromNetz& N = Netze[P.Value];
		N.Fabrik = FMath::Max(0.f, Stat.PowerConsumed - N.BautenJetzt);
	}
	// 3. Kraftwerke: Leistung, die das Kraftwerk liefern kann. Brennstoff-Kraftwerke nur mit Brennstoff (eingelegt oder im Eingang) -
	//    die Netz-Kapazitaet des Spiels zaehlt ein Kraftwerk erst, wenn es laeuft, und in der Bauphase fragt das Netz oft nichts ab.
	for (TActorIterator<AFGBuildableGenerator> It(World); It; ++It)
	{
		UFGPowerInfoComponent* Info = It->GetPowerInfo();
		const int32* I = Info && Info->GetPowerCircuit() ? Index.Find(Info->GetPowerCircuit()) : nullptr;
		if (!I)
		{
			continue;
		}
		if (const AFGBuildableGeneratorFuel* K = Cast<AFGBuildableGeneratorFuel>(*It))
		{
			if (!K->GetCurrentFuelClass() && (!K->GetFuelInventory() || K->GetFuelInventory()->IsEmpty()))
			{
				continue;
			}
		}
		const float MW = It->GetPowerProductionCapacity();
		if (MW > 0.f)
		{
			Netze[*I].Kraftwerke += MW;
			++Netze[*I].KraftwerkeZahl;
		}
	}
	// 4. Akkus: gespeicherte Energie, verteilt ueber die angenommene Wellendauer (das Spiel entlaedt ohne Grenze)
	for (TActorIterator<AFGBuildablePowerStorage> It(World); It; ++It)
	{
		UFGPowerInfoComponent* Info = It->GetPowerInfo();
		const int32* I = Info && Info->GetPowerCircuit() ? Index.Find(Info->GetPowerCircuit()) : nullptr;
		if (!I)
		{
			continue;
		}
		const UFGBatteryInfo* Akku = Info->GetBatteryInfo();
		Netze[*I].AkkuMWh += Akku ? Akku->GetPowerStore() : It->GetPowerStore();
	}
	for (FTDStromNetz& N : Netze)
	{
		N.AkkuMW = N.Wellendauer > 0.f ? N.AkkuMWh * 3600.f / N.Wellendauer : 0.f;
	}
	return Netze;
}

// ---------------------------------------------------------------------------------------------------------------------------------
// 02.12.2026 (Marius, Entscheidung 11 zu Notizen/Konzept-Livetest-Punkte-2026-12-02.md, Abschnitt 5.4-5.6): Akku ruht in der Bauphase.
// Im Einsatz hat die Bauphase keine Uhr: ein Akku lud dort umsonst voll und gab alles in der Welle ab (100 MWh in einer W30-Welle
// = 4000 MW, ersetzt 53 Kohlekraftwerke). Weg: UFGBatteryInfo::SetActive(false) (FGPowerInfoComponent.h). Die Batterie-Daten des
// Netzes (UFGBatteryInfo, Friend von UFGPowerCircuitGroup) tragen dafuer den Schalter mIsActive; die Netzrechnung soll inaktive
// Batterien weder laden noch entladen lassen (im Spiel noch nicht nachgemessen - Plan Akku-Bauphase).
// Das Spiel schaltet die Batterie selbst ueber den Produktionszustand des Speichers (Start/Stopp der Produktion); setzt es sie in
// der Bauphase wieder aktiv, schaltet dieser Takt sie erneut ab (Zaehler "wieder eingeschaltet"). Sicherheitsnetz: liegt die Ladung
// in der Bauphase ueber dem Stand beim Einschlafen, wird sie zurueckgesetzt und gezaehlt (Ziel 0 - sonst haelt SetActive nicht).
// In der Welle bekommt jeder Akku seinen Zustand des Spiels zurueck: er laedt aus echtem Ueberschuss und deckt Spitzen.
// ---------------------------------------------------------------------------------------------------------------------------------

int32 FTDStrom::PflegeAkkus(UWorld* World, bool bRuhen, FTDAkkuZustand& Z)
{
	if (!World)
	{
		return 0;
	}
	int32 Geaendert = 0, Geweckt = 0, Gekappt = 0;
	if (bRuhen)
	{
		for (TActorIterator<AFGBuildablePowerStorage> It(World); It; ++It)
		{
			UFGPowerInfoComponent* Info = It->GetPowerInfo();
			UFGBatteryInfo* Akku = Info ? Info->GetBatteryInfo() : nullptr;
			if (!Akku)
			{
				continue;
			}
			const TWeakObjectPtr<AActor> Schluessel(*It);
			FTDAkkuMerker* M = Z.Ruhend.Find(Schluessel);
			// 02.12. (Livetest0212b, Akku-Bauphase 14:19:52: Welle vorbei, 24 ms spaeter Akku in Ruhe, 84 ms spaeter Sicherung - die
			// Teslaspule lud ihren letzten Schuss noch mit 125 MW): ein Akku, der gerade entlaedt, deckt die laufende Spitze zu Ende und
			// schlaeft erst danach ein, hoechstens Strom.Akku.Nachlauf s (10) nach Wellenende. Laden kann er dabei nicht.
			if (!M && Akku->IsActive() && Akku->GetPowerInput() < -0.1f)
			{
				const double Jetzt = World->GetTimeSeconds();
				if (Z.NachlaufSeit < 0.0)
				{
					Z.NachlaufSeit = Jetzt;
					++Z.Nachlaeufe;
				}
				if (Jetzt - Z.NachlaufSeit < TDBalance::Wert(TEXT("Strom.Akku.Nachlauf"), 10.f))
				{
					continue;
				}
			}
			if (!M)
			{
				M = &Z.Ruhend.Add(Schluessel);
				M->Speicher = Akku->GetPowerStore();
				M->bVorher = Akku->IsActive();
				++Geaendert;
			}
			else if (Akku->IsActive())
			{
				++Geweckt;   // das Spiel hat ihn wieder eingeschaltet (z. B. Netz umgebaut)
			}
			Akku->SetActive(false);
			const float Jetzt = Akku->GetPowerStore();
			if (Jetzt > M->Speicher + 0.001f)
			{
				++Gekappt;
				Akku->SetPowerStore(M->Speicher);
			}
			else if (Jetzt < M->Speicher)
			{
				M->Speicher = Jetzt;   // weniger geworden (sollte inaktiv nicht passieren): nie wieder auffuellen
			}
		}
	}
	else
	{
		for (const TPair<TWeakObjectPtr<AActor>, FTDAkkuMerker>& P : Z.Ruhend)
		{
			AFGBuildablePowerStorage* S = Cast<AFGBuildablePowerStorage>(P.Key.Get());
			UFGPowerInfoComponent* Info = S ? S->GetPowerInfo() : nullptr;
			if (UFGBatteryInfo* Akku = Info ? Info->GetBatteryInfo() : nullptr)
			{
				// 02.12. (Livetest0212, Akku-Bauphase 13:23: "1 Akkus, 0 aktiv" die ganze Welle, Sicherung 14-mal): ein frisch gebauter Akku
				// war beim Einschlafen noch nicht im Netz (bVorher false), das Spiel schaltete ihn erst danach ein (Produktionsstart).
				// Der gemerkte Stand allein liess ihn in der Welle aus - der Produktionszustand des Speichers ist der Stand des Spiels.
				Akku->SetActive(P.Value.bVorher || S->IsProducing());
				++Geaendert;
			}
		}
		Z.Ruhend.Reset();
		Z.NachlaufSeit = -1.0;
	}
	Z.Gekappt += Gekappt;
	Z.Geweckt += Geweckt;
	// Wechsel und neue Akkus immer ins Log; Messwerte (wieder eingeschaltet, gekappt) je Bauphase hoechstens 5 Zeilen - die Summen
	// stehen in der Zeile beim naechsten Wechsel
	const bool bWechsel = Z.bRuht != bRuhen;
	Z.Meldungen = bWechsel ? 0 : Z.Meldungen;
	const bool bMesswert = (Geweckt > 0 || Gekappt > 0) && Z.Meldungen < 5;
	int32 Zahl = 0, Aktiv = 0;
	float Speicher = 0.f;
	if (bWechsel || Geaendert > 0 || bMesswert)
	{
		AkkuBericht(World, &Zahl, &Aktiv, &Speicher);
	}
	// 02.12. (Livetest0212): ohne Akku in der Welt keine Zeile - sonst stand sie bei jedem Wellenwechsel jedes Spielstands im Log
	if ((bWechsel || Geaendert > 0 || bMesswert) && Zahl > 0)
	{
		Z.Meldungen += bMesswert ? 1 : 0;
		UE_LOG(LogFicsitTD, Log, TEXT("Akku: %s - %d Akkus, %d aktiv, Ladung %.3f MWh (%d umgestellt, %d vom Spiel wieder eingeschaltet, Laden %d Mal gekappt; gesamt eingeschaltet %d, gekappt %d, Nachlauf nach Wellenende %d)"),
			bRuhen ? TEXT("ruht in der Bauphase") : TEXT("im Netz"), Zahl, Aktiv, Speicher, Geaendert, Geweckt, Gekappt, Z.Geweckt, Z.Gekappt, Z.Nachlaeufe);
	}
	Z.bRuht = bRuhen;
	return Geaendert;
}

FString FTDStrom::AkkuBericht(UWorld* World, int32* OutZahl, int32* OutAktiv, float* OutSpeicher)
{
	int32 Zahl = 0, Aktiv = 0, Laeuft = 0;
	float Speicher = 0.f, Eingang = 0.f, LadenMax = 0.f;
	FString Netz;
	if (World)
	{
		for (TActorIterator<AFGBuildablePowerStorage> It(World); It; ++It)
		{
			UFGPowerInfoComponent* Info = It->GetPowerInfo();
			const UFGBatteryInfo* Akku = Info ? Info->GetBatteryInfo() : nullptr;
			++Zahl;
			Aktiv += Akku && Akku->IsActive() ? 1 : 0;
			Laeuft += It->IsProducing() ? 1 : 0;
			Speicher += Akku ? Akku->GetPowerStore() : It->GetPowerStore();
			Eingang += Akku ? Akku->GetPowerInput() : 0.f;
			LadenMax += Akku ? Akku->GetPowerInputCapacity() : 0.f;
			// 02.12. (Livetest0212, Gegenprobe: aktiv, aber Eingang 0 MW): Netzwerte des ersten Akkus mitschreiben, um zu sehen,
			// ob das Netz ueberhaupt Kapazitaet fuer das Laden meldet
			if (Netz.IsEmpty() && Info && Info->GetPowerCircuit())
			{
				FPowerCircuitStats Stat;
				Info->GetPowerCircuit()->GetStats(Stat);
				Netz = FString::Printf(TEXT(", Netz: Kapazitaet %.0f MW, erzeugt %.1f MW, verbraucht %.1f MW, Akku-Eingang %.1f MW%s"),
					Stat.PowerProductionCapacity, Stat.PowerProduced, Stat.PowerConsumed, Stat.BatteryPowerInput,
					Info->GetPowerCircuit()->IsFuseTriggered() ? TEXT(", Sicherung AUS") : TEXT(""));
			}
		}
	}
	if (OutZahl) *OutZahl = Zahl;
	if (OutAktiv) *OutAktiv = Aktiv;
	if (OutSpeicher) *OutSpeicher = Speicher;
	return FString::Printf(TEXT("%d Akkus, %d aktiv (%d im Betrieb), Ladung %.3f MWh, Eingang %.1f MW (Laden hoechstens %.0f MW)%s"), Zahl, Aktiv, Laeuft, Speicher, Eingang, LadenMax,
		Netz.IsEmpty() ? (Zahl > 0 ? TEXT(", ohne Netz") : TEXT("")) : *Netz);
}
