#pragma once

#include "CoreMinimal.h"
#include "Subsystem/ModSubsystem.h"
#include "TDZustand.generated.h"

class ATDDefenseCore;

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
	UPROPERTY(Replicated)
	TArray<FTDNetzKontingent> mKontingente;
	/** Wellenzeile und zweite HUD-Zeile als fertiger Text in der Sprache des Servers. E5 ersetzt sie durch Schluessel,
	 *  damit jeder Rechner selbst uebersetzt (Marius 25.11.: jeder in seiner Sprache). */
	UPROPERTY(Replicated)
	FString mWellenText;
	UPROPERTY(Replicated)
	FString mHudZeile;

private:
	void PflegeClient();
	void HalteEinstellungenFest(bool bLaeuft);

	FTimerHandle mTakt;
	int32 mTaktNr = 0;
	/** Server: fester Modus und feste Stufe des laufenden Laufs */
	bool mFestGesetzt = false;
	int32 mFestModus = 0;
	int32 mFestStufe = 0;
	/** Client: letzte ins Log geschriebene Zeile (nur Aenderungen loggen) */
	FString mLetzteZeile;
};
