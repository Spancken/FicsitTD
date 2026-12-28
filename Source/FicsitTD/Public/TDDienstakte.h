#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TDDienstakte.generated.h"

struct FTDWellenStat;
class ATDDefenseCore;

/**
 * 0.14 (Fahrplan E7, Marius 25.11. und 30.11.2026, Notizen/Konzept-Dienstakte-E7-2026-11-30.md): Dienstakte.
 * Eintraege ueber alle Spielstaende im Profil des Kontos; Lohn ist nur Anzeige, Dienstgrad und ADA-Begruessung, kein Spielwert.
 * Katalog klein (24 Eintraege), Einblendung als Karte und Chatzeile, Anzeige im Reiter Laufbahn, nicht rueckwirkend.
 * Der Server prueft am Wellen- und Laufende und schickt neue Eintraege ueber ATDZustand::Multi_Dienstakte an alle Rechner;
 * jeder Rechner schreibt sein eigenes Profil (UTDProfil::Melde, Ereignisart "Dienstakte").
 */
struct FICSITTD_API FTDAktenEintrag
{
	FString Schluessel;
	/** "Fortschritt", "Meisterschaft", "Vielfalt", "Herausforderung", "Sammeln" */
	FString Gruppe;
	int32 Punkte = 1;
	FString NameDe;
	FString NameEn;
	FString BedingungDe;
	FString BedingungEn;
	FString Name() const;
	FString Bedingung() const;
};

namespace TDDienstakte
{
	FICSITTD_API const TArray<FTDAktenEintrag>& Katalog();
	FICSITTD_API const FTDAktenEintrag* Finde(const FString& Schluessel);
	/** Summe der Punkte erreichter Eintraege (unbekannte Schluessel zaehlen nicht) */
	FICSITTD_API int32 Punkte(const TArray<FString>& Erreicht);
	/** Dienstgrad zu einer Punktzahl: Index 0 (Anwaerter) bis GradZahl()-1 */
	FICSITTD_API int32 Grad(int32 Punkte);
	FICSITTD_API int32 GradZahl();
	FICSITTD_API FString GradName(int32 Index);
	/** Punkte, ab denen der Grad gilt */
	FICSITTD_API int32 GradAb(int32 Index);
	/** Name einer Gruppe in der Sprache dieses Rechners */
	FICSITTD_API FString GruppenName(const FString& Gruppe);

	/** Regeln am Wellenende (rein, ohne Pruefung auf Wertung): Fortschritt, Meisterschaft, Herausforderung. Statistik = die Wellen
	 *  dieses Laufs (ATDDefenseCore::mStatistik), die gerade beendete Welle eingeschlossen. */
	/** 30.11. (F5): bNurDieseWelle = Lauf aus einem Stand vor 0.14 - nur was diese Welle selbst zeigt (Bosswelle, Welle 50), keine Laufanteile */
	FICSITTD_API TArray<FString> PruefeWelle(const TArray<FTDWellenStat>& Statistik, int32 Welle, bool bEndlos, bool bNurDieseWelle = false);
	/** Regeln am Laufende (rein): Siege, Vielfalt, Sammeln. SiegeJeBiom = Biome (Praefix des Kernplatzes) mit Einsatz-Sieg,
	 *  den gerade gewonnenen eingeschlossen. */
	FICSITTD_API TArray<FString> PruefeLauf(const TArray<FTDWellenStat>& Statistik, const FString& Modus, int32 Stufe, bool bSieg, const TSet<FString>& SiegeJeBiom, bool bNurSieg = false);
	/** 08.12. (K9): Regeln am Ende eines Karten-Laufs (rein): erste Karte, Kartenherausforderung (PlaetzeMax = Hoechststand
	 *  gleichzeitig belegter Plaetze, -1 = nicht gemessen) und die Marke "KartenSieg:<Platz>" fuer "alle Karten" (Empfange) */
	FICSITTD_API TArray<FString> PruefeKartenLauf(const FString& Platz, bool bSieg, int32 PlaetzeMax);
	/** die vier Biome der Kernplaetze */
	FICSITTD_API const TArray<FString>& Biome();

	/** Server: nach einer abgewehrten Welle pruefen und neue Eintraege an alle Rechner melden (nur gewertete Laeufe) */
	FICSITTD_API void NachWelle(const UObject* Kontext, const ATDDefenseCore* Kern, int32 Welle, bool bEndlos, bool bGewertet);
	/** Server: am Laufende (Einsatz oder Endlos) pruefen und melden */
	FICSITTD_API void NachLauf(const UObject* Kontext, const ATDDefenseCore* Kern, const FString& Modus, int32 Stufe, bool bSieg, bool bGewertet);
	/** jeder Rechner (aus ATDZustand::Multi_Dienstakte): ins eigene Profil, neue Eintraege einblenden; liefert die neuen */
	FICSITTD_API TArray<FString> Empfange(const UObject* Kontext, const TArray<FString>& Schluessel, int32 Spieler);
	/** jeder Rechner: ADA begruesst nach dem Laden einmal mit dem Dienstgrad (Chatzeile) */
	FICSITTD_API void Begruesse(const UObject* Kontext);
}

/** Einblendung eines neuen Eintrags: Karte oben in der Mitte (unter dem Boss-Balken), 6 s, mehrere nacheinander */
UCLASS()
class FICSITTD_API UTDAktenKarte : public UUserWidget
{
	GENERATED_BODY()
public:
	/** Eintrag in die Warteschlange; die Karte erscheint, sobald keine andere mehr zu sehen ist */
	static void Zeige(const UObject* Kontext, const FString& Schluessel, int32 PunkteJetzt, bool bAufstieg);
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
private:
	void Fuelle();
	FString FussText() const;
	UPROPERTY()
	TObjectPtr<class UTextBlock> mTitel;
	UPROPERTY()
	TObjectPtr<class UTextBlock> mText;
	UPROPERTY()
	TObjectPtr<class UTextBlock> mFuss;
	FString mSchluessel;
	int32 mPunkte = 0;
	bool mAufstieg = false;
	float mRest = 6.f;
};
