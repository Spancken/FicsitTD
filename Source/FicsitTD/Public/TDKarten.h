// FicsitTD 0.15 (Fahrplan-0.15 K2, Konzept-Karten-Modus Abschnitte 3, 4 und 13): Kartendaten fuer den Spielmodus 4 „Karten“.
// Eine Quelle: Karten/*.json -> Scripts/erzeuge_karten.py (prueft statisch) -> Private/TDKarten.inl. Nicht von Hand pflegen.
// Zellen: '.' Weg, '#' Block, 'T' Turmplatz, 'K' Kernfeld, ' ' Gelaende, Grossbuchstabe = Eingang (siehe Eingaenge).
// Spalte = +X, Zeile = +Y, eine Zelle = 8 m (ein Fundament).
#pragma once

#include "CoreMinimal.h"

struct FTDKartenEingang
{
	TCHAR Zeichen;
	int32 AbWelle;
	int32 LaengeZellen;     // Weglaenge vom Eingang bis ans Kernfeld (Zellen)
};

struct FTDKartenDaten
{
	const TCHAR* Id;
	int32 Version;
	bool bNurEntwickler;
	const TCHAR* NameDe;
	const TCHAR* NameEn;
	const TCHAR* BeschreibungDe;
	const TCHAR* BeschreibungEn;
	int32 Breite;
	int32 Hoehe;
	const TCHAR* Zellen;    // Breite * Hoehe Zeichen, Zeile fuer Zeile
	int32 Wellen;
	int32 StufeVorschlag;
	int32 Wegbreite;
	float Flughoehe;        // m ueber dem Weg
	float BudgetFaktor;
	float LPFaktor;          // Gegnerleben auf dieser Karte (28.12.2026, K10), wirkt ueber UTDWaveSubsystem::ModusLPFaktor
	const TCHAR* WerkhofSeite;
	int32 WerkhofZellen;
	const TCHAR* HerausforderungArt;
	float HerausforderungWert;
	bool bOrtFest;          // false: noch kein Ort (nur Entwicklerkarten, /td karte vorschau setzt sie vor den Spieler)
	FVector Ort;             // Mitte der Kartenflaeche (Welt, cm), Z = Weg-Oberkante wie im Probebau gemessen (O4, 05.12.)
	float Drehung;
	int32 Plaetze;
	int32 Wegzellen;
	int32 Bloecke;
	FIntRect Kernfeld;      // Zellen, Max exklusiv
	int32 ErsterEingang;
	int32 AnzahlEingaenge;
	int32 ErsteBruecke;
	int32 AnzahlBruecken;
};

namespace TDKarten
{
	FICSITTD_API int32 Anzahl();
	FICSITTD_API const FTDKartenDaten* Nach(int32 Index);
	/** Karte nach Id (Gross-/Kleinschreibung egal), nullptr wenn unbekannt. */
	FICSITTD_API const FTDKartenDaten* Finde(const FString& Id);
	/** Zellzeichen, ' ' ausserhalb des Rasters. */
	FICSITTD_API TCHAR Zelle(const FTDKartenDaten& Karte, int32 X, int32 Y);
	FICSITTD_API TArray<FTDKartenEingang> Eingaenge(const FTDKartenDaten& Karte);
	/** Bandbruecken der Probe: Min = Startzelle, Max = Endzelle (beide Bloecke). */
	FICSITTD_API TArray<FIntRect> Bruecken(const FTDKartenDaten& Karte);
	FICSITTD_API FString Name(const FTDKartenDaten& Karte);
	FICSITTD_API FString Beschreibung(const FTDKartenDaten& Karte);
	/** 08.12. (K9): Karte zum Profil-Platz "Karte:<Id>", sonst nullptr */
	FICSITTD_API const FTDKartenDaten* AusPlatz(const FString& Platz);
	/** Kartenherausforderung (O5): hoechstens N Plaetze gleichzeitig belegt; -1 = keine */
	FICSITTD_API int32 HerausforderungPlaetze(const FTDKartenDaten& Karte);
	/** PlaetzeMax = Hoechststand des Laufs (ATDDefenseCore::mKartePlaetzeMax), -1 = nicht gemessen -> nie erfuellt */
	FICSITTD_API bool HerausforderungErfuellt(const FTDKartenDaten& Karte, int32 PlaetzeMax);
	/** Bedingung als Text in der Spielsprache ("" = keine) */
	FICSITTD_API FString Herausforderung(const FTDKartenDaten& Karte);
	/** Karten, die Spieler waehlen koennen (ohne nurEntwickler) - fuer "alle Karten gewonnen" */
	FICSITTD_API TArray<const FTDKartenDaten*> Startkarten();
}
