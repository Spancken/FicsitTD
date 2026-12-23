#pragma once

#include "CoreMinimal.h"
#include "Subsystem/ModSubsystem.h"
#include "TDWellenStatistik.h"
#include "TDZustand.generated.h"

class ATDDefenseCore;
class ATDTurretBase;
class AFGCreature;

/** 0.14 (E4): Schluessel und Zahl - fuer gekaufte Kontingente und Talente (TMap wird nicht uebertragen) */
USTRUCT()
struct FICSITTD_API FTDNetzPaar
{
	GENERATED_BODY()
	UPROPERTY()
	FString Key;
	UPROPERTY()
	int32 Wert = 0;
};

/** 0.14 (E4): Stand einer Gegnerart der laufenden Welle (Seitenleiste des Mitspielers) */
USTRUCT()
struct FICSITTD_API FTDNetzArt
{
	GENERATED_BODY()
	UPROPERTY()
	FString Pfad;
	UPROPERTY()
	int32 Lebend = 0;
	UPROPERTY()
	int32 Offen = 0;
	UPROPERTY()
	int32 Gesamt = 0;
	UPROPERTY()
	bool bBoss = false;
};

/** 0.14 (E4): was ein Mitspieler von einem Turm wissen muss. Gebaeude des Spiels schlafen im Netz, solange niemand ihr Fenster
 *  offen hat (mToggleDormancyOnInteraction) - deshalb laufen diese Werte gesammelt ueber den Zustandstraeger. */
USTRUCT()
struct FICSITTD_API FTDNetzTurm
{
	GENERATED_BODY()
	UPROPERTY()
	TObjectPtr<ATDTurretBase> Turm;
	UPROPERTY()
	TObjectPtr<AFGCreature> Ziel;
	UPROPERTY()
	uint8 Level = 1;
	UPROPERTY()
	uint8 ZielModus = 0;
	/** Zustand der Statuslampe wie auf dem Server (ATDTurretBase::mLampenZustand) */
	UPROPERTY()
	int8 Lampe = -1;
	UPROPERTY()
	float LP = 0.f;
	UPROPERTY()
	int32 Kills = 0;
	UPROPERTY()
	int32 Schuesse = 0;
	UPROPERTY()
	FString Familie;
	/** Uebersteuern: Ende und Ende der Pause als Serverzeit, -1 = aus */
	UPROPERTY()
	float UeberBis = -1.f;
	UPROPERTY()
	float UeberPauseBis = -1.f;
	/** 02.12.2026 (Transparenz): Messung der letzten Welle (ATDTurretBase::MerkeLetzteWelle) fuer das Turmfenster */
	UPROPERTY()
	int32 LetzteWelle = 0;
	UPROPERTY()
	float LetzteMenge = 0.f;
	UPROPERTY()
	float LetzteHungrig = 0.f;
	UPROPERTY()
	float LetzteSekunden = 0.f;
	UPROPERTY()
	bool LetzteFluessig = false;
	/** 06.12. (K7): gewuenschte Turmtakt-Stufe fuer das Turmfenster des Mitspielers */
	UPROPERTY()
	uint8 Turmtakt = 0;
};

/** 0.14 (E4): Rolle eines Wellengegners (Tags eines Actors werden nicht uebertragen): 1 Elite, 2 Boss */
USTRUCT()
struct FICSITTD_API FTDNetzGegner
{
	GENERATED_BODY()
	UPROPERTY()
	TObjectPtr<AFGCreature> Kreatur;
	UPROPERTY()
	uint8 Rolle = 0;
};

/** Ein Kontingent fuer die Anzeige beim Mitspieler (Unreal uebertraegt keine TMap: Feld aus Schluessel und Werten) */
USTRUCT()
struct FICSITTD_API FTDNetzKontingent
{
	GENERATED_BODY()
	UPROPERTY()
	FString Key;
	UPROPERTY()
	int32 Belegt = 0;
	UPROPERTY()
	int32 Grenze = 0;
};

