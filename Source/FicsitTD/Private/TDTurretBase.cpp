#include "TDTurretBase.h"
#include "TDStrom.h"
#include "TDNetz.h"
#include "TDZustand.h"
#include "FGRadioactivitySubsystem.h"
#include "TDPionier.h"
#include "TDGegnerHirn.h"
#include "TDForschung.h"
#include "TDLureBeacon.h"
#include "TDBautenErweitert.h"
#include "FGSchematicManager.h"
#include "FGInventoryComponent.h"
#include "FGRecipe.h"
#include "TDEinsatz.h"
#include "FicsitTDModule.h"
#include "TDDecoy.h"
#include "TDBalance.h"
#include "TDEinsatz.h"
#include "TDKernTerminal.h"
#include "TDDefenseCore.h"
#include "FGCharacterPlayer.h"
#include "TDWaveSubsystem.h"
#include "TDLeistung.h"
#include "FGChatManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Creature/FGCreature.h"
#include "FGItemPickup.h"
#include "EngineUtils.h"
#include "TDKartenPlaetze.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "FGFactoryColoringTypes.h"
#include "FGFactoryConnectionComponent.h"
#include "FGInventoryComponent.h"
#include "FGHealthComponent.h"
#include "FGPipeConnectionComponent.h"
#include "FGRecipe.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "TDSprache.h"
#include "FGPowerConnectionComponent.h"
#include "TDAnbauten.inl"
#include "TDMunitionsketten.inl"   // 02.12.2026: Tests/erzeuge_munitionsketten.py
#include "FGRecipeManager.h"

// 06.12. (K8): Definition bei DiagnoseUmgebung
static bool TDTurmAufKartenplatz(const AActor* Turm);

/** Anzeigename eines Turms fuer Spielertexte; mTurmName selbst bleibt deutscher Schluessel (Balance, Forschung, Statistik) */
static FString TDTurmAnzeige(const FString& Turm)
{
	// 0.12 (C1): eine Tabelle fuer alle Anzeigenamen (TDEinsatz.cpp, TDAnzeige). Die eigene Liste hier kannte den Drohnenplatz
	// nicht und gab auf Deutsch die Schluessel ohne Umlaut aus ("Singularitaet", "Stoerfeld", "Oelschlick").
	return UTDEinsatzSubsystem::Anzeige(Turm);
}

/** Anzeigename der Schadensart; SchadensartName() bleibt Balance-Schluessel (Resistenzen.*) */
static FString TDSchadensartAnzeige(ETDSchadensart Art)
{
	switch (Art)
	{
	case ETDSchadensart::Kugel:     return TDT(TEXT("Kugel"), TEXT("Bullet"));
	case ETDSchadensart::Feuer:     return TDT(TEXT("Feuer"), TEXT("Fire"));
	case ETDSchadensart::Strom:     return TDT(TEXT("Strom"), TEXT("Electric"));
	case ETDSchadensart::Explosion: return TDT(TEXT("Explosion"), TEXT("Explosive"));
	case ETDSchadensart::Gift:      return TDT(TEXT("Gift"), TEXT("Poison"));
	default:                        return TDT(TEXT("Durchschlag"), TEXT("Piercing"));
	}
}

static const TCHAR* TurmSwatchPfad = TEXT("/Game/FactoryGame/Buildable/-Shared/Customization/Swatches/SwatchDesc_Custom.SwatchDesc_Custom_C");
static constexpr float TurmSchrittIntervall = 0.1f;
static constexpr float TurmZielIntervall = 1.f / 30.f;

ATDTurretBase::ATDTurretBase()
{
	SetCanBeDamaged(true);

	// Modelle setzt die Blueprint (Scripts/setup_turret_blueprint.py); BeginPlay laedt sie notfalls nach.
	// Lage aus mDrehpunkt/mNeigeachse wird in BeginPlay gesetzt (Unterklassen-Konstruktor laeuft erst danach).
	mYawMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TurretYaw"));
	mYawMesh->SetupAttachment(RootComponent);
	mYawMesh->SetRelativeLocation(mDrehpunkt);

	mHeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TurretHead"));
	mHeadMesh->SetupAttachment(mYawMesh);
	mHeadMesh->SetRelativeLocation(mNeigeachse);

	// Statuslampe vorne rechts auf dem Sockeldeck (88 cm hoch), wie die Leuchte beim Konstruktor
	mStatusLampe = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StatusLampe"));
	mStatusLampe->SetupAttachment(RootComponent);
	mStatusLampe->SetRelativeLocation(FVector(150.f, -150.f, 225.f));
	mStatusLampe->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	mRangeRing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RangeRing"));
	mRangeRing->SetupAttachment(RootComponent);
	mRangeRing->SetRelativeLocation(FVector(0.f, 0.f, 15.f));
	mRangeRing->SetRelativeScale3D(FVector(mRange / 100.f, mRange / 100.f, 1.f));
	mRangeRing->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	mRangeRing->SetCastShadow(false);
	mRangeRing->SetCanEverAffectNavigation(false);
}

void ATDTurretBase::PostInitProperties()
{
	Super::PostInitProperties();
	// 0.9.6 (Gesamtreview 12.11.): Der Basiskonstruktor setzt den Ring mit dem Basiswert 45 m, bevor die Unterklasse mRange setzt.
	// Hier (auch am Klassen-Standardobjekt, dessen Ring das Hologramm kopiert) laeuft alles nach den Konstruktoren.
	if (mRangeRing)
	{
		mRangeRing->SetRelativeScale3D(FVector(mRange / 100.f, mRange / 100.f, 1.f));
	}
	// Optik-Durchgang 16.11.2026: Lampe, Stromanschluss, Klarraum aus dem Modell (auch am Klassen-Standardobjekt fuer die Bauvorschau)
	UebernimmAnbauDaten();
}

void ATDTurretBase::UebernimmAnbauDaten()
{
	mKlarraumMin = -mKlarraumHalb;
	mKlarraumMax = mKlarraumHalb;
	for (const FTDAnbau& A : TDAnbauTabelle)
	{
		if (mTurmName == A.Turm)
		{
			mHatAnbauDaten = true;
			mLampenOrt = A.Lampe;
			mStromOrt = A.Strom;
			mKlarraumMin = A.KlarraumMin;
			mKlarraumMax = A.KlarraumMax;
			mKlarraumHalb = FVector2D(FMath::Max(-A.KlarraumMin.X, A.KlarraumMax.X), FMath::Max(-A.KlarraumMin.Y, A.KlarraumMax.Y));
			// Original-Statusmast und Wand-Strommast sind durch Lampenkonsole und Anschlusskasten im Sockelmodell ersetzt
			mOriginalTeile.RemoveAll([](const FTDOriginalTeil& T) { return T.Modell == TDOriginal::Strom || T.Modell == TDOriginal::Mast; });
			return;
		}
	}
}

void ATDTurretBase::SetzeStromAnschluss()
{
	// Kabel rastet an der Kappe des Anschlusskastens ein (Lage aus dem Modell); der Bauplan kann noch den alten Ort des Wandmasts tragen
	if (!mHatAnbauDaten)
	{
		return;
	}
	TInlineComponentArray<UFGPowerConnectionComponent*> Strom(this);
	for (UFGPowerConnectionComponent* S : Strom)
	{
		if (S && !S->GetRelativeLocation().Equals(mStromOrt, 1.f))
		{
			S->SetRelativeLocation(mStromOrt);
		}
	}
	static TSet<FString> Gemeldet;
	if (!Gemeldet.Contains(mTurmName))
	{
		Gemeldet.Add(mTurmName);
		UE_LOG(LogFicsitTD, Log, TEXT("Anbauten %s: Lampe %s, Strom %s (%d Anschluss), Klarraum %s..%s"), *mTurmName, *mLampenOrt.ToCompactString(),
			*mStromOrt.ToCompactString(), Strom.Num(), *mKlarraumMin.ToString(), *mKlarraumMax.ToString());
	}
}

void ATDTurretBase::SperreTakt()
{
	// 0.9.6 (Gesamtreview 12.11., A1): Regler im Gebaeudefenster aus, Grenzen auf 100 %. Instanzwerte in BeginPlay, weil ein im
	// Bauplan gespeicherter Wert (EditDefaultsOnly) einen Konstruktorwert ueberschreiben kann.
	mCanChangePotential = false;
	mMinPotential = 1.f;
	mMaxPotential = 1.f;
	if (!HasAuthority())
	{
		return;
	}
	const float Alt = GetCurrentPotential();
	const float AltSoll = GetPendingPotential();
	if (!FMath::IsNearlyEqual(Alt, 1.f) || !FMath::IsNearlyEqual(AltSoll, 1.f))
	{
		SetPendingPotential(1.f);
		SetCurrentPotential(1.f);
		UE_LOG(LogFicsitTD, Log, TEXT("Takt %s %s: Spielstand hatte %.0f %% (Soll %.0f %%), zurueck auf 100 %%"), *mTurmName, *GetName(), Alt * 100.f, AltSoll * 100.f);
	}
	static TSet<FString> Gemeldet;
	if (!Gemeldet.Contains(mTurmName))
	{
		Gemeldet.Add(mTurmName);
		UE_LOG(LogFicsitTD, Log, TEXT("Takt %s: fest auf 100 %% (Dauer-Bau, Regler gesperrt)"), *mTurmName);
	}
}

void ATDTurretBase::SetzeModell(UStaticMeshComponent* Teil, const FString& Pfad)
{
	if (Teil && !Teil->GetStaticMesh() && !Pfad.IsEmpty())
	{
		Teil->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *Pfad));
	}
}

void ATDTurretBase::ZeigeReichweite(bool bAn)
{
	if (!mRangeRing)
	{
		return;
	}
	const float R = GetReichweite() / 100.f;
	mRangeRing->SetRelativeScale3D(FVector(R, R, 1.f));
	mRangeRing->SetVisibility(bAn);
}

void ATDTurretBase::GetClearanceData_Implementation(TArray<FFGClearanceData>& out_data) const
{
	FFGClearanceData Data;
	Data.ClearanceBox = FBox(FVector(mKlarraumMin.X, mKlarraumMin.Y, 0.f), FVector(mKlarraumMax.X, mKlarraumMax.Y, mKlarraumHoehe));
	out_data.Add(Data);
}

float ATDTurretBase::SchadenBonus() const
{
	// 02.12.2026 (Bonus-Karte Ausbau "Linien-Schwerpunkt"): Faktor der Turmlinie fuer den Rest des Laufs (1 = keiner)
	const UWorld* Welt = GetWorld();
	const UTDEinsatzSubsystem* Einsatz = Welt ? Welt->GetSubsystem<UTDEinsatzSubsystem>() : nullptr;
	const float Linie = Einsatz ? Einsatz->LinienFaktor(mTurmName) : 1.f;
	return (1.f + LevelWert(TEXT("Schaden"))) * (HatDoktrin() ? 1.f + TDBalance::Wert(TEXT("Doktrin.Schaden"), 0.25f) : 1.f) * Linie;
}

/** Doktrin-Knoten je Turmtyp (Scripts/create_research.py, Baum Festung) */
static const TCHAR* DoktrinKnoten(const FString& Turm)
{
	if (Turm == TEXT("Bolzenturm")) return TEXT("DoktrinBolzen");
	if (Turm == TEXT("Gewehrturm")) return TEXT("DoktrinGewehr");
	if (Turm == TEXT("Teslaspule")) return TEXT("DoktrinTesla");
	if (Turm == TEXT("Flammenwerfer")) return TEXT("DoktrinFlamme");
	if (Turm == TEXT("Nobelisk-Werfer")) return TEXT("DoktrinNobelisk");
	return nullptr;
}

float ATDTurretBase::TestWert(const FString& Name) const
{
	if (Name == TEXT("SchadenBonus")) return SchadenBonus();
	if (Name == TEXT("TaktBonus")) return TaktBonus();
	if (Name == TEXT("Uebertakt")) return GetCurrentPotential();
	if (Name == TEXT("NennDPS")) return NennDPS();
	if (Name == TEXT("LevelPreis")) return LevelPreis();
	if (Name == TEXT("LevelMax")) return LevelMax();
	if (Name == TEXT("Level")) return GetLevel();
	if (Name == TEXT("Doktrin")) return HatDoktrin() ? 1.f : 0.f;
	if (Name == TEXT("KannUebertakten")) return mCanChangePotential ? 1.f : 0.f;
	if (Name == TEXT("SplitterPlaetze")) return mPotentialShardSlots;
	if (Name == TEXT("StromLaden")) return GetProducingPowerConsumptionBase();
	if (Name == TEXT("FunkFaktor")) return ATDRadioMast::ReichweitenFaktor(this);   // 0.83
	// 06.12. (K7 Karten-Forschung): Reichweite in m, Turmtakt (wirksame Stufe, gewuenschte, erforschte, Strom-Faktor)
	if (Name == TEXT("Reichweite")) return GetReichweite() / 100.f;
	if (Name == TEXT("Turmtakt")) return TurmtaktStufe();
	if (Name == TEXT("TurmtaktWunsch")) return TurmtaktWunsch();
	if (Name == TEXT("TurmtaktErforscht")) return TurmtaktErforscht();
	if (Name == TEXT("TurmtaktStrom")) return TurmtaktStrom();
	// 02.12.2026 (Transparenz, Bonus): Verbrauch in Stueck bzw. m3 pro Minute, Tuerme je erforschter Band-/Rohrstufe, Kette, Messung
	if (Name == TEXT("VerbrauchMin") || Name == TEXT("TuermeJeBand"))
	{
		const TSubclassOf<UFGRecipe> Rezept = GetCurrentRecipe();
		const TArray<FItemAmount> Zutaten = Rezept ? UFGRecipe::GetIngredients(this, Rezept) : TArray<FItemAmount>();
		const bool bFluessig = Zutaten.Num() > 0 && Zutaten[0].ItemClass && UFGItemDescriptor::GetForm(Zutaten[0].ItemClass) != EResourceForm::RF_SOLID;
		const float Verbrauch = VerbrauchProMinute() / (bFluessig ? 1000.f : 1.f);
		if (Name == TEXT("VerbrauchMin"))
		{
			return Verbrauch;
		}
		int32 Mk = 1;
		float JeMinute = 60.f;
		TraegerStufe(bFluessig, Mk, JeMinute);
		return Verbrauch > 0.f ? JeMinute / Verbrauch : -1.f;
	}
	if (Name == TEXT("KettenFaktor")) return KettenFaktor();
	if (Name == TEXT("LetzteWelle")) return mLetzteWelle;
	if (Name == TEXT("LetzteMenge")) return mLetzteWelle > 0 ? mLetzteMenge : -1.f;
	if (Name == TEXT("LinienFaktor"))
	{
		const UTDEinsatzSubsystem* Einsatz = GetWorld() ? GetWorld()->GetSubsystem<UTDEinsatzSubsystem>() : nullptr;
		return Einsatz ? Einsatz->LinienFaktor(mTurmName) : 1.f;
	}
	return ZusatzTestWert(Name);
}

bool ATDTurretBase::HatDoktrin() const
{
	const TCHAR* Knoten = DoktrinKnoten(mTurmName);
	return Knoten && TDForschung::Hat(this, Knoten);
}

float ATDTurretBase::TaktBonus() const
{
	// 0.9.8 P4 Uebersteuern (Techniker 3 / Kommandant 5): fuer kurze Zeit mehr Takt
	const float Ueber = UebersteuernRest() > 0.f ? TDBalance::Wert(TEXT("Pionier.Uebersteuern.Takt"), 1.5f) : 1.f;
	// 06.12. (K7, Konzept: Turmtakt multipliziert sich mit Uebersteuern)
	return (1.f + LevelWert(TEXT("Takt"))) * Ueber * TurmtaktFaktor(TurmtaktStufe(), false);
}

// ---------------- Turmtakt (06.12., K7 Karten-Forschung) ----------------

int32 ATDTurretBase::TurmtaktErforscht() const
{
	if (!HatUpgrades())
	{
		return 0;
	}
	if (TDForschung::KartenKnotenAktiv(this, TEXT("Turmtakt2")))
	{
		return 2;
	}
	return TDForschung::KartenKnotenAktiv(this, TEXT("Turmtakt1")) ? 1 : 0;
}

float ATDTurretBase::TurmtaktFaktor(int32 Stufe, bool bStrom)
{
	if (Stufe <= 0)
	{
		return 1.f;
	}
	const bool bZwei = Stufe >= 2;
	if (bStrom)
	{
		return FMath::Max(1.f, TDBalance::Wert(bZwei ? TEXT("Karte.Turmtakt.Strom2") : TEXT("Karte.Turmtakt.Strom1"), bZwei ? 3.f : 2.f));
	}
	return 1.f + FMath::Max(0.f, TDBalance::Wert(bZwei ? TEXT("Karte.Turmtakt.Takt2") : TEXT("Karte.Turmtakt.Takt1"), bZwei ? 0.5f : 0.25f));
}

FString ATDTurretBase::SchalteTurmtakt()
{
	const int32 Max = TurmtaktErforscht();
	if (Max <= 0)
	{
		mTurmtakt = 0;
		return TDT(TEXT("Turmtakt gibt es nur auf Karten mit erforschtem Turmtakt I."), TEXT("Turret Clock needs a map and the Turret Clock I research."));
	}
	// Stand ueber dem Erforschten (alter Spielstand) zaehlt wie die hoechste Stufe: der naechste Klick schaltet aus
	const int32 Jetzt = FMath::Min<int32>(mTurmtakt, Max);
	mTurmtakt = static_cast<uint8>(Jetzt >= Max ? 0 : Jetzt + 1);
	mTaktBonusCache.store(TaktBonus());
	mTurmtaktStromCache.store(TurmtaktFaktor(TurmtaktStufe(), true));
	UE_LOG(LogFicsitTD, Log, TEXT("%s %s Turmtakt %d: Takt x%.2f, Strom x%.2f"), *mTurmName, *GetName(), TurmtaktStufe(),
		TurmtaktFaktor(TurmtaktStufe(), false), TurmtaktStrom());
	if (mTurmtakt == 0)
	{
		return TDT(TEXT("Turmtakt aus."), TEXT("Turret Clock off."));
	}
	const int32 Prozent = FMath::RoundToInt((TurmtaktFaktor(mTurmtakt, false) - 1.f) * 100.f);
	const float Strom = TurmtaktFaktor(mTurmtakt, true);
	return TDF(TEXT("Turmtakt %s: +%d %% Feuerrate, %.0f-facher Strombedarf."), TEXT("Turret Clock %s: +%d %% fire rate, %.0fx power draw."),
		mTurmtakt >= 2 ? TEXT("II") : TEXT("I"), Prozent, Strom);
}

