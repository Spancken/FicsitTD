#include "TDGegnerHirn.h"
#include "TDGate.h"
#include "TDLureBeacon.h"
#include "TDBautenErweitert.h"
#include "TDKernplatz.h"
#include "TDKartenProbe.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "TDForschung.h"
#include "TDPionier.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "TDLaufProtokoll.h"
#include "TDBalance.h"
#include "FicsitTDModule.h"
#include "TDDamageable.h"
#include "TDDecoy.h"
#include "TDDefenseCore.h"
#include "TDNavFilter.h"
#include "TDWaveSubsystem.h"
#include "TDLeistung.h"
#include "TDDefenseWall.h"
#include "TDBarrier.h"
#include "TDTestWall.h"
#include "AI/FGCreatureController.h"
#include "Creature/FGCreatureAction.h"
#include "BrainComponent.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimInstance.h"
#include "Engine/OverlapResult.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Creature/FGCreature.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "FGHealthComponent.h"
#include "FGItemPickup.h"
#include "TDSicherheitsnetz.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AI/Navigation/AvoidanceManager.h"
#include "NavigationPath.h"
#include "NavigationData.h"
#include "NavigationSystem.h"

float UTDGegnerHirn::TempoFaktor = 1.f;
int32 UTDGegnerHirn::AnimNurSichtbarErzwungen = -1;
int32 UTDGegnerHirn::KollisionErzwungen = -1;
int32 UTDGegnerHirn::RagdollErzwungen = -1;
bool UTDGegnerHirn::bAngriffAus = false;
int32 UTDGegnerHirn::SuchgrenzeErreicht = 0;

namespace TDHirn
{
	static const TCHAR* MontageHog = TEXT("/Game/FactoryGame/Character/Creature/Enemy/Hog/Animation/HogAttackMontage.HogAttackMontage");
	static const TCHAR* MontageSpitter = TEXT("/Game/FactoryGame/Character/Creature/Enemy/Spitter/Animation/SpitterAttackMontage.SpitterAttackMontage");
	static const TCHAR* MontageStinger = TEXT("/Game/FactoryGame/Character/Creature/Enemy/Stinger/Animation/Attack_02_Montage.Attack_02_Montage");
	static const TCHAR* MontageStingerKlein = TEXT("/Game/FactoryGame/Character/Creature/Enemy/Stinger/Animation/Attack_02_MontageSmall.Attack_02_MontageSmall");

	/** Punkt auf einem Weg (Polylinie) nach Strecke cm */
	static FVector PunktAufWeg(const TArray<FVector>& Weg, float Strecke)
	{
		for (int32 i = 1; i < Weg.Num(); ++i)
		{
			const float L = FVector::Dist(Weg[i - 1], Weg[i]);
			if (Strecke <= L)
			{
				return FMath::Lerp(Weg[i - 1], Weg[i], L > 0.f ? Strecke / L : 0.f);
			}
			Strecke -= L;
		}
		return Weg.Last();
	}

	/** Wegstrecke (cm) bis zum Punkt des Weges, der Ort am naechsten liegt; Gesamt = Laenge des Weges */
	// 0.9.5 (Mono-Tesla bis W50, Verlauf und Nachpruefung der Nachzuegler: Netz stabil, trotzdem Schleifen): gesucht wurde das
	// naechste Wegstueck ueber den ganzen Weg. Fuehrt ein Umweg als U dicht an der eigenen Stelle vorbei, sprang der Fortschritt
	// auf das Rueckstueck - der Gegner kuerzte das U ab, stand wieder in der Sackgasse, bekam wieder das U (56 von 83 Nachzueglern).
	// Mit Vorher >= 0 wird nur im Fenster 15 m zurueck bis 40 m voraus gesucht; Vorher < 0 sucht ueber den ganzen Weg (Ersatzweg).
	static float WegFortschritt(const TArray<FVector>& Weg, const FVector& Ort, float& Gesamt, float Vorher = -1.f)
	{
		float Fortschritt = 0.f, BesterAbstand = TNumericLimits<float>::Max();
		float Fenster = 0.f, FensterAbstand = TNumericLimits<float>::Max();
		const float Von = Vorher - 1500.f, Bis = Vorher + 4000.f;
		Gesamt = 0.f;
		for (int32 i = 1; i < Weg.Num(); ++i)
		{
			const float Stueck = FVector::Dist(Weg[i - 1], Weg[i]);
			const FVector Nah = FMath::ClosestPointOnSegment(Ort, Weg[i - 1], Weg[i]);
			const float D = FVector::DistSquared2D(Nah, Ort);
			const float Stelle = Gesamt + FVector::Dist(Weg[i - 1], Nah);
			if (D < BesterAbstand)
			{
				BesterAbstand = D;
				Fortschritt = Stelle;
			}
			if (Vorher >= 0.f && Gesamt + Stueck >= Von && Gesamt <= Bis)
			{
				const float Eingegrenzt = FMath::Clamp(Stelle, FMath::Max(Gesamt, Von), FMath::Min(Gesamt + Stueck, Bis));
				const FVector Punkt = Stueck > 1.f ? FMath::Lerp(Weg[i - 1], Weg[i], (Eingegrenzt - Gesamt) / Stueck) : Weg[i];
				const float DF = FVector::DistSquared2D(Punkt, Ort);
				if (DF < FensterAbstand)
				{
					FensterAbstand = DF;
					Fenster = Eingegrenzt;
				}
			}
			Gesamt += Stueck;
		}
		return Vorher >= 0.f && FensterAbstand < TNumericLimits<float>::Max() ? Fenster : Fortschritt;
	}

	/** 26.12. (Kante-Vergleich 07:28, Bohrung: 6 Hogs hingen an Beeren- und Nussbuescheln, die Probe meldete "frei"): die Ausnahme fuer
	 *  liegende Beute (23.12.) galt fuer alle AFGItemPickup, also auch fuer Buesche, die den Koerper aufhalten. Kein Hindernis ist nur
	 *  Sammelbares, das die Kapsel durchlaesst. */
	static bool IstDurchlaessig(const FHitResult& Hit, const UCapsuleComponent* Kapsel)
	{
		const UPrimitiveComponent* Teil = Hit.GetComponent();
		// 27.12. (Release 12:41 und Diag-Gras 13:01, Gras-S8: Gegner kehrten auf freiem Weg vor BP_GasPillar_03_C/OverlapBox um, die Kapselprobe
		// mit dem Kanal der Bewegung meldete an derselben Stelle "1 m voraus frei"): die Abfrage nach Objektart meldet auch reine
		// Ausloeseflaechen (die Gaswolke der Gassaeule) als Treffer. Hindernis ist nur, was die Kapsel nach den Regeln der Bewegung aufhaelt.
		if (Teil && Kapsel && TDBalance::Wert(TEXT("Gegner.NurEchteHindernisse"), 1.f) > 0.f)
		{
			return Teil->GetCollisionResponseToChannel(Kapsel->GetCollisionObjectType()) != ECR_Block
				|| Kapsel->GetCollisionResponseToChannel(Teil->GetCollisionObjectType()) != ECR_Block;
		}
		return Hit.GetActor() && Hit.GetActor()->IsA<AFGItemPickup>() && Teil && Teil->GetCollisionResponseToChannel(ECC_Pawn) != ECR_Block;
	}

	/** Ist der Weg in Richtung frei? Kugel in Koerperbreite 3 m voraus; flache Flaechen (Boden) zaehlen nicht */
	static bool RichtungFrei(UWorld* World, const AActor* Kreatur, const FVector& Richtung, float Radius, FString* OutWas = nullptr)
	{
		const FVector Start = Kreatur->GetActorLocation();
		const FVector Ende = Start + Richtung * (300.f + Radius);
		FCollisionQueryParams Query(TEXT("TDHirnAusweichen"), false, Kreatur);
		// Logistik ist kein Hindernis (dieselben Actors, die die Kapsel beim Laufen ignoriert)
		if (const ACharacter* Figur = Cast<ACharacter>(Kreatur))
		{
			if (const UCapsuleComponent* Kapsel = Figur->GetCapsuleComponent())
			{
				Query.AddIgnoredActors(Kapsel->GetMoveIgnoreActors());
			}
		}
		FCollisionObjectQueryParams Objekte;
		Objekte.AddObjectTypesToQuery(ECC_WorldStatic);
		Objekte.AddObjectTypesToQuery(ECC_WorldDynamic);
		// 0.78.3 (Prueflauf 18:25: 94 Festgefahrene mit Antrieb, aber Tempo 0 vor Felsen/Pflanzen mit 30-35 Grad): mit der echten
		// Kapsel tasten (ohne die Stufe, die er hinaufsteigt) und die Neigungsgrenze der Bewegung nehmen statt Kugel in Koerpermitte und 45 Grad
		const ACharacter* Figur = Cast<ACharacter>(Kreatur);
		const UCapsuleComponent* Kapsel = Figur ? Figur->GetCapsuleComponent() : nullptr;
		const UCharacterMovementComponent* Bewegung = Figur ? Figur->GetCharacterMovement() : nullptr;
		const float Stufe = Bewegung ? Bewegung->MaxStepHeight : 45.f;
		const float Halb = Kapsel ? FMath::Max(Kapsel->GetScaledCapsuleHalfHeight() - Stufe * 0.5f, Radius) : Radius;
		const FVector Hoch(0.f, 0.f, Stufe * 0.5f);
		const float Begehbar = Bewegung ? Bewegung->GetWalkableFloorZ() : 0.7f;
		TArray<FHitResult> Treffer;
		World->SweepMultiByObjectType(Treffer, Start + Hoch, Ende + Hoch, FQuat::Identity, Objekte, FCollisionShape::MakeCapsule(Radius, Halb), Query);
		for (const FHitResult& Hit : Treffer)
		{
			// 23.12. (Karten-Stau1223, Serpentine W43): ein Nuklear-Hog stand 8 s im geraden Graben, 1 m voraus frei, die Probe 4,5 m voraus
			// "blockiert" - er lenkte rueckwaerts in den Nachbarn. Liegende Beute ist kein Hindernis (wie in der Turmsicht seit 20.12.)
			if (IstDurchlaessig(Hit, Kapsel))
			{
				continue;
			}
			// 26.12. (Kante-Vergleich 08:32, Bohrung: 3 Hogs unter dem Ueberhang eines Nussbuschs, "Ausweichen +0 Grad"): die um die halbe Stufe
			// angehobene Kapsel steckt dort schon am Start im Hindernis, damit galt jede Richtung als versperrt, auch die vom Busch weg.
			// Steckt sie am Start, zaehlt nur eine Richtung, die weiter hineinfuehrt.
			if (Hit.bStartPenetrating && (Hit.ImpactNormal | Richtung) >= -0.1f)
			{
				continue;
			}
			if (Hit.bBlockingHit && Hit.ImpactNormal.Z < Begehbar)
			{
				if (OutWas)
				{
					*OutWas = FString::Printf(TEXT("%s/%s in %.1f m"), Hit.GetActor() ? *Hit.GetActor()->GetClass()->GetName() : TEXT("-"),
						Hit.GetComponent() ? *Hit.GetComponent()->GetName() : TEXT("-"), Hit.Distance / 100.f);
				}
				return false;
			}
		}
		// 0.78.2 (Prueflauf 15:31: 56 Abstuerze an einer Klippe 130 m tief): Abgrund voraus zaehlt als versperrt, dann weicht er aus.
		// Die Engine-Sperre bCanWalkOffLedges blockierte schon Gefaelle von 1 m (Prueflauf 16:40: 132 Festgefahrene) - deshalb nur
		// Abbrueche tiefer als Gegner.Abgrund m
		FHitResult Boden;
		const FVector Voraus = Start + Richtung * (200.f + Radius);
		if (!World->LineTraceSingleByChannel(Boden, Voraus + FVector(0.f, 0.f, 200.f), Voraus - FVector(0.f, 0.f, TDBalance::Wert(TEXT("Gegner.Abgrund"), 6.f) * 100.f), ECC_WorldStatic, Query))
		{
			if (OutWas)
			{
				*OutWas = TEXT("kein Boden voraus");
			}
			return false;
		}
		return true;
	}

	/** 27.12. (Koop-E5 17:07, Turm-an-Rampe: 12 Haenger mit der Stufengrenze 1 m, 1 ohne): RichtungFrei tastet waagerecht. Auf einer Rampe
	 *  fuehrt das in den Boden, und die Seitenflaeche der Plattform dahinter zaehlt als Wand, obwohl die Rampe obenauf muendet. Meldet
	 *  RichtungFrei "versperrt", entscheidet diese Probe: dieselbe Strecke mit derselben Kapsel, aber dem Boden nach (alle 25 cm gemessen,
	 *  jede Stelle begehbar, kein Absatz hoeher als die halbe Stufe). */
	static bool FreiDemBodenNach(UWorld* World, const AFGCreature* Kreatur, const FVector& Richtung, float Radius)
	{
		const UCapsuleComponent* Kapsel = Kreatur->GetCapsuleComponent();
		const UCharacterMovementComponent* Bewegung = Kreatur->GetCharacterMovement();
		if (!Kapsel || !Bewegung)
		{
			return false;
		}
		FCollisionQueryParams Query(TEXT("TDHirnBoden"), false, Kreatur);
		Query.AddIgnoredActors(Kapsel->GetMoveIgnoreActors());
		FCollisionObjectQueryParams Objekte;
		Objekte.AddObjectTypesToQuery(ECC_WorldStatic);
		Objekte.AddObjectTypesToQuery(ECC_WorldDynamic);
		// Boden ist, was die Kapsel nach den Regeln der Bewegung traegt, ohne andere Kreaturen
		FCollisionResponseContainer Regeln(ECR_Ignore);
		Regeln.SetResponse(ECC_WorldStatic, Kapsel->GetCollisionResponseToChannel(ECC_WorldStatic));
		Regeln.SetResponse(ECC_WorldDynamic, Kapsel->GetCollisionResponseToChannel(ECC_WorldDynamic));
		const float Stufe = Bewegung->MaxStepHeight;
		const float Begehbar = Bewegung->GetWalkableFloorZ();
		const float HalbGanz = Kapsel->GetScaledCapsuleHalfHeight();
		const FCollisionShape Form = FCollisionShape::MakeCapsule(Radius, FMath::Max(HalbGanz - Stufe * 0.5f, Radius));
		const FVector Start = Kreatur->GetActorLocation();
		const int32 Schritte = FMath::CeilToInt((300.f + Radius) / 25.f);
		float BodenZ = Start.Z - HalbGanz;
		FVector Von = Start + FVector(0.f, 0.f, Stufe * 0.5f);
		for (int32 i = 1; i <= Schritte; ++i)
		{
			const FVector P = Start + Richtung * (25.f * i);
			FHitResult Boden;
			if (!World->LineTraceSingleByChannel(Boden, FVector(P.X, P.Y, BodenZ + Stufe), FVector(P.X, P.Y, BodenZ - Stufe * 1.5f), Kapsel->GetCollisionObjectType(), Query,
					FCollisionResponseParams(Regeln))
				|| Boden.bStartPenetrating || Boden.ImpactNormal.Z < Begehbar || Boden.ImpactPoint.Z - BodenZ > Stufe * 0.5f)
			{
				return false;
			}
			BodenZ = Boden.ImpactPoint.Z;
			if (i % 4 != 0 && i != Schritte)
			{
				continue;
			}
			const FVector Bis(P.X, P.Y, BodenZ + HalbGanz + Stufe * 0.5f);
			TArray<FHitResult> Treffer;
			World->SweepMultiByObjectType(Treffer, Von, Bis, FQuat::Identity, Objekte, Form, Query);
			for (const FHitResult& Hit : Treffer)
			{
				if (Hit.bBlockingHit && Hit.ImpactNormal.Z < Begehbar && !IstDurchlaessig(Hit, Kapsel)
					&& !(Hit.bStartPenetrating && (Hit.ImpactNormal | Richtung) >= -0.1f))
				{
					return false;
				}
			}
			Von = Bis;
		}
		return true;
	}

	/** 25.12. (Stinger am Nobelisk-Sockel): kommt die ganze Kapsel 1 m weit? RichtungFrei tastet erst ueber der halben Stufenhoehe
	 *  und haelt niedrigere Kanten fuer ersteigbar. Seitliche Beruehrung (Kante parallel zur Richtung) zaehlt nicht. */
	static bool StufeFrei(UWorld* World, const AFGCreature* Kreatur, const FVector& Richtung, FString* OutWas = nullptr)
	{
		const UCapsuleComponent* Kapsel = Kreatur->GetCapsuleComponent();
		const UCharacterMovementComponent* Bewegung = Kreatur->GetCharacterMovement();
		if (!Kapsel || !Bewegung)
		{
			return true;
		}
		FCollisionQueryParams Query(TEXT("TDHirnStufe"), false, Kreatur);
		Query.AddIgnoredActors(Kapsel->GetMoveIgnoreActors());
		FCollisionObjectQueryParams Objekte;
		Objekte.AddObjectTypesToQuery(ECC_WorldStatic);
		Objekte.AddObjectTypesToQuery(ECC_WorldDynamic);
		const FVector Start = Kreatur->GetActorLocation() + FVector(0.f, 0.f, 5.f);
		TArray<FHitResult> Treffer;
		World->SweepMultiByObjectType(Treffer, Start, Start + Richtung * 100.f, FQuat::Identity, Objekte,
			FCollisionShape::MakeCapsule(Kapsel->GetScaledCapsuleRadius(), Kapsel->GetScaledCapsuleHalfHeight()), Query);
		for (const FHitResult& Hit : Treffer)
		{
			if (Hit.bBlockingHit && Hit.ImpactNormal.Z < Bewegung->GetWalkableFloorZ() && (Hit.ImpactNormal | Richtung) < -0.1f
				&& !IstDurchlaessig(Hit, Kapsel))
			{
				if (OutWas)
				{
					*OutWas = Hit.GetActor() ? Hit.GetActor()->GetClass()->GetName() : FString(TEXT("-"));
				}
				return false;
			}
		}
		return true;
	}
}

