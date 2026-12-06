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

	// 06.12. (Fahrplan 0.15 K8, Konzept 7.2/7.3): Hilfen fuer Wellen und Flieger auf der gebauten Karte. Ohne gebaute Karte in
	// dieser Welt liefern alle false/0.
	/** Steht ein Fuss in einer Wegzelle (Weg, Eingang, Kernfeld) auf Weghoehe? OutImRaster: liegt er ueberhaupt im Kartenraster */
	FICSITTD_API bool AufWeg(UWorld* World, const FVector& Fuss, bool* OutImRaster = nullptr);
	/** 06.12. (K8, Diagnose Z6): waagerechter Abstand in cm vom Punkt zur naechsten Wegzelle (0 = in einer Wegzelle, -1 ohne Karte) */
	FICSITTD_API float AbstandZumWeg(UWorld* World, const FVector& Ort);
	/** Proben (alle 50 cm) eines Wegs ausserhalb der Wegzellen; OutErster = erste solche Probe */
	FICSITTD_API int32 ProbenAusserhalb(UWorld* World, const TArray<FVector>& Punkte, FVector& OutErster);
	/** Flugbahn eines Eingangs: Zellmitten vom Eingang zum Kernfeld in Flughoehe (Kartendaten), nur Eckpunkte; Ende Kernfeldmitte */
	FICSITTD_API bool Flugbahn(UWorld* World, TCHAR Eingang, TArray<FVector>& Out);
	/** Mitten der ersten Anzahl Wegzellen hinter einem Eingang (ohne die Eingangszelle an der Kartenkante; Weghoehe + 50 cm), ohne Kernfeld */
	FICSITTD_API bool SpawnZellen(UWorld* World, TCHAR Eingang, int32 Anzahl, TArray<FVector>& Out);
	/** 06.12. (K8, Z6): ist in dieser Welt eine Karte gebaut? */
	FICSITTD_API bool Aktiv(UWorld* World);
	/** 06.12. (K8, Z6, Lauf 5: Elite-Stinger mit 1,8 m Kapsel halb in der Blockwand gespawnt): waagerechter Abstand in cm vom Punkt zur
	 *  naechsten Zelle, die keine Wegzelle ist (Block, Turmplatz, ausserhalb des Rasters). -1 ohne Karte. */
	FICSITTD_API float Freiraum(UWorld* World, const FVector& Ort);
	/** 06.12. (K8, Z6): Mitte (Weghoehe) der Wegzelle unter dem Punkt; false ausserhalb einer Wegzelle oder ohne Karte */
	FICSITTD_API bool ZellMitte(UWorld* World, const FVector& Ort, FVector& OutMitte);
	/** 06.12. (K8, Z6, Lauf 5: Nuklear-Hogs und Elite-Stinger an der Kehre der Gabelung festgefahren - der Netzweg des Alpha-Netzes
	 *  fuehrt fuer 1,8-m-Kapseln zu nah an die Innenecke): Gehweg auf der Mittellinie der Wegzellen, von Ort ueber jede Zellmitte bis
	 *  ins Kernfeld, letzter Punkt Ziel. Weghoehe; false ausserhalb einer Wegzelle oder ohne Karte. */
	FICSITTD_API bool Gehweg(UWorld* World, const FVector& Ort, const FVector& Ziel, TArray<FVector>& Out);
	/** 06.12. (K8, Z6, Lauf 5: Nuklear-Hog am Geschenk in der Kehre der Gabelung): Geschenkbuendel im Kartengebiet fuer Gegner
	 *  durchlaessig machen (Entscheidung Marius 03.12.: Gegner laufen durch, das Geschenk bleibt liegen). Rueckgabe: neu umgestellt. */
	FICSITTD_API int32 GeschenkeDurchlaessig(UWorld* World);
	/** 06.12. (K8, Z6, Lauf 8: drei grosse Gegner an der Einmuendung der Gabelung versetzt, Stau vor dem Kernfeld): Restweg in cm vom
	 *  Punkt ueber die Zellmitten bis zur Kernfeldmitte - fuer alle Gegner gleich gemessen (Vorfahrt im Stau). -1 ausserhalb der Wegzellen. */
	FICSITTD_API float Restweg(UWorld* World, const FVector& Ort);
	/** Laufzaehler fuer den Selbsttest (Pruefung "Karte", Feld): Wert erhoehen bzw. auf das Maximum setzen */
	FICSITTD_API void Zaehle(UWorld* World, const FString& Name, int32 Plus);
	FICSITTD_API void Hoechstwert(UWorld* World, const FString& Name, int32 Wert);
}
