#include "TDZustand.h"
#include "FicsitTDModule.h"
#include "TDNetz.h"
#include "TDDefenseCore.h"
#include "TDEinsatz.h"
#include "TDGameInstanceModule.h"
#include "TDPionier.h"
#include "TDSprache.h"
#include "TDWaveSubsystem.h"
#include "SessionSettings/SessionSettingsManager.h"
#include "Subsystem/SubsystemActorManager.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

// 0.14 (Fahrplan E3, 26.11.2026): replizierter Zustand fuer alle Spieler. Beschreibung in TDZustand.h.

ATDZustand::ATDZustand()
{
	ReplicationPolicy = ESubsystemReplicationPolicy::SpawnOnServer_Replicate;
	PrimaryActorTick.bCanEverTick = false;
	// AFGSubsystem ist immer relevant; viermal je Sekunde reicht fuer Anzeige (Countdown rechnet jeder Rechner selbst)
	SetNetUpdateFrequency(4.f);
}

ATDZustand* ATDZustand::Get(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	USubsystemActorManager* Manager = World ? World->GetSubsystem<USubsystemActorManager>() : nullptr;
	return Manager ? Manager->GetSubsystemActor<ATDZustand>() : nullptr;
}

void ATDZustand::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDZustand, mEinsatzAktiv);
	DOREPLIFETIME(ATDZustand, mFrei);
	DOREPLIFETIME(ATDZustand, mLauf);
	DOREPLIFETIME(ATDZustand, mWelle);
	DOREPLIFETIME(ATDZustand, mWellenGesamt);
	DOREPLIFETIME(ATDZustand, mStufe);
	DOREPLIFETIME(ATDZustand, mModus);
	DOREPLIFETIME(ATDZustand, mEndlos);
	DOREPLIFETIME(ATDZustand, mManuell);
	DOREPLIFETIME(ATDZustand, mBohrung);
	DOREPLIFETIME(ATDZustand, mCountdownEnde);
	DOREPLIFETIME(ATDZustand, mKern);
	DOREPLIFETIME(ATDZustand, mKernLP);
	DOREPLIFETIME(ATDZustand, mKernMaxLP);
	DOREPLIFETIME(ATDZustand, mLaufEnde);
	DOREPLIFETIME(ATDZustand, mBonusOffen);
	DOREPLIFETIME(ATDZustand, mRang);
	DOREPLIFETIME(ATDZustand, mDepotCoupons);
	DOREPLIFETIME(ATDZustand, mDepotFestplatten);
	DOREPLIFETIME(ATDZustand, mSpieler);
	DOREPLIFETIME(ATDZustand, mKontingente);
	DOREPLIFETIME(ATDZustand, mWellenText);
	DOREPLIFETIME(ATDZustand, mHudZeile);
	// 0.14 (E4): Kern
	DOREPLIFETIME(ATDZustand, mKernOrt);
	DOREPLIFETIME(ATDZustand, mKernStartkit);
	DOREPLIFETIME(ATDZustand, mKernLaufEndlos);
	DOREPLIFETIME(ATDZustand, mBalancingLauf);
	DOREPLIFETIME(ATDZustand, mLaufSaat);
	DOREPLIFETIME(ATDZustand, mKernBonusStufen);
	DOREPLIFETIME(ATDZustand, mLaufEndWelle);
	DOREPLIFETIME(ATDZustand, mBonusOffenZahl);
	DOREPLIFETIME(ATDZustand, mPionierXP);
	DOREPLIFETIME(ATDZustand, mPionierBonusPunkte);
	DOREPLIFETIME(ATDZustand, mLaufPlatz);
	DOREPLIFETIME(ATDZustand, mGekauft);
	DOREPLIFETIME(ATDZustand, mTalente);
	DOREPLIFETIME(ATDZustand, mBohrErfolge);
	DOREPLIFETIME(ATDZustand, mStatistik);
	// 0.14 (E4): laufende Welle
	DOREPLIFETIME(ATDZustand, mZwischen);
	DOREPLIFETIME(ATDZustand, mWellenStart);
	DOREPLIFETIME(ATDZustand, mWellenGroesse);
	DOREPLIFETIME(ATDZustand, mBohrStufe);
	DOREPLIFETIME(ATDZustand, mRichtungen);
	DOREPLIFETIME(ATDZustand, mZugangWartet);
	DOREPLIFETIME(ATDZustand, mZugangSperre);
	DOREPLIFETIME(ATDZustand, mStartHaelt);
	DOREPLIFETIME(ATDZustand, mArten);
	DOREPLIFETIME(ATDZustand, mBossName);
	DOREPLIFETIME(ATDZustand, mBossLP);
	DOREPLIFETIME(ATDZustand, mBossMaxLP);
	DOREPLIFETIME(ATDZustand, mBossLebend);
	DOREPLIFETIME(ATDZustand, mBossGesamt);
	DOREPLIFETIME(ATDZustand, mBossBalken);
	DOREPLIFETIME(ATDZustand, mErsterBoss);
	DOREPLIFETIME(ATDZustand, mFrontOrte);
	DOREPLIFETIME(ATDZustand, mFrontWinkel);
	DOREPLIFETIME(ATDZustand, mFrontWeg);
	DOREPLIFETIME(ATDZustand, mGueltigeRichtungen);
	DOREPLIFETIME(ATDZustand, mLive);
	DOREPLIFETIME(ATDZustand, mAderPunkte);
	DOREPLIFETIME(ATDZustand, mAderLaengen);
	DOREPLIFETIME(ATDZustand, mPlanWelle);
	DOREPLIFETIME(ATDZustand, mPlanSumme);
	// 0.14 (E4): Tuerme und Gegner-Rollen
	DOREPLIFETIME(ATDZustand, mTuerme);
	DOREPLIFETIME(ATDZustand, mRollen);
}