float ATDTurretBase::GetProducingPowerConsumptionBase() const
{
	return Super::GetProducingPowerConsumptionBase() * TurmtaktStrom();
}

bool ATDTurretBase::StarteUebersteuern(float Dauer, float Pause)
{
	const float Jetzt = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (Jetzt < mUebersteuernPauseBis)
	{
		return false;
	}
	mUebersteuernBis = Jetzt + Dauer;
	mUebersteuernPauseBis = mUebersteuernBis + Pause;
	mTaktBonusCache.store(TaktBonus());
	UE_LOG(LogFicsitTD, Log, TEXT("%s %s uebersteuert: %.0f s, Takt x%.2f"), *mTurmName, *GetName(), Dauer, TaktBonus());
	return true;
}

float ATDTurretBase::UebersteuernRest() const
{
	return GetWorld() ? FMath::Max(0.f, mUebersteuernBis - GetWorld()->GetTimeSeconds()) : 0.f;
}

float ATDTurretBase::UebersteuernPause() const
{
	return GetWorld() ? FMath::Max(0.f, mUebersteuernPauseBis - GetWorld()->GetTimeSeconds()) : 0.f;
}

float ATDTurretBase::GetReichweite() const
{
	// 0.83 Funkmast: +10 % fuer Tuerme in seinem Sendekreis; 06.12. (K7): Leitsender auf Karten (dort gibt es keinen Funkmast)
	const float Leitsender = TDForschung::KartenKnotenAktiv(this, TEXT("Leitsender")) ? 1.f + TDBalance::Wert(TEXT("Karte.Leitsender.Reichweite"), 0.1f) : 1.f;
	return TDBalance::Wert(BalanceTurm() + TEXT("Reichweite"), mRange / 100.f) * 100.f * (1.f + LevelWert(TEXT("Reichweite"))) * ATDRadioMast::ReichweitenFaktor(this)
		* Leitsender;
}

// ---------------- Turmlevel (0.63, Marius 04.11.2026) ----------------
// Level 1-5 nur per Upgrade im Turmfenster (EP), keine Stufen mehr durch Abschuesse. Level 2 mit dem MAM-Knoten des Turmtyps,
// 3/4 mit Turmfertigung II/III, 5 = Meisterstufe (0.64). Jedes Level ist ein festes Paket passend zum Modell (Anbauteile _S<n>).

struct FTDLevelStandard { const TCHAR* Turm; int32 Level; const TCHAR* Wert; float Betrag; };
static const FTDLevelStandard TDLevelStandards[] = {
	{ TEXT("Gewehrturm"), 2, TEXT("Schaden"), 0.2f }, { TEXT("Gewehrturm"), 3, TEXT("Takt"), 0.3f },
	{ TEXT("Gewehrturm"), 4, TEXT("Magazin"), 1.f }, { TEXT("Gewehrturm"), 4, TEXT("Reichweite"), 0.15f },
	// 17.11. (Marius, P12-Entscheidung 5): Gurttrommel wirkte seit P10 nicht mehr zusaetzlich (Dauerfeuer ist Standard) -> +25 % Feuerrate
	{ TEXT("Gewehrturm"), 5, TEXT("Takt"), 0.25f },
	{ TEXT("Bolzenturm"), 2, TEXT("Schaden"), 0.2f }, { TEXT("Bolzenturm"), 3, TEXT("Takt"), 0.25f },
	{ TEXT("Bolzenturm"), 4, TEXT("Reichweite"), 0.15f }, { TEXT("Bolzenturm"), 4, TEXT("Durchschlag"), 1.f },
	{ TEXT("Nobelisk-Werfer"), 2, TEXT("Schaden"), 0.2f }, { TEXT("Nobelisk-Werfer"), 3, TEXT("Takt"), 0.25f },
	{ TEXT("Nobelisk-Werfer"), 4, TEXT("Reichweite"), 0.15f }, { TEXT("Nobelisk-Werfer"), 4, TEXT("Radius"), 0.2f },
	{ TEXT("Teslaspule"), 2, TEXT("Reichweite"), 0.1f }, { TEXT("Teslaspule"), 3, TEXT("Spruenge"), 1.f },
	{ TEXT("Teslaspule"), 3, TEXT("Schaden"), 0.2f }, { TEXT("Teslaspule"), 4, TEXT("Takt"), 0.3f },
	{ TEXT("Flammenwerfer"), 2, TEXT("Schaden"), 0.2f }, { TEXT("Flammenwerfer"), 3, TEXT("Kegel"), 0.5f },
	{ TEXT("Flammenwerfer"), 4, TEXT("Reichweite"), 0.15f }, { TEXT("Flammenwerfer"), 4, TEXT("Nachbrennen"), 0.5f },
	// 0.9.2 (Marius 09.11.2026: Tuerme inkl. Ausbaustufen): auch die Spezialtuerme haben Level 2-5, Meisterstufe = +30 % Schaden
	{ TEXT("Himmelsturm"), 2, TEXT("Schaden"), 0.2f }, { TEXT("Himmelsturm"), 3, TEXT("Takt"), 0.25f },
	{ TEXT("Himmelsturm"), 4, TEXT("Reichweite"), 0.15f }, { TEXT("Himmelsturm"), 5, TEXT("Schaden"), 0.3f },
	{ TEXT("Singularitaet"), 2, TEXT("Schaden"), 0.2f }, { TEXT("Singularitaet"), 3, TEXT("Takt"), 0.2f },
	{ TEXT("Singularitaet"), 4, TEXT("Reichweite"), 0.15f }, { TEXT("Singularitaet"), 5, TEXT("Schaden"), 0.3f },
};
static const TCHAR* TDLevelWerte[] = { TEXT("Schaden"), TEXT("Takt"), TEXT("Reichweite"), TEXT("Magazin"), TEXT("Durchschlag"),
	TEXT("Spruenge"), TEXT("Radius"), TEXT("Kegel"), TEXT("Nachbrennen") };

float ATDTurretBase::LevelWertBis(int32 Level, const TCHAR* Wert) const
{
	float Summe = 0.f;
	for (int32 n = 2; n <= FMath::Min(Level, TurmMaxLevel); ++n)
	{
		// nur Werte mit Standard abfragen (sonst warnt die Balance-Datei bei jedem fehlenden Schluessel, 0.64.1)
		for (const FTDLevelStandard& S : TDLevelStandards)
		{
			if (S.Level == n && mTurmName == S.Turm && FCString::Strcmp(S.Wert, Wert) == 0)
			{
				Summe += TDBalance::Wert(FString::Printf(TEXT("Tuerme.Level.%s.L%d.%s"), *mTurmName, n, Wert), S.Betrag);
				break;
			}
		}
	}
	return Summe;
}

FString ATDTurretBase::LevelDiffText(int32 Von, int32 Bis) const
{
	TArray<FString> Teile;
	for (const TCHAR* Wert : TDLevelWerte)
	{
		const float D = LevelWertBis(Bis, Wert) - LevelWertBis(Von, Wert);
		if (FMath::Abs(D) < 0.001f)
		{
			continue;
		}
		const FString W = Wert;
		if (W == TEXT("Durchschlag"))
		{
			Teile.Add(TDF(TEXT("+%d Durchschlag"), TEXT("+%d pierce"), FMath::RoundToInt(D)));
		}
		else if (W == TEXT("Spruenge"))
		{
			Teile.Add(TDF(TEXT("+%d Sprung"), TEXT("+%d jump"), FMath::RoundToInt(D)));
		}
		else
		{
			FString Name = W;
			if (W == TEXT("Schaden"))
			{
				Name = TDT(TEXT("Schaden"), TEXT("Damage"));
			}
			else if (W == TEXT("Reichweite"))
			{
				Name = TDT(TEXT("Reichweite"), TEXT("Range"));
			}
			else if (W == TEXT("Nachbrennen"))
			{
				Name = TDT(TEXT("Nachbrennen"), TEXT("Afterburn"));
			}
			else if (W == TEXT("Magazin"))
			{
				Name = TDT(TEXT("Magazin"), TEXT("Magazine"));
			}
			else if (W == TEXT("Takt"))
			{
				Name = mTurmName == TEXT("Teslaspule") ? TDT(TEXT("Aufladen"), TEXT("Charging"))
					: mTurmName == TEXT("Nobelisk-Werfer") ? TDT(TEXT("Wurftakt"), TEXT("Throw rate")) : TDT(TEXT("Feuerrate"), TEXT("Fire rate"));
			}
			else if (W == TEXT("Radius"))
			{
				Name = TDT(TEXT("Sprengradius"), TEXT("Blast radius"));
			}
			else if (W == TEXT("Kegel"))
			{
				Name = TDT(TEXT("Kegelbreite"), TEXT("Cone width"));
			}
			Teile.Add(W == TEXT("Magazin") && FMath::IsNearlyEqual(D, 1.f) ? TDT(TEXT("Magazin x2"), TEXT("Magazine x2"))
				: FString::Printf(TEXT("%s +%d %%"), *Name, FMath::RoundToInt(100.f * D)));
		}
	}
	// 0.9.6 (Gesamtreview 12.11.): Wirkung ohne Level-Tabelle, z. B. Drohnenplatz "+1 Drohne"
	LevelZusatzText(Von, Bis, Teile);
	// Level 5 = Meisterstufe mit eigener Faehigkeit je Turm (0.64, Marius: nicht ueberall ein zweiter Lauf)
	if (Von < TurmMaxLevel && Bis >= TurmMaxLevel)
	{
		Teile.Add(mTurmName == TEXT("Gewehrturm") ? TDT(TEXT("Meisterstufe Gurttrommel: schnellere Zuführung"), TEXT("Master Tier Ammo Drum: faster feed"))
			: mTurmName == TEXT("Bolzenturm") ? TDT(TEXT("Meisterstufe Doppellauf: zwei Bolzen je Schuss"), TEXT("Master Tier Double Barrel: two bolts per shot"))
			: mTurmName == TEXT("Nobelisk-Werfer") ? TDT(TEXT("Meisterstufe Salvenkopf: drei Nobelisken je Salve"), TEXT("Master Tier Salvo Head: three Nobelisks per salvo"))
			: mTurmName == TEXT("Teslaspule") ? TDT(TEXT("Meisterstufe Spannungsfeld: bremst Gegner bis 10 m"), TEXT("Master Tier Voltage Field: slows enemies within 10 m"))
			: mTurmName == TEXT("Flammenwerfer") ? TDT(TEXT("Meisterstufe Feuerteppich: der Boden brennt 6 s"), TEXT("Master Tier Fire Carpet: the ground burns for 6 s"))
			: mTurmName == TEXT("Himmelsturm") ? TDT(TEXT("Meisterstufe Sperrfeuer: +30 % Schaden"), TEXT("Master Tier Barrage: +30 % damage"))
			: mTurmName == TEXT("Singularitaet") ? TDT(TEXT("Meisterstufe Ereignishorizont: +30 % Schaden"), TEXT("Master Tier Event Horizon: +30 % damage"))
			: TDT(TEXT("Meisterstufe"), TEXT("Master Tier")));
	}
	if (Teile.Num() == 0)
	{
		return FString(TEXT("-"));
	}
	return FString::Join(Teile, TEXT(", "));
}

/** 0.72 (Forschung 2.0): Level 2 gibt es mit dem Turm selbst. Knoten, der den Turm freischaltet; leer = Starterturm */
static const TCHAR* TurmKnoten(const FString& Turm, bool& bHatLevel)
{
	bHatLevel = true;
	if (Turm == TEXT("Bolzenturm")) return TEXT("");
	if (Turm == TEXT("Gewehrturm")) return TEXT("Gewehrturm");
	if (Turm == TEXT("Teslaspule")) return TEXT("Teslaspule");
	if (Turm == TEXT("Flammenwerfer")) return TEXT("Flammenwerfer");
	if (Turm == TEXT("Nobelisk-Werfer")) return TEXT("NobeliskWerfer");
	if (Turm == TEXT("Himmelsturm")) return TEXT("Himmelsturm");       // 0.9.2
	if (Turm == TEXT("Singularitaet")) return TEXT("Singularitaet");   // 0.9.2
	// 0.9.6 (Gesamtreview 12.11., A2): Drohnenplatz Level 1-3 (2/3/4 Drohnen). Gebaut wird er nur nach Reparatur- oder Kampfdrohnen
	// (Gabelung, zwei Knoten), deshalb wie ein Starterturm ohne eigenen Knoten; Level 3 braucht Turmfertigung II
	if (Turm == TEXT("Drohnenplatz")) return TEXT("");
	bHatLevel = false;
	return nullptr;
}

bool ATDTurretBase::HatUpgrades() const
{
	bool bHatLevel = false;
	TurmKnoten(mTurmName, bHatLevel);
	return bHatLevel;
}

bool ATDTurretBase::UpgradeFreigeschaltet() const
{
	bool bHatLevel = false;
	const TCHAR* Knoten = TurmKnoten(mTurmName, bHatLevel);
	return bHatLevel && (FCString::Strlen(Knoten) == 0 || TDForschung::Hat(this, Knoten));
}

int32 ATDTurretBase::LevelMax() const
{
	if (!HatUpgrades() || !UpgradeFreigeschaltet())
	{
		return 1;
	}
	int32 Max = 4;
	if (!TDForschung::Hat(this, TEXT("Turmfertigung2")))
	{
		Max = 2;
	}
	else if (!TDForschung::Hat(this, TEXT("Turmfertigung3")))
	{
		Max = 3;
	}
	// 0.73 Doktrin: die Hauptlinie bekommt Level 5 schon mit Turmfertigung III
	else if (TDForschung::Hat(this, TEXT("Turmfertigung4")) || HatDoktrin())
	{
		Max = 5;
	}
	return FMath::Min(Max, MaxLevel());   // 0.9.6: Drohnenplatz hoechstens 3
}

int32 ATDTurretBase::LevelPreis() const
{
	const int32 Naechstes = GetLevel() + 1;
	if (Naechstes > MaxLevel())
	{
		return 0;
	}
	static const int32 Standard[] = { 0, 0, 8, 15, 25, 40 };
	const int32 Preis = TDBalance::Ganz(FString::Printf(TEXT("Tuerme.Level.Preis%d"), Naechstes), Standard[Naechstes]);
	// 0.73 Doktrin: Level der Hauptlinie guenstiger
	return HatDoktrin() ? FMath::Max(1, FMath::RoundToInt(Preis * (1.f - TDBalance::Wert(TEXT("Doktrin.LevelRabatt"), 0.25f)))) : Preis;
}

FString ATDTurretBase::LevelSperre() const
{
	const int32 Naechstes = GetLevel() + 1;
	if (!HatUpgrades())
	{
		return TDT(TEXT("Dieser Turm hat keine Level."), TEXT("This turret has no levels."));
	}
	if (Naechstes > MaxLevel())
	{
		return TDT(TEXT("Höchstes Level erreicht."), TEXT("Maximum level reached."));
	}
	if (Naechstes <= LevelMax())
	{
		return FString();
	}
	if (Naechstes == 2)
	{
		return TDF(TEXT("Erst im MAM erforschen: %s."), TEXT("Research in the MAM first: %s."), *TDTurmAnzeige(mTurmName));
	}
	if (Naechstes == 3)
	{
		return TDT(TEXT("Erst im MAM erforschen: Turmfertigung II."), TEXT("Research in the MAM first: Turret Fabrication II."));
	}
	if (Naechstes == 4)
	{
		return TDT(TEXT("Erst im MAM erforschen: Turmfertigung III."), TEXT("Research in the MAM first: Turret Fabrication III."));
	}
	return TDT(TEXT("Erst im MAM erforschen: Turmfertigung IV (Meisterstufe)."), TEXT("Research in the MAM first: Turret Fabrication IV (Master Tier)."));
}

FString ATDTurretBase::KaufeLevel()
{
	TD_NUR_SERVER(FString())
	const FString Sperre = LevelSperre();
	if (!Sperre.IsEmpty())
	{
		return Sperre;
	}
	const int32 Neu = GetLevel() + 1;
	const int32 Preis = LevelPreis();
	UTDEinsatzSubsystem* Einsatz = GetWorld()->GetSubsystem<UTDEinsatzSubsystem>();
	// 02.12.2026: bTurmlevel - eine Level-Gutschrift aus der Bonus-Karte zahlt zuerst
	const FString Fehler = Einsatz ? Einsatz->ZahleEP(Preis, FString::Printf(TEXT("%s auf Level %d"), *mTurmName, Neu), true, true) : TDT(TEXT("Nur im Einsatz."), TEXT("Only during an Operation."));
	if (!Fehler.IsEmpty())
	{
		return Fehler;
	}
	mLevel = Neu;
	mTaktBonusCache.store(TaktBonus());
	if (mRangeRing)
	{
		ZeigeReichweite(mRangeRing->IsVisible());
	}
	ZeigeStufenTeile();
	UE_LOG(LogFicsitTD, Log, TEXT("Level %s %s: Level %d fuer %d EP (%s)"), *mTurmName, *GetName(), mLevel, Preis, *LevelText(mLevel));
	return TDF(TEXT("Level %d für %d Coupons: %s. Konto %d Coupons."), TEXT("Level %d for %d Coupons: %s. Balance %d Coupons."), mLevel, Preis, *LevelText(mLevel), Einsatz->Konto());
}

void ATDTurretBase::SetzeLevelTest(int32 Level)
{
	mLevel = FMath::Clamp(Level, 1, MaxLevel());
	mTaktBonusCache.store(TaktBonus());
	if (mRangeRing)
	{
		ZeigeReichweite(mRangeRing->IsVisible());
	}
	ZeigeStufenTeile();
}

