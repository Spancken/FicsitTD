// 0.14 (26.11.2026, Fund A aus Testfenster 4, Marius: "Ja, A1 bauen"): Der Kern laedt seine Umgebung selbst.
//
// Das Spiel laedt die Welt in Kacheln (World Partition) um die Spieler. Steht kein Spieler in der Naehe des Kerns - im Test 495 m,
// im Koop ein Host, der woanders unterwegs ist -, fehlen dort Klippen und Weltobjekte. Das Navigationsnetz des Kerns entsteht dann
// ueber unvollstaendigem Gelaende, die Fronten liegen falsch (kuerzere Wege, keine Klippensperren), und Wellengegner fallen durch
// Luecken, die sonst eine Klippe deckt (40-mal "aus der Welt gefallen" in einem Lauf).
//
// Ursache beheben statt auffangen:
//  1. Solange die Kern-Verteidigung laeuft (Einsatz, Endlos, Bohrung, Ueberfall), haengt am Kern eine Ladequelle der Engine
//     (UWorldPartitionStreamingSourceComponent) mit eigenem Radius. Nur auf dem Server; ohne Lauf wird sie wieder entfernt.
//  2. Fronten, die auf einer nicht fertig geladenen Umgebung gemessen wurden, werden neu gemessen, sobald alles da ist.
//  3. Der Wellenstart wartet darauf (hoechstens Kern.Ladequelle.WarteMax s, danach Warnung und Start wie bisher).
// Schalter: Kern.Ladequelle (1 = an). Messpunkte im Log: "Kern-Umgebung: ...".

#include "TDWaveSubsystem.h"
#include "TDBalance.h"
#include "TDSprache.h"
#include "TDDefenseCore.h"
#include "FicsitTDModule.h"
#include "NavigationSystem.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Components/WorldPartitionStreamingSourceComponent.h"
#include "WorldPartition/WorldPartitionSubsystem.h"
#include "WorldPartition/WorldPartitionStreamingSource.h"
#include "WorldPartition/WorldPartitionRuntimeCell.h"

static float TDLadeRadius()
{
	return TDBalance::Wert(TEXT("Kern.Ladequelle.Radius"), 350.f) * 100.f;
}

/** Abstand des naechsten Spielers zum Kern in m (-1 ohne Spieler) - nur fuer die Messzeilen */
static int32 TDNaechsterSpieler(const UWorld* World, const FVector& Mitte)
{
	float Best = -1.f;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		if (const APawn* Figur = PC ? PC->GetPawn() : nullptr)
		{
			const float D = FVector::Dist(Figur->GetActorLocation(), Mitte);
			Best = Best < 0.f ? D : FMath::Min(Best, D);
		}
	}
	return Best < 0.f ? -1 : FMath::RoundToInt(Best / 100.f);
}

bool UTDWaveSubsystem::KernWeltGeladen() const
{
	const ATDDefenseCore* Kern = mKern.Get();
	return !Kern || KernWeltGeladenBei(Kern->GetActorLocation());
}

bool UTDWaveSubsystem::KernWeltGeladenBei(const FVector& Mitte) const
{
	const UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client || TDBalance::Wert(TEXT("Kern.Ladequelle"), 1.f) <= 0.f)
	{
		return true;   // ohne die Ladequelle gilt das Verhalten bis 0.13: nichts wartet
	}
	const UWorldPartitionSubsystem* Kacheln = World->GetSubsystem<UWorldPartitionSubsystem>();
	if (!Kacheln)
	{
		return true;
	}
	// reine Abfrage, unabhaengig davon, wer die Kacheln geladen hat (Spieler oder Ladequelle des Kerns)
	FWorldPartitionStreamingQuerySource Frage(Mitte);
	Frage.bUseGridLoadingRange = false;
	Frage.Radius = TDLadeRadius();
	Frage.bSpatialQuery = true;
	return Kacheln->IsStreamingCompleted(EWorldPartitionRuntimeCellState::Activated, { Frage }, false);
}