/**
 * 0.14 (Fahrplan E3, Koop-Grundlage): der Zustand, den alle Spieler sehen. Der Server sammelt ihn aus den Subsystemen
 * (Wellen, Einsatz, Pionier, Kern), Unreal uebertraegt ihn an jeden Mitspieler. Fenster und HUD eines Mitspielers lesen
 * hier, nie aus ihren eigenen (leeren) Subsystemen.
 * Gemessen im Messfenster 1 (25.11.2026): ohne das sieht der Mitspieler Welt, Tuerme und Gegner, vom Mod aber nichts.
 * Zusaetzlich auf dem Server: Spielmodus und Stufe bleiben waehrend eines Laufs fest (Marius 25.11.: "Host, im Lauf fest") -
 * SML laesst jeden verbundenen Spieler die Sitzungseinstellungen aendern.
 */
UCLASS()
class FICSITTD_API ATDZustand : public AModSubsystem
{
	GENERATED_BODY()
public:
	ATDZustand();
	static ATDZustand* Get(const UObject* WorldContext);

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server: Werte jetzt aus den Subsystemen lesen (laeuft sonst viermal je Sekunde) */
	void Sammle();
	/** Server: der Mod hat Modus oder Stufe selbst gesetzt (Startfenster, /td modus) - als neuen festen Wert uebernehmen */
	void UebernimmEinstellungen();
	/** Statuszeile fuer das HUD eines Mitspielers, in seiner Sprache aus den uebertragenen Zahlen gebaut */
	FString HudText() const;
	/** Restzeit bis zur naechsten Welle auf diesem Rechner (aus der Serverzeit), -1 = kein Countdown */
	float Countdown() const;
	/** eine Zeile fuer Log und Selbsttest */
	FString Zeile() const;

	// ---- uebertragen ----
	UPROPERTY(Replicated)
	bool mEinsatzAktiv = false;
	UPROPERTY(Replicated)
	bool mFrei = false;
	/** ETDLauf: 0 Aus, 1 Aufbau, 2 Welle */
	UPROPERTY(Replicated)
	uint8 mLauf = 0;
	UPROPERTY(Replicated)
	int32 mWelle = 0;
	UPROPERTY(Replicated)
	int32 mWellenGesamt = 0;
	UPROPERTY(Replicated)
	int32 mStufe = 1;
	/** ETDModus der Sitzung, wie ihn der Server liest */
	UPROPERTY(Replicated)
	int32 mModus = 0;
	UPROPERTY(Replicated)
	bool mEndlos = false;
	UPROPERTY(Replicated)
	bool mManuell = false;
	UPROPERTY(Replicated)
	bool mBohrung = false;
	/** Ende des Countdowns als Serverzeit (AGameStateBase::GetServerWorldTimeSeconds), -1 = keiner */
	UPROPERTY(Replicated)
	float mCountdownEnde = -1.f;
	UPROPERTY(Replicated)
	TObjectPtr<ATDDefenseCore> mKern;
	UPROPERTY(Replicated)
	float mKernLP = 0.f;
	UPROPERTY(Replicated)
	float mKernMaxLP = 0.f;
	/** 0 offen, 1 Sieg, 2 Niederlage */
	UPROPERTY(Replicated)
	int32 mLaufEnde = 0;
	UPROPERTY(Replicated)
	bool mBonusOffen = false;
	/** gemeinsamer Pionier-Rang (Marius 25.11.: Rang gemeinsam, Talente je Spieler) */
	UPROPERTY(Replicated)
	int32 mRang = 1;
	/** am Kern wartende Coupons und Festplatten (wird in E5 das Depot) */
	UPROPERTY(Replicated)
	int32 mDepotCoupons = 0;
	UPROPERTY(Replicated)
	int32 mDepotFestplatten = 0;
	UPROPERTY(Replicated)
	int32 mSpieler = 1;
	/** 30.11. (Gegencheck 0.14 L11, Entscheidung O3: es gilt das Profil des Hosts): hoechste freie Stufe beim Host (0..3) -
	 *  das Startfenster des Mitspielers zeigt sie statt seiner eigenen */
	UPROPERTY(Replicated)
	int32 mFreieStufe = 3;
	/** 30.11. (L5): Spielerzahl beim letzten Takt (nur Server) - geht einer, wird die Bereit-Abfrage neu bewertet */
	int32 mSpielerVorher = 0;
	UPROPERTY(Replicated)
	TArray<FTDNetzKontingent> mKontingente;
	/** Wellenzeile und zweite HUD-Zeile als fertiger Text in der Sprache des Servers. E5 ersetzt sie durch Schluessel,
	 *  damit jeder Rechner selbst uebersetzt (Marius 25.11.: jeder in seiner Sprache). */
	UPROPERTY(Replicated)
	FString mWellenText;
	UPROPERTY(Replicated)
	FString mHudZeile;
	/** 30.11. (Gegencheck 0.14 L20): mHudZeile ist die deutsche Fassung, das hier die englische - jeder Rechner zeigt seine */
	UPROPERTY(Replicated)
	FString mHudZeileEn;

