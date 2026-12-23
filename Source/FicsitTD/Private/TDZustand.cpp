#include "TDZustand.h"
#include "FicsitTDModule.h"
#include "TDNetz.h"
#include "TDDefenseCore.h"
#include "TDEinsatz.h"
#include "TDAda.h"
#include "TDChat.h"
#include "TDFernruf.h"
#include "TDGameInstanceModule.h"
#include "TDPionier.h"
#include "TDKernplatz.h"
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
	DOREPLIFETIME(ATDZustand, mFreieStufe);
	DOREPLIFETIME(ATDZustand, mKontingente);
	DOREPLIFETIME(ATDZustand, mWellenText);
	DOREPLIFETIME(ATDZustand, mHudZeile);
	DOREPLIFETIME(ATDZustand, mHudZeileEn);
	// 0.14 (E4): Kern
	DOREPLIFETIME(ATDZustand, mKernOrt);
	DOREPLIFETIME(ATDZustand, mKernStartkit);
	DOREPLIFETIME(ATDZustand, mKernLaufEndlos);
	DOREPLIFETIME(ATDZustand, mBalancingLauf);
	DOREPLIFETIME(ATDZustand, mLaufSaat);
	DOREPLIFETIME(ATDZustand, mKernBonusStufen);
	DOREPLIFETIME(ATDZustand, mLaufEndWelle);
	DOREPLIFETIME(ATDZustand, mBonusOffenZahl);
	DOREPLIFETIME(ATDZustand, mBonusAngebot);   // 02.12.2026 (Bonus B2)
	DOREPLIFETIME(ATDZustand, mGutschriftLevel);
	DOREPLIFETIME(ATDZustand, mGutschriftKontingent);
	DOREPLIFETIME(ATDZustand, mStarthilfeAus);   // 02.12.2026 (Starthilfe)
	DOREPLIFETIME(ATDZustand, mStarthilfeEnde);
	DOREPLIFETIME(ATDZustand, mPionierXP);
	DOREPLIFETIME(ATDZustand, mPionierBonusPunkte);
	DOREPLIFETIME(ATDZustand, mLaufPlatz);
	DOREPLIFETIME(ATDZustand, mLaufKarte);   // 22.12. (K11): Karte des Laufs
	DOREPLIFETIME(ATDZustand, mLaufKarteVersion);
	DOREPLIFETIME(ATDZustand, mKarteUrsprung);
	DOREPLIFETIME(ATDZustand, mKarteWegOben);
	DOREPLIFETIME(ATDZustand, mKarteBlockOben);
	DOREPLIFETIME(ATDZustand, mKartePlaetzeMax);
	DOREPLIFETIME(ATDZustand, mGekauft);
	DOREPLIFETIME(ATDZustand, mGekauftJeSpieler);
	DOREPLIFETIME(ATDZustand, mTalente);
	DOREPLIFETIME(ATDZustand, mBohrErfolge);
	DOREPLIFETIME(ATDZustand, mStatistik);
	// 0.14 (E4): laufende Welle
	DOREPLIFETIME(ATDZustand, mZwischen);
	DOREPLIFETIME(ATDZustand, mWellenStart);
	DOREPLIFETIME(ATDZustand, mWellenGroesse);
	DOREPLIFETIME(ATDZustand, mBohrStufe);
	DOREPLIFETIME(ATDZustand, mRichtungen);
	DOREPLIFETIME(ATDZustand, mRichtungenEn);
	DOREPLIFETIME(ATDZustand, mZugangWartet);
	DOREPLIFETIME(ATDZustand, mZugangSperre);
	DOREPLIFETIME(ATDZustand, mStartHaelt);
	DOREPLIFETIME(ATDZustand, mArten);
	DOREPLIFETIME(ATDZustand, mBossName);
	DOREPLIFETIME(ATDZustand, mBossNameEn);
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
	// 0.14 (E5)
	DOREPLIFETIME(ATDZustand, mBereitZahl);
}

// ---- 0.14 (E5): Koop-Spielregeln ----

void ATDZustand::Multi_Chat_Implementation(const FString& De, const FString& En, const FString& SenderDe, const FString& SenderEn, FLinearColor Farbe)
{
	// laeuft auf jedem Rechner: die Fassung fuer die Sprache dieses Rechners in den eigenen Chat
	const bool bEnglisch = TDSprache::EnglischHier();
	TDChat::Lokal(this, bEnglisch ? En : De, bEnglisch ? SenderEn : SenderDe, Farbe);
	if (!HasAuthority())
	{
		// der Server schreibt seine Ansagen selbst ins Log; hier die Fassung, die der Mitspieler sieht (Koop-Test)
		UE_LOG(LogFicsitTD, Log, TEXT("Chat (Mitspieler): %s"), bEnglisch ? *En : *De);
	}
}