FTDGegnerWerte FTDGegnerWerte::Fuer(const UClass* Klasse)
{
	const FString Name = Klasse ? Klasse->GetName() : FString();
	FTDGegnerWerte W;
	// Familie bestimmt Montage und den Abschnitt der Balance-Datei (Gegner.<Familie>.*)
	FString Familie = TEXT("Sonstige");
	if (Name.Contains(TEXT("Johnny")))             { Familie = TEXT("Johnny"); W.Montage = TDHirn::MontageHog; }
	else if (Name.Contains(TEXT("AlphaHog")))      { Familie = TEXT("AlphaHog"); W.Montage = TDHirn::MontageHog; }
	else if (Name.Contains(TEXT("Hog")))           { Familie = Name.Contains(TEXT("Nuclear")) ? TEXT("NuclearHog") : TEXT("Hog"); W.Montage = TDHirn::MontageHog; }
	else if (Name.Contains(TEXT("Spitter")))       { Familie = Name.Contains(TEXT("Alpha")) ? TEXT("SpitterAlpha") : TEXT("Spitter"); W.Montage = TDHirn::MontageSpitter; }   // Fernkampf: bleibt auf Abstand
	else if (Name.Contains(TEXT("Stinger_Child"))) { Familie = TEXT("StingerKlein"); W.Montage = TDHirn::MontageStingerKlein; }
	else if (Name.Contains(TEXT("Stinger")))       { Familie = Name.Contains(TEXT("Elite")) ? TEXT("StingerElite") : TEXT("Stinger"); W.Montage = TDHirn::MontageStinger; }
	const FString Vorne = TEXT("Gegner.") + Familie + TEXT(".");
	W.Schaden = TDBalance::Wert(Vorne + TEXT("Schaden"), W.Schaden);
	W.Takt = TDBalance::Wert(Vorne + TEXT("Takt"), W.Takt);
	W.Tempo = TDBalance::Wert(Vorne + TEXT("Tempo"), W.Tempo / 100.f) * 100.f;
	W.Reichweite = TDBalance::Wert(Vorne + TEXT("Reichweite"), W.Reichweite / 100.f) * 100.f;
	return W;
}

ATDGegnerController::ATDGegnerController(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void ATDGegnerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	Stillegen();
}

void ATDGegnerController::Tick(float DeltaSeconds)
{
	// Bewusst ohne AFGCreatureController::Tick (Wahrnehmung, Zustaende, Aktionen) - nur die AIController-Grundlage
	AAIController::Tick(DeltaSeconds);
}

void ATDGegnerController::Stillegen()
{
	if (BrainComponent && BrainComponent->IsRunning())
	{
		BrainComponent->StopLogic(TEXT("FicsitTD Gehirn"));
	}
}

UTDGegnerHirn::UTDGegnerHirn()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

UTDGegnerHirn* UTDGegnerHirn::Von(const AActor* Kreatur)
{
	return Kreatur ? Kreatur->FindComponentByClass<UTDGegnerHirn>() : nullptr;
}

TArray<FVector> UTDGegnerHirn::BerechneWeg(UWorld* World, const FVector& Ort, const ATDDefenseCore* Kern, bool* bVoll, const APawn* Wer, const FVector* ZielOrt)
{
	TArray<FVector> Weg;
	if (bVoll)
	{
		*bVoll = false;
	}
	UNavigationSystemV1* Nav = World ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(World) : nullptr;
	if (!Nav || !Kern)
	{
		return Weg;
	}
	// 06.12. (K8, Z6, Karten-Wellen Lauf 5: 10 Festgefahrene an der Kehre der Gabelung, Nuklear-Hog und Elite-Stinger mit 1,8 m Kapsel
	// "blockiert durch Fundament" an der Innenecke - das groesste Netz hat Agent-Radius 125, sein Weg fuehrt dichter an die Ecke, als
	// die Kapsel breit ist): auf einer Karte laeuft jeder Gegner die Mittellinie der Wegzellen ab, 4 m von jeder Wand. Nur fuer Gegner
	// (Wer); die Pruefungen ohne Gegner (Weg im Korridor, Frontwahl) messen weiter das Netz. Ziel wie bisher der Netzpunkt am Kern.
	if (Wer && TDKartenProbe::Gehweg(World, Ort, Kern->GetActorLocation(), Weg))
	{
		FNavLocation KernNav;
		if (Nav->ProjectPointToNavigation(Kern->GetActorLocation(), KernNav, FVector(1200.f, 1200.f, 1000.f)))
		{
			Weg.Last() = KernNav.Location;
		}
		if (bVoll)
		{
			*bVoll = true;
		}
		return Weg;
	}
	// 0.9.5 (Mono-Tesla bis W50: 33 von 46 Festgefahrenen waren Spucker-Alphas mit 2,2 m Kapsel, verkeilt in einer Engstelle):
	// gesucht wurde immer im Standardnetz, auch fuer grosse Gegner. Das Spiel hat eigene Netze je Groesse (FGAlphaNavMesh,
	// FGCritterNavMesh) - jetzt das Netz zur Agentengroesse des Gegners; ohne vollen Weg dort zurueck aufs Standardnetz.
	const ANavigationData* Eigenes = nullptr;
	if (Wer && TDBalance::Wert(TEXT("Gegner.EigenesNetz"), 1.f) > 0.f)
	{
		Eigenes = Nav->GetNavDataForProps(Wer->GetNavAgentPropertiesRef(), Ort);
		// 0.9.5 (Mono-Tesla bis W50: 15 Stinger-Kinder hingen an Nussbueschen): das Critter-Netz fuehrt Kleintiere unter Bueschen
		// durch, unsere Gegner kommen da nicht durch. Nur groessere Netze als das Standardnetz nehmen (Alpha).
		const ANavigationData* Std = Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate);
		if (Eigenes && Std && Eigenes->GetConfig().AgentRadius < Std->GetConfig().AgentRadius)
		{
			Eigenes = Std;
		}
		// 0.9.5 (Mono-Tesla bis W50: Klippen-Hogs und Elite-Stinger, groesser als jedes Netz, hingen an Klippenpfeilern): wer groesser
		// ist als der Standard-Agent, bekam das Standardnetz (kein Netz passte). Dann das groesste vorhandene Netz nehmen.
		if (Std && Eigenes == Std && Wer->GetNavAgentPropertiesRef().AgentRadius > Std->GetConfig().AgentRadius)
		{
			// 0.9.6 (Test Wege-Marius-W06: Klippen-Hog bekam FGGiraffeNavMesh, das laut Log nie registriert wurde - "registration
			// queue full" - und deshalb keine Sperrflaechen kennt; er lief zweimal in denselben Beerenbusch): nur registrierte Netze
			for (const ANavigationData* Netz : Nav->NavDataSet)
			{
				if (Netz && Netz->IsRegistered() && Netz->GetConfig().AgentRadius > Eigenes->GetConfig().AgentRadius)
				{
					Eigenes = Netz;
				}
			}
		}
		static TSet<FName> Gemeldet;
		if (!Gemeldet.Contains(Wer->GetClass()->GetFName()))
		{
			Gemeldet.Add(Wer->GetClass()->GetFName());
			const FNavAgentProperties& A = Wer->GetNavAgentPropertiesRef();
			UE_LOG(LogFicsitTD, Log, TEXT("Hirn: %s (Agent Radius %.0f, Hoehe %.0f) sucht Wege im Netz %s"), *Wer->GetClass()->GetName(),
				A.AgentRadius, A.AgentHeight, Eigenes ? *Eigenes->GetName() : TEXT("Standard"));
		}
	}
	const ANavigationData* Standard = Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate);
	bool bGrenze = false;
	for (int32 Durchgang = 0; Durchgang < 2; ++Durchgang)
	{
		const ANavigationData* Daten = Durchgang == 0 ? (Eigenes ? Eigenes : Standard) : Standard;
		if (Durchgang == 1 && (!Eigenes || Eigenes == Standard))
		{
			break;
		}
		FNavLocation Start, Ziel;
		// 0.9.5 (Mono-Tesla bis W50, Verlauf der Nachzuegler): erst eng um den Gegner projizieren (Gegner.StartSuche, Standard
		// 2 m seitlich, 3 m hoch), nur ohne Treffer im 15-m-Kasten - damit der Start nicht auf einem Absatz daneben landet
		const float Eng = TDBalance::Wert(TEXT("Gegner.StartSuche"), 2.f) * 100.f;
		const bool bStart = (Eng > 0.f && Nav->ProjectPointToNavigation(Ort, Start, FVector(Eng, Eng, 300.f), Daten))
			|| Nav->ProjectPointToNavigation(Ort, Start, FVector(1500.f, 1500.f, 1000.f), Daten);
		// Zielpunkt am Kern: seit 0.61 (Tiefbohrer, 8 x 8 m) liegt der naechste begehbare Boden erst 4,5-5 m von der Mitte -> 12 m suchen
		// 19.12.2026: die Lebensadern suchen zuerst die Kernseite zu ihrer Richtung (ZielOrt, eng projiziert), damit sie sich auf alle
		// offenen Seiten verteilen; ohne Netz dort wie bisher der Netzpunkt naechst der Kernmitte
		const bool bZiel = bStart && ((ZielOrt && Nav->ProjectPointToNavigation(*ZielOrt, Ziel, FVector(300.f, 300.f, 1000.f), Daten))
			|| Nav->ProjectPointToNavigation(Kern->GetActorLocation(), Ziel, FVector(1200.f, 1200.f, 1000.f), Daten));
		if (bStart && !bZiel && Daten == Standard)
		{
			static double Gemeldet = -100.0;
			if (FPlatformTime::Seconds() - Gemeldet > 30.0)
			{
				Gemeldet = FPlatformTime::Seconds();
				UE_LOG(LogFicsitTD, Warning, TEXT("Hirn: kein Navigationsnetz in 12 m um den Kern - Gegner finden keinen Weg zum Kern"));
			}
		}
		if (!bStart || !bZiel)
		{
			continue;
		}
		const UNavigationPath* Pfad = UNavigationSystemV1::FindPathToLocationSynchronously(World, Start.Location, Ziel.Location,
			const_cast<ANavigationData*>(Daten), UTDNavFilter::StaticClass());
		if (Pfad && Pfad->IsValid() && Pfad->PathPoints.Num() >= 2)
		{
			const bool bAmZiel = UTDWaveSubsystem::PfadAmZiel(Pfad, Ziel.Location);
			const FNavPathSharedPtr Roh = const_cast<UNavigationPath*>(Pfad)->GetPath();   // GetPath ist nicht const
			if (bAmZiel || Durchgang == 1 || Daten == Standard || Weg.Num() == 0)
			{
				// 23.11. (Labyrinth-Nachtest): nur der zurueckgegebene Weg zaehlt. Im Netz des Alpha-Hogs ist der Kern oft nicht
				// erreichbar, die Suche laeuft dort immer bis zur Grenze - danach findet das Standardnetz den vollen Weg.
				bGrenze = !bAmZiel && Roh.IsValid() && Roh->DidSearchReachedLimit();
				Weg = Pfad->PathPoints;
				if (bVoll)
				{
					*bVoll = bAmZiel;
				}
			}
			if (bAmZiel)
			{
				break;
			}
		}
	}
	if (bGrenze && Weg.Num() > 0)
	{
		// 23.11. (Labyrinth-Selbsttest): Teilweg, weil die Suche ihre Knotengrenze erreichte - kein echtes Hindernis (Ziel 0)
		++SuchgrenzeErreicht;
		static double Gemeldet = -100.0;
		if (FPlatformTime::Seconds() - Gemeldet > 10.0)
		{
			Gemeldet = FPlatformTime::Seconds();
			UE_LOG(LogFicsitTD, Log, TEXT("Hirn: Wegsuche an der Suchgrenze (Wege.SuchKnoten %d), Teilweg endet %.0f m vor dem Kern (%d mal)"),
				TDBalance::Ganz(TEXT("Wege.SuchKnoten"), 8192), FVector::Dist2D(Weg.Last(), Kern->GetActorLocation()) / 100.f, SuchgrenzeErreicht);
		}
	}
	return Weg;
}