	// ---- 0.14 (E4): Stand des Kerns, den die Fenster des Mitspielers lesen (landet dort im Kern-Actor) ----
	/** Ort des Kerns mit voller Genauigkeit: Saat des Wellenplans (die Lage eines Actors kommt gerundet an) */
	UPROPERTY(Replicated)
	FVector mKernOrt = FVector::ZeroVector;
	UPROPERTY(Replicated)
	bool mKernStartkit = false;
	UPROPERTY(Replicated)
	bool mKernLaufEndlos = false;
	UPROPERTY(Replicated)
	bool mBalancingLauf = false;
	UPROPERTY(Replicated)
	int32 mLaufSaat = 0;
	UPROPERTY(Replicated)
	int32 mKernBonusStufen = 0;
	UPROPERTY(Replicated)
	int32 mLaufEndWelle = 0;
	UPROPERTY(Replicated)
	int32 mBonusOffenZahl = 0;
	/** 02.12.2026 (Bonus B2): Angebot der offenen Wahlen (ATDDefenseCore::mBonusAngebot) - der Mitspieler sieht dieselben Karten */
	UPROPERTY(Replicated)
	TArray<int32> mBonusAngebot;
	UPROPERTY(Replicated)
	int32 mGutschriftLevel = 0;
	UPROPERTY(Replicated)
	int32 mGutschriftKontingent = 0;
	/** 02.12.2026 (Starthilfe): Schalter im Kern-Menue beim Mitspieler */
	UPROPERTY(Replicated)
	bool mStarthilfeAus = false;
	UPROPERTY(Replicated)
	bool mStarthilfeEnde = false;
	UPROPERTY(Replicated)
	int32 mPionierXP = 0;
	UPROPERTY(Replicated)
	int32 mPionierBonusPunkte = 0;
	UPROPERTY(Replicated)
	FString mLaufPlatz;
	/** 22.12. (Fahrplan 0.15 K11): Karte des Laufs und ihre Lage. Ohne sie ist der Kern beim Mitspieler kein Kartenkern:
	 *  keine Platzmarken, kein Einrasten, falsche Bauregeln (Ring statt Kartengebiet), anderer Wellenplan. */
	UPROPERTY(Replicated)
	FString mLaufKarte;
	UPROPERTY(Replicated)
	int32 mLaufKarteVersion = 0;
	UPROPERTY(Replicated)
	FVector mKarteUrsprung = FVector::ZeroVector;
	UPROPERTY(Replicated)
	float mKarteWegOben = 0.f;
	UPROPERTY(Replicated)
	float mKarteBlockOben = 0.f;
	UPROPERTY(Replicated)
	int32 mKartePlaetzeMax = -1;
	UPROPERTY(Replicated)
	TArray<FTDNetzPaar> mGekauft;
	/** 30.11. (Gegencheck 0.14 L3): Ausruestung je Spieler, "<PlayerId>|<Posten>" (die Kennung im Spielerstatus wird nicht repliziert) */
	UPROPERTY(Replicated)
	TArray<FTDNetzPaar> mGekauftJeSpieler;
	UPROPERTY(Replicated)
	TArray<FTDNetzPaar> mTalente;
	UPROPERTY(Replicated)
	TArray<FString> mBohrErfolge;
	/** Statistik der abgeschlossenen Wellen (Reiter Statistik, Phasenbericht im Bonusfenster) */
	UPROPERTY(Replicated)
	TArray<FTDWellenStat> mStatistik;

