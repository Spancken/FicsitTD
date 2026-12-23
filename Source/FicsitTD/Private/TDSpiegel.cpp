#include "TDZustand.h"
#include "TDProfil.h"
#include "TDDienstakte.h"
#include "FicsitTDModule.h"
#include "TDNetz.h"
#include "TDDefenseCore.h"
#include "TDEinsatz.h"
#include "TDFernruf.h"
#include "TDForschung.h"
#include "TDPionier.h"
#include "TDKernTerminal.h"
#include "TDKarten.h"
#include "TDShop.h"
#include "TDSprache.h"
#include "TDTurretBase.h"
#include "TDWaveSubsystem.h"
#include "Creature/FGCreature.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

// 0.14 (Fahrplan E4, 26.11.2026): "Spiegel" - der Zustand des Servers landet beim Mitspieler in denselben Objekten, aus denen der
// Host liest (Wellen-Subsystem, Einsatz-Subsystem, Abwehrkern, Tuerme). Kern-Menue, Turmfenster, HUD, Wellenleiste, Boss-Balken,
// Bauregeln und Kosten rufen dadurch auf jedem Rechner dieselben Funktionen auf; es gibt keinen zweiten Anzeige-Weg.
// Der Server schreibt mit FuelleNetz in den Zustandstraeger (ATDZustand), der Mitspieler liest mit UebernimmNetz.
// Die Spiellogik selbst laeuft weiter nur auf dem Server (TD_NUR_SERVER an allen schreibenden Einstiegen).

static float TDServerZeit(const UObject* Kontext)
{
	const UWorld* World = Kontext ? Kontext->GetWorld() : nullptr;
	const AGameStateBase* Spiel = World ? World->GetGameState() : nullptr;
	return Spiel ? static_cast<float>(Spiel->GetServerWorldTimeSeconds()) : 0.f;
}

// ---------------------------------------------------------------------------------------------------------------
// Wellen
// ---------------------------------------------------------------------------------------------------------------

int32 UTDWaveSubsystem::PlanSumme(int32 Nummer) const
{
	int32 Art = 0;
	uint32 Summe = GetTypeHash(Nummer);
	for (const FTDPlanGruppe& G : PlanFuer(Nummer, Art))
	{
		Summe = HashCombine(Summe, GetTypeHash(G.Pfad));
		Summe = HashCombine(Summe, GetTypeHash(G.Anzahl * 1000 + G.Elite * 2 + (G.bBoss ? 1 : 0)));
	}
	return static_cast<int32>(Summe & 0x7fffffff);
}

