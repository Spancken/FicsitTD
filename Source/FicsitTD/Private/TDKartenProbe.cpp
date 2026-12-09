// FicsitTD 0.15 (Fahrplan-0.15 K3): Probe des Karten-Modus im Entwicklermodus - nur bauen und messen, keine Spiellogik.
// Konzept-Karten-Modus 7.1 ("Das Gegnernetz gibt es im Kartengebiet nur in den Wegzellen") und 13 (Testbarkeit).
#include "TDKartenProbe.h"
#include "TDKarten.h"
#include "TDKernplatz.h"
#include "TDDefenseCore.h"
#include "TDGegnerHirn.h"
#include "TDNavFilter.h"
#include "TDWaveSubsystem.h"
#include "NavigationPath.h"
#include "TDBalance.h"
#include "TDSprache.h"
#include "FicsitTDModule.h"
#include "FGBuildableSubsystem.h"
#include "Buildables/FGBuildable.h"
#include "FGRecipe.h"
#include "FGPlayerController.h"
#include "InstanceData.h"
#include "Creature/FGCreature.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "NavAreas/NavArea_Null.h"
#include "NavigationSystem.h"
#include "NavigationData.h"
#include "NavMesh/RecastNavMesh.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "GameFramework/Pawn.h"

// Eigener Namensraum: im Unity-Build landen die statischen Helfer anderer .cpp (TDKernplatz) in derselben Uebersetzungseinheit
namespace TDKartenProbeDetail
{
	static constexpr float Zelle = 800.f;          // 8 m, ein Fundament
	static constexpr float Lage = 400.f;           // 4 m
	static const TCHAR* FundamentKlasse = TEXT("/Game/FactoryGame/Buildable/Building/Foundation/Build_Foundation_8x4_01.Build_Foundation_8x4_01_C");
	static const TCHAR* FundamentRezept = TEXT("/Game/FactoryGame/Recipes/Buildings/Foundations/Recipe_Foundation_8x4_01.Recipe_Foundation_8x4_01_C");
	// Bandbruecke der Probe: ein 1-m-Fundament quer ueber den Graben auf Blockhoehe. Strenger als ein Band (begehbare Flaeche) -
	// traegt es kein Netz, tut es ein Band erst recht nicht.
	static const TCHAR* BrueckeKlasse = TEXT("/Game/FactoryGame/Buildable/Building/Foundation/Build_Foundation_8x1_01.Build_Foundation_8x1_01_C");
	static const TCHAR* BrueckeRezept = TEXT("/Game/FactoryGame/Recipes/Buildings/Foundations/Recipe_Foundation_8x1_01.Recipe_Foundation_8x1_01_C");
	// 09.12. (K10, Marius per Auswahldialog: "Riffelblech + Torbogen"): Spielfundamente je Zellart statt ueberall FICSIT-Fundament.
	// Weg Asphalt, Bloecke Beton, Turmplaetze Riffelblech, Kernfeld polierter Beton; unter der obersten Lage Beton. Fehlt eine Klasse,
	// nimmt der Bau das FICSIT-Fundament (Log nennt es).
	struct FTDKBauteil { const TCHAR* Klasse; const TCHAR* Rezept; };
	static const FTDKBauteil TeilWeg = { TEXT("/Game/FactoryGame/Buildable/Building/Foundation/AsphaltSet/Build_Foundation_Asphalt_8x4.Build_Foundation_Asphalt_8x4_C"),
		TEXT("/Game/FactoryGame/Buildable/Building/Foundation/AsphaltSet/Recipe_Foundation_Asphalt_8x4.Recipe_Foundation_Asphalt_8x4_C") };
	static const FTDKBauteil TeilBlock = { TEXT("/Game/FactoryGame/Buildable/Building/Foundation/ConcreteSet/Build_Foundation_Concrete_8x4.Build_Foundation_Concrete_8x4_C"),
		TEXT("/Game/FactoryGame/Buildable/Building/Foundation/ConcreteSet/Recipe_Foundation_Concrete_8x4.Recipe_Foundation_Concrete_8x4_C") };
	static const FTDKBauteil TeilPlatz = { TEXT("/Game/FactoryGame/Buildable/Building/Foundation/GripMetal/Build_Foundation_Metal_8x4.Build_Foundation_Metal_8x4_C"),
		TEXT("/Game/FactoryGame/Buildable/Building/Foundation/GripMetal/Recipe_Foundation_Metal_8x4.Recipe_Foundation_Metal_8x4_C") };
	static const FTDKBauteil TeilKernfeld = { TEXT("/Game/FactoryGame/Buildable/Building/Foundation/PolishedConcreteSet/Build_Foundation_ConcretePolished_8x4.Build_Foundation_ConcretePolished_8x4_C"),
		TEXT("/Game/FactoryGame/Buildable/Building/Foundation/PolishedConcreteSet/Recipe_Foundation_ConcretePolished_8x4.Recipe_Foundation_ConcretePolished_8x4_C") };
	// Torbogen am Eingang: Sturz (1-m-Betonfundament auf Blockhoehe ueber der Eingangszelle) und Betonmauern darauf und auf den Nachbarbloecken
	static const FTDKBauteil TeilSturz = { TEXT("/Game/FactoryGame/Buildable/Building/Foundation/ConcreteSet/Build_Foundation_Concrete_8x1.Build_Foundation_Concrete_8x1_C"),
		TEXT("/Game/FactoryGame/Buildable/Building/Foundation/ConcreteSet/Recipe_Foundation_Concrete_8x1.Recipe_Foundation_Concrete_8x1_C") };
	static const FTDKBauteil TeilMauer = { TEXT("/Game/FactoryGame/Buildable/Building/Wall/ConcreteWallSet/Build_Wall_Concrete_8x4.Build_Wall_Concrete_8x4_C"),
		TEXT("/Game/FactoryGame/Buildable/Building/Wall/ConcreteWallSet/Recipe_Wall_Concrete_8x4.Recipe_Wall_Concrete_8x4_C") };
	static const FTDKBauteil TeilMauerErsatz = { TEXT("/Game/FactoryGame/Buildable/Building/Wall/Build_Wall_8x4_01.Build_Wall_8x4_01_C"),
		TEXT("/Game/FactoryGame/Recipes/Buildings/Walls/Recipe_Wall_8x4_01.Recipe_Wall_8x4_01_C") };
	static const TCHAR* KernKlasse = TEXT("/FicsitTD/Buildings/DefenseCore/Build_TD_DefenseCore.Build_TD_DefenseCore_C");
	static const TCHAR* KernRezept = TEXT("/FicsitTD/Buildings/DefenseCore/Recipe_TD_DefenseCore.Recipe_TD_DefenseCore_C");

