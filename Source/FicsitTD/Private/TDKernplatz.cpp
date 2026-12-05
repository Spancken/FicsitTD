#include "TDKernplatz.h"
#include "Components/BoxComponent.h"
#include "NavAreas/NavArea_Null.h"
#include "TDProfil.h"
#include "TDSpielstand.h"
#include "TDAutotest.h"
#include "TDKernTerminal.h"
#include "TDAda.h"
#include "FicsitTDModule.h"
#include "TDDefenseCore.h"
#include "TDWaveSubsystem.h"
#include "TDBalance.h"
#include "TDSprache.h"
#include "TDChat.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "FGChatManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Resources/FGResourceNode.h"
#include "Resources/FGItemDescriptor.h"
#include "Creature/FGCreatureSpawner.h"
#include "FGWaterVolume.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Variant.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "NavigationSystem.h"
#include "Engine/TargetPoint.h"
#include "Algo/Reverse.h"
#include "FGCharacterBase.h"
#include "FGHealthComponent.h"
#include "FGBuildableSubsystem.h"
#include "FGLightweightBuildableSubsystem.h"
#include "FGFactoryColoringTypes.h"
#include "Buildables/FGBuildable.h"
#include "FGRecipe.h"
#include "InstanceData.h"
#include "TDEinsatz.h"
#include "TDGameInstanceModule.h"
#include "TDZustand.h"
#include "TDGegnerHirn.h"
#include "TDKarten.h"
#include "TDKartenProbe.h"
#include "AI/Navigation/NavigationTypes.h"
#include "FGHUD.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "AkInitBank.h"
#include "Wwise/API/WwiseSoundEngineAPI.h"
#include "AkAudioEvent.h"
#include "Containers/Ticker.h"
#include "Wwise/CookedData/WwiseInitBankCookedData.h"
#include "Internationalization/Internationalization.h"
#include "Internationalization/Culture.h"
#include "UI/FGGameUI.h"
#include "Narrative/FGMessage.h"
#include "SessionSettings/SessionSettingsManager.h"
#include "GameFramework/PlayerController.h"
#include "Engine/StaticMesh.h"
#include "PhysicsEngine/BodySetup.h"
#include "FGFoliageRemovalSubsystem.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "AbstractInstanceManager.h"
#include "NavigationOctree.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonWriter.h"
#include "Serialization/JsonSerializer.h"

// Kandidaten je Biom (Konzept-Kernplaetze.md, Abschnitt 2): Eisen, Kupfer, Kalk in 400 m, Kohle in 800 m, mindestens 60 m bis zum naechsten Knoten
static const TArray<FTDPlatzKandidat> TDKandidaten = {
	{ TEXT("G1"), TEXT("Grasfelder"),      -70000.f,  240000.f, -3578.f, 0 },
	{ TEXT("G2"), TEXT("Grasfelder"),      -65000.f,  185000.f, -1877.f, 0 },
	{ TEXT("G3"), TEXT("Grasfelder"),      -75000.f,  290000.f, -3933.f, 0 },
	{ TEXT("F1"), TEXT("Felsenwueste"),   -185000.f,  -35000.f,   281.f, 1 },
	{ TEXT("F2"), TEXT("Felsenwueste"),   -175000.f,   -5000.f,  6395.f, 1 },
	{ TEXT("F3"), TEXT("Felsenwueste"),   -270000.f,  -90000.f,   972.f, 1 },
	{ TEXT("N1"), TEXT("Noerdlicher Wald"), 75000.f,  -90000.f, 10570.f, 2 },
	{ TEXT("N2"), TEXT("Noerdlicher Wald"), 80000.f,  -55000.f, 10715.f, 2 },
	{ TEXT("N3"), TEXT("Noerdlicher Wald"), 50000.f,  -60000.f, 10297.f, 2 },
	{ TEXT("D1"), TEXT("Duenenwueste"),    240000.f, -195000.f,  2680.f, 3 },
	{ TEXT("D2"), TEXT("Duenenwueste"),    235000.f, -230000.f,  2626.f, 3 },
	{ TEXT("D3"), TEXT("Duenenwueste"),    255000.f, -255000.f,  2089.f, 3 },
};
static const TCHAR* TDStufenNamen[] = { TEXT("Erkundung"), TEXT("Normal"), TEXT("Hart"), TEXT("Albtraum") };
/** 0.85 (L1): Stufe und Biom fuer Spielermeldungen in der Spielsprache (die deutschen Namen oben bleiben fuer Scan, Log und Dateien) */
static FString TDStufeAnzeige(int32 Stufe)
{
	switch (FMath::Clamp(Stufe, 0, 3))
	{
	case 0: return TDT(TEXT("Erkundung"), TEXT("Exploration"));
	case 1: return TDT(TEXT("Normal"), TEXT("Normal"));
	case 2: return TDT(TEXT("Hart"), TEXT("Hard"));
	default: return TDT(TEXT("Albtraum"), TEXT("Nightmare"));
	}
}
static FString TDBiomAnzeige(int32 Stufe)
{
	switch (FMath::Clamp(Stufe, 0, 3))
	{
	case 0: return TDT(TEXT("Grasfelder"), TEXT("Grass Fields"));
	case 1: return TDT(TEXT("Felsenwüste"), TEXT("Rocky Desert"));
	case 2: return TDT(TEXT("Nördlicher Wald"), TEXT("Northern Forest"));
	default: return TDT(TEXT("Dünenwüste"), TEXT("Dune Desert"));
	}
}
/** Plattform 6 x 6 Fundamente zu 8 m: Raster 7 x 7 Messpunkte im Abstand von 8 m */
static constexpr int32 TDPlatzHalbe = 3;
static constexpr float TDPlatzRaster = 800.f;
/** Weltrand-Pruefung, unten beim Scan definiert */
bool TDInnerhalbWeltrand(const FVector2D& P, float Abstand);

UTDKernplatz* UTDKernplatz::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UTDKernplatz>() : nullptr;
}

const TArray<FTDPlatzKandidat>& UTDKernplatz::Kandidaten()
{
	return TDKandidaten;
}

const FTDPlatzKandidat* UTDKernplatz::Finde(const FString& Id)
{
	return TDKandidaten.FindByPredicate([&Id](const FTDPlatzKandidat& K) { return Id.Equals(K.Id, ESearchCase::IgnoreCase); });
}

int32 UTDKernplatz::BiomAus(const FString& Eingabe, FString& OutName)
{
	const FString E = Eingabe.ToLower();
	if (E.StartsWith(TEXT("gras")))                                   { OutName = TEXT("Grasfelder"); return 0; }
	if (E.StartsWith(TEXT("fels")))                                   { OutName = TEXT("Felsenwueste"); return 1; }
	if (E.Contains(TEXT("wald")) || E.StartsWith(TEXT("nord")) || E.StartsWith(TEXT("nörd"))) { OutName = TEXT("Noerdlicher Wald"); return 2; }
	if (E.StartsWith(TEXT("duen")) || E.StartsWith(TEXT("dün")))      { OutName = TEXT("Duenenwueste"); return 3; }
	OutName = FString();
	return -1;
}

FString UTDKernplatz::AuswahlDatei()
{
	return FPaths::ProjectSavedDir() / TEXT("FicsitTD/Kernplaetze-Auswahl.json");
}

void UTDKernplatz::Melde(const FString& Text) const
{
	Melde(FTDZwei(Text));
}

void UTDKernplatz::Melde(const FTDZwei& Text) const
{
	UE_LOG(LogFicsitTD, Log, TEXT("Kernplatz: %s"), *Text.Hier());
	TDChat::AnAlle(this, Text, FTDZwei(TEXT("Kernplatz"), TEXT("Core site")), FLinearColor(1.f, 0.55f, 0.1f));
}

FString UTDKernplatz::Pruefe(const FString& Id, APawn* Spieler, const FString& Biom)
{
	if (!Spieler)
	{
		return TEXT("Nur als Spieler.");
	}
	GetWorld()->GetTimerManager().ClearTimer(mTimer);
	mSpieler = Spieler;
	if (Id.IsEmpty() || Id.Equals(TEXT("hier"), ESearchCase::IgnoreCase))
	{
		mId = TEXT("hier");
		FString Name;
		const int32 Stufe = BiomAus(Biom, Name);
		mBiom = Stufe >= 0 ? Name : FString(TEXT("-"));
		mStufe = Stufe >= 0 ? Stufe : 1;
		mZiel = Spieler->GetActorLocation();
		mVersuche = 0;
		mHatErgebnis = false;
		SucheBoden();
		return FString::Printf(TEXT("Pruefe den Platz hier (%s), %s, Stufe %s. Du stehst auf der Mitte (dort kaeme der Kern hin) - bitte nicht weglaufen, bis das Ergebnis da ist."),
			*mZiel.ToCompactString(), *mBiom, TDStufenNamen[mStufe]);
	}
	if ((Id.StartsWith(TEXT("S")) || Id.StartsWith(TEXT("s"))) && Id.Len() <= 3 && FCString::IsNumeric(*Id.Mid(1)))
	{
		const int32 Nr = FCString::Atoi(*Id.Mid(1)) - 1;
		if (!mScanTreffer.IsValidIndex(Nr))
		{
			return FString::Printf(TEXT("Kein Scan-Treffer %s (letzter Scan hatte %d)."), *Id, mScanTreffer.Num());
		}
		if (!mHatRueckweg)
		{
			mHatRueckweg = true;
			mRueckweg = Spieler->GetActorLocation();
		}
		mId = Id.ToUpper();
		mBiom = mScanBiom;
		mStufe = mScanStufe;
		mZiel = mScanTreffer[Nr].Ort;
		mVersuche = 0;
		mHatErgebnis = false;
		Spieler->TeleportTo(mZiel + FVector(0.f, 0.f, 5000.f), Spieler->GetActorRotation(), false, true);
		if (ACharacter* Figur = Cast<ACharacter>(Spieler))
		{
			Figur->GetCharacterMovement()->StopMovementImmediately();
			Figur->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
		}
		GetWorld()->GetTimerManager().SetTimer(mTimer, this, &UTDKernplatz::SucheBoden, 1.f, true, 1.f);
		return FString::Printf(TEXT("Fliege zu Scan-Treffer %s (%s) ..."), *mId, *mBiom);
	}
	const FTDPlatzKandidat* K = Finde(Id);
	if (!K)
	{
		TArray<FString> Ids;
		for (const FTDPlatzKandidat& C : TDKandidaten)
		{
			Ids.Add(FString::Printf(TEXT("%s (%s)"), C.Id, C.Biom));
		}
		return TEXT("Unbekannter Platz. Kandidaten: ") + FString::Join(Ids, TEXT(", ")) + TEXT(" oder hier");
	}
	if (!mHatRueckweg)
	{
		mHatRueckweg = true;
		mRueckweg = Spieler->GetActorLocation();
	}
	if (!TDInnerhalbWeltrand(FVector2D(K->X, K->Y), 0.f))
	{
		return FString::Printf(TEXT("%s liegt ausserhalb der Spielwelt."), K->Id);
	}
	mId = K->Id;
	mBiom = K->Biom;
	mStufe = K->Stufe;
	mZiel = FVector(K->X, K->Y, K->ZHinweis);
	mVersuche = 0;
	mHatErgebnis = false;
	// hoch ueber den Platz und schweben, bis das Gelaende geladen ist (World Partition)
	Spieler->TeleportTo(mZiel + FVector(0.f, 0.f, 5000.f), Spieler->GetActorRotation(), false, true);
	if (ACharacter* Figur = Cast<ACharacter>(Spieler))
	{
		Figur->GetCharacterMovement()->StopMovementImmediately();
		Figur->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
	}
	GetWorld()->GetTimerManager().SetTimer(mTimer, this, &UTDKernplatz::SucheBoden, 1.f, true, 1.f);
	return FString::Printf(TEXT("Fliege zu %s (%s, Stufe %s) - warte auf das Gelaende ..."), K->Id, K->Biom, TDStufenNamen[K->Stufe]);
}

FString UTDKernplatz::Zurueck(APawn* Spieler)
{
	if (!Spieler || !mHatRueckweg)
	{
		return TEXT("Kein Rueckweg gemerkt.");
	}
	GetWorld()->GetTimerManager().ClearTimer(mTimer);
	Spieler->TeleportTo(mRueckweg + FVector(0.f, 0.f, 200.f), Spieler->GetActorRotation(), false, true);
	if (ACharacter* Figur = Cast<ACharacter>(Spieler))
	{
		Figur->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
	mHatRueckweg = false;
	return TEXT("Zurueck am Ausgangsort.");
}

bool UTDKernplatz::Boden(float X, float Y, float ZMitte, FVector& Out, bool& bHindernis, FString& Hindernis) const
{
	bHindernis = false;
	TArray<FHitResult> Treffer;
	FCollisionQueryParams Params(TEXT("TDKernplatz"), true);
	if (mSpieler.IsValid())
	{
		Params.AddIgnoredActor(mSpieler.Get());
	}
	FCollisionObjectQueryParams Arten;
	Arten.AddObjectTypesToQuery(ECC_WorldStatic);
	Arten.AddObjectTypesToQuery(ECC_WorldDynamic);
	GetWorld()->LineTraceMultiByObjectType(Treffer, FVector(X, Y, ZMitte + 60000.f), FVector(X, Y, ZMitte - 60000.f), Arten, Params);
	// Test 0.67.0: in der Duenenwueste ist der Boden kein Landschafts-Objekt -> alle 49 Punkte als Hindernis.
	// Boden = Landschaft, sonst die tiefste ebene Flaeche, die kein Bewuchs ist
	const FHitResult* Grund = nullptr;
	for (const FHitResult& T : Treffer)
	{
		const UPrimitiveComponent* C = T.GetComponent();
		if (C && C->GetClass()->GetName().Contains(TEXT("Landscape")))
		{
			Grund = &T;
			break;
		}
	}
	auto IstBewuchs = [](const FHitResult& T)
	{
		const UPrimitiveComponent* C = T.GetComponent();
		const AActor* A = C ? C->GetOwner() : nullptr;
		const FString Wer = A ? A->GetClass()->GetName() : FString();
		const FString Was = C ? C->GetClass()->GetName() : FString();
		return Wer.Contains(TEXT("Foliage")) || Was.Contains(TEXT("Foliage")) || Was.Contains(TEXT("HierarchicalInstanced"));
	};
	if (!Grund)
	{
		for (int32 i = Treffer.Num() - 1; i >= 0; --i)
		{
			if (Treffer[i].ImpactNormal.Z > 0.7f && !IstBewuchs(Treffer[i]))
			{
				Grund = &Treffer[i];
				break;
			}
		}
	}
	if (!Grund)
	{
		return false;
	}
	Out = Grund->ImpactPoint;
	for (const FHitResult& T : Treffer)
	{
		if (&T == Grund)
		{
			break;
		}
		// darueber und mehr als 1,5 m hoch: Baum, Fels, Gebaeude
		if (T.ImpactPoint.Z > Out.Z + 150.f)
		{
			bHindernis = true;
			const UPrimitiveComponent* C = T.GetComponent();
			const UObject* Wer = C && C->GetOwner() ? static_cast<const UObject*>(C->GetOwner()) : static_cast<const UObject*>(C);
			Hindernis = Wer ? Wer->GetClass()->GetName() : TEXT("?");
			break;
		}
	}
	return true;
}

void UTDKernplatz::SetzeInvoker(const FVector& Ort)
{
	EntferneInvoker();
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!Nav || !Nav->IsActiveTilesGenerationEnabled())
	{
		return;
	}
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ATargetPoint* Punkt = GetWorld()->SpawnActor<ATargetPoint>(ATargetPoint::StaticClass(), Ort, FRotator::ZeroRotator, P);
	if (Punkt)
	{
		Nav->RegisterNavigationInvoker(Punkt, 32000.f, 36000.f);
		mInvoker = Punkt;
	}
}

void UTDKernplatz::EntferneInvoker()
{
	if (AActor* Punkt = mInvoker.Get())
	{
		if (UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
		{
			Nav->UnregisterNavigationInvoker(Punkt);
		}
		Punkt->Destroy();
	}
	mInvoker.Reset();
}

void UTDKernplatz::Schuetze(bool bAn)
{
	APawn* Spieler = mSpieler.Get();
	if (!Spieler)
	{
		return;
	}
	Spieler->SetCanBeDamaged(!bAn);
	if (bAn)
	{
		if (const AFGCharacterBase* Figur = Cast<AFGCharacterBase>(Spieler))
		{
			if (UFGHealthComponent* Leben = Figur->GetHealthComponent())
			{
				if (!Leben->IsDead() && Leben->GetCurrentHealth() < Leben->GetMaxHealth())
				{
					Leben->ResetHealth();
				}
			}
		}
	}
}

int32 UTDKernplatz::NetzPunkte() const
{
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!Nav)
	{
		return 0;
	}
	int32 Auf = 0;
	for (int32 r = 0; r < 16; ++r)
	{
		const FVector P = mBodenMitte + FRotator(0.f, 22.5f * r, 0.f).Vector() * 25000.f;
		FNavLocation Ort;
		Auf += Nav->ProjectPointToNavigation(P, Ort, FVector(800.f, 800.f, 6000.f)) ? 1 : 0;
	}
	return Auf;
}

void UTDKernplatz::WarteAufNetz()
{
	// Test 0.67.0: nach 5 s lag in 150-300 m fast nie Navigationsnetz ("ohne Netz") -> warten, bis es sich nicht mehr aendert (hoechstens 60 s)
	Schuetze(true);
	const int32 Auf = NetzPunkte();
	++mNetzVersuche;
	mNetzGleich = Auf == mNetzLetzte ? mNetzGleich + 1 : 0;
	mNetzLetzte = Auf;
	if (Auf >= 14 || (mNetzVersuche >= 5 && Auf > 0 && mNetzGleich >= 5) || mNetzVersuche >= 45)
	{
		GetWorld()->GetTimerManager().ClearTimer(mTimer);
		UE_LOG(LogFicsitTD, Log, TEXT("Kernplatz: Netz nach %d s an %d von 16 Punkten in 250 m"), mNetzVersuche * 2, Auf);
		Auswerten();
	}
}