bool ATDTurretBase::WechsleRezeptTest(TSubclassOf<UFGRecipe> Rezept)
{
	if (!Rezept)
	{
		return false;
	}
	if (GetCurrentRecipe() == Rezept)
	{
		return true;
	}
	if (UFGInventoryComponent* Eingang = GetInputInventory())
	{
		Eingang->Empty();
	}
	SetRecipe(Rezept);
	if (GetCurrentRecipe() != Rezept)
	{
		UE_LOG(LogFicsitTD, Warning, TEXT("%s: Rezeptwechsel auf %s gescheitert (aktiv %s)"), *GetName(), *Rezept->GetName(),
			GetCurrentRecipe() ? *GetCurrentRecipe()->GetName() : TEXT("keins"));
		return false;
	}
	// wie beim Bau (BeginPlay): Startmunition des neuen Rezepts, gezaehlt in Schuss
	const int32 Start = FMath::DivideAndRoundUp(TDBalance::Ganz(BalanceTurm() + TEXT("Startmunition"), 0), SchussJeItem());
	const TArray<FItemAmount> Zutaten = UFGRecipe::GetIngredients(this, Rezept);
	if (Start > 0 && Zutaten.Num() > 0 && Zutaten[0].ItemClass && GetInputInventory())
	{
		GetInputInventory()->AddStack(FInventoryStack(Start, Zutaten[0].ItemClass), true);
	}
	UE_LOG(LogFicsitTD, Log, TEXT("%s: Rezept gewechselt auf %s"), *GetName(), *Rezept->GetName());
	return true;
}

float ATDTurretBase::GetTDMaxHealth() const
{
	return TDBalance::Wert(BalanceTurm() + TEXT("LP"), mBaseMaxHealth);
}

float ATDTurretBase::GetProductionCycleTime() const
{
	// 0.9.6 (Gesamtreview 12.11., C): kann auf dem Fabrik-Thread laufen -> nur den vom Spielschritt gesetzten Wert lesen
	// 17.11. (P10): eine Ladung (ein Item) dauert N Aktionen - so zeigt auch das Maschinenfenster den echten Verbrauch
	return Super::GetProductionCycleTime() * FMath::Max(mZyklusFaktorCache.load(), 0.01f) / FMath::Max(mTaktBonusCache.load(), 0.01f);
}

int32 ATDTurretBase::SchussJeItem() const
{
	const TSubclassOf<UFGRecipe> Rezept = GetCurrentRecipe();
	if (!Rezept)
	{
		return 1;
	}
	FString Name = Rezept->GetName();
	Name.RemoveFromStart(TEXT("Recipe_TD_"));
	Name.RemoveFromEnd(TEXT("_C"));
	return FMath::Max(1, TDBalance::Ganz(TEXT("Munition.SchussJeItem.") + Name, 1));
}

float ATDTurretBase::VerbrauchProMinute() const
{
	const TSubclassOf<UFGRecipe> Rezept = GetCurrentRecipe();
	const float Zyklus = Rezept ? GetProductionCycleTime() : 0.f;
	if (Zyklus <= 0.f)
	{
		return 0.f;
	}
	const TArray<FItemAmount> Zutaten = UFGRecipe::GetIngredients(this, Rezept);
	return Zutaten.Num() > 0 ? Zutaten[0].Amount * 60.f / Zyklus : 0.f;
}

FText ATDTurretBase::GetLookAtDecription_Implementation(AFGCharacterPlayer* byCharacter, const FUseState& state) const
{
	const int32 Stufe = GetLevel();
	const int32 MaxStufe = MaxLevel();
	const FString Sperre = LevelSperre();
	const FString Fortschritt = Stufe >= MaxStufe ? TDT(TEXT("Höchstes Level"), TEXT("Maximum level"))
		: Sperre.IsEmpty() ? TDF(TEXT("Level %d für %d Coupons im Turmfenster"), TEXT("Level %d for %d Coupons in the turret window"), Stufe + 1, LevelPreis()) : Sperre;
	const FString Boni = Stufe > 1 ? TEXT("   |   ") + LevelSumme() : FString();
	const FString Zusatz = TDF(TEXT("Schadensart %s%s%s"), TEXT("Damage type %s%s%s"), *TDSchadensartAnzeige(mSchadensart),
		ZusatzInfo().IsEmpty() ? TEXT("") : TEXT("   |   "), *ZusatzInfo());
	return FText::FromString(TDF(TEXT("%s\nLevel %d von %d   |   %s\nLebenspunkte %.0f / %.0f   |   Reichweite %g m%s%s%s"), TEXT("%s\nLevel %d of %d   |   %s\nHealth %.0f / %.0f   |   Range %g m%s%s%s"),
		*Super::GetLookAtDecription_Implementation(byCharacter, state).ToString(), Stufe, MaxStufe, *Fortschritt,
		mHealth, GetTDMaxHealth(), FMath::RoundToFloat(GetReichweite() / 10.f) / 10.f, *Boni, Zusatz.IsEmpty() ? TEXT("") : TEXT("\n"), *Zusatz));
}

float ATDTurretBase::Zykluszeit() const
{
	// 17.11. (P10): Sekunden je Aktion (ein Zyklus traegt jetzt mehrere Aktionen)
	return GetCurrentRecipe() ? GetProductionCycleTime() / FMath::Max(1, mAktionenCache) : 0.f;
}

void ATDTurretBase::Kennwerte(TArray<FTDKennwert>& Out) const
{
	const int32 Stufe = GetLevel();
	Out.Add({ TEXT("Level"), TDF(TEXT("%d von %d"), TEXT("%d of %d"), Stufe, MaxLevel()) });
	Out.Add({ TDT(TEXT("Lebenspunkte"), TEXT("Health")), FString::Printf(TEXT("%.0f / %.0f"), FMath::Max(mHealth, 0.f), GetTDMaxHealth()) });
	// 06.12. (K7): eine Nachkommastelle, sonst verschwindet der Leitsender (+10 % von 45 m = 49,5 m) in der Rundung
	Out.Add({ TDT(TEXT("Reichweite"), TEXT("Range")), FString::Printf(TEXT("%g m"), FMath::RoundToFloat(GetReichweite() / 10.f) / 10.f) });
	Out.Add({ TDT(TEXT("Schadensart"), TEXT("Damage type")), TDSchadensartAnzeige(mSchadensart) });
	Kampfwerte(Out);
	// 0.84: ausgeloeste Turmkombinationen sichtbar im Turmfenster
	const FString Kombos = TDKombo::Zeile(this);
	if (!Kombos.IsEmpty())
	{
		Out.Add({ TDT(TEXT("Kombinationen"), TEXT("Combos")), Kombos, true });
	}
	if (Stufe > 1)
	{
		Out.Add({ TDT(TEXT("Levelbonus"), TEXT("Level bonus")), LevelSumme() });
	}
	Out.Add({ TDT(TEXT("Munition"), TEXT("Ammo")), MunitionsText() });
	// 17.11. (P10, Marius: transparent machen): Schuss je Stueck, Verbrauch bei Dauerfeuer und wie viele Tuerme ein Band traegt.
	// 02.12.2026 (Marius, Entscheidungen 4/5): auch Fluessigkeit (Flammenwerfer, Rohr), die hoechste erforschte Band-/Rohrstufe statt
	// fest Mk1, die Kette je Turm aus der erzeugten Tabelle und was die letzte Welle wirklich verbraucht hat
	if (const float Verbrauch = VerbrauchProMinute(); Verbrauch > 0.f && GetCurrentRecipe())
	{
		const TArray<FItemAmount> Zutaten = UFGRecipe::GetIngredients(this, GetCurrentRecipe());
		const EResourceForm Form = Zutaten.Num() > 0 && Zutaten[0].ItemClass ? UFGItemDescriptor::GetForm(Zutaten[0].ItemClass) : EResourceForm::RF_INVALID;
		const bool bFluessig = Form == EResourceForm::RF_LIQUID || Form == EResourceForm::RF_GAS;
		int32 Mk = 1;
		float JeMinute = 60.f;
		TraegerStufe(bFluessig, Mk, JeMinute);
		if (Form == EResourceForm::RF_SOLID)
		{
			Out.Add({ TDT(TEXT("Verbrauch"), TEXT("Consumption")), TDF(TEXT("1 Stück = %d Schuss · %.1f Stück/min bei Dauerfeuer · Band Mk%d (%.0f/min) trägt %.1f Türme"),
				TEXT("1 item = %d shots · %.1f items/min sustained fire · a Mk%d belt (%.0f/min) feeds %.1f turrets"),
				SchussJeItem(), Verbrauch, Mk, JeMinute, JeMinute / Verbrauch), true });
		}
		else if (bFluessig)
		{
			const float M3 = Verbrauch / 1000.f;
			Out.Add({ TDT(TEXT("Verbrauch"), TEXT("Consumption")), TDF(TEXT("%.1f m³/min bei Dauerfeuer · Rohr Mk%d (%.0f m³/min) trägt %.1f Türme"),
				TEXT("%.1f m³/min sustained fire · a Mk%d pipe (%.0f m³/min) feeds %.1f turrets"), M3, Mk, JeMinute, JeMinute / M3), true });
		}
		const FString Kette = KettenText(bFluessig ? Verbrauch / 1000.f : Verbrauch);
		if (!Kette.IsEmpty())
		{
			Out.Add({ TDT(TEXT("Kette je Turm"), TEXT("Chain per turret")), Kette });
		}
		Out.Add({ TDT(TEXT("Letzte Welle"), TEXT("Last wave")), mLetzteWelle <= 0
			? TDT(TEXT("noch keine Welle gemessen"), TEXT("no wave measured yet"))
			: mLetzteFluessig
			? TDF(TEXT("Welle %d: %.1f m³ verbraucht (%.1f m³/min), %.0f s mit Ziel ohne Munition"), TEXT("Wave %d: %.1f m³ used (%.1f m³/min), %.0f s with a target but no ammo"),
				mLetzteWelle, mLetzteMenge, mLetzteMenge * 60.f / FMath::Max(mLetzteSekunden, 1.f), mLetzteHungrig)
			: TDF(TEXT("Welle %d: %.0f Stück verbraucht (%.1f/min), %.0f s mit Ziel ohne Munition"), TEXT("Wave %d: %.0f items used (%.1f/min), %.0f s with a target but no ammo"),
				mLetzteWelle, mLetzteMenge, mLetzteMenge * 60.f / FMath::Max(mLetzteSekunden, 1.f), mLetzteHungrig) });
	}
	const FString Zusatz = ZusatzImPanel() ? ZusatzInfo() : FString();
	if (!Zusatz.IsEmpty())
	{
		Out.Add({ TEXT("Status"), Zusatz });
	}
	// 02.12.2026 (Marius, Entscheidung 6): Bedarf in der Welle nennen - in der Bauphase zieht der Bau (fast) nichts, das Netz wirkt gesund
	Out.Add({ TDT(TEXT("Strom"), TEXT("Power")), RunsOnPower()
		? FString::Printf(TEXT("%s · %s"), *(HasPower() ? TDT(TEXT("ja"), TEXT("yes")) : TDT(TEXT("NEIN"), TEXT("NO"))), *FTDStrom::BedarfKurz(this))
		: TDT(TEXT("nicht nötig"), TEXT("not needed")) });
	Out.Add({ TDT(TEXT("Schüsse/Abschüsse"), TEXT("Shots/Kills")), FString::Printf(TEXT("%d / %d"), mSchuesse, mKills) });
}