void ATDZustand::BeginPlay()
{
	Super::BeginPlay();
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return;
	}
	if (HasAuthority())
	{
		World->GetTimerManager().SetTimer(mTakt, this, &ATDZustand::Sammle, 0.25f, true, 1.f);
		UE_LOG(LogFicsitTD, Log, TEXT("Zustand: Server sammelt den Spielzustand fuer Mitspieler (viermal je Sekunde)"));
	}
	else
	{
		// 0.14 (E4): viermal je Sekunde wie der Server - Tuerme drehen auf ihr Ziel, Leisten zeigen den Stand der Welle
		World->GetTimerManager().SetTimer(mTakt, this, &ATDZustand::PflegeClient, 0.25f, true, 0.5f);
		UE_LOG(LogFicsitTD, Log, TEXT("Zustand: beim Mitspieler angekommen - %s"), *Zeile());
	}
}

void ATDZustand::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(mTakt);
	}
	Super::EndPlay(EndPlayReason);
}

void ATDZustand::Sammle()
{
	UWorld* World = GetWorld();
	UTDWaveSubsystem* Waves = World ? World->GetSubsystem<UTDWaveSubsystem>() : nullptr;
	UTDEinsatzSubsystem* Einsatz = World ? World->GetSubsystem<UTDEinsatzSubsystem>() : nullptr;
	if (!Waves || !Einsatz || !HasAuthority())
	{
		return;
	}
	++mTaktNr;
	ATDDefenseCore* Kern = Einsatz->GetKern();
	const bool bLaeuft = Waves->LaeuftKernVerteidigung();
	mEinsatzAktiv = Einsatz->IstAktiv();
	mFrei = Einsatz->IstFrei();
	mLauf = Waves->LaeuftWelle() ? 2 : bLaeuft ? 1 : 0;
	mWelle = Waves->GetWelle();
	mWellenGesamt = Waves->mWellenGesamt;
	mStufe = Waves->GetLaufStufe();
	mEndlos = Waves->IstEndlos();
	mManuell = Waves->IstManuell();
	mBohrung = Waves->IstBohrung();
	mKern = Kern;
	mKernLP = Kern ? Kern->GetTDHealth() : 0.f;
	mKernMaxLP = Kern ? Kern->GetTDMaxHealth() : 0.f;
	mLaufEnde = Einsatz->LaufEnde();
	mBonusOffen = Einsatz->EndlosBonusOffen();
	mDepotCoupons = Kern ? Kern->mEinsatzPunkte : 0;
	mDepotFestplatten = Kern ? Kern->mFPOffen : 0;
	mSpieler = TDNetz::SpielerZahl(this);
	if (const UTDPionier* Pionier = UTDPionier::Get(this))
	{
		mRang = Pionier->GetRang();
	}
	// Countdown als Ende in Serverzeit: jeder Rechner zaehlt selbst herunter. Nur bei einem Sprung neu senden
	// (Start, Vorziehen, Pause), nicht bei jedem Rundungsrest.
	// 0.14 (E4): bei Wellen auf Knopfdruck steht der Countdown - dann keinen senden (das Ende wanderte sonst mit der Uhr mit)
	const float Rest = Waves->IstManuell() && Waves->GetCountdown() > 0.f ? -1.f : Waves->GetCountdown();
	const AGameStateBase* Spiel = World->GetGameState();
	const float Ende = Rest >= 0.f && Spiel ? static_cast<float>(Spiel->GetServerWorldTimeSeconds()) + Rest : -1.f;
	if ((Ende < 0.f) != (mCountdownEnde < 0.f) || FMath::Abs(Ende - mCountdownEnde) > 0.75f)
	{
		mCountdownEnde = Ende;
	}
	// Wellenzeile wie im HUD des Hosts
	FString Lauf = Waves->GetLaufText();
	if (!Lauf.Split(TEXT(", aus "), &Lauf, nullptr))
	{
		Lauf.Split(TEXT(", from "), &Lauf, nullptr);
	}
	mWellenText = Waves->LaeuftWelle() ? Lauf : bLaeuft ? Waves->GetBereitText() : FString();
	mHudZeile = Einsatz->GetHudZeile();
	// 0.14 (E4): alles, was Fenster, Leisten, Bauregeln und Tuerme des Mitspielers brauchen (TDSpiegel.cpp).
	// Unveraenderte Werte kosten im Netz nichts - Unreal sendet nur, was sich geaendert hat.
	// Nur mit verbundenem Mitspieler: im Einzelspieler liest niemand diese Felder, die Sammlung kostet dort keine Rechenzeit.
	const bool bMitspieler = mSpieler > 1;
	if (bMitspieler != mSammeltFuerMitspieler)
	{
		mSammeltFuerMitspieler = bMitspieler;
		UE_LOG(LogFicsitTD, Log, TEXT("Zustand: Sammlung fuer Mitspieler %s (%d Spieler)"), bMitspieler ? TEXT("an - Kern, Welle, Tuerme, Gegner-Rollen, Lebensadern") : TEXT("aus"), mSpieler);
	}
	if (bMitspieler)
	{
		SammleKern(Kern);
		Waves->FuelleNetz(*this);
		SammleTuerme();
	}
	if (const UTDWellenStatistik* Statistik = bMitspieler ? UTDWellenStatistik::Get(this) : nullptr)
	{
		// Schaden je Turmart der laufenden Welle, einmal je Sekunde (geht ueber alle Tuerme)
		if (!Waves->LaeuftWelle())
		{
			mLive.Reset();
		}
		else if (mTaktNr % 4 == 0)
		{
			mLive = Statistik->Live();
		}
	}
	// Kontingente einmal je Sekunde (die Zaehlung geht ueber alle Gebaeude)
	if (mTaktNr % 4 == 0)
	{
		TArray<FTDNetzKontingent> Neu;
		if (mEinsatzAktiv)
		{
			for (const FTDKontingentZeile& Z : Einsatz->KontingentZeilen())
			{
				FTDNetzKontingent K;
				K.Key = Z.Key;
				K.Belegt = Z.Belegt;
				K.Grenze = Z.Grenze;
				Neu.Add(K);
			}
		}
		bool bGleich = Neu.Num() == mKontingente.Num();
		for (int32 i = 0; bGleich && i < Neu.Num(); ++i)
		{
			bGleich = Neu[i].Key == mKontingente[i].Key && Neu[i].Belegt == mKontingente[i].Belegt && Neu[i].Grenze == mKontingente[i].Grenze;
		}
		if (!bGleich)
		{
			mKontingente = MoveTemp(Neu);
		}
	}
	HalteEinstellungenFest(mEinsatzAktiv || bLaeuft);
}

