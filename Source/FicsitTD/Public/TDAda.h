#pragma once

#include "CoreMinimal.h"

class ATDDefenseCore;
struct FTDPlanGruppe;

/**
 * 0.12-dev (Marius 16.11.): ADA meldet sich bei wichtigen Wellen - neue Gegnerart oder Boss. Texte: Notizen\ADA-Ansagen-Entwurf-2026-11-16.md.
 * Zu Beginn der Bauphase vor der Welle, je Lauf jede Ansage einmal (Kern->mAdaGesagt). Text immer als ADA-Zeile im Chat, dazu die Stimme
 * (/FicsitTD/Audio/SW_TD_ADA_<Key>_<de|en>, Scripts/Audio/Erzeuge-ADA-Ansagen.ps1), wenn sie erzeugt ist.
 * Abschaltbar mit Balance ADA.Ansagen 0.
 */
namespace TDAda
{
	/** Ansagen fuer die naechste Welle (Plan schon gerechnet). Rueckgabe: Zahl der Ansagen */
	FICSITTD_API int32 VorWelle(const UObject* WorldContext, ATDDefenseCore* Kern, int32 Welle, const TArray<FTDPlanGruppe>& Plan);
	/** 24.11.2026: ADA-Hinweis "ZweiBolzen", wenn ein Hog der naechsten Welle (HogLP) mehr LP hat als der staerkste Bolzenturm je Treffer
	 *  Schaden macht. Einmal je Lauf, nur wenn es Bolzentuerme gibt. Rueckgabe: gesagt */
	FICSITTD_API bool PruefeBolzenSchwelle(const UObject* WorldContext, ATDDefenseCore* Kern, float HogLP);
	/** Ansage nach Schluessel (Gegnerart, z. B. "Hog", oder "Boss10"); false, wenn unbekannt oder schon gesagt */
	FICSITTD_API bool Sage(const UObject* WorldContext, ATDDefenseCore* Kern, const FString& Key);
	/** 0.14 (E5): Satz auf diesem Rechner sprechen und in den eigenen Chat legen (Sprache dieses Rechners). Sage ruft das
	 *  auf dem Server und schickt den Schluessel an die Mitspieler. */
	FICSITTD_API bool Sprich(const UObject* WorldContext, const FString& Key);
	/** ADA ist so lange belegt (z. B. Begruessung): spaetere Ansagen warten, bis sie fertig ist */
	FICSITTD_API void Belege(const UObject* WorldContext, float Sekunden);
	/** Alle Schluessel (Selbsttest, /td ada liste) */
	FICSITTD_API TArray<FString> Schluessel();
}