void ATDTurretBase::TraegerStufe(bool bFluessig, int32& OutMk, float& OutJeMinute) const
{
	// Durchsatz wie im Spiel: Band Mk1-6 60/120/270/480/780/1200 pro Minute, Rohr Mk1/Mk2 300/600 m3 pro Minute
	static const float Band[] = { 60.f, 120.f, 270.f, 480.f, 780.f, 1200.f };
	const AFGRecipeManager* Rezepte = GetWorld() ? AFGRecipeManager::Get(GetWorld()) : nullptr;
	OutMk = 1;
	OutJeMinute = bFluessig ? 300.f : Band[0];
	if (!Rezepte)
	{
		return;
	}
	if (bFluessig)
	{
		UClass* Mk2 = LoadClass<UFGRecipe>(nullptr, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_PipelineMK2.Recipe_PipelineMK2_C"));
		if (Mk2 && Rezepte->IsRecipeAvailable(Mk2))
		{
			OutMk = 2;
			OutJeMinute = 600.f;
		}
		return;
	}
	for (int32 Stufe = 6; Stufe >= 2; --Stufe)
	{
		UClass* Rezept = LoadClass<UFGRecipe>(nullptr, *FString::Printf(TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_ConveyorBeltMk%d.Recipe_ConveyorBeltMk%d_C"), Stufe, Stufe));
		if (Rezept && Rezepte->IsRecipeAvailable(Rezept))
		{
			OutMk = Stufe;
			OutJeMinute = Band[Stufe - 1];
			return;
		}
	}
}

/** Eintrag der erzeugten Tabelle zum eingelegten Rezept (Name ohne "Recipe_TD_" und "_C"), nullptr = keiner */
static const FTDMunitionsKette* TDKetteFuer(const UClass* Rezept)
{
	if (!Rezept)
	{
		return nullptr;
	}
	FString Name = Rezept->GetName();
	Name.RemoveFromStart(TEXT("Recipe_TD_"));
	Name.RemoveFromEnd(TEXT("_C"));
	for (const FTDMunitionsKette& K : TDMunitionsKetten)
	{
		if (Name == K.Rezept)
		{
			return &K;
		}
	}
	return nullptr;
}

float ATDTurretBase::KettenFaktor() const
{
	const FTDMunitionsKette* K = TDKetteFuer(GetCurrentRecipe());
	const float Verbrauch = VerbrauchProMinute() / (K && K->bFluessig ? 1000.f : 1.f);
	return K && K->StueckMin > 0.f ? Verbrauch / K->StueckMin : -1.f;
}

FString ATDTurretBase::KettenText(float VerbrauchEinheiten) const
{
	const FTDMunitionsKette* K = TDKetteFuer(GetCurrentRecipe());
	if (!K || K->StueckMin <= 0.f || VerbrauchEinheiten <= 0.f)
	{
		return FString();
	}
	// Tabelle gilt fuer Level 1 bei Dauerfeuer ohne Uebertakten - hier auf den echten Verbrauch (Level, Takt, Splitter) umgerechnet
	const float Faktor = VerbrauchEinheiten / K->StueckMin;
	TArray<FString> Maschinen, Roh;
	for (const FTDKettenTeil& T : TDKettenTeile)
	{
		if (FCString::Strcmp(T.Rezept, K->Rezept) != 0)
		{
			continue;
		}
		const FString Name = TDSprache::Englisch() ? T.En : T.De;
		if (T.Art == 0)
		{
			Maschinen.Add(FString::Printf(TEXT("%.1f %s"), T.JeTurm * Faktor, *Name));
		}
		else
		{
			Roh.Add(FString::Printf(TEXT("%.1f %s/min"), T.JeTurm * Faktor, *Name));
		}
	}
	return FString::Join(Maschinen, TEXT(" · ")) + (Roh.Num() ? TEXT(" · ") + FString::Join(Roh, TEXT(" · ")) : FString());
}

void ATDTurretBase::MerkeLetzteWelle(int32 Welle, float Sekunden)
{
	const TSubclassOf<UFGRecipe> Rezept = GetCurrentRecipe();
	const TArray<FItemAmount> Zutaten = Rezept ? UFGRecipe::GetIngredients(this, Rezept) : TArray<FItemAmount>();
	if (Zutaten.Num() == 0 || !Zutaten[0].ItemClass)
	{
		return;   // Teslaspule und Strom-Bauten: keine Munition
	}
	mLetzteFluessig = UFGItemDescriptor::GetForm(Zutaten[0].ItemClass) != EResourceForm::RF_SOLID;
	mLetzteWelle = Welle;
	mLetzteMenge = mDiagZyklen * Zutaten[0].Amount / (mLetzteFluessig ? 1000.f : 1.f);
	mLetzteHungrig = mBilanz.ZeitHungrig;
	mLetzteSekunden = Sekunden;
	UE_LOG(LogFicsitTD, Log, TEXT("Letzte Welle %s %s: Welle %d, %.1f %s verbraucht in %.0f s (%.1f/min), %.0f s mit Ziel ohne Munition, Dauerfeuer %.1f/min"),
		*mTurmName, *GetName(), Welle, mLetzteMenge, mLetzteFluessig ? TEXT("m3") : TEXT("Stueck"), Sekunden, mLetzteMenge * 60.f / FMath::Max(Sekunden, 1.f), mLetzteHungrig,
		VerbrauchProMinute() / (mLetzteFluessig ? 1000.f : 1.f));
}

FString ATDTurretBase::MunitionsText() const
{
	return FString::Printf(TEXT("x%d %s"), GetAmmo(), *GetMunitionsName());
}

void ATDTurretBase::RegisterInteractingPlayer_Implementation(AFGCharacterPlayer* player)
{
	Super::RegisterInteractingPlayer_Implementation(player);
	APlayerController* PC = player && player->IsLocallyControlled() ? Cast<APlayerController>(player->GetController()) : nullptr;
	if (!PC || mInfo)
	{
		return;
	}
	mInfo = CreateWidget<UTDTurmInfo>(PC, UTDTurmInfo::StaticClass());
	if (mInfo)
	{
		mInfo->SetzeTurm(this);
		mInfo->AddToViewport(500);
		UE_LOG(LogFicsitTD, Log, TEXT("Turm-Info: %s geoeffnet"), *GetName());
	}
}

void ATDTurretBase::UnregisterInteractingPlayer_Implementation(AFGCharacterPlayer* player)
{
	Super::UnregisterInteractingPlayer_Implementation(player);
	if (mInfo && player && player->IsLocallyControlled())
	{
		mInfo->RemoveFromParent();
		mInfo = nullptr;
		UE_LOG(LogFicsitTD, Log, TEXT("Turm-Info: %s geschlossen"), *GetName());
	}
}

void ATDTurretBase::BeginPlay()
{
	// 0.73 Energiesplitter: Uebertakten muss am Turm moeglich sein (Maschinenfenster des Spiels); einmal je Turmtyp melden
	static TSet<FString> UebertaktGemeldet;
	if (!UebertaktGemeldet.Contains(mTurmName))
	{
		UebertaktGemeldet.Add(mTurmName);
		UE_LOG(LogFicsitTD, Log, TEXT("Uebertakten %s: moeglich %d, Splitter-Plaetze %d, hoechstens %.0f %%"), *mTurmName,
			mCanChangePotential ? 1 : 0, mPotentialShardSlots, mMaxPotential * 100.f);
	}
	// Lage der beweglichen Teile aus der Konfiguration der Unterklasse
	if (mYawMesh)
	{
		mYawMesh->SetRelativeLocation(mDrehpunkt);
	}
	if (mHeadMesh)
	{
		mHeadMesh->SetRelativeLocation(mNeigeachse);
	}
	SetzeStromAnschluss();   // vor Super::BeginPlay, damit Kabel am neuen Ort ankommen
	Super::BeginPlay();
	NachMaschinenStart();
	SetzeModell(mYawMesh, mYawModell);
	SetzeModell(mHeadMesh, mHeadModell);
	SetzeModell(mStatusLampe, TEXT("/FicsitTD/Buildings/BoltTurret/Mesh/SM_TD_StatusLight.SM_TD_StatusLight"));
	SetzeModell(mRangeRing, TEXT("/FicsitTD/Buildings/BoltTurret/Mesh/SM_TD_RangeRing.SM_TD_RangeRing"));
	if (mStatusLampe)
	{
		mStatusLampe->SetRelativeLocation(mLampenOrt);
	}
	BaueStufenTeile();
	BaueOriginalTeile();
	// Gegnertakt-Recherche 16: bewegte Teile (Drehteil, Kopf, Laeufe, Effekte) duerfen die Navigation nicht beeinflussen,
	// sonst baut das NavMesh bei jeder Drehung die Kachel neu (65-80 ms je Ruckel-Bild). Der Sockel (Instanz-Proxy) bleibt Hindernis.
	int32 OhneNavigation = 0;
	TArray<UPrimitiveComponent*> Teile;
	GetComponents<UPrimitiveComponent>(Teile);
	for (UPrimitiveComponent* Teil : Teile)
	{
		if (Teil && Teil->GetClass() == UStaticMeshComponent::StaticClass() && Teil->CreationMethod == EComponentCreationMethod::Native
			&& Teil->CanEverAffectNavigation())
		{
			Teil->SetCanEverAffectNavigation(false);
			++OhneNavigation;
		}
	}
	UE_LOG(LogFicsitTD, Log, TEXT("%s: %d bewegte Teile aus dem Navigationsnetz genommen"), *GetName(), OhneNavigation);
	if (mStatusLampe)
	{
		// Slot 1 = Leuchtkoerper (M_TD_StatusLight, Parameter Farbe/Leuchtkraft)
		mLampenMaterial = mStatusLampe->CreateDynamicMaterialInstance(1);
	}
	// Der Kreis ist nur fuers Hologramm sichtbar; am fertigen Turm per /td reichweite
	ZeigeReichweite(false);
	// 0.9.6 (Gesamtreview 12.11., A5): Bauvorschau-Ring am Klassen-Standardobjekt auf die Balance-Reichweite (Level 1, ohne Funkmast)
	// setzen, damit auch ein in Balance.json geaenderter Wert in der naechsten Vorschau stimmt (PostInitProperties kennt nur mRange)
	if (ATDTurretBase* Standard = GetClass()->GetDefaultObject<ATDTurretBase>())
	{
		const float Vorschau = TDBalance::Wert(BalanceTurm() + TEXT("Reichweite"), mRange / 100.f);
		if (Standard->mRangeRing && !FMath::IsNearlyEqual(Standard->mRangeRing->GetRelativeScale3D().X, Vorschau, 0.01f))
		{
			Standard->mRangeRing->SetRelativeScale3D(FVector(Vorschau, Vorschau, 1.f));
			UE_LOG(LogFicsitTD, Log, TEXT("Bauvorschau %s: Reichweitenring %.1f m"), *mTurmName, Vorschau);
		}
	}
	// 0.9.6: Kombo-Zaehler einer frueheren Spielwelt verwerfen
	TDKombo::PruefeWelt(this);
	mTaktBonusCache.store(TaktBonus());
	if (!HasAuthority())
	{
		// 0.14 (E4): Mitspieler - keine Spiellogik (Zielsuche, Schuss, Schaden), nur die Anzeige aus dem uebertragenen Stand
		GetWorldTimerManager().SetTimer(mZielTimer, this, &ATDTurretBase::ZielenBeimMitspieler, TurmZielIntervall, true);
		return;
	}
	if (mHealth < 0.f)
	{
		mHealth = GetTDMaxHealth();
	}
	// Spielstand vor 0.63: Einzel-Upgrades in ein Level umrechnen (hoechste Stufe + 1), Spezialisierung entfaellt
	if (mLevel <= 0)
	{
		mLevel = FMath::Clamp(1 + FMath::Max3(mUpgReichweite, mUpgTakt, mUpgSchaden), 1, 4);
		if (mLevel > 1 || mSpezial > 0)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("%s: Spielstand vor 0.63, Upgrades R%d/F%d/S%d Spezialisierung %d -> Level %d"), *GetName(), mUpgReichweite, mUpgTakt, mUpgSchaden, mSpezial, mLevel);
		}
		mUpgReichweite = mUpgTakt = mUpgSchaden = mSpezial = 0;
	}
	// Neu gebaut: gleich das Standardrezept setzen
	if (!GetCurrentRecipe() && !mStandardRezept.IsEmpty())
	{
		if (UClass* Rezept = LoadClass<UFGRecipe>(nullptr, *mStandardRezept))
		{
			SetRecipe(Rezept);
			// Startmunition (Test 0.55: bis die Produktion die ersten Bolzen bringt, stand der Turm zu lange)
			// 17.11. (P10, Marius: auf gleiche Schusszahl kuerzen): der Wert zaehlt Schuss, eingelegt werden Items
			const int32 Start = FMath::DivideAndRoundUp(TDBalance::Ganz(BalanceTurm() + TEXT("Startmunition"), 0), SchussJeItem());
			const TArray<FItemAmount> Zutaten = UFGRecipe::GetIngredients(this, Rezept);
			if (Start > 0 && Zutaten.Num() > 0 && Zutaten[0].ItemClass && GetInputInventory())
			{
				const int32 Rein = GetInputInventory()->AddStack(FInventoryStack(Start, Zutaten[0].ItemClass), true);
				UE_LOG(LogFicsitTD, Log, TEXT("%s: Startmunition %d %s"), *GetName(), Rein, *UFGItemDescriptor::GetItemName(Zutaten[0].ItemClass).ToString());
			}
		}
		// Neubau nach einem Abriss: Level uebernehmen (Marius 03.11.2026: abreissen und wieder bei 1 anfangen ergab keinen Sinn)
		if (UTDEinsatzSubsystem* Einsatz = GetWorld()->GetSubsystem<UTDEinsatzSubsystem>())
		{
			int32 Kills = 0, Level = 1;
			if (Einsatz->HoleTurmErbe(mTurmName, Kills, Level))
			{
				mKills = FMath::Max(mKills, Kills);
				mLevel = FMath::Clamp(Level, 1, MaxLevel());
				mHealth = GetTDMaxHealth();
				UE_LOG(LogFicsitTD, Log, TEXT("%s: uebernimmt Erbe eines abgerissenen %s (%d Abschuesse, Level %d)"), *GetName(), *mTurmName, mKills, mLevel);
			}
		}
	}

	mTaktBonusCache.store(TaktBonus());   // 0.9.6: Level steht jetzt fest (alter Spielstand, Erbe)
	// Koeder stehen im Sockel (Y = +-(40+70) = +-110 < 180): verdeckt, fuer Kreaturen nah genug an der Aussenwand
	// 06.12. (K8): auf einem Kartenplatz keine Koeder (siehe TDTurmAufKartenplatz)
	if (!TDTurmAufKartenplatz(this))
	{
		ATDDecoy::SpawnForBox(this, FVector(0.f, 0.f, mHalbmasse.Z), FVector(mHalbmasse.X, 40.f, mHalbmasse.Z), 1, mDecoys);
	}
	GetWorldTimerManager().SetTimer(mSpielTimer, this, &ATDTurretBase::Spielschritt, TurmSchrittIntervall, true);
	GetWorldTimerManager().SetTimer(mZielTimer, this, &ATDTurretBase::Zielen, TurmZielIntervall, true);
	// erst nach dem Laden der Umgebung (Instanzen der Spielgebaeude entstehen verzoegert)
	GetWorldTimerManager().SetTimer(mDiagnoseTimer, this, &ATDTurretBase::DiagnoseUmgebung, 8.f, false);
	if (!mFarbeGesetzt)
	{
		GetWorldTimerManager().SetTimer(mFarbTimer, this, &ATDTurretBase::SetzeErkennungsfarbe, 0.5f, false);
	}
	int32 Rohre = 0;
	TInlineComponentArray<UFGPipeConnectionComponent*> RohrAnschluesse(this);
	for (const UFGPipeConnectionComponent* R : RohrAnschluesse)
	{
		Rohre += R ? 1 : 0;
	}
	TArray<TSubclassOf<UFGRecipe>> Verfuegbar;
	GetAvailableRecipes(Verfuegbar);
	FString RezeptListe;
	for (const TSubclassOf<UFGRecipe>& R : Verfuegbar)
	{
		RezeptListe += R ? R->GetName() + TEXT(" ") : FString();
	}
	UE_LOG(LogFicsitTD, Log, TEXT("%s %s: %d waehlbare Rezepte: %s| Band-Anschluesse %d, Rohr-Anschluesse %d (davon Eingang %d)"), *mTurmName, *GetName(),
		Verfuegbar.Num(), *RezeptListe, GetConnectionComponents().Num(), Rohre, mPipeInputConnections.Num());
	UE_LOG(LogFicsitTD, Log, TEXT("%s %s: Rezept %s, Strom %s, Level %d (%d Abschuesse)"), *mTurmName, *GetName(),
		GetCurrentRecipe() ? *GetCurrentRecipe()->GetName() : TEXT("keins"), *GetStromText(), GetLevel(), mKills);
}

USceneComponent* ATDTurretBase::StufenZiel(const FString& Teil) const
{
	// 0.9.3: Himmelsturm und Singularitaet nennen die Kanzel "Pitch"
	return Teil == TEXT("Base") ? GetRootComponent() : Teil == TEXT("Yaw") ? static_cast<USceneComponent*>(mYawMesh)
		: (Teil == TEXT("Head") || Teil == TEXT("Pitch")) ? static_cast<USceneComponent*>(mHeadMesh) : nullptr;
}

void ATDTurretBase::BaueStufenTeile()
{
	// Namensschema aus dem Modell des Drehteils: <Ordner>/SM_TD_<Turm>_Yaw (Teslaspule: _Coil) -> <Ordner>/SM_TD_<Turm>_<Teil>_S<n>
	FString Ordner, Name;
	if (!mYawModell.Split(TEXT("/"), &Ordner, &Name, ESearchCase::IgnoreCase, ESearchDir::FromEnd))
	{
		return;
	}
	Name.Split(TEXT("."), &Name, nullptr);
	FString Praefix;
	if (!Name.Split(TEXT("_"), &Praefix, nullptr, ESearchCase::IgnoreCase, ESearchDir::FromEnd))
	{
		return;
	}
	static const TCHAR* Teile[] = { TEXT("Base"), TEXT("Yaw"), TEXT("Head"), TEXT("Barrels"), TEXT("Pitch") };
	for (const TCHAR* Teil : Teile)
	{
		USceneComponent* Ziel = StufenZiel(Teil);
		if (!Ziel)
		{
			continue;
		}
		for (int32 n = 2; n <= TurmMaxLevel; ++n)
		{
			const FString Asset = FString::Printf(TEXT("%s_%s_S%d"), *Praefix, Teil, n);
			UStaticMesh* Modell = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("%s/%s.%s"), *Ordner, *Asset, *Asset), nullptr, LOAD_NoWarn | LOAD_Quiet);
			if (!Modell)
			{
				continue;
			}
			UStaticMeshComponent* K = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("Stufe_%s"), *Asset));
			K->SetStaticMesh(Modell);
			K->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			K->SetCanEverAffectNavigation(false);
			K->SetupAttachment(Ziel);
			K->SetVisibility(false);
			K->RegisterComponent();
			mStufenTeile.Add(K);
			mStufenTeilStufe.Add(n);
		}
	}
	if (mStufenTeile.Num() > 0)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("%s: %d Stufen-Anbauteile (%s_*_S2..S%d)"), *GetName(), mStufenTeile.Num(), *Praefix, TurmMaxLevel);
		mGezeigteStufe = -1;
		ZeigeStufenTeile();
		GetWorldTimerManager().SetTimer(mLackTimer, this, &ATDTurretBase::GleicheLackAb, 2.f, true, 0.3f);
	}
}

void ATDTurretBase::BaueOriginalTeile()
{
	// 0.9.3 (Marius 09.11.2026, Weg 1): die echten Spielmodelle an den Turm setzen. Lage und Gier aus Satisfactory\Modelle\Original_Anschluesse.json.
	// Lack wie an den Stufenteilen ueber Primitivdaten (GleicheLackAb) - Versuch gegen die schwarzen Flaechen von 0.10.1.
	if (mOriginalTeile.Num() == 0 || IsRunningDedicatedServer())
	{
		return;
	}
	FString Fehlt;
	for (const FTDOriginalTeil& T : mOriginalTeile)
	{
		UStaticMesh* Modell = LoadObject<UStaticMesh>(nullptr, *T.Modell, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Modell)
		{
			Fehlt += T.Modell + TEXT(" ");
			continue;
		}
		UStaticMeshComponent* K = NewObject<UStaticMeshComponent>(this);
		K->SetStaticMesh(Modell);
		K->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		K->SetCanEverAffectNavigation(false);
		K->SetupAttachment(RootComponent);
		K->SetRelativeLocation(T.Ort);
		K->SetRelativeRotation(FRotator(0.f, T.Gier, 0.f));
		K->RegisterComponent();
		mOriginalKomponenten.Add(K);
	}
	UE_LOG(LogFicsitTD, Log, TEXT("%s: %d Original-Anschluesse%s%s"), *GetName(), mOriginalKomponenten.Num(), Fehlt.IsEmpty() ? TEXT("") : TEXT(", FEHLEN: "), *Fehlt);
	GleicheLackAb();
	if (!GetWorldTimerManager().IsTimerActive(mLackTimer))
	{
		GetWorldTimerManager().SetTimer(mLackTimer, this, &ATDTurretBase::GleicheLackAb, 2.f, true, 0.3f);
	}
}

void ATDTurretBase::ZeigeStufenTeile()
{
	const int32 Stufe = GetLevel();
	if (Stufe == mGezeigteStufe || mStufenTeile.Num() == 0)
	{
		return;
	}
	mGezeigteStufe = Stufe;
	for (int32 i = 0; i < mStufenTeile.Num(); ++i)
	{
		if (mStufenTeile[i])
		{
			mStufenTeile[i]->SetVisibility(Stufe >= mStufenTeilStufe[i]);
		}
	}
	GleicheLackAb();
}

void ATDTurretBase::GleicheLackAb()
{
	// Lack kommt als Primitivdaten (0-2 Primaer, 3-5 Sekundaer, 6 Strom) an die Komponenten des Gebaeudes; spaeter erzeugte Teile kopieren ihn
	const UPrimitiveComponent* Vorbild = mYawMesh;
	if (!Vorbild)
	{
		return;
	}
	const TArray<float>& Daten = Vorbild->GetCustomPrimitiveData().Data;
	TArray<UStaticMeshComponent*> Alle;
	for (UStaticMeshComponent* K : mStufenTeile) { Alle.Add(K); }
	for (UStaticMeshComponent* K : mOriginalKomponenten) { Alle.Add(K); }
	for (UStaticMeshComponent* K : Alle)
	{
		if (K && K->GetCustomPrimitiveData().Data != Daten)
		{
			for (int32 i = 0; i < Daten.Num(); ++i)
			{
				K->SetCustomPrimitiveDataFloat(i, Daten[i]);
			}
		}
	}
}

void ATDTurretBase::Dismantle_Implementation()
{
	if (HasAuthority() && (mKills > 0 || GetLevel() > 1))
	{
		if (UTDEinsatzSubsystem* Einsatz = GetWorld()->GetSubsystem<UTDEinsatzSubsystem>())
		{
			Einsatz->MerkeTurmErbe(mTurmName, mKills, GetLevel());
		}
	}
	Super::Dismantle_Implementation();
}

void ATDTurretBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(mSpielTimer);
	GetWorldTimerManager().ClearTimer(mZielTimer);
	GetWorldTimerManager().ClearTimer(mFarbTimer);
	GetWorldTimerManager().ClearTimer(mDiagnoseTimer);
	GetWorldTimerManager().ClearTimer(mLackTimer);
	ATDDecoy::DestroyAll(mDecoys);
	if (mInfo)
	{
		mInfo->RemoveFromParent();
		mInfo = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void ATDTurretBase::SetzeErkennungsfarbe()
{
	if (UClass* CustomSwatch = LoadClass<UFGFactoryCustomizationDescriptor_Swatch>(nullptr, TurmSwatchPfad))
	{
		FFactoryCustomizationData Data = GetCustomizationData_Native();
		Data.SwatchDesc = CustomSwatch;
		Data.OverrideColorData = FFactoryCustomizationColorSlot(FLinearColor(0.22f, 0.f, 0.f), FLinearColor(0.005f, 0.005f, 0.005f));
		SetCustomizationData_Native(Data);
		mFarbeGesetzt = true;
	}
}

TSubclassOf<UFGItemDescriptor> ATDTurretBase::AktuelleMunition() const
{
	const TSubclassOf<UFGRecipe> Rezept = GetCurrentRecipe();
	if (Rezept)
	{
		const TArray<FItemAmount> Zutaten = UFGRecipe::GetIngredients(this, Rezept);
		if (Zutaten.Num() > 0)
		{
			return Zutaten[0].ItemClass;
		}
	}
	return nullptr;
}

FString ATDTurretBase::GetMunitionsName() const
{
	const TSubclassOf<UFGItemDescriptor> Munition = AktuelleMunition();
	return Munition ? UFGItemDescriptor::GetItemName(Munition).ToString() : TDT(TEXT("keine"), TEXT("none"));
}

int32 ATDTurretBase::GetAmmo() const
{
	const TSubclassOf<UFGItemDescriptor> Munition = AktuelleMunition();
	const UFGInventoryComponent* Inventar = GetInputInventory();
	return Inventar && Munition ? Inventar->GetNumItems(Munition) : 0;
}

FString ATDTurretBase::GetStromText() const
{
	if (!RunsOnPower() || !GetPowerInfo())
	{
		return TEXT("nicht noetig");
	}
	return HasPower() ? TEXT("ja") : TEXT("NEIN (kein Netz mit Generator)");
}

static bool TDSichtFrei(const ATDTurretBase* Turm, const FVector& Von, const FVector& Nach, const AActor* Ziel, FString& OutHindernis);

FString ATDTurretBase::KeinZielGrund() const
{
	const UTDWaveSubsystem* Waves = GetWorld()->GetSubsystem<UTDWaveSubsystem>();
	if (!Waves)
	{
		return FString();
	}
	const FVector Achse = mDreht && mHeadMesh ? mHeadMesh->GetComponentLocation() : GetMuzzleLocation();
	AFGCreature* Naechster = nullptr;
	float Best = TNumericLimits<float>::Max();
	for (AFGCreature* C : Waves->GetLivingWaveCreatures())
	{
		const float D = FVector::DistSquared(C->GetActorLocation(), Achse);
		if (D < Best)
		{
			Best = D;
			Naechster = C;
		}
	}
	if (!Naechster)
	{
		return FString();
	}
	const float Abstand = FMath::Sqrt(Best);
	FString Grund;
	if (Abstand > GetReichweite())
	{
		Grund = FString::Printf(TEXT("ausser Reichweite (%.0f m)"), GetReichweite() / 100.f);
	}
	else if (!ZielErlaubt(Naechster, Abstand))
	{
		Grund = TEXT("nicht erlaubt (z. B. Mindestabstand)");
	}
	else
	{
		FString Hindernis;
		if (!TDSichtFrei(this, Achse, Naechster->GetActorLocation(), Naechster, Hindernis))
		{
			Grund = FString::Printf(TEXT("Sicht verdeckt durch %s"), *Hindernis);
		}
		else
		{
			Grund = TEXT("Sicht frei - eigentlich Ziel");
		}
	}
	return FString::Printf(TEXT(" (naechster Gegner %s in %.0f m: %s)"), *Naechster->GetClass()->GetName(), Abstand / 100.f, *Grund);
}

FString ATDTurretBase::GetZustandText() const
{
	int32 Verbunden = 0;
	for (const UFGFactoryConnectionComponent* K : GetConnectionComponents())
	{
		Verbunden += K && K->IsConnected() ? 1 : 0;
	}
	FString Zustand;
	if (!GetCurrentRecipe())                Zustand = TEXT("kein Rezept gewaehlt");
	else if (!HatMunition())                Zustand = TEXT("keine Munition");
	else if (RunsOnPower() && !HasPower())  Zustand = TEXT("kein Strom");
	else if (IsProductionPaused())          Zustand = TEXT("Standby");
	else if (!mAktuellesZiel.IsValid())     Zustand = TEXT("bereit, kein Ziel") + KeinZielGrund();
	else                                    Zustand = TEXT("kaempft");
	return FString::Printf(TEXT("%s, Band verbunden %d, Munition %s x%d"), *Zustand, Verbunden, *GetMunitionsName(), GetAmmo());
}

bool ATDTurretBase::CanProduce_Implementation() const
{
	// Laeuft auf dem Fabrik-Thread: nur den vom Spiel-Thread gesetzten Zustand lesen
	return mBereit.load() && Super::CanProduce_Implementation();
}

float ATDTurretBase::FabrikTaktAnteil() const
{
	return mBilanz.Messzeit > 0.5f ? FMath::Clamp(mDiagFabrikDt / mBilanz.Messzeit, 0.f, 2.f) : 1.f;
}

int32 ATDTurretBase::MunitionStueck() const
{
	int32 Summe = 0;
	if (const UFGInventoryComponent* Eingang = GetInputInventory())
	{
		TArray<FInventoryStack> Stapel;
		Eingang->GetInventoryStacks(Stapel);
		for (const FInventoryStack& S : Stapel)
		{
			Summe += S.NumItems;
		}
	}
	return Summe;
}

void ATDTurretBase::Factory_Tick(float dt)
{
	mDiagFabrikDt += dt;
	++mDiagFabrikTicks;
	Super::Factory_Tick(dt);
}

void ATDTurretBase::Factory_TickProducing(float dt)
{
	mDiagProduktionDt += dt;
	Super::Factory_TickProducing(dt);
}

void ATDTurretBase::Factory_ProductionCycleCompleted(float overProductionRate)
{
	++mDiagZyklen;
	Super::Factory_ProductionCycleCompleted(overProductionRate);
	// Das Produkt "Bolzenschuss" gibt es nur, damit die Rezeptauswahl die Rezepte zeigt - gleich wieder wegwerfen
	if (UFGInventoryComponent* Ausgabe = GetOutputInventory())
	{
		Ausgabe->Empty();
	}
	++mOffeneZyklen;
}

FVector ATDTurretBase::GetMuzzleLocation() const
{
	const USceneComponent* Bezug = mDreht && mHeadMesh ? static_cast<const USceneComponent*>(mHeadMesh) : static_cast<const USceneComponent*>(mYawMesh);
	return Bezug ? Bezug->GetComponentTransform().TransformPosition(mMuendung) : GetActorLocation() + FVector(0.f, 0.f, 420.f);
}

bool ATDTurretBase::IstAusgerichtet(const AActor* Ziel) const
{
	if (!Ziel)
	{
		return false;
	}
	if (!mDreht || !mHeadMesh || UTDWaveSubsystem::bStressDrehenAus)
	{
		return true;
	}
	const FVector Zu = Ziel->GetActorLocation() - mHeadMesh->GetComponentLocation();
	const FVector Vorne = mHeadMesh->GetForwardVector();
	const float Toleranz = FMath::Cos(FMath::DegreesToRadians(mZielToleranz));
	if (FVector::DotProduct(Vorne, Zu.GetSafeNormal()) > Toleranz)
	{
		return true;
	}
	// 0.64.1 (Marius: Turm auf dem Felsen schoss nicht auf Hogs direkt darunter): liegt das Ziel ausserhalb des Neigungsbereichs
	// und steht die Kanzel am Anschlag, genuegt die Seitenrichtung. Der Schaden geht trotzdem auf das Ziel.
	const float Neigung = FMath::RadiansToDegrees(FMath::Atan2(Zu.Z, Zu.Size2D()));
	const float Kopf = mHeadMesh->GetRelativeRotation().Pitch;
	const bool bAmAnschlag = (Neigung < mNeigungMin && Kopf <= mNeigungMin + 1.f) || (Neigung > mNeigungMax && Kopf >= mNeigungMax - 1.f);
	return bAmAnschlag && FVector::DotProduct(Vorne.GetSafeNormal2D(), Zu.GetSafeNormal2D()) > Toleranz;
}

bool ATDTurretBase::BereitZumProduzieren(AFGCreature* Ziel) const
{
	return Ziel != nullptr && IstAusgerichtet(Ziel);
}

void ATDTurretBase::Zielen()
{
	TDLeistung::FUhr Uhr(TDLeistung::TurmZyklen);
	AFGCreature* Ziel = mAktuellesZiel.Get();
	// T2e: Stresstest schaltet den Schatten von Drehteil und Kopf ab und danach wieder an
	if (mYawMesh && mYawMesh->CastShadow == UTDWaveSubsystem::bStressSchattenAus)
	{
		mYawMesh->SetCastShadow(!UTDWaveSubsystem::bStressSchattenAus);
		if (mHeadMesh)
		{
			mHeadMesh->SetCastShadow(!UTDWaveSubsystem::bStressSchattenAus);
		}
	}
	// T2f: Distanzfeld-Beleuchtung von Drehteil und Kopf im Stresstest ab- und danach wieder einschalten
	if (mYawMesh && mYawMesh->bAffectDistanceFieldLighting == UTDWaveSubsystem::bStressDfAus)
	{
		for (UStaticMeshComponent* Teil : { mYawMesh.Get(), mHeadMesh.Get() })
		{
			if (Teil)
			{
				Teil->SetAffectDistanceFieldLighting(!UTDWaveSubsystem::bStressDfAus);
				Teil->SetAffectDynamicIndirectLighting(!UTDWaveSubsystem::bStressDfAus);
			}
		}
	}
	DreheZu(Ziel);
	if (!UTDWaveSubsystem::bStressEffekteAus)
	{
		Animieren(TurmZielIntervall, Ziel);
		// 0.10.0 (Marius 14.11.: Rolle sichtbar): Uebersteuern pulsiert orange am Turmkopf, Sammelbefehl zeigt einen Strahl zum Ziel
		mFaehigkeitPuls -= TurmZielIntervall;
		if (mFaehigkeitPuls <= 0.f)
		{
			mFaehigkeitPuls = 0.5f;
			if (UebersteuernRest() > 0.f)
			{
				ZeigeLeuchten(GetMuzzleLocation(), FLinearColor(1.f, 0.55f, 0.15f), 2.2f, 0.45f, 0.f, true, 30.f);
			}
			const AFGCreature* Befehl = UTDPionier::Sammelziel(this);
			if (Befehl && Befehl == Ziel)
			{
				ZeigeSpur(GetMuzzleLocation(), Befehl->GetActorLocation() + FVector(0.f, 0.f, 80.f), FLinearColor(1.f, 0.6f, 0.2f), 0.25f, 0.7f);
				ZeigeLeuchten(Befehl->GetActorLocation() + FVector(0.f, 0.f, 220.f), FLinearColor(1.f, 0.6f, 0.2f), 1.2f, 0.3f);
			}
		}
		TickeEffekte(TurmZielIntervall);
	}
}

void ATDTurretBase::DreheZu(const AFGCreature* Ziel)
{
	// T2f: Drehtakt - nur N-mal je Sekunde drehen, dafuer mit groesseren Schritten
	mDrehZeit += TurmZielIntervall;
	const bool bDrehtakt = UTDWaveSubsystem::StressDrehtakt <= 0.f || mDrehZeit >= 1.f / UTDWaveSubsystem::StressDrehtakt - KINDA_SMALL_NUMBER;
	if (Ziel && mDreht && mYawMesh && mHeadMesh && !UTDWaveSubsystem::bStressDrehenAus && bDrehtakt)
	{
		const float MaxSchritt = mTurnSpeed * FMath::Min(mDrehZeit, 0.5f);
		mDrehZeit = 0.f;
		const FVector Lokal = GetActorTransform().InverseTransformPosition(Ziel->GetActorLocation());
		FRotator Gier = mYawMesh->GetRelativeRotation();
		Gier.Yaw = FMath::FixedTurn(Gier.Yaw, FMath::RadiansToDegrees(FMath::Atan2(Lokal.Y, Lokal.X)), MaxSchritt);
		mYawMesh->SetRelativeRotation(Gier);
		const FVector ImDrehteil = mYawMesh->GetComponentTransform().InverseTransformPosition(Ziel->GetActorLocation()) - mNeigeachse;
		const float SollNeigung = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(ImDrehteil.Z, FVector2D(ImDrehteil.X, ImDrehteil.Y).Size())), mNeigungMin, mNeigungMax);
		FRotator Neigung = mHeadMesh->GetRelativeRotation();
		Neigung.Pitch = FMath::FixedTurn(Neigung.Pitch, SollNeigung, MaxSchritt);
		mHeadMesh->SetRelativeRotation(Neigung);
	}
	else if (!Ziel)
	{
		mDrehZeit = 0.f;
	}
}

// ---- 0.14 (E4) Koop: Stand des Turms fuer Mitspieler ----

void ATDTurretBase::FuelleNetz(FTDNetzTurm& N, float ServerZeit) const
{
	const float Jetzt = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	N.Turm = const_cast<ATDTurretBase*>(this);
	N.Ziel = mAktuellesZiel.Get();
	N.Level = static_cast<uint8>(GetLevel());
	N.ZielModus = static_cast<uint8>(FMath::Clamp(mZielModus, 0, 255));
	N.Lampe = static_cast<int8>(mLampenZustand);
	// ganze Lebenspunkte reichen fuer die Anzeige (sonst aendert sich der Wert bei jeder Heilung in der letzten Stelle)
	N.LP = FMath::RoundToFloat(mHealth);
	N.Kills = mKills;
	N.Schuesse = mSchuesse;
	N.Familie = mZielFamilie;
	N.LetzteWelle = mLetzteWelle;   // 02.12.2026: Messung der letzten Welle fuer das Turmfenster des Mitspielers
	N.LetzteMenge = mLetzteMenge;
	N.LetzteHungrig = mLetzteHungrig;
	N.LetzteSekunden = mLetzteSekunden;
	N.LetzteFluessig = mLetzteFluessig;
	N.Turmtakt = mTurmtakt;   // 06.12. (K7)
	// Uebersteuern als Serverzeit: die Weltzeit zaehlt auf jedem Rechner anders
	N.UeberBis = mUebersteuernBis > Jetzt ? FMath::RoundToFloat(ServerZeit + (mUebersteuernBis - Jetzt)) : -1.f;
	N.UeberPauseBis = mUebersteuernPauseBis > Jetzt ? FMath::RoundToFloat(ServerZeit + (mUebersteuernPauseBis - Jetzt)) : -1.f;
}

void ATDTurretBase::UebernimmNetz(const FTDNetzTurm& N, float ServerZeit)
{
	if (HasAuthority())
	{
		return;
	}
	const float Jetzt = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	mLevel = N.Level;
	mZielModus = N.ZielModus;
	mZielFamilie = N.Familie;
	mLetzteWelle = N.LetzteWelle;   // 02.12.2026
	mLetzteMenge = N.LetzteMenge;
	mLetzteHungrig = N.LetzteHungrig;
	mLetzteSekunden = N.LetzteSekunden;
	mLetzteFluessig = N.LetzteFluessig;
	mTurmtakt = N.Turmtakt;   // 06.12. (K7)
	mHealth = N.LP;
	mKills = N.Kills;
	mAktuellesZiel = N.Ziel;
	mNetzLampe = N.Lampe;
	mUebersteuernBis = N.UeberBis >= 0.f ? Jetzt + (N.UeberBis - ServerZeit) : -1.f;
	mUebersteuernPauseBis = N.UeberPauseBis >= 0.f ? Jetzt + (N.UeberPauseBis - ServerZeit) : -1.f;
	// neue Schuesse seit dem letzten Stand: der Takt zeigt dafuer eine Leuchtspur (nicht beim ersten Stand nach dem Beitritt)
	if (mNetzSchuesseBekannt && N.Schuesse > mSchuesse)
	{
		mNetzSchuesseOffen += N.Schuesse - mSchuesse;
	}
	mSchuesse = N.Schuesse;
	mNetzSchuesseBekannt = true;
}

void ATDTurretBase::ZielenBeimMitspieler()
{
	AFGCreature* Ziel = mAktuellesZiel.Get();
	DreheZu(Ziel);
	ZeigeStufenTeile();
	SetzeLampe(mNetzLampe);
	if (UTDWaveSubsystem::bStressEffekteAus)
	{
		mNetzSchuesseOffen = 0;
		return;
	}
	// Schuss: eine Leuchtspur in der Farbe der Schadensart von der Muendung zum Ziel. Die turmeigenen Effekte (Flammenkegel,
	// Blitze, Wurfbahn, Laufdrehung) haengen an der Schusslogik des Servers und fehlen beim Mitspieler noch.
	if (mNetzSchuesseOffen > 0)
	{
		mNetzSchuesseOffen = 0;
		if (Ziel && Ziel->IsAliveAndWell())
		{
			FLinearColor Farbe(1.f, 0.85f, 0.55f);
			float Dicke = 0.3f;
			switch (mSchadensart)
			{
			case ETDSchadensart::Feuer:     Farbe = FLinearColor(1.f, 0.4f, 0.05f); Dicke = 0.8f; break;
			case ETDSchadensart::Strom:     Farbe = FLinearColor(0.4f, 0.65f, 1.f); Dicke = 1.f; break;
			case ETDSchadensart::Explosion: Farbe = FLinearColor(1.f, 0.55f, 0.15f); Dicke = 0.5f; break;
			case ETDSchadensart::Gift:      Farbe = FLinearColor(0.45f, 1.f, 0.3f); Dicke = 0.5f; break;
			case ETDSchadensart::Kugel:     Farbe = FLinearColor(1.f, 0.9f, 0.4f); Dicke = 0.22f; break;
			default: break;
			}
			const FVector Muendung = GetMuzzleLocation();
			ZeigeSpur(Muendung, Ziel->GetActorLocation() + FVector(0.f, 0.f, 60.f), Farbe, 0.07f, Dicke);
			ZeigeLeuchten(Muendung, Farbe, 0.8f, 0.08f);
		}
	}
	mFaehigkeitPuls -= TurmZielIntervall;
	if (mFaehigkeitPuls <= 0.f)
	{
		mFaehigkeitPuls = 0.5f;
		if (UebersteuernRest() > 0.f)
		{
			ZeigeLeuchten(GetMuzzleLocation(), FLinearColor(1.f, 0.55f, 0.15f), 2.2f, 0.45f, 0.f, true, 30.f);
		}
	}
	TickeEffekte(TurmZielIntervall);
}

void ATDTurretBase::ZeigeFaehigkeit(int32 Art, const FVector& Von)
{
	if (UTDWaveSubsystem::bStressEffekteAus)
	{
		return;
	}
	if (Art == 0)
	{
		// Feldreparatur: gruener Strahl vom Spieler zum Turm, Leuchten am Sockel
		ZeigeSpur(Von + FVector(0.f, 0.f, 120.f), GetActorLocation() + FVector(0.f, 0.f, 200.f), FLinearColor(0.35f, 1.f, 0.45f), 0.35f, 0.6f);
		ZeigeLeuchten(GetActorLocation() + FVector(0.f, 0.f, 200.f), FLinearColor(0.35f, 1.f, 0.45f), 1.6f, 0.35f);
	}
	else
	{
		// Bollwerk: kurzes helles Aufblitzen um den Turm
		ZeigeLeuchten(GetActorLocation() + FVector(0.f, 0.f, 250.f), FLinearColor(0.75f, 0.9f, 1.f), 5.f, 0.6f, 0.f, true, 40.f);
	}
}