void UTDWaveSubsystem::FuelleNetz(ATDZustand& Z)
{
	const float Jetzt = TDServerZeit(this);
	Z.mZwischen = mZwischenCountdown;
	// Beginn der Welle als Serverzeit: nur bei einem Sprung neu senden, nicht bei jedem Rundungsrest
	const float Start = mLauf == ETDLauf::Welle ? Jetzt - mWellenZeit : -1.f;
	if ((Start < 0.f) != (Z.mWellenStart < 0.f) || FMath::Abs(Start - Z.mWellenStart) > 0.75f)
	{
		Z.mWellenStart = Start;
	}
	Z.mWellenGroesse = mWellenGroesse;
	Z.mBohrStufe = mBohrStufe;
	Z.mRichtungen = mRichtungen.De;
	Z.mRichtungenEn = mRichtungen.En;
	Z.mZugangWartet = mLauf == ETDLauf::Aufbau && mZugangWarte > 0.f && mZugangGemeldet;
	Z.mZugangSperre = Z.mZugangWartet ? mKernZugang.Sperre : FString();
	// Testfenster 2 (26.11.): der Start ist angefordert, die Welle haelt aber noch (Frontpruefung, Netzumbau)
	Z.mStartHaelt = mLauf == ETDLauf::Aufbau && mCountdown <= 0.f;

	// Stand je Gegnerart (Seitenleiste)
	const FTDWellenStatus S = GetWellenStatus();
	TArray<FTDNetzArt> Arten;
	Arten.Reserve(S.Arten.Num());
	for (const FTDArtStatus& A : S.Arten)
	{
		FTDNetzArt N;
		N.Pfad = A.Pfad;
		N.Lebend = A.Lebend;
		N.Offen = A.Offen;
		N.Gesamt = A.Gesamt;
		N.bBoss = A.bBoss;
		Arten.Add(N);
	}
	Z.mArten = MoveTemp(Arten);

	// Boss-Balken
	FString Name;
	float LP = 0.f, MaxLP = 0.f;
	int32 Lebend = 0, Gesamt = 0;
	const bool bBoss = GetBossStatus(Name, LP, MaxLP, Lebend, Gesamt);
	Z.mBossName = bBoss ? mBossName.De : FString();
	Z.mBossNameEn = bBoss ? mBossName.En : FString();
	Z.mBossLP = FMath::RoundToFloat(LP);
	Z.mBossMaxLP = FMath::RoundToFloat(MaxLP);
	Z.mBossLebend = Lebend;
	Z.mBossGesamt = Gesamt;
	Z.mBossBalken = bBoss && (Lebend > 0 || NachschubHatBoss());
	Z.mErsterBoss = GetErsterBoss();

	// Fronten des Laufs
	TArray<FVector> Orte;
	TArray<float> Winkel, Wege;
	for (const FTDFront& F : mFronten)
	{
		Orte.Add(F.Ort);
		Winkel.Add(F.Winkel);
		Wege.Add(F.Weg);
	}
	Z.mFrontOrte = MoveTemp(Orte);
	Z.mFrontWinkel = MoveTemp(Winkel);
	Z.mFrontWeg = MoveTemp(Wege);
	Z.mGueltigeRichtungen = mGueltigeRichtungen;

	// Wellenplan: jeder Rechner plant die Welle selbst (gleiche Saat aus Kernort, Stufe und Welle). Die Pruefsumme zeigt,
	// ob beide dasselbe planen - unterschiedliche Balance-Dateien wuerden sonst unbemerkt verschiedene Vorschauen zeigen.
	const int32 Aktuell = mLauf == ETDLauf::Aus ? 0 : mLauf == ETDLauf::Welle ? mWelle : mWelle + 1;
	if (Aktuell != mNetzPlanWelle)
	{
		mNetzPlanWelle = Aktuell;
		mNetzPlanSumme = Aktuell > 0 && mKern.IsValid() ? PlanSumme(Aktuell) : 0;
	}
	Z.mPlanWelle = mNetzPlanWelle;
	Z.mPlanSumme = mNetzPlanSumme;

	// Lebensadern fuer die Wegpruefung im Hologramm des Mitspielers, einmal je Sekunde. Unreal uebertraegt hoechstens 2048
	// Eintraege je Feld: darueber wird jeder Weg ausgeduennt (jeder zweite Punkt, Anfang und Ende bleiben).
	if (++mNetzAderTakt % 4 == 0)
	{
		int32 AderPunkteGesamt = 0;
		for (const TArray<FVector>& A : mLebensadern)
		{
			AderPunkteGesamt += A.Num();
		}
		const int32 Schritt = FMath::Max(1, FMath::DivideAndRoundUp(AderPunkteGesamt, 1900));
		TArray<FVector> Punkte;
		TArray<int32> Laengen;
		for (const TArray<FVector>& A : mLebensadern)
		{
			const int32 Vorher = Punkte.Num();
			for (int32 k = 0; k < A.Num(); ++k)
			{
				if (k % Schritt == 0 || k == A.Num() - 1)
				{
					// auf ganze Zentimeter: sonst aendert jede Neuberechnung das Feld in der letzten Stelle
					Punkte.Add(FVector(FMath::RoundToDouble(A[k].X), FMath::RoundToDouble(A[k].Y), FMath::RoundToDouble(A[k].Z)));
				}
			}
			Laengen.Add(Punkte.Num() - Vorher);
		}
		Z.mAderPunkte = MoveTemp(Punkte);
		Z.mAderLaengen = MoveTemp(Laengen);
	}

	// Rollen der lebenden Wellengegner: Tags eines Actors werden nicht uebertragen
	TArray<FTDNetzGegner> Rollen;
	for (const FTDWellenGegner& G : mGegner)
	{
		AFGCreature* K = G.Kreatur.Get();
		if (!G.bKern || !K || !K->IsAliveAndWell())
		{
			continue;
		}
		const bool bIstBoss = K->Tags.Contains(TEXT("FicsitTDBoss"));
		if (bIstBoss || K->Tags.Contains(TEXT("FicsitTDElite")))
		{
			FTDNetzGegner N;
			N.Kreatur = K;
			N.Rolle = bIstBoss ? 2 : 1;
			Rollen.Add(N);
		}
	}
	Z.mRollen = MoveTemp(Rollen);
}