void ATDZustand::UebernimmEinstellungen()
{
	const UWorld* World = GetWorld();
	const USessionSettingsManager* Einstellungen = World ? World->GetSubsystem<USessionSettingsManager>() : nullptr;
	if (Einstellungen)
	{
		mFestModus = Einstellungen->GetIntOptionValue(UTDGameInstanceModule::ModusId);
		mFestStufe = Einstellungen->GetIntOptionValue(UTDGameInstanceModule::StufeId);
		mModus = mFestModus;
	}
}

void ATDZustand::HalteEinstellungenFest(bool bLaeuft)
{
	UWorld* World = GetWorld();
	USessionSettingsManager* Einstellungen = World ? World->GetSubsystem<USessionSettingsManager>() : nullptr;
	if (!Einstellungen)
	{
		return;
	}
	const int32 Modus = Einstellungen->GetIntOptionValue(UTDGameInstanceModule::ModusId);
	const int32 Stufe = Einstellungen->GetIntOptionValue(UTDGameInstanceModule::StufeId);
	if (!bLaeuft || !mFestGesetzt)
	{
		// ohne Lauf darf die Einstellung frei geaendert werden; der Stand bei Laufbeginn wird der feste Wert
		mFestModus = Modus;
		mFestStufe = Stufe;
		mFestGesetzt = bLaeuft;
		mModus = Modus;
		return;
	}
	if (Modus == mFestModus && Stufe == mFestStufe)
	{
		return;
	}
	// Marius 25.11.: Modus und Stufe waehlt der Host, im Lauf sind sie fest. SML laesst jeden verbundenen Spieler die
	// Sitzungseinstellungen aendern - eine Aenderung waehrend des Laufs wird zurueckgesetzt. Aendert der Mod selbst
	// (Startfenster, /td modus), ruft er UebernimmEinstellungen.
	UE_LOG(LogFicsitTD, Log, TEXT("Zustand: Spielmodus/Stufe im Lauf geaendert (%d/%d -> %d/%d) - zurueckgesetzt"), mFestModus, mFestStufe, Modus, Stufe);
	Einstellungen->ForceSetOptionValue(UTDGameInstanceModule::ModusId, FVariant(mFestModus), Einstellungen);
	Einstellungen->ForceSetOptionValue(UTDGameInstanceModule::StufeId, FVariant(mFestStufe), Einstellungen);
	if (const UTDEinsatzSubsystem* Einsatz = World->GetSubsystem<UTDEinsatzSubsystem>())
	{
		Einsatz->Melde(TDT(TEXT("Spielmodus und Stufe sind während eines Laufs fest. Die Änderung wurde zurückgenommen."),
			TEXT("Game mode and difficulty are fixed during a run. The change was reverted.")));
	}
}

