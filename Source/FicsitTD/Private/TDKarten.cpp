// FicsitTD 0.15 (Fahrplan-0.15 K2): Zugriff auf die erzeugte Kartentabelle. Daten und Pruefung: Scripts/erzeuge_karten.py.
#include "TDKarten.h"
#include "TDSprache.h"

#include "TDKarten.inl"

namespace TDKarten
{
	int32 Anzahl()
	{
		return UE_ARRAY_COUNT(TDKartenTabelle);
	}

	const FTDKartenDaten* Nach(int32 Index)
	{
		return Index >= 0 && Index < Anzahl() ? &TDKartenTabelle[Index] : nullptr;
	}

	const FTDKartenDaten* Finde(const FString& Id)
	{
		for (const FTDKartenDaten& K : TDKartenTabelle)
		{
			if (Id.Equals(K.Id, ESearchCase::IgnoreCase)) return &K;
		}
		return nullptr;
	}

	TCHAR Zelle(const FTDKartenDaten& Karte, int32 X, int32 Y)
	{
		if (X < 0 || Y < 0 || X >= Karte.Breite || Y >= Karte.Hoehe) return TEXT(' ');
		return Karte.Zellen[Y * Karte.Breite + X];
	}

	TArray<FTDKartenEingang> Eingaenge(const FTDKartenDaten& Karte)
	{
		TArray<FTDKartenEingang> Liste;
		for (int32 i = 0; i < Karte.AnzahlEingaenge; ++i) Liste.Add(TDKartenEingaenge[Karte.ErsterEingang + i]);
		return Liste;
	}

	TArray<FIntRect> Bruecken(const FTDKartenDaten& Karte)
	{
		TArray<FIntRect> Liste;
		for (int32 i = 0; i < Karte.AnzahlBruecken; ++i) Liste.Add(TDKartenBruecken[Karte.ErsteBruecke + i]);
		return Liste;
	}

	FString Name(const FTDKartenDaten& Karte)
	{
		return TDT(Karte.NameDe, Karte.NameEn);
	}

	FString Beschreibung(const FTDKartenDaten& Karte)
	{
		return TDT(Karte.BeschreibungDe, Karte.BeschreibungEn);
	}

	// 08.12. (K9, O5, Marius): eine Art fuer alle Karten - "hoechstens N Plaetze gleichzeitig belegt", zaehlt nur mit Sieg
	const FTDKartenDaten* AusPlatz(const FString& Platz)
	{
		return Platz.StartsWith(TEXT("Karte:")) ? Finde(Platz.Mid(6)) : nullptr;
	}

	int32 HerausforderungPlaetze(const FTDKartenDaten& Karte)
	{
		return Karte.HerausforderungArt && FCString::Strcmp(Karte.HerausforderungArt, TEXT("maxPlaetze")) == 0
			? FMath::RoundToInt(Karte.HerausforderungWert) : -1;
	}

	bool HerausforderungErfuellt(const FTDKartenDaten& Karte, int32 PlaetzeMax)
	{
		const int32 N = HerausforderungPlaetze(Karte);
		return N > 0 && PlaetzeMax >= 0 && PlaetzeMax <= N;
	}

	FString Herausforderung(const FTDKartenDaten& Karte)
	{
		const int32 N = HerausforderungPlaetze(Karte);
		return N > 0 ? TDF(TEXT("Gewinnen mit höchstens %d Turmplätzen gleichzeitig belegt"), TEXT("Win with at most %d turret slots in use at once"), N) : FString();
	}

	TArray<const FTDKartenDaten*> Startkarten()
	{
		TArray<const FTDKartenDaten*> Liste;
		for (int32 i = 0; i < Anzahl(); ++i)
		{
			if (const FTDKartenDaten* K = Nach(i); K && !K->bNurEntwickler)
			{
				Liste.Add(K);
			}
		}
		return Liste;
	}
}