void ATDZustand::Multi_Ada_Implementation(const FString& Key)
{
	// der Server hat in TDAda::Sage schon selbst gesprochen
	if (!HasAuthority())
	{
		TDAda::Sprich(this, Key);
	}
}

bool ATDZustand::IstBereit(const APlayerController* Spieler) const
{
	return Spieler && mBereitSpieler.Contains(const_cast<APlayerController*>(Spieler));
}

void ATDZustand::LeereBereit()
{
	mBereitSpieler.Reset();
	mBereitZahl = 0;
}

FString ATDZustand::MeldeBereit(APlayerController* Spieler, bool& bGestartet)
{
	bGestartet = false;
	UWorld* World = GetWorld();
	UTDWaveSubsystem* Waves = World ? World->GetSubsystem<UTDWaveSubsystem>() : nullptr;
	const UTDEinsatzSubsystem* Einsatz = World ? World->GetSubsystem<UTDEinsatzSubsystem>() : nullptr;
	if (!HasAuthority() || !Waves || !Spieler)
	{
		return FString();
	}
	mBereitSpieler.RemoveAll([](const TWeakObjectPtr<APlayerController>& P) { return !P.IsValid(); });
	const bool bWar = mBereitSpieler.Contains(Spieler);
	if (bWar)
	{
		mBereitSpieler.Remove(Spieler);
	}
	else
	{
		mBereitSpieler.Add(Spieler);
	}
	int32 Alle = 0, Bereit = 0;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		if (const APlayerController* PC = It->Get())
		{
			++Alle;
			Bereit += IstBereit(PC) ? 1 : 0;
		}
	}
	mBereitZahl = Bereit;
	const FString Name = TDNetz::Name(Spieler);
	UE_LOG(LogFicsitTD, Log, TEXT("Bereit: %s %s (%d von %d)"), *Name, bWar ? TEXT("nimmt zurueck") : TEXT("meldet sich bereit"), Bereit, Alle);
	if (!bWar && Bereit >= Alle)
	{
		bGestartet = Waves->NaechsteWelleJetzt();
		LeereBereit();
		UE_LOG(LogFicsitTD, Log, TEXT("Bereit: alle %d Spieler bereit - Welle %s"), Alle, bGestartet ? TEXT("gestartet") : TEXT("lief schon"));
		if (Einsatz && bGestartet)
		{
			Einsatz->Melde(TD_ZWEI(TDF(TEXT("Alle %d Spieler sind bereit – die Welle startet."), TEXT("All %d players are ready – the wave starts."), Alle)));
		}
		return bGestartet ? TDT(TEXT("Alle bereit: Welle gestartet."), TEXT("Everyone is ready: wave started."))
			: TDT(TEXT("Die Welle läuft bereits."), TEXT("The wave is already running."));
	}
	if (Einsatz)
	{
		Einsatz->Melde(TD_ZWEI(bWar
			? TDF(TEXT("%s ist nicht mehr bereit (%d von %d)."), TEXT("%s is no longer ready (%d of %d)."), *Name, Bereit, Alle)
			: TDF(TEXT("%s ist bereit für die nächste Welle (%d von %d). Der Host kann sofort starten."), TEXT("%s is ready for the next wave (%d of %d). The host can start right away."), *Name, Bereit, Alle)));
	}
	return bWar ? TDF(TEXT("Bereit zurückgenommen (%d von %d)."), TEXT("Ready withdrawn (%d of %d)."), Bereit, Alle)
		: TDF(TEXT("Bereit gemeldet (%d von %d). Die Welle startet, wenn alle bereit sind."), TEXT("Ready (%d of %d). The wave starts when everyone is ready."), Bereit, Alle);
}