	// ---- 0.14 (E4): laufende Welle ----
	UPROPERTY(Replicated)
	float mZwischen = 600.f;
	/** Beginn der laufenden Welle als Serverzeit, -1 = keine */
	UPROPERTY(Replicated)
	float mWellenStart = -1.f;
	UPROPERTY(Replicated)
	int32 mWellenGroesse = 0;
	UPROPERTY(Replicated)
	int32 mBohrStufe = 0;
	/** Himmelsrichtungen der laufenden Welle, deutsch und englisch (23.12.: vorher nur in der Sprache des Servers) */
	UPROPERTY(Replicated)
	FString mRichtungen;
	UPROPERTY(Replicated)
	FString mRichtungenEn;
	/** Der Wellenstart wartet, weil der Kern abgeriegelt ist (leer = wartet nicht auf einen Bau) */
	UPROPERTY(Replicated)
	bool mZugangWartet = false;
	/** Name der Sperre, in der Sprache des Servers */
	UPROPERTY(Replicated)
	FString mZugangSperre;
	/** Der Wellenstart ist angefordert, haelt aber noch (Netzumbau, Frontpruefung) - Befund Testfenster 2 */
	UPROPERTY(Replicated)
	bool mStartHaelt = false;
	UPROPERTY(Replicated)
	TArray<FTDNetzArt> mArten;
	UPROPERTY(Replicated)
	FString mBossName;
	UPROPERTY(Replicated)
	FString mBossNameEn;
	UPROPERTY(Replicated)
	float mBossLP = 0.f;
	UPROPERTY(Replicated)
	float mBossMaxLP = 0.f;
	UPROPERTY(Replicated)
	int32 mBossLebend = 0;
	UPROPERTY(Replicated)
	int32 mBossGesamt = 0;
	UPROPERTY(Replicated)
	bool mBossBalken = false;
	UPROPERTY(Replicated)
	TObjectPtr<AFGCreature> mErsterBoss;
	/** Fronten des Laufs (Ort, Winkel, Weglaenge in cm; 0 = ungeprueft) und Zahl der begehbaren Richtungen */
	UPROPERTY(Replicated)
	TArray<FVector> mFrontOrte;
	UPROPERTY(Replicated)
	TArray<float> mFrontWinkel;
	UPROPERTY(Replicated)
	TArray<float> mFrontWeg;
	UPROPERTY(Replicated)
	int32 mGueltigeRichtungen = 0;
	/** Schaden je Turmart in der laufenden Welle (Seitenleiste) */
	UPROPERTY(Replicated)
	TArray<FTDTurmStat> mLive;
	/** Lebensadern (volle Wege zum Kern) fuer die Wegpruefung im Hologramm des Mitspielers: alle Punkte hintereinander und die
	 *  Laenge jedes Wegs (0 = kein voller Weg in dieser Richtung) */
	UPROPERTY(Replicated)
	TArray<FVector> mAderPunkte;
	UPROPERTY(Replicated)
	TArray<int32> mAderLaengen;
	/** Pruefsumme des Wellenplans der naechsten bzw. laufenden Welle: jeder Rechner plant selbst (gleiche Saat) und vergleicht */
	UPROPERTY(Replicated)
	int32 mPlanWelle = 0;
	UPROPERTY(Replicated)
	int32 mPlanSumme = 0;

	// ---- 0.14 (E4): Tuerme und Gegner-Rollen ----
	UPROPERTY(Replicated)
	TArray<FTDNetzTurm> mTuerme;
	UPROPERTY(Replicated)
	TArray<FTDNetzGegner> mRollen;