AFGCreature* UTDGegnerHirn::Spawne(UWorld* World, UClass* Klasse, const FVector& Ort, const TArray<FVector>& Weg, ATDDefenseCore* Kern, float LPFaktor)
{
	if (!World || !Klasse || !Klasse->IsChildOf(AFGCreature::StaticClass()))
	{
		return nullptr;
	}
	const float Blick = Kern ? (Kern->GetActorLocation() - Ort).GetSafeNormal2D().Rotation().Yaw : 0.f;
	const FTransform Transform(FRotator(0.f, Blick, 0.f), Ort);
	AFGCreature* Kreatur = World->SpawnActorDeferred<AFGCreature>(Klasse, Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Kreatur)
	{
		return nullptr;
	}
	// Statt des Spiel-Controllers (mit seiner KI) unser stillgelegter Ableger
	Kreatur->AIControllerClass = ATDGegnerController::StaticClass();
	Kreatur->FinishSpawning(Transform);
	UTDWaveSubsystem::KeinLoot(Kreatur);
	if (!Kreatur->GetController())
	{
		Kreatur->SpawnDefaultController();
	}
	Kreatur->SetIsPersistent(true);
	// 0.9.4 (Mono-Tesla bis W50: 325 Nachzuegler, fast alle in Gruppen an den Spawnpunkten mit Tempo 0, "Weg frei"): die Gegner
	// wichen einander nie aus, zwei grosse Gegner hielten sich gegenseitig fest. Ausweichen der Engine (RVO) fuer Wellengegner.
	if (TDBalance::Wert(TEXT("Gegner.Ausweichen"), 1.f) > 0.f)
	{
		if (UCharacterMovementComponent* Bewegung = Kreatur->GetCharacterMovement())
		{
			Bewegung->AvoidanceConsiderationRadius = TDBalance::Wert(TEXT("Gegner.AusweichRadius"), 5.f) * 100.f;
			Bewegung->AvoidanceWeight = 0.5f;
			Bewegung->SetAvoidanceEnabled(true);
		}
	}
	// 0.9.5 (Mono-Tesla bis W50: 37 von 50 Festgefahrenen waren Spucker-Alphas, 29 davon 40 s hinter einem anderen Alpha,
	// geblockt von dessen BodyCollision): Zusatzkoerper neben der Kapsel ragen ueber den Kapselradius hinaus, mit dem Ausweichen
	// und Netz rechnen - zwei grosse Gegner verkeilten sich. Fuer Wellengegner blockieren nur noch die Kapseln andere Pawns.
	if (TDBalance::Wert(TEXT("Gegner.KoerperDurchlaessig"), 1.f) > 0.f)
	{
		int32 Teile = 0;
		TArray<UPrimitiveComponent*> Koerper;
		Kreatur->GetComponents<UPrimitiveComponent>(Koerper);
		for (UPrimitiveComponent* Teil : Koerper)
		{
			if (Teil && Teil != Kreatur->GetCapsuleComponent() && Teil->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block)
			{
				Teil->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
				++Teile;
			}
		}
		static TSet<FName> Gemeldet;
		if (Teile > 0 && !Gemeldet.Contains(Klasse->GetFName()))
		{
			Gemeldet.Add(Klasse->GetFName());
			UE_LOG(LogFicsitTD, Log, TEXT("Hirn: %s - %d Zusatzkoerper blockieren keine Pawns mehr"), *Klasse->GetName(), Teile);
		}
	}
	// Tag zuerst: der Hook auf AFGCreature::SetEnabled (FicsitTDModule) verhindert damit das Abschalten durch das Spiel
	Kreatur->Tags.AddUnique(TEXT("FicsitTD"));
	FFicsitTDModule::MerkeWellenKreatur(Kreatur);
	if (!Kreatur->GetIsEnabled())
	{
		Kreatur->SetEnabled(E_Enabled);
	}
	Kreatur->SetMoveSpeed(EMoveSpeed::MS_Run);
	// Einmal beim Spawn: auch ausser Sicht bewegen und animieren (Test 0.16.9). Kein wiederholtes Aufwecken (Test 0.16.10).
	if (UCharacterMovementComponent* Bewegung = Kreatur->GetCharacterMovement())
	{
		Bewegung->bUpdateOnlyIfRendered = false;
		// Test 0.17.1 "nicht sehr natuerlich": Drehung macht die Bewegung selbst (weich, in Laufrichtung) statt hartem SetActorRotation
		Bewegung->bOrientRotationToMovement = true;
		Bewegung->bUseControllerDesiredRotation = false;
		Bewegung->RotationRate = FRotator(0.f, 300.f, 0.f);
		Bewegung->MaxAcceleration = FMath::Max(Bewegung->MaxAcceleration, 2000.f);
		// 0.83 (Gesamt082: 451 von 740 Festgefahrenen mit Tempo 0, Eingabe 1, vorn frei, Boden 2 m voraus 1-2 m tiefer): Verdacht
		// Kantensperre. Widerlegt im Selbsttest BautenP2 0.83: die Diagnose zeigt in allen 175 Faellen "Kanten frei" schon vorher.
		// Bleibt ausdruecklich gesetzt (tiefe Abgruende faengt die eigene Tastung ab Gegner.Abgrund ab), Ursache weiter offen.
		Bewegung->bCanWalkOffLedges = true;
		// Stinger laufen im Spiel im Modus NavWalking: ohne Kollision mit der Welt - sie glitten durch Mauern (Test 0.18.3)
		Bewegung->DefaultLandMovementMode = MOVE_Walking;
		if (Bewegung->MovementMode == MOVE_NavWalking)
		{
			Bewegung->SetMovementMode(MOVE_Walking);
		}
		// 26.12. (Spawn-Gelaende-Lang, Fels-S8: Stinger stieg 18-20 m auf einen Felsen und stuerzte; 25.12. hing einer frontal am 1,4 m hohen
		// Turmsockel): die Wege kommen aus Netzen mit 90 cm Stufenhoehe (Default, Alpha), die Stinger des Spiels steigen aber 310-400 cm. Sie
		// verlassen damit ihr Netz, und die Ausweichprobe haelt hohe Kanten fuer ersteigbar. Kein Gegner steigt hoeher, als sein Weg geplant ist.
		if (const float StufeMax = TDBalance::Wert(TEXT("Gegner.StufeMax"), 1.f) * 100.f; StufeMax > 0.f)
		{
			static TSet<FName> StufeGemeldet;
			if (Bewegung->MaxStepHeight > StufeMax && !StufeGemeldet.Contains(Klasse->GetFName()))
			{
				StufeGemeldet.Add(Klasse->GetFName());
				UE_LOG(LogFicsitTD, Log, TEXT("Hirn: %s - Stufenhoehe %.0f auf %.0f cm begrenzt (Wegenetz 90 cm)"), *Klasse->GetName(), Bewegung->MaxStepHeight, StufeMax);
			}
			Bewegung->MaxStepHeight = FMath::Min(Bewegung->MaxStepHeight, StufeMax);
		}
		// 27.12. (Kapsel-Hub 10:16, Zaehler "Hirn: Hub": Stinger in EINEM Bild bis 70 m gehoben, oft ohne Nachbarn, immer an denselben Felsen):
		// die Stinger des Spiels duerfen auf Flaechen bis 90 Grad gehen. Die Engine rechnet den Schritt auf einer Schraege als
		// waagerechten Schritt geteilt durch Normale.Z (ComputeGroundMovementDelta) - an einer fast senkrechten Wand wird daraus ein
		// beliebig hoher Sprung. Das Wegenetz plant bis 50 Grad (AgentMaxSlope), die Hogs gehen bis 50 Grad: dieselbe Grenze fuer alle.
		if (const float NeigungMax = TDBalance::Wert(TEXT("Gegner.NeigungMax"), 50.f); NeigungMax > 0.f && Bewegung->GetWalkableFloorAngle() > NeigungMax + 0.1f)
		{
			static TSet<FName> NeigungGemeldet;
			if (!NeigungGemeldet.Contains(Klasse->GetFName()))
			{
				NeigungGemeldet.Add(Klasse->GetFName());
				UE_LOG(LogFicsitTD, Log, TEXT("Hirn: %s - begehbare Neigung %.0f auf %.0f Grad begrenzt (Wegenetz 50 Grad)"), *Klasse->GetName(), Bewegung->GetWalkableFloorAngle(), NeigungMax);
			}
			Bewegung->SetWalkableFloorAngle(NeigungMax);
		}
		// 06.12. (K8, Z6, Karten-Wellen Lauf 5: Stinger auf der Spirale stand auf der Blockoberkante, 5 m ueber dem Weg; Stufenhoehen der
		// Spielgegner 310-400 cm, dazu Geschenke und andere Gegner als Zwischenstufe): der Kartenweg ist eben - auf einer Karte steigt kein
		// Gegner hoeher als 1 m und keiner auf einen anderen
		// 27.12. (Kante-Vergleich 09:27, Fels-S8 W29: Stinger 340 m ueber dem Boden; schon am 11.11. zweimal, 170 und 380 m): Kapseln von
		// Gegnern sind auch in den anderen Modi keine Rampe (unten, Lauf 19). Allein reichte das nicht (Kapsel-Hub 10:16), siehe NeigungMax oben
		const bool bKarte = TDKartenProbe::Aktiv(World);
		if (bKarte)
		{
			Bewegung->MaxStepHeight = FMath::Min(Bewegung->MaxStepHeight, 100.f);
		}
		if (bKarte || TDBalance::Wert(TEXT("Gegner.KapselUnbegehbar"), 1.f) > 0.f)
		{
			if (UCapsuleComponent* Kapsel = Kreatur->GetCapsuleComponent())
			{
				Kapsel->CanCharacterStepUpOn = ECB_No;
				// 07.12. (K8, Z6, Lauf 19 - Ursache des Stinger-Aufstiegs gemessen: PhysWalking -> MoveAlongFloor behandelt die runde Kapsel
				// eines Baby-Stingers/Hogs als begehbare Rampe ("another walkable ramp") und schiebt den Stinger je Schritt 1-3,3 m hoch,
				// SlideAlongSurface gleitet mit der schraegen Normalen ebenfalls nach oben). Kapseln von Gegnern sind keine Rampe: unbegehbar,
				// dann rechnet die Engine die Normale waagerecht und der Stinger gleitet seitlich vorbei.
				FWalkableSlopeOverride Unbegehbar = Kapsel->GetWalkableSlopeOverride();
				Unbegehbar.SetWalkableSlopeBehavior(WalkableSlope_Unwalkable);
				Kapsel->SetWalkableSlopeOverride(Unbegehbar);
			}
		}
	}
	Kreatur->bUseControllerRotationYaw = false;
	if (USkeletalMeshComponent* Koerper = Kreatur->GetMesh())
	{
		// T2 (Stresstest 0.30: Engine-Animation ist der Hauptposten): Pose nur rechnen, wenn sichtbar - Montagen (Angriff) laufen weiter.
		// Bewegung haengt nicht daran (CharacterMovement + Gehirn), das Abschalten durch das Spiel verhindert der SetEnabled-Hook.
		const bool bNurSichtbar = AnimNurSichtbarErzwungen >= 0 ? AnimNurSichtbarErzwungen > 0 : TDBalance::Wert(TEXT("Leistung.AnimNurSichtbar"), 1.f) > 0.5f;
		Koerper->VisibilityBasedAnimTickOption = bNurSichtbar ? EVisibilityBasedAnimTickOption::OnlyTickMontagesWhenNotRendered
			: EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		// Ferne/kleine Gegner seltener animieren
		Koerper->bEnableUpdateRateOptimizations = TDBalance::Wert(TEXT("Leistung.URO"), 1.f) > 0.5f;
	}
	const bool bKollision = KollisionErzwungen >= 0 ? KollisionErzwungen > 0 : TDBalance::Wert(TEXT("Leistung.GegnerKollision"), 1.f) > 0.5f;
	if (!bKollision)
	{
		if (UCapsuleComponent* Kapsel = Kreatur->GetCapsuleComponent())
		{
			Kapsel->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);   // laufen durcheinander statt sich zu verkeilen
		}
	}
	if (UFGHealthComponent* Leben = Kreatur->GetHealthComponent())
	{
		if (!FMath::IsNearlyEqual(LPFaktor, 1.f))
		{
			Leben->SetMaxHealth(Leben->GetMaxHealth() * LPFaktor);
			Leben->ResetHealth();
		}
	}

	UTDGegnerHirn* Hirn = NewObject<UTDGegnerHirn>(Kreatur, TEXT("TDGegnerHirn"));
	Hirn->mLaufTempo = FTDGegnerWerte::Fuer(Klasse).Tempo;
	if (UCharacterMovementComponent* Bewegung = Kreatur->GetCharacterMovement())
	{
		Bewegung->MaxWalkSpeed = Hirn->mLaufTempo * TempoFaktor;
	}
	Hirn->mKern = Kern;
	Hirn->mWerte = FTDGegnerWerte::Fuer(Klasse);
	// Reichweite ab Koerperrand (Test 0.18.0: Alpha-Hog kam mit 4 m nicht an den Kernkoeder heran)
	if (const UCapsuleComponent* Kapsel = Kreatur->GetCapsuleComponent())
	{
		Hirn->mWerte.Reichweite += Kapsel->GetScaledCapsuleRadius();
	}
	// Gas aus der Umgebung (Gassaeulen, Sporenblumen) sperrt ein Hook in FicsitTDModule - Gas-Nobelisken wirken weiter
	Hirn->mMontage = Hirn->mWerte.Montage ? LoadObject<UAnimMontage>(nullptr, Hirn->mWerte.Montage) : nullptr;
	Hirn->mWeg = Weg;
	// 06.12. (K8, Z6): auf einer Karte gleich der Gehweg auf der Mittellinie statt des Netzwegs der Gruppe
	if (TDKartenProbe::Aktiv(World))
	{
		TArray<FVector> Gitter = BerechneWeg(World, Kreatur->GetActorLocation(), Kern, nullptr, Kreatur);
		if (Gitter.Num() >= 2)
		{
			Hirn->mWeg = MoveTemp(Gitter);
		}
	}
	// 0.79 Breite Front (Option): Querversatz = seitliche Lage im Spawnfeld relativ zum Frontweg, begrenzt; Tempo leicht gestreut
	if (TDBalance::Wert(TEXT("Wellen.BreiteFront"), 0.f) > 0.5f && Weg.Num() >= 2)
	{
		const FVector Laufrichtung = (Weg[1] - Weg[0]).GetSafeNormal2D();
		const FVector Quer(-Laufrichtung.Y, Laufrichtung.X, 0.f);
		float Grenze = TDBalance::Wert(TEXT("Wellen.BreiteVersatz"), 12.f) * 100.f;
		// 06.12. (K8, Z6, Lauf 9: Nuklear-Hog r 1,8 m an der Innenecke der ersten Spirale-Kurve festgefahren): auf der 8-m-Spur der Karte
		// hebelte der Querversatz (Lage im Spawnfeld + Zufall, bis 12 m) die Mittellinie aus und schob grosse Kapseln in der Kurve an die
		// Ecke. Auf einer Karte hoechstens halbe Zellbreite - Kapselradius - Karte.VersatzRand (Startwert 1,5 m).
		if (TDKartenProbe::Aktiv(World))
		{
			const float R = Kreatur->GetCapsuleComponent() ? Kreatur->GetCapsuleComponent()->GetScaledCapsuleRadius() : 100.f;
			Grenze = FMath::Max(0.f, FMath::Min(Grenze, 400.f - R - TDBalance::Wert(TEXT("Karte.VersatzRand"), 1.5f) * 100.f));
		}
		Hirn->mVersatz = FMath::Clamp(FVector::DotProduct(Kreatur->GetActorLocation() - Weg[0], Quer) + FMath::FRandRange(-200.f, 200.f), -Grenze, Grenze);
		const float Streuung = TDBalance::Wert(TEXT("Wellen.BreiteTempo"), 0.12f);
		Hirn->mLaufTempo *= 1.f + FMath::FRandRange(-Streuung, Streuung);
	}
	if (Hirn->mWeg.Num() >= 2)
	{
		Hirn->mWeg[0] = Kreatur->GetActorLocation();
		Hirn->mFortschritt = TDHirn::WegFortschritt(Hirn->mWeg, Kreatur->GetActorLocation(), Hirn->mGesamt, 0.f);
		Hirn->mBester = Hirn->mFortschritt;
	}
	// Erste Pruefung des Weges gestaffelt, damit 60 Gegner einer Welle nicht im selben Bild rechnen
	Hirn->mNeuWeg = FMath::FRandRange(0.5f, 3.f);
	Hirn->RegisterComponent();
	return Kreatur;
}

