#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TDKernplatz.generated.h"

/** Kandidat fuer einen festen Kernplatz (Konzept-Kernplaetze.md, Abschnitt 2: aus den Kartendaten von satisfactory-calculator.com) */
struct FTDPlatzKandidat
{
	const TCHAR* Id;
	const TCHAR* Biom;
	float X;
	float Y;
	/** Hoehe der Knoten in der Umgebung (cm), nur Startwert fuer die Bodensuche */
	float ZHinweis;
	/** Stufe fest am Biom: 0 Erkundung, 1 Normal, 2 Hart, 3 Albtraum */
	int32 Stufe;
};

/** 0.69.2/0.78.6: faellbaren Bewuchs (Baeume, Bueschel) im Radius entfernen wie die Kettensaege; Rueckgabe: Anzahl */
/** 0.83: bAuchKakteen raeumt auf Frontwegen auch nicht faellbare Kakteen (BautenP1: Hogs hingen an SM_CoralCactus fest);
 *  OutUebrig sammelt die Modelle, die stehen bleiben */
FICSITTD_API int32 TDRaeumeBewuchs(class UWorld* World, const FVector& Mitte, float Radius, bool bAuchKakteen = false, TSet<FString>* OutUebrig = nullptr);

/** 01.12. abends (Befund D, Marius: "Tasche sperren"): Null-Bereich im Navigationsnetz unter der Kernplattform, vom Boden bis
 *  60 cm unter die Oberkante. In rund einem Drittel der Starts auf Fels-S8 entstand dort eine Netz-Tasche zwischen den Fundamenten;
 *  die Wegsuche lief hinein (sie liegt direkt unter dem Ziel) und stiess an ihre Knotengrenze, jeder Weg endete 17 m vor dem Kern.
 *  Mitte und Oberkante kommen aus dem Kern (er steht in der Plattformmitte), deshalb geht es auch nach dem Laden. Ersetzt eine
 *  fruehere Sperre dieses Kerns. Schalter Kernplatz.TascheSperren (1; 0 = keine, Gegenprobe). Rueckgabe: gesetzt ja/nein */
FICSITTD_API bool TDSperrePlattformTasche(class ATDDefenseCore* Kern, FString* OutWie = nullptr);