void UTDWaveSubsystem::PflegeKernLadequelle(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client)
	{
		return;
	}
	ATDDefenseCore* Kern = mKern.Get();
	const bool bSoll = Kern && mLauf != ETDLauf::Aus && TDBalance::Wert(TEXT("Kern.Ladequelle"), 1.f) > 0.f;
	UWorldPartitionStreamingSourceComponent* Quelle = mLadequelle.Get();
	if (Quelle && (!bSoll || Quelle->GetOwner() != Kern))
	{
		Quelle->DestroyComponent();
		mLadequelle.Reset();
		Quelle = nullptr;
		mFrontenUnfertig = false;
		mLadeWarte = 0.f;
		UE_LOG(LogFicsitTD, Log, TEXT("Kern-Umgebung: Ladequelle entfernt (Kern-Verteidigung beendet oder Kern weg)"));
	}
	if (!bSoll)
	{
		return;
	}
	if (!Quelle)
	{
		Quelle = NewObject<UWorldPartitionStreamingSourceComponent>(Kern, TEXT("TDLadequelle"));
		FStreamingSourceShape Kugel;
		Kugel.bUseGridLoadingRange = false;
		Kugel.Radius = TDLadeRadius();
		Quelle->Shapes.Add(Kugel);
		Quelle->Priority = EStreamingSourcePriority::Normal;
		Quelle->RegisterComponent();
		mLadequelle = Quelle;
		mLadeUhr = 0.f;
		mGeladenSeit = 0.f;
		mLadePruefUhr = 0.f;
		mWeltGeladen = KernWeltGeladen();
		mLadeGemeldet = mWeltGeladen;
		UE_LOG(LogFicsitTD, Log, TEXT("Kern-Umgebung: Ladequelle am Kern an (Radius %.0f m), Umgebung %s, naechster Spieler %d m"),
			TDLadeRadius() / 100.f, mWeltGeladen ? TEXT("schon geladen") : TEXT("wird geladen"), TDNaechsterSpieler(World, Kern->GetActorLocation()));
	}
	// Stand zweimal je Sekunde abfragen (die Abfrage geht ueber die Kacheln im Radius)
	mLadePruefUhr -= DeltaTime;
	if (mLadePruefUhr <= 0.f)
	{
		mLadePruefUhr = 0.5f;
		const bool bVorher = mWeltGeladen;
		mWeltGeladen = KernWeltGeladen();
		if (mWeltGeladen && !mLadeGemeldet)
		{
			mLadeGemeldet = true;
			UE_LOG(LogFicsitTD, Log, TEXT("Kern-Umgebung: geladen nach %.1f s (Radius %.0f m, naechster Spieler %d m)"),
				mLadeUhr, TDLadeRadius() / 100.f, TDNaechsterSpieler(World, Kern->GetActorLocation()));
		}
		else if (!mWeltGeladen && bVorher)
		{
			mLadeGemeldet = false;
			mLadeUhr = 0.f;
			UE_LOG(LogFicsitTD, Log, TEXT("Kern-Umgebung: nicht mehr vollstaendig geladen (naechster Spieler %d m) - wird nachgeladen"),
				TDNaechsterSpieler(World, Kern->GetActorLocation()));
		}
	}
	// Messpunkt: was kostet die Ladequelle, wenn kein Spieler in der Naehe ist? Alle 10 s Abstand, Stand und belegter Speicher
	mLadeMessUhr -= DeltaTime;
	if (mLadeMessUhr <= 0.f)
	{
		mLadeMessUhr = 10.f;
		const int32 Naechster = TDNaechsterSpieler(World, Kern->GetActorLocation());
		if (Naechster < 0 || Naechster * 100.f > TDLadeRadius())
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Kern-Umgebung: kein Spieler im Laderadius (naechster %d m), Umgebung %s, Speicher %.0f MB"),
				Naechster, mWeltGeladen ? TEXT("geladen") : TEXT("NICHT geladen"), FPlatformMemory::GetStats().UsedPhysical / (1024.0 * 1024.0));
		}
	}
	if (mWeltGeladen)
	{
		mGeladenSeit += DeltaTime;
	}
	else
	{
		mGeladenSeit = 0.f;
		mLadeUhr += DeltaTime;
	}
	// Fronten von einer unfertigen Umgebung: neu messen, sobald alles da ist und das Netz den Nachschub verarbeitet hat.
	// Baut das Netz laenger als 15 s am Stueck um, trotzdem messen - die Frontpruefung vor der Welle sieht Teilwege.
	if (mFrontenUnfertig && mWeltGeladen && mLauf == ETDLauf::Aufbau)
	{
		const float Ruhe = TDBalance::Wert(TEXT("Kern.Ladequelle.Ruhe"), 3.f);
		UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
		const bool bNetzRuhig = !Nav || !Nav->IsNavigationBuildInProgress();
		if (mGeladenSeit >= Ruhe && (bNetzRuhig || mGeladenSeit >= Ruhe + 15.f))
		{
			const FString Alt = FrontenSignatur();
			SucheFronten(Kern->GetActorLocation());   // setzt mFrontenUnfertig neu (jetzt geladen: aus)
			const FString Neu = FrontenSignatur();
			// Klippenprobe und fruehe Pruefung gelten fuer die alten Wege: beide laufen fuer diese Bauphase noch einmal
			mFrontCheckFruehWelle = -1;
			mFrontCheckWelle = -1;
			mFruehNochmalAb = 0.f;
			UE_LOG(LogFicsitTD, Log, TEXT("Kern-Umgebung: Fronten nach dem Laden neu gemessen (%.1f s geladen, Netz %s): %s -> %s"),
				mGeladenSeit, bNetzRuhig ? TEXT("ruhig") : TEXT("noch im Umbau"), *Alt, *Neu);
			if (Alt != Neu && mGueltigeRichtungen > 0)
			{
				Ansage(TD_ZWEI(TDF(TEXT("Fronten neu bestimmt (%d Richtungen begehbar): /td kern fronten"), TEXT("Fronts redetermined (%d directions passable): /td kern fronten"), mGueltigeRichtungen)));
			}
			SpeichereLauf();
			MarkiereFronten();
		}
	}
}

