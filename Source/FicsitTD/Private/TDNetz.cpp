#include "TDNetz.h"
#include "FicsitTDModule.h"
#include "FGPlayerState.h"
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
	const AGameStateBase* Spiel = World ? World->GetGameState() : nullptr;
	return FMath::Max(1, Spiel ? Spiel->PlayerArray.Num() : 1);
}