void UTDWaveSubsystem::UebernimmNetz(const ATDZustand& Z)
{
	if (!TDNetz::IstClient(this))
	{
		return;
	}
	mSpiegel = true;
	mLauf = Z.mLauf == 2 ? ETDLauf::Welle : Z.mLauf == 1 ? ETDLauf::Aufbau : ETDLauf::Aus;
	mWelle = Z.mWelle;
	mWellenGesamt = Z.mWellenGesamt;
	mStufe = Z.mStufe;
	mManuell = Z.mManuell;
	mEndlos = Z.mEndlos;
	mBohrung = Z.mBohrung;
	mBohrStufe = Z.mBohrStufe;
	mKern = Z.mKern;
	mSpiegelKernOrt = Z.mKernOrt;
	mZwischenCountdown = Z.mZwischen;
	// Countdown und Wellenzeit rechnet jeder Rechner aus der Serverzeit; ohne Countdown (Wellen auf Knopfdruck) bleibt der Wert ueber 0
	const float Rest = Z.Countdown();
	mCountdown = Z.mStartHaelt ? 0.f : Rest >= 0.f ? Rest : FMath::Max(1.f, mZwischenCountdown);
	mWellenZeit = Z.mWellenStart >= 0.f ? FMath::Max(0.f, TDServerZeit(this) - Z.mWellenStart) : 0.f;
	mWellenGroesse = Z.mWellenGroesse;
	mRichtungen = FTDZwei(Z.mRichtungen, Z.mRichtungenEn);
	mZugangWarte = Z.mZugangWartet ? 1.f : 0.f;
	mZugangGemeldet = Z.mZugangWartet;
	mKernZugang.Sperre = Z.mZugangSperre;

	// Stand der Welle fuer Seitenleiste und Wellenzeile
	mSpiegelStatus = FTDWellenStatus();
	if (mLauf == ETDLauf::Welle)
	{
		mSpiegelStatus.bGueltig = true;
		mSpiegelStatus.Welle = mWelle;
		mSpiegelStatus.WellenGesamt = mWellenGesamt;
		for (const FTDNetzArt& N : Z.mArten)
		{
			FTDArtStatus A;
			A.Pfad = N.Pfad;
			A.Lebend = N.Lebend;
			A.Offen = N.Offen;
			A.Gesamt = N.Gesamt;
			A.bBoss = N.bBoss;
			mSpiegelStatus.Arten.Add(A);
			mSpiegelStatus.Groesse += N.Gesamt;
			mSpiegelStatus.Lebend += N.Lebend;
			mSpiegelStatus.Offen += N.Offen;
		}
		mSpiegelStatus.Besiegt = FMath::Max(0, mSpiegelStatus.Groesse - mSpiegelStatus.Lebend - mSpiegelStatus.Offen);
	}

	// Boss
	mBossName = FTDZwei(Z.mBossName, Z.mBossNameEn);
	mSpiegelBossLP = Z.mBossLP;
	mSpiegelBossMaxLP = Z.mBossMaxLP;
	mSpiegelBossLebend = Z.mBossLebend;
	mSpiegelBossGesamt = Z.mBossGesamt;
	mSpiegelBoss = Z.mErsterBoss;

	// Fronten (Text im Kern-Menue, Richtungen der Vorschau, Zahl der aktiven Fronten)
	mFronten.Reset();
	for (int32 i = 0; i < Z.mFrontOrte.Num(); ++i)
	{
		FTDFront F;
		F.Ort = Z.mFrontOrte[i];
		F.Winkel = Z.mFrontWinkel.IsValidIndex(i) ? Z.mFrontWinkel[i] : 0.f;
		F.Weg = Z.mFrontWeg.IsValidIndex(i) ? Z.mFrontWeg[i] : 0.f;
		mFronten.Add(F);
	}
	mGueltigeRichtungen = Z.mGueltigeRichtungen;

	// Lebensadern: die Wegpruefung im Hologramm (PruefeHologrammZugang) rechnet damit auf diesem Rechner
	mLebensadern.Reset();
	int32 AderStart = 0;
	for (const int32 Laenge : Z.mAderLaengen)
	{
		TArray<FVector>& A = mLebensadern.AddDefaulted_GetRef();
		if (Laenge > 0 && AderStart + Laenge <= Z.mAderPunkte.Num())
		{
			A.Append(&Z.mAderPunkte[AderStart], Laenge);
		}
		AderStart += FMath::Max(0, Laenge);
	}

	// Wellenplan mit dem des Servers vergleichen (einmal je Welle)
	if (Z.mPlanWelle > 0 && Z.mPlanWelle != mSpiegelPlanWelle && mKern.IsValid())
	{
		mSpiegelPlanWelle = Z.mPlanWelle;
		const int32 Eigene = PlanSumme(Z.mPlanWelle);
		mSpiegelPlanGleich = Eigene == Z.mPlanSumme ? 1 : 0;
		if (mSpiegelPlanGleich)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Wellenplan (Mitspieler): Welle %d stimmt mit dem Server ueberein (Pruefsumme %d)"), Z.mPlanWelle, Eigene);
		}
		else
		{
			UE_LOG(LogFicsitTD, Warning, TEXT("Wellenplan (Mitspieler): Welle %d weicht vom Server ab (hier %d, Server %d) - die Wellenvorschau zeigt andere Gegner. Ursache meist eine eigene Balance.json auf einem der Rechner."),
				Z.mPlanWelle, Eigene, Z.mPlanSumme);
		}
	}

	// Ringsignale im Baumodus (Ring "instabiler Boden") - auf dem Server pflegt sie der Takt des Subsystems
	PflegeRingSignale(0.25f);

	// Anzeigen, die auf dem Server die Spiellogik ein- und ausblendet
	if (mLauf == ETDLauf::Welle)
	{
		ZeigeWellenLeiste();
	}
	else
	{
		EntferneWellenLeiste();
	}
	if (Z.mBossBalken)
	{
		ZeigeBossBalken();
	}
	else if (mBossBalken)
	{
		mBossBalken->RemoveFromParent();
		mBossBalken = nullptr;
	}

	// Elite und Boss sichtbar machen (einmal je Gegner)
	for (const FTDNetzGegner& N : Z.mRollen)
	{
		AFGCreature* K = N.Kreatur.Get();
		if (K && N.Rolle > 0 && !mSpiegelRollen.Contains(K))
		{
			mSpiegelRollen.Add(K);
			ZeigeRolle(K, N.Rolle == 2);
		}
	}
	if (mSpiegelRollen.Num() > 64 && mLauf != ETDLauf::Welle)
	{
		mSpiegelRollen.Reset();   // zwischen den Wellen aufraeumen
	}
}