// 06.12. (K8, Z6): Turm auf einem Kartenplatz (Block 5 m ueber dem Weg)? Dort keine Koeder: Gegner greifen nur Bauten an, die den Weg
// versperren (Konzept-Karten-Modus 6), und ein Koeder oben auf dem Block lockte Stinger mit dem Sprungangriff aus dem Weg auf die Bloecke
// (Karten-Wellen Lauf 3: Stinger in Serpentine W45 in der Blockzelle (3,2), Gabelung W45 auf Blockhoehe neben (17,4)).
static bool TDTurmAufKartenplatz(const AActor* Turm)
{
	for (TActorIterator<ATDDefenseCore> It(Turm->GetWorld()); It; ++It)
	{
		FIntPoint Z;
		if (It->IstKartenKern() && TDKartenPlaetze::Zelle(*It, Turm->GetActorLocation(), Z) && TDKartenPlaetze::Art(*It, Z) == TEXT('T'))
		{
			return true;
		}
	}
	return false;
}

void ATDTurretBase::DiagnoseUmgebung()
{
	// Spielstand: der Kartenkern kann nach dem Turm geladen sein - hier (8 s nach BeginPlay) noch einmal pruefen
	if (mDecoys.Num() > 0 && TDTurmAufKartenplatz(this))
	{
		UE_LOG(LogFicsitTD, Log, TEXT("%s: steht auf einem Kartenplatz - %d Koeder entfernt (Gegner bleiben auf dem Weg)"), *GetName(), mDecoys.Num());
		ATDDecoy::DestroyAll(mDecoys);
	}
	const float Radius = 600.f;
	const FTransform Turm = GetActorTransform();
	int32 Anzahl = 0;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* A = *It;
		if (A == this)
		{
			continue;
		}
		TInlineComponentArray<UPrimitiveComponent*> Teile(A);
		for (const UPrimitiveComponent* P : Teile)
		{
			if (!P->IsRegistered() || !P->IsVisible() || P->bHiddenInGame)
			{
				continue;
			}
			const UStaticMeshComponent* SM = Cast<UStaticMeshComponent>(P);
			const FString Modell = SM && SM->GetStaticMesh() ? SM->GetStaticMesh()->GetName() : TEXT("-");
			if (Modell.StartsWith(TEXT("SM_DryGrass")) || Modell.StartsWith(TEXT("SM_CoverGround")) || Modell.StartsWith(TEXT("SM_Roots")))
			{
				continue;   // Bewuchs
			}
			if (const UInstancedStaticMeshComponent* ISM = Cast<UInstancedStaticMeshComponent>(P))
			{
				for (int32 i = 0; i < ISM->GetInstanceCount(); ++i)
				{
					FTransform T;
					if (ISM->GetInstanceTransform(i, T, true) && FVector::Dist(T.GetLocation(), Turm.GetLocation()) < Radius)
					{
						UE_LOG(LogFicsitTD, Log, TEXT("Umfeld %s: Instanz %s #%d (%s) lokal %s Drehung %s Skala %s"), *GetName(), *Modell, i, *A->GetClass()->GetName(),
							*Turm.InverseTransformPosition(T.GetLocation()).ToCompactString(), *Turm.InverseTransformRotation(T.GetRotation()).Rotator().ToCompactString(),
							*T.GetScale3D().ToCompactString());
						++Anzahl;
					}
				}
			}
			else if (FVector::Dist(P->Bounds.Origin, Turm.GetLocation()) < Radius + P->Bounds.SphereRadius && P->Bounds.SphereRadius < 2000.f)
			{
				UE_LOG(LogFicsitTD, Log, TEXT("Umfeld %s: %s.%s (%s) %s lokal %s Halbmass %s"), *GetName(), *A->GetClass()->GetName(), *P->GetName(),
					*P->GetClass()->GetName(), *Modell, *Turm.InverseTransformPosition(P->Bounds.Origin).ToCompactString(), *P->Bounds.BoxExtent.ToCompactString());
				++Anzahl;
			}
		}
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Umfeld %s: %d sichtbare Teile im Umkreis von 6 m"), *GetName(), Anzahl);
}

void ATDTurretBase::AktualisiereLampe()
{
	// 0 aus (Standby), 1 rot (kein Strom), 2 gelb (kein Rezept/keine Munition), 3 gruen (bereit), 4 hellgruen (kaempft)
	int32 Zustand;
	if (IsProductionPaused())                         Zustand = 0;
	else if (RunsOnPower() && !HasPower())            Zustand = 1;
	else if (!GetCurrentRecipe() || !HatMunition())   Zustand = 2;
	else                                              Zustand = mAktuellesZiel.IsValid() ? 4 : 3;
	SetzeLampe(Zustand);
}

void ATDTurretBase::SetzeLampe(int32 Zustand)
{
	if (Zustand == mLampenZustand || !mLampenMaterial || Zustand < 0 || Zustand > 4)
	{
		return;
	}
	mLampenZustand = Zustand;
	static const FLinearColor Farben[] = { FLinearColor(0.02f, 0.02f, 0.02f), FLinearColor(1.f, 0.03f, 0.01f),
		FLinearColor(1.f, 0.55f, 0.02f), FLinearColor(0.1f, 1.f, 0.1f), FLinearColor(0.4f, 1.f, 0.4f) };
	static const float Leuchtkraft[] = { 0.f, 20.f, 20.f, 15.f, 40.f };
	mLampenMaterial->SetVectorParameterValue(TEXT("Farbe"), Farben[Zustand]);
	mLampenMaterial->SetScalarParameterValue(TEXT("Leuchtkraft"), Leuchtkraft[Zustand]);
}

void ATDTurretBase::Spielschritt()
{
	TDLeistung::FUhr Uhr(TDLeistung::TurmZyklen);
	// 0.9.6 (Gesamtreview 12.11., C): Takt-Bonus hier auf dem Spiel-Thread lesen (folgt auch /td balance neu)
	mTaktBonusCache.store(TaktBonus());
	mTurmtaktStromCache.store(TurmtaktFaktor(TurmtaktStufe(), true));   // 06.12. (K7)
	// 17.11. (P10): Ladung je Item fuer den Fabrik-Thread vorbereiten
	mZyklusFaktorCache.store(FMath::Max(0.01f, ZyklusFaktor()));
	mAktionenCache = FMath::Max(1, AktionenJeZyklus());
	ZeigeStufenTeile();
	// 16.11. (Marius: Singularitaetswerfer strahlt): das Munitionslager der Tuerme ist abgeschirmt - radioaktive Munition (Ficsonium,
	// Uran) strahlt nur beim Transport. Das Inventar meldet sich bei jeder Aenderung neu als Strahlungsquelle, deshalb je Sekunde entfernen.
	mAbschirmUhr += TurmSchrittIntervall;
	if (mAbschirmUhr >= 1.f && TDBalance::Wert(TEXT("Tuerme.Abgeschirmt"), 1.f) > 0.f)
	{
		mAbschirmUhr = 0.f;
		if (AFGRadioactivitySubsystem* Strahlung = AFGRadioactivitySubsystem::Get(GetWorld()))
		{
			for (UFGInventoryComponent* Lager : { GetInputInventory(), GetOutputInventory() })
			{
				if (Lager)
				{
					Strahlung->RemoveEmitters(Lager);
				}
			}
			Strahlung->RemoveEmitters(this);
		}
	}
	// Forschung Munitionspuffer: Eingang fasst die doppelte Stapelgroesse (einmal je Munitionssorte setzen)
	if (UFGInventoryComponent* Eingang = GetInputInventory())
	{
		const TSubclassOf<UFGRecipe> Rezept = GetCurrentRecipe();
		const TArray<FItemAmount> Zutaten = Rezept ? UFGRecipe::GetIngredients(this, Rezept) : TArray<FItemAmount>();
		UClass* Sorte = Zutaten.Num() > 0 ? Zutaten[0].ItemClass.Get() : nullptr;
		if (Sorte && mPufferFuer.Get() != Sorte && Eingang->GetSizeLinear() > 0 && UFGItemDescriptor::GetForm(Sorte) == EResourceForm::RF_SOLID
			&& TDForschung::Hat(this, TEXT("Munitionspuffer")))
		{
			mPufferFuer = Sorte;
			const int32 Groesse = UFGItemDescriptor::GetStackSize(Sorte) * FMath::Max(1, TDBalance::Ganz(TEXT("Forschung.Munitionspuffer.Faktor"), 2));
			Eingang->AddArbitrarySlotSize(0, Groesse);
			UE_LOG(LogFicsitTD, Log, TEXT("%s: Munitionspuffer %d %s"), *GetName(), Groesse, *UFGItemDescriptor::GetItemName(Sorte).ToString());
		}
	}
	const FVector Achse = mDreht && mHeadMesh ? mHeadMesh->GetComponentLocation() : GetMuzzleLocation();
	AFGCreature* Ziel = IsTDIntact() && GetCurrentRecipe() && !UTDWaveSubsystem::bStressTuermeAus ? SucheZiel(Achse) : nullptr;
	mAktuellesZiel = Ziel;
	mBereit.store(BereitZumProduzieren(Ziel));
	// Messwerte je Welle (Recherche 3.8): Uptime, Munitionsmangel, Stromausfall
	mBilanz.Messzeit += TurmSchrittIntervall;
	const bool bMunition = HatMunition();
	mBilanz.ZeitMitZiel += Ziel ? TurmSchrittIntervall : 0.f;
	mBilanz.ZeitOhneMunition += bMunition ? 0.f : TurmSchrittIntervall;
	mBilanz.ZeitHungrig += Ziel && !bMunition ? TurmSchrittIntervall : 0.f;
	mBilanz.ZeitOhneStrom += GetPowerInfo() && !HasPower() ? TurmSchrittIntervall : 0.f;
	mBilanz.ZeitNichtAusgerichtet += Ziel && !mBereit.load() ? TurmSchrittIntervall : 0.f;
	mBilanz.ZeitBereitOhneProduktion += mBereit.load() && bMunition && !IsProducing() ? TurmSchrittIntervall : 0.f;
	if (mBilanz.LetztesBild != GFrameCounter)
	{
		mBilanz.LetztesBild = GFrameCounter;
		++mBilanz.Bilder;
	}
	AktualisiereLampe();

	// Abgeschlossene Produktionszyklen umsetzen (Zutat wurde dafuer bereits verbraucht). 17.11. (P10): ein Zyklus = eine Ladung
	// mit mAktionenCache Aktionen - fertige Zyklen geben den Rest frei, der laufende Zyklus anteilig nach Fortschritt
	const int32 Aktionen = FMath::Max(1, mAktionenCache);
	int32 Offen = mOffeneZyklen.exchange(0);
	while (Offen-- > 0)
	{
		for (int32 k = mAktionenFreigegeben; k < Aktionen; ++k)
		{
			mBilanz.Fehlschuesse += Ziel ? 0 : 1;
			Feuern(Ziel);
		}
		mAktionenFreigegeben = 0;
	}
	if (Aktionen > 1)
	{
		const int32 Faellig = FMath::Clamp(FMath::FloorToInt(GetProductionProgress() * Aktionen), 0, Aktionen - 1);
		while (mAktionenFreigegeben < Faellig)
		{
			mBilanz.Fehlschuesse += Ziel ? 0 : 1;
			Feuern(Ziel);
			++mAktionenFreigegeben;
		}
	}
}

void ATDTurretBase::SammleFeinde(TArray<AFGCreature*>& OutFeinde) const
{
	if (const UTDWaveSubsystem* Waves = GetWorld()->GetSubsystem<UTDWaveSubsystem>())
	{
		OutFeinde.Append(Waves->GetLivingWaveCreatures());
	}
	// Auch wilde Kreaturen, die angreifen koennen (alle nicht-passiven AFGCreature)
	const FVector Mitte = GetActorLocation();
	const float Reichweite = FMath::Square(GetReichweite() + 1000.f);
	for (TActorIterator<AFGCreature> It(GetWorld()); It; ++It)
	{
		if (!It->IsPassiveCreature() && It->IsAliveAndWell() && FVector::DistSquared(It->GetActorLocation(), Mitte) < Reichweite)
		{
			OutFeinde.AddUnique(*It);
		}
	}
}

const TCHAR* ATDTurretBase::ZielModusName(int32 Modus)
{
	// 0.85: Rueckgabe bleibt const TCHAR*, daher beide Literale direkt statt TDT
	const bool bEn = TDSprache::Englisch();
	switch (Modus)
	{
	case 1:  return bEn ? TEXT("Closest to Core") : TEXT("Nächster zum Kern");
	case 2:  return bEn ? TEXT("Lowest HP") : TEXT("Wenigste LP");
	case 3:  return bEn ? TEXT("Highest HP") : TEXT("Meiste LP");
	case 4:  return bEn ? TEXT("Elite and Boss first") : TEXT("Elite und Boss zuerst");
	case 5:  return bEn ? TEXT("Marked first") : TEXT("Markierte zuerst");
	default: return bEn ? TEXT("Closest to turret") : TEXT("Nächster zum Turm");
	}
}

const TArray<FString>& ATDTurretBase::ZielFamilien()
{
	// 25.11.: "Krabbe" raus - Luftgegner sind Voegel und Mantas, Bodentuerme zielen nie auf sie
	static const TArray<FString> Liste = { TEXT(""), TEXT("Hog"), TEXT("Stinger"), TEXT("Spucker") };
	return Liste;
}

FString ATDTurretBase::FamilienName(const FString& Familie)
{
	if (Familie.IsEmpty()) return TDT(TEXT("Alle gleich"), TEXT("All equal"));
	if (Familie == TEXT("Hog")) return TEXT("Hogs");
	if (Familie == TEXT("Krabbe")) return TDT(TEXT("Krabben"), TEXT("Flying Crabs"));
	if (Familie == TEXT("Spucker")) return TDT(TEXT("Spucker"), TEXT("Spitters"));
	if (Familie == TEXT("Stinger")) return TDT(TEXT("Stinger"), TEXT("Stingers"));
	return Familie;
}

FString ATDTurretBase::FamilieVon(const AActor* Ziel)
{
	const FString Name = Ziel ? Ziel->GetClass()->GetName() : FString();
	if (Name.Contains(TEXT("Spitter"))) return TEXT("Spucker");
	if (Name.Contains(TEXT("Stinger"))) return TEXT("Stinger");
	if (Name.Contains(TEXT("Crab"))) return TEXT("Krabbe");
	if (Name.Contains(TEXT("Hog")) || Name.Contains(TEXT("Johnny"))) return TEXT("Hog");
	return FString();
}

void ATDTurretBase::SetzeZielwahl(int32 Modus, const FString& Familie)
{
	TD_NUR_SERVER()
	mZielModus = FMath::Clamp(Modus, 0, ZielModusAnzahl - 1);
	mZielFamilie = Familie;
	UE_LOG(LogFicsitTD, Log, TEXT("Zielwahl %s: %s, bevorzugt %s"), *GetName(), ZielModusName(mZielModus), *FamilienName(mZielFamilie));
}

AFGCreature* ATDTurretBase::SucheZiel(const FVector& Achse) const
{
	// Zielwahl (Marius 03.11.2026): Kandidaten in Reichweite bewerten, dann in dieser Reihenfolge die Sicht pruefen
	const float MaxDist = FMath::Square(GetReichweite());
	TArray<AFGCreature*> Feinde;
	SammleFeinde(Feinde);
	const UTDEinsatzSubsystem* Einsatz = GetWorld()->GetSubsystem<UTDEinsatzSubsystem>();
	const AActor* Kern = Einsatz ? Einsatz->GetKern() : nullptr;
	// 0.9.8 Kommandant 4 Sammelbefehl: Tuerme nahe beim Spieler schiessen 5 s auf sein Ziel, wenn es in Reichweite und Sicht ist
	if (AFGCreature* Befehl = UTDPionier::Sammelziel(this))
	{
		const float D = FVector::Dist(Befehl->GetActorLocation(), Achse);
		if (D * D < MaxDist && ZielErlaubt(Befehl, D) && FreieSicht(Achse, Befehl))
		{
			return Befehl;
		}
	}
	TArray<TPair<double, AFGCreature*>> Kandidaten;
	for (AFGCreature* Creature : Feinde)
	{
		const float Dist = FVector::DistSquared(Creature->GetActorLocation(), Achse);
		if (Dist >= MaxDist || !ZielErlaubt(Creature, FMath::Sqrt(Dist)))
		{
			continue;
		}
		const UFGHealthComponent* Leben = Creature->GetHealthComponent();
		const double LP = Leben ? Leben->GetCurrentHealth() : 0.0;
		double Wert = Dist;
		switch (mZielModus)
		{
		case 1: Wert = Kern ? FVector::DistSquared(Creature->GetActorLocation(), Kern->GetActorLocation()) : Dist; break;
		case 2: Wert = LP * 1.0e8 + Dist; break;
		case 3: Wert = -LP * 1.0e8 + Dist; break;
		// 0.9.7 P2: markierte Gegner kommen bei "Elite und Boss zuerst" direkt nach dem Boss, bei "Markierte zuerst" vor allen
		case 4: Wert = (Creature->Tags.Contains(TEXT("FicsitTDBoss")) ? 0.0 : UTDPionier::IstMarkiert(Creature) ? 0.5e12 : Creature->Tags.Contains(TEXT("FicsitTDElite")) ? 1.0e12 : 2.0e12) + Dist; break;
		case 5: Wert = (UTDPionier::IstMarkiert(Creature) ? 0.0 : 1.0e12) + Dist; break;
		default: break;
		}
		if (!mZielFamilie.IsEmpty() && FamilieVon(Creature) != mZielFamilie)
		{
			Wert += 1.0e18;   // bevorzugte Familie immer zuerst, die anderen nur ohne sie
		}
		Kandidaten.Emplace(Wert, Creature);
	}
	Kandidaten.Sort([](const TPair<double, AFGCreature*>& A, const TPair<double, AFGCreature*>& B) { return A.Key < B.Key; });
	// Sichtpruefung ist ein Linientest: hoechstens 12 Kandidaten
	for (int32 i = 0; i < Kandidaten.Num() && i < 12; ++i)
	{
		if (FreieSicht(Achse, Kandidaten[i].Value))
		{
			return Kandidaten[i].Value;
		}
	}
	return nullptr;
}

/** 0.77 (Bewertung 05.11., Beobachtung T2: "Sicht verdeckt durch AbstractInstanceManager"): Lightweight-Bauteile (Fundamente,
 *  Rampen, Treppen, Traeger) liegen alle in einem Actor. Nur Mauern sollen die Sicht nehmen; der Rest wird uebergangen.
 *  Liefert true, wenn das Hindernis zaehlt; OutName = Name fuer Meldungen */
