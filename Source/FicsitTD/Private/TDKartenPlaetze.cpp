// FicsitTD 0.15 (Fahrplan-0.15 K6): Turmplaetze auf einer Karte - Platzregel, Einrasten, Belegung, Platzmarken. Siehe TDKartenPlaetze.h.

#include "TDKartenPlaetze.h"
#include "TDKarten.h"
#include "TDDefenseCore.h"
#include "TDTurretBase.h"
#include "TDBautenErweitert.h"
#include "TDLureBeacon.h"
#include "TDRepairStation.h"
#include "TDSlickPlate.h"
#include "TDBarrier.h"
#include "TDGate.h"
#include "TDDimensionalDepot.h"
#include "TDEinsatz.h"
#include "TDBalance.h"
#include "FicsitTDModule.h"
#include "FGCharacterPlayer.h"
#include "Equipment/FGBuildGun.h"
#include "Hologram/FGHologram.h"
#include "Buildables/FGBuildableFactoryBuilding.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace
{
	/** Belegung je Kern: Platz -> Turm, hoechstens alle 0,5 s neu gelesen (Hologramme pruefen jedes Bild) */
	struct FTDPlatzBelegung
	{
		TWeakObjectPtr<const ATDDefenseCore> Kern;
		double Zeit = -1.0;
		TMap<FIntPoint, TWeakObjectPtr<AFGBuildable>> Turm;
	};
	FTDPlatzBelegung GTDBelegung;

	/** Platzmarken: ein Traeger je Kern, je Platz vier Lampen (Name "P_<x>_<y>_<n>") */
	TWeakObjectPtr<AActor> GTDMarken;
	TWeakObjectPtr<const ATDDefenseCore> GTDMarkenKern;
	double GTDMarkenZeit = -1.0;
	int32 GTDMarkenSichtbar = 0;

	const TCHAR* TDKPLampe = TEXT("/FicsitTD/Buildings/BoltTurret/Mesh/SM_TD_StatusLight.SM_TD_StatusLight");

	const FTDKartenDaten* TDKPKarte(const ATDDefenseCore* Kern)
	{
		return Kern && Kern->IstKartenKern() ? TDKarten::Finde(Kern->mLaufKarte) : nullptr;
	}

	void TDKPLiesBelegung(const ATDDefenseCore* Kern)
	{
		const double Jetzt = FPlatformTime::Seconds();
		if (GTDBelegung.Kern.Get() == Kern && GTDBelegung.Zeit >= 0.0 && Jetzt - GTDBelegung.Zeit < 0.5)
		{
			return;
		}
		GTDBelegung.Kern = Kern;
		GTDBelegung.Zeit = Jetzt;
		GTDBelegung.Turm.Reset();
		UWorld* World = Kern ? Kern->GetWorld() : nullptr;
		if (!World || !TDKPKarte(Kern))
		{
			return;
		}
		const float Toleranz = TDBalance::Wert(TEXT("Karte.PlatzHoehe"), 2.f) * 100.f;
		for (TActorIterator<ATDTurretBase> It(World); It; ++It)
		{
			FIntPoint Z;
			if (TDKartenPlaetze::Zelle(Kern, It->GetActorLocation(), Z) && TDKartenPlaetze::Art(Kern, Z) == TEXT('T')
				&& FMath::Abs(It->GetActorLocation().Z - Kern->mKarteBlockOben) <= Toleranz && !GTDBelegung.Turm.Contains(Z))
			{
				GTDBelegung.Turm.Add(Z, *It);
			}
		}
	}

	bool TDKPImGebiet(const ATDDefenseCore* Kern, const FVector& Ort)
	{
		const FBox Gebiet = Kern->KartenGebiet();
		const float Rand = TDBalance::Wert(TEXT("Karte.GebietRand"), 4.f) * 100.f;
		return Gebiet.IsValid && Ort.X > Gebiet.Min.X - Rand && Ort.X < Gebiet.Max.X + Rand && Ort.Y > Gebiet.Min.Y - Rand && Ort.Y < Gebiet.Max.Y + Rand;
	}
}

bool TDKartenPlaetze::Zelle(const ATDDefenseCore* Kern, const FVector& Ort, FIntPoint& Out)
{
	const FTDKartenDaten* K = TDKPKarte(Kern);
	if (!K)
	{
		return false;
	}
	Out = FIntPoint(FMath::FloorToInt((Ort.X - Kern->mKarteUrsprung.X) / 800.f), FMath::FloorToInt((Ort.Y - Kern->mKarteUrsprung.Y) / 800.f));
	return Out.X >= 0 && Out.Y >= 0 && Out.X < K->Breite && Out.Y < K->Hoehe;
}