void UTDWaveSubsystem::ZeigeRolle(AFGCreature* Kreatur, bool bBoss)
{
	if (!Kreatur)
	{
		return;
	}
	const UClass* Klasse = Kreatur->GetClass();
	// T4: Elite groesser mit violetter Huelle, Boss deutlich groesser mit rot pulsierender Huelle
	if (USkeletalMeshComponent* Modell = Kreatur->GetMesh())
	{
		// Groesse aufs Modell, nicht auf den Actor: beim Tod schrumpfte der Koerper sonst zurueck (Test 0.49.2)
		Modell->SetRelativeScale3D(Modell->GetRelativeScale3D() * OptikWert(Klasse, bBoss, TEXT("Groesse"), bBoss ? 1.8f : 1.3f));
		if (UMaterialInstanceDynamic* H = Huelle(Klasse, bBoss))
		{
			Modell->SetOverlayMaterial(H);
		}
		Faerbe(Kreatur, Klasse, bBoss);
	}
	// Zielwahl "Elite und Boss zuerst", Boss-Balken, Seitenleiste
	Kreatur->Tags.AddUnique(bBoss ? TEXT("FicsitTDBoss") : TEXT("FicsitTDElite"));
}

// ---------------------------------------------------------------------------------------------------------------
// Einsatz
// ---------------------------------------------------------------------------------------------------------------

void UTDEinsatzSubsystem::UebernimmNetz(const ATDZustand& Z)
{
	UWorld* World = GetWorld();
	if (!World || !TDNetz::IstClient(this))
	{
		return;
	}
	const bool bVorher = mAktiv;
	mKern = Z.mKern;
	mAktiv = Z.mEinsatzAktiv;
	mFrei = Z.mFrei;
	mHudZeile = TDSprache::EnglischHier() ? Z.mHudZeileEn : Z.mHudZeile;   // 30.11. (L20): Fassung dieses Rechners
	// Belegte Kontingente zaehlt der Server: entfernte Gebaeude sind beim Mitspieler nicht immer geladen
	mBelegt.Reset();
	for (const FTDNetzKontingent& K : Z.mKontingente)
	{
		mBelegt.Add(K.Key, K.Belegt);
	}
	mBelegtZeit = World->GetTimeSeconds();
	// Kosten: Logistik, HUB, MAM und Shop sind im Einsatz auf jedem Rechner kostenlos (Rezepte dieses Prozesses);
	// neu freigeschaltete Rezepte alle 5 s nachziehen
	if (mAktiv != bVorher || (mAktiv && ++mSpiegelTakt % 20 == 0))
	{
		AktualisiereGratisRezepte();
		// Preise der Laden-Posten im AWESOME-Shop (steigen mit jedem Kauf) und Statuskarten im MAM: beides sind Werte dieses
		// Prozesses, die auf dem Server der To-do-Takt bzw. der Takt des Wellen-Subsystems setzt
		TDShop::SetzePreise(this);
		TDForschung::AktualisiereMamKarten(this);
		if (mAktiv != bVorher)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Einsatz (Mitspieler): %s, Kern %s"), mAktiv ? TEXT("aktiv - Kontingente, Bauregeln und kostenlose Logistik gelten") : TEXT("beendet"),
				mKern.IsValid() ? *mKern->GetName() : TEXT("noch nicht geladen"));
		}
	}
	SetzeHudFuerMitspieler(mAktiv);
}