void UTDKernplatz::SucheBoden()
{
	APawn* Spieler = mSpieler.Get();
	if (!Spieler)
	{
		GetWorld()->GetTimerManager().ClearTimer(mTimer);
		return;
	}
	Schuetze(true);
	if (mBauen && mVersuche == 0)
	{
		Fortschritt(1);
	}
	FVector Grund;
	bool bHindernis = false;
	FString Was;
	const bool bGefunden = Boden(mZiel.X, mZiel.Y, mZiel.Z, Grund, bHindernis, Was);
	++mVersuche;
	if (!bGefunden && mVersuche < 30)
	{
		if (mId != TEXT("hier"))
		{
			Spieler->TeleportTo(mZiel + FVector(0.f, 0.f, 5000.f), Spieler->GetActorRotation(), false, true);
		}
		return;
	}
	GetWorld()->GetTimerManager().ClearTimer(mTimer);
	if (!bGefunden)
	{
		Melde(TD_ZWEI(TDF(TEXT("%s: nach 30 s kein Boden gefunden - Gelände nicht geladen oder Platz über Wasser."),
			TEXT("%s: no ground found after 30 s - terrain not loaded or site over water."), *mId)));
		if (mScanLaeuft && mScanPhase == 2)
		{
			GetWorld()->GetTimerManager().SetTimer(mScanTimer, this, &UTDKernplatz::ScanNaechstePruefung, 1.f, false);
			return;
		}
		if (ACharacter* Figur = Cast<ACharacter>(Spieler))
		{
			Figur->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		}
		// 0.9.6 (Gesamtreview 12.11.: danach blieb der Spieler unverwundbar und ohne Kern): Schutz aus und beim automatischen
		// Start bis zu 3-mal einen anderen Platz versuchen (PruefeTDStart waehlt zufaellig neu)
		Schuetze(false);
		if (mBauen)
		{
			mBauen = false;
			if (++mStartVersuche < 3)
			{
				Melde(TD_ZWEI(TDF(TEXT("Versuche einen anderen Kernplatz (%d. Versuch) ..."), TEXT("Trying another core site (attempt %d) ..."), mStartVersuche + 1)));
				mStehtSeit = 0;
				GetWorld()->GetTimerManager().SetTimer(mStartTimer, this, &UTDKernplatz::PruefeTDStart, 2.f, true, 2.f);
			}
			else
			{
				Melde(TD_ZWEI(TDT(TEXT("Kein Kernplatz baubar. Mit /td platz bauen <grasfelder|felsenwueste|wald|duenen> kannst du es selbst versuchen."),
					TEXT("No core site could be built. Try it yourself with /td platz bauen <grasfelder|felsenwueste|wald|duenen>."))));
			}
		}
		return;
	}
	mBodenMitte = Grund;
	if (mBauen && !mKarte.IsEmpty())
	{
		// 05.12. (K5): die Karte ist 100-160 m breit - etwas laenger warten, bis das Gelaende ringsum geladen ist (Probe: 15 s nach dem Anflug)
		const float Warte = TDBalance::Wert(TEXT("Karte.BauWarte"), 8.f);
		Melde(TD_ZWEI(TDF(TEXT("%s: Boden gefunden, baue in %.0f s ..."), TEXT("%s: ground found, building in %.0f s ..."), *mId, Warte)));
		Fortschritt(2);
		GetWorld()->GetTimerManager().SetTimer(mTimer, this, &UTDKernplatz::BaueKarteJetzt, Warte, false);
		return;
	}
	if (mBauen)
	{
		Melde(TD_ZWEI(TDF(TEXT("%s: Boden gefunden, baue in 2 s ..."), TEXT("%s: ground found, building in 2 s ..."), *mId)));
		Fortschritt(2);
		GetWorld()->GetTimerManager().SetTimer(mTimer, this, &UTDKernplatz::BaueJetzt, 2.f, false);
		return;
	}
	if (mId != TEXT("hier"))
	{
		// neben die Mitte stellen (die Mitte bleibt fuer den Kern frei), Blick zur Mitte
		Spieler->TeleportTo(Grund + FVector(-1500.f, 0.f, 250.f), FRotator::ZeroRotator, false, true);
		if (ACharacter* Figur = Cast<ACharacter>(Spieler))
		{
			Figur->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		}
	}
	Melde(FString::Printf(TEXT("%s: Boden bei %.0f m Hoehe gefunden, erzeuge das Navigationsnetz bis 320 m und warte darauf (bis 90 s) ..."), *mId, Grund.Z / 100.f));
	// Test 0.67.1: Netz nur um den Spieler (100 m 8/8, 250 m 0/8) -> eigener Invoker wie am Kern
	SetzeInvoker(Grund + FVector(0.f, 0.f, 100.f));
	mNetzVersuche = 0;
	mNetzLetzte = -1;
	mNetzGleich = 0;
	GetWorld()->GetTimerManager().SetTimer(mTimer, this, &UTDKernplatz::WarteAufNetz, 2.f, true, 2.f);
}