TCHAR TDKartenPlaetze::Art(const ATDDefenseCore* Kern, const FIntPoint& Z)
{
	const FTDKartenDaten* K = TDKPKarte(Kern);
	return K ? TDKarten::Zelle(*K, Z.X, Z.Y) : TEXT(' ');
}

FVector TDKartenPlaetze::Mitte(const ATDDefenseCore* Kern, const FIntPoint& Z)
{
	return Kern ? FVector(Kern->mKarteUrsprung.X + Z.X * 800.f + 400.f, Kern->mKarteUrsprung.Y + Z.Y * 800.f + 400.f, Kern->mKarteBlockOben) : FVector::ZeroVector;
}

bool TDKartenPlaetze::IstStuetzbau(const UClass* Klasse)
{
	return Klasse && (Klasse->IsChildOf(ATDRadioMast::StaticClass()) || Klasse->IsChildOf(ATDShieldGenerator::StaticClass())
		|| Klasse->IsChildOf(ATDDronePort::StaticClass()) || Klasse->IsChildOf(ATDFieldProjector::StaticClass())
		|| Klasse->IsChildOf(ATDLureBeacon::StaticClass()) || Klasse->IsChildOf(ATDRepairStation::StaticClass())
		|| Klasse->IsChildOf(ATDSlickPlate::StaticClass()) || Klasse->IsChildOf(ATDConductorWall::StaticClass()));
}

bool TDKartenPlaetze::IstKampfturm(const UClass* Klasse)
{
	return Klasse && Klasse->IsChildOf(ATDTurretBase::StaticClass()) && !IstStuetzbau(Klasse);
}

AFGBuildable* TDKartenPlaetze::TurmAuf(const ATDDefenseCore* Kern, const FIntPoint& Z, const AActor* Ausser)
{
	TDKPLiesBelegung(Kern);
	const TWeakObjectPtr<AFGBuildable>* Gefunden = GTDBelegung.Turm.Find(Z);
	AFGBuildable* Turm = Gefunden ? Gefunden->Get() : nullptr;
	if (Turm && Turm != Ausser)
	{
		return Turm;
	}
	if (!Turm || !Kern)
	{
		return nullptr;
	}
	// der gemerkte Turm ist der ausgenommene: steht noch ein zweiter auf demselben Platz? (Nachpruefung)
	const float Toleranz = TDBalance::Wert(TEXT("Karte.PlatzHoehe"), 2.f) * 100.f;
	for (TActorIterator<ATDTurretBase> It(Kern->GetWorld()); It; ++It)
	{
		FIntPoint Andere;
		if (*It != Ausser && Zelle(Kern, It->GetActorLocation(), Andere) && Andere == Z && FMath::Abs(It->GetActorLocation().Z - Kern->mKarteBlockOben) <= Toleranz)
		{
			return *It;
		}
	}
	return nullptr;
}

void TDKartenPlaetze::Zaehle(const ATDDefenseCore* Kern, int32& Plaetze, int32& Belegt)
{
	Plaetze = 0;
	Belegt = 0;
	const FTDKartenDaten* K = TDKPKarte(Kern);
	if (!K)
	{
		return;
	}
	TDKPLiesBelegung(Kern);
	for (int32 y = 0; y < K->Hoehe; ++y)
	{
		for (int32 x = 0; x < K->Breite; ++x)
		{
			if (TDKarten::Zelle(*K, x, y) == TEXT('T'))
			{
				++Plaetze;
				const TWeakObjectPtr<AFGBuildable>* T = GTDBelegung.Turm.Find(FIntPoint(x, y));
				Belegt += T && T->IsValid() ? 1 : 0;
			}
		}
	}
}

void TDKartenPlaetze::Veraltet()
{
	GTDBelegung.Zeit = -1.0;
	GTDMarkenZeit = -1.0;
}