// ---------------------------------------------------------------------------------------------------------------
// Abwehrkern
// ---------------------------------------------------------------------------------------------------------------

void ATDDefenseCore::UebernimmNetz(const ATDZustand& Z)
{
	if (!TDNetz::IstClient(this))
	{
		return;
	}
	mHealth = Z.mKernLP;
	mNetzMaxLP = Z.mKernMaxLP;
	mEinsatzAktiv = Z.mEinsatzAktiv;
	mEinsatzFrei = Z.mFrei;
	mEinsatzStartkit = Z.mKernStartkit;
	mLaufAktiv = Z.mLauf != 0;
	mLaufWelle = Z.mWelle;
	mLaufWellenGesamt = Z.mWellenGesamt;
	mLaufStufe = Z.mStufe;
	mLaufManuell = Z.mManuell;
	mLaufEndlos = Z.mKernLaufEndlos;
	mLaufBohrung = Z.mBohrung;
	mLaufEnde = Z.mLaufEnde;
	mLaufEndWelle = Z.mLaufEndWelle;
	mLaufPlatz = Z.mLaufPlatz;
	// 22.12. (K11): Karte des Laufs. Die Null-Bereiche und das Netz bleiben Sache des Servers (TDKartenProbe).
	if (mLaufKarte != Z.mLaufKarte)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Zustand (Mitspieler): Karte des Laufs %s (Version %d), Ursprung %s, Blockhoehe %.0f"),
			Z.mLaufKarte.IsEmpty() ? TEXT("keine") : *Z.mLaufKarte, Z.mLaufKarteVersion, *Z.mKarteUrsprung.ToCompactString(), Z.mKarteBlockOben);
	}
	mLaufKarte = Z.mLaufKarte;
	mLaufKarteVersion = Z.mLaufKarteVersion;
	mKarteUrsprung = Z.mKarteUrsprung;
	mKarteWegOben = Z.mKarteWegOben;
	mKarteBlockOben = Z.mKarteBlockOben;
	mKartePlaetzeMax = Z.mKartePlaetzeMax;
	mLaufSaat = Z.mLaufSaat;
	mBonusOffen = Z.mBonusOffenZahl;
	mEndlosBonusOffen = Z.mBonusOffen && Z.mBonusOffenZahl <= 0;
	// 02.12.2026 (Bonus B2, Starthilfe): dieselben Karten wie beim Host, Gutschriften fuer die Anzeige, Schalter der Starthilfe
	mBonusAngebot = Z.mBonusAngebot;
	mGutschriftLevel = Z.mGutschriftLevel;
	mGutschriftKontingent = Z.mGutschriftKontingent;
	mStarthilfeAus = Z.mStarthilfeAus;
	mStarthilfeEnde = Z.mStarthilfeEnde;
	mKernBonusStufen = Z.mKernBonusStufen;
	mBalancingLauf = Z.mBalancingLauf;
	mEinsatzPunkte = Z.mDepotCoupons;
	mFPOffen = Z.mDepotFestplatten;
	mPionierXP = Z.mPionierXP;
	mPionierBonusPunkte = Z.mPionierBonusPunkte;
	mBohrErfolge = Z.mBohrErfolge;
	mKontingentGekauft.Reset();
	for (const FTDNetzPaar& P : Z.mGekauft)
	{
		mKontingentGekauft.Add(P.Key, P.Wert);
	}
	// 30.11. (Gegencheck 0.14 L3): eigener Stand der Ausruestung je Spieler (UTDEinsatzSubsystem::GekauftVon liest "Eigen|<Posten>")
	mGekauftMit.Reset();
	{
		const UWorld* W = GetWorld();
		const APlayerController* Ich = W ? W->GetFirstPlayerController() : nullptr;
		const int32 MeineId = Ich && Ich->PlayerState ? Ich->PlayerState->GetPlayerId() : INDEX_NONE;
		for (const FTDNetzPaar& P : Z.mGekauftJeSpieler)
		{
			FString Id, Posten;
			if (MeineId != INDEX_NONE && P.Key.Split(TEXT("|"), &Id, &Posten) && FCString::Atoi(*Id) == MeineId)
			{
				mGekauftMit.Add(TEXT("Eigen|") + Posten, P.Wert);
			}
		}
	}
	// 0.14 (E5, Marius 25.11.: "Talente je Spieler"): hier steht der eigene Satz dieses Mitspielers. Der Server schickt ihn
	// ueber den Fernruf nur an ihn (UTDFernruf::EigeneTalente); Z.mTalente ist der Satz des Hosts und gilt hier nicht.
	mTalente.Reset();
	const UWorld* Welt = GetWorld();
	const UTDFernruf* Ruf = Welt ? UTDFernruf::Fuer(Welt->GetFirstPlayerController()) : nullptr;
	const TArray<FTDTalentZweig>& Zweige = UTDPionier::Zweige();
	for (int32 i = 0; Ruf && i < Ruf->EigeneTalente().Num() && i < Zweige.Num(); ++i)
	{
		if (Ruf->EigeneTalente()[i] > 0)
		{
			mTalente.Add(Zweige[i].Key, Ruf->EigeneTalente()[i]);
		}
	}
	// immer uebernehmen: eine wiederholte Welle ersetzt ihren Eintrag (gleiche Zahl, gleiche Wellennummer)
	mStatistik = Z.mStatistik;
}

