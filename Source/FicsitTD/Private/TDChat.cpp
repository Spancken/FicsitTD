#include "TDChat.h"
#include "FicsitTDModule.h"
#include "TDNetz.h"
#include "TDZustand.h"
#include "FGChatManager.h"
#include "Engine/World.h"

// 0.14 (Fahrplan E5): Chatzeilen des Mods in der Sprache jedes Rechners. Beschreibung in TDChat.h.

void TDChat::Lokal(const UObject* Kontext, const FString& Text, const FString& Sender, const FLinearColor& Farbe)
{
	UWorld* World = Kontext ? Kontext->GetWorld() : nullptr;
	if (AFGChatManager* Chat = AFGChatManager::Get(World))
	{
		FChatMessageStruct Nachricht;
		Nachricht.MessageText = FText::FromString(Text);
		Nachricht.MessageType = EFGChatMessageType::CMT_CustomMessage;
		Nachricht.MessageSender = FText::FromString(Sender);
		Nachricht.MessageSenderColor = Farbe;
		Chat->AddChatMessageToReceived(Nachricht);
	}
}

void TDChat::AnAlle(const UObject* Kontext, const FTDZwei& Text, const FTDZwei& Sender, const FLinearColor& Farbe)
{
	UWorld* World = Kontext ? Kontext->GetWorld() : nullptr;
	if (!World || TDNetz::IstClient(World))
	{
		return;
	}
	ATDZustand* Zustand = ATDZustand::Get(World);
	if (Zustand && TDNetz::SpielerZahl(World) > 1)
	{
		// mit Mitspielern: beide Fassungen an alle, jeder Rechner zeigt seine
		Zustand->Multi_Chat(Text.De, Text.En, Sender.De, Sender.En, Farbe);
		return;
	}
	// allein: wie bisher ueber den Chat des Spiels
	if (AFGChatManager* Chat = AFGChatManager::Get(World))
	{
		FChatMessageStruct Nachricht;
		Nachricht.MessageText = FText::FromString(Text.Hier());
		Nachricht.MessageType = EFGChatMessageType::CMT_CustomMessage;
		Nachricht.MessageSender = FText::FromString(Sender.Hier());
		Nachricht.MessageSenderColor = Farbe;
		Chat->BroadcastChatMessage(Nachricht);
	}
}
