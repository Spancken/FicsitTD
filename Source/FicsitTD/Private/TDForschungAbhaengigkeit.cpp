#include "TDForschungAbhaengigkeit.h"
#include "TDBalance.h"
#include "TDWaveSubsystem.h"
#include "TDKernplatz.h"
#include "TDForschung.h"
#include "FGResearchManager.h"
#include "FGSchematic.h"
#include "FGSchematicManager.h"
#include "Engine/Engine.h"

bool UTDWellenAbhaengigkeit::AreDependenciesMet(UObject* worldContext) const
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(worldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UTDWaveSubsystem* Waves = World ? World->GetSubsystem<UTDWaveSubsystem>() : nullptr;
	if (!Waves)
	{
		return true;   // ausserhalb einer Spielwelt (Editor, Cook) nicht sperren
	}
	// 06.12. (K7): auf Karten gesperrte Knoten bzw. Ersatzknoten ausserhalb der Karten - das MAM zeigt sie gesperrt
	if (!TDForschung::ModusSperre(World, mSchluessel).IsEmpty())
	{
		return false;
	}
	// 16.11. (Nachpruefung F1): im Freien Spiel mit Abwehr gibt es keine Wellennummer - die Freigabe "ab Welle" entfaellt
	// (vorher zaehlte die Welle der Bohrung, Turmfertigung II-IV und spaete Knoten waren kaum oder nie erreichbar)
	if (UTDKernplatz::IstAbwehr(World))
	{
		return true;
	}
	const int32 Ab = TDBalance::Ganz(FString::Printf(TEXT("Forschung.%s.AbWelle"), *mSchluessel), mWelle);
	return Waves->GetFreigabeWelle() >= Ab;   // 17.11. (P16/A13)
}

bool UTDAbzweigungAbhaengigkeit::AreDependenciesMet(UObject* worldContext) const
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(worldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	UClass* Andere = mAndereSeite.TryLoadClass<UFGSchematic>();
	if (!World || !Andere)
	{
		return true;
	}
	// 23.11. (Gegencheck 0.13 F1, A6 Entscheidung 8): im Freien Spiel mit Abwehr ist die Gegenseite kaeuflich (doppelter Preis, TDAbwehr)
	if (UTDKernplatz::IstAbwehr(World))
	{
		return true;
	}
	const AFGResearchManager* Forschung = AFGResearchManager::Get(World);
	const AFGSchematicManager* Schemata = AFGSchematicManager::Get(World);
	const bool bGewaehlt = (Forschung && (Forschung->IsResearchComplete(Andere) || Forschung->IsResearchBeingConducted(Andere)))
		|| (Schemata && Schemata->IsSchematicPurchased(Andere));
	return !bGewaehlt;
}
