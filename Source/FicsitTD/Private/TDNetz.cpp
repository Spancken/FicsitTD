#include "TDNetz.h"
#include "FicsitTDModule.h"
#include "TDZustand.h"
#include "FGPlayerState.h"
#include "Online/ClientIdentification.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"

bool TDNetz::IstClient(const UObject* Kontext)
{
	const UWorld* World = Kontext ? Kontext->GetWorld() : nullptr;
	return World && World->GetNetMode() == NM_Client;
}

void TDNetz::MeldeSperre(const UObject* Kontext, const TCHAR* Stelle)
{
	// einmal je Stelle und Prozess: Tick-nahe Stellen (Wirke, Tick) sollen das Log nicht fuellen
	static TSet<FString> Gemeldet;
	bool bSchon = false;
	Gemeldet.Add(Stelle, &bSchon);
	if (!bSchon)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Client-Schutz: %s auf einem Mitspieler-Rechner nicht ausgefuehrt (Spiellogik laeuft nur auf dem Server)"), Stelle);
	}
}

bool TDNetz::IstHost(const APlayerController* Spieler)
{
	if (!Spieler)
	{
		return false;
	}
	const UWorld* World = Spieler->GetWorld();
	if (World && World->GetNetMode() != NM_Client && Spieler->IsLocalController())
	{
		return true;
	}
	const AFGPlayerState* Zustand = Spieler->GetPlayerState<AFGPlayerState>();
	return Zustand && Zustand->IsServerAdmin();
}

int32 TDNetz::SpielerZahl(const UObject* Kontext)
{
	const UWorld* World = Kontext ? Kontext->GetWorld() : nullptr;
	if (!World)
	{
		return 1;
	}
	// Befund Testfenster 4 (26.11.2026): die Spielerliste des Spielstands (PlayerArray) enthaelt beim Mitspieler auch den
	// Spielerstatus abwesender Spieler - er zaehlte 3 statt 2. Der Server zaehlt deshalb die verbundenen Controller, der
	// Mitspieler liest die Zahl des Servers aus dem Zustandstraeger.
	if (World->GetNetMode() == NM_Client)
	{
		const ATDZustand* Zustand = ATDZustand::Get(World);
		return Zustand ? FMath::Max(1, static_cast<int32>(Zustand->mSpieler)) : 2;
	}
	return FMath::Max(1, World->GetNumPlayerControllers());
}

// ---- 0.14 (E5): der handelnde Spieler ----

static TWeakObjectPtr<APlayerController> GTDAkteur;
static bool GTDAkteurGesetzt = false;

TDNetz::FAkteur::FAkteur(APlayerController* Spieler)
	: mAlt(GTDAkteur)
	, mAltGesetzt(GTDAkteurGesetzt)
{
	GTDAkteur = Spieler;
	GTDAkteurGesetzt = Spieler != nullptr;
}

TDNetz::FAkteur::~FAkteur()
{
	GTDAkteur = mAlt;
	GTDAkteurGesetzt = mAltGesetzt;
}

bool TDNetz::HatAkteur()
{
	return GTDAkteurGesetzt && GTDAkteur.IsValid();
}

APlayerController* TDNetz::Akteur(const UObject* Kontext)
{
	if (HatAkteur())
	{
		return GTDAkteur.Get();
	}
	const UWorld* World = Kontext ? Kontext->GetWorld() : nullptr;
	return World ? World->GetFirstPlayerController() : nullptr;
}

FString TDNetz::Kennung(const APlayerController* Spieler)
{
	const AFGPlayerState* Zustand = Spieler ? Spieler->GetPlayerState<AFGPlayerState>() : nullptr;
	if (!Zustand)
	{
		return FString();
	}
	// Befund Testfenster 4 (26.11.2026): AFGPlayerState::GetUserID() bricht mit einer Assertion ab, wenn der Spieler kein
	// gueltiges Online-Konto hat (Start ohne Steam, vermutlich auch offline) - der Host stuerzte beim Beitritt ab.
	// Stattdessen die Client-Identitaet, die das Spiel selbst im Spielstand am Spielerstatus fuehrt und mit der es einem
	// zurueckkehrenden Spieler seinen Stand wiedergibt: die Offline-Kennung ist immer da und bleibt am Spielerstatus.
	FString Id = Zustand->GetClientIdentity().OfflineId;
	if (Id.IsEmpty())
	{
		Id = TEXT("Name:") + Zustand->GetPlayerName();
	}
	// der Trenner der Talent-Schluessel darf in der Kennung nicht vorkommen
	Id.ReplaceInline(TEXT("|"), TEXT("_"));
	return Id;
}

FString TDNetz::Name(const APlayerController* Spieler)
{
	const APlayerState* Zustand = Spieler ? Spieler->PlayerState : nullptr;
	return Zustand ? Zustand->GetPlayerName() : FString(TEXT("?"));
}

bool TDNetz::DepotModus(const UObject* Kontext)
{
	return SpielerZahl(Kontext) > 1;
}
