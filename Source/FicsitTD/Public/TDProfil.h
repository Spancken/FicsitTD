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
	/** "LaufEnde" (0.14). Weitere Arten kommen mit der Dienstakte. */
	FString Art = TEXT("LaufEnde");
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
	bool TestSchreibeAlt(const TMap<FString, int32>& Werte);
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
	bool mHauptdateiGut = false;
	FString mHerkunft;
	FString mKonto;
};
