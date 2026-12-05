// FicsitTD 0.15 (Fahrplan-0.15 K6, Konzept-Karten-Modus Entscheidung 5): Turmplaetze auf einer Karte.
// Ein Kampfturm steht nur auf einem freien Turmplatz ('T' in den Kartendaten, auf Blockhoehe) und rastet auf die Platzmitte ein.
// Stuetzbauten sind auf Karten vorerst gesperrt (Entscheidung 6). Im Kartengebiet sind ausserdem Mauern, Sperren, Tore und
// Fundamente gesperrt; Logistik (Baender, Leitungen, Masten) bleibt frei.
// Die Belegung ergibt sich aus den Tuermen, die auf den Plaetzen stehen: faellt ein Turm, ist sein Platz sofort frei.
#pragma once

#include "CoreMinimal.h"

class ATDDefenseCore;
class AFGHologram;
class AFGBuildable;

namespace TDKartenPlaetze
{
	/** Zelle der Karte unter einem Ort (X/Y), false ausserhalb des Rasters oder ohne Karte */
	FICSITTD_API bool Zelle(const ATDDefenseCore* Kern, const FVector& Ort, FIntPoint& Out);
	/** Zellzeichen der Karte des Kerns (' ' ausserhalb) */
	FICSITTD_API TCHAR Art(const ATDDefenseCore* Kern, const FIntPoint& Zelle);
	/** Mitte einer Zelle, Z = Block-Oberkante */
	FICSITTD_API FVector Mitte(const ATDDefenseCore* Kern, const FIntPoint& Zelle);
	/** Turm, der schiesst (Bolzen, Gewehr, Flamme, Tesla, Nobelisk, Himmel, Singularitaet) */
	FICSITTD_API bool IstKampfturm(const UClass* Klasse);
	/** Unterstuetzungsbau (Funkmast, Schild, Lockfeuer, Drohnenplatz, Oelschlick, Stoerfeld, Reparaturstation, Elektrozaun) */
	FICSITTD_API bool IstStuetzbau(const UClass* Klasse);
	/** Turm auf dem Platz, nullptr = frei (Ausser zaehlt nicht) */
	FICSITTD_API AFGBuildable* TurmAuf(const ATDDefenseCore* Kern, const FIntPoint& Zelle, const AActor* Ausser = nullptr);
	/** Zahl der Plaetze der Karte und davon belegte */
	FICSITTD_API void Zaehle(const ATDDefenseCore* Kern, int32& Plaetze, int32& Belegt);
	/** Belegung neu lesen (nach Bau oder Abriss) */
	FICSITTD_API void Veraltet();
	/** Grund gegen einen Bau auf einer Karte: "" erlaubt, "NurPlatz", "PlatzBelegt", "KarteGesperrt", "KarteNurTuerme".
	 *  Ohne Kartenkern immer "". Ausser: ein schon stehender Bau, der seinen eigenen Platz nicht belegt (Nachpruefung). */
	FICSITTD_API FString Grund(const ATDDefenseCore* Kern, const UClass* BauKlasse, const FVector& Ort, const AActor* Ausser = nullptr);
	/** Hologramm eines Kampfturms ueber einem Platz auf die Platzmitte setzen, Drehung in 90-Grad-Schritten. true = eingerastet */
	FICSITTD_API bool Einrasten(AFGHologram* Holo);
	/** Platzmarken: je Platz ein Rahmen aus vier Lampen, sichtbar im Baumodus, belegte Plaetze ausgeblendet */
	FICSITTD_API void PflegeMarken(UWorld* World, const ATDDefenseCore* Kern, bool bAktiv);
	/** Platzmarken gerade sichtbar (Selbsttest) und Zahl der sichtbaren Plaetze */
	FICSITTD_API int32 SichtbareMarken();
}