	struct FGegnerArt { const TCHAR* Name; const TCHAR* Pfad; };
	static const FGegnerArt GegnerArten[] = {
		{ TEXT("hog"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Hog/Char_Hog.Char_Hog_C") },
		{ TEXT("alphahog"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Hog/AlphaHog/Char_AlphaHog.Char_AlphaHog_C") },
		{ TEXT("klippenhog"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Hog/CliffHog/Char_CliffHog.Char_CliffHog_C") },
		{ TEXT("nuklearhog"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Hog/NuclearHog/Char_NuclearHog.Char_NuclearHog_C") },
		{ TEXT("spucker"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Spitter/SpitterForest/Char_SpitterForestSmall.Char_SpitterForestSmall_C") },
		{ TEXT("alphaspucker"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Spitter/SpitterForest/Char_SpitterForestAlpha.Char_SpitterForestAlpha_C") },
		{ TEXT("roteralpha"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Spitter/SpitterForestRed/Char_SpitterForestRedAlpha.Char_SpitterForestRedAlpha_C") },
		{ TEXT("stingerklein"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Stinger/SmallStinger/Char_Stinger_Child.Char_Stinger_Child_C") },
		{ TEXT("stinger"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Stinger/Char_Stinger.Char_Stinger_C") },
		{ TEXT("elitestinger"), TEXT("/Game/FactoryGame/Character/Creature/Enemy/Stinger/BigStinger/Char_EliteStinger.Char_EliteStinger_C") },
	};

	struct FStand
	{
		const FTDKartenDaten* Karte = nullptr;
		TWeakObjectPtr<UWorld> Welt;
		FVector2D Ursprung = FVector2D::ZeroVector;   // Ecke der Zelle (0,0); Spalte = +X, Zeile = +Y
		float WegOben = 0.f;
		float BlockOben = 0.f;
		float Unten = 0.f;
		bool bNull = true;
		double GebautUm = 0.0;
		float ZuletztAufgefrischt = 0.f;
		TMap<FString, int32> Werte;
		TArray<TWeakObjectPtr<AActor>> NullAktoren;
		TWeakObjectPtr<ATDDefenseCore> Kern;
		TArray<TWeakObjectPtr<AFGCreature>> Gegner;
		TWeakObjectPtr<UClass> GegnerKlasse;
		int32 GegnerOffen = 0;
		FTimerHandle NetzUhr;
		FTimerHandle GegnerUhr;
	};

	static FStand& Stand()
	{
		static FStand S;
		return S;
	}

	/** Gilt der Stand fuer diese Welt? Nach einem Weltwechsel (Selbsttest laedt neu) ist er verworfen. */
	static bool Gueltig(UWorld* World)
	{
		FStand& S = Stand();
		if (S.Karte && S.Welt.Get() != World)
		{
			S = FStand();
		}
		return S.Karte != nullptr;
	}

	static void Logge(const FString& Text)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Karte %s: %s"), Stand().Karte ? Stand().Karte->Id : TEXT("-"), *Text);
	}

	static TCHAR Art(int32 X, int32 Y)
	{
		return Stand().Karte ? TDKarten::Zelle(*Stand().Karte, X, Y) : TEXT(' ');
	}

	static bool IstEingang(TCHAR C)
	{
		if (!Stand().Karte)
		{
			return false;
		}
		for (const FTDKartenEingang& E : TDKarten::Eingaenge(*Stand().Karte))
		{
			if (E.Zeichen == C)
			{
				return true;
			}
		}
		return false;
	}

	static bool IstWeg(TCHAR C)
	{
		return C == TEXT('.') || C == TEXT('K') || IstEingang(C);
	}

	static bool IstBlock(TCHAR C)
	{
		return C == TEXT('#') || C == TEXT('T');
	}

	static FVector Mitte(int32 X, int32 Y, float Z)
	{
		const FStand& S = Stand();
		return FVector(S.Ursprung.X + (X + 0.5f) * Zelle, S.Ursprung.Y + (Y + 0.5f) * Zelle, Z);
	}

	static bool ZelleBei(const FVector& P, int32& X, int32& Y)
	{
		const FStand& S = Stand();
		X = FMath::FloorToInt((P.X - S.Ursprung.X) / Zelle);
		Y = FMath::FloorToInt((P.Y - S.Ursprung.Y) / Zelle);
		return S.Karte && X >= 0 && Y >= 0 && X < S.Karte->Breite && Y < S.Karte->Hoehe;
	}

	/** Kartengebiet samt 16 m Rand fuer die Netz-Neuerzeugung */
	static FBox Gebiet()
	{
		const FStand& S = Stand();
		const FTDKartenDaten& K = *S.Karte;
		return FBox(FVector(S.Ursprung.X - 1600.f, S.Ursprung.Y - 1600.f, S.Unten), FVector(S.Ursprung.X + K.Breite * Zelle + 1600.f, S.Ursprung.Y + K.Hoehe * Zelle + 1600.f, S.BlockOben + 3000.f));
	}

	static FVector KernfeldMitte()
	{
		const FStand& S = Stand();
		const FIntRect& K = S.Karte->Kernfeld;
		return FVector(S.Ursprung.X + 0.5f * (K.Min.X + K.Max.X) * Zelle, S.Ursprung.Y + 0.5f * (K.Min.Y + K.Max.Y) * Zelle, S.WegOben);
	}

	/** Oberkante des Modells ueber dem Pivot (aus den Lightweight-Instanzdaten der Klasse), wie TDOberkante im Kernplatz */
	static float Oberkante(UClass* Klasse, float Ersatz)
	{
		const AFGBuildable* CDO = Klasse ? Cast<AFGBuildable>(Klasse->GetDefaultObject()) : nullptr;
		const UAbstractInstanceDataObject* Daten = CDO ? CDO->GetLightweightInstanceData() : nullptr;
		if (!Daten)
		{
			return Ersatz;
		}
		float ZMax = -TNumericLimits<float>::Max();
		for (const FInstanceData& I : Daten->GetInstanceData())
		{
			if (I.StaticMesh)
			{
				ZMax = FMath::Max(ZMax, I.StaticMesh->GetBoundingBox().TransformBy(I.RelativeTransform).Max.Z);
			}
		}
		return ZMax > -TNumericLimits<float>::Max() ? ZMax : Ersatz;
	}

	/** Umriss des Modells um den Pivot (Lightweight-Instanzdaten), leer ohne Daten */
	static FBox Umriss(UClass* Klasse)
	{
		FBox B(ForceInit);
		const AFGBuildable* CDO = Klasse ? Cast<AFGBuildable>(Klasse->GetDefaultObject()) : nullptr;
		const UAbstractInstanceDataObject* Daten = CDO ? CDO->GetLightweightInstanceData() : nullptr;
		if (Daten)
		{
			for (const FInstanceData& I : Daten->GetInstanceData())
			{
				if (I.StaticMesh)
				{
					B += I.StaticMesh->GetBoundingBox().TransformBy(I.RelativeTransform);
				}
			}
		}
		return B;
	}

	/** 09.12. (K10): Bauteil laden, sonst Ersatz; Oberkante des Modells gleich mit */
	struct FTDKGeladen
	{
		UClass* Klasse = nullptr;
		UClass* Rezept = nullptr;
		float Oben = 0.f;
		bool bErsatz = false;
	};

	static FTDKGeladen LadeTeil(const FTDKBauteil& Teil, const FTDKBauteil& Ersatz, float ObenErsatz)
	{
		FTDKGeladen G;
		G.Klasse = LoadClass<AFGBuildable>(nullptr, Teil.Klasse);
		G.Rezept = LoadClass<UFGRecipe>(nullptr, Teil.Rezept);
		if (!G.Klasse || !G.Rezept)
		{
			UE_LOG(LogFicsitTD, Warning, TEXT("Karte: Bauteil %s fehlt, nehme %s"), Teil.Klasse, Ersatz.Klasse);
			G.Klasse = LoadClass<AFGBuildable>(nullptr, Ersatz.Klasse);
			G.Rezept = LoadClass<UFGRecipe>(nullptr, Ersatz.Rezept);
			G.bErsatz = true;
		}
		G.Oben = Oberkante(G.Klasse, ObenErsatz);
		return G;
	}

	static AFGBuildable* Setze(AFGBuildableSubsystem* Bau, UClass* Klasse, UClass* Rezept, const FVector& Ort);

	/** 09.12. (K10): Torboegen an allen Eingaengen - Sturz ueber der Eingangszelle auf Blockhoehe, darauf und auf den beiden
	 *  Nachbarbloecken am Kartenrand je eine Betonmauer (4 m), Mauerflucht auf der Kartenkante. Der Weg darunter bleibt offen
	 *  (4 m frei wie unter einer Bandbruecke); Sturz und Mauern liegen in den Null-Bereichen ueber Weg und Bloecken. */
	static int32 BaueTorboegen(AFGBuildableSubsystem* Bau, const FTDKartenDaten& K, int32& OutMauern, FString& OutBauteile)
	{
		const FStand& S = Stand();
		const FTDKBauteil FundamentFicsit1 = { BrueckeKlasse, BrueckeRezept };
		const FTDKGeladen Sturz = LadeTeil(TeilSturz, FundamentFicsit1, 100.f);
		const FTDKGeladen Mauer = LadeTeil(TeilMauer, TeilMauerErsatz, 400.f);
		OutBauteile = FString::Printf(TEXT("Sturz %s, Mauer %s"), Sturz.Klasse ? *Sturz.Klasse->GetName() : TEXT("-"), Mauer.Klasse ? *Mauer.Klasse->GetName() : TEXT("-"));
		OutMauern = 0;
		if (!Sturz.Klasse || !Mauer.Klasse)
		{
			return 0;
		}
		// Mauer liegt mit der langen Seite laengs der Kante: lange Achse des Modells bestimmen, Pivot-Versatz mitdrehen
		const FBox MU = Umriss(Mauer.Klasse);
		const bool bLangX = MU.IsValid && MU.GetExtent().X > MU.GetExtent().Y;
		const float Dicke = MU.IsValid ? 2.f * FMath::Min(MU.GetExtent().X, MU.GetExtent().Y) : 50.f;
		const float MauerUnten = MU.IsValid ? MU.Min.Z : 0.f;
		int32 Boegen = 0;
		for (int32 y = 0; y < K.Hoehe; ++y)
		{
			for (int32 x = 0; x < K.Breite; ++x)
			{
				if (!IstEingang(Art(x, y)))
				{
					continue;
				}
				FIntPoint Aussen(0, 0);
				if (x == 0) Aussen = FIntPoint(-1, 0);
				else if (x == K.Breite - 1) Aussen = FIntPoint(1, 0);
				else if (y == 0) Aussen = FIntPoint(0, -1);
				else if (y == K.Hoehe - 1) Aussen = FIntPoint(0, 1);
				else continue;   // Eingang nicht am Rand: kein Torbogen
				const FIntPoint Kante(Aussen.Y != 0 ? 1 : 0, Aussen.X != 0 ? 1 : 0);   // laengs der Kante
				// Sturz wie eine Bandbruecke: Oberkante auf Blockhoehe
				if (!Setze(Bau, Sturz.Klasse, Sturz.Rezept, Mitte(x, y, S.BlockOben - Sturz.Oben)))
				{
					continue;
				}
				++Boegen;
				// lange Mauerachse laengs der Kante: Kante X -> Modell-X auf X (0 Grad) bzw. Modell-Y auf X (90 Grad)
				const bool bKanteX = Kante.X != 0;
				const float Gier = (bKanteX == bLangX) ? 0.f : 90.f;
				const FRotator Dreh(0.f, Gier, 0.f);
				const FVector PivotVersatz = MU.IsValid ? Dreh.RotateVector(FVector(MU.GetCenter().X, MU.GetCenter().Y, 0.f)) : FVector::ZeroVector;
				for (int32 Seite = -1; Seite <= 1; ++Seite)
				{
					const int32 cx = x + Seite * Kante.X, cy = y + Seite * Kante.Y;
					if (cx < 0 || cy < 0 || cx >= K.Breite || cy >= K.Hoehe || (Seite != 0 && !IstBlock(Art(cx, cy))))
					{
						continue;
					}
					// Mauerflucht innen an der Kartenkante, Fuss auf Blockhoehe
					const FVector M = Mitte(cx, cy, S.BlockOben - MauerUnten)
						+ FVector(Aussen.X, Aussen.Y, 0.f) * (0.5f * Zelle - 0.5f * Dicke) - PivotVersatz;
					const FTransform T(Dreh, M);
					if (AFGBuildable* W = Bau->BeginSpawnBuildable(Mauer.Klasse, T))
					{
						W->SetBuiltWithRecipe(Mauer.Rezept);
						W->FinishSpawning(T);
						++OutMauern;
					}
				}
			}
		}
		return Boegen;
	}

	/** Boden wie im Kernplatz: Landschaft, sonst die tiefste ebene Flaeche, die kein Bewuchs ist */
	static bool Boden(UWorld* World, float X, float Y, float ZBezug, const AActor* Ohne, float& OutZ, FString* OutWer = nullptr)
	{
		TArray<FHitResult> Treffer;
		FCollisionQueryParams Params(TEXT("TDKartenProbe"), true);
		if (Ohne)
		{
			Params.AddIgnoredActor(Ohne);
		}
		FCollisionObjectQueryParams Arten;
		Arten.AddObjectTypesToQuery(ECC_WorldStatic);
		Arten.AddObjectTypesToQuery(ECC_WorldDynamic);
		World->LineTraceMultiByObjectType(Treffer, FVector(X, Y, ZBezug + 60000.f), FVector(X, Y, ZBezug - 60000.f), Arten, Params);
		// 04.12. (Testfenster 3): oberster fester Treffer zaehlt, nicht die Landschaft darunter. Vorher galt zuerst die Landschaft -
		// ein Felsen-/Klippenmodell ueber ihr (Grasland, Probe bei (-70626, 237082)) fehlte in der Bodenmessung, die Karte wurde in
		// den Huegel gebaut: Eingang S verschuettet, Netz nicht bereit, Gegner auf Bloecken, Hindernis in der Flugachse. Die Treffer
		// kommen von oben nach unten; Bewuchs zaehlt nicht (wird vorher geraeumt), die Neigung auch nicht (Felsflanken stehen im Weg).
		for (const FHitResult& T : Treffer)
		{
			const UPrimitiveComponent* C = T.GetComponent();
			const AActor* A = C ? C->GetOwner() : nullptr;
			const FString Wer = A ? A->GetClass()->GetName() : FString();
			const FString Was = C ? C->GetClass()->GetName() : FString();
			const bool bBewuchs = Wer.Contains(TEXT("Foliage")) || Was.Contains(TEXT("Foliage")) || Was.Contains(TEXT("HierarchicalInstanced"));
			if (C && !bBewuchs)
			{
				OutZ = T.ImpactPoint.Z;
				if (OutWer)
				{
					// 04.12. (Testfenster 4): Diagnose - wer liefert den Boden (Taschen an der festen Stelle nach der neuen Messung)
					*OutWer = FString::Printf(TEXT("%s/%s"), *Wer, *Was);
				}
				return true;
			}
		}
		return false;
	}

	static AFGBuildable* Setze(AFGBuildableSubsystem* Bau, UClass* Klasse, UClass* Rezept, const FVector& Ort)
	{
		const FTransform T(FRotator::ZeroRotator, Ort);
		AFGBuildable* F = Bau->BeginSpawnBuildable(Klasse, T);
		if (F)
		{
			F->SetBuiltWithRecipe(Rezept);
			F->FinishSpawning(T);
		}
		return F;
	}

	/** Null-Bereich wie TDSperrePlattformTasche: Box ohne Kollision, UNavArea_Null, dynamisches Hindernis */
	static AActor* SetzeNull(UWorld* World, const FBox& Box)
	{
		FActorSpawnParameters Param;
		Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AActor* Sperre = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform(FRotator::ZeroRotator, Box.GetCenter()), Param);
		if (!Sperre)
		{
			return nullptr;
		}
		UBoxComponent* Form = NewObject<UBoxComponent>(Sperre, TEXT("TDKartenNull"));
		Form->SetBoxExtent(Box.GetExtent(), false);
		Form->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Form->SetCanEverAffectNavigation(true);
		Form->bDynamicObstacle = true;
		Form->SetAreaClassOverride(UNavArea_Null::StaticClass());
		Form->SetHiddenInGame(true);
		Sperre->SetRootComponent(Form);
		Form->SetWorldLocation(Box.GetCenter());
		Form->RegisterComponent();
		return Sperre;
	}

	/** Standardnetz und alle registrierten groesseren Netze (Alpha) - wie BerechneWeg, kleinere (Critter) zaehlen nicht */
	static TArray<const ANavigationData*> Netze(UNavigationSystemV1* Nav)
	{
		TArray<const ANavigationData*> Liste;
		const ANavigationData* Std = Nav ? Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate) : nullptr;
		if (!Std)
		{
			return Liste;
		}
		Liste.Add(Std);
		for (const ANavigationData* N : Nav->NavDataSet)
		{
			if (N && N != Std && N->IsRegistered() && N->GetConfig().AgentRadius > Std->GetConfig().AgentRadius)
			{
				Liste.Add(N);
			}
		}
		Liste.Sort([](const ANavigationData& A, const ANavigationData& B) { return A.GetConfig().AgentRadius < B.GetConfig().AgentRadius; });
		return Liste;
	}

	struct FWeg
	{
		bool bGefunden = false;
		bool bVoll = false;
		float LueckeKern = 0.f;   // m vom Wegende zum Zielpunkt am Kern
		TArray<FVector> Punkte;
	};

	static FWeg SucheWeg(UNavigationSystemV1* Nav, const ANavigationData* Daten, const FVector& Von, const FVector& Ziel)
	{
		FWeg W;
		FNavLocation A, B;
		if (!Nav || !Daten || !Nav->ProjectPointToNavigation(Von, A, FVector(300.f, 300.f, 300.f), Daten)
			|| !Nav->ProjectPointToNavigation(Ziel, B, FVector(1200.f, 1200.f, 600.f), Daten))
		{
			return W;
		}
		// 03.12. (Testfenster 1: "2 Teilwege", "Netz nach 242 s nicht bereit", aber dieselben Gegner meldeten "Weg voll" und 4 standen am
		// Kern): die Probe verlangte ein Wegende hoechstens 2 m vor dem Zielpunkt und suchte ohne den Filter der Gegner. Der Kern selbst
		// ist nicht begehbar; das Spiel nennt einen Weg voll, wenn er hoechstens 12 m vor dem Kern endet (PfadAmZiel). Jetzt dieselbe
		// Suche und Regel wie UTDGegnerHirn::BerechneWeg, die Luecke steht im Log.
		UWorld* World = Daten->GetWorld();
		const UNavigationPath* Pfad = World ? UNavigationSystemV1::FindPathToLocationSynchronously(World, A.Location, B.Location,
			const_cast<ANavigationData*>(Daten), UTDNavFilter::StaticClass()) : nullptr;
		if (!Pfad || !Pfad->IsValid() || Pfad->PathPoints.Num() < 2)
		{
			return W;
		}
		W.bGefunden = true;
		W.Punkte = Pfad->PathPoints;
		W.LueckeKern = FVector::Dist2D(W.Punkte.Last(), B.Location) / 100.f;
		W.bVoll = UTDWaveSubsystem::PfadAmZiel(Pfad, B.Location);
		return W;
	}

	/** Startzelle je Eingang: die Zelle des Eingangszeichens, die am weitesten vom Kernfeld weg ist (Abstand in Zellen) */
	static TMap<FIntPoint, int32> Abstaende()
	{
		TMap<FIntPoint, int32> Ab;
		const FTDKartenDaten& K = *Stand().Karte;
		TArray<FIntPoint> Offen;
		for (int32 y = K.Kernfeld.Min.Y; y < K.Kernfeld.Max.Y; ++y)
		{
			for (int32 x = K.Kernfeld.Min.X; x < K.Kernfeld.Max.X; ++x)
			{
				Ab.Add(FIntPoint(x, y), 0);
				Offen.Add(FIntPoint(x, y));
			}
		}
		for (int32 i = 0; i < Offen.Num(); ++i)
		{
			const FIntPoint P = Offen[i];
			for (const FIntPoint& D : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
			{
				const FIntPoint N = P + D;
				if (IstWeg(Art(N.X, N.Y)) && !Ab.Contains(N))
				{
					Ab.Add(N, Ab[P] + 1);
					Offen.Add(N);
				}
			}
		}
		return Ab;
	}

	static bool StartZelle(TCHAR Zeichen, const TMap<FIntPoint, int32>& Ab, FIntPoint& Out)
	{
		int32 Best = -1;
		for (const TPair<FIntPoint, int32>& P : Ab)
		{
			if (Art(P.Key.X, P.Key.Y) == Zeichen && P.Value > Best)
			{
				Best = P.Value;
				Out = P.Key;
			}
		}
		return Best >= 0;
	}

	static FVector Ziel()
	{
		const FStand& S = Stand();
		return S.Kern.IsValid() ? S.Kern->GetActorLocation() : KernfeldMitte();
	}

	/** Netzaufbau messen: alle 2 s ein Weg im Standardnetz vom ersten Eingang zum Kern, bis er voll ist */
	static void PruefeNetz(TWeakObjectPtr<UWorld> WeakWelt)
	{
		UWorld* World = WeakWelt.Get();
		FStand& S = Stand();
		if (!World || !Gueltig(World))
		{
			return;
		}
		const float Sekunden = float(FPlatformTime::Seconds() - S.GebautUm);
		UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
		const TArray<const ANavigationData*> Liste = Netze(Nav);
		const TArray<FTDKartenEingang> Eing = TDKarten::Eingaenge(*S.Karte);
		FIntPoint Start;
		const TMap<FIntPoint, int32> Ab = Abstaende();
		if (Liste.Num() > 0 && Eing.Num() > 0 && StartZelle(Eing[0].Zeichen, Ab, Start))
		{
			const FWeg W = SucheWeg(Nav, Liste[0], Mitte(Start.X, Start.Y, S.WegOben + 50.f), Ziel());
			if (W.bVoll)
			{
				S.Werte.Add(TEXT("NetzSekunden"), FMath::RoundToInt(Sekunden));
				S.Werte.Add(TEXT("NetzBereit"), 1);
				S.Werte.Add(TEXT("NetzGemessen"), 1);
				Logge(FString::Printf(TEXT("Netz bereit nach %.0f s (voller Weg im Standardnetz vom Eingang %c zum Kern, %d Punkte, endet %.1f m vor dem Zielpunkt)"),
					Sekunden, Eing[0].Zeichen, W.Punkte.Num(), W.LueckeKern));
				World->GetTimerManager().ClearTimer(S.NetzUhr);
				return;
			}
		}
		if (Sekunden > TDBalance::Wert(TEXT("Karte.NetzWarteMax"), 240.f))
		{
			S.Werte.Add(TEXT("NetzBereit"), 0);
			S.Werte.Add(TEXT("NetzGemessen"), 1);
			Logge(FString::Printf(TEXT("Netz nach %.0f s nicht bereit (kein voller Weg vom ersten Eingang zum Kern)"), Sekunden));
			World->GetTimerManager().ClearTimer(S.NetzUhr);
			return;
		}
		// 05.12. (K5): im Karten-Lauf wie beim Kernplatz alle Kernplatz.NetzAuffrischTakt s das Gebiet neu erzeugen lassen, solange kein
		// voller Weg da ist (die Probe hat bisher immer nach 2-4 s gemeldet; das ist die Rueckfallebene fuer einen spaeten Netzaufbau)
		const float Takt = FMath::Max(2.f, TDBalance::Wert(TEXT("Kernplatz.NetzAuffrischTakt"), 20.f));
		if (S.Kern.IsValid() && S.Kern->IstKartenKern() && Sekunden - S.ZuletztAufgefrischt >= Takt)
		{
			S.ZuletztAufgefrischt = Sekunden;
			if (Nav)
			{
				Nav->AddDirtyArea(Gebiet(), ENavigationDirtyFlag::All);
			}
			Logge(FString::Printf(TEXT("noch kein voller Weg nach %.0f s - Netz im Kartengebiet wird neu erzeugt"), Sekunden));
		}
	}

	/** 6) Null-Bereiche (Konzept 7.1): je Zeile zusammenhaengende Bloecke vom Boden bis ueber die Blockoberkante; Wegzellen
	 *  darunter (Taschen unter dem Weg) und ab 3 m ueber dem Weg (Bandbruecken). 05.12. (K5) eigene Funktion: der Karten-Lauf setzt
	 *  sie nach dem Laden neu (gespawnte Aktoren landen nicht im Spielstand). */
	static int32 SetzeNullBereiche(UWorld* World)
	{
		FStand& S = Stand();
		const FTDKartenDaten& K = *S.Karte;
		int32 Nullen = 0;
		for (int32 y = 0; y < K.Hoehe; ++y)
		{
			int32 x = 0;
			while (x < K.Breite)
			{
				const TCHAR C = Art(x, y);
				const int32 Sorte = C == TEXT(' ') ? 0 : IstBlock(C) ? 1 : 2;
				int32 Ende = x;
				while (Ende + 1 < K.Breite)
				{
					const TCHAR N = Art(Ende + 1, y);
					if ((N == TEXT(' ') ? 0 : IstBlock(N) ? 1 : 2) != Sorte)
					{
						break;
					}
					++Ende;
				}
				const float X0 = S.Ursprung.X + x * Zelle, X1 = S.Ursprung.X + (Ende + 1) * Zelle;
				const float Y0 = S.Ursprung.Y + y * Zelle, Y1 = S.Ursprung.Y + (y + 1) * Zelle;
				auto Box = [&](float Z0, float Z1)
				{
					if (AActor* A = SetzeNull(World, FBox(FVector(X0, Y0, Z0), FVector(X1, Y1, Z1))))
					{
						S.NullAktoren.Add(A);
						++Nullen;
					}
				};
				if (Sorte == 1)
				{
					Box(S.Unten, S.BlockOben + 200.f);
				}
				else if (Sorte == 2)
				{
					Box(S.Unten, S.WegOben - 60.f);
					Box(S.WegOben + 300.f, S.BlockOben + 1500.f);
				}
				x = Ende + 1;
			}
		}
		return Nullen;
	}

	static void Vorschau(UWorld* World, APawn* Spieler, const FTDKartenDaten& K, bool bNull, const FVector2D* Bei, TArray<FString>& Out)
	{
		FStand& S = Stand();
		if (Gueltig(World))
		{
			Out.Add(TDF(TEXT("Karte %s ist in dieser Welt schon gebaut (eine Probe je Welt)."), TEXT("Map %s is already built in this world (one probe per world)."), S.Karte->Id));
			return;
		}
		AFGBuildableSubsystem* Bau = AFGBuildableSubsystem::Get(World);
		UClass* Fundament = LoadClass<AFGBuildable>(nullptr, FundamentKlasse);
		UClass* Rezept = LoadClass<UFGRecipe>(nullptr, FundamentRezept);
		if (!Bau || !Fundament || (!Spieler && !Bei))
		{
			Out.Add(TDT(TEXT("Bauen nicht möglich: Fundamentklasse oder Spieler fehlt."), TEXT("Cannot build: foundation class or player missing.")));
			return;
		}
		S = FStand();
		S.Karte = &K;
		S.Welt = World;
		S.bNull = bNull;
		const float BreiteCm = K.Breite * Zelle, HoeheCm = K.Hoehe * Zelle;
		const float ZBezug = Spieler ? Spieler->GetActorLocation().Z : 0.f;
		if (Bei)
		{
			S.Ursprung = *Bei - FVector2D(0.5f * BreiteCm, 0.5f * HoeheCm);
		}
		else
		{
			const FVector P = Spieler->GetActorLocation();
			S.Ursprung = FVector2D(P.X + TDBalance::Wert(TEXT("Karte.Abstand"), 20.f) * 100.f, P.Y - 0.5f * HoeheCm);
		}
		const FVector Gebietsmitte(S.Ursprung.X + 0.5f * BreiteCm, S.Ursprung.Y + 0.5f * HoeheCm, ZBezug);

		// 1) Bewuchs im Kartengebiet und Karte.BewuchsRand darum raeumen (vor der Bodenmessung, damit kein Baum im Graben steht)
		const int32 Geraeumt = TDRaeumeBewuchs(World, Gebietsmitte, 0.5f * FMath::Sqrt(BreiteCm * BreiteCm + HoeheCm * HoeheCm) + TDBalance::Wert(TEXT("Karte.BewuchsRand"), 60.f) * 100.f);   // 05.12. K5: Karte + 60 m (Fahrplan), vorher 20 m

		// 2) Boden je Zelle: Mitte und vier Ecken; der Weg liegt 50 cm ueber dem hoechsten Bodenpunkt der Wegzellen, damit nirgends
		//    Gelaende in den Graben ragt (Probe: lieber tiefere Stapel als eine Gelaendekante im Weg). Blockzellen brauchen den Boden
		//    nur unter der Blockoberkante: 04.12. (Testfenster 4/5) hob ein Felsmodell (FGCliffActor) am Kartenrand in Blockzelle (0,4)
		//    die ganze Karte um 4,4 m, 21 tiefe Zellen reichten mit Karte.MaxLagen nicht mehr bis zum Boden. Jetzt steckt der Fels im Block.
		TArray<float> ZellMin;
		ZellMin.Init(TNumericLimits<float>::Max(), K.Breite * K.Hoehe);
		float Hoechst = -TNumericLimits<float>::Max(), Tiefst = TNumericLimits<float>::Max();
		float HoechstWeg = -TNumericLimits<float>::Max(), HoechstBlock = -TNumericLimits<float>::Max();
		FString HoechstWer;
		FIntPoint HoechstZelle(-1, -1);
		for (int32 y = 0; y < K.Hoehe; ++y)
		{
			for (int32 x = 0; x < K.Breite; ++x)
			{
				if (Art(x, y) == TEXT(' '))
				{
					continue;
				}
				const FVector C = Mitte(x, y, ZBezug);
				for (const FVector2D& O : { FVector2D(0.f, 0.f), FVector2D(-380.f, -380.f), FVector2D(380.f, -380.f), FVector2D(-380.f, 380.f), FVector2D(380.f, 380.f) })
				{
					float Z;
					FString Wer;
					if (Boden(World, C.X + O.X, C.Y + O.Y, ZBezug, Spieler, Z, &Wer))
					{
						ZellMin[y * K.Breite + x] = FMath::Min(ZellMin[y * K.Breite + x], Z);
						if (Z > Hoechst)
						{
							HoechstWer = Wer;
							HoechstZelle = FIntPoint(x, y);
						}
						Hoechst = FMath::Max(Hoechst, Z);
						if (IstBlock(Art(x, y)))
						{
							HoechstBlock = FMath::Max(HoechstBlock, Z);
						}
						else
						{
							HoechstWeg = FMath::Max(HoechstWeg, Z);
						}
						Tiefst = FMath::Min(Tiefst, Z);
					}
				}
				if (ZellMin[y * K.Breite + x] == TNumericLimits<float>::Max())
				{
					Out.Add(TDF(TEXT("Bauen nicht möglich: kein Boden unter Zelle (%d,%d)."), TEXT("Cannot build: no ground under cell (%d,%d)."), x, y));
					S = FStand();
					return;
				}
			}
		}
		const float Graben = TDBalance::Wert(TEXT("Karte.GrabenTiefe"), 5.f) * 100.f;
		S.WegOben = FMath::Max(HoechstWeg + 50.f, HoechstBlock + 50.f - Graben);
		Logge(FString::Printf(TEXT("Boden: hoechster Punkt %.0f in Zelle (%d,%d) von %s, tiefster %.0f; hoechster Weg %.0f, hoechster Block %.0f -> Weg-Oberkante %.0f (%s)"),
			Hoechst, HoechstZelle.X, HoechstZelle.Y, *HoechstWer, Tiefst, HoechstWeg, HoechstBlock, S.WegOben,
			HoechstWeg + 50.f >= HoechstBlock + 50.f - Graben ? TEXT("Weg bestimmt") : TEXT("Block bestimmt")));
		// 04.12. (O3, Entscheidung Marius 03.12. abends): Graben Karte.GrabenTiefe (5 m) statt einer Lage (4 m) - unter der Bandbruecke
		// (1-m-Fundament auf Blockhoehe) waren nur 3 m frei, Elite-Stinger und Nuklear-Hog brauchen 3,6 m. Die Stapel bleiben aus
		// 4-m-Fundamenten von oben nach unten; die unterste Lage reicht dafuer 1 m tiefer in den Boden.
		S.BlockOben = S.WegOben + Graben;
		S.Unten = Tiefst - 500.f;

		// 3) Fundamente: Weg oben auf WegOben, Bloecke und Plaetze Karte.GrabenTiefe hoeher, darunter bis zum Boden (hoechstens Karte.MaxLagen)
		//    09.12. (K10): oberste Lage je Zellart (Asphalt, Beton, Riffelblech, polierter Beton), darunter Beton
		const FTDKBauteil FicsitTeil = { FundamentKlasse, FundamentRezept };
		const FTDKGeladen GWeg = LadeTeil(TeilWeg, FicsitTeil, Lage * 0.5f);
		const FTDKGeladen GBlock = LadeTeil(TeilBlock, FicsitTeil, Lage * 0.5f);
		const FTDKGeladen GPlatz = LadeTeil(TeilPlatz, FicsitTeil, Lage * 0.5f);
		const FTDKGeladen GKern = LadeTeil(TeilKernfeld, FicsitTeil, Lage * 0.5f);
		const FTDKGeladen& GUnten = GBlock;
		auto Oberste = [&GWeg, &GBlock, &GPlatz, &GKern](TCHAR C) -> const FTDKGeladen&
		{
			return C == TEXT('T') ? GPlatz : C == TEXT('#') ? GBlock : C == TEXT('K') ? GKern : GWeg;
		};
		const int32 MaxLagen = FMath::Max(1, TDBalance::Ganz(TEXT("Karte.MaxLagen"), 10));
		int32 Gesetzt = 0, Oberflaechen = 0, Plaetze = 0, Stapel = 0, Taschen = 0;
		for (int32 y = 0; y < K.Hoehe; ++y)
		{
			for (int32 x = 0; x < K.Breite; ++x)
			{
				const TCHAR C = Art(x, y);
				if (C == TEXT(' '))
				{
					continue;
				}
				const float Oben = IstBlock(C) ? S.BlockOben : S.WegOben;
				const float Tiefe = Oben - ZellMin[y * K.Breite + x];
				const int32 Noetig = FMath::Max(1, FMath::CeilToInt(Tiefe / Lage));
				const int32 Lagen = FMath::Min(Noetig, MaxLagen);
				Taschen += Noetig > MaxLagen ? 1 : 0;
				Stapel = FMath::Max(Stapel, Lagen);
				const FVector M = Mitte(x, y, 0.f);
				for (int32 k = 0; k < Lagen; ++k)
				{
					const FTDKGeladen& G = k == 0 ? Oberste(C) : GUnten;
					Gesetzt += Setze(Bau, G.Klasse ? G.Klasse : Fundament, G.Klasse ? G.Rezept : Rezept, FVector(M.X, M.Y, Oben - k * Lage - G.Oben)) ? 1 : 0;
				}
				++Oberflaechen;
				Plaetze += C == TEXT('T') ? 1 : 0;
			}
		}

		// 4) Bandbruecken der Probe: ueber jeder Wegzelle zwischen den beiden Bloecken ein 1-m-Fundament auf Blockhoehe
		int32 Bruecken = 0;
		UClass* BKlasse = LoadClass<AFGBuildable>(nullptr, BrueckeKlasse);
		UClass* BRezept = LoadClass<UFGRecipe>(nullptr, BrueckeRezept);
		const float BOben = Oberkante(BKlasse, 50.f);
		for (const FIntRect& B : TDKarten::Bruecken(K))
		{
			const FIntPoint Schritt(FMath::Sign(B.Max.X - B.Min.X), FMath::Sign(B.Max.Y - B.Min.Y));
			for (FIntPoint P = B.Min + Schritt; BKlasse && P != B.Max; P += Schritt)
			{
				const FVector M = Mitte(P.X, P.Y, S.BlockOben - BOben);
				Bruecken += Setze(Bau, BKlasse, BRezept, M) ? 1 : 0;
			}
		}

		// 4b) 09.12. (K10): Torboegen an den Eingaengen
		int32 Mauern = 0;
		FString TorTeile;
		const int32 Torboegen = BaueTorboegen(Bau, K, Mauern, TorTeile);
		Logge(FString::Printf(TEXT("Optik: Weg %s, Bloecke %s, Plaetze %s, Kernfeld %s%s; %d Torboegen mit %d Mauern (%s)"),
			*GetNameSafe(GWeg.Klasse), *GetNameSafe(GBlock.Klasse), *GetNameSafe(GPlatz.Klasse), *GetNameSafe(GKern.Klasse),
			(GWeg.bErsatz || GBlock.bErsatz || GPlatz.bErsatz || GKern.bErsatz) ? TEXT(" (mit Ersatz)") : TEXT(""), Torboegen, Mauern, *TorTeile));

		// 5) Kern in die Mitte des Kernfelds (nur wenn die Welt noch keinen hat - die Probe laeuft im Modus Aus)
		int32 Kerne = 0;
		for (TActorIterator<ATDDefenseCore> It(World); It; ++It)
		{
			++Kerne;
			S.Kern = *It;
		}
		bool bKernGesetzt = false;
		if (Kerne == 0)
		{
			UClass* KKlasse = LoadClass<AFGBuildable>(nullptr, KernKlasse);
			UClass* KRezept = LoadClass<UFGRecipe>(nullptr, KernRezept);
			S.Kern = KKlasse ? Cast<ATDDefenseCore>(Setze(Bau, KKlasse, KRezept, KernfeldMitte())) : nullptr;
			bKernGesetzt = S.Kern.IsValid();
		}

		// 6) Null-Bereiche (Konzept 7.1), Gegenprobe "ohnenull" setzt keine
		const int32 Nullen = bNull ? SetzeNullBereiche(World) : 0;

		// 7) Netz im Gebiet neu erzeugen lassen (Code-Spawns, Merkzettel Navigationsnetz) und den Aufbau messen
		UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
		if (Nav)
		{
			Nav->AddDirtyArea(Gebiet(), ENavigationDirtyFlag::All);
		}
		S.GebautUm = FPlatformTime::Seconds();
		S.Werte.Add(TEXT("Fundamente"), Gesetzt);
		S.Werte.Add(TEXT("Oberflaechen"), Oberflaechen);
		S.Werte.Add(TEXT("Plaetze"), Plaetze);
		S.Werte.Add(TEXT("PlaetzeDaten"), K.Plaetze);
		S.Werte.Add(TEXT("NullBereiche"), Nullen);
		S.Werte.Add(TEXT("Bruecken"), Bruecken);
		S.Werte.Add(TEXT("Torboegen"), Torboegen);   // 09.12. (K10)
		S.Werte.Add(TEXT("TorMauern"), Mauern);
		S.Werte.Add(TEXT("Kern"), S.Kern.IsValid() ? 1 : 0);
		S.Werte.Add(TEXT("Kerne"), Kerne + (bKernGesetzt ? 1 : 0));
		S.Werte.Add(TEXT("StapelMax"), Stapel);
		S.Werte.Add(TEXT("Taschen"), Taschen);
		S.Werte.Add(TEXT("NetzBereit"), 0);
		S.Werte.Add(TEXT("NetzGemessen"), 0);
		const TWeakObjectPtr<UWorld> Weak(World);
		World->GetTimerManager().SetTimer(S.NetzUhr, FTimerDelegate::CreateLambda([Weak]() { PruefeNetz(Weak); }), 2.f, true, 2.f);

		Logge(FString::Printf(TEXT("gebaut bei (%.0f, %.0f), %d x %d Zellen, %d Oberflaechen, %d Fundamente (bis %d uebereinander, %d Zellen ohne Boden unter dem Stapel), %d Plaetze (Daten %d), %d Bruecken, %d Null-Bereiche%s, Kern %s, Weg-Oberkante %.0f, Block-Oberkante %.0f, Gelaende %.1f m Unterschied, %d Pflanzen geraeumt"),
			S.Ursprung.X, S.Ursprung.Y, K.Breite, K.Hoehe, Oberflaechen, Gesetzt, Stapel, Taschen, Plaetze, K.Plaetze, Bruecken, Nullen, bNull ? TEXT("") : TEXT(" (Gegenprobe ohne Null-Bereiche)"),
			bKernGesetzt ? TEXT("gesetzt") : Kerne > 0 ? TEXT("schon vorhanden (nicht im Kernfeld)") : TEXT("FEHLT"), S.WegOben, S.BlockOben, (Hoechst - Tiefst) / 100.f, Geraeumt));
		Out.Add(TDF(TEXT("Karte %s gebaut: %d Fundamente, %d Plätze, %d Brücken, %d Null-Bereiche%s. Netzaufbau wird gemessen, dann /td karte pruefe."),
			TEXT("Map %s built: %d foundations, %d slots, %d bridges, %d null areas%s. Measuring the navmesh build, then /td karte pruefe."),
			K.Id, Gesetzt, Plaetze, Bruecken, Nullen, bNull ? TEXT("") : TEXT(" (counter-test)")));
	}

	static void Pruefe(UWorld* World, TArray<FString>& Out)
	{
		FStand& S = Stand();
		if (!Gueltig(World))
		{
			Out.Add(TDT(TEXT("Keine Karte gebaut (/td karte vorschau <Id>)."), TEXT("No map built (/td karte vorschau <Id>).")));
			return;
		}
		const FTDKartenDaten& K = *S.Karte;
		UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
		const TArray<const ANavigationData*> Liste = Netze(Nav);
		const TMap<FIntPoint, int32> Ab = Abstaende();
		const TArray<FTDKartenEingang> Eing = TDKarten::Eingaenge(K);
		const FVector Z = Ziel();

		// a) Weg im Korridor: je Netz und Eingang ein Weg zum Kern, jeder Punkt (alle 50 cm) in einer Wegzelle und auf Weghoehe
		int32 Wege = 0, Fehlend = 0, Teil = 0, Ausserhalb = 0, Ueber = 0;
		TArray<FVector> GroessterWeg;
		for (int32 n = 0; n < Liste.Num(); ++n)
		{
			for (const FTDKartenEingang& E : Eing)
			{
				FIntPoint Start;
				if (!StartZelle(E.Zeichen, Ab, Start))
				{
					continue;
				}
				const FWeg W = SucheWeg(Nav, Liste[n], Mitte(Start.X, Start.Y, S.WegOben + 50.f), Z);
				if (!W.bGefunden)
				{
					++Fehlend;
					Logge(FString::Printf(TEXT("Weg im Korridor: Netz %s, Eingang %c - kein Weg gefunden"), *Liste[n]->GetName(), E.Zeichen));
					continue;
				}
				++Wege;
				Teil += W.bVoll ? 0 : 1;
				int32 Raus = 0, Hoch = 0;
				FVector ErsterRaus = FVector::ZeroVector;
				for (int32 i = 0; i + 1 < W.Punkte.Num(); ++i)
				{
					const int32 Teile = FMath::Max(1, FMath::CeilToInt(FVector::Dist(W.Punkte[i], W.Punkte[i + 1]) / 50.f));
					for (int32 t = 0; t <= Teile; ++t)
					{
						const FVector P = FMath::Lerp(W.Punkte[i], W.Punkte[i + 1], float(t) / Teile);
						int32 X, Y;
						const bool bIn = ZelleBei(P, X, Y);
						// der letzte Abschnitt endet am Kern (projiziert, bis 12 m) - der Kern steht im Kernfeld
						if (!bIn || !IstWeg(Art(X, Y)))
						{
							ErsterRaus = Raus == 0 ? P : ErsterRaus;
							++Raus;
						}
						Hoch += P.Z > S.WegOben + 200.f ? 1 : 0;
					}
				}
				Ausserhalb += Raus;
				Ueber += Hoch;
				Logge(FString::Printf(TEXT("Weg im Korridor: Netz %s (Agent %.0f cm), Eingang %c - %s (Ende %.1f m vor dem Zielpunkt), %d Punkte, %d Proben ausserhalb der Wegzellen%s, %d ueber Weghoehe"),
					*Liste[n]->GetName(), Liste[n]->GetConfig().AgentRadius, E.Zeichen, W.bVoll ? TEXT("voll") : TEXT("TEILWEG"), W.LueckeKern, W.Punkte.Num(), Raus,
					Raus > 0 ? *FString::Printf(TEXT(" (erste bei %.0f, %.0f, %.0f)"), ErsterRaus.X, ErsterRaus.Y, ErsterRaus.Z) : TEXT(""), Hoch));
				if (n == Liste.Num() - 1 && GroessterWeg.Num() == 0)
				{
					GroessterWeg = W.Punkte;
				}
			}
		}

		// b) Kein Netz ausserhalb: je Netz und Zelle auf dem Block, unter dem Block, unter dem Weg und auf Bruecken
		TSet<FIntPoint> BrueckenZellen;
		for (const FIntRect& B : TDKarten::Bruecken(K))
		{
			const FIntPoint Schritt(FMath::Sign(B.Max.X - B.Min.X), FMath::Sign(B.Max.Y - B.Min.Y));
			for (FIntPoint P = B.Min + Schritt; P != B.Max; P += Schritt)
			{
				BrueckenZellen.Add(P);
			}
		}
		int32 AufBlock = 0, UnterBlock = 0, UnterWeg = 0, AufBruecke = 0;
		TArray<FString> Stellen;
		for (const ANavigationData* Daten : Liste)
		{
			for (int32 y = 0; y < K.Hoehe; ++y)
			{
				for (int32 x = 0; x < K.Breite; ++x)
				{
					const TCHAR C = Art(x, y);
					FNavLocation L;
					auto Finde = [&](float ZMitte, float ZHalb) { return Nav->ProjectPointToNavigation(Mitte(x, y, ZMitte), L, FVector(300.f, 300.f, ZHalb), Daten); };
					auto Merke = [&](const TCHAR* Was) { if (Stellen.Num() < 8) { Stellen.Add(FString::Printf(TEXT("%s (%d,%d) %s"), Was, x, y, *Daten->GetName())); } };
					if (IstBlock(C))
					{
						if (Finde(S.BlockOben + 50.f, 150.f) && L.Location.Z > S.BlockOben - 100.f) { ++AufBlock; Merke(TEXT("auf Block")); }
						const float Oben = S.BlockOben - 200.f;
						if (Oben > S.Unten && Finde(0.5f * (S.Unten + Oben), 0.5f * (Oben - S.Unten))) { ++UnterBlock; Merke(TEXT("unter Block")); }
					}
					else if (IstWeg(C))
					{
						const float Oben = S.WegOben - 150.f;
						if (Oben > S.Unten && Finde(0.5f * (S.Unten + Oben), 0.5f * (Oben - S.Unten))) { ++UnterWeg; Merke(TEXT("unter Weg")); }
						if (BrueckenZellen.Contains(FIntPoint(x, y)) && Finde(S.BlockOben + 50.f, 150.f) && L.Location.Z > S.WegOben + 200.f) { ++AufBruecke; Merke(TEXT("auf Bruecke")); }
					}
				}
			}
		}
		Logge(FString::Printf(TEXT("Kein Netz ausserhalb: %d Netze, %d Zellen mit Netz auf Bloecken, %d unter Bloecken, %d unter dem Weg, %d auf Bruecken%s%s"),
			Liste.Num(), AufBlock, UnterBlock, UnterWeg, AufBruecke, Stellen.Num() ? TEXT(" - ") : TEXT(""), *FString::Join(Stellen, TEXT("; "))));

		// c) Kapselprobe: groesste Gegnerkapsel entlang des Wegs im groessten Netz, 1-m-Schritte.
		// 03.12. (Testfenster 1: ein Elite-Stinger, Kapsel 1,8 m Halbhoehe, fuhr sich vor der Bandbruecke fest - "blockiert durch
		// SM_Foundation_FicsitSet_8x1_01, 3,00 m ueber Fuss"): die Probe mass mit dem Alpha-Spucker (1,1 m), zaehlte nur Waende (Normale
		// fast waagerecht), nie eine Decke, und traf lebende Gegner (3 Haengestellen ohne, 17 mit Probegegnern). Jetzt Standard Elite-Stinger
		// und Nuklear-Hog (1,8 m), jede Flaeche ausser Boden, nur Weltgeometrie; jede Stelle mit Zelle und Bauteil im Log.
		const float KR = TDBalance::Wert(TEXT("Karte.KapselRadius"), 180.f);
		const float KH = TDBalance::Wert(TEXT("Karte.KapselHalbhoehe"), 180.f);
		// 04.12. (Testfenster 2: 19 Haengestellen, im Log nur die ersten 8 - alle senkrechte Blockwaende an der Kehre; ob die Bruecke
		// dabei war, blieb offen): jede Stelle je Zelle zaehlen, getrennt nach Wand (Neigung 60-120 Grad) und Decke (steiler ueberhaengend)
		int32 Haenger = 0, HaengerWand = 0, HaengerDecke = 0;
		TArray<FVector> HaengerOrte;
		TMap<FString, int32> HaengerJeZelle;
		{
			FCollisionObjectQueryParams Objekte;
			Objekte.AddObjectTypesToQuery(ECC_WorldStatic);
			Objekte.AddObjectTypesToQuery(ECC_WorldDynamic);
			FCollisionQueryParams Abfrage(TEXT("TDKartenKapsel"), false);
			if (S.Kern.IsValid())
			{
				Abfrage.AddIgnoredActor(S.Kern.Get());
			}
			const FCollisionShape Kapsel = FCollisionShape::MakeCapsule(KR, KH);
			for (int32 i = 0; i + 1 < GroessterWeg.Num(); ++i)
			{
				const FVector A = GroessterWeg[i] + FVector(0.f, 0.f, KH + 30.f), B = GroessterWeg[i + 1] + FVector(0.f, 0.f, KH + 30.f);
				const int32 Teile = FMath::Max(1, FMath::CeilToInt(FVector::Dist(A, B) / 100.f));
				for (int32 t = 0; t < Teile; ++t)
				{
					FHitResult H;
					const FVector Von = FMath::Lerp(A, B, float(t) / Teile), Bis = FMath::Lerp(A, B, float(t + 1) / Teile);
					if (World->SweepSingleByObjectType(H, Von, Bis, FQuat::Identity, Objekte, Kapsel, Abfrage) && H.ImpactNormal.Z < 0.5f
						&& !HaengerOrte.ContainsByPredicate([&](const FVector& O) { return FVector::Dist(O, H.ImpactPoint) < 200.f; }))
					{
						HaengerOrte.Add(H.ImpactPoint);
						++Haenger;
						int32 HX = -1, HY = -1;
						ZelleBei(H.ImpactPoint, HX, HY);
						const bool bDecke = H.ImpactNormal.Z < -0.5f;
						HaengerDecke += bDecke ? 1 : 0;
						HaengerWand += bDecke ? 0 : 1;
						const FString Schluessel = FString::Printf(TEXT("%s Zelle (%d,%d) %c, %.1f m ueber dem Weg, %s"), bDecke ? TEXT("Decke") : TEXT("Wand"),
							HX, HY, (HX >= 0 && HY >= 0) ? Art(HX, HY) : TEXT('?'), FMath::RoundToFloat((H.ImpactPoint.Z - S.WegOben) / 50.f) * 0.5f,
							H.GetComponent() ? *H.GetComponent()->GetClass()->GetName() : TEXT("-"));
						++HaengerJeZelle.FindOrAdd(Schluessel);
					}
				}
			}
		}
		TArray<FString> HaengerTexte;
		for (const TPair<FString, int32>& Eintrag : HaengerJeZelle)
		{
			HaengerTexte.Add(FString::Printf(TEXT("%s: %dx"), *Eintrag.Key, Eintrag.Value));
		}
		HaengerTexte.Sort();
		const ARecastNavMesh* KapselNetz = Liste.Num() ? Cast<ARecastNavMesh>(Liste.Last()) : nullptr;
		Logge(FString::Printf(TEXT("Kapselprobe: Radius %.0f cm, Halbhoehe %.0f cm, Weg im Netz %s (Agent-Radius %.0f cm) mit %d Punkten, %d Haengestellen (%d Wand, %d Decke)%s"), KR, KH,
			Liste.Num() ? *Liste.Last()->GetName() : TEXT("-"), KapselNetz ? KapselNetz->AgentRadius : -1.f, GroessterWeg.Num(), Haenger, HaengerWand, HaengerDecke,
			HaengerTexte.Num() ? *(TEXT(": ") + FString::Join(HaengerTexte, TEXT("; "))) : TEXT("")));

		// d) Flugachse: Zellmitten vom Eingang zum Kernfeld in Flughoehe; Kugel (Karte.FlugRadius) auf Hindernisse, Kurven zaehlen
		int32 FlugHindernisse = 0, Kurven = 0, Kehren = 0;
		float FlugLaenge = 0.f;
		const float FlugZ = S.WegOben + K.Flughoehe * 100.f;
		for (const FTDKartenEingang& E : Eing)
		{
			FIntPoint P;
			if (!StartZelle(E.Zeichen, Ab, P))
			{
				continue;
			}
			TArray<FVector> Achse = { Mitte(P.X, P.Y, FlugZ) };
			FIntPoint Richtung(0, 0);
			int32 SeitKurve = 99;
			while (Ab[P] > 0)
			{
				FIntPoint Naechste = P;
				for (const FIntPoint& D : { Richtung, FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
				{
					const int32* A = Ab.Find(P + D);
					if (D != FIntPoint(0, 0) && A && *A == Ab[P] - 1)
					{
						Naechste = P + D;
						break;
					}
				}
				if (Naechste == P)
				{
					break;
				}
				const FIntPoint D = Naechste - P;
				if (Richtung != FIntPoint(0, 0) && D != Richtung)
				{
					++Kurven;
					Kehren += SeitKurve <= 2 ? 1 : 0;
					SeitKurve = 0;
				}
				++SeitKurve;
				Richtung = D;
				P = Naechste;
				Achse.Add(Mitte(P.X, P.Y, FlugZ));
			}
			Achse.Add(FVector(KernfeldMitte().X, KernfeldMitte().Y, FlugZ));
			FCollisionQueryParams Abfrage(TEXT("TDKartenFlug"), false);
			if (S.Kern.IsValid())
			{
				Abfrage.AddIgnoredActor(S.Kern.Get());
			}
			const FCollisionShape Kugel = FCollisionShape::MakeSphere(TDBalance::Wert(TEXT("Karte.FlugRadius"), 200.f));
			for (int32 i = 0; i + 1 < Achse.Num(); ++i)
			{
				FlugLaenge += FVector::Dist(Achse[i], Achse[i + 1]);
				FHitResult H;
				FlugHindernisse += World->SweepSingleByChannel(H, Achse[i], Achse[i + 1], FQuat::Identity, ECC_WorldStatic, Kugel, Abfrage) ? 1 : 0;
			}
		}
		Logge(FString::Printf(TEXT("Flugachse: %.0f m lang in %.0f m ueber dem Weg (%.0f m ueber den Bloecken), %d Kurven, davon %d Kehren, %d Abschnitte mit Hindernis (Kugel %.0f cm)"),
			FlugLaenge / 100.f, K.Flughoehe, K.Flughoehe - (S.BlockOben - S.WegOben) / 100.f, Kurven, Kehren, FlugHindernisse, TDBalance::Wert(TEXT("Karte.FlugRadius"), 200.f)));

		// e) Gegner der Probe: wo stehen sie?
		int32 Lebend = 0, AmKern = 0, GAufBlock = 0, GAusserhalb = 0;
		for (const TWeakObjectPtr<AFGCreature>& G : S.Gegner)
		{
			const AFGCreature* C = G.Get();
			if (!C || !C->IsAliveAndWell())
			{
				continue;
			}
			++Lebend;
			const FVector Fuss = C->GetActorLocation() - FVector(0.f, 0.f, C->GetCapsuleComponent() ? C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 0.f);
			int32 X, Y;
			const bool bIn = ZelleBei(Fuss, X, Y);
			AmKern += S.Kern.IsValid() && FVector::Dist2D(Fuss, S.Kern->GetActorLocation()) < 2000.f ? 1 : 0;
			if (!bIn || Art(X, Y) == TEXT(' ') || Fuss.Z < S.WegOben - 300.f)
			{
				++GAusserhalb;
				Logge(FString::Printf(TEXT("Gegner %s ausserhalb der Karte bei %s"), *C->GetClass()->GetName(), *Fuss.ToCompactString()));
			}
			else if (IstBlock(Art(X, Y)) && Fuss.Z > S.WegOben + 200.f)
			{
				++GAufBlock;
				Logge(FString::Printf(TEXT("Gegner %s auf dem Block (%d,%d) bei %s"), *C->GetClass()->GetName(), X, Y, *Fuss.ToCompactString()));
			}
		}
		Logge(FString::Printf(TEXT("Gegner: %d gespawnt, %d leben, %d am Kern (20 m), %d auf Bloecken, %d ausserhalb"), S.Gegner.Num(), Lebend, AmKern, GAufBlock, GAusserhalb));

		const int32 NetzAusserhalb = AufBlock + UnterBlock + UnterWeg + AufBruecke;
		S.Werte.Add(TEXT("Netze"), Liste.Num());
		S.Werte.Add(TEXT("Wege"), Wege);
		S.Werte.Add(TEXT("WegeFehlend"), Fehlend);
		S.Werte.Add(TEXT("WegeTeil"), Teil);
		S.Werte.Add(TEXT("WegAusserhalb"), Ausserhalb);
		S.Werte.Add(TEXT("WegUeberWeghoehe"), Ueber);
		S.Werte.Add(TEXT("NetzAufBlock"), AufBlock);
		S.Werte.Add(TEXT("NetzUnterBlock"), UnterBlock);
		S.Werte.Add(TEXT("NetzUnterWeg"), UnterWeg);
		S.Werte.Add(TEXT("NetzAufBruecke"), AufBruecke);
		S.Werte.Add(TEXT("NetzAusserhalb"), NetzAusserhalb);
		S.Werte.Add(TEXT("KapselHaenger"), Haenger);
		S.Werte.Add(TEXT("KapselWand"), HaengerWand);
		S.Werte.Add(TEXT("KapselDecke"), HaengerDecke);
		S.Werte.Add(TEXT("FlugHindernisse"), FlugHindernisse);
		S.Werte.Add(TEXT("FlugKurven"), Kurven);
		S.Werte.Add(TEXT("GegnerGespawnt"), S.Gegner.Num());
		S.Werte.Add(TEXT("GegnerLebend"), Lebend);
		S.Werte.Add(TEXT("GegnerAmKern"), AmKern);
		S.Werte.Add(TEXT("GegnerAufBlock"), GAufBlock);
		S.Werte.Add(TEXT("GegnerAusserhalb"), GAusserhalb);
		S.Werte.Add(TEXT("Geprueft"), S.Werte.FindRef(TEXT("Geprueft")) + 1);
		Logge(FString::Printf(TEXT("Pruefung: %d Wege (%d fehlen, %d Teilwege), %d Proben ausserhalb des Korridors, Netz ausserhalb %d, Kapsel-Haengestellen %d, Flug-Hindernisse %d, Netz bereit %s"),
			Wege, Fehlend, Teil, Ausserhalb, NetzAusserhalb, Haenger, FlugHindernisse,
			S.Werte.FindRef(TEXT("NetzBereit")) ? *FString::Printf(TEXT("nach %d s"), S.Werte.FindRef(TEXT("NetzSekunden"))) : TEXT("nein")));
		Out.Add(TDF(TEXT("Karte %s: %d Wege (%d Teilwege), %d Proben außerhalb des Wegs, Netz außerhalb %d, Kapsel-Hängestellen %d, Flug-Hindernisse %d, Gegner auf Blöcken %d."),
			TEXT("Map %s: %d paths (%d partial), %d samples outside the path, navmesh outside %d, capsule snags %d, flight obstacles %d, enemies on blocks %d."),
			K.Id, Wege, Teil, Ausserhalb, NetzAusserhalb, Haenger, FlugHindernisse, GAufBlock));
	}

	static void SpawneNaechsten(TWeakObjectPtr<UWorld> WeakWelt)
	{
		UWorld* World = WeakWelt.Get();
		FStand& S = Stand();
		if (!World || !Gueltig(World) || S.GegnerOffen <= 0 || !S.Kern.IsValid() || !S.GegnerKlasse.IsValid())
		{
			if (World)
			{
				World->GetTimerManager().ClearTimer(S.GegnerUhr);
			}
			return;
		}
		const TMap<FIntPoint, int32> Ab = Abstaende();
		const TArray<FTDKartenEingang> Eing = TDKarten::Eingaenge(*S.Karte);
		FIntPoint Start;
		if (Eing.Num() == 0 || !StartZelle(Eing[0].Zeichen, Ab, Start))
		{
			S.GegnerOffen = 0;
			return;
		}
		const FVector Ort = Mitte(Start.X, Start.Y, S.WegOben + 100.f);
		// 04.12. (Testfenster 2: ein Elite-Stinger und ein Nuklear-Hog der Probe entstanden 1 cm auseinander und kamen nicht los):
		// wie im Spiel (Wellen.SpawnLuecke) erst spawnen, wenn kein lebender Probegegner den Eingang belegt - sonst in 2 s erneut
		const ACharacter* Vorlage = Cast<ACharacter>(S.GegnerKlasse->GetDefaultObject());
		const float Eigen = Vorlage && Vorlage->GetCapsuleComponent() ? Vorlage->GetCapsuleComponent()->GetScaledCapsuleRadius() : 100.f;
		const float Luecke = TDBalance::Wert(TEXT("Wellen.SpawnLuecke"), 0.5f) * 100.f;
		for (const TWeakObjectPtr<AFGCreature>& G : S.Gegner)
		{
			const AFGCreature* Anderer = G.Get();
			if (Anderer && Anderer->IsAliveAndWell() && Anderer->GetCapsuleComponent()
				&& FVector::Dist2D(Anderer->GetActorLocation(), Ort) < Eigen + Anderer->GetCapsuleComponent()->GetScaledCapsuleRadius() + Luecke)
			{
				return;
			}
		}
		bool bVoll = false;
		const TArray<FVector> Weg = UTDGegnerHirn::BerechneWeg(World, Ort, S.Kern.Get(), &bVoll);
		AFGCreature* C = UTDGegnerHirn::Spawne(World, S.GegnerKlasse.Get(), Ort, Weg, S.Kern.Get(), 1.f);
		if (C)
		{
			S.Gegner.Add(C);
		}
		--S.GegnerOffen;
		Logge(FString::Printf(TEXT("Gegner %s %s am Eingang %c (Weg %s, %d Punkte), noch %d"), *S.GegnerKlasse->GetName(), C ? TEXT("gespawnt") : TEXT("NICHT gespawnt"),
			Eing[0].Zeichen, bVoll ? TEXT("voll") : TEXT("Teilweg"), Weg.Num(), S.GegnerOffen));
		if (S.GegnerOffen <= 0)
		{
			World->GetTimerManager().ClearTimer(S.GegnerUhr);
		}
	}
}

namespace TDKartenProbe
{
	namespace D = TDKartenProbeDetail;

	void Befehl(UWorld* World, AFGPlayerController* Player, const TArray<FString>& Args, TArray<FString>& Out)
	{
		if (!World)
		{
			return;
		}
		const FString Was = Args.Num() > 0 ? Args[0].ToLower() : FString(TEXT("liste"));
		APawn* Spieler = Player ? Player->GetPawn() : nullptr;
		if (Was == TEXT("liste"))
		{
			for (int32 i = 0; i < TDKarten::Anzahl(); ++i)
			{
				const FTDKartenDaten* K = TDKarten::Nach(i);
				Out.Add(FString::Printf(TEXT("%s v%d: %s - %d x %d, %d %s%s"), K->Id, K->Version, *TDKarten::Name(*K), K->Breite, K->Hoehe, K->Plaetze,
					*TDT(TEXT("Plätze"), TEXT("slots")), K->bNurEntwickler ? *TDT(TEXT(" (Entwickler)"), TEXT(" (developer)")) : TEXT("")));
			}
			return;
		}
		if (Was == TEXT("vorschau"))
		{
			const FTDKartenDaten* K = Args.Num() > 1 ? TDKarten::Finde(Args[1]) : nullptr;
			if (!K)
			{
				Out.Add(TDT(TEXT("Karte unbekannt. /td karte liste zeigt alle."), TEXT("Unknown map. /td karte liste shows all.")));
				return;
			}
			bool bNull = true;
			FVector2D Bei;
			bool bBei = false;
			for (int32 i = 2; i < Args.Num(); ++i)
			{
				if (Args[i].Equals(TEXT("ohnenull"), ESearchCase::IgnoreCase))
				{
					bNull = false;
				}
				else if (Args[i].Equals(TEXT("bei"), ESearchCase::IgnoreCase) && i + 2 < Args.Num() && Args[i + 1].Equals(TEXT("ort"), ESearchCase::IgnoreCase) && Args[i + 2].IsNumeric())
				{
					// 0.15 K4: bei ort <Rang> - Treffer der letzten Kartenortsuche fuer diese Karte
					FVector Mitte;
					if (!UTDKernplatz::KartenOrt(K->Id, FCString::Atoi(*Args[i + 2]), Mitte))
					{
						Out.Add(TDF(TEXT("Kein Ort O%s für %s - erst /td karte ortsuche <Biom>."), TEXT("No site O%s for %s - run /td karte ortsuche <biome> first."), *Args[i + 2], K->Id));
						return;
					}
					Bei = FVector2D(Mitte.X, Mitte.Y);
					bBei = true;
					i += 2;
				}
				else if (Args[i].Equals(TEXT("bei"), ESearchCase::IgnoreCase) && i + 2 < Args.Num() && Args[i + 1].IsNumeric() && Args[i + 2].IsNumeric())
				{
					Bei = FVector2D(FCString::Atof(*Args[i + 1]), FCString::Atof(*Args[i + 2]));
					bBei = true;
					i += 2;
				}
			}
			D::Vorschau(World, Spieler, *K, bNull, bBei ? &Bei : nullptr, Out);
			return;
		}
		if (Was == TEXT("pruefe") || Was == TEXT("prüfe"))
		{
			D::Pruefe(World, Out);
			return;
		}
		// 0.15 K4: Orte fuer die Karten suchen (Scan des Bioms) und ansehen
		if (Was == TEXT("ortsuche"))
		{
			UTDKernplatz* Platz = UTDKernplatz::Get(World);
			const FString Ziel = Args.Num() > 1 ? Args[1] : FString();
			if (Platz)
			{
				Out.Add(Ziel.Equals(TEXT("stop"), ESearchCase::IgnoreCase) ? Platz->StoppeScan() : Platz->StarteScan(Ziel, Spieler, true));
			}
			return;
		}
		if (Was == TEXT("ort"))
		{
			UTDKernplatz* Platz = UTDKernplatz::Get(World);
			const FTDKartenDaten* K = Args.Num() > 1 ? TDKarten::Finde(Args[1]) : nullptr;
			if (Platz && K)
			{
				Out.Add(Platz->ZeigeKartenOrt(K->Id, Args.Num() > 2 ? FCString::Atoi(*Args[2]) : 1, Spieler));
			}
			else
			{
				Out.Add(TDT(TEXT("/td karte ort <Karte> <1-5>"), TEXT("/td karte ort <map> <1-5>")));
			}
			return;
		}
		if (Was == TEXT("gegner"))
		{
			D::FStand& S = D::Stand();
			if (!D::Gueltig(World) || !S.Kern.IsValid())
			{
				Out.Add(TDT(TEXT("Erst eine Karte mit Kern bauen (/td karte vorschau <Id>)."), TEXT("Build a map with a core first (/td karte vorschau <Id>).")));
				return;
			}
			const FString ArtName = Args.Num() > 1 ? Args[1].ToLower() : FString(TEXT("hog"));
			UClass* Klasse = nullptr;
			for (const D::FGegnerArt& A : D::GegnerArten)
			{
				if (ArtName == A.Name)
				{
					Klasse = LoadClass<AFGCreature>(nullptr, A.Pfad);
				}
			}
			if (!Klasse)
			{
				FString Namen;
				for (const D::FGegnerArt& A : D::GegnerArten)
				{
					Namen += Namen.IsEmpty() ? FString(A.Name) : FString(TEXT(", ")) + A.Name;
				}
				Out.Add(TDF(TEXT("Gegnerart unbekannt. Möglich: %s"), TEXT("Unknown enemy type. Possible: %s"), *Namen));
				return;
			}
			S.GegnerKlasse = Klasse;
			S.GegnerOffen = Args.Num() > 2 && Args[2].IsNumeric() ? FMath::Clamp(FCString::Atoi(*Args[2]), 1, 50) : 5;
			const TWeakObjectPtr<UWorld> Weak(World);
			World->GetTimerManager().SetTimer(S.GegnerUhr, FTimerDelegate::CreateLambda([Weak]() { D::SpawneNaechsten(Weak); }), 2.f, true, 0.1f);
			Out.Add(TDF(TEXT("%d Gegner (%s) laufen im Abstand von 2 s los."), TEXT("%d enemies (%s) start 2 s apart."), S.GegnerOffen, *ArtName));
			return;
		}
		Out.Add(TDT(TEXT("/td karte liste | vorschau <Id> [ohnenull] [bei X Y] | pruefe | gegner <Art> [n]"), TEXT("/td karte liste | vorschau <Id> [ohnenull] [bei X Y] | pruefe | gegner <type> [n]")));
	}

	ATDDefenseCore* BaueFuerSpiel(UWorld* World, APawn* Spieler, const FTDKartenDaten& K, const FVector& Mitte, TArray<FString>& Out)
	{
		const FVector2D Bei(Mitte.X, Mitte.Y);
		D::Vorschau(World, Spieler, K, true, &Bei, Out);
		D::FStand& S = D::Stand();
		ATDDefenseCore* Kern = D::Gueltig(World) && S.Karte == &K ? S.Kern.Get() : nullptr;
		if (!Kern)
		{
			return nullptr;
		}
		Kern->mLaufKarte = K.Id;
		Kern->mLaufKarteVersion = K.Version;
		Kern->mKarteUrsprung = FVector(S.Ursprung.X, S.Ursprung.Y, S.Unten);
		Kern->mKarteWegOben = S.WegOben;
		Kern->mKarteBlockOben = S.BlockOben;
		return Kern;
	}

	FString StelleWiederHer(ATDDefenseCore* Kern)
	{
		UWorld* World = Kern ? Kern->GetWorld() : nullptr;
		const FTDKartenDaten* K = Kern ? TDKarten::Finde(Kern->mLaufKarte) : nullptr;
		if (!World || !K)
		{
			return TEXT("Karte unbekannt - keine Null-Bereiche");
		}
		D::FStand& S = D::Stand();
		if (D::Gueltig(World))
		{
			return TEXT("schon wiederhergestellt");
		}
		S = D::FStand();
		S.Karte = K;
		S.Welt = World;
		S.Ursprung = FVector2D(Kern->mKarteUrsprung.X, Kern->mKarteUrsprung.Y);
		S.Unten = Kern->mKarteUrsprung.Z;
		S.WegOben = Kern->mKarteWegOben;
		S.BlockOben = Kern->mKarteBlockOben;
		S.Kern = Kern;
		S.GebautUm = FPlatformTime::Seconds();
		const int32 Nullen = D::SetzeNullBereiche(World);
		if (UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World))
		{
			Nav->AddDirtyArea(D::Gebiet(), ENavigationDirtyFlag::All);
		}
		S.Werte.Add(TEXT("NullBereiche"), Nullen);
		S.Werte.Add(TEXT("Kern"), 1);
		S.Werte.Add(TEXT("Wiederhergestellt"), 1);
		S.Werte.Add(TEXT("NetzBereit"), 0);
		S.Werte.Add(TEXT("NetzGemessen"), 0);
		const TWeakObjectPtr<UWorld> Weak(World);
		World->GetTimerManager().SetTimer(S.NetzUhr, FTimerDelegate::CreateLambda([Weak]() { D::PruefeNetz(Weak); }), 2.f, true, 2.f);
		const FString Text = FString::Printf(TEXT("%d Null-Bereiche neu gesetzt (Version gebaut %d, Daten %d%s)"), Nullen, Kern->mLaufKarteVersion, K->Version,
			Kern->mLaufKarteVersion != K->Version ? TEXT(", Karte geaendert - der Stand wird nicht umgebaut") : TEXT(""));
		D::Logge(Text);
		return Text;
	}

	int32 NetzStand(UWorld* World)
	{
		const D::FStand& S = D::Stand();
		if (!World || !D::Gueltig(World))
		{
			return 0;
		}
		const int32* Gemessen = S.Werte.Find(TEXT("NetzGemessen"));
		const int32* Bereit = S.Werte.Find(TEXT("NetzBereit"));
		if (!Gemessen || *Gemessen == 0)
		{
			return -1;
		}
		return Bereit && *Bereit == 1 ? 1 : 0;
	}

	bool Startpunkte(UWorld* World, TArray<FVector>& OutOrte, TArray<int32>& OutAbWelle, TArray<TCHAR>& OutZeichen)
	{
		const D::FStand& S = D::Stand();
		if (!World || !D::Gueltig(World))
		{
			return false;
		}
		const TMap<FIntPoint, int32> Ab = D::Abstaende();
		for (const FTDKartenEingang& E : TDKarten::Eingaenge(*S.Karte))
		{
			FIntPoint Start;
			if (D::StartZelle(E.Zeichen, Ab, Start))
			{
				OutOrte.Add(D::Mitte(Start.X, Start.Y, S.WegOben + 50.f));
				OutAbWelle.Add(E.AbWelle);
				OutZeichen.Add(E.Zeichen);
			}
		}
		return OutOrte.Num() > 0;
	}

	bool Feld(const FString& Name, int32& OutWert, FString& OutText)
	{
		const D::FStand& S = D::Stand();
		if (!S.Karte || !S.Welt.IsValid())
		{
			OutText = TEXT("keine Karte gebaut");
			return false;
		}
		if (const int32* W = S.Werte.Find(Name))
		{
			OutWert = *W;
			return true;
		}
		TArray<FString> Namen;
		S.Werte.GetKeys(Namen);
		OutText = FString::Printf(TEXT("Feld %s unbekannt oder noch nicht gemessen (bekannt: %s)"), *Name, *FString::Join(Namen, TEXT(", ")));
		return false;
	}

	// 06.12. (K8): Hilfen fuer Wellen und Flieger

	bool AufWeg(UWorld* World, const FVector& Fuss, bool* OutImRaster)
	{
		if (OutImRaster)
		{
			*OutImRaster = false;
		}
		if (!World || !D::Gueltig(World))
		{
			return false;
		}
		int32 X, Y;
		const bool bIn = D::ZelleBei(Fuss, X, Y);
		if (OutImRaster)
		{
			*OutImRaster = bIn;
		}
		// im Graben: unter der Blockoberkante (ein springender Stinger zaehlt nicht als neben dem Weg), unten bis 3 m unter dem Weg
		return bIn && D::IstWeg(D::Art(X, Y)) && Fuss.Z < D::Stand().BlockOben - 50.f && Fuss.Z > D::Stand().WegOben - 300.f;
	}

	float AbstandZumWeg(UWorld* World, const FVector& Ort)
	{
		if (!World || !D::Gueltig(World))
		{
			return -1.f;
		}
		const D::FStand& S = D::Stand();
		const int32 X0 = FMath::FloorToInt((Ort.X - S.Ursprung.X) / D::Zelle);
		const int32 Y0 = FMath::FloorToInt((Ort.Y - S.Ursprung.Y) / D::Zelle);
		float Bester = -1.f;
		for (int32 y = Y0 - 2; y <= Y0 + 2; ++y)
		{
			for (int32 x = X0 - 2; x <= X0 + 2; ++x)
			{
				if (x < 0 || y < 0 || x >= S.Karte->Breite || y >= S.Karte->Hoehe || !D::IstWeg(D::Art(x, y)))
				{
					continue;
				}
				const FBox2D Feld(FVector2D(S.Ursprung.X + x * D::Zelle, S.Ursprung.Y + y * D::Zelle), FVector2D(S.Ursprung.X + (x + 1) * D::Zelle, S.Ursprung.Y + (y + 1) * D::Zelle));
				const float A = FMath::Sqrt(Feld.ComputeSquaredDistanceToPoint(FVector2D(Ort.X, Ort.Y)));
				Bester = Bester < 0.f ? A : FMath::Min(Bester, A);
			}
		}
		return Bester;
	}

	int32 ProbenAusserhalb(UWorld* World, const TArray<FVector>& Punkte, FVector& OutErster)
	{
		if (!World || !D::Gueltig(World))
		{
			return 0;
		}
		int32 Raus = 0;
		for (int32 i = 0; i + 1 < Punkte.Num(); ++i)
		{
			const int32 Teile = FMath::Max(1, FMath::CeilToInt(FVector::Dist(Punkte[i], Punkte[i + 1]) / 50.f));
			for (int32 t = 0; t <= Teile; ++t)
			{
				const FVector P = FMath::Lerp(Punkte[i], Punkte[i + 1], float(t) / Teile);
				int32 X, Y;
				// wie die Probe: Zelle zaehlt, Hoehe nicht (Wegpunkte liegen auf dem Netz, der letzte Abschnitt endet am Kern)
				if (!D::ZelleBei(P, X, Y) || !D::IstWeg(D::Art(X, Y)))
				{
					OutErster = Raus == 0 ? P : OutErster;
					++Raus;
				}
			}
		}
		return Raus;
	}

	/** Zellfolge vom Startfeld eines Eingangs bis ins Kernfeld (Abstand 0), wie die Flugachse der Probe */
	static TArray<FIntPoint> ZellWeg(TCHAR Eingang)
	{
		TArray<FIntPoint> Weg;
		const TMap<FIntPoint, int32> Ab = D::Abstaende();
		FIntPoint P;
		if (!D::StartZelle(Eingang, Ab, P))
		{
			return Weg;
		}
		Weg.Add(P);
		FIntPoint Richtung(0, 0);
		while (Ab[P] > 0)
		{
			FIntPoint Naechste = P;
			for (const FIntPoint& Dir : { Richtung, FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
			{
				const int32* A = Ab.Find(P + Dir);
				if (Dir != FIntPoint(0, 0) && A && *A == Ab[P] - 1)
				{
					Naechste = P + Dir;
					break;
				}
			}
			if (Naechste == P)
			{
				break;
			}
			Richtung = Naechste - P;
			P = Naechste;
			Weg.Add(P);
		}
		return Weg;
	}

	bool Flugbahn(UWorld* World, TCHAR Eingang, TArray<FVector>& Out)
	{
		Out.Reset();
		if (!World || !D::Gueltig(World))
		{
			return false;
		}
		const D::FStand& S = D::Stand();
		const TArray<FIntPoint> Zellen = ZellWeg(Eingang);
		if (Zellen.Num() == 0)
		{
			return false;
		}
		const float FlugZ = S.WegOben + S.Karte->Flughoehe * 100.f;
		for (int32 i = 0; i < Zellen.Num(); ++i)
		{
			// nur Eckpunkte: ein Punkt, an dem die Richtung wechselt, dazu Anfang und Ende
			const bool bEcke = i == 0 || i == Zellen.Num() - 1 || (Zellen[i] - Zellen[i - 1]) != (Zellen[i + 1] - Zellen[i]);
			if (bEcke)
			{
				Out.Add(D::Mitte(Zellen[i].X, Zellen[i].Y, FlugZ));
			}
		}
		const FVector KM = D::KernfeldMitte();
		Out.Add(FVector(KM.X, KM.Y, FlugZ));
		return true;
	}

	bool SpawnZellen(UWorld* World, TCHAR Eingang, int32 Anzahl, TArray<FVector>& Out)
	{
		Out.Reset();
		if (!World || !D::Gueltig(World))
		{
			return false;
		}
		const TArray<FIntPoint> Zellen = ZellWeg(Eingang);
		// 06.12. (Karte-Flieger 08:01: ein Klippen-Hog fiel am Eingang ueber die offene Kartenkante, Gedraenge in der Eingangszelle):
		// die Eingangszelle selbst liegt an der Kante - gespawnt wird ab der Zelle dahinter
		for (int32 i = Zellen.Num() > 1 ? 1 : 0, n = 0; i < Zellen.Num() && n < Anzahl; ++i, ++n)
		{
			// nur Wegzellen, nie das Kernfeld (kurze Karten)
			if (D::Art(Zellen[i].X, Zellen[i].Y) == TEXT('K'))
			{
				break;
			}
			Out.Add(D::Mitte(Zellen[i].X, Zellen[i].Y, D::Stand().WegOben + 50.f));
		}
		return Out.Num() > 0;
	}

	bool Aktiv(UWorld* World)
	{
		return World && D::Gueltig(World);
	}

	float Freiraum(UWorld* World, const FVector& Ort)
	{
		if (!World || !D::Gueltig(World))
		{
			return -1.f;
		}
		const D::FStand& S = D::Stand();
		const int32 X0 = FMath::FloorToInt((Ort.X - S.Ursprung.X) / D::Zelle);
		const int32 Y0 = FMath::FloorToInt((Ort.Y - S.Ursprung.Y) / D::Zelle);
		float Bester = 2.f * D::Zelle;
		for (int32 y = Y0 - 1; y <= Y0 + 1; ++y)
		{
			for (int32 x = X0 - 1; x <= X0 + 1; ++x)
			{
				const bool bImRaster = x >= 0 && y >= 0 && x < S.Karte->Breite && y < S.Karte->Hoehe;
				if (bImRaster && D::IstWeg(D::Art(x, y)))
				{
					continue;
				}
				const FBox2D Feld(FVector2D(S.Ursprung.X + x * D::Zelle, S.Ursprung.Y + y * D::Zelle), FVector2D(S.Ursprung.X + (x + 1) * D::Zelle, S.Ursprung.Y + (y + 1) * D::Zelle));
				Bester = FMath::Min(Bester, FMath::Sqrt(Feld.ComputeSquaredDistanceToPoint(FVector2D(Ort.X, Ort.Y))));
			}
		}
		return Bester;
	}

	bool ZellMitte(UWorld* World, const FVector& Ort, FVector& OutMitte)
	{
		int32 X, Y;
		if (!World || !D::Gueltig(World) || !D::ZelleBei(Ort, X, Y) || !D::IstWeg(D::Art(X, Y)))
		{
			return false;
		}
		OutMitte = D::Mitte(X, Y, D::Stand().WegOben);
		return true;
	}

	bool Gehweg(UWorld* World, const FVector& Ort, const FVector& Ziel, TArray<FVector>& Out)
	{
		Out.Reset();
		int32 X, Y;
		if (!World || !D::Gueltig(World) || !D::ZelleBei(Ort, X, Y) || !D::IstWeg(D::Art(X, Y)))
		{
			return false;
		}
		const D::FStand& S = D::Stand();
		const TMap<FIntPoint, int32> Ab = D::Abstaende();
		FIntPoint P(X, Y);
		if (!Ab.Contains(P))
		{
			return false;
		}
		// Jede Zellmitte, nicht nur die Ecken: der Gegner peilt 6 m voraus auf dem Weg - zwischen zwei weit entfernten Ecken schnitte
		// er die Innenecke (Simulation 06.12.: Mittellinie mit allen Zellmitten haelt 3,4 m Abstand zur Innenecke, auch in der Kehre)
		Out.Add(Ort);
		FIntPoint Richtung(0, 0);
		while (Ab[P] > 0)
		{
			FIntPoint Naechste = P;
			for (const FIntPoint& Dir : { Richtung, FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
			{
				const int32* A = Ab.Find(P + Dir);
				if (Dir != FIntPoint(0, 0) && A && *A == Ab[P] - 1)
				{
					Naechste = P + Dir;
					break;
				}
			}
			if (Naechste == P)
			{
				break;
			}
			Richtung = Naechste - P;
			P = Naechste;
			Out.Add(D::Mitte(P.X, P.Y, S.WegOben));
		}
		Out.Add(FVector(Ziel.X, Ziel.Y, S.WegOben));
		return Out.Num() >= 2;
	}

	float Restweg(UWorld* World, const FVector& Ort)
	{
		int32 X, Y;
		if (!World || !D::Gueltig(World) || !D::ZelleBei(Ort, X, Y) || !D::IstWeg(D::Art(X, Y)))
		{
			return -1.f;
		}
		const TMap<FIntPoint, int32> Ab = D::Abstaende();
		FIntPoint P(X, Y);
		const FVector KM = D::KernfeldMitte();
		if (!Ab.Contains(P))
		{
			return -1.f;
		}
		if (Ab[P] == 0)
		{
			return FVector::Dist2D(Ort, KM);
		}
		// vom Punkt zur Mitte der naechsten Zelle, dann je Zelle 8 m bis ins Kernfeld, dann zur Kernfeldmitte
		float Rest = 0.f;
		FVector Von = Ort;
		while (Ab[P] > 0)
		{
			FIntPoint Naechste = P;
			for (const FIntPoint& Dir : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
			{
				const int32* A = Ab.Find(P + Dir);
				if (A && *A == Ab[P] - 1)
				{
					Naechste = P + Dir;
					break;
				}
			}
			if (Naechste == P)
			{
				return -1.f;
			}
			const FVector M = D::Mitte(Naechste.X, Naechste.Y, Ort.Z);
			Rest += FVector::Dist2D(Von, M);
			Von = M;
			P = Naechste;
		}
		return Rest + FVector::Dist2D(Von, KM);
	}

	int32 GeschenkeDurchlaessig(UWorld* World)
	{
		if (!World || !D::Gueltig(World))
		{
			return 0;
		}
		const FBox Gebiet = D::Gebiet();
		int32 Neu = 0;
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			if (!It->GetClass()->GetName().Contains(TEXT("GiftBundle")) || !Gebiet.IsInsideXY(It->GetActorLocation()))
			{
				continue;
			}
			TArray<UPrimitiveComponent*> Teile;
			It->GetComponents<UPrimitiveComponent>(Teile);
			for (UPrimitiveComponent* Teil : Teile)
			{
				if (Teil && Teil->GetCollisionResponseToChannel(ECC_Pawn) != ECR_Ignore)
				{
					Teil->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
					++Neu;
				}
			}
		}
		return Neu;
	}

	void Zaehle(UWorld* World, const FString& Name, int32 Plus)
	{
		if (World && D::Gueltig(World))
		{
			D::Stand().Werte.FindOrAdd(Name) += Plus;
		}
	}

	void Hoechstwert(UWorld* World, const FString& Name, int32 Wert)
	{
		if (World && D::Gueltig(World))
		{
			int32& W = D::Stand().Werte.FindOrAdd(Name);
			W = FMath::Max(W, Wert);
		}
	}
}