/** 0.67 (Kernplaetze S1): /td platz pruefen <Kandidat|hier [Biom]> - Gelaende, Fronten, Rohstoffe pruefen; /td platz merken <Biom> - Platz speichern */
UCLASS()
class FICSITTD_API UTDKernplatz : public UWorldSubsystem
{
	GENERATED_BODY()
public:
	static UTDKernplatz* Get(const UObject* WorldContext);
	/** 22.11. (Handspiel H1): Kern, dessen Plattform steht, waehrend der Einsatz noch auf das Navigationsnetz wartet (sonst nullptr) */
	class ATDDefenseCore* GetWartenderKern() const { return mWartetAufNetz ? mNeuerKern.Get() : nullptr; }
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	/** 0.69.1 (S4): ist die Spieleinstellung "FICSIT Tower Defense" an? */
	static bool TowerDefenseAn(const UObject* WorldContext);
	/** 0.11 (Modus Aus, Marius 15.11.: nur der Spielmodus zaehlt): ist FicsitTD in dieser Welt aktiv? Spielmodus "Einsatz",
	 *  oder ein von Hand (Entwicklermodus, Selbsttests) gestarteter Einsatz bzw. Kern-Verteidigung. Ein gebauter Kern allein zaehlt nicht. */
	static bool ModAktiv(const UObject* WorldContext);
	/** 0.11 (Marius 15.11.): Spielmodus "Endlos-Wellen" (Wellen auf Zeit, endlos, eine Front) */
	static bool IstEndlos(const UObject* WorldContext);
	/** 0.12-dev: Spielmodus 3 "Freies Spiel mit Abwehr" (HUB normal, Tuerme, Bohrung) */
	static bool IstAbwehr(const UObject* WorldContext);
	/** 05.12. (Fahrplan 0.15 K5): Spielmodus 4 "Karten" - vorgebaute Karte mit festem Weg, Turmplaetze, Werkhof */
	static bool IstKarten(const UObject* WorldContext);
	/** Erste Karte, die Spieler waehlen koennen (fester Ort, nicht nur Entwickler); nullptr, wenn es keine gibt */
	static const struct FTDKartenDaten* ErsteSpielkarte();
	/** /td modus abwehr: alte Staende auf Modus 3 stellen (bleibt im Spielstand) */
	static bool SetzeModusAbwehr(const UObject* WorldContext);
	/** Entwicklermodus: Saved/FicsitTD/Entwickler.txt oder -TDEntwickler */
	static bool Entwicklermodus();
	/** 23.11.2026 (Marius: "Oel sollte nicht zu weit weg sein"): je festem Kernplatz die Entfernung zum naechsten Rohoel-Knoten
	 *  und zur naechsten Oelquelle (Ressourcenbrunnen), eine Zeile je Platz, auch ins Log */
	static TArray<FString> OelBericht(UWorld* World);
	/** 23.11. (Marius: Oel bleibt fern, Option D "so lassen, aber sagen"): Hinweis beim Einsatzstart, wie weit und in welcher Richtung
	 *  das naechste Rohoel liegt (Knoten und Quelle). Leer, wenn keine Oelstelle geladen ist. */
	static FString OelHinweis(UWorld* World, const FVector& Kern);
	/** 16.11. (Nachpruefung B14): Selbsttest "Spielersicht" - schaltet den Entwicklermodus zur Laufzeit ab, damit ein Plan
	 *  prueft, was ein Spieler ohne Entwicklerdatei sieht. Nur der Autotest setzt das; nicht gespeichert. */
	static void SetzeSpielersicht(bool bAn);
	static bool IstSpielersicht();
	/** 0.11 (Gegencheck Einsatz, Marius 16.11.): Stufe aus der Auswahl "Stufe"; 0 = nach Startort -> OrtStufe */
	static int32 GewaehlteStufe(const UObject* WorldContext, int32 OrtStufe);
	/** 0.14 (E6, O1 bis O3, Marius 26.11.): hoechste freie Stufe (1 Normal, 2 Hart, 3 Albtraum) aus dem Profil dieses Rechners -
	 *  im Koop ist das der Host. Die Sitzungseinstellung "Alle Stufen frei" gibt 3 zurueck (bOutNotausgang = true). */
	static int32 FreieStufe(const UObject* WorldContext, bool* bOutNotausgang = nullptr);
	/** 05.12. (K5): wie FreieStufe, aber fuer einen bestimmten Modus (Karten haben eine eigene Sperre, Startfenster vor der Wahl) */
	static int32 FreieStufeFuer(const UObject* WorldContext, bool bKarten, bool* bOutNotausgang = nullptr);
	/** Stufe vor der Deckelung (Auswahl im Menue bzw. Startort) - fuer den Satz im Startfenster und im Chat */
	static int32 GewuenschteStufe(const UObject* WorldContext, int32 OrtStufe);
	/** 0.11: Spielmodus nachtraeglich auf "Einsatz" stellen (alte Staende ohne Modus 1); true, wenn gesetzt */
	static bool SetzeModusEinsatz(const UObject* WorldContext);
	/** 0.69.4 (Marius: Begruessung durch ADA): ADA-Nachricht "Einsatzbeginn" abspielen (Nachrichtensystem des Spiels, Untertitel) */
	static bool SpieleBegruessung(const UObject* WorldContext, class APawn* Spieler);
	/** 0.69.7: Projekt-ID der Init-Bank des Spiels ins Log (eigene Soundbanks brauchen sie im Kopf, sonst Fehler 92) */
	static FString PruefeWwiseInitBank();
	static const TArray<FTDPlatzKandidat>& Kandidaten();
	static const FTDPlatzKandidat* Finde(const FString& Id);
	/** Biom aus einer Eingabe (grasfelder, felsenwueste, wald, duenen); Stufe -1 = unbekannt */
	static int32 BiomAus(const FString& Eingabe, FString& OutName);
	/** Startet die Pruefung; Meldungen kommen im Chat. Id "hier" = Spielerort, Biom optional (bestimmt die Stufe) */
	FString Pruefe(const FString& Id, class APawn* Spieler, const FString& Biom = FString());
	/** Zurueck an den Ort vor der ersten Pruefung */
	FString Zurueck(class APawn* Spieler);
	/** 0.67.1: letzten gepruefte Platz als Kernplatz des Bioms speichern (Saved/FicsitTD/Kernplaetze-Auswahl.json) */
	FString Merke(const FString& Biom, const FString& Notiz, class APawn* Spieler);
	/** Gespeicherte Plaetze als Text */
	TArray<FString> Gemerkt() const;
	/** 0.68 (Marius: selbst nach Plaetzen suchen): Biom im Raster abfliegen, freie ebene Flaechen bewerten, die besten mit Fronten pruefen */
	FString StarteScan(const FString& Biom, class APawn* Spieler, bool bKarten = false);
	FString StoppeScan();
	/** 0.15 K4 (Fahrplan-0.15, Konzept-Karten-Modus 5 B): Treffer der letzten Kartenortsuche dieser Sitzung (Rang ab 1) -
	 *  Mitte der Karte (X/Y) und Bodenhoehe; false, wenn es keinen gibt. TDKartenOrt.cpp */
	static bool KartenOrt(const FString& KarteId, int32 Rang, FVector& OutMitte);
	/** 0.15 K4: Spieler schwebend ueber einen Treffer der Kartenortsuche bringen (fuer Fotos und die Probe dort) */
	FString ZeigeKartenOrt(const FString& KarteId, int32 Rang, class APawn* Spieler);
	/** 0.69 (S3): festen Platz des Bioms (zufaellig oder Nr) anfliegen, Plattform aus Fundamenten und Kern bauen, Einsatz starten */
	FString BauePlatz(const FString& Biom, const FString& Nr, class APawn* Spieler);
	/** 0.83.1 (Analyse 07.11.: Kernplatz je Selbsttest-Lauf zufaellig, Laeufe nicht vergleichbar): Platz-Nr. fuer den naechsten
	 *  automatischen Bau beim neuen Spiel. Leer = zufaellig (normales Spiel); der Selbsttest setzt sie vor dem Neustart. */
	static FString sVorgabePlatz;
	/** 05.12. (K5): Karte fuer den naechsten Start im Modus Karten (Selbsttest "NeuesSpiel.Karte"), gilt einmal */
	static FString sVorgabeKarte;
	/** 05.12. (K5): Karte an ihrem festen Ort bauen (Spielmodus 4): hinfliegen, auf Boden warten, bauen, Netz abwarten, Einsatz starten */
	FString BaueKarte(const FString& KarteId, class APawn* Spieler);

private:
	void SucheBoden();
	void WarteAufNetz();
	void Auswerten();
	void Melde(const FString& Text) const;
	void Melde(const struct FTDZwei& Text) const;
	/** Anteil der 16 Messpunkte in Front-Entfernung, die schon auf dem Navigationsnetz liegen */
	int32 NetzPunkte() const;
	/** Boden unter X/Y (Landschaft, sonst ebene Flaeche wie Duenen); bHindernis = darueber steht etwas (Baum, Fels, Gebaeude) */
	bool Boden(float X, float Y, float ZMitte, FVector& Out, bool& bHindernis, FString& Hindernis) const;
	static FString AuswahlDatei();
	/** 0.67.2: Navigationsnetz-Invoker (320 m) auf der Platzmitte, wie ihn der Kern hat - sonst gibt es Netz nur um den Spieler (~100 m) */
	void SetzeInvoker(const FVector& Ort);
	void EntferneInvoker();
	/** 0.68.2 (Test: in den Duenen Schaden bis zum Tod): waehrend Scan und Pruefung unverwundbar und volle Gesundheit */
	void Schuetze(bool bAn);
	void BaueJetzt();
	void BaueKarteJetzt();
	/** 05.12. (K5): Karte des laufenden Baus ("" = Kernplatz) */
	FString mKarte;
	bool mBauen = false;
	/** S4: beim ersten Laden eines TD-Spielstands automatisch bauen, sobald der Spieler steht */
	void PruefeTDStart();
	FTimerHandle mStartTimer;
	int32 mStehtSeit = 0;
public:
	/** 18.11. (Marius: Modus-Wahl im Menue fuer Tester kaum zu finden): Startfenster nach der Landung oeffnen (bOhnePruefung: Befehl /td startfenster) */
	void OeffneStartfenster(bool bOhnePruefung = false);
	/** Aus dem Startfenster: Spielmodus und Stufe uebernehmen; Einsatz/Endlos bauen danach den Kernplatz */
	void StartfensterGewaehlt(int32 Modus, int32 Stufe, const FString& Karte = FString());
	UPROPERTY()
	TObjectPtr<class UTDStartfenster> mStartfenster;
	/** 18.11. (Marius: nach der Landung und nach der Wahl passiert lange sichtbar nichts): Fortschritt der Vorbereitung zeigen.
	 *  0 Platz anfliegen, 1 Gelaende laden, 2 Plattform bauen, 3 Wege der Gegner berechnen, 4 bereit (schliesst nach 3 s) */
	void Fortschritt(int32 Schritt);
	UPROPERTY()
	TObjectPtr<class UTDVorbereitung> mVorbereitung;
private:
	/** 0.9.6: automatische Kernplatz-Versuche (scheitert die Bodensuche, kommt ein anderer Platz dran) */
	int32 mStartVersuche = 0;
	/** 0.69.1: Einsatz erst starten, wenn das Navigationsnetz um den neuen Kern steht (Test 0.69.0: Ansage "0 von 16") */
	void WarteNetzFuerEinsatz();
	TWeakObjectPtr<class ATDDefenseCore> mNeuerKern;
	/** 22.11. (H1): Plattform steht, Einsatz wartet noch auf das Netz */
	bool mWartetAufNetz = false;
	int32 mEinsatzWarten = 0;
	bool mNetzAufgefrischt = false;   // 0.9.4: Netz um die neue Plattform einmal neu erzeugen lassen
	TWeakObjectPtr<AActor> mInvoker;