FString TDKartenPlaetze::Grund(const ATDDefenseCore* Kern, const UClass* BauKlasse, const FVector& Ort, const AActor* Ausser)
{
	if (!TDKPKarte(Kern) || !BauKlasse || BauKlasse->IsChildOf(ATDDefenseCore::StaticClass()))
	{
		return FString();
	}
	// Entscheidung 6 (Marius 03.12.): Stuetzbauten auf Karten vorerst gesperrt - ueberall, nicht nur im Kartengebiet
	if (IstStuetzbau(BauKlasse))
	{
		return TEXT("KarteGesperrt");
	}
	if (IstKampfturm(BauKlasse))
	{
		FIntPoint Z;
		const float Toleranz = TDBalance::Wert(TEXT("Karte.PlatzHoehe"), 2.f) * 100.f;
		// ueber einem Platz (auf dem Block oder hoeher, z. B. auf den stehenden Turm gezielt): belegt geht vor der Hoehe
		if (Zelle(Kern, Ort, Z) && Art(Kern, Z) == TEXT('T') && Ort.Z >= Kern->mKarteBlockOben - Toleranz)
		{
			if (TurmAuf(Kern, Z, Ausser))
			{
				return TEXT("PlatzBelegt");
			}
			if (Ort.Z - Kern->mKarteBlockOben <= Toleranz)
			{
				return FString();
			}
		}
		return TEXT("NurPlatz");
	}
	// Mauern, Sperren, Tore, Fundamente, Rampen und Waende im Kartengebiet wuerden den Weg im Graben veraendern
	const bool bWegbau = BauKlasse->IsChildOf(AFGBuildableFactoryBuilding::StaticClass()) || BauKlasse->IsChildOf(ATDBarrier::StaticClass())
		|| BauKlasse->IsChildOf(ATDGate::StaticClass()) || BauKlasse->IsChildOf(ATDDimensionalDepot::StaticClass());
	if (bWegbau && TDKPImGebiet(Kern, Ort))
	{
		return TEXT("KarteNurTuerme");
	}
	return FString();
}

bool TDKartenPlaetze::Einrasten(AFGHologram* Holo)
{
	UWorld* World = Holo ? Holo->GetWorld() : nullptr;
	const UTDEinsatzSubsystem* Einsatz = World ? World->GetSubsystem<UTDEinsatzSubsystem>() : nullptr;
	const ATDDefenseCore* Kern = Einsatz && Einsatz->IstAktiv() && !Einsatz->IstFrei() ? Einsatz->GetKern() : nullptr;
	if (!TDKPKarte(Kern) || !IstKampfturm(Holo->GetBuildClass()) || TDBalance::Wert(TEXT("Karte.Einrasten"), 1.f) <= 0.f)
	{
		return false;
	}
	FIntPoint Z;
	const FVector Ort = Holo->GetActorLocation();
	// auf dem Block oder darueber (auch auf einen stehenden Turm gezielt, dann zeigt das Hologramm "Platz belegt" auf der Platzmitte),
	// nicht im Graben daneben oder unter dem Platz
	if (!Zelle(Kern, Ort, Z) || Art(Kern, Z) != TEXT('T') || Ort.Z < Kern->mKarteBlockOben - TDBalance::Wert(TEXT("Karte.PlatzHoehe"), 2.f) * 100.f)
	{
		return false;
	}
	FRotator Dreh = Holo->GetActorRotation();
	Dreh = FRotator(0.f, FMath::RoundToFloat(Dreh.Yaw / 90.f) * 90.f, 0.f);
	Holo->SetActorLocationAndRotation(Mitte(Kern, Z), Dreh);
	return true;
}