bool UTDWaveSubsystem::HalteStartFuerKernWelt(float DeltaTime)
{
	if (TDBalance::Wert(TEXT("Kern.Ladequelle"), 1.f) <= 0.f || !mLadequelle.IsValid() || mLadeAufgegebenWelle == mWelle + 1)
	{
		return false;
	}
	const bool bBereit = mWeltGeladen && !mFrontenUnfertig;
	if (!bBereit && mLadeWarte < TDBalance::Wert(TEXT("Kern.Ladequelle.WarteMax"), 60.f))
	{
		if (mLadeWarte <= 0.f)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Wellenstart %d wartet auf die Umgebung des Kerns (geladen %s, Fronten neu zu messen %s)"),
				mWelle + 1, mWeltGeladen ? TEXT("ja") : TEXT("nein"), mFrontenUnfertig ? TEXT("ja") : TEXT("nein"));
		}
		mLadeWarte += DeltaTime;
		mCountdown = 0.f;
		return true;
	}
	if (mLadeWarte > 0.f)
	{
		if (bBereit)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Wellenstart %d nach %.1f s Warten auf die Umgebung des Kerns"), mWelle + 1, mLadeWarte);
		}
		else
		{
			// kein stilles Netz: die Warnung laesst jeden Testplan mit "keine Warnungen" scheitern
			mLadeAufgegebenWelle = mWelle + 1;
			UE_LOG(LogFicsitTD, Warning, TEXT("Wellenstart %d: Umgebung des Kerns nach %.0f s nicht bereit (geladen %s, Fronten neu zu messen %s) - Start wie bisher"),
				mWelle + 1, mLadeWarte, mWeltGeladen ? TEXT("ja") : TEXT("nein"), mFrontenUnfertig ? TEXT("ja") : TEXT("nein"));
		}
		mLadeWarte = 0.f;
	}
	return false;
}
