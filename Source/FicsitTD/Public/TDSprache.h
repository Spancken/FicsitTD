#pragma once

#include "CoreMinimal.h"

/**
 * 0.85 (L1, Marius 07.11.: "Das Spiel muss auf Deutsch und auf Englisch funktionieren"): Spieltexte folgen der Spielsprache.
 * Deutsch bei deutscher Spielsprache, sonst Englisch.
 *
 * C++-Texte stehen in beiden Sprachen direkt am Aufruf:
 *   TDT(TEXT("Kern zerstört"), TEXT("Core destroyed"))                -> FString
 *   TDF(TEXT("Welle %d"), TEXT("Wave %d"), Nr)                          -> FString (beide Formate vom Compiler geprueft)
 *   TDTX(...) / TDFX(...)                                               -> FText
 * Asset-Texte (Forschung, Rezepte, Gegenstaende, Gebaeude) sind deutsch erzeugt; bei englischer Spielsprache ersetzt
 * TDSprache::UebersetzeAssets() sie beim Laden der Welt ueber die Tabelle TDTexteEn.inl (erzeugt von Scripts/erzeuge_uebersetzung.py).
 * Logs, Balance-Schluessel und Testausgaben bleiben deutsch.
 */
namespace TDSprache
{
	/** true, wenn die Spielsprache nicht Deutsch ist (dann Englisch) */
	FICSITTD_API bool Englisch();
	/** 30.11. (Live-Test, Marius: "Beschreibungen einheitlich, Assembler und Fabrikator"): Gebaeude des Spiels in einem deutschen Text
	 *  so nennen wie das deutsche Spiel (Fabrikator, Manufaktor, Mixer, Umfuellanlage, Kohlegenerator, ...). Die Asset-Texte und die
	 *  Schluessel bleiben unveraendert (die englische Tabelle haengt an ihnen); ersetzt wird nur die deutsche Anzeige. */
	FICSITTD_API FString SpielNamen(const FString& De);
	/** Englische Fassung eines deutschen Asset-Textes aus der Tabelle; nullptr, wenn keine da ist */
	FICSITTD_API const TCHAR* Nachschlagen(const FString& Deutsch);
	/** Alle Assets unter /FicsitTD laden und ihre Text-Felder bei englischer Spielsprache ersetzen; liefert die Zahl ersetzter Felder */
	FICSITTD_API int32 UebersetzeAssets();
}

/**
 * 0.14 (E5, Marius 25.11.: "jeder in seiner Sprache"): ein Text in beiden Sprachen. Der Server baut Chatzeilen an alle
 * so, jeder Rechner zeigt seine Fassung (TDChat::AnAlle). Erzeugt mit TD_ZWEI(Ausdruck): der Ausdruck wird zweimal
 * ausgewertet, einmal je Sprache - er darf deshalb nichts veraendern (nur lesen).
 */
struct FICSITTD_API FTDZwei
{
	FString De;
	FString En;
	FTDZwei() {}
	FTDZwei(const FString& InDe, const FString& InEn) : De(InDe), En(InEn) {}
	/** derselbe Text in beiden Sprachen (Namen, Zahlen, noch nicht umgestellte Zeilen) */
	explicit FTDZwei(const FString& Beide) : De(Beide), En(Beide) {}
	/** Fassung fuer die Sprache dieses Rechners (ohne Ruecksicht auf FErzwinge) */
	const FString& Hier() const;
	/** 27.11. (Befund F, Testfenster 5): Fassung fuer die gerade geltende Sprache - innerhalb von TD_ZWEI die erzwungene. Damit
	 *  laesst sich ein fertiger zweisprachiger Baustein (Wertung, Bericht) in einen TD_ZWEI-Ausdruck einsetzen. */
	const FString& Jetzt() const { return TDSprache::Englisch() ? En : De; }
	FTDZwei& operator+=(const FTDZwei& Rest) { De += Rest.De; En += Rest.En; return *this; }
};

namespace TDSprache
{
	/** Sprache dieses Rechners, auch waehrend ein FErzwinge aktiv ist */
	FICSITTD_API bool EnglischHier();
	/** Solange das Objekt lebt, liefern TDT/TDF auf diesem Thread die genannte Sprache: 0 Deutsch, 1 Englisch, -1 keine Aenderung.
	 *  Fuer TD_ZWEI und fuer Antworten des Servers in der Sprache des anfragenden Mitspielers (UTDFernruf). */
	struct FICSITTD_API FErzwinge
	{
		explicit FErzwinge(int32 Sprache);
		~FErzwinge();
	private:
		int32 mAlt;
	};
	template <typename TBau>
	FTDZwei Zwei(TBau&& Bau)
	{
		FTDZwei Z;
		{
			FErzwinge Sprache(0);
			Z.De = Bau();
		}
		{
			FErzwinge Sprache(1);
			Z.En = Bau();
		}
		return Z;
	}
}

// variadisch: Kommas ausserhalb von Klammern (Vorlagen, Listen) zerlegen das Argument sonst
#define TD_ZWEI(...) TDSprache::Zwei([&]() -> FString { return (__VA_ARGS__); })

#define TDT(De, En) (TDSprache::Englisch() ? FString(En) : FString(De))
// TDF/TDFX brauchen mindestens ein Argument (sonst TDT/TDTX); ohne ## werden auch verschachtelte TDF-Argumente aufgeloest
#define TDF(De, En, ...) (TDSprache::Englisch() ? FString::Printf(En, __VA_ARGS__) : FString::Printf(De, __VA_ARGS__))
#define TDTX(De, En) FText::FromString(TDT(De, En))
#define TDFX(De, En, ...) FText::FromString(TDF(De, En, __VA_ARGS__))

/** 27.12.2026: Kontostand mit richtiger Einzahl ("1 Coupon", "1 Hard Drive") */
inline FString TDCouponText(int32 Anzahl)
{
	return Anzahl == 1 ? FString(TEXT("1 Coupon")) : FString::Printf(TEXT("%d Coupons"), Anzahl);
}
inline FString TDPlattenText(int32 Anzahl)
{
	return Anzahl == 1 ? TDT(TEXT("1 Festplatte"), TEXT("1 Hard Drive")) : TDF(TEXT("%d Festplatten"), TEXT("%d Hard Drives"), Anzahl);
}