static bool TDHindernisZaehlt(const FHitResult& Hit, FString& OutName)
{
	const AActor* Getroffen = Hit.GetActor();
	OutName = Getroffen ? Getroffen->GetClass()->GetName() : FString(TEXT("Landschaft"));
	if (Getroffen && OutName.Contains(TEXT("AbstractInstanceManager")))
	{
		const UStaticMeshComponent* Teil = Cast<UStaticMeshComponent>(Hit.GetComponent());
		const FString Modell = Teil && Teil->GetStaticMesh() ? Teil->GetStaticMesh()->GetName() : FString();
		OutName = Modell.IsEmpty() ? OutName : Modell;
		return Modell.Contains(TEXT("Wall"));
	}
	return true;
}

static bool TDSichtFrei(const ATDTurretBase* Turm, const FVector& Von, const FVector& Nach, const AActor* Ziel, FString& OutHindernis)
{
	FCollisionQueryParams Query(TEXT("FicsitTDTurmSicht"), false, Turm);
	// Bis zu 8 Durchlaeufe: Hindernisse, die nicht zaehlen, werden uebergangen und die Linie weiter verfolgt
	for (int32 Versuch = 0; Versuch < 8; ++Versuch)
	{
		FHitResult Hit;
		if (!Turm->GetWorld()->LineTraceSingleByChannel(Hit, Von, Nach, ECC_Visibility, Query))
		{
			return true;
		}
		const AActor* Getroffen = Hit.GetActor();
		// Eigene Verteidigung (Mauern, Tuerme, Koeder) blockiert nicht
		if ((Ziel && Getroffen == Ziel) || Cast<ITDDamageable>(Getroffen) || Cast<ATDDecoy>(Getroffen))
		{
			return true;
		}
		// Test 0.27.1: andere Kreaturen (auch tote) und Logistik verdeckten das Ziel - der Turm hatte dann gar keins
		// 20.12.2026 (Nobelisk-Messlauf 19.12., W1 1914 s): liegende Beute (AFGItemPickup, Drops aus TDLaufProtokoll) nahm
		// die Sicht auf einen Hog 14 m vor dem Kern ("Sicht verdeckt durch BP_ItemPickup_Spawnable_C"), die Welle hing
		if (Getroffen && (Getroffen->IsA<AFGCreature>() || Getroffen->IsA<AFGItemPickup>() || UTDEinsatzSubsystem::IstLogistik(Getroffen->GetClass())))
		{
			Query.AddIgnoredActor(Getroffen);
			continue;
		}
		if (!TDHindernisZaehlt(Hit, OutHindernis))
		{
			if (Hit.GetComponent())
			{
				Query.AddIgnoredComponent(Hit.GetComponent());
			}
			continue;
		}
		return false;
	}
	return true;
}

bool ATDTurretBase::FreieSicht(const FVector& Von, const AActor* Ziel) const
{
	FString Hindernis;
	return Ziel && TDSichtFrei(this, Von, Ziel->GetActorLocation(), Ziel, Hindernis);
}

bool ATDTurretBase::FreieSichtZuPunkt(const FVector& Nach, FString& OutHindernis) const
{
	const FVector Von = mDreht && mHeadMesh ? mHeadMesh->GetComponentLocation() : GetMuzzleLocation();
	return TDSichtFrei(this, Von, Nach, nullptr, OutHindernis);
}

const TCHAR* ATDTurretBase::SchadensartName(ETDSchadensart Art)
{
	switch (Art)
	{
	case ETDSchadensart::Kugel:     return TEXT("Kugel");
	case ETDSchadensart::Feuer:     return TEXT("Feuer");
	case ETDSchadensart::Strom:     return TEXT("Strom");
	case ETDSchadensart::Explosion: return TEXT("Explosion");
	case ETDSchadensart::Gift:      return TEXT("Gift");
	default:                        return TEXT("Durchschlag");
	}
}

float ATDTurretBase::Resistenz(ETDSchadensart Art, const AFGCreature* Ziel)
{
	if (!Ziel)
	{
		return 1.f;
	}
	// Faktor je Gegnerfamilie und Schadensart aus der Balance-Datei (Resistenzen.<Familie>.<Art>)
	const FString Name = Ziel->GetClass()->GetName();
	const TCHAR* Familie = nullptr;
	if (Name.Contains(TEXT("Aquatic")))                                   Familie = TEXT("WasserSpitter");
	else if (Name.Contains(TEXT("Desert")))                               Familie = TEXT("WuestenSpitter");
	else if (Name.Contains(TEXT("Spitter")))                              Familie = TEXT("Spitter");
	else if (Name.Contains(TEXT("Stinger")))                              Familie = TEXT("Stinger");
	else if (Name.Contains(TEXT("Crab")))                                 Familie = TEXT("Krabbe");
	else if (Name.Contains(TEXT("Hog")) || Name.Contains(TEXT("Johnny"))) Familie = TEXT("Hog");
	return Familie ? TDBalance::Wert(FString::Printf(TEXT("Resistenzen.%s.%s"), Familie, SchadensartName(Art)), 1.f) : 1.f;
}

FString ATDTurretBase::BilanzText(float Sekunden) const
{
	TArray<FString> Arten;
	for (const TPair<FString, FVector>& Je : mBilanz.JeGegner)
	{
		Arten.Add(FString::Printf(TEXT("%s %.0f (x%.2f, %.0f Treffer)"), *Je.Key, Je.Value.Y, Je.Value.X > 0.f ? Je.Value.Y / Je.Value.X : 1.f, Je.Value.Z));
	}
	const float Mess = FMath::Max(mBilanz.Messzeit, 0.1f);
	return FString::Printf(TEXT("%s [%s] Level %d, Munition %s: %d Schuss, %d Treffer, %.0f Schaden, %.1f Schaden/s ueber %.0f s, %d Abschuesse gesamt; je Gegner: %s; ")
		TEXT("Nenn %.0f DPS, Uptime %.0f %%, Overkill %.0f %%, Nebenziele %d, ohne Munition %.0f s (davon mit Ziel %.0f s), ohne Strom %.0f s, ")
		TEXT("nicht ausgerichtet %.1f s, bereit ohne Produktion %.1f s, Fehlschuesse %d, %d Bilder (%.0f ms Spielzeit je Bild), ")
		TEXT("Fabrik-Takt %.1f s in %d Takten, Produktion %.1f s, %d Zyklen, Zykluszeit %.2f s"),
		*mTurmName, *GetName(), GetLevel(), *GetMunitionsName(), mBilanz.Schuesse + mSchuesse, mBilanz.Treffer, mBilanz.Schaden,
		Sekunden > 0.f ? mBilanz.Schaden / Sekunden : 0.f, Sekunden, mKills, Arten.Num() ? *FString::Join(Arten, TEXT(", ")) : TEXT("-"),
		NennDPS(), 100.f * mBilanz.ZeitMitZiel / Mess, mBilanz.Schaden > 0.f ? 100.f * mBilanz.Overkill / mBilanz.Schaden : 0.f, mBilanz.Nebentreffer,
		mBilanz.ZeitOhneMunition, mBilanz.ZeitHungrig, mBilanz.ZeitOhneStrom, mBilanz.ZeitNichtAusgerichtet, mBilanz.ZeitBereitOhneProduktion,
		mBilanz.Fehlschuesse, mBilanz.Bilder, mBilanz.Bilder > 0 ? 1000.f * mBilanz.Messzeit / mBilanz.Bilder : 0.f,
		mDiagFabrikDt, mDiagFabrikTicks, mDiagProduktionDt, mDiagZyklen, GetCurrentRecipe() ? GetProductionCycleTime() : 0.f);
}

void ATDTurretBase::Treffer(AFGCreature* Ziel, float Schaden, const FVector& Richtung, float Betaeubung, float Verzoegerung)
{
	TrefferArt(Ziel, Schaden, Richtung, Betaeubung, Verzoegerung, mSchadensart);
}

/** 0.78.6 Ursachensuche Zombie: was macht die Schadensanpassung des Spiels aus einem Treffer? (AdjustDamage ist geschuetzt;
 *  Zugriff ueber einen Zeiger auf das Mitglied, benannt ueber eine abgeleitete Klasse - erlaubt, ohne Objekt dieser Klasse) */
struct FTDGesundheitZugang : public UFGHealthComponent
{
	static float Angepasst(UFGHealthComponent* H, AActor* Ziel, float Menge, const UDamageType* Art, AActor* Verursacher)
	{
		float (UFGHealthComponent::*Anpassen)(AActor*, float, const UDamageType*, AController*, AActor*) = &FTDGesundheitZugang::AdjustDamage;
		return (H->*Anpassen)(Ziel, Menge, Art, nullptr, Verursacher);
	}
};

// ---------------- Turmkombinationen (0.84, Konzept-Spezialisierung-und-Vielfalt Abschnitt F, Modus "Kombo.Aktiv") ----------------
// Marius 08.11.: Kombinationen muessen logisch in die Spielwelt passen, im MAM und in der Optik erkennbar und im Spiel sichtbar sein.
//   Verpuffung:    Flamme entzuendet eine Gaswolke (Gas-Nobelisk + Flammenwerfer)    -> ATDNobeliskLauncher::EntzuendeWolke
//   Blitzableiter: Tesla springt auf Gegner mit steckendem Bolzen (Teslaspule)        -> ATDTeslaCoil::Feuern
//   Hitzeriss:     brennender Panzer laesst Durchschlag durch (Flammenwerfer + Durchschlagbolzen) -> hier, Resistenz entfaellt
namespace TDKombo
{
	struct FZustand { float BrandBis = -1.f; float BolzenBis = -1.f; };
	static TMap<TWeakObjectPtr<AFGCreature>, FZustand> GZustand;
	static TMap<TWeakObjectPtr<const ATDTurretBase>, TMap<FString, FVector2D>> GJeTurm;   // Name -> (Anzahl, Schaden)
	static TMap<FString, FVector2D> GGesamt;

	static float Jetzt(const UObject* Kontext)
	{
		const UWorld* W = Kontext ? Kontext->GetWorld() : nullptr;
		return W ? W->GetTimeSeconds() : 0.f;
	}

	static void Aufraeumen(float T)
	{
		if (GZustand.Num() < 400)
		{
			return;
		}
		for (auto It = GZustand.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid() || (It.Value().BrandBis < T && It.Value().BolzenBis < T))
			{
				It.RemoveCurrent();
			}
		}
	}

	bool Aktiv(const UObject* Kontext, const TCHAR* Name)
	{
		if (TDBalance::Wert(TEXT("Kombo.Aktiv"), 1.f) <= 0.f)
		{
			return false;
		}
		const FString N = Name;
		if (N == TEXT("Verpuffung")) return TDForschung::Hat(Kontext, TEXT("GasNobelisk")) && TDForschung::Hat(Kontext, TEXT("Flammenwerfer"));
		if (N == TEXT("Blitzableiter")) return TDForschung::Hat(Kontext, TEXT("Teslaspule"));
		// 0.84.3 (Review 08.11.: nur Stinger und Krabben hatten Durchschlag < 1, Hitzeriss loeste nie aus): gilt fuer Kugel und Durchschlag,
		// also genau gegen die gepanzerte Hog-Familie (Kugel 0,75). Braucht nur den Flammenwerfer - Bolzen und Gewehr hat jeder.
		if (N == TEXT("Hitzeriss")) return TDForschung::Hat(Kontext, TEXT("Flammenwerfer"));
		// 0.9.1 (Review 09.11.): Oelbrand - Feuer zuendet das nasse Oelschlick-Feld, wer hindurchlaeuft, brennt nach
		if (N == TEXT("Oelbrand")) return TDForschung::Hat(Kontext, TEXT("Oelschlick"));
		// 0.9.1 E3 Stuetzbau je Linie (Endgame-Konzept 09.11.)
		if (N == TEXT("Engstelle")) return TDForschung::Hat(Kontext, TEXT("Tor"));
		if (N == TEXT("Sammelpunkt")) return TDForschung::Hat(Kontext, TEXT("Lockfeuer"));
		if (N == TEXT("Leiter")) return TDForschung::Hat(Kontext, TEXT("Elektrozaun")) && TDForschung::Hat(Kontext, TEXT("Teslaspule"));
		return false;
	}

	bool MarkiereBolzen(const UObject* Kontext, AFGCreature* Ziel)
	{
		PruefeWelt(Kontext);
		if (Ziel && TDBalance::Wert(TEXT("Kombo.Aktiv"), 1.f) > 0.f)
		{
			const float T = Jetzt(Kontext);
			FZustand& Z = GZustand.FindOrAdd(Ziel);
			const bool bNeu = Z.BolzenBis <= T;
			Z.BolzenBis = T + TDBalance::Wert(TEXT("Kombo.Blitzableiter.Dauer"), 5.f);
			Aufraeumen(T);
			return bNeu;
		}
		return false;
	}

	bool HatBolzen(const UObject* Kontext, const AFGCreature* Ziel)
	{
		PruefeWelt(Kontext);
		const FZustand* Z = Ziel ? GZustand.Find(const_cast<AFGCreature*>(Ziel)) : nullptr;
		return Z && Z->BolzenBis > Jetzt(Kontext);
	}

	/** 06.12.: Vergleich ausserhalb der Kette - MSVC 14.38 brach beim Paketieren (Shipping) in Erklaerung mit C1001 ab
	 *  (FString::operator== x7 inline), vorher fast 2 h im Optimierer. Gleiches Verhalten: ohne Gross/Klein. */
	static FORCENOINLINE bool IstKombo(const FString& Name, const TCHAR* Wert)
	{
		return Name.Equals(Wert, ESearchCase::IgnoreCase);
	}

	/** Anzeigename (lokalisierbar, Marius 08.11.: Deutsch und Englisch) */
	static FText Anzeige(const FString& Name)
	{
		if (IstKombo(Name, TEXT("Verpuffung"))) return TDTX(TEXT("Verpuffung"), TEXT("Deflagration"));
		if (IstKombo(Name, TEXT("Blitzableiter"))) return TDTX(TEXT("Blitzableiter"), TEXT("Lightning Rod"));
		if (IstKombo(Name, TEXT("Hitzeriss"))) return TDTX(TEXT("Hitzeriss"), TEXT("Heat Crack"));
		if (IstKombo(Name, TEXT("Oelbrand"))) return TDTX(TEXT("Ölbrand"), TEXT("Oil Fire"));
		if (IstKombo(Name, TEXT("Engstelle"))) return TDTX(TEXT("Engstelle"), TEXT("Choke Point"));
		if (IstKombo(Name, TEXT("Sammelpunkt"))) return TDTX(TEXT("Sammelpunkt"), TEXT("Rally Point"));
		if (IstKombo(Name, TEXT("Leiter"))) return TDTX(TEXT("Leiter"), TEXT("Conductor"));
		return FText::FromString(Name);
	}

	/** Erklaerung beim ersten Ausloesen je Spielwelt: was ist in der Welt passiert (Transparenz, Marius 08.11.) */
	static FText Erklaerung(const FString& Name)
	{
		if (IstKombo(Name, TEXT("Verpuffung"))) return TDTX(TEXT("Kombination Verpuffung: Ein Flammenwerfer hat eine Gaswolke entzündet. Das restliche Gas verbrennt auf einen Schlag."),
			TEXT("Combo Deflagration: A Flamethrower ignited a gas cloud. The remaining gas burns up all at once."));
		if (IstKombo(Name, TEXT("Blitzableiter"))) return TDTX(TEXT("Kombination Blitzableiter: Im Gegner steckende Bolzen leiten den Tesla-Blitz. Er springt ungeschwächt und einmal weiter."),
			TEXT("Combo Lightning Rod: Bolts stuck in an enemy conduct the Tesla lightning. It jumps once more at full strength."));
		if (IstKombo(Name, TEXT("Hitzeriss"))) return TDTX(TEXT("Kombination Hitzeriss: Brennender Panzer wird spröde. Kugeln und Bolzen ignorieren solange die Panzerung."),
			TEXT("Combo Heat Crack: Burning armor turns brittle. Bullets and bolts ignore armor while it burns."));
		if (IstKombo(Name, TEXT("Oelbrand"))) return TDTX(TEXT("Kombination Ölbrand: Feuer hat ein Ölschlick-Feld entzündet. Wer hindurchläuft, brennt danach weiter."),
			TEXT("Combo Oil Fire: Fire ignited an Oil Slick Field. Enemies walking through keep burning afterwards."));
		if (IstKombo(Name, TEXT("Engstelle"))) return TDTX(TEXT("Kombination Engstelle: Am Tor laufen die Gegner in einer Reihe. Ein Bolzen durchschlägt einen Gegner mehr."),
			TEXT("Combo Choke Point: At the gate enemies line up. A bolt pierces one more enemy."));
		if (IstKombo(Name, TEXT("Sammelpunkt"))) return TDTX(TEXT("Kombination Sammelpunkt: Das Lockfeuer hält Gegner dicht beisammen. Explosionen treffen sie 25 % härter."),
			TEXT("Combo Rally Point: The Lure Fire keeps enemies packed together. Explosions hit them 25 % harder."));
		if (IstKombo(Name, TEXT("Leiter"))) return TDTX(TEXT("Kombination Leiter: Ein Elektrozaun leitet die Entladung der Teslaspule an bis zu drei Gegner, die ihn berühren."),
			TEXT("Combo Conductor: An Electric Fence carries the Tesla Coil discharge to up to three enemies touching it."));
		return FText::FromString(Name);
	}

	static TWeakObjectPtr<UWorld> GAngesagtWelt;
	static TSet<FString> GAngesagt;
	/** 0.9.6 (Gesamtreview 12.11., A14): Welt, zu der GZustand, GJeTurm und GGesamt gehoeren */
	static TWeakObjectPtr<UWorld> GZaehlerWelt;

	void PruefeWelt(const UObject* Kontext)
	{
		UWorld* Welt = Kontext ? Kontext->GetWorld() : nullptr;
		if (!Welt || GZaehlerWelt.Get() == Welt)
		{
			return;
		}
		if (GGesamt.Num() > 0 || GJeTurm.Num() > 0 || GZustand.Num() > 0)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Kombo: neue Spielwelt, %d Zaehler und %d Gegner-Zustaende verworfen"), GGesamt.Num(), GZustand.Num());
		}
		GZaehlerWelt = Welt;
		GZustand.Reset();
		GJeTurm.Reset();
		GGesamt.Reset();
	}

	void Melde(const TCHAR* Name, const ATDTurretBase* Turm, float Schaden)
	{
		PruefeWelt(Turm);
		UWorld* Welt = Turm ? Turm->GetWorld() : nullptr;
		if (Welt && GAngesagtWelt.Get() != Welt)
		{
			GAngesagtWelt = Welt;
			GAngesagt.Reset();
		}
		if (Welt && !GAngesagt.Contains(Name))
		{
			GAngesagt.Add(Name);
			const FText Text = Erklaerung(Name);
			UE_LOG(LogFicsitTD, Log, TEXT("Ansage: %s"), *Text.ToString());
			if (AFGChatManager* Chat = AFGChatManager::Get(Welt))
			{
				FChatMessageStruct Nachricht;
				Nachricht.MessageText = Text;
				Nachricht.MessageType = EFGChatMessageType::CMT_CustomMessage;
				Nachricht.MessageSender = TDTX(TEXT("Abwehrkern"), TEXT("Defense Core"));
				Nachricht.MessageSenderColor = FLinearColor(1.f, 0.5f, 0.05f);
				Chat->BroadcastChatMessage(Nachricht);
			}
		}
		FVector2D& J = GJeTurm.FindOrAdd(Turm).FindOrAdd(Name);
		J.X += 1.f;
		J.Y += Schaden;
		FVector2D& G = GGesamt.FindOrAdd(Name);
		G.X += 1.f;
		G.Y += Schaden;
		if (FMath::RoundToInt(G.X) % 100 == 1)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Kombo %s: %.0f ausgeloest, +%.0f Schaden bisher"), Name, G.X, G.Y);
		}
	}

	int32 Anzahl(const TCHAR* Name)
	{
		const FVector2D* G = GGesamt.Find(Name);
		return G ? FMath::RoundToInt(G->X) : 0;
	}

	FString Zeile(const ATDTurretBase* Turm)
	{
		const TMap<FString, FVector2D>* M = GJeTurm.Find(Turm);
		if (!M || M->Num() == 0)
		{
			return FString();
		}
		TArray<FString> Teile;
		for (const TPair<FString, FVector2D>& P : *M)
		{
			// Spielschrift ohne Sonderzeichen (Style Guide): "x" statt Malzeichen
			Teile.Add(FString::Printf(TEXT("%s %.0fx (+%.0f)"), *Anzeige(P.Key).ToString(), P.Value.X, P.Value.Y));
		}
		return FString::Join(Teile, TEXT(", "));
	}

	/** Hitzeriss: brennender Gegner, Durchschlag-Treffer -> Panzerung (Resistenz) entfaellt. Merkt Feuer-Treffer als Brand. */
	static bool Hitzeriss(const ATDTurretBase* Turm, AFGCreature* Ziel, ETDSchadensart Art)
	{
		if (!Ziel || TDBalance::Wert(TEXT("Kombo.Aktiv"), 1.f) <= 0.f)
		{
			return false;
		}
		const float T = Jetzt(Turm);
		if (Art == ETDSchadensart::Feuer)
		{
			GZustand.FindOrAdd(Ziel).BrandBis = T + TDBalance::Wert(TEXT("Kombo.Hitzeriss.Dauer"), 3.f);
			Aufraeumen(T);
			return false;
		}
		const FZustand* Z = GZustand.Find(Ziel);
		return (Art == ETDSchadensart::Durchschlag || Art == ETDSchadensart::Kugel) && Z && Z->BrandBis > T && Aktiv(Turm, TEXT("Hitzeriss"));
	}
}