void UTDKernplatz::Auswerten()
{
	UWorld* World = GetWorld();
	// 1) Gelaende: 7 x 7 Punkte im Raster der Fundamente
	float ZMin = TNumericLimits<float>::Max(), ZMax = -TNumericLimits<float>::Max();
	int32 Punkte = 0, OhneBoden = 0, Hindernisse = 0;
	TMap<FString, int32> Arten;
	for (int32 ix = -TDPlatzHalbe; ix <= TDPlatzHalbe; ++ix)
	{
		for (int32 iy = -TDPlatzHalbe; iy <= TDPlatzHalbe; ++iy)
		{
			FVector P;
			bool bHindernis = false;
			FString Was;
			if (!Boden(mBodenMitte.X + ix * TDPlatzRaster, mBodenMitte.Y + iy * TDPlatzRaster, mBodenMitte.Z, P, bHindernis, Was))
			{
				++OhneBoden;
				continue;
			}
			++Punkte;
			ZMin = FMath::Min(ZMin, P.Z);
			ZMax = FMath::Max(ZMax, P.Z);
			if (bHindernis && !Was.Contains(TEXT("Character")))
			{
				++Hindernisse;
				Arten.FindOrAdd(Was.Replace(TEXT("_C"), TEXT("")))++;
			}
		}
	}
	const float Hub = Punkte > 0 ? (ZMax - ZMin) / 100.f : 0.f;
	TArray<FString> ArtText;
	for (const TPair<FString, int32>& A : Arten)
	{
		ArtText.Add(FString::Printf(TEXT("%s %d"), *A.Key, A.Value));
	}

	// 2) Fronten in der Stufe des Bioms (die Fronten des laufenden Einsatzes bleiben unveraendert)
	TArray<FString> FrontText;
	TArray<TArray<FVector>> Wege;
	int32 Gueltig = 0;
	float WegMin = 0.f, WegMax = 0.f;
	if (UTDWaveSubsystem* Waves = World->GetSubsystem<UTDWaveSubsystem>())
	{
		const TArray<FTDFront> Fronten = Waves->PruefeFrontenAn(mBodenMitte + FVector(0.f, 0.f, 100.f), mStufe, Gueltig);
		static const TCHAR* Richtungen[] = { TEXT("N"), TEXT("NNO"), TEXT("NO"), TEXT("ONO"), TEXT("O"), TEXT("OSO"), TEXT("SO"), TEXT("SSO"),
			TEXT("S"), TEXT("SSW"), TEXT("SW"), TEXT("WSW"), TEXT("W"), TEXT("WNW"), TEXT("NW"), TEXT("NNW") };
		for (const FTDFront& F : Fronten)
		{
			// Karte: +X Osten, +Y Sueden; Winkel 0 = +X, 90 = +Y -> Kompass (im Uhrzeigersinn ab Norden) = 90 + Winkel
			const float Kompass = FMath::Fmod(90.f + F.Winkel + 360.f, 360.f);
			const int32 Index = FMath::RoundToInt(Kompass / 22.5f) % 16;
			FrontText.Add(F.Weg > 0.f ? FString::Printf(TEXT("%s %.0f m"), Richtungen[Index], F.Weg / 100.f)
				: FString::Printf(TEXT("%s (Ersatz, ungeprueft)"), Richtungen[Index]));
			if (F.Punkte.Num() >= 2)
			{
				Wege.Add(F.Punkte);
				WegMin = WegMin <= 0.f ? F.Weg : FMath::Min(WegMin, F.Weg);
				WegMax = FMath::Max(WegMax, F.Weg);
			}
		}
	}
	for (TActorIterator<ATDDefenseCore> It(World); It; ++It)
	{
		It->ZeigeWege(Wege);
		break;
	}

	// 3) Rohstoffe im Umkreis (Knoten der Welt): Anzahl und naechster je Art
	struct FRoh { int32 Anzahl = 0; float Naechster = TNumericLimits<float>::Max(); int32 Rein = 0; };
	TMap<FString, FRoh> Roh;
	for (TActorIterator<AFGResourceNode> It(World); It; ++It)
	{
		const float D = FVector::Dist2D(It->GetActorLocation(), mBodenMitte);
		if (D > 60000.f || !It->GetResourceClass())
		{
			continue;
		}
		FRoh& R = Roh.FindOrAdd(UFGItemDescriptor::GetItemName(It->GetResourceClass()).ToString());
		++R.Anzahl;
		R.Naechster = FMath::Min(R.Naechster, D);
		R.Rein += It->GetResourcePurity() == RP_Pure ? 1 : 0;
	}
	TArray<FString> RohText;
	Roh.ValueSort([](const FRoh& A, const FRoh& B) { return A.Naechster < B.Naechster; });
	for (const TPair<FString, FRoh>& R : Roh)
	{
		RohText.Add(FString::Printf(TEXT("%s %d (ab %.0f m%s)"), *R.Key, R.Value.Anzahl, R.Value.Naechster / 100.f,
			R.Value.Rein > 0 ? *FString::Printf(TEXT(", %d rein"), R.Value.Rein) : TEXT("")));
	}

	// 4) Bericht
	const FString Gelaende = Punkte == 0 ? FString(TEXT("kein Boden gemessen"))
		: FString::Printf(TEXT("Hoehenunterschied %.1f m auf 48 x 48 m (%d Punkte%s), %d Hindernisse%s"), Hub, Punkte,
			OhneBoden > 0 ? *FString::Printf(TEXT(", %d ohne Boden"), OhneBoden) : TEXT(""), Hindernisse,
			ArtText.Num() ? *FString::Printf(TEXT(" (%s)"), *FString::Join(ArtText, TEXT(", "))) : TEXT(""));
	Melde(FString::Printf(TEXT("%s %s (Stufe %s): %s"), *mId, *mBiom, TDStufenNamen[FMath::Clamp(mStufe, 0, 3)], *Gelaende));
	const int32 Netz = NetzPunkte();
	Melde(FString::Printf(TEXT("%s Fronten: %d von 16 Richtungen begehbar (Netz an %d/16 Punkten in 250 m), gewaehlt %s. Leuchtringe zeigen die Wege."), *mId, Gueltig, Netz,
		FrontText.Num() ? *FString::Join(FrontText, TEXT(", ")) : TEXT("keine")));
	Melde(FString::Printf(TEXT("%s Rohstoffe in 600 m: %s"), *mId, RohText.Num() ? *FString::Join(RohText, TEXT("; ")) : TEXT("keine")));

	mHatErgebnis = true;
	mErgebnisOrt = mBodenMitte;
	mErgebnisHub = Hub;
	mErgebnisHindernisse = Hindernisse;
	mErgebnisRichtungen = Gueltig;
	mErgebnisNetz = Netz;
	mErgebnisFronten = FString::Join(FrontText, TEXT(", "));
	mErgebnisRohstoffe = FString::Join(RohText, TEXT("; "));
	Melde(TEXT("Gefällt dir der Platz: /td platz merken <grasfelder|felsenwueste|wald|duenen> [Notiz]"));
	EntferneInvoker();
	if (!mScanLaeuft)
	{
		Schuetze(false);
	}
	if (mScanLaeuft && mScanPhase == 2)
	{
		if (mScanTreffer.IsValidIndex(mScanPruefIndex - 1))
		{
			mScanTreffer[mScanPruefIndex - 1].Richtungen = Gueltig;
			mScanTreffer[mScanPruefIndex - 1].Fronten = FString::Join(FrontText, TEXT(", "));
		}
		GetWorld()->GetTimerManager().SetTimer(mScanTimer, this, &UTDKernplatz::ScanNaechstePruefung, 2.f, false);
	}

	// CSV zum Vergleich aller Kandidaten
	const FString Datei = FPaths::ProjectSavedDir() / TEXT("FicsitTD/Kernplaetze.csv");
	FString Zeile;
	if (!IFileManager::Get().FileExists(*Datei))
	{
		Zeile = TEXT("Zeit;Id;Biom;Stufe;X;Y;Z;Hoehenunterschied_m;Punkte;Hindernisse;Richtungen_begehbar;Fronten;Weg_min_m;Weg_max_m;Rohstoffe\n");
	}
	Zeile += FString::Printf(TEXT("%s;%s;%s;%s;%.0f;%.0f;%.0f;%.1f;%d;%d;%d;%s;%.0f;%.0f;%s\n"), *FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S")),
		*mId, *mBiom, TDStufenNamen[FMath::Clamp(mStufe, 0, 3)], mBodenMitte.X, mBodenMitte.Y, mBodenMitte.Z, Hub, Punkte, Hindernisse, Gueltig,
		*FString::Join(FrontText, TEXT(" | ")), WegMin / 100.f, WegMax / 100.f, *FString::Join(RohText, TEXT(" | ")));
	FFileHelper::SaveStringToFile(Zeile, *Datei, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
}

FString UTDKernplatz::Merke(const FString& Biom, const FString& Notiz, APawn* Spieler)
{
	FString Name;
	const int32 Stufe = BiomAus(Biom, Name);
	if (Stufe < 0)
	{
		return TEXT("Biom angeben: grasfelder, felsenwueste, wald oder duenen.");
	}
	if (!mHatErgebnis)
	{
		return TEXT("Erst pruefen: /td platz pruefen hier <Biom>, dann merken.");
	}
	if (Spieler && FVector::Dist2D(Spieler->GetActorLocation(), mErgebnisOrt) > 10000.f)
	{
		return TEXT("Du bist mehr als 100 m von der letzten Pruefung entfernt - bitte dort erneut pruefen.");
	}
	TSharedPtr<FJsonObject> Wurzel;
	FString Text;
	if (FFileHelper::LoadFileToString(Text, *AuswahlDatei()))
	{
		const TSharedRef<TJsonReader<>> Leser = TJsonReaderFactory<>::Create(Text);
		FJsonSerializer::Deserialize(Leser, Wurzel);
	}
	if (!Wurzel.IsValid())
	{
		Wurzel = MakeShared<FJsonObject>();
	}
	TSharedRef<FJsonObject> P = MakeShared<FJsonObject>();
	P->SetStringField(TEXT("Biom"), Name);
	P->SetStringField(TEXT("Stufe"), TDStufenNamen[Stufe]);
	P->SetNumberField(TEXT("X"), FMath::RoundToFloat(mErgebnisOrt.X));
	P->SetNumberField(TEXT("Y"), FMath::RoundToFloat(mErgebnisOrt.Y));
	P->SetNumberField(TEXT("Z"), FMath::RoundToFloat(mErgebnisOrt.Z));
	P->SetNumberField(TEXT("Blick"), Spieler ? FMath::RoundToFloat(Spieler->GetActorRotation().Yaw) : 0.f);
	P->SetNumberField(TEXT("Hoehenunterschied_m"), FMath::RoundToFloat(mErgebnisHub * 10.f) / 10.f);
	P->SetNumberField(TEXT("Hindernisse"), mErgebnisHindernisse);
	P->SetNumberField(TEXT("Richtungen_begehbar"), mErgebnisRichtungen);
	P->SetNumberField(TEXT("Netz_Punkte"), mErgebnisNetz);
	P->SetStringField(TEXT("Fronten"), mErgebnisFronten);
	P->SetStringField(TEXT("Rohstoffe"), mErgebnisRohstoffe);
	P->SetStringField(TEXT("Notiz"), Notiz);
	P->SetStringField(TEXT("Zeit"), FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M")));
	// 0.68 (Marius: mehrere Plaetze je Biom, zufaellig gewaehlt): Liste je Biom; ein alter Einzel-Eintrag wird uebernommen
	TArray<TSharedPtr<FJsonValue>> Liste;
	if (const TSharedPtr<FJsonValue>* Alt = Wurzel->Values.Find(Name))
	{
		if ((*Alt)->Type == EJson::Array)
		{
			Liste = (*Alt)->AsArray();
		}
		else if ((*Alt)->Type == EJson::Object)
		{
			Liste.Add(*Alt);
		}
	}
	// derselbe Platz (unter 50 m) wird ersetzt statt doppelt gespeichert
	Liste.RemoveAll([this](const TSharedPtr<FJsonValue>& V)
	{
		const TSharedPtr<FJsonObject> O = V->AsObject();
		return O.IsValid() && FVector2D::Distance(FVector2D(O->GetNumberField(TEXT("X")), O->GetNumberField(TEXT("Y"))), FVector2D(mErgebnisOrt)) < 5000.f;
	});
	Liste.Add(MakeShared<FJsonValueObject>(P));
	Wurzel->SetArrayField(Name, Liste);
	FString Aus;
	const TSharedRef<TJsonWriter<>> Schreiber = TJsonWriterFactory<>::Create(&Aus);
	FJsonSerializer::Serialize(Wurzel.ToSharedRef(), Schreiber);
	FFileHelper::SaveStringToFile(Aus, *AuswahlDatei(), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	UE_LOG(LogFicsitTD, Log, TEXT("Kernplatz gemerkt: %s bei %s (%s)"), *Name, *mErgebnisOrt.ToCompactString(), *Notiz);
	return FString::Printf(TEXT("Gemerkt als Kernplatz %d fuer %s (Stufe %s) bei x %.0f / y %.0f / z %.0f%s. Datei: Saved/FicsitTD/Kernplaetze-Auswahl.json"),
		Liste.Num(), *Name, TDStufenNamen[Stufe], mErgebnisOrt.X, mErgebnisOrt.Y, mErgebnisOrt.Z, Notiz.IsEmpty() ? TEXT("") : *FString::Printf(TEXT(", Notiz: %s"), *Notiz));
}

TArray<FString> UTDKernplatz::Gemerkt() const
{
	TArray<FString> Zeilen;
	FString Text;
	TSharedPtr<FJsonObject> Wurzel;
	if (FFileHelper::LoadFileToString(Text, *AuswahlDatei()))
	{
		const TSharedRef<TJsonReader<>> Leser = TJsonReaderFactory<>::Create(Text);
		FJsonSerializer::Deserialize(Leser, Wurzel);
	}
	if (!Wurzel.IsValid() || Wurzel->Values.Num() == 0)
	{
		Zeilen.Add(TEXT("Noch kein Kernplatz gemerkt."));
		return Zeilen;
	}
	for (const TPair<FString, TSharedPtr<FJsonValue>>& E : Wurzel->Values)
	{
		TArray<TSharedPtr<FJsonValue>> Eintraege;
		if (E.Value->Type == EJson::Array)
		{
			Eintraege = E.Value->AsArray();
		}
		else
		{
			Eintraege.Add(E.Value);
		}
		for (const TSharedPtr<FJsonValue>& V : Eintraege)
		{
		const TSharedPtr<FJsonObject> P = V->AsObject();
		if (!P.IsValid())
		{
			continue;
		}
		Zeilen.Add(FString::Printf(TEXT("%s: x %.0f / y %.0f / z %.0f, Hoehenunterschied %.1f m, %d Hindernisse, %d Richtungen begehbar%s"), *E.Key,
			P->GetNumberField(TEXT("X")), P->GetNumberField(TEXT("Y")), P->GetNumberField(TEXT("Z")), P->GetNumberField(TEXT("Hoehenunterschied_m")),
			(int32)P->GetNumberField(TEXT("Hindernisse")), (int32)P->GetNumberField(TEXT("Richtungen_begehbar")),
			P->GetStringField(TEXT("Notiz")).IsEmpty() ? TEXT("") : *FString::Printf(TEXT(" - %s"), *P->GetStringField(TEXT("Notiz")))));
		}
	}
	return Zeilen;
}

// ======================= Scan (0.68) =======================
// Marius 04.11.2026: selbst nach Plaetzen suchen statt Kandidaten aus der Rohstoffkarte. Das Biom wird in 300-m-Schritten abgeflogen,
// an jeder Station ein 16-m-Raster gemessen (Boden, Hindernisse, Wasser). Danach werden alle Rasterpunkte als Kernmitte bewertet:
// Plattform 64 x 64 m eben und frei, Umfeld 40-150 m begehbar, ohne Wasser und nicht zu steil. Die besten 8 (mind. 250 m auseinander)
// bekommen die volle Pruefung mit Navigationsnetz und Fronten.

static constexpr float TDScanRaster = 1600.f;      // 16 m
static constexpr float TDScanStation = 30000.f;    // 300 m zwischen den Stationen
static constexpr int32 TDScanHalb = 11;            // +-11 Rasterpunkte = +-176 m je Station

struct FTDScanGebiet { int32 Stufe; float X; float Y; float Halb; };
// Startgebiete des Spiels (Kartendaten satisfactory-calculator.com, Ebene "spawn"), etwas groesser als dort
static const FTDScanGebiet TDScanGebiete[] = {
	{ 0,  -50000.f,  240000.f, 100000.f },   // Grasfelder
	{ 1, -220000.f,  -35000.f, 100000.f },   // Felsenwueste
	{ 2,   50000.f,  -90000.f, 100000.f },   // Noerdlicher Wald
	{ 3,  300000.f, -175000.f, 140000.f },   // Duenenwueste
};

// Weltrand (Kartendaten satisfactory-calculator.com, Ebene "worldBorder"); ausserhalb nimmt der Spieler Schaden (Test 0.68.0)
static const FVector2D TDWeltrand[] = {
	{ -232400.f, -370000.f }, { 450000.f, -370000.f }, { 450000.f, -33000.f }, { 192000.f, 335000.f },
	{ -237000.f, 335000.f }, { -341500.f, 96000.f }, { -341500.f, -313000.f },
};

/** Liegt der Punkt innerhalb des Weltrands und mindestens Abstand cm davon entfernt? */
bool TDInnerhalbWeltrand(const FVector2D& P, float Abstand)
{
	const int32 N = UE_ARRAY_COUNT(TDWeltrand);
	bool bInnen = false;
	float MinDist = TNumericLimits<float>::Max();
	for (int32 i = 0, j = N - 1; i < N; j = i++)
	{
		const FVector2D& A = TDWeltrand[i];
		const FVector2D& C = TDWeltrand[j];
		if (((A.Y > P.Y) != (C.Y > P.Y)) && (P.X < (C.X - A.X) * (P.Y - A.Y) / (C.Y - A.Y) + A.X))
		{
			bInnen = !bInnen;
		}
		// Abstand zur Kante A-C
		const FVector2D AC = C - A;
		const float t = FMath::Clamp(FVector2D::DotProduct(P - A, AC) / FMath::Max(AC.SizeSquared(), 1.f), 0.f, 1.f);
		MinDist = FMath::Min(MinDist, FVector2D::Distance(P, A + AC * t));
	}
	return bInnen && MinDist >= Abstand;
}

FString UTDKernplatz::StarteScan(const FString& Biom, APawn* Spieler, bool bKarten)
{
	FString Name;
	const int32 Stufe = BiomAus(Biom, Name);
	if (Stufe < 0)
	{
		return bKarten ? TEXT("Biom angeben: /td karte ortsuche <grasfelder|felsenwueste|wald|duenen>")
			: TEXT("Biom angeben: /td platz scan <grasfelder|felsenwueste|wald|duenen>");
	}
	if (!Spieler)
	{
		return TEXT("Nur als Spieler.");
	}
	StoppeScan();
	const FTDScanGebiet& G = TDScanGebiete[Stufe];
	mScanStationen.Reset();
	// Schlangenlinie, damit die Fluege kurz bleiben
	int32 Reihe = 0;
	for (float Y = G.Y - G.Halb; Y <= G.Y + G.Halb + 1.f; Y += TDScanStation, ++Reihe)
	{
		TArray<FVector2D> Zeile;
		for (float X = G.X - G.Halb; X <= G.X + G.Halb + 1.f; X += TDScanStation)
		{
			// Test 0.68.0: Stationen ausserhalb der Spielwelt -> Schaden bis zum Tod; 200 m Abstand zum Rand
			if (TDInnerhalbWeltrand(FVector2D(X, Y), 20000.f))
			{
				Zeile.Add(FVector2D(X, Y));
			}
		}
		if (Reihe % 2)
		{
			Algo::Reverse(Zeile);
		}
		mScanStationen.Append(Zeile);
	}
	mSpieler = Spieler;
	if (!mHatRueckweg)
	{
		mHatRueckweg = true;
		mRueckweg = Spieler->GetActorLocation();
	}
	mScanLaeuft = true;
	mScanPhase = 1;
	mScanBiom = Name;
	mScanStufe = Stufe;
	mScanIndex = 0;
	mScanWarten = 0;
	mScanZ = Spieler->GetActorLocation().Z;
	mScanKarte.Reset();
	mScanTreffer.Reset();
	mScanKarten = bKarten;
	mScanKnoten.Reset();
	mScanNester.Reset();
	mScanStart = FPlatformTime::Seconds();
	if (ACharacter* Figur = Cast<ACharacter>(Spieler))
	{
		Figur->GetCharacterMovement()->StopMovementImmediately();
		Figur->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
	}
	GetWorld()->GetTimerManager().SetTimer(mScanTimer, this, &UTDKernplatz::ScanSchritt, 0.5f, true, 0.1f);
	return FString::Printf(TEXT("%s %s: %d Stationen im Abstand von 300 m, etwa %d min. Du fliegst mit - nicht steuern. Abbrechen: %s"),
		bKarten ? TEXT("Karten-Ortsuche") : TEXT("Scan"), *Name, mScanStationen.Num(), FMath::Max(1, FMath::RoundToInt(mScanStationen.Num() * 4.f / 60.f)) + (bKarten ? 1 : 4),
		bKarten ? TEXT("/td karte ortsuche stop") : TEXT("/td platz scan stop"));
}

FString UTDKernplatz::StoppeScan()
{
	const bool bLief = mScanLaeuft;
	mScanLaeuft = false;
	mScanPhase = 0;
	Schuetze(false);
	GetWorld()->GetTimerManager().ClearTimer(mScanTimer);
	if (APawn* Spieler = mSpieler.Get())
	{
		if (ACharacter* Figur = Cast<ACharacter>(Spieler))
		{
			Figur->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		}
	}
	return bLief ? TEXT("Scan abgebrochen. /td platz zurueck bringt dich zum Ausgangsort.") : TEXT("Kein Scan aktiv.");
}

void UTDKernplatz::ScanSchritt()
{
	APawn* Spieler = mSpieler.Get();
	if (!mScanLaeuft || mScanPhase != 1 || !Spieler)
	{
		return;
	}
	Schuetze(true);
	if (mScanIndex >= mScanStationen.Num())
	{
		GetWorld()->GetTimerManager().ClearTimer(mScanTimer);
		ScanBewerten();
		return;
	}
	const FVector2D S = mScanStationen[mScanIndex];
	if (mScanWarten == 0)
	{
		// hoch ueber die Station, schweben
		Spieler->TeleportTo(FVector(S.X, S.Y, mScanZ + 8000.f), Spieler->GetActorRotation(), false, true);
		if (ACharacter* Figur = Cast<ACharacter>(Spieler))
		{
			Figur->GetCharacterMovement()->StopMovementImmediately();
		}
	}
	++mScanWarten;
	FVector Grund;
	bool bHindernis = false;
	FString Was;
	const bool bBoden = Boden(S.X, S.Y, mScanZ, Grund, bHindernis, Was);
	// Boden da und 2 s Zeit fuer die Kollision der Umgebung, oder nach 12 s aufgeben (Wasser, nicht geladen)
	if ((bBoden && mScanWarten >= 4) || mScanWarten >= 24)
	{
		if (bBoden)
		{
			mScanZ = Grund.Z;
			ScanMessen();
		}
		mScanWarten = 0;
		++mScanIndex;
		if (mScanIndex % 10 == 0)
		{
			Melde(FString::Printf(TEXT("Scan %s: %d von %d Stationen, %d Messpunkte"), *mScanBiom, mScanIndex, mScanStationen.Num(), mScanKarte.Num()));
		}
	}
}

void UTDKernplatz::ScanMessen()
{
	const FVector2D S = mScanStationen[mScanIndex];
	const int32 MX = FMath::RoundToInt(S.X / TDScanRaster), MY = FMath::RoundToInt(S.Y / TDScanRaster);
	FCollisionQueryParams Wasserfrage(TEXT("TDKernplatzWasser"), false);
	if (mScanKarten)
	{
		// 0.15 K4: Knoten und Nester im Umkreis der Station merken - geladen ist nur die Naehe des Spielers
		const float Umkreis = (TDScanHalb + 4) * TDScanRaster;
		for (TActorIterator<AFGResourceNode> It(GetWorld()); It; ++It)
		{
			if (It->GetResourceClass() && FVector::Dist2D(It->GetActorLocation(), FVector(S.X, S.Y, 0.f)) <= Umkreis)
			{
				mScanKnoten.Add(It->GetName(), { It->GetActorLocation(), It->GetResourceClass()->GetName(), It->GetResourcePurity() == RP_Pure });
			}
		}
		for (TActorIterator<AFGCreatureSpawner> It(GetWorld()); It; ++It)
		{
			if (FVector::Dist2D(It->GetActorLocation(), FVector(S.X, S.Y, 0.f)) <= Umkreis)
			{
				mScanNester.Add(It->GetName(), It->GetActorLocation());
			}
		}
	}
	// 05.12. (Fenster Karten-Orte: Spirale-Ort halb im Meer, Randwasser ueberall 0 %): Wasser ist ein Volumen (AFGWaterVolume),
	// den Sichtstrahl trifft es nicht. Jetzt zaehlt ein Messpunkt als Wasser, wenn 1 m ueber dem Boden in einem Wasservolumen liegt.
	TArray<AFGWaterVolume*> Wasserkoerper;
	const FBox Stationsbox(FVector(S.X - (TDScanHalb + 1) * TDScanRaster, S.Y - (TDScanHalb + 1) * TDScanRaster, -1.0e6f),
		FVector(S.X + (TDScanHalb + 1) * TDScanRaster, S.Y + (TDScanHalb + 1) * TDScanRaster, 1.0e6f));
	for (TActorIterator<AFGWaterVolume> It(GetWorld()); It; ++It)
	{
		if (It->GetComponentsBoundingBox(true).Intersect(Stationsbox))
		{
			Wasserkoerper.Add(*It);
		}
	}
	for (int32 dx = -TDScanHalb; dx <= TDScanHalb; ++dx)
	{
		for (int32 dy = -TDScanHalb; dy <= TDScanHalb; ++dy)
		{
			const FIntPoint K(MX + dx, MY + dy);
			if (mScanKarte.Contains(K))
			{
				continue;
			}
			FVector P;
			bool bHindernis = false;
			FString Was;
			if (!Boden(K.X * TDScanRaster, K.Y * TDScanRaster, mScanZ, P, bHindernis, Was))
			{
				continue;
			}
			FScanPunkt Pkt;
			Pkt.Z = P.Z;
			Pkt.bHindernis = bHindernis && !Was.Contains(TEXT("Character"));
			// 0.15 K4: Bewuchs raeumt der Kartenbau, Fels und Klippen bleiben
			Pkt.bFest = Pkt.bHindernis && !Was.Contains(TEXT("Foliage"));
			// Wasser wie bei der Frontsuche: Sichtstrahl trifft einen Wasser-Actor
			FHitResult Hit;
			if (GetWorld()->LineTraceSingleByChannel(Hit, P + FVector(0.f, 0.f, 3000.f), P - FVector(0.f, 0.f, 100.f), ECC_Visibility, Wasserfrage))
			{
				Pkt.bWasser = Hit.GetActor() && Hit.GetActor()->GetClass()->GetName().Contains(TEXT("Water"));
			}
			for (AFGWaterVolume* Wasser : Wasserkoerper)
			{
				if (!Pkt.bWasser && Wasser->EncompassesPoint(P + FVector(0.f, 0.f, 100.f)))
				{
					Pkt.bWasser = true;
				}
			}
			mScanKarte.Add(K, Pkt);
		}
	}
}

void UTDKernplatz::ScanBewerten()
{
	if (mScanKarten)
	{
		ScanBewertenKarten();
		return;
	}
	mScanTreffer.Reset();
	TArray<FScanTreffer> Alle;
	for (const TPair<FIntPoint, FScanPunkt>& E : mScanKarte)
	{
		const FIntPoint M = E.Key;
		if ((M.X + M.Y) % 2 != 0)
		{
			continue;   // jeden zweiten Punkt als Mitte pruefen (32 m), reicht und halbiert die Zeit
		}
		// Plattform 64 x 64 m (+-2 Punkte): vollstaendig, eben, trocken, frei
		float ZMin = TNumericLimits<float>::Max(), ZMax = -TNumericLimits<float>::Max();
		int32 Hindernisse = 0;
		bool bOk = true;
		for (int32 dx = -2; dx <= 2 && bOk; ++dx)
		{
			for (int32 dy = -2; dy <= 2 && bOk; ++dy)
			{
				const FScanPunkt* P = mScanKarte.Find(FIntPoint(M.X + dx, M.Y + dy));
				if (!P || P->bWasser)
				{
					bOk = false;
					break;
				}
				ZMin = FMath::Min(ZMin, P->Z);
				ZMax = FMath::Max(ZMax, P->Z);
				Hindernisse += P->bHindernis ? 1 : 0;
			}
		}
		const float Hub = (ZMax - ZMin) / 100.f;
		if (!bOk || Hub > 6.f || Hindernisse > 3)
		{
			continue;
		}
		// Umfeld 40-150 m: frei (kein Hindernis, kein Wasser), eben zur Plattform (+-20 m) und wenig rau
		int32 Gesamt = 0, Frei = 0, Eben = 0;
		float Rau = 0.f;
		const float ZMitte = E.Value.Z;
		for (int32 dx = -9; dx <= 9; ++dx)
		{
			for (int32 dy = -9; dy <= 9; ++dy)
			{
				const float R = FMath::Sqrt(float(dx * dx + dy * dy)) * TDScanRaster;
				if (R < 4000.f || R > 15000.f)
				{
					continue;
				}
				++Gesamt;
				const FScanPunkt* P = mScanKarte.Find(FIntPoint(M.X + dx, M.Y + dy));
				if (!P)
				{
					continue;
				}
				Frei += !P->bHindernis && !P->bWasser ? 1 : 0;
				Eben += FMath::Abs(P->Z - ZMitte) < 2000.f ? 1 : 0;
				if (const FScanPunkt* N = mScanKarte.Find(FIntPoint(M.X + dx + 1, M.Y + dy)))
				{
					Rau += FMath::Abs(N->Z - P->Z) / 100.f;
				}
			}
		}
		if (Gesamt == 0)
		{
			continue;
		}
		FScanTreffer T;
		T.Ort = FVector(M.X * TDScanRaster, M.Y * TDScanRaster, ZMitte);
		T.Hub = Hub;
		T.Hindernisse = Hindernisse;
		T.Frei = float(Frei) / Gesamt;
		T.Eben = float(Eben) / Gesamt;
		T.Rau = Rau / Gesamt;
		// Wert: freies, ebenes Umfeld zaehlt am meisten; Plattform-Hub, Hindernisse und Rauheit ziehen ab
		T.Wert = 60.f * T.Frei + 40.f * T.Eben - 3.f * T.Hub - 4.f * T.Hindernisse - 2.f * T.Rau;
		Alle.Add(T);
	}
	Alle.Sort([](const FScanTreffer& A, const FScanTreffer& B) { return A.Wert > B.Wert; });
	for (const FScanTreffer& T : Alle)
	{
		if (mScanTreffer.Num() >= 8)
		{
			break;
		}
		if (mScanTreffer.ContainsByPredicate([&T](const FScanTreffer& O) { return FVector::Dist2D(O.Ort, T.Ort) < 25000.f; }))
		{
			continue;
		}
		mScanTreffer.Add(T);
	}
	const double Minuten = (FPlatformTime::Seconds() - mScanStart) / 60.0;
	Melde(FString::Printf(TEXT("Scan %s: %d Messpunkte in %.0f min, %d moegliche Mitten, die besten %d:"), *mScanBiom, mScanKarte.Num(), Minuten, Alle.Num(), mScanTreffer.Num()));
	const FString Datei = FPaths::ProjectSavedDir() / FString::Printf(TEXT("FicsitTD/Kernplatz-Scan-%s.csv"), *mScanBiom.Replace(TEXT(" "), TEXT("")));
	FString Csv = TEXT("Rang;X;Y;Z;Wert;Plattform_Hub_m;Plattform_Hindernisse;Umfeld_frei;Umfeld_eben;Rauheit_m\n");
	for (int32 i = 0; i < mScanTreffer.Num(); ++i)
	{
		const FScanTreffer& T = mScanTreffer[i];
		Melde(FString::Printf(TEXT("S%d: x %.0f / y %.0f, Wert %.0f - Plattform %.1f m Hub, %d Hindernisse; Umfeld %.0f %% frei, %.0f %% eben, Rauheit %.1f m"),
			i + 1, T.Ort.X, T.Ort.Y, T.Wert, T.Hub, T.Hindernisse, 100.f * T.Frei, 100.f * T.Eben, T.Rau));
		Csv += FString::Printf(TEXT("S%d;%.0f;%.0f;%.0f;%.1f;%.1f;%d;%.2f;%.2f;%.2f\n"), i + 1, T.Ort.X, T.Ort.Y, T.Ort.Z, T.Wert, T.Hub, T.Hindernisse, T.Frei, T.Eben, T.Rau);
	}
	FFileHelper::SaveStringToFile(Csv, *Datei, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	if (mScanTreffer.Num() == 0)
	{
		Melde(TEXT("Keine ebene freie Fläche gefunden. /td platz zurueck"));
		StoppeScan();
		return;
	}
	// Phase 2: die Treffer nacheinander voll pruefen (Netz, Fronten, Rohstoffe)
	Melde(TEXT("Prüfe die Treffer jetzt einzeln mit Navigationsnetz und Fronten (je etwa 30-90 s) ..."));
	mScanPhase = 2;
	mScanPruefIndex = 0;
	ScanNaechstePruefung();
}

void UTDKernplatz::ScanNaechstePruefung()
{
	APawn* Spieler = mSpieler.Get();
	if (!mScanLaeuft || mScanPhase != 2 || !Spieler)
	{
		return;
	}
	if (mScanPruefIndex >= mScanTreffer.Num())
	{
		mScanLaeuft = false;
		mScanPhase = 0;
		TArray<int32> Reihenfolge;
		for (int32 i = 0; i < mScanTreffer.Num(); ++i)
		{
			Reihenfolge.Add(i);
		}
		auto Gesamt = [this](int32 i) { const FScanTreffer& T = mScanTreffer[i]; return T.Wert + 4.f * FMath::Max(0, T.Richtungen); };
		Reihenfolge.Sort([&Gesamt](int32 A, int32 B) { return Gesamt(A) > Gesamt(B); });
		TArray<FString> Gut, Schwach;
		for (const int32 i : Reihenfolge)
		{
			const FScanTreffer& T = mScanTreffer[i];
			const FString Eintrag = FString::Printf(TEXT("S%d (%d/16, %.1f m)"), i + 1, FMath::Max(0, T.Richtungen), T.Hub);
			(T.Richtungen >= 8 ? Gut : Schwach).Add(Eintrag);
		}
		Melde(FString::Printf(TEXT("Empfehlung %s nach Gelaende und Wegen: %s%s"), *mScanBiom, Gut.Num() ? *FString::Join(Gut, TEXT(", ")) : TEXT("keiner mit 8+ Richtungen"),
			Schwach.Num() ? *FString::Printf(TEXT(" | schwach: %s"), *FString::Join(Schwach, TEXT(", "))) : TEXT("")));
		Schuetze(false);
		Melde(FString::Printf(TEXT("Scan %s fertig. Ansehen: /td platz pruefen S1 .. S%d, gefaellt einer: /td platz merken %s [Notiz]. Ergebnisse auch in Saved/FicsitTD/Kernplaetze.csv"),
			*mScanBiom, mScanTreffer.Num(), *mScanBiom.Left(4).ToLower()));
		if (ACharacter* Figur = Cast<ACharacter>(Spieler))
		{
			Figur->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		}
		return;
	}
	const FString Id = FString::Printf(TEXT("S%d"), ++mScanPruefIndex);
	Melde(Pruefe(Id, Spieler));
}

// ======================= Feste Plaetze und Bau (0.69, Konzept-Kernplaetze S3) =======================
// Auswahl aus den Scans vom 04.11.2026 (Kernplatz-Scan-<Biom>.csv): je Biom 3 Plaetze, moeglichst verteilt, Erz in der Naehe.
struct FTDFesterPlatz { int32 Stufe; const TCHAR* Id; float X; float Y; float Z; };
static const FTDFesterPlatz TDFestePlaetze[] = {
	{ 0, TEXT("Gras-S1"),   -84800.f,  244800.f, -2788.f },   // 15/16, 0,0 m
	{ 0, TEXT("Gras-S8"),   -54400.f,  236800.f, -3926.f },   // 15/16, 1,0 m
	{ 0, TEXT("Gras-S2"),   -59200.f,  264000.f, -3761.f },   // 10/16, 1,9 m
	{ 1, TEXT("Fels-S3"),  -166400.f, -105600.f,    42.f },   // 15/16, 0,9 m, Osten
	{ 1, TEXT("Fels-S8"),  -244800.f, -123200.f,  3872.f },   // 12/16, 1,6 m, Sueden
	{ 1, TEXT("Fels-S1"),  -243200.f,  -60800.f,  -322.f },   // 16/16, 0,1 m
	{ 2, TEXT("Wald-S2"),     6400.f, -102400.f, 11884.f },   // 15/16, 0,6 m
	{ 2, TEXT("Wald-S3"),    68800.f,  -91200.f,  9399.f },   // 15/16, 3,2 m
	{ 2, TEXT("Wald-S5"),   -54400.f,  -32000.f, 17481.f },   // 11/16, 3,1 m
	{ 3, TEXT("Duene-S1"),  336000.f, -198400.f,  4219.f },   // 15/16, 0,1 m
	{ 3, TEXT("Duene-S6"),  347200.f, -145600.f,  4105.f },   // 16/16, 3,1 m
	{ 3, TEXT("Duene-S8"),  294400.f, -144000.f,  4333.f },   // 16/16, 4,2 m
};
static const TCHAR* TDFundamentKlasse = TEXT("/Game/FactoryGame/Buildable/Building/Foundation/Build_Foundation_8x4_01.Build_Foundation_8x4_01_C");

TArray<FString> UTDKernplatz::OelBericht(UWorld* World)
{
	TArray<FString> Zeilen;
	if (!World)
	{
		return Zeilen;
	}
	struct FOel { FVector Ort; bool bBrunnen; EResourcePurity Reinheit; };
	TArray<FOel> Oel;
	for (TActorIterator<AFGResourceNode> It(World); It; ++It)
	{
		const UClass* Art = It->GetResourceClass();
		if (Art && Art->GetName().Contains(TEXT("LiquidOil")))
		{
			// Ressourcenbrunnen (Fracking-Satellit) gegen normalen Knoten
			Oel.Add({ It->GetActorLocation(), It->GetClass()->GetName().Contains(TEXT("Fracking")), It->GetResourcePurity() });
		}
	}
	Zeilen.Add(FString::Printf(TEXT("Oel: %d Rohoel-Stellen in der geladenen Welt"), Oel.Num()));
	for (const FTDFesterPlatz& P : TDFestePlaetze)
	{
		const FVector Ort(P.X, P.Y, P.Z);
		float Knoten = -1.f, Brunnen = -1.f;
		int32 Bis1km = 0;
		for (const FOel& O : Oel)
		{
			const float D = FVector::Dist2D(O.Ort, Ort) / 100.f;
			float& Ziel = O.bBrunnen ? Brunnen : Knoten;
			Ziel = Ziel < 0.f ? D : FMath::Min(Ziel, D);
			Bis1km += D <= 1000.f ? 1 : 0;
		}
		Zeilen.Add(FString::Printf(TEXT("Oel %s: naechster Knoten %s, naechste Quelle %s, %d Stellen bis 1 km"), P.Id,
			Knoten < 0.f ? TEXT("-") : *FString::Printf(TEXT("%.0f m"), Knoten), Brunnen < 0.f ? TEXT("-") : *FString::Printf(TEXT("%.0f m"), Brunnen), Bis1km));
	}
	for (const FString& Z : Zeilen)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("%s"), *Z);
	}
	return Zeilen;
}
FString UTDKernplatz::OelHinweis(UWorld* World, const FVector& Kern)
{
	if (!World)
	{
		return FString();
	}
	FVector Knoten = FVector::ZeroVector, Quelle = FVector::ZeroVector;
	float DK = -1.f, DQ = -1.f;
	for (TActorIterator<AFGResourceNode> It(World); It; ++It)
	{
		const UClass* Art = It->GetResourceClass();
		if (!Art || !Art->GetName().Contains(TEXT("LiquidOil")))
		{
			continue;
		}
		const bool bQuelle = It->GetClass()->GetName().Contains(TEXT("Fracking"));
		const float D = FVector::Dist2D(It->GetActorLocation(), Kern);
		float& Best = bQuelle ? DQ : DK;
		if (Best < 0.f || D < Best)
		{
			Best = D;
			(bQuelle ? Quelle : Knoten) = It->GetActorLocation();
		}
	}
	if (DK < 0.f && DQ < 0.f)
	{
		return FString();
	}
	auto Richtung = [&Kern](const FVector& Ort, bool bEn)
	{
		const float Winkel = FMath::RadiansToDegrees(FMath::Atan2(Ort.Y - Kern.Y, Ort.X - Kern.X));
		const int32 i = FMath::RoundToInt(FRotator::NormalizeAxis(Winkel + 90.f) / 45.f + 8.f) % 8;
		static const TCHAR* De[] = { TEXT("Norden"), TEXT("Nordosten"), TEXT("Osten"), TEXT("Südosten"), TEXT("Süden"), TEXT("Südwesten"), TEXT("Westen"), TEXT("Nordwesten") };
		static const TCHAR* En[] = { TEXT("north"), TEXT("northeast"), TEXT("east"), TEXT("southeast"), TEXT("south"), TEXT("southwest"), TEXT("west"), TEXT("northwest") };
		return FString(bEn ? En[i] : De[i]);
	};
	auto Weite = [](float Cm, bool bEn)
	{
		const float M = Cm / 100.f;
		if (M < 1000.f)
		{
			return FString::Printf(TEXT("%.0f m"), FMath::RoundToFloat(M / 10.f) * 10.f);
		}
		FString K = FString::Printf(TEXT("%.1f km"), M / 1000.f);
		if (!bEn)
		{
			K.ReplaceInline(TEXT("."), TEXT(","));
		}
		return K;
	};
	// das naehere von Knoten und Quelle zuerst; die Quelle braucht den Druckregler (Ressourcenbrunnen)
	const bool bEn = TDSprache::Englisch();
	FString Teile;
	if (DK >= 0.f)
	{
		Teile = bEn ? FString::Printf(TEXT("the nearest crude oil node is %s %s"), *Weite(DK, true), *Richtung(Knoten, true))
			: FString::Printf(TEXT("Das nächste Rohöl-Vorkommen liegt %s %s"), *Weite(DK, false), *Richtung(Knoten, false));
	}
	if (DQ >= 0.f && (DK < 0.f || DQ < DK))
	{
		const FString Q = bEn ? FString::Printf(TEXT("an oil well (needs a Resource Well Pressurizer) is %s %s"), *Weite(DQ, true), *Richtung(Quelle, true))
			: FString::Printf(TEXT("eine Rohstoffquelle für Öl (braucht den Quellenkompressor) %s %s"), *Weite(DQ, false), *Richtung(Quelle, false));
		Teile = Teile.IsEmpty() ? Q : Teile + TEXT(", ") + Q;
	}
	const float Nah = FMath::Min(DK < 0.f ? MAX_flt : DK, DQ < 0.f ? MAX_flt : DQ) / 100.f;
	if (bEn)
	{
		return FString::Printf(TEXT("Oil: %s. Flamethrowers, the Oil Slick Field and Fuel Generators need oil%s"),
			*(Teile.Left(1).ToUpper() + Teile.Mid(1)), Nah > 1000.f ? TEXT(" – plan a long pipeline or build on coal first.") : TEXT("."));
	}
	return FString::Printf(TEXT("Öl: %s. Flammenwerfer, Ölschlick-Feld und Treibstoffgenerator brauchen Öl%s"), *Teile,
		Nah > 1000.f ? TEXT(" – plane eine lange Rohrleitung oder setze zuerst auf Kohle.") : TEXT("."));
}

static const TCHAR* TDFundamentRezept = TEXT("/Game/FactoryGame/Recipes/Buildings/Foundations/Recipe_Foundation_8x4_01.Recipe_Foundation_8x4_01_C");
static const TCHAR* TDKernKlasse = TEXT("/FicsitTD/Buildings/DefenseCore/Build_TD_DefenseCore.Build_TD_DefenseCore_C");
static const TCHAR* TDKernRezept = TEXT("/FicsitTD/Buildings/DefenseCore/Recipe_TD_DefenseCore.Recipe_TD_DefenseCore_C");
static constexpr int32 TDPlattformKanten = 6;      // 6 x 6 Fundamente
static constexpr float TDFundament = 800.f;        // 8 m
static constexpr float TDFundamentHoehe = 400.f;   // 4 m

/** Oberkante des Modells ueber dem Pivot (aus den Lightweight-Instanzdaten der Klasse) */
static float TDOberkante(UClass* Klasse, float Ersatz)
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
			const FBox Box = I.StaticMesh->GetBoundingBox().TransformBy(I.RelativeTransform);
			ZMax = FMath::Max(ZMax, Box.Max.Z);
		}
	}
	return ZMax > -TNumericLimits<float>::Max() ? ZMax : Ersatz;
}