void TDKartenPlaetze::PflegeMarken(UWorld* World, const ATDDefenseCore* Kern, bool bAktiv)
{
	const FTDKartenDaten* K = bAktiv ? TDKPKarte(Kern) : nullptr;
	if (!World || !K || TDBalance::Wert(TEXT("Karte.Marken"), 1.f) <= 0.f)
	{
		if (AActor* Alt = GTDMarken.Get())
		{
			Alt->SetActorHiddenInGame(true);
		}
		GTDMarkenSichtbar = 0;
		return;
	}
	// anlegen (einmal je Kern): je Platz vier Lampen in den Ecken, gruen = hier darf ein Turm hin
	if (!GTDMarken.IsValid() || GTDMarkenKern.Get() != Kern)
	{
		if (AActor* Alt = GTDMarken.Get())
		{
			Alt->Destroy();
		}
		UStaticMesh* Modell = LoadObject<UStaticMesh>(nullptr, TDKPLampe);
		AActor* Traeger = Modell ? World->SpawnActor<AActor>(AActor::StaticClass(), FTransform(Kern->GetActorLocation())) : nullptr;
		if (!Traeger)
		{
			return;
		}
		USceneComponent* Wurzel = NewObject<USceneComponent>(Traeger, TEXT("Wurzel"));
		Traeger->SetRootComponent(Wurzel);
		Wurzel->RegisterComponent();
		Traeger->SetActorLocation(Kern->GetActorLocation());
		Traeger->Tags.Add(TEXT("TDPlatzMarken"));
		const FLinearColor Gruen = FLinearColor(FColor(150, 215, 125));
		const float Groesse = TDBalance::Wert(TEXT("Karte.MarkenGroesse"), 4.f);
		const float Ecke = TDBalance::Wert(TEXT("Karte.MarkenEcke"), 3.f) * 100.f;
		int32 Plaetze = 0;
		for (int32 y = 0; y < K->Hoehe; ++y)
		{
			for (int32 x = 0; x < K->Breite; ++x)
			{
				if (TDKarten::Zelle(*K, x, y) != TEXT('T'))
				{
					continue;
				}
				++Plaetze;
				const FVector M = Mitte(Kern, FIntPoint(x, y)) + FVector(0.f, 0.f, 15.f);
				static const FVector2D Ecken[] = { { 1, 1 }, { -1, 1 }, { -1, -1 }, { 1, -1 } };
				for (int32 n = 0; n < 4; ++n)
				{
					UStaticMeshComponent* L = NewObject<UStaticMeshComponent>(Traeger, *FString::Printf(TEXT("P_%d_%d_%d"), x, y, n));
					L->SetStaticMesh(Modell);
					L->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					L->SetCanEverAffectNavigation(false);
					L->SetCastShadow(false);
					L->SetWorldScale3D(FVector(Groesse));
					L->SetupAttachment(Wurzel);
					L->RegisterComponent();
					L->SetWorldLocation(M + FVector(Ecken[n].X * Ecke, Ecken[n].Y * Ecke, 0.f));
					if (UMaterialInstanceDynamic* Mat = L->GetNumMaterials() > 1 ? L->CreateDynamicMaterialInstance(1) : nullptr)
					{
						Mat->SetVectorParameterValue(TEXT("Farbe"), Gruen);
						Mat->SetScalarParameterValue(TEXT("Leuchtkraft"), TDBalance::Wert(TEXT("Einsatz.Ring.Leuchtkraft"), 80.f));
					}
				}
			}
		}
		Traeger->SetActorHiddenInGame(true);
		GTDMarken = Traeger;
		GTDMarkenKern = Kern;
		GTDMarkenZeit = -1.0;
		UE_LOG(LogFicsitTD, Log, TEXT("Platzmarken: Karte %s, %d Plaetze mit je 4 Lampen"), K->Id, Plaetze);
	}
	// sichtbar im Baumodus der Bau-Pistole (oder fuer Tests immer, wie die Ringsignale)
	bool bBaumodus = TDBalance::Wert(TEXT("Einsatz.Ring.SignaleImmer"), 0.f) > 0.f;
	if (!bBaumodus)
	{
		const APlayerController* PC = World->GetFirstPlayerController();
		const AFGCharacterPlayer* Spieler = PC ? Cast<AFGCharacterPlayer>(PC->GetPawn()) : nullptr;
		AFGBuildGun* Pistole = Spieler ? Spieler->GetBuildGun() : nullptr;
		bBaumodus = Pistole && Pistole->IsEquipped() && Pistole->IsInState(EBuildGunState::BGS_BUILD);
	}
	AActor* Traeger = GTDMarken.Get();
	if (!Traeger)
	{
		return;
	}
	if (Traeger->IsHidden() == bBaumodus)
	{
		Traeger->SetActorHiddenInGame(!bBaumodus);
		GTDMarkenZeit = -1.0;
	}
	if (!bBaumodus)
	{
		GTDMarkenSichtbar = 0;
		return;
	}
	// belegte Plaetze ausblenden (Belegung hoechstens alle 0,5 s)
	const double Jetzt = FPlatformTime::Seconds();
	if (GTDMarkenZeit >= 0.0 && Jetzt - GTDMarkenZeit < 0.5)
	{
		return;
	}
	GTDMarkenZeit = Jetzt;
	TDKPLiesBelegung(Kern);
	int32 Sichtbar = 0;
	TInlineComponentArray<UStaticMeshComponent*> Lampen(Traeger);
	for (UStaticMeshComponent* L : Lampen)
	{
		TArray<FString> Teile;
		if (!L || L->GetName().ParseIntoArray(Teile, TEXT("_")) != 4 || Teile[0] != TEXT("P"))
		{
			continue;
		}
		const int32 x = FCString::Atoi(*Teile[1]), y = FCString::Atoi(*Teile[2]), n = FCString::Atoi(*Teile[3]);
		const TWeakObjectPtr<AFGBuildable>* T = GTDBelegung.Turm.Find(FIntPoint(x, y));
		const bool bFrei = !(T && T->IsValid());
		if (L->IsVisible() != bFrei)
		{
			L->SetVisibility(bFrei);
		}
		Sichtbar += bFrei && n == 0 ? 1 : 0;
	}
	GTDMarkenSichtbar = Sichtbar;
}

int32 TDKartenPlaetze::SichtbareMarken()
{
	const AActor* Traeger = GTDMarken.Get();
	return Traeger && !Traeger->IsHidden() ? GTDMarkenSichtbar : 0;
}
