#pragma once

#include "CoreMinimal.h"

class AFGPlayerController;
class UWorld;

/**
 * FicsitTD 0.15 (Fahrplan-0.15 K3, Konzept-Karten-Modus Abschnitte 7 und 13): Probe im Entwicklermodus - messen, bevor der
 * Karten-Modus gebaut wird. Kein Modus, kein Startfenster, keine Wertung. Alles Entwicklerbefehle /td karte ..., jede Antwort
 * steht auch im Log ("Karte <Id>: ...").
 *   /td karte liste                              Karten aus TDKarten.inl
 *   /td karte vorschau <Id> [ohnenull] [bei X Y] baut die Karte vor dem Spieler (oder bei X Y, cm): Fundamente bis zum Boden,
 *                                                Bloecke 4 m ueber dem Weg, Null-Bereiche (ohnenull = Gegenprobe), Bandbruecken
 *                                                der Probe, Kern ins Kernfeld; misst danach, wann das Netz den Weg traegt
 *   /td karte pruefe                             Weg im Korridor, kein Netz ausserhalb, Kapselprobe, Flugachse, Gegner
 *   /td karte gegner <Art> [n]                   n Gegner (Standard 5) im Abstand von 2 s am ersten Eingang
 * Die Messwerte liest der Selbsttest ueber die Pruefung "Karte" (Feld).
 */
namespace TDKartenProbe
{
	/** Args ohne das fuehrende "karte". Antwortzeilen nach Out (der Aufrufer schreibt sie in Chat und Log). */
	FICSITTD_API void Befehl(UWorld* World, AFGPlayerController* Player, const TArray<FString>& Args, TArray<FString>& Out);

	/** Messwert fuer den Selbsttest; false und Grund in OutText, wenn das Feld unbekannt oder noch nicht gemessen ist. */
	FICSITTD_API bool Feld(const FString& Name, int32& OutWert, FString& OutText);

	/** 05.12. (Fahrplan 0.15 K5): Karte fuer den Spielmodus 4 bauen - derselbe Bau wie die Probe (Fundamente, Null-Bereiche, Kern im
	 *  Kernfeld, Netzmessung), Mitte = Mitte der Kartenflaeche. Traegt Karte, Version und Lage am Kern ein. nullptr = nicht gebaut. */
	FICSITTD_API class ATDDefenseCore* BaueFuerSpiel(UWorld* World, class APawn* Spieler, const struct FTDKartenDaten& K, const FVector& Mitte, TArray<FString>& Out);
	/** Nach dem Laden: Null-Bereiche aus den Daten am Kern neu setzen (baut keine Fundamente). Rueckgabe fuer den Log. */
	FICSITTD_API FString StelleWiederHer(class ATDDefenseCore* Kern);
	/** Netzaufbau der gebauten Karte: -1 wird noch gemessen, 0 nicht bereit (oder keine Karte), 1 voller Weg vom ersten Eingang */
	FICSITTD_API int32 NetzStand(UWorld* World);
	/** Startpunkte der Eingaenge (Wegzelle am weitesten vom Kernfeld, auf Weghoehe) mit "ab Welle"; false ohne gebaute Karte */
	FICSITTD_API bool Startpunkte(UWorld* World, TArray<FVector>& OutOrte, TArray<int32>& OutAbWelle, TArray<TCHAR>& OutZeichen);
}