/** Ausdehnung des Modells um den Pivot (Instanzdaten der Klasse) */
static FBox TDModellBox(UClass* Klasse)
{
	FBox Box(ForceInit);
	const AFGBuildable* CDO = Klasse ? Cast<AFGBuildable>(Klasse->GetDefaultObject()) : nullptr;
	const UAbstractInstanceDataObject* Daten = CDO ? CDO->GetLightweightInstanceData() : nullptr;
	if (Daten)
	{
		for (const FInstanceData& I : Daten->GetInstanceData())
		{
			if (I.StaticMesh)
			{
				Box += I.StaticMesh->GetBoundingBox().TransformBy(I.RelativeTransform);
			}
		}
	}
	return Box;
}

bool TDSperrePlattformTasche(ATDDefenseCore* Kern, FString* OutWie)
{
	if (!Kern || !Kern->HasAuthority() || !Kern->GetWorld())
	{
		return false;
	}
	UWorld* World = Kern->GetWorld();
	if (Kern->mPlattformSperre.IsValid())
	{
		Kern->mPlattformSperre->Destroy();
	}
	Kern->mPlattformSperre.Reset();
	if (TDBalance::Ganz(TEXT("Kernplatz.TascheSperren"), 1) <= 0)
	{
		if (OutWie)
		{
			*OutWie = TEXT("aus (Kernplatz.TascheSperren 0)");
		}
		return false;
	}
	// Der Kern steht in der Plattformmitte auf der Oberkante (BauePlatz, Schritt 3). Box ueber die Plattform (6 x 6 Fundamente, 50 cm
	// innerhalb der Kante, die Rampen bleiben frei), von 30 m unter der Oberkante bis 60 cm darunter: die Oberflaeche bleibt begehbar,
	// alles darunter bekommt kein Netz (UNavArea_Null). Keine Kollision, nur Navigations-Modifikator (dynamisches Hindernis).
	const FVector Mitte = Kern->GetActorLocation();
	const float Halb = TDPlattformKanten * TDFundament * 0.5f - 50.f;
	const float Unten = Mitte.Z - 3000.f, Oben = Mitte.Z - 60.f;
	const FVector Ort(Mitte.X, Mitte.Y, 0.5f * (Unten + Oben));
	FActorSpawnParameters Param;
	Param.Owner = Kern;
	Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Sperre = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform(FRotator::ZeroRotator, Ort), Param);
	if (!Sperre)
	{
		if (OutWie)
		{
			*OutWie = TEXT("nicht gesetzt (Spawn fehlgeschlagen)");
		}
		return false;
	}
	UBoxComponent* Box = NewObject<UBoxComponent>(Sperre, TEXT("TDPlattformTasche"));
	Box->SetBoxExtent(FVector(Halb, Halb, 0.5f * (Oben - Unten)), false);
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Box->SetCanEverAffectNavigation(true);
	Box->bDynamicObstacle = true;
	Box->SetAreaClassOverride(UNavArea_Null::StaticClass());
	Box->SetHiddenInGame(true);
	Sperre->SetRootComponent(Box);
	Box->SetWorldLocation(Ort);
	Box->RegisterComponent();
	Kern->mPlattformSperre = Sperre;
	if (OutWie)
	{
		*OutWie = FString::Printf(TEXT("gesperrt (%.0f x %.0f m, %.1f bis %.1f m unter der Oberkante)"), 2.f * Halb / 100.f, 2.f * Halb / 100.f, (Mitte.Z - Unten) / 100.f, (Mitte.Z - Oben) / 100.f);
	}
	return true;
}

/** Steigt die Rampe zur lokalen +X-Seite an? Aus der Kollisionsform (Konvex-Huelle): hoechster Punkt bei +X oder -X */
static bool TDRampeSteigtNachX(UClass* Klasse, FString& Wie)
{
	const AFGBuildable* CDO = Klasse ? Cast<AFGBuildable>(Klasse->GetDefaultObject()) : nullptr;
	const UAbstractInstanceDataObject* Daten = CDO ? CDO->GetLightweightInstanceData() : nullptr;
	float ZPlus = -TNumericLimits<float>::Max(), ZMinus = -TNumericLimits<float>::Max();
	if (Daten)
	{
		for (const FInstanceData& I : Daten->GetInstanceData())
		{
			const UBodySetup* Koerper = I.StaticMesh ? I.StaticMesh->GetBodySetup() : nullptr;
			if (!Koerper)
			{
				continue;
			}
			for (const FKConvexElem& K : Koerper->AggGeom.ConvexElems)
			{
				for (const FVector& V : K.VertexData)
				{
					const FVector P = I.RelativeTransform.TransformPosition(K.GetTransform().TransformPosition(V));
					if (P.X > 100.f) ZPlus = FMath::Max(ZPlus, P.Z);
					if (P.X < -100.f) ZMinus = FMath::Max(ZMinus, P.Z);
				}
			}
		}
	}
	if (ZPlus <= -TNumericLimits<float>::Max() || ZMinus <= -TNumericLimits<float>::Max())
	{
		Wie = TEXT("ohne Kollisionsdaten, angenommen +X");
		return true;
	}
	Wie = FString::Printf(TEXT("Kollision: +X %.0f, -X %.0f"), ZPlus, ZMinus);
	return ZPlus >= ZMinus;
}