// ---------------------------------------------------------------------------------------------------------------
// Zustandstraeger: Kern und Tuerme sammeln (Server), alles verteilen (Mitspieler)
// ---------------------------------------------------------------------------------------------------------------

void ATDZustand::SammleKern(const ATDDefenseCore* Kern)
{
	mKernOrt = Kern ? Kern->GetActorLocation() : FVector::ZeroVector;
	mKernStartkit = Kern && Kern->mEinsatzStartkit;
	mKernLaufEndlos = Kern && Kern->mLaufEndlos;
	mBalancingLauf = Kern && Kern->mBalancingLauf;
	mLaufSaat = Kern ? Kern->mLaufSaat : 0;
	mKernBonusStufen = Kern ? Kern->mKernBonusStufen : 0;
	mLaufEndWelle = Kern ? Kern->mLaufEndWelle : 0;
	mBonusOffenZahl = Kern ? Kern->mBonusOffen : 0;
	// 02.12.2026: Bonus-Angebot und Gutschriften, Starthilfe-Schalter
	mBonusAngebot = Kern ? Kern->mBonusAngebot : TArray<int32>();
	mGutschriftLevel = Kern ? Kern->mGutschriftLevel : 0;
	mGutschriftKontingent = Kern ? Kern->mGutschriftKontingent : 0;
	mStarthilfeAus = Kern && Kern->mStarthilfeAus;
	mStarthilfeEnde = Kern && Kern->mStarthilfeEnde;
	mPionierXP = Kern ? Kern->mPionierXP : 0;
	mPionierBonusPunkte = Kern ? Kern->mPionierBonusPunkte : 0;
	mLaufPlatz = Kern ? Kern->mLaufPlatz : FString();
	// 22.12. (K11): Karte des Laufs - Platzmarken, Einrasten und Bauregeln des Mitspielers lesen sie am Kern
	mLaufKarte = Kern ? Kern->mLaufKarte : FString();
	mLaufKarteVersion = Kern ? Kern->mLaufKarteVersion : 0;
	mKarteUrsprung = Kern ? Kern->mKarteUrsprung : FVector::ZeroVector;
	mKarteWegOben = Kern ? Kern->mKarteWegOben : 0.f;
	mKarteBlockOben = Kern ? Kern->mKarteBlockOben : 0.f;
	mKartePlaetzeMax = Kern ? Kern->mKartePlaetzeMax : -1;
	TArray<FTDNetzPaar> Gekauft, Talente;
	if (Kern)
	{
		for (const TPair<FString, int32>& P : Kern->mKontingentGekauft)
		{
			FTDNetzPaar N;
			N.Key = P.Key;
			N.Wert = P.Value;
			Gekauft.Add(N);
		}
		for (const TPair<FString, int32>& P : Kern->mTalente)
		{
			FTDNetzPaar N;
			N.Key = P.Key;
			N.Wert = P.Value;
			Talente.Add(N);
		}
	}
	// feste Reihenfolge, damit sich das Feld im Netz nur bei echten Aenderungen aendert
	Gekauft.Sort([](const FTDNetzPaar& A, const FTDNetzPaar& B) { return A.Key < B.Key; });
	Talente.Sort([](const FTDNetzPaar& A, const FTDNetzPaar& B) { return A.Key < B.Key; });
	mGekauft = MoveTemp(Gekauft);
	mTalente = MoveTemp(Talente);
	// 30.11. (Gegencheck 0.14 L3): Ausruestung je Spieler fuer jeden verbundenen Spieler
	TArray<FTDNetzPaar> JeSpieler;
	if (Kern && GetWorld())
	{
		const TArray<FString> Posten = UTDEinsatzSubsystem::PostenJeSpieler();
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			const APlayerController* PC = It->Get();
			if (!PC || !PC->PlayerState)
			{
				continue;
			}
			for (const FString& Key : Posten)
			{
				const int32 N = UTDEinsatzSubsystem::GekauftVon(Kern, PC, Key);
				if (N > 0)
				{
					FTDNetzPaar P;
					P.Key = FString::Printf(TEXT("%d|%s"), PC->PlayerState->GetPlayerId(), *Key);
					P.Wert = N;
					JeSpieler.Add(P);
				}
			}
		}
	}
	JeSpieler.Sort([](const FTDNetzPaar& A, const FTDNetzPaar& B) { return A.Key < B.Key; });
	mGekauftJeSpieler = MoveTemp(JeSpieler);
	mBohrErfolge = Kern ? Kern->mBohrErfolge : TArray<FString>();
	// Statistik: immer zuweisen - Unreal sendet nur bei einer Aenderung, und eine wiederholte Welle ersetzt ihren Eintrag
	// (gleiche Zahl, gleiche Wellennummer; Befund Testfenster 3: der Mitspieler sah die alte Welle 10)
	mStatistik = Kern ? Kern->mStatistik : TArray<FTDWellenStat>();
}