float ATDZustand::Countdown() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* Spiel = World ? World->GetGameState() : nullptr;
	if (mCountdownEnde < 0.f || !Spiel)
	{
		return -1.f;
	}
	return FMath::Max(0.f, mCountdownEnde - static_cast<float>(Spiel->GetServerWorldTimeSeconds()));
}

FString ATDZustand::HudText() const
{
	const FString Welle = mLauf == 0 || mWellenText.IsEmpty() ? TDT(TEXT("Kein Lauf"), TEXT("No run")) : mWellenText;
	const FString Erste = TDF(TEXT("%s  |  Kern %.0f %%  |  Rang %d  |  %d Spieler"), TEXT("%s  |  Core %.0f %%  |  Rank %d  |  %d players"), *Welle,
		mKernMaxLP > 0.f ? 100.f * mKernLP / mKernMaxLP : 0.f, mRang, mSpieler);
	return mHudZeile.IsEmpty() ? Erste : Erste + TEXT("\n") + mHudZeile;
}

FString ATDZustand::Zeile() const
{
	static const TCHAR* LaufName[] = { TEXT("aus"), TEXT("Aufbau"), TEXT("Welle") };
	return FString::Printf(TEXT("Einsatz %s, Lauf %s, Welle %d/%d, Stufe %d, Modus %d, Kern %.0f/%.0f, %d Kontingente, %d Spieler"),
		mEinsatzAktiv ? TEXT("aktiv") : TEXT("aus"), LaufName[FMath::Clamp<int32>(mLauf, 0, 2)], mWelle, mWellenGesamt, mStufe, mModus, mKernLP, mKernMaxLP,
		mKontingente.Num(), mSpieler);
}

void ATDZustand::PflegeClient()
{
	UWorld* World = GetWorld();
	if (!World || !TDNetz::IstClient(this))
	{
		return;
	}
	// 0.14 (E4): der Zustand landet in Kern, Subsystemen und Tuermen dieses Rechners - Fenster, HUD, Leisten und Bauregeln
	// lesen dort wie beim Host. Die Statuszeile blendet das Einsatz-Subsystem dabei ein und aus.
	VerteileBeimMitspieler();
	// nur Wechsel ins Log (Nachweis im Zwei-Instanzen-Test: der Mitspieler sieht die Welle des Hosts)
	const FString Kurz = FString::Printf(TEXT("%d|%d|%d|%d"), mEinsatzAktiv ? 1 : 0, mLauf, mWelle, mWellenGesamt);
	if (Kurz != mLetzteZeile)
	{
		mLetzteZeile = Kurz;
		UE_LOG(LogFicsitTD, Log, TEXT("Zustand (Mitspieler): %s"), *Zeile());
	}
}