/** Hoechster Punkt der Kollisionsform je Ecke (Quadranten +X+Y, +X-Y, -X+Y, -X-Y); false ohne Kollisionsdaten */
static bool TDEckHoehen(UClass* Klasse, float Out[4])
{
	for (int32 i = 0; i < 4; ++i)
	{
		Out[i] = -TNumericLimits<float>::Max();
	}
	const AFGBuildable* CDO = Klasse ? Cast<AFGBuildable>(Klasse->GetDefaultObject()) : nullptr;
	const UAbstractInstanceDataObject* Daten = CDO ? CDO->GetLightweightInstanceData() : nullptr;
	if (!Daten)
	{
		return false;
	}
	for (const FInstanceData& I : Daten->GetInstanceData())
	{
		const UBodySetup* Koerper = I.StaticMesh ? I.StaticMesh->GetBodySetup() : nullptr;
		if (!Koerper)
		{
			continue;
		}
		for (const FKConvexElem& K : Koerper->AggGeom.ConvexElems)
		{
			for (const FVector& V : K.VertexData)
			{
				const FVector P = I.RelativeTransform.TransformPosition(K.GetTransform().TransformPosition(V));
				if (FMath::Abs(P.X) < 250.f || FMath::Abs(P.Y) < 250.f)
				{
					continue;
				}
				const int32 Q = (P.X > 0.f ? 0 : 2) + (P.Y > 0.f ? 0 : 1);
				Out[Q] = FMath::Max(Out[Q], P.Z);
			}
		}
	}
	for (int32 i = 0; i < 4; ++i)
	{
		if (Out[i] <= -TNumericLimits<float>::Max())
		{
			return false;
		}
	}
	return true;
}

/** 0.69.2 (Marius: Baeume um den Kern weg): Bewuchs (Baeume, Bueschel, kleine Felsen) im Radius entfernen wie die Kettensaege */
int32 TDRaeumeBewuchs(UWorld* World, const FVector& Mitte, float Radius, bool bAuchKakteen, TSet<FString>* OutUebrig)
{
	AFGFoliageRemovalSubsystem* Foliage = AFGFoliageRemovalSubsystem::Get(World);
	if (!Foliage)
	{
		return 0;
	}
	TMap<UHierarchicalInstancedStaticMeshComponent*, TArray<int32>> Treffer;
	Foliage->GetFoliageWithinRadius(Mitte, Radius, Treffer);
	APlayerController* PC = World->GetFirstPlayerController();
	int32 Weg = 0;
	for (TPair<UHierarchicalInstancedStaticMeshComponent*, TArray<int32>>& T : Treffer)
	{
		if (!T.Key || T.Value.Num() == 0)
		{
			continue;
		}
		if (!AFGFoliageRemovalSubsystem::IsRemovable(Foliage->GetFoliageType(T.Key)))
		{
			const FString Modell = T.Key->GetStaticMesh() ? T.Key->GetStaticMesh()->GetName() : FString(TEXT("-"));
			if (!bAuchKakteen || !Modell.Contains(TEXT("Cactus")))
			{
				if (OutUebrig)
				{
					OutUebrig->Add(Modell);
				}
				continue;
			}
		}
		// hoechste Indizes zuerst, damit die anderen gueltig bleiben
		T.Value.Sort([](int32 A, int32 B) { return A > B; });
		if (Foliage->RemoveFoliageInstances(PC, T.Key, T.Value))
		{
			Weg += T.Value.Num();
		}
	}
	return Weg;
}

FString UTDKernplatz::sVorgabePlatz;
FString UTDKernplatz::sVorgabeKarte;

FString UTDKernplatz::BauePlatz(const FString& Biom, const FString& Nr, APawn* Spieler)
{
	FString Name;
	const int32 Stufe = BiomAus(Biom, Name);
	if (Stufe < 0 || !Spieler)
	{
		return TEXT("/td platz bauen <grasfelder|felsenwueste|wald|duenen> [1-3]");
	}
	for (TActorIterator<ATDDefenseCore> It(GetWorld()); It; ++It)
	{
		return TEXT("Es steht schon ein Abwehrkern. /td platz bauen ist fuer einen neuen Spielstand gedacht (ein Kern je Welt).");
	}
	TArray<const FTDFesterPlatz*> Auswahl;
	for (const FTDFesterPlatz& P : TDFestePlaetze)
	{
		if (P.Stufe == Stufe)
		{
			Auswahl.Add(&P);
		}
	}
	const int32 Index = Nr.IsEmpty() ? FMath::RandRange(0, Auswahl.Num() - 1) : FMath::Clamp(FCString::Atoi(*Nr) - 1, 0, Auswahl.Num() - 1);
	const FTDFesterPlatz* P = Auswahl[Index];
	GetWorld()->GetTimerManager().ClearTimer(mTimer);
	StoppeScan();
	mSpieler = Spieler;
	mKarte.Reset();
	mId = P->Id;
	mBiom = Name;
	mStufe = Stufe;
	mZiel = FVector(P->X, P->Y, P->Z);
	mVersuche = 0;
	mBauen = true;
	Spieler->TeleportTo(mZiel + FVector(0.f, 0.f, 5000.f), Spieler->GetActorRotation(), false, true);
	if (ACharacter* Figur = Cast<ACharacter>(Spieler))
	{
		Figur->GetCharacterMovement()->StopMovementImmediately();
		Figur->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
	}
	GetWorld()->GetTimerManager().SetTimer(mTimer, this, &UTDKernplatz::SucheBoden, 1.f, true, 1.f);
	return TDF(TEXT("Baue den Kernplatz %s (%s, Stufe %s, %d von %d Plätzen): fliege hin und warte auf das Gelände ..."),
		TEXT("Building core site %s (%s, difficulty %s, %d of %d sites): flying there and waiting for the terrain ..."),
		P->Id, *TDBiomAnzeige(Stufe), *TDStufeAnzeige(GewaehlteStufe(this, Stufe)), Index + 1, Auswahl.Num());   // 16.11. (E7): gewaehlte Stufe
}

FString UTDKernplatz::BaueKarte(const FString& KarteId, APawn* Spieler)
{
	const FTDKartenDaten* K = TDKarten::Finde(KarteId);
	if (!K || !Spieler)
	{
		return TDF(TEXT("Karte %s unbekannt."), TEXT("Map %s unknown."), *KarteId);
	}
	if (!K->bOrtFest)
	{
		return TDF(TEXT("Karte %s hat noch keinen festen Ort."), TEXT("Map %s has no fixed site yet."), K->Id);
	}
	for (TActorIterator<ATDDefenseCore> It(GetWorld()); It; ++It)
	{
		return TDT(TEXT("Es steht schon ein Abwehrkern (ein Kern je Welt)."), TEXT("There is already a Defense Core (one core per world)."));
	}
	GetWorld()->GetTimerManager().ClearTimer(mTimer);
	StoppeScan();
	mSpieler = Spieler;
	mKarte = K->Id;
	mId = FString::Printf(TEXT("Karte:%s"), K->Id);
	mBiom = TDKarten::Name(*K);
	mStufe = FMath::Clamp(K->StufeVorschlag, 0, 3);
	mZiel = K->Ort;
	mVersuche = 0;
	mBauen = true;
	Spieler->TeleportTo(mZiel + FVector(0.f, 0.f, 5000.f), Spieler->GetActorRotation(), false, true);
	if (ACharacter* Figur = Cast<ACharacter>(Spieler))
	{
		Figur->GetCharacterMovement()->StopMovementImmediately();
		Figur->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
	}
	GetWorld()->GetTimerManager().SetTimer(mTimer, this, &UTDKernplatz::SucheBoden, 1.f, true, 1.f);
	UE_LOG(LogFicsitTD, Log, TEXT("Karte %s v%d: Start im Modus Karten, fliege zur Mitte (%.0f, %.0f), Stufe gewaehlt %s"), K->Id, K->Version, mZiel.X, mZiel.Y,
		*TDStufeAnzeige(GewaehlteStufe(this, mStufe)));
	return TDF(TEXT("Baue die Karte %s (%d Turmplätze, %d Wellen, Stufe %s): fliege hin und warte auf das Gelände ..."),
		TEXT("Building the map %s (%d turret slots, %d waves, difficulty %s): flying there and waiting for the terrain ..."),
		*TDKarten::Name(*K), K->Plaetze, K->Wellen, *TDStufeAnzeige(GewaehlteStufe(this, mStufe)));
}

void UTDKernplatz::BaueKarteJetzt()
{
	mBauen = false;
	UWorld* World = GetWorld();
	APawn* Spieler = mSpieler.Get();
	const FTDKartenDaten* K = TDKarten::Finde(mKarte);
	TArray<FString> Out;
	ATDDefenseCore* Kern = K ? TDKartenProbe::BaueFuerSpiel(World, Spieler, *K, K->Ort, Out) : nullptr;
	for (const FString& Z : Out)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Karte %s: %s"), *mKarte, *Z);
	}
	if (!Kern)
	{
		if (ACharacter* Figur = Cast<ACharacter>(Spieler))
		{
			Figur->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		}
		Schuetze(false);
		Melde(TD_ZWEI(TDF(TEXT("Karte %s konnte nicht gebaut werden: %s"), TEXT("Map %s could not be built: %s"), *mKarte, Out.Num() > 0 ? *Out.Last() : TEXT("-"))));
		return;
	}
	// Spieler in den Werkhof (dort entsteht die Fabrik), sonst neben den Kern
	FVector Ziel = Kern->GetActorLocation() + FVector(0.f, 0.f, 600.f);
	{
		const FBox G = Kern->KartenGebiet();
		const float Tiefe = FMath::Max(1, K->WerkhofZellen) * 800.f;
		const FString Seite = K->WerkhofSeite;
		const FVector M = G.GetCenter();
		const FVector2D W = Seite == TEXT("Nord") ? FVector2D(M.X, G.Min.Y - 0.5f * Tiefe)
			: Seite == TEXT("Ost") ? FVector2D(G.Max.X + 0.5f * Tiefe, M.Y)
			: Seite == TEXT("West") ? FVector2D(G.Min.X - 0.5f * Tiefe, M.Y)
			: FVector2D(M.X, G.Max.Y + 0.5f * Tiefe);
		FVector Grund;
		bool bHindernis = false;
		FString Was;
		if (Boden(W.X, W.Y, Kern->mKarteWegOben, Grund, bHindernis, Was))
		{
			Ziel = Grund + FVector(0.f, 0.f, 300.f);
		}
	}
	if (Spieler)
	{
		Spieler->TeleportTo(Ziel, FRotator::ZeroRotator, false, true);
		if (ACharacter* Figur = Cast<ACharacter>(Spieler))
		{
			Figur->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		}
	}
	Schuetze(false);
	Melde(TD_ZWEI(TDF(TEXT("Karte %s gebaut: %d Turmplätze, der Abwehrkern steht im Kernfeld. Du stehst im Werkhof – hier baust du deine Fabrik."),
		TEXT("Map %s built: %d turret slots, the Defense Core stands in the core field. You are in the yard – build your factory here."),
		*TDKarten::Name(*K), K->Plaetze)));
	mNeuerKern = Kern;
	mWartetAufNetz = true;
	mEinsatzWarten = 0;
	mNetzAufgefrischt = false;
	Melde(TD_ZWEI(TDT(TEXT("Warte auf das Navigationsnetz im Kartenweg, dann startet der Einsatz ..."), TEXT("Waiting for the navigation mesh along the map path, then the operation starts ..."))));
	Fortschritt(3);
	GetWorld()->GetTimerManager().SetTimer(mTimer, this, &UTDKernplatz::WarteNetzFuerEinsatz, 2.f, true, 2.f);
}