	// ---- 0.14 (E5): Koop-Spielregeln ----
	/** Chatzeile an alle in beiden Sprachen; jeder Rechner legt seine Fassung in den eigenen Chat (TDChat::AnAlle) */
	UFUNCTION(NetMulticast, Reliable)
	void Multi_Chat(const FString& De, const FString& En, const FString& SenderDe, const FString& SenderEn, FLinearColor Farbe);
	/** ADA-Ansage ueber ihren Schluessel: Text und Stimme waehlt jeder Rechner in seiner Sprache (TDAda::Sprich) */
	UFUNCTION(NetMulticast, Reliable)
	void Multi_Ada(const FString& Key);
	/** 0.14 (E6): Ende eines Laufs an alle Rechner. Jeder Rechner schreibt sein eigenes Profil (der Host hat es schon getan)
	 *  und zeigt sein Abschlussfenster. Welle = geschaffte Wellen, KernProzent nur bei Sieg. */
	UFUNCTION(NetMulticast, Reliable)
	void Multi_LaufEnde(const FString& Modus, const FString& Platz, int32 Stufe, int32 Spieler, int32 Welle, int32 WellenGesamt, int32 KernProzent, bool bSieg, bool bGewertet, int32 PlaetzeMax);
	/** 27.11. (Marius): Ende einer Bohrung (geschafft oder gescheitert, nicht nach einem Abbruch) an alle Rechner. Jeder Rechner
	 *  zeigt sein Abschlussfenster und merkt sich einen Erfolg in seinem eigenen Profil. Rohstoff = Klassenpfad. */
	UFUNCTION(NetMulticast, Reliable)
	void Multi_BohrEnde(const FString& Rohstoff, int32 Stufe, bool bErfolg, int32 Welle, int32 WellenGesamt, int32 KernProzent, int32 Erz, int32 Festplatten, int32 Talentpunkte, int32 XP, int32 Spieler);
	/** 0.14 (E7): neue Eintraege der Dienstakte an alle Rechner. Jeder schreibt sie in sein eigenes Profil und blendet ein,
	 *  was dort neu ist (TDDienstakte::Empfange). Spieler = Zahl der Verbundenen beim Ereignis. */
	UFUNCTION(NetMulticast, Reliable)
	void Multi_Dienstakte(const TArray<FString>& Schluessel, int32 Spieler);
	/** Bereit-Abfrage (Marius 25.11.): so viele Spieler haben sich fuer die naechste Welle bereit gemeldet */
	UPROPERTY(Replicated)
	int32 mBereitZahl = 0;
	/** Server: Spieler meldet sich bereit oder nimmt es zurueck. Sind alle verbundenen Spieler bereit, startet die Welle.
	 *  Rueckgabe: Zeile fuer sein Fenster */
	FString MeldeBereit(APlayerController* Spieler, bool& bGestartet);
	/** Server: Bereit-Meldungen verwerfen (Welle laeuft, Lauf zu Ende, Host hat sofort gestartet) */
	void LeereBereit();
	bool IstBereit(const APlayerController* Spieler) const;

private:
	void PflegeClient();
	void HalteEinstellungenFest(bool bLaeuft);
	/** 0.14 (E5): Server - Bereit-Meldungen und eigene Talente an die Fernrufe der Spieler; Mitspieler - Sprache melden */
	void PflegeSpieler();
	TArray<TWeakObjectPtr<APlayerController>> mBereitSpieler;
	bool mSpracheGemeldet = false;
	TSet<TWeakObjectPtr<APlayerController>> mKennungGemeldet;
	/** 0.14 (E4, TDSpiegel.cpp): Server - Stand des Kerns und der Tuerme einsammeln */
	void SammleKern(const ATDDefenseCore* Kern);
	void SammleTuerme();
	/** 0.14 (E4, TDSpiegel.cpp): Mitspieler - den Zustand in Kern, Subsysteme und Tuerme dieses Rechners schreiben */
	void VerteileBeimMitspieler();
	/** Mitspieler: zuletzt gesehene Zahl offener Bonuswahlen (-1 = noch keine) und uebernommene Tuerme (Log nur bei Aenderung) */
	int32 mLetzteBonusZahl = -1;
	int32 mLetzteTurmZahl = -1;
	/** Server: die Sammlung fuer Mitspieler laeuft gerade (nur mit mindestens zwei Spielern) */
	bool mSammeltFuerMitspieler = false;

	FTimerHandle mTakt;
	int32 mTaktNr = 0;
	/** Server: fester Modus und feste Stufe des laufenden Laufs */
	bool mFestGesetzt = false;
	int32 mFestModus = 0;
	int32 mFestStufe = 0;
	/** Client: letzte ins Log geschriebene Zeile (nur Aenderungen loggen) */
	FString mLetzteZeile;
};