void ATDZustand::PflegeSpieler()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	if (!HasAuthority())
	{
		// Mitspieler: einmal die eigene Sprache melden - der Server antwortet diesem Spieler dann in ihr
		if (!mSpracheGemeldet)
		{
			if (UTDFernruf* Ruf = UTDFernruf::Fuer(World->GetFirstPlayerController()))
			{
				Ruf->Server_Sprache(TDSprache::EnglischHier());
				mSpracheGemeldet = true;
				UE_LOG(LogFicsitTD, Log, TEXT("Zustand (Mitspieler): Sprache %s an den Server gemeldet"), TDSprache::EnglischHier() ? TEXT("Englisch") : TEXT("Deutsch"));
			}
		}
		return;
	}
	// Server: wer gegangen ist, zaehlt nicht mehr; ausserhalb der Bauphase gibt es keine Bereit-Meldungen
	if (mBereitSpieler.Num() > 0)
	{
		const int32 VorherBereit = mBereitSpieler.Num();
		mBereitSpieler.RemoveAll([](const TWeakObjectPtr<APlayerController>& P) { return !P.IsValid(); });
		if (mLauf != 1)
		{
			LeereBereit();
		}
		mBereitZahl = mBereitSpieler.Num();
		// 30.11. (Gegencheck 0.14 L5): ging ein Spieler, der nicht bereit war, sind womoeglich jetzt alle bereit - neu pruefen
		const int32 AlleJetzt = World->GetNumPlayerControllers();
		if (mLauf == 1 && mBereitZahl > 0 && mBereitZahl >= AlleJetzt && (VorherBereit != mBereitZahl || mSpielerVorher != AlleJetzt))
		{
			UTDWaveSubsystem* WavesBereit = World->GetSubsystem<UTDWaveSubsystem>();
			const bool bGestartet = WavesBereit && WavesBereit->NaechsteWelleJetzt();
			LeereBereit();
			UE_LOG(LogFicsitTD, Log, TEXT("Bereit: nach dem Weggang eines Spielers alle %d bereit - Welle %s"), AlleJetzt, bGestartet ? TEXT("gestartet") : TEXT("lief schon"));
			if (const UTDEinsatzSubsystem* EinsatzBereit = World->GetSubsystem<UTDEinsatzSubsystem>(); EinsatzBereit && bGestartet)
			{
				EinsatzBereit->Melde(TD_ZWEI(TDF(TEXT("Alle %d Spieler sind bereit – die Welle startet."), TEXT("All %d players are ready – the wave starts."), AlleJetzt)));
			}
		}
	}
	mSpielerVorher = World->GetNumPlayerControllers();
	const UTDPionier* Pionier = UTDPionier::Get(this);
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		UTDFernruf* Ruf = PC && !PC->IsLocalController() ? UTDFernruf::Fuer(PC) : nullptr;
		if (!Ruf)
		{
			continue;
		}
		// jeder Mitspieler bekommt seine eigenen Talente und seine Bereit-Meldung (nur an ihn repliziert)
		TArray<int32> Stufen;
		for (int32 Zweig = 0; Zweig < 4; ++Zweig)
		{
			Stufen.Add(Pionier ? Pionier->GetStufeVon(PC, Zweig) : 0);
		}
		Ruf->SetzeEigenes(Stufen, IstBereit(PC));
		// einmal je Spieler ins Log: unter welcher Kennung seine Talente im Spielstand stehen
		if (!mKennungGemeldet.Contains(PC))
		{
			mKennungGemeldet.Add(PC);
			const FString Kennung = TDNetz::Kennung(PC);
			UE_LOG(LogFicsitTD, Log, TEXT("Zustand: Mitspieler %s - Kennung fuer Talente im Spielstand: %s (%d Zeichen)"), *TDNetz::Name(PC),
				Kennung.StartsWith(TEXT("Name:")) ? TEXT("Spielername (keine Client-Identitaet)") : TEXT("Client-Identitaet"), Kennung.Len());
		}
	}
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
	mFreieStufe = UTDKernplatz::FreieStufe(this);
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
	mHudZeile = Einsatz->GetHudZeileDe();
	mHudZeileEn = Einsatz->GetHudZeileEn();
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
	PflegeSpieler();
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
		Einsatz->Melde(TD_ZWEI(TDT(TEXT("Spielmodus und Stufe sind während eines Laufs fest. Die Änderung wurde zurückgenommen."),
			TEXT("Game mode and difficulty are fixed during a run. The change was reverted."))));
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
	const FString& Zweite = TDSprache::EnglischHier() ? mHudZeileEn : mHudZeile;
	return Zweite.IsEmpty() ? Erste : Erste + TEXT("\n") + Zweite;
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
	PflegeSpieler();
	// nur Wechsel ins Log (Nachweis im Zwei-Instanzen-Test: der Mitspieler sieht die Welle des Hosts)
	const FString Kurz = FString::Printf(TEXT("%d|%d|%d|%d"), mEinsatzAktiv ? 1 : 0, mLauf, mWelle, mWellenGesamt);
	if (Kurz != mLetzteZeile)
	{
		mLetzteZeile = Kurz;
		UE_LOG(LogFicsitTD, Log, TEXT("Zustand (Mitspieler): %s"), *Zeile());
	}
}