	// ---- Scan (0.68) ----
	struct FScanPunkt { float Z = 0.f; bool bHindernis = false; bool bWasser = false; bool bFest = false; /* 0.15 K4: Hindernis ist kein Bewuchs (Fels, Klippe) */ };
	struct FScanTreffer { FVector Ort; float Hub = 0.f; int32 Hindernisse = 0; float Frei = 0.f; float Eben = 0.f; float Rau = 0.f; float Wert = 0.f; int32 Richtungen = -1; FString Fronten; };
	void ScanSchritt();
	void ScanMessen();
	void ScanBewerten();
	/** 0.15 K4: statt Kernplaetzen Orte fuer jede Karte (Kartenflaeche, Werkhof mit Knoten, Rand) bewerten - TDKartenOrt.cpp */
	void ScanBewertenKarten();
	/** Phase 2: naechsten Treffer mit voller Pruefung (Netz, Fronten) ansehen */
	void ScanNaechstePruefung();
	bool mScanLaeuft = false;
	int32 mScanPhase = 0;
	FString mScanBiom;
	int32 mScanStufe = 1;
	TArray<FVector2D> mScanStationen;
	int32 mScanIndex = 0;
	int32 mScanWarten = 0;
	float mScanZ = 0.f;
	double mScanStart = 0.0;
	TMap<FIntPoint, FScanPunkt> mScanKarte;
	/** 0.15 K4: Kartenortsuche statt Kernplatz-Scan; Knoten und Nester werden beim Abfliegen gesammelt (geladen ist nur die Naehe) */
	bool mScanKarten = false;
	struct FScanKnoten { FVector Ort; FString Art; bool bRein = false; };
	TMap<FString, FScanKnoten> mScanKnoten;
	TMap<FString, FVector> mScanNester;
	TArray<FScanTreffer> mScanTreffer;
	int32 mScanPruefIndex = 0;
	FTimerHandle mScanTimer;

	TWeakObjectPtr<class APawn> mSpieler;
	FString mId;
	FString mBiom;
	int32 mStufe = 1;
	FVector mZiel = FVector::ZeroVector;
	FVector mBodenMitte = FVector::ZeroVector;
	bool mHatRueckweg = false;
	FVector mRueckweg = FVector::ZeroVector;
	int32 mVersuche = 0;
	int32 mNetzVersuche = 0;
	int32 mNetzLetzte = -1;
	int32 mNetzGleich = 0;
	FTimerHandle mTimer;
	/** Ergebnis der letzten Pruefung (fuer merken) */
	bool mHatErgebnis = false;
	FVector mErgebnisOrt = FVector::ZeroVector;
	float mErgebnisHub = 0.f;
	int32 mErgebnisHindernisse = 0;
	int32 mErgebnisRichtungen = 0;
	int32 mErgebnisNetz = 0;
	FString mErgebnisFronten;
	FString mErgebnisRohstoffe;
};