void ATDZustand::SammleTuerme()
{
	const float Jetzt = TDServerZeit(this);
	TArray<FTDNetzTurm> Neu;
	for (TActorIterator<ATDTurretBase> It(GetWorld()); It; ++It)
	{
		ATDTurretBase* Turm = *It;
		if (Turm && !Turm->IsActorBeingDestroyed())
		{
			FTDNetzTurm& N = Neu.AddDefaulted_GetRef();
			Turm->FuelleNetz(N, Jetzt);
		}
	}
	mTuerme = MoveTemp(Neu);
}

void ATDZustand::VerteileBeimMitspieler()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	// Reihenfolge: zuerst der Kern (Einsatz und Wellen lesen ihn), dann die Subsysteme, dann die Tuerme
	if (ATDDefenseCore* Kern = mKern)
	{
		Kern->UebernimmNetz(*this);
	}
	if (UTDEinsatzSubsystem* Einsatz = World->GetSubsystem<UTDEinsatzSubsystem>())
	{
		Einsatz->UebernimmNetz(*this);
	}
	if (UTDWaveSubsystem* Waves = World->GetSubsystem<UTDWaveSubsystem>())
	{
		Waves->UebernimmNetz(*this);
	}
	const float Jetzt = TDServerZeit(this);
	int32 Tuerme = 0;
	for (const FTDNetzTurm& N : mTuerme)
	{
		if (ATDTurretBase* Turm = N.Turm)
		{
			Turm->UebernimmNetz(N, Jetzt);
			++Tuerme;
		}
	}
	// Bonuswahl nach einer Bosswelle: das Fenster oeffnet auf dem Server nur beim Host - hier bei jeder neuen offenen Wahl
	if (mBonusOffenZahl > mLetzteBonusZahl && mLetzteBonusZahl >= 0 && mEinsatzAktiv)
	{
		UTDBonusFenster::Zeige(this, mWelle, mEndlos);
	}
	mLetzteBonusZahl = mBonusOffenZahl;
	if (Tuerme != mLetzteTurmZahl)
	{
		mLetzteTurmZahl = Tuerme;
		UE_LOG(LogFicsitTD, Log, TEXT("Zustand (Mitspieler): %d von %d Tuermen uebernommen (Stufe, Lebenspunkte, Zielwahl, Ziel)"), Tuerme, mTuerme.Num());
	}
}

// ---------------------------------------------------------------------------------------------------------------
// 0.14 (E6): Lauf-Ende auf jedem Rechner - eigenes Profil, eigenes Abschlussfenster