void UTDKernplatz::BaueJetzt()
{
	mBauen = false;
	UWorld* World = GetWorld();
	APawn* Spieler = mSpieler.Get();
	AFGBuildableSubsystem* Bau = AFGBuildableSubsystem::Get(World);
	UClass* Fundament = LoadClass<AFGBuildable>(nullptr, TDFundamentKlasse);
	UClass* FundamentRezept = LoadClass<UFGRecipe>(nullptr, TDFundamentRezept);
	UClass* KernKlasse = LoadClass<AFGBuildable>(nullptr, TDKernKlasse);
	UClass* KernRezept = LoadClass<UFGRecipe>(nullptr, TDKernRezept);
	if (!Bau || !Fundament || !KernKlasse)
	{
		Melde(TD_ZWEI(TDT(TEXT("Bauen nicht möglich: Fundament- oder Kernklasse nicht gefunden."), TEXT("Cannot build: foundation or core class not found."))));
		Schuetze(false);
		return;
	}
	// 1) Gelaende je Fundament: Mitte und vier Ecken
	const float Halb = TDPlattformKanten * TDFundament * 0.5f;
	TArray<float> Hoehen;
	TArray<float> ZellMin;
	ZellMin.Init(TNumericLimits<float>::Max(), TDPlattformKanten * TDPlattformKanten);
	for (int32 ix = 0; ix < TDPlattformKanten; ++ix)
	{
		for (int32 iy = 0; iy < TDPlattformKanten; ++iy)
		{
			const float CX = mBodenMitte.X - Halb + (ix + 0.5f) * TDFundament;
			const float CY = mBodenMitte.Y - Halb + (iy + 0.5f) * TDFundament;
			for (const FVector2D& O : { FVector2D(0.f, 0.f), FVector2D(-390.f, -390.f), FVector2D(390.f, -390.f), FVector2D(-390.f, 390.f), FVector2D(390.f, 390.f) })
			{
				FVector G;
				bool bHindernis = false;
				FString Was;
				if (Boden(CX + O.X, CY + O.Y, mBodenMitte.Z, G, bHindernis, Was))
				{
					Hoehen.Add(G.Z);
					ZellMin[ix * TDPlattformKanten + iy] = FMath::Min(ZellMin[ix * TDPlattformKanten + iy], G.Z);
				}
			}
		}
	}
	if (Hoehen.Num() == 0)
	{
		Melde(TD_ZWEI(TDT(TEXT("Bauen nicht möglich: kein Boden unter der Plattform."), TEXT("Cannot build: no ground under the platform."))));
		Schuetze(false);
		return;
	}
	Hoehen.Sort();
	// Oberkante: Mittelwert der oberen Haelfte + 30 cm. Hoehere Stellen verschwinden im Fundament, tiefere bekommen Stapel
	float Summe = 0.f;
	int32 Anzahl = 0;
	for (int32 i = Hoehen.Num() / 2; i < Hoehen.Num(); ++i)
	{
		Summe += Hoehen[i];
		++Anzahl;
	}
	// Test 0.69.1: Gras schien durch die Fundamente -> 1 m hoeher, ein Rampenring fuehrt hinunter
	const float Oben = Summe / FMath::Max(1, Anzahl) + 130.f;
	const float FundamentOben = TDOberkante(Fundament, TDFundamentHoehe * 0.5f);

	// 2) Fundamente wie beim Bauen im Spiel (BeginSpawnBuildable, danach Lightweight)
	int32 Gesetzt = 0, Stapel = 0;
	for (int32 ix = 0; ix < TDPlattformKanten; ++ix)
	{
		for (int32 iy = 0; iy < TDPlattformKanten; ++iy)
		{
			const float CX = mBodenMitte.X - Halb + (ix + 0.5f) * TDFundament;
			const float CY = mBodenMitte.Y - Halb + (iy + 0.5f) * TDFundament;
			const float Tiefe = Oben - ZellMin[ix * TDPlattformKanten + iy];
			const int32 Lagen = FMath::Clamp(FMath::CeilToInt(Tiefe / TDFundamentHoehe), 1, 8);
			Stapel = FMath::Max(Stapel, Lagen);
			for (int32 k = 0; k < Lagen; ++k)
			{
				const FVector Ort(CX, CY, Oben - k * TDFundamentHoehe - FundamentOben);
				if (AFGBuildable* F = Bau->BeginSpawnBuildable(Fundament, FTransform(FRotator::ZeroRotator, Ort)))
				{
					F->SetBuiltWithRecipe(FundamentRezept);
					F->FinishSpawning(FTransform(FRotator::ZeroRotator, Ort));
					++Gesetzt;
				}
			}
		}
	}

	// 2b) Rampenring eine Reihe weiter draussen (je Seite 6) plus Ecken, Gefaelle nach aussen; darunter Fundamente bis zum Boden.
	// Test 0.69.5: 1-m- und 2-m-Rampen nebeneinander ergaben Stufen -> ein Rampentyp fuer den ganzen Ring (der groesste noetige).
	int32 Rampen = 0, Ecken = 0;
	FString RampeWie, EckWie;
	{
		static const TCHAR* RampeKlassen[] = {
			TEXT("/Game/FactoryGame/Buildable/Building/Ramp/Build_Ramp_8x1_01.Build_Ramp_8x1_01_C"),
			TEXT("/Game/FactoryGame/Buildable/Building/Ramp/Build_Ramp_8x2_01.Build_Ramp_8x2_01_C"),
			TEXT("/Game/FactoryGame/Buildable/Building/Ramp/Build_Ramp_8x4_01.Build_Ramp_8x4_01_C") };
		static const TCHAR* RampeRezepte[] = {
			TEXT("/Game/FactoryGame/Recipes/Buildings/Ramps/Recipe_Ramp_8x1_01.Recipe_Ramp_8x1_01_C"),
			TEXT("/Game/FactoryGame/Recipes/Buildings/Ramps/Recipe_Ramp_8x2_01.Recipe_Ramp_8x2_01_C"),
			TEXT("/Game/FactoryGame/Recipes/Buildings/Ramps/Recipe_Ramp_8x4_01.Recipe_Ramp_8x4_01_C") };
		// Eck-Rampe mit einer hohen Ecke (Variante _02; _01 hat drei hohe Ecken, Test 0.69.5)
		static const TCHAR* EckKlassen[] = {
			TEXT("/Game/FactoryGame/Buildable/Building/Ramp/Build_Ramp_Diagonal_8x1_02.Build_Ramp_Diagonal_8x1_02_C"),
			TEXT("/Game/FactoryGame/Buildable/Building/Ramp/Build_Ramp_Diagonal_8x2_02.Build_Ramp_Diagonal_8x2_02_C"),
			TEXT("/Game/FactoryGame/Buildable/Building/Ramp/Build_Ramp_Diagonal_8x4_02.Build_Ramp_Diagonal_8x4_02_C") };
		static const TCHAR* EckRezepte[] = {
			TEXT("/Game/FactoryGame/Recipes/Buildings/Ramps/Recipe_Ramp_Diagonal_8x1_02.Recipe_Ramp_Diagonal_8x1_02_C"),
			TEXT("/Game/FactoryGame/Recipes/Buildings/Ramps/Recipe_Ramp_Diagonal_8x2_02.Recipe_Ramp_Diagonal_8x2_02_C"),
			TEXT("/Game/FactoryGame/Recipes/Buildings/Ramps/Recipe_Ramp_Diagonal_8x4_02.Recipe_Ramp_Diagonal_8x4_02_C") };

		// Zellen des Rings: 4 Seiten x 6 und 4 Ecken; je Zelle Mitte, Richtung nach aussen, Gefaelle am Aussenrand, tiefster Boden
		struct FZelle { FVector2D C; FVector2D Aussen; bool bEcke; float Rand; float Tief; };
		TArray<FZelle> Zellen;
		const FVector2D Seiten[] = { FVector2D(1.f, 0.f), FVector2D(-1.f, 0.f), FVector2D(0.f, 1.f), FVector2D(0.f, -1.f) };
		for (const FVector2D& A : Seiten)
		{
			const FVector2D Quer(-A.Y, A.X);
			for (int32 i = 0; i < TDPlattformKanten; ++i)
			{
				Zellen.Add({ FVector2D(mBodenMitte) + A * (Halb + 0.5f * TDFundament) + Quer * (-Halb + (i + 0.5f) * TDFundament), A, false, 0.f, 0.f });
			}
		}
		for (const FVector2D& E : { FVector2D(1.f, 1.f), FVector2D(1.f, -1.f), FVector2D(-1.f, 1.f), FVector2D(-1.f, -1.f) })
		{
			Zellen.Add({ FVector2D(mBodenMitte) + E * (Halb + 0.5f * TDFundament), E, true, 0.f, 0.f });
		}
		float GefaelleMax = 0.f;
		for (FZelle& Z : Zellen)
		{
			FVector G;
			bool bH = false;
			FString W;
			Z.Rand = Oben - 100.f;
			Z.Tief = Oben;
			for (const FVector2D& O : { FVector2D(0.f, 0.f), FVector2D(-380.f, -380.f), FVector2D(380.f, -380.f), FVector2D(-380.f, 380.f), FVector2D(380.f, 380.f) })
			{
				if (Boden(Z.C.X + O.X, Z.C.Y + O.Y, Oben, G, bH, W))
				{
					Z.Tief = FMath::Min(Z.Tief, G.Z);
					// Aussenrand: Punkte auf der Seite nach aussen
					if (FVector2D::DotProduct(O, Z.Aussen) > 0.f)
					{
						Z.Rand = FMath::Min(Z.Rand, G.Z);
					}
				}
			}
			GefaelleMax = FMath::Max(GefaelleMax, Oben - Z.Rand);
		}
		const int32 r = GefaelleMax <= 130.f ? 0 : GefaelleMax <= 250.f ? 1 : 2;
		UClass* RKlasse = LoadClass<AFGBuildable>(nullptr, RampeKlassen[r]);
		UClass* RRezept = LoadClass<UFGRecipe>(nullptr, RampeRezepte[r]);
		UClass* EKlasse = LoadClass<AFGBuildable>(nullptr, EckKlassen[r]);
		UClass* ERezept = LoadClass<UFGRecipe>(nullptr, EckRezepte[r]);
		const FBox RBox = TDModellBox(RKlasse);
		const FBox EBox = TDModellBox(EKlasse);
		const bool bNachX = TDRampeSteigtNachX(RKlasse, RampeWie);
		RampeWie += FString::Printf(TEXT(", Typ 8x%d fuer den Ring (Gefaelle bis %.1f m)"), r == 0 ? 1 : r == 1 ? 2 : 4, GefaelleMax / 100.f);
		AFGLightweightBuildableSubsystem* Leicht = AFGLightweightBuildableSubsystem::Get(World);

		// Ecken: Drehung durch Ausprobieren finden (Variante _02 hat keine einfache Kollisionsform): Stueck setzen, Hoehen der vier
		// Ecken mit Strahlen messen; die hohe Ecke muss zur Plattform zeigen, sonst entfernen und 90 Grad weiterdrehen
		float EckDrehung = TNumericLimits<float>::Max();   // lokale Drehung, bei der die hohe Ecke nach -E zeigt (gilt fuer alle Ecken)
		auto SetzeFundamenteDarunter = [&](const FVector2D& C, float Unterkante, float Tief)
		{
			for (int32 k = 0; k < 8 && Unterkante > Tief; ++k)
			{
				const FVector FOrt(C.X, C.Y, Unterkante - FundamentOben);
				if (AFGBuildable* F = Bau->BeginSpawnBuildable(Fundament, FTransform(FRotator::ZeroRotator, FOrt)))
				{
					F->SetBuiltWithRecipe(FundamentRezept);
					F->FinishSpawning(FTransform(FRotator::ZeroRotator, FOrt));
					++Gesetzt;
				}
				Unterkante -= TDFundamentHoehe;
			}
		};
		for (const FZelle& Z : Zellen)
		{
			if (!Z.bEcke)
			{
				if (!RKlasse)
				{
					continue;
				}
				const FVector2D Innen = -Z.Aussen;
				float Gier = FMath::RadiansToDegrees(FMath::Atan2(Innen.Y, Innen.X)) + (bNachX ? 0.f : 180.f);
				const FVector Ort(Z.C.X, Z.C.Y, Oben - (RBox.IsValid ? RBox.Max.Z : 50.f));
				const FTransform T(FRotator(0.f, Gier, 0.f), Ort);
				if (AFGBuildable* R = Bau->BeginSpawnBuildable(RKlasse, T))
				{
					R->SetBuiltWithRecipe(RRezept);
					R->FinishSpawning(T);
					++Rampen;
				}
				SetzeFundamenteDarunter(Z.C, Ort.Z + (RBox.IsValid ? RBox.Min.Z : -50.f), Z.Tief);
				continue;
			}
			if (!EKlasse || !Leicht)
			{
				continue;
			}
			const FVector Ort(Z.C.X, Z.C.Y, Oben - (EBox.IsValid ? EBox.Max.Z : 50.f));
			const float Soll = FMath::RadiansToDegrees(FMath::Atan2(-Z.Aussen.Y, -Z.Aussen.X));   // Richtung zur Plattformmitte
			bool bGesetzt = false;
			for (int32 Versuch = 0; Versuch < 4 && !bGesetzt; ++Versuch)
			{
				const float Lokal = EckDrehung < TNumericLimits<float>::Max() ? EckDrehung : (45.f + 90.f * Versuch);
				const FTransform T(FRotator(0.f, Soll - Lokal, 0.f), Ort);
				FFactoryCustomizationData Farbe;
				FRuntimeBuildableInstanceData Daten(T, Farbe, ERezept, nullptr);
				const int32 Index = Leicht->AddFromBuildableInstanceData(EKlasse, Daten);
				// Hoehen innen (zur Plattform) und aussen messen
				float ZInnen = -TNumericLimits<float>::Max(), ZAussen = -TNumericLimits<float>::Max();
				for (const float Seite : { -1.f, 1.f })
				{
					const FVector2D P = Z.C + Z.Aussen * (Seite * 320.f);
					FHitResult Hit;
					FCollisionQueryParams Frage(TEXT("TDEcke"), true);
					if (World->LineTraceSingleByChannel(Hit, FVector(P.X, P.Y, Oben + 2000.f), FVector(P.X, P.Y, Oben - 2000.f), ECC_Visibility, Frage))
					{
						(Seite < 0.f ? ZInnen : ZAussen) = Hit.ImpactPoint.Z;
					}
				}
				// ohne Treffer (Kollision noch nicht da) laesst sich nichts pruefen -> erste Drehung behalten
				const bool bUngeprueft = ZInnen <= -TNumericLimits<float>::Max() && ZAussen <= -TNumericLimits<float>::Max();
				const bool bRichtig = bUngeprueft || ZInnen > ZAussen + 30.f;
				if (EckWie.Len() < 400)
				{
					EckWie += FString::Printf(TEXT("%s[%.0f: innen %.0f aussen %.0f]"), EckWie.IsEmpty() ? TEXT("") : TEXT(" "), Lokal, ZInnen - Oben, ZAussen - Oben);
				}
				if (bRichtig || EckDrehung < TNumericLimits<float>::Max())
				{
					EckDrehung = Lokal;
					bGesetzt = true;
					++Ecken;
				}
				else if (Index != INDEX_NONE)
				{
					Leicht->RemoveByInstanceIndex(EKlasse, Index);
				}
			}
			if (bGesetzt)
			{
				SetzeFundamenteDarunter(Z.C, Ort.Z + (EBox.IsValid ? EBox.Min.Z : -50.f), Z.Tief);
			}
		}
	}

	// 2c) Bewuchs im Umkreis von 60 m um den Kern raeumen
	const int32 Geraeumt = TDRaeumeBewuchs(World, FVector(mBodenMitte.X, mBodenMitte.Y, Oben), 6000.f);

	// 3) Kern in die Mitte
	const FVector KernOrt(mBodenMitte.X, mBodenMitte.Y, Oben);
	AFGBuildable* Kern = Bau->BeginSpawnBuildable(KernKlasse, FTransform(FRotator::ZeroRotator, KernOrt));
	if (Kern)
	{
		Kern->SetBuiltWithRecipe(KernRezept);
		Kern->FinishSpawning(FTransform(FRotator::ZeroRotator, KernOrt));
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Kernplatz %s gebaut: %d Fundamente (bis %d uebereinander), %d Rampen (%s), %d Ecken (%s), %d Pflanzen geraeumt, Oberkante %.0f, Fundament-Oberkante +%.0f, Kern %s"),
		*mId, Gesetzt, Stapel, Rampen, *RampeWie, Ecken, *EckWie, Geraeumt, Oben, FundamentOben, Kern ? *Kern->GetName() : TEXT("FEHLT"));
	// 01.12. (Befund D): Netz-Tasche unter der Plattform sperren
	if (ATDDefenseCore* KernTD = Cast<ATDDefenseCore>(Kern))
	{
		FString Wie;
		TDSperrePlattformTasche(KernTD, &Wie);
		UE_LOG(LogFicsitTD, Log, TEXT("Kernplatz %s: Plattform-Tasche %s"), *mId, *Wie);
	}

	// 4) Spieler auf die Plattform, Einsatz in der Stufe des Bioms
	if (Spieler)
	{
		Spieler->TeleportTo(KernOrt + FVector(-1600.f, 0.f, 300.f), FRotator::ZeroRotator, false, true);
		if (ACharacter* Figur = Cast<ACharacter>(Spieler))
		{
			Figur->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		}
	}
	Schuetze(false);
	Melde(TD_ZWEI(TDF(TEXT("%s: Plattform (6 x 6, bis %d übereinander, %d Fundamente) mit %d Rampen, %d Eckstücken und Abwehrkern gebaut, %d Pflanzen im Umkreis von 60 m geräumt."),
		TEXT("%s: platform (6 x 6, up to %d stacked, %d foundations) built with %d ramps, %d corner pieces and the Defense Core, %d plants cleared within 60 m."),
		*mId, Stapel, Gesetzt, Rampen, Ecken, Geraeumt)));
	mNeuerKern = Cast<ATDDefenseCore>(Kern);
	mWartetAufNetz = mNeuerKern.IsValid();
	mEinsatzWarten = 0;
	mNetzAufgefrischt = false;
	if (!mNeuerKern.IsValid())
	{
		Melde(TD_ZWEI(TDT(TEXT("Einsatz nicht gestartet: Kern fehlt."), TEXT("Operation not started: Core missing."))));
		return;
	}
	Melde(TD_ZWEI(TDT(TEXT("Warte auf das Navigationsnetz um den Kern, dann startet der Einsatz ..."), TEXT("Waiting for the navigation mesh around the Core, then the operation starts ..."))));
	Fortschritt(3);
	GetWorld()->GetTimerManager().SetTimer(mTimer, this, &UTDKernplatz::WarteNetzFuerEinsatz, 2.f, true, 2.f);
}

/**
 * 01.12. (Befund D, Marius: vor 0.14 beheben): Die Rampen und Ecken der Plattform sind Lightweight-Instanzen in gemeinsamen
 * Kollisionskomponenten (ULightweightCollisionComponent, eine je Modell, kartenweit). Das Netz sammelt ihre Geometrie nur, wenn die
 * Komponente im Navigations-Octree steht UND ihre dort eingetragenen Grenzen die Plattform abdecken. Messung 27.11.: in 2 von 6
 * Starts enden alle Wege am Boden unter der Plattform, Neu-Erzeugen des Gebiets (AddDirtyArea) aendert nichts - passt zu einer
 * Komponente, deren Octree-Eintrag fehlt oder veraltete Grenzen hat (die Engine cacht die Navigationsgrenzen der Instanzen).
 * Misst je Komponente im Gebiet: Instanzen dort, im Octree ja/nein, im Gebiet gefunden ja/nein. Mit bKorrigieren (Balance
 * Kernplatz.NetzBauteileAuffrischen) werden die Grenzen neu berechnet und die Komponente neu eingetragen.
 */
static FString TDBauteileImNetz(UWorld* World, const FBox& Gebiet, bool bKorrigieren, int32& OutFehlend)
{
	OutFehlend = 0;
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (!Nav || !World)
	{
		return TEXT("kein Netz");
	}
	TArray<FNavigationOctreeElement> ImGebiet;
	FNavigationOctreeFilter Filter;
	Filter.bIncludeGeometry = true;
	Nav->FindElementsInNavOctree(Gebiet, Filter, ImGebiet);
	TArray<FString> Teile;
	// Lauf 01.12. (zweiter Lauf): ueber die Komponentenlisten von Lightweight-Subsystem und Instanz-Manager fand sich nichts im Gebiet
	// (3 Komponenten in der ganzen Welt). Darum wie die Spielbau-Messung: senkrechte Strahlen auf Plattform, Rampenring und Ecken, je
	// getroffene Komponente die Eintragsbedingungen der Engine (UpdateComponentInNavOctree) und der Octree-Eintrag.
	const FVector Mitte = Gebiet.GetCenter();
	TArray<FVector2D> Proben;
	for (const float X : { -2800.f, -1200.f, 1200.f, 2800.f })
	{
		for (const float Y : { -2800.f, 0.f, 2800.f })
		{
			Proben.Add(FVector2D(X, Y));
			Proben.Add(FVector2D(Y, X));
		}
	}
	TMap<UPrimitiveComponent*, int32> Treffer;
	TMap<UPrimitiveComponent*, float> TrefferHoehe;
	int32 OhneTreffer = 0;
	for (const FVector2D& O : Proben)
	{
		FHitResult Hit;
		FCollisionQueryParams Frage(TEXT("TDBauteileNetz"), true);
		const FVector Von(Mitte.X + O.X, Mitte.Y + O.Y, Mitte.Z + 1500.f);
		const FVector Bis(Mitte.X + O.X, Mitte.Y + O.Y, Mitte.Z - 2500.f);
		if (World->LineTraceSingleByChannel(Hit, Von, Bis, ECC_Visibility, Frage) && Hit.GetComponent())
		{
			Treffer.FindOrAdd(Hit.GetComponent())++;
			TrefferHoehe.FindOrAdd(Hit.GetComponent()) = (Hit.ImpactPoint.Z - Mitte.Z) / 100.f;
		}
		else
		{
			++OhneTreffer;
		}
	}
	for (const TPair<UPrimitiveComponent*, int32>& Paar : Treffer)
	{
		UPrimitiveComponent* C = Paar.Key;
		const AActor* Eigner = C->GetOwner();
		const FNavigationElementHandle Griff(C);
		const bool bImOctree = Nav->GetNavOctreeIdForElement(Griff) != nullptr;
		bool bGefunden = false;
		for (const FNavigationOctreeElement& E : ImGebiet)
		{
			if (E.GetSourceElement()->GetHandle() == Griff)
			{
				bGefunden = true;
				break;
			}
		}
		const bool bRelevant = C->IsNavigationRelevant();
		const bool bGelaende = Eigner && !Eigner->IsA<AFGBuildable>() && !Cast<UInstancedStaticMeshComponent>(C) && C->GetClass()->GetName().Contains(TEXT("Landscape"));
		if (!bGelaende && (!bImOctree || !bGefunden))
		{
			++OutFehlend;
		}
		UInstancedStaticMeshComponent* Ism = Cast<UInstancedStaticMeshComponent>(C);
		TArray<FTransform> Hier;
		if (Ism)
		{
			for (int32 i = 0; i < Ism->GetInstanceCount(); ++i)
			{
				FTransform T;
				if (Ism->GetInstanceTransform(i, T, true) && Gebiet.IsInside(T.GetLocation()))
				{
					Hier.Add(T);
				}
			}
		}
		const UStaticMeshComponent* Sm = Cast<UStaticMeshComponent>(C);
		const UStaticMesh* Modell = Sm ? Sm->GetStaticMesh() : nullptr;
		Teile.Add(FString::Printf(TEXT("%s/%s (%s) %dx getroffen bei %+.1f m, %s, Besitzer %s (fertig %s, wirksam %s), Relevanz gecacht %s / jetzt %s, kann wirken %s, angemeldet %s, im Octree %s, im Gebiet %s"),
			*C->GetClass()->GetName(), *C->GetName(), Modell ? *Modell->GetName() : TEXT("-"), Paar.Value, TrefferHoehe.FindRef(C),
			Ism ? *FString::Printf(TEXT("%d/%d Instanzen im Gebiet"), Hier.Num(), Ism->GetInstanceCount()) : TEXT("keine Instanzen"),
			Eigner ? *Eigner->GetClass()->GetName() : TEXT("-"),
			Eigner && Eigner->HasActorRegisteredAllComponents() ? TEXT("ja") : TEXT("NEIN"),
			Eigner && Eigner->IsComponentRelevantForNavigation(C) ? TEXT("ja") : TEXT("NEIN"),
			C->bNavigationRelevant ? TEXT("ja") : TEXT("NEIN"), bRelevant ? TEXT("ja") : TEXT("NEIN"),
			C->CanEverAffectNavigation() ? TEXT("ja") : TEXT("NEIN"), C->IsRegistered() ? TEXT("ja") : TEXT("NEIN"),
			bImOctree ? TEXT("ja") : TEXT("NEIN"), bGefunden ? TEXT("ja") : TEXT("NEIN")));
		if (bKorrigieren && bRelevant && !bGelaende)
		{
			// Grenzen neu berechnen (die Engine verwirft dabei den Cache) und das Gebiet der Instanzen schmutzig machen; fehlt der
			// Eintrag ganz, die Komponente neu anmelden
			if (Ism && Hier.Num() > 0)
			{
				Ism->PartialNavigationUpdates(Hier, true);
			}
			if (!bImOctree)
			{
				FNavigationSystem::UpdateComponentData(*C);
			}
		}
	}
	Teile.Add(FString::Printf(TEXT("%d von %d Strahlen ohne Treffer, %d Eintraege im Octree-Gebiet"), OhneTreffer, Proben.Num(), ImGebiet.Num()));
	return FString::Join(Teile, TEXT("; "));
}

