#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Dom/JsonObject.h"
#include "TDProfil.generated.h"

/**
 * 0.14 (Fahrplan E2, Marius 25.11.2026): ein Ereignis fuer das Profil des Spielers.
 * Alles, was ueber Spielstaende hinweg gemerkt wird, geht durch UTDProfil::Melde - es gibt keinen zweiten Schreibweg.
 * Grund: Im Koop meldet spaeter der Server das Ereignis an jeden verbundenen Spieler, und jeder Rechner schreibt sein
 * eigenes Profil. Dann muss nur dieser eine Aufruf ueber das Netz (Bericht B2, Abschnitt 7).
 */
struct FICSITTD_API FTDProfilEreignis
{
	/** "LaufEnde" (0.14) oder "Dienstakte" (E7, Schluessel = Eintrag des Katalogs, TDDienstakte.h) */
	FString Art = TEXT("LaufEnde");
	/** nur bei "Dienstakte": Schluessel des Eintrags */
	FString Schluessel;
	/** "Einsatz" oder "Endlos" */
	FString Modus;
	/** Kernplatz des Laufs (ATDDefenseCore::mLaufPlatz), z. B. "Gras-S8" */
	FString Platz;
	/** 0 Erkundung, 1 Normal, 2 Hart, 3 Albtraum */
	int32 Stufe = 0;
	/** Zahl der verbundenen Spieler beim Ende (eigene Wertung je Spielerzahl, Marius 25.11.) */
	int32 Spieler = 1;
	/** Einsatz: Welle * 1000 + Kern-Rest in Prozent bei Sieg. Endlos: erreichte Welle. */
	int32 Wert = 0;
	bool bSieg = false;
	/** 08.12. (K9, O5): nur Karten - die Kartenherausforderung ist in diesem (gewonnenen) Lauf erfuellt */
	bool bHerausforderung = false;
};

struct FICSITTD_API FTDProfilAntwort
{
	/** das Profil hat das Ereignis verarbeitet und gespeichert */
	bool bGespeichert = false;
	bool bNeuerBestwert = false;
	/** Bestwert vor diesem Ereignis an diesem Kernplatz (0 = keiner) */
	int32 Vorher = 0;
	/** Bestwert "alle Orte" aus der Zeit vor 0.14 (nur Endlos, 0 = keiner) */
	int32 AlleOrte = 0;
	/** 0.14 (E6): hoechste freie Stufe vor diesem Ereignis (1 Normal, 2 Hart, 3 Albtraum) - fuer "Hart freigeschaltet" */
	int32 FreiVorher = 1;
	/** der Eintrag hatte vor diesem Ereignis schon einen Sieg */
	bool bSiegVorher = false;
	/** bester Kern-Rest eines Sieges vor diesem Ereignis (0 = kein Sieg) */
	int32 SiegKernVorher = 0;
	/** 08.12. (K9): der Eintrag hatte die Kartenherausforderung schon vor diesem Ereignis */
	bool bHerausforderungVorher = false;
};

/** 0.14 (E6): ein Eintrag der Bestwerte, aufgeschluesselt fuer die Laufbahn */
struct FICSITTD_API FTDProfilEintrag
{
	FString Modus;
	FString Platz;
	int32 Stufe = 0;
	int32 Spieler = 1;
	int32 Wert = 0;
	/** hoechste geschaffte Welle (Einsatz: Wert / 1000, Endlos: Wert) */
	int32 Welle = 0;
	int32 Laeufe = 0;
	/** je gewonnen (bleibt, auch wenn spaeter eine Niederlage mit mehr Wellen den Bestwert stellt) */
	bool bSieg = false;
	/** bester Kern-Rest eines Sieges in Prozent (0 = kein Sieg) */
	int32 SiegKern = 0;
	/** 08.12. (K9): Kartenherausforderung je erfuellt (dritte Medaille einer Karte) */
	bool bHerausforderung = false;
	FString Mod;
};

/**
 * Profil des Spielers ueber alle Spielstaende: Saved/FicsitTD/<Konto>/Profil.json auf dem Rechner des Spielers.
 * - gehoert dem Plattformkonto (Unterordner wie bei den Spielstaenden), nicht dem Spielstand und nicht dem Rechner
 * - aendert keine Spielwerte (Marius 25.11.: nur Anzeige)
 * - laeuft ein Selbsttest in diesem Prozess, liegt alles unter Saved/FicsitTD/Profil-Test/ - das echte Profil bleibt unberuehrt
 * - sicher geschrieben: Zwischendatei, Umbenennen, eine Sicherung (Profil.bak.json); eine kaputte Datei laedt die Sicherung
 * - uebernimmt einmal die alte Saved/FicsitTD/Bestwerte.json (bis 0.13); die alte Datei bleibt liegen
 */