void ATDTurretBase::TrefferArt(AFGCreature* Ziel, float Schaden, const FVector& Richtung, float Betaeubung, float Verzoegerung, ETDSchadensart Art)
{
	TD_NUR_SERVER()   // 0.14 (E4): Schaden rechnet nur der Server, beim Mitspieler ist der Turm reine Anzeige
	// 0.9.1 E3 Sammelpunkt (Endgame-Konzept 09.11.): vom Lockfeuer gebuendelte Gegner nehmen mehr Explosionsschaden
	if (Art == ETDSchadensart::Explosion && Ziel && TDKombo::Aktiv(this, TEXT("Sammelpunkt")) && ATDLureBeacon::LockKoeder(GetWorld(), Ziel->GetActorLocation()))
	{
		const float Plus = Schaden * (TDBalance::Wert(TEXT("Kombo.Sammelpunkt.Faktor"), 1.25f) - 1.f);
		Schaden += Plus;
		TDKombo::Melde(TEXT("Sammelpunkt"), this, Plus);
	}
	const float Roh = Schaden;
	// 0.84 Hitzeriss: brennender Panzer laesst Durchschlag durch - die Resistenz der Gegnerart entfaellt (Funken am Ziel)
	if (TDKombo::Hitzeriss(this, Ziel, Art) && Resistenz(Art, Ziel) < 1.f)
	{
		TDKombo::Melde(TEXT("Hitzeriss"), this, Schaden * (1.f - Resistenz(Art, Ziel)));
		ZeigeLeuchten(Ziel->GetActorLocation() + FVector(0.f, 0.f, 60.f), FLinearColor(1.f, 0.55f, 0.1f), 0.6f, 0.25f, Verzoegerung);
	}
	else
	{
		Schaden *= Resistenz(Art, Ziel);
	}
	// 0.9.7 P2: vom Spieler markierte Gegner nehmen mehr Turmschaden (Pionier.Markierung.Bonus)
	Schaden *= UTDPionier::MarkierungsFaktor(Ziel, Schaden);
	TWeakObjectPtr<AFGCreature> WeakZiel = Ziel;
	TWeakObjectPtr<ATDTurretBase> WeakSelf = this;
	auto Wirkung = [WeakZiel, WeakSelf, Richtung, Schaden, Roh, Betaeubung]()
	{
		AFGCreature* Z = WeakZiel.Get();
		ATDTurretBase* T = WeakSelf.Get();
		if (!Z || !Z->IsAliveAndWell())
		{
			return;
		}
		if (T)
		{
			// Bilanz: Gegnerart = Klassenname ohne Char_/_C
			FString Art = Z->GetClass()->GetName();
			Art.RemoveFromStart(TEXT("Char_"));
			Art.RemoveFromEnd(TEXT("_C"));
			FVector& Je = T->mBilanz.JeGegner.FindOrAdd(Art);
			Je.X += Roh;
			Je.Y += Schaden;
			Je.Z += 1.f;
			T->mBilanz.Schaden += Schaden;
			++T->mBilanz.Treffer;
			T->mBilanz.Nebentreffer += Z != T->mAktuellesZiel.Get() ? 1 : 0;
			// 16.12.2026 (zweite Front messen): Schaden je Front des Ziels
			if (const UTDWaveSubsystem* Waves = T->GetWorld() ? T->GetWorld()->GetSubsystem<UTDWaveSubsystem>() : nullptr)
			{
				const int32 F = Waves->FrontVon(Z);
				if (F >= 0 && F < 4)
				{
					T->mBilanz.SchadenFront[F] += Schaden;
				}
			}
		}
		const UFGHealthComponent* Leben = Z->GetHealthComponent();
		const float RestLP = Leben ? Leben->GetCurrentHealth() : Schaden;
		{
			TDLeistung::FUhr Uhr(TDLeistung::SchadenZyklen);
			FHitResult Hit;
			Hit.ImpactPoint = Z->GetActorLocation();
			UGameplayStatics::ApplyPointDamage(Z, Schaden, Richtung, Hit, nullptr, T, UDamageType::StaticClass());
			// 0.78.2 Ursachensuche Zombie (Spucker mit 0,00 von 240 LP lebte 160 s unter 12 Tuermen): Treffer ohne Wirkung melden
			const float Nachher = Leben ? Leben->GetCurrentHealth() : 0.f;
			// 0.78.6 Ursache Zombie (Pruefstand 06.11. 07:35): der toedliche Treffer liess einen Rundungsrest (0,000049 von 360 LP) stehen,
			// danach nahm der Gegner keinen Schaden mehr an (Anpassung des Spiels liess den Treffer unveraendert, die LP blieben trotzdem),
			// das Tot-Signal kam nie. Ein Rest unter Treffer.Rundungsrest LP nach unserem Treffer ist der toedliche Treffer.
			// 0.9.5: Schwelle 1 LP und dieselbe Regel fuer alle Schadensquellen (UTDGegnerHirn::RestToeten)
			UTDGegnerHirn::RestToeten(Z);
			if (Leben && Schaden >= 1.f && Nachher >= RestLP - 0.01f && Z->IsAliveAndWell())
			{
				static int32 Gemeldet = 0;
				if (Gemeldet++ < 20)
				{
					const float Anpassung = FTDGesundheitZugang::Angepasst(const_cast<UFGHealthComponent*>(Leben), Z, Schaden, GetDefault<UDamageType>(), T);
					UE_LOG(LogFicsitTD, Log, TEXT("Treffer ohne Wirkung: %s %s, Schaden %.1f, nach Anpassung des Spiels %.3f, LP vorher %.6f nachher %.6f von %.0f, tot-Flag %s, betaeubt %s, Verursacher %s"),
						*Z->GetClass()->GetName(), *Z->GetName(), Schaden, Anpassung, RestLP, Nachher, Leben->GetMaxHealth(), Leben->IsDead() ? TEXT("ja") : TEXT("nein"),
						Z->IsStunned() ? TEXT("ja") : TEXT("nein"), T ? *T->GetTurmName() : TEXT("-"));
				}
			}
			if (Betaeubung > 0.f && Z->IsAliveAndWell() && Z->CanBeStunned())
			{
				Z->BeginStun(Betaeubung);
			}
		}
		if (T)
		{
			T->mBilanz.Overkill += FMath::Max(0.f, Schaden - RestLP);
		}
		if (T && !Z->IsAliveAndWell() && !UTDWaveSubsystem::bStressSchutz)   // Stresstest-Gegner zaehlen nicht fuer die Turmstufe
		{
			++T->mKills;
		}
	};
	if (Verzoegerung <= 0.001f)
	{
		Wirkung();
		return;
	}
	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda(Wirkung), Verzoegerung, false);
}

float ATDTurretBase::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (!TDSchaden::VonGegner(DamageCauser, EventInstigator))
	{
		return 0.f;   // Giftwolken, Umgebung, eigene Waffen
	}
	// 0.9.6 (Gesamtreview 12.11., A3): direkte Treffer (Spucker-Geschoss am Gebaeude statt am Koeder) gehen zuerst auf die Kuppel.
	// Nicht in ApplyTDDamage: Koeder und Gegnerhirn schlucken schon vorher, sonst zoege der Schild doppelt.
	const float Durch = ATDShieldGenerator::Schlucke(GetWorld(), this, DamageAmount);
	if (Durch > 0.f)
	{
		ApplyTDDamage(Durch, DamageCauser);
	}
	return Durch;
}

void ATDTurretBase::ApplyTDDamage(float Amount, const AActor* Causer)
{
	if (!HasAuthority() || !IsTDIntact() || Amount <= 0.f || Causer == this)
	{
		return;
	}
	mHealth = FMath::Max(0.f, mHealth - Amount);
	// 0.9.8 P4 Techniker 5 Bollwerk: einmal je Welle haelt ein Bau mit halben LP, statt zu fallen
	if (mHealth <= 0.f && UTDPionier::Bollwerk(this))
	{
		mHealth = 0.5f * GetTDMaxHealth();
		return;
	}
	if (mHealth <= 0.f)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("%s %s zerstoert (Level %d, %d Abschuesse)"), *mTurmName, *GetName(), GetLevel(), mKills);
		if (UTDEinsatzSubsystem* Einsatz = GetWorld()->GetSubsystem<UTDEinsatzSubsystem>())
		{
			Einsatz->GebaeudeZerstoert(GetClass());
		}
		ATDDecoy::DestroyAll(mDecoys);
		TurnOffAndDestroy();
	}
}

// ---------------- Effekte (0.64) ----------------

ATDTurretBase::FTDEffekt* ATDTurretBase::HoleEffekt(bool bSpur)
{
	FTDEffekt* Aeltester = nullptr;
	int32 Anzahl = 0;
	for (FTDEffekt& E : mEffekte)
	{
		if (E.bSpur != bSpur || !E.K.IsValid())
		{
			continue;
		}
		++Anzahl;
		if (E.Rest <= 0.f && E.Warten <= 0.f)
		{
			return &E;
		}
		if (!Aeltester || E.Rest < Aeltester->Rest)
		{
			Aeltester = &E;
		}
	}
	if (Anzahl >= 24 && Aeltester)
	{
		return Aeltester;
	}
	UStaticMeshComponent* K = NewObject<UStaticMeshComponent>(this);
	K->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, bSpur ? TEXT("/FicsitTD/Effects/SM_TD_Lightning.SM_TD_Lightning") : TEXT("/FicsitTD/Effects/SM_TD_MuzzleFlash.SM_TD_MuzzleFlash")));
	if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, bSpur ? TEXT("/FicsitTD/Effects/M_TD_SpurFarbe.M_TD_SpurFarbe") : TEXT("/FicsitTD/Effects/M_TD_EffektFarbe.M_TD_EffektFarbe")))
	{
		K->SetMaterial(0, Mat);
	}
	K->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	K->SetCanEverAffectNavigation(false);
	K->SetCastShadow(false);
	K->SetUsingAbsoluteLocation(true);
	K->SetUsingAbsoluteRotation(true);
	K->SetUsingAbsoluteScale(true);
	K->SetupAttachment(GetRootComponent());
	K->RegisterComponent();
	K->SetVisibility(false);
	UMaterialInstanceDynamic* M = K->CreateDynamicMaterialInstance(0);
	mEffektObjekte.Add(K);
	mEffektObjekte.Add(M);
	FTDEffekt& Neu = mEffekte.AddDefaulted_GetRef();
	Neu.K = K;
	Neu.M = M;
	Neu.bSpur = bSpur;
	return &Neu;
}

void ATDTurretBase::ZeigeSpur(const FVector& Von, const FVector& Nach, const FLinearColor& Farbe, float Dauer, float Dicke, float Verzoegerung)
{
	if (UTDWaveSubsystem::bStressEffekteAus || FVector::DistSquared(Von, Nach) < 1.f)
	{
		return;
	}
	FTDEffekt* E = HoleEffekt(true);
	UStaticMeshComponent* K = E ? E->K.Get() : nullptr;
	if (!K)
	{
		return;
	}
	// Modell: 1 m lang entlang +X -> auf die Strecke strecken
	K->SetWorldLocationAndRotation(Von, (Nach - Von).Rotation());
	K->SetWorldScale3D(FVector(FVector::Dist(Von, Nach) / 100.f, Dicke, Dicke));
	if (UMaterialInstanceDynamic* M = E->M.Get())
	{
		M->SetVectorParameterValue(TEXT("Farbe"), Farbe);
	}
	E->Warten = Verzoegerung;
	E->Rest = FMath::Max(Dauer, 0.02f);
	E->Dauer = E->Rest;
	E->Staerke = 30.f;
	E->bPuls = false;
	K->SetVisibility(Verzoegerung <= 0.f);
}

void ATDTurretBase::ZeigeLeuchten(const FVector& Ort, const FLinearColor& Farbe, float Groesse, float Dauer, float Verzoegerung, bool bPuls, float Staerke)
{
	if (UTDWaveSubsystem::bStressEffekteAus)
	{
		return;
	}
	FTDEffekt* E = HoleEffekt(false);
	UStaticMeshComponent* K = E ? E->K.Get() : nullptr;
	if (!K)
	{
		return;
	}
	K->SetWorldLocationAndRotation(Ort, FRotator(FMath::FRandRange(-30.f, 30.f), FMath::FRandRange(0.f, 360.f), FMath::FRandRange(0.f, 360.f)));
	K->SetWorldScale3D(FVector(Groesse));
	if (UMaterialInstanceDynamic* M = E->M.Get())
	{
		M->SetVectorParameterValue(TEXT("Farbe"), Farbe);
		M->SetScalarParameterValue(TEXT("Staerke"), Staerke);
	}
	E->Warten = Verzoegerung;
	E->Rest = FMath::Max(Dauer, 0.02f);
	E->Dauer = E->Rest;
	E->Staerke = Staerke;
	E->bPuls = bPuls;
	K->SetVisibility(Verzoegerung <= 0.f);
}

void ATDTurretBase::TickeEffekte(float DeltaSeconds)
{
	const float Zeit = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	for (FTDEffekt& E : mEffekte)
	{
		UStaticMeshComponent* K = E.K.Get();
		if (!K || (E.Rest <= 0.f && E.Warten <= 0.f))
		{
			continue;
		}
		if (E.Warten > 0.f)
		{
			E.Warten -= DeltaSeconds;
			if (E.Warten > 0.f)
			{
				continue;
			}
			K->SetVisibility(true);
		}
		E.Rest -= DeltaSeconds;
		if (E.Rest <= 0.f)
		{
			K->SetVisibility(false);
			continue;
		}
		const float Anteil = FMath::Clamp(E.Rest / FMath::Max(E.Dauer, 0.01f), 0.f, 1.f);
		float Staerke = E.Staerke * (E.bPuls ? (0.65f + 0.35f * FMath::Sin(Zeit * 3.f + K->GetComponentLocation().X * 0.01f)) * FMath::Min(1.f, Anteil * 4.f) : Anteil);
		if (E.bSpur)
		{
			FRotator R = K->GetComponentRotation();
			R.Roll = FMath::FRandRange(0.f, 360.f);
			K->SetWorldRotation(R);
			Staerke *= FMath::FRandRange(0.7f, 1.2f);
		}
		else if (E.bPuls)
		{
			K->AddWorldRotation(FRotator(0.f, 20.f * DeltaSeconds, 0.f));
		}
		else
		{
			K->SetWorldRotation(FRotator(FMath::FRandRange(-30.f, 30.f), FMath::FRandRange(0.f, 360.f), FMath::FRandRange(0.f, 360.f)));
		}
		if (UMaterialInstanceDynamic* M = E.M.Get())
		{
			M->SetScalarParameterValue(TEXT("Staerke"), Staerke);
		}
	}
}

FString ATDTurretBase::GetTurmAnzeige() const
{
	return TDTurmAnzeige(mTurmName);
}