void UTDGegnerHirn::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	TDLeistung::FUhr Uhr(TDLeistung::HirnZyklen);
	AFGCreature* Kreatur = Cast<AFGCreature>(GetOwner());
	if (!Kreatur || !Kreatur->IsAliveAndWell())
	{
		// T2: Leichen nicht bis zur naechsten Welle liegen lassen (Test 0.30: 9 Koerper aus Welle 4 lagen noch)
		float Leiche = TDBalance::Wert(TEXT("Leistung.LeicheSekunden"), 3.f);
		if (Kreatur && mPhase != ETDHirnPhase::Tot)
		{
			// 08.12. (K8, Z6, Lauf 22: je Paket ein grosser Gegner Tempo 0 trotz Eingabe, Kapsel frei, eine Leiche ueberlappend vor ihm):
			// die Bewegung meldet ihre Lage dem Ausweichen der Engine (RVO) auch nach dem Tod jeden Tick weiter. Fuer die Lebenden ist
			// die Leiche bis zum Ablauf (3 s) ein stehendes Hindernis; ueberlappt sie, findet das RVO keine freie Richtung und setzt das
			// Tempo auf null ("Worst case is we just stand completely still"). Tote sind kein Hindernis: sofort abmelden.
			if (UCharacterMovementComponent* Bewegung = Kreatur->GetCharacterMovement(); Bewegung && Bewegung->bUseRVOAvoidance)
			{
				const int32 Kennung = Bewegung->GetRVOAvoidanceUIDFast();
				Bewegung->SetAvoidanceEnabled(false);
				if (UAvoidanceManager* Ausweichen = GetWorld() ? GetWorld()->GetAvoidanceManager() : nullptr)
				{
					Ausweichen->RemoveAvoidanceObject(Kennung);
				}
			}
			// T2b: ohne Ragdoll - Physik des Koerpers sofort stoppen, kurz stehen lassen, dann weg (Kampf-Ruckler eingrenzen)
			const bool bRagdoll = RagdollErzwungen >= 0 ? RagdollErzwungen > 0 : TDBalance::Wert(TEXT("Leistung.Ragdoll"), 1.f) > 0.5f;
			if (!bRagdoll)
			{
				if (USkeletalMeshComponent* Koerper = Kreatur->GetMesh())
				{
					Koerper->SetAllBodiesSimulatePhysics(false);
					Koerper->SetSimulatePhysics(false);
					Koerper->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				}
				Leiche = Leiche > 0.f ? FMath::Min(Leiche, 0.5f) : 0.5f;
			}
			if (Leiche > 0.f)
			{
				Kreatur->SetLifeSpan(Leiche);
			}
			++UTDWaveSubsystem::GegnerToteGesamt;
			UTDLaufProtokoll::Beute(Kreatur);
			if (UTDPionier* Pionier = UTDPionier::Get(Kreatur))
			{
				Pionier->Abschuss(Kreatur);
			}
		}
		mPhase = ETDHirnPhase::Tot;
		SetComponentTickEnabled(false);
		return;
	}
	if (mWeg.Num() >= 2)
	{
		mFortschritt = TDHirn::WegFortschritt(mWeg, Kreatur->GetActorLocation(), mGesamt, mFortschritt);
	}
	MerkeSturz(Kreatur);
	MerkeHub(Kreatur, DeltaTime);
	mVerlaufTakt -= DeltaTime;
	if (mVerlaufTakt <= 0.f)
	{
		mVerlaufTakt = 2.5f;
		Merke(Kreatur, -1.f);
	}
	// T4c: Toenungskopie nur zeigen, wenn das Original in der letzten halben Sekunde im Bild gezeichnet wurde
	if (USkeletalMeshComponent* Kopie = mToenung.Get())
	{
		mToenungTakt -= DeltaTime;
		if (mToenungTakt <= 0.f)
		{
			mToenungTakt = 0.25f;
			const USkeletalMeshComponent* Original = Kreatur->GetMesh();
			const bool bSicht = Original && Original->IsVisible() && GetWorld()->GetTimeSeconds() - Original->GetLastRenderTimeOnScreen() < 0.5f;
			if (Kopie->IsVisible() != bSicht)
			{
				Kopie->SetVisibility(bSicht);
			}
		}
	}
	// 06.12. (K8, Z6, Lauf 8: Stinger auf der Serpentine 61 m hoch, Stinger auf dem Block): auf einer Karte einmal melden, wenn ein Gegner
	// schneller als 10 m/s steigt - mit allem, was den Stoss ausgeloest haben kann (Bewegungsart, Montage, Betaeubung, Alter, Unterlage)
	if (mAufKarte < 0)
	{
		mAufKarte = TDKartenProbe::Aktiv(GetWorld()) ? 1 : 0;
	}
	if (mAufKarte > 0 && !mSprungGemeldet)
	{
		const UCharacterMovementComponent* B = Kreatur->GetCharacterMovement();
		if (B && B->Velocity.Z > 1000.f)
		{
			mSprungGemeldet = true;
			const UAnimInstance* Anim = Kreatur->GetMesh() ? Kreatur->GetMesh()->GetAnimInstance() : nullptr;
			const UAnimMontage* Montage = Anim ? Anim->GetCurrentActiveMontage() : nullptr;
			const UPrimitiveComponent* Unter = B->GetMovementBase();
			UE_LOG(LogFicsitTD, Warning, TEXT("Karte: %s steigt mit %.0f cm/s bei %s, %.1f s nach dem Spawn | Bewegung %d, Montage %s, betaeubt %s, Unterlage %s, Phase %d, Freiraum %.0f cm, auf dem Weg %s"),
				*Kreatur->GetClass()->GetName(), B->Velocity.Z, *Kreatur->GetActorLocation().ToCompactString(), Kreatur->GetGameTimeSinceCreation(),
				int32(B->MovementMode.GetValue()), Montage ? *Montage->GetName() : TEXT("keine"), Kreatur->IsStunned() ? TEXT("ja") : TEXT("nein"),
				Unter && Unter->GetOwner() ? *Unter->GetOwner()->GetClass()->GetName() : TEXT("nichts"), int32(mPhase),
				TDKartenProbe::Freiraum(GetWorld(), Kreatur->GetActorLocation()),
				TDKartenProbe::AufWeg(GetWorld(), Kreatur->GetActorLocation() - FVector(0.f, 0.f, Kreatur->GetCapsuleComponent() ? Kreatur->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 100.f)) ? TEXT("ja") : TEXT("nein"));
			TDKartenProbe::Zaehle(GetWorld(), TEXT("LaufSteigflug"), 1);
		}
	}
	// 06.12. (K8, Z6, Lauf 9: in Welle 30 sprang auf allen drei Karten ein Stinger 1-3 s nach dem Spawn bis 5 m hoch auf einen Block
	// bzw. ueber die Wegkante; Steigflug > 10 m/s meldete nichts): auf einer Karte springen Gegner hoechstens Karte.SprungHoehe (Startwert
	// 1,5 m) hoch - wie die Stufenhoehe 1 m eine Regel der Karte, kein Sicherheitsnetz. Gekappt wird die Steiggeschwindigkeit im Sprung.
	if (mAufKarte > 0)
	{
		UCharacterMovementComponent* B = Kreatur->GetCharacterMovement();
		if (B && B->MovementMode == MOVE_Falling && B->Velocity.Z > 0.f)
		{
			const float G = FMath::Max(1.f, -B->GetGravityZ());
			const float MaxVz = FMath::Sqrt(2.f * G * FMath::Max(0.f, TDBalance::Wert(TEXT("Karte.SprungHoehe"), 1.5f)) * 100.f);
			if (B->Velocity.Z > MaxVz + 1.f)
			{
				if (!mSprungGekappt)
				{
					mSprungGekappt = true;
					TDKartenProbe::Zaehle(GetWorld(), TEXT("LaufSprungGekappt"), 1);
					static int32 SprungMeldungen = 0;
					if (SprungMeldungen < 20)
					{
						++SprungMeldungen;
						const UAnimInstance* Anim = Kreatur->GetMesh() ? Kreatur->GetMesh()->GetAnimInstance() : nullptr;
						const UAnimMontage* Montage = Anim ? Anim->GetCurrentActiveMontage() : nullptr;
						UE_LOG(LogFicsitTD, Log, TEXT("Karte: Sprung von %s gekappt (%.0f auf %.0f cm/s, Schwerkraft %.0f) bei %s, %.1f s nach dem Spawn, Montage %s, Wurzelbewegung %s"),
							*Kreatur->GetClass()->GetName(), B->Velocity.Z, MaxVz, G, *Kreatur->GetActorLocation().ToCompactString(), Kreatur->GetGameTimeSinceCreation(),
							Montage ? *Montage->GetName() : TEXT("keine"), B->HasAnimRootMotion() ? TEXT("ja") : TEXT("nein"));
					}
				}
				B->Velocity.Z = MaxVz;
			}
		}
	}
	// 07.12. (K8, Z6, Lauf 11: Stinger 1-2 s nach dem Spawn 10 m ueber dem Weg, auf Block oder Turm gelandet; Steigflug > 10 m/s und
	// Sprungkappe meldeten nie etwas): Messung. Auf der Karte merkt sich jeder Gegner in den ersten 6 s je Bild Hoehe ueber dem
	// Spawnpunkt, Steigtempo, Bewegungsart und Bildzeit. Steigt er mehr als 3 m, einmal den ganzen Verlauf ins Log (Zaehler LaufAufstiegSpur).
	if (mAufKarte > 0 && !mSpurFertig)
	{
		const UCharacterMovementComponent* B = Kreatur->GetCharacterMovement();
		const float Alter = Kreatur->GetGameTimeSinceCreation();
		if (mSpur.Num() == 0)
		{
			mSpurStartZ = Kreatur->GetActorLocation().Z;
			mSpur.Reserve(48);
		}
		if (!B || Alter > 6.f)
		{
			mSpurFertig = true;
			mSpur.Empty();
		}
		else
		{
			const float Hoch = Kreatur->GetActorLocation().Z - mSpurStartZ;
			if (mSpur.Num() >= 48)
			{
				mSpur.RemoveAt(0);
			}
			const UPrimitiveComponent* SpurBasis = B->GetMovementBase();
			mSpur.Add({ Alter, Hoch, float(B->Velocity.Z), uint8(B->MovementMode.GetValue()), DeltaTime,
				SpurBasis && SpurBasis->GetOwner() ? SpurBasis->GetOwner()->GetClass()->GetFName() : NAME_None, SpurBasis ? SpurBasis->GetFName() : NAME_None });
			if (Hoch > 300.f)
			{
				mSpurFertig = true;
				TDKartenProbe::Zaehle(GetWorld(), TEXT("LaufAufstiegSpur"), 1);
				FString Verlauf;
				FName LetzteBasis = TEXT("-");
				for (const FTDSpurPunkt& P : mSpur)
				{
					Verlauf += FString::Printf(TEXT(" %.2f:%.0f/%.0f/%d/%.0f"), P.T, P.Hoch, P.Vz, int32(P.Modus), P.Dt * 1000.f);
					if (P.BasisTeil != LetzteBasis)
					{
						LetzteBasis = P.BasisTeil;
						Verlauf += FString::Printf(TEXT("@%s/%s"), *P.BasisKlasse.ToString(), *P.BasisTeil.ToString());
					}
				}
				const UAnimInstance* Anim = Kreatur->GetMesh() ? Kreatur->GetMesh()->GetAnimInstance() : nullptr;
				const UAnimMontage* Montage = Anim ? Anim->GetCurrentActiveMontage() : nullptr;
				const AFGCreatureController* KI = Cast<AFGCreatureController>(Kreatur->GetController());
				const UPrimitiveComponent* Unter = B->GetMovementBase();
				// naechster andere Gegner (Verdacht: auf einen grossen Gegner gestellt oder von ihm hochgedrueckt)
				FString Nachbar = TEXT("keiner in 10 m");
				float Best = 1000.f;
				for (TActorIterator<AFGCreature> It(GetWorld()); It; ++It)
				{
					const AFGCreature* K = *It;
					if (K == Kreatur || !K->IsAliveAndWell())
					{
						continue;
					}
					const float D = FVector::Dist2D(K->GetActorLocation(), Kreatur->GetActorLocation());
					if (D < Best)
					{
						Best = D;
						const UCapsuleComponent* C = K->GetCapsuleComponent();
						Nachbar = FString::Printf(TEXT("%s in %.0f cm, Hoehe %+.0f cm, Alter %.2f s, Kapsel r %.0f h %.0f, Modell x%.2f"), *K->GetClass()->GetName(), D,
							K->GetActorLocation().Z - Kreatur->GetActorLocation().Z, K->GetGameTimeSinceCreation(), C ? C->GetScaledCapsuleRadius() : 0.f, C ? C->GetScaledCapsuleHalfHeight() : 0.f,
							K->GetMesh() ? K->GetMesh()->GetRelativeScale3D().X : 0.f);
					}
				}
				static int32 SpurMeldungen = 0;
				if (SpurMeldungen < 30)
				{
					++SpurMeldungen;
					UE_LOG(LogFicsitTD, Log, TEXT("Karte: Aufstieg %s %.0f cm ueber dem Spawnpunkt, %.2f s nach dem Spawn, bei %s | Montage %s, Wurzelbewegung %s, Aktion %s, Schwerkraft x%.2f, Unterlage %s, Modell x%.2f, Phase %d, Stufenhoehe %.0f cm, Sprungtempo %.0f, Bild %llu | Nachbar %s | Verlauf (s:Hoehe cm/Vz cm/s/Modus/Bild ms):%s"),
						*Kreatur->GetClass()->GetName(), Hoch, Alter, *Kreatur->GetActorLocation().ToCompactString(),
						Montage ? *Montage->GetName() : TEXT("keine"), B->HasAnimRootMotion() ? TEXT("ja") : TEXT("nein"),
						KI && KI->GetCurrentAction() ? *KI->GetCurrentAction()->GetClass()->GetName() : TEXT("keine"), B->GravityScale,
						Unter && Unter->GetOwner() ? *Unter->GetOwner()->GetClass()->GetName() : TEXT("nichts"),
						Kreatur->GetMesh() ? Kreatur->GetMesh()->GetRelativeScale3D().X : 0.f, int32(mPhase), B->MaxStepHeight, B->JumpZVelocity,
						uint64(GFrameCounter), *Nachbar, *Verlauf);
				}
				mSpur.Empty();
			}
		}
	}
	// Einmal je Sekunde: Lauftempo halten, Verhaltensbaum still halten
	mPflege -= DeltaTime;
	if (mPflege <= 0.f)
	{
		mPflege = 1.f;
		for (int32 i = 0; i < BremsPlaetze; ++i)
		{
			const double Rest = mBremseBis[i] - GetWorld()->GetTimeSeconds();
			if (Rest > 0.0)
			{
				mPflege = FMath::Min(mPflege, float(Rest) + 0.05f);
			}
		}
		UCharacterMovementComponent* Bewegung = Kreatur->GetCharacterMovement();
		const float Soll = mLaufTempo * TempoFaktor * BremsFaktor();
		if (Bewegung && Soll > 0.f && !FMath::IsNearlyEqual(Bewegung->MaxWalkSpeed, Soll, 1.f))
		{
			Bewegung->MaxWalkSpeed = Soll;
		}
		if (Bewegung && Bewegung->MovementMode == MOVE_NavWalking)
		{
			Bewegung->SetMovementMode(MOVE_Walking);
		}
		if (ATDGegnerController* Steuerung = Cast<ATDGegnerController>(Kreatur->GetController()))
		{
			Steuerung->Stillegen();
		}
		// 0.78.1 (Paketlauf 12:41: Hog mit 0 LP lebte weiter und biss den Kern, 16 Tuerme zielten darauf): ohne LP sterben
		if (UFGHealthComponent* Rest = Kreatur->GetHealthComponent(); Rest && Rest->GetCurrentHealth() < 1.f)
		{
			if (mOhneLeben += 1.f; mOhneLeben >= 2.f)
			{
				// 0.78.2: Zustand mitschreiben, um die Ursache zu finden (warum kein Tod bei 0 LP?)
				UE_LOG(LogFicsitTD, Log, TEXT("Hirn: %s lebt mit unter 1 LP (genau %.6f von %.0f) seit %.0f s, wird getoetet | tot-Flag %s, betaeubt %s, Bewegung %s, Zustand %s"),
					*Kreatur->GetClass()->GetName(), Rest->GetCurrentHealth(), Rest->GetMaxHealth(), mOhneLeben, Rest->IsDead() ? TEXT("ja") : TEXT("nein"), Kreatur->IsStunned() ? TEXT("ja") : TEXT("nein"),
					Bewegung ? *UEnum::GetValueAsString(Bewegung->MovementMode.GetValue()) : TEXT("?"), *Diagnose());
				TDNetz::Melde(TDNetz::EArt::OhneLeben);
				Rest->Kill();
				return;
			}
		}
		if (Bewegung && Bewegung->MovementMode == MOVE_Walking)
		{
			mLetzterBoden = Kreatur->GetActorLocation();
		}
		// 0.78.1 (Pruefstand 05.11.: drei Niederlagen der Mischbasis durch Gegner, die nach dem Versetzen durch die Welt fielen):
		// im freien Fall und mehr als Gegner.AbsturzGrenze m unter dem Kern -> zurueck auf den Weg; beim dritten Mal sterben.
		// (Paketlauf 12:41: mit 30 m und ohne Fallbedingung wurden Gegner in einem Tal 35-50 m unter dem Kern zurueckgesetzt)
		if (mKern.IsValid() && Bewegung && Bewegung->MovementMode == MOVE_Falling
			&& Kreatur->GetActorLocation().Z < mKern->GetActorLocation().Z - TDBalance::Wert(TEXT("Gegner.AbsturzGrenze"), 150.f) * 100.f)
		{
			++mAbgestuerzt;
			const FVector Vorher = Kreatur->GetActorLocation();
			if (mAbgestuerzt >= 3 || mWeg.Num() < 2)
			{
				UE_LOG(LogFicsitTD, Log, TEXT("Hirn: %s zum %d. Mal aus der Welt gefallen (%s, zuletzt Boden bei %s), entfernt"), *Kreatur->GetClass()->GetName(), mAbgestuerzt,
					*Vorher.ToCompactString(), *mLetzterBoden.ToCompactString());
				TDNetz::Melde(TDNetz::EArt::AbsturzEntfernt);
				if (UFGHealthComponent* Leben = Kreatur->GetHealthComponent())
				{
					Leben->Kill();
				}
				return;
			}
			const FVector Zurueck = TDHirn::PunktAufWeg(mWeg, FMath::Max(0.f, mBester - 1000.f)) + FVector(0.f, 0.f, 300.f);
			if (Bewegung)
			{
				Bewegung->StopMovementImmediately();
			}
			Kreatur->TeleportTo(Zurueck, Kreatur->GetActorRotation(), false, true);
			UE_LOG(LogFicsitTD, Log, TEXT("Hirn: %s aus der Welt gefallen (%s, zuletzt Boden bei %s), zurueck auf den Weg %s"), *Kreatur->GetClass()->GetName(),
				*Vorher.ToCompactString(), *mLetzterBoden.ToCompactString(), *Zurueck.ToCompactString());
			TDNetz::Melde(TDNetz::EArt::Absturz);
		}
		// Logistik: durch sie hindurchlaufen (Marius 02.11.: Baender duerfen keine Wege lenken); nur bei neuer Liste uebernehmen
		const UTDWaveSubsystem* Wellen = GetWorld()->GetSubsystem<UTDWaveSubsystem>();
		UCapsuleComponent* Kapsel = Kreatur->GetCapsuleComponent();
		if (Wellen && Kapsel && Wellen->GetLogistikVersion() != mLogistikVersion)
		{
			mLogistikVersion = Wellen->GetLogistikVersion();
			Kapsel->ClearMoveIgnoreActors();
			for (const TWeakObjectPtr<AActor>& Teil : Wellen->GetLogistik())
			{
				if (AActor* A = Teil.Get())
				{
					Kapsel->IgnoreActorWhenMoving(A, true);
				}
			}
			// 18.11.: Nussbuesche, Krabbennester, Erz und Steinknoten im Netz - der Weg fuehrt um sie herum, wer die Kante streift, laeuft durch
			if (TDBalance::Wert(TEXT("Gegner.HindernisseDurchlaufen"), 1.f) > 0.f)
			{
				for (const TWeakObjectPtr<AActor>& Teil : Wellen->GetWeltHindernisse())
				{
					if (AActor* A = Teil.Get())
					{
						Kapsel->IgnoreActorWhenMoving(A, true);
					}
				}
			}
		}
	}
	// Weg alle 10 s neu (Mauern koennen gebaut oder gefallen sein), nicht waehrend eine Mauer angegriffen wird
	mNeuWeg -= DeltaTime;
	if (mNeuWeg <= 0.f && !mBlockade.IsValid())
	{
		NeuerWeg(Kreatur);
	}
	mZielSuche -= DeltaTime;
	if (mZielSuche <= 0.f)
	{
		mZielSuche = 0.5f;
		mZiel = SucheZiel(Kreatur);
	}
	if (mZiel.IsValid() && mZiel->GetActiveTarget())
	{
		Greife(Kreatur, DeltaTime);
	}
	else
	{
		mZiel.Reset();
		Marschiere(Kreatur, DeltaTime);
	}
}

/** Mauern und Sperren formen den Weg; Tuerme und der Kern sind keine Hindernisse */
static bool IstHindernis(const AActor* Ziel)
{
	return Ziel && (Ziel->IsA<ATDDefenseWall>() || Ziel->IsA<ATDBarrier>() || Ziel->IsA<ATDTestWall>() || Ziel->IsA<ATDGate>() || Ziel->IsA<ATDConductorWall>());
}

ATDDecoy* UTDGegnerHirn::KoederNahe(const FVector& Ort, float MaxAbstand, bool bHindernis) const
{
	ATDDecoy* Best = nullptr;
	float BestAbstand = FMath::Square(MaxAbstand);
	for (TActorIterator<ATDDecoy> It(GetWorld()); It; ++It)
	{
		ATDDecoy* Koeder = *It;
		const AActor* Ziel = IsValid(Koeder) ? Koeder->GetActiveTarget() : nullptr;
		if (!Ziel || (bHindernis ? !IstHindernis(Ziel) : Ziel != mKern.Get()))
		{
			continue;
		}
		const float D = FVector::DistSquared2D(Koeder->GetActorLocation(), Ort);
		if (D < BestAbstand)
		{
			BestAbstand = D;
			Best = Koeder;
		}
	}
	return Best;
}

ATDDecoy* UTDGegnerHirn::MauerRichtungKern(const AFGCreature* Kreatur) const
{
	const ATDDefenseCore* Kern = mKern.Get();
	if (!Kern)
	{
		return nullptr;
	}
	// Strahl in Huefthoehe vom Gegner zum Kern: das erste Hindernis darauf versperrt den direkten Weg
	const FVector Start = Kreatur->GetActorLocation();
	const FVector Ende = FVector(Kern->GetActorLocation().X, Kern->GetActorLocation().Y, Start.Z);
	FCollisionQueryParams Query(TEXT("TDMauerRichtungKern"), false, Kreatur);
	FCollisionObjectQueryParams Objekte;
	Objekte.AddObjectTypesToQuery(ECC_WorldStatic);
	Objekte.AddObjectTypesToQuery(ECC_WorldDynamic);
	TArray<FHitResult> Treffer;
	GetWorld()->LineTraceMultiByObjectType(Treffer, Start, Ende, Objekte, Query);
	const AActor* Hindernis = nullptr;
	FVector Stelle = FVector::ZeroVector;
	for (const FHitResult& Hit : Treffer)
	{
		if (IstHindernis(Hit.GetActor()))
		{
			Hindernis = Hit.GetActor();
			Stelle = Hit.ImpactPoint;
			break;
		}
	}
	if (!Hindernis)
	{
		return nullptr;
	}
	// Koeder dieser Mauer, der der Trefferstelle am naechsten liegt (also auf unserer Seite)
	ATDDecoy* Best = nullptr;
	float BestAbstand = TNumericLimits<float>::Max();
	for (TActorIterator<ATDDecoy> It(GetWorld()); It; ++It)
	{
		if (IsValid(*It) && It->GetActiveTarget() == Hindernis)
		{
			const float D = FVector::DistSquared(It->GetActorLocation(), Stelle) + FVector::DistSquared(It->GetActorLocation(), Start);
			if (D < BestAbstand)
			{
				BestAbstand = D;
				Best = *It;
			}
		}
	}
	return Best;
}

void UTDGegnerHirn::SetzeBlockade(const AFGCreature* Kreatur, ATDDecoy* Mauer, const TCHAR* Grund)
{
	mBlockade = Mauer;
	mStill = 0.f;
	mAnlaufStill = 0.f;
	UE_LOG(LogFicsitTD, Log, TEXT("Hirn: %s greift %s an (%s)"), *Kreatur->GetClass()->GetName(),
		Mauer && Mauer->GetActiveTarget() ? *Mauer->GetActiveTarget()->GetName() : TEXT("?"), Grund);
}

bool UTDGegnerHirn::PlaneNachNetzumbau()
{
	const AFGCreature* Kreatur = Cast<AFGCreature>(GetOwner());
	if (!Kreatur || GetPhase() != ETDHirnPhase::Marsch)
	{
		return false;
	}
	NeuerWeg(Kreatur);
	return true;
}

void UTDGegnerHirn::NeuerWeg(const AFGCreature* Kreatur)
{
	mNeuWeg = 10.f;
	bool bVoll = false;
	TArray<FVector> Weg = BerechneWeg(GetWorld(), Kreatur->GetActorLocation(), mKern.Get(), &bVoll, Kreatur);
	if (Weg.Num() < 2)
	{
		return;   // kein Netz hier (kurz neben dem Weg?) - alten Weg behalten
	}
	if (bVoll != mWegVoll)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Hirn: %s Weg zum Kern %s"), *Kreatur->GetClass()->GetName(), bVoll ? TEXT("wieder frei") : TEXT("VERSPERRT"));
	}
	const FVector Projiziert = Weg[0];
	Weg[0] = Kreatur->GetActorLocation();
	const float RestVorher = mWeg.Num() >= 2 ? GetRestweg() : 0.f;
	float Laenge = 0.f;
	for (int32 i = 1; i < Weg.Num(); ++i)
	{
		Laenge += FVector::Dist(Weg[i - 1], Weg[i]);
	}
	// 0.9.5 (Mono-Tesla bis W50: 17-19 Nachzuegler je Lauf am Spawn von Front 2, schon in 0.9.4): neben dem Spawnpunkt liegt
	// eine kleine Netzinsel. Wer dort landet, bekam einen Teilweg von 2-3 m und trat auf der Stelle. Ein Teilweg unter 10 m bei
	// vollem altem Weg kommt nur von einer Insel - dann den alten, geprueften Weg behalten. (Regel 2 bleibt: ein Teilweg vor einer
	// neuen Mauer ist lang.)
	if (!bVoll && mWegVoll && mWeg.Num() >= 2 && Laenge < 1000.f && RestVorher > 2000.f)
	{
		TDNetz::MeldeHilfe(TDNetz::EHilfe::Netzinsel);
		static int32 Inseln = 0;
		if (Inseln++ < 20)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Hirn: %s bei %s auf einer Netzinsel (Teilweg %.0f m) - alter Weg (%.0f m) bleibt"),
				*Kreatur->GetClass()->GetName(), *Weg[0].ToCompactString(), Laenge / 100.f, RestVorher / 100.f);
		}
		return;
	}
	{
		static int32 Spruenge = 0;
		if (mWegVoll && RestVorher > 2000.f && Laenge > RestVorher + 5000.f && Spruenge++ < 40)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Hirn: Wegsprung %s bei %s: %.0f -> %.0f m (%s), Start %.1f m daneben projiziert (Hoehe %+.1f m)"),
				*Kreatur->GetClass()->GetName(), *Weg[0].ToCompactString(), RestVorher / 100.f, Laenge / 100.f, bVoll ? TEXT("voll") : TEXT("Teilweg"),
				FVector::Dist2D(Projiziert, Weg[0]) / 100.f, (Projiziert.Z - Weg[0].Z) / 100.f);
		}
	}
	mWeg = MoveTemp(Weg);
	mWegVoll = bVoll;
	mFortschritt = TDHirn::WegFortschritt(mWeg, Kreatur->GetActorLocation(), mGesamt, 0.f);
	mBester = mFortschritt;
	mStill = 0.f;
	Merke(Kreatur, RestVorher);
}

