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
}
