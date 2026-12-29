#include "TDWaveSubsystem.h"
#include "TDKarten.h"
#include "TDKartenProbe.h"
#include "TDKartenPlaetze.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TDNetz.h"
#include "TDStrom.h"
#include "Engine/OverlapResult.h"
#include "TDFlieger.h"
#include "TDAda.h"
#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/StaticMeshActor.h"
#include "NavModifierComponent.h"
#include "NavAreas/NavArea_Null.h"
#include "TDSprache.h"
#include "TDChat.h"
#include "TDSicherheitsnetz.h"
#include "TDKernplatz.h"
#include "TDLaufProtokoll.h"
#include "FGItemPickup.h"
#include "TDBalance.h"
#include "TDForschung.h"
#include "TDWellenStatistik.h"
#include "TDEinsatz.h"
#include "Buildables/FGBuildable.h"
#include "FGMapManager.h"
#include "FGMapMarker.h"
#include "FGIconDatabaseSubsystem.h"
#include "Resources/FGItemDescriptor.h"
#include "FicsitTDModule.h"
#include "TDDamageable.h"
#include "TDDecoy.h"
#include "TDTurretBase.h"
#include "TDDefenseCore.h"
#include "FGChatManager.h"
#include "FGHealthComponent.h"
#include "FGCreatureSubsystem.h"
#include "HAL/IConsoleManager.h"
#include "Camera/PlayerCameraManager.h"
#include "UObject/UObjectGlobals.h"
#include "Misc/CoreDelegates.h"

/** T2h: Zahl der Speicherbereinigungen (Garbage Collection) seit Spielstart */
static int32 GTDSpeicherbereinigungen = 0;

/** T2i: Tick-Sonde, die zu Beginn ihrer Tick-Gruppe (hohe Prioritaet) einen Zeitstempel setzt */
struct FTDPhasenSonde : public FTickFunction
{
	TWeakObjectPtr<UTDWaveSubsystem> Ziel;
	int32 Phase = 0;
	virtual void ExecuteTick(float DeltaTime, ELevelTick TickType, ENamedThreads::Type CurrentThread, const FGraphEventRef& MyCompletionGraphEvent) override
	{
		if (UTDWaveSubsystem* Z = Ziel.Get())
		{
			Z->Stempel(Phase);
		}
	}
	virtual FString DiagnosticMessage() override { return TEXT("FicsitTD Phasensonde"); }
};

/** Phasen: 0 Bildbeginn, 1 Weltstart, 2 TG_PrePhysics, 3 TG_DuringPhysics, 4 TG_PostPhysics, 5 TG_PostUpdateWork, 6 Welt fertig, 7 Bildende */
static const TCHAR* const GTDPhasenNamen[] = {
	TEXT("Vorlauf"), TEXT("Weltstart"), TEXT("VorPhysik"), TEXT("Physik"), TEXT("NachPhysik+Timer"), TEXT("Nacharbeit"), TEXT("Zeichnen"), TEXT("Bildwechsel") };
#include "Components/SkeletalMeshComponent.h"
#include "TDLeistung.h"
#include "RenderTimer.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/DamageType.h"
#include "DynamicRHI.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "TDDefenseWall.h"
#include "TDNavFilter.h"
#include "TDGegnerHirn.h"
#include "TDPionier.h"
#include "TDEinsatz.h"
#include "FGWaterVolume.h"
#include "TDTestWall.h"
#include "AI/FGCreatureController.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Creature/FGCreature.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "FGRecipe.h"
#include "FGRecipeManager.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TDKernTerminal.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"

static const FName CreaturePath(TEXT("/Game/FactoryGame/Character/Creature"));

/** Immer frei: was der Einsatz von Anfang an braucht (Kern, Mauer, Bolzenturm mit Bolzen, Notrezept Rohbolzen) */
static const TCHAR* GrundRezepte[] = {
	TEXT("/FicsitTD/Buildings/DefenseCore/Recipe_TD_DefenseCore.Recipe_TD_DefenseCore_C"),
	TEXT("/FicsitTD/Buildings/DefenseWall/Recipe_TD_DefenseWall.Recipe_TD_DefenseWall_C"),
	TEXT("/FicsitTD/Buildings/BoltTurret/Recipe_TD_BoltTurret.Recipe_TD_BoltTurret_C"),
	TEXT("/FicsitTD/Buildings/BoltTurret/Recipe_TD_Shoot_SpikedRebar.Recipe_TD_Shoot_SpikedRebar_C"),
	TEXT("/FicsitTD/Recipes/Recipe_TD_Rohbolzen.Recipe_TD_Rohbolzen_C"),
};

/** Sandkasten: alle uebrigen TD-Rezepte. Im Einsatz kommen sie ueber das MAM; frei per /td freischalten, /td kern start, /td einsatz frei an */
static const TCHAR* SandkastenRezepte[] = {
	TEXT("/FicsitTD/Buildings/BoltTurret/Recipe_TD_Shoot_Explosive.Recipe_TD_Shoot_Explosive_C"),
	TEXT("/FicsitTD/Buildings/BoltTurret/Recipe_TD_Shoot_Stunshot.Recipe_TD_Shoot_Stunshot_C"),
	TEXT("/FicsitTD/Buildings/BoltTurret/Recipe_TD_Shoot_Spreadshot.Recipe_TD_Shoot_Spreadshot_C"),
	TEXT("/FicsitTD/Buildings/NobeliskLauncher/Recipe_TD_NobeliskLauncher.Recipe_TD_NobeliskLauncher_C"),
	TEXT("/FicsitTD/Buildings/NobeliskLauncher/Recipe_TD_Nobelisk_Explosive.Recipe_TD_Nobelisk_Explosive_C"),
	TEXT("/FicsitTD/Buildings/NobeliskLauncher/Recipe_TD_Nobelisk_Gas.Recipe_TD_Nobelisk_Gas_C"),
	TEXT("/FicsitTD/Buildings/NobeliskLauncher/Recipe_TD_Nobelisk_Pulse.Recipe_TD_Nobelisk_Pulse_C"),
	TEXT("/FicsitTD/Buildings/NobeliskLauncher/Recipe_TD_Nobelisk_Cluster.Recipe_TD_Nobelisk_Cluster_C"),
	TEXT("/FicsitTD/Buildings/NobeliskLauncher/Recipe_TD_Nobelisk_Nuke.Recipe_TD_Nobelisk_Nuke_C"),
	TEXT("/FicsitTD/Buildings/Gate/Recipe_TD_Gate.Recipe_TD_Gate_C"),
	TEXT("/FicsitTD/Buildings/LureBeacon/Recipe_TD_LureBeacon.Recipe_TD_LureBeacon_C"),
	TEXT("/FicsitTD/Buildings/LureBeacon/Recipe_TD_Lure_Coal.Recipe_TD_Lure_Coal_C"),
	TEXT("/FicsitTD/Buildings/SlickPlate/Recipe_TD_SlickPlate.Recipe_TD_SlickPlate_C"),
	TEXT("/FicsitTD/Buildings/SlickPlate/Recipe_TD_Slick_HeavyOil.Recipe_TD_Slick_HeavyOil_C"),
	TEXT("/FicsitTD/Buildings/ConductorWall/Recipe_TD_ConductorWall.Recipe_TD_ConductorWall_C"),
	TEXT("/FicsitTD/Buildings/ConductorWall/Recipe_TD_Zaun_Strom.Recipe_TD_Zaun_Strom_C"),
	TEXT("/FicsitTD/Buildings/RadioMast/Recipe_TD_RadioMast.Recipe_TD_RadioMast_C"),
	TEXT("/FicsitTD/Buildings/RadioMast/Recipe_TD_Funk_Strom.Recipe_TD_Funk_Strom_C"),
	TEXT("/FicsitTD/Buildings/ShieldGenerator/Recipe_TD_ShieldGenerator.Recipe_TD_ShieldGenerator_C"),
	TEXT("/FicsitTD/Buildings/ShieldGenerator/Recipe_TD_Schild_Strom.Recipe_TD_Schild_Strom_C"),
	TEXT("/FicsitTD/Buildings/FlakTurret/Recipe_TD_FlakTurret.Recipe_TD_FlakTurret_C"),
	TEXT("/FicsitTD/Buildings/FlakTurret/Recipe_TD_Flak_Shoot.Recipe_TD_Flak_Shoot_C"),
	TEXT("/FicsitTD/Buildings/FieldProjector/Recipe_TD_FieldProjector.Recipe_TD_FieldProjector_C"),
	TEXT("/FicsitTD/Buildings/FieldProjector/Recipe_TD_Feld_SAM.Recipe_TD_Feld_SAM_C"),
	TEXT("/FicsitTD/Buildings/SingularityLauncher/Recipe_TD_SingularityLauncher.Recipe_TD_SingularityLauncher_C"),
	TEXT("/FicsitTD/Buildings/SingularityLauncher/Recipe_TD_Singularitaet_Ficsonium.Recipe_TD_Singularitaet_Ficsonium_C"),
	TEXT("/FicsitTD/Recipes/Recipe_TD_FlakKanister.Recipe_TD_FlakKanister_C"),
	TEXT("/FicsitTD/Buildings/DronePort/Recipe_TD_DronePort.Recipe_TD_DronePort_C"),
	TEXT("/FicsitTD/Buildings/DronePort/Recipe_TD_Drohne_Reparatur.Recipe_TD_Drohne_Reparatur_C"),
	TEXT("/FicsitTD/Buildings/DronePort/Recipe_TD_Drohne_ReparaturVerstaerkt.Recipe_TD_Drohne_ReparaturVerstaerkt_C"),
	TEXT("/FicsitTD/Buildings/DronePort/Recipe_TD_Drohne_Kampf.Recipe_TD_Drohne_Kampf_C"),
	TEXT("/FicsitTD/Buildings/GunTurret/Recipe_TD_Gun_Panzer.Recipe_TD_Gun_Panzer_C"),
	TEXT("/FicsitTD/Buildings/GunTurret/Recipe_TD_Gun_Brand.Recipe_TD_Gun_Brand_C"),
	TEXT("/FicsitTD/Recipes/Recipe_TD_PatronePanzer.Recipe_TD_PatronePanzer_C"),
	TEXT("/FicsitTD/Recipes/Recipe_TD_PatroneBrand.Recipe_TD_PatroneBrand_C"),
	TEXT("/FicsitTD/Buildings/GunTurret/Recipe_TD_GunTurret.Recipe_TD_GunTurret_C"),
	TEXT("/FicsitTD/Buildings/GunTurret/Recipe_TD_Gun_Standard.Recipe_TD_Gun_Standard_C"),
	TEXT("/FicsitTD/Buildings/GunTurret/Recipe_TD_Gun_Homing.Recipe_TD_Gun_Homing_C"),
	TEXT("/FicsitTD/Buildings/GunTurret/Recipe_TD_Gun_Turbo.Recipe_TD_Gun_Turbo_C"),
	TEXT("/FicsitTD/Buildings/TeslaCoil/Recipe_TD_TeslaCoil.Recipe_TD_TeslaCoil_C"),
	TEXT("/FicsitTD/Buildings/TeslaCoil/Recipe_TD_Tesla_Discharge.Recipe_TD_Tesla_Discharge_C"),
	TEXT("/FicsitTD/Buildings/FlameTurret/Recipe_TD_FlameTurret.Recipe_TD_FlameTurret_C"),
	TEXT("/FicsitTD/Buildings/FlameTurret/Recipe_TD_Flame_Fuel.Recipe_TD_Flame_Fuel_C"),
	TEXT("/FicsitTD/Buildings/FlameTurret/Recipe_TD_Flame_Biofuel.Recipe_TD_Flame_Biofuel_C"),
	TEXT("/FicsitTD/Buildings/FlameTurret/Recipe_TD_Flame_Turbo.Recipe_TD_Flame_Turbo_C"),
	TEXT("/FicsitTD/Buildings/FlameTurret/Recipe_TD_Flame_Rocket.Recipe_TD_Flame_Rocket_C"),
	TEXT("/FicsitTD/Buildings/FlameTurret/Recipe_TD_Flame_Ionized.Recipe_TD_Flame_Ionized_C"),
	TEXT("/FicsitTD/Recipes/Recipe_TD_Explosivbolzen.Recipe_TD_Explosivbolzen_C"),
	TEXT("/FicsitTD/Recipes/Recipe_TD_Streubolzen.Recipe_TD_Streubolzen_C"),
	TEXT("/FicsitTD/Recipes/Recipe_TD_Patrone.Recipe_TD_Patrone_C"),
	TEXT("/FicsitTD/Buildings/BoltTurret/Recipe_TD_Shoot_Durchschlag.Recipe_TD_Shoot_Durchschlag_C"),
	TEXT("/FicsitTD/Recipes/Recipe_TD_Durchschlagbolzen.Recipe_TD_Durchschlagbolzen_C"),
	TEXT("/FicsitTD/Recipes/Recipe_TD_Schockbolzen.Recipe_TD_Schockbolzen_C"),
	TEXT("/FicsitTD/Recipes/Recipe_TD_Zielsuchmunition.Recipe_TD_Zielsuchmunition_C"),
	TEXT("/FicsitTD/Recipes/Recipe_TD_Turbomunition.Recipe_TD_Turbomunition_C"),
};

TArray<FSoftClassPath> UTDWaveSubsystem::FindCreatureClasses()
{
	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	TArray<FAssetData> Assets;
	Registry.GetAssetsByPath(CreaturePath, Assets, true);

	TSet<FString> Seen;
	TArray<FSoftClassPath> Result;
	for (const FAssetData& Asset : Assets)
	{
		FString Name = Asset.AssetName.ToString();
		if (!Name.StartsWith(TEXT("Char_")))
		{
			continue;
		}
		Name.RemoveFromEnd(TEXT("_C"));
		const FString ClassPath = FString::Printf(TEXT("%s.%s_C"), *Asset.PackageName.ToString(), *Name);
		if (!Seen.Contains(ClassPath))
		{
			Seen.Add(ClassPath);
			Result.Add(FSoftClassPath(ClassPath));
		}
	}
	// Kurze Namen zuerst, damit "Spitter" den normalen Spitter vor Varianten findet
	Result.Sort([](const FSoftClassPath& A, const FSoftClassPath& B)
	{
		const FString NA = A.GetAssetName(), NB = B.GetAssetName();
		return NA.Len() != NB.Len() ? NA.Len() < NB.Len() : NA < NB;
	});
	return Result;
}

int32 UTDWaveSubsystem::SpawnWave(TSubclassOf<AFGCreature> CreatureClass, int32 Count, float DistanceCm, const FVector& Center, AActor* Target)
{
	TD_NUR_SERVER(0)
	UWorld* World = GetWorld();
	if (!World || !CreatureClass)
	{
		return 0;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	int32 Spawned = 0;
	const float StartAngle = FMath::FRandRange(0.f, 360.f);
	for (int32 i = 0; i < Count; ++i)
	{
		// Im Halbkreis verteilt, damit alle grob aus einer Richtung kommen
		const float Angle = FMath::DegreesToRadians(StartAngle + 180.f * i / FMath::Max(1, Count - 1));
		FVector Location = Center + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * DistanceCm;

		FHitResult Hit;
		FCollisionQueryParams Query(TEXT("FicsitTDGround"), false);
		if (World->LineTraceSingleByChannel(Hit, Location + FVector(0, 0, 10000.f), Location - FVector(0, 0, 20000.f), ECC_Visibility, Query))
		{
			Location = Hit.ImpactPoint + FVector(0, 0, 150.f);
		}

		const FRotator Facing = (Center - Location).GetSafeNormal2D().Rotation();
		AFGCreature* Creature = World->SpawnActor<AFGCreature>(CreatureClass, Location, Facing, Params);
		if (!Creature)
		{
			UE_LOG(LogFicsitTD, Warning, TEXT("Spawn fehlgeschlagen: %s bei %s"), *CreatureClass->GetName(), *Location.ToString());
			continue;
		}
		if (!Creature->GetController())
		{
			Creature->SpawnDefaultController();
		}
		// Nicht vom Kreatur-System wegen Entfernung despawnen lassen
		Creature->SetIsPersistent(true);
		KeinLoot(Creature);

		FTDWellenGegner Gegner;
		Gegner.Kreatur = Creature;
		Gegner.Ziel = Target;
		Gegner.bMauer = Target == nullptr;
		mGegner.Add(Gegner);
		++Spawned;
	}

	UE_LOG(LogFicsitTD, Log, TEXT("Welle: %d/%d x %s, Abstand %.0f m, Ziel %s"), Spawned, Count, *CreatureClass->GetName(), DistanceCm / 100.f,
		Target ? *Target->GetName() : TEXT("Mauer-Koeder"));
	mZeitBisSteuerung = 0.f;
	return Spawned;
}

ATDTestWall* UTDWaveSubsystem::SpawnWall(const FVector& GroundLocation, const FRotator& Rotation, float MaxHealth)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ATDTestWall* Wall = World->SpawnActor<ATDTestWall>(ATDTestWall::StaticClass(), GroundLocation + FVector(0, 0, 200.f), Rotation, Params);
	if (Wall)
	{
		Wall->Init(MaxHealth);
		mTestMauern.Add(Wall);
	}
	return Wall;
}

AActor* UTDWaveSubsystem::FindNearestDefense(const FVector& Location) const
{
	const ATDDecoy* Decoy = Cast<ATDDecoy>(NaechsterKoeder(Location));
	return Decoy ? Decoy->GetActiveTarget() : nullptr;
}

AActor* UTDWaveSubsystem::NaechsterKoeder(const FVector& Location) const
{
	AActor* Best = nullptr;
	float BestDist = TNumericLimits<float>::Max();
	for (TActorIterator<ATDDecoy> It(GetWorld()); It; ++It)
	{
		ATDDecoy* Decoy = *It;
		// 16.11. (Nachpruefung F9): ein zweiter Kern am Gegnerweg ist kein Ziel - nur der Kern dieses Laufs
		const ATDDefenseCore* AndererKern = Decoy ? Cast<ATDDefenseCore>(Decoy->GetActiveTarget()) : nullptr;
		if (IsValid(Decoy) && Decoy->GetActiveTarget() && !(AndererKern && AndererKern != mKern.Get()))
		{
			const float Dist = FVector::DistSquared(Decoy->GetActorLocation(), Location);
			if (Dist < BestDist)
			{
				BestDist = Dist;
				Best = Decoy;
			}
		}
	}
	return Best;
}

AActor* UTDWaveSubsystem::KernKoeder(const FVector& Location) const
{
	const ATDDefenseCore* Kern = mKern.Get();
	AActor* Best = nullptr;
	float BestDist = TNumericLimits<float>::Max();
	for (TActorIterator<ATDDecoy> It(GetWorld()); It; ++It)
	{
		if (IsValid(*It) && Kern && It->GetActiveTarget() == Kern)
		{
			const float Dist = FVector::DistSquared(It->GetActorLocation(), Location);
			if (Dist < BestDist)
			{
				BestDist = Dist;
				Best = *It;
			}
		}
	}
	return Best;
}

AActor* UTDWaveSubsystem::ZielFuer(const FTDWellenGegner& Gegner) const
{
	const AFGCreature* Creature = Gegner.Kreatur.Get();
	if (!Creature)
	{
		return nullptr;
	}
	if (Gegner.bKern)
	{
		// Was im Weg steht (Mauern, Tuerme im Umkreis von 25 m) zuerst, sonst zum Kern
		AActor* Nah = NaechsterKoeder(Creature->GetActorLocation());
		if (Nah && FVector::Dist(Nah->GetActorLocation(), Creature->GetActorLocation()) < 2500.f)
		{
			return Nah;
		}
		return KernKoeder(Creature->GetActorLocation());
	}
	return Gegner.bMauer ? NaechsterKoeder(Creature->GetActorLocation()) : Gegner.Ziel.Get();
}

TArray<AFGCreature*> UTDWaveSubsystem::GetLivingWaveCreatures() const
{
	TArray<AFGCreature*> Result;
	for (const FTDWellenGegner& Gegner : mGegner)
	{
		AFGCreature* Creature = Gegner.Kreatur.Get();
		if (Creature && Creature->IsAliveAndWell())
		{
			Result.Add(Creature);
		}
	}
	return Result;
}

int32 UTDWaveSubsystem::StopAll()
{
	TD_NUR_SERVER(0)
	int32 Removed = 0;
	for (const FTDWellenGegner& Gegner : mGegner)
	{
		if (AFGCreature* Creature = Gegner.Kreatur.Get())
		{
			if (AController* Controller = Creature->GetController())
			{
				Controller->Destroy();
			}
			Creature->Destroy();
			++Removed;
		}
	}
	mGegner.Reset();
	EntferneFlieger();
	return Removed;
}

int32 UTDWaveSubsystem::RemoveWalls()
{
	int32 Removed = 0;
	for (const TWeakObjectPtr<ATDTestWall>& Weak : mTestMauern)
	{
		if (ATDTestWall* Wall = Weak.Get())
		{
			Wall->Destroy();
			++Removed;
		}
	}
	mTestMauern.Reset();
	return Removed;
}

void UTDWaveSubsystem::SteuereKreaturen()
{
	mGegner.RemoveAll([](const FTDWellenGegner& G) { return !G.Kreatur.IsValid() || !G.Kreatur->IsAliveAndWell(); });

	TArray<APawn*> Spieler;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (APawn* Pawn = It->IsValid() ? (*It)->GetPawn() : nullptr)
		{
			Spieler.Add(Pawn);
		}
	}

	for (const FTDWellenGegner& Gegner : mGegner)
	{
		if (Gegner.bKern)
		{
			continue;   // Kern-Gegner denken selbst (UTDGegnerHirn)
		}
		AFGCreature* Creature = Gegner.Kreatur.Get();
		AFGCreatureController* AI = Creature ? Cast<AFGCreatureController>(Creature->GetController()) : nullptr;
		AActor* Target = ZielFuer(Gegner);
		if (!AI || !Target)
		{
			continue; // keine Mauer mehr: Gegner machen auf eigene Faust weiter
		}
		if (Gegner.bMauer)
		{
			// Spieler-Aggro unterdruecken, damit sie bei der Verteidigung bleiben
			for (APawn* Pawn : Spieler)
			{
				AI->SetAggroForTarget(Pawn, 0.f, false);
			}
		}
		AI->SetAggroForTarget(Target, FMath::Max(Creature->GetMaximumAggroLevel(), 1.f), true);
		AI->SetCurrentTarget(Target);
		if (Modus == ETDSteuerModus::Laufen && !AI->CheckCurrentState(static_cast<int32>(ECreatureState::CS_Fight)))
		{
			AI->MoveToActor(Target, 150.f);
		}
	}
}

void UTDWaveSubsystem::SchalteSandkastenFrei()
{
	TD_NUR_SERVER()
	AFGRecipeManager* Manager = AFGRecipeManager::Get(GetWorld());
	int32 Anzahl = 0;
	for (const TCHAR* Pfad : SandkastenRezepte)
	{
		if (UClass* Recipe = Manager ? LoadClass<UFGRecipe>(nullptr, Pfad) : nullptr)
		{
			Manager->AddAvailableRecipe(Recipe);
			++Anzahl;
		}
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Sandkasten: %d TD-Rezepte freigeschaltet"), Anzahl);
}

void UTDWaveSubsystem::SchalteRezepteFrei()
{
	AFGRecipeManager* Manager = AFGRecipeManager::Get(GetWorld());
	if (!Manager)
	{
		return; // noch nicht da, naechster Versuch spaeter
	}
	// 0.11 (Modus Aus, Marius 15.11.): Grundrezepte (Kern, Mauer, Bolzenturm, Rohbolzen) nur, wenn FicsitTD in dieser Welt
	// aktiv ist. Sonst alle 2 s erneut pruefen - der Modus kann per /td modus einsatz nachgestellt werden.
	if (!UTDKernplatz::ModAktiv(this))
	{
		if (!mModusAusGemeldet)
		{
			mModusAusGemeldet = true;
			UE_LOG(LogFicsitTD, Log, TEXT("Modus Aus: keine TD-Rezepte (Spielmodus nicht \"Einsatz\")"));
		}
		return;
	}
	for (const TCHAR* Pfad : GrundRezepte)
	{
		if (UClass* Recipe = LoadClass<UFGRecipe>(nullptr, Pfad))
		{
			Manager->AddAvailableRecipe(Recipe);
			UE_LOG(LogFicsitTD, Log, TEXT("Rezept freigeschaltet: %s"), *Recipe->GetName());
		}
		else
		{
			UE_LOG(LogFicsitTD, Warning, TEXT("Rezept nicht gefunden: %s"), Pfad);
		}
	}
	mRezepteFreigeschaltet = true;
}

TArray<FString> UTDWaveSubsystem::GetStatusLines() const
{
	TArray<FString> Lines;
	int32 Alive = 0, Verfolgen = 0, Nah = 0, AufMauer = 0;
	float SummeAbstand = 0.f;
	TMap<FString, int32> Zustaende;

	float SummeKern = 0.f;
	int32 ImKern = 0, Versetzt = 0;
	TMap<FString, int32> Phasen;
	for (const FTDWellenGegner& Gegner : mGegner)
	{
		const AFGCreature* Creature = Gegner.Kreatur.Get();
		if (!Creature || !Creature->IsAliveAndWell())
		{
			continue;
		}
		if (Gegner.bKern && mKern.IsValid())
		{
			SummeKern += FVector::Dist2D(Creature->GetActorLocation(), mKern->GetActorLocation()) / 100.f;
			++ImKern;
			if (const UTDGegnerHirn* Hirn = UTDGegnerHirn::Von(Creature))
			{
				static const TCHAR* Namen[] = { TEXT("Marsch"), TEXT("Anlauf"), TEXT("Angriff"), TEXT("tot") };
				Phasen.FindOrAdd(Namen[static_cast<int32>(Hirn->GetPhase())])++;
				Versetzt += Hirn->GetVersetzt();
			}
			continue;
		}
		++Alive;
		AufMauer += Gegner.bMauer ? 1 : 0;
		const AActor* Target = ZielFuer(Gegner);
		if (const AFGCreatureController* AI = Cast<AFGCreatureController>(Creature->GetController()))
		{
			Zustaende.FindOrAdd(CreatureStateEnumToString(AI->GetCurrentCreatureState()))++;
			Verfolgen += Target && AI->GetCurrentTarget() == Target ? 1 : 0;
		}
		if (Target)
		{
			const float Abstand = FVector::Dist(Creature->GetActorLocation(), Target->GetActorLocation()) / 100.f;
			SummeAbstand += Abstand;
			Nah += Abstand < 5.f ? 1 : 0;
		}
	}
	if (ImKern > 0)
	{
		FString PhasenText;
		for (const TPair<FString, int32>& Pair : Phasen)
		{
			PhasenText += FString::Printf(TEXT(" %s %d"), *Pair.Key, Pair.Value);
		}
		Lines.Add(FString::Printf(TEXT("Kern-Gegner: %d, mittlerer Abstand zum Kern %.0f m,%s, versetzt %d"), ImKern, SummeKern / ImKern, *PhasenText, Versetzt));
	}
	if (Alive == 0 && ImKern > 0)
	{
		// keine /welle-Testgegner: nur noch der Zustand der Verteidigung
		Lines.Append(GetWallStatusLines());
		return Lines;
	}

	Lines.Add(FString::Printf(TEXT("Welle: %d am Leben (%d auf Mauern), Modus: %s"), Alive, AufMauer, Modus == ETDSteuerModus::Aggro ? TEXT("aggro") : TEXT("laufen")));
	if (Alive > 0)
	{
		Lines.Add(FString::Printf(TEXT("Verfolgen Ziel: %d, mittlerer Abstand: %.0f m, naeher als 5 m: %d"), Verfolgen, SummeAbstand / Alive, Nah));
	}
	FString ZustandText;
	for (const TPair<FString, int32>& Pair : Zustaende)
	{
		ZustandText += FString::Printf(TEXT("%s=%d "), *Pair.Key, Pair.Value);
	}
	if (!ZustandText.IsEmpty())
	{
		Lines.Add(TEXT("Zustaende: ") + ZustandText);
	}
	Lines.Append(GetWallStatusLines());
	return Lines;
}

TArray<FString> UTDWaveSubsystem::GetWallStatusLines() const
{
	TArray<FString> Lines;
	int32 Mauern = 0, Tuerme = 0, Testmauern = 0;
	float Summe = 0.f, SummeMax = 0.f;
	struct FEintrag { FString Name; float Anteil; float LP; float Max; };
	TArray<FEintrag> Beschaedigt;
	FString TurmText;

	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		const ITDDamageable* Damageable = Cast<ITDDamageable>(*It);
		if (!Damageable || !Damageable->IsTDIntact())
		{
			continue;
		}
		FString Art = TEXT("Mauer");
		if (const ATDTurretBase* Turm = Cast<ATDTurretBase>(*It))
		{
			++Tuerme;
			Art = FString::Printf(TEXT("%s %d"), *Turm->GetTurmName(), Tuerme);
			TurmText += FString::Printf(TEXT("%s: %s, %d Schuesse, Level %d (%d Abschuesse), Strom %s; "), *Art, *Turm->GetZustandText(),
				Turm->GetShotsFired(), Turm->GetLevel(), Turm->GetKills(), *Turm->GetStromText());
		}
		else if (Cast<ATDTestWall>(*It))
		{
			++Testmauern;
			Art = FString::Printf(TEXT("Testmauer %d"), Testmauern);
		}
		else
		{
			++Mauern;
			Art = FString::Printf(TEXT("Mauer %d"), Mauern);
		}
		const float LP = Damageable->GetTDHealth(), Max = Damageable->GetTDMaxHealth();
		Summe += LP;
		SummeMax += Max;
		if (LP < Max)
		{
			Beschaedigt.Add({ Art, LP / Max, LP, Max });
		}
	}
	if (Mauern + Tuerme + Testmauern == 0)
	{
		return Lines;
	}
	Lines.Add(FString::Printf(TEXT("Verteidigung: %d Mauern, %d Tuerme%s - gesamt %.0f/%.0f LP (%.0f %%), %d beschaedigt"),
		Mauern, Tuerme, Testmauern > 0 ? *FString::Printf(TEXT(", %d Testmauern"), Testmauern) : TEXT(""),
		Summe, SummeMax, 100.f * Summe / FMath::Max(SummeMax, 1.f), Beschaedigt.Num()));
	if (Beschaedigt.Num() > 0)
	{
		Beschaedigt.Sort([](const FEintrag& A, const FEintrag& B) { return A.Anteil < B.Anteil; });
		FString Text = TEXT("Schwaechste: ");
		for (int32 i = 0; i < FMath::Min(3, Beschaedigt.Num()); ++i)
		{
			Text += FString::Printf(TEXT("%s %.0f/%.0f; "), *Beschaedigt[i].Name, Beschaedigt[i].LP, Beschaedigt[i].Max);
		}
		Lines.Add(Text);
	}
	if (!TurmText.IsEmpty())
	{
		Lines.Add(TurmText);
	}
	return Lines;
}

// ---------------------------------------------------------------------------------------------------------------
// Modus Kern-Verteidigung: Aufbau-Countdown -> Welle (bis alle Gegner tot) -> ... -> Sieg nach mWellenGesamt; Kern faellt -> Niederlage
// ---------------------------------------------------------------------------------------------------------------

/** Gegner-Katalog (Wellen-Progression, Phasen wie der Weltraumlift): Kurzname fuer die Balance, Klasse, Punkte, ab Welle,
 *  Rolle (0 Ansturm, 1 Panzer, 2 Fern, 3 Schwarm), Phase der Familie (1-5), Teil des Stresstest-Mix.
 *  Einfuehrungswelle je Art ueberschreibbar: Balance Katalog.<Kurz>.AbWelle */
struct FTDKatalogEintrag { const TCHAR* Kurz; const TCHAR* Pfad; int32 Punkte; int32 AbWelle; int32 Rolle; int32 Phase; bool bStressMix; };
static const FTDKatalogEintrag KernKatalog[] = {
	{ TEXT("Hog"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Hog/Char_Hog.Char_Hog_C"), 1, 1, 0, 1, true },
	{ TEXT("AlphaHog"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Hog/AlphaHog/Char_AlphaHog.Char_AlphaHog_C"), 3, 5, 1, 1, true },
	{ TEXT("StingerKlein"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Stinger/SmallStinger/Char_Stinger_Child.Char_Stinger_Child_C"), 1, 11, 3, 2, true },
	{ TEXT("Stinger"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Stinger/Char_Stinger.Char_Stinger_C"), 3, 15, 3, 2, true },
	{ TEXT("Spucker"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Spitter/SpitterForest/Char_SpitterForestSmall.Char_SpitterForestSmall_C"), 2, 21, 2, 3, true },
	{ TEXT("RoterSpucker"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Spitter/SpitterForestRed/Char_SpitterForestRedSmall.Char_SpitterForestRedSmall_C"), 3, 24, 2, 3, false },
	{ TEXT("AlphaSpucker"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Spitter/SpitterForest/Char_SpitterForestAlpha.Char_SpitterForestAlpha_C"), 4, 26, 2, 3, true },
	{ TEXT("RoterAlphaSpucker"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Spitter/SpitterForestRed/Char_SpitterForestRedAlpha.Char_SpitterForestRedAlpha_C"), 5, 28, 2, 3, false },
	{ TEXT("KlippenHog"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Hog/CliffHog/Char_CliffHog.Char_CliffHog_C"), 5, 31, 1, 4, true },
	{ TEXT("WuestenSpucker"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Spitter/SpitterDesert/Char_SpitterDesertSmall.Char_SpitterDesertSmall_C"), 3, 33, 2, 4, false },
	{ TEXT("WuestenAlpha"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Spitter/SpitterDesert/Char_SpitterDesertAlpha.Char_SpitterDesertAlpha_C"), 5, 35, 2, 4, false },
	{ TEXT("WasserSpucker"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Spitter/SpitterAquatic/Char_SpitterAquaticSmall.Char_SpitterAquaticSmall_C"), 3, 36, 2, 4, false },
	{ TEXT("WasserAlpha"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Spitter/SpitterAquatic/Char_SpitterAquaticAlpha.Char_SpitterAquaticAlpha_C"), 5, 37, 2, 4, false },
	{ TEXT("EliteStinger"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Stinger/BigStinger/Char_EliteStinger.Char_EliteStinger_C"), 6, 38, 3, 4, false },
	{ TEXT("NuklearHog"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Hog/NuclearHog/Char_NuclearHog.Char_NuclearHog_C"), 8, 41, 1, 5, false },
	{ TEXT("Johnny"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Hog/Johnny/Char_Johnny.Char_Johnny_C"), 25, 46, 1, 5, false },
};

static int32 AbWelleVon(const FTDKatalogEintrag& E)
{
	return TDBalance::Ganz(FString::Printf(TEXT("Katalog.%s.AbWelle"), E.Kurz), E.AbWelle);
}

/** Phasen (je 10 Wellen, Boss in der letzten): Name, Ankuendigung, Vorwarnung zur Mitte der Phase davor, Boss.
 *  Boss-Anzahl und -LP ueberschreibbar: Balance Phasen.<N>.BossAnzahl / BossLP. Ab Welle 51 endlos, Bosse reihum. */
struct FTDPhasenInfo { const TCHAR* Name; const TCHAR* Text; const TCHAR* Vorwarnung; const TCHAR* BossPfad; const TCHAR* BossName; int32 BossAnzahl; float BossLP; };
static const FTDPhasenInfo KernPhasen[] = {
	{ TEXT("Die Herde"), TEXT("Hogs rammen die Mauern - Bolzen und Mauern halten sie auf."), TEXT(""),
		TEXT("/Game/FactoryGame/Character/Creature/Enemy/Hog/AlphaHog/Char_AlphaHog.Char_AlphaHog_C"), TEXT("Panzerkoloss"), 1, 10.f },
	{ TEXT("Der Schwarm"), TEXT("Stinger kommen schnell und in Massen - Gewehrturm, Streubolzen und Tesla."), TEXT("Spaeher melden Stinger-Nester: ab Welle 13 kommt der Schwarm. Gewehrturm und Kohlekraft vorbereiten."),
		TEXT("/Game/FactoryGame/Character/Creature/Enemy/Stinger/Char_Stinger.Char_Stinger_C"), TEXT("Brutmutter"), 1, 25.f },
	{ TEXT("Saeure"), TEXT("Spucker greifen aus der Ferne an - Flammenwerfer und Nobelisk."), TEXT("Spaeher melden Saeurespucker: ab Welle 21 greifen sie aus der Ferne an. Raffinerie und Oel vorbereiten."),
		TEXT("/Game/FactoryGame/Character/Creature/Enemy/Spitter/SpitterForest/Char_SpitterForestAlpha.Char_SpitterForestAlpha_C"), TEXT("Saeurekoenigin"), 1, 15.f },
	{ TEXT("Fremde Biome"), TEXT("Klippen-Hogs, Wuesten- und Wasserspucker, Gas-Stinger - Feuer allein reicht nicht mehr."), TEXT("Spaeher melden fremde Arten aus Wueste und Wasser: ab Welle 31 hilft Feuer allein nicht mehr."),
		TEXT("/Game/FactoryGame/Character/Creature/Enemy/Stinger/BigStinger/Char_EliteStinger.Char_EliteStinger_C"), TEXT("Gasriese"), 1, 15.f },
	{ TEXT("Strahlung"), TEXT("Nuklear-Hogs und Johnny - die schwersten Gegner des Planeten."), TEXT("Spaeher melden Strahlung: ab Welle 41 kommen Nuklear-Hogs und Johnny."),
		TEXT("/Game/FactoryGame/Character/Creature/Enemy/Hog/Johnny/Char_Johnny.Char_Johnny_C"), TEXT("Johnny-Rotte"), 2, 2.f },
};
static constexpr int32 KernPhasenAnzahl = UE_ARRAY_COUNT(KernPhasen);

/** 0.85 (L1): Anzeigetexte der Phasen in der Spielsprache; die Tabelle oben bleibt deutsch */
static FString PhasenName(int32 Ph)
{
	switch (Ph)
	{
	case 0: return TDT(TEXT("Die Herde"), TEXT("The Herd"));
	case 1: return TDT(TEXT("Der Schwarm"), TEXT("The Swarm"));
	case 2: return TDT(TEXT("Säure"), TEXT("Acid"));
	case 3: return TDT(TEXT("Fremde Biome"), TEXT("Foreign Biomes"));
	case 4: return TDT(TEXT("Strahlung"), TEXT("Radiation"));
	default: return KernPhasen[FMath::Clamp(Ph, 0, KernPhasenAnzahl - 1)].Name;
	}
}
static FString PhasenBeschreibung(int32 Ph, bool bKarte)
{
	// 23.12.: auf Karten sind Mauern gesperrt, der Tipp darf sie nicht empfehlen
	if (bKarte && Ph == 0)
	{
		return TDT(TEXT("Hogs stürmen im Rudel durch den Graben - Bolzentürme nah am Weg halten sie auf."), TEXT("Hogs charge through the trench in packs - Bolt Turrets close to the path stop them."));
	}
	switch (Ph)
	{
	case 0: return TDT(TEXT("Hogs rammen die Mauern - Bolzen und Mauern halten sie auf."), TEXT("Hogs ram the walls - bolts and walls stop them."));
	case 1: return TDT(TEXT("Stinger kommen schnell und in Massen - Gewehrturm, Streubolzen und Tesla."), TEXT("Stingers come fast and in swarms - Rifle Turret, spread bolts and Tesla."));
	case 2: return TDT(TEXT("Spucker greifen aus der Ferne an - Flammenwerfer und Nobelisk."), TEXT("Spitters attack from range - Flamethrower and Nobelisk."));
	case 3: return TDT(TEXT("Klippen-Hogs, Wüsten- und Wasserspucker, Gas-Stinger - Feuer allein reicht nicht mehr."), TEXT("Cliff Hogs, desert and aquatic spitters, gas stingers - fire alone is no longer enough."));
	case 4: return TDT(TEXT("Nuklear-Hogs und Johnny - die schwersten Gegner des Planeten."), TEXT("Nuclear Hogs and Johnny - the toughest enemies on the planet."));
	default: return KernPhasen[FMath::Clamp(Ph, 0, KernPhasenAnzahl - 1)].Text;
	}
}
static FString PhasenVorwarnung(int32 Ph)
{
	switch (Ph)
	{
	case 1: return TDT(TEXT("Späher melden Stinger-Nester: ab Welle 13 kommt der Schwarm. Gewehrturm und Kohlekraft vorbereiten."), TEXT("Scouts report stinger nests: the swarm arrives from wave 13. Prepare Rifle Turrets and coal power."));
	case 2: return TDT(TEXT("Späher melden Säurespucker: ab Welle 21 greifen sie aus der Ferne an. Raffinerie und Öl vorbereiten."), TEXT("Scouts report acid spitters: from wave 21 they attack from range. Prepare a Refinery and oil."));
	case 3: return TDT(TEXT("Späher melden fremde Arten aus Wüste und Wasser: ab Welle 31 hilft Feuer allein nicht mehr."), TEXT("Scouts report foreign species from desert and water: from wave 31 fire alone no longer helps."));
	case 4: return TDT(TEXT("Späher melden Strahlung: ab Welle 41 kommen Nuklear-Hogs und Johnny."), TEXT("Scouts report radiation: Nuclear Hogs and Johnny arrive from wave 41."));
	default: return KernPhasen[FMath::Clamp(Ph, 0, KernPhasenAnzahl - 1)].Vorwarnung;
	}
}
static FString PhasenBossName(int32 Ph)
{
	switch (Ph)
	{
	case 0: return TDT(TEXT("Panzerkoloss"), TEXT("Armored Colossus"));
	case 1: return TDT(TEXT("Brutmutter"), TEXT("Brood Mother"));
	case 2: return TDT(TEXT("Säurekönigin"), TEXT("Acid Queen"));
	case 3: return TDT(TEXT("Gasriese"), TEXT("Gas Giant"));
	case 4: return TDT(TEXT("Johnny-Rotte"), TEXT("Johnny Pack"));
	default: return KernPhasen[FMath::Clamp(Ph, 0, KernPhasenAnzahl - 1)].BossName;
	}
}
/** Wellenart fuer Ansage und Anzeige (0 Schwarm, 1 Ansturm, 2 Panzer, 3 Gemischt, 4 Fernkampf) */
static FString WellenArtName(int32 Art)
{
	switch (FMath::Clamp(Art, 0, 4))
	{
	case 0: return TDT(TEXT("Schwarm"), TEXT("Swarm"));
	case 1: return TDT(TEXT("Ansturm"), TEXT("Rush"));
	case 2: return TDT(TEXT("Panzer"), TEXT("Tank"));
	case 3: return TDT(TEXT("Gemischt"), TEXT("Mixed"));
	default: return TDT(TEXT("Fernkampf"), TEXT("Ranged"));
	}
}

/** 0-basierte Phase einer Welle; >= KernPhasenAnzahl = endlos */
static int32 PhaseVon(int32 Welle) { return FMath::Max(0, Welle - 1) / 10; }
/** Wellen-Tipp nach der Phase, nicht nach der Wellenart (Test 0.51: W10 mit nur Hogs bekam "Flammenwerfer gegen Massen") */
static FString TippFuer(int32 Welle, bool bKarte)
{
	const int32 Ph = PhaseVon(Welle);
	return Ph < KernPhasenAnzahl ? PhasenBeschreibung(Ph, bKarte) : TDT(TEXT("Endlos: alle Arten im Mix - Feuer, Strom und Explosionen mischen."), TEXT("Endless: all species mixed - combine fire, power and explosions."));
}

static constexpr int32 KernMaxGegner = 60;

/** bDeutsch: fuer Log-Zeilen immer deutsch; sonst in der Spielsprache (0.85 L1) */
static FString Himmelsrichtung(float WinkelGrad, bool bDeutsch = false)
{
	// Satisfactory-Karte: +X = Osten, +Y = Sueden (Test 0.16.2: "Norden" mit +X lief nicht nach Norden). Kompasskurs = Winkel + 90
	static const TCHAR* Namen[] = { TEXT("Norden"), TEXT("Nordosten"), TEXT("Osten"), TEXT("Suedosten"), TEXT("Sueden"), TEXT("Suedwesten"), TEXT("Westen"), TEXT("Nordwesten") };
	const int32 i = FMath::RoundToInt(FRotator::NormalizeAxis(WinkelGrad + 90.f) / 45.f + 8.f) % 8;
	if (bDeutsch)
	{
		return Namen[i];
	}
	switch (i)
	{
	case 0: return TDT(TEXT("Norden"), TEXT("North"));
	case 1: return TDT(TEXT("Nordosten"), TEXT("Northeast"));
	case 2: return TDT(TEXT("Osten"), TEXT("East"));
	case 3: return TDT(TEXT("Südosten"), TEXT("Southeast"));
	case 4: return TDT(TEXT("Süden"), TEXT("South"));
	case 5: return TDT(TEXT("Südwesten"), TEXT("Southwest"));
	case 6: return TDT(TEXT("Westen"), TEXT("West"));
	default: return TDT(TEXT("Nordwesten"), TEXT("Northwest"));
	}
}

/** Anzeigename der Schwierigkeit; FTDStufe::Name bleibt deutsch (Balance-Schluessel Stufen.<Name>.*) */
FString UTDWaveSubsystem::GTestPlan;
int32 UTDWaveSubsystem::GTestLauf = 0;

static FString StufenAnzeige(int32 Stufe)
{
	switch (FMath::Clamp(Stufe, 0, 3))
	{
	case 0: return TDT(TEXT("Erkundung"), TEXT("Exploration"));
	case 1: return TDT(TEXT("Normal"), TEXT("Normal"));
	case 2: return TDT(TEXT("Hart"), TEXT("Hard"));
	default: return TDT(TEXT("Albtraum"), TEXT("Nightmare"));
	}
}

/** Frontname; bDeutsch fuer Log-Zeilen */
static FString FrontText(const TArray<FTDFront>& Fronten, int32 Index, bool bDeutsch)
{
	if (!Fronten.IsValidIndex(Index))
	{
		return TEXT("?");
	}
	const FTDFront& F = Fronten[Index];
	if (bDeutsch)
	{
		return F.Weg > 0.f ? FString::Printf(TEXT("%s (Weg %.0f m)"), *Himmelsrichtung(F.Winkel, true), F.Weg / 100.f)
			: FString::Printf(TEXT("%s (ungeprueft)"), *Himmelsrichtung(F.Winkel, true));
	}
	return F.Weg > 0.f ? TDF(TEXT("%s (Weg %.0f m)"), TEXT("%s (path %.0f m)"), *Himmelsrichtung(F.Winkel), F.Weg / 100.f)
		: TDF(TEXT("%s (ungeprüft)"), TEXT("%s (unchecked)"), *Himmelsrichtung(F.Winkel));
}

// ---- Schwierigkeit und Fronten (Level-Konzept Abschnitte 3 und 5) ----

static const FTDStufe KernStufen[] = {
	//  Name           Budget LP    Aufbau  Zwischen Start Neu  Elite  Min      Max      KernLP   Ansage
	{ TEXT("Erkundung"), 0.6f, 0.7f, 1800.f, 900.f,  1,    15,  15,    25000.f, 30000.f, 30000.f, true },
	{ TEXT("Normal"),    1.0f, 1.0f, 1200.f, 600.f,  2,    10,  10,    20000.f, 25000.f, 20000.f, true },
	{ TEXT("Hart"),      1.1f, 1.0f,  900.f, 480.f,  3,     8,   7,    15000.f, 25000.f, 15000.f, false },
	{ TEXT("Albtraum"),  1.1f, 1.1f,  600.f, 360.f,  3,     5,   5,    15000.f, 20000.f, 15000.f, false },
};
static constexpr int32 KernMaxFronten = 4;

FTDStufe UTDWaveSubsystem::GetStufe(int32 Stufe)
{
	FTDStufe S = KernStufen[FMath::Clamp(Stufe, 0, 3)];
	const FString Vorne = FString(TEXT("Stufen.")) + S.Name + TEXT(".");
	S.Budget = TDBalance::Wert(Vorne + TEXT("Budget"), S.Budget);
	S.LP = TDBalance::Wert(Vorne + TEXT("GegnerLP"), S.LP);
	S.Aufbau = TDBalance::Wert(Vorne + TEXT("AufbauSekunden"), S.Aufbau);
	S.Zwischen = TDBalance::Wert(Vorne + TEXT("PauseSekunden"), S.Zwischen);
	S.FrontenStart = TDBalance::Ganz(Vorne + TEXT("FrontenStart"), S.FrontenStart);
	S.NeueFrontAb = TDBalance::Ganz(Vorne + TEXT("NeueFrontAbWelle"), S.NeueFrontAb);
	S.EliteAb = TDBalance::Ganz(Vorne + TEXT("EliteAbWelle"), S.EliteAb);
	S.KernLP = TDBalance::Wert(Vorne + TEXT("KernLP"), S.KernLP);
	return S;
}

int32 UTDWaveSubsystem::StufeAusText(const FString& Text)
{
	const FString T = Text.ToLower();
	if (T == TEXT("erkundung") || T == TEXT("leicht")) return 0;
	if (T == TEXT("normal"))                          return 1;
	if (T == TEXT("hart") || T == TEXT("schwer"))     return 2;
	if (T == TEXT("albtraum"))                        return 3;
	return -1;
}

// 17.12.2026 (Marius nach Front-Messung: "erste Welle einer neuen Front schwaecher", halb so viele): Zusatz fuer die Front-Ansage
static FString NeueFrontErsterAngriff()
{
	const int32 Prozent = FMath::RoundToInt(100.f * FMath::Clamp(TDBalance::Wert(TEXT("Wellen.NeueFrontAnteil"), 0.5f), 0.f, 1.f));
	return Prozent < 100 ? TDF(TEXT(" Beim ersten Angriff kommen von dort nur %d %% der Gegner."), TEXT(" On its first attack only %d%% of the enemies come from there."), Prozent) : FString();
}

// 17.12.2026: entfaellt der k-te Gegner (ab 0) der neuen Front in ihrer ersten Welle? Gleichmaessig verteilt, Anteil = Wellen.NeueFrontAnteil
static bool NeueFrontEntfaellt(int32 k, float Anteil)
{
	return FMath::FloorToInt((k + 1) * Anteil) == FMath::FloorToInt(k * Anteil);
}

// 17.12.2026: dieselbe Kuerzung fuer die Wellenvorschau (gleiche Reihum-Reihenfolge wie SpawneKernWelle); gibt die Zahl der entfallenden zurueck
static int32 NeueFrontKuerzen(TArray<FTDPlanGruppe>& Plan, int32 Fronten, int32 NeueFront, float Anteil)
{
	if (NeueFront <= 0 || Fronten <= NeueFront)
	{
		return 0;
	}
	int32 Reihum = 0, Gesehen = 0, Weg = 0;
	for (FTDPlanGruppe& P : Plan)
	{
		const int32 Anzahl = P.Anzahl, Elite = P.Elite;
		for (int32 i = 0; i < Anzahl; ++i)
		{
			if (P.bBoss || P.bNeu || Reihum++ % Fronten != NeueFront)
			{
				continue;
			}
			if (NeueFrontEntfaellt(Gesehen++, Anteil))
			{
				--P.Anzahl;
				P.Elite -= i < Elite ? 1 : 0;
				++Weg;
			}
		}
	}
	return Weg;
}

int32 UTDWaveSubsystem::AktiveFrontenFuer(int32 Welle) const
{
	// 0.11 (Marius 15.11.): Endlos-Wellen kommen immer aus genau einer Richtung
	if (mEndlos)
	{
		return FMath::Min(1, mFronten.Num());
	}
	// 05.12. (K5): auf einer Karte gehen die Eingaenge nach ihrem "ab Welle" aus den Kartendaten auf (Reihenfolge wie die Fronten)
	if (const ATDDefenseCore* KartenKern = mKern.Get(); KartenKern && KartenKern->IstKartenKern() && !mBohrung)
	{
		if (const FTDKartenDaten* K = TDKarten::Finde(KartenKern->mLaufKarte))
		{
			int32 N = 0;
			for (const FTDKartenEingang& E : TDKarten::Eingaenge(*K))
			{
				N += E.AbWelle <= FMath::Max(1, Welle) ? 1 : 0;
			}
			return FMath::Clamp(N, FMath::Min(1, mFronten.Num()), mFronten.Num());
		}
	}
	const FTDStufe& S = GetStufe(mStufe);
	int32 N = S.FrontenStart;
	N += Welle >= S.NeueFrontAb ? 1 : 0;
	N += Welle >= 2 * S.NeueFrontAb - 1 ? 1 : 0;   // Normal: zweite ab 11, dritte ab 21
	return FMath::Clamp(N, 1, FMath::Max(1, FMath::Min(mFronten.Num(), KernMaxFronten)));
}

FString UTDWaveSubsystem::FrontName(int32 Index) const
{
	return FrontText(mFronten, Index, false);
}

static FVector FrontBoden(UWorld* World, const FVector& Ort, bool& bTreffer, bool& bWasser)
{
	FHitResult Hit;
	FCollisionQueryParams Query(TEXT("FicsitTDFront"), false);
	bTreffer = World->LineTraceSingleByChannel(Hit, Ort + FVector(0, 0, 30000.f), Ort - FVector(0, 0, 60000.f), ECC_Visibility, Query);
	bWasser = bTreffer && Hit.GetActor() && Hit.GetActor()->GetClass()->GetName().Contains(TEXT("Water"));
	return bTreffer ? Hit.ImpactPoint : Ort;
}

FString UTDWaveSubsystem::NavDiagnose(UWorld* World, const FVector& Mitte)
{
	UNavigationSystemV1* Nav = World ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(World) : nullptr;
	if (!Nav)
	{
		return TEXT("Netz: kein Navigationssystem");
	}
	const ANavigationData* Daten = Nav->GetDefaultNavDataInstance();
	FNavLocation Egal;
	FString Text = FString::Printf(TEXT("Netz: Invoker %s, Daten %s, Kern %s, Reichweite"),
		Nav->IsActiveTilesGenerationEnabled() ? TEXT("an") : TEXT("aus"), Daten ? *Daten->GetClass()->GetName() : TEXT("KEINE"),
		Nav->ProjectPointToNavigation(Mitte, Egal, FVector(1200.f, 1200.f, 1000.f)) ? TEXT("ja") : TEXT("nein"));
	for (const float Abstand : { 1000.f, 2500.f, 5000.f, 10000.f, 15000.f, 20000.f, 25000.f })
	{
		int32 Treffer = 0;
		for (int32 r = 0; r < 8; ++r)
		{
			bool bBoden = false, bWasser = false;
			const FVector Ort = FrontBoden(World, Mitte + FRotator(0.f, 45.f * r, 0.f).Vector() * Abstand, bBoden, bWasser);
			Treffer += bBoden && Nav->ProjectPointToNavigation(Ort, Egal, FVector(500.f, 500.f, 500.f)) ? 1 : 0;
		}
		Text += FString::Printf(TEXT(" %.0fm %d/8"), Abstand / 100.f, Treffer);
	}
	return Text;
}

bool UTDWaveSubsystem::PfadAmZiel(const UNavigationPath* Pfad, const FVector& Ziel)
{
	if (!Pfad || !Pfad->IsValid() || Pfad->PathPoints.Num() < 2)
	{
		return false;
	}
	if (!Pfad->IsPartial())
	{
		return true;
	}
	const FVector Ende = Pfad->PathPoints.Last();
	// 8 m: der Kern selbst ist nicht begehbar, aber Mauern direkt am Kern sollen als Sperre zaehlen (Test 0.18.3: mit 20 m galt ein eingemauerter Kern als frei)
	// 0.9.3a (BautenP2 09.11.: 0 von 16 Fronten gueltig, alle "teilweise"): der Kern ist 16 x 16 m, der Weg endet 8-9 m vor der Mitte.
	// Gleicher Abstand zur Kernkante wie vorher (halbe Breite 4 m + 4 m) -> halbe Breite 8,1 m + 4 m.
	if (FVector::Dist2D(Ende, Ziel) <= 1210.f && FMath::Abs(Ende.Z - Ziel.Z) <= 800.f)
	{
		return true;
	}
	// 19.12.2026 (Mess-Basis, Gewehr-Flamme-Mess dreimal: Flammenwerfer auf Ringplatz (12, -12) auf Fels-S8, danach alle Wege "Teilweg
	// 12 m vor dem Kern", Wellen ungeprueft, 184 Nachzuegler mit "Weg VERSPERRT" am Spawn, der Kern nahm trotzdem Schaden): der Zielpunkt
	// ist der Netzpunkt naechst der Kernmitte und liegt an EINER Kernseite. Schliessen Tuerme den Gang um den Kern, kommen die Gegner an
	// eine andere Seite (hier die Suedost-Ecke, 12,1 m von der Mitte), greifen von dort an, der Weg galt aber als versperrt.
	// Jetzt zaehlt jedes Wegende im Angriffsring: dort erreicht jeder Gegner den Kern (Hirn: Kern.AngriffsAbstand + Reichweite,
	// kleinste Reichweite 2,5 m beim kleinen Stinger, ohne Koerperradius gerechnet).
	return UTDWaveSubsystem::ImAngriffsring(Pfad->GetWorld(), Ende, Ziel);
}

float UTDWaveSubsystem::AngriffsringRadius()
{
	return TDBalance::Wert(TEXT("Kern.AngriffsRing"), TDBalance::Wert(TEXT("Kern.AngriffsAbstand"), 10.f) + 2.5f) * 100.f;
}

bool UTDWaveSubsystem::ImAngriffsring(const UWorld* World, const FVector& Ende, const FVector& Ziel)
{
	const UTDWaveSubsystem* S = World ? World->GetSubsystem<UTDWaveSubsystem>() : nullptr;
	const ATDDefenseCore* Kern = S ? S->mKern.Get() : nullptr;
	if (!Kern)
	{
		return false;
	}
	const FVector Mitte = Kern->GetActorLocation();
	// nur fuer Wege zum Kern: der Zielpunkt muss selbst am Kern liegen (Netzpunkt der Kernmitte oder einer Kernseite)
	if (FVector::Dist2D(Ziel, Mitte) > 1210.f)
	{
		return false;
	}
	return FVector::Dist2D(Ende, Mitte) <= AngriffsringRadius() && FMath::Abs(Ende.Z - Ziel.Z) <= 800.f;
}

/** Steht eine Verteidigung (Turm) in 60 m? Dort sollen keine Gegner erscheinen (Test 0.16.4: Turm an der Front erschoss Welle 1 in 2 s) */
static bool NaheVerteidigung(UWorld* World, const FVector& Ort)
{
	for (TActorIterator<ATDTurretBase> It(World); It; ++It)
	{
		if (FVector::DistSquared2D(It->GetActorLocation(), Ort) < FMath::Square(6000.f))
		{
			return true;
		}
	}
	return false;
}

/** 0.78.2: liegt der Punkt (Fuesse + 0,5 m) in einem Wasservolumen? */
static bool PunktImWasser(UWorld* World, const FVector& P)
{
	for (TActorIterator<AFGWaterVolume> It(World); It; ++It)
	{
		if (It->EncompassesPoint(P + FVector(0.f, 0.f, 50.f)))
		{
			return true;
		}
	}
	return false;
}

/** Fuehrt der Weg durch ein Wasservolumen? Stichproben alle 5 m (falls das Netz Wasser nicht als eigenen Bereich kennt) */
static bool WegDurchWasser(UWorld* World, const TArray<FVector>& Punkte)
{
	TArray<AFGWaterVolume*> Wasser;
	for (TActorIterator<AFGWaterVolume> It(World); It; ++It)
	{
		Wasser.Add(*It);
	}
	for (int32 i = 1; i < Punkte.Num(); ++i)
	{
		const int32 Schritte = FMath::Max(1, FMath::CeilToInt(FVector::Dist(Punkte[i - 1], Punkte[i]) / 500.f));
		for (int32 k = 0; k <= Schritte; ++k)
		{
			const FVector P = FMath::Lerp(Punkte[i - 1], Punkte[i], float(k) / Schritte) + FVector(0.f, 0.f, 50.f);
			for (AFGWaterVolume* W : Wasser)
			{
				if (W->EncompassesPoint(P))
				{
					return true;
				}
			}
		}
	}
	return false;
}

void UTDWaveSubsystem::FrontenFuer(ATDDefenseCore* Kern)
{
	if (!Kern)
	{
		return;
	}
	if (mFronten.Num() == 0 || mFrontenKern.Get() != Kern || mFrontenStufe != mStufe)
	{
		SucheFronten(Kern->GetActorLocation());
		mFrontenKern = Kern;
		mFrontenStufe = mStufe;
	}
}

/** 18.11. (Marius: feste Fronten je Platz): Die Wahl der Fronten hing am Ladestand des Navigationsnetzes (Fels-S8: frueh Nordwesten
 *  343 m, spaeter Norden 357 m). Je fester Kernplatz stehen die Fronten deshalb fest: Richtung 0-15 (22,5 Grad je Schritt, 0 = Osten
 *  wie FRotator-Yaw) und Abstand 0/1/2 (nah/mittel/fern der Stufe), in der Reihenfolge, in der sie aufgehen. Gemessen mit dem Paket
 *  Fronten-Messung (Protokoll "Front i: ... r= d="). Plaetze ohne Eintrag waehlen wie bisher. */
struct FTDFesteFront { const TCHAR* Platz; int32 R[4]; int32 D[4]; };
static const FTDFesteFront TDFesteFronten[] = {
	// Messung 18.11. (Paket Fronten-Messung, Stufe Normal, Suche beim Einsatzstart und 90 s spaeter jeweils gleich)
	{ TEXT("Gras-S1"),  { 10,  2,  6, 14 }, { 2, 2, 2, 0 } },
	{ TEXT("Gras-S8"),  { 14,  5,  1,  9 }, { 2, 0, 2, 2 } },   // 24.11.: Front 1 r13 fern (Schlucht, 389 m, grosse Gegner hingen) -> r14 fern: Normal 267 m (nah waeren 223 m, nach Verlegung 156 m), Erkundung faellt auf nah 267 m zurueck
	{ TEXT("Gras-S2"),  {  7, 15,  3, 11 }, { 2, 0, 2, 1 } },
	{ TEXT("Fels-S3"),  { 10,  2,  6, 14 }, { 2, 2, 2, 2 } },
	{ TEXT("Fels-S8"),  { 10,  2, 14,  5 }, { 2, 0, 2, 2 } },   // Nordwesten 343 m zuerst, Grundlage aller P12-Messungen
	{ TEXT("Fels-S1"),  {  9,  1,  5, 13 }, { 2, 0, 2, 2 } },
	{ TEXT("Wald-S2"),  {  5, 13,  1,  9 }, { 2, 0, 0, 0 } },
	{ TEXT("Wald-S3"),  { 15,  8,  3, 11 }, { 2, 2, 1, 0 } },
	{ TEXT("Wald-S5"),  { 12,  2, 15, 10 }, { 2, 0, 1, 2 } },
	{ TEXT("Duene-S1"), {  5, 13,  1,  9 }, { 2, 0, 2, 0 } },
	{ TEXT("Duene-S6"), {  9,  1,  5, 13 }, { 2, 0, 0, 0 } },
	{ TEXT("Duene-S8"), {  8,  0,  4, 12 }, { 2, 0, 2, 2 } },   // nachgemessen 18.11. (Paket Fronten-Nachweis)
	{ nullptr, { -1, -1, -1, -1 }, { 0, 0, 0, 0 } },   // Ende der Liste
};

static const FTDFesteFront* FindeFesteFronten(const FString& Platz)
{
	for (const FTDFesteFront& F : TDFesteFronten)
	{
		if (F.Platz && Platz.Equals(F.Platz, ESearchCase::IgnoreCase))
		{
			return &F;
		}
	}
	return nullptr;
}

FString UTDWaveSubsystem::FrontenSignatur() const
{
	TArray<FString> Teile;
	for (const FTDFront& F : mFronten)
	{
		Teile.Add(Himmelsrichtung(F.Winkel, true) + (F.Weg > 0.f ? TEXT("") : TEXT("?")));
	}
	return FString::Printf(TEXT("%d gueltig: %s"), mGueltigeRichtungen, *FString::Join(Teile, TEXT(", ")));
}

// 27.11. (Frontwahl mit Klippenprobe): derselbe Weg wird bei jeder Frontsuche wieder vorgeschlagen - Ergebnis je Weg merken (auf 0,5 m gerundet)
static uint32 TDWegSchluessel(const TArray<FVector>& Weg)
{
	uint32 H = GetTypeHash(Weg.Num());
	for (const FVector& P : Weg)
	{
		H = HashCombine(H, GetTypeHash(FIntVector(FMath::RoundToInt(P.X / 50.f), FMath::RoundToInt(P.Y / 50.f), FMath::RoundToInt(P.Z / 50.f))));
	}
	return H;
}

void UTDWaveSubsystem::SucheFronten(const FVector& Mitte)
{
	UWorld* World = GetWorld();
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	const FTDStufe& S = GetStufe(mStufe);
	FNavLocation MitteNav;
	const bool bMitteNav = Nav && Nav->ProjectPointToNavigation(Mitte, MitteNav, FVector(1200.f, 1200.f, 1000.f));
	// 26.11. (Fund A, Testfenster 4: Spieler 495 m vom Kern, Klippen und Weltobjekte dort nicht geladen - andere Fronten, kuerzere
	// Wege, Gegner fielen durch Luecken): merken, wenn auf einer unfertigen Umgebung gemessen wird. PflegeKernLadequelle misst neu,
	// sobald alles geladen ist; der Wellenstart wartet darauf.
	// 05.12. (Fahrplan 0.15 K5): Kern einer Karte - die Fronten sind die Eingaenge der Karte (Startzelle im Graben, "ab Welle" aus den
	// Daten), keine Suche. Der Weg ist gebaut und gemessen; hier nur Weg und Laenge fuer Vorschau und Ansage.
	if (ATDDefenseCore* KartenKern = mKern.Get(); KartenKern && KartenKern->IstKartenKern() && !mBohrung && FVector::Dist2D(KartenKern->GetActorLocation(), Mitte) < 5000.f)
	{
		TArray<FVector> Orte;
		TArray<int32> AbWelle;
		TArray<TCHAR> Zeichen;
		if (TDKartenProbe::Startpunkte(World, Orte, AbWelle, Zeichen))
		{
			mFronten.Reset();
			mFrontenUnfertig = false;
			int32 Voll = 0;
			for (int32 i = 0; i < Orte.Num(); ++i)
			{
				FTDFront F;
				F.Ort = Orte[i];
				const FVector D = Orte[i] - KartenKern->GetActorLocation();
				F.Winkel = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
				bool bVoll = false;
				F.Punkte = UTDGegnerHirn::BerechneWeg(World, F.Ort, KartenKern, &bVoll);
				float Laenge = 0.f;
				for (int32 p = 1; p < F.Punkte.Num(); ++p)
				{
					Laenge += FVector::Dist(F.Punkte[p - 1], F.Punkte[p]);
				}
				F.Weg = bVoll ? FMath::Max(1.f, Laenge) : 0.f;
				Voll += bVoll ? 1 : 0;
				mFronten.Add(F);
				UE_LOG(LogFicsitTD, Log, TEXT("Karte %s: Front %d = Eingang %c ab Welle %d bei %s, Weg %s (%.0f m, %d Punkte)"), *KartenKern->mLaufKarte, i + 1, Zeichen[i], AbWelle[i],
					*F.Ort.ToCompactString(), bVoll ? TEXT("voll") : TEXT("NICHT voll"), Laenge / 100.f, F.Punkte.Num());
			}
			mGueltigeRichtungen = Voll;
			return;
		}
		UE_LOG(LogFicsitTD, Warning, TEXT("Karte %s: keine Eingaenge gefunden (Karte in dieser Welt nicht gebaut oder nicht wiederhergestellt) - Frontsuche wie im Einsatz"), *KartenKern->mLaufKarte);
	}
	mFrontenUnfertig = !KernWeltGeladenBei(Mitte);
	if (mFrontenUnfertig)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Kern-Umgebung: Fronten auf nicht fertig geladener Umgebung gemessen - werden neu gemessen, sobald sie geladen ist"));
	}

	// 18.11.: feste Fronten je Kernplatz (nur fuer den Kern dieses Laufs, nicht in der Bohrung und nicht bei der Platzpruefung)
	const ATDDefenseCore* FestKern = mKern.Get();
	const FTDFesteFront* Fest = (!mBohrung && FestKern && FVector::Dist2D(FestKern->GetActorLocation(), Mitte) < 5000.f
		&& TDBalance::Wert(TEXT("Gegner.FesteFronten"), 1.f) > 0.f) ? FindeFesteFronten(FestKern->mLaufPlatz) : nullptr;
	// 27.11. (Testfenster 5, Plan Bohrung, zweiter Lauf am selben Kern: Front 1 = Osten, Startpunkt direkt an CliffPillar_02, 12 bis 30
	// Haengestellen im Umkreis von 15 m; SperreKlippe lehnt jeden Kasten ab, der den Startpunkt einschliesst, und verlegen liess sich
	// der Start nicht - 22 bis 50 Hogs fuhren sich am Spawn und 90 m weiter fest, jeder hoechstens 10 m neben einer Stelle, die die
	// Probe gemeldet hatte): die Frontwahl prueft ihre Kandidaten selbst mit der Klippenprobe. Eine Front mit Klippe am Startpunkt
	// kommt nur noch zum Zug, wenn es keine andere gibt; Wege mit mehr Haengestellen, als Sperrflaechen erlaubt sind, kommen nach
	// den uebrigen. Nicht bei festen Fronten je Kernplatz (die sind vermessen). Gegner.Frontwahl.Klippen 0 = wie bis 0.13.
	const bool bKlippenwahl = !Fest && TDBalance::Wert(TEXT("Gegner.Frontwahl.Klippen"), 1.f) > 0.f && TDBalance::Wert(TEXT("Gegner.KlippenProbe"), 1.f) > 0.f;
	const int32 HaengeMax = (int32)TDBalance::Wert(TEXT("Gegner.KlippenSperrenMax"), 12.f);
	const float StartFrei = TDBalance::Wert(TEXT("Gegner.FrontFreiRadius"), 12.f) * 100.f;
	// 01.12. (Release-Lauf, Bohrung-Zwei-Plaetze, Marius: Ursache an der Front): am zweiten Platz nahm Front 1 den laengsten Weg
	// (Suedwesten, 9 Haengestellen durch das Klippenfeld CliffFormation_06), obwohl sechs Richtungen ohne Haengestelle frei waren. Nach
	// den ersten Sperren wichen die Gegner im selben Feld aus, neue Haengestellen kamen dazu, bis die Hoechstzahl 24 je Kern voll war.
	// Jetzt kommen Wege ohne Haengestelle vor Wegen mit Haengestellen; die Laenge entscheidet nur innerhalb der Gruppe.
	// Gegner.Frontwahl.OhneHaenge 0 = wie bis 01.12. (Gegenprobe).
	const bool bOhneHaengeZuerst = bKlippenwahl && TDBalance::Wert(TEXT("Gegner.Frontwahl.OhneHaenge"), 1.f) > 0.f;
	if (mFrontwahlKlippenStand != mKlippenStellen.Num() || mFrontwahlKlippen.Num() > 512)
	{
		mFrontwahlKlippen.Reset();
		mFrontwahlKlippenStand = mKlippenStellen.Num();
	}
	double KlippenZeit = 0.0;
	int32 KlippenGeprobt = 0, KlippenGemerkt = 0;
	TArray<FString> KlippenText;

	// je Richtung der beste gepruefte Punkt (kleinster Umweg), sonst ein Ersatzpunkt mit Boden ohne Wasser
	TArray<FTDFront> Gueltig, Viele, AnKlippe, Ersatz;   // 27.11.: Viele = ueber der Hoechstzahl, AnKlippe = Klippe am Startpunkt
	TArray<FTDFront> MitHaenge;   // 01.12.: Startpunkt frei, aber Haengestellen am Weg (bis zur Hoechstzahl) - nach den Wegen ohne
	TArray<FString> Richtungen;
	// 18.11.: je Richtung und Abstand der Kandidat (fuer feste Fronten je Kernplatz)
	const float Abstaende[3] = { S.MinAbstand, 0.5f * (S.MinAbstand + S.MaxAbstand), S.MaxAbstand };
	FTDFront Kand[16][3];
	int32 OhneBoden = 0, Wasser = 0, ZuHoch = 0, OhneNetz = 0, OhnePfad = 0, Teilweise = 0, Umwege = 0, Tuerme = 0, WasserWeg = 0;
	for (int32 r = 0; r < 16; ++r)
	{
		const float Winkel = 22.5f * r;
		FTDFront Beste, ErsatzPunkt;
		float BesterUmweg = TNumericLimits<float>::Max();
		int32 BesteKlasse = 4;   // 0 = Startpunkt frei, 1 = dazu mehr Haengestellen als Sperrflaechen, 2 = Klippe am Startpunkt,
		                         // 3 (01.12.) = frei mit Haengestellen bis zur Hoechstzahl - Rang 0 < 3 < 1 < 2 (Rang())
		FString KlippenGrund;
		bool bErsatz = false;
		FString Grund;   // 18.11.: je Abstand das Ergebnis fuers Richtungsprotokoll
		for (int32 k = 0; k < 3; ++k)
		{
			const float Abstand = Abstaende[k];
			Kand[r][k].Winkel = Winkel;
			Kand[r][k].Richtung = r;
			Kand[r][k].Abstand = k;
			Kand[r][k].Ort = Mitte + FRotator(0.f, Winkel, 0.f).Vector() * Abstand;
			bool bTreffer = false, bWasser = false;
			const FVector Ort = FrontBoden(World, Mitte + FRotator(0.f, Winkel, 0.f).Vector() * Abstand, bTreffer, bWasser);
			if (!bTreffer || bWasser || FMath::Abs(Ort.Z - Mitte.Z) > 4000.f)
			{
				(!bTreffer ? OhneBoden : bWasser ? Wasser : ZuHoch)++;
				Grund += !bTreffer ? TEXT(" Boden-") : bWasser ? TEXT(" Wasser") : TEXT(" hoch");
				continue;
			}
			if (NaheVerteidigung(World, Ort))
			{
				++Tuerme;
				continue;
			}
			Kand[r][k].Ort = Ort;
			if (!bErsatz)
			{
				bErsatz = true;
				ErsatzPunkt.Winkel = Winkel;
				ErsatzPunkt.Ort = Ort;
				ErsatzPunkt.Richtung = r;
				ErsatzPunkt.Abstand = k;
			}
			FNavLocation NavOrt;
			if (!bMitteNav || !Nav->ProjectPointToNavigation(Ort, NavOrt, FVector(500.f, 500.f, 500.f)))
			{
				++OhneNetz;
				Grund += TEXT(" Netz-");
				continue;
			}
			UNavigationPath* Pfad = UNavigationSystemV1::FindPathToLocationSynchronously(World, NavOrt.Location, MitteNav.Location, nullptr, UTDNavFilter::StaticClass());
			if (!PfadAmZiel(Pfad, MitteNav.Location))
			{
				(Pfad && Pfad->IsValid() ? Teilweise : OhnePfad)++;
				Grund += Pfad && Pfad->IsValid() ? TEXT(" teil") : TEXT(" Pfad-");
				continue;
			}
			if (WegDurchWasser(World, Pfad->PathPoints))
			{
				++WasserWeg;
				continue;
			}
			const float Laenge = Pfad->GetPathLength();
			const float Umweg = Laenge / FMath::Max(1.f, FVector::Dist(NavOrt.Location, MitteNav.Location));
			Umwege += Umweg > 1.8f ? 1 : 0;
			Grund += FString::Printf(TEXT(" %.0f%s"), Laenge / 100.f, Umweg > 1.8f ? TEXT("u") : TEXT(""));
			Kand[r][k].Ort = NavOrt.Location;
			Kand[r][k].Weg = Laenge;
			Kand[r][k].Punkte = Pfad->PathPoints;
			int32 Klasse = 0;
			if (bKlippenwahl)
			{
				const uint32 Schluessel = TDWegSchluessel(Pfad->PathPoints);
				FIntPoint Wert(0, 0);
				if (const FIntPoint* Gemerkt = mFrontwahlKlippen.Find(Schluessel))
				{
					Wert = *Gemerkt;
					++KlippenGemerkt;
				}
				else
				{
					const double Ab = FPlatformTime::Seconds();
					int32 AmStart = 0;
					Wert.X = ZaehleKlippenAmWeg(Pfad->PathPoints, AmStart);
					Wert.Y = AmStart + (KlippeNahBei(NavOrt.Location, StartFrei) ? 1000 : 0);
					KlippenZeit += FPlatformTime::Seconds() - Ab;
					++KlippenGeprobt;
					if (!mFrontenUnfertig)   // auf nicht geladener Umgebung fehlen die Klippen: nicht merken
					{
						mFrontwahlKlippen.Add(Schluessel, Wert);
					}
				}
				Kand[r][k].Haenge = Wert.X;
				Kand[r][k].bStartKlippe = Wert.Y > 0;
				Klasse = Wert.Y > 0 ? 2 : (Wert.X > HaengeMax ? 1 : (bOhneHaengeZuerst && Wert.X > 0 ? 3 : 0));
				KlippenGrund += FString::Printf(TEXT(" %s%s%d"), k == 0 ? TEXT("n") : k == 1 ? TEXT("m") : TEXT("f"), Wert.Y > 0 ? TEXT("K") : TEXT(""), Wert.X);
			}
			// Rangfolge der Klassen: ohne Haengestelle, mit wenigen, mit zu vielen, Klippe am Startpunkt
			auto Rang = [](int32 K) { return K == 0 ? 0 : K == 3 ? 1 : K == 1 ? 2 : K == 2 ? 3 : 4; };
			if (Umweg <= 1.8f && (Rang(Klasse) < Rang(BesteKlasse) || (Klasse == BesteKlasse && Umweg < BesterUmweg)))
			{
				BesteKlasse = Klasse;
				BesterUmweg = Umweg;
				Beste = Kand[r][k];   // Winkel, Ort, Weg, Punkte, Richtung, Abstand und die Klippenwerte
			}
		}
		if (Beste.Weg > 0.f)
		{
			(BesteKlasse == 2 ? AnKlippe : BesteKlasse == 1 ? Viele : BesteKlasse == 3 ? MitHaenge : Gueltig).Add(Beste);
		}
		else if (bErsatz)
		{
			Ersatz.Add(ErsatzPunkt);
		}
		Richtungen.Add(FString::Printf(TEXT("r%d %s:%s"), r, *Himmelsrichtung(Winkel, true), *Grund));
		if (!KlippenGrund.IsEmpty())
		{
			KlippenText.Add(FString::Printf(TEXT("r%d %s:%s"), r, *Himmelsrichtung(Winkel, true), *KlippenGrund));
		}
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Fronten-Richtungen (nah/mittel/fern, Weg in m, u = Umweg): %s"), *FString::Join(Richtungen, TEXT(" |")));
	const int32 Saubere = Gueltig.Num() + MitHaenge.Num() + Viele.Num();
	const int32 Gepruefte = Saubere + AnKlippe.Num();
	mGueltigeRichtungen = Gepruefte;

	// Reihenfolge: Start = gepruefte Richtung mit dem laengsten Weg (meiste Vorwarnzeit, 0.56), ohne gepruefte Zufall;
	// dann jeweils die Richtung mit dem groessten Abstand zu den schon gewaehlten.
	// Gepruefte Richtungen haben Vorrang; Ersatzpunkte nur, wenn es zu wenige gepruefte gibt.
	mFronten.Reset();
	TArray<FTDFront> Pool = Gueltig.Num() > 0 ? Gueltig : MitHaenge.Num() > 0 ? MitHaenge : Viele.Num() > 0 ? Viele : AnKlippe.Num() > 0 ? AnKlippe : Ersatz;
	if (Pool.Num() > 0)
	{
		// Zufall fest am Kernort: dieselben Fronten bei jedem Abruf (Test 0.16.4: Wege wechselten bei jedem /td kern wege)
		FRandomStream Zufall(FMath::RoundToInt(Mitte.X / 100.f) * 7919 + FMath::RoundToInt(Mitte.Y / 100.f));
		int32 Start = Zufall.RandRange(0, Pool.Num() - 1);
		for (int32 i = 0; i < Pool.Num(); ++i)
		{
			if (Pool[i].Weg > Pool[Start].Weg)
			{
				Start = i;
			}
		}
		mFronten.Add(Pool[Start]);
	}
	auto Waehle = [this](TArray<FTDFront>& Liste)
	{
		while (mFronten.Num() < KernMaxFronten)
		{
			int32 BesterIndex = INDEX_NONE;
			float BesterAbstand = 0.f;
			for (int32 i = 0; i < Liste.Num(); ++i)
			{
				float MinAbstand = 360.f;
				for (const FTDFront& F : mFronten)
				{
					MinAbstand = FMath::Min(MinAbstand, FMath::Abs(FRotator::NormalizeAxis(Liste[i].Winkel - F.Winkel)));
				}
				// benachbarte Richtungen (< 45 Grad) zaehlen nicht als eigene Front
				if (MinAbstand >= 45.f && MinAbstand > BesterAbstand)
				{
					BesterAbstand = MinAbstand;
					BesterIndex = i;
				}
			}
			if (BesterIndex == INDEX_NONE)
			{
				return;
			}
			mFronten.Add(Liste[BesterIndex]);
			Liste.RemoveAt(BesterIndex);
		}
	};
	Waehle(Gueltig);
	Waehle(MitHaenge);
	Waehle(Viele);
	// 27.11.: Fronten mit Klippe am Startpunkt nur als Auffueller; in der Bohrung gar nicht, sobald es eine andere gibt (wie die
	// Ersatzpunkte seit B17: weniger Fronten heisst mehr Gegner je Weg bei gleicher Wellengroesse)
	if (!(mBohrung && Saubere > 0))
	{
		Waehle(AnKlippe);
	}
	else if (AnKlippe.Num() > 0)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Bohrung: %d Richtungen mit Klippe am Startpunkt ausgelassen, Gegner kommen ueber %d Wege mit freiem Startpunkt"), AnKlippe.Num(), mFronten.Num());
	}
	// 17.11. (B17, Marius: "entsprechend mehr Gegner auf den verbleibenden Wegen"): in der Bohrung keine ungeprueften
	// Ersatzpunkte, sobald es einen geprueften Weg gibt. Die Gegner einer Welle verteilen sich reihum auf die aktiven Fronten,
	// weniger Fronten heisst also mehr Gegner je Weg bei gleicher Wellengroesse.
	if (!(mBohrung && Gepruefte > 0))
	{
		Waehle(Ersatz);
	}
	else if (Ersatz.Num() > 0)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Bohrung: %d Ersatzpunkte ohne geprueften Weg ausgelassen, Gegner kommen ueber %d gepruefte Wege"), Ersatz.Num(), mFronten.Num());
	}

	if (Fest)
	{
		mFronten.Reset();
		int32 Geprueft = 0;
		// 29.11. (GitHub #2, 0.13.0: Fels-S8 auf Erkundung, Welle 19 startete nicht): die Tabelle ist auf Normal vermessen. Auf Erkundung
		// liegen die Kandidaten 50 m weiter draussen; fuer Suedosten gab es auf keinem Abstand einen vollen Weg, die Front kam ungeprueft in
		// den Lauf, und die Zugangspruefung hielt spaeter einen Bau am Ende ihres Teilwegs fuer eine Abriegelung. Jetzt: hat ein Eintrag auf
		// dieser Stufe keinen vollen Weg und ist das Netz fertig, nimmt die Front die naechste Richtung mit vollem Weg, die nicht neben einer
		// anderen festen Front liegt. Ist das Netz nicht fertig, bleibt es wie bisher (ungeprueft, die Neusuche kommt). Gegner.FesteFrontenErsatz 0 = aus.
		const bool bNetzFertig = bMitteNav && !mFrontenUnfertig && Nav && !Nav->IsNavigationBuildInProgress()
			&& TDBalance::Wert(TEXT("Gegner.FesteFrontenErsatz"), 1.f) > 0.f;
		auto Abstand16 = [](int32 A, int32 B) { const int32 D = ((A - B) % 16 + 16) % 16; return FMath::Min(D, 16 - D); };
		for (int32 i = 0; i < 4; ++i)
		{
			// 24.11. (Gras-S8 Front 1: Kandidaten messen ohne neuen Build): Test.FrontR<n>/Test.FrontD<n> >= 0 ersetzen die Tabelle
			const int32 TestR = TDBalance::Ganz(FString::Printf(TEXT("Test.FrontR%d"), i + 1), -1);
			const int32 TestD = TDBalance::Ganz(FString::Printf(TEXT("Test.FrontD%d"), i + 1), -1);
			const int32 r = TestR >= 0 ? TestR : Fest->R[i], k = FMath::Clamp(TestD >= 0 ? TestD : Fest->D[i], 0, 2);
			if (TestR >= 0 || TestD >= 0)
			{
				UE_LOG(LogFicsitTD, Log, TEXT("Fronten fest: Front %d aus dem Selbsttest r=%d d=%d (Tabelle r=%d d=%d)"), i + 1, r, k, Fest->R[i], Fest->D[i]);
			}
			if (r < 0 || r > 15)
			{
				continue;
			}
			// Gemessen auf Normal; andere Stufen haben andere Abstaende. Ohne vollen Weg am festen Abstand den naechsten Abstand
			// derselben Richtung nehmen (erst +-1, dann +-2), die Richtung bleibt fest
			int32 Wahl = k;
			for (const int32 Versatz : { 0, -1, 1, -2, 2 })
			{
				const int32 kk = k + Versatz;
				if (kk >= 0 && kk <= 2 && Kand[r][kk].Weg > 0.f)
				{
					Wahl = kk;
					break;
				}
			}
			int32 rWahl = r;
			if (Kand[r][Wahl].Weg <= 0.f && bNetzFertig)
			{
				int32 ErsatzR = INDEX_NONE, ErsatzK = INDEX_NONE;
				for (int32 Schritt = 1; Schritt <= 8 && ErsatzR == INDEX_NONE; ++Schritt)
				{
					for (const int32 Seite : { 1, -1 })
					{
						const int32 rr = ((r + Seite * Schritt) % 16 + 16) % 16;
						bool bBelegt = false;
						for (int32 j = 0; j < 4; ++j)
						{
							bBelegt |= j != i && Fest->R[j] >= 0 && Abstand16(rr, Fest->R[j]) <= 1;
						}
						for (const FTDFront& F : mFronten)
						{
							bBelegt |= F.Richtung >= 0 && Abstand16(rr, F.Richtung) <= 1;
						}
						if (bBelegt)
						{
							continue;
						}
						for (const int32 Versatz : { 0, -1, 1, -2, 2 })
						{
							const int32 kk = k + Versatz;
							if (kk >= 0 && kk <= 2 && Kand[rr][kk].Weg > 0.f)
							{
								ErsatzR = rr;
								ErsatzK = kk;
								break;
							}
						}
						if (ErsatzR != INDEX_NONE)
						{
							break;
						}
					}
				}
				if (ErsatzR != INDEX_NONE)
				{
					UE_LOG(LogFicsitTD, Log, TEXT("Fronten fest: Front %d r=%d hat auf Stufe %s keinen vollen Weg - ersetzt durch r=%d d=%d (%s, Weg %.0f m)"),
						i + 1, r, S.Name, ErsatzR, ErsatzK, *Himmelsrichtung(Kand[ErsatzR][ErsatzK].Winkel), Kand[ErsatzR][ErsatzK].Weg / 100.f);
					rWahl = ErsatzR;
					Wahl = ErsatzK;
				}
				else
				{
					UE_LOG(LogFicsitTD, Log, TEXT("Fronten fest: Front %d r=%d hat auf Stufe %s keinen vollen Weg und keine freie Ersatzrichtung - bleibt ungeprueft"), i + 1, r, S.Name);
				}
			}
			mFronten.Add(Kand[rWahl][Wahl]);
			Geprueft += Kand[rWahl][Wahl].Weg > 0.f ? 1 : 0;
		}
		UE_LOG(LogFicsitTD, Log, TEXT("Fronten fest fuer Kernplatz %s: %d von %d mit vollem Weg"), *FestKern->mLaufPlatz, Geprueft, mFronten.Num());
		// Fehlt einer festen Front noch der Weg, ist das Netz nicht fertig: wie "0 von 16" behandeln (Nachpruefung, Neusuche vor
		// der Klippenprobe, Start wartet bis Gegner.FrontenWarteMax, sonst Sicherheitsnetz "Fronten ungeprueft")
		mGueltigeRichtungen = Geprueft == mFronten.Num() ? mGueltigeRichtungen : 0;
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Fronten (%s): %d von 16 Richtungen geprueft gueltig, %d Fronten gewaehlt"), S.Name, mGueltigeRichtungen, mFronten.Num());
	UE_LOG(LogFicsitTD, Log, TEXT("Fronten verworfen: ohne Boden %d, Wasser %d, Hoehe %d, ohne Netz %d (Kern auf Netz: %s), kein Pfad %d, teilweise %d, Umweg %d, Turm in 60 m %d, Weg durch Wasser %d"),
		OhneBoden, Wasser, ZuHoch, OhneNetz, bMitteNav ? TEXT("ja") : TEXT("nein"), OhnePfad, Teilweise, Umwege, Tuerme, WasserWeg);
	UE_LOG(LogFicsitTD, Log, TEXT("Fronten %s"), *NavDiagnose(World, Mitte));
	if (bKlippenwahl)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Frontwahl Klippen (n/m/f = nah/mittel/fern, Zahl = Haengestellen am Weg, K = Klippe am Startpunkt): %s"), *FString::Join(KlippenText, TEXT(" |")));
		UE_LOG(LogFicsitTD, Log, TEXT("Frontwahl: %d Richtungen mit freiem Startpunkt (davon %d ohne Haengestelle, %d mit mehr als %d Haengestellen), %d nur mit Klippe am Startpunkt; %d Wege geprobt in %.1f ms, %d aus dem Speicher"),
			Saubere, Gueltig.Num(), Viele.Num(), HaengeMax, AnKlippe.Num(), KlippenGeprobt, KlippenZeit * 1000.0, KlippenGemerkt);
	}
	for (int32 i = 0; i < mFronten.Num(); ++i)
	{
		const FString Klippen = bKlippenwahl && mFronten[i].Weg > 0.f
			? FString::Printf(TEXT(", %d Haengestellen am Weg, Startpunkt %s"), mFronten[i].Haenge, mFronten[i].bStartKlippe ? TEXT("AN EINER KLIPPE") : TEXT("frei")) : FString();
		UE_LOG(LogFicsitTD, Log, TEXT("Front %d: %s bei %s (r=%d d=%d)%s"), i + 1, *FrontText(mFronten, i, true), *mFronten[i].Ort.ToCompactString(), mFronten[i].Richtung, mFronten[i].Abstand, *Klippen);
	}
}

TArray<FTDFront> UTDWaveSubsystem::PruefeFrontenAn(const FVector& Mitte, int32 Stufe, int32& OutGueltig)
{
	const TArray<FTDFront> AlteFronten = mFronten;
	const int32 AlteGueltig = mGueltigeRichtungen;
	const int32 AlteStufe = mStufe;
	mStufe = FMath::Clamp(Stufe, 0, 3);
	const bool bUnfertigAlt = mFrontenUnfertig;   // Probemessung fuer eine andere Stufe: der Merker gehoert den echten Fronten
	SucheFronten(Mitte);
	mFrontenUnfertig = bUnfertigAlt;
	TArray<FTDFront> Ergebnis = mFronten;
	OutGueltig = mGueltigeRichtungen;
	mFronten = AlteFronten;
	mGueltigeRichtungen = AlteGueltig;
	mStufe = AlteStufe;
	return Ergebnis;
}

TArray<FString> UTDWaveSubsystem::GetFrontenText(ATDDefenseCore* Kern)
{
	TArray<FString> Zeilen;
	if (!Kern)
	{
		return Zeilen;
	}
	// 0.14 (E4): beim Mitspieler kommen die Fronten vom Server - dort gibt es kein Navigationsnetz zum Suchen
	if (!mSpiegel && (mLauf == ETDLauf::Aus || mFronten.Num() == 0))
	{
		FrontenFuer(Kern);
	}
	// 18.11. (B24, Handspiel Gras-S2): beim Einsatzstart ist das Netz oft noch im Aufbau (erste Suche 3 von 4, Nachpruefung nach 2 min
	// 4 von 4). In der Bauphase ist "0" kein Fehler, sondern "noch nicht geprueft": das Ergebnis meldet PruefeFrontenNach im Chat
	const bool bNochOffen = mGueltigeRichtungen == 0 && mLauf == ETDLauf::Aufbau;
	if (bNochOffen)
	{
		Zeilen.Add(TDF(TEXT("Fronten (%s): Die Wege werden noch geprüft, das Navigationsnetz baut sich auf. Das Ergebnis kommt gleich im Chat."),
			TEXT("Fronts (%s): Paths are still being checked while the navigation mesh builds. The result follows shortly in chat."), *StufenAnzeige(mStufe)));
	}
	else
	{
		Zeilen.Add(TDF(TEXT("Fronten (%s): %d von 16 Richtungen begehbar."), TEXT("Fronts (%s): %d of 16 directions passable."), *StufenAnzeige(mStufe), mGueltigeRichtungen));
	}
	const int32 Aktiv = mLauf == ETDLauf::Aus ? AktiveFrontenFuer(1) : AktiveFrontenFuer(FMath::Max(1, mWelle));
	for (int32 i = 0; i < mFronten.Num(); ++i)
	{
		FString Ab;
		if (i >= Aktiv)
		{
			// erste Welle, in der diese Front dazukommt
			for (int32 w = 1; w <= 200; ++w)
			{
				if (AktiveFrontenFuer(w) > i)
				{
					Ab = TDF(TEXT(" - ab Welle %d"), TEXT(" - from wave %d"), w);
					break;
				}
			}
			if (Ab.IsEmpty())
			{
				Ab = TDT(TEXT(" - Reserve"), TEXT(" - reserve"));
			}
		}
		Zeilen.Add(FString::Printf(TEXT("%d. %s%s"), i + 1, *FrontName(i), *Ab));
	}
	if (mGueltigeRichtungen == 0 && !bNochOffen && !mSpiegel)
	{
		Zeilen.Add(TDT(TEXT("Kein Weg geprüft (Navigationsnetz fehlt dort?) - Gegner kommen aus ungeprüften Richtungen."), TEXT("No path checked (navigation mesh missing there?) - enemies come from unchecked directions.")));
		Zeilen.Add(NavDiagnose(GetWorld(), Kern->GetActorLocation()));
	}
	return Zeilen;
}

TArray<TArray<FVector>> UTDWaveSubsystem::BerechneWege(ATDDefenseCore* Kern, FString& Bericht)
{
	if (Kern)
	{
		EntschaerfeLogistik(Kern->GetActorLocation());
	}
	TArray<TArray<FVector>> Wege;
	if (!Kern)
	{
		return Wege;
	}
	const FVector Mitte = Kern->GetActorLocation();
	if (mLauf == ETDLauf::Aus || mFronten.Num() == 0)
	{
		FrontenFuer(Kern);
	}
	UWorld* World = GetWorld();
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	FNavLocation MitteNav;
	if (!Nav || !Nav->ProjectPointToNavigation(Mitte, MitteNav, FVector(1200.f, 1200.f, 1000.f)))
	{
		Bericht = TDT(TEXT("Kein Navigationsnetz am Kern - keine Wegvorschau möglich."), TEXT("No navigation mesh at the Core - no path preview possible."));
		return Wege;
	}
	// 29.11. (Live-Test Marius: "nur Wege in der Vorschau, die auch angekuendigt sind"): nur die Fronten der naechsten Welle. Bis dahin
	// zeigte die Vorschau auch die Front, die erst spaeter dazukommt ("kommt spaeter"). Eine neue Front wird in der Bauphase davor angesagt.
	const int32 Welle = FMath::Max(1, mLauf == ETDLauf::Aufbau ? mWelle + 1 : mWelle);
	const int32 Aktiv = AktiveFrontenFuer(Welle);
	const int32 Anzahl = FMath::Min(mFronten.Num(), Aktiv);
	TArray<FString> Teile;
	for (int32 i = 0; i < Anzahl; ++i)
	{
		FTDFront& F = mFronten[i];
		UNavigationPath* Pfad = UNavigationSystemV1::FindPathToLocationSynchronously(World, F.Ort, MitteNav.Location, nullptr, UTDNavFilter::StaticClass());
		if (!Pfad || !Pfad->IsValid() || Pfad->PathPoints.Num() < 2)
		{
			Teile.Add(TDF(TEXT("%s: kein Weg"), TEXT("%s: no path"), *Himmelsrichtung(F.Winkel)));
			continue;
		}
		F.Punkte = Pfad->PathPoints;
		// 29.11. (GitHub #2): Weg > 0 heisst "geprueft, voller Weg" (Frontwahl, Zugangspruefung, Spielstand). Ein Teilweg der Vorschau
		// machte eine ungepruefte Front sonst zur geprueften - nur ein voller Weg setzt die Laenge.
		if (PfadAmZiel(Pfad, MitteNav.Location))
		{
			F.Weg = Pfad->GetPathLength();
		}
		Wege.Add(F.Punkte);
		Teile.Add(FString::Printf(TEXT("%s %.0f m%s"), *Himmelsrichtung(F.Winkel), Pfad->GetPathLength() / 100.f,
			!PfadAmZiel(Pfad, MitteNav.Location) ? *TDT(TEXT(" (TEILWEISE)"), TEXT(" (PARTIAL)")) : TEXT("")));
	}
	Bericht = TDF(TEXT("Wege: %s"), TEXT("Paths: %s"), *FString::Join(Teile, TEXT("; ")));
	return Wege;
}

void UTDWaveSubsystem::PruefeVersorgung() const
{
	int32 Tuerme = 0;
	TArray<const ATDTurretBase*> OhneMunition, OhneStrom, OhneRezept;
	auto Liste = [](const TArray<const ATDTurretBase*>& Wer)
	{
		TArray<FString> Namen;
		for (const ATDTurretBase* T : Wer)
		{
			Namen.Add(T->GetTurmAnzeige());
		}
		return FString::Join(Namen, TEXT(", "));
	};
	for (TActorIterator<ATDTurretBase> It(GetWorld()); It; ++It)
	{
		++Tuerme;
		if (!It->GetCurrentRecipe())                        OhneRezept.Add(*It);
		else if (!It->HatMunition())                        OhneMunition.Add(*It);
		if (It->RunsOnPower() && !It->HasPower())           OhneStrom.Add(*It);
	}
	if (Tuerme == 0)
	{
		Ansage(TD_ZWEI(TDT(TEXT("Versorgung: noch kein Turm gebaut!"), TEXT("Supply: no turret built yet!"))));
		return;
	}
	if (OhneMunition.Num() + OhneStrom.Num() + OhneRezept.Num() == 0)
	{
		Ansage(TD_ZWEI(TDF(TEXT("Versorgung: alle %d Türme haben Munition und Strom."), TEXT("Supply: all %d turrets have ammo and power."), Tuerme)));
	}
	else
	{
		FTDZwei Text = Tuerme == 1 ? TD_ZWEI(TDT(TEXT("Versorgung WARNUNG (1 Turm):"), TEXT("Supply WARNING (1 turret):")))
			: TD_ZWEI(TDF(TEXT("Versorgung WARNUNG (%d Türme):"), TEXT("Supply WARNING (%d turrets):"), Tuerme));
		if (OhneMunition.Num()) Text += TD_ZWEI(TDF(TEXT(" ohne Munition: %s;"), TEXT(" no ammo: %s;"), *Liste(OhneMunition)));
		if (OhneStrom.Num())    Text += TD_ZWEI(TDF(TEXT(" ohne Strom: %s;"), TEXT(" no power: %s;"), *Liste(OhneStrom)));
		if (OhneRezept.Num())   Text += TD_ZWEI(TDF(TEXT(" ohne Rezept: %s;"), TEXT(" no recipe: %s;"), *Liste(OhneRezept)));
		Ansage(Text);
	}
	// 02.12.2026 (Marius, Entscheidung 6): "hat Strom" sagt nur etwas ueber die Bauphase - die Spitze kommt erst in der Welle
	PruefeStrombilanz(LaeuftWelle() ? TEXT("Welle") : TEXT("Wellenstart"));
}

void UTDWaveSubsystem::PruefeStrombilanz(const TCHAR* Anlass) const
{
	// 02.12.2026 (Marius, Entscheidung 6 zu Notizen/Konzept-Livetest-Punkte-2026-12-02.md, Option 3B): Abwehr-Bauten ziehen ihren Strom
	// erst in der Welle (Zaun bei Gegnern in 15 m, Teslaspule beim Laden ...). Vor der Welle zeigen Netz, Lampe und Versorgungszeile
	// den Ruhezustand, die Sicherung fliegt in der Welle. Bilanz je Netz: Spitze (Bedarf der Abwehr-Bauten beim Arbeiten + Fabrik jetzt)
	// gegen Kraftwerke mit Brennstoff + Akku (gespeicherte Energie ueber die angenommene Wellendauer; der Akku ruht in der Bauphase).
	if (TDBalance::Wert(TEXT("Strom.Bilanz.Aktiv"), 1.f) <= 0.f)
	{
		return;
	}
	UWorld* World = GetWorld();
	const int32 Welle = GetFreigabeWelle();
	const TArray<FTDStromNetz> Netze = FTDStrom::Bilanz(World, FTDStrom::Wellendauer(Welle));
	const float Toleranz = TDBalance::Wert(TEXT("Strom.Bilanz.Toleranz"), 1.f);
	for (const FTDStromNetz& N : Netze)
	{
		const float Fehlt = N.Fehlt();
		const bool bReicht = Fehlt <= Toleranz;
		UE_LOG(LogFicsitTD, Log, TEXT("Strombilanz W%d (%s): Netz %d: Spitze %.0f MW (Abwehr %d Bauten %.0f MW [%s], Fabrik %.0f MW), Kraftwerke %.0f MW (%d), Akku %.2f MWh = %.0f MW bei %.0f s Welle -> %s %.0f MW"),
			Welle, Anlass, N.Id, N.Spitze(), N.Bauten, N.BautenSpitze, *N.VerbraucherText(4), N.Fabrik, N.Kraftwerke, N.KraftwerkeZahl, N.AkkuMWh, N.AkkuMW, N.Wellendauer,
			bReicht ? TEXT("reicht, Reserve") : TEXT("FEHLT"), FMath::Abs(Fehlt));
		if (bReicht)
		{
			continue;
		}
		// je Welle und Netz einmal; noch einmal nur, wenn sich der Fehlbetrag geaendert hat (z. B. in der Bauphase nachgebaut)
		const FIntPoint Stand(Welle, FMath::RoundToInt(Fehlt / 5.f));
		if (const FIntPoint* Alt = mStromGemeldet.Find(N.Id); Alt && *Alt == Stand)
		{
			continue;
		}
		mStromGemeldet.Add(N.Id, Stand);
		const FString Verbraucher = N.VerbraucherText(3);
		Ansage(TD_ZWEI(TDF(TEXT("Strom WARNUNG für Welle %d: Netz mit %s braucht in der Welle bis %.0f MW (Abwehr %.0f MW, Fabrik %.0f MW), Kraftwerke liefern %.0f MW, Akku %.0f MW - es fehlen %.0f MW, die Sicherung fliegt in der Welle. Mehr Kraftwerke oder Brennstoff, oder Bauten auf ein zweites Netz."),
			TEXT("Power WARNING for wave %d: grid with %s needs up to %.0f MW during the wave (defense %.0f MW, factory %.0f MW), power plants supply %.0f MW, storage %.0f MW - %.0f MW short, the fuse will trip during the wave. Add power plants or fuel, or move buildings to a second grid."),
			Welle, *Verbraucher, N.Spitze(), N.BautenSpitze, N.Fabrik, N.Kraftwerke, N.AkkuMW, Fehlt)));
	}
}

bool UTDWaveSubsystem::Sammelzeile() const
{
	const UTDEinsatzSubsystem* Einsatz = GetWorld() ? GetWorld()->GetSubsystem<UTDEinsatzSubsystem>() : nullptr;
	return !mBohrung && Einsatz && Einsatz->IstAktiv() && TDBalance::Ganz(TEXT("Chat.Sammelzeile"), 1) > 0;
}

void UTDWaveSubsystem::Ansage(const FString& Text) const
{
	Ansage(FTDZwei(Text));
}

void UTDWaveSubsystem::Ansage(const FTDZwei& Text) const
{
	UE_LOG(LogFicsitTD, Log, TEXT("Ansage: %s"), *Text.Hier());
	TDChat::AnAlle(this, Text, FTDZwei(TEXT("Abwehrkern"), TEXT("Defense Core")), FLinearColor(1.f, 0.5f, 0.05f));
}

bool UTDWaveSubsystem::StarteKernVerteidigung(ATDDefenseCore* Kern, int32 Wellen, float ErsterCountdown, float Countdown, int32 Stufe)
{
	TD_NUR_SERVER(false)
	mPlanWelle = -1;   // T3: Wellenplan haengt an Kern und Stufe
	mFrontCheckWelle = -1;
	mFrontCheckFruehWelle = -1;
	mStromGemeldet.Reset();   // 02.12.2026: Strombilanz-Warnungen je Lauf neu
	mKlippenWarte = 0.f;
	mKernZugang = FTDKernZugang();   // 0.13 K1
	mZugangWarte = 0.f;
	mZugangPruefUhr = 0.f;
	// 18.11.: Abgleich vor Welle 1 - P12-E5 zeigte zwei stabile Zustaende je nach Ladestand des Netzes (Nordwesten 343 m frueh,
	// Norden 357 m spaeter); der Abgleich schaltete auf den spaeteren um. Deshalb aus (Gegner.FrontenAbgleich 0), bis Marius entscheidet.
	mFrontenStabil = TDBalance::Wert(TEXT("Gegner.FrontenAbgleich"), 0.f) <= 0.f;
	mFrontenWarte = 0.f;
	mFrontenSuchUhr = 0.f;
	if (!Kern || mLauf != ETDLauf::Aus)
	{
		return false;
	}
	mStufe = FMath::Clamp(Stufe, 0, 3);
	{
		FString Bericht;
		if (const int32 Weg = RaeumeWaisen(GetWorld(), Kern->GetActorLocation(), 60000.f, Bericht))
		{
			Ansage(TD_ZWEI(TDF(TEXT("%d liegengebliebene Wellengegner entfernt (%s)."), TEXT("%d leftover wave enemies removed (%s)."), Weg, *Bericht)));
		}
	}
	const FTDStufe& S = GetStufe(mStufe);
	mKern = Kern;
	Kern->mLaufEnde = 0;   // 0.9.6: neuer Durchgang, Ende-Auswahl im Kern-Menue weg
	Kern->mAdaGesagt.Reset();   // 0.12-dev: ADA-Ansagen je Lauf einmal
	Kern->SetzeMaxLP(S.KernLP);
	Kern->Aufladen();
	mWelle = 0;
	mWellenGesamt = FMath::Clamp(Wellen, 0, 500);   // 0 = endlos
	mZwischenCountdown = FMath::Max(10.f, Countdown < 0.f ? S.Zwischen : Countdown);
	mLauf = ETDLauf::Aufbau;
	mCountdown = FMath::Max(10.f, ErsterCountdown < 0.f ? S.Aufbau : ErsterCountdown);
	FrontenFuer(Kern);   // dieselben Fronten wie in der Vorschau (bei gleicher Stufe)
	const FTDZwei StufenText = TD_ZWEI(StufenAnzeige(mStufe));
	const FTDZwei WellenText = TD_ZWEI(mWellenGesamt > 0 ? TDF(TEXT("%d Wellen"), TEXT("%d waves"), mWellenGesamt) : TDT(TEXT("endlos"), TEXT("endless")));
	if (mBohrung)
	{
		// 0.12-dev: Ansage kommt aus StarteBohrung (Meldung an den Spieler)
	}
	else if (mEndlos)
	{
		Ansage(TD_ZWEI(TDF(TEXT("Endlos-Wellen gestartet (%s): Kern %.0f LP, eine Front. Erste Welle in %.0f min, danach alle %.0f min ab Wellenbeginn - mit jeder Welle etwas schneller, nach jeder Bosswelle %.0f min Pause. Anhalten geht nicht: Munition herstellen und Türme versorgen!"),
			TEXT("Endless waves started (%s): Core %.0f HP, one front. First wave in %.0f min, then every %.0f min from wave start - a little faster each wave, %.0f min break after every boss wave. No pausing: produce ammo and keep your turrets supplied!"),
			*StufenText.Jetzt(), S.KernLP, mCountdown / 60.f, mZwischenCountdown / 60.f, TDBalance::Wert(TEXT("Endlos.BossPause"), 300.f) / 60.f)));
	}
	else if (mManuell)
	{
		Ansage(TD_ZWEI(TDF(TEXT("Einsatz gestartet (%s): %s, Kern %.0f LP. Bauen ohne Zeitdruck - die Welle startest du am Kern (E) mit \"Welle starten\"."),
			TEXT("Operation started (%s): %s, Core %.0f HP. Build without time pressure - start the wave at the Core (E) with \"Start wave\"."),
			*StufenText.Jetzt(), *WellenText.Jetzt(), S.KernLP)));
	}
	else
	{
		Ansage(TD_ZWEI(TDF(TEXT("Kern-Verteidigung gestartet (%s): %s, Kern %.0f LP. Erste Welle in %.0f min, danach alle %.0f min Aufbau. Munitions-Produktion aufbauen und Türme versorgen! (Sofort: am Kern \"Welle starten\")"),
			TEXT("Core defense started (%s): %s, Core %.0f HP. First wave in %.0f min, then %.0f min build time each. Set up ammo production and supply your turrets! (Now: \"Start wave\" at the Core)"),
			*StufenText.Jetzt(), *WellenText.Jetzt(), S.KernLP, mCountdown / 60.f, mZwischenCountdown / 60.f)));
	}
	TArray<FString> FrontenDe, FrontenEn;
	{
		TDSprache::FErzwinge Sprache(0);
		FrontenDe = GetFrontenText(Kern);
	}
	{
		TDSprache::FErzwinge Sprache(1);
		FrontenEn = GetFrontenText(Kern);
	}
	for (int32 i = 0; i < FrontenDe.Num(); ++i)
	{
		Ansage(FTDZwei(FrontenDe[i], FrontenEn.IsValidIndex(i) ? FrontenEn[i] : FrontenDe[i]));
	}
	if (mGueltigeRichtungen > 0 && mGueltigeRichtungen < S.FrontenStart)
	{
		Ansage(TD_ZWEI(TDF(TEXT("Nur %d begehbare Richtung(en): leichter, aber eng. Wegvorschau: /td kern wege"), TEXT("Only %d passable direction(s): easier, but tight. Path preview: /td kern wege"), mGueltigeRichtungen)));
	}
	else
	{
		Ansage(TD_ZWEI(TDT(TEXT("Wegvorschau der Gegner: /td kern wege"), TEXT("Enemy path preview: /td kern wege"))));
	}
	MarkiereFronten();
	if (mGueltigeRichtungen == 0)
	{
		GetWorld()->GetTimerManager().SetTimer(mFrontenNachTimer, FTimerDelegate::CreateUObject(this, &UTDWaveSubsystem::PruefeFrontenNach), 15.f, true);
	}
	SpeichereLauf();
	return true;
}

void UTDWaveSubsystem::PruefeFrontenNach()
{
	ATDDefenseCore* Kern = mKern.Get();
	if (mLauf != ETDLauf::Aufbau || !Kern || mGueltigeRichtungen > 0)
	{
		GetWorld()->GetTimerManager().ClearTimer(mFrontenNachTimer);
		return;
	}
	SucheFronten(Kern->GetActorLocation());
	UE_LOG(LogFicsitTD, Log, TEXT("Fronten-Nachpruefung: %d Richtungen begehbar"), mGueltigeRichtungen);
	if (mGueltigeRichtungen > 0)
	{
		GetWorld()->GetTimerManager().ClearTimer(mFrontenNachTimer);
		Ansage(TD_ZWEI(TDF(TEXT("Wege geprüft: die erste Welle kommt aus %s. Markierung auf Karte und Kompass ist aktualisiert."), TEXT("Paths checked: the first wave comes from %s. The marker on map and compass is updated."), *FrontName(0))));
		SpeichereLauf();
		MarkiereFronten();
	}
}

bool UTDWaveSubsystem::NaechsteWelleJetzt()
{
	TD_NUR_SERVER(false)
	if (mLauf != ETDLauf::Aufbau)
	{
		return false;
	}
	// 0.11 (Marius 15.11.): Endlos - wer vorzieht, bekommt Coupons fuer die Restzeit (Standard 1 je 10 s)
	if (mEndlos && mCountdown > 0.f)
	{
		const float JeCoupon = FMath::Max(1.f, TDBalance::Wert(TEXT("Endlos.VorziehSekundenJeCoupon"), 10.f));
		const int32 Bonus = FMath::FloorToInt(mCountdown / JeCoupon);
		if (UTDEinsatzSubsystem* Einsatz = GetWorld() ? GetWorld()->GetSubsystem<UTDEinsatzSubsystem>() : nullptr)
		{
			if (Bonus > 0 && Einsatz->IstAktiv())
			{
				Einsatz->GibEndlosCoupons(Bonus, TD_ZWEI(TDF(TEXT("Welle %d vorgezogen (%.0f s Restzeit)"), TEXT("Wave %d brought forward (%.0f s left)"), mWelle + 1, mCountdown)));
			}
		}
		UE_LOG(LogFicsitTD, Log, TEXT("Endlos: Welle %d vorgezogen, %.0f s Restzeit -> %d Coupons"), mWelle + 1, mCountdown, Bonus);
	}
	mCountdown = 0.f;
	return true;
}

bool UTDWaveSubsystem::SpringeZuWelle(int32 N)
{
	TD_NUR_SERVER(false)
	if (mLauf != ETDLauf::Aufbau || N < 1 || (mWellenGesamt > 0 && N > mWellenGesamt))
	{
		return false;
	}
	// Test (Marius 0.44): uebersprungene Wellen zaehlen als geschafft - EP, FP und Biomasse wie nach der Welle (Kern voll)
	int32 Belohnt = 0;
	if (UTDEinsatzSubsystem* Einsatz = GetWorld() ? GetWorld()->GetSubsystem<UTDEinsatzSubsystem>() : nullptr)
	{
		if (Einsatz->IstAktiv())
		{
			for (int32 W = mWelle + 1; W < N; ++W)
			{
				Einsatz->WelleBeendet(W, 100.f);
				++Belohnt;
			}
		}
	}
	mWelle = N - 1;
	SpeichereLauf();
	const FTDZwei BelohnText = TD_ZWEI(Belohnt > 0 ? TDF(TEXT(", Belohnung für %d übersprungene Wellen gutgeschrieben"), TEXT(", reward for %d skipped waves credited"), Belohnt) : FString());
	Ansage(TD_ZWEI(TDF(TEXT("Test: nächste Welle ist %d (%d Front(en))%s."), TEXT("Test: next wave is %d (%d front(s))%s."), N, AktiveFrontenFuer(N), *BelohnText.Jetzt())));
	if (AktiveFrontenFuer(N) > AktiveFrontenFuer(FMath::Max(1, N - 1)))
	{
		Ansage(TD_ZWEI(TDF(TEXT("ACHTUNG: Ab Welle %d greifen sie auch aus %s an! Die neue Front ist auf Karte und Kompass markiert."), TEXT("WARNING: From wave %d they also attack from %s! The new front is marked on map and compass."), N, *FrontName(AktiveFrontenFuer(N) - 1)) + NeueFrontErsterAngriff()));
	}
	if (N % 10 == 0)
	{
		Ansage(TD_ZWEI(TDF(TEXT("WARNUNG: Welle %d ist ein BOSSKAMPF."), TEXT("WARNING: Wave %d is a BOSS FIGHT."), N)));
	}
	MarkiereFronten();
	return true;
}

void UTDWaveSubsystem::StoppeLauf(const FString& Grund)
{
	StoppeLauf(FTDZwei(Grund));   // derselbe Text fuer alle (Entwicklerbefehle)
}

void UTDWaveSubsystem::StoppeLauf(const FTDZwei& Grund)
{
	TD_NUR_SERVER()
	if (mLauf == ETDLauf::Aus)
	{
		return;
	}
	mLauf = ETDLauf::Aus;
	// 0.13 N1: Sperrflaechen bleiben stehen (Lauf 0855: Entfernen am Laufende und Neusetzen bei der naechsten Bohrungspruefung liess
	// das Netz genau beim Start umbauen - "Kein begehbarer Weg"). Sie werden nicht gespeichert und verschwinden mit ihrem Bau.
	RaeumeBauSperren(false);
	EntferneBossBalken();
	EntferneWellenLeiste();
	mNachschub.Reset();
	mNachschubIndex = 0;
	SpeichereLauf();
	MarkiereFronten();
	for (const FTDWellenGegner& G : mGegner)
	{
		if (G.bKern && G.Kreatur.IsValid())
		{
			if (AController* C = G.Kreatur->GetController())
			{
				C->Destroy();
			}
			G.Kreatur->Destroy();
		}
	}
	mGegner.RemoveAll([](const FTDWellenGegner& G) { return G.bKern; });
	Ansage(Grund);
}

void UTDWaveSubsystem::SpeichereLauf() const
{
	if (ATDDefenseCore* Kern = mKern.Get())
	{
		Kern->mLaufAktiv = mLauf != ETDLauf::Aus;
		Kern->mLaufWelle = mWelle;
		Kern->mLaufWellenGesamt = mWellenGesamt;
		Kern->mLaufCountdown = mCountdown;
		// 01.12. L15 (Gegencheck 0.14, Marius: Plan bauen, dann beheben): ein gehaltener Start (Countdown 0, Lauf noch Aufbau) sah im
		// Spielstand aus wie eine laufende Welle (Countdown <= 0) - nach dem Laden kam die vorige Welle noch einmal. Im Aufbau deshalb
		// mindestens 1 s speichern: Laden setzt dann denselben Wellenstart mit 30 s Countdown fort. Schalter fuer die Gegenprobe.
		// Betrifft Laeufe mit ablaufendem Countdown (Endlos, Kern-Verteidigung): der 10-s-Takt speichert beim Nulldurchgang, danach haelt
		// der Start. Im Einsatz setzt "Welle starten" den Countdown ohne Speichern auf 0 (Lauf 01.12.: Gegenprobe im Einsatz ohne Fehler).
		if (mLauf == ETDLauf::Aufbau && mCountdown <= 0.f && TDBalance::Wert(TEXT("Lauf.HaltSpeichertAufbau"), 1.f) > 0.5f)
		{
			Kern->mLaufCountdown = 1.f;
		}
		Kern->mLaufZwischen = mZwischenCountdown;
		Kern->mLaufStufe = mStufe;
		Kern->mLaufManuell = mManuell;
		Kern->mLaufEndlos = mEndlos;
		Kern->mLaufBohrung = mBohrung && mLauf != ETDLauf::Aus;
		Kern->mLaufFrontOrte.Reset();
		Kern->mLaufFrontWinkel.Reset();
		Kern->mLaufFrontWeg.Reset();
		for (const FTDFront& F : mFronten)
		{
			Kern->mLaufFrontOrte.Add(F.Ort);
			Kern->mLaufFrontWinkel.Add(F.Winkel);
			Kern->mLaufFrontWeg.Add(F.Weg);
		}
	}
}

void UTDWaveSubsystem::SetzeLaufFort(ATDDefenseCore* Kern)
{
	TD_NUR_SERVER()
	mPlanWelle = -1;   // T3: Wellenplan haengt an Kern und Stufe
	mFrontCheckWelle = -1;
	mFrontCheckFruehWelle = -1;
	mKlippenWarte = 0.f;
	mKernZugang = FTDKernZugang();   // 0.13 K1
	mZugangWarte = 0.f;
	mZugangPruefUhr = 0.f;
	if (!Kern || mLauf != ETDLauf::Aus)
	{
		return;
	}
	mKern = Kern;
	{
		FString Bericht;
		if (const int32 Weg = RaeumeWaisen(GetWorld(), Kern->GetActorLocation(), 60000.f, Bericht))
		{
			Ansage(TD_ZWEI(TDF(TEXT("%d liegengebliebene Wellengegner aus dem Spielstand entfernt (%s)."), TEXT("%d leftover wave enemies removed from the save (%s)."), Weg, *Bericht)));
		}
	}
	// 0.12-dev (Marius 15.11.: gemuetlich): eine Bohrung wird nach dem Laden nicht fortgesetzt - sie endet ohne Strafe
	if (Kern->mLaufBohrung)
	{
		Kern->mLaufBohrung = false;
		Kern->mLaufAktiv = false;
		Kern->Aufladen();
		UE_LOG(LogFicsitTD, Log, TEXT("Bohrung nach dem Laden beendet (zaehlt als nicht gespielt)"));
		FTimerHandle Handle;
		TWeakObjectPtr<UTDWaveSubsystem> Weak = this;
		GetWorld()->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda([Weak]()
		{
			if (UTDWaveSubsystem* S = Weak.Get())
			{
				S->Ansage(TD_ZWEI(TDT(TEXT("Die Bohrung von vor dem Speichern ist beendet - ohne Strafe. Starte sie am Kern neu, wenn du willst."),
					TEXT("The drilling from before saving has ended - no penalty. Restart it at the Core if you like."))));
			}
		}), 5.f, false);
		return;
	}
	mWellenGesamt = Kern->mLaufWellenGesamt;
	mZwischenCountdown = Kern->mLaufZwischen;
	mStufe = FMath::Clamp(Kern->mLaufStufe, 0, 3);
	mManuell = Kern->mLaufManuell;
	mEndlos = Kern->mLaufEndlos;
	mFronten.Reset();
	for (int32 i = 0; i < Kern->mLaufFrontOrte.Num(); ++i)
	{
		FTDFront F;
		F.Ort = Kern->mLaufFrontOrte[i];
		F.Winkel = Kern->mLaufFrontWinkel.IsValidIndex(i) ? Kern->mLaufFrontWinkel[i] : 0.f;
		F.Weg = Kern->mLaufFrontWeg.IsValidIndex(i) ? Kern->mLaufFrontWeg[i] : 0.f;
		mFronten.Add(F);
	}
	mGueltigeRichtungen = mFronten.FilterByPredicate([](const FTDFront& F) { return F.Weg > 0.f; }).Num();
	mFrontenKern = Kern;
	mFrontenStufe = mStufe;
	mFrontenStabil = true;   // 18.11.: gespeicherte Fronten gelten (Abgleich nur vor der ersten Welle eines neuen Laufs)
	if (mFronten.Num() == 0)
	{
		SucheFronten(Kern->GetActorLocation());   // Spielstand von vor 0.16
	}
	// War gerade eine Welle unterwegs, wird sie nach kurzer Pause wiederholt (Kreaturen werden nicht mitgespeichert)
	const bool bWarWelle = Kern->mLaufCountdown <= 0.f;
	// 17.11. (P16/A9): neue Staende sagen selbst, welche Welle sie wiederholen; alte rechnen wie bisher
	if (bWarWelle && Kern->mLaufWiederholWelle > 0)
	{
		mWelle = FMath::Max(0, Kern->mLaufWiederholWelle - 1);
	}
	else
	{
		mWelle = bWarWelle ? FMath::Max(0, Kern->mLaufWelle - 1) : Kern->mLaufWelle;
	}
	Kern->mLaufWiederholWelle = 0;
	mCountdown = bWarWelle ? 60.f : FMath::Max(30.f, Kern->mLaufCountdown);
	mLauf = ETDLauf::Aufbau;
	UE_LOG(LogFicsitTD, Log, TEXT("Kern-Verteidigung fortgesetzt: Welle %d/%d, Countdown %.0f s"), mWelle + 1, mWellenGesamt, mCountdown);
	// Ansage verzoegert, damit der Chat nach dem Laden bereit ist
	FTimerHandle Handle;
	TWeakObjectPtr<UTDWaveSubsystem> Weak = this;
	GetWorld()->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda([Weak]()
	{
		if (UTDWaveSubsystem* S = Weak.Get())
		{
			S->Ansage(TD_ZWEI(TDF(TEXT("Kern-Verteidigung fortgesetzt: Welle %d in %.0f s."), TEXT("Core defense resumed: wave %d in %.0f s."), S->mWelle + 1, S->mCountdown)));
			S->MarkiereFronten();
		}
	}), 5.f, false);
}

void UTDWaveSubsystem::KernGefallen(ATDDefenseCore* Kern)
{
	TD_NUR_SERVER()
	if (mLauf != ETDLauf::Aus && Kern == mKern.Get())
	{
		// 0.9.6 (Gesamtreview 12.11.): die verlorene Welle fehlte in Messung und Statistik - wie eine beendete Welle auswerten
		if (mLauf == ETDLauf::Welle)
		{
			EntferneWellenLeiste();
			WelleAusgewertet(0.f, true);
		}
		const int32 Welle = mWelle;
		if (mBohrung)
		{
			// 0.12-dev: der Bohrer geht nie verloren - nur der Lauf endet, der Ertrag bis hierher bleibt
			BohrungEnde(false, TD_ZWEI(TDF(TEXT("Bohrung in Welle %d gescheitert - der Bohrer repariert sich, versuch es nochmal"), TEXT("Drilling failed in wave %d - the drill repairs itself, try again"), Welle)));
			return;
		}
		if (mEndlos)
		{
			// 0.11 (Marius 15.11.): der Endlos-Lauf endet mit Wertung - Bestwert je Startort/Stufe, kein Wiederholen
			FTDZwei Wertung;
			if (UTDEinsatzSubsystem* Einsatz = GetWorld()->GetSubsystem<UTDEinsatzSubsystem>())
			{
				Wertung = Einsatz->WerteEndlosAus(FMath::Max(0, Welle - 1), mStufe);
			}
			StoppeLauf(TD_ZWEI(TDF(TEXT("ENDE: Der Abwehrkern ist in Welle %d gefallen. %s Im Kern-Menü (E am Kern): Lauf beenden - der nächste Lauf ist ein neues Spiel."),
				TEXT("GAME OVER: The Defense Core fell in wave %d. %s In the Core menu (E at the Core): end the run - the next run is a new game."), Welle, *Wertung.Jetzt())));
		}
		else
		{
			// 0.11 (Gegencheck Einsatz, Marius 16.11.): "Neu starten" gibt es fuer Spieler nicht mehr; Abschlussbericht und Bestwert
			FTDZwei Wertung;
			if (UTDEinsatzSubsystem* Einsatz = GetWorld()->GetSubsystem<UTDEinsatzSubsystem>())
			{
				Wertung = Einsatz->WerteEinsatzAus(false, Welle, 0.f);
			}
			// 27.11. (Befund F, Testfenster 5: der englische Mitspieler las "NIEDERLAGE: ..." auf Deutsch): der Text entsteht je Sprache
			auto Von = [this]() -> FString { return mWellenGesamt > 0 ? TDF(TEXT(" von %d"), TEXT(" of %d"), mWellenGesamt) : FString(); };
			StoppeLauf(TD_ZWEI(TDF(TEXT("NIEDERLAGE: Der Abwehrkern ist in Welle %d%s gefallen. %s Im Kern-Menü (E am Kern): Welle wiederholen oder Einsatz beenden."),
				TEXT("DEFEAT: The Defense Core fell in wave %d%s. %s In the Core menu (E at the Core): retry the wave or end the operation."), mWelle, *Von(), *Wertung.Jetzt())));
		}
		Kern->mLaufEnde = 2;
		Kern->mLaufEndWelle = Welle;
	}
}

FString UTDWaveSubsystem::GetLaufText() const
{
	switch (mLauf)
	{
	case ETDLauf::Aufbau:
	{
		const FString StufenText = StufenAnzeige(mStufe);
		const FString GesamtText = mWellenGesamt > 0 ? TDF(TEXT(" von %d"), TEXT(" of %d"), mWellenGesamt) : TDT(TEXT(" (endlos)"), TEXT(" (endless)"));
		return TDF(TEXT("%s - Aufbau: Welle %d%s in %d:%02d min"), TEXT("%s - Build: wave %d%s in %d:%02d min"), *StufenText, mWelle + 1, *GesamtText,
			FMath::FloorToInt(mCountdown / 60.f), FMath::FloorToInt(mCountdown) % 60);
	}
	case ETDLauf::Welle:
	{
		int32 Lebend = 0;
		for (const FTDWellenGegner& G : mGegner)
		{
			Lebend += G.bKern && G.Kreatur.IsValid() && G.Kreatur->IsAliveAndWell() ? 1 : 0;
		}
		int32 Offen = FMath::Max(0, mNachschub.Num() - mNachschubIndex);
		if (mSpiegel)
		{
			// 0.14 (E4): Mitspieler - Gegner und Nachschub kennt nur der Server
			Lebend = mSpiegelStatus.Lebend;
			Offen = mSpiegelStatus.Offen;
		}
		if (mEndlos)
		{
			// Endlos: Restzeit bis zur naechsten Welle (Abstand zaehlt ab Wellenbeginn)
			const int32 Rest = FMath::Max(0, FMath::CeilToInt(EndlosAbstand(mWelle) - mWellenZeit));
			return TDF(TEXT("Welle %d (endlos): %d Gegner übrig, nächste in %d:%02d min, aus %s"), TEXT("Wave %d (endless): %d enemies left, next in %d:%02d min, from %s"),
				mWelle, Lebend + Offen, Rest / 60, Rest % 60, *mRichtungen.Jetzt());
		}
		if (mWellenGesamt <= 0)
		{
			return TDF(TEXT("Welle %d: %d / %d Gegner übrig (%d unterwegs), aus %s"), TEXT("Wave %d: %d / %d enemies left (%d on the way), from %s"), mWelle, Lebend + Offen, mWellenGroesse, Lebend, *mRichtungen.Jetzt());
		}
		return TDF(TEXT("Welle %d von %d: %d / %d Gegner übrig (%d unterwegs), aus %s"), TEXT("Wave %d of %d: %d / %d enemies left (%d on the way), from %s"), mWelle, mWellenGesamt, Lebend + Offen, mWellenGroesse, Lebend, *mRichtungen.Jetzt());
	}
	default:
		return TDT(TEXT("Bereit - /td kern start"), TEXT("Ready - /td kern start"));
	}
}

float UTDWaveSubsystem::EndlosAbstand(int32 Welle) const
{
	return FMath::Max(TDBalance::Wert(TEXT("Endlos.AbstandMin"), 90.f), mZwischenCountdown - TDBalance::Wert(TEXT("Endlos.AbstandJeWelle"), 1.5f) * Welle);
}

FString UTDWaveSubsystem::GetBereitText(bool bKurz) const
{
	// 0.13 K1: der Start wartet, weil ein Bau den Kern abriegelt
	if (mLauf == ETDLauf::Aufbau && mZugangWarte > 0.f && mZugangGemeldet)
	{
		return bKurz ? TDF(TEXT("Welle %d wartet: Kern abgeriegelt"), TEXT("Wave %d waiting: Core sealed off"), mWelle + 1)
			: TDF(TEXT("Welle %d wartet: Kern abgeriegelt durch %s (Kern-Menü: E)"), TEXT("Wave %d waiting: Core sealed off by %s (Core Menu: E)"), mWelle + 1, *mKernZugang.Sperre);
	}
	// 0.14 (E4, Befund Testfenster 2): der Start ist ausgeloest, die Welle haelt aber noch, bis Fronten und Wegenetz geprueft sind
	// (bis zu einer Minute). Vorher stand hier weiter "bereit" - beim Host und beim Mitspieler.
	if (mLauf == ETDLauf::Aufbau && mCountdown <= 0.f)
	{
		return bKurz ? TDF(TEXT("Welle %d startet ..."), TEXT("Wave %d starting ..."), mWelle + 1)
			: TDF(TEXT("Welle %d startet - Wege werden geprüft"), TEXT("Wave %d starting - checking paths"), mWelle + 1);
	}
	// Gegencheck 15.11. (F1): auf Zeit zeigt die Zeile den Countdown statt "3/0 bereit"
	if (!mManuell && mLauf == ETDLauf::Aufbau)
	{
		const int32 Rest = FMath::Max(0, FMath::CeilToInt(mCountdown));
		const FString Nr = mWellenGesamt > 0 ? FString::Printf(TEXT("%d/%d"), mWelle + 1, mWellenGesamt) : FString::FromInt(mWelle + 1);
		return bKurz ? TDF(TEXT("Welle %s in %d:%02d"), TEXT("Wave %s in %d:%02d"), *Nr, Rest / 60, Rest % 60)
			: TDF(TEXT("Welle %s in %d:%02d min (Kern-Menü: E)"), TEXT("Wave %s in %d:%02d min (Core Menu: E)"), *Nr, Rest / 60, Rest % 60);
	}
	if (mWellenGesamt <= 0)
	{
		return bKurz ? TDF(TEXT("Welle %d bereit"), TEXT("Wave %d ready"), mWelle + 1) : TDF(TEXT("Welle %d bereit (Kern-Menü: E)"), TEXT("Wave %d ready (Core Menu: E)"), mWelle + 1);
	}
	return bKurz ? TDF(TEXT("%d / %d bereit"), TEXT("%d / %d ready"), mWelle + 1, mWellenGesamt)
		: TDF(TEXT("Welle %d/%d bereit (Kern-Menü: E)"), TEXT("Wave %d/%d ready (Core Menu: E)"), mWelle + 1, mWellenGesamt);
}

FString UTDWaveSubsystem::OptikFamilie(const UClass* Klasse)
{
	const FString N = Klasse ? Klasse->GetName() : FString();
	if (N.Contains(TEXT("TDFliegerManta"))) return TEXT("Manta");   // 25.11.: Luftgegner (Kernschaden-Messung)
	if (N.Contains(TEXT("TDFliegerVogel"))) return TEXT("Vogel");
	if (N.Contains(TEXT("Johnny")))        return TEXT("Johnny");
	if (N.Contains(TEXT("NuclearHog")))    return TEXT("NuclearHog");
	if (N.Contains(TEXT("CliffHog")))      return TEXT("CliffHog");
	if (N.Contains(TEXT("AlphaHog")))      return TEXT("AlphaHog");
	if (N.Contains(TEXT("Hog")))           return TEXT("Hog");
	if (N.Contains(TEXT("Aquatic")))       return TEXT("WasserSpitter");
	if (N.Contains(TEXT("Spitter")))       return N.Contains(TEXT("Alpha")) ? TEXT("SpitterAlpha") : TEXT("Spitter");
	if (N.Contains(TEXT("Stinger_Child"))) return TEXT("StingerKlein");
	if (N.Contains(TEXT("EliteStinger")))  return TEXT("StingerElite");
	if (N.Contains(TEXT("Stinger")))       return TEXT("Stinger");
	return TEXT("Hog");
}

float UTDWaveSubsystem::OptikWert(const UClass* Klasse, bool bBoss, const TCHAR* Wert, float Ersatz)
{
	return TDBalance::Wert(FString::Printf(TEXT("Optik.%s.%s.%s"), *OptikFamilie(Klasse), bBoss ? TEXT("Boss") : TEXT("Elite"), Wert), Ersatz);
}

UMaterialInstanceDynamic* UTDWaveSubsystem::Huelle(const UClass* Klasse, bool bBoss)
{
	const FString Schluessel = FString::Printf(TEXT("%s.%s"), bBoss ? TEXT("Boss") : TEXT("Elite"), *OptikFamilie(Klasse));
	TObjectPtr<UMaterialInstanceDynamic>& Ziel = mHuellen.FindOrAdd(Schluessel);
	if (!Ziel)
	{
		if (UMaterialInterface* Basis = LoadObject<UMaterialInterface>(nullptr, TEXT("/FicsitTD/Effects/M_TD_Huelle.M_TD_Huelle")))
		{
			Ziel = UMaterialInstanceDynamic::Create(Basis, this);
			const FLinearColor Farbe(OptikWert(Klasse, bBoss, TEXT("R"), bBoss ? 1.f : 0.55f), OptikWert(Klasse, bBoss, TEXT("G"), bBoss ? 0.18f : 0.35f),
				OptikWert(Klasse, bBoss, TEXT("B"), bBoss ? 0.08f : 1.f));
			Ziel->SetVectorParameterValue(TEXT("Farbe"), Farbe);
			Ziel->SetScalarParameterValue(TEXT("Staerke"), OptikWert(Klasse, bBoss, TEXT("Leuchten"), 0.5f));
			Ziel->SetScalarParameterValue(TEXT("Rand"), TDBalance::Wert(TEXT("Optik.Rand"), 4.5f));
		}
		UE_LOG(LogFicsitTD, Log, TEXT("Huelle %s: %s"), *Schluessel, Ziel ? TEXT("geladen") : TEXT("M_TD_Huelle fehlt"));
	}
	return Ziel;
}

void UTDWaveSubsystem::Faerbe(AFGCreature* Kreatur, const UClass* Klasse, bool bBoss)
{
	USkeletalMeshComponent* Modell = Kreatur ? Kreatur->GetMesh() : nullptr;
	if (!Modell || !Modell->GetSkeletalMeshAsset())
	{
		return;
	}
	// Haut: zweite Kopie des Modells folgt der Pose des Originals und multipliziert es mit der Tonfarbe (keine Original-Textur geaendert)
	const float Ton = OptikWert(Klasse, bBoss, TEXT("Ton"), bBoss ? 0.5f : 0.3f);
	if (Ton > 0.01f)
	{
		const FString Schluessel = FString::Printf(TEXT("Ton.%s.%s"), bBoss ? TEXT("Boss") : TEXT("Elite"), *OptikFamilie(Klasse));
		TObjectPtr<UMaterialInstanceDynamic>& T = mHuellen.FindOrAdd(Schluessel);
		if (!T)
		{
			if (UMaterialInterface* Basis = LoadObject<UMaterialInterface>(nullptr, TEXT("/FicsitTD/Effects/M_TD_Toenung.M_TD_Toenung")))
			{
				T = UMaterialInstanceDynamic::Create(Basis, this);
				T->SetVectorParameterValue(TEXT("Farbe"), FLinearColor(OptikWert(Klasse, bBoss, TEXT("TonR"), 0.8f), OptikWert(Klasse, bBoss, TEXT("TonG"), 0.35f),
					OptikWert(Klasse, bBoss, TEXT("TonB"), 0.22f)));
				T->SetScalarParameterValue(TEXT("Staerke"), FMath::Clamp(Ton, 0.f, 1.f));
			}
			UE_LOG(LogFicsitTD, Log, TEXT("Toenung %s: %s"), *Schluessel, T ? TEXT("geladen") : TEXT("M_TD_Toenung fehlt"));
		}
		if (T)
		{
			USkeletalMeshComponent* Kopie = NewObject<USkeletalMeshComponent>(Kreatur, TEXT("TD_Toenung"));
			Kopie->SetSkeletalMeshAsset(Modell->GetSkeletalMeshAsset());
			Kopie->SetupAttachment(Modell);
			Kopie->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Kopie->SetCastShadow(false);
			Kopie->SetCanEverAffectNavigation(false);
			Kopie->bReceivesDecals = false;
			// gleiche Sichtweite wie das Original; ausserdem blendet das Gegnerhirn die Kopie aus, solange das Original nicht gezeichnet wird
			Kopie->LDMaxDrawDistance = Modell->LDMaxDrawDistance;
			Kopie->SetCachedMaxDrawDistance(Modell->CachedMaxDrawDistance);
			Kopie->RegisterComponent();
			Kopie->SetLeaderPoseComponent(Modell);
			if (UTDGegnerHirn* Hirn = UTDGegnerHirn::Von(Kreatur))
			{
				Hirn->mToenung = Kopie;
			}
			for (int32 i = 0; i < Kopie->GetNumMaterials(); ++i)
			{
				Kopie->SetMaterial(i, T);
			}
		}
	}
	// Fell: nur Materialien mit dem Wert HairColor (Hogs), je Kreatur eine dynamische Instanz
	if (OptikWert(Klasse, bBoss, TEXT("Fell"), bBoss ? 1.f : 0.f) > 0.5f)
	{
		const FLinearColor Fell(OptikWert(Klasse, bBoss, TEXT("FellR"), 0.45f), OptikWert(Klasse, bBoss, TEXT("FellG"), 0.12f), OptikWert(Klasse, bBoss, TEXT("FellB"), 0.06f));
		for (int32 i = 0; i < Modell->GetNumMaterials(); ++i)
		{
			FLinearColor Alt;
			const UMaterialInterface* M = Modell->GetMaterial(i);
			if (M && M->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("HairColor")), Alt))
			{
				if (UMaterialInstanceDynamic* D = Modell->CreateDynamicMaterialInstance(i))
				{
					D->SetVectorParameterValue(TEXT("HairColor"), Fell);
				}
			}
		}
	}
}

bool UTDWaveSubsystem::GetBossStatus(FString& Name, float& LP, float& MaxLP, int32& Lebend, int32& Gesamt) const
{
	if (mSpiegel)
	{
		// 0.14 (E4): Mitspieler - die Bosse der Welle kennt nur der Server
		Name = mBossName.Jetzt();
		LP = mSpiegelBossLP;
		MaxLP = mSpiegelBossMaxLP;
		Lebend = mSpiegelBossLebend;
		Gesamt = mSpiegelBossGesamt;
		return Gesamt > 0;
	}
	LP = MaxLP = 0.f;
	Lebend = 0;
	Gesamt = mBosse.Num();
	Name = mBossName.Jetzt();
	for (const TWeakObjectPtr<AFGCreature>& B : mBosse)
	{
		const AFGCreature* K = B.Get();
		const UFGHealthComponent* H = K ? K->GetHealthComponent() : nullptr;
		if (H)
		{
			MaxLP += H->GetMaxHealth();
			if (K->IsAliveAndWell())
			{
				LP += H->GetCurrentHealth();
				++Lebend;
			}
		}
	}
	return Gesamt > 0;
}

AFGCreature* UTDWaveSubsystem::GetErsterBoss() const
{
	if (mSpiegel)
	{
		return mSpiegelBoss.Get();
	}
	for (const TWeakObjectPtr<AFGCreature>& B : mBosse)
	{
		if (AFGCreature* K = B.Get(); K && K->IsAliveAndWell())
		{
			return K;
		}
	}
	return nullptr;
}

FTDWellenStatus UTDWaveSubsystem::GetWellenStatus() const
{
	FTDWellenStatus S;
	if (mLauf != ETDLauf::Welle)
	{
		return S;
	}
	if (mSpiegel)
	{
		// 0.14 (E4): Mitspieler - Zahlen je Art vom Server, der Name der Wellenart in der eigenen Sprache
		S = mSpiegelStatus;
		S.Art = WellenArtName(mWelle % 5);
		return S;
	}
	S.bGueltig = true;
	S.Welle = mWelle;
	S.WellenGesamt = mWellenGesamt;
	S.Art = WellenArtName(mPlanArt);
	S.Groesse = mNachschub.Num();
	// Gesamt und noch offen je Art aus der Warteschlange, lebend aus den Wellengegnern
	auto Eintrag = [&S](const UClass* K, bool bBoss) -> FTDArtStatus&
	{
		const FString Pfad = K ? K->GetPathName() : FString();
		for (FTDArtStatus& A : S.Arten)
		{
			if (A.Pfad == Pfad && A.bBoss == bBoss)
			{
				return A;
			}
		}
		FTDArtStatus& A = S.Arten.AddDefaulted_GetRef();
		A.Pfad = Pfad;
		A.bBoss = bBoss;
		return A;
	};
	for (int32 i = 0; i < mNachschub.Num(); ++i)
	{
		FTDArtStatus& A = Eintrag(mNachschub[i].Klasse, mNachschub[i].bBoss);
		++A.Gesamt;
		A.Offen += i >= mNachschubIndex ? 1 : 0;
	}
	for (const FTDWellenGegner& G : mGegner)
	{
		const AFGCreature* K = G.Kreatur.Get();
		if (G.bKern && K && K->IsAliveAndWell())
		{
			++Eintrag(K->GetClass(), K->Tags.Contains(TEXT("FicsitTDBoss"))).Lebend;
		}
	}
	for (const FTDArtStatus& A : S.Arten)
	{
		S.Lebend += A.Lebend;
		S.Offen += A.Offen;
	}
	S.Besiegt = FMath::Max(0, S.Groesse - S.Lebend - S.Offen);
	return S;
}

void UTDWaveSubsystem::ZeigeWellenLeiste()
{
	if (mWellenLeiste)
	{
		return;
	}
	if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		mWellenLeiste = CreateWidget<UTDWellenLeiste>(PC, UTDWellenLeiste::StaticClass());
		if (mWellenLeiste)
		{
			mWellenLeiste->AddToViewport(3);
		}
	}
}

void UTDWaveSubsystem::EntferneWellenLeiste()
{
	if (mWellenLeiste)
	{
		mWellenLeiste->RemoveFromParent();
		mWellenLeiste = nullptr;
	}
}

bool UTDWaveSubsystem::NachschubHatBoss() const
{
	for (int32 i = mNachschubIndex; i < mNachschub.Num(); ++i)
	{
		if (mNachschub[i].bBoss)
		{
			return true;
		}
	}
	return false;
}

void UTDWaveSubsystem::ZeigeBossBalken()
{
	// T4: Lebensbalken oben in der Mitte, solange ein Boss lebt (T5: erscheint mit dem ersten Boss)
	if (mBossBalken)
	{
		return;
	}
	if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		mBossBalken = CreateWidget<UTDBossBalken>(PC, UTDBossBalken::StaticClass());
		if (mBossBalken)
		{
			mBossBalken->AddToViewport(4);
		}
	}
}

void UTDWaveSubsystem::EntferneBossBalken()
{
	if (mBossBalken)
	{
		mBossBalken->RemoveFromParent();
		mBossBalken = nullptr;
	}
	mBosse.Reset();
}

/** 18.11. (B16, Diagnose G3: grosse Stinger am Startpunkt Nordwesten bleiben im NavWalking des Alpha-Netzes, Agent-Radius 120):
 *  Netz zur Groesse der Klasse, nach denselben Regeln wie UTDGegnerHirn::BerechneWeg (kleinere Netze als das Standardnetz nicht).
 *  Groesse aus der Kapsel des Klassen-Standardobjekts; nullptr = Standardnetz. */
static ANavigationData* SpawnNetzFuer(UNavigationSystemV1* Nav, UClass* Klasse, const FVector& Ort)
{
	const ACharacter* Vorlage = Klasse ? Cast<ACharacter>(Klasse->GetDefaultObject()) : nullptr;
	const UCapsuleComponent* Kapsel = Vorlage ? Vorlage->GetCapsuleComponent() : nullptr;
	ANavigationData* Std = Nav ? Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate) : nullptr;
	if (!Kapsel || !Std || TDBalance::Wert(TEXT("Gegner.SpawnEigenesNetz"), 0.f) <= 0.f)
	{
		return nullptr;
	}
	// Stinger-Nachweis 18.11.: die Kapsel (84 cm) reichte nicht - das Spiel ordnet ueber die Agenteneigenschaften der Bewegung zu
	// (Stinger: Radius 120 -> Alpha-Netz). Diese nehmen, die Kapsel nur, wenn dort nichts eingetragen ist.
	FNavAgentProperties Agent;
	const UCharacterMovementComponent* Bewegung = Vorlage->GetCharacterMovement();
	if (Bewegung && Bewegung->GetNavAgentPropertiesRef().AgentRadius > 0.f)
	{
		Agent = Bewegung->GetNavAgentPropertiesRef();
	}
	else
	{
		Agent.AgentRadius = Kapsel->GetScaledCapsuleRadius();
		Agent.AgentHeight = 2.f * Kapsel->GetScaledCapsuleHalfHeight();
	}
	ANavigationData* Eigenes = const_cast<ANavigationData*>(Nav->GetNavDataForProps(Agent, Ort));
	if (!Eigenes || !Eigenes->IsRegistered() || Eigenes->GetConfig().AgentRadius <= Std->GetConfig().AgentRadius)
	{
		return nullptr;
	}
	return Eigenes;
}

/** 18.11. (Stinger-Nachweis: die Klasse liefert vor dem Spawn nicht die echte Agentengroesse, der Stinger hat erst im Spiel Radius 120):
 *  Netz zu den echten Agenteneigenschaften eines gespawnten Gegners, gleiche Regeln; nullptr = Standardnetz genuegt. */
static ANavigationData* NetzFuerAgent(UNavigationSystemV1* Nav, const FNavAgentProperties& Agent, const FVector& Ort)
{
	ANavigationData* Std = Nav ? Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate) : nullptr;
	if (!Std || Agent.AgentRadius <= 0.f)
	{
		return nullptr;
	}
	ANavigationData* Eigenes = const_cast<ANavigationData*>(Nav->GetNavDataForProps(Agent, Ort));
	return Eigenes && Eigenes->IsRegistered() && Eigenes->GetConfig().AgentRadius > Std->GetConfig().AgentRadius ? Eigenes : nullptr;
}

/** 18.12. (B16 Ursache, Fels-S8 Front Nordwesten): die Netze des Spiels sind fuer 1,44 m hohe Agenten gebaut (Default und Alpha),
 *  der Stinger ist 2,56 m hoch. Unter dem ueberhaengenden Fuss von CliffPillar_01 liegt Netz, die Kapsel steckt dort 1,0-1,3 m im
 *  Fels: die Engine laesst ihn nicht aus dem NavWalking (kein freier Platz), er kommt nicht vom Fleck. Passt die echte Kapsel ueber
 *  den Netzpunkt? Geprueft wird die Kapsel ab Fuss + Luft (Ungenauigkeit des Netzes, Hang) bis Fuss + volle Hoehe, nur gegen Welt
 *  (WorldStatic), nicht gegen andere Gegner (das macht GedraengeBei). Treffer = Name des Hindernisses. */
static bool KapselOhnePlatz(UWorld* World, const FVector& Fuss, float Radius, float HalbeHoehe, float Luft, FString* OutWas = nullptr)
{
	if (!World || Radius <= 0.f || HalbeHoehe <= 0.f)
	{
		return false;
	}
	const float Hoehe = 2.f * HalbeHoehe - Luft;
	const float Halb = FMath::Max(Hoehe * 0.5f, Radius);
	const FVector Mitte = Fuss + FVector(0.f, 0.f, 2.f * HalbeHoehe - Halb);
	FCollisionQueryParams Abfrage(TEXT("TDSpawnKapsel"), false);
	TArray<FOverlapResult> Treffer;
	if (!World->OverlapMultiByObjectType(Treffer, Mitte, FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeCapsule(Radius, Halb), Abfrage))
	{
		return false;
	}
	for (const FOverlapResult& O : Treffer)
	{
		if (O.bBlockingHit || O.GetComponent())
		{
			if (OutWas)
			{
				FString Modell = O.GetComponent() ? O.GetComponent()->GetName() : FString(TEXT("-"));
				if (const UStaticMeshComponent* Netz = Cast<UStaticMeshComponent>(O.GetComponent()); Netz && Netz->GetStaticMesh())
				{
					Modell = Netz->GetStaticMesh()->GetName();
				}
				*OutWas = FString::Printf(TEXT("%s/%s"), O.GetActor() ? *O.GetActor()->GetClass()->GetName() : TEXT("-"), *Modell);
			}
			return true;
		}
	}
	return false;
}

const AFGCreature* UTDWaveSubsystem::GedraengeBei(const FVector& P, float Radius, float HalbeHoehe, float Luecke, float* OutAbstand) const
{
	for (const FTDWellenGegner& G : mGegner)
	{
		const AFGCreature* K = G.Kreatur.Get();
		if (!K || !K->IsAliveAndWell())
		{
			continue;
		}
		const UCapsuleComponent* C = K->GetCapsuleComponent();
		const float R = C ? C->GetScaledCapsuleRadius() : 100.f;
		const float H = C ? C->GetScaledCapsuleHalfHeight() : 100.f;
		const FVector O = K->GetActorLocation();
		const float D = FVector::Dist2D(O, P);
		if (D < Radius + R + Luecke && FMath::Abs(O.Z - P.Z) < HalbeHoehe + H + Luecke)
		{
			if (OutAbstand)
			{
				*OutAbstand = D;
			}
			return K;
		}
	}
	return nullptr;
}

int32 UTDWaveSubsystem::SpawneGruppe(TSubclassOf<AFGCreature> Klasse, int32 Anzahl, const FVector& Mitte, const FVector& FrontOrt, float LPFaktor, int32 Elite, bool bBoss,
	const TArray<FVector>* VorWeg, bool* OutKeinPlatz, bool bErzwingen)
{
	if (OutKeinPlatz)
	{
		*OutKeinPlatz = false;
	}
	// Elite (T3: im Wellenplan festgelegt): die ersten Elite der Gruppe sind groesser und haben 2,5-fache Lebenspunkte
	UWorld* World = GetWorld();
	if (!World || !Klasse)
	{
		return 0;
	}
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	// Weg Front -> Kern einmal je Gruppe (ohne Wasser); ihm folgen die Gehirne
	const TArray<FVector> Weg = VorWeg ? *VorWeg : UTDGegnerHirn::BerechneWeg(World, FrontOrt, mKern.Get());
	int32 Gespawnt = 0;
	int32 ProbeAbgelehnt = 0, AnDerFront = 0, FrontNichtAufNetz = 0, KlassenNetzTreffer = 0, KlassenNetzOhne = 0;
	// 27.11. (Release-Lauf 16:32, Plan Bohrung: ein Hog erschien 35 m neben dem Frontstart, 0,2 m vor CliffPillar_01, und kam nie vom
	// Fleck - das Spawnfeld ist 40 m breit, Frontwahl und Klippenprobe pruefen nur den Startpunkt und den Weg): ein Spawnpunkt braucht
	// Freiraum, keine Klippenwand im Umkreis Wellen.SpawnFreiRadius (m, 0 = aus). Verworfene Punkte zaehlen in der Spawnprobe-Zeile.
	const float SpawnFrei = TDBalance::Wert(TEXT("Wellen.SpawnFreiRadius"), 3.f) * 100.f;
	int32 KlippeAbgelehnt = 0;
	// 18.12. (B16 Ursache): der Spawnpunkt braucht Platz fuer die echte Kapsel (KapselOhnePlatz). Wellen.SpawnKapselLuft (m) = Abstand
	// des Kapselbodens ueber dem Netzpunkt, 0 oder weniger = Probe aus (Gegenprobe wie vor dem 18.12.)
	const float KapselLuft = TDBalance::Wert(TEXT("Wellen.SpawnKapselLuft"), 0.5f) * 100.f;
	int32 KapselAbgelehnt = 0;
	TMap<FString, int32> KapselHindernis;
	int32 NachSpawnGeprueft = 0, NachSpawnUmgesetzt = 0, NachSpawnOhne = 0;
	const ANavigationData* GenutztesNetz = nullptr;
	// 03.12. (V1, Fels-S8 Nordwest, Flieger-Gegenprobe 02.12.: ein Alpha-Spitter stand 48 s 5 m vom Frontstart "steckt JA in
	// Char_NuclearHog_C", 1 m ueber dem Fuss, bis ihn das Sicherheitsnetz versetzte): Spawnpunkte wurden nie gegen die schon
	// gespawnten Gegner geprueft, und AdjustIfPossibleButAlwaysSpawn stellt den neuen notfalls in oder auf den alten. Ein Punkt
	// braucht jetzt Abstand zu jedem lebenden Wellengegner (Kapsel + Wellen.SpawnLuecke m, 0 = aus wie vor 0.15).
	const float Luecke = TDBalance::Wert(TEXT("Wellen.SpawnLuecke"), 0.5f) * 100.f;
	const ACharacter* KlassenVorlage = Cast<ACharacter>(Klasse->GetDefaultObject());
	const UCapsuleComponent* VorlageKapsel = KlassenVorlage ? KlassenVorlage->GetCapsuleComponent() : nullptr;
	// 06.12. (K8, Z6, Karten-Wellen Lauf 7): die Vorlage nennt nicht die Kapsel im Spiel (Elite-Stinger: im Spiel r 180 h 180, die Vorlage
	// weniger - wie schon das Netz am 18.11.). Die echte Groesse je Klasse merkt sich jeder Spawn, die naechsten rechnen damit.
	static TMap<FName, FVector2f> sKapselImSpiel;
	const FVector2f* Gemessen = sKapselImSpiel.Find(Klasse->GetFName());
	const float EigenRadius = FMath::Max(VorlageKapsel ? VorlageKapsel->GetScaledCapsuleRadius() : 100.f, Gemessen ? Gemessen->X : 0.f);
	const float EigenHalb = FMath::Max(VorlageKapsel ? VorlageKapsel->GetScaledCapsuleHalfHeight() : 100.f, Gemessen ? Gemessen->Y : 0.f);
	auto Kapselmitte = [EigenHalb](const FVector& Fuss) { return Fuss + FVector(0.f, 0.f, EigenHalb); };
	// 06.12. (K8, Konzept 7.2): auf einer Karte nur in den ersten Wegzellen hinter dem Eingang (Karte.SpawnZellen), nie im 40-m-Feld quer
	// zur Front - das laege auf den Bloecken oder neben der Karte. Jeder Punkt muss in einer Wegzelle stehen.
	TArray<FVector> KartenZellen;
	if (const TCHAR Eingang = KartenEingangBei(FrontOrt))
	{
		TDKartenProbe::SpawnZellen(World, Eingang, FMath::Max(1, TDBalance::Ganz(TEXT("Karte.SpawnZellen"), 3)), KartenZellen);
	}
	const bool bKartenSpawn = KartenZellen.Num() > 0;
	// 25.12. (Fels-S8 Albtraum, Front Nordwesten): in das Spawnfeld ragt eine Felsplatte, die 1 bis 5 m unter der Landschaft steckt und ein
	// eigenes Stueck Netz mit Weg zur Front traegt. Hogs entstanden dort unter dem Boden, liefen los, fielen am Ende der Platte ins Leere
	// und schwammen 75 m unter ihrer Kolonne. Punkte unter dem Gelaende gelten nicht als Spawnplatz. Wellen.SpawnGelaende 0 = aus (Gegenprobe)
	const bool bGelaende = !bKartenSpawn && UTDGegnerHirn::TiefeUnterGelaende(World, FrontOrt) <= 0.f;
	const bool bGelaendePruefen = bGelaende && TDBalance::Wert(TEXT("Wellen.SpawnGelaende"), 1.f) > 0.f;
	int32 UnterGelaende = 0;
	// Ausweichzellen weiter den Weg hinunter, wenn alle Proben im Gedraenge lagen und kein Nachschub warten kann (Einzelspawn): nicht an die
	// Front selbst (Eingang an der Kartenkante, dort steht es am dichtesten)
	TArray<FVector> KartenAusweich;
	if (bKartenSpawn)
	{
		TDKartenProbe::SpawnZellen(World, KartenEingangBei(FrontOrt), FMath::Max(1, TDBalance::Ganz(TEXT("Karte.SpawnZellenAusweich"), 8)), KartenAusweich);
	}
	int32 KartenAusgewichen = 0;
	// Rand zur Blockwand mindestens Kapselradius + 30 cm (Karten-Wellen Lauf 4: Elite-Stinger, Kapsel r 180, mit 1,5 m Rand 34 cm in der Wand
	// gespawnt - ohne freien Platz verlaesst die Engine NavWalking nicht, er glitt ohne Kollision an der Blockwand entlang)
	const float KartenStreuung = FMath::Max(0.f, 400.f - FMath::Max(TDBalance::Wert(TEXT("Karte.SpawnRand"), 1.5f) * 100.f, EigenRadius + 30.f));
	int32 KartenNeben = 0, KartenWand = 0, KartenNavWalking = 0, KartenGestellt = 0, KartenOhnePlatz = 0;
	// 06.12. (K8, Z6, Karten-Wellen Lauf 6: 26 Elite-Stinger direkt nach dem Spawn im NavWalking, auch mit 3,5 m Freiraum zur Wand): der
	// Spawnpunkt lag 1,5 m ueber dem Netz, die Kapsel hat 1,8 m halbe Hoehe - sie steckte 30 cm im Boden, und ohne freien Platz verlaesst die
	// Engine NavWalking nicht. Auf einer Karte jetzt halbe Kapselhoehe + 30 cm (mindestens wie bisher 1,5 m).
	const float SpawnUeber = bKartenSpawn ? FMath::Max(150.f, EigenHalb + 30.f) : 150.f;
	for (int32 i = 0; i < Anzahl; ++i)
	{
		int32 HierGedraenge = 0;
		// Spawnfeld: quer zur Angriffsrichtung verteilt (Wellen.SpawnBreite, Marius 03.11.2026), bevorzugt ein erreichbarer Punkt des Netzes
		FVector Ort;
		FNavLocation NavOrt;
		const FVector Quer = FVector::CrossProduct((FrontOrt - Mitte).GetSafeNormal2D(), FVector::UpVector);
		const FVector Teilort = bKartenSpawn
			? KartenZellen[FMath::RandRange(0, KartenZellen.Num() - 1)] + FVector(FMath::FRandRange(-KartenStreuung, KartenStreuung), FMath::FRandRange(-KartenStreuung, KartenStreuung), 0.f)
			: FrontOrt + Quer * FMath::FRandRange(-1.f, 1.f) * TDBalance::Wert(TEXT("Wellen.SpawnBreite"), 40.f) * 100.f;
		// 0.78.2 Ursache der "Abstuerze" (Paket Ursache 14:54): Spawnpunkte lagen im See - die Gegner schwammen, wurden versetzt
		// und sanken bis -180 m. Gesucht wird deshalb mit dem Filter der Wege (ohne Wasserbereich) und der Punkt zusaetzlich
		// gegen die Wasservolumen geprueft (das Netz kennt nicht jedes Wasser als eigenen Bereich)
		// 18.11. (B16): erst im Netz zur Groesse der Klasse suchen (sonst stand ein grosser Stinger auf einer Insel seines Netzes),
		// ohne Treffer dort wie bisher im Standardnetz
		ANavigationData* KlassenNetz = SpawnNetzFuer(Nav, Klasse, FrontOrt);
		bool bTrocken = false;
		for (int32 Netzlauf = KlassenNetz ? 0 : 1; Netzlauf < 2 && !bTrocken; ++Netzlauf)
		{
		ANavigationData* NavDaten = Netzlauf == 0 ? KlassenNetz : (Nav ? Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate) : nullptr);
		const FSharedConstNavQueryFilter Filter = NavDaten ? UNavigationQueryFilter::GetQueryFilter(*NavDaten, this, UTDNavFilter::StaticClass()) : nullptr;
		// 0.84.6 (Pruefung0845: oft alle 6 Proben verworfen, die 4 Versuche danach ungeprueft wieder auf der Insel): Ziel der Probe ist
		// die aufs Netz gesetzte Front (die Abfrage verlangt einen begehbaren Endpunkt), und jeder Versuch wird geprueft.
		FNavLocation FrontNav;
		const bool bFrontAufNetz = NavDaten && Nav->ProjectPointToNavigation(FrontOrt, FrontNav, FVector(800.f, 800.f, 600.f), NavDaten, Filter);
		FrontNichtAufNetz += bFrontAufNetz ? 0 : 1;
		for (int32 Versuch = 0; Versuch < 10 && Nav && !bTrocken; ++Versuch)
		{
			const FVector& Mittelpunkt = Versuch < 6 ? Teilort : bKartenSpawn ? KartenZellen[Versuch % KartenZellen.Num()] : FrontOrt;
			if (bKartenSpawn)
			{
				// 06.12. (K8, Z6, Karten-Wellen Lauf 5: Elite-Stinger mit 1,8 m Kapsel bis 1,25 m in der Blockwand, im NavWalking ohne Kollision):
				// die Zufallssuche im Umkreis von 3 m legte den Punkt irgendwo aufs Netz der Zelle, bis an die Wand - die Streuung um die
				// Zellmitte wirkte nicht. Jetzt der gestreute Punkt selbst, nur senkrecht aufs Netz gesetzt; jeder Versuch neu gestreut.
				const FVector Probe = Versuch == 0 ? Teilort : KartenZellen[FMath::RandRange(0, KartenZellen.Num() - 1)]
					+ FVector(FMath::FRandRange(-KartenStreuung, KartenStreuung), FMath::FRandRange(-KartenStreuung, KartenStreuung), 0.f);
				bTrocken = Nav->ProjectPointToNavigation(Probe, NavOrt, FVector(50.f, 50.f, 400.f), NavDaten, Filter)
					&& FMath::Abs(NavOrt.Location.Z - FrontOrt.Z) <= TDBalance::Wert(TEXT("Wellen.SpawnHoehe"), 4.f) * 100.f
					&& !PunktImWasser(World, NavOrt.Location);
			}
			else
			{
				// 0.78.2 (Prueflauf 15:31: 507 Nachzuegler am Spawn, beim Versetzen im Median 62 m hoeher): der seitlich versetzte
				// Suchpunkt rastete auf eine tiefere Ebene des Netzes ein (Senke, Schlucht) - nur Punkte auf Hoehe der Front
				bTrocken = Nav->GetRandomReachablePointInRadius(Mittelpunkt, Versuch < 6 ? 1000.f : 1500.f, NavOrt, NavDaten, Filter)
					&& FMath::Abs(NavOrt.Location.Z - FrontOrt.Z) <= TDBalance::Wert(TEXT("Wellen.SpawnHoehe"), 4.f) * 100.f
					&& !PunktImWasser(World, NavOrt.Location);
			}
			if (bTrocken && bKartenSpawn && !TDKartenProbe::AufWeg(World, NavOrt.Location))
			{
				bTrocken = false;
				++KartenNeben;
			}
			// Kapsel ganz im Graben: Abstand zur naechsten Blockzelle mindestens Kapselradius + 30 cm (sonst verlaesst die Engine NavWalking nicht)
			if (bTrocken && bKartenSpawn && TDKartenProbe::Freiraum(World, NavOrt.Location) < EigenRadius + 30.f)
			{
				bTrocken = false;
				++KartenWand;
			}
			if (bTrocken && SpawnFrei > 0.f && KlippeNahBei(NavOrt.Location, SpawnFrei))
			{
				bTrocken = false;
				++KlippeAbgelehnt;
			}
			if (bTrocken && bGelaendePruefen && UTDGegnerHirn::TiefeUnterGelaende(World, NavOrt.Location) > 0.f)
			{
				bTrocken = false;
				++UnterGelaende;
			}
			if (FString Was; bTrocken && KapselLuft > 0.f && KapselOhnePlatz(World, NavOrt.Location, EigenRadius, EigenHalb, KapselLuft, &Was))
			{
				bTrocken = false;
				++KapselAbgelehnt;
				KapselHindernis.FindOrAdd(Was)++;
			}
			if (bTrocken && Luecke > 0.f && !bErzwingen && GedraengeBei(Kapselmitte(NavOrt.Location), EigenRadius, EigenHalb, Luecke))
			{
				bTrocken = false;
				++HierGedraenge;
			}
			// 0.84.3 Ursache der Nachzuegler am Frontstart (Pruefung0842, Hirn-Diagnose: 85 von 479 standen am Start der Front
			// Suedosten mit "Weg VERSPERRT", Rest wenige Meter): "erreichbar" galt nur vom seitlich versetzten Suchpunkt aus. Lag der
			// auf einem abgeschnittenen Stueck Netz (Felsabsatz), erschien der Gegner dort und kam nie vom Fleck. Jetzt muss der
			// Punkt auch die Front selbst erreichen (deren Weg zum Kern ist bei der Wahl geprueft); schneller Grobtest.
			if (bTrocken && bFrontAufNetz)
			{
				// 0.84.4 (Pruefung0843: weiter 92 Nachzuegler "Weg VERSPERRT" an einer Stelle): FPathFindingQuery erlaubt von Haus aus
				// Teilpfade, der Test war damit fast immer wahr. Jetzt nur ein vollstaendiger Weg, genau statt grob.
				FPathFindingQuery Probe(this, *NavDaten, NavOrt.Location, FrontNav.Location, Filter);
				Probe.SetAllowPartialPaths(false);
				bTrocken = Nav->TestPathSync(Probe, EPathFindingMode::Regular);
				ProbeAbgelehnt += bTrocken ? 0 : 1;
			}
		}
		if (Netzlauf == 0)
		{
			(bTrocken ? KlassenNetzTreffer : KlassenNetzOhne)++;
		}
		if (bTrocken)
		{
			GenutztesNetz = NavDaten;
		}
		}
		mSpawnVerworfen += HierGedraenge;
		if (!bTrocken && HierGedraenge > 0 && OutKeinPlatz)
		{
			// Platz am Start belegt: nicht an die Front selbst ausweichen (dort steht es am dichtesten), der Nachschub wartet
			*OutKeinPlatz = true;
			break;
		}
		bool bAusgewichen = false;
		if (!bTrocken && bKartenSpawn && Nav)
		{
			for (const FVector& Z : KartenAusweich)
			{
				FNavLocation Frei;
				if (Nav->ProjectPointToNavigation(Z, Frei, FVector(300.f, 300.f, 300.f)) && TDKartenProbe::AufWeg(World, Frei.Location)
					&& TDKartenProbe::Freiraum(World, Frei.Location) >= EigenRadius + 30.f
					&& !GedraengeBei(Kapselmitte(Frei.Location), EigenRadius, EigenHalb, Luecke))
				{
					Ort = Frei.Location + FVector(0, 0, SpawnUeber);
					bAusgewichen = true;
					++KartenAusgewichen;
					break;
				}
			}
		}
		if (bAusgewichen)
		{
			// Ort steht schon (Ausweichzelle)
		}
		else if (bTrocken)
		{
			Ort = NavOrt.Location + FVector(0, 0, SpawnUeber);
		}
		else if (Nav && !PunktImWasser(World, FrontOrt))
		{
			// die Front selbst ist bei der Wahl als trocken geprueft (FrontenFuer)
			Ort = FrontOrt + FVector(0, 0, SpawnUeber);
			++AnDerFront;
		}
		else
		{
			Ort = FrontOrt + FVector(FMath::FRandRange(-1500.f, 1500.f), FMath::FRandRange(-1500.f, 1500.f), 0.f);
			FHitResult Hit;
			FCollisionQueryParams Query(TEXT("FicsitTDGround"), false);
			if (World->LineTraceSingleByChannel(Hit, Ort + FVector(0, 0, 20000.f), Ort - FVector(0, 0, 40000.f), ECC_Visibility, Query))
			{
				Ort = Hit.ImpactPoint + FVector(0, 0, SpawnUeber);
			}
		}
		// 03.12. (V1): Gedraenge beim Spawn zaehlen (Kapseln beruehren sich) - mit Spawnabstand nur nach Wellen.SpawnWarteMax oder
		// ohne Nachschub-Warteschlange; Ziel 0, die Gegenprobe (Wellen.SpawnLuecke 0) zeigt, wie oft es vorher geschah
		{
			float Abstand = 0.f;
			if (const AFGCreature* Nachbar = GedraengeBei(Kapselmitte(Ort - FVector(0.f, 0.f, SpawnUeber)), EigenRadius, EigenHalb, 0.f, &Abstand))
			{
				++mSpawnGedraengt;
				TDNetz::MeldeHilfe(TDNetz::EHilfe::SpawnGedraenge);
				UE_LOG(LogFicsitTD, Log, TEXT("Spawnabstand: %s im Gedraenge gespawnt bei %s neben %s (%.1f m)%s"), *Klasse->GetName(), *Ort.ToString(),
					*Nachbar->GetClass()->GetName(), Abstand / 100.f, bErzwingen ? TEXT(", nach Wartezeit erzwungen") : TEXT(""));
			}
		}
		// 06.12. (K8): auf einer Karte zaehlt jeder Spawn ausserhalb der Wegzellen (Ziel 0; verworfene Proben zaehlen nicht)
		if (bKartenSpawn && !TDKartenProbe::AufWeg(World, Ort - FVector(0.f, 0.f, SpawnUeber)))
		{
			TDKartenProbe::Zaehle(World, TEXT("LaufSpawnNebenWeg"), 1);
			UE_LOG(LogFicsitTD, Warning, TEXT("Karte: %s neben den Wegzellen gespawnt bei %s"), *Klasse->GetName(), *Ort.ToCompactString());
		}
		// Ziel 0; mit Wellen.SpawnGelaende 0 zeigt die Zeile, wie oft es vorher geschah
		if (const float Tief = bGelaende ? UTDGegnerHirn::TiefeUnterGelaende(World, Ort) : 0.f; Tief > 0.f)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Spawn unter dem Gelaende: %s bei %s, %.1f m tief"), *Klasse->GetName(), *Ort.ToCompactString(), Tief / 100.f);
		}
		const bool bElite = i < Elite;
		AFGCreature* Kreatur = UTDGegnerHirn::Spawne(World, Klasse, Ort, Weg, mKern.Get(), LPFaktor * (bElite ? TDBalance::Wert(TEXT("Wellen.EliteLP"), 2.5f) : 1.f));
		if (!Kreatur)
		{
			continue;
		}
		if (const UCapsuleComponent* Echt = Kreatur->GetCapsuleComponent())
		{
			FVector2f& G = sKapselImSpiel.FindOrAdd(Klasse->GetFName(), FVector2f::ZeroVector);
			G = FVector2f(FMath::Max(G.X, Echt->GetScaledCapsuleRadius()), FMath::Max(G.Y, Echt->GetScaledCapsuleHalfHeight()));
			// 06.12. (K8, Z6, Lauf 7: Elite-Stinger mit der echten Kapsel 30 cm im Boden und bis 30 cm zu nah an der Wand - beim ersten Spawn
			// einer Klasse kennt die Wahl oben nur die Vorlage; Stinger standen 1 s nach dem Spawn auf dem Block, die Engine hatte sie beim
			// Spawnen aus der Ueberlappung nach oben geschoben): auf einer Karte mit der echten Kapsel an den gewaehlten Punkt stellen -
			// zur Zellmitte hin, bis die Wand Kapselradius + 30 cm entfernt ist, Fuss auf dem Weg.
			// 06.12. (K8, Z6, Lauf 8: Stinger in W21 4 s nach dem Spawn 61 m hoch geschleudert): bis Lauf 8 wurde JEDER Gegner neu gestellt
			// (die Engine verschiebt beim Spawnen immer ein paar cm) und ohne Kollisionspruefung - auch zurueck in die Ueberlappung, aus der
			// die Engine ihn gerade geschoben hatte. Ineinander steckende Kapseln stoesst die Engine auseinander, ein leichter Stinger flog
			// dabei auf Blockhoehe und hoeher. Jetzt nur bei echtem Bedarf (groessere Kapsel als gewaehlt, zu nah an der Blockwand, nicht
			// auf Weghoehe, ausserhalb der Wegzellen, NavWalking) und nur an einen Punkt ohne andere Gegnerkapsel.
			FVector ZM;
			const float R = Echt->GetScaledCapsuleRadius(), H = Echt->GetScaledCapsuleHalfHeight();
			const FVector Fuss = Ort - FVector(0.f, 0.f, SpawnUeber);
			const FVector Ist = Kreatur->GetActorLocation();
			const UCharacterMovementComponent* IstB = Kreatur->GetCharacterMovement();
			if (bKartenSpawn && TDKartenProbe::ZellMitte(World, Fuss, ZM)
				&& (R > EigenRadius + 1.f || H > EigenHalb + 1.f || TDKartenProbe::Freiraum(World, Ist) < R + 30.f
					|| !TDKartenProbe::AufWeg(World, Ist - FVector(0.f, 0.f, H)) || FMath::Abs(Ist.Z - H - ZM.Z) > 80.f
					|| (IstB && IstB->MovementMode == MOVE_NavWalking)))
			{
				auto AndereKapsel = [&](const FVector& FussPunkt) -> bool
				{
					const FVector M = FussPunkt + FVector(0.f, 0.f, H + 30.f);
					for (const FTDWellenGegner& G : mGegner)
					{
						const AFGCreature* K = G.Kreatur.Get();
						if (!K || K == Kreatur || !K->IsAliveAndWell())
						{
							continue;
						}
						const UCapsuleComponent* C = K->GetCapsuleComponent();
						const float KR = C ? C->GetScaledCapsuleRadius() : 100.f, KH = C ? C->GetScaledCapsuleHalfHeight() : 100.f;
						if (FVector::Dist2D(K->GetActorLocation(), M) < R + KR + 20.f && FMath::Abs(K->GetActorLocation().Z - M.Z) < H + KH + 20.f)
						{
							return true;
						}
					}
					return false;
				};
				// Kandidaten: der gewaehlte Punkt (zur Zellmitte hin, bis die Wand Kapselradius + 30 cm entfernt ist), dann Ringe um die Zellmitte
				FVector Ziel = FVector(Fuss.X, Fuss.Y, ZM.Z);
				for (float t = 1.f; t >= 0.f && TDKartenProbe::Freiraum(World, Ziel) < R + 30.f; t -= 0.125f)
				{
					Ziel = FMath::Lerp(FVector(ZM.X, ZM.Y, ZM.Z), FVector(Fuss.X, Fuss.Y, ZM.Z), FMath::Max(t, 0.f));
				}
				bool bFrei = TDKartenProbe::Freiraum(World, Ziel) >= R + 30.f && !AndereKapsel(Ziel);
				for (int32 Ring = 0; Ring < 3 && !bFrei; ++Ring)
				{
					for (int32 w = 0; w < 8 && !bFrei; ++w)
					{
						const FVector Kand = ZM + FRotator(0.f, 45.f * w + 22.5f * Ring, 0.f).Vector() * (Ring * 150.f);
						if (TDKartenProbe::AufWeg(World, Kand) && TDKartenProbe::Freiraum(World, Kand) >= R + 30.f && !AndereKapsel(Kand))
						{
							Ziel = Kand;
							bFrei = true;
						}
						if (Ring == 0)
						{
							break;   // Ring 0 ist nur die Zellmitte
						}
					}
				}
				// ohne freien Punkt prueft die Engine selbst (schiebt aus der Ueberlappung) - gezaehlt, Ziel 0
				Kreatur->TeleportTo(Ziel + FVector(0.f, 0.f, H + 30.f), Kreatur->GetActorRotation(), false, bFrei);
				if (!bFrei)
				{
					++KartenOhnePlatz;
				}
				if (UCharacterMovementComponent* B = Kreatur->GetCharacterMovement(); B && B->MovementMode == MOVE_NavWalking)
				{
					B->SetMovementMode(MOVE_Walking);
				}
				++KartenGestellt;
			}
		}
		// 06.12. (K8, Z6): auf einer Karte muss jeder Gegner nach dem Spawn das NavWalking verlassen haben (das Hirn schaltet auf Walking,
		// die Engine tut es nur mit freiem Platz). Ziel 0 - ein Gegner im NavWalking hat keine Kollision und gleitet durch die Bloecke.
		if (bKartenSpawn)
		{
			const UCharacterMovementComponent* B = Kreatur->GetCharacterMovement();
			if (B && B->MovementMode == MOVE_NavWalking)
			{
				++KartenNavWalking;
				const UCapsuleComponent* K = Kreatur->GetCapsuleComponent();
				UE_LOG(LogFicsitTD, Warning, TEXT("Karte: %s nach dem Spawn bei %s noch im NavWalking - Kapsel r %.0f, Freiraum zur Blockwand %.0f cm"),
					*Klasse->GetName(), *Kreatur->GetActorLocation().ToCompactString(), K ? K->GetScaledCapsuleRadius() : 0.f,
					TDKartenProbe::Freiraum(World, Kreatur->GetActorLocation()));
			}
		}
		// 18.11. (B16): mit den echten Agenteneigenschaften pruefen, ob der Gegner in seinem eigenen Netz einen vollen Weg zur Front hat;
		// sonst auf einen Punkt dieses Netzes mit vollem Weg setzen (bevor er losläuft). Gegner.SpawnEigenesNetz 0 = aus
		if (TDBalance::Wert(TEXT("Gegner.SpawnEigenesNetz"), 0.f) > 0.f)
		{
			ANavigationData* Echt = NetzFuerAgent(Nav, Kreatur->GetNavAgentPropertiesRef(), Ort);
			if (Echt && Echt != GenutztesNetz)
			{
				++NachSpawnGeprueft;
				const FSharedConstNavQueryFilter EchtFilter = UNavigationQueryFilter::GetQueryFilter(*Echt, this, UTDNavFilter::StaticClass());
				FNavLocation EchtFront, Hier;
				bool bGut = false;
				if (Nav->ProjectPointToNavigation(FrontOrt, EchtFront, FVector(800.f, 800.f, 600.f), Echt, EchtFilter))
				{
					auto VollerWeg = [&](const FVector& Von)
					{
						FPathFindingQuery Probe(this, *Echt, Von, EchtFront.Location, EchtFilter);
						Probe.SetAllowPartialPaths(false);
						return Nav->TestPathSync(Probe, EPathFindingMode::Regular);
					};
					bGut = Nav->ProjectPointToNavigation(Kreatur->GetActorLocation(), Hier, FVector(300.f, 300.f, 500.f), Echt, EchtFilter) && VollerWeg(Hier.Location);
					for (int32 Versuch = 0; Versuch < 10 && !bGut; ++Versuch)
					{
						FNavLocation Neu;
						if (Nav->GetRandomReachablePointInRadius(EchtFront.Location, Versuch < 6 ? 1000.f : 1500.f, Neu, Echt, EchtFilter)
							&& FMath::Abs(Neu.Location.Z - FrontOrt.Z) <= TDBalance::Wert(TEXT("Wellen.SpawnHoehe"), 4.f) * 100.f
							&& !PunktImWasser(World, Neu.Location) && VollerWeg(Neu.Location)
							&& !(bGelaendePruefen && UTDGegnerHirn::TiefeUnterGelaende(World, Neu.Location) > 0.f))
						{
							Kreatur->TeleportTo(Neu.Location + FVector(0.f, 0.f, 150.f), Kreatur->GetActorRotation(), false, true);
							++NachSpawnUmgesetzt;
							bGut = true;
						}
					}
				}
				NachSpawnOhne += bGut ? 0 : 1;
			}
		}
		// T4: Elite groesser mit violetter Huelle, Boss deutlich groesser mit rot pulsierender Huelle.
		// 0.14 (E4): Groesse, Huelle, Toenung und Tag in ZeigeRolle (TDSpiegel.cpp) - der Mitspieler ruft dasselbe aus dem Zustand
		if (bBoss)
		{
			ZeigeRolle(Kreatur, true);
			mBosse.Add(Kreatur);
			ZeigeBossBalken();
		}
		else if (bElite)
		{
			ZeigeRolle(Kreatur, false);
		}
		FTDWellenGegner G;
		G.Kreatur = Kreatur;
		G.bKern = true;
		mGegner.Add(G);
		if (mSpawnFront >= 0)
		{
			mFrontVon.Add(Kreatur, mSpawnFront);
			mMessFrontGespawnt[FMath::Min(mSpawnFront, 3)]++;
		}
		++Gespawnt;
	}
	if (bKartenSpawn)
	{
		TDKartenProbe::Zaehle(World, TEXT("LaufSpawnKarte"), Gespawnt);
		TDKartenProbe::Zaehle(World, TEXT("LaufSpawnVerworfen"), KartenNeben);
		TDKartenProbe::Zaehle(World, TEXT("LaufSpawnAusweich"), KartenAusgewichen);
		TDKartenProbe::Zaehle(World, TEXT("LaufSpawnWand"), KartenWand);
		TDKartenProbe::Zaehle(World, TEXT("LaufSpawnNavWalking"), KartenNavWalking);
		TDKartenProbe::Zaehle(World, TEXT("LaufSpawnGestellt"), KartenGestellt);
		TDKartenProbe::Zaehle(World, TEXT("LaufSpawnOhnePlatz"), KartenOhnePlatz);
		if (KartenNeben > 0 || KartenAusgewichen > 0 || KartenWand > 0 || KartenGestellt > 0 || KartenOhnePlatz > 0)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Spawnprobe Karte: %s x%d, %d Punkte neben den Wegzellen verworfen, %d zu nah an der Blockwand (Kapsel r %.0f h %.0f), %d auf Ausweichzellen weiter den Weg hinunter, %d mit der Kapsel im Spiel neu gestellt (%d ohne freien Platz)"),
				*Klasse->GetName(), Anzahl, KartenNeben, KartenWand, EigenRadius, EigenHalb, KartenAusgewichen, KartenGestellt, KartenOhnePlatz);
		}
	}
	if (NachSpawnGeprueft > 0)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Spawnprobe nach dem Spawn: %s x%d, %d im eigenen Netz geprueft, %d umgesetzt, %d ohne vollen Weg"), *Klasse->GetName(), Anzahl,
			NachSpawnGeprueft, NachSpawnUmgesetzt, NachSpawnOhne);
	}
	if (KlassenNetzTreffer + KlassenNetzOhne > 0)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Spawnprobe: %s x%d im Netz der Groesse %s: %d Punkte dort, %d im Standardnetz"), *Klasse->GetName(), Anzahl,
			*SpawnNetzFuer(FNavigationSystem::GetCurrent<UNavigationSystemV1>(World), Klasse, FrontOrt)->GetName(), KlassenNetzTreffer, KlassenNetzOhne);
	}
	if (UnterGelaende > 0)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Spawnplatz: %s x%d - %d Punkte unter dem Gelaende verworfen"), *Klasse->GetName(), Anzahl, UnterGelaende);
	}
	if (KapselAbgelehnt > 0)
	{
		// 18.12. (B16): Zeile "Spawnprobe Kapsel" - wie oft und woran die echte Kapsel am Netzpunkt keinen Platz hatte
		TArray<FString> Teile;
		for (const TPair<FString, int32>& P : KapselHindernis)
		{
			Teile.Add(FString::Printf(TEXT("%s x%d"), *P.Key, P.Value));
		}
		UE_LOG(LogFicsitTD, Log, TEXT("Spawnprobe Kapsel: %s x%d, %d Punkte ohne Platz fuer die Kapsel (r %.0f, h %.0f, ab %.0f cm ueber dem Netz) verworfen: %s"),
			*Klasse->GetName(), Anzahl, KapselAbgelehnt, EigenRadius, 2.f * EigenHalb, KapselLuft, *FString::Join(Teile, TEXT(", ")));
	}
	if (ProbeAbgelehnt > 0 || AnDerFront > 0 || FrontNichtAufNetz > 0 || KlippeAbgelehnt > 0)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Spawnprobe: %s x%d, %d Punkte ohne vollen Weg zur Front verworfen, %d an der Front selbst, Front %d-mal nicht auf dem Netz, %d Punkte an einer Klippe verworfen"), *Klasse->GetName(), Anzahl, ProbeAbgelehnt, AnDerFront, FrontNichtAufNetz, KlippeAbgelehnt);
	}
	return Gespawnt;
}

TArray<FTDPlanGruppe> UTDWaveSubsystem::PlanFuer(int32 Nummer, int32& OutArt) const
{
	TArray<FTDPlanGruppe> Plan;
	// Reproduzierbar je Kern (Ort), Stufe und Welle: dieselbe Vorschau auch nach dem Laden
	const ATDDefenseCore* Kern = mKern.Get();
	// 0.14 (E4): beim Mitspieler der Ort, den der Server uebertragen hat - die Lage eines Actors kommt im Netz gerundet an,
	// und die Vorschau muss auf jedem Rechner dieselbe Welle zeigen
	const FVector Ort = mSpiegel ? mSpiegelKernOrt : Kern ? Kern->GetActorLocation() : FVector::ZeroVector;
	const uint32 Saat = HashCombine(HashCombine(GetTypeHash(FIntVector(FMath::RoundToInt(Ort.X / 100.f), FMath::RoundToInt(Ort.Y / 100.f), 0)), GetTypeHash(mStufe)), GetTypeHash(Nummer));
	// 0.84: optional je Einsatz verschieden (ATDDefenseCore::mLaufSaat, Balance Wellen.VariationJeEinsatz)
	FRandomStream Zufall(static_cast<int32>(Kern && Kern->mLaufSaat ? HashCombine(Saat, GetTypeHash(Kern->mLaufSaat)) : Saat));
	const FTDStufe& S = GetStufe(mStufe);
	int32 Budget = FMath::Max(2, FMath::RoundToInt(S.Budget * (TDBalance::Wert(TEXT("Wellen.BudgetGrund"), 4.f)
		+ TDBalance::Wert(TEXT("Wellen.BudgetJeWelle"), 2.5f) * Nummer + TDBalance::Wert(TEXT("Wellen.BudgetQuadrat"), 0.12f) * Nummer * Nummer)));
	// 0.84 (Pruefstand 08.11.: die meisten Linien fielen am ersten Boss in W10): Bosswellen mit weniger Begleitern, der Boss ist
	// der Hoehepunkt der Welle. Wellen.BossBudget = Anteil des normalen Budgets (1 = wie bis 0.83)
	if (Nummer % 10 == 0)
	{
		Budget = FMath::Max(2, FMath::RoundToInt(Budget * TDBalance::Wert(TEXT("Wellen.BossBudget"), 1.f)));
	}
	// 06.12. (K8, Konzept 9): Budgetfaktor je Karte aus den Kartendaten (alle drei Karten 1,0; die Schwierigkeit steckt im lpFaktor, siehe ModusLPFaktor)
	if (Kern && Kern->IstKartenKern() && !mBohrung)
	{
		if (const FTDKartenDaten* K = TDKarten::Finde(Kern->mLaufKarte))
		{
			Budget = FMath::Max(2, FMath::RoundToInt(Budget * K->BudgetFaktor));
		}
	}
	// 16.11. (Fahrplan P2, Simulation): Endlos - eine Front, Bauen unter Zeitdruck: Budget je Welle mit Endlos.BudgetFaktor
	if (mEndlos)
	{
		Budget = FMath::Max(2, FMath::RoundToInt(Budget * TDBalance::Wert(TEXT("Endlos.BudgetFaktor"), 0.9f)));
	}
	// T5: Gesamtzahl je Welle; gleichzeitig lebende begrenzt der Nachschub (Wellen.MaxGleichzeitig)
	int32 MaxGegner = TDBalance::Ganz(TEXT("Wellen.MaxGesamt"), 2 * KernMaxGegner);
	// 17.11. (Marius: Endlos nach W60 mehr Elite und mehr Gegner statt nur mehr Leben): die Obergrenze je Welle waechst
	// (gleichzeitig lebend bleibt Wellen.MaxGleichzeitig, der Nachschub streckt die Welle)
	const int32 EndlosMehrAb = TDBalance::Ganz(TEXT("Endlos.MehrGegnerAbWelle"), 60);
	if (mEndlos && Nummer > EndlosMehrAb)
	{
		MaxGegner = FMath::Min(TDBalance::Ganz(TEXT("Endlos.MaxGesamt"), 240),
			MaxGegner + FMath::RoundToInt(TDBalance::Wert(TEXT("Endlos.MehrGegnerJeWelle"), 2.f) * (Nummer - EndlosMehrAb)));
	}
	// Wellenart: Ansturm, Panzer, Gemischt, Fernkampf, Schwarm im Wechsel
	const int32 Art = Nummer % 5;
	const int32 Rolle = Art == 1 ? 0 : Art == 2 ? 1 : Art == 4 ? 2 : Art == 0 ? 3 : -1;
	OutArt = Art;
	int32 Anzahl = 0;

	// Einfuehrungs-Regel (Gegnertakt-Recherche 3.2): eine neue Art kommt in ihrer ersten Welle als kleine eigene Gruppe
	TArray<const FTDKatalogEintrag*> Erlaubt;
	for (const FTDKatalogEintrag& E : KernKatalog)
	{
		if (AbWelleVon(E) == Nummer)
		{
			FTDPlanGruppe G;
			G.Pfad = E.Pfad;
			G.Anzahl = FMath::Clamp(FMath::RoundToInt(6.f / E.Punkte), 2, 6);
			G.bNeu = true;
			Budget -= G.Anzahl * E.Punkte;
			Anzahl += G.Anzahl;
			Plan.Add(G);
		}
		else if (AbWelleVon(E) < Nummer)
		{
			Erlaubt.Add(&E);
		}
	}
	// Familie der laufenden Phase haeufiger (Gewicht Katalog.PhasenGewicht, Standard 3), aeltere Familien bleiben im Mix; endlos alle gleich
	const int32 Phase = PhaseVon(Nummer);
	const float PhasenGewicht = Phase < KernPhasenAnzahl ? TDBalance::Wert(TEXT("Katalog.PhasenGewicht"), 3.f) : 1.f;
	auto Waehle = [&](const TArray<const FTDKatalogEintrag*>& Liste) -> const FTDKatalogEintrag*
	{
		float Summe = 0.f;
		for (const FTDKatalogEintrag* K : Liste)
		{
			Summe += K->Phase - 1 == Phase ? PhasenGewicht : 1.f;
		}
		float Wurf = Zufall.FRand() * Summe;
		for (const FTDKatalogEintrag* K : Liste)
		{
			Wurf -= K->Phase - 1 == Phase ? PhasenGewicht : 1.f;
			if (Wurf <= 0.f)
			{
				return K;
			}
		}
		return Liste.Last();
	};
	// Rest: passende Rolle bevorzugt, sonst gemischt; hoechstens MaxGegner (dann teurere Gegner)
	TMap<const FTDKatalogEintrag*, int32> Zaehler;
	int32 Versuche = 0;
	while (Budget > 0 && Anzahl < MaxGegner && Erlaubt.Num() > 0 && ++Versuche < 5000)
	{
		const FTDKatalogEintrag* Wahl = Waehle(Erlaubt);
		if (Rolle >= 0 && Zufall.FRand() < 0.65f)
		{
			TArray<const FTDKatalogEintrag*> Passend = Erlaubt.FilterByPredicate([Rolle](const FTDKatalogEintrag* E) { return E->Rolle == Rolle; });
			if (Passend.Num() > 0)
			{
				Wahl = Waehle(Passend);
			}
		}
		// spaete Wellen: billige Gegner seltener, damit die Anzahl begrenzt bleibt
		if (Wahl->Punkte * 12 < Nummer && Zufall.FRand() < 0.6f)
		{
			continue;
		}
		Zaehler.FindOrAdd(Wahl)++;
		Budget -= Wahl->Punkte;
		++Anzahl;
	}
	// Reihenfolge wie im Katalog (billig -> teuer), neue Arten dahinter - damit die Vorschau ruhig aussieht
	TArray<FTDPlanGruppe> Neue = MoveTemp(Plan);
	Plan.Reset();
	for (const FTDKatalogEintrag& E : KernKatalog)
	{
		if (const int32* N = Zaehler.Find(&E))
		{
			FTDPlanGruppe G;
			G.Pfad = E.Pfad;
			G.Anzahl = *N;
			Plan.Add(G);
		}
	}
	Plan.Append(Neue);
	// Elite ab der Elite-Welle der Stufe (Anteil steigt bis 30 %); neue Arten bleiben ohne Elite
	float EliteChance = Nummer >= S.EliteAb ? FMath::Min(0.3f, 0.1f + 0.01f * (Nummer - S.EliteAb)) : 0.f;
	if (mEndlos && Nummer > EndlosMehrAb)
	{
		// 17.11.: nach W60 steigt der Elite-Anteil weiter (1 Prozentpunkt je Welle bis Endlos.EliteMax)
		EliteChance = FMath::Min(TDBalance::Wert(TEXT("Endlos.EliteMax"), 0.6f), 0.3f + 0.01f * (Nummer - EndlosMehrAb));
	}
	for (FTDPlanGruppe& G : Plan)
	{
		for (int32 i = 0; i < G.Anzahl && !G.bNeu; ++i)
		{
			G.Elite += Zufall.FRand() < EliteChance ? 1 : 0;
		}
	}
	// Boss am Ende jeder Phase (Wellen-Progression); endlos reihum aus allen Phasen
	if (Nummer % 10 == 0)
	{
		const int32 B = (Nummer / 10 - 1) % KernPhasenAnzahl;
		const FTDPhasenInfo& P = KernPhasen[B];
		FTDPlanGruppe G;
		G.bBoss = true;
		G.Pfad = P.BossPfad;
		G.Anzahl = FMath::Max(1, TDBalance::Ganz(FString::Printf(TEXT("Phasen.%d.BossAnzahl"), B + 1), P.BossAnzahl));
		G.BossLP = TDBalance::Wert(FString::Printf(TEXT("Phasen.%d.BossLP"), B + 1), P.BossLP);
		G.BossName = PhasenBossName(B);
		Plan.Add(G);
	}
	return Plan;
}

void UTDWaveSubsystem::PlaneWelle(int32 Nummer)
{
	mPlan = PlanFuer(Nummer, mPlanArt);
	mPlanWelle = Nummer;
	int32 Anzahl = 0;
	for (const FTDPlanGruppe& G : mPlan)
	{
		Anzahl += G.Anzahl;
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Wellenplan %d: %d Gegnerarten, %d Gegner"), Nummer, mPlan.Num(), Anzahl);
}

FTDWellenVorschau UTDWaveSubsystem::GetVorschau(int32 Welle)
{
	FTDWellenVorschau V;
	if (mLauf == ETDLauf::Aus || !mKern.IsValid())
	{
		return V;
	}
	const bool bLaeuftJetzt = mLauf == ETDLauf::Welle;
	const int32 Aktuell = bLaeuftJetzt ? mWelle : mWelle + 1;
	V.Welle = Welle > 0 ? Welle : Aktuell;
	V.bLaeuft = bLaeuftJetzt && V.Welle == mWelle;
	V.bAktuell = V.Welle == Aktuell;
	if (mWellenGesamt > 0 && V.Welle > mWellenGesamt)
	{
		return V;
	}
	int32 Art = 0;
	TArray<FTDPlanGruppe> Plan;
	if (V.bAktuell)
	{
		if (mPlanWelle != V.Welle)
		{
			PlaneWelle(V.Welle);
		}
		Plan = mPlan;
		Art = mPlanArt;
	}
	else
	{
		Plan = PlanFuer(V.Welle, Art);
	}
	// 17.12.2026: erste Welle einer neuen Front - die Vorschau zeigt die Gegner, die wirklich kommen (wie SpawneKernWelle)
	if (V.Welle > 1 && AktiveFrontenFuer(V.Welle) > AktiveFrontenFuer(V.Welle - 1))
	{
		const int32 Fronten = FMath::Max(1, FMath::Min(AktiveFrontenFuer(V.Welle), mFronten.Num()));
		NeueFrontKuerzen(Plan, Fronten, AktiveFrontenFuer(V.Welle) - 1, FMath::Clamp(TDBalance::Wert(TEXT("Wellen.NeueFrontAnteil"), 0.5f), 0.f, 1.f));
	}
	V.bGueltig = true;
	V.WellenGesamt = mWellenGesamt;
	V.Art = WellenArtName(Art);
	V.Tipp = TippFuer(V.Welle, AufKarte());
	V.bZusammensetzung = GetStufe(mStufe).bZusammensetzung;
	V.Countdown = V.bLaeuft || mManuell || !V.bAktuell ? -1.f : mCountdown;
	V.Gruppen = Plan;
	for (int32 i = 0; i < AktiveFrontenFuer(V.Welle) && mFronten.IsValidIndex(i); ++i)
	{
		V.Fronten += (i ? TEXT(", ") : TEXT("")) + Himmelsrichtung(mFronten[i].Winkel);
	}
	for (const FTDPlanGruppe& G : Plan)
	{
		V.Gegner += G.Anzahl;
		V.Elite += G.Elite;
		V.Punkte += Steckbrief(G.Pfad).Punkte * G.Anzahl;
	}
	return V;
}

TArray<FTDZeitleistenWelle> UTDWaveSubsystem::GetZeitleiste() const
{
	TArray<FTDZeitleistenWelle> Liste;
	if (mLauf == ETDLauf::Aus)
	{
		return Liste;
	}
	const int32 Aktuell = mLauf == ETDLauf::Welle ? mWelle : mWelle + 1;
	// endlos: Fenster um die aktuelle Welle
	const int32 Von = mWellenGesamt > 0 ? 1 : FMath::Max(1, Aktuell - 5);
	const int32 Bis = mWellenGesamt > 0 ? mWellenGesamt : Aktuell + 24;
	for (int32 N = Von; N <= Bis; ++N)
	{
		FTDZeitleistenWelle Z;
		Z.Welle = N;
		Z.bBoss = N % 10 == 0;
		Z.bNeueFront = N > 1 && AktiveFrontenFuer(N) > AktiveFrontenFuer(N - 1);
		Z.Zustand = N < Aktuell ? 0 : N == Aktuell ? (mLauf == ETDLauf::Welle ? 2 : 1) : 3;
		for (const FTDKatalogEintrag& E : KernKatalog)
		{
			if (AbWelleVon(E) == N)
			{
				Z.NeueArten.Add(E.Pfad);
			}
		}
		Liste.Add(Z);
	}
	return Liste;
}

int32 UTDWaveSubsystem::RaeumeWaisen(UWorld* World, const FVector& Mitte, float Radius, FString& Bericht)
{
	if (!World)
	{
		return 0;
	}
	TSet<const UClass*> Arten;
	for (const FTDKatalogEintrag& E : KernKatalog)
	{
		if (UClass* K = LoadClass<AFGCreature>(nullptr, E.Pfad))
		{
			Arten.Add(K);
		}
	}
	for (const FTDPhasenInfo& P : KernPhasen)
	{
		if (UClass* K = LoadClass<AFGCreature>(nullptr, P.BossPfad))
		{
			Arten.Add(K);
		}
	}
	TMap<FString, int32> Je;
	int32 Weg = 0;
	for (TActorIterator<AFGCreature> It(World); It; ++It)
	{
		AFGCreature* K = *It;
		// echte Wildtiere haben einen Spawner; aktuelle Wellengegner tragen den Tag
		if (!K || K->IsActorBeingDestroyed() || K->Tags.Contains(TEXT("FicsitTD")) || K->GetSpawner() || !Arten.Contains(K->GetClass())
			|| FVector::Dist2D(K->GetActorLocation(), Mitte) > Radius)
		{
			continue;
		}
		FString Name = K->GetClass()->GetName().Replace(TEXT("Char_"), TEXT(""));
		Name.RemoveFromEnd(TEXT("_C"));   // nicht ueberall ersetzen: Stinger_Child
		Je.FindOrAdd(Name)++;
		if (AController* C = K->GetController())
		{
			C->Destroy();
		}
		K->Destroy();
		++Weg;
	}
	Bericht.Reset();
	for (const TPair<FString, int32>& P : Je)
	{
		Bericht += FString::Printf(TEXT("%s%s %d"), Bericht.IsEmpty() ? TEXT("") : TEXT(", "), *P.Key, P.Value);
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Verwaiste Wellengegner entfernt: %d (%s) im Umkreis %.0f m"), Weg, Bericht.IsEmpty() ? TEXT("-") : *Bericht, Radius / 100.f);
	return Weg;
}

FTDKreaturSteckbrief UTDWaveSubsystem::Steckbrief(const FString& Pfad)
{
	// Reihenfolge: speziellere Namen zuerst (AlphaHog vor Hog, EliteStinger vor Stinger)
	// 0.85 (L1): NameEn/TextEn = englische Anzeige (Spielsprache), gewaehlt beim Abruf
	struct FEintrag { const TCHAR* Teil; const TCHAR* Name; const TCHAR* Desc; const TCHAR* Text; const TCHAR* NameEn; const TCHAR* TextEn; };
	static const FEintrag Tabelle[] = {
		{ TEXT("Johnny"), TEXT("Riesen-Hog"), TEXT("Desc_HogAlpha"), TEXT("Ein gewaltiger Hog, der Mauern mit wenigen Stößen einreißt. Langsam, aber kaum aufzuhalten."),
			TEXT("Giant Hog"), TEXT("A huge hog that tears down walls in a few hits. Slow, but hard to stop.") },
		{ TEXT("NuclearHog"), TEXT("Nuklear-Hog"), TEXT("Desc_HogNuclear"), TEXT("Strahlender Hog mit dicker Haut. Langsamer als seine Verwandten, rammt aber hart."),
			TEXT("Nuclear Hog"), TEXT("Radiant hog with thick skin. Slower than its relatives, but rams hard.") },
		{ TEXT("CliffHog"), TEXT("Klippen-Hog"), TEXT("Desc_HogCliff"), TEXT("Schwer gepanzerter Hog aus den Felsen. Hält viel aus und rammt Mauern mit voller Wucht."),
			TEXT("Cliff Hog"), TEXT("Heavily armored hog from the rocks. Takes a lot of damage and rams walls at full force.") },
		{ TEXT("AlphaHog"), TEXT("Alpha-Hog"), TEXT("Desc_HogAlpha"), TEXT("Großer, gepanzerter Anführer der Hogs. Rammt Mauern mit doppelter Wucht."),
			TEXT("Alpha Hog"), TEXT("Large, armored leader of the hogs. Rams walls with double force.") },
		{ TEXT("Hog"), TEXT("Hog"), TEXT("Desc_HogBasic"), TEXT("Stürmt geradeaus auf die Mauern zu und rammt sie. Die Panzerhaut lässt Kugeln teilweise abprallen."),
			TEXT("Fluffy-tailed Hog"), TEXT("Charges straight at the walls and rams them. Its armored hide deflects some bullets.") },
		{ TEXT("SpitterAquaticAlpha"), TEXT("Wasser-Alpha"), TEXT("Desc_SpitterAquatic_Alpha"), TEXT("Großer Spucker aus dem Wasser. Schießt aus der Ferne, verträgt Feuer gut, Strom aber schlecht."),
			TEXT("Aquatic Alpha"), TEXT("Large spitter from the water. Attacks from range, resists fire well, but not power.") },
		{ TEXT("SpitterAquatic"), TEXT("Wasserspucker"), TEXT("Desc_SpitterAquatic_Small"), TEXT("Spucker aus dem Wasser: hält Feuer aus, Strom trifft ihn hart."),
			TEXT("Aquatic Spitter"), TEXT("Spitter from the water: withstands fire, power hits it hard.") },
		{ TEXT("SpitterDesertAlpha"), TEXT("Wüsten-Alpha"), TEXT("Desc_SpitterDesert_Alpha"), TEXT("Großer Spucker aus der Wüste. Hitze macht ihm nichts, Kugeln schon."),
			TEXT("Desert Alpha"), TEXT("Large spitter from the desert. Heat doesn't bother it, bullets do.") },
		{ TEXT("SpitterDesert"), TEXT("Wüstenspucker"), TEXT("Desc_SpitterDesert_Small"), TEXT("Spucker aus der Wüste: Flammen wirken kaum, Gewehr und Bolzen dafür gut."),
			TEXT("Desert Spitter"), TEXT("Spitter from the desert: flames barely work, rifles and bolts work well.") },
		{ TEXT("SpitterForestRedAlpha"), TEXT("Roter Alpha"), TEXT("Desc_SpitterForest_Red_Alpha"), TEXT("Rote Variante des Alpha-Spuckers: zäher und angriffslustiger."),
			TEXT("Red Alpha"), TEXT("Red variant of the Alpha Plasma Spitter: tougher and more aggressive.") },
		{ TEXT("SpitterForestRed"), TEXT("Roter Spucker"), TEXT("Desc_SpitterForest_Small_Red"), TEXT("Rote Variante des Spuckers: etwas zäher, spuckt aus der Ferne."),
			TEXT("Red Spitter"), TEXT("Red variant of the Plasma Spitter: a bit tougher, spits from range.") },
		{ TEXT("SpitterForestAlpha"), TEXT("Alpha-Spucker"), TEXT("Desc_SpitterForest_Alpha"), TEXT("Bleibt auf Abstand und beschießt Mauern und Türme aus bis zu 18 m mit Säure."),
			TEXT("Alpha Plasma Spitter"), TEXT("Keeps its distance and shoots acid at walls and turrets from up to 18 m.") },
		{ TEXT("Spitter"), TEXT("Spucker"), TEXT("Desc_SpitterForest_Small"), TEXT("Kleiner Fernkämpfer: hält Abstand und spuckt Säure auf Mauern und Türme."),
			TEXT("Plasma Spitter"), TEXT("Small ranged attacker: keeps its distance and spits acid at walls and turrets.") },
		{ TEXT("Stinger_Child"), TEXT("Baby-Stinger"), TEXT("Desc_StingerSmall"), TEXT("Klein, flink und zahlreich. Kommt im Schwarm und ist schnell an der Mauer."),
			TEXT("Baby Stinger"), TEXT("Small, quick and numerous. Comes in swarms and reaches the wall fast.") },
		{ TEXT("EliteStinger"), TEXT("Elite-Stinger"), TEXT("Desc_StingerElite"), TEXT("Großer, zäher Stinger. Langsamer als seine Brut, aber mit kräftigen Stichen."),
			TEXT("Elite Stinger"), TEXT("Large, tough stinger. Slower than its brood, but stings hard.") },
		{ TEXT("Stinger"), TEXT("Stinger"), TEXT("Desc_StingerAlpha"), TEXT("Springt in großen Sätzen auf die Mauern zu und ist schnell durch das Turmfeuer."),
			TEXT("Stinger"), TEXT("Leaps at the walls in big jumps and gets through turret fire quickly.") },
	};
	FTDKreaturSteckbrief B;
	const FString Klasse = FPaths::GetExtension(Pfad).IsEmpty() ? Pfad : FPaths::GetExtension(Pfad);
	const bool bEnglisch = TDSprache::Englisch();
	for (const FEintrag& E : Tabelle)
	{
		if (Klasse.Contains(E.Teil))
		{
			B.Name = bEnglisch ? E.NameEn : E.Name;
			B.Deskriptor = FString::Printf(TEXT("/Game/FactoryGame/Character/Creature/CreatureDescriptors/%s.%s_C"), E.Desc, E.Desc);
			B.Text = bEnglisch ? E.TextEn : E.Text;
			break;
		}
	}
	if (B.Name.IsEmpty())
	{
		B.Name = Klasse.Replace(TEXT("Char_"), TEXT("")).Replace(TEXT("_C"), TEXT(""));
	}
	for (const FTDKatalogEintrag& E : KernKatalog)
	{
		if (Pfad == E.Pfad)
		{
			B.Punkte = E.Punkte;
			B.Rolle = E.Rolle;
		}
	}
	// Kampfwerte aus dem Gegnerhirn (Balance-Datei), Wirkung je Turm aus den Resistenzen
	if (UClass* K = LoadClass<AFGCreature>(nullptr, *Pfad))
	{
		const FTDGegnerWerte W = FTDGegnerWerte::Fuer(K);
		B.Tempo = W.Tempo / 100.f;
		B.Reichweite = W.Reichweite / 100.f;
		B.Schaden = W.Schaden;
		if (const AFGCreature* Vorlage = K->GetDefaultObject<AFGCreature>())
		{
			const TPair<ETDSchadensart, FString> Arten[] = {
				{ ETDSchadensart::Durchschlag, TDT(TEXT("Bolzen"), TEXT("Bolts")) }, { ETDSchadensart::Kugel, TDT(TEXT("Gewehr"), TEXT("Rifle")) },
				{ ETDSchadensart::Feuer, TDT(TEXT("Flammen"), TEXT("Flames")) }, { ETDSchadensart::Strom, TDT(TEXT("Tesla"), TEXT("Tesla")) },
				{ ETDSchadensart::Explosion, TDT(TEXT("Nobelisk"), TEXT("Nobelisk")) } };
			for (const TPair<ETDSchadensart, FString>& A : Arten)
			{
				B.Wirkung.Add(TPair<FString, float>(A.Value, ATDTurretBase::Resistenz(A.Key, Vorlage)));
			}
		}
	}
	return B;
}

void UTDWaveSubsystem::PruefeFrontenVorWelle(int32 Nummer)
{
	const ATDDefenseCore* Kern = mKern.Get();
	if (!Kern)
	{
		return;
	}
	const FVector Mitte = Kern->GetActorLocation();
	mFrontPruefungOhneNetz = false;
	mKlippenAbgelehnt = 0;
	if (AufKarte())
	{
		// 06.12. (K8): Laufzaehler fuer den Selbsttest anlegen (Pruefung "Karte", Feld), damit ein Lauf ohne Befund 0 liest
		for (const TCHAR* Feld : { TEXT("LaufWegAusserhalb"), TEXT("LaufWegPruefungen"), TEXT("LaufGegnerNebenWeg"), TEXT("LaufNachzuegler"),
			TEXT("LaufSpawnNebenWeg"), TEXT("LaufSpawnKarte"), TEXT("LaufSpawnVerworfen"), TEXT("LaufSpawnAusweich"), TEXT("LaufSpawnWand"), TEXT("LaufSpawnNavWalking"), TEXT("LaufSpawnGestellt"), TEXT("LaufSpawnOhnePlatz"), TEXT("LaufSteigflug"), TEXT("LaufStauKarte"), TEXT("LaufSprungGekappt"), TEXT("LaufAufstiegSpur"),
			TEXT("FlugAbstandMax"), TEXT("FlugAmKern"), TEXT("FlugAufBahn") })
		{
			TDKartenProbe::Zaehle(GetWorld(), Feld, 0);
		}
		if (const int32 Geschenke = TDKartenProbe::GeschenkeDurchlaessig(GetWorld()))
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Karte: %d Teile von Geschenkbuendeln im Kartengebiet fuer Gegner durchlaessig (Gegner laufen durch, das Geschenk bleibt liegen)"), Geschenke);
		}
	}
	// 18.11. (P12-E2 R3): ungepruefte Fronten zuerst neu suchen - sonst sperrt die Klippenprobe unten Klippen am Ersatzweg, und die
	// spaetere Neuwahl sieht andere Weglaengen als ein Lauf, dessen Netz rechtzeitig fertig war (andere Fronten, Norden 118 m statt Nordwesten 343 m)
	if (mFronten.Num() == 0 || mGueltigeRichtungen == 0)
	{
		SucheFronten(Mitte);
		if (mGueltigeRichtungen > 0)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Frontpruefung Welle %d: Fronten jetzt geprueft (%d Richtungen), erste aus %s"), Nummer, mGueltigeRichtungen, *FrontName(0));
			GetWorld()->GetTimerManager().ClearTimer(mFrontenNachTimer);
			SpeichereLauf();
			MarkiereFronten();
		}
	}
	// 0.9.0 (Pruefung0846: alle 52 versperrten Nachzuegler 30 m hinter Front 2, deren Weg bei der Wahl voll war): das Netz aendert
	// sich nach der Wahl (Gelaende und Bauten werden nachgeladen). Vor jeder Welle den Weg der aktiven Fronten neu pruefen und
	// bei einem Teilweg die Fronten neu bestimmen.
	for (int32 i = 0; i < AktiveFrontenFuer(Nummer) && mFronten.IsValidIndex(i); ++i)
	{
		bool bVoll = false;
		const TArray<FVector> Probe = UTDGegnerHirn::BerechneWeg(GetWorld(), mFronten[i].Ort, mKern.Get(), &bVoll);
		if (bVoll)
		{
			if (AufKarte())
			{
				// 06.12. (K8, Konzept 7.1): einmal je Welle der Weg jedes aktiven Eingangs gegen die Wegzellen. Ein Punkt ausserhalb ist ein
				// Kartenfehler (Netz neben dem Weg) - Warnung im Log, Selbsttest rot, Ziel 0. Keine Klippenprobe: die Karte hat keine Klippen.
				FVector Erster = FVector::ZeroVector;
				const int32 Raus = TDKartenProbe::ProbenAusserhalb(GetWorld(), Probe, Erster);
				TDKartenProbe::Zaehle(GetWorld(), TEXT("LaufWegAusserhalb"), Raus);
				TDKartenProbe::Zaehle(GetWorld(), TEXT("LaufWegPruefungen"), 1);
				if (Raus > 0)
				{
					UE_LOG(LogFicsitTD, Warning, TEXT("Karte: Weg im Korridor Welle %d, Front %d (Eingang %c): %d Proben ausserhalb der Wegzellen, erste bei %s - Kartenfehler"),
						Nummer, i + 1, KartenEingangBei(mFronten[i].Ort) ? KartenEingangBei(mFronten[i].Ort) : TEXT('?'), Raus, *Erster.ToCompactString());
				}
				else
				{
					UE_LOG(LogFicsitTD, Log, TEXT("Karte: Weg im Korridor Welle %d, Front %d (Eingang %c): %d Punkte, alle in den Wegzellen"),
						Nummer, i + 1, KartenEingangBei(mFronten[i].Ort) ? KartenEingangBei(mFronten[i].Ort) : TEXT('?'), Probe.Num());
				}
			}
			else
			{
				ProbeWegKlippen(Probe, i + 1);
				SperreFussAmStart(i);
			}
			// 30.11. (Gegencheck 0.14 L16): eine ungepruefte Front (Weg 0, z. B. aus einem alten Spielstand) blieb ungeprueft, auch wenn
			// die Pruefung vor der Welle jetzt einen vollen Weg fand - nur die Wegvorschau schrieb die Laenge nach
			if (mFronten[i].Weg <= 0.f && Probe.Num() > 1)
			{
				float Laenge = 0.f;
				for (int32 p = 1; p < Probe.Num(); ++p)
				{
					Laenge += FVector::Dist(Probe[p - 1], Probe[p]);
				}
				mFronten[i].Weg = FMath::Max(Laenge, 1.f);
				UE_LOG(LogFicsitTD, Log, TEXT("Frontpruefung Welle %d: Front %d (%s) jetzt geprueft, voller Weg %.0f m"), Nummer, i + 1, *FrontName(i), Laenge / 100.f);
			}
		}
		if (!bVoll)
		{
			// 0.10.0 (Release-Test 14.11., Baender W11 und Pionier098 bei 6 Bildern/s): EntschaerfeLogistik oben nimmt im selben
			// Frame bis zu 165 Teile aus dem Netz. Waehrend des Umbaus findet die Wegsuche gar keinen Weg (0 Punkte), und die
			// Neuwahl fand dann 0 von 16 gueltigen Richtungen.
			// 0.10.1 (Plan Netzumbau 15.11.): 1 s nach dem Laden meldet das Netz noch keinen Umbau (0 Auftraege), die Kacheln um
			// den Kern fehlen aber noch. Merkmal ist "0 Punkte": die Wegsuche findet keinen Anfang - ein echt gesperrter Weg liefert
			// einen Teilweg mit Punkten. Kein Weg = Netz nicht bereit: Fronten behalten, die naechste Welle prueft erneut.
			UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
			const bool bNetzImBau = Nav && Nav->IsNavigationBuildInProgress();
			const int32 Auftraege = Nav ? Nav->GetNumRemainingBuildTasks() : -1;
			if (Probe.Num() == 0)
			{
				UE_LOG(LogFicsitTD, Log, TEXT("Frontpruefung Welle %d: Front %d ohne Weg, Netz nicht bereit (Umbau %d, %d Auftraege) - Fronten bleiben"),
					Nummer, i + 1, bNetzImBau ? 1 : 0, Auftraege);
				mFrontPruefungOhneNetz = true;   // die fruehe Pruefung in der Bauphase versucht es erneut
				continue;
			}
			// 0.13 K1: sperrt ein Bau des Spielers (oder eine TD-Mauer) den Weg, bleiben die Fronten - die Neuwahl faende sonst 0 gueltige
			// Richtungen und die Welle startete nach Gegner.FrontenWarteMax mit ungeprueften Fronten. Den Start haelt HalteStartFuerKernZugang.
			// 29.11. (GitHub #2): nur eine Front mit gepruefem Weg kann ein Bau versperren. Eine ungepruefte Front (Weg 0) endet ohnehin
			// irgendwo vor dem Kern; ein Bau dort ist Zufall. Sonst blieben die Fronten, und der Wellenstart wartete fuer immer.
			if (TDBalance::Wert(TEXT("KernZugang.Aktiv"), 1.f) > 0.f && mFronten[i].Weg > 0.f)
			{
				const FTDKernZugang Z = PruefeZugangEinzeln(mKern.Get(), mFronten[i].Ort, i + 1);
				if (Z.bBau)
				{
					UE_LOG(LogFicsitTD, Log, TEXT("Frontpruefung Welle %d: Front %d versperrt durch %s (%s, %s) - Fronten bleiben"),
						Nummer, i + 1, *Z.Sperre, *Z.SperreKlasse, KernZugangName(Z.Zustand));
					continue;
				}
			}
			UE_LOG(LogFicsitTD, Warning, TEXT("Frontpruefung Welle %d: Front %d (%s) hat nur noch einen Teilweg (%d Punkte, Ende %s, Netz im Umbau %d, %d Auftraege) - Fronten neu bestimmen"),
				Nummer, i + 1, *FrontText(mFronten, i, true), Probe.Num(), Probe.Num() ? *Probe.Last().ToCompactString() : TEXT("-"), bNetzImBau ? 1 : 0, Auftraege);
			mFronten.Reset();
			SucheFronten(Mitte);
			MarkiereFronten();
			break;
		}
	}
	if (mKlippenAbgelehnt > 0)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Frontpruefung Welle %d: %d Haengestellen an Klippen bleiben offen - Hoechstzahl %d Sperren erreicht (Gegner.KlippenSperrenMax)"),
			Nummer, mKlippenAbgelehnt, mKlippenGesperrt);
	}
}

float UTDWaveSubsystem::ModusLPFaktor() const
{
	// 28.12.2026 (K10, Marius: "Ja, einbauen"): eigene Gegnerleben je Karte. Der Budgetfaktor macht Karten kaum schwerer, weil eine
	// Welle hoechstens Wellen.MaxGesamt Gegner hat (Tools/Simulator/sim_karten.py)
	if (!mEndlos && !mBohrung && AufKarte())
	{
		const ATDDefenseCore* Kern = mKern.Get();
		const FTDKartenDaten* K = Kern ? TDKarten::Finde(Kern->mLaufKarte) : nullptr;
		return K ? K->LPFaktor : 1.f;
	}
	return mEndlos || mBohrung ? 1.f : TDBalance::Wert(FString::Printf(TEXT("Einsatz.%s.LPFaktor"), GetStufe(mStufe).Name), 1.f);
}

float UTDWaveSubsystem::LPFaktorFuer(int32 Nummer) const
{
	// Lebenspunkte je Gegner = Grund-LP der Art x dieser Faktor (UTDGegnerHirn::Spawne)
	const FTDStufe S = GetStufe(mStufe);
	// 0.9.1 (Simulation 09.11.): ab W31 waechst das Leben schneller, Phase 4-5 hatte im Modell zu viel Luft. Im Spiel nachmessen.
	// 23.11. (Marius: Einsatz schwerer): Endlos behaelt seinen eigenen Zuwachs (Endlos.LPJeWelle), der Einsatz nutzt Wellen.LPJeWelle
	const float JeWelle = mEndlos ? TDBalance::Wert(TEXT("Endlos.LPJeWelle"), TDBalance::Wert(TEXT("Wellen.LPJeWelle"), 0.08f))
		: TDBalance::Wert(TEXT("Wellen.LPJeWelle"), 0.08f);
	// 23.11. (Gegencheck Konzept B1, Marius: auch nach W31 soll noch jemand scheitern): Einsatz mit Wellen.LPJeWelleAb31 1,5,
	// Endlos behaelt seinen eigenen Zuwachs (Endlos.LPJeWelleAb31 0,1)
	const float Ab31 = mEndlos ? TDBalance::Wert(TEXT("Endlos.LPJeWelleAb31"), TDBalance::Wert(TEXT("Wellen.LPJeWelleAb31"), 0.1f))
		: TDBalance::Wert(TEXT("Wellen.LPJeWelleAb31"), 0.1f);
	float LPFaktor = S.LP * ModusLPFaktor() * (1.f + JeWelle * FMath::Min(Nummer - 1, 30) + Ab31 * FMath::Max(Nummer - 31, 0));
	// 16.11. (Fahrplan P2, Simulation): Endlos - nach W50 waechst die Gegnerzahl nicht mehr (Wellen.MaxGesamt), die Coupons aber weiter;
	// ohne Wachstum gab es keinen Bestwert. Ab Endlos.LPWachstumAbWelle je Welle Endlos.LPWachstum mehr Leben (zinsartig).
	if (mEndlos)
	{
		// 23.11. (Marius: Einsatz schwerer, Gegencheck 0.13): Endlos eigener Faktor je Stufe, damit die Stufen-LP des Einsatzes Endlos
		// nicht mitziehen (Endlos Normal lag schon unter dem Band)
		LPFaktor *= TDBalance::Wert(FString::Printf(TEXT("Endlos.%s.LPFaktor"), S.Name), 1.f);
		LPFaktor *= FMath::Pow(1.f + TDBalance::Wert(TEXT("Endlos.LPWachstum"), 0.03f),
			static_cast<float>(FMath::Max(0, Nummer - TDBalance::Ganz(TEXT("Endlos.LPWachstumAbWelle"), 50))));
	}
	return LPFaktor;
}

void UTDWaveSubsystem::SpawneKernWelle(int32 Nummer)
{
	const ATDDefenseCore* Kern = mKern.Get();
	if (!Kern)
	{
		return;
	}
	const FVector Mitte = Kern->GetActorLocation();
	EntschaerfeLogistik(Mitte);
	// Netz wird um den Kern erst nach und nach erzeugt: vor Welle 1 ungepruefte Fronten noch einmal suchen
	if (Nummer == 1 && mGueltigeRichtungen == 0)
	{
		SucheFronten(Mitte);
		if (mGueltigeRichtungen > 0)
		{
			Ansage(TD_ZWEI(TDF(TEXT("Fronten neu bestimmt (%d Richtungen begehbar): /td kern fronten"), TEXT("Fronts redetermined (%d directions passable): /td kern fronten"), mGueltigeRichtungen)));
			SpeichereLauf();
			MarkiereFronten();
		}
	}
	// Lebenspunkte wachsen mit der Welle; die Zusammensetzung steht im Wellenplan (T3, in der Bauphase festgelegt)
	const FTDStufe& S = GetStufe(mStufe);
	mElites = 0;
	const float LPFaktor = LPFaktorFuer(Nummer);   // 24.11.: eigene Funktion, auch fuer den ADA-Hinweis vor der Welle
	mWellenWachstum = LPFaktor / FMath::Max(S.LP * ModusLPFaktor(), 0.01f);
	UE_LOG(LogFicsitTD, Log, TEXT("Gegnerleben Welle %d (%s, %s): x%.3f"), Nummer,
		mEndlos ? TEXT("Endlos") : mBohrung ? TEXT("Bohrung") : AufKarte() ? TEXT("Karte") : TEXT("Einsatz"), S.Name, LPFaktor);
	if (mPlanWelle != Nummer)
	{
		PlaneWelle(Nummer);
	}
	const int32 Art = mPlanArt;

	// Feste Fronten des Laufs; die Stufe bestimmt, ab welcher Welle weitere dazukommen
	if (mFronten.Num() == 0)
	{
		SucheFronten(Mitte);
	}
	PruefeFrontenVorWelle(Nummer);
	if (mGueltigeRichtungen == 0 && !mBohrung)
	{
		UE_LOG(LogFicsitTD, Warning, TEXT("Welle %d startet mit ungeprueften Fronten (Netz nach %.0f s nicht fertig)"), Nummer, TDBalance::Wert(TEXT("Gegner.FrontenWarteMax"), 30.f));
		TDNetz::Melde(TDNetz::EArt::FrontenUngeprueft);
	}
	TArray<FVector> Orte;
	mRichtungen = FTDZwei();
	float Abstand = 0.f;
	for (int32 i = 0; i < AktiveFrontenFuer(Nummer) && mFronten.IsValidIndex(i); ++i)
	{
		Orte.Add(mFronten[i].Ort);
		mRichtungen += TD_ZWEI(FString(i ? TEXT(", ") : TEXT("")) + Himmelsrichtung(mFronten[i].Winkel));
		Abstand += FVector::Dist2D(mFronten[i].Ort, Mitte) / FMath::Max(1, AktiveFrontenFuer(Nummer));
	}
	if (Orte.Num() == 0)
	{
		// nichts gefunden (kein Boden?): zufaellige Richtung wie vor 0.16
		const float W = FMath::FRandRange(0.f, 360.f);
		Abstand = S.MaxAbstand;
		Orte.Add(Mitte + FRotator(0.f, W, 0.f).Vector() * Abstand);
		mRichtungen = TD_ZWEI(Himmelsrichtung(W));
	}

	// T5 Stroeme: der Plan wird zur Warteschlange. Normale Gegner gemischt und reihum auf die Fronten verteilt, neue Arten frueh
	// an der aeltesten Front, Bosse in der Mitte der Welle. LaufTick schickt sie nach und nach los, hoechstens Wellen.MaxGleichzeitig.
	FTDZwei Boss;   // 23.12. (Koop): Bausteine der Ansage in beiden Sprachen, sonst stand beim Mitspieler die Sprache des Hosts
	EntferneBossBalken();
	// 16.11. (Nachpruefung N1): im Endlos-Modus bleibt der noch nicht losgeschickte Nachschub der vorigen Welle erhalten
	// (der Ueberlauf darf ihn nicht verfallen lassen) und kommt vor der neuen Welle
	TArray<FTDNachschub> Rest;
	if (mEndlos)
	{
		for (int32 i = mNachschubIndex; i < mNachschub.Num(); ++i)
		{
			Rest.Add(mNachschub[i]);
		}
	}
	mNachschub.Reset();
	mNachschubIndex = 0;
	mNachschubTakt = 0.f;
	mSpawnWartet = mSpawnLaengste = 0.f;
	mSpawnVerworfen = mSpawnGewartet = mSpawnGedraengt = 0;
	mNachschubMitte = Mitte;
	mNachschubOrte = Orte;
	mNachschubWege.Reset();
	for (const FVector& O : Orte)
	{
		mNachschubWege.Add(UTDGegnerHirn::BerechneWeg(GetWorld(), O, mKern.Get()));
	}
	// 0.78.6 (Pruefstand 06.11.: 44 von 101 Festgefahrenen standen an Pflanzen, die das Navigationsnetz nicht kennt): faellbaren
	// Bewuchs entlang der Frontwege raeumen, wie beim Kernplatz und der Kettensaege. Wellen.WegRaeumen = halbe Breite in m, 0 = aus
	if (const float Halb = TDBalance::Wert(TEXT("Wellen.WegRaeumen"), 3.f) * 100.f; Halb > 0.f)
	{
		int32 Geraeumt = 0;
		TSet<FString> Uebrig;
		for (const TArray<FVector>& Weg : mNachschubWege)
		{
			for (int32 i = 1; i < Weg.Num(); ++i)
			{
				const int32 Schritte = FMath::Max(1, FMath::CeilToInt(FVector::Dist(Weg[i - 1], Weg[i]) / Halb));
				for (int32 k = 0; k < Schritte; ++k)
				{
					Geraeumt += TDRaeumeBewuchs(GetWorld(), FMath::Lerp(Weg[i - 1], Weg[i], float(k) / Schritte), Halb, true, &Uebrig);
				}
			}
		}
		if (Geraeumt > 0)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Frontwege: %d Pflanzen im %.0f-m-Streifen geraeumt"), Geraeumt, 2.f * Halb / 100.f);
		}
		if (Uebrig.Num() > 0)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Frontwege: nicht faellbar, bleibt stehen: %s"), *FString::Join(Uebrig.Array(), TEXT(", ")));
		}
	}
	TArray<FTDNachschub> Normal, Neue, Bosse;
	int32 Reihum = 0;
	int32 PlanElite = 0;
	// 17.12.2026 (Marius nach Front-Messung: erste Welle einer neuen Front schwaecher, "halb so viele"): Im Spiel kamen in der ersten
	// Welle einer neuen Front 24-28 von 30 Gegnern an den Kern, weil alle Tuerme zur alten Front standen. Von ihrem Reihum-Anteil kommt
	// nur Wellen.NeueFrontAnteil, der Rest entfaellt (nicht an die alten Fronten: das machte es im Modell schwerer).
	const int32 NeueFront = Nummer > 1 && AktiveFrontenFuer(Nummer) > AktiveFrontenFuer(Nummer - 1) ? AktiveFrontenFuer(Nummer) - 1 : -1;
	const float NeuAnteil = FMath::Clamp(TDBalance::Wert(TEXT("Wellen.NeueFrontAnteil"), 0.5f), 0.f, 1.f);
	int32 NeuGesehen = 0, NeuWeg = 0;
	for (const FTDPlanGruppe& P : mPlan)
	{
		UClass* Klasse = LoadClass<AFGCreature>(nullptr, *P.Pfad);
		if (!Klasse || P.Anzahl <= 0)
		{
			continue;
		}
		if (P.bBoss)
		{
			mBossName = TD_ZWEI(PhasenBossName((Nummer / 10 - 1) % KernPhasenAnzahl));   // wie in PlaneWelle
			Boss = TD_ZWEI(FString::Printf(TEXT(" BOSS: %s!"), *mBossName.Jetzt()));
		}
		for (int32 i = 0; i < P.Anzahl; ++i)
		{
			FTDNachschub N;
			N.Klasse = Klasse;
			N.LP = LPFaktor * (P.bBoss ? P.BossLP : 1.f);
			N.bElite = i < P.Elite;
			N.bBoss = P.bBoss;
			N.Front = P.bBoss || P.bNeu ? 0 : Reihum++ % Orte.Num();
			if (NeueFront > 0 && N.Front == NeueFront)
			{
				if (NeueFrontEntfaellt(NeuGesehen++, NeuAnteil))
				{
					++NeuWeg;
					continue;
				}
			}
			PlanElite += N.bElite ? 1 : 0;
			(P.bBoss ? Bosse : P.bNeu ? Neue : Normal).Add(N);
		}
	}
	FRandomStream Mischen(static_cast<int32>(HashCombine(GetTypeHash(Nummer), GetTypeHash(mStufe))));
	for (int32 i = Normal.Num() - 1; i > 0; --i)
	{
		Normal.Swap(i, Mischen.RandRange(0, i));
	}
	for (int32 k = 0; k < Neue.Num(); ++k)
	{
		Normal.Insert(Neue[k], FMath::Min(Normal.Num(), 3 + 4 * k));
	}
	const int32 BossStelle = Normal.Num() / 2;
	for (int32 k = 0; k < Bosse.Num(); ++k)
	{
		Normal.Insert(Bosse[k], FMath::Min(Normal.Num(), BossStelle + k));
	}
	if (Rest.Num())
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Endlos: %d Gegner Nachschub aus Welle %d kommen vor Welle %d"), Rest.Num(), mWelle - 1, mWelle);
		Normal.Insert(Rest, 0);
	}
	if (NeuWeg > 0)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Welle %d: erste Welle der neuen Front %d, %d von %d ihrer Gegner entfallen (Wellen.NeueFrontAnteil %.2f)"), Nummer, NeueFront + 1, NeuWeg, NeuGesehen, NeuAnteil);
	}
	mNachschub = MoveTemp(Normal);
	ZeigeWellenLeiste();
	const int32 Gespawnt = mNachschub.Num();
	mWellenGroesse = Gespawnt;
	mElites = PlanElite;
	const int32 Gleichzeitig = TDBalance::Ganz(TEXT("Wellen.MaxGleichzeitig"), TDBalance::Ganz(TEXT("Wellen.MaxGegner"), KernMaxGegner));
	if (Gespawnt > Gleichzeitig)
	{
		Boss += TD_ZWEI(TDF(TEXT(" Sie kommen in Schüben, höchstens %d gleichzeitig."), TEXT(" They come in batches, at most %d at once."), Gleichzeitig));
	}
	// T3: neue Arten in der Ansage nennen (Steckbrief in der Wellenvorschau am Kern)
	FTDZwei Neu;
	for (const FTDPlanGruppe& P : mPlan)
	{
		if (P.bNeu)
		{
			Neu += TD_ZWEI((Neu.De.IsEmpty() ? TDT(TEXT(" NEU: "), TEXT(" NEW: ")) : FString(TEXT(", "))) + Steckbrief(P.Pfad).Name);
		}
	}
	Boss += Neu;
	if (Nummer % 10 == 1)
	{
		const int32 Ph = PhaseVon(Nummer);
		if (Ph < KernPhasenAnzahl)
		{
			Ansage(TD_ZWEI(FString::Printf(TEXT("PHASE %d: %s - %s"), Ph + 1, *PhasenName(Ph), *PhasenBeschreibung(Ph, AufKarte()))));
		}
		else if (Nummer == 51 || Ph == KernPhasenAnzahl)
		{
			Ansage(TD_ZWEI(TDT(TEXT("ENDLOS: Alle Arten im Mix, alle 10 Wellen ein Boss. Wie weit kommst du?"), TEXT("ENDLESS: All species mixed, a boss every 10 waves. How far can you go?"))));
		}
	}
	mWellenZeit = 0.f;
	mZeitBisSteuerung = 0.f;
	SpawneFlieger(Nummer);   // 23.11. (Flieger, Spezifikation E5)
	const FString GesamtText = mWellenGesamt > 0 ? FString::Printf(TEXT("/%d"), mWellenGesamt) : FString();
	if (S.bZusammensetzung)
	{
		const FTDZwei ArtText = TD_ZWEI(WellenArtName(Art));
		const FTDZwei EliteText = TD_ZWEI(mElites > 0 ? TDF(TEXT(", davon %d Elite"), TEXT(", %d of them Elite"), mElites) : FString());
		const FTDZwei TippText = TD_ZWEI(TDT(TEXT("Tipp: "), TEXT("Tip: ")) + TippFuer(Nummer, AufKarte()));
		Ansage(TD_ZWEI(TDF(TEXT("WELLE %d%s (%s): %d Gegner%s aus %s, %.0f m entfernt.%s %s"), TEXT("WAVE %d%s (%s): %d enemies%s from %s, %.0f m away.%s %s"), Nummer,
			*GesamtText, *ArtText.Jetzt(), Gespawnt, *EliteText.Jetzt(), *mRichtungen.Jetzt(), Abstand / 100.f, *Boss.Jetzt(), *TippText.Jetzt())));
	}
	else
	{
		// Hart/Albtraum: nur Richtung und Anzahl
		Ansage(TD_ZWEI(TDF(TEXT("WELLE %d%s: %d Gegner aus %s.%s"), TEXT("WAVE %d%s: %d enemies from %s.%s"), Nummer, *GesamtText, Gespawnt, *mRichtungen.Jetzt(), *Boss.Jetzt())));
	}
}

void UTDWaveSubsystem::KeinLoot(AFGCreature* Kreatur)
{
	// mItemToDrop ist geschuetzt: ueber die Reflexion leeren
	static FClassProperty* Beute = FindFProperty<FClassProperty>(AFGCreature::StaticClass(), TEXT("mItemToDrop"));
	if (Kreatur && Beute)
	{
		Beute->SetObjectPropertyValue_InContainer(Kreatur, nullptr);
	}
}

int32 UTDWaveSubsystem::RaeumeLoot(UWorld* World, const FVector& Mitte, float Radius)
{
	int32 Anzahl = 0;
	for (TActorIterator<AFGItemPickup> It(World); It; ++It)
	{
		const UClass* Teil = It->GetPickupItemClass();
		const FString Name = Teil ? Teil->GetName() : FString();
		if (Name.EndsWith(TEXT("Parts_C")) && (Name.Contains(TEXT("Hog")) || Name.Contains(TEXT("Spitter")) || Name.Contains(TEXT("Stinger")) || Name.Contains(TEXT("Hatcher")))
			&& FVector::DistSquared(It->GetActorLocation(), Mitte) < FMath::Square(Radius))
		{
			It->Destroy();
			++Anzahl;
		}
	}
	return Anzahl;
}

void UTDWaveSubsystem::WelleAusgewertet(float Anteil, bool bVerloren)
{
	if (const ATDDefenseCore* K = mKern.Get())
	{
		const int32 Weg = RaeumeLoot(GetWorld(), K->GetActorLocation(), 50000.f);
		if (Weg > 0)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Loot: %d liegengebliebene Kreaturteile weggeraeumt"), Weg);
		}
	}
	// Abschuesse je Turm in dieser Welle, beste drei nennen
	// 0.14 (E5): die Tuerme selbst merken - ihr Name wird je Sprachfassung gebaut (die Zeile geht an alle Spieler)
	TArray<TPair<const ATDTurretBase*, int32>> Bilanz;
	for (TActorIterator<ATDTurretBase> It(GetWorld()); It; ++It)
	{
		const int32* Vorher = mKillsBeiStart.Find(*It);
		const int32 Neu = It->GetKills() - (Vorher ? *Vorher : 0);
		if (Neu > 0)
		{
			Bilanz.Add({ *It, Neu });
		}
	}
	Bilanz.Sort([](const TPair<const ATDTurretBase*, int32>& A, const TPair<const ATDTurretBase*, int32>& B) { return A.Value > B.Value; });
	// G2: Trefferbilanz aller Tuerme dieser Welle ins Log
	for (TActorIterator<ATDTurretBase> It(GetWorld()); It; ++It)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Bilanz Welle %d: %s"), mWelle, *It->BilanzText(mWellenZeit));
		It->MerkeLetzteWelle(mWelle, mWellenZeit);   // 02.12.2026 (Marius, Entscheidung 5): Turmfenster "letzte Welle gemessen"
	}
	auto BesteBau = [&]() -> FString
	{
		FString Beste;
		for (int32 i = 0; i < FMath::Min(3, Bilanz.Num()); ++i)
		{
			Beste += FString::Printf(TEXT("%s%s %d"), i ? TEXT(", ") : TEXT(""), *Bilanz[i].Key->GetTurmAnzeige(), Bilanz[i].Value);
		}
		return Beste.IsEmpty() ? FString() : TDF(TEXT(" Beste Türme: %s."), TEXT(" Best turrets: %s."), *Beste);
	};
	const FTDZwei BesteZwei = TDSprache::Zwei(BesteBau);
	const FString BesteText = BesteBau();
	if (bVerloren)
	{
		MeldeMetrik(Anteil);
		return;
	}
	// 0.9.6 P1 (Analyse-Spieler 12.11.): eigene Zeile fuer den Spieler, damit man seinen Anteil an der Welle sieht
	FString SpielerText;
	FTDZwei SpielerZwei;
	if (UTDPionier* Pionier = UTDPionier::Get(this))
	{
		float TurmSchaden = 0.f;
		for (TActorIterator<ATDTurretBase> It(GetWorld()); It; ++It)
		{
			TurmSchaden += It->GetBilanz().Schaden;
		}
		SpielerText = Pionier->WellenZeile(TurmSchaden);
		// WellenZeile rechnet nur den Anteil neu aus (immer derselbe Wert) - mehrfach aufrufen aendert nichts
		SpielerZwei = TD_ZWEI(Pionier->WellenZeile(TurmSchaden));
	}
	// 16.11. (Nachpruefung N4): ein Ueberlauf ist nicht "abgewehrt"
	mLetzteWellenZeile = FTDZwei((BesteZwei.De + SpielerZwei.De).TrimStart(), (BesteZwei.En + SpielerZwei.En).TrimStart());
	if (!mLetzterUeberlauf && Sammelzeile())
	{
		// 17.11. (Marius: Chatflut reduzieren): die Einsatz-Sammelzeile nennt Lohn, Kern und diese Bilanz in einer Zeile
		UE_LOG(LogFicsitTD, Log, TEXT("Welle %d abgewehrt: %d Gegner in %.0f s, Kern bei %.0f %%.%s%s"), mWelle, mWellenGroesse, mWellenZeit, Anteil, *BesteText, *SpielerText);
	}
	else if (mLetzterUeberlauf)
	{
		Ansage(TD_ZWEI(TDF(TEXT("Welle %d läuft über: Die Zeit ist um, die Reste bleiben im Feld, die nächste Welle kommt obendrauf. Kern bei %.0f %%.%s%s"),
			TEXT("Wave %d overflows: time is up, the rest stays in the field and the next wave comes on top. Core at %.0f %%.%s%s"), mWelle, Anteil,
			*(TDSprache::Englisch() ? BesteZwei.En : BesteZwei.De), *(TDSprache::Englisch() ? SpielerZwei.En : SpielerZwei.De))));
	}
	else
	{
		Ansage(TD_ZWEI(TDF(TEXT("Welle %d abgewehrt: %d Gegner in %.0f s, Kern bei %.0f %%.%s%s"), TEXT("Wave %d repelled: %d enemies in %.0f s, Core at %.0f %%.%s%s"), mWelle, mWellenGroesse, mWellenZeit, Anteil,
			*(TDSprache::Englisch() ? BesteZwei.En : BesteZwei.De), *(TDSprache::Englisch() ? SpielerZwei.En : SpielerZwei.De))));
	}
	MeldeMetrik(Anteil);
}

void UTDWaveSubsystem::MesseWellenStart()
{
	if (UTDLaufProtokoll* Lauf = UTDLaufProtokoll::Get(this))
	{
		Lauf->WellenStart(mWelle);
	}
	if (UTDWellenStatistik* Statistik = UTDWellenStatistik::Get(this))
	{
		Statistik->WellenStart(mWelle);
	}
	// 08.12. (K9, O5): Kartenherausforderung "hoechstens N Plaetze gleichzeitig belegt" - in der Welle wird nicht gebaut,
	// deshalb reicht der Stand bei jedem Wellenstart
	if (ATDDefenseCore* KartenKern = mKern.Get(); KartenKern && KartenKern->IstKartenKern() && KartenKern->mKartePlaetzeMax >= 0)
	{
		int32 Plaetze = 0, Belegt = 0;
		TDKartenPlaetze::Zaehle(KartenKern, Plaetze, Belegt);
		KartenKern->mKartePlaetzeMax = FMath::Max(KartenKern->mKartePlaetzeMax, Belegt);
		UE_LOG(LogFicsitTD, Log, TEXT("Karte: Welle %d beginnt mit %d von %d Turmplaetzen belegt, Hoechststand im Lauf %d"), mWelle, Belegt, Plaetze, KartenKern->mKartePlaetzeMax);
	}
	const ATDDefenseCore* Kern = mKern.Get();
	if (!Kern)
	{
		return;
	}
	// Abwehrkapazitaet K: Nenn-DPS aller intakten Tuerme mit Rezept (Munition egal - Mangel zeigt die Auswertung)
	TArray<TPair<ETDSchadensart, float>> Tuerme;
	mMessK = 0.f;
	for (TActorIterator<ATDTurretBase> It(GetWorld()); It; ++It)
	{
		const float D = It->IsTDIntact() && It->GetCurrentRecipe() ? It->NennDPS() : 0.f;
		if (D > 0.f)
		{
			Tuerme.Add({ It->GetSchadensart(), D });
			mMessK += D;
		}
	}
	mMessTuerme = Tuerme.Num();
	// Gegner-EHP: Lebenspunkte geteilt durch den DPS-gewichteten Resistenz-Faktor der vorhandenen Tuerme
	mMessLP = 0.f;
	mMessEHP = 0.f;
	// 18.12.2026 (Abgleich, Klasse 2): Zusammensetzung der Welle (Art -> LP -> Anzahl) fuer Wellenplaene.csv, damit der Simulator die
	// gespielten Wellen nachspielt (Tools/Simulator/messungen.py lade_wellenplaene)
	TMap<FString, TMap<int32, int32>> PlanArten;
	auto Art = [](const UClass* Klasse)
	{
		FString N = Klasse ? Klasse->GetName() : FString(TEXT("Unbekannt"));
		N.RemoveFromStart(TEXT("Char_"));
		N.RemoveFromEnd(TEXT("_C"));
		return N;
	};
	for (const FTDWellenGegner& G : mGegner)
	{
		AFGCreature* Z = G.Kreatur.Get();
		const UFGHealthComponent* Leben = Z && G.bKern ? Z->GetHealthComponent() : nullptr;
		if (!Leben)
		{
			continue;
		}
		float Faktor = 1.f;
		if (mMessK > 0.f)
		{
			float Summe = 0.f;
			for (const TPair<ETDSchadensart, float>& T : Tuerme)
			{
				Summe += T.Value * ATDTurretBase::Resistenz(T.Key, Z);
			}
			Faktor = FMath::Max(Summe / mMessK, 0.05f);
		}
		mMessLP += Leben->GetMaxHealth();
		mMessEHP += Leben->GetMaxHealth() / Faktor;
		++PlanArten.FindOrAdd(Art(Z->GetClass())).FindOrAdd(FMath::RoundToInt(Leben->GetMaxHealth()));
	}
	// T5: noch ausstehender Nachschub zaehlt mit (Lebenspunkte aus der Klassenvorlage x LP-Faktor)
	for (int32 i = mNachschubIndex; i < mNachschub.Num(); ++i)
	{
		const FTDNachschub& N = mNachschub[i];
		const AFGCreature* Vorlage = N.Klasse ? N.Klasse->GetDefaultObject<AFGCreature>() : nullptr;
		const UFGHealthComponent* Leben = Vorlage ? Vorlage->GetHealthComponent() : nullptr;
		if (!Leben)
		{
			continue;
		}
		const float LP = Leben->GetMaxHealth() * N.LP * (N.bElite ? TDBalance::Wert(TEXT("Wellen.EliteLP"), 2.5f) : 1.f);
		float Faktor = 1.f;
		if (mMessK > 0.f)
		{
			float Summe = 0.f;
			for (const TPair<ETDSchadensart, float>& T : Tuerme)
			{
				Summe += T.Value * ATDTurretBase::Resistenz(T.Key, Vorlage);
			}
			Faktor = FMath::Max(Summe / mMessK, 0.05f);
		}
		mMessLP += LP;
		mMessEHP += LP / Faktor;
		++PlanArten.FindOrAdd(Art(N.Klasse)).FindOrAdd(FMath::RoundToInt(LP));
	}
	{
		TArray<FString> Teile;
		PlanArten.KeySort([](const FString& A, const FString& B) { return A < B; });
		for (TPair<FString, TMap<int32, int32>>& P : PlanArten)
		{
			P.Value.KeySort([](int32 A, int32 B) { return A < B; });
			TArray<FString> Lp;
			for (const TPair<int32, int32>& E : P.Value)
			{
				Lp.Add(FString::Printf(TEXT("%dx%d"), E.Key, E.Value));
			}
			Teile.Add(P.Key + TEXT("=") + FString::Join(Lp, TEXT(",")));
		}
		const FString Datei = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("FicsitTD"), TEXT("Wellenplaene.csv"));
		FString Zeile = IFileManager::Get().FileExists(*Datei) ? FString() : FString(TEXT("Zeit;Plan;Lauf;Stufe;Welle;Elite;Gegner\n"));
		Zeile += FString::Printf(TEXT("%s;%s;%d;%d;%d;%d;%s\n"), *FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S")),
			GTestPlan.IsEmpty() ? TEXT("-") : *GTestPlan, GTestLauf, mStufe, mWelle, mElites, *FString::Join(Teile, TEXT("|")));
		FFileHelper::SaveStringToFile(Zeile, *Datei, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
	}
	const float Referenz = TDBalance::Wert(TEXT("Metrik.Referenzzeit"), 60.f);
	mMessQ = mMessK > 0.f ? mMessEHP / (mMessK * Referenz) : 0.f;
	mMessKernStart = Kern->GetTDHealth();
	Kern->mMessTreffer.Reset();   // 24.11.: Kernschaden je Gegnerart
	Kern->mMessSchadenNachSchild = 0.f;   // 17.12.: Messlauf (Test.KernMesslauf)
	// 16.12.2026 (zweite Front messen): Zaehler je Front neu, tote Gegner aus der Zuordnung
	for (int32 f = 0; f < 4; ++f)
	{
		mMessFrontGespawnt[f] = 0;
		mMessFrontKern[f] = 0.f;
		mMessFrontAmKern[f].Reset();
	}
	for (auto It = mFrontVon.CreateIterator(); It; ++It)
	{
		if (!It->Key.IsValid())
		{
			It.RemoveCurrent();
		}
	}
	const UTDEinsatzSubsystem* EinsatzMess = GetWorld()->GetSubsystem<UTDEinsatzSubsystem>();
	mMessEP = EinsatzMess ? EinsatzMess->Konto() : Kern->mEinsatzPunkte;   // 0.10.0: Coupons als Items
	mMessNaechste = BIG_NUMBER;
	mMessGueltig = true;
	mMessPause = mLetztesWellenEnde >= 0.f ? GetWorld()->GetTimeSeconds() - mLetztesWellenEnde : 0.f;
	StarteBildMessung();
	MeldeKreaturen(FString::Printf(TEXT("Welle %d Start"), mWelle));
	UE_LOG(LogFicsitTD, Log, TEXT("Metrik Welle %d Start: Q %.2f (EHP %.0f, LP %.0f, K %.0f DPS aus %d Tuermen, Referenz %.0f s), %d Gegner, %d Elite, EP ungenutzt %d"),
		mWelle, mMessQ, mMessEHP, mMessLP, mMessK, mMessTuerme, Referenz, mWellenGroesse, mElites, mMessEP);
}

int32 UTDWaveSubsystem::FrontVon(const AActor* Gegner) const
{
	if (!Gegner)
	{
		return -1;
	}
	const int32* F = mFrontVon.Find(TWeakObjectPtr<AActor>(const_cast<AActor*>(Gegner)));
	return F ? *F : -1;
}

void UTDWaveSubsystem::MeldeKernSchadenFront(const AActor* Wer, float Schaden)
{
	const int32 F = FrontVon(Wer);
	if (F >= 0 && F < 4)
	{
		mMessFrontKern[F] += Schaden;
		mMessFrontAmKern[F].Add(FObjectKey(Wer));
	}
}

void UTDWaveSubsystem::MeldeMetrik(float Anteil)
{
	const ATDDefenseCore* Kern = mKern.Get();
	if (!Kern || !mMessGueltig)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Metrik Welle %d: keine Startwerte (Welle nach dem Laden fortgesetzt)"), mWelle);
		return;
	}
	mMessGueltig = false;
	float Schaden = 0.f, Overkill = 0.f, Uptime = 0.f, Hungrig = 0.f, OhneStrom = 0.f;
	int32 Tuerme = 0, Neben = 0, Treffer = 0;
	for (TActorIterator<ATDTurretBase> It(GetWorld()); It; ++It)
	{
		const ATDTurretBase::FBilanz& B = It->GetBilanz();
		Schaden += B.Schaden;
		Overkill += B.Overkill;
		Treffer += B.Treffer;
		Neben += B.Nebentreffer;
		Hungrig += B.ZeitHungrig;
		OhneStrom += B.ZeitOhneStrom;
		Uptime += B.Messzeit > 0.f ? B.ZeitMitZiel / B.Messzeit : 0.f;
		++Tuerme;
	}
	const float Auslastung = mMessK > 0.f && mWellenZeit > 0.f ? Schaden / (mMessK * mWellenZeit) : 0.f;
	// 17.12.2026 (Konzept Balance ohne Dauertest): im Messlauf bleibt der Kern ueber 1 LP stehen, der Verlust ist dann der gezaehlte
	// Schaden nach dem Schild (auch der Teil, der ihn haette fallen lassen). Sonst wie bisher die Lebensdifferenz der Welle.
	const bool bMesslauf = TDBalance::Wert(TEXT("Test.KernMesslauf"), 0.f) > 0.f;
	const float Verlust = 100.f * (bMesslauf ? Kern->mMessSchadenNachSchild : FMath::Max(0.f, mMessKernStart - Kern->GetTDHealth())) / FMath::Max(Kern->GetTDMaxHealth(), 1.f);
	if (bMesslauf)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Messlauf Welle %d: Kernschaden nach Schild %.0f LP (%.1f %%), Kern %.0f %%, rechnerisch gefallen %s"),
			mWelle, Kern->mMessSchadenNachSchild, Verlust, Anteil,
			Kern->mMessFallWelle > 0 ? *FString::Printf(TEXT("in Welle %d"), Kern->mMessFallWelle) : TEXT("nein"));
	}
	const float Naechste = mMessNaechste < BIG_NUMBER ? mMessNaechste / 100.f : -1.f;
	const float UptimeMittel = Tuerme ? 100.f * Uptime / Tuerme : 0.f;
	const float OverkillAnteil = Schaden > 0.f ? 100.f * Overkill / Schaden : 0.f;
	const float NebenAnteil = Treffer ? 100.f * Neben / Treffer : 0.f;
	const FTDBildWerte Bild = BildWerte();
	mBildMessung = false;
	MeldeZeitleiste(FString::Printf(TEXT("Welle %d"), mWelle));
	UE_LOG(LogFicsitTD, Log, TEXT("Leistung Welle %d: %d Bilder, Bildzeit Mittel %.1f ms, 95 %% unter %.1f ms, max %.1f ms, %d Bilder ueber 50 ms; eigener Code je Bild: Gegnerhirn %.2f ms, Tuerme %.2f ms; max %d Gegner gleichzeitig, %d Tode; Treffer (Spiel) %.2f ms, Geschosse %.2f ms (%d Stueck); Engine je Bild: Spiel-Thread %.1f ms (max %.0f), Render-Thread %.1f ms (max %.0f), Grafikkarte %.1f ms (max %.0f)"),
		mWelle, Bild.Bilder, Bild.Mittel, Bild.P95, Bild.Max, Bild.Ruckler, Bild.HirnMs, Bild.TurmMs, Bild.MaxLebend, Bild.Tote, Bild.SchadenMs, Bild.GeschossMs, Bild.Geschosse,
		Bild.SpielMs, Bild.SpielMax, Bild.RenderMs, Bild.RenderMax, Bild.GpuMs, Bild.GpuMax);
	UE_LOG(LogFicsitTD, Log, TEXT("Metrik Welle %d: Q %.2f, Dauer %.0f s, Kernverlust %.1f %% (Kern %.0f %%), knappste Annaeherung %.1f m, Auslastung %.0f %%, ")
		TEXT("Schaden %.0f (Overkill %.0f %%, Nebenziele %.0f %%), Uptime %.0f %% (Mittel %d Tuerme), Munitionsmangel mit Ziel %.0f s, ohne Strom %.0f s (Turm-Sekunden), EP ungenutzt zu Beginn %d"),
		mWelle, mMessQ, mWellenZeit, Verlust, Anteil, Naechste, 100.f * Auslastung, Schaden, OverkillAnteil, NebenAnteil, UptimeMittel, Tuerme, Hungrig, OhneStrom, mMessEP);
	// 24.11.2026 (Simulator: Verlust je Gegnerart eichen): wer den Kern wie stark getroffen hat
	{
		TArray<FString> Teile;
		for (const TPair<FString, ATDDefenseCore::FTDKernTreffer>& P : Kern->mMessTreffer)
		{
			Teile.Add(FString::Printf(TEXT("%s %.0f LP von %d Gegnern (%d Treffer)"), *P.Key, P.Value.Schaden, P.Value.Angreifer.Num(), P.Value.Treffer));
		}
		UE_LOG(LogFicsitTD, Log, TEXT("Kernschaden Welle %d: %s"), mWelle, Teile.Num() ? *FString::Join(Teile, TEXT(", ")) : TEXT("keiner"));
	}
	// 16.12.2026 (Marius: zweite Front messen): Gegner, Durchbrueche und Turmschaden je Front, dazu je Turm (Platz relativ zum Kern)
	{
		const int32 Aktiv = FMath::Clamp(AktiveFrontenFuer(mWelle), 1, 4);
		float TurmFront[4] = { 0.f, 0.f, 0.f, 0.f };
		TArray<FString> JeTurm;
		const FVector Mitte = Kern->GetActorLocation();
		for (TActorIterator<ATDTurretBase> It(GetWorld()); It; ++It)
		{
			const ATDTurretBase::FBilanz& TB = It->GetBilanz();
			FString Werte;
			for (int32 f = 0; f < Aktiv; ++f)
			{
				TurmFront[f] += TB.SchadenFront[f];
				Werte += FString::Printf(TEXT("%s%.0f"), f ? TEXT("/") : TEXT(""), TB.SchadenFront[f]);
			}
			const FVector R = (It->GetActorLocation() - Mitte) / 100.f;
			JeTurm.Add(FString::Printf(TEXT("%s L%d (%.0f, %.0f) %s"), *It->GetTurmName(), It->GetLevel(), R.X, R.Y, *Werte));
		}
		TArray<FString> JeFront;
		for (int32 f = 0; f < Aktiv; ++f)
		{
			const FString Richtung = mFronten.IsValidIndex(f) ? Himmelsrichtung(mFronten[f].Winkel) : FString(TEXT("?"));
			JeFront.Add(FString::Printf(TEXT("Front %d %s: %d Gegner, %d am Kern, Kernschaden %.0f LP, Turmschaden %.0f"),
				f + 1, *Richtung, mMessFrontGespawnt[f], mMessFrontAmKern[f].Num(), mMessFrontKern[f], TurmFront[f]));
		}
		UE_LOG(LogFicsitTD, Log, TEXT("Fronten Welle %d: %s"), mWelle, *FString::Join(JeFront, TEXT(" | ")));
		UE_LOG(LogFicsitTD, Log, TEXT("Turmschaden je Front Welle %d: %s"), mWelle, JeTurm.Num() ? *FString::Join(JeTurm, TEXT("; ")) : TEXT("keine Tuerme"));
	}

	// 0.9.6 P0: Spielerschaden der Welle und sein Anteil am gesamten Wellenschaden
	float SpielerSchaden = 0.f;
	int32 SpielerAbschuesse = 0;
	int32 SpielerAssists = 0;
	float MarkBonus = 0.f;
	if (const UTDPionier* Pionier = UTDPionier::Get(this))
	{
		SpielerSchaden = Pionier->GetWellenBilanz().Schaden;
		SpielerAbschuesse = Pionier->GetWellenBilanz().Abschuesse;
		SpielerAssists = Pionier->GetWellenBilanz().Assists;
		MarkBonus = Pionier->GetWellenBilanz().MarkBonus;
	}
	const float SpielerAnteil = 100.f * SpielerSchaden / FMath::Max(SpielerSchaden + Schaden, 1.f);
	UE_LOG(LogFicsitTD, Log, TEXT("Pionier Welle %d: Spielerschaden %.0f (%.1f %% des Wellenschadens), %d Abschuesse, %d Assists, Markierungsbonus der Tuerme %.0f"),
		mWelle, SpielerSchaden, SpielerAnteil, SpielerAbschuesse, SpielerAssists, MarkBonus);

	// CSV fuer die Auswertung ausserhalb des Spiels (Simulator, Tabellen)
	const FString Datei = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("FicsitTD"), TEXT("Metriken.csv"));
	FString Zeile;
	// 0.9.6/0.9.7: alte Datei ohne die neuesten Spielerspalten beiseitelegen, sonst passen Kopf und Zeilen nicht zusammen
	FString Alt;
	if (IFileManager::Get().FileExists(*Datei) && FFileHelper::LoadFileToString(Alt, *Datei) && !Alt.Left(900).Contains(TEXT("FabrikTakt_Anteil")))
	{
		// 17.11. (P12): neue Spalten - alte Datei beiseitelegen
		IFileManager::Get().Move(*FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("FicsitTD"), TEXT("Metriken_vor1117.csv")), *Datei, true);
	}
	float TaktSumme = 0.f;
	int32 TaktTuerme = 0, Stueck = 0;
	for (TActorIterator<ATDTurretBase> It(GetWorld()); It; ++It)
	{
		TaktSumme += It->FabrikTaktAnteil();
		++TaktTuerme;
		Stueck += It->MunitionStueck();
	}
	mLetztesWellenEnde = GetWorld()->GetTimeSeconds();
	if (!IFileManager::Get().FileExists(*Datei))
	{
		Zeile = TEXT("Zeit;Stufe;Welle;Gegner;Elite;LP;EHP;K_DPS;Tuerme;Q;Dauer_s;Kernverlust_Proz;Kern_Proz;Naechste_m;Auslastung_Proz;Schaden;Overkill_Proz;Nebenziele_Proz;Uptime_Proz;Hungrig_s;OhneStrom_s;EP_ungenutzt;Bild_ms;Bild_p95_ms;Bild_max_ms;Ruckler_50ms;Hirn_ms;Turm_ms;Lebend_max;Spieler_Schaden;Spieler_Anteil_Proz;Spieler_Assists;Spieler_Markbonus;Plan;Lauf;Zeitraffer;FabrikTakt_Anteil;Munition_Stueck;Pause_s\n");
	}
	Zeile += FString::Printf(TEXT("%s;%d;%d;%d;%d;%.0f;%.0f;%.1f;%d;%.3f;%.1f;%.2f;%.1f;%.1f;%.1f;%.0f;%.1f;%.1f;%.1f;%.1f;%.1f;%d;%.2f;%.2f;%.1f;%d;%.3f;%.3f;%d;%.0f;%.1f;%d;%.0f;%s;%d;%.2f;%.3f;%d;%.0f\n"),
		*FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S")), mStufe, mWelle, mWellenGroesse, mElites, mMessLP, mMessEHP, mMessK, mMessTuerme, mMessQ,
		mWellenZeit, Verlust, Anteil, Naechste, 100.f * Auslastung, Schaden, OverkillAnteil, NebenAnteil, UptimeMittel, Hungrig, OhneStrom, mMessEP,
		Bild.Mittel, Bild.P95, Bild.Max, Bild.Ruckler, Bild.HirnMs, Bild.TurmMs, Bild.MaxLebend, SpielerSchaden, SpielerAnteil, SpielerAssists, MarkBonus,
		GTestPlan.IsEmpty() ? TEXT("-") : *GTestPlan, GTestLauf, UGameplayStatics::GetGlobalTimeDilation(GetWorld()),
		TaktTuerme > 0 ? TaktSumme / TaktTuerme : 1.f, Stueck, mMessPause);
	FFileHelper::SaveStringToFile(Zeile, *Datei, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
}

void UTDWaveSubsystem::LaufTick(float DeltaTime)
{
	// 26.11. (Fund A): Ladequelle am Kern, solange die Kern-Verteidigung laeuft - auch das Abmelden nach dem Ende
	PflegeKernLadequelle(DeltaTime);
	if (mLauf == ETDLauf::Aus)
	{
		return;
	}
	if (!mKern.IsValid())
	{
		StoppeLauf(TD_ZWEI(TDT(TEXT("Kern-Verteidigung beendet: der Abwehrkern wurde abgebaut."), TEXT("Core defense ended: the Defense Core was dismantled."))));
		return;
	}
	// 0.13 N1: nach einem Bau-Ereignis die Sperrflaechen nachziehen (auch in der Welle: Endlos und Bohrung erlauben Bauen)
	if (mBauSperrenUhr > 0.f)
	{
		mBauSperrenUhr -= DeltaTime;
		if (mBauSperrenUhr <= 0.f)
		{
			SperreBautenUm(mKern->GetActorLocation());
		}
	}
	// 0.13 K4: Lebensadern fuer die Wegpruefung beim Bauen (eine Richtung je Bild)
	PflegeLebensadern(DeltaTime);
	// 23.11. (Gegencheck 0.13 F4): einmalige Pruefung nach dem Laden
	if (mZugangLadeUhr >= 0.f && mLauf == ETDLauf::Aufbau && TDBalance::Wert(TEXT("KernZugang.Aktiv"), 1.f) > 0.f)
	{
		mZugangLadeUhr -= DeltaTime;
		if (mZugangLadeUhr < 0.f)
		{
			const FTDKernZugang& Z = PruefeKernZugang(true);
			if (Z.Zustand == ETDKernZugang::NetzNichtBereit && ++mZugangLadeVersuche < 6)
			{
				mZugangLadeUhr = 5.f;   // Netz noch im Umbau: spaeter noch einmal
			}
			else
			{
				mZugangLadeGeprueft = true;
				UE_LOG(LogFicsitTD, Log, TEXT("Kern-Zugang nach dem Laden: %s (Sperre %s, %s)"), KernZugangName(Z.Zustand), Z.Sperre.IsEmpty() ? TEXT("-") : *Z.Sperre, *Z.SperreKlasse);
				if (Z.IstGesperrt() && Z.bBau)
				{
					TDNetz::Melde(TDNetz::EArt::Abriegelung);
					Ansage(TD_ZWEI(KernZugangText(Z)));
					MarkiereSperrstelle(true);
				}
			}
		}
	}
	// 0.13: Ring "instabiler Boden" als Leuchtsignale im Baumodus, Lueckensignale ausblenden
	PflegeRingSignale(DeltaTime);
	// Sperrflaechen abgerissener Bauten alle 3 s entfernen (sonst laufen Gegner um einen Bau herum, der nicht mehr steht)
	mBauRaeumUhr -= DeltaTime;
	if (mBauRaeumUhr <= 0.f)
	{
		mBauRaeumUhr = 3.f;
		RaeumeBauSperren(false);
	}
	if (mLauf == ETDLauf::Aufbau)
	{
		// Gegnerklassen der naechsten Welle einmal vorladen (Test 0.31: erster Spawn einer Art ruckelte durch Nachladen)
		if (mVorgeladenFuer != mWelle + 1)
		{
			mVorgeladenFuer = mWelle + 1;
			mAufbauUhr = 0.f;
			mFruehNochmalAb = 0.f;
			mKlippenNachproben = 0;
			// 0.13 N1: Maschinen und Tuerme als Sperrflaeche ins Gegnernetz (auch nach dem Laden, die Kaesten werden nicht gespeichert)
			VerbindeBauSperren();
			SperreBautenUm(mKern->GetActorLocation());
			// 23.11. (Gegencheck 0.13 F4): Riegelt ein Bestand (alter Spielstand) den Kern ab, erfaehrt der Spieler es jetzt beim Laden,
			// nicht erst beim Wellenstart. Erst nach dem Netzumbau fuer die Sperrflaechen pruefen.
			if (!mZugangLadeGeprueft && mZugangLadeUhr < 0.f)
			{
				mZugangLadeUhr = TDBalance::Wert(TEXT("KernZugang.LadePruefungNach"), 15.f);
				mZugangLadeVersuche = 0;
			}
			PlaneWelle(mWelle + 1);
			// 0.12-dev (Marius 16.11.): ADA meldet neue Gegnerarten und Bosse der naechsten Welle zu Beginn der Bauphase
			TDAda::VorWelle(this, mKern.Get(), mWelle + 1, mPlan);
			// 24.11.2026 (Marius: Option D): Hinweis, sobald ein Hog der naechsten Welle zwei Bolzen braucht (nur Einsatz, Overkill-Schwelle)
			if (!mEndlos && !mBohrung)
			{
				static const TCHAR* HogPfad = TEXT("/Game/FactoryGame/Character/Creature/Enemy/Hog/Char_Hog.Char_Hog_C");
				const UClass* Hog = LoadClass<AFGCreature>(nullptr, HogPfad);
				const AFGCreature* Vorlage = Hog ? Cast<AFGCreature>(Hog->GetDefaultObject()) : nullptr;
				const UFGHealthComponent* Leben = Vorlage ? Vorlage->GetHealthComponent() : nullptr;
				if (Leben)
				{
					TDAda::PruefeBolzenSchwelle(this, mKern.Get(), Leben->GetMaxHealth() * LPFaktorFuer(mWelle + 1));
				}
			}
			const double Start = FPlatformTime::Seconds();
			int32 Neu = 0;
			for (const FTDKatalogEintrag& E : KernKatalog)
			{
				if (AbWelleVon(E) <= mWelle + 1)
				{
					UClass* K = LoadClass<AFGCreature>(nullptr, E.Pfad);
					if (K && !mVorgeladen.Contains(K))
					{
						mVorgeladen.Add(K);
						++Neu;
					}
				}
			}
			if ((mWelle + 1) % 10 == 0)
			{
				UClass* K = LoadClass<AFGCreature>(nullptr, KernPhasen[((mWelle + 1) / 10 - 1) % KernPhasenAnzahl].BossPfad);
				if (K && !mVorgeladen.Contains(K))
				{
					mVorgeladen.Add(K);
					++Neu;
				}
			}
			if (Neu > 0)
			{
				UE_LOG(LogFicsitTD, Log, TEXT("Vorgeladen fuer Welle %d: %d neue Gegnerklassen in %.0f ms"), mWelle + 1, Neu, (FPlatformTime::Seconds() - Start) * 1000.0);
			}
		}
		const float Vorher = mCountdown;
		mCountdown -= mManuell ? 0.f : DeltaTime;   // Einsatz: Countdown steht, /td kern weiter setzt ihn auf 0
		// 23.11. (BautenP1, Gegencheck: im Einsatz lief die Klippenprobe erst beim Druck auf "Welle starten" - die Wege verschoben sich
		// danach, was nach der Wegvorschau gebaut war, lag neben dem Weg): mit Gegner.FrontPruefungAufbau s nach Beginn der Bauphase
		// Fronten abgleichen und Klippen proben, damit Vorschau und Marker den Weg der Welle zeigen. Beim Start prueft es noch einmal.
		mAufbauUhr += DeltaTime;
		const float FruehNach = TDBalance::Wert(TEXT("Gegner.FrontPruefungAufbau"), 5.f);   // 23.11. abends Marius: an
		const bool bFrueh = FruehNach > 0.f && mAufbauUhr >= FruehNach && !mBohrung;
		const bool bVorStart = mCountdown <= TDBalance::Wert(TEXT("Gegner.FrontPruefungVorStart"), 20.f);
		// 16.11. (W06: Klippenprobe und Wellenstart im selben Frame - ein Hog fuhr sich fest, bevor das Netz die Sperre kannte):
		// Frontpruefung schon 20 s vor dem Start, damit der Netzumbau vor der Welle fertig ist
		// 18.11. (P12-E5): vor der ersten Welle die Fronten abgleichen - alle 2 s neu suchen, bis zwei Suchen dieselben Fronten liefern
		// (hoechstens Gegner.FrontenWarteMax s). Erst dann Klippenprobe und Start; sonst haengt die Wahl am Stand des Netzes.
		if (!mFrontenStabil && !mBohrung && mWelle == 0 && (bVorStart || bFrueh))
		{
			if (mFrontenWarte < TDBalance::Wert(TEXT("Gegner.FrontenWarteMax"), 30.f))
			{
				mFrontenWarte += DeltaTime;
				mFrontenSuchUhr -= DeltaTime;
				if (mFrontenSuchUhr <= 0.f)
				{
					mFrontenSuchUhr = 2.f;
					const FString Alt = FrontenSignatur();
					if (const ATDDefenseCore* K = mKern.Get())
					{
						SucheFronten(K->GetActorLocation());
					}
					const FString Neu = FrontenSignatur();
					if (mGueltigeRichtungen > 0 && Alt == Neu)
					{
						mFrontenStabil = true;
						UE_LOG(LogFicsitTD, Log, TEXT("Fronten-Abgleich: stabil nach %.1f s (%s)"), mFrontenWarte, *Neu);
						SpeichereLauf();
						MarkiereFronten();
					}
					else
					{
						UE_LOG(LogFicsitTD, Log, TEXT("Fronten-Abgleich nach %.1f s: %s -> %s"), mFrontenWarte, *Alt, *Neu);
					}
				}
			}
			else
			{
				mFrontenStabil = true;
				UE_LOG(LogFicsitTD, Warning, TEXT("Fronten-Abgleich: nach %.0f s nicht stabil, Welle 1 startet mit %s"), mFrontenWarte, *FrontenSignatur());
				TDNetz::Melde(TDNetz::EArt::FrontenUngeprueft);
			}
			if (!mFrontenStabil && mCountdown <= 0.f)
			{
				mCountdown = 0.f;
				return;
			}
		}
		if (bFrueh && mFrontenStabil && mFrontCheckFruehWelle != mWelle + 1 && !bVorStart && mAufbauUhr >= mFruehNochmalAb)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Frontpruefung fuer Welle %d in der Bauphase (nach %.0f s)"), mWelle + 1, mAufbauUhr);
			PruefeFrontenVorWelle(mWelle + 1);
			// 26.11. (Testfenster 4, Pionier-P2: 5 s nach dem Laden war das Netz im Umbau, die Pruefung fand keinen Weg und kam in
			// dieser Bauphase nicht wieder - Klippenprobe und Sperren liefen erst beim Wellenstart): ohne Netz alle FruehNach s neu
			// versuchen, hoechstens Gegner.FrontPruefungAufbauMax s lang
			if (mFrontPruefungOhneNetz && mAufbauUhr < TDBalance::Wert(TEXT("Gegner.FrontPruefungAufbauMax"), 120.f))
			{
				mFruehNochmalAb = mAufbauUhr + FruehNach;
				UE_LOG(LogFicsitTD, Log, TEXT("Frontpruefung fuer Welle %d: Netz noch im Umbau, naechster Versuch in %.0f s"), mWelle + 1, FruehNach);
			}
			else
			{
				mFrontCheckFruehWelle = mWelle + 1;
				// 02.12.2026 (Marius, Entscheidung 6): mit der fruehen Frontpruefung auch die Strombilanz fuer die naechste Welle
				PruefeStrombilanz(TEXT("Bauphase"));
			}
			MarkiereFronten();
		}
		if ((mFrontenStabil || mBohrung) && mFrontCheckWelle != mWelle + 1 && bVorStart)
		{
			mFrontCheckWelle = mWelle + 1;
			PruefeFrontenVorWelle(mWelle + 1);
		}
		if (FMath::FloorToInt(Vorher / 10.f) != FMath::FloorToInt(mCountdown / 10.f))
		{
			SpeichereLauf();   // alle 10 s reicht fuer den Spielstand
		}
		for (const float Marke : { 600.f, 300.f, 120.f, 60.f, 30.f, 10.f })
		{
			if (mEndlos && Marke != 60.f && Marke != 10.f)
			{
				continue;
			}
			if (Vorher > Marke && mCountdown <= Marke)
			{
				Ansage(TD_ZWEI(Marke >= 120.f ? TDF(TEXT("Welle %d in %.0f Minuten."), TEXT("Wave %d in %.0f minutes."), mWelle + 1, Marke / 60.f)
					: TDF(TEXT("Welle %d in %.0f Sekunden."), TEXT("Wave %d in %.0f seconds."), mWelle + 1, Marke)));
				if (Marke == 60.f)
				{
					PruefeVersorgung();
				}
			}
		}
		// 26.11. (Fund A): erst starten, wenn die Umgebung des Kerns geladen ist und die Fronten darauf gemessen sind
		if (mCountdown <= 0.f && HalteStartFuerKernWelt(DeltaTime))
		{
			return;
		}
		// 18.11.: ohne gepruefte Fronten nicht starten - alle 2 s neu suchen, hoechstens Gegner.FrontenWarteMax s (Standard 30)
		if (mCountdown <= 0.f && mGueltigeRichtungen == 0 && !mBohrung && mFrontenWarteFertig != mWelle + 1 && mFrontenWarte < TDBalance::Wert(TEXT("Gegner.FrontenWarteMax"), 30.f))
		{
			if (mFrontenWarte <= 0.f)
			{
				UE_LOG(LogFicsitTD, Log, TEXT("Wellenstart %d wartet auf gepruefte Fronten (0 von 16, Netz nicht fertig)"), mWelle + 1);
			}
			mFrontenWarte += DeltaTime;
			mFrontenSuchUhr -= DeltaTime;
			if (mFrontenSuchUhr <= 0.f)
			{
				mFrontenSuchUhr = 2.f;
				mFrontCheckWelle = mWelle + 1;
				PruefeFrontenVorWelle(mWelle + 1);
			}
			mCountdown = 0.f;
			return;
		}
		if (mCountdown <= 0.f && mFrontenWarte > 0.f)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Wellenstart %d nach %.1f s Warten auf gepruefte Fronten (%d Richtungen)"), mWelle + 1, mFrontenWarte, mGueltigeRichtungen);
			mFrontenWarte = 0.f;
			mFrontenWarteFertig = mWelle + 1;   // 30.11. (F3): fuer diese Welle nicht noch einmal
			mFrontenSuchUhr = 0.f;
		}
		if (mCountdown <= 0.f && mKlippenOffen > 0 && mKlippenWarteFertig != mWelle + 1 && mKlippenWarte < TDBalance::Wert(TEXT("Gegner.KlippenWarteMax"), 20.f))
		{
			// Sperre noch nicht im Netz: Start halten, bis der Umbau bestaetigt ist (hoechstens Gegner.KlippenWarteMax)
			if (mKlippenWarte <= 0.f)
			{
				++mStartGewartet;
				UE_LOG(LogFicsitTD, Log, TEXT("Wellenstart %d wartet auf den Netzumbau nach %d Klippensperre(n) (%d. Mal)"), mWelle + 1, mKlippenOffen, mStartGewartet);
			}
			mKlippenWarte += DeltaTime;
			mCountdown = 0.f;
			return;
		}
		if (mCountdown <= 0.f && mKlippenWarte > 0.f)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Wellenstart %d nach %.1f s Warten auf den Netzumbau (offen %d)"), mWelle + 1, mKlippenWarte, mKlippenOffen);
			mKlippenWarte = 0.f;
			mKlippenWarteFertig = mWelle + 1;   // 30.11. (F3)
		}
		// 0.13 K1 (Fahrplan-0.13, Marius 21.11.): riegelt ein Bau den Kern ab, startet die Welle nicht - Einsatz, Endlos und zwischen
		// Bohrwellen. Sperrstelle auf Karte und im Chat, alle KernZugang.Wiederholung s erneut. Nichts wird abgerissen.
		if (mCountdown <= 0.f && HalteStartFuerKernZugang(DeltaTime))
		{
			return;
		}
		if (mCountdown <= 0.f)
		{
			// 0.9.6 (Gesamtreview 12.11.): im Einsatz (manuell) lief der Versorgungs-Check nie - er hing an der 60-s-Marke des Countdowns
			if (mManuell)
			{
				PruefeVersorgung();
			}
			SpeichereLauf();
			// 01.12. L15: der Stand zum Wellenstart steht fuer "Welle laeuft" (Countdown <= 0, Laden wiederholt sie) - die Untergrenze 1 s
			// aus SpeichereLauf gilt nur fuer einen gehaltenen Start, nicht hier
			if (ATDDefenseCore* K = mKern.Get())
			{
				K->mLaufCountdown = mCountdown;
			}
			// 16.11. (Nachpruefung N3, Marius): im Endlos-Modus keine Spielstaende je Welle - sonst liesse sich jede Welle
			// (auch nach Kernverlust) ueber das Lademenue wiederholen, und es entstanden Hunderte Staende
			// 17.11. (P16/A10): auch die Bohrung ohne Staende je Welle (Abbrechen ist straffrei); Name je Sitzung
			UTDLaufProtokoll* Lauf = (mEndlos || mBohrung) ? nullptr : UTDLaufProtokoll::Get(this);
			if (Lauf)
			{
				// A9: der Stand sagt selbst, welche Welle er wiederholt
				if (ATDDefenseCore* K = mKern.Get())
				{
					K->mLaufWiederholWelle = mWelle + 1;
				}
				Lauf->SpeichereSpielstand(UTDLaufProtokoll::StandName(this, mWelle + 1, true));
			}
			++mWelle;
			mLauf = ETDLauf::Welle;
			mCountdown = 0.f;
			mKillsBeiStart.Reset();
			for (TActorIterator<ATDTurretBase> It(GetWorld()); It; ++It)
			{
				mKillsBeiStart.Add(*It, It->GetKills());
				It->StarteBilanz();
			}
			// Einsatz: zu Beginn jeder Welle alle Verteidigungsanlagen auf 100 % (kein Reparieren waehrend der Welle)
			if (UTDEinsatzSubsystem* Einsatz = GetWorld()->GetSubsystem<UTDEinsatzSubsystem>())
			{
				Einsatz->HeileVerteidigung();
			}
			// 16.11. (Nachpruefung F7): Kern-Schild auch in der Bohrung (dort ist der Einsatz-Kern leer)
			if (mBohrung)
			{
				if (ATDDefenseCore* BohrKern = mKern.Get())
				{
					BohrKern->LadeSchild();
				}
			}
			SpawneKernWelle(mWelle);
			MesseWellenStart();
			MeldeLebensaderKosten();   // 22.11. (H4): Kosten der Wegpruefung in der Bauphase
			SpeichereLauf();
		}
		return;
	}
	// Welle: vorbei, wenn alle Kern-Gegner tot sind
	mWellenZeit += DeltaTime;
	int32 Lebend = 0;
	const FVector KernOrt = mKern->GetActorLocation();
	for (int32 i = 0; i < mGegner.Num(); ++i)
	{
		FTDWellenGegner& G = mGegner[i];
		if (G.bKern && G.Kreatur.IsValid() && G.Kreatur->IsAliveAndWell())
		{
			++Lebend;
			const float Abstand = FVector::Dist2D(G.Kreatur->GetActorLocation(), KernOrt);
			mMessNaechste = FMath::Min(mMessNaechste, Abstand);
			PruefeNachzuegler(G, Abstand, DeltaTime);
		}
	}
	// 06.12. (K8): Gegner neben dem Kartenweg, Stichprobe alle 2 s
	mKartenGegnerUhr -= DeltaTime;
	if (mKartenGegnerUhr <= 0.f)
	{
		mKartenGegnerUhr = 2.f;
		if (AufKarte())
		{
			PruefeKartenGegner();
		}
	}
	// 23.11. (Flieger): Flieger zaehlen zur Welle (25.11.: Voegel und Mantas statt Krabben)
	const int32 FliegerLebend = PflegeFlieger();
	// T5: Nachschub - alle NachschubTakt s bis zu NachschubPaket Gegner, solange weniger als MaxGleichzeitig leben
	if (mNachschubIndex < mNachschub.Num())
	{
		mNachschubTakt -= DeltaTime;
		if (mNachschubTakt <= 0.f)
		{
			mNachschubTakt = TDBalance::Wert(TEXT("Wellen.NachschubTakt"), 0.25f);
			int32 Paket = TDBalance::Ganz(TEXT("Wellen.NachschubPaket"), 5);
			if (mEndlos)
			{
				// 0.11 (Gegencheck 15.11., Marius: Strom statt Klumpen): 2 je Sekunde; grosse Wellen schneller, damit der Nachschub
				// spaetestens nach Endlos.StromAnteil des Abstands draussen ist
				mNachschubTakt = FMath::Max(0.1f, TDBalance::Wert(TEXT("Endlos.NachschubTakt"), 1.f));
				const float Fenster = FMath::Max(10.f, EndlosAbstand(mWelle) * TDBalance::Wert(TEXT("Endlos.StromAnteil"), 0.5f));
				Paket = FMath::Max(TDBalance::Ganz(TEXT("Endlos.NachschubPaket"), 2), FMath::CeilToInt(mNachschub.Num() * mNachschubTakt / Fenster));
			}
			const int32 Gleichzeitig = TDBalance::Ganz(TEXT("Wellen.MaxGleichzeitig"), TDBalance::Ganz(TEXT("Wellen.MaxGegner"), KernMaxGegner));
			int32 Frei = FMath::Min(Gleichzeitig - Lebend, Paket);
			while (Frei-- > 0 && mNachschubIndex < mNachschub.Num())
			{
				const FTDNachschub& N = mNachschub[mNachschubIndex];
				const int32 F = mNachschubOrte.IsValidIndex(N.Front) ? N.Front : 0;
				if (mNachschubOrte.IsValidIndex(F))
				{
					// 03.12. (V1): ist am Start kein Platz frei, wartet der vorderste Nachschub (und alle hinter ihm) einen Takt;
					// nach Wellen.SpawnWarteMax s kommt er trotzdem (gezaehlt als Hilfe "Spawn im Gedraenge", Ziel 0)
					bool bKeinPlatz = false;
					const bool bErzwingen = mSpawnWartet >= TDBalance::Wert(TEXT("Wellen.SpawnWarteMax"), 10.f);
					mSpawnFront = F;   // 16.12.2026: Front fuer die Messung je Front (SpawneGruppe merkt sie je Gegner)
					SpawneGruppe(N.Klasse, 1, mNachschubMitte, mNachschubOrte[F], N.LP, N.bElite ? 1 : 0, N.bBoss,
						mNachschubWege.IsValidIndex(F) ? &mNachschubWege[F] : nullptr, &bKeinPlatz, bErzwingen);
					mSpawnFront = -1;
					if (bKeinPlatz)
					{
						mSpawnWartet += mNachschubTakt;
						mSpawnLaengste = FMath::Max(mSpawnLaengste, mSpawnWartet);
						++mSpawnGewartet;
						break;
					}
					mSpawnWartet = 0.f;
				}
				++mNachschubIndex;
			}
		}
		// 16.11. (Nachpruefung N1): im Endlos-Modus laeuft die Uhr auch, solange Nachschub aussteht - sonst hielten
		// MaxGleichzeitig lebende Gegner die naechste Welle auf
		if (!mEndlos || mWellenZeit < EndlosAbstand(mWelle))
		{
			return;
		}
	}
	bool bUeberlauf = false;
	if (Lebend > 0 || FliegerLebend > 0 || mNachschubIndex < mNachschub.Num())
	{
		// 0.11 (Gegencheck F3, Marius 15.11.): im Endlos-Modus zaehlt der Abstand ab Wellenbeginn - laeuft er ab, kommt die naechste
		// Welle obendrauf (die Reste bleiben im Feld). So haelt auch ein ueberlebender Nachzuegler die Uhr nicht an.
		if (!mEndlos || mWellenZeit < EndlosAbstand(mWelle))
		{
			return;
		}
		bUeberlauf = true;
		UE_LOG(LogFicsitTD, Log, TEXT("Endlos: Welle %d nach %.0f s nicht abgewehrt (%d Gegner uebrig) - naechste Welle kommt obendrauf"), mWelle, mWellenZeit, Lebend);
	}
	const ATDDefenseCore* Kern = mKern.Get();
	const float Anteil = 100.f * Kern->GetTDHealth() / FMath::Max(Kern->GetTDMaxHealth(), 1.f);
	// 03.12. (V1): Spawnabstand der Welle - Pruefgrundlage fuer Fels-S8 Nordwest und die Gegenprobe (Wellen.SpawnLuecke 0)
	UE_LOG(LogFicsitTD, Log, TEXT("Spawnabstand Welle %d: %d Punkte im Gedraenge verworfen, %d-mal gewartet (laengste Wartezeit %.1f s), %d im Gedraenge gespawnt (Luecke %.1f m)"),
		mWelle, mSpawnVerworfen, mSpawnGewartet, mSpawnLaengste, mSpawnGedraengt, TDBalance::Wert(TEXT("Wellen.SpawnLuecke"), 0.5f));
	EntferneWellenLeiste();
	mLetzterUeberlauf = bUeberlauf;
	WelleAusgewertet(Anteil);
	mLetzterUeberlauf = false;
	if (UTDEinsatzSubsystem* Einsatz = GetWorld()->GetSubsystem<UTDEinsatzSubsystem>())
	{
		Einsatz->WelleBeendet(mWelle, Anteil);
	}
	if (mBohrung)
	{
		BohrWelleBeendet(Anteil);
		if (mWelle >= mBohrEndWelle)
		{
			BohrungEnde(true, TD_ZWEI(TDF(TEXT("BOHRUNG GESCHAFFT (%s, Kern %.0f %%)"), TEXT("DRILLING COMPLETE (%s, Core %.0f %%)"), *BohrStufenName(mBohrStufe), Anteil)));
			return;
		}
	}
	if (mWellenGesamt > 0 && mWelle >= mWellenGesamt)
	{
		// 23.11. (Gegencheck Konzept D, Marius "Talente spuerbar"): auch die letzte Bosswelle (W50) bringt ihre Talentpunkte -
		// vorher kehrte der Sieg vor der Vergabe zurueck (fuer die Ueberstunden ab W51)
		if (!mEndlos && !mBohrung && mWelle % 10 == 0)
		{
			UTDPionier::BossGeschafft(this, mWelle);
		}
		mLauf = ETDLauf::Aus;
		SpeichereLauf();
		if (ATDDefenseCore* SiegKern = mKern.Get())
		{
			SiegKern->mLaufEnde = 1;
			SiegKern->mLaufEndWelle = mWelle;
		}
		MarkiereFronten();
		// 0.11 (Gegencheck Einsatz, Marius 16.11.): Abschlussbericht und Bestwert je Kernplatz und Stufe
		FTDZwei Wertung;
		if (UTDEinsatzSubsystem* Einsatz = GetWorld()->GetSubsystem<UTDEinsatzSubsystem>())
		{
			Wertung = Einsatz->WerteEinsatzAus(true, mWelle, Anteil);
		}
		Ansage(TD_ZWEI(TDF(TEXT("SIEG! Alle %d Wellen abgewehrt, Kern bei %.0f %%. %s Im Kern-Menü: Einsatz beenden."),
			TEXT("VICTORY! All %d waves repelled, Core at %.0f %%. %s In the Core menu: end the operation."), mWellenGesamt, Anteil, *Wertung.Jetzt())));
		return;
	}
	mLauf = ETDLauf::Aufbau;
	mCountdown = mZwischenCountdown;
	// 0.11 (Marius 15.11.): Endlos-Wellen - Abstand ab Wellenbeginn, schrumpft mit jeder Welle bis zum Minimum; nach dem Wellenende
	// mindestens Endlos.MinPause, beim Ueberlauf nur Endlos.UeberlaufPause. Nach einer Bosswelle lange Pause mit Bonuswahl.
	if (mEndlos)
	{
		mCountdown = bUeberlauf ? TDBalance::Wert(TEXT("Endlos.UeberlaufPause"), 5.f)
			: FMath::Max(TDBalance::Wert(TEXT("Endlos.MinPause"), 30.f), EndlosAbstand(mWelle) - mWellenZeit);
		// 16.11. (Nachpruefung N2): eine Bosswelle im Ueberlauf (Boss lebt noch) ist nicht geschafft - keine Pause, kein Bonus
		if (mWelle % 10 == 0 && !bUeberlauf)
		{
			mCountdown = FMath::Max(mCountdown, TDBalance::Wert(TEXT("Endlos.BossPause"), 300.f));
			if (UTDEinsatzSubsystem* Einsatz = GetWorld()->GetSubsystem<UTDEinsatzSubsystem>())
			{
				Einsatz->BieteEndlosBonusAn(mWelle);
			}
		}
		UE_LOG(LogFicsitTD, Log, TEXT("Endlos: Welle %d abgewehrt, naechste in %.0f s (Welle dauerte %.0f s, Abstand %.0f s%s)"), mWelle, mCountdown, mWellenZeit, EndlosAbstand(mWelle),
			bUeberlauf ? TEXT(", Ueberlauf") : TEXT(""));
	}
	else if (!mBohrung && mWellenGesamt > 0 && mWelle % 10 == 0 && TDBalance::Ganz(TEXT("Einsatz.Phasenabschluss"), 1) > 0)
	{
		// 0.11 (Gegencheck Einsatz, Marius 16.11.): fuenf Kapitel statt einer langen Strecke - Kurzbericht und Bonuswahl
		if (UTDEinsatzSubsystem* Einsatz = GetWorld()->GetSubsystem<UTDEinsatzSubsystem>())
		{
			Einsatz->Phasenabschluss(mWelle);
		}
	}
	if (ATDDefenseCore* K = mKern.Get())
	{
		K->mLaufWiederholWelle = 0;   // A9: gilt nur fuer den Stand vom Wellenstart
	}
	SpeichereLauf();
	if (UTDLaufProtokoll* Lauf = (mEndlos || mBohrung) ? nullptr : UTDLaufProtokoll::Get(this))   // 16.11. (N3), 17.11. (A10): nicht Endlos/Bohrung
	{
		Lauf->SpeichereSpielstand(UTDLaufProtokoll::StandName(this, mWelle, false));
	}
	// 17.11. (Chatflut): der Bauhinweis nur in den ersten drei Wellen, danach weiss man es
	if (!Sammelzeile() || mWelle <= 3)
	Ansage(TD_ZWEI(mManuell ? TDT(TEXT("Bauen, so lange du willst - nächste Welle am Kern (E) mit \"Welle starten\"."), TEXT("Build as long as you like - next wave at the Core (E) with \"Start wave\"."))
		: TDF(TEXT("Nächste Welle in %d:%02d min (sofort: am Kern \"Welle starten\")."), TEXT("Next wave in %d:%02d min (now: \"Start wave\" at the Core)."),
			FMath::FloorToInt(mCountdown / 60.f), FMath::FloorToInt(mCountdown) % 60)));
	const int32 Jetzt = AktiveFrontenFuer(mWelle);
	const int32 Danach = AktiveFrontenFuer(mWelle + 1);
	for (int32 i = Jetzt; i < Danach; ++i)
	{
		Ansage(TD_ZWEI(TDF(TEXT("ACHTUNG: Ab Welle %d greifen sie auch aus %s an! Die neue Front ist auf Karte und Kompass markiert."), TEXT("WARNING: From wave %d they also attack from %s! The new front is marked on map and compass."), mWelle + 1, *FrontName(i)) + NeueFrontErsterAngriff()));
	}
	if ((mWelle + 1) % 10 == 0)
	{
		Ansage(TD_ZWEI(mBohrung ? TDF(TEXT("WARNUNG: Welle %d ist ein BOSSKAMPF (%s). Verteidigung bündeln."), TEXT("WARNING: Wave %d is a BOSS FIGHT (%s). Concentrate your defense."), mWelle + 1,
			*PhasenBossName(((mWelle + 1) / 10 - 1) % KernPhasenAnzahl)) :
			TDF(TEXT("WARNUNG: Welle %d ist ein BOSSKAMPF (%s). Verteidigung bündeln - danach gibt es Extra-Coupons."), TEXT("WARNING: Wave %d is a BOSS FIGHT (%s). Concentrate your defense - extra Coupons afterwards."), mWelle + 1,
			*PhasenBossName(((mWelle + 1) / 10 - 1) % KernPhasenAnzahl))));
	}
	// Wellen-Progression: zur Mitte einer Phase die naechste Familie ankuendigen, damit man Fabrik und Forschung vorbereitet
	const int32 NaechstePhase = PhaseVon(mWelle + 1) + 1;
	if ((mWelle + 1) % 10 == 5 && NaechstePhase < KernPhasenAnzahl && (mWellenGesamt <= 0 || NaechstePhase * 10 < mWellenGesamt))
	{
		Ansage(TD_ZWEI(PhasenVorwarnung(NaechstePhase)));
	}
	MarkiereFronten();
}

void UTDWaveSubsystem::PruefeNachzuegler(FTDWellenGegner& G, float Abstand, float DeltaTime)
{
	// Test 0.56 W14: vier Gegner standen 3 min 250 m vor dem Kern (ohne Weg kein Versetzen im Hirn), die Welle endete nie
	// 0.84 (Nachweis0831: 363 Nachzuegler im W50-Lauf, fast alle langsame Spucker und Klippen-Hogs 140-190 m vor dem Kern): der
	// Fortschritt wurde als Luftlinie zum Kern gemessen. Die Frontwege machen Umwege (325 m Weg bei 250 m Abstand); wer laenger
	// als 25 s quer zum Kern laeuft, kam nicht naeher und wurde versetzt, obwohl er lief. Gemessen wird jetzt der Restweg auf
	// dem Weg des Hirns; nur ohne Weg die Luftlinie.
	const UTDGegnerHirn* WegHirn = UTDGegnerHirn::Von(G.Kreatur.Get());
	// 0.9.5 (Verlauf der Nachzuegler: ein 2-m-Teilweg setzte den Bestwert auf 2 m, danach lief der Gegner auf vollem Weg von
	// 200 auf 62 m und galt trotzdem als Nachzuegler): nur ein voller Weg misst den Restweg, sonst die Luftlinie
	const float Mass = WegHirn && WegHirn->IstWegVoll() && WegHirn->GetRestweg() > 0.f ? WegHirn->GetRestweg() : Abstand;
	// 29.12.2026 (Karte-Probe-Serpentine W30: ein Klippen-Hog wartete 24 s in der Schlange vor dem Kern, lief gerade wieder an und wurde
	// 44 m vor dem Kern versetzt): StehtImStau gilt nur, solange er steht. Auf Karten zaehlt die Wartezeit hinter einem Vordermann deshalb
	// nicht als Zeit ohne Annaeherung. Die Vorfahrt dort ist eine strenge Reihenfolge, zwei Gegner koennen sich nicht gegenseitig halten.
	const float Gewartet = WegHirn ? WegHirn->GetGewartet() : G.Gewartet;
	const float Schlange = FMath::Max(0.f, Gewartet - G.Gewartet);
	G.Gewartet = Gewartet;
	if (G.BesterAbstand < 0.f || Mass < G.BesterAbstand - 500.f)
	{
		G.BesterAbstand = Mass;
		G.Still = 0.f;
		G.Schlange = 0.f;
		G.bSchlangeGemeldet = false;
		return;
	}
	G.Still += DeltaTime;
	if (Schlange > 0.f && AufKarte())
	{
		G.Still = FMath::Max(0.f, G.Still - Schlange);
		G.Schlange += Schlange;
		static int32 Gemeldet = 0;
		if (!G.bSchlangeGemeldet && G.Still + G.Schlange >= TDBalance::Wert(TEXT("Wellen.NachzueglerSekunden"), 25.f))
		{
			G.bSchlangeGemeldet = true;   // ohne die Regel waere er hier versetzt worden
			if (++Gemeldet <= 20)
			{
				UE_LOG(LogFicsitTD, Log, TEXT("Nachzuegler: %s wartet in der Schlange (%.0f s, davon %.0f s hinter einem Vordermann, Restweg %.0f m), bleibt stehen"),
					*G.Kreatur->GetClass()->GetName(), G.Still + G.Schlange, G.Schlange, Mass / 100.f);
			}
		}
	}
	if (G.Still < TDBalance::Wert(TEXT("Wellen.NachzueglerSekunden"), 25.f))
	{
		return;
	}
	G.Still = 0.f;
	AFGCreature* Kreatur = G.Kreatur.Get();
	UTDGegnerHirn* Hirn = UTDGegnerHirn::Von(Kreatur);
	// wer am Kern oder an einer Mauer kaempft, haengt nicht fest
	// 0.83.1: wer im Stau hinter einem Wellengegner wartet, ebenfalls nicht (das Hirn versetzt ihn nach Gegner.StauGeduld selbst)
	// 06.12. (K8): auf einer Karte liegt der ganze gewundene Weg nah am Kern (Serpentine: 424 m Weg auf 144 x 96 m) - "nah" heisst
	// dort Restweg unter 40 m, nicht Luftlinie
	const bool bKarte = AufKarte();
	if ((bKarte ? Mass : Abstand) < 4000.f || (Hirn && (Hirn->GetPhase() != ETDHirnPhase::Marsch || Hirn->StehtImStau())))
	{
		G.BesterAbstand = Mass;
		return;
	}
	const FVector Vorher = Kreatur->GetActorLocation();
	const FString HirnZustand = Hirn ? Hirn->Diagnose() : FString();
	const FString HirnVerlauf = Hirn ? Hirn->Verlauf() : FString();   // 0.9.5: Restweg und Neuberechnungen der letzten ~40 s
	if (++G.Rettungen > TDBalance::Ganz(TEXT("Wellen.NachzueglerVersuche"), 3))
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Nachzuegler: %s bei %s (%.0f m vor dem Kern) nach %d Versuchen entfernt"), *Kreatur->GetClass()->GetName(),
			*Vorher.ToCompactString(), Abstand / 100.f, G.Rettungen - 1);
		TDNetz::Melde(TDNetz::EArt::NachzueglerEntfernt);
		UGameplayStatics::ApplyDamage(Kreatur, 1.e7f, nullptr, nullptr, UDamageType::StaticClass());
		if (Kreatur->IsAliveAndWell())
		{
			Kreatur->Destroy();
		}
		return;
	}
	// Frontweg, der am naechsten an ihm vorbeifuehrt; darauf der erste Punkt, der 30 m naeher am Kern liegt
	const FVector KernOrt = mKern->GetActorLocation();
	const TArray<FVector>* Bester = nullptr;
	float BestAbstand = TNumericLimits<float>::Max();
	for (const TArray<FVector>& Weg : mNachschubWege)
	{
		for (const FVector& P : Weg)
		{
			const float D = FVector::DistSquared2D(P, Vorher);
			if (D < BestAbstand)
			{
				BestAbstand = D;
				Bester = &Weg;
			}
		}
	}
	FVector Ziel = KernOrt;
	bool bGefunden = false;
	// 06.12. (K8, Konzept 7.2): auf der Karte bleibt der Nachzuegler auf dem Kartenweg - 30 m weiter entlang des Wegs, auf dem er steht.
	// Die Luftlinie unten waehlte auf gewundenen Wegen Punkte vor oder weit hinter ihm, und ohne Weg ginge es geradeaus durch die Bloecke.
	if (bKarte)
	{
		const int32 Index = VersetzeAufKarte(Vorher, Ziel);
		Bester = mNachschubWege.IsValidIndex(Index) ? &mNachschubWege[Index] : nullptr;
		bGefunden = Bester != nullptr;
		if (!bGefunden)
		{
			Ziel = Vorher;   // kein Kartenweg bekannt: nicht durch die Bloecke setzen, beim naechsten Versuch erneut
		}
		TDKartenProbe::Zaehle(GetWorld(), TEXT("LaufNachzuegler"), 1);
	}
	if (Bester && !bKarte)
	{
		for (int32 i = 1; i < Bester->Num(); ++i)
		{
			const FVector& A = (*Bester)[i - 1];
			const FVector& E = (*Bester)[i];
			if (FVector::Dist2D(E, KernOrt) <= Abstand - 3000.f)
			{
				// zwischen A und E genau auf den Abstand legen
				const float DA = FVector::Dist2D(A, KernOrt), DE = FVector::Dist2D(E, KernOrt);
				const float T = DA > DE ? FMath::Clamp((DA - (Abstand - 3000.f)) / (DA - DE), 0.f, 1.f) : 1.f;
				Ziel = FMath::Lerp(A, E, T);
				bGefunden = true;
				break;
			}
		}
	}
	if (!bGefunden && !bKarte)
	{
		// kein Weg bekannt: 30 m geradewegs Richtung Kern, auf den Boden
		Ziel = Vorher + (KernOrt - Vorher).GetSafeNormal2D() * 3000.f;
		FHitResult Hit;
		FCollisionQueryParams Query(TEXT("FicsitTDNachzuegler"), false, Kreatur);
		if (GetWorld()->LineTraceSingleByChannel(Hit, Ziel + FVector(0.f, 0.f, 5000.f), Ziel - FVector(0.f, 0.f, 20000.f), ECC_Visibility, Query))
		{
			Ziel = Hit.ImpactPoint;
		}
	}
	const bool bVersetzt = Kreatur->TeleportTo(Ziel + FVector(0.f, 0.f, 150.f), Kreatur->GetActorRotation());
	TDNetz::Melde(TDNetz::EArt::NachzueglerVersetzt);
	if (Hirn)
	{
		Hirn->Neustart(Kreatur, Bester ? *Bester : TArray<FVector>());
	}
	// 0.84: nach dem Versetzen neu messen (Restweg, sobald das Hirn seinen Fortschritt neu bestimmt hat; bis dahin Luftlinie)
	G.BesterAbstand = -1.f;
	// 0.84.1 Ursachensuche (Kombo084: 329 Nachzuegler im W50-Lauf, 440 davon 175-200 m vor dem Kern, gehaeuft am Startpunkt der Front
	// Suedosten): Zustand des Hirns vor dem Versetzen mitschreiben (Weg, Restweg, Tempo, Bewegungsart, Ziel)
	UE_LOG(LogFicsitTD, Log, TEXT("Nachzuegler: %s hing %.0f m vor dem Kern bei %s, Versuch %d: %s nach %s (%s) | Mass %.0f m, Hirn: %s | Verlauf: %s"), *Kreatur->GetClass()->GetName(),
		Abstand / 100.f, *Vorher.ToCompactString(), G.Rettungen, bVersetzt ? TEXT("versetzt") : TEXT("NICHT versetzt"), *Ziel.ToCompactString(),
		bKarte ? (bGefunden ? TEXT("auf dem Kartenweg") : TEXT("kein Kartenweg, bleibt")) : bGefunden ? TEXT("auf dem Frontweg") : TEXT("Richtung Kern"), Mass / 100.f, HirnZustand.IsEmpty() ? TEXT("keins") : *HirnZustand, *HirnVerlauf);
}

bool UTDWaveSubsystem::AufKarte() const
{
	const ATDDefenseCore* K = mKern.Get();
	return K && K->IstKartenKern() && !mBohrung;
}

TCHAR UTDWaveSubsystem::KartenEingangBei(const FVector& FrontOrt) const
{
	if (!AufKarte())
	{
		return 0;
	}
	TArray<FVector> Orte;
	TArray<int32> AbWelle;
	TArray<TCHAR> Zeichen;
	if (!TDKartenProbe::Startpunkte(GetWorld(), Orte, AbWelle, Zeichen))
	{
		return 0;
	}
	for (int32 i = 0; i < Orte.Num(); ++i)
	{
		if (FVector::Dist2D(Orte[i], FrontOrt) < 600.f)
		{
			return Zeichen[i];
		}
	}
	return 0;
}

int32 UTDWaveSubsystem::VersetzeAufKarte(const FVector& Vorher, FVector& OutZiel) const
{
	// Weg, an dem er am naechsten steht (Abstand zum Abschnitt), und darauf die Bogenlaenge seines Fusspunkts
	int32 Bester = -1;
	float BestAbstand = TNumericLimits<float>::Max();
	float BestBogen = 0.f;
	for (int32 w = 0; w < mNachschubWege.Num(); ++w)
	{
		const TArray<FVector>& Weg = mNachschubWege[w];
		float Bogen = 0.f;
		for (int32 i = 1; i < Weg.Num(); ++i)
		{
			const FVector Nah = FMath::ClosestPointOnSegment(Vorher, Weg[i - 1], Weg[i]);
			const float D = FVector::Dist2D(Nah, Vorher) + 0.5f * FMath::Abs(Nah.Z - Vorher.Z);
			if (D < BestAbstand)
			{
				BestAbstand = D;
				Bester = w;
				BestBogen = Bogen + FVector::Dist(Weg[i - 1], Nah);
			}
			Bogen += FVector::Dist(Weg[i - 1], Weg[i]);
		}
	}
	if (Bester < 0)
	{
		return -1;
	}
	// Karte.NachzueglerSchritt m weiter entlang des Wegs (wie die 30 m im Einsatz)
	const TArray<FVector>& Weg = mNachschubWege[Bester];
	float Rest = BestBogen + TDBalance::Wert(TEXT("Karte.NachzueglerSchritt"), 30.f) * 100.f;
	OutZiel = Weg.Last();
	for (int32 i = 1; i < Weg.Num(); ++i)
	{
		const float L = FVector::Dist(Weg[i - 1], Weg[i]);
		if (Rest <= L)
		{
			OutZiel = FMath::Lerp(Weg[i - 1], Weg[i], L > 0.f ? Rest / L : 1.f);
			break;
		}
		Rest -= L;
	}
	return Bester;
}

void UTDWaveSubsystem::PruefeKartenGegner()
{
	// 06.12. (K8, Z6): Stichprobe - steht ein lebender Wellengegner neben dem Weg (auf einem Block, ausserhalb der Karte, unter dem Weg)?
	// Ziel 0. Zaehlt je Gegner einmal je Welle nicht, sondern je Stichprobe (alle 2 s); die ersten Stellen stehen im Log.
	UWorld* World = GetWorld();
	int32 Neben = 0;
	for (const FTDWellenGegner& G : mGegner)
	{
		const AFGCreature* C = G.Kreatur.Get();
		if (!G.bKern || !C || !C->IsAliveAndWell())
		{
			continue;
		}
		const UCapsuleComponent* Kapsel = C->GetCapsuleComponent();
		const FVector Fuss = C->GetActorLocation() - FVector(0.f, 0.f, Kapsel ? Kapsel->GetScaledCapsuleHalfHeight() : 0.f);
		bool bImRaster = false;
		if (!TDKartenProbe::AufWeg(World, Fuss, &bImRaster))
		{
			++Neben;
			static int32 sGemeldet = 0;
			if (sGemeldet < 20)
			{
				++sGemeldet;
				// Diagnose (Lauf 3: Elite-Stinger 1 m in der Blockzelle, 0,9 m ueber dem Weg): Kapsel, Bewegung, Abstand zur Wegzelle
				const UCharacterMovementComponent* Bewegung = C->GetCharacterMovement();
				// 06.12. (Z6 Lauf 5): dazu Alter seit dem Spawn, Stand auf (Bewegungsbasis), Stufenhoehe - kam er so aus dem Spawn oder spaeter hinauf?
				const UPrimitiveComponent* Basis = C->GetMovementBase();
				UE_LOG(LogFicsitTD, Warning, TEXT("Karte: Gegner %s neben dem Weg bei %s (%s) in Welle %d - %.0f cm neben der naechsten Wegzelle, Kapsel r %.0f h %.0f, Bewegung %s, Tempo %s, Kollision %d, %.0f s nach dem Spawn, steht auf %s, Stufe %.0f"),
					*C->GetClass()->GetName(), *Fuss.ToCompactString(),
					bImRaster ? TEXT("im Kartenraster, nicht in einer Wegzelle auf Weghoehe") : TEXT("ausserhalb der Karte"), mWelle,
					TDKartenProbe::AbstandZumWeg(World, Fuss), Kapsel ? Kapsel->GetScaledCapsuleRadius() : 0.f, Kapsel ? Kapsel->GetScaledCapsuleHalfHeight() : 0.f,
					Bewegung ? *Bewegung->GetMovementName() : TEXT("-"), Bewegung ? *Bewegung->Velocity.ToCompactString() : TEXT("-"),
					Kapsel ? int32(Kapsel->GetCollisionEnabled()) : -1, C->GetGameTimeSinceCreation(),
					Basis ? *FString::Printf(TEXT("%s/%s"), Basis->GetOwner() ? *Basis->GetOwner()->GetClass()->GetName() : TEXT("-"), *Basis->GetName()) : TEXT("nichts"),
					Bewegung ? Bewegung->MaxStepHeight : -1.f);
			}
		}
	}
	if (Neben > 0)
	{
		TDKartenProbe::Zaehle(World, TEXT("LaufGegnerNebenWeg"), Neben);
	}
}

void UTDWaveSubsystem::EntschaerfeLogistik(const FVector& Mitte)
{
	mLogistik.Reset();
	++mLogistikVersion;
	int32 Komponenten = 0;
	for (TActorIterator<AFGBuildable> It(GetWorld()); It; ++It)
	{
		if (!UTDEinsatzSubsystem::IstLogistik(It->GetClass()) || FVector::DistSquared2D(It->GetActorLocation(), Mitte) > FMath::Square(50000.f))
		{
			continue;
		}
		mLogistik.Add(*It);
		TArray<UPrimitiveComponent*> Teile;
		It->GetComponents<UPrimitiveComponent>(Teile);
		for (UPrimitiveComponent* Teil : Teile)
		{
			if (Teil && Teil->CanEverAffectNavigation())
			{
				Teil->SetCanEverAffectNavigation(false);
				++Komponenten;
			}
		}
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Logistik: %d Gebaeude im Umkreis kein Hindernis (%d Teile aus dem Navigationsnetz genommen)"), mLogistik.Num(), Komponenten);
	// 0.9.4 (Mono-Tesla bis W50, Kapselprobe der Festgefahrenen: 15x Erzvorkommen, 7x Steinknoten, 5x Krabbennest, 5x Nussbusch):
	// diese Weltobjekte halten die Gegner auf, das Netz fuehrt aber ueber sie hinweg (begehbare Huegel). Einmal je
	// Kernort im Umkreis Gegner.HindernisRadius (Standard 400 m) ins Netz nehmen, damit die Wege um sie herum fuehren.
	if (TDBalance::Wert(TEXT("Gegner.HindernisseInsNetz"), 1.f) > 0.f && !mHindernisMitte.Equals(Mitte, 100.f))
	{
		mHindernisMitte = Mitte;
		mWeltHindernisse.Reset();
		// 26.12. (Kletter-Pendel 10:30, Einsatz: Alpha-Hog 12 s an einem Geschenk): Geschenke fallen im Advent laufend vom Himmel, die Suche
		// hier laeuft nur einmal je Kernort. Spaetere Geschenke beim Erscheinen aufnehmen - Gegner laufen durch (Entscheidung Marius 03.12.)
		if (!mGeschenkMelder.IsValid())
		{
			mGeschenkMelder = GetWorld()->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateWeakLambda(this, [this](AActor* Neu)
			{
				if (Neu && Neu->GetClass()->GetName().Contains(TEXT("GiftBundle")))
				{
					mWeltHindernisse.AddUnique(Neu);
					++mLogistikVersion;
					UE_LOG(LogFicsitTD, Verbose, TEXT("Hindernisse: neues Geschenk %s, Gegner laufen durch"), *Neu->GetName());
				}
			}));
		}
		++mLogistikVersion;
		// 04.12. (Testfenster 2, BautenP2 W5/W6: zwei Hogs hingen an einem FICSMAS-Geschenk BP_GiftBundle_C/SM_Gift_01; Entscheidung Marius
		// 03.12. abends: Gegner laufen durch, das Geschenk bleibt liegen und einsammelbar): Geschenkbuendel wie Nussbuesche behandeln
		static const TCHAR* Namen[] = { TEXT("ResourceDeposit"), TEXT("NodeMeshActor"), TEXT("CrabHatcher"), TEXT("NutBush"), TEXT("BerryBush"), TEXT("GiftBundle") };
		const float Radius = TDBalance::Wert(TEXT("Gegner.HindernisRadius"), 400.f) * 100.f;
		int32 Objekte = 0, Gefunden = 0, KernNahGemeldet = 0;
		TMap<FString, FString> Uebersprungen;
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			// 0.12 (C2, "graue Kugel am Kern", Fotos seit 16.11.): was steht an der Kernplattform, das der Mod nicht gebaut hat?
			// Reine Diagnose, einmal je Kernort: alles mit sichtbarem Modell im Umkreis von 35 m (Plattform 24 m + Rampen) einzeln melden.
			// Auch Figuren: auf den Fotos vom 20.11. (FW10_C_High, vor Welle 1 schon Fab_E_Base) hat das graue Objekt Beine und einen Hog-Koerper.
			if (FVector::DistSquared2D(It->GetActorLocation(), Mitte) < FMath::Square(3500.f) && !It->IsA<AFGBuildable>() && KernNahGemeldet < 40)
			{
				const UStaticMeshComponent* Modell = It->FindComponentByClass<UStaticMeshComponent>();
				const USkeletalMeshComponent* Koerper = It->FindComponentByClass<USkeletalMeshComponent>();
				const bool bModell = Modell && Modell->GetStaticMesh() && Modell->IsVisible();
				const bool bKoerper = Koerper && Koerper->GetSkeletalMeshAsset() && Koerper->IsVisible();
				if (bModell || bKoerper)
				{
					FVector Ort, Halb;
					It->GetActorBounds(false, Ort, Halb);
					const UMaterialInterface* Material = bKoerper ? Koerper->GetMaterial(0) : Modell->GetMaterial(0);
					const AFGCreature* Kreatur = Cast<AFGCreature>(*It);
					++KernNahGemeldet;
					UE_LOG(LogFicsitTD, Log, TEXT("%s am Kern: %s (%s), Modell %s, Material %s, %.1f m von der Mitte, %.1f x %.1f x %.1f m, Unterkante %.1f m zur Mitte%s"),
						It->IsA<APawn>() ? TEXT("Figur") : TEXT("Weltobjekt"), *It->GetClass()->GetName(), *It->GetName(),
						bKoerper ? *Koerper->GetSkeletalMeshAsset()->GetName() : *Modell->GetStaticMesh()->GetName(), Material ? *Material->GetName() : TEXT("-"),
						FVector::Dist2D(It->GetActorLocation(), Mitte) / 100.f, Halb.X / 50.f, Halb.Y / 50.f, Halb.Z / 50.f, (Ort.Z - Halb.Z - Mitte.Z) / 100.f,
						Kreatur ? (Kreatur->IsAliveAndWell() ? TEXT(", lebt") : TEXT(", tot")) : TEXT(""));
				}
			}
			if (FVector::DistSquared2D(It->GetActorLocation(), Mitte) > FMath::Square(Radius) || (It->IsA<APawn>() && !It->GetClass()->GetName().Contains(TEXT("CrabHatcher"))))
			{
				continue;
			}
			const FString Klasse = It->GetClass()->GetName();
			bool bTreffer = false;
			for (const TCHAR* N : Namen)
			{
				bTreffer |= Klasse.Contains(N);
			}
			// 0.9.5 (Mono-Tesla bis W50: 8 Festgefahrene an Knochenboegen): StaticMeshActor mit BoneStructure-Modell ebenso sperren.
			// Felspfeiler (CliffPillar) ausprobiert und verworfen: 86 Pfeiler mehr gesperrt, Wege durch Nussbusch-Felder, 77 statt 11 Netze.
			if (!bTreffer && It->IsA<AStaticMeshActor>())
			{
				static const TCHAR* Modelle[] = { TEXT("BoneStructure") };
				TArray<UStaticMeshComponent*> Netze;
				It->GetComponents<UStaticMeshComponent>(Netze);
				for (const UStaticMeshComponent* Netz : Netze)
				{
					for (const TCHAR* M : Modelle)
					{
						bTreffer |= Netz && Netz->GetStaticMesh() && Netz->GetStaticMesh()->GetName().Contains(M);
					}
				}
			}
			if (!bTreffer)
			{
				continue;
			}
			TArray<UPrimitiveComponent*> Komp;
			It->GetComponents<UPrimitiveComponent>(Komp);
			++Gefunden;
			// 0.9.5 (Diagnose): die Modelle stehen schon im Netz, gelten dort aber als begehbare Huegel. Deshalb die blockierende
			// Grundflaeche mit NavArea_Null ausschneiden; Ausloese-Boxen ohne Pawn-Block vorher aus der Rechnung nehmen.
			bool bBlockt = false;
			for (UPrimitiveComponent* Teil : Komp)
			{
				if (!Teil)
				{
					continue;
				}
				if (Teil->IsCollisionEnabled() && Teil->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block && Teil->GetCollisionEnabled() != ECollisionEnabled::QueryOnly)
				{
					bBlockt = true;
				}
				else if (Teil->CanEverAffectNavigation())
				{
					Teil->SetCanEverAffectNavigation(false);
				}
			}
			if (!bBlockt)
			{
				// 0.9.5 Diagnose: welche Klassen werden mangels blockierender Kollision uebersprungen (und wie sind sie eingestellt)?
				FString& Eintrag = Uebersprungen.FindOrAdd(Klasse);
				if (Eintrag.IsEmpty())
				{
					for (const UPrimitiveComponent* Teil : Komp)
					{
						if (Teil)
						{
							Eintrag += FString::Printf(TEXT("%s(Kollision %d, Pawn %d, Profil %s) "), *Teil->GetName(), (int32)Teil->GetCollisionEnabled(),
								(int32)Teil->GetCollisionResponseToChannel(ECC_Pawn), *Teil->GetCollisionProfileName().ToString());
						}
					}
				}
				continue;
			}
			mWeltHindernisse.Add(*It);   // 18.11.: auch beim Laufen kein Hindernis (siehe GetWeltHindernisse)
			if (It->FindComponentByClass<UNavModifierComponent>())
			{
				continue;
			}
			UNavModifierComponent* Mod = NewObject<UNavModifierComponent>(*It, TEXT("TDHindernisNetz"));
			Mod->SetAreaClass(UNavArea_Null::StaticClass());
			Mod->RegisterComponent();
			++Objekte;
		}
		UE_LOG(LogFicsitTD, Log, TEXT("Hindernisse: %d Weltobjekte (Erz, Steinknoten, Nester, Buesche, Knochen) in %.0f m als Sperrflaeche ins Navigationsnetz genommen (%d passende Objekte)"), Objekte, Radius / 100.f, Gefunden);
		for (const TPair<FString, FString>& U : Uebersprungen)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Hindernisse: %s uebersprungen (keine blockierende Kollision): %s"), *U.Key, *U.Value);
		}
	}
}

void UTDWaveSubsystem::KlippenTreffer(const TArray<FVector>& Weg, TFunctionRef<void(const FHitResult&)> Melde) const
{
	UWorld* World = GetWorld();
	if (!World || Weg.Num() < 2)
	{
		return;
	}
	// Kapsel etwa wie ein Hog (Radius 55, Halbhoehe 55), etwas groesser, damit auch Elite-Hogs erfasst werden
	const float Radius = TDBalance::Wert(TEXT("Gegner.KlippenProbe.Radius"), 70.f);
	const float Halb = TDBalance::Wert(TEXT("Gegner.KlippenProbe.Halbhoehe"), 70.f);
	const float Schritt = 200.f;
	const float SteilZ = FMath::Cos(FMath::DegreesToRadians(TDBalance::Wert(TEXT("Gegner.KlippenProbe.Neigung"), 45.f)));
	const FCollisionShape Kapsel = FCollisionShape::MakeCapsule(Radius, Halb);
	FCollisionQueryParams Abfrage(TEXT("TDKlippenProbe"), false);
	// G2 15.11. (BautenP2): Gegner planen ab ihrem eigenen Spawnpunkt und laufen seitlich neben dem Frontweg um Pfeiler herum -
	// deshalb auch parallele Linien links und rechts abfahren (Gegner.KlippenProbe.Breite = halbe Breite in m)
	const float Breite = TDBalance::Wert(TEXT("Gegner.KlippenProbe.Breite"), 6.f) * 100.f;
	const float Versaetze[] = { 0.f, -Breite * 0.5f, Breite * 0.5f, -Breite, Breite };
	for (int32 i = 0; i + 1 < Weg.Num(); ++i)
	{
		const FVector Richtung = (Weg[i + 1] - Weg[i]).GetSafeNormal2D();
		const FVector Quer(-Richtung.Y, Richtung.X, 0.f);
		for (const float V : Versaetze)
		{
			if (V != 0.f && Breite <= 0.f)
			{
				continue;
			}
			const FVector A = Weg[i] + Quer * V + FVector(0.f, 0.f, Halb + 20.f);
			const FVector B = Weg[i + 1] + Quer * V + FVector(0.f, 0.f, Halb + 20.f);
			const int32 Teile = FMath::Max(1, FMath::CeilToInt(FVector::Dist(A, B) / Schritt));
			for (int32 t = 0; t < Teile; ++t)
			{
				const FVector Von = FMath::Lerp(A, B, (float)t / Teile);
				const FVector Bis = FMath::Lerp(A, B, (float)(t + 1) / Teile);
				TArray<FHitResult> Treffer;
				World->SweepMultiByChannel(Treffer, Von, Bis, FQuat::Identity, ECC_WorldStatic, Kapsel, Abfrage);
				for (const FHitResult& H : Treffer)
				{
					const AActor* Klippe = H.GetActor();
					if (!Klippe || !Klippe->GetClass()->GetName().Contains(TEXT("CliffActor")) || H.ImpactNormal.Z >= SteilZ)
					{
						continue;
					}
					Melde(H);
				}
			}
		}
	}
}

int32 UTDWaveSubsystem::ProbeWegKlippen(const TArray<FVector>& Weg, int32 Front)
{
	if (!GetWorld() || Weg.Num() < 2 || TDBalance::Wert(TEXT("Gegner.KlippenProbe"), 1.f) <= 0.f)
	{
		return 0;
	}
	// 16.11. (W06): je Stelle ein kleiner Sperrkasten - eine Stelle, die schon ein Kasten abdeckt, nicht erneut melden
	const float SperrAbstand = TDBalance::Wert(TEXT("Gegner.KlippenProbe.SperrAbstand"), 8.f) * 100.f;
	int32 Gesperrt = 0;
	KlippenTreffer(Weg, [this, Front, SperrAbstand, &Gesperrt](const FHitResult& H)
	{
		if (mKlippenStellen.ContainsByPredicate([&H, SperrAbstand](const FVector& P) { return FVector::Dist(P, H.ImpactPoint) < SperrAbstand; }))
		{
			return;
		}
		AActor* Klippe = H.GetActor();
		UE_LOG(LogFicsitTD, Log, TEXT("Klippenprobe Front %d: Kapsel haengt bei %s an %s (Neigung %.0f Grad) - vorab sperren"),
			Front, *H.ImpactPoint.ToCompactString(), *Klippe->GetName(), FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(H.ImpactNormal.Z, -1.f, 1.f))));
		if (SperreKlippe(Klippe, &H.ImpactPoint))
		{
			++Gesperrt;
		}
	});
	return Gesperrt;
}

int32 UTDWaveSubsystem::ZaehleKlippenAmWeg(const TArray<FVector>& Weg, int32& OutAmStart) const
{
	OutAmStart = 0;
	if (Weg.Num() < 2 || TDBalance::Wert(TEXT("Gegner.KlippenProbe"), 1.f) <= 0.f)
	{
		return 0;
	}
	// Gezaehlt wird wie gesperrt wuerde: je Stelle ein Kasten, Nachbarn im SperrAbstand deckt er mit ab; schon gesperrte Stellen
	// zaehlen nicht. Stellen am Kern (dort sperrt SperreKlippe nie) bleiben aussen vor - sie haengen nicht an der Wahl der Front.
	const float SperrAbstand = TDBalance::Wert(TEXT("Gegner.KlippenProbe.SperrAbstand"), 8.f) * 100.f;
	const float R = TDBalance::Wert(TEXT("Gegner.KlippenProbe.SperrRadius"), 10.f) * 100.f;
	const float FrontAbstand = TDBalance::Wert(TEXT("Gegner.KlippenFrontAbstand"), 15.f) * 100.f;
	const FVector Start = Weg[0];
	const FVector Ziel = Weg.Last();
	TArray<FVector> Stellen;
	int32 AmStart = 0;
	KlippenTreffer(Weg, [this, &Stellen, &AmStart, &Start, &Ziel, SperrAbstand, R, FrontAbstand](const FHitResult& H)
	{
		const FVector P = H.ImpactPoint;
		auto Nah = [&P, SperrAbstand](const FVector& Q) { return FVector::Dist(Q, P) < SperrAbstand; };
		if (mKlippenStellen.ContainsByPredicate(Nah) || Stellen.ContainsByPredicate(Nah))
		{
			return;
		}
		const FBox Kasten(P - FVector(R), P + FVector(R));
		if (Kasten.ExpandBy(3000.f).IsInsideXY(Ziel))
		{
			return;
		}
		Stellen.Add(P);
		// dieselbe Bedingung, mit der SperreKlippe den Kasten ablehnt ("schliesst den Startpunkt ein")
		AmStart += Kasten.ExpandBy(FrontAbstand).IsInsideXY(Start) ? 1 : 0;
	});
	OutAmStart = AmStart;
	return Stellen.Num();
}

FString UTDWaveSubsystem::MesseHoehen(const FVector& Mitte, float Halb, float Raster) const
{
	UWorld* World = GetWorld();
	const UNavigationSystemV1* Nav = World ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(World) : nullptr;
	if (!Nav || Raster < 10.f || Halb / Raster > 200.f)
	{
		return TEXT("Hoehenmessung: kein Netz oder Raster zu fein (hoechstens 401 x 401 Punkte)");
	}
	FString Text = TEXT("Art;X;Y;Z;Klasse;NetzZ\n");
	FCollisionQueryParams Abfrage(TEXT("TDHoehen"), false);
	int32 Zahl = 0, Netz = 0;
	for (float x = -Halb; x <= Halb; x += Raster)
	{
		for (float y = -Halb; y <= Halb; y += Raster)
		{
			const FVector P = Mitte + FVector(x, y, 0.f);
			FHitResult Hit;
			const bool bDa = World->LineTraceSingleByChannel(Hit, P + FVector(0.f, 0.f, 1500.f), P - FVector(0.f, 0.f, 6000.f), ECC_WorldStatic, Abfrage);
			FNavLocation Auf;
			const bool bNetz = Nav->ProjectPointToNavigation(P, Auf, FVector(10.f, 10.f, 1500.f));
			Text += FString::Printf(TEXT("B;%.0f;%.0f;%s;%s;%s\n"), P.X, P.Y, bDa ? *FString::Printf(TEXT("%.0f"), Hit.ImpactPoint.Z) : TEXT(""),
				bDa && Hit.GetActor() ? *Hit.GetActor()->GetClass()->GetName() : TEXT(""), bNetz ? *FString::Printf(TEXT("%.0f"), Auf.Location.Z) : TEXT(""));
			++Zahl;
			Netz += bNetz ? 1 : 0;
		}
	}
	for (int32 i = 0; i < mFronten.Num(); ++i)
	{
		bool bVoll = false;
		for (const FVector& P : UTDGegnerHirn::BerechneWeg(World, mFronten[i].Ort, mKern.Get(), &bVoll))
		{
			Text += FString::Printf(TEXT("W%d;%.0f;%.0f;%.0f;;\n"), i + 1, P.X, P.Y, P.Z);
		}
	}
	const FString Datei = FPaths::ProjectSavedDir() / TEXT("FicsitTD") / FString::Printf(TEXT("Hoehen_%s.csv"), *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
	const bool bOk = FFileHelper::SaveStringToFile(Text, *Datei);
	return FString::Printf(TEXT("Hoehenmessung: %d Punkte, %d auf dem Netz, %s %s"), Zahl, Netz, bOk ? TEXT("gespeichert:") : TEXT("NICHT gespeichert:"), *Datei);
}

int32 UTDWaveSubsystem::SperreFussAmStart(int32 Front)
{
	// 04.12. (Testfenster 2: nach dem Klippenfuss-Fix hingen auf Fels-S8 Nordwest in vier langen Laeufen noch 3 Gegner 4-12 m vom
	// Startpunkt am Fuss von CliffPillar_02, "1 m voraus blockiert, 0,3-0,4 m ueber Fuss"): sie spawnen nicht mehr dort, laufen aber
	// im Spawnfeld daran entlang. Die Klippenprobe faehrt nur den Frontweg ab, und die Klippensperre lehnt den Pfeiler ab, weil der
	// feste Startpunkt in seinem Kasten liegt. Entscheidung Marius 03.12. abends: nur den flachen Fuss aus dem Netz nehmen, Startpunkt
	// und Weglaenge bleiben. Einmal je Startpunkt: das Spawnfeld (quer Wellen.SpawnBreite, laengs Gegner.FussSperre.Tiefe) im Raster
	// abgehen, in Gegner.KlippeFussHoehe waagerecht tasten und an jeder steilen Klippenflaeche einen kleinen Null-Kasten
	// (Gegner.FussSperre.Radius) setzen - nie ueber dem Startpunkt (Gegner.FussSperre.StartFrei). 0 = aus.
	UWorld* World = GetWorld();
	const ATDDefenseCore* Kern = mKern.Get();
	const float Fuss = TDBalance::Wert(TEXT("Gegner.KlippeFussHoehe"), 0.5f) * 100.f;
	const float Halb = TDBalance::Wert(TEXT("Gegner.FussSperre.Radius"), 2.f) * 100.f;
	if (!World || !Kern || !mFronten.IsValidIndex(Front) || Fuss <= 0.f || Halb <= 0.f)
	{
		return 0;
	}
	const FVector Start = mFronten[Front].Ort;
	if (mFussGeprueft.ContainsByPredicate([&Start](const FVector& P) { return FVector::Dist2D(P, Start) < 100.f; }))
	{
		return 0;
	}
	mFussGeprueft.Add(Start);
	const FVector Mitte = Kern->GetActorLocation();
	const FVector Vor = (Mitte - Start).GetSafeNormal2D();
	const FVector Quer = FVector::CrossProduct(-Vor, FVector::UpVector);
	const float Breite = TDBalance::Wert(TEXT("Wellen.SpawnBreite"), 40.f) * 100.f + 1500.f;
	const float Tiefe = TDBalance::Wert(TEXT("Gegner.FussSperre.Tiefe"), 15.f) * 100.f;
	const float Schritt = FMath::Max(100.f, TDBalance::Wert(TEXT("Gegner.FussSperre.Raster"), 4.f) * 100.f);
	const float StartFrei = TDBalance::Wert(TEXT("Gegner.FussSperre.StartFrei"), 3.f) * 100.f;
	const float HoeheMax = TDBalance::Wert(TEXT("Wellen.SpawnHoehe"), 4.f) * 100.f + 200.f;
	const int32 Max = TDBalance::Ganz(TEXT("Gegner.FussSperre.Max"), 64);
	const float SteilZ = FMath::Cos(FMath::DegreesToRadians(TDBalance::Wert(TEXT("Gegner.KlippenProbe.Neigung"), 45.f)));
	FCollisionQueryParams Abfrage(TEXT("TDFussSperre"), true);
	TArray<FVector> Stellen;
	TArray<AActor*> Klippen;
	int32 Raster = 0, AmStart = 0, UeberMax = 0;
	for (float q = -Breite; q <= Breite; q += Schritt)
	{
		for (float t = -Tiefe; t <= Tiefe; t += Schritt)
		{
			const FVector Oben = Start + Quer * q + Vor * t + FVector(0.f, 0.f, HoeheMax + 1000.f);
			FHitResult Boden;
			if (!World->LineTraceSingleByChannel(Boden, Oben, Oben - FVector(0.f, 0.f, 2.f * HoeheMax + 2000.f), ECC_WorldStatic, Abfrage)
				|| Boden.ImpactNormal.Z < SteilZ || FMath::Abs(Boden.ImpactPoint.Z - Start.Z) > HoeheMax)
			{
				continue;
			}
			++Raster;
			const FVector Unten = Boden.ImpactPoint + FVector(0.f, 0.f, Fuss);
			for (int32 r = 0; r < 8; ++r)
			{
				FHitResult Hit;
				const FVector Ende = Unten + FRotator(0.f, 45.f * r, 0.f).Vector() * Schritt * 0.75f;
				if (!World->LineTraceSingleByChannel(Hit, Unten, Ende, ECC_WorldStatic, Abfrage) || !Hit.GetActor()
					|| !Hit.GetActor()->GetClass()->GetName().Contains(TEXT("CliffActor")) || Hit.ImpactNormal.Z >= SteilZ)
				{
					continue;
				}
				if (FVector::Dist2D(Hit.ImpactPoint, Start) < StartFrei + Halb * 1.42f)
				{
					++AmStart;
					continue;
				}
				if (Stellen.ContainsByPredicate([&Hit, Halb](const FVector& P) { return FVector::Dist(P, Hit.ImpactPoint) < Halb; }))
				{
					continue;
				}
				if (Stellen.Num() >= Max)
				{
					++UeberMax;
					continue;
				}
				Stellen.Add(Hit.ImpactPoint);
				Klippen.Add(Hit.GetActor());
			}
		}
	}
	TSet<FString> Modelle;
	for (int32 k = 0; k < Stellen.Num(); ++k)
	{
		// wie der Sperrkasten der Klippensperre: dynamisches Hindernis ohne Kollision, gehoert der Klippe, wird nicht gespeichert
		FActorSpawnParameters P;
		P.Owner = Klippen[k];
		AActor* Kasten = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform(Stellen[k]), P);
		UBoxComponent* Box = Kasten ? NewObject<UBoxComponent>(Kasten, TEXT("TDFussKasten")) : nullptr;
		if (!Box)
		{
			continue;
		}
		Box->SetBoxExtent(FVector(Halb, Halb, Fuss + 250.f));
		Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Box->bDynamicObstacle = true;
		Box->SetAreaClassOverride(UNavArea_Null::StaticClass());
		Box->SetCanEverAffectNavigation(true);
		Kasten->SetRootComponent(Box);
		Box->SetWorldLocation(Stellen[k]);
		Box->RegisterComponent();
		if (UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World))
		{
			NavSys->UpdateComponentInNavOctree(*Box);
		}
		Kasten->Tags.Add(TEXT("TDFussKasten"));
		const UStaticMeshComponent* Netz = Klippen[k]->FindComponentByClass<UStaticMeshComponent>();
		Modelle.Add(Netz && Netz->GetStaticMesh() ? Netz->GetStaticMesh()->GetName() : Klippen[k]->GetClass()->GetName());
	}
	// 04.12. (Testfenster 4): Lage der Kaesten mitloggen - versetzte Stinger im Spawnfeld laufen mit vollem Tempo (NavWalking) und kommen
	// nicht voran; ob das an Kastenkanten liegt, zeigt erst der Abstand zu diesen Stellen
	TArray<FString> Orte;
	for (const FVector& S : Stellen)
	{
		Orte.Add(FString::Printf(TEXT("(%.0f, %.0f, %.0f)"), S.X, S.Y, S.Z));
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Fusssperre Front %d: %d Stellen am Klippenfuss im Spawnfeld gesperrt (Kasten %.1f m, %d Rasterpunkte, %d am Startpunkt frei gelassen, %d ueber Hoechstzahl)%s%s%s%s"),
		Front + 1, Stellen.Num(), Halb / 50.f, Raster, AmStart, UeberMax, Modelle.Num() ? TEXT(": ") : TEXT(""), *FString::Join(Modelle.Array(), TEXT(", ")),
		Orte.Num() ? TEXT(" | Stellen ") : TEXT(""), *FString::Join(Orte, TEXT(" ")));
	return Stellen.Num();
}

bool UTDWaveSubsystem::KlippeNahBei(const FVector& P, float Radius) const
{
	UWorld* World = GetWorld();
	if (!World || Radius <= 0.f)
	{
		return false;
	}
	// 8 waagerechte Strahlen in 1,5 m Hoehe: trifft einer im Umkreis eine Klippe, steht dort eine Wand oder ein Pfeiler.
	// Begehbarer Felsboden (CliffFlat) unter dem Punkt zaehlt nicht (Nachtest: Front 3 auf Gras-S8 galt sonst als "ohne Freiraum").
	FCollisionQueryParams Abfrage(TEXT("TDFrontFrei"), true);
	const FVector Mitte = P + FVector(0.f, 0.f, 150.f);
	for (int32 r = 0; r < 8; ++r)
	{
		FHitResult Hit;
		const FVector Ende = Mitte + FRotator(0.f, 45.f * r, 0.f).Vector() * Radius;
		if (World->LineTraceSingleByChannel(Hit, Mitte, Ende, ECC_WorldStatic, Abfrage) && Hit.GetActor()
			&& Hit.GetActor()->GetClass()->GetName().Contains(TEXT("CliffActor")))
		{
			return true;
		}
	}
	// 03.12. (Testfenster 1, Endlos-Lang auf Fels-S8: 5 Festgefahrene 6-11 m vom Startpunkt Nordwesten, alle "1 m voraus blockiert
	// durch CliffPillar_02, 0,4-0,6 m ueber Fuss, Neigung 51-73 Grad"): der Pfeiler laeuft unten flach aus, die Strahlen in 1,5 m
	// gingen ueber den Fuss hinweg. Zweiter Kranz in Gegner.KlippeFussHoehe (m, 0 = aus wie bis 0.14); dort zaehlt nur eine steile
	// Flaeche (steiler als Gegner.KlippenProbe.Neigung), damit ansteigender begehbarer Felsboden keinen Punkt sperrt.
	const float Fuss = TDBalance::Wert(TEXT("Gegner.KlippeFussHoehe"), 0.5f) * 100.f;
	if (Fuss > 0.f)
	{
		const float SteilZ = FMath::Cos(FMath::DegreesToRadians(TDBalance::Wert(TEXT("Gegner.KlippenProbe.Neigung"), 45.f)));
		const FVector Unten = P + FVector(0.f, 0.f, Fuss);
		for (int32 r = 0; r < 8; ++r)
		{
			FHitResult Hit;
			const FVector Ende = Unten + FRotator(0.f, 45.f * r, 0.f).Vector() * Radius;
			if (World->LineTraceSingleByChannel(Hit, Unten, Ende, ECC_WorldStatic, Abfrage) && Hit.GetActor()
				&& Hit.GetActor()->GetClass()->GetName().Contains(TEXT("CliffActor")) && Hit.ImpactNormal.Z < SteilZ)
			{
				return true;
			}
		}
	}
	return false;
}

bool UTDWaveSubsystem::SperreKlippe(AActor* Klippe, const FVector* Stelle)
{
	ATDDefenseCore* Kern = mKern.Get();
	if (!Klippe || !Kern || TDBalance::Wert(TEXT("Gegner.KlippenSperren"), 1.f) <= 0.f || (!Stelle && mKlippenGeprueft.Contains(Klippe)))
	{
		return false;
	}
	WaehleKlippenZaehler(Kern);   // 27.11.: Hoechstzahl je Kern
	if (!Stelle)
	{
		mKlippenGeprueft.Add(Klippe);
	}
	FString Modell = Klippe->GetClass()->GetName();
	if (const UStaticMeshComponent* Netz = Klippe->FindComponentByClass<UStaticMeshComponent>(); Netz && Netz->GetStaticMesh())
	{
		Modell = Netz->GetStaticMesh()->GetName();
	}
	FVector Mitte, Halb;
	Klippe->GetActorBounds(true, Mitte, Halb);
	if (Stelle)
	{
		// Kasten um die Probenstelle: so gross, dass ein Hog seitlich nicht hineinlaeuft, aber kein begehbarer Boden daneben
		const float R = TDBalance::Wert(TEXT("Gegner.KlippenProbe.SperrRadius"), 10.f) * 100.f;
		Mitte = *Stelle;
		Halb = FVector(R, R, R);   // 16.11. (BautenP2: ein Kasten mit 7 m halber Hoehe liess das Netz am Rand stehen)
	}
	if (mKlippenGesperrt >= (int32)TDBalance::Wert(TEXT("Gegner.KlippenSperrenMax"), 12.f))
	{
		// 27.11. (Plan Bohrung: 444 Zeilen in einem Lauf): die erste Stelle je Frontpruefung mit Ort, der Rest in der Sammelzeile
		if (mKlippenAbgelehnt++ == 0)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Klippensperre: %s bei %s nicht gesperrt - Hoechstzahl %d erreicht"), *Modell, *Mitte.ToCompactString(), mKlippenGesperrt);
		}
		TDNetz::MeldeHilfe(TDNetz::EHilfe::KlippeOffen);
		return false;
	}
	// Kern und Kernplatz nie aussperren
	if (FBox(Mitte - Halb, Mitte + Halb).ExpandBy(3000.f).IsInsideXY(Kern->GetActorLocation()))
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Klippensperre: %s bei %s liegt zu nah am Kern - nicht gesperrt"), *Modell, *Mitte.ToCompactString());
		return false;
	}
	// 16.11. (W06: Sperrflaeche von CliffPillar_01, 113 x 109 m, schloss den Startpunkt von Front 1 ein - die Hogs entstanden in der
	// Sperre und fanden nicht hinaus): Startpunkte der Fronten nie aussperren
	for (int32 i = 0; i < mFronten.Num(); ++i)
	{
		const FBox Schutz = FBox(Mitte - Halb, Mitte + Halb).ExpandBy(TDBalance::Wert(TEXT("Gegner.KlippenFrontAbstand"), 15.f) * 100.f);
		if (Schutz.IsInsideXY(mFronten[i].Ort))
		{
			// 16.11. (Fenster B2, B16: dieselbe Kapsel hing 224-mal am Startpunkt von Front 2, CliffPillar_07): bei einer Probenstelle
			// den Startpunkt entlang des Frontwegs hinter die Klippe verlegen, dann sperren - statt die Stelle jede Welle stehen zu lassen
			bool bVerlegt = false;
			FString VerlegeGrund = FString::Printf(TEXT("Verlegen aus oder Frontweg nicht gemerkt, %d Wegpunkte"), mFronten[i].Punkte.Num());
			const TArray<FVector>& Weg = mFronten[i].Punkte;
			if (Stelle && Weg.Num() >= 2 && TDBalance::Ganz(TEXT("Gegner.FrontVerlegen"), 1) > 0)
			{
				int32 Naechster = 0;
				for (int32 k = 1; k < Weg.Num(); ++k)
				{
					if (FVector::DistSquared2D(Weg[k], *Stelle) < FVector::DistSquared2D(Weg[Naechster], *Stelle))
					{
						Naechster = k;
					}
				}
				// 22.11. (Handspiel H7: sechs Verlegungen hintereinander zogen Front 1 von 270 m auf 85 m an den Kern - die Hogs erschienen
				// "einfach so" kurz vor der Basis): nie naeher als Gegner.FrontMinAbstand (150 m); sonst bleibt der Startpunkt, die Klippe frei
				const float FrontMin = FMath::Max(6000.f, TDBalance::Wert(TEXT("Gegner.FrontMinAbstand"), 150.f) * 100.f);
				// 23.11. (Gras-S8 Front 1, zweimal in W43: der Startpunkt wanderte in drei Schritten mitten in ein Klippenfeld; Elite-Stinger,
				// Alpha-Hog und Spucker-Alpha (Kapsel 110-180 cm, die Klippenprobe prueft mit 70 cm) blieben gleich nach dem Spawn an den
				// Pfeilern haengen): der neue Startpunkt braucht Freiraum ohne Klippe im Umkreis Gegner.FrontFreiRadius. Erst ohne einen
				// solchen Punkt gilt wie bisher der erste Wegpunkt hinter der Sperre.
				const float FreiRadius = TDBalance::Wert(TEXT("Gegner.FrontFreiRadius"), 12.f) * 100.f;
				auto KlippeNah = [this, FreiRadius](const FVector& P) { return KlippeNahBei(P, FreiRadius); };
				// 27.11. (Testfenster 5): ein Versuch, den Weg statt nur der Eckpunkte in 4-m-Schritten abzugehen, verlegte den Start im Plan
				// Bohrung 122 m weit in ein Pfeilerfeld (25-mal festgefahren) - verworfen, es bleibt bei den Eckpunkten.
				int32 Ziel = INDEX_NONE, ErsterHinter = INDEX_NONE;
				for (int32 k = Naechster; k < Weg.Num() - 1 && Ziel == INDEX_NONE; ++k)
				{
					if (Schutz.IsInsideXY(Weg[k]) || FVector::Dist2D(Weg[k], Kern->GetActorLocation()) <= FrontMin)
					{
						continue;
					}
					ErsterHinter = ErsterHinter == INDEX_NONE ? k : ErsterHinter;
					Ziel = KlippeNah(Weg[k]) ? INDEX_NONE : k;
				}
				const bool bFrei = Ziel != INDEX_NONE;
				Ziel = bFrei ? Ziel : ErsterHinter;
				if (Ziel != INDEX_NONE)
				{
					TDNetz::MeldeHilfe(TDNetz::EHilfe::FrontVerlegt);
					const FString Frei = bFrei ? FString::Printf(TEXT("frei im Umkreis %.0f m"), FreiRadius / 100.f)
						: FString(TEXT("OHNE Freiraum - kein freier Wegpunkt hinter der Sperre"));
					UE_LOG(LogFicsitTD, Log, TEXT("Klippensperre: Startpunkt von Front %d hinter %s verlegt (%s -> %s, %s)"), i + 1, *Modell,
						*mFronten[i].Ort.ToCompactString(), *Weg[Ziel].ToCompactString(), *Frei);
					mFronten[i].Ort = Weg[Ziel];
					if (Kern->mLaufFrontOrte.IsValidIndex(i))
					{
						Kern->mLaufFrontOrte[i] = Weg[Ziel];
					}
					bVerlegt = true;
				}
				else
				{
					VerlegeGrund = FString::Printf(TEXT("kein Eckpunkt des Frontwegs hinter der Sperre und weiter als %.0f m vom Kern, %d Wegpunkte"),
						FrontMin / 100.f, Weg.Num());
				}
			}
			if (!bVerlegt)
			{
				UE_LOG(LogFicsitTD, Log, TEXT("Klippensperre: %s bei %s schliesst den Startpunkt von Front %d ein - nicht gesperrt (%s)"), *Modell, *Mitte.ToCompactString(), i + 1, *VerlegeGrund);
				return false;
			}
		}
	}
	if (Stelle)
	{
		// Dynamisches Hindernis ohne Kollision (keine unsichtbare Wand fuer den Spieler), gehoert der Klippe, wird nicht gespeichert
		FActorSpawnParameters P;
		P.Owner = Klippe;
		AActor* Kasten = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FTransform(Mitte), P);
		UBoxComponent* Box = Kasten ? NewObject<UBoxComponent>(Kasten, TEXT("TDKlippenKasten")) : nullptr;
		if (!Box)
		{
			return false;
		}
		Box->SetBoxExtent(Halb);
		Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Box->bDynamicObstacle = true;
		Box->SetAreaClassOverride(UNavArea_Null::StaticClass());
		Box->SetCanEverAffectNavigation(true);
		Kasten->SetRootComponent(Box);
		// 16.11. (BautenP2: Hog hing mitten im Kasten): Ort VOR dem Anmelden setzen und danach ausdruecklich im Navigations-Octree
		// eintragen - sonst kennt das Netz den Kasten womoeglich am Ursprung
		Box->SetWorldLocation(Mitte);
		Box->RegisterComponent();
		if (UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
		{
			NavSys->UpdateComponentInNavOctree(*Box);
		}
		Kasten->Tags.Add(TEXT("TDKlippenKasten"));
		mKlippenStellen.Add(Mitte);
	}
	else
	{
		UNavModifierComponent* Mod = NewObject<UNavModifierComponent>(Klippe, TEXT("TDKlippenNetz"));
		Mod->SetAreaClass(UNavArea_Null::StaticClass());
		Mod->RegisterComponent();
	}
	++mKlippenGesperrt;
	++mKlippenOffen;
	UE_LOG(LogFicsitTD, Log, TEXT("Klippensperre: %s bei %s (%.0f x %.0f x %.0f m) als Sperrflaeche ins Netz genommen (%d.), pruefe die Frontwege nach dem Netzumbau"),
		*Modell, *Mitte.ToCompactString(), Halb.X / 50.f, Halb.Y / 50.f, Halb.Z / 50.f, mKlippenGesperrt);
	FTimerHandle Takt;
	GetWorld()->GetTimerManager().SetTimer(Takt, FTimerDelegate::CreateUObject(this, &UTDWaveSubsystem::PruefeKlippenSperre, TWeakObjectPtr<AActor>(Klippe), 0), 3.f, false);
	return true;
}

void UTDWaveSubsystem::WaehleKlippenZaehler(ATDDefenseCore* Kern)
{
	if (!Kern || mKlippenKern.Get() == Kern)
	{
		return;
	}
	const int32 Vorher = mKlippenGesperrt;
	if (mKlippenKern.IsValid())
	{
		mKlippenJeKern.Add(mKlippenKern, mKlippenGesperrt);
	}
	for (auto It = mKlippenJeKern.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid())
		{
			It.RemoveCurrent();   // abgerissene Kerne
		}
	}
	mKlippenGesperrt = mKlippenJeKern.FindRef(Kern);
	mKlippenKern = Kern;
	if (Vorher > 0 || mKlippenGesperrt > 0)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Klippensperre: Zaehler je Kern - an diesem Kern bisher %d, am vorigen %d (Hoechstzahl %d je Kern)"),
			mKlippenGesperrt, Vorher, (int32)TDBalance::Wert(TEXT("Gegner.KlippenSperrenMax"), 12.f));
	}
}

void UTDWaveSubsystem::PruefeKlippenSperre(TWeakObjectPtr<AActor> Klippe, int32 Versuch)
{
	AActor* K = Klippe.Get();
	ATDDefenseCore* Kern = mKern.Get();
	UWorld* World = GetWorld();
	UNavigationSystemV1* Nav = World ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(World) : nullptr;
	if (!K || !Kern || !Nav)
	{
		mKlippenOffen = FMath::Max(0, mKlippenOffen - 1);
		return;
	}
	if (Nav->IsNavigationBuildInProgress() && Versuch < 10)
	{
		FTimerHandle Takt;
		World->GetTimerManager().SetTimer(Takt, FTimerDelegate::CreateUObject(this, &UTDWaveSubsystem::PruefeKlippenSperre, Klippe, Versuch + 1), 2.f, false);
		return;
	}
	mKlippenOffen = FMath::Max(0, mKlippenOffen - 1);   // Netzumbau fertig (oder Wartezeit um): Wellenstart darf los
	bool bVoll = true;
	TArray<FString> Teile;
	FNavLocation MitteNav;
	if (!Nav->ProjectPointToNavigation(Kern->GetActorLocation(), MitteNav, FVector(1200.f, 1200.f, 1000.f)))
	{
		bVoll = false;
		Teile.Add(TEXT("Kern nicht auf dem Netz"));
	}
	else
	{
		const int32 Anzahl = FMath::Min(mFronten.Num(), AktiveFrontenFuer(FMath::Max(1, mWelle)) + 1);
		for (int32 i = 0; i < Anzahl; ++i)
		{
			UNavigationPath* Pfad = UNavigationSystemV1::FindPathToLocationSynchronously(World, mFronten[i].Ort, MitteNav.Location, nullptr, UTDNavFilter::StaticClass());
			const bool bOk = Pfad && Pfad->IsValid() && Pfad->PathPoints.Num() >= 2 && PfadAmZiel(Pfad, MitteNav.Location);
			bVoll &= bOk;
			Teile.Add(bOk ? FString::Printf(TEXT("%s %.0f m"), *Himmelsrichtung(mFronten[i].Winkel), Pfad->GetPathLength() / 100.f)
				: FString::Printf(TEXT("%s OHNE vollen Weg"), *Himmelsrichtung(mFronten[i].Winkel)));
		}
	}
	if (bVoll)
	{
		// 0.11 (G2 15.11.): Gegner, die schon unterwegs sind, planten noch auf dem Netz vor der Sperre - jetzt neu planen
		int32 NeuGeplant = 0;
		for (TActorIterator<AFGCreature> It(World); It; ++It)
		{
			if (It->Tags.Contains(TEXT("FicsitTD")))
			{
				if (UTDGegnerHirn* Hirn = UTDGegnerHirn::Von(*It); Hirn && Hirn->PlaneNachNetzumbau())
				{
					++NeuGeplant;
				}
			}
		}
		UE_LOG(LogFicsitTD, Log, TEXT("Klippensperre bestaetigt (nach %d Warterunden): Frontwege weiter voll - %s; %d Gegner neu geplant"),
			Versuch, *FString::Join(Teile, TEXT(", ")), NeuGeplant);
		// Messpunkt (16.11.): wirkt der Sperrkasten im Netz? Die Kastenmitte darf nach dem Umbau nicht mehr auf dem Netz liegen
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			if (It->GetOwner() == K && It->Tags.Contains(TEXT("TDKlippenKasten")))
			{
				FNavLocation Auf;
				const bool bAufNetz = Nav->ProjectPointToNavigation(It->GetActorLocation(), Auf, FVector(300.f, 300.f, 1500.f));
				UE_LOG(LogFicsitTD, Log, TEXT("Sperrkasten bei %s wirkt: %s"), *It->GetActorLocation().ToCompactString(),
					bAufNetz ? *FString::Printf(TEXT("NEIN (Netz %.0f m daneben, Versatz %s)"), FVector::Dist(Auf.Location, It->GetActorLocation()) / 100.f,
						*((Auf.Location - It->GetActorLocation()) / 100.f).ToCompactString()) : TEXT("ja"));
			}
		}
		KlippenNachprobe();
		return;
	}
	TArray<UNavModifierComponent*> Mods;
	K->GetComponents<UNavModifierComponent>(Mods);
	for (UNavModifierComponent* M : Mods)
	{
		if (M && M->GetFName() == TEXT("TDKlippenNetz"))
		{
			M->DestroyComponent();
		}
	}
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		if (It->GetOwner() == K && It->Tags.Contains(TEXT("TDKlippenKasten")))
		{
			mKlippenStellen.RemoveAll([Ort = It->GetActorLocation()](const FVector& P) { return FVector::Dist(P, Ort) < 10.f; });
			It->Destroy();
		}
	}
	mKlippenGesperrt = FMath::Max(0, mKlippenGesperrt - 1);
	++mKlippenZurueck;
	UE_LOG(LogFicsitTD, Log, TEXT("Klippensperre zurueckgenommen (%d.): ohne die Klippe fehlt ein Frontweg - %s"), mKlippenZurueck, *FString::Join(Teile, TEXT(", ")));
}

void UTDWaveSubsystem::KlippenNachprobe()
{
	// Erst wenn der Umbau fuer alle Sperren bestaetigt ist, und nur in der Bauphase: in der Welle planen die Gegner selbst neu.
	// Nicht nach einer zurueckgenommenen Sperre (die Probe faende dieselbe Klippe wieder).
	if (mKlippenOffen > 0 || mLauf != ETDLauf::Aufbau || !mKern.IsValid())
	{
		return;
	}
	const int32 Hoechstens = (int32)TDBalance::Wert(TEXT("Gegner.KlippenNachproben"), 3.f);
	if (mKlippenNachproben >= Hoechstens)
	{
		if (Hoechstens > 0)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Klippen-Nachprobe vor Welle %d: Hoechstzahl %d erreicht, keine weitere Probe"), mWelle + 1, Hoechstens);
		}
		return;
	}
	++mKlippenNachproben;
	WaehleKlippenZaehler(mKern.Get());   // vor dem Vergleich: der Zaehler gehoert dem Kern dieses Laufs
	const int32 Vorher = mKlippenGesperrt;
	PruefeFrontenVorWelle(mWelle + 1);
	const int32 Neu = mKlippenGesperrt - Vorher;
	if (Neu > 0)
	{
		// der Wellenstart haelt weiter (mKlippenOffen > 0); die Wartezeit dafuer beginnt neu, bleibt aber als "gewartet" erkennbar
		if (mKlippenWarte > 0.f)
		{
			mKlippenWarte = 0.01f;
		}
		UE_LOG(LogFicsitTD, Log, TEXT("Klippen-Nachprobe %d vor Welle %d: der Weg nach dem Netzumbau fuehrt an %d weiteren Klippe(n) vorbei - gesperrt, der Wellenstart wartet auf den Umbau"),
			mKlippenNachproben, mWelle + 1, Neu);
		MarkiereFronten();
	}
	else if (mKlippenAbgelehnt > 0)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Klippen-Nachprobe %d vor Welle %d: keine weitere Sperre moeglich, %d Haengestellen bleiben offen (Hoechstzahl)"),
			mKlippenNachproben, mWelle + 1, mKlippenAbgelehnt);
	}
	else
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Klippen-Nachprobe %d vor Welle %d: Frontwege ohne weitere Klippe"), mKlippenNachproben, mWelle + 1);
	}
}

void UTDWaveSubsystem::MarkiereFronten()
{
	static const FString Kategorie = TEXT("FicsitTD Fronten");
	AFGMapManager* Karte = AFGMapManager::Get(GetWorld());
	if (!Karte || !GetWorld()->GetAuthGameMode())
	{
		return;
	}
	TArray<FMapMarker> Alle;
	Karte->GetMapMarkers(Alle);
	int32 Entfernt = 0;
	for (const FMapMarker& M : Alle)
	{
		if (M.CategoryName == Kategorie)
		{
			Karte->RemoveMapMarker(M);
			++Entfernt;
		}
	}
	if (mLauf == ETDLauf::Aus || mFronten.Num() == 0)
	{
		return;
	}
	// Symbol: Hog-Teile (Gegner); ohne Treffer bleibt das Standard-Symbol
	static int32 Symbol = INDEX_NONE;
	if (Symbol == INDEX_NONE)
	{
		AFGIconDatabaseSubsystem* Symbole = AFGIconDatabaseSubsystem::Get(GetWorld());
		UClass* Teile = LoadClass<UFGItemDescriptor>(nullptr, TEXT("/Game/FactoryGame/Resource/Parts/AnimalParts/Desc_HogParts.Desc_HogParts_C"));
		Symbol = Symbole && Teile ? Symbole->GetIconIDForTexture(UFGItemDescriptor::GetSmallIcon(Teile)) : INDEX_NONE;
		if (Symbol == INDEX_NONE)
		{
			Symbol = 0;
		}
	}
	const int32 Naechste = mLauf == ETDLauf::Welle ? FMath::Max(1, mWelle) : mWelle + 1;
	const int32 Aktiv = AktiveFrontenFuer(Naechste);
	int32 Gesetzt = 0;
	for (int32 i = 0; i < mFronten.Num() && i < KernMaxFronten; ++i)
	{
		// ab welcher Welle ist diese Front dabei?
		int32 Ab = 0;
		for (int32 w = Naechste; w <= Naechste + 3; ++w)
		{
			if (AktiveFrontenFuer(w) > i)
			{
				Ab = w;
				break;
			}
		}
		if (i >= Aktiv && Ab == 0)
		{
			continue;   // oeffnet erst spaeter
		}
		FMapMarker M;
		M.Location = mFronten[i].Ort;
		const FString Richtung = Himmelsrichtung(mFronten[i].Winkel);
		M.Name = i < Aktiv ? TDF(TEXT("Front %s"), TEXT("Front %s"), *Richtung) : TDF(TEXT("Front %s (ab Welle %d)"), TEXT("Front %s (from wave %d)"), *Richtung, Ab);
		M.CategoryName = Kategorie;
		M.MapMarkerType = ERepresentationType::RT_MapMarker;
		M.IconID = Symbol;
		M.Color = i < Aktiv ? FLinearColor(1.f, 0.12f, 0.05f) : FLinearColor(0.55f, 0.55f, 0.55f);
		M.Scale = 1.f;
		M.CompassViewDistance = ECompassViewDistance::CVD_Always;
		FMapMarker Neu;
		if (Karte->CanAddNewMapMarker() && Karte->AddNewMapMarker(M, Neu))
		{
			++Gesetzt;
		}
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Fronten-Marker: %d gesetzt, %d alte entfernt (naechste Welle %d, aktiv %d, Symbol %d)"), Gesetzt, Entfernt, Naechste, Aktiv, Symbol);
}

bool UTDWaveSubsystem::bStressSchutz = false;
bool UTDWaveSubsystem::bStressTuermeAus = false;
int32 UTDWaveSubsystem::GegnerToteGesamt = 0;
bool UTDWaveSubsystem::bStressOhneGeschoss = false;
bool UTDWaveSubsystem::bStressDrehenAus = false;
bool UTDWaveSubsystem::bStressSchattenAus = false;
bool UTDWaveSubsystem::bStressEffekteAus = false;
bool UTDWaveSubsystem::bStressDfAus = false;
float UTDWaveSubsystem::StressDrehtakt = 0.f;
int32 UTDWaveSubsystem::GeschosseGesamt = 0;

void UTDWaveSubsystem::Tick(float DeltaTime)
{
	// 01.12. L21 (Gegencheck 0.14): beim Mitspieler die Leistungsanzeige der Kraftwerke aus der Kapazitaet vom Server
	if (TDNetz::IstClient(this))
	{
		mStromUhr -= DeltaTime;
		if (mStromUhr <= 0.f)
		{
			mStromUhr = TDBalance::Wert(TEXT("Strom.Takt"), 2.f);
			FTDStrom::PflegeAnzeige(GetWorld());
		}
	}
	TD_NUR_SERVER()
	// 23.11. (Marius, Stromzweig): Kraftwerke je Brennstoff (TDStrom.cpp), alle Strom.Takt s
	mStromUhr -= DeltaTime;
	if (mStromUhr <= 0.f)
	{
		mStromUhr = TDBalance::Wert(TEXT("Strom.Takt"), 2.f);
		FTDStrom::Pflege(GetWorld());   // auch im Modus Aus: setzt dort die Grundleistung zurueck
	}
	// 02.12.2026 (Marius, Entscheidung 11): Akku ruht in der Bauphase von Einsatz und Endlos (kein Laden, kein Entladen), in der Welle
	// puffert er Spitzen. Modus Aus, Freies Spiel (auch mit Abwehr/Bohrung), Einsatz-Ende und Welt frei: Zustand des Spiels.
	// Sofort beim Wechsel Bauphase/Welle, sonst alle Strom.Akku.Takt s (faengt neue Akkus und vom Spiel wieder eingeschaltete).
	{
		const UTDEinsatzSubsystem* AkkuEinsatz = GetWorld() ? GetWorld()->GetSubsystem<UTDEinsatzSubsystem>() : nullptr;
		const bool bRuhen = TDBalance::Wert(TEXT("Strom.AkkuNurInWelle"), 1.f) > 0.f && AkkuEinsatz && AkkuEinsatz->IstAktiv() && !AkkuEinsatz->IstFrei()
			&& mLauf == ETDLauf::Aufbau && !mBohrung;
		mAkkuUhr -= DeltaTime;
		if (bRuhen != mAkku.bRuht || (bRuhen && mAkkuUhr <= 0.f))
		{
			mAkkuUhr = TDBalance::Wert(TEXT("Strom.Akku.Takt"), 0.5f);
			FTDStrom::PflegeAkkus(GetWorld(), bRuhen, mAkku);
		}
	}
	// 23.11. (Gegencheck Konzept R4-E): im Modus Aus keine Dauerarbeit fuer MAM-Karten und Turmstatus. Alle 2 s pruefen,
	// ob der Modus aktiv ist (ModAktiv sieht auch einen von Hand gestarteten Einsatz). Welle, Rezepte und Lauf laufen weiter.
	mModusUhr -= DeltaTime;
	if (mModusUhr <= 0.f)
	{
		mModusUhr = 2.f;
		mModusAktiv = UTDKernplatz::ModAktiv(this);
	}
	// 0.65: Statuskarten im MAM (erforschbar / gesperrt ab Welle / Voraussetzung) einmal je Sekunde nachfuehren
	mMamTakt -= DeltaTime;
	if (mMamTakt <= 0.f && mModusAktiv)
	{
		mMamTakt = 1.f;
		TDForschung::AktualisiereMamKarten(this);
	}
	// T4: Boss-Huelle pulsiert; Balken weg, wenn kein Boss mehr lebt
	if (mBosse.Num() > 0)
	{
		mBossPuls += DeltaTime;
		// Puls um die eingestellte Leuchtstaerke der jeweiligen Art (Optik.<Familie>.Boss.Leuchten), Ausschlag Optik.Puls
		const float Puls = 1.f + TDBalance::Wert(TEXT("Optik.Puls"), 0.3f) * FMath::Sin(mBossPuls * 3.f);
		for (const TPair<FString, TObjectPtr<UMaterialInstanceDynamic>>& H : mHuellen)
		{
			if (H.Value && H.Key.StartsWith(TEXT("Boss.")))
			{
				const float Basis = TDBalance::Wert(FString::Printf(TEXT("Optik.%s.Boss.Leuchten"), *H.Key.Mid(5)), 0.5f);
				H.Value->SetScalarParameterValue(TEXT("Staerke"), Basis * Puls);
			}
		}
		const bool bLebt = mBosse.ContainsByPredicate([](const TWeakObjectPtr<AFGCreature>& B) { return B.IsValid() && B->IsAliveAndWell(); });
		if (!bLebt && !NachschubHatBoss())
		{
			mBossPuls = 0.f;
			if (mBossBalken)
			{
				Ansage(TD_ZWEI(TDF(TEXT("BOSS BESIEGT: %s!"), TEXT("BOSS DEFEATED: %s!"), *mBossName.Jetzt())));
			}
			EntferneBossBalken();
		}
	}
	MesseBild();
	StressTick();
	LaufTick(DeltaTime);
	if (!mRezepteFreigeschaltet)
	{
		mZeitBisRezeptVersuch -= DeltaTime;
		if (mZeitBisRezeptVersuch <= 0.f)
		{
			mZeitBisRezeptVersuch = 2.f;
			SchalteRezepteFrei();
		}
	}
	mTestMauern.RemoveAll([](const TWeakObjectPtr<ATDTestWall>& Weak) { return !Weak.IsValid(); });
	if (mGegner.Num() == 0)
	{
		// Ohne Welle trotzdem alle 10 s den Turmstatus loggen (Diagnose: warum schiesst er nicht?)
		mZeitBisLog -= DeltaTime;
		if (mZeitBisLog <= 0.f && mModusAktiv)   // 23.11. R4-E: nicht im Modus Aus
		{
			mZeitBisLog = 10.f;
			for (const FString& Line : GetWallStatusLines())
			{
				if (Line.StartsWith(TEXT("Turm")))
				{
					UE_LOG(LogFicsitTD, Log, TEXT("%s"), *Line);
				}
			}
		}
		return;
	}
	mZeitBisSteuerung -= DeltaTime;
	if (mZeitBisSteuerung <= 0.f)
	{
		mZeitBisSteuerung = 1.f;
		SteuereKreaturen();
	}
	// Alle 5 s Status ins Log, damit der Verlauf ohne Chat nachvollziehbar ist
	mZeitBisLog -= DeltaTime;
	if (mZeitBisLog <= 0.f)
	{
		mZeitBisLog = 5.f;
		for (const FString& Line : GetStatusLines())
		{
			UE_LOG(LogFicsitTD, Log, TEXT("%s"), *Line);
		}
	}
}

void UTDWaveSubsystem::StarteBildMessung()
{
	if (!mPhasenAngemeldet && GetWorld() && GetWorld()->PersistentLevel)
	{
		mPhasenAngemeldet = true;
		mBeginnHandle = FCoreDelegates::OnBeginFrame.AddUObject(this, &UTDWaveSubsystem::PhasenBildBeginn);
		mEndeHandle = FCoreDelegates::OnEndFrame.AddWeakLambda(this, [this]() { Stempel(7); });
		mWeltStartHandle = FWorldDelegates::OnWorldTickStart.AddWeakLambda(this, [this](UWorld* W, ELevelTick, float) { if (W == GetWorld()) Stempel(1); });
		mWeltEndeHandle = FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(this, [this](UWorld* W, ELevelTick, float) { if (W == GetWorld()) Stempel(6); });
		const ETickingGroup Gruppen[] = { TG_PrePhysics, TG_DuringPhysics, TG_PostPhysics, TG_PostUpdateWork };
		for (int32 i = 0; i < 4; ++i)
		{
			FTDPhasenSonde* S = new FTDPhasenSonde();
			S->Ziel = this;
			S->Phase = 2 + i;
			S->bCanEverTick = true;
			S->bTickEvenWhenPaused = true;
			S->bHighPriority = true;
			S->TickGroup = Gruppen[i];
			S->EndTickGroup = Gruppen[i];
			S->RegisterTickFunction(GetWorld()->PersistentLevel);
			mSonden.Add(S);
		}
	}
	static bool bGcAngemeldet = false;
	if (!bGcAngemeldet)
	{
		bGcAngemeldet = true;
		FCoreUObjectDelegates::GetPostGarbageCollect().AddLambda([]() { ++GTDSpeicherbereinigungen; });
	}
	mBildMessung = true;
	mBildZeiten.Reset();
	mLetztesBild = FPlatformTime::Seconds();
	mHirnStart = TDLeistung::HirnZyklen;
	mTurmStart = TDLeistung::TurmZyklen;
	mMaxLebend = 0;
	mSpielSumme = mRenderSumme = mGpuSumme = 0.0;
	mSpielMax = mRenderMax = mGpuMax = 0.f;
	mToteStart = GegnerToteGesamt;
	mMessBeginn = mLetztesBild;
	mAbschnittEnde = mLetztesBild + 5.0;
	SetzeAbschnittZurueck();
	mZeitleiste.Reset();
	FMemory::Memzero(mPhaseNormal, sizeof(mPhaseNormal));
	FMemory::Memzero(mPhaseRuckel, sizeof(mPhaseRuckel));
	mPhaseNormalBilder = mPhaseRuckelBilder = 0;
	FMemory::Memzero(mTeilNormal, sizeof(mTeilNormal));
	mTickNormal.Reset();
	mTickRuckel.Reset();
	FMemory::Memzero(mTeilRuckel, sizeof(mTeilRuckel));
	mSchadenStart = TDLeistung::SchadenZyklen;
	mGeschossStart = TDLeistung::GeschossZyklen;
	mGeschosseStart = GeschosseGesamt;
}

void UTDWaveSubsystem::MesseBild()
{
	if (!mBildMessung)
	{
		return;
	}
	const double Jetzt = FPlatformTime::Seconds();
	const float BildMs = static_cast<float>((Jetzt - mLetztesBild) * 1000.0);
	if (mBildZeiten.Num() < 200000)
	{
		mBildZeiten.Add(BildMs);
	}
	mAbschnittRuckler += BildMs > 50.f ? 1 : 0;
	mAbschnittMax = FMath::Max(mAbschnittMax, BildMs);
	if (Jetzt >= mAbschnittEnde)
	{
		SchliesseAbschnitt(Jetzt);
	}
	mLetztesBild = Jetzt;
	// Engine-Zeiten des letzten fertigen Bilds (gesetzt in FViewport::Draw bzw. vom RHI)
	const float Spiel = static_cast<float>(FPlatformTime::ToMilliseconds(GGameThreadTime));
	const float Render = static_cast<float>(FPlatformTime::ToMilliseconds(GRenderThreadTime));
	const float Gpu = static_cast<float>(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
	mSpielSumme += Spiel;
	mRenderSumme += Render;
	mGpuSumme += Gpu;
	mSpielMax = FMath::Max(mSpielMax, Spiel);
	mRenderMax = FMath::Max(mRenderMax, Render);
	mGpuMax = FMath::Max(mGpuMax, Gpu);
	int32 Lebend = 0, Sicht = 0;
	FVector Mitte = FVector::ZeroVector;
	const float Weltzeit = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	for (const FTDWellenGegner& G : mGegner)
	{
		const AFGCreature* K = G.Kreatur.Get();
		if (!K || !K->IsAliveAndWell())
		{
			continue;
		}
		++Lebend;
		Mitte += K->GetActorLocation();
		// T2g: im Hauptbild gezeichnet (nicht nur Schatten) in den letzten 0,1 s
		const USkeletalMeshComponent* Modell = K->GetMesh();
		Sicht += Modell && Weltzeit - Modell->GetLastRenderTimeOnScreen() < 0.1f ? 1 : 0;
	}
	mMaxLebend = FMath::Max(mMaxLebend, Lebend);
	++mAbschnittBilder;
	mSichtSumme += Sicht;
	mSichtMax = FMath::Max(mSichtMax, Sicht);
	if (BildMs > 50.f)
	{
		mRucklerSichtSumme += Sicht;
		++mRucklerBilder;
		mRSpiel += Spiel;
		mRRender += Render;
		mRGpu += Gpu;
		mRLaden += IsAsyncLoading() ? 1 : 0;
	}
	const APlayerCameraManager* Kamera = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (Kamera && Lebend > 0)
	{
		const FVector Zu = (Mitte / Lebend - Kamera->GetCameraLocation()).GetSafeNormal2D();
		const FVector Blick = Kamera->GetCameraRotation().Vector().GetSafeNormal2D();
		if (!Zu.IsNearlyZero() && !Blick.IsNearlyZero())
		{
			mBlickSumme += FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Zu, Blick), -1.f, 1.f)));
			++mBlickBilder;
		}
	}
}

void UTDWaveSubsystem::Stempel(int32 Phase)
{
	if (Phase >= 0 && Phase < PhasenAnzahl)
	{
		mStempel[Phase] = FPlatformTime::Seconds();
		mStempelGesetzt[Phase] = true;
	}
}

void UTDWaveSubsystem::LeseTeile(double* Ziel) const
{
	Ziel[0] = FPlatformTime::ToMilliseconds64(TDLeistung::BewegungZyklen.load());
	Ziel[1] = FPlatformTime::ToMilliseconds64(TDLeistung::ControllerZyklen.load());
	Ziel[2] = FPlatformTime::ToMilliseconds64(TDLeistung::KreaturZyklen.load());
	Ziel[3] = FPlatformTime::ToMilliseconds64(TDLeistung::SkelettZyklen.load());
	Ziel[4] = TDLeistung::BewegungTicks.load();
	Ziel[5] = TDLeistung::Durchdringung.load();
	Ziel[6] = TDLeistung::Feststecken.load();
}

FString UTDWaveSubsystem::TickKlassenText() const
{
	const double N = FMath::Max(mPhaseNormalBilder, 1);
	const double R = FMath::Max(mPhaseRuckelBilder, 1);
	struct FEintrag { const UClass* Klasse; double Normal; double Ruckel; };
	TArray<FEintrag> Liste;
	double SummeN = 0.0, SummeR = 0.0;
	TSet<const UClass*> Klassen;
	for (const TPair<const UClass*, uint64>& P : mTickNormal) Klassen.Add(P.Key);
	for (const TPair<const UClass*, uint64>& P : mTickRuckel) Klassen.Add(P.Key);
	for (const UClass* K : Klassen)
	{
		const uint64* ZN = mTickNormal.Find(K);
		const uint64* ZR = mTickRuckel.Find(K);
		FEintrag E{ K, ZN ? FPlatformTime::ToMilliseconds64(*ZN) / N : 0.0, ZR ? FPlatformTime::ToMilliseconds64(*ZR) / R : 0.0 };
		SummeN += E.Normal;
		SummeR += E.Ruckel;
		Liste.Add(E);
	}
	FString Text = FString::Printf(TEXT("Summe normal %.1f / Ruckler %.1f (%d Klassen); Mehraufwand im Ruckler:"), SummeN, SummeR, Liste.Num());
	Liste.Sort([](const FEintrag& A, const FEintrag& B) { return A.Ruckel - A.Normal > B.Ruckel - B.Normal; });
	for (int32 i = 0; i < FMath::Min(12, Liste.Num()); ++i)
	{
		Text += FString::Printf(TEXT(" %s %.2f->%.2f;"), Liste[i].Klasse ? *Liste[i].Klasse->GetName() : TEXT("?"), Liste[i].Normal, Liste[i].Ruckel);
	}
	Text += TEXT(" Teuerste normal:");
	Liste.Sort([](const FEintrag& A, const FEintrag& B) { return A.Normal > B.Normal; });
	for (int32 i = 0; i < FMath::Min(8, Liste.Num()); ++i)
	{
		Text += FString::Printf(TEXT(" %s %.2f;"), Liste[i].Klasse ? *Liste[i].Klasse->GetName() : TEXT("?"), Liste[i].Normal);
	}
	return Text;
}

FString UTDWaveSubsystem::TeileText(const double* Summen, int32 Bilder) const
{
	static const TCHAR* const Namen[] = { TEXT("Bewegung"), TEXT("Controller"), TEXT("Kreatur"), TEXT("Skelett"), TEXT("Bewegungs-Ticks"), TEXT("Durchdringung"), TEXT("Feststecken") };
	FString Text;
	for (int32 i = 0; i < TeileAnzahl; ++i)
	{
		const double Wert = Bilder > 0 ? Summen[i] / Bilder : 0.0;
		Text += i < 4 ? FString::Printf(TEXT("%s%s %.2f ms"), i ? TEXT(", ") : TEXT(""), Namen[i], Wert)
			: FString::Printf(TEXT(", %s %.1f"), Namen[i], Wert);
	}
	return Text;
}

void UTDWaveSubsystem::PhasenBildBeginn()
{
	const double Jetzt = FPlatformTime::Seconds();
	double TeilJetzt[TeileAnzahl];
	LeseTeile(TeilJetzt);
	bool bVollstaendig = mStempelGesetzt[0];
	for (int32 i = 1; i < PhasenAnzahl && bVollstaendig; ++i)
	{
		bVollstaendig = mStempelGesetzt[i] && mStempel[i] >= mStempel[i - 1];
	}
	if (bVollstaendig && mBildMessung && Jetzt >= mStempel[PhasenAnzahl - 1])
	{
		const bool bRuckler = (Jetzt - mStempel[0]) * 1000.0 > 50.0;
		double* Summe = bRuckler ? mPhaseRuckel : mPhaseNormal;
		for (int32 i = 0; i < PhasenAnzahl; ++i)
		{
			const double Ende = i + 1 < PhasenAnzahl ? mStempel[i + 1] : Jetzt;
			const double Ms = (Ende - mStempel[i]) * 1000.0;
			Summe[i] += Ms;
			if (bRuckler)
			{
				mAbschnittPhaseRuckel[i] += Ms;
			}
		}
		TMap<const UClass*, uint64>& TickSumme = bRuckler ? mTickRuckel : mTickNormal;
		for (const TPair<const UClass*, uint64>& P : TDLeistung::TickJeKlasse)
		{
			TickSumme.FindOrAdd(P.Key) += P.Value;
		}
		double* TeilSumme = bRuckler ? mTeilRuckel : mTeilNormal;
		for (int32 i = 0; i < TeileAnzahl; ++i)
		{
			const double D = TeilJetzt[i] - mTeilVorher[i];
			TeilSumme[i] += D;
			if (bRuckler)
			{
				mAbschnittTeilRuckel[i] += D;
			}
		}
		++(bRuckler ? mPhaseRuckelBilder : mPhaseNormalBilder);
		mAbschnittPhaseRuckelBilder += bRuckler ? 1 : 0;
	}
	FMemory::Memcpy(mTeilVorher, TeilJetzt, sizeof(mTeilVorher));
	TDLeistung::TickJeKlasse.Reset();
	TDLeistung::bTickProfil = mBildMessung;
	FMemory::Memzero(mStempelGesetzt, sizeof(mStempelGesetzt));
	mStempel[0] = Jetzt;
	mStempelGesetzt[0] = true;
}

FString UTDWaveSubsystem::PhasenText(const double* Summen, int32 Bilder) const
{
	FString Text;
	for (int32 i = 0; i < PhasenAnzahl; ++i)
	{
		Text += FString::Printf(TEXT("%s%s %.1f"), i ? TEXT(", ") : TEXT(""), GTDPhasenNamen[i], Bilder > 0 ? Summen[i] / Bilder : 0.0);
	}
	return Text;
}

void UTDWaveSubsystem::Deinitialize()
{
	FCoreDelegates::OnBeginFrame.Remove(mBeginnHandle);
	FCoreDelegates::OnEndFrame.Remove(mEndeHandle);
	FWorldDelegates::OnWorldTickStart.Remove(mWeltStartHandle);
	FWorldDelegates::OnWorldPostActorTick.Remove(mWeltEndeHandle);
	for (FTDPhasenSonde* S : mSonden)
	{
		S->UnRegisterTickFunction();
		delete S;
	}
	mSonden.Reset();
	mPhasenAngemeldet = false;
	Super::Deinitialize();
}

void UTDWaveSubsystem::SetzeAbschnittZurueck()
{
	mAbschnittRuckler = 0;
	mAbschnittMax = 0.f;
	mAbschnittBilder = 0;
	mSichtSumme = 0.0;
	mSichtMax = 0;
	mRucklerSichtSumme = 0.0;
	mRucklerBilder = 0;
	mRSpiel = mRRender = mRGpu = 0.0;
	FMemory::Memzero(mAbschnittPhaseRuckel, sizeof(mAbschnittPhaseRuckel));
	FMemory::Memzero(mAbschnittTeilRuckel, sizeof(mAbschnittTeilRuckel));
	mAbschnittPhaseRuckelBilder = 0;
	mRLaden = 0;
	mGcStart = GTDSpeicherbereinigungen;
	mBlickSumme = 0.0;
	mBlickBilder = 0;
}

void UTDWaveSubsystem::SchliesseAbschnitt(double Jetzt)
{
	const ATDDefenseCore* Kern = mKern.Get();
	float Naechste = -1.f;
	int32 Lebend = 0, Anlauf = 0, Angriff = 0;
	for (const FTDWellenGegner& G : mGegner)
	{
		const AFGCreature* K = G.Kreatur.Get();
		if (!K || !K->IsAliveAndWell())
		{
			continue;
		}
		++Lebend;
		if (Kern)
		{
			const float D = FVector::Dist2D(K->GetActorLocation(), Kern->GetActorLocation()) / 100.f;
			Naechste = Naechste < 0.f ? D : FMath::Min(Naechste, D);
		}
		if (const UTDGegnerHirn* Hirn = UTDGegnerHirn::Von(K))
		{
			Anlauf += Hirn->GetPhase() == ETDHirnPhase::Anlauf ? 1 : 0;
			Angriff += Hirn->GetPhase() == ETDHirnPhase::Angriff ? 1 : 0;
		}
	}
	// T2g: Tuerme im Bild, Abstand Spieler-Kern
	int32 TuermeSicht = 0;
	const float Weltzeit = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	for (TActorIterator<ATDTurretBase> It(GetWorld()); It; ++It)
	{
		bool bGesehen = false;
		It->ForEachComponent<UPrimitiveComponent>(false, [&](const UPrimitiveComponent* P)
		{
			bGesehen = bGesehen || Weltzeit - P->GetLastRenderTimeOnScreen() < 0.2f;
		});
		TuermeSicht += bGesehen ? 1 : 0;
	}
	const APawn* Spieler = UGameplayStatics::GetPlayerPawn(this, 0);
	float NahSpieler = -1.f;
	if (Spieler)
	{
		for (const FTDWellenGegner& G : mGegner)
		{
			const AFGCreature* K = G.Kreatur.Get();
			if (K && K->IsAliveAndWell())
			{
				const float D = FVector::Dist2D(K->GetActorLocation(), Spieler->GetActorLocation()) / 100.f;
				NahSpieler = NahSpieler < 0.f ? D : FMath::Min(NahSpieler, D);
			}
		}
	}
	const double RB = FMath::Max(mRucklerBilder, 1);
	FString Zerlegung = mRucklerBilder > 0
		? FString::Printf(TEXT(" rS%.0f/R%.0f/G%.0f lad%d"), mRSpiel / RB, mRRender / RB, mRGpu / RB, mRLaden) : FString();
	if (mAbschnittPhaseRuckelBilder > 0)
	{
		// T2i: groesste Phase in den Ruckel-Bildern dieses Abschnitts
		int32 Groesste = 0;
		for (int32 i = 1; i < PhasenAnzahl; ++i)
		{
			Groesste = mAbschnittPhaseRuckel[i] > mAbschnittPhaseRuckel[Groesste] ? i : Groesste;
		}
		const double N = mAbschnittPhaseRuckelBilder;
		Zerlegung += FString::Printf(TEXT(" phase:%s %.0fms teile:B%.0f/C%.0f/K%.0f/S%.0f dr%.0f fest%.0f"), GTDPhasenNamen[Groesste], mAbschnittPhaseRuckel[Groesste] / N,
			mAbschnittTeilRuckel[0] / N, mAbschnittTeilRuckel[1] / N, mAbschnittTeilRuckel[2] / N, mAbschnittTeilRuckel[3] / N, mAbschnittTeilRuckel[5] / N, mAbschnittTeilRuckel[6] / N);
	}
	const float SpielerKern = Spieler && Kern ? FVector::Dist2D(Spieler->GetActorLocation(), Kern->GetActorLocation()) / 100.f : -1.f;
	mZeitleiste.Add(FString::Printf(TEXT("%.0fs R%d max%.0f nah%.0fm lebt%d anl%d angr%d sicht%.0f/%d rsicht%.0f blick%.0f tuerme%d sp%.0fm nahsp%.0fm gc%d%s"),
		Jetzt - mMessBeginn, mAbschnittRuckler, mAbschnittMax, Naechste, Lebend, Anlauf, Angriff,
		mAbschnittBilder > 0 ? mSichtSumme / mAbschnittBilder : 0.0, mSichtMax,
		mRucklerBilder > 0 ? mRucklerSichtSumme / mRucklerBilder : -1.0,
		mBlickBilder > 0 ? mBlickSumme / mBlickBilder : -1.0, TuermeSicht, SpielerKern, NahSpieler, GTDSpeicherbereinigungen - mGcStart, *Zerlegung));
	SetzeAbschnittZurueck();
	mAbschnittEnde = Jetzt + 5.0;
}

void UTDWaveSubsystem::MeldeZeitleiste(const FString& Anlass)
{
	if (mAbschnittRuckler > 0 || mAbschnittMax > 0.f)
	{
		SchliesseAbschnitt(mLetztesBild);
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Bildphasen %s (ms je Bild, Mittel; Vorlauf=Eingabe/Streaming, Weltstart=bis PrePhysics, VorPhysik=TG_PrePhysics, Physik=TG_DuringPhysics+EndPhysics, NachPhysik+Timer=TG_PostPhysics bis PostUpdateWork, Nacharbeit=TG_PostUpdateWork, Zeichnen=Weltende bis Bildende, Bildwechsel=Bildende bis naechster Beginn): normal (%d Bilder) %s | Ruckler (%d Bilder) %s"),
		*Anlass, mPhaseNormalBilder, *PhasenText(mPhaseNormal, mPhaseNormalBilder), mPhaseRuckelBilder, *PhasenText(mPhaseRuckel, mPhaseRuckelBilder));
	UE_LOG(LogFicsitTD, Log, TEXT("Tick-Klassen %s (ms je Bild, nur Spiel-Thread, inklusive Warten): %s"), *Anlass, *TickKlassenText());
	UE_LOG(LogFicsitTD, Log, TEXT("Gegner-Ticks %s (je Bild, inklusive Warten, nur Wellengegner): normal %s | Ruckler %s"),
		*Anlass, *TeileText(mTeilNormal, mPhaseNormalBilder), *TeileText(mTeilRuckel, mPhaseRuckelBilder));
	UE_LOG(LogFicsitTD, Log, TEXT("Zeitleiste %s (je 5 s: Ruckler >50 ms, schlechtestes Bild ms, naechster Gegner zum Kern, lebend, im Anlauf, im Angriff, Gegner im Bild Mittel/Max, Gegner im Bild bei Rucklern, Blickwinkel zur Gegnermitte Grad, Tuerme im Bild, Spieler zum Kern, naechster Gegner zum Spieler, Speicherbereinigungen; bei Rucklern Spiel/Render/Grafik ms je Ruckel-Bild und Ruckel-Bilder waehrend Nachladen): %s"),
		*Anlass, *FString::Join(mZeitleiste, TEXT(" | ")));
}

UTDWaveSubsystem::FTDBildWerte UTDWaveSubsystem::BildWerte() const
{
	FTDBildWerte W;
	W.Bilder = mBildZeiten.Num();
	W.MaxLebend = mMaxLebend;
	if (W.Bilder == 0)
	{
		return W;
	}
	TArray<float> Sortiert = mBildZeiten;
	Sortiert.Sort();
	double Summe = 0.0;
	for (const float Z : Sortiert)
	{
		Summe += Z;
		W.Ruckler += Z > 50.f ? 1 : 0;
	}
	W.Mittel = static_cast<float>(Summe / W.Bilder);
	W.P95 = Sortiert[FMath::Min(W.Bilder - 1, FMath::FloorToInt(0.95f * W.Bilder))];
	W.Max = Sortiert.Last();
	const double MsJeZyklus = FPlatformTime::GetSecondsPerCycle64() * 1000.0 / W.Bilder;
	W.HirnMs = static_cast<float>((TDLeistung::HirnZyklen - mHirnStart) * MsJeZyklus);
	W.TurmMs = static_cast<float>((TDLeistung::TurmZyklen - mTurmStart) * MsJeZyklus);
	W.SpielMs = static_cast<float>(mSpielSumme / W.Bilder);
	W.RenderMs = static_cast<float>(mRenderSumme / W.Bilder);
	W.GpuMs = static_cast<float>(mGpuSumme / W.Bilder);
	W.SpielMax = mSpielMax;
	W.RenderMax = mRenderMax;
	W.GpuMax = mGpuMax;
	W.Tote = GegnerToteGesamt - mToteStart;
	W.SchadenMs = static_cast<float>((TDLeistung::SchadenZyklen - mSchadenStart) * MsJeZyklus);
	W.GeschossMs = static_cast<float>((TDLeistung::GeschossZyklen - mGeschossStart) * MsJeZyklus);
	W.Geschosse = GeschosseGesamt - mGeschosseStart;
	return W;
}

void UTDWaveSubsystem::MeldeKreaturen(const FString& Anlass) const
{
	int32 Lebend = 0, Tot = 0, Unsere = 0;
	for (TActorIterator<AFGCreature> It(GetWorld()); It; ++It)
	{
		(It->IsAliveAndWell() ? Lebend : Tot)++;
		Unsere += It->Tags.Contains(TEXT("FicsitTD")) ? 1 : 0;
	}
	int32 Limit = -1;
	if (AFGCreatureSubsystem* Kreaturen = AFGCreatureSubsystem::Get(GetWorld()))
	{
		if (const FIntProperty* Feld = FindFProperty<FIntProperty>(AFGCreatureSubsystem::StaticClass(), TEXT("mMaxNumCreatures")))
		{
			Limit = Feld->GetPropertyValue_InContainer(Kreaturen);
		}
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Kreaturen (%s): %d lebend, %d tot (Koerper liegen noch), davon %d von FicsitTD; Spiel-Limit mMaxNumCreatures %d"),
		*Anlass, Lebend, Tot, Unsere, Limit);
}

bool UTDWaveSubsystem::StarteStress(ATDDefenseCore* Kern, const TArray<int32>& Stufen, float LPFaktor, float Sekunden, const FString& Art, float SterbenJeSekunde, FString& Meldung)
{
	if (!Kern)
	{
		Meldung = TDT(TEXT("Kein Abwehrkern gebaut."), TEXT("No Defense Core built."));
		return false;
	}
	if (mLauf == ETDLauf::Welle || mStressPhase != 0)
	{
		Meldung = mStressPhase != 0 ? TDT(TEXT("Stresstest läuft schon (/td kern stress stop)."), TEXT("Stress test already running (/td kern stress stop).")) : TDT(TEXT("Erst nach der Welle (Stresstest nur in der Bauphase oder ohne Lauf)."), TEXT("Only after the wave (stress test only in the build phase or without a run)."));
		return false;
	}
	FrontenFuer(Kern);
	if (mFronten.Num() == 0)
	{
		Meldung = TDT(TEXT("Keine Front gefunden (/td kern fronten neu)."), TEXT("No front found (/td kern fronten neu)."));
		return false;
	}
	if (mLauf == ETDLauf::Aus)
	{
		mKern = Kern;   // SpawneGruppe braucht den Kern fuer Weg und Gehirn
	}
	mStressStufen = Stufen;
	mStressIndex = 0;
	mStressLP = LPFaktor;
	mStressSekunden = Sekunden;
	mStressArt = Art;
	mStressSterben = FMath::Max(0.f, SterbenJeSekunde);
	mStressSterbenRest = 0.f;
	mStressErgebnis.Reset();
	mStressPhase = 2;   // erste Stufe sofort im naechsten Tick
	mStressEnde = 0.0;
	bStressSchutz = true;
	MeldeKreaturen(TEXT("Stresstest Start"));
	{
		// T2e: welche Schatten-/Licht-Technik die Engine gerade nutzt
		FString Render;
		for (const TCHAR* Name : { TEXT("r.Shadow.Virtual.Enable"), TEXT("r.Shadow.Virtual.Cache"), TEXT("r.DynamicGlobalIlluminationMethod"), TEXT("r.ReflectionMethod"), TEXT("r.Nanite"), TEXT("r.ShadowQuality"),
			TEXT("r.GenerateMeshDistanceFields"), TEXT("r.DistanceFieldAO"), TEXT("r.DistanceFieldShadowing"), TEXT("r.AOGlobalDistanceField"), TEXT("r.DFShadowQuality"), TEXT("r.Shadow.CSMCaching") })
		{
			const IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Name);
			Render += FString::Printf(TEXT("%s%s=%s"), Render.IsEmpty() ? TEXT("") : TEXT(", "), Name, V ? *V->GetString() : TEXT("-"));
		}
		int32 Tuerme = 0;
		for (TActorIterator<ATDTurretBase> It(GetWorld()); It; ++It)
		{
			++Tuerme;
		}
		UE_LOG(LogFicsitTD, Log, TEXT("Render (Stresstest Start): %s; %d Tuerme"), *Render, Tuerme);
	}
	Meldung = TDF(TEXT("Stresstest: %d Stufen je %.0f s an %s, Gegner x%.0f LP, kein Schaden am Kern/Mauern, Abschüsse zählen nicht. Bitte nahe am Kern bleiben und nicht bauen."),
		TEXT("Stress test: %d stages of %.0f s each at %s, enemies x%.0f HP, no damage to Core/walls, kills do not count. Please stay near the Core and do not build."),
		Stufen.Num(), Sekunden, *FrontName(0), LPFaktor);
	return true;
}

void UTDWaveSubsystem::RaeumeStress()
{
	int32 Weg = 0;
	for (const TWeakObjectPtr<AFGCreature>& G : mStressGegner)
	{
		if (AFGCreature* K = G.Get())
		{
			K->Destroy();
			++Weg;
		}
	}
	mGegner.RemoveAll([](const FTDWellenGegner& G) { return !G.Kreatur.IsValid() || G.Kreatur->IsActorBeingDestroyed(); });
	mStressGegner.Reset();
	UE_LOG(LogFicsitTD, Log, TEXT("Stresstest: %d Gegner entfernt"), Weg);
}

void UTDWaveSubsystem::StoppeStress(const FString& Grund)
{
	if (mStressPhase == 0)
	{
		return;
	}
	mBildMessung = false;
	RaeumeStress();
	mStressPhase = 0;
	bStressSchutz = false;
	bStressTuermeAus = false;
	bStressOhneGeschoss = false;
	bStressDrehenAus = false;
	bStressSchattenAus = false;
	bStressEffekteAus = false;
	bStressDfAus = false;
	StressDrehtakt = 0.f;
	UTDGegnerHirn::bAngriffAus = false;
	UTDGegnerHirn::AnimNurSichtbarErzwungen = -1;
	UTDGegnerHirn::KollisionErzwungen = -1;
	UTDGegnerHirn::RagdollErzwungen = -1;
	Ansage(Grund);
	for (const FString& Zeile : mStressErgebnis)
	{
		Ansage(Zeile);
	}
}

void UTDWaveSubsystem::StressTick()
{
	if (mStressPhase == 0)
	{
		return;
	}
	const double Jetzt = FPlatformTime::Seconds();
	if (mStressPhase == 1 && mStressSterben > 0.f)
	{
		// Tode ohne Schuesse: je Sekunde N Stress-Gegner mit einem Schlag toeten (normaler Todesablauf des Spiels)
		mStressSterbenRest += static_cast<float>(Jetzt - mStressLetzterTick) * mStressSterben;
		for (const TWeakObjectPtr<AFGCreature>& G : mStressGegner)
		{
			if (mStressSterbenRest < 1.f)
			{
				break;
			}
			if (AFGCreature* K = G.Get(); K && K->IsAliveAndWell())
			{
				UGameplayStatics::ApplyDamage(K, 1.0e7f, nullptr, nullptr, UDamageType::StaticClass());
				mStressSterbenRest -= 1.f;
			}
		}
		mStressSterbenRest = FMath::Min(mStressSterbenRest, 1.f);
	}
	mStressLetzterTick = Jetzt;
	if (Jetzt < mStressEnde)
	{
		return;
	}
	if (mStressPhase == 1)
	{
		// Stufe fertig: auswerten, Gegner entfernen, kurze Pause
		const FTDBildWerte W = BildWerte();
		mBildMessung = false;
		MeldeZeitleiste(FString::Printf(TEXT("Stresstest %d Gegner"), mStressStufen[mStressIndex]));
		int32 Lebend = 0;
		for (const TWeakObjectPtr<AFGCreature>& G : mStressGegner)
		{
			Lebend += G.IsValid() && G->IsAliveAndWell() ? 1 : 0;
		}
		const int32 N = mStressStufen[mStressIndex];
		MeldeKreaturen(FString::Printf(TEXT("Stresstest %d Gegner, Ende"), N));
		UE_LOG(LogFicsitTD, Log, TEXT("Stresstest %d Gegner [%s, Animation %s, Kollision %s, Ragdoll %s, Tuerme %s, Geschosse %s, Angriff %s, Drehen %s, Drehtakt %.0f/s, Turmschatten %s, Distanzfeld %s, Effekte %s, Toeten %.1f/s]: %d Tode; Treffer (Spiel) %.2f ms, Geschosse %.2f ms (%d Stueck); Engine je Bild: Spiel-Thread %.1f ms (max %.0f), Render-Thread %.1f ms (max %.0f), Grafikkarte %.1f ms (max %.0f); %d Bilder in %.0f s, Bildzeit Mittel %.1f ms (%.0f FPS), 95 %% unter %.1f ms, max %.1f ms, %d Bilder ueber 50 ms; eigener Code je Bild: Gegnerhirn %.2f ms, Tuerme %.2f ms; am Ende %d lebend"),
			N, *mStressArt,
			(UTDGegnerHirn::AnimNurSichtbarErzwungen >= 0 ? UTDGegnerHirn::AnimNurSichtbarErzwungen > 0 : TDBalance::Wert(TEXT("Leistung.AnimNurSichtbar"), 1.f) > 0.5f) ? TEXT("nur sichtbar") : TEXT("immer"),
			(UTDGegnerHirn::KollisionErzwungen >= 0 ? UTDGegnerHirn::KollisionErzwungen > 0 : TDBalance::Wert(TEXT("Leistung.GegnerKollision"), 1.f) > 0.5f) ? TEXT("an") : TEXT("aus"),
			(UTDGegnerHirn::RagdollErzwungen >= 0 ? UTDGegnerHirn::RagdollErzwungen > 0 : TDBalance::Wert(TEXT("Leistung.Ragdoll"), 1.f) > 0.5f) ? TEXT("an") : TEXT("aus"),
			bStressTuermeAus ? TEXT("aus") : TEXT("an"), bStressOhneGeschoss ? TEXT("aus") : TEXT("an"), UTDGegnerHirn::bAngriffAus ? TEXT("aus") : TEXT("an"),
			bStressDrehenAus ? TEXT("aus") : TEXT("an"), StressDrehtakt > 0.f ? StressDrehtakt : 30.f, bStressSchattenAus ? TEXT("aus") : TEXT("an"), bStressDfAus ? TEXT("aus") : TEXT("an"), bStressEffekteAus ? TEXT("aus") : TEXT("an"), mStressSterben, W.Tote, W.SchadenMs, W.GeschossMs, W.Geschosse,
			W.SpielMs, W.SpielMax, W.RenderMs, W.RenderMax, W.GpuMs, W.GpuMax,
			W.Bilder, mStressSekunden, W.Mittel, W.Mittel > 0.f ? 1000.f / W.Mittel : 0.f, W.P95, W.Max, W.Ruckler, W.HirnMs, W.TurmMs, Lebend);
		mStressErgebnis.Add(TDF(TEXT("%d Gegner: %.0f FPS im Mittel, schlechtestes Bild %.0f ms, %d Ruckler, %d Tode; Spiel-Thread %.1f ms (Treffer %.2f, Geschosse %.2f), Render %.1f ms, Grafik %.1f ms"),
			TEXT("%d enemies: %.0f FPS average, worst frame %.0f ms, %d stutters, %d deaths; game thread %.1f ms (hits %.2f, projectiles %.2f), render %.1f ms, GPU %.1f ms"),
			N, W.Mittel > 0.f ? 1000.f / W.Mittel : 0.f, W.Max, W.Ruckler, W.Tote, W.SpielMs, W.SchadenMs, W.GeschossMs, W.RenderMs, W.GpuMs));
		RaeumeStress();
		++mStressIndex;
		mStressPhase = 2;
		mStressEnde = FPlatformTime::Seconds() + 3.0;
		return;
	}
	// Phase 2: naechste Stufe spawnen oder fertig
	if (!mStressStufen.IsValidIndex(mStressIndex))
	{
		StoppeStress(TDT(TEXT("Stresstest fertig. Ergebnisse (auch im Log, Zeilen 'Stresstest'):"), TEXT("Stress test finished. Results (also in the log, lines 'Stresstest'):")));
		return;
	}
	const ATDDefenseCore* Kern = mKern.Get();
	if (!Kern)
	{
		StoppeStress(TDT(TEXT("Stresstest abgebrochen: kein Abwehrkern."), TEXT("Stress test aborted: no Defense Core.")));
		return;
	}
	const int32 N = mStressStufen[mStressIndex];
	const FVector Mitte = Kern->GetActorLocation();
	EntschaerfeLogistik(Mitte);
	// Arten: hog (Standard), mix = alle Katalog-Gegner bis Welle 12 reihum, sonst ein Katalog-Name (stinger_child, alphahog ...)
	TArray<UClass*> Klassen;
	TArray<FString> Namen;
	for (const FTDKatalogEintrag& E : KernKatalog)
	{
		const FString Pfad(E.Pfad);
		Namen.Add(FPaths::GetBaseFilename(Pfad).RightChop(5));
		if (mStressArt == TEXT("mix") ? E.bStressMix : Pfad.Contains(FString::Printf(TEXT("Char_%s."), *mStressArt)))
		{
			if (UClass* K = LoadClass<AFGCreature>(nullptr, E.Pfad))
			{
				Klassen.Add(K);
			}
		}
	}
	if (Klassen.Num() == 0)
	{
		StoppeStress(TDF(TEXT("Stresstest abgebrochen: Art '%s' unbekannt. Möglich: mix, %s"), TEXT("Stress test aborted: type '%s' unknown. Possible: mix, %s"), *mStressArt, *FString::Join(Namen, TEXT(", ")).ToLower()));
		return;
	}
	const int32 Vorher = mGegner.Num();
	const double Start = FPlatformTime::Seconds();
	// in Gruppen zu 10 wie eine Welle (je Gruppe ein Weg), alles im selben Bild - misst auch den Spawn-Ruckler
	for (int32 i = 0, k = 0; i < N; i += 10, ++k)
	{
		SpawneGruppe(Klassen[k % Klassen.Num()], FMath::Min(10, N - i), Mitte, mFronten[0].Ort, mStressLP);
	}
	const double SpawnMs = (FPlatformTime::Seconds() - Start) * 1000.0;
	for (int32 i = Vorher; i < mGegner.Num(); ++i)
	{
		mStressGegner.Add(mGegner[i].Kreatur);
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Stresstest %d Gegner (%s): %d gespawnt in %.0f ms an %s"), N, *mStressArt, mStressGegner.Num(), SpawnMs, *FrontText(mFronten, 0, true));
	MeldeKreaturen(FString::Printf(TEXT("Stresstest %d Gegner, Start"), N));
	Ansage(TD_ZWEI(TDF(TEXT("Stresstest Stufe %d/%d: %d Gegner (Spawn %.0f ms), Messung %.0f s ..."), TEXT("Stress test stage %d/%d: %d enemies (spawn %.0f ms), measuring %.0f s ..."), mStressIndex + 1, mStressStufen.Num(), mStressGegner.Num(), SpawnMs, mStressSekunden)));
	StarteBildMessung();
	mStressPhase = 1;
	mStressEnde = FPlatformTime::Seconds() + mStressSekunden;
}

TStatId UTDWaveSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UTDWaveSubsystem, STATGROUP_Tickables);
}

bool UTDWaveSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

// ---------------------------------------------------------------------------------------------------------------
// 23.11.2026 (Marius: "Flieger bauen"; Notizen/Spezifikation-Endgame-E4-E7-2026-11-09.md E5): Flieger ab Welle 43.
// 25.11.2026 (Marius: "die Krabben sind keine Fluggeschoepfe, das soll was Realistisches sein"): statt der fliegenden Krabben
// ein Vogelschwarm (Flieger.AbWelle) und ab Flieger.Manta.AbWelle Mantas, die in Abstand kreisen und Saeure auf den Kern spucken
// (ATDFlieger, TDFlieger.cpp). Sie fliegen ohne Netz ueber Mauern, greifen nie den Spieler oder die Fabrik an. Voegel richten
// am Kern Flieger.KernSchaden x Wellenwachstum an und verschwinden; ein Treffer toetet sie (Flieger.Vogel.LP).

void UTDWaveSubsystem::SpawneFlieger(int32 Nummer)
{
	UWorld* World = GetWorld();
	ATDDefenseCore* Kern = mKern.Get();
	if (!World || !Kern || mBohrung || TDBalance::Wert(TEXT("Flieger.Aktiv"), 1.f) <= 0.f || mFronten.Num() == 0)
	{
		return;
	}
	const int32 Ab = TDBalance::Ganz(TEXT("Flieger.AbWelle"), 43);
	const int32 MantaAb = TDBalance::Ganz(TEXT("Flieger.Manta.AbWelle"), 45);
	if (Nummer < Ab && Nummer < MantaAb)
	{
		return;
	}
	const FTDStufe& S = GetStufe(mStufe);
	const float Budget = TDBalance::Wert(FString::Printf(TEXT("Stufen.%s.Budget"), S.Name), 1.f);
	const float Wachstum = 1.f + TDBalance::Wert(TEXT("Flieger.SchadenWachstum"), 0.25f) * FMath::Max(0.f, mWellenWachstum - 1.f);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	// 06.12. (Fahrplan 0.15 K8, Konzept 7.3 B): auf einer Karte fliegen Voegel und Mantas die Flugbahn des Eingangs (Zellmitten in
	// Flughoehe bis zum Kernfeld) statt der Luftlinie; gestartet wird knapp vor dem Eingang, schmal gestreut
	const bool bKarte = AufKarte();
	auto Spawne = [&](UClass* Klasse, int32 i, float Hoehe, float LP, float Schaden) -> bool
	{
		const FVector Front = mFronten[i % mFronten.Num()].Ort;
		FVector Ort = Front + FVector(FMath::FRandRange(-800.f, 800.f), FMath::FRandRange(-800.f, 800.f), Hoehe * 100.f);
		TArray<FVector> Bahn;
		float Versatz = 0.f;
		if (bKarte && TDKartenProbe::Flugbahn(World, KartenEingangBei(Front), Bahn) && Bahn.Num() >= 2)
		{
			const bool bManta = Klasse->IsChildOf(ATDFliegerManta::StaticClass());
			Versatz = bManta ? TDBalance::Wert(TEXT("Karte.FlugMantaVersatz"), 6.f) * 100.f : FMath::FRandRange(0.f, TDBalance::Wert(TEXT("Karte.FlugVersatz"), 2.f) * 100.f);
			const FVector Rueck = (Bahn[0] - Bahn[1]).GetSafeNormal2D();
			const FVector Seite(-Rueck.Y, Rueck.X, 0.f);
			const float Streuung = TDBalance::Wert(TEXT("Karte.FlugStreuung"), 1.5f) * 100.f;
			Ort = Bahn[0] + Rueck * FMath::FRandRange(200.f, 800.f) + Seite * FMath::FRandRange(-Streuung, Streuung) + FVector(0.f, 0.f, Versatz);
		}
		ATDFlieger* F = World->SpawnActor<ATDFlieger>(Klasse, Ort, (Kern->GetActorLocation() - Ort).Rotation(), Params);
		if (!F)
		{
			return false;
		}
		F->Starte(Kern, LP, Schaden);
		if (Bahn.Num() >= 2)
		{
			F->SetzeBahn(Bahn, Versatz);
			TDKartenProbe::Zaehle(World, TEXT("FlugAufBahn"), 1);
		}
		mFlieger.Add(F);
		return true;
	};
	int32 Voegel = 0;
	if (Nummer >= Ab)
	{
		const int32 Anzahl = FMath::Clamp(FMath::RoundToInt((TDBalance::Wert(TEXT("Flieger.Anzahl"), 6.f) + TDBalance::Wert(TEXT("Flieger.JeWelle"), 0.5f) * (Nummer - Ab)) * Budget),
			1, TDBalance::Ganz(TEXT("Flieger.Max"), 24));
		const float Schaden = TDBalance::Wert(TEXT("Flieger.KernSchaden"), 15.f) * Wachstum;
		for (int32 i = 0; i < Anzahl; ++i)
		{
			Voegel += Spawne(ATDFliegerVogel::StaticClass(), i, TDBalance::Wert(TEXT("Flieger.Hoehe"), 6.f) + FMath::FRandRange(0.f, 4.f),
				TDBalance::Wert(TEXT("Flieger.Vogel.LP"), 1.f), Schaden) ? 1 : 0;
		}
	}
	int32 Mantas = 0;
	float MantaLP = 0.f;
	if (Nummer >= MantaAb)
	{
		const int32 Anzahl = FMath::Clamp(FMath::RoundToInt((TDBalance::Wert(TEXT("Flieger.Manta.Anzahl"), 1.f) + TDBalance::Wert(TEXT("Flieger.Manta.JeWelle"), 0.25f) * (Nummer - MantaAb)) * Budget),
			1, TDBalance::Ganz(TEXT("Flieger.Manta.Max"), 6));
		// Leben waechst wie bei den Bodengegnern (LPFaktorFuer), Grundwert gilt in der Einfuehrungswelle
		MantaLP = TDBalance::Wert(TEXT("Flieger.Manta.LP"), 1500.f) * S.LP * ModusLPFaktor() * LPFaktorFuer(Nummer) / FMath::Max(0.01f, LPFaktorFuer(MantaAb));
		const float Schaden = TDBalance::Wert(TEXT("Flieger.Manta.Schaden"), 10.f) * Wachstum;
		for (int32 i = 0; i < Anzahl; ++i)
		{
			Mantas += Spawne(ATDFliegerManta::StaticClass(), i + 1, TDBalance::Wert(TEXT("Flieger.Manta.Hoehe"), 18.f), MantaLP, Schaden) ? 1 : 0;
		}
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Flieger: %d Voegel, %d Mantas (%.0f LP) in Welle %d, %d Fronten"), Voegel, Mantas, MantaLP, Nummer, mFronten.Num());
	if (Voegel > 0 && !mFliegerAngesagt)
	{
		mFliegerAngesagt = true;
		Ansage(TD_ZWEI(TDT(TEXT("FLIEGER! Ein Vogelschwarm greift den Kern aus der Luft an. Bodentürme treffen ihn nicht – der Himmelsturm und deine Handwaffen schon."),
			TEXT("FLYERS! A flock of birds attacks the Core from the air. Ground turrets can't hit it – the Sky Tower and your hand weapons can."))));
	}
	if (Mantas > 0 && !mMantaAngesagt)
	{
		mMantaAngesagt = true;
		Ansage(TD_ZWEI(TDT(TEXT("MANTAS! Sie kreisen über dem Kern und spucken Säure. Sie halten viel aus – stell mehrere Himmelstürme in Kernnähe."),
			TEXT("MANTAS! They circle above the Core and spit acid. They can take a lot – place several Sky Towers near the Core."))));
	}
}

int32 UTDWaveSubsystem::PflegeFlieger()
{
	ATDDefenseCore* Kern = mKern.Get();
	int32 Lebend = 0;
	for (int32 i = mFlieger.Num() - 1; i >= 0; --i)
	{
		ATDFlieger* F = Cast<ATDFlieger>(mFlieger[i].Get());
		if (!F || !IsValid(F) || F->IsActorBeingDestroyed())
		{
			mFlieger.RemoveAtSwap(i);
			continue;
		}
		if (F->IstTot())
		{
			continue;   // Manta faellt noch
		}
		if (F->AmKern())
		{
			if (Kern)
			{
				Kern->ApplyTDDamage(F->GetKernSchaden(), F);
			}
			UE_LOG(LogFicsitTD, Log, TEXT("Flieger: %s am Kern, %.0f Schaden"), *F->Art(), F->GetKernSchaden());
			if (F->AufBahn())
			{
				TDKartenProbe::Zaehle(GetWorld(), TEXT("FlugAmKern"), 1);   // 06.12. (K8): Vogel hat die Flugbahn bis zum Kern abgeflogen
			}
			F->Destroy();
			mFlieger.RemoveAtSwap(i);
			continue;
		}
		++Lebend;
	}
	// 06.12. (Karten-Wellen 08:27: Welle 44 hing mit 2 Voegeln, die weder den Kern erreichten noch abgeschossen wurden): alle 15 s Zustand
	// jedes lebenden Fliegers im Log, solange keine Bodengegner mehr leben
	if (Lebend > 0 && GetWorld() && GetWorld()->GetTimeSeconds() - mFliegerDiagZeit > 15.0 && GetLivingWaveCreatures().Num() == 0)
	{
		mFliegerDiagZeit = GetWorld()->GetTimeSeconds();
		for (const TWeakObjectPtr<AActor>& W : mFlieger)
		{
			if (const ATDFlieger* F = Cast<ATDFlieger>(W.Get()); F && !F->IstTot())
			{
				UE_LOG(LogFicsitTD, Log, TEXT("Flieger lebt (nur noch Flieger in Welle %d): %s"), mWelle, *F->Zustand());
			}
		}
	}
	return Lebend;
}

void UTDWaveSubsystem::EntferneFlieger()
{
	for (const TWeakObjectPtr<AActor>& F : mFlieger)
	{
		if (AActor* A = F.Get())
		{
			A->Destroy();
		}
	}
	mFlieger.Reset();
}