UCLASS()
class FICSITTD_API UTDProfil : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	static UTDProfil* Get(const UObject* Kontext);

	/** einziger Schreibweg */
	FTDProfilAntwort Melde(const FTDProfilEreignis& Ereignis);

	/** Bestwert an genau diesem Kernplatz (Platz "*" = "alle Orte" aus der Zeit vor 0.14); 0 = keiner */
	int32 Bestwert(const FString& Modus, const FString& Platz, int32 Stufe, int32 Spieler = 1);

	static const TCHAR* AlleOrte() { return TEXT("*"); }
	// --- 0.14 (E6): Laufbahn und Stufen-Sperre ---
	/** alle Bestwerte, sortiert nach Modus, Spielerzahl, Platz, Stufe */
	TArray<FTDProfilEintrag> Eintraege();
	/** hoechste geschaffte Welle an diesem Kernplatz (0 = keine); Endlos faellt wie bisher auf "alle Orte" zurueck */
	int32 BesteWelle(const FString& Modus, const FString& Platz, int32 Stufe, int32 Spieler = 1);
	/** 0.14 (E7): erreichte Eintraege der Dienstakte (Schluessel), in der Reihenfolge des Erreichens */
	TArray<FString> Akte();
	/** Datum, an dem ein Eintrag erreicht wurde (leer = nicht erreicht) */
	FString AkteDatum(const FString& Schluessel);
	/** ein gewonnener Einsatz auf dieser oder einer hoeheren Stufe, an irgendeinem Kernplatz, mit beliebiger Spielerzahl */
	bool HatSieg(int32 AbStufe, const TCHAR* Modus = TEXT("Einsatz"));
	/** 1 Normal, 2 Hart (nach einem Sieg auf Normal), 3 Albtraum (nach einem Sieg auf Hart). Erkundung und Normal sind immer frei */
	int32 HoechsteFreieStufe(const TCHAR* Modus = TEXT("Einsatz"));

	/** Unterordner des Plattformkontos, wie ihn das Spiel fuer die Spielstaende benutzt (Steam-ID, Epic-ID oder "common"); "lokal", wenn es keinen gibt */
	FString Konto() const;
	/** true = Selbsttest laeuft in diesem Prozess, das Profil liegt unter Profil-Test */
	bool IstTestprofil() const;
	/** Saved/FicsitTD bzw. Saved/FicsitTD/Profil-Test */
	FString Wurzel() const;
	FString Datei() const;
	/** eine Zeile fuer Log und Testbericht: Pfad, Eintraege, Herkunft */
	FString Zustand();

	// --- nur fuer den Selbsttest (wirken nur im Testprofil) ---
	/** Profil, Sicherung und alte Bestwerte im Testordner loeschen */
	bool TestLeere();
	/** alte Bestwerte.json (Format bis 0.13) in den Testordner schreiben und das Profil neu aufbauen */
	bool TestSchreibeAlt(const TMap<FString, int32>& Werte, bool bFremdeMarke = false);   // 01.12. L9: Marke eines anderen Kontos
	/** Profil.json unlesbar machen und neu laden (erwartet: die Sicherung wird geladen) */
	bool TestBeschaedige();

private:
	void StelleSicherGeladen();
	bool LiesDatei(const FString& Pfad, TSharedPtr<FJsonObject>& Out) const;
	void UebernimmAlt();
	bool Speichere();
	void Verwirf();
	static FString Schluessel(const FString& Modus, const FString& Platz, int32 Stufe, int32 Spieler);
	TSharedPtr<FJsonObject> Bestwerte();

	TSharedPtr<FJsonObject> mDaten;
	bool mGeladen = false;
	/** die Hauptdatei war beim Laden lesbar (sonst wird sie nicht zur Sicherung gemacht) */
	/** 30.11. (Gegencheck 0.14 L8): Datei aus einer neueren Mod-Version (Format hoeher) - lesen ja, nie ueberschreiben */
	bool mNurLesen = false;
	bool mHauptdateiGut = false;
	FString mHerkunft;
	FString mKonto;
};