bool UTDGegnerHirn::RestToeten(AActor* Ziel)
{
	// 0.9.5 (Balance084: 10 Gegner lebten mit 0,26-0,75 LP am Kern weiter, bis das Hirn sie nach 2 s toetete): die Schwelle lag
	// nur fuer Turmtreffer vor (0,01 LP); Kerngeschuetz, Bauten, Pionier und Stachelmauer prueften gar nicht
	AFGCreature* Kreatur = Cast<AFGCreature>(Ziel);
	UFGHealthComponent* Leben = Kreatur ? Kreatur->GetHealthComponent() : nullptr;
	if (!Leben || Leben->IsDead() || !Kreatur->IsAliveAndWell())
	{
		return false;
	}
	const float Rest = Leben->GetCurrentHealth();
	if (Rest > 0.f && Rest < TDBalance::Wert(TEXT("Treffer.Rundungsrest"), 1.f))
	{
		TDNetz::MeldeHilfe(TDNetz::EHilfe::Rundungsrest);
		Leben->Kill();
		return true;
	}
	return false;
}

void UTDGegnerHirn::Merke(const AFGCreature* Kreatur, float NeuVor)
{
	FTDVerlaufPunkt P;
	P.Zeit = GetWorld()->GetTimeSeconds();
	P.Rest = GetRestweg();
	P.NeuVor = NeuVor;
	P.Ort = Kreatur->GetActorLocation();
	if (mWeg.Num() >= 2)
	{
		const FVector Wegpunkt = TDHirn::PunktAufWeg(mWeg, mFortschritt);
		const ACharacter* Figur = Cast<ACharacter>(Kreatur);
		const float Fuss = P.Ort.Z - (Figur && Figur->GetCapsuleComponent() ? Figur->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 0.f);
		P.Abseits = FVector::Dist2D(P.Ort, Wegpunkt);
		P.Hoehe = Fuss - Wegpunkt.Z;
		// 26.12.: Zaehler (Ziel 0) - wer weit ueber seinem Weg steht, ist auf einen Felsen gestiegen (Sturz erst danach, und nur manchmal)
		if (!mAufstiegGemeldet && mAufKarte == 0 && P.Hoehe > 500.f && P.Abseits < 1500.f && Figur && Figur->GetCharacterMovement()
			&& Figur->GetCharacterMovement()->MovementMode == MOVE_Walking)
		{
			// Kletter-Pendel 11:00: sechs Hogs "5,6 m ueber dem Weg" auf einer Kuppe - die Weglinie zwischen zwei Ecken laeuft darunter durch.
			// Es zaehlt der Boden an der Stelle des Weges, nicht die Linie.
			FHitResult Boden;
			FCollisionQueryParams Abfrage(TEXT("TDAufstieg"), false, Kreatur);
			const FVector Oben(Wegpunkt.X, Wegpunkt.Y, Fuss + 100.f);
			const float BodenZ = GetWorld()->LineTraceSingleByChannel(Boden, Oben, Wegpunkt - FVector(0.f, 0.f, 300.f), ECC_WorldStatic, Abfrage) ? Boden.ImpactPoint.Z : Wegpunkt.Z;
			if (Fuss - BodenZ > 500.f)
			{
				mAufstiegGemeldet = true;
				UE_LOG(LogFicsitTD, Log, TEXT("Hirn: Aufstieg - %s steht %.1f m ueber dem Boden an seinem Weg, %.1f m daneben, Rest %.0f m, Stufe %.0f, bei %s"),
					*Kreatur->GetClass()->GetName(), (Fuss - BodenZ) / 100.f, P.Abseits / 100.f, P.Rest / 100.f, Figur->GetCharacterMovement()->MaxStepHeight,
					*P.Ort.ToCompactString());
			}
		}
	}
	else
	{
		P.Abseits = -1.f;
	}
	if (mVerlauf.Num() >= 24)
	{
		mVerlauf.RemoveAt(0, 1, EAllowShrinking::No);
	}
	mVerlauf.Add(P);
}

FString UTDGegnerHirn::Verlauf() const
{
	const float Jetzt = GetWorld()->GetTimeSeconds();
	TArray<FString> Teile;
	for (const FTDVerlaufPunkt& P : mVerlauf)
	{
		if (P.NeuVor >= 0.f)
		{
			Teile.Add(FString::Printf(TEXT("-%.0fs NEU %.0f->%.0f m"), Jetzt - P.Zeit, P.NeuVor / 100.f, P.Rest / 100.f));
		}
		else
		{
			Teile.Add(FString::Printf(TEXT("-%.0fs %.0f m (%.0f/%.0f/%.0f) ab %.0f m, dz %+.1f m"), Jetzt - P.Zeit, P.Rest / 100.f, P.Ort.X / 100.f, P.Ort.Y / 100.f,
				P.Ort.Z / 100.f, P.Abseits / 100.f, P.Hoehe / 100.f));
		}
	}
	return FString::Join(Teile, TEXT("; "));
}

void UTDGegnerHirn::Neustart(const AFGCreature* Kreatur, const TArray<FVector>& Ersatz)
{
	mBlockade.Reset();
	mZiel.Reset();
	NeuerWeg(Kreatur);
	if (mWeg.Num() < 2 && Ersatz.Num() >= 2)
	{
		mWeg = Ersatz;
		mWegVoll = true;
		mFortschritt = TDHirn::WegFortschritt(mWeg, Kreatur->GetActorLocation(), mGesamt);
		mBester = mFortschritt;
		mStill = 0.f;
	}
}

ATDDecoy* UTDGegnerHirn::SucheZiel(const AFGCreature* Kreatur)
{
	const FVector Ort = Kreatur->GetActorLocation();
	// Regel 2/3: eine versperrende Mauer bleibt Ziel, bis sie faellt - dann sofort neuer Weg
	if (mBlockade.IsValid() && mBlockade->GetActiveTarget())
	{
		return mBlockade.Get();
	}
	if (mBlockade.IsValid() || !mBlockade.IsExplicitlyNull())
	{
		mBlockade.Reset();
		NeuerWeg(Kreatur);
	}
	// Regel 1: Kern - auf freiem Weg in den letzten 40 m, direkt davor (15 m) oder ohne bekannten Weg
	if (mWeg.Num() < 2 || (mWegVoll && GetRestweg() < 4000.f))
	{
		return KoederNahe(Ort, TNumericLimits<float>::Max(), false);
	}
	if (ATDDecoy* Kern = KoederNahe(Ort, 1500.f, false))
	{
		return Kern;
	}
	// 0.81 Lockfeuer: waehrend eines Lockrufs gehen Gegner in 40 m auf das Lockfeuer (nach Regel 1: am Kern bleibt der Kern Ziel)
	if (ATDDecoy* Lock = ATDLureBeacon::LockKoeder(GetWorld(), Ort))
	{
		return Lock;
	}
	// Regel 2: Weg versperrt und an seinem Ende angekommen: die Mauer angreifen, die in Richtung Kern im Weg steht
	// (Test 0.18.1: die naechste Mauer war oft die Wand einer Sackgasse, die nichts freigibt)
	if (!mWegVoll && GetRestweg() < 1500.f)
	{
		ATDDecoy* Mauer = MauerRichtungKern(Kreatur);
		if (!Mauer)
		{
			Mauer = KoederNahe(Ort, 1500.f, true);
		}
		if (Mauer)
		{
			SetzeBlockade(Kreatur, Mauer, TEXT("Weg versperrt"));
			return Mauer;
		}
	}
	// Regel 6: Weg laufen, Mauern und Tuerme ignorieren
	return nullptr;
}