void UTDKernplatz::WarteNetzFuerEinsatz()
{
	ATDDefenseCore* Kern = mNeuerKern.Get();
	// 05.12. (K5): auf einer Karte zaehlt nur der Weg im Graben - die Probe misst ihn (voller Weg vom ersten Eingang zum Kern,
	// Neu-Erzeugung alle Kernplatz.NetzAuffrischTakt s, Abbruch nach Karte.NetzWarteMax). Die 8 Richtungen aus 100 m passen hier nicht.
	const bool bKarte = Kern && Kern->IstKartenKern();
	if (bKarte)
	{
		const int32 Netz = TDKartenProbe::NetzStand(GetWorld());
		if (Netz < 0)
		{
			++mEinsatzWarten;
			return;
		}
		UE_LOG(LogFicsitTD, Log, TEXT("Karte %s: Netz %s nach %d s, starte Einsatz"), *Kern->mLaufKarte, Netz == 1 ? TEXT("bereit") : TEXT("NICHT bereit"), mEinsatzWarten * 2);
	}
	const int32 Auf = bKarte ? 16 : NetzPunkte();
	// 23.11. (Nachtest Gegencheck: Fels-S8 blieb nach dem Start bis 5 min ohne vollen Weg, erst gebaute Tuerme frischten das Netz auf):
	// bis zu Kernplatz.NetzWarteSekunden warten (vorher 60 s)
	const int32 MaxTakte = FMath::Max(1, FMath::RoundToInt(TDBalance::Wert(TEXT("Kernplatz.NetzWarteSekunden"), 120.f) / 2.f));
	if (!bKarte && Kern && Auf < 14 && ++mEinsatzWarten < MaxTakte)
	{
		return;
	}
	// 0.9.4 (Selbsttest 09.11.: nach dem Start bis 4 min "0 von 16 Richtungen begehbar", alle Wege teilweise): das Netz liegt draussen,
	// ist aber noch nicht mit der neuen Plattform verbunden. Erst ein Bau oder der Wellenstart frischt es auf. Darum hier pruefen, ob aus
	// 100 m ein voller Weg zum Kern fuehrt, sonst das Gebiet um die Plattform einmal neu erzeugen lassen und weiter warten (hoechstens 60 s).
	if (!bKarte && Kern && mEinsatzWarten < MaxTakte)
	{
		bool bVerbunden = false;
		// 27.11. (Befund D, Testfenster 5: Fels-S8 nach 60 s nicht verbunden, in 2 von 2 Release-Laeufen; Ursache offen): je Richtung
		// festhalten, ob der Weg voll ist und wie weit vor dem Kern ein Teilweg endet - Messzeile fuer den Plan Fels-S8-Netz
		TArray<FString> Mess;
		for (int32 r = 0; r < 8 && !bVerbunden; ++r)
		{
			bool bVoll = false;
			const TArray<FVector> Weg = UTDGegnerHirn::BerechneWeg(GetWorld(), Kern->GetActorLocation() + FRotator(0.f, 45.f * r, 0.f).Vector() * 10000.f, Kern, &bVoll);
			bVerbunden = bVoll;
			Mess.Add(bVoll ? FString::Printf(TEXT("r%d voll"), r)
				: Weg.Num() >= 2 ? FString::Printf(TEXT("r%d Teilweg %d Punkte, endet %.0f m vor dem Kern (Hoehe %+.1f m)"), r, Weg.Num(), FVector::Dist2D(Weg.Last(), Kern->GetActorLocation()) / 100.f, (Weg.Last().Z - Kern->GetActorLocation().Z) / 100.f)
				: FString::Printf(TEXT("r%d kein Weg"), r));
		}
		if (!bVerbunden)
		{
			UNavigationSystemV1* NavMess = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
			// zweite Messrunde (27.11. nachmittags, 2 von 6 Starts ohne Anbindung, Netz ab 38 s ruhig): liegt der Kern selbst auf dem Netz?
			// Eng = Netz auf der Plattform unter dem Kern, weit = die Projektion, mit der die Frontsuche rechnet (Versatz zeigt, wohin sie faellt)
			FNavLocation KernEng, KernWeit;
			const FVector KernOrt = Kern->GetActorLocation();
			const bool bEng = NavMess && NavMess->ProjectPointToNavigation(KernOrt, KernEng, FVector(150.f, 150.f, 300.f));
			const bool bWeit = NavMess && NavMess->ProjectPointToNavigation(KernOrt, KernWeit, FVector(1200.f, 1200.f, 1000.f));
			UE_LOG(LogFicsitTD, Log, TEXT("Kernplatz Netz-Messung nach %d s: %d/16 Punkte auf dem Netz, Umbau %s, %d Auftraege, Kern auf dem Netz %s, weite Projektion %s | %s"), mEinsatzWarten * 2, Auf,
				NavMess && NavMess->IsNavigationBuildInProgress() ? TEXT("laeuft") : TEXT("ruht"), NavMess ? NavMess->GetNumRemainingBuildTasks() : -1,
				bEng ? *FString::Printf(TEXT("ja (Hoehe %+.1f m)"), (KernEng.Location.Z - KernOrt.Z) / 100.f) : TEXT("NEIN"),
				bWeit ? *FString::Printf(TEXT("%.1f m seitlich, Hoehe %+.1f m"), FVector::Dist2D(KernWeit.Location, KernOrt) / 100.f, (KernWeit.Location.Z - KernOrt.Z) / 100.f) : TEXT("keine"),
				*FString::Join(Mess, TEXT(", ")));
			// 23.11.: nicht nur einmal - ein Umbau sehr frueh nach dem Bau bindet die Plattform manchmal nicht an (Fels-S8, 3 von 7 Laeufen).
			// Alle Kernplatz.NetzAuffrischTakt s erneut, bis ein voller Weg da ist.
			const int32 Takt = FMath::Max(1, FMath::RoundToInt(TDBalance::Wert(TEXT("Kernplatz.NetzAuffrischTakt"), 20.f) / 2.f));
			if (!mNetzAufgefrischt || mEinsatzWarten % Takt == 0)
			{
				mNetzAufgefrischt = true;
				// 01.12. (Befund D): erst die Bauteile der Plattform im Octree messen und (Schalter) neu eintragen, dann das Gebiet neu erzeugen
				const FBox Gebiet = FBox::BuildAABB(Kern->GetActorLocation(), FVector(6000.f, 6000.f, 3000.f));
				const bool bKorrigieren = TDBalance::Wert(TEXT("Kernplatz.NetzBauteileAuffrischen"), 0.f) > 0.5f;
				int32 Fehlend = 0;
				const FString Bauteile = TDBauteileImNetz(GetWorld(), Gebiet, bKorrigieren, Fehlend);
				UE_LOG(LogFicsitTD, Log, TEXT("Kernplatz Bauteile im Netz nach %d s: %d ohne passenden Octree-Eintrag%s | %s"), mEinsatzWarten * 2, Fehlend,
					bKorrigieren ? TEXT(", neu eingetragen") : TEXT(" (Korrektur aus)"), *Bauteile);
				if (UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
				{
					Nav->AddDirtyArea(Gebiet, ENavigationDirtyFlag::All);
				}
				UE_LOG(LogFicsitTD, Log, TEXT("Kernplatz: kein voller Weg aus 100 m zum Kern - Netz um die Plattform wird neu erzeugt (nach %d s)"), mEinsatzWarten * 2);
			}
			++mEinsatzWarten;
			return;
		}
	}
	GetWorld()->GetTimerManager().ClearTimer(mTimer);
	UTDEinsatzSubsystem* Einsatz = GetWorld()->GetSubsystem<UTDEinsatzSubsystem>();
	if (!Kern || !Einsatz)
	{
		Melde(TD_ZWEI(TDT(TEXT("Einsatz nicht gestartet: Kern fehlt."), TEXT("Operation not started: Core missing."))));
		return;
	}
	{
		// 01.12. (Befund D): dieselbe Messung beim Start, ohne Korrektur - Vergleich verbundener und nicht verbundener Starts
		int32 Fehlend = 0;
		const FString Bauteile = TDBauteileImNetz(GetWorld(), FBox::BuildAABB(Kern->GetActorLocation(), FVector(6000.f, 6000.f, 3000.f)), false, Fehlend);
		UE_LOG(LogFicsitTD, Log, TEXT("Kernplatz Bauteile im Netz beim Start: %d ohne passenden Octree-Eintrag | %s"), Fehlend, *Bauteile);
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Kernplatz: Netz nach %d s an %d/16 Punkten, starte Einsatz"), mEinsatzWarten * 2, Auf);
	if (UTDWaveSubsystem* Waves = GetWorld()->GetSubsystem<UTDWaveSubsystem>())
	{
		Waves->VerwerfeFronten();   // Fronten mit dem fertigen Netz neu suchen
	}
	TArray<FString> Meldungen;
	// 0.77 Marius: 50 Wellen Standard; 0.11 Endlos-Wellen: 0 = ohne Ende (Countdown und eine Front setzt Starte)
	// 0.11 (Gegencheck Einsatz, Marius 16.11.): Stufe aus der Auswahl "Stufe", Standard nach Startort
	const int32 Stufe = GewaehlteStufe(this, mStufe);
	if (Stufe != mStufe)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Kernplatz: Stufe %s gewaehlt (Startort waere %s)"), TDStufenNamen[Stufe], TDStufenNamen[FMath::Clamp(mStufe, 0, 3)]);
	}
	// 0.14 (E6, O2): gedeckelte Stufe ansagen (Startort oder Auswahl wollte mehr, als das Profil freigibt)
	if (const int32 Wunsch = GewuenschteStufe(this, mStufe); Wunsch > Stufe)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Stufen-Sperre: %s gewuenscht, frei bis %s - der Lauf startet auf %s"), *TDStufeAnzeige(Wunsch), *TDStufeAnzeige(Stufe), *TDStufeAnzeige(Stufe));
		Meldungen.Add(bKarte
			? TDF(TEXT("Stufe %s ist auf Karten noch gesperrt (frei nach einem Kartensieg auf der Stufe darunter): dieser Lauf läuft auf %s."),
				TEXT("Difficulty %s is still locked on maps (unlocks after winning a map on the difficulty below): this run uses %s."), *TDStufeAnzeige(Wunsch), *TDStufeAnzeige(Stufe))
			: TDF(TEXT("Stufe %s ist noch gesperrt (frei nach einem Einsatz-Sieg auf der Stufe darunter): dieser Lauf läuft auf %s."),
				TEXT("Difficulty %s is still locked (unlocks after winning an Operation on the difficulty below): this run uses %s."), *TDStufeAnzeige(Wunsch), *TDStufeAnzeige(Stufe)));
	}
	if (Stufe >= 2)
	{
		Meldungen.Add(TDF(TEXT("Stufe %s ist noch ungetestet: nur in der Simulation eingestellt, ein ganzer Lauf im Spiel steht aus. Rückmeldungen helfen!"),
			TEXT("Difficulty %s is still untested: only tuned in the simulation, a full run in the game is still missing. Feedback helps!"), *TDStufeAnzeige(Stufe)));
	}
	Kern->mLaufPlatz = mId;
	mWartetAufNetz = false;   // ab jetzt sperrt der laufende Einsatz die Plattform
	const FTDKartenDaten* LaufKarte = bKarte ? TDKarten::Finde(Kern->mLaufKarte) : nullptr;
	Einsatz->Starte(Kern, Stufe, IstEndlos(this) ? 0 : LaufKarte ? LaufKarte->Wellen : TDBalance::Ganz(TEXT("Einsatz.WellenStandard"), 50), mSpieler.Get(), Meldungen);
	for (const FString& M : Meldungen)
	{
		Melde(M);
	}
	Fortschritt(4);
	// 0.15 K5 (Marius 05.12.: "Bis K11 weglassen"): Die Begruessung ist eine feste Aufnahme mit dem Satz zum Bohrbeben
	// (60 m ohne Fabrik). Auf Karten stimmt er nicht; eine eigene Karten-Ansage kommt mit den Karten-Ansagen in K11.
	if (bKarte)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("ADA-Begruessung: auf Karten ausgelassen (eigene Ansage folgt in K11)"));
	}
	else
	{
		SpieleBegruessung(this, mSpieler.Get());
	}
}

bool UTDKernplatz::SpieleBegruessung(const UObject* WorldContext, APawn* Spieler)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	// 0.69.5: Sprachausgabe je Sprache (Spielsprache Deutsch -> _de, sonst _en); das Spiel spielt Nachrichten nur mit Ton ab
	// 0.10.1: dieselbe Sprachwahl wie alle Mod-Texte (beachtet den Testschalter -TDSprache=en; vorher pruefte ReleaseEn nur den deutschen Ton)
	const bool bDeutsch = !TDSprache::Englisch();
	UFGMessage* Nachricht = LoadObject<UFGMessage>(nullptr, bDeutsch ? TEXT("/FicsitTD/Narrative/MSG_TD_Begruessung_de.MSG_TD_Begruessung_de")
		: TEXT("/FicsitTD/Narrative/MSG_TD_Begruessung_en.MSG_TD_Begruessung_en"));
	const APlayerController* PC = Spieler ? Cast<APlayerController>(Spieler->GetController()) : (World ? World->GetFirstPlayerController() : nullptr);
	const AFGHUD* Hud = PC ? Cast<AFGHUD>(PC->GetHUD()) : nullptr;
	UFGGameUI* Oberflaeche = Hud ? Hud->GetGameUI() : nullptr;
	if (!Nachricht || !Oberflaeche)
	{
		UE_LOG(LogFicsitTD, Warning, TEXT("ADA-Begruessung nicht moeglich: Nachricht %d, Spiel-Oberflaeche %d"), Nachricht != nullptr, Oberflaeche != nullptr);
		return false;
	}
	// TryPlayMessages ist privat -> direkt in die Warteschlange der Spiel-Oberflaeche (wie Client_ForwardMessagesToGameUI)
	Oberflaeche->AddPendingMessages({ Nachricht });
	// 0.69.10: Ton ueber die Unreal-Audioengine (Mod-Soundbanks lehnt Wwise in 1.2.5 mit Fehler 92 ab, Unreal-Audio ist seit 1.2.4.1
	// wieder aktiv). Die Nachricht liefert Titel und Untertitel im Takt der Aufnahme.
	if (USoundBase* Ton = LoadObject<USoundBase>(nullptr, bDeutsch ? TEXT("/FicsitTD/Audio/SW_TD_Begruessung_de.SW_TD_Begruessung_de")
		: TEXT("/FicsitTD/Audio/SW_TD_Begruessung_en.SW_TD_Begruessung_en")))
	{
		UGameplayStatics::PlaySound2D(World ? World : Spieler->GetWorld(), Ton, 1.f, 1.f, 0.f, nullptr, nullptr, true);
		TDAda::Belege(World ? World : Spieler->GetWorld(), Ton->GetDuration());   // 16.11.: Ansagen warten auf das Ende der Begruessung
		UE_LOG(LogFicsitTD, Log, TEXT("ADA-Begruessung: Ton %s (%.1f s) ueber Unreal-Audio"), *Ton->GetName(), Ton->GetDuration());
	}
	UE_LOG(LogFicsitTD, Log, TEXT("ADA-Begruessung abgespielt (%d Untertitel)"), Nachricht->GetSubtitles().Num());
	return true;
}

FString UTDKernplatz::PruefeWwiseInitBank()
{
	// Test 0.69.6: Bank mit Projekt-ID 3134 (FicsIt-Networks, CL 502094) weiter mit Fehler 92 abgelehnt -> echte ID des Spiels auslesen
	int32 Banken = 0;
	for (TObjectIterator<UAkInitBank> It; It; ++It)
	{
		if (It->HasAnyFlags(RF_ClassDefaultObject))
		{
			continue;
		}
		++Banken;
		const FString Name = It->GetPathName();
		It->InitBankCookedData.PackagedFile.GetFullFileToPtr([Name, Bank = TWeakObjectPtr<UAkInitBank>(*It)](bool bOk, const uint8* Ptr, int64 Groesse)
		{
			if (bOk && Ptr && Groesse >= 28 && FMemory::Memcmp(Ptr, "BKHD", 4) == 0)
			{
				uint32 Version = 0, Projekt = 0;
				FMemory::Memcpy(&Version, Ptr + 8, 4);
				FMemory::Memcpy(&Projekt, Ptr + 24, 4);
				FString Hex;
				for (int32 i = 0; i < FMath::Min<int64>(72, Groesse); ++i)
				{
					Hex += FString::Printf(TEXT("%02X "), Ptr[i]);
				}
				UE_LOG(LogFicsitTD, Log, TEXT("Wwise-Init-Bank %s: Bankversion %u, Projekt-ID %u (%lld Bytes), Kopf %s"), *Name, Version, Projekt, Groesse, *Hex);
			}
			else
			{
				UE_LOG(LogFicsitTD, Warning, TEXT("Wwise-Init-Bank %s: nicht lesbar (ok %d, %lld Bytes)"), *Name, bOk, Groesse);
			}
			if (Ptr && Bank.IsValid())
			{
				Bank->InitBankCookedData.PackagedFile.DeallocateMemory(Ptr, Groesse, false, NAME_None, NAME_None);
			}
		}, false, NAME_None, NAME_None, NAME_None);
	}
	return FString::Printf(TEXT("%d Init-Bank(en) gefunden, Projekt-ID steht gleich im Log (Wwise-Init-Bank ...)."), Banken);
}

bool UTDKernplatz::TowerDefenseAn(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const USessionSettingsManager* Einstellungen = World ? World->GetSubsystem<USessionSettingsManager>() : nullptr;
	// 0.10.1: Auswahl "Spielmodus" (FicsitTD.ModusInt); die alte Ankreuzbox zaehlt weiter, falls ein Stand sie noch traegt
	// 0.11: Endlos-Wellen (2) ist ebenfalls ein TD-Spiel
	if (!Einstellungen)
	{
		return false;
	}
	const int32 Modus = Einstellungen->GetIntOptionValue(UTDGameInstanceModule::ModusId);
	return Modus == ETDModus::Einsatz || Modus == ETDModus::Endlos || Modus == ETDModus::Karten || Einstellungen->GetBoolOptionValue(UTDGameInstanceModule::TowerDefenseId);
}

bool UTDKernplatz::IstKarten(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const USessionSettingsManager* Einstellungen = World ? World->GetSubsystem<USessionSettingsManager>() : nullptr;
	return Einstellungen && Einstellungen->GetIntOptionValue(UTDGameInstanceModule::ModusId) == ETDModus::Karten;
}

const FTDKartenDaten* UTDKernplatz::ErsteSpielkarte()
{
	for (int32 i = 0; i < TDKarten::Anzahl(); ++i)
	{
		const FTDKartenDaten* K = TDKarten::Nach(i);
		if (K && K->bOrtFest && !K->bNurEntwickler)
		{
			return K;
		}
	}
	return nullptr;
}

bool UTDKernplatz::IstEndlos(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const USessionSettingsManager* Einstellungen = World ? World->GetSubsystem<USessionSettingsManager>() : nullptr;
	return Einstellungen && Einstellungen->GetIntOptionValue(UTDGameInstanceModule::ModusId) == ETDModus::Endlos;
}

