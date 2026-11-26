#pragma once

#include "CoreMinimal.h"
#include "TDSprache.h"

/**
 * 0.14 (E5, Marius 25.11.: "Chat und ADA: jeder in seiner Sprache"): der eine Weg einer Chatzeile des Mods an alle Spieler.
 * Der Server schickt beide Sprachfassungen (ATDZustand::Multi_Chat), jeder Rechner legt seine in den eigenen Chat.
 * Allein (ein Spieler) geht die Zeile wie bisher ueber den Chat des Spiels.
 */
namespace TDChat
{
	/** Zeile an alle Spieler. Sender = Name vor der Zeile ("Einsatz" / "Operation") */
	FICSITTD_API void AnAlle(const UObject* Kontext, const FTDZwei& Text, const FTDZwei& Sender, const FLinearColor& Farbe);
	/** Zeile nur in den Chat dieses Rechners */
	FICSITTD_API void Lokal(const UObject* Kontext, const FString& Text, const FString& Sender, const FLinearColor& Farbe);
}