void UTDGegnerHirn::Marschiere(AFGCreature* Kreatur, float DeltaTime)
{
	mPhase = ETDHirnPhase::Marsch;
	if (mWeg.Num() < 2)
	{
		return;
	}
	// 27.12. (Diag-Gras 13:24: Alpha-Spucker 41 m vor dem Kern "festgefahren", hatte ihn schon beschossen): der Kern ist nur unter 40 m
	// Restweg das Ziel. Wer im Gedraenge wieder darueber geschoben wird, marschiert neu, und die Stillstandsuhr lief ueber alle diese
	// kurzen Maersche weiter, weil er seinen Bestwert nie um 3 m schlagen kann. Nach einem Angriff auf den Kern beginnt die Messung neu.
	if (mNachAngriff)
	{
		mNachAngriff = false;
		if (TDBalance::Wert(TEXT("Gegner.UhrNachAngriff"), 1.f) > 0.f)
		{
			if (mStill >= 2.f)
			{
				UE_LOG(LogFicsitTD, Log, TEXT("Hirn: Uhr - %s marschiert nach einem Angriff auf den Kern wieder, Rest %.0f m, Stillstand %.1f s verworfen"),
					*Kreatur->GetClass()->GetName(), GetRestweg() / 100.f, mStill);
			}
			mBester = mFortschritt;
			mStill = 0.f;
			mStau = 0.f;
		}
	}
	// Festgefahren (8 s keine 3 m weiter): 10 m weiter auf den Weg setzen
	mStill += DeltaTime;
	if (mFortschritt > mBester + 300.f)
	{
		mBester = mFortschritt;
		mStill = 0.f;
		mStau = 0.f;
	}
	else if (GetRestweg() > 4000.f && (mStill >= 8.f || (mAufKarte > 0 && mStill >= 1.f)))
	{
		// 23.12. (Karten-Paket 09:38, Gabelung): die Stau-Probe lief nur am Ende der 8 s. Ein Nuklear-Hog stand 8 s im Stau, sein Vordermann
		// fiel eine halbe Sekunde vor dem Ende des naechsten Fensters, er lief schon wieder an (306 von 650) und wurde trotzdem versetzt.
		// Auf Karten jetzt jede Sekunde nach dem Vordermann sehen: Wartezeit zaehlt nicht als Stillstand, die 8 s laufen erst ab freier Bahn.
		if (mStill < mStauProbe - 1.f)
		{
			mStauProbe = 1.f;   // mStill wurde seitdem zurueckgesetzt
		}
		const bool bProbe = mAufKarte > 0 && mStill >= mStauProbe;
		// 06.12. (K8, Z6, Karten-Wellen Lauf 8: drei Nuklear-Hogs/Elite-Stinger 41-48 m vor dem Kern an der Einmuendung der Gabelung
		// versetzt): auf der Karte ist der Weg eine 8-m-Spur, vor dem Kernfeld staut sich die Welle (vorn greifen die Gegner den Kern an).
		// Die Sonde 2,5 m geradeaus fand den Vordermann nur, wenn er genau vorn stand, und nach Gegner.StauGeduld wurde ohnehin versetzt.
		// Hier: Stau ist, wenn ein Wellengegner mit kuerzerem Restweg (gleich gemessen ueber die Zellmitten) an der Kapsel steht -
		// dann wartet er ohne Zeitgrenze. Die Vorfahrt ist eine strenge Reihenfolge, zwei Gegner koennen sich nicht gegenseitig halten;
		// wer vorn ohne Vordermann haengt, wird weiter versetzt (und gezaehlt).
		if (bProbe)
		{
			mStauProbe += 1.f;
			const FVector Hier = Kreatur->GetActorLocation();
			const float MeinRest = TDKartenProbe::Restweg(GetWorld(), Hier);
			const UCapsuleComponent* MeineKapsel = Kreatur->GetCapsuleComponent();
			const float MeinR = MeineKapsel ? MeineKapsel->GetScaledCapsuleRadius() : 100.f;
			const AFGCreature* Vorn = nullptr;
			if (MeinRest >= 0.f)
			{
				TArray<FOverlapResult> Nah;
				FCollisionQueryParams Suche(TEXT("TDKartenStau"), false, Kreatur);
				// Lauf 10: Luecke bis 3 m (vorher 1,5 m) - im Marsch haelt jeder schon 2,5 m vor dem Vordermann an (Sonde), dazu der Abstand der
				// Welle; mit 1,5 m galten drei Wartende als festgefahren bzw. Nachzuegler (Gabelung Einmuendung, Spirale Spawnzellen)
				GetWorld()->OverlapMultiByObjectType(Nah, Hier, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(MeinR + 600.f), Suche);
				float BesterRest = MeinRest;
				for (const FOverlapResult& O : Nah)
				{
					const AFGCreature* Andere = Cast<AFGCreature>(O.GetActor());
					if (!Andere || Andere == Kreatur || !Andere->IsAliveAndWell() || !Andere->Tags.Contains(TEXT("FicsitTD")))
					{
						continue;
					}
					const UCapsuleComponent* K = Andere->GetCapsuleComponent();
					if (FVector::Dist2D(Andere->GetActorLocation(), Hier) > MeinR + (K ? K->GetScaledCapsuleRadius() : 100.f) + 300.f)
					{
						continue;
					}
					const float SeinRest = TDKartenProbe::Restweg(GetWorld(), Andere->GetActorLocation());
					if (SeinRest >= 0.f && (SeinRest < BesterRest || (SeinRest == MeinRest && Andere < Kreatur)))
					{
						BesterRest = SeinRest;
						Vorn = Andere;
					}
				}
			}
			if (Vorn)
			{
				if (mStau < 8.f && mStau + mStill >= 8.f)   // gezaehlt wie bisher: Stau ab 8 s
				{
					TDKartenProbe::Zaehle(GetWorld(), TEXT("LaufStauKarte"), 1);
					static int32 Gemeldet = 0;
					if (++Gemeldet <= 20)
					{
						UE_LOG(LogFicsitTD, Log, TEXT("Hirn: Karte - %s wartet im Stau hinter %s (Restweg %.0f m, Vordermann %.0f m), bei %s"), *Kreatur->GetClass()->GetName(),
							*Vorn->GetClass()->GetName(), MeinRest / 100.f, TDKartenProbe::Restweg(GetWorld(), Vorn->GetActorLocation()) / 100.f, *Hier.ToCompactString());
					}
				}
				mStau += mStill;
				mVordermannSumme += mStill;
				mStill = 0.f;
				mStauProbe = 1.f;
			}
		}
	}
	if (mStill >= 8.f && GetRestweg() > 4000.f)
	{
		// Regel 3: haengt er an einer Mauer, wird sie angegriffen statt den Gegner zu versetzen
		if (ATDDecoy* Mauer = KoederNahe(Kreatur->GetActorLocation(), 600.f, true))
		{
			SetzeBlockade(Kreatur, Mauer, TEXT("festgefahren"));
			mZiel = Mauer;
			return;
		}
		const FVector Vorher = Kreatur->GetActorLocation();
		FVector Ziel = TDHirn::PunktAufWeg(mWeg, mBester + 1000.f) + FVector(0.f, 0.f, 150.f);
		// 0.78.2 Ursachensuche (Prueflauf 16:10: 226 von 306 Festgefahrenen standen, meist an einer Stelle): was steht vor ihm?
		FString Vorn = TEXT("frei");
		{
			const FVector Richtung = (TDHirn::PunktAufWeg(mWeg, mFortschritt + 600.f) - Vorher).GetSafeNormal2D();
			FCollisionQueryParams Sonde(TEXT("TDFestgefahren"), false, Kreatur);
			FHitResult Hindernis, Boden;
			if (GetWorld()->SweepSingleByChannel(Hindernis, Vorher, Vorher + Richtung * 250.f, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(40.f), Sonde))
			{
				// 0.78.2 (Prueflauf 17:12: 156 von 241 "Festgefahrenen" standen hinter anderen Wellengegnern): Stau in der Kolonne ist
				// kein Festhaengen - nicht versetzen, weiter warten (der Vordermann laeuft weiter oder greift an)
				if (const AFGCreature* Vordermann = Cast<AFGCreature>(Hindernis.GetActor()); Vordermann && Vordermann->Tags.Contains(TEXT("FicsitTD")))
				{
					// 0.9.4: das Warten zaehlt als Stau (vorher unbegrenzt - zwei Gegner, die sich gegenseitig vorn sahen, warteten ewig,
					// bis das Nachzuegler-Netz sie nach 25 s versetzte). Nach Gegner.StauGeduld greift das Versetzen im Hirn.
					mStau += mStill;
					mVordermannSumme += mStill;
					if (mStau < TDBalance::Wert(TEXT("Gegner.StauGeduld"), 40.f))
					{
						mStill = 0.f;
						return;
					}
					UE_LOG(LogFicsitTD, Log, TEXT("Hirn: %s wartet %.0f s hinter %s, wird versetzt"), *Kreatur->GetClass()->GetName(), mStau, *Vordermann->GetClass()->GetName());
					TDNetz::MeldeHilfe(TDNetz::EHilfe::StauGeduld);
				}
				// 0.78.6: Modell des Hindernisses (welche Pflanze, welcher Fels?)
				FString Modell = Hindernis.GetComponent() ? Hindernis.GetComponent()->GetName() : FString(TEXT("-"));
				if (const UStaticMeshComponent* Netz = Cast<UStaticMeshComponent>(Hindernis.GetComponent()); Netz && Netz->GetStaticMesh())
				{
					Modell = Netz->GetStaticMesh()->GetName();
				}
				Vorn = FString::Printf(TEXT("Hindernis %s/%s in %.1f m, Neigung %.0f Grad"), Hindernis.GetActor() ? *Hindernis.GetActor()->GetClass()->GetName() : TEXT("-"),
					*Modell, Hindernis.Distance / 100.f,
					FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Hindernis.ImpactNormal.Z, -1.f, 1.f))));
			}
			const FVector Voraus = Vorher + Richtung * 200.f;
			const bool bBodenVorn = GetWorld()->LineTraceSingleByChannel(Boden, Voraus + FVector(0.f, 0.f, 100.f), Voraus - FVector(0.f, 0.f, 400.f), ECC_WorldStatic, Sonde);
			Vorn += bBodenVorn ? FString::Printf(TEXT(", Boden 2 m voraus %+.1f m"), (Boden.ImpactPoint.Z - Vorher.Z) / 100.f) : FString(TEXT(", 2 m voraus KEIN Boden (Kante)"));
		}
		// 0.78.2 (Prueflauf 17:44: 81 Festgefahrene mit Tempo 0, vorn frei, nicht in Geometrie): setzt die Bewegung die Eingabe um?
		FString Antrieb;
		{
			const UCharacterMovementComponent* B = Kreatur->GetCharacterMovement();
			const AController* C = Kreatur->GetController();
			Antrieb = FString::Printf(TEXT("Controller %s, Bewegung tickt %s, ohne Controller %s, Eingabe %.2f, Boden begehbar %s, Beschleunigung %.0f, Kanten %s, Stufe %.0f"),
				C ? *C->GetClass()->GetName() : TEXT("KEINER"), B && B->IsComponentTickEnabled() && B->IsActive() ? TEXT("ja") : TEXT("NEIN"),
				B && B->bRunPhysicsWithNoController ? TEXT("ja") : TEXT("nein"), Kreatur->GetLastMovementInputVector().Size(),
				B && B->CurrentFloor.IsWalkableFloor() ? TEXT("ja") : TEXT("NEIN"), B ? B->GetCurrentAcceleration().Size() : -1.f,
				B && B->bCanWalkOffLedges ? TEXT("frei") : TEXT("GESPERRT"), B ? B->MaxStepHeight : -1.f);
		}
		// 0.83 (Selbsttest BautenP2): "Boden 2 m voraus -1,4 m" war von der Koerpermitte gemessen, also flacher Boden. Die Kugel in
		// Koerpermitte sieht nichts, was nur die Beine aufhaelt. Deshalb mit der echten Kapsel und dem Kanal der Bewegung pruefen:
		// steckt er in etwas (Start in Geometrie) oder was haelt die Kapsel 1 m voraus auf, in welcher Hoehe ueber den Fuessen?
		FString Kapselprobe = TEXT("-");
		const AFGCreature* KapselGegner = nullptr;   // Wellengegner, an dem die Kapsel haengt (Stau)
		bool bKapselBewuchs = false;                 // Bewuchs (Foliage), an dem die Kapsel haengt
		AActor* KapselKlippe = nullptr;              // Klippe (FGCliffActor), an der die Kapsel haengt
		FVector BewuchsOrt = FVector::ZeroVector;
		if (const UCapsuleComponent* Kapsel = Kreatur->GetCapsuleComponent())
		{
			const float Halb = Kapsel->GetScaledCapsuleHalfHeight();
			const float R = Kapsel->GetScaledCapsuleRadius();
			const FVector Fuss = Vorher - FVector(0.f, 0.f, Halb);
			const FVector Richtung = (TDHirn::PunktAufWeg(mWeg, mFortschritt + 600.f) - Vorher).GetSafeNormal2D();
			FCollisionQueryParams Sonde(TEXT("TDKapselprobe"), false, Kreatur);
			FCollisionResponseParams Antwort;
			Kapsel->InitSweepCollisionParams(Sonde, Antwort);
			const FCollisionShape Form = FCollisionShape::MakeCapsule(R, Halb);
			auto Beschreibe = [&](const FHitResult& H)
			{
				FString Modell = H.GetComponent() ? H.GetComponent()->GetName() : FString(TEXT("-"));
				if (const UStaticMeshComponent* Netz = Cast<UStaticMeshComponent>(H.GetComponent()); Netz && Netz->GetStaticMesh())
				{
					Modell = Netz->GetStaticMesh()->GetName();
				}
				return FString::Printf(TEXT("%s/%s, %.2f m ueber Fuss, Neigung %.0f Grad"), H.GetActor() ? *H.GetActor()->GetClass()->GetName() : TEXT("-"), *Modell,
					(H.ImpactPoint.Z - Fuss.Z) / 100.f, FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(H.ImpactNormal.Z, -1.f, 1.f))));
			};
			FHitResult Stecken;
			const bool bStecken = GetWorld()->SweepSingleByChannel(Stecken, Vorher, Vorher + FVector(0.f, 0.f, 1.f), FQuat::Identity, Kapsel->GetCollisionObjectType(), Form, Sonde, Antwort) && Stecken.bStartPenetrating;
			FHitResult Weg;
			const bool bWeg = GetWorld()->SweepSingleByChannel(Weg, Vorher + FVector(0.f, 0.f, 2.f), Vorher + FVector(0.f, 0.f, 2.f) + Richtung * 100.f, FQuat::Identity, Kapsel->GetCollisionObjectType(), Form, Sonde, Antwort);
			const FHitResult* Grund = bStecken ? &Stecken : (bWeg ? &Weg : nullptr);
			if (Grund)
			{
				if (const AFGCreature* Andere = Cast<AFGCreature>(Grund->GetActor()); Andere && Andere->Tags.Contains(TEXT("FicsitTD")))
				{
					KapselGegner = Andere;
				}
				else if (Grund->GetComponent() && Grund->GetComponent()->IsA<UHierarchicalInstancedStaticMeshComponent>()
					&& Grund->GetActor() && Grund->GetActor()->GetClass()->GetName().Contains(TEXT("Foliage")))
				{
					bKapselBewuchs = true;
					BewuchsOrt = Grund->ImpactPoint;
				}
				else if (Grund->GetActor() && Grund->GetActor()->GetClass()->GetName().Contains(TEXT("Cliff")))
				{
					KapselKlippe = Grund->GetActor();
				}
			}
			Kapselprobe = FString::Printf(TEXT("Halbhoehe %.0f, Radius %.0f, steckt %s, 1 m voraus %s"), Halb, R,
				bStecken ? *(TEXT("JA in ") + Beschreibe(Stecken)) : TEXT("nein"),
				bWeg ? *(FString::Printf(TEXT("blockiert nach %.2f m durch "), Weg.Distance / 100.f) + Beschreibe(Weg)) : TEXT("frei"));
			FHitResult BodenFuss;
			if (GetWorld()->LineTraceSingleByChannel(BodenFuss, Fuss + Richtung * 200.f + FVector(0.f, 0.f, 150.f), Fuss + Richtung * 200.f - FVector(0.f, 0.f, 600.f), ECC_WorldStatic, Sonde))
			{
				Kapselprobe += FString::Printf(TEXT(", Boden 2 m voraus ab Fuss %+.1f m"), (BodenFuss.ImpactPoint.Z - Fuss.Z) / 100.f);
			}
		}
		// 0.83.1 (Nachlauf 18:28: 89 von 174 Festgefahrenen hingen an anderen Wellengegnern, meist Spucker-Alphas in einer Kette,
		// deren Kopf an Bewuchs hing): hinter einem Wellengegner warten statt versetzen - der Stau loest sich, wenn der Kopf frei ist.
		// Nach Gegner.StauGeduld s (Standard 40) greift doch das Versetzen, damit sich zwei Gegner nicht ewig gegenseitig halten.
		if (KapselGegner)
		{
			mStau += mStill;
			if (mStau < TDBalance::Wert(TEXT("Gegner.StauGeduld"), 40.f))
			{
				mStill = 0.f;
				return;
			}
			UE_LOG(LogFicsitTD, Log, TEXT("Hirn: %s steht %.0f s im Stau hinter %s, wird versetzt"), *Kreatur->GetClass()->GetName(), mStau, *KapselGegner->GetClass()->GetName());
			TDNetz::MeldeHilfe(TDNetz::EHilfe::StauGeduld);
		}
		// 0.83.1 (58 von 174 hingen an Palmen und Kakteen neben dem geraeumten Streifen, Treffer 0,8-1,8 m ueber dem Fuss):
		// den Bewuchs vor ihm raeumen statt ihn zu versetzen - so ist das Hindernis auch fuer alle Folgenden weg
		if (bKapselBewuchs)
		{
			TSet<FString> Uebrig;
			const int32 Geraeumt = TDRaeumeBewuchs(GetWorld(), BewuchsOrt, TDBalance::Wert(TEXT("Gegner.BewuchsRaeumen"), 4.f) * 100.f, true, &Uebrig);
			if (Geraeumt > 0)
			{
				UE_LOG(LogFicsitTD, Log, TEXT("Hirn: %s hing an Bewuchs bei %s, %d Pflanzen geraeumt"), *Kreatur->GetClass()->GetName(), *BewuchsOrt.ToCompactString(), Geraeumt);
				TDNetz::MeldeHilfe(TDNetz::EHilfe::Bewuchs);
				mStill = 0.f;
				return;
			}
			UE_LOG(LogFicsitTD, Log, TEXT("Hirn: Bewuchs bei %s nicht raeumbar: %s"), *BewuchsOrt.ToCompactString(), *FString::Join(Uebrig.Array(), TEXT(", ")));
		}
		// 0.9.6 (Marius' Partie 11.11.: Weg ueber ein Plateau, unten haelt ein CliffPillar die Kapsel auf): diese Klippe aus dem
		// Netz nehmen, damit die Folgenden gar nicht erst dorthin geplant werden. Er selbst wird trotzdem versetzt (er steckt jetzt fest).
		if (KapselKlippe)
		{
			if (UTDWaveSubsystem* Wellen = GetWorld()->GetSubsystem<UTDWaveSubsystem>())
			{
				Wellen->SperreKlippe(KapselKlippe);
				TDNetz::MeldeHilfe(TDNetz::EHilfe::Klippe);
			}
		}
		// 18.11. (Diagnose, 9 Faelle seit 17.11.: grosse Stinger am Startpunkt Nordwesten, MOVE_NavWalking, Tempo voll, Boden nicht begehbar):
		// warum bleiben sie im NavWalking, obwohl die Pflege jede Sekunde auf Walking schaltet? Engine verlaesst NavWalking nur, wenn
		// FindTeleportSpot einen freien Platz findet (TryToLeaveNavWalking). Dazu: welches Netz gilt fuer die Groesse, liegt darunter Netz?
		FString NavDiag;
		if (UCharacterMovementComponent* NB = Kreatur->GetCharacterMovement(); NB && NB->MovementMode == MOVE_NavWalking)
		{
			FVector Frei = Vorher;
			const bool bFrei = GetWorld()->FindTeleportSpot(Kreatur, Frei, Kreatur->GetActorRotation());
			NB->SetMovementMode(MOVE_Walking);
			const FString Danach = UEnum::GetValueAsString(NB->MovementMode.GetValue());
			const FNavAgentProperties& Agent = Kreatur->GetNavAgentPropertiesRef();
			UNavigationSystemV1* NS = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
			const ANavigationData* ND = NS ? NS->GetNavDataForProps(Agent, Vorher) : nullptr;
			FNavLocation Unter;
			const bool bUnter = ND && NS->ProjectPointToNavigation(Vorher, Unter, FVector(100.f, 100.f, 300.f), ND);
			// 18.12. (B16 Ursache): "freier Platz" oben misst mit der Kollision des NavWalking, die Welt (WorldStatic) ignoriert - deshalb
			// immer "ja". Die Engine prueft beim Verlassen mit der normalen Kollision. Hier dasselbe: steckt die Kapsel im Fels?
			FString ImFels = TEXT("nein");
			if (const UCapsuleComponent* K = Kreatur->GetCapsuleComponent())
			{
				TArray<FOverlapResult> Fels;
				FCollisionQueryParams FelsAbfrage(TEXT("TDNavWalkingFels"), false, Kreatur);
				if (GetWorld()->OverlapMultiByObjectType(Fels, Vorher, FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic),
					FCollisionShape::MakeCapsule(K->GetScaledCapsuleRadius(), K->GetScaledCapsuleHalfHeight()), FelsAbfrage) && Fels.Num() > 0)
				{
					const UStaticMeshComponent* Netz = Cast<UStaticMeshComponent>(Fels[0].GetComponent());
					ImFels = FString::Printf(TEXT("JA (%s/%s)"), Fels[0].GetActor() ? *Fels[0].GetActor()->GetClass()->GetName() : TEXT("-"),
						Netz && Netz->GetStaticMesh() ? *Netz->GetStaticMesh()->GetName() : Fels[0].GetComponent() ? *Fels[0].GetComponent()->GetName() : TEXT("-"));
				}
			}
			NavDiag = FString::Printf(TEXT(" | NavWalking: freier Platz %s (%.0f cm entfernt), nach Umschalten %s, Kapsel im Fels %s, Agent Radius %.0f Hoehe %.0f, Netz %s, darunter Netz %s%s"),
				bFrei ? TEXT("ja") : TEXT("NEIN"), FVector::Dist(Frei, Vorher), *Danach, *ImFels, Agent.AgentRadius, Agent.AgentHeight,
				ND ? *ND->GetName() : TEXT("-"), bUnter ? TEXT("ja") : TEXT("NEIN"),
				bUnter ? *FString::Printf(TEXT(" (%.0f cm tiefer)"), Vorher.Z - Unter.Location.Z) : TEXT(""));
		}
		// 08.12. (K8, Z6, Lauf 20/21: je Paket ein Elite-Stinger Tempo 0 trotz Eingabe, Kapselprobe in Wegrichtung frei): gelenkt wird
		// er aber in mRichtung (Weg + Abstossung + Ausweichen, Ausweichprobe mit hoechstens 1,5 m Radius) - was liegt in dieser Richtung,
		// worauf steht er, wer steht um ihn herum?
		FString Lenkung = TEXT("-");
		if (const UCapsuleComponent* Kapsel = Kreatur->GetCapsuleComponent())
		{
			const UCharacterMovementComponent* LB = Kreatur->GetCharacterMovement();
			const FVector WegRichtung = (TDHirn::PunktAufWeg(mWeg, mFortschritt + 600.f) - Vorher).GetSafeNormal2D();
			auto Winkel = [&WegRichtung](const FVector& V)
			{
				return V.IsNearlyZero() ? 0.f : FMath::RadiansToDegrees(FMath::Atan2(FVector::CrossProduct(WegRichtung, V.GetSafeNormal2D()).Z, FVector::DotProduct(WegRichtung, V.GetSafeNormal2D())));
			};
			const float R = Kapsel->GetScaledCapsuleRadius();
			const float Halb = Kapsel->GetScaledCapsuleHalfHeight();
			FCollisionQueryParams Sonde(TEXT("TDLenkprobe"), false, Kreatur);
			FCollisionResponseParams Antwort;
			Kapsel->InitSweepCollisionParams(Sonde, Antwort);
			FHitResult Lenk;
			const FVector Dir = mRichtung.IsNearlyZero() ? WegRichtung : mRichtung.GetSafeNormal2D();
			const bool bLenk = GetWorld()->SweepSingleByChannel(Lenk, Vorher + FVector(0.f, 0.f, 2.f), Vorher + FVector(0.f, 0.f, 2.f) + Dir * 100.f, FQuat::Identity,
				Kapsel->GetCollisionObjectType(), FCollisionShape::MakeCapsule(R, Halb), Sonde, Antwort);
			const FHitResult* Grund = LB ? &LB->CurrentFloor.HitResult : nullptr;
			Lenkung = FString::Printf(TEXT("Lenkung %+.0f Grad, Ausweichen %+.0f Grad, Abstossung %.2f bei %+.0f Grad, Eingabe-Vektor %+.0f Grad, Beschleunigung %+.0f Grad, RVO %s (Radius %.0f, Gewicht %.2f) | in Lenkrichtung 1 m: %s"),
				Winkel(mRichtung), Winkel(mAusweich), mAbstoss.Size(), Winkel(mAbstoss), Winkel(Kreatur->GetLastMovementInputVector()),
				LB ? Winkel(LB->GetCurrentAcceleration()) : 0.f, LB && LB->bUseRVOAvoidance ? TEXT("an") : TEXT("aus"), LB ? LB->AvoidanceConsiderationRadius : 0.f,
				LB ? LB->AvoidanceWeight : 0.f,
				bLenk ? *FString::Printf(TEXT("blockiert nach %.2f m durch %s/%s, Normale %s, %.2f m ueber Fuss"), Lenk.Distance / 100.f,
					Lenk.GetActor() ? *Lenk.GetActor()->GetClass()->GetName() : TEXT("-"), Lenk.GetComponent() ? *Lenk.GetComponent()->GetName() : TEXT("-"),
					*Lenk.ImpactNormal.ToCompactString(), (Lenk.ImpactPoint.Z - (Vorher.Z - Halb)) / 100.f) : TEXT("frei"));
			Lenkung += FString::Printf(TEXT(" | Boden %s/%s, Normale Z %.2f, Abstand %.0f cm, Basis %s"),
				Grund && Grund->GetActor() ? *Grund->GetActor()->GetClass()->GetName() : TEXT("-"), Grund && Grund->GetComponent() ? *Grund->GetComponent()->GetName() : TEXT("-"),
				Grund ? Grund->ImpactNormal.Z : 0.f, LB ? LB->CurrentFloor.FloorDist : -1.f,
				LB && LB->GetMovementBase() && LB->GetMovementBase()->GetOwner() ? *LB->GetMovementBase()->GetOwner()->GetClass()->GetName() : TEXT("-"));
			// alle Kreaturen in Kapsel + 4 m: Klasse, Abstand der Kapselraender, Richtung zum Weg, Hoehe
			FString Nachbarn;
			int32 Zahl = 0;
			for (TActorIterator<AFGCreature> It(GetWorld()); It; ++It)
			{
				const AFGCreature* K = *It;
				const UCapsuleComponent* KK = K && K != Kreatur ? K->GetCapsuleComponent() : nullptr;
				if (!KK)
				{
					continue;
				}
				const FVector Zu = K->GetActorLocation() - Vorher;
				const float Rand = Zu.Size2D() - R - KK->GetScaledCapsuleRadius();
				if (Rand > 400.f)
				{
					continue;
				}
				if (++Zahl <= 8)
				{
					Nachbarn += FString::Printf(TEXT(" %s%s Rand %.1f m bei %+.0f Grad, Hoehe %+.1f m;"), *K->GetClass()->GetName(), K->IsAliveAndWell() ? TEXT("") : (K->GetCharacterMovement() && K->GetCharacterMovement()->bUseRVOAvoidance ? TEXT(" (tot, RVO an)") : TEXT(" (tot)")),
						Rand / 100.f, Winkel(Zu), Zu.Z / 100.f);
				}
			}
			Lenkung += FString::Printf(TEXT(" | Nachbarn %d:%s"), Zahl, Nachbarn.IsEmpty() ? TEXT(" keine") : *Nachbarn);
			// 08.12. Lauf 22: was gibt das RVO fuer volles Tempo in Lenk- und in Wegrichtung zurueck? Und haelt die eigene
			// Ausweichprobe (Laufe) die Wegrichtung fuer frei?
			if (UCharacterMovementComponent* RB = Kreatur->GetCharacterMovement(); RB && RB->bUseRVOAvoidance)
			{
				if (UAvoidanceManager* AM = GetWorld()->GetAvoidanceManager())
				{
					auto Probe = [&](const FVector& Richtung)
					{
						// wie FNavAvoidanceData::Init (nicht exportiert)
						FNavAvoidanceData Daten;
						Daten.Center = RB->GetRVOAvoidanceOrigin();
						Daten.Velocity = Richtung.GetSafeNormal2D() * RB->GetMaxSpeed();
						Daten.Radius = RB->GetRVOAvoidanceRadius() * AM->ArtificialRadiusExpansion;
						Daten.HalfHeight = RB->GetRVOAvoidanceHeight();
						Daten.Weight = FMath::Clamp(RB->AvoidanceWeight, 0.f, 1.f);
						Daten.OverrideWeightTime = 0.0;
						Daten.GroupMask = RB->GetAvoidanceGroupMask();
						Daten.GroupsToAvoid = RB->GetGroupsToAvoidMask();
						Daten.GroupsToIgnore = RB->GetGroupsToIgnoreMask();
						Daten.RemainingTimeToLive = AM->DefaultTimeToLive;
						Daten.TestRadius2D = RB->GetRVOAvoidanceConsiderationRadius();
						const FVector Ergebnis = AM->GetAvoidanceVelocityIgnoringUID(Daten, AM->DeltaTimeToPredict, RB->GetRVOAvoidanceUIDFast());
						return FString::Printf(TEXT("%.0f bei %+.0f Grad"), Ergebnis.Size2D(), Winkel(Ergebnis));
					};
					Lenkung += FString::Printf(TEXT(" | RVO-Probe Lenkrichtung %s, Wegrichtung %s"), *Probe(Dir), *Probe(WegRichtung));
				}
			}
			const float ProbeRadius = FMath::Clamp(R, 40.f, 150.f);
			FString Was;
			const bool bFrei = TDHirn::RichtungFrei(GetWorld(), Kreatur, WegRichtung, ProbeRadius, &Was);
			Lenkung += FString::Printf(TEXT(" | Ausweichprobe Wegrichtung %s"), bFrei ? TEXT("frei") : *(TEXT("BLOCKIERT durch ") + Was));
			Lenkung += FString::Printf(TEXT(", dem Boden nach %s"), TDHirn::FreiDemBodenNach(GetWorld(), Kreatur, WegRichtung, ProbeRadius) ? TEXT("frei") : TEXT("versperrt"));
			// 25.12.: was sieht die Kantenprobe, und zaehlt der Stillstand ueberhaupt?
			FString Kante;
			const bool bStufeFrei = TDHirn::StufeFrei(GetWorld(), Kreatur, WegRichtung, &Kante);
			Lenkung += FString::Printf(TEXT(" | Kantenprobe Wegrichtung %s, steht %.1f s (davon vor Kante %.1f s), %.2f m vom Haltepunkt"),
				bStufeFrei ? TEXT("frei") : *(TEXT("BLOCKIERT durch ") + Kante), mStehtZeit, mKantenZeit, FVector::Dist2D(Kreatur->GetActorLocation(), mStehtOrt) / 100.f);
			// 26.12.: Wunschrichtung/Ausweichwinkel der letzten Entscheidungen (alle 0,25 s) - pendelt er zwischen zwei Seiten?
			Lenkung += FString::Printf(TEXT(" | Reihenversatz %.1f m, %.1f m neben dem Weg, Weg genau %.1f s"), mVersatz * mVersatzSkala / 100.f,
				FVector::Dist2D(Vorher, TDHirn::PunktAufWeg(mWeg, mFortschritt)) / 100.f, mWegGenau);
			Lenkung += FString::Printf(TEXT(" | %d Seitenwechsel, Spur (Wunsch/Ausweichen):"), mSeitenWechsel);
			for (const FIntPoint& L : mLenkSpur)
			{
				Lenkung += FString::Printf(TEXT(" %d/%+d"), L.X, L.Y);
			}
		}
		const FString Zustand = Diagnose() + TEXT(" | vorn: ") + Vorn + TEXT(" | Antrieb: ") + Antrieb + TEXT(" | Kapsel: ") + Kapselprobe + TEXT(" | ") + Lenkung + NavDiag;
		// 0.78.1 (Pruefstand: versetzte Gegner fielen bis -100 km): nur auf echten Boden versetzen - von 5 m ueber dem Wegpunkt
		// nach unten suchen; ohne Boden in 20 m bleibt er stehen und wird beim naechsten Mal weiter vorn versucht
		FHitResult Boden;
		FCollisionQueryParams Abfrage(TEXT("TDVersetzen"), false, Kreatur);
		const bool bBoden = GetWorld()->LineTraceSingleByChannel(Boden, Ziel + FVector(0.f, 0.f, 500.f), Ziel - FVector(0.f, 0.f, 2000.f), ECC_WorldStatic, Abfrage);
		if (bBoden)
		{
			Ziel = Boden.ImpactPoint + FVector(0.f, 0.f, 150.f);
		}
		else
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Hirn: %s festgefahren, kein Boden am Wegpunkt %s - nicht versetzt"), *Kreatur->GetClass()->GetName(), *Ziel.ToCompactString());
			TDNetz::Melde(TDNetz::EArt::KeinBoden);
		}
		if (bBoden && Kreatur->TeleportTo(Ziel, Kreatur->GetActorRotation()))
		{
			++mVersetzt;
			TDNetz::Melde(TDNetz::EArt::Festgefahren);
			UE_LOG(LogFicsitTD, Log, TEXT("Hirn: %s festgefahren bei %s, versetzt | %s"), *Kreatur->GetClass()->GetName(), *Vorher.ToCompactString(), *Zustand);
		}
		mBester += 1000.f;
		mStill = 0.f;
		mStau = 0.f;
	}
	// 6 m voraus anpeilen: folgt den Ecken des Netz-Weges, schneidet sie aber weich an
	// 26.12. (Kletter-Pendel 10:57, Bohrung: Hog lief 8 s mit vollem Tempo vor SeaRock_03 hin und her): frei ist der geplante Weg, gesteuert
	// wurde aber auf einen Punkt neben dem Weg (Reihenversatz bis zur halben Frontbreite) und 6 m voraus. Liegt dazwischen ein Fels, lenkt
	// das Ausweichen ihn weg und der Wunsch wieder zurueck. Kommt er 2 s nicht voran, folgt er dem Weg genau: ohne Versatz, 3 m voraus,
	// bis er 3 s lang wieder vorankommt. Nicht auf Karten (dort ist der Weg die Spur).
	if (mStill >= 2.f && mAufKarte == 0 && GetRestweg() > 4000.f && TDBalance::Wert(TEXT("Gegner.WegGenau"), 1.f) > 0.f)
	{
		mWegGenau = 3.f;
	}
	mWegGenau = FMath::Max(0.f, mWegGenau - DeltaTime);
	const FVector Peilung = mWegGenau > 0.f ? TDHirn::PunktAufWeg(mWeg, mFortschritt + 300.f) : WegZiel(Kreatur, 600.f);
	const FVector Wunsch = ((Peilung - Kreatur->GetActorLocation()).GetSafeNormal2D() + Abstossung(Kreatur, DeltaTime)).GetSafeNormal2D();
	if (!Wunsch.IsNearlyZero())
	{
		Laufe(Kreatur, Wunsch, DeltaTime);
	}
}