bool UTDKernplatz::IstAbwehr(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const USessionSettingsManager* Einstellungen = World ? World->GetSubsystem<USessionSettingsManager>() : nullptr;
	return Einstellungen && Einstellungen->GetIntOptionValue(UTDGameInstanceModule::ModusId) == ETDModus::Abwehr;
}

bool UTDKernplatz::SetzeModusAbwehr(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	USessionSettingsManager* Einstellungen = World ? World->GetSubsystem<USessionSettingsManager>() : nullptr;
	if (!Einstellungen)
	{
		return false;
	}
	Einstellungen->ForceSetOptionValue(UTDGameInstanceModule::ModusId, FVariant(static_cast<int32>(ETDModus::Abwehr)), Einstellungen);
	if (ATDZustand* Zustand = ATDZustand::Get(World))
	{
		Zustand->UebernimmEinstellungen();   // 0.14 (E3): vom Mod gesetzt, nicht von einem Mitspieler
	}
	const bool bOk = Einstellungen->GetIntOptionValue(UTDGameInstanceModule::ModusId) == ETDModus::Abwehr;
	UE_LOG(LogFicsitTD, Log, TEXT("Spielmodus nachtraeglich auf Freies Spiel mit Abwehr gesetzt: %s"), bOk ? TEXT("ok") : TEXT("FEHLGESCHLAGEN"));
	return bOk;
}

static bool GTDSpielersicht = false;

bool UTDKernplatz::Entwicklermodus()
{
	static const bool bEntwickler = FParse::Param(FCommandLine::Get(), TEXT("TDEntwickler"))
		|| FPaths::FileExists(FPaths::ProjectSavedDir() / TEXT("FicsitTD") / TEXT("Entwickler.txt"));
	return bEntwickler && !GTDSpielersicht;
}

void UTDKernplatz::SetzeSpielersicht(bool bAn)
{
	GTDSpielersicht = bAn;
	UE_LOG(LogFicsitTD, Log, TEXT("Spielersicht %s: Entwicklermodus jetzt %s"), bAn ? TEXT("an") : TEXT("aus"), Entwicklermodus() ? TEXT("an") : TEXT("aus"));
}

bool UTDKernplatz::IstSpielersicht()
{
	return GTDSpielersicht;
}

int32 UTDKernplatz::GewuenschteStufe(const UObject* WorldContext, int32 OrtStufe)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const USessionSettingsManager* Einstellungen = World ? World->GetSubsystem<USessionSettingsManager>() : nullptr;
	const int32 Wahl = Einstellungen ? Einstellungen->GetIntOptionValue(UTDGameInstanceModule::StufeId) : 0;
	return Wahl >= 1 && Wahl <= 4 ? Wahl - 1 : FMath::Clamp(OrtStufe, 0, 3);
}

int32 UTDKernplatz::FreieStufe(const UObject* WorldContext, bool* bOutNotausgang)
{
	return FreieStufeFuer(WorldContext, IstKarten(WorldContext), bOutNotausgang);
}

int32 UTDKernplatz::FreieStufeFuer(const UObject* WorldContext, bool bKarten, bool* bOutNotausgang)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const USessionSettingsManager* Einstellungen = World ? World->GetSubsystem<USessionSettingsManager>() : nullptr;
	const bool bNotausgang = Einstellungen && Einstellungen->GetIntOptionValue(UTDGameInstanceModule::AlleStufenId) == 1;
	if (bOutNotausgang)
	{
		*bOutNotausgang = bNotausgang;
	}
	if (bNotausgang)
	{
		return 3;
	}
	UTDProfil* Profil = UTDProfil::Get(WorldContext);
	// im Selbsttest (Testprofil, meist leer) ist die Sperre aus, damit Messplaene auf Hart und Albtraum weiterlaufen;
	// Plaene, die die Sperre pruefen, schalten sie mit Selbsttest.StufenSperre = 1 ein
	if (Profil && Profil->IstTestprofil() && TDBalance::Wert(TEXT("Selbsttest.StufenSperre"), 0.f) <= 0.f)
	{
		return 3;
	}
	// 05.12. (K5, Entscheidung 11a vom 03.12.): Karten haben eine eigene Sperre - Einsatz-Siege schalten dort nichts frei und umgekehrt
	return Profil ? Profil->HoechsteFreieStufe(bKarten ? TEXT("Karten") : TEXT("Einsatz")) : 3;   // ohne Profil (kein Spiel-Objekt) nichts sperren
}

int32 UTDKernplatz::GewaehlteStufe(const UObject* WorldContext, int32 OrtStufe)
{
	// 0.14 (E6, Marius 25./26.11.): Hart erst nach einem Einsatz-Sieg auf Normal, Albtraum nach einem Sieg auf Hart - fuer Einsatz
	// und Endlos. Auswahl und Startort werden auf die hoechste freie Stufe gedeckelt (O2), im Koop zaehlt das Profil des Hosts (O3).
	const int32 Wunsch = GewuenschteStufe(WorldContext, OrtStufe);
	return FMath::Min(Wunsch, FreieStufe(WorldContext));
}

bool UTDKernplatz::ModAktiv(const UObject* WorldContext)
{
	if (TowerDefenseAn(WorldContext) || IstAbwehr(WorldContext))
	{
		return true;
	}
	// von Hand gestartet (nur Entwicklermodus: /td einsatz start, /td kern start; Selbsttests) - Spieler kommen in Modus 0
	// nicht dorthin, weil der Knopf "Einsatz starten" und das Kern-Rezept ohne Modus fehlen
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UTDEinsatzSubsystem* Einsatz = World ? World->GetSubsystem<UTDEinsatzSubsystem>() : nullptr;
	const UTDWaveSubsystem* Waves = World ? World->GetSubsystem<UTDWaveSubsystem>() : nullptr;
	return (Einsatz && Einsatz->IstAktiv()) || (Waves && Waves->LaeuftKernVerteidigung());
}

bool UTDKernplatz::SetzeModusEinsatz(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	USessionSettingsManager* Einstellungen = World ? World->GetSubsystem<USessionSettingsManager>() : nullptr;
	if (!Einstellungen)
	{
		return false;
	}
	// ForceSet: ohne Apply-Zyklus; SML schreibt den Wert in die GameMode-Optionen (OnOptionUpdated), damit er mitgespeichert wird
	Einstellungen->ForceSetOptionValue(UTDGameInstanceModule::ModusId, FVariant(static_cast<int32>(ETDModus::Einsatz)), Einstellungen);
	if (ATDZustand* Zustand = ATDZustand::Get(World))
	{
		Zustand->UebernimmEinstellungen();   // 0.14 (E3): vom Mod gesetzt, nicht von einem Mitspieler
	}
	const bool bOk = Einstellungen->GetIntOptionValue(UTDGameInstanceModule::ModusId) == ETDModus::Einsatz;
	UE_LOG(LogFicsitTD, Log, TEXT("Spielmodus nachtraeglich auf Einsatz gesetzt: %s"), bOk ? TEXT("ok") : TEXT("FEHLGESCHLAGEN"));
	return bOk;
}

void UTDKernplatz::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (!InWorld.IsGameWorld() || InWorld.GetNetMode() == NM_Client)
	{
		return;
	}
	InWorld.GetTimerManager().SetTimer(mStartTimer, this, &UTDKernplatz::PruefeTDStart, 2.f, true, 5.f);
}

void UTDKernplatz::PruefeTDStart()
{
	UWorld* World = GetWorld();
	if (!TowerDefenseAn(this))
	{
		World->GetTimerManager().ClearTimer(mStartTimer);
		return;
	}
	for (TActorIterator<ATDDefenseCore> It(World); It; ++It)
	{
		// Kern steht schon (geladener Spielstand oder bereits gebaut): nichts zu tun
		World->GetTimerManager().ClearTimer(mStartTimer);
		return;
	}
	if (mBauen || mNeuerKern.IsValid())
	{
		return;
	}
	// 16.11. (Nachpruefung E1, Marius): nach "Einsatz beenden" kein neuer Kernplatz, auch wenn der Kern abgerissen ist
	if (const ATDSpielstand* Stand = ATDSpielstand::Get(this))
	{
		if (Stand->mEinsatzBeendet)
		{
			World->GetTimerManager().ClearTimer(mStartTimer);
			UE_LOG(LogFicsitTD, Log, TEXT("Kernplatz: Einsatz in diesem Spielstand beendet - kein neuer Kernplatz"));
			return;
		}
	}
	// 18.11. (Standard Einsatz): eine bestehende Welt ohne Abwehrkern (Spielstand ohne gespeicherten Modus, z. B. die Fabrik eines
	// Spielers, der den Mod gerade installiert hat) bekommt sonst den Standard Einsatz - HUB gesperrt, Plattform in der Fabrik.
	// Merkmal: schon Bauten des Spielers in der Welt (ein neues Spiel hat hier noch keine). Dann Modus Aus und Hinweis.
	if (TDBalance::Wert(TEXT("Spielmodus.BestehendeWeltAus"), 1.f) > 0.f)
	{
		int32 Bauten = 0;
		for (TActorIterator<AFGBuildable> It(World); It && Bauten < 3; ++It)
		{
			if (!It->GetClass()->GetPathName().StartsWith(TEXT("/FicsitTD/")))
			{
				++Bauten;
			}
		}
		if (Bauten > 0)
		{
			World->GetTimerManager().ClearTimer(mStartTimer);
			if (USessionSettingsManager* Einstellungen = World->GetSubsystem<USessionSettingsManager>())
			{
				Einstellungen->ForceSetOptionValue(UTDGameInstanceModule::ModusId, FVariant(static_cast<int32>(ETDModus::Aus)), Einstellungen);
			}
			if (ATDZustand* Zustand = ATDZustand::Get(World))
			{
				Zustand->UebernimmEinstellungen();
			}
			UE_LOG(LogFicsitTD, Log, TEXT("Kernplatz: bestehende Welt ohne Abwehrkern (Bauten vorhanden) - Spielmodus auf Aus gesetzt"));
			Melde(TD_ZWEI(TDT(TEXT("FICSIT Tower Defense ist in diesem Spielstand aus (bestehende Welt ohne Abwehrkern). Für einen Einsatz ein neues Spiel starten. Nur Türme und Abwehr ohne Wellen: /td modus abwehr"),
				TEXT("FICSIT Tower Defense is off in this save (existing world without a Defense Core). Start a new game for an operation. Turrets and defense without waves only: /td modus abwehr"))));
			return;
		}
	}
	const APlayerController* PC = World->GetFirstPlayerController();
	APawn* Spieler = PC ? PC->GetPawn() : nullptr;
	const ACharacter* Figur = Cast<ACharacter>(Spieler);
	// erst, wenn der Spieler 6 s lang zu Fuss unterwegs ist (nach Landung bzw. Intro)
	if (!Figur || Figur->GetCharacterMovement()->MovementMode != MOVE_Walking)
	{
		mStehtSeit = 0;
		return;
	}
	// 18.11. (Startfenster): vor dem ersten Kernplatz Spielmodus und Stufe im eigenen Fenster waehlen lassen - nicht im Selbsttest
	// (der Plan setzt beides ueber die Sitzungseinstellungen), nicht wenn schon gewaehlt. Sobald der Spieler zu Fuss ist (ohne die 6 s).
	if (TDBalance::Wert(TEXT("Spielmodus.Startfenster"), 1.f) > 0.f)
	{
		const UTDAutotest* Test = World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<UTDAutotest>() : nullptr;
		const ATDSpielstand* Stand = ATDSpielstand::Get(this);
		if (!(Test && Test->LaeuftPlan()) && Stand && !Stand->mModusGewaehlt)
		{
			if (!mStartfenster)
			{
				OeffneStartfenster();
			}
			return;
		}
	}
	if (++mStehtSeit < 3)
	{
		return;
	}
	World->GetTimerManager().ClearTimer(mStartTimer);
	// 05.12. (K5): Spielmodus Karten - die gewaehlte Karte an ihrem festen Ort, der Startort des Spiels zaehlt nicht
	if (IstKarten(this))
	{
		FString Id = sVorgabeKarte;
		sVorgabeKarte.Reset();
		if (Id.IsEmpty())
		{
			if (const ATDSpielstand* Stand = ATDSpielstand::Get(this))
			{
				Id = Stand->mKarte;
			}
		}
		const FTDKartenDaten* K = TDKarten::Finde(Id);
		if (!K || !K->bOrtFest)
		{
			K = ErsteSpielkarte();
		}
		if (!K)
		{
			Melde(TD_ZWEI(TDT(TEXT("Keine Karte mit festem Ort vorhanden."), TEXT("No map with a fixed site available."))));
			return;
		}
		UE_LOG(LogFicsitTD, Log, TEXT("Kernplatz: Spielmodus Karten ohne Kern, baue die Karte %s"), K->Id);
		Melde(TD_ZWEI(TDT(TEXT("FICSIT Tower Defense: Deine Karte wird vorbereitet ..."), TEXT("FICSIT Tower Defense: preparing your map ..."))));
		Fortschritt(0);
		Melde(BaueKarte(K->Id, Spieler));
		return;
	}
	// Startort = naechstes Startgebiet des Spiels
	static const TCHAR* Biome[] = { TEXT("grasfelder"), TEXT("felsenwueste"), TEXT("wald"), TEXT("duenen") };
	int32 Bestes = 0;
	float Abstand = TNumericLimits<float>::Max();
	for (int32 i = 0; i < 4; ++i)
	{
		const float D = FVector2D::Distance(FVector2D(Spieler->GetActorLocation()), FVector2D(TDScanGebiete[i].X, TDScanGebiete[i].Y));
		if (D < Abstand)
		{
			Abstand = D;
			Bestes = i;
		}
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Kernplatz: Tower-Defense-Spielstand ohne Kern, Startort %s (%.0f m vom Startgebiet), baue den Kernplatz"), Biome[Bestes], Abstand / 100.f);
	Melde(TD_ZWEI(TDT(TEXT("FICSIT Tower Defense: Dein Einsatzort wird vorbereitet ..."), TEXT("FICSIT Tower Defense: preparing your operation site ..."))));
	Fortschritt(0);
	// 0.83.1: der Selbsttest gibt den Platz vor (sonst zufaellig), gilt nur fuer diesen einen Bau
	const FString Nr = sVorgabePlatz;
	sVorgabePlatz.Reset();
	Melde(BauePlatz(Biome[Bestes], Nr, Spieler));
}

// ---------------------------------------------------------------------------------------------------------------------------
// 18.11.: Startfenster (Spielmodus und Stufe nach der Landung waehlen)

void UTDKernplatz::OeffneStartfenster(bool bOhnePruefung)
{
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC || mStartfenster)
	{
		return;
	}
	mStartfenster = CreateWidget<UTDStartfenster>(PC, UTDStartfenster::StaticClass());
	if (mStartfenster)
	{
		mStartfenster->mKernplatz = this;
		mStartfenster->AddToViewport(50);
		UE_LOG(LogFicsitTD, Log, TEXT("Startfenster: geoeffnet%s"), bOhnePruefung ? TEXT(" (Befehl)") : TEXT(""));
	}
}

void UTDKernplatz::StartfensterGewaehlt(int32 Modus, int32 Stufe, const FString& Karte)
{
	UWorld* World = GetWorld();
	if (USessionSettingsManager* Einstellungen = World ? World->GetSubsystem<USessionSettingsManager>() : nullptr)
	{
		Einstellungen->ForceSetOptionValue(UTDGameInstanceModule::ModusId, FVariant(Modus), Einstellungen);
		Einstellungen->ForceSetOptionValue(UTDGameInstanceModule::StufeId, FVariant(Stufe), Einstellungen);
	}
	if (ATDZustand* Zustand = ATDZustand::Get(World))
	{
		Zustand->UebernimmEinstellungen();   // 0.14 (E3): vom Mod gesetzt, nicht von einem Mitspieler
	}
	if (ATDSpielstand* Stand = ATDSpielstand::Get(this))
	{
		Stand->mModusGewaehlt = true;
		Stand->mKarte = Modus == ETDModus::Karten ? Karte : FString();   // 05.12. (K5)
	}
	if (mStartfenster)
	{
		mStartfenster->RemoveFromParent();
		mStartfenster = nullptr;
	}
	mStehtSeit = 3;   // 18.11.: nach der Wahl sofort bauen (der Spieler steht ja schon)
	UE_LOG(LogFicsitTD, Log, TEXT("Startfenster: Spielmodus %d, Stufe %d gewaehlt%s"), Modus, Stufe,
		Modus == ETDModus::Karten ? *FString::Printf(TEXT(", Karte %s"), Karte.IsEmpty() ? TEXT("(erste)") : *Karte) : TEXT(""));
	if (Modus == ETDModus::Aus)
	{
		Melde(TD_ZWEI(TDT(TEXT("FICSIT Tower Defense ist in diesem Spiel aus. Viel Spaß mit normalem Satisfactory!"), TEXT("FICSIT Tower Defense is off in this game. Enjoy regular Satisfactory!"))));
	}
	else if (Modus == ETDModus::Abwehr)
	{
		Melde(TD_ZWEI(TDT(TEXT("Freies Spiel mit Abwehr: Türme und Abwehr-Forschung findest du im MAM. Eine Bohrung startest du mit einem Abwehrkern neben einem Rohstoffknoten."),
			TEXT("Free play with defense: turrets and defense research are in the MAM. Start a drilling with a Defense Core next to a resource node."))));
	}
}

void UTDKernplatz::Fortschritt(int32 Schritt)
{
	if (TDBalance::Wert(TEXT("Spielmodus.Fortschritt"), 1.f) <= 0.f)
	{
		return;
	}
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!mVorbereitung && PC && Schritt < 4)
	{
		mVorbereitung = CreateWidget<UTDVorbereitung>(PC, UTDVorbereitung::StaticClass());
		if (mVorbereitung)
		{
			mVorbereitung->AddToViewport(40);
		}
	}
	if (mVorbereitung)
	{
		mVorbereitung->SetzeSchritt(Schritt);
		UE_LOG(LogFicsitTD, Log, TEXT("Vorbereitung: Schritt %d"), Schritt);
	}
	if (Schritt >= 4 && World)
	{
		FTimerHandle Zu;
		TWeakObjectPtr<UTDKernplatz> Selbst(this);
		World->GetTimerManager().SetTimer(Zu, FTimerDelegate::CreateLambda([Selbst]()
		{
			if (Selbst.IsValid() && Selbst->mVorbereitung)
			{
				Selbst->mVorbereitung->RemoveFromParent();
				Selbst->mVorbereitung = nullptr;
			}
		}), 3.f, false);
	}
}