void ATDZustand::Multi_LaufEnde_Implementation(const FString& Modus, const FString& Platz, int32 Stufe, int32 Spieler, int32 Welle, int32 WellenGesamt, int32 KernProzent, bool bSieg, bool bGewertet, int32 PlaetzeMax)
{
	// 05.12. (K5): ein Karten-Lauf wertet wie ein Einsatz (Welle x 1000 + Kern-Rest), nur unter eigenem Modus
	const bool bEinsatz = Modus == TEXT("Einsatz") || Modus == TEXT("Karten");
	FTDLaufEndeDaten D;
	D.Modus = Modus;
	D.Platz = Platz;
	D.Stufe = Stufe;
	D.Spieler = FMath::Max(1, Spieler);
	D.Welle = Welle;
	D.WellenGesamt = WellenGesamt;
	D.KernProzent = KernProzent;
	D.bSieg = bSieg;
	D.bGewertet = bGewertet;
	// 08.12. (K9, O5): Kartenherausforderung - jeder Rechner rechnet sie aus denselben Kartendaten nach
	const FTDKartenDaten* Karte = Modus == TEXT("Karten") ? TDKarten::AusPlatz(Platz) : nullptr;
	D.PlaetzeMax = Karte ? PlaetzeMax : -1;
	D.bHerausforderung = Karte && bSieg && TDKarten::HerausforderungErfuellt(*Karte, PlaetzeMax);
	UTDProfil* Profil = UTDProfil::Get(this);
	FTDProfilAntwort A;
	if (GetNetMode() == NM_Client)
	{
		// Mitspieler: das Ereignis des Servers ins eigene Profil (Marius 25.11.: Profil je Konto, jeder Rechner schreibt seines)
		if (bGewertet && Profil)
		{
			FTDProfilEreignis E;
			E.Modus = Modus;
			E.Platz = Platz;
			E.Stufe = Stufe;
			E.Spieler = D.Spieler;
			E.Wert = bEinsatz ? Welle * 1000 + (bSieg ? FMath::Clamp(KernProzent, 1, 100) : 0) : Welle;
			E.bSieg = bSieg;
			E.bHerausforderung = D.bHerausforderung;
			A = Profil->Melde(E);
			UE_LOG(LogFicsitTD, Log, TEXT("Lauf-Ende beim Mitspieler: %s %s Stufe %d, Welle %d, ins eigene Profil gemeldet (%s, vorher %d)"),
				*Modus, *Platz, Stufe, Welle, A.bNeuerBestwert ? TEXT("neuer Bestwert") : TEXT("kein neuer Bestwert"), A.Vorher);
		}
	}
	else if (const UTDEinsatzSubsystem* Einsatz = GetWorld() ? GetWorld()->GetSubsystem<UTDEinsatzSubsystem>() : nullptr)
	{
		A = Einsatz->LetzteProfilAntwort();   // der Host hat sein Profil in WerteEinsatzAus/WerteEndlosAus schon geschrieben
	}
	const int32 Vorher = A.Vorher > 0 ? A.Vorher : (bEinsatz ? 0 : A.AlleOrte);
	D.bNeuerBestwert = A.bNeuerBestwert;
	D.WelleVorher = bEinsatz ? Vorher / 1000 : Vorher;
	D.bSiegVorher = A.bSiegVorher;
	D.SiegKernVorher = A.SiegKernVorher;
	D.bHerausforderungVorher = A.bHerausforderungVorher;
	D.FreiVorher = A.FreiVorher;
	D.FreiJetzt = Profil && bGewertet ? Profil->HoechsteFreieStufe(Modus == TEXT("Karten") ? TEXT("Karten") : TEXT("Einsatz")) : A.FreiVorher;
	UTDAbschlussFenster::Zeige(this, D);
}

void ATDZustand::Multi_Dienstakte_Implementation(const TArray<FString>& Schluessel, int32 Spieler)
{
	// 0.14 (E7): auf jedem Rechner, auch beim Host - jeder schreibt sein eigenes Profil (Marius 25.11.)
	TDDienstakte::Empfange(this, Schluessel, Spieler);
}

void ATDZustand::Multi_BohrEnde_Implementation(const FString& Rohstoff, int32 Stufe, bool bErfolg, int32 Welle, int32 WellenGesamt, int32 KernProzent, int32 Erz, int32 Festplatten, int32 Talentpunkte, int32 XP, int32 Spieler)
{
	FTDLaufEndeDaten D;
	D.Modus = TEXT("Bohrung");
	D.Platz = Rohstoff;
	D.Stufe = FMath::Clamp(Stufe, 0, 2);
	D.Spieler = FMath::Max(1, Spieler);
	D.Welle = Welle;
	D.WellenGesamt = WellenGesamt;
	D.KernProzent = KernProzent;
	D.bSieg = bErfolg;
	D.bGewertet = bErfolg;
	D.Erz = Erz;
	D.Festplatten = Festplatten;
	D.Talentpunkte = Talentpunkte;
	D.XP = XP;
	// Marius 27.11.: das Profil merkt sich, welche Rohstoffe und Stufen je in irgendeinem Spielstand geschafft wurden. Der Lohn
	// bleibt je Spielstand (am Kern). Jeder Rechner schreibt sein eigenes Profil, auch der Host erst hier.
	if (bErfolg && !Rohstoff.IsEmpty())
	{
		if (UTDProfil* Profil = UTDProfil::Get(this))
		{
			FTDProfilEreignis E;
			E.Modus = TEXT("Bohrung");
			E.Platz = Rohstoff;
			E.Stufe = D.Stufe;
			E.Spieler = 1;
			E.Wert = 1;
			E.bSieg = true;
			const FTDProfilAntwort A = Profil->Melde(E);
			D.bNeuerBestwert = A.bNeuerBestwert;
		}
	}
	UTDAbschlussFenster::Zeige(this, D);
}