void UTDGegnerHirn::Greife(AFGCreature* Kreatur, float DeltaTime)
{
	ATDDecoy* Koeder = mZiel.Get();
	const FVector Zu = Koeder->GetActorLocation() - Kreatur->GetActorLocation();
	// Marius 04.11.2026: Gegner muessen den Kern erreichen. Wer direkt am Kern steht (Mitte + Kern.AngriffsAbstand + eigene Reichweite),
	// greift an, auch wenn der gewaehlte Koeder hinter einer Ecke des 8-m-Sockels liegt
	const bool bAmKern = mKern.IsValid() && Koeder->GetActiveTarget() == mKern.Get()
		&& FVector::Dist2D(Kreatur->GetActorLocation(), mKern->GetActorLocation()) <= TDBalance::Wert(TEXT("Kern.AngriffsAbstand"), 10.f) * 100.f + mWerte.Reichweite;
	// 0.65 (Marius: Stau am Kern, die hinteren kommen nicht heran): wer im Gedraenge um den Kern (Kern.Gedraenge m) einige Sekunden
	// nicht naeher kommt, greift von dort an
	const bool bKernZiel = mKern.IsValid() && Koeder->GetActiveTarget() == mKern.Get();
	const bool bImGedraenge = bKernZiel
		&& FVector::Dist2D(Kreatur->GetActorLocation(), mKern->GetActorLocation()) <= TDBalance::Wert(TEXT("Kern.Gedraenge"), 20.f) * 100.f;
	const bool bGedraenge = bImGedraenge && (mGedraenge
		|| (mPhase == ETDHirnPhase::Anlauf && mAnlaufStill >= TDBalance::Wert(TEXT("Kern.GedraengeSekunden"), 3.f)));
	if (bGedraenge && !mGedraenge)
	{
		mGedraenge = true;   // bleibt, solange er im Gedraenge am Kern steht (sonst wechselt er jedes Bild zwischen Anlauf und Angriff)
		UE_LOG(LogFicsitTD, Log, TEXT("Hirn: %s greift den Kern aus dem Gedraenge an (%.1f m)"), *Kreatur->GetClass()->GetName(),
			FVector::Dist2D(Kreatur->GetActorLocation(), mKern->GetActorLocation()) / 100.f);
	}
	if (!bImGedraenge)
	{
		mGedraenge = false;
	}
	// 0.78.1: nur angreifen, wenn er auf Hoehe des Ziels steht (vorher zaehlte nur der waagerechte Abstand)
	const bool bHoehe = FMath::Abs(Zu.Z) <= TDBalance::Wert(TEXT("Gegner.AngriffHoehe"), 12.f) * 100.f;
	if ((Zu.Size2D() > mWerte.Reichweite && !bAmKern && !bGedraenge) || !bHoehe)
	{
		if (mPhase != ETDHirnPhase::Anlauf)
		{
			mAnlaufBest = Zu.Size2D();
			mAnlaufStill = 0.f;
		}
		mPhase = ETDHirnPhase::Anlauf;
		// Regel 3 auch im Anlauf: 4 s keine Annaeherung und eine Mauer in 6 m -> Mauer angreifen
		if (Zu.Size2D() < mAnlaufBest - 100.f)
		{
			mAnlaufBest = Zu.Size2D();
			mAnlaufStill = 0.f;
		}
		else if ((mAnlaufStill += DeltaTime) >= 4.f && Koeder != mBlockade.Get())
		{
			mAnlaufStill = 0.f;
			if (ATDDecoy* Mauer = KoederNahe(Kreatur->GetActorLocation(), 600.f, true))
			{
				SetzeBlockade(Kreatur, Mauer, TEXT("Anlauf blockiert"));
				mZiel = Mauer;
				return;
			}
		}
		// Zum Kern weiter dem Weg folgen (Labyrinth direkt am Kern), erst die letzten 8 m geradeaus
		FVector Richtung = Zu.GetSafeNormal2D();
		if (Koeder != mBlockade.Get() && mWegVoll && mWeg.Num() >= 2 && GetRestweg() > 800.f)
		{
			const FVector AufWeg = (WegZiel(Kreatur, 600.f) - Kreatur->GetActorLocation()).GetSafeNormal2D();
			Richtung = AufWeg.IsNearlyZero() ? Richtung : AufWeg;
		}
		Richtung = (Richtung + Abstossung(Kreatur, DeltaTime)).GetSafeNormal2D();
		Laufe(Kreatur, Richtung, DeltaTime);
		return;
	}
	mPhase = ETDHirnPhase::Angriff;
	mNachAngriff = bKernZiel;
	const FRotator Blick = FMath::RInterpTo(Kreatur->GetActorRotation(), FRotator(0.f, Zu.Rotation().Yaw, 0.f), DeltaTime, 6.f);
	Kreatur->SetActorRotation(Blick);
	if (bAngriffAus)
	{
		return;
	}
	mAngriffTakt -= DeltaTime;
	if (mAngriffTakt <= 0.f)
	{
		mAngriffTakt = mWerte.Takt;
		if (mMontage)
		{
			Kreatur->PlayAnimMontage(mMontage);
		}
		// Zielname vor dem Schaden merken: der Treffer kann die Mauer zerstoeren (Absturz in Test 0.18.1)
		AActor* ZielActor = Koeder->GetActiveTarget();
		if (ITDDamageable* Ziel = Cast<ITDDamageable>(ZielActor))
		{
			mLetztesOpfer = ZielActor->GetClass()->GetName().Replace(TEXT("Build_TD_"), TEXT("")).Replace(TEXT("_C"), TEXT(""));
			mSchaden += mWerte.Schaden;
			if (!UTDWaveSubsystem::bStressSchutz)   // Stresstest: angreifen ja, Schaden nein
			{
				// 0.83 Schildgenerator: Kuppel schluckt den Schaden an Bauten zuerst
				const float Durch = ATDShieldGenerator::Schlucke(GetWorld(), ZielActor, mWerte.Schaden);
				if (Durch > 0.f)
				{
					Ziel->ApplyTDDamage(Durch, Kreatur);
				}
				// Review 09.11.: faellt dabei der Kern, beendet StoppeLauf den Lauf und zerstoert alle Gegner - auch diesen
				if (!IsValid(Kreatur))
				{
					return;
				}
				// 0.83 Elektrozaun: wer ihn angreift, bekommt einen Schlag (Ziel kann jetzt zerstoert sein, deshalb IsValid)
				if (IsValid(ZielActor))
				{
					ATDConductorWall::Schlag(ZielActor, Kreatur);
				}
				// Forschung Stachelmauern: ein Viertel des Schadens zurueck (Mauern und Sperren)
				if (IstHindernis(ZielActor) && TDForschung::Hat(Kreatur, TEXT("Stachelmauer")))
				{
					UGameplayStatics::ApplyDamage(Kreatur, FMath::Max(TDBalance::Wert(TEXT("Forschung.Stachelmauer.Minimum"), 15.f),
						mWerte.Schaden * TDBalance::Wert(TEXT("Forschung.Stachelmauer.Anteil"), 0.25f)), nullptr, nullptr, UDamageType::StaticClass());
					RestToeten(Kreatur);
				}
			}
		}
	}
}

FVector UTDGegnerHirn::WegZiel(const AFGCreature* Kreatur, float Voraus)
{
	const FVector Punkt = TDHirn::PunktAufWeg(mWeg, mFortschritt + Voraus);
	if (FMath::IsNearlyZero(mVersatz) || mWeg.Num() < 2)
	{
		return Punkt;
	}
	// Querrichtung des Weges an dieser Stelle; Versatz schrumpft auf den letzten Wellen.BreiteKern m (Ankunft im Bogen, kein Abdraengen am Kern)
	const FVector Tangente = (TDHirn::PunktAufWeg(mWeg, mFortschritt + Voraus + 100.f) - Punkt).GetSafeNormal2D();
	const FVector Quer(-Tangente.Y, Tangente.X, 0.f);
	const float Kernnah = FMath::Clamp(GetRestweg() / (TDBalance::Wert(TEXT("Wellen.BreiteKern"), 40.f) * 100.f), 0.35f, 1.f);
	// zweimal je Sekunde pruefen, ob der versetzte Punkt auf dem Navigationsnetz liegt; sonst Versatz halbieren, sonst langsam zurueck
	FVector Ziel = Punkt + Quer * mVersatz * mVersatzSkala * Kernnah;
	if (UWorld* Welt = GetWorld(); Welt && Welt->GetTimeSeconds() >= mVersatzTakt)
	{
		mVersatzTakt = Welt->GetTimeSeconds() + 0.5f;
		const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Welt);
		FNavLocation Auf;
		if (Nav && !Nav->ProjectPointToNavigation(Ziel, Auf, FVector(150.f, 150.f, 300.f)))
		{
			mVersatzSkala = FMath::Max(0.f, mVersatzSkala * 0.5f);
		}
		else
		{
			mVersatzSkala = FMath::Min(1.f, mVersatzSkala + 0.1f);
		}
		Ziel = Punkt + Quer * mVersatz * mVersatzSkala * Kernnah;
	}
	return Ziel;
}

FVector UTDGegnerHirn::Abstossung(const AFGCreature* Kreatur, float DeltaTime)
{
	if (TDBalance::Wert(TEXT("Wellen.BreiteFront"), 0.f) <= 0.5f)
	{
		return FVector::ZeroVector;
	}
	// fuenfmal je Sekunde: von Wellengegnern im Umkreis Wellen.BreiteAbstand m wegdruecken (Gewicht 1 - d/R), Summe begrenzt
	mAbstossTakt -= DeltaTime;
	if (mAbstossTakt > 0.f)
	{
		return mAbstoss;
	}
	mAbstossTakt = 0.2f;
	mAbstoss = FVector::ZeroVector;
	const UTDWaveSubsystem* Wellen = GetWorld() ? GetWorld()->GetSubsystem<UTDWaveSubsystem>() : nullptr;
	if (!Wellen)
	{
		return mAbstoss;
	}
	const float R = TDBalance::Wert(TEXT("Wellen.BreiteAbstand"), 4.f) * 100.f;
	const FVector Ich = Kreatur->GetActorLocation();
	for (const AFGCreature* Andere : Wellen->GetLivingWaveCreatures())
	{
		if (!Andere || Andere == Kreatur)
		{
			continue;
		}
		const FVector Weg = (Ich - Andere->GetActorLocation()) * FVector(1.f, 1.f, 0.f);
		const float D = Weg.Size();
		if (D > 1.f && D < R)
		{
			mAbstoss += Weg / D * (1.f - D / R);
		}
	}
	mAbstoss = mAbstoss.GetClampedToMaxSize(1.f) * TDBalance::Wert(TEXT("Wellen.BreiteAbstandGewicht"), 0.6f);
	return mAbstoss;
}

float UTDGegnerHirn::TiefeUnterGelaende(const UWorld* World, const FVector& P)
{
	// Objektabfrage statt Kanal: sie liefert alle Treffer, auch die Landschaft unter einem Felsen
	TArray<FHitResult> Treffer;
	FCollisionQueryParams Abfrage(TEXT("TDGelaende"), false);
	World->LineTraceMultiByObjectType(Treffer, P + FVector(0.f, 0.f, 20000.f), P + FVector(0.f, 0.f, 50.f), FCollisionObjectQueryParams(ECC_WorldStatic), Abfrage);
	float Tiefe = 0.f;
	for (const FHitResult& H : Treffer)
	{
		if (H.GetActor() && H.GetActor()->GetClass()->GetName().Contains(TEXT("Landscape")))
		{
			Tiefe = FMath::Max(Tiefe, float(H.ImpactPoint.Z - P.Z));
		}
	}
	return Tiefe;
}

void UTDGegnerHirn::MerkeHub(const AFGCreature* Kreatur, float DeltaTime)
{
	// Zaehler (Ziel 0): in einem Bild um mehr als 2 m gehoben, ohne dass das Steigtempo es erklaert - die Engine schiebt ihn an einer
	// fremden Kapsel hoch oder aus einer Ueberlappung heraus. Versetzen durch den Mod zaehlt nicht.
	const FVector Ort = Kreatur->GetActorLocation();
	const UCharacterMovementComponent* B = Kreatur->GetCharacterMovement();
	const float Hub = Ort.Z - mHubOrt.Z;
	if (B && !mHubGemeldet && !mHubOrt.IsZero() && mHubVersetzt == mVersetzt + 100 * mAbgestuerzt && Hub > 200.f + FMath::Max(0.f, B->Velocity.Z) * DeltaTime * 2.f
		&& FVector::Dist2D(Ort, mHubOrt) < 1000.f)
	{
		mHubGemeldet = true;
		const AFGCreature* Naechster = nullptr;
		float Abstand = 1000.f;
		if (const UTDWaveSubsystem* Wellen = GetWorld()->GetSubsystem<UTDWaveSubsystem>())
		{
			for (const AFGCreature* Andere : Wellen->GetLivingWaveCreatures())
			{
				const float D = Andere && Andere != Kreatur ? FVector::Dist(Andere->GetActorLocation(), mHubOrt) : Abstand;
				if (D < Abstand)
				{
					Abstand = D;
					Naechster = Andere;
				}
			}
		}
		const UPrimitiveComponent* Unter = B->GetMovementBase();
		UE_LOG(LogFicsitTD, Log, TEXT("Hirn: Hub - %s in einem Bild %.1f m gehoben (Bildzeit %.0f ms, %s, Unterlage %s, naechster Gegner %s in %.1f m), %.1f s nach dem Spawn, bei %s"),
			*Kreatur->GetClass()->GetName(), Hub / 100.f, DeltaTime * 1000.f, *UEnum::GetValueAsString(B->MovementMode.GetValue()),
			Unter && Unter->GetOwner() ? *Unter->GetOwner()->GetClass()->GetName() : TEXT("nichts"), Naechster ? *Naechster->GetClass()->GetName() : TEXT("keiner"),
			Abstand / 100.f, Kreatur->GetGameTimeSinceCreation(), *Ort.ToCompactString());
	}
	mHubOrt = Ort;
	mHubVersetzt = mVersetzt + 100 * mAbgestuerzt;
}

void UTDGegnerHirn::MerkeSturz(const AFGCreature* Kreatur)
{
	const UCharacterMovementComponent* B = Kreatur->GetCharacterMovement();
	if (!B)
	{
		return;
	}
	const FVector Hier = Kreatur->GetActorLocation();
	if (B->MovementMode == MOVE_Walking)
	{
		mGehOrt = Hier;
		mGehAlter = Kreatur->GetGameTimeSinceCreation();
		mSturzGemeldet = false;
		return;
	}
	const float Abgrund = TDBalance::Wert(TEXT("Gegner.Abgrund"), 6.f) * 100.f;
	if (mSturzGemeldet || mGehAlter <= 0.f || Hier.Z > mGehOrt.Z - Abgrund)
	{
		return;
	}
	// ein Flug den Hang hinab ist kein Sturz: Boden bleibt in Reichweite. Noch nicht als gemeldet merken, der Boden kann spaeter fehlen.
	FHitResult Boden;
	FCollisionQueryParams Abfrage(TEXT("TDSturz"), false, Kreatur);
	if (GetWorld()->LineTraceSingleByChannel(Boden, Hier, Hier - FVector(0.f, 0.f, 2.f * Abgrund), ECC_WorldStatic, Abfrage))
	{
		return;
	}
	mSturzGemeldet = true;
	UE_LOG(LogFicsitTD, Log, TEXT("Sturz: %s, %.1f s nach dem Spawn, zuletzt Boden bei %s (%.1f m unter dem Gelaende), jetzt %.1f m tiefer ohne Boden | Stufe %.0f, begehbar bis %.0f Grad, Verlauf: %s"),
		*Kreatur->GetClass()->GetName(), mGehAlter, *mGehOrt.ToCompactString(), TiefeUnterGelaende(GetWorld(), mGehOrt) / 100.f, (mGehOrt.Z - Hier.Z) / 100.f,
		B->MaxStepHeight, B->GetWalkableFloorAngle(), *Verlauf());
}

void UTDGegnerHirn::Laufe(AFGCreature* Kreatur, const FVector& Wunsch, float DeltaTime)
{
	// 4x je Sekunde voraus tasten und seitlich ausweichen (Felsen fehlen im Navigationsnetz, Test 0.16.7),
	// zuerst zur zuletzt gewaehlten Seite, damit der Gegner nicht pendelt
	mAusweichZeit -= DeltaTime;
	// 25.12. (Spawn-Gelaende-Lang W26: Stinger 29 s frontal am Sockel eines Nobelisk-Werfers, Kante 1,4 m, Stufenhoehe 2 m): die Probe
	// haelt Kanten unter der Stufenhoehe fuer ersteigbar, die Engine steigt aber nicht hinauf, und genau frontal gleitet er auch nicht
	// seitlich ab. Steht er eine halbe Sekunde trotz Eingabe, zaehlt die Kante als Hindernis, bis er vorbei ist (nicht auf Karten).
	mStufenZeit = FMath::Max(0.f, mStufenZeit - DeltaTime);
	const UCharacterMovementComponent* Lauf = Kreatur->GetCharacterMovement();
	// ueber den Ort gemessen, nicht ueber das Tempo (Kante-Regression 17:32: derselbe Stinger zittert auf der Stelle, das Tempo springt)
	const FVector Ort = Kreatur->GetActorLocation();
	if (!Lauf || Lauf->MovementMode != MOVE_Walking || FVector::DistSquared2D(Ort, mStehtOrt) > FMath::Square(50.f))
	{
		mStehtOrt = Ort;
		mStehtZeit = 0.f;
		mKantenZeit = 0.f;
	}
	mStehtZeit += DeltaTime;
	if (mStehtZeit >= 0.5f && mAufKarte == 0)
	{
		const float Gestanden = mStehtZeit;
		mStehtZeit = 0.f;
		FString Was;
		const bool bKante = !TDHirn::StufeFrei(GetWorld(), Kreatur, Wunsch, &Was);
		// Zaehler (Ziel 0), auch bei abgeschalteter Probe: das Sicherheitsnetz meldet erst nach 8 s und nur ueber 40 m Restweg
		const float Vorher = mKantenZeit;
		mKantenZeit = bKante ? mKantenZeit + Gestanden : 0.f;
		if (Vorher < 3.f && mKantenZeit >= 3.f)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Hirn: Kante - %s steht seit 3 s vor %s, Rest %.0f m, bei %s"), *Kreatur->GetClass()->GetName(), *Was,
				GetRestweg() / 100.f, *Kreatur->GetActorLocation().ToCompactString());
		}
		if (bKante && mStufenZeit <= 0.f && TDBalance::Wert(TEXT("Gegner.StufeProbe"), 1.f) > 0.f)
		{
			mStufenZeit = 1.f;
			mAusweichZeit = 0.f;
			static int32 Gemeldet = 0;
			if (++Gemeldet <= 400)
			{
				UE_LOG(LogFicsitTD, Log, TEXT("Hirn: Stufe - %s steht vor einer Kante (%s) und weicht seitlich aus, bei %s"), *Kreatur->GetClass()->GetName(), *Was,
					*Kreatur->GetActorLocation().ToCompactString());
			}
		}
	}
	if (mAusweichZeit <= 0.f)
	{
		const bool bStufe = mStufenZeit > 0.f;
		auto Frei = [&](const FVector& Richtung, float R, bool bMitStufe)
		{
			const bool bFrei = TDHirn::RichtungFrei(GetWorld(), Kreatur, Richtung, R)
				|| (mAufKarte == 0 && TDBalance::Wert(TEXT("Gegner.ProbeFolgtBoden"), 1.f) > 0.f && TDHirn::FreiDemBodenNach(GetWorld(), Kreatur, Richtung, R));
			return bFrei && (!bMitStufe || TDHirn::StufeFrei(GetWorld(), Kreatur, Richtung));
		};
		mAusweichZeit = 0.25f;
		const float Radius = Kreatur->GetCapsuleComponent() ? FMath::Clamp(Kreatur->GetCapsuleComponent()->GetScaledCapsuleRadius(), 40.f, 150.f) : 60.f;
		mAusweich = Wunsch;
		int32 Gewaehlt = 0;
		// 26.12. (Kante-Vergleich 08:35, Bohrung: Hog lief 8 s mit vollem Tempo vor einer Klippe hin und her): die Seite wurde alle 0,25 s neu
		// gewaehlt, der kleinste freie Winkel lag mal links, mal rechts. Solange er demselben Hindernis ausweicht (zuletzt vor 2 s versperrt),
		// bleibt er auf seiner Seite; erst wenn dort nichts frei ist oder er 4 s nicht vorankam, nimmt er einmal die andere. Nicht auf Karten.
		mSeiteHalten = FMath::Max(0.f, mSeiteHalten - 0.25f);
		if (mSeiteHalten <= 0.f)
		{
			mSeitenWechsel = 0;
			mSeiteGewendet = false;
		}
		const bool bHalten = mSeiteHalten > 0.f && mAufKarte == 0 && TDBalance::Wert(TEXT("Gegner.SeiteHalten"), 1.f) > 0.f;
		if (!Frei(Wunsch, Radius, bStufe))
		{
			if (bHalten && !mSeiteGewendet && mStill >= 4.f)
			{
				mSeiteGewendet = true;
				mSeite = -mSeite;
			}
			const float SeiteVorher = mSeite;
			const bool bLaufend = mSeiteHalten > 0.f;
			if (bStufe)
			{
				mStufenZeit = 1.f;   // noch nicht vorbei
			}
			auto Pruefe = [&](float Winkel, float S, bool bMitStufe)
			{
				const FVector Probe = Wunsch.RotateAngleAxis(Winkel * S, FVector::UpVector);
				if (!Frei(Probe, Radius, bMitStufe))
				{
					return false;
				}
				mAusweich = Probe;
				mSeite = S;
				Gewaehlt = FMath::RoundToInt(Winkel * S);
				return true;
			};
			auto Suche = [&](bool bMitStufe)
			{
				if (bHalten)
				{
					for (const float S : { SeiteVorher, -SeiteVorher })
					{
						for (const float Winkel : { 30.f, 60.f, 90.f, 120.f })
						{
							if (Pruefe(Winkel, S, bMitStufe))
							{
								return true;
							}
						}
					}
					return false;
				}
				for (const float Winkel : { 30.f, 60.f, 90.f, 120.f })
				{
					for (const float S : { mSeite, -mSeite })
					{
						if (Pruefe(Winkel, S, bMitStufe))
						{
							return true;
						}
					}
				}
				return false;
			};
			// 26.12. (Kante-Vergleich 06:34, Bohrung: Hog stand 7 s mit "Ausweichen +0 Grad" unter einer Klippe): besteht keine Richtung beide
			// Proben, gilt die alte Probe allein - mit Kantenprobe darf er nie schlechter ausweichen als ohne
			if (!Suche(bStufe) && bStufe)
			{
				Suche(false);
			}
			mSeiteHalten = 2.f;
			// Zaehler (Ziel 0), auch bei abgeschaltetem Halten
			// nur im Marsch wie das Sicherheitsnetz (ueber 40 m Restweg): im Gedraenge am Kern weicht er Tuermen und Nachbarn aus
			if (bLaufend && mSeite != SeiteVorher && ++mSeitenWechsel == 4 && mAufKarte == 0 && GetRestweg() > 4000.f)
			{
				UE_LOG(LogFicsitTD, Log, TEXT("Hirn: Pendeln - %s wechselt zum 4. Mal die Ausweichseite, Rest %.0f m, bei %s"), *Kreatur->GetClass()->GetName(),
					GetRestweg() / 100.f, *Ort.ToCompactString());
			}
		}
		if (mLenkSpur.Num() >= 32)
		{
			mLenkSpur.RemoveAt(0, 1, EAllowShrinking::No);
		}
		mLenkSpur.Add(FIntPoint(FMath::RoundToInt(Wunsch.Rotation().Yaw), Gewaehlt));
	}
	const FVector Ziel = mAusweich.IsNearlyZero() ? Wunsch : mAusweich;
	// Richtung weich nachfuehren (etwa 0,2 s), damit Ausweichen und Wegecken keine Zuckungen erzeugen
	mRichtung = mRichtung.IsNearlyZero() ? Ziel : (mRichtung + (Ziel - mRichtung) * FMath::Min(1.f, DeltaTime * 5.f)).GetSafeNormal2D();
	if (AController* Steuerung = Kreatur->GetController())
	{
		if (Steuerung->IsMoveInputIgnored())
		{
			Steuerung->ResetIgnoreMoveInput();
		}
	}
	Kreatur->AddMovementInput(mRichtung.IsNearlyZero() ? Ziel : mRichtung, 1.f);
}

FString UTDGegnerHirn::Diagnose() const
{
	const AFGCreature* Kreatur = Cast<AFGCreature>(GetOwner());
	const UCharacterMovementComponent* Bewegung = Kreatur ? Kreatur->GetCharacterMovement() : nullptr;
	static const TCHAR* Phasen[] = { TEXT("Marsch"), TEXT("Anlauf"), TEXT("Angriff"), TEXT("tot") };
	const float ZielAbstand = mZiel.IsValid() && Kreatur ? FVector::Dist2D(mZiel->GetActorLocation(), Kreatur->GetActorLocation()) / 100.f : -1.f;
	return FString::Printf(TEXT("%s, Weg %s, Rest %.0f m, Tempo %.0f/%.0f, %s, aktiv %s, gesehen vor %.0f s, versetzt %d, Ziel %s in %.0f m, Schaden %.0f an %s, Stau %.0f s, hinter Vordermann %.0f s, Ausweichen %s"),
		Phasen[static_cast<int32>(mPhase)], mWegVoll ? TEXT("frei") : TEXT("VERSPERRT"), GetRestweg() / 100.f,
		Bewegung ? Bewegung->Velocity.Size2D() : 0.f, Bewegung ? Bewegung->GetMaxSpeed() : 0.f,
		Bewegung ? *UEnum::GetValueAsString(Bewegung->MovementMode.GetValue()) : TEXT("?"),
		Kreatur && Kreatur->GetIsEnabled() ? TEXT("ja") : TEXT("NEIN"),
		Kreatur && GetWorld() ? GetWorld()->GetTimeSeconds() - Kreatur->GetLastRenderTime() : 0.f,
		mVersetzt + 100 * mAbgestuerzt, mZiel.IsValid() && mZiel->GetActiveTarget() ? *mZiel->GetActiveTarget()->GetName() : TEXT("-"), ZielAbstand,
		mSchaden, mLetztesOpfer.IsEmpty() ? TEXT("-") : *mLetztesOpfer, mStau, mVordermannSumme, Bewegung && Bewegung->bUseRVOAvoidance ? TEXT("an") : TEXT("aus"));
}

float UTDGegnerHirn::BremsFaktor() const
{
	if (!GetWorld())
	{
		return 1.f;
	}
	const double Jetzt = GetWorld()->GetTimeSeconds();
	float Staerkste = 1.f;
	for (int32 i = 0; i < BremsPlaetze; ++i)
	{
		if (Jetzt < mBremseBis[i])
		{
			Staerkste = FMath::Min(Staerkste, mBremseFaktor[i]);
		}
	}
	return Staerkste;
}

void UTDGegnerHirn::Bremse(AFGCreature* Kreatur, float Faktor, float Dauer)
{
	if (!Kreatur || !GetWorld())
	{
		return;
	}
	const double Jetzt = GetWorld()->GetTimeSeconds();
	const float Vorher = BremsFaktor();
	Faktor = FMath::Clamp(Faktor, 0.05f, 1.f);
	const double Bis = Jetzt + Dauer;
	// Gleich starke Bremse verlaengert ihren Platz, sonst freier Platz, sonst die schwaechste ersetzen (wenn die neue staerker ist)
	int32 Platz = INDEX_NONE;
	for (int32 i = 0; i < BremsPlaetze && Platz == INDEX_NONE; ++i)
	{
		if (Jetzt < mBremseBis[i] && FMath::IsNearlyEqual(mBremseFaktor[i], Faktor, 0.01f))
		{
			Platz = i;
		}
	}
	for (int32 i = 0; i < BremsPlaetze && Platz == INDEX_NONE; ++i)
	{
		if (Jetzt >= mBremseBis[i])
		{
			Platz = i;
		}
	}
	if (Platz == INDEX_NONE)
	{
		int32 Schwaechste = 0;
		for (int32 i = 1; i < BremsPlaetze; ++i)
		{
			if (mBremseFaktor[i] > mBremseFaktor[Schwaechste])
			{
				Schwaechste = i;
			}
		}
		if (Faktor < mBremseFaktor[Schwaechste])
		{
			Platz = Schwaechste;
		}
	}
	if (Platz != INDEX_NONE)
	{
		const bool bVerlaengern = Jetzt < mBremseBis[Platz] && FMath::IsNearlyEqual(mBremseFaktor[Platz], Faktor, 0.01f);
		mBremseFaktor[Platz] = Faktor;
		mBremseBis[Platz] = bVerlaengern ? FMath::Max(mBremseBis[Platz], Bis) : Bis;
	}
	const float Nachher = BremsFaktor();
	if (UCharacterMovementComponent* Bewegung = Kreatur->GetCharacterMovement())
	{
		if (!FMath::IsNearlyEqual(Vorher, Nachher) && mLaufTempo > 0.f)
		{
			Bewegung->MaxWalkSpeed = mLaufTempo * TempoFaktor * Nachher;
		}
	}
	// Die Pflege muss wach sein, wenn die kuerzeste Bremse endet, damit die naechste (oder volles Tempo) sofort greift
	for (int32 i = 0; i < BremsPlaetze; ++i)
	{
		if (Jetzt < mBremseBis[i])
		{
			mPflege = FMath::Min(mPflege, float(mBremseBis[i] - Jetzt) + 0.05f);
		}
	}
}
