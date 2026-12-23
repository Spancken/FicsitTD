#include "TDAutotest.h"
#include "FGChatManager.h"
#include "FicsitTDModule.h"
#include "TDDefenseCore.h"
#include "TDTurretBase.h"
#include "TDForschung.h"
#include "TDSprache.h"
#include "TDStrom.h"
#include "TDWaveSubsystem.h"
#include "Misc/App.h"
#include "FGDismantleInterface.h"
#include "FGConstructDisqualifier.h"
#include "TDWellenStatistik.h"
#include "TDBalance.h"
#include "Command/ChatCommandLibrary.h"
#include "FGPlayerController.h"
#include "FGSaveSystem.h"
#include "FGSaveSession.h"
#include "FGGameMode.h"
#include "FGGameState.h"
#include "FGBuildableSubsystem.h"
#include "TDGate.h"
#include "FGPowerConnectionComponent.h"
#include "FGClearanceInterface.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "TDEinsatz.h"
#include "TDGegnerHirn.h"
#include "TDSicherheitsnetz.h"
#include "TDBandUpgrade.h"
#include "TDKernplatz.h"
#include "SessionSettings/SessionSettingsManager.h"
#include "TDGameInstanceModule.h"
#include "TDFabrikPruefstand.h"
#include "Creature/FGCreature.h"
#include "FGHealthComponent.h"
#include "FGSaveManagerInterface.h"
#include "EngineUtils.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "Interfaces/IPluginManager.h"
#include "Internationalization/Internationalization.h"
#include "Internationalization/Culture.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/DamageType.h"
#include "TDPionier.h"
#include "TDProfil.h"
#include "TDFernruf.h"
#include "TDNetz.h"
#include "TDZustand.h"
#include "TDKernTerminal.h"
#include "TDKartenProbe.h"
#include "TDKartenPlaetze.h"
#include "UObject/UObjectIterator.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDevice.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UnrealClient.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SWindow.h"
#include "Rendering/SlateRenderer.h"
#include "RenderingThread.h"
#include "Engine/Engine.h"
#include "Components/Button.h"
#include "Components/ScrollBox.h"
#include "Components/WidgetSwitcher.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "FGSchematic.h"
#include "FGResearchManager.h"
#include "FGLightweightBuildableSubsystem.h"
#include "Hologram/FGHologram.h"
#include "FGCharacterPlayer.h"
#include "Equipment/FGBuildGun.h"
#include "Equipment/FGBuildGunBuild.h"
#include "NavigationSystem.h"
#include "AbstractInstanceManager.h"
#include "InstanceData.h"
#include "FGResearchTree.h"
#include "Camera/PlayerCameraManager.h"
#include "FGSchematicManager.h"
#include "FGRecipe.h"
#include "FGRecipeManager.h"
#include "FGHUD.h"
#include "FGInventoryComponent.h"
#include "FGInventoryComponentEquipment.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Equipment/FGEquipment.h"
#include "FGCharacterPlayer.h"
#include "Buildables/FGBuildableMAM.h"
#include "UI/FGGameUI.h"
#include "Resources/FGItemDescriptor.h"
#include "Resources/FGBuildDescriptor.h"
#include "Buildables/FGBuildableFactoryBuilding.h"
#include "Buildables/FGBuildableFoundation.h"
#include "Buildables/FGBuildableWall.h"
#include "Buildables/FGBuildableResourceSinkShop.h"
#include "TDShop.h"
#include "TDDienstakte.h"
#include "TDWellenStatistik.h"
#include "FGPowerInfoComponent.h"
#include "Buildables/FGBuildableGeneratorFuel.h"
#include "Buildables/FGBuildablePowerStorage.h"
#include "FGResourceSinkSubsystem.h"
#include "TDFlieger.h"
#include "Buildables/FGBuildablePipelinePump.h"
#include "FGUnlockSubsystem.h"

/** erster Turm eines Typs (Anzeigename, z. B. Gewehrturm) */
static ATDTurretBase* TDTestTurm(UWorld* World, const FString& Typ)
{
	for (TActorIterator<ATDTurretBase> It(World); It; ++It)
	{
		if (Typ == TEXT("*") || It->GetTurmName() == Typ)   // 0.9.7: "*" = irgendein Turm
		{
			return *It;
		}
	}
	return nullptr;
}

/** 0.14 (E4): hat irgendein Turm gerade ein Ziel? */
static bool TDTestTurmMitZiel(UWorld* World)
{
	for (TActorIterator<ATDTurretBase> It(World); It; ++It)
	{
		if (It->GetAktuellesZiel())
		{
			return true;
		}
	}
	return false;
}

/**
 * 13.12.2026 (Absturz Fensterbild 02.12./09.12., Bericht Notizen/Absturz-Fensterbild-2026-12-09.md): zeichnet Slate das
 * Spielfenster im naechsten Bild? Dieselben Bedingungen wie FSlateApplication::PrivateDrawWindows/DrawWindowAndChildren und
 * FSlateRHIRenderer::DrawWindows_Private (UE 5.6.1): sichtbar, nicht minimiert, Viewport groesser 0, kein anderes modales Fenster.
 * Nur dann setzt der Renderer seinen Screenshot-Zustand nach einem Foto mit HUD zurueck; sonst bleibt ein Zeiger auf das lokale
 * Bitmap aus UGameViewportClient::ProcessScreenShots stehen, und das naechste gezeichnete Bild schreibt in den toten Stack.
 */
static bool TDSpielfensterWirdGezeichnet(FString* OutGrund = nullptr)
{
	auto Grund = [OutGrund](const TCHAR* Text) { if (OutGrund) { *OutGrund = Text; } return false; };
	if (!FSlateApplication::IsInitialized() || !GEngine || !GEngine->GameViewport)
	{
		return Grund(TEXT("keine Slate-Anwendung oder kein Spiel-Viewport"));
	}
	const TSharedPtr<SWindow> Fenster = GEngine->GameViewport->GetWindow();
	if (!Fenster.IsValid())
	{
		return Grund(TEXT("kein Spielfenster"));
	}
	if (!Fenster->IsVisible())
	{
		return Grund(TEXT("Spielfenster unsichtbar"));
	}
	if (Fenster->IsWindowMinimized())
	{
		return Grund(TEXT("Spielfenster minimiert"));
	}
	const FVector2f Groesse = Fenster->GetViewportSize();
	if (Groesse.X <= 0.f || Groesse.Y <= 0.f)
	{
		return Grund(TEXT("Viewport hat Groesse 0"));
	}
	const TSharedPtr<SWindow> Modal = FSlateApplication::Get().GetActiveModalWindow();
	if (Modal.IsValid() && Modal != Fenster)
	{
		return Grund(TEXT("modales Fenster offen"));
	}
	return true;
}

/** Ziel des entschaerften Screenshot-Zustands (Fix B): lebt so lange wie das Modul, wird nie beschrieben, weil kein Viewport passt */
static TArray<FColor> GTDFotoLeer;

static const TCHAR* TDZustandName(ETDForschungZustand Z)
{
	switch (Z)
	{
	case ETDForschungZustand::Erforscht: return TEXT("Erforscht");
	case ETDForschungZustand::Moeglich: return TEXT("Moeglich");
	case ETDForschungZustand::ZuFrueh: return TEXT("ZuFrueh");
	case ETDForschungZustand::Gesperrt: return TEXT("Gesperrt");
	case ETDForschungZustand::ModusGesperrt: return TEXT("ModusGesperrt");
	default: return TEXT("Ausgeschlossen");
	}
}

/** Sammelt Warnungen und Fehler des Mods waehrend des Selbsttests (Pruefung KeineWarnungen) */
class FTDAutotestLog : public FOutputDevice
{
public:
	virtual void Serialize(const TCHAR* V, ELogVerbosity::Type Verbosity, const FName& Category) override
	{
		if (!Category.ToString().Contains(TEXT("FicsitTD")) || Verbosity > ELogVerbosity::Log)
		{
			return;
		}
		FScopeLock Sperre(&mSperre);
		// 0.10.1: alle Zeilen des Plans fuer die Pruefung LogEnthaelt (hoechstens 5000)
		if (mAlle.Num() < 5000)
		{
			mAlle.Add(FString(V));
		}
		if (Verbosity <= ELogVerbosity::Warning && mZeilen.Num() < 200)
		{
			mZeilen.Add(FString(V));
		}
	}
	virtual bool CanBeUsedOnAnyThread() const override { return true; }
	void Leeren()
	{
		FScopeLock Sperre(&mSperre);
		mZeilen.Reset();
		mAlle.Reset();
	}
	TArray<FString> Zeilen()
	{
		FScopeLock Sperre(&mSperre);
		return mZeilen;
	}
	/** Anzahl der Plan-Zeilen mit diesem Text, dazu die erste als Beleg */
	int32 Zaehle(const FString& Text, FString& OutErste)
	{
		FScopeLock Sperre(&mSperre);
		int32 N = 0;
		for (const FString& Z : mAlle)
		{
			// 16.11. (Bohrung: "kein zweiter Erstlohn" zaehlte die eigene OK-Zeile mit, die den Fund wiederholt): Zeilen des
			// Autotests selbst zaehlen nicht
			if (!Z.StartsWith(TEXT("Autotest")) && Z.Contains(Text))
			{
				OutErste = N++ == 0 ? Z : OutErste;
			}
		}
		return N;
	}
private:
	FCriticalSection mSperre;
	TArray<FString> mZeilen;
	TArray<FString> mAlle;
};

AFGPlayerController* UTDAutotestSender::GetPlayer() const
{
	const UWorld* World = GetWorld() ? GetWorld() : (GetOuter() ? GetOuter()->GetWorld() : nullptr);
	return World ? Cast<AFGPlayerController>(World->GetFirstPlayerController()) : nullptr;
}

FString UTDAutotest::Ordner()
{
	return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("FicsitTD"));
}

void UTDAutotest::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	const FString Datei = FPaths::Combine(Ordner(), TEXT("Autotest.json"));
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *Datei))
	{
		return;
	}
	// sofort umbenennen: stuerzt der Test ab, startet das naechste normale Spiel nicht wieder im Testmodus
	IFileManager::Get().Move(*FPaths::Combine(Ordner(), TEXT("Autotest.laeuft.json")), *Datei, true);
	mSender = NewObject<UTDAutotestSender>(this);
	mLog = new FTDAutotestLog();
	GLog->AddOutputDevice(mLog);
	mTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UTDAutotest::Tick), 0.5f);
	mFotoHandle = FScreenshotRequest::OnScreenshotRequestProcessed().AddUObject(this, &UTDAutotest::NachFoto);
	Starte(Text);
}

void UTDAutotest::NachFoto()
{
	// 13.12.2026 (Fix B, Sicherheitsnetz zu Fix A, Ziel 0): laeuft in UGameViewportClient::ProcessScreenShots direkt nach
	// FSlateApplication::TakeScreenshot, im selben Bild. Wurde das Spielfenster dabei nicht gezeichnet, zeigt der Screenshot-
	// Zustand des Slate-Renderers noch auf das lokale Bitmap, das gleich vom Stack verschwindet. Dann ins Leere umlenken:
	// ViewportToCapture wird nullptr (kein Fenster passt), ColorData ein dauerhaftes, nie beschriebenes Feld.
	if (!mFotoMitHUDOffen)
	{
		return;   // Foto ohne HUD (eigener Weg ohne Slate-Zustand) oder fremde Anforderung
	}
	mFotoMitHUDOffen = false;
	FString Grund;
	if (TDSpielfensterWirdGezeichnet(&Grund) || !FSlateApplication::IsInitialized() || !FSlateApplication::Get().GetRenderer())
	{
		return;   // Renderer hat das Fenster gezeichnet, den Zustand geleert (FSlateRHIRenderer::DrawWindows_Private)
	}
	FlushRenderingCommands();   // wie die Engine vor dem Zuruecksetzen: kein Render-Befehl liest den Zustand mehr
	FSlateApplication::Get().GetRenderer()->PrepareToTakeScreenshot(FIntRect(), &GTDFotoLeer, nullptr);
	++mFotoSchutz;
	UE_LOG(LogFicsitTD, Warning, TEXT("Fensterbild: Fotoschutz, Screenshot-Zustand entschaerft, Spielfenster beim Foto nicht gezeichnet (%s), Nr. %d"),
		*Grund, mFotoSchutz);
}

void UTDAutotest::Starte(const FString& Text)
{
	TSharedPtr<FJsonObject> Wurzel;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Wurzel) || !Wurzel.IsValid())
	{
		UE_LOG(LogFicsitTD, Error, TEXT("Autotest: Autotest.json ist kein gueltiges JSON"));
		mPhase = EPhase::Fertig;
		return;
	}
	// 0.76 Testpaket: mehrere Plaene in einem Spielstart; ein einzelner Plan ist ein Paket mit einem Plan
	mPaket = Wurzel;
	mPlaene = Wurzel->HasField(TEXT("Plaene")) ? Wurzel->GetArrayField(TEXT("Plaene")) : TArray<TSharedPtr<FJsonValue>>{ MakeShared<FJsonValueObject>(Wurzel) };
	mPlanErgebnisse.Reset();
	mPlanNr = 0;
	UE_LOG(LogFicsitTD, Log, TEXT("Autotest: Paket %s mit %d Plaenen%s"), *Wurzel->GetStringField(TEXT("Name")), mPlaene.Num(),
		Wurzel->HasField(TEXT("Bereitschaft")) && Wurzel->GetBoolField(TEXT("Bereitschaft")) ? TEXT(", danach Bereitschaft") : TEXT(""));
	StartePlan();
}

void UTDAutotest::StartePlan()
{
	mPlan = mPlaene[mPlanNr]->AsObject();
	mSchritte = mPlan->GetArrayField(TEXT("Schritte"));
	mErgebnisse.Reset();
	mFehler = 0;
	mIndex = 0;
	mSchrittBegonnen = false;
	mFotoAngefordert = false;
	mFotoGewartet = 0;
	mFotoOhneFenster = 0;
	mFotoSchutz = 0;
	mKlickUnten = false;
	mBelegtAussen = 0;
	mBelegtInnen = 0;
	mBauplatzWeg = 0;
	mKernGefallen = false;
	TDNetz::Zuruecksetzen();
	mNachzueglerUhr = 0.f;
	mNachzueglerMeldungen = 0;
	mNachzueglerWelle = 0;
	mVersorgung.Reset();
	mVersorgtRest.Reset();
	// 17.11. (Test Fenster1117): Pruefstand je Plan neu - Bauten, Netzueberwachung, Zaehler und Kostenmodus
	mFabrik.Reset();
	mStromAktiv = false;
	UTDWaveSubsystem::GTestPlan = mPlan.IsValid() && mPlan->HasField(TEXT("Name")) ? mPlan->GetStringField(TEXT("Name")) : FString();
	++UTDWaveSubsystem::GTestLauf;
	mPauseSpiel = 0.f;
	TDFabrik::NeuerPlan();
	mPlanZeit = 0.f;
	mUhr = 0.f;
	if (mLog)
	{
		mLog->Leeren();
	}
	// 16.11.: jeder Plan beginnt mit Entwicklermodus (ein abgebrochener Plan Spielersicht darf die folgenden nicht verfaelschen)
	if (UTDKernplatz::IstSpielersicht())
	{
		UTDKernplatz::SetzeSpielersicht(false);
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Autotest: Plan %d/%d %s mit %d Schritten, Spielstand %s"), mPlanNr + 1, mPlaene.Num(), *mPlan->GetStringField(TEXT("Name")),
		mSchritte.Num(), *mPlan->GetStringField(TEXT("Spielstand")));
	UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	if (World && World->IsGameWorld() && World->GetMapName().Contains(TEXT("Persistent_Level")))
	{
		if (mPlan->HasField(TEXT("NeuesSpiel")))
		{
			StarteNeuesSpiel(World);
		}
		else
		{
			LadeSpielstand(World);   // schon im Spiel: naechsten Spielstand direkt laden
		}
	}
	else
	{
		mPhase = EPhase::Menue;
	}
}

void UTDAutotest::Deinitialize()
{
	if (mTicker.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(mTicker);
	}
	if (mFotoHandle.IsValid())
	{
		FScreenshotRequest::OnScreenshotRequestProcessed().Remove(mFotoHandle);
		mFotoHandle.Reset();
	}
	if (mLog)
	{
		GLog->RemoveOutputDevice(mLog);
		delete mLog;
		mLog = nullptr;
	}
	Super::Deinitialize();
}

static bool TDIstSpielwelt(const UWorld* World)
{
	return World && World->IsGameWorld() && World->GetMapName().Contains(TEXT("Persistent_Level"));
}

void UTDAutotest::SetzeZeitraffer(UWorld* World, float Wunsch)
{
	mZeitrafferWunsch = FMath::Max(0.1f, Wunsch);
	mZeitrafferIst = -1.f;
	PasseZeitrafferAn(World);
}

void UTDAutotest::PasseZeitrafferAn(UWorld* World)
{
	// 17.11. (B20, Messung Paket B20): das Spiel gibt dem Fabrik-Takt je Bild hoechstens ~1/30 s. Ist ein Rechenschritt
	// (echte Bildzeit x Zeitraffer) laenger, laufen Baender, Maschinen und das Nachladen der Tuerme langsamer als die Gegner -
	// bei x4 und 32 ms je Bild nur 52 % (Welle 5: Kern 36 % statt 91 %). Deshalb den Zeitraffer so deckeln, dass ein Schritt
	// Test.MaxSchritt nicht uebersteigt. Unter 1 wird nie gebremst.
	if (!World)
	{
		return;
	}
	mBildMittel = 0.8f * mBildMittel + 0.2f * FMath::Clamp(static_cast<float>(FApp::GetDeltaTime()), 0.001f, 0.5f);
	const float MaxSchritt = TDBalance::Wert(TEXT("Test.MaxSchritt"), 1.f / 30.f);
	const float Erlaubt = mZeitrafferWunsch <= 1.f ? mZeitrafferWunsch : FMath::Clamp(MaxSchritt / mBildMittel, 1.f, mZeitrafferWunsch);
	if (mZeitrafferIst < 0.f || FMath::Abs(Erlaubt - mZeitrafferIst) > 0.05f * mZeitrafferIst)
	{
		if (Erlaubt < mZeitrafferWunsch - 0.01f && (mZeitrafferIst < 0.f || mZeitrafferIst >= mZeitrafferWunsch - 0.01f))
		{
			++mRafferGedeckelt;
			UE_LOG(LogFicsitTD, Log, TEXT("Autotest: Zeitraffer x%.1f gedeckelt auf x%.2f (Bild %.0f ms, Schritt hoechstens %.0f ms)"),
				mZeitrafferWunsch, Erlaubt, 1000.f * mBildMittel, 1000.f * MaxSchritt);
		}
		mZeitrafferIst = Erlaubt;
		UGameplayStatics::SetGlobalTimeDilation(World, Erlaubt);
	}
}

/** 0.12 (C4): -culture=en wirkt nur, bis das Spiel seine eigene Einstellung mPrimaryLanguage anwendet (Log 20.11.: 6 s nach dem Start
 *  zurueck auf "de", danach waren Spieltexte wie "Rezept auswaehlen" wieder deutsch). Der Selbsttest haelt die gewuenschte Kultur deshalb
 *  selbst. Die Spieleinstellung wird dabei nicht angefasst und nicht gespeichert; ohne -culture passiert nichts. */
static void TDHalteTestKultur()
{
	static FString Wunsch;
	static bool bGelesen = false;
	if (!bGelesen)
	{
		bGelesen = true;
		FParse::Value(FCommandLine::Get(), TEXT("-culture="), Wunsch);
	}
	if (Wunsch.IsEmpty())
	{
		return;
	}
	FInternationalization& Sprachen = FInternationalization::Get();
	const FString Ist = Sprachen.GetCurrentLanguage()->GetName();
	if (!Ist.StartsWith(Wunsch))
	{
		const bool bOk = Sprachen.SetCurrentLanguageAndLocale(Wunsch);
		UE_LOG(LogFicsitTD, Log, TEXT("Autotest: Spielsprache %s -> %s (%s)"), *Ist, *Wunsch, bOk ? TEXT("gesetzt") : TEXT("FEHLGESCHLAGEN, kein weiterer Versuch"));
		if (!bOk)
		{
			Wunsch.Reset();
		}
	}
}

bool UTDAutotest::Tick(float /*BildDt*/)
{
	TDHalteTestKultur();
	// Test 0.74.0: der Ticker uebergibt nur die Zeit eines Bildes, nicht die seit dem letzten Aufruf (alles lief ~30x zu langsam) -> selbst messen
	const double Jetzt = FPlatformTime::Seconds();
	const float Dt = mLetzte > 0.0 ? static_cast<float>(Jetzt - mLetzte) : 0.f;
	mLetzte = Jetzt;
	UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	mGesamt += Dt;
	mUhr += Dt;
	mPlanZeit += Dt;
	if (mZeitrafferWunsch > 1.f)
	{
		PasseZeitrafferAn(World);   // 17.11. (B20)
	}
	if (mPhase == EPhase::Bereit)
	{
		// 0.76 Bereitschaft: auf die naechste Autotest.json warten; Balance neu lesen (Aenderungen ohne Build)
		const FString Datei = FPaths::Combine(Ordner(), TEXT("Autotest.json"));
		FString Text;
		if (mUhr > 2.f && FFileHelper::LoadFileToString(Text, *Datei))
		{
			IFileManager::Get().Move(*FPaths::Combine(Ordner(), TEXT("Autotest.laeuft.json")), *Datei, true);
			UE_LOG(LogFicsitTD, Log, TEXT("Autotest: neuer Auftrag in Bereitschaft - %s"), *TDBalance::Lade());
			Starte(Text);
		}
		else if (mUhr > 2.f)
		{
			mUhr = 0.f;
		}
		return true;
	}
	// 17.11. (P11): Pruefstand-Netz ueberwachen - Sicherung nach Test.SicherungZurueck zuruecksetzen, Spitze merken
	if (mStromAktiv && World)
	{
		for (const FString& Meldung : TDFabrik::Ueberwache(World, mFabrik, Dt))
		{
			UE_LOG(LogFicsitTD, Warning, TEXT("Autotest Strom: %s"), *Meldung);
		}
	}
	// 0.77 (Test Neustart: Spielfigur starb in den Duenen, der Test wartete endlos): im Selbsttest ist die Figur unverwundbar
	if (World && World->GetFirstPlayerController())
	{
		if (APawn* Figur = World->GetFirstPlayerController()->GetPawn())
		{
			Figur->SetCanBeDamaged(false);
		}
	}
	// 0.14 (Befund Testfenster 3, 26.11.): zwei Instanzen auf einem Rechner ohne Bildratengrenze - das Fenster im Vordergrund
	// lastet die Grafikkarte zu 99 % aus, die Instanz im Hintergrund bekommt rund 2 Bilder je Sekunde (Host 322 bis 428 ms je
	// Bild, Tuerme kommen kaum zum Schuss). Plan-Feld "Bildrate" begrenzt deshalb die Bilder je Sekunde dieser Instanz.
	if (mPlan.IsValid() && mPlan->HasField(TEXT("Bildrate")))
	{
		static IConsoleVariable* MaxBilder = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"));
		const float Soll = static_cast<float>(mPlan->GetNumberField(TEXT("Bildrate")));
		if (MaxBilder && !FMath::IsNearlyEqual(MaxBilder->GetFloat(), Soll, 0.5f))
		{
			MaxBilder->Set(Soll, ECVF_SetByConsole);
			UE_LOG(LogFicsitTD, Log, TEXT("Autotest: Bildrate dieser Instanz auf %.0f Bilder je Sekunde begrenzt (Plan-Feld Bildrate)"), Soll);
		}
	}
	const float MaxSekunden = 60.f * (mPlan.IsValid() && mPlan->HasField(TEXT("MaxMinuten")) ? mPlan->GetNumberField(TEXT("MaxMinuten")) : 12.f);
	if (mPhase != EPhase::Fertig && mPlanZeit > MaxSekunden)
	{
		Ergebnis(TEXT("Abbruch"), FString::Printf(TEXT("Zeitlimit %.0f min erreicht (Phase %d, Schritt %d)"), MaxSekunden / 60.f, static_cast<int32>(mPhase), mIndex + 1), false);
		Beende(TEXT("Zeitlimit"));
		return mPhase != EPhase::Fertig;
	}
	switch (mPhase)
	{
	case EPhase::Menue:
		// Hauptmenue: kurz warten, bis es steht, dann den Spielstand laden
		if (World && !TDIstSpielwelt(World) && World->GetFirstPlayerController() && mUhr > 8.f)
		{
			if (mPlan->HasField(TEXT("NeuesSpiel")))
			{
				StarteNeuesSpiel(World);
			}
			else
			{
				LadeSpielstand(World);
			}
		}
		else if (TDIstSpielwelt(World))
		{
			// 0.11 (Paket EndlosTest 15.11.: nach einem Plan, der am Ende einen Spielstand laedt, war die Welt beim Planwechsel
			// noch im Wechsel; der naechste Plan mit "NeuesSpiel" lief dann in der alten Welt weiter): neues Spiel nachholen
			if (mPlan->HasField(TEXT("NeuesSpiel")) && World->GetFirstPlayerController() && mUhr > 3.f)
			{
				UE_LOG(LogFicsitTD, Log, TEXT("Autotest: Plan verlangt ein neues Spiel - starte es aus der laufenden Welt"));
				StarteNeuesSpiel(World);
			}
			else if (!mPlan->HasField(TEXT("NeuesSpiel")))
			{
				mPhase = EPhase::Laedt;   // schon im Spiel (z. B. Startparameter)
				mUhr = 0.f;
			}
		}
		break;
	case EPhase::Laedt:
		// 0.76: beim Laden aus dem laufenden Spiel erst die neue Welt abwarten
		if (TDIstSpielwelt(World) && World != mAlteWelt.Get() && World->GetFirstPlayerController() && World->GetFirstPlayerController()->GetPawn())
		{
			if (mUhr > (mPlan->HasField(TEXT("WarteNachLaden")) ? mPlan->GetNumberField(TEXT("WarteNachLaden")) : 20.f))
			{
				Ergebnis(TEXT("Laden"), mPlan->HasField(TEXT("NeuesSpiel")) && !mLadenImPlan ? FString(TEXT("neues Spiel gestartet"))
					: FString(TEXT("Spielstand geladen")), true);
				mPhase = EPhase::Spiel;
				mIndex = mLadenImPlan ? mIndex + 1 : 0;
				mLadenImPlan = false;
				mSchrittBegonnen = false;
			}
		}
		else
		{
			mUhr = 0.f;
		}
		break;
	case EPhase::Spiel:
		if (!TDIstSpielwelt(World))
		{
			break;
		}
		Versorge(World, Dt);
		if (mIndex >= mSchritte.Num())
		{
			Beende(TEXT("alle Schritte"));
			return mPhase != EPhase::Fertig;
		}
		if (!mSchrittBegonnen)
		{
			mSchrittBegonnen = true;
			mSchrittUhr = 0.f;
			mFotoAngefordert = false;
		}
		mSchrittUhr += Dt;
		if (Schritt(World, mSchritte[mIndex]->AsObject(), Dt))
		{
			++mIndex;
			mSchrittBegonnen = false;
		}
		break;
	default:
		break;
	}
	return mPhase != EPhase::Fertig;
}

void UTDAutotest::StarteNeuesSpiel(UWorld* World)
{
	// 0.77 Neustart-Rauchtest: neues Spiel mit dem Sitzungsschalter "FICSIT Tower Defense" (Wert wie im Log einer echten Sitzung)
	const TSharedPtr<FJsonObject> Neu = mPlan->GetObjectField(TEXT("NeuesSpiel"));
	// Optionsnamen wie im Log einer echten Sitzung ("?sessionName=...", AFGGameMode::SessionNameOption ist nicht linkbar)
	// 0.11: "Modus" (Standard 1 = Einsatz, 0 = Aus fuer den Plan ModusAus). Wert ist ein FVariant als Base64:
	// Typ 14 (Int32), Laenge 4, Wert - also DgAAAAQAAAA + Base64 der letzten 4 Byte
	const int32 Modus = Neu->HasField(TEXT("Modus")) ? static_cast<int32>(Neu->GetNumberField(TEXT("Modus"))) : 1;
	// 0.11 (Gegencheck Einsatz, B12): optional "Stufe" (0 nach Startort, 1..4 Erkundung..Albtraum) als zweite Einstellung,
	// SML trennt die Einstellungen mit Komma (USessionSettingsManager::SerializeSettingsToString)
	static const TCHAR* IntWert[] = { TEXT("DgAAAAQAAAAAAAAA"), TEXT("DgAAAAQAAAABAAAA"), TEXT("DgAAAAQAAAACAAAA"), TEXT("DgAAAAQAAAADAAAA"), TEXT("DgAAAAQAAAAEAAAA") };
	FString Einstellungen = FString::Printf(TEXT("FicsitTD.ModusInt=%s"), IntWert[FMath::Clamp(Modus, 0, 4)]);
	if (Neu->HasField(TEXT("Stufe")))
	{
		Einstellungen += FString::Printf(TEXT(",FicsitTD.StufeInt=%s"), IntWert[FMath::Clamp(static_cast<int32>(Neu->GetNumberField(TEXT("Stufe"))), 0, 4)]);
	}
	FString Optionen = FString::Printf(TEXT("?sessionName=Autotest_Neu?SessionSettings=%s?skiponboarding"), *Einstellungen);
	if (Neu->HasField(TEXT("Startort")))
	{
		Optionen += FString::Printf(TEXT("?%s=%s"), AFGGameMode::StartLocationOption, *Neu->GetStringField(TEXT("Startort")));
	}
	// 0.83.1 (Analyse 07.11.: der zufaellige Kernplatz streute die Laeufe staerker als jede Code-Aenderung): fester Platz,
	// Standard 2 (Fels-S8, die meisten Messungen der Kalibrierung); "Kernplatz": "zufall" im Plan erlaubt die Zufallswahl
	const FString Platz = Neu->HasField(TEXT("Kernplatz")) ? Neu->GetStringField(TEXT("Kernplatz")) : FString(TEXT("2"));
	UTDKernplatz::sVorgabePlatz = Platz.Equals(TEXT("zufall"), ESearchCase::IgnoreCase) ? FString() : Platz;
	// 05.12. (K5): im Modus Karten gibt "Karte" die Karte vor (sonst die erste spielbare)
	UTDKernplatz::sVorgabeKarte = Neu->HasField(TEXT("Karte")) ? Neu->GetStringField(TEXT("Karte")) : FString();
	UE_LOG(LogFicsitTD, Log, TEXT("Autotest: neues Spiel %s, Kernplatz %s%s"), *Optionen, *Platz,
		UTDKernplatz::sVorgabeKarte.IsEmpty() ? TEXT("") : *FString::Printf(TEXT(", Karte %s"), *UTDKernplatz::sVorgabeKarte));
	mAlteWelt = TDIstSpielwelt(World) ? World : nullptr;
	SetzeZeitraffer(World, 1.f);
	UGameplayStatics::OpenLevel(World, FName(TEXT("/Game/FactoryGame/Map/GameLevel01/Persistent_Level")), true, Optionen);
	mPhase = EPhase::Laedt;
	mUhr = 0.f;
}

void UTDAutotest::LadeSpielstand(UWorld* World, const FString& NameVorgabe)
{
	const FString Name = NameVorgabe.IsEmpty() ? mPlan->GetStringField(TEXT("Spielstand")) : NameVorgabe;
	UFGSaveSystem* Speicher = UFGSaveSystem::Get(World);
	FSaveHeader Kopf;
	if (!Speicher || !Speicher->LoadSaveGameHeaderSync(Name, Kopf))
	{
		Ergebnis(TEXT("Laden"), FString::Printf(TEXT("Spielstand %s nicht gefunden"), *Name), false);
		Beende(TEXT("Spielstand fehlt"));
		return;
	}
	FLoadSaveFileParameters Parameter;
	Parameter.bEnableAdvancedGameSettings = !mPlan->HasField(TEXT("ErweiterteEinstellungen")) || mPlan->GetBoolField(TEXT("ErweiterteEinstellungen"));
	UE_LOG(LogFicsitTD, Log, TEXT("Autotest: lade Spielstand %s"), *Name);
	mAlteWelt = TDIstSpielwelt(World) ? World : nullptr;
	SetzeZeitraffer(World, 1.f);
	Speicher->LoadSaveFile(Kopf, Parameter, World->GetFirstPlayerController());
	mPhase = EPhase::Laedt;
	mUhr = 0.f;
}

bool UTDAutotest::Schritt(UWorld* World, const TSharedPtr<FJsonObject>& S, float Dt)
{
	if (!S.IsValid())
	{
		return true;
	}
	double Zahl = 0.0;
	FString Wort;
	if (S->TryGetNumberField(TEXT("warte"), Zahl))
	{
		return mSchrittUhr >= Zahl;
	}
	if (!S->HasField(TEXT("wellenlauf")) && S->TryGetNumberField(TEXT("zeitraffer"), Zahl))   // 0.78: "zeitraffer" ist auch Feld des Wellenlaufs
	{
		SetzeZeitraffer(World, FMath::Clamp(static_cast<float>(Zahl), 0.25f, 8.f));
		Ergebnis(TEXT("Zeitraffer"), FString::Printf(TEXT("x%.1f"), Zahl), true);
		return true;
	}
	if (S->TryGetStringField(TEXT("fabrik"), Wort))
	{
		// 16.11. Fabrik-Pruefstand F1: echte Munitionslinie mit Spielgebaeuden und Baendern (TDFabrikPruefstand.cpp)
		ATDDefenseCore* FabrikKern = nullptr;
		for (TActorIterator<ATDDefenseCore> It(World); It && !FabrikKern; ++It)
		{
			FabrikKern = *It;
		}
		TArray<FString> Bericht;
		const bool bOk = TDFabrik::BaueLinie(World, FabrikKern, Wort, S->HasField(TEXT("tuerme")) ? int32(S->GetNumberField(TEXT("tuerme"))) : 4,
			S->HasField(TEXT("level")) ? int32(S->GetNumberField(TEXT("level"))) : 2, S->HasField(TEXT("band")) ? int32(S->GetNumberField(TEXT("band"))) : 1, mFabrik, Bericht,
			S->HasField(TEXT("ketten")) ? int32(S->GetNumberField(TEXT("ketten"))) : 1,
			S->HasField(TEXT("ausbau")) ? int32(S->GetNumberField(TEXT("ausbau"))) : 1);
		Ergebnis(TEXT("Fabrik"), Wort, bOk, FString::Join(Bericht, TEXT(" | ")));
		return true;
	}
	if (S->TryGetStringField(TEXT("kosten"), Wort))
	{
		TDFabrik::SetzeKosten(Wort);   // 17.11. (P11/B6): "frei", "kontingent" oder "echt"
		Ergebnis(TEXT("Fabrik"), TEXT("Kosten ") + Wort, true);
		return true;
	}
	if (S->TryGetStringField(TEXT("strom"), Wort))
	{
		ATDDefenseCore* StromKern = nullptr;
		for (TActorIterator<ATDDefenseCore> It(World); It && !StromKern; ++It)
		{
			StromKern = *It;
		}
		TArray<FString> Bericht;
		const bool bOk = TDFabrik::BaueStrom(World, StromKern, Wort, S->HasField(TEXT("anzahl")) ? int32(S->GetNumberField(TEXT("anzahl"))) : 2, mFabrik, Bericht);
		// 17.11. (Test Fenster1117): ein fehlgeschlagener zweiter Stromschritt (Kohle ohne Forschung) schaltete die Ueberwachung
		// des laufenden Biomasse-Netzes ab - die Sicherung blieb dann aus. Ueberwacht wird, sobald irgendein Kraftwerk steht.
		mStromAktiv = mStromAktiv || bOk;
		Ergebnis(TEXT("Fabrik"), TEXT("Strom ") + Wort, bOk, FString::Join(Bericht, TEXT(" | ")));
		return true;
	}
	if (S->HasField(TEXT("netz")))
	{
		TArray<FString> Bericht;
		const int32 Masten = TDFabrik::VerbindeNetz(World, mFabrik, Bericht);
		Ergebnis(TEXT("Fabrik"), TEXT("Netz verbinden"), true, FString::Printf(TEXT("%d neue Masten"), Masten));
		return true;
	}
	if (S->HasField(TEXT("fabrikbericht")))
	{
		TArray<FString> Zeilen = TDFabrik::Bericht(mFabrik);
		Zeilen.Append(TDFabrik::StromBericht());
		Ergebnis(TEXT("Fabrik-Bericht"), TEXT("Stand der Linie"), mFabrik.Num() > 0, FString::Join(Zeilen, TEXT(" | ")));
		return true;
	}
	if (S->HasField(TEXT("spielersicht")))
	{
		// 16.11. (Nachpruefung B14): Entwicklermodus zur Laufzeit ab- bzw. wieder anschalten
		UTDKernplatz::SetzeSpielersicht(S->GetBoolField(TEXT("spielersicht")));
		Ergebnis(TEXT("Spielersicht"), UTDKernplatz::IstSpielersicht() ? TEXT("an") : TEXT("aus"), true,
			UTDKernplatz::Entwicklermodus() ? TEXT("Entwicklermodus an") : TEXT("Entwicklermodus aus"));
		return true;
	}
	if (S->TryGetStringField(TEXT("befehl"), Wort))
	{
		mSender->Antworten.Reset();
		AChatCommandSubsystem* Befehle = AChatCommandSubsystem::Get(World);
		const EExecutionStatus Status = Befehle ? Befehle->RunChatCommand(Wort, mSender) : EExecutionStatus::UNCOMPLETED;
		bool bOk = Status == EExecutionStatus::COMPLETED;
		// 16.11.: optional "antwortEnthaelt" - die Antwort muss diesen Text enthalten (z. B. Ablehnung ohne Entwicklermodus)
		FString Erwartet;
		// 23.11.: bei englischer Spielsprache gilt "antwortEnthaeltEn", falls angegeben (Chattexte folgen der Sprache)
		if ((TDSprache::Englisch() && S->TryGetStringField(TEXT("antwortEnthaeltEn"), Erwartet)) || S->TryGetStringField(TEXT("antwortEnthaelt"), Erwartet))
		{
			bOk = bOk && mSender->Antworten.ContainsByPredicate([&Erwartet](const FString& A) { return A.Contains(Erwartet); });
		}
		Ergebnis(TEXT("Befehl"), TEXT("/") + Wort, bOk, bOk ? TEXT("ausgefuehrt") : TEXT("nicht ausgefuehrt"), mSender->Antworten);
		return true;
	}
	if (S->TryGetStringField(TEXT("warteBis"), Wort))
	{
		const UTDWaveSubsystem* Waves = World->GetSubsystem<UTDWaveSubsystem>();
		const bool bLaeuft = Waves && Waves->LaeuftWelle();
		// 0.11: "EinsatzAktiv" fuer den Plan Endlos (der Kernplatz startet den Einsatz erst nach dem Netz)
		const UTDEinsatzSubsystem* EinsatzWarte = World->GetSubsystem<UTDEinsatzSubsystem>();
		// 0.14 (E3, Zwei-Instanzen-Test): "Mitspieler" = ein zweiter Spieler ist verbunden; "ZustandWelle"/"ZustandAufbau" lesen den
		// replizierten Zustand und gelten deshalb auch auf dem Rechner eines Mitspielers
		const ATDZustand* ZustandWarte = ATDZustand::Get(World);
		// 0.14 (E5): "Pruefung" wartet, bis die Pruefung desselben Schritts besteht ("pruefe" und ihre Felder, z. B.
		// Spiegel/feld/soll) - damit stimmen sich Host- und Mitspieler-Plan ueber den uebertragenen Zustand ab
		FString WarteIst;
		const bool bErreicht = Wort == TEXT("Pruefung") ? Pruefe(World, S, WarteIst)
			: Wort == TEXT("WelleLaeuft") ? bLaeuft
			: Wort == TEXT("Mitspieler") ? (ZustandWarte && ZustandWarte->mSpieler >= 2)
			: Wort == TEXT("ZustandWelle") ? (ZustandWarte && ZustandWarte->mLauf == 2)
			: Wort == TEXT("ZustandAufbau") ? (ZustandWarte && ZustandWarte->mLauf == 1)
			// 0.14 (E4): "TurmZiel" = irgendein Turm hat ein Ziel (beim Mitspieler aus dem uebertragenen Stand)
			: Wort == TEXT("TurmZiel") ? TDTestTurmMitZiel(World)
			: Wort == TEXT("EinsatzAktiv") ? (EinsatzWarte && EinsatzWarte->IstAktiv())
			: Wort == TEXT("BohrungVorbei") ? (Waves && !Waves->IstBohrung())   // 0.12-dev Freies Spiel mit Abwehr
			: !bLaeuft;
		// Befund Testfenster 4: bei "Pruefung" gehoert "max" zur Pruefung (Obergrenze des Werts) - die Frist steht dort in "zeit"
		const double Max = Wort == TEXT("Pruefung") ? (S->HasField(TEXT("zeit")) ? S->GetNumberField(TEXT("zeit")) : 120.0)
			: S->HasField(TEXT("max")) ? S->GetNumberField(TEXT("max")) : 300.0;
		if (bErreicht || mSchrittUhr >= Max)
		{
			const FString WarteName = Wort == TEXT("Pruefung") ? FString::Printf(TEXT("Pruefung %s%s%s"), *S->GetStringField(TEXT("pruefe")),
				S->HasField(TEXT("feld")) ? TEXT(" ") : TEXT(""), S->HasField(TEXT("feld")) ? *S->GetStringField(TEXT("feld")) : TEXT("")) : Wort;
			Ergebnis(TEXT("Warten"), WarteName, bErreicht, FString::Printf(TEXT("%.0f s%s%s%s"), mSchrittUhr, bErreicht ? TEXT("") : TEXT(", nicht erreicht"),
				WarteIst.IsEmpty() ? TEXT("") : TEXT(" - "), *WarteIst.Left(160)));
			return true;
		}
		return false;
	}
	if (S->TryGetStringField(TEXT("pruefe"), Wort))
	{
		FString Ist;
		const bool bOk = Pruefe(World, S, Ist);
		Ergebnis(TEXT("Pruefung"), S->HasField(TEXT("text")) ? S->GetStringField(TEXT("text")) : Wort, bOk, Ist);
		return true;
	}
	if (S->HasField(TEXT("ueberblick")))
	{
		// 0.78: fuer Fotos die Figur schraeg ueber den Kern stellen und auf ihn blicken (Test 0.78: Turm stand im Bild)
		ATDDefenseCore* Kern = nullptr;
		for (TActorIterator<ATDDefenseCore> It(World); It && !Kern; ++It)
		{
			Kern = *It;
		}
		APlayerController* PC = World->GetFirstPlayerController();
		APawn* Figur = PC ? PC->GetPawn() : nullptr;
		if (Kern && Figur)
		{
			const FVector Ort = Kern->GetActorLocation() + FVector(-3500.f, -1500.f, 2500.f);
			Figur->SetActorLocation(Ort, false, nullptr, ETeleportType::TeleportPhysics);
			PC->SetControlRotation((Kern->GetActorLocation() - Ort).Rotation());
		}
		Ergebnis(TEXT("Ueberblick"), TEXT("Figur über dem Kern"), Kern && Figur);
		return true;
	}
	if (S->TryGetStringField(TEXT("stelle"), Wort))
	{
		// 0.10.2 (Screenshots): Figur neben einen Turm ("*" = irgendeiner) auf den Boden stellen, Blick zum Turm.
		// "abstand" in m (Standard 9), "winkel" in Grad um den Turm (Standard 0)
		// "gegner": waehrend der Welle den Turm, der den Wellengegnern am naechsten steht; die Figur steht hinter ihm und blickt zu den Gegnern
		// Optik-Durchgang 16.11.2026: auch "Tor" (ATDGate); Standplatz wird gesucht (siehe unten)
		AActor* Turm = nullptr;
		bool bGegner = false;
		FVector GegnerMitte = FVector::ZeroVector;
		if (Wort == TEXT("gegner"))
		{
			int32 Anzahl = 0;
			for (TActorIterator<AFGCreature> It(World); It; ++It)
			{
				if (It->Tags.Contains(TEXT("FicsitTD")) && !It->IsPendingKillPending())
				{
					GegnerMitte += It->GetActorLocation();
					++Anzahl;
				}
			}
			if (Anzahl > 0)
			{
				GegnerMitte /= Anzahl;
				bGegner = true;
				float Beste = TNumericLimits<float>::Max();
				for (TActorIterator<ATDTurretBase> It(World); It; ++It)
				{
					const float D = FVector::DistSquared(It->GetActorLocation(), GegnerMitte);
					if (D < Beste)
					{
						Beste = D;
						Turm = *It;
					}
				}
			}
		}
		else if (Wort == TEXT("Tor"))
		{
			for (TActorIterator<ATDGate> It(World); It && !Turm; ++It)
			{
				Turm = *It;
			}
		}
		else if (Wort.StartsWith(TEXT("Build_")))
		{
			// Optik-Durchgang 16.11.2026 (P4): Spielgebaeude nach Klassenname (z. B. Build_ConstructorMk1)
			for (TActorIterator<AFGBuildable> It(World); It && !Turm; ++It)
			{
				if (It->GetClass()->GetName().StartsWith(Wort))
				{
					Turm = *It;
				}
			}
		}
		else
		{
			Turm = TDTestTurm(World, Wort);
		}
		APlayerController* PC = World->GetFirstPlayerController();
		ACharacter* Figur = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
		bool bBoden = false;
		if (Turm && Figur)
		{
			const float Abstand = (S->HasField(TEXT("abstand")) ? static_cast<float>(S->GetNumberField(TEXT("abstand"))) : 9.f) * 100.f;
			float Winkel = S->HasField(TEXT("winkel")) ? static_cast<float>(S->GetNumberField(TEXT("winkel"))) : 0.f;
			const FVector Mitte = Turm->GetActorLocation();
			if (bGegner)
			{
				// hinter den Turm (von den Gegnern aus gesehen), seitlich versetzt um "winkel"
				Winkel += (Mitte - GegnerMitte).GetSafeNormal2D().Rotation().Yaw;
			}
			// Optik-Durchgang 16.11.2026 (Drohnenplatz-Foto zeigte nur Himmel): mit "suchen": true den Standplatz reihum in
			// 30-Grad-Schritten suchen, bis der Boden frei von Gebaeuden ist und hoechstens 4 m ueber/unter dem Fuss des Baus liegt;
			// sonst der erste Bodentreffer. Ohne "suchen" wie bisher genau ein Versuch unter "winkel".
			FVector Ort = Mitte + FRotator(0.f, Winkel, 0.f).RotateVector(FVector(Abstand, 0.f, 0.f));
			FCollisionQueryParams Abfrage(TEXT("TDStelle"), false, Figur);
			const int32 Versuche = S->HasField(TEXT("suchen")) && S->GetBoolField(TEXT("suchen")) ? 12 : 1;
			bool bErster = true;
			for (int32 Versuch = 0; Versuch < Versuche; ++Versuch)
			{
				const FVector Probe = Mitte + FRotator(0.f, Winkel + Versuch * 30.f, 0.f).RotateVector(FVector(Abstand, 0.f, 0.f));
				FHitResult Treffer;
				if (!World->LineTraceSingleByChannel(Treffer, Probe + FVector(0.f, 0.f, 3000.f), Probe - FVector(0.f, 0.f, 5000.f), ECC_Visibility, Abfrage))
				{
					continue;
				}
				const FVector Stand = Treffer.ImpactPoint + FVector(0.f, 0.f, Figur->GetSimpleCollisionHalfHeight() + 5.f);
				const bool bFrei = !Cast<AFGBuildable>(Treffer.GetActor()) && FMath::Abs(Treffer.ImpactPoint.Z - Mitte.Z) <= 400.f;
				if (bErster || bFrei)
				{
					Ort = Stand;
					bBoden = true;
					bErster = false;
				}
				if (bFrei)
				{
					break;
				}
			}
			if (Figur->GetCharacterMovement())
			{
				Figur->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
			}
			Figur->SetActorLocation(Ort, false, nullptr, ETeleportType::TeleportPhysics);
			// 21.11. (Optik-Stufen, Bericht A3): "blickhoehe" in m ueber dem Fuss des Baus, damit hohe Tuerme ganz ins Bild passen
			const float BlickHoehe = S->HasField(TEXT("blickhoehe")) ? static_cast<float>(S->GetNumberField(TEXT("blickhoehe"))) * 100.f : 250.f;
			const FVector Ziel = bGegner ? GegnerMitte + FVector(0.f, 0.f, 100.f) : Mitte + FVector(0.f, 0.f, BlickHoehe);
			const FRotator Blick = (Ziel - Ort).Rotation();
			PC->SetControlRotation(Blick);
			Figur->SetActorRotation(FRotator(0.f, Blick.Yaw, 0.f));
		}
		Ergebnis(TEXT("Spieler"), FString::Printf(TEXT("stelle %s"), *Wort), Turm && Figur && bBoden,
			!Turm ? FString(bGegner || Wort != TEXT("gegner") ? TEXT("kein Turm") : TEXT("keine Wellengegner")) : bBoden
			? FString::Printf(TEXT("neben %s%s"), *Turm->GetName(), bGegner ? *FString::Printf(TEXT(", Gegner in %.0f m"), FVector::Dist(Turm->GetActorLocation(), GegnerMitte) / 100.f) : TEXT(""))
			: FString(TEXT("kein Boden gefunden")));
		return true;
	}
	const TSharedPtr<FJsonObject>* BalanceWerte = nullptr;
	if (S->TryGetObjectField(TEXT("balance"), BalanceWerte))
	{
		// 0.78.2: Balance-Werte fuer den A/B-Versuch setzen (gelten bis zum naechsten Laden der Datei)
		TArray<FString> Teile;
		bool bAlle = true;
		for (const TPair<FString, TSharedPtr<FJsonValue>>& V : (*BalanceWerte)->Values)
		{
			const bool bOk = TDBalance::SetzeTest(V.Key, static_cast<float>(V.Value->AsNumber()));
			bAlle &= bOk;
			Teile.Add(FString::Printf(TEXT("%s=%g%s"), *V.Key, V.Value->AsNumber(), bOk ? TEXT("") : TEXT(" (unbekannt)")));
		}
		// 0.12 E1: der Shop-Prototyp richtet seine Hooks erst ein, wenn sein Schalter gesetzt wird
		TDShop::StelleHooksSicher();
		Ergebnis(TEXT("Pruefstand"), TEXT("Balance ") + FString::Join(Teile, TEXT(", ")), bAlle);
		return true;
	}
	if (S->TryGetStringField(TEXT("shopkauf"), Wort))
	{
		// 0.12 E1 (Shop-Prototyp): Posten des Mods am gebauten AWESOME-Shop kaufen - dieselbe Funktion, die das Shop-Fenster ruft.
		// "anzahl" = Stueck in einem Kauf (Frage 4), "erwartet": false fuer einen Kauf, der abgelehnt werden soll
		AFGBuildableResourceSinkShop* Shop = nullptr;
		for (TActorIterator<AFGBuildableResourceSinkShop> It(World); It && !Shop; ++It)
		{
			Shop = *It;
		}
		APlayerController* PC = World->GetFirstPlayerController();
		// 30.11. (Gegencheck 0.14 F1/F2/L1): "spieler" N = Kauf mit dem Inventar des N-ten Spielers (2 = Mitspieler, wie der Shop
		// es auf dem Server fuer ihn aufruft)
		if (S->HasField(TEXT("spieler")))
		{
			int32 Nr = 0;
			const int32 Soll = static_cast<int32>(S->GetNumberField(TEXT("spieler")));
			for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
			{
				if (++Nr == Soll)
				{
					PC = It->Get();
				}
			}
		}
		AFGCharacterPlayer* Figur = PC ? Cast<AFGCharacterPlayer>(PC->GetPawn()) : nullptr;
		UFGInventoryComponent* Inventar = Figur ? Figur->GetInventory() : nullptr;
		UClass* Posten = TDShop::Posten(Wort);
		UClass* Coupon = LoadClass<UFGItemDescriptor>(nullptr, TEXT("/Game/FactoryGame/Resource/Parts/ResourceSinkCoupon/Desc_ResourceSinkCoupon.Desc_ResourceSinkCoupon_C"));
		const int32 Stueck = S->HasField(TEXT("anzahl")) ? static_cast<int32>(S->GetNumberField(TEXT("anzahl"))) : 1;
		const bool bSoll = !S->HasField(TEXT("erwartet")) || S->GetBoolField(TEXT("erwartet"));
		if (!Shop || !Inventar || !Posten)
		{
			Ergebnis(TEXT("Shop"), TEXT("kaufe ") + Wort, false, !Shop ? TEXT("kein AWESOME-Shop gebaut") : !Posten ? TEXT("Posten nicht gefunden (Asset fehlt)") : TEXT("kein Spielerinventar"));
			return true;
		}
		TArray<TSubclassOf<UFGSchematic>> Liste;
		for (int32 i = 0; i < Stueck; ++i)
		{
			Liste.Add(Posten);
		}
		const int32 Vorher = Coupon ? Inventar->GetNumItems(Coupon) : -1;
		const int32 PreisVorher = TDShop::LiesPreis(Posten);
		const bool bGekauft = Shop->PurchaseResourceSinkSchematics(Inventar, Liste);
		const int32 Nachher = Coupon ? Inventar->GetNumItems(Coupon) : -1;
		Ergebnis(TEXT("Shop"), FString::Printf(TEXT("kaufe %d x %s"), Stueck, *Wort), bGekauft == bSoll,
			FString::Printf(TEXT("%s, Coupons %d -> %d, Preis im Posten %d -> %d"), bGekauft ? TEXT("gekauft") : TEXT("abgelehnt"), Vorher, Nachher, PreisVorher, TDShop::LiesPreis(Posten)));
		return true;
	}
	if (S->HasField(TEXT("stromfrei")))
	{
		AFGGameState* Zustand = World->GetGameState<AFGGameState>();
		if (Zustand)
		{
			Zustand->SetCheatNoPower(S->GetBoolField(TEXT("stromfrei")));
		}
		Ergebnis(TEXT("Pruefstand"), TEXT("Strom frei"), Zustand != nullptr);
		return true;
	}
	// 23.11. (Marius, Stromzweig): {"kraftwerk": "<Brennstoff-Klasse>", "menge": 50, "soll": 325} - naechstes Brennstoff-Kraftwerk
	// zum Kern befuellen, laden und die Leistung pruefen (TDStrom.cpp: MW je Brennstoff)
	if (S->TryGetStringField(TEXT("kraftwerk"), Wort))
	{
		ATDDefenseCore* KernK = nullptr;
		for (TActorIterator<ATDDefenseCore> It(World); It && !KernK; ++It)
		{
			KernK = *It;
		}
		UClass* Brennstoff = LoadClass<UFGItemDescriptor>(nullptr, *Wort);
		const int32 Menge = S->HasField(TEXT("menge")) ? static_cast<int32>(S->GetNumberField(TEXT("menge"))) : 10;
		FString Text;
		const float MW = FTDStrom::TestBefuelle(World, KernK ? KernK->GetActorLocation() : FVector::ZeroVector, Brennstoff, Menge, Text);
		const float Soll = S->HasField(TEXT("soll")) ? static_cast<float>(S->GetNumberField(TEXT("soll"))) : -1.f;
		const bool bOk = MW >= 0.f && (Soll < 0.f || FMath::Abs(MW - Soll) <= 1.f);
		Ergebnis(TEXT("Kraftwerk"), S->HasField(TEXT("text")) ? S->GetStringField(TEXT("text")) : Wort, bOk, Text);
		return true;
	}
	if (S->TryGetStringField(TEXT("baue"), Wort))
	{
		// Pruefstand: Tuerme direkt auf freie Plaetze der Plattform setzen (8-m-Raster um den Kern, ohne Kontingent)
		ATDDefenseCore* Kern = nullptr;
		for (TActorIterator<ATDDefenseCore> It(World); It && !Kern; ++It)
		{
			Kern = *It;
		}
		static const TMap<FString, FString> Ordner = { { TEXT("Bolzenturm"), TEXT("BoltTurret") }, { TEXT("Gewehrturm"), TEXT("GunTurret") },
			{ TEXT("Teslaspule"), TEXT("TeslaCoil") }, { TEXT("Flammenwerfer"), TEXT("FlameTurret") }, { TEXT("Nobelisk-Werfer"), TEXT("NobeliskLauncher") },
			{ TEXT("Tor"), TEXT("Gate") }, { TEXT("Lockfeuer"), TEXT("LureBeacon") }, { TEXT("Oelschlick"), TEXT("SlickPlate") },   // 0.81 passive Bauten P1
			{ TEXT("Elektrozaun"), TEXT("ConductorWall") }, { TEXT("Funkmast"), TEXT("RadioMast") }, { TEXT("Schildgenerator"), TEXT("ShieldGenerator") }, { TEXT("Himmelsturm"), TEXT("FlakTurret") }, { TEXT("Stoerfeld"), TEXT("FieldProjector") }, { TEXT("Singularitaet"), TEXT("SingularityLauncher") }, { TEXT("Dimensionslager"), TEXT("DimensionalDepot") }, { TEXT("Drohnenplatz"), TEXT("DronePort") } };   // 0.83 Bauten P2/P3, 0.9.3 Drohnenplatz
		const FString* O = Ordner.Find(Wort);
		UClass* Klasse = O ? LoadClass<AFGBuildable>(nullptr, *FString::Printf(TEXT("/FicsitTD/Buildings/%s/Build_TD_%s.Build_TD_%s_C"), **O, **O, **O)) : nullptr;
		// Optik-Durchgang 16.11.2026 (P4): Spielgebaeude als Vergleich im selben Licht, "klasse": voller Klassenpfad
		// (z. B. /Game/FactoryGame/Buildable/Factory/ConstructorMk1/Build_ConstructorMk1.Build_ConstructorMk1_C)
		if (!Klasse && S->HasField(TEXT("klasse")))
		{
			Klasse = LoadClass<AFGBuildable>(nullptr, *S->GetStringField(TEXT("klasse")));
		}
		UClass* BauRezept = O ? LoadClass<UFGRecipe>(nullptr, *FString::Printf(TEXT("/FicsitTD/Buildings/%s/Recipe_TD_%s.Recipe_TD_%s_C"), **O, **O, **O)) : nullptr;
		// 0.12 E1: Spielgebaeude ueber "klasse" bekommen ihr Bau-Rezept ueber "baurezept" (voller Klassenpfad), z. B. der AWESOME-Shop
		if (!BauRezept && S->HasField(TEXT("baurezept")))
		{
			BauRezept = LoadClass<UFGRecipe>(nullptr, *S->GetStringField(TEXT("baurezept")));
		}
		UClass* Munition = O && S->HasField(TEXT("rezept")) ? LoadClass<UFGRecipe>(nullptr, *FString::Printf(TEXT("/FicsitTD/Buildings/%s/%s.%s_C"), **O,
			*S->GetStringField(TEXT("rezept")), *S->GetStringField(TEXT("rezept")))) : nullptr;
		AFGBuildableSubsystem* Bau = AFGBuildableSubsystem::Get(World);
		const int32 Anzahl = S->HasField(TEXT("anzahl")) ? static_cast<int32>(S->GetNumberField(TEXT("anzahl"))) : 1;
		const int32 Level = S->HasField(TEXT("level")) ? static_cast<int32>(S->GetNumberField(TEXT("level"))) : 1;
		// Plaetze: Ring um den Kern im 8-m-Raster, abwechselnd die Seiten, damit sich die Tuerme verteilen.
		// 0.78.1 (Pruefstand: Flammenwerfer auf 16 m hatte nur 32 % Zeit mit Ziel): "ring": "innen" nimmt den 8-m-Ring
		// 0.9.3a: Kern 16 x 16 m (Kante 8,1 m) -> innerer Ring von 8 auf 12 m, aeusserer von 16 auf 20 m (Plattform 48 m, Kante 24 m)
		static const FVector2D Aussen[] = { {20, 0}, {-20, 0}, {0, 20}, {0, -20}, {20, 20}, {-20, -20}, {20, -20}, {-20, 20}, {10, 20}, {-10, -20}, {20, 10}, {-20, -10},
			{-10, 20}, {10, -20}, {-20, 10}, {20, -10} };
		static const FVector2D Innen[] = { {0, 12}, {0, -12}, {12, 0}, {-12, 0}, {12, 12}, {-12, -12}, {12, -12}, {-12, 12} };
		const bool bInnen = S->HasField(TEXT("ring")) && S->GetStringField(TEXT("ring")) == TEXT("innen");
		const FVector2D* Raster = bInnen ? Innen : Aussen;
		const int32 Plaetze = bInnen ? UE_ARRAY_COUNT(Innen) : UE_ARRAY_COUNT(Aussen);
		uint32& Belegt = bInnen ? mBelegtInnen : mBelegtAussen;
		// 0.9.4 (Nachtest094: Stoerfeld und Zaun 0 gebaut): direkt nach dem Spielstart ist das Netz noch nicht fertig, die Fronten sind
		// ungeprueft und haben keinen Weg. Das Spiel sucht sie alle 15 s neu -> bis 90 s auf einen Frontweg warten.
		if (S->HasField(TEXT("ring")) && S->GetStringField(TEXT("ring")) == TEXT("weg") && mSchrittUhr < 90.f)
		{
			bool bWegDa = false;
			if (UTDWaveSubsystem* Waves = World->GetSubsystem<UTDWaveSubsystem>())
			{
				for (const FTDFront& Fr : Waves->GetFronten())
				{
					bWegDa |= Fr.Punkte.Num() >= 2;
				}
			}
			if (!bWegDa)
			{
				return false;
			}
		}
		int32 Gebaut = 0, RezeptFehler = 0;
		// 06.12. (K8, Karte-Pruefstand): "plaetze": true verteilt die Anzahl gleichmaessig ueber die freien Turmplaetze der Karte
		// (Reihenfolge der Zellen, gleiche Abstaende), so mischen sich die Turmarten mehrerer baue-Schritte ueber die ganze Karte
		TArray<FIntPoint> FreiePlaetze;
		if (Kern && S->HasField(TEXT("plaetze")) && S->GetBoolField(TEXT("plaetze")))
		{
			TDKartenPlaetze::Veraltet();
			for (int32 y = 0; y < 96; ++y)
			{
				for (int32 x = 0; x < 96; ++x)
				{
					if (TDKartenPlaetze::Art(Kern, FIntPoint(x, y)) == TEXT('T') && !TDKartenPlaetze::TurmAuf(Kern, FIntPoint(x, y)))
					{
						FreiePlaetze.Add(FIntPoint(x, y));
					}
				}
			}
			UE_LOG(LogFicsitTD, Log, TEXT("Autotest: %d freie Turmplaetze fuer %d %s"), FreiePlaetze.Num(), Anzahl, *Wort);
		}
		const bool bPlaetze = S->HasField(TEXT("plaetze")) && S->GetBoolField(TEXT("plaetze"));
		// 0.9.1 (Pruefung091: Oelschlick lag auf dem Ring neben dem Weg, nie ein Gegner darauf): "ring": "weg" setzt den Bau auf den
		// Weg der ersten aktiven Front, 18 m vom Kern und dann je 10 m weiter nach aussen
		const bool bWeg = S->HasField(TEXT("ring")) && S->GetStringField(TEXT("ring")) == TEXT("weg");
		const TArray<FVector>* WegPunkte = nullptr;
		if (bWeg)
		{
			if (UTDWaveSubsystem* Waves = World->GetSubsystem<UTDWaveSubsystem>())
			{
				for (const FTDFront& Fr : Waves->GetFronten())
				{
					if (Fr.Punkte.Num() >= 2) { WegPunkte = &Fr.Punkte; break; }
				}
			}
		}
		// 06.12. (K8, Karte-Flieger: Himmelsturm nach 20 Bolzentuermen 0 gebaut): "zelle" braucht keinen freien Ringplatz
		const bool bZelle = S->HasField(TEXT("zelle"));
		// 16.12.2026 (Nachmessung: Gewehr-Tesla fiel W11/W16 statt W26 im Modell): das feste Raster stellte Tuerme ohne Blick auf die Front,
		// auf Fels-S8 (Front Nordwest) erreichte derselbe Turm je nach Platz 0 bis 75 m Gegnerweg, 3 von 5 Teslas standen abseits.
		// Ein guter Spieler stellt Tuerme an den Weg: Tuerme (ATDTurretBase) nehmen jetzt den freien Ringplatz mit dem meisten Weg der
		// aktiven Fronten in ihrer Reichweite (gleich viel -> Rasterreihenfolge). "platzwahl": "raster" behaelt die alte Reihenfolge,
		// andere Bauten (Tor, Lockfeuer ...) und Laeufe ohne Frontweg nehmen ebenfalls die Rasterreihenfolge.
		const bool bRingBau = !bWeg && !bPlaetze && !bZelle && !S->HasField(TEXT("winkel"));
		const bool bFrontWahl = bRingBau && Klasse && Klasse->IsChildOf(ATDTurretBase::StaticClass())
			&& !(S->HasField(TEXT("platzwahl")) && S->GetStringField(TEXT("platzwahl")) == TEXT("raster"));
		// 17.12.2026 (Marius nach Front-Messung: "schwaechste Front zuerst"): die Summe der Wegmeter zog neue Tuerme zur alten Front, in W11
		// kamen 24 von 30 Gegnern der neuen Front durch. Jetzt zaehlt je Front, wie viele Wegmeter die stehenden Tuerme schon in Reichweite
		// haben; ein neuer Turm nimmt den Platz mit dem meisten Weg der schwaechsten Front (gleich viel -> meister Weg aller Fronten).
		// Erreicht kein freier Platz die schwaechste Front, gilt wieder die Summe.
		TArray<TArray<FVector2D>> WegJeFront;   // Weg je aktiver Front in 1-m-Schritten bis 120 m um den Kern, relativ zum Kern (cm)
		TArray<int32> Abdeckung;                // Wegmeter je Front in Reichweite der schon stehenden Tuerme
		float Reichweite = 0.f;
		int32 AktivFronten = 0;
		if (bFrontWahl && Kern)
		{
			Reichweite = TDBalance::Wert(FString::Printf(TEXT("Tuerme.%s.Reichweite"), *Wort), 0.f);
			// Levelbonus wie im gebauten Turm (LevelWertBis fragt nur Stufen mit Standardwert ab, sonst warnt die Balance je fehlendem Schluessel)
			const ATDTurretBase* Vorlage = Klasse->GetDefaultObject<ATDTurretBase>();
			const float Bonus = Vorlage ? Vorlage->LevelWertBis(Level, TEXT("Reichweite")) : 0.f;
			Reichweite *= (1.f + Bonus) * 100.f;
			if (UTDWaveSubsystem* Waves = World->GetSubsystem<UTDWaveSubsystem>())
			{
				const TArray<FTDFront>& Fronten = Waves->GetFronten();
				AktivFronten = FMath::Min(Waves->AktiveFrontenFuer(Waves->GetWelle() + 1), Fronten.Num());
				const FVector Mitte = Kern->GetActorLocation();
				WegJeFront.SetNum(AktivFronten);
				Abdeckung.Init(0, AktivFronten);
				for (int32 f = 0; f < AktivFronten; ++f)
				{
					const TArray<FVector>& P = Fronten[f].Punkte;
					for (int32 p = 0; p + 1 < P.Num(); ++p)
					{
						const int32 Schritte = FMath::Max(1, FMath::CeilToInt(FVector::Dist2D(P[p], P[p + 1]) / 100.f));
						for (int32 k = 0; k < Schritte; ++k)
						{
							const FVector Q = FMath::Lerp(P[p], P[p + 1], float(k) / Schritte) - Mitte;
							if (Q.Size2D() <= 12000.f)
							{
								WegJeFront[f].Add(FVector2D(Q.X, Q.Y));
							}
						}
					}
				}
				// Abdeckung der stehenden Tuerme (nur um diesen Kern, mit ihrer echten Reichweite samt Level und Funkmast)
				for (TActorIterator<ATDTurretBase> It(World); It; ++It)
				{
					const FVector2D T = FVector2D(It->GetActorLocation() - Mitte);
					if (T.Size() > 10000.f)
					{
						continue;
					}
					const float R2 = FMath::Square(It->GetReichweite());
					for (int32 f = 0; f < AktivFronten; ++f)
					{
						for (const FVector2D& Q : WegJeFront[f])
						{
							Abdeckung[f] += FVector2D::DistSquared(Q, T) <= R2 ? 1 : 0;
						}
					}
				}
			}
		}
		// 19.12.2026 (Mess-Basis, Gewehr-Flamme-Mess zweimal: der Flammenwerfer nach W20 auf Ringplatz (12, -12) schloss auf Fels-S8
		// den letzten Weg zum Kern, ab W21 nur noch Teilwege, 178 Nachzuegler versetzt): ein Spieler bekommt dort ein rotes Hologramm
		// (Wegpruefung K4, TDLebensadern.cpp). Der Pruefstand ueberspringt jetzt wie der Spieler jeden Ringplatz, dessen Freiraum
		// (Klarraum des Turms) die letzte Lebensader schneiden wuerde.
		UTDWaveSubsystem* WavesSperre = (bRingBau && Kern && Klasse && Klasse->IsChildOf(ATDTurretBase::StaticClass())) ? World->GetSubsystem<UTDWaveSubsystem>() : nullptr;
		FBox Freiraum(ForceInit);
		if (WavesSperre)
		{
			TArray<FFGClearanceData> Klar;
			Klasse->GetDefaultObject<ATDTurretBase>()->GetClearanceData_Implementation(Klar);
			for (const FFGClearanceData& K : Klar)
			{
				Freiraum += K.GetTransformedClearanceBox();
			}
		}
		auto WaehlePlatz = [&]() -> int32
		{
			// schwaechste Front: am wenigsten Wegmeter in Reichweite, gleich viel -> die neuere
			int32 Schwach = -1;
			for (int32 f = 0; f < Abdeckung.Num(); ++f)
			{
				if (Schwach < 0 || Abdeckung[f] <= Abdeckung[Schwach])
				{
					Schwach = f;
				}
			}
			const float R2 = Reichweite * Reichweite;
			auto WegVon = [&](int32 k, int32 f) -> int32
			{
				int32 Weg = 0;
				const FVector2D Pl = Raster[k] * 100.f;
				for (const FVector2D& Q : WegJeFront[f])
				{
					Weg += FVector2D::DistSquared(Q, Pl) <= R2 ? 1 : 0;
				}
				return Weg;
			};
			int32 Best = -1;
			int32 BestSchwach = -1;
			int32 BestWeg = -1;
			for (int32 k = 0; k < Plaetze; ++k)
			{
				if (Belegt & (1u << k))
				{
					continue;
				}
				if (WavesSperre && Freiraum.IsValid)
				{
					int32 Geschnitten = 0, Gueltig = 0;
					const FBox Kasten = Freiraum.ShiftBy(Kern->GetActorLocation() + FVector(Raster[k].X * 100.f, Raster[k].Y * 100.f, 0.f));
					if (WavesSperre->WuerdeAbriegeln(Kasten, &Geschnitten, &Gueltig))
					{
						UE_LOG(LogFicsitTD, Log, TEXT("Autotest: %s nicht auf Ringplatz (%.0f, %.0f): wuerde den letzten Weg zum Kern schliessen (Lebensadern %d von %d geschnitten, wie rotes Hologramm)"),
							*Wort, Raster[k].X, Raster[k].Y, Geschnitten, Gueltig);
						continue;
					}
				}
				int32 Weg = 0;
				int32 WegSchwach = 0;
				if (Reichweite > 0.f)
				{
					for (int32 f = 0; f < WegJeFront.Num(); ++f)
					{
						const int32 W = WegVon(k, f);
						Weg += W;
						WegSchwach = f == Schwach ? W : WegSchwach;
					}
				}
				if (WegSchwach > BestSchwach || (WegSchwach == BestSchwach && Weg > BestWeg))
				{
					Best = k;
					BestSchwach = WegSchwach;
					BestWeg = Weg;
				}
			}
			if (Best >= 0 && bFrontWahl)
			{
				FString Vorher;
				for (int32 f = 0; f < Abdeckung.Num(); ++f)
				{
					Vorher += FString::Printf(TEXT("%s%d"), f ? TEXT("/") : TEXT(""), Abdeckung[f]);
				}
				UE_LOG(LogFicsitTD, Log, TEXT("Autotest: %s auf Ringplatz (%.0f, %.0f): %d m Weg von %d aktiven Fronten in %.0f m Reichweite, schwaechste Front %d (%d m davon, Abdeckung vorher %s m)"),
					*Wort, Raster[Best].X, Raster[Best].Y, BestWeg, AktivFronten, Reichweite / 100.f, Schwach + 1, FMath::Max(BestSchwach, 0), *Vorher);
				// der neue Turm deckt ab jetzt mit
				for (int32 f = 0; f < Abdeckung.Num(); ++f)
				{
					Abdeckung[f] += Reichweite > 0.f ? WegVon(Best, f) : 0;
				}
			}
			return Best;
		};
		for (int32 i = 0; i < Anzahl && Kern && Klasse && Bau; ++i)
		{
			const int32 Platz = bRingBau ? WaehlePlatz() : 0;
			if (bRingBau && Platz < 0)
			{
				break;
			}
			if (bRingBau)
			{
				Belegt |= 1u << Platz;
			}
			FVector Ort = Kern->GetActorLocation() + FVector(Raster[Platz].X * 100.f, Raster[Platz].Y * 100.f, 0.f);
			FRotator Dreh = FRotator::ZeroRotator;
			// 05.12. (K6): "zelle": [x, y] setzt den Bau auf die Mitte dieses Kartenplatzes (Blockhoehe)
			const TArray<TSharedPtr<FJsonValue>>* BauZelle = nullptr;
			if (bPlaetze)
			{
				if (FreiePlaetze.Num() == 0)
				{
					break;
				}
				const int32 Idx = FMath::Clamp(FMath::FloorToInt((i + 0.5f) * FreiePlaetze.Num() / float(Anzahl)), 0, FreiePlaetze.Num() - 1);
				Ort = TDKartenPlaetze::Mitte(Kern, FreiePlaetze[Idx]);
			}
			else
			if (S->TryGetArrayField(TEXT("zelle"), BauZelle) && BauZelle->Num() == 2)
			{
				Ort = TDKartenPlaetze::Mitte(Kern, FIntPoint(int32((*BauZelle)[0]->AsNumber()), int32((*BauZelle)[1]->AsNumber())));
				UE_LOG(LogFicsitTD, Log, TEXT("Autotest: %s auf Kartenzelle (%d, %d)"), *Wort, int32((*BauZelle)[0]->AsNumber()), int32((*BauZelle)[1]->AsNumber()));
			}
			else
			// 30.11. (Koop-E5: "ring": "weg" baute 0 - der Spielstand hat vor der Welle keinen Frontweg): "winkel" (Grad) + "abstand" (m)
			// setzen den Bau fest um den Kern, Hoehe vom Boden (z. B. Shop ausserhalb des Rings "instabiler Boden")
			if (!bWeg && S->HasField(TEXT("winkel")))
			{
				const float W = static_cast<float>(S->GetNumberField(TEXT("winkel"))) + 30.f * i;
				const float Ab = (S->HasField(TEXT("abstand")) ? static_cast<float>(S->GetNumberField(TEXT("abstand"))) : 70.f) * 100.f;
				Ort = Kern->GetActorLocation() + FRotator(0.f, W, 0.f).Vector() * Ab;
				FHitResult Boden;
				if (World->LineTraceSingleByObjectType(Boden, Ort + FVector(0.f, 0.f, 4000.f), Ort - FVector(0.f, 0.f, 4000.f), FCollisionObjectQueryParams(ECC_WorldStatic)))
				{
					Ort.Z = Boden.ImpactPoint.Z;
				}
				Dreh = FRotator(0.f, W + 180.f, 0.f);
				UE_LOG(LogFicsitTD, Log, TEXT("Autotest: %s fest bei %.0f Grad, %.0f m vom Kern"), *Wort, W, Ab / 100.f);
			}
			if (bWeg)
			{
				if (!WegPunkte)
				{
					break;
				}
				// 0.9.4 (Nachtest094: Oelschlick 0 Takte mit Ziel): die Wegpunkte liegen bis zu 50 m auseinander, der naechste Punkt war
				// das Wegende am Kern. Jetzt wird jedes Teilstueck in 1-m-Schritten abgetastet, so liegt der Bau genau auf dem Weg im Sollabstand.
				// 0.9.4: Kern 16 x 16 m -> erster Platz 22 m (vorher 18 m bei 8 x 8 m)
				// 0.9.4 (Pruefung091b: Leiter 0-mal, Teslas am Kern, Zaun 22-32 m draussen): "abstand" setzt den Sollabstand fest
				// (ohne den Zaehler weiterzuschieben), "seite" stellt den Bau so viele Meter neben den Weg (abwechselnd links/rechts)
				const float Soll = S->HasField(TEXT("abstand")) ? static_cast<float>(S->GetNumberField(TEXT("abstand"))) * 100.f : (22.f + 10.f * mBauplatzWeg++) * 100.f;
				float Best = TNumericLimits<float>::Max();
				for (int32 p = 0; p + 1 < WegPunkte->Num(); ++p)
				{
					const FVector A = (*WegPunkte)[p], B = (*WegPunkte)[p + 1];
					const int32 Schritte = FMath::Max(1, FMath::CeilToInt(FVector::Dist(A, B) / 100.f));
					for (int32 k = 0; k <= Schritte; ++k)
					{
						const FVector P = FMath::Lerp(A, B, float(k) / Schritte);
						const float D = FMath::Abs(FVector::Dist2D(P, Kern->GetActorLocation()) - Soll);
						if (D < Best)
						{
							Best = D;
							Ort = P;
							Dreh = FRotator(0.f, (B - A).Rotation().Yaw, 0.f);
						}
					}
				}
				// 0.9.4: "quer" stellt den Bau quer zum Weg (Elektrozaun als Sperre, wie man ihn baut)
				if (S->HasField(TEXT("quer")) && S->GetBoolField(TEXT("quer")))
				{
					Dreh.Yaw += 90.f;
				}
				if (S->HasField(TEXT("seite")))
				{
					const float Seite = static_cast<float>(S->GetNumberField(TEXT("seite"))) * 100.f * ((i % 2) ? -1.f : 1.f);
					Ort += FRotator(0.f, Dreh.Yaw + 90.f, 0.f).Vector() * Seite;
				}
				UE_LOG(LogFicsitTD, Log, TEXT("Autotest: %s auf dem Weg, %.0f m vom Kern (Soll %.0f m)"), *Wort, FVector::Dist2D(Ort, Kern->GetActorLocation()) / 100.f, Soll / 100.f);
			}
			const FTransform T(Dreh, Ort);
			if (AFGBuildable* Neu = Bau->BeginSpawnBuildable(Klasse, T))
			{
				Neu->SetBuiltWithRecipe(BauRezept);
				Neu->FinishSpawning(T);
				++Gebaut;   // 0.81: auch Bauten ohne Turmlogik (Tor) zaehlen
				// 02.12.2026 (Akku-Bauphase): "fabrikListe": true - Spielgebaeude (z. B. Akku) in die Pruefstand-Liste, damit "netz" es anschliesst
				if (S->HasField(TEXT("fabrikListe")) && S->GetBoolField(TEXT("fabrikListe")))
				{
					mFabrik.Add(Neu);
				}
				if (ATDTurretBase* Turm = Cast<ATDTurretBase>(Neu))
				{
					// 18.12.2026: SetRecipe allein scheiterte an der Startmunition im Eingang (Turm schoss weiter das Standardrezept)
					if (Munition && !Turm->WechsleRezeptTest(Munition))
					{
						++RezeptFehler;
					}
					Turm->SetzeLevelTest(Level);
				}
			}
		}
		TDKartenPlaetze::Veraltet();
		Ergebnis(TEXT("Pruefstand"), FString::Printf(TEXT("baue %d %s (Level %d)"), Anzahl, *Wort, Level), Gebaut == Anzahl && RezeptFehler == 0,
			FString::Printf(TEXT("%d gebaut%s%s"), Gebaut, Munition || !S->HasField(TEXT("rezept")) ? TEXT("") : TEXT(", Rezept nicht gefunden"),
				RezeptFehler > 0 ? *FString::Printf(TEXT(", Rezeptwechsel %d mal gescheitert"), RezeptFehler) : TEXT("")));
		return true;
	}
	if (S->TryGetStringField(TEXT("aufwerten"), Wort))
	{
		// 0.84 (Tagesauftrag 08.11.: W1-W50 wie ein Spieler): vorhandene Tuerme eines Typs auf ein hoeheres Level und optional eine
		// andere Munition bringen. Vorher konnten Spielplaene nur neu bauen; spaete Wellen liefen mit Level-2-Tuermen und ungenutzten EP.
		const int32 Level = S->HasField(TEXT("level")) ? static_cast<int32>(S->GetNumberField(TEXT("level"))) : 1;
		const FString RezeptName = S->HasField(TEXT("rezept")) ? S->GetStringField(TEXT("rezept")) : FString();
		int32 Gehoben = 0, Umgestellt = 0, Gesamt = 0, RezeptFehler = 0;
		for (TActorIterator<ATDTurretBase> It(World); It; ++It)
		{
			if (It->GetTurmName() != Wort)
			{
				continue;
			}
			++Gesamt;
			if (It->GetLevel() < Level)
			{
				It->SetzeLevelTest(Level);
				++Gehoben;
			}
			if (!RezeptName.IsEmpty())
			{
				const FString Ordner = FPaths::GetPath(It->GetClass()->GetPathName());
				if (UClass* R = LoadClass<UFGRecipe>(nullptr, *FString::Printf(TEXT("%s/%s.%s_C"), *Ordner, *RezeptName, *RezeptName)))
				{
					// 18.12.2026: vorher SetRecipe ohne Pruefung - mit Munition im Eingang wirkungslos, gezaehlt wurde trotzdem
					if (It->GetCurrentRecipe() != R)
					{
						if (It->WechsleRezeptTest(R))
						{
							++Umgestellt;
						}
						else
						{
							++RezeptFehler;
						}
					}
				}
			}
		}
		Ergebnis(TEXT("Pruefstand"), FString::Printf(TEXT("aufwerten %s auf Level %d%s"), *Wort, Level, RezeptName.IsEmpty() ? TEXT("") : *(TEXT(", ") + RezeptName)),
			Gesamt > 0 && RezeptFehler == 0, FString::Printf(TEXT("%d von %d gehoben, %d umgestellt%s"), Gehoben, Gesamt, Umgestellt,
				RezeptFehler > 0 ? *FString::Printf(TEXT(", %d Wechsel gescheitert"), RezeptFehler) : TEXT("")));
		return true;
	}
	const TSharedPtr<FJsonObject>* Liefern = nullptr;
	if (S->TryGetObjectField(TEXT("versorgung"), Liefern))
	{
		mVersorgung.Reset();
		TArray<FString> Teile;
		for (const TPair<FString, TSharedPtr<FJsonValue>>& V : (*Liefern)->Values)
		{
			mVersorgung.Add(V.Key, static_cast<float>(V.Value->AsNumber()));
			Teile.Add(FString::Printf(TEXT("%s %.0f/min"), *V.Key, V.Value->AsNumber()));
		}
		Ergebnis(TEXT("Pruefstand"), TEXT("Versorgung je Turm: ") + FString::Join(Teile, TEXT(", ")), true);
		return true;
	}
	if (S->HasField(TEXT("wellenlauf")))
	{
		// Pruefstand: Wellen nacheinander starten, bis die Zielwelle vorbei ist; Kern tot oder Welle haengt -> Abbruch
		UTDWaveSubsystem* Waves = World->GetSubsystem<UTDWaveSubsystem>();
		const int32 Ziel = static_cast<int32>(S->GetNumberField(TEXT("wellenlauf")));
		if (mKernGefallen)
		{
			// 0.78.1: nach dem Kernverlust keine weiteren Wellen; der erste Abbruch steht schon im Bericht
			UE_LOG(LogFicsitTD, Log, TEXT("Autotest: Wellenlauf bis %d uebersprungen (Kern schon gefallen)"), Ziel);
			// Gegencheck 15.11.: im Bericht sichtbar machen, sonst liest sich der Plan wie ein Lauf bis zur letzten Welle
			Ergebnis(TEXT("Wellenlauf"), FString::Printf(TEXT("bis Welle %d"), Ziel), true, TEXT("uebersprungen: Kern schon gefallen"));
			return true;
		}
		if (mSchrittUhr <= Dt + 0.01f)
		{
			SetzeZeitraffer(World, S->HasField(TEXT("zeitraffer")) ? FMath::Clamp(static_cast<float>(S->GetNumberField(TEXT("zeitraffer"))), 1.f, 8.f) : 4.f);
			mUhr = 0.f;
		}
		bool bKern = false;
		for (TActorIterator<ATDDefenseCore> It(World); It; ++It)
		{
			bKern |= It->IsTDIntact();
		}
		const double Max = S->HasField(TEXT("max")) ? S->GetNumberField(TEXT("max")) : 400.0;
		if (!Waves || !bKern || mUhr > Max)
		{
			SetzeZeitraffer(World, 1.f);
			// 0.78 (Pruefstand: Mischbasis fiel in W21, Ursache unsichtbar): Schaden und Munitionsmangel je Turmart, lebende Gegner
			TMap<FString, FVector2D> JeArt;
			for (TActorIterator<ATDTurretBase> It(World); It; ++It)
			{
				FVector2D& W = JeArt.FindOrAdd(It->GetTurmName());
				W.X += It->GetBilanz().Schaden;
				W.Y += It->GetBilanz().ZeitHungrig;
			}
			TMap<FString, int32> Lebend;
			if (Waves)
			{
				for (const AFGCreature* C : Waves->GetLivingWaveCreatures())
				{
					FString Name = C->GetClass()->GetName();
					Name.RemoveFromStart(TEXT("Char_"));
					Name.RemoveFromEnd(TEXT("_C"));
					++Lebend.FindOrAdd(Name);
				}
			}
			TArray<FString> Teile;
			for (const TPair<FString, FVector2D>& A : JeArt)
			{
				Teile.Add(FString::Printf(TEXT("%s %.0f Schaden, %.0f s ohne Munition"), *A.Key, A.Value.X, A.Value.Y));
			}
			for (const TPair<FString, int32>& L : Lebend)
			{
				Teile.Add(FString::Printf(TEXT("lebend %s x%d"), *L.Key, L.Value));
			}
			UE_LOG(LogFicsitTD, Log, TEXT("Autotest Niederlage-Diagnose: %s"), *FString::Join(Teile, TEXT("; ")));
			mKernGefallen = !bKern;
			Ergebnis(TEXT("Diagnose"), TEXT("Welle bei Abbruch"), true, FString::Join(Teile, TEXT("; ")));
			Ergebnis(TEXT("Wellenlauf"), FString::Printf(TEXT("bis Welle %d"), Ziel), false,
				!bKern ? FString::Printf(TEXT("Kern zerstört in Welle %d"), Waves ? Waves->GetWelle() : 0) : FString::Printf(TEXT("Welle %d hängt (%.0f s)"), Waves ? Waves->GetWelle() : 0, mUhr));
			return true;
		}
		if (Waves->LaeuftWelle())
		{
			mPauseSpiel = 0.f;
			// 17.11. (P12-K: K1 Lauf 2 brach mit "Welle 8 startet seit 900 s nicht" ab): die Start-Warteuhr unten wurde nur ausserhalb
			// der Welle hochgezaehlt und nie zurueckgesetzt - sie summierte alle Pausen des Laufs. Hier, waehrend die Welle laeuft, nullen.
			mStartWarteUhr = 0.f;
			// 0.78.1 (Pruefstand: ein einzelner Gegner zerstoerte vor 14 feuernden Tuermen den Kern, Art unbekannt):
			// leben 20 s lang hoechstens 3 Gegner, wird jeder mit LP, Abstand, Hirn und Zielstand der Tuerme gemeldet
			const TArray<AFGCreature*> Lebende = Waves->GetLivingWaveCreatures();
			mNachzueglerUhr = Lebende.Num() > 0 && Lebende.Num() <= 3 ? mNachzueglerUhr + Dt : 0.f;
			if (mNachzueglerUhr > 20.f)
			{
				mNachzueglerUhr = 0.f;
				MeldeNachzuegler(World, Lebende, Waves->GetWelle());
			}
			return false;
		}
		if (Waves->GetWelle() >= Ziel)
		{
			SetzeZeitraffer(World, 1.f);
			Ergebnis(TEXT("Wellenlauf"), FString::Printf(TEXT("bis Welle %d"), Ziel), true, FString::Printf(TEXT("%.0f s"), mSchrittUhr));
			return true;
		}
		// 0.11 (Endlos-Wellen): "aufZeit" wartet auf den Countdown statt die naechste Welle vorzuziehen; die Haenger-Uhr
		// misst dann nur die Wellen selbst
		if (S->HasField(TEXT("aufZeit")) && S->GetBoolField(TEXT("aufZeit")))
		{
			// Ohne Countdown (manueller Einsatz) kaeme nie eine Welle: sofort als Fehler melden statt endlos zu warten
			if (Waves->IstManuell())
			{
				SetzeZeitraffer(World, 1.f);
				Ergebnis(TEXT("Wellenlauf"), FString::Printf(TEXT("bis Welle %d"), Ziel), false,
					TEXT("aufZeit, aber der Lauf ist manuell (kein Countdown) - Spielmodus nicht Endlos?"));
				return true;
			}
			mUhr = 0.f;
			return false;
		}
		// 17.11. (P12, Marius: Referenzpause 195 s wie im Handspiel): "pause" (Spielsekunden, Standard Test.Pause = 0) zwischen
		// den Wellen - in der Zeit baut die Fabrik Munition auf wie bei einem Spieler, der zwischen den Wellen baut
		const float Pause = S->HasField(TEXT("pause")) ? static_cast<float>(S->GetNumberField(TEXT("pause"))) : TDBalance::Wert(TEXT("Test.Pause"), 0.f);
		mPauseSpiel += Dt * FMath::Max(1.f, mZeitrafferIst);
		if (mUhr > 2.f && mPauseSpiel >= Pause && Waves->NaechsteWelleJetzt())
		{
			mUhr = 0.f;
		}
		// 16.11. (B19: Fabrik-F1-3K4T stand 12 min vor Welle 1): die Uhr oben wird bei jedem Startversuch zurueckgesetzt -
		// startet die Welle gar nicht, hier nach "max" abbrechen statt bis zum Stillstand des Testskripts zu warten
		mStartWarteUhr = Waves->LaeuftWelle() ? 0.f : mStartWarteUhr + Dt;
		if (mStartWarteUhr > Max + Pause)
		{
			mStartWarteUhr = 0.f;
			SetzeZeitraffer(World, 1.f);
			UE_LOG(LogFicsitTD, Warning, TEXT("Autotest: Welle %d startet seit %.0f s nicht (Lauf %d, Countdown %.0f s)"), Waves->GetWelle() + 1, Max,
				static_cast<int32>(Waves->LaeuftWelle()), Waves->GetCountdown());
			Ergebnis(TEXT("Wellenlauf"), FString::Printf(TEXT("bis Welle %d"), Ziel), false, FString::Printf(TEXT("Welle %d startet nicht"), Waves->GetWelle() + 1));
			return true;
		}
		return false;
	}
	if (S->TryGetStringField(TEXT("speichere"), Wort))
	{
		// 0.77: speichern wie der Mod je Welle (UFGSaveSession), danach kurz warten, bis die Datei geschrieben ist
		if (mSchrittUhr <= Dt + 0.01f)
		{
			UFGSaveSession* Speicher = UFGSaveSession::Get(World);
			if (Speicher)
			{
				Speicher->SaveGame(Wort, FOnSaveGameComplete(), nullptr);
			}
			Ergebnis(TEXT("Speichern"), Wort, Speicher != nullptr);
		}
		return mSchrittUhr >= 5.f;
	}
	if (S->TryGetStringField(TEXT("lade"), Wort))
	{
		mLadenImPlan = true;
		LadeSpielstand(World, Wort);
		return false;   // weiter geht es nach dem Laden (Phase Laedt setzt den naechsten Schritt)
	}
	if (S->TryGetStringField(TEXT("dienstakte"), Wort))
	{
		// 0.14 (E7): "regeln" = PruefeWelle mit erfundener Statistik ("welle", "endlos", "schaden" je Turmart je Welle, "bossKern" [Start, Ende]),
		// "lauf" = PruefeLauf ("modus", "stufe", "sieg", "schaden", "biome"), "melde" = Eintraege ueber den echten Weg an alle Rechner
		// ("schluessel"). "erwartet"/"nicht": Schluessel, die im Ergebnis stehen bzw. fehlen muessen.
		TArray<FString> Ergebnisse;
		auto Liste = [&S](const TCHAR* Feld)
		{
			TArray<FString> Aus;
			const TArray<TSharedPtr<FJsonValue>>* Werte = nullptr;
			if (S->TryGetArrayField(Feld, Werte))
			{
				for (const TSharedPtr<FJsonValue>& V : *Werte)
				{
					Aus.Add(V->AsString());
				}
			}
			return Aus;
		};
		auto Statistik = [&S](int32 Wellen)
		{
			TArray<FTDWellenStat> Aus;
			const TSharedPtr<FJsonObject>* Schaden = nullptr;
			S->TryGetObjectField(TEXT("schaden"), Schaden);
			const TArray<TSharedPtr<FJsonValue>>* Boss = nullptr;
			const bool bBoss = S->TryGetArrayField(TEXT("bossKern"), Boss) && Boss->Num() == 2;
			for (int32 W = 1; W <= Wellen; ++W)
			{
				FTDWellenStat Stat;
				Stat.Welle = W;
				Stat.KernStart = 100.f;
				Stat.KernEnde = 100.f;
				if (bBoss && W % 10 == 0)
				{
					Stat.KernStart = float((*Boss)[0]->AsNumber());
					Stat.KernEnde = float((*Boss)[1]->AsNumber());
				}
				if (Schaden && Schaden->IsValid())
				{
					for (const TPair<FString, TSharedPtr<FJsonValue>>& P : (*Schaden)->Values)
					{
						FTDTurmStat T;
						T.Art = P.Key;
						T.Schaden = float(P.Value->AsNumber());
						Stat.Tuerme.Add(T);
					}
				}
				Aus.Add(Stat);
			}
			return Aus;
		};
		FString Ist;
		if (Wort == TEXT("regeln"))
		{
			const int32 Welle = S->HasField(TEXT("welle")) ? int32(S->GetNumberField(TEXT("welle"))) : 1;
			const bool bEndlos = S->HasField(TEXT("endlos")) && S->GetBoolField(TEXT("endlos"));
			Ergebnisse = TDDienstakte::PruefeWelle(Statistik(Welle), Welle, bEndlos);
		}
		else if (Wort == TEXT("lauf"))
		{
			TSet<FString> Biome;
			for (const FString& Biom : Liste(TEXT("biome")))
			{
				Biome.Add(Biom);
			}
			Ergebnisse = TDDienstakte::PruefeLauf(Statistik(50), S->HasField(TEXT("modus")) ? S->GetStringField(TEXT("modus")) : FString(TEXT("Einsatz")),
				S->HasField(TEXT("stufe")) ? int32(S->GetNumberField(TEXT("stufe"))) : 1, !S->HasField(TEXT("sieg")) || S->GetBoolField(TEXT("sieg")), Biome);
		}
		else if (Wort == TEXT("karte"))
		{
			// 08.12. (K9): Ende eines Karten-Laufs - "platz" (Karte:<Id>), "sieg", "plaetze" (Hoechststand belegter Plaetze)
			Ergebnisse = TDDienstakte::PruefeKartenLauf(S->HasField(TEXT("platz")) ? S->GetStringField(TEXT("platz")) : FString(TEXT("Karte:Serpentine")),
				!S->HasField(TEXT("sieg")) || S->GetBoolField(TEXT("sieg")), S->HasField(TEXT("plaetze")) ? int32(S->GetNumberField(TEXT("plaetze"))) : -1);
		}
		else if (Wort == TEXT("melde"))
		{
			const TArray<FString> Schluessel = Liste(TEXT("schluessel"));
			if (ATDZustand* AkteZustand = ATDZustand::Get(World))
			{
				AkteZustand->Multi_Dienstakte(Schluessel, 1);
				Ist = TEXT("an alle Rechner gemeldet; ");
			}
			else
			{
				Ergebnisse = TDDienstakte::Empfange(World, Schluessel, 1);
				Ist = TEXT("ohne Zustand, nur hier; ");
			}
			if (UTDProfil* AkteProfil = UTDProfil::Get(World))
			{
				Ergebnisse = AkteProfil->Akte();
				Ist += FString::Printf(TEXT("Profil %d Eintraege, %d Punkte, %s; "), Ergebnisse.Num(), TDDienstakte::Punkte(Ergebnisse),
					*TDDienstakte::GradName(TDDienstakte::Grad(TDDienstakte::Punkte(Ergebnisse))));
			}
		}
		bool bOk = !Wort.IsEmpty();
		TArray<FString> Fehlt, Zuviel;
		for (const FString& K : Liste(TEXT("erwartet")))
		{
			if (!Ergebnisse.Contains(K)) { Fehlt.Add(K); }
		}
		for (const FString& K : Liste(TEXT("nicht")))
		{
			if (Ergebnisse.Contains(K)) { Zuviel.Add(K); }
		}
		bOk = bOk && Fehlt.Num() == 0 && Zuviel.Num() == 0;
		Ist += FString::Printf(TEXT("ergibt [%s]%s%s"), *FString::Join(Ergebnisse, TEXT(", ")),
			Fehlt.Num() ? *(TEXT(", FEHLT ") + FString::Join(Fehlt, TEXT(", "))) : TEXT(""),
			Zuviel.Num() ? *(TEXT(", ZU VIEL ") + FString::Join(Zuviel, TEXT(", "))) : TEXT(""));
		Ergebnis(TEXT("Dienstakte"), S->HasField(TEXT("text")) ? S->GetStringField(TEXT("text")) : Wort, bOk, Ist);
		return true;
	}
	if (S->HasField(TEXT("turmsteuerung")))
	{
		// 30.11. (A4): Turmsteuerung im offenen Turmfenster auf- oder zuklappen wie ein Klick auf ihre Kopfleiste
		bool bOffen = false;
		for (TObjectIterator<UTDTurmInfo> It; It; ++It)
		{
			if (It->GetWorld() == World && It->IsInViewport())
			{
				It->KaufeUpgrade(30);
				bOffen = true;
			}
		}
		Ergebnis(TEXT("Turmfenster"), TEXT("Turmsteuerung klappen"), bOffen, bOffen ? TEXT("geklappt") : TEXT("kein Turmfenster offen"));
		return true;
	}
	if (S->HasField(TEXT("kernansicht")))
	{
		// 0.9.6: Ansicht im offenen Kern-Menue umschalten (5 = Fehler melden / Idee), fuer Fotos
		const int32 Ansicht = static_cast<int32>(S->GetNumberField(TEXT("kernansicht")));
		bool bOffen = false;
		for (TObjectIterator<UTDKernTerminal> It; It; ++It)
		{
			if (It->GetWorld() == World && It->GetCachedWidget().IsValid())
			{
				It->ZeigeAnsicht(Ansicht);
				bOffen = true;
			}
		}
		Ergebnis(TEXT("Kern-Menue"), FString::Printf(TEXT("Ansicht %d"), Ansicht), bOffen, bOffen ? TEXT("umgeschaltet") : TEXT("Kern-Menue nicht offen"));
		return true;
	}
	if (S->HasField(TEXT("kernrolle")))
	{
		// 08.12.2026 (K9): Rolllisten im offenen Kern-Menue auf einen Anteil (0 = oben, 1 = unten) scrollen, fuer Fotos langer Reiter
		const float Anteil = FMath::Clamp(static_cast<float>(S->GetNumberField(TEXT("kernrolle"))), 0.f, 1.f);
		int32 Listen = 0;
		for (TObjectIterator<UTDKernTerminal> It; It; ++It)
		{
			if (It->GetWorld() != World || !It->GetCachedWidget().IsValid() || !It->WidgetTree) { continue; }
			It->WidgetTree->ForEachWidget([&Listen, Anteil](UWidget* W)
			{
				if (UScrollBox* Liste = Cast<UScrollBox>(W))
				{
					Liste->SetScrollOffset(Anteil * Liste->GetScrollOffsetOfEnd());
					++Listen;
				}
			});
		}
		Ergebnis(TEXT("Kern-Menue"), FString::Printf(TEXT("rollen auf %.0f %%"), Anteil * 100.f), Listen > 0,
			Listen > 0 ? FString::Printf(TEXT("%d Rolllisten"), Listen) : TEXT("keine Rollliste im offenen Kern-Menue"));
		return true;
	}
	const TSharedPtr<FJsonObject>* AbschlussDaten = nullptr;
	if (S->TryGetObjectField(TEXT("abschluss"), AbschlussDaten) && AbschlussDaten && AbschlussDaten->IsValid())
	{
		// 0.14 (E6): Abschlussfenster mit festen Daten zeigen (fuer Fotos und die Pruefung der Medaillen), ohne einen Lauf zu beenden:
		// {"abschluss": {"modus": "Einsatz", "platz": "Gras-S8", "stufe": 1, "welle": 50, "gesamt": 50, "kern": 95, "sieg": true,
		//   "vorher": 23, "siegVorher": false, "siegKernVorher": 0, "neu": true, "freiVorher": 1, "freiJetzt": 2, "spieler": 1, "gewertet": true}}
		const FJsonObject& J = **AbschlussDaten;
		auto LiesZahl = [&J](const TCHAR* Feld, int32 Standard) { double W = Standard; J.TryGetNumberField(Feld, W); return static_cast<int32>(W); };
		auto LiesJa = [&J](const TCHAR* Feld, bool bStandard) { bool b = bStandard; J.TryGetBoolField(Feld, b); return b; };
		FTDLaufEndeDaten D;
		D.Modus = TEXT("Einsatz");
		J.TryGetStringField(TEXT("modus"), D.Modus);
		D.Platz = TEXT("Gras-S8");
		J.TryGetStringField(TEXT("platz"), D.Platz);
		D.Stufe = LiesZahl(TEXT("stufe"), 1);
		D.Spieler = LiesZahl(TEXT("spieler"), 1);
		D.Welle = LiesZahl(TEXT("welle"), 0);
		D.WellenGesamt = LiesZahl(TEXT("gesamt"), 50);
		D.KernProzent = LiesZahl(TEXT("kern"), 0);
		D.bSieg = LiesJa(TEXT("sieg"), false);
		D.bGewertet = LiesJa(TEXT("gewertet"), true);
		D.bNeuerBestwert = LiesJa(TEXT("neu"), false);
		D.WelleVorher = LiesZahl(TEXT("vorher"), 0);
		D.bSiegVorher = LiesJa(TEXT("siegVorher"), false);
		D.SiegKernVorher = LiesZahl(TEXT("siegKernVorher"), 0);
		D.FreiVorher = LiesZahl(TEXT("freiVorher"), 1);
		D.FreiJetzt = LiesZahl(TEXT("freiJetzt"), D.FreiVorher);
		// 08.12. (K9): Karten - "plaetze" (Hoechststand), "herausforderung", "herausforderungVorher"
		D.PlaetzeMax = LiesZahl(TEXT("plaetze"), -1);
		D.bHerausforderung = LiesJa(TEXT("herausforderung"), false);
		D.bHerausforderungVorher = LiesJa(TEXT("herausforderungVorher"), false);
		// 27.11.: Modus "Bohrung" - "platz" ist der Rohstoff (Klassenpfad), dazu der Lohn
		D.Erz = LiesZahl(TEXT("erz"), 0);
		D.Festplatten = LiesZahl(TEXT("festplatten"), 0);
		D.Talentpunkte = LiesZahl(TEXT("talentpunkte"), 0);
		D.XP = LiesZahl(TEXT("xp"), 0);
		UTDAbschlussFenster::Zeige(World, D);
		const TArray<FString> Neu = UTDAbschlussFenster::NeueMedaillen(D);
		bool bOk = true;
		if (J.HasField(TEXT("medaillen")))
		{
			bOk = Neu.Num() == LiesZahl(TEXT("medaillen"), 0);
		}
		Ergebnis(TEXT("Abschluss"), D.bSieg ? TEXT("Sieg") : TEXT("Ende"), bOk, FString::Printf(TEXT("%d neue Medaillen: %s"), Neu.Num(), *FString::Join(Neu, TEXT(", "))));
		return true;
	}
	const TSharedPtr<FJsonObject>* LaufEndeDaten = nullptr;
	if (S->TryGetObjectField(TEXT("laufende"), LaufEndeDaten) && LaufEndeDaten && LaufEndeDaten->IsValid())
	{
		// 0.14 (E6): ein gewertetes Lauf-Ende an alle Rechner melden, ohne einen Lauf zu beenden (nur Server) - prueft, dass der
		// Mitspieler das Ereignis in sein eigenes Profil schreibt und sein Abschlussfenster zeigt:
		// {"laufende": {"modus": "Einsatz", "platz": "Gras-S8", "stufe": 1, "welle": 31, "gesamt": 50, "kern": 0, "sieg": false, "gewertet": true}}
		const FJsonObject& J = **LaufEndeDaten;
		auto LiesGanz = [&J](const TCHAR* Feld, int32 Standard) { double W = Standard; J.TryGetNumberField(Feld, W); return static_cast<int32>(W); };
		FString Modus = TEXT("Einsatz"), Platz = TEXT("Gras-S8");
		J.TryGetStringField(TEXT("modus"), Modus);
		J.TryGetStringField(TEXT("platz"), Platz);
		bool bSieg = false, bGewertet = true;
		J.TryGetBoolField(TEXT("sieg"), bSieg);
		J.TryGetBoolField(TEXT("gewertet"), bGewertet);
		ATDZustand* Zustand = World->GetNetMode() != NM_Client ? ATDZustand::Get(World) : nullptr;
		const int32 Spieler = FMath::Max(1, TDNetz::SpielerZahl(World));
		if (Zustand)
		{
			Zustand->Multi_LaufEnde(Modus, Platz, LiesGanz(TEXT("stufe"), 1), Spieler, LiesGanz(TEXT("welle"), 0), LiesGanz(TEXT("gesamt"), 50), LiesGanz(TEXT("kern"), 0), bSieg, bGewertet,
				LiesGanz(TEXT("plaetze"), -1));
		}
		Ergebnis(TEXT("Lauf-Ende"), TEXT("an alle"), Zustand != nullptr, Zustand ? FString::Printf(TEXT("%s %s, Welle %d, %d Spieler"), *Modus, *Platz, LiesGanz(TEXT("welle"), 0), Spieler)
			: FString(TEXT("nur auf dem Server")));
		return true;
	}
	const TSharedPtr<FJsonObject>* SitzungsWerte = nullptr;
	if (S->TryGetObjectField(TEXT("sitzung"), SitzungsWerte) && SitzungsWerte && SitzungsWerte->IsValid())
	{
		// 0.14 (E6): Sitzungseinstellungen (Ganzzahl) setzen, z. B. {"sitzung": {"FicsitTD.AlleStufenInt": 1}}
		USessionSettingsManager* Einstellungen = World->GetSubsystem<USessionSettingsManager>();
		TArray<FString> Teile;
		for (const TPair<FString, TSharedPtr<FJsonValue>>& V : (*SitzungsWerte)->Values)
		{
			const int32 Wert = static_cast<int32>(V.Value->AsNumber());
			if (Einstellungen)
			{
				Einstellungen->ForceSetOptionValue(V.Key, FVariant(Wert), Einstellungen);
				Teile.Add(FString::Printf(TEXT("%s = %d (gelesen %d)"), *V.Key, Wert, Einstellungen->GetIntOptionValue(V.Key)));
			}
		}
		Ergebnis(TEXT("Sitzung"), TEXT("Einstellung"), Einstellungen != nullptr, FString::Join(Teile, TEXT(", ")));
		return true;
	}
	if (S->HasField(TEXT("spielerNach")))
	{
		// 0.14 (26.11., Fund A): den Spieler weit vom Kern wegsetzen - {"spielerNach": {"abstand": 500, "richtung": 90, "hoehe": 80}}
		// (Meter, Grad, Hoehe ueber dem Kern). Er schwebt dort, weil das Gelaende am Ziel erst geladen wird. "kern" holt ihn zurueck.
		APlayerController* PC = World->GetFirstPlayerController();
		ACharacter* Figur = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
		ATDDefenseCore* OrtsKern = nullptr;
		for (TActorIterator<ATDDefenseCore> It(World); It && !OrtsKern; ++It)
		{
			OrtsKern = *It;
		}
		bool bOk = false;
		FString Ist = TEXT("kein Spieler oder kein Kern");
		if (Figur && OrtsKern && Figur->GetCharacterMovement())
		{
			const TSharedPtr<FJsonObject>* Ziel = nullptr;
			const bool bWeg = S->TryGetObjectField(TEXT("spielerNach"), Ziel) && Ziel && Ziel->IsValid();
			double Abstand = 15.0, Richtung = 0.0, Hoehe = 4.0;
			if (bWeg)
			{
				Abstand = 500.0;
				Hoehe = 80.0;
				(*Ziel)->TryGetNumberField(TEXT("abstand"), Abstand);
				(*Ziel)->TryGetNumberField(TEXT("richtung"), Richtung);
				(*Ziel)->TryGetNumberField(TEXT("hoehe"), Hoehe);
			}
			const float Bogen = FMath::DegreesToRadians(static_cast<float>(Richtung));
			const FVector Ort = OrtsKern->GetActorLocation() + FVector(FMath::Cos(Bogen), FMath::Sin(Bogen), 0.f) * static_cast<float>(Abstand) * 100.f
				+ FVector(0.f, 0.f, static_cast<float>(Hoehe) * 100.f);
			UCharacterMovementComponent* Bewegung = Figur->GetCharacterMovement();
			Bewegung->StopMovementImmediately();
			Bewegung->bCheatFlying = bWeg;
			Bewegung->SetMovementMode(bWeg ? MOVE_Flying : MOVE_Falling);
			bOk = Figur->TeleportTo(Ort, Figur->GetActorRotation(), false, true);
			Ist = FString::Printf(TEXT("%s, %.0f m vom Kern, %s"), bOk ? TEXT("versetzt") : TEXT("Versetzen abgelehnt"),
				FVector::Dist(Figur->GetActorLocation(), OrtsKern->GetActorLocation()) / 100.f, bWeg ? TEXT("schwebt") : TEXT("zu Fuss"));
		}
		Ergebnis(TEXT("Spieler"), TEXT("Ort"), bOk, Ist);
		return true;
	}
	if (S->HasField(TEXT("spielertreffer")))
	{
		// 0.9.6 P0: Spielertreffer auf den ersten lebenden Wellengegner (Ausloeser = Spieler) - prueft die Zaehlung des Spielerschadens
		const float Menge = S->GetNumberField(TEXT("spielertreffer"));
		APlayerController* PC = World->GetFirstPlayerController();
		const UTDWaveSubsystem* Waves = World->GetSubsystem<UTDWaveSubsystem>();
		const TArray<AFGCreature*> Lebend = Waves ? Waves->GetLivingWaveCreatures() : TArray<AFGCreature*>();
		if (PC && PC->GetPawn() && Lebend.Num() > 0)
		{
			UGameplayStatics::ApplyDamage(Lebend[0], Menge, PC, PC->GetPawn(), UDamageType::StaticClass());
		}
		const UTDPionier* Pionier = UTDPionier::Get(World);
		Ergebnis(TEXT("Spieler"), FString::Printf(TEXT("Treffer %.0f"), Menge), Pionier && Pionier->GetWellenBilanz().Treffer > 0,
			Pionier ? FString::Printf(TEXT("Wellenbilanz %.0f Schaden, %d Treffer"), Pionier->GetWellenBilanz().Schaden, Pionier->GetWellenBilanz().Treffer) : TEXT("kein Pionier"));
		return true;
	}
	if (S->TryGetStringField(TEXT("fernruf"), Wort))
	{
		// 0.14 (E3): eine Aktion ueber den Fernruf schicken, wie der Knopf im Kern-Menue, aber ohne Fenster. Laeuft auf dem Host
		// und beim Mitspieler (Zwei-Instanzen-Test). Die Antwort des Servers prueft "FernAntwort" - beim Mitspieler nach einer Wartezeit.
		// "WelleStarten", "EinsatzStarten" (optional "laenge" 0..3), "EndeBeenden", "FreiUmschalten", "KernOeffnen", "BonusWaehlen" ("nr")
		UTDFernruf* Ruf = UTDFernruf::Fuer(World->GetFirstPlayerController());
		ATDDefenseCore* FernKern = nullptr;
		for (TActorIterator<ATDDefenseCore> It(World); It && !FernKern; ++It)
		{
			FernKern = *It;
		}
		bool bGesendet = Ruf != nullptr;
		if (Ruf)
		{
			if (mFernruf.Get() != Ruf || !mFernHandle.IsValid())
			{
				mFernruf = Ruf;
				mFernHandle = Ruf->OnAntwort.AddUObject(this, &UTDAutotest::FernAntwort);
			}
			mFernAktion.Reset();
			mFernText.Reset();
			mFernOk = false;
			if (Wort == TEXT("WelleStarten")) { Ruf->Server_WelleStarten(); }
			else if (Wort == TEXT("EinsatzStarten")) { Ruf->Server_EinsatzStarten(FernKern, S->HasField(TEXT("laenge")) ? static_cast<int32>(S->GetNumberField(TEXT("laenge"))) : 2); }
			else if (Wort == TEXT("EndeBeenden")) { Ruf->Server_EndeBeenden(); }
			else if (Wort == TEXT("FreiUmschalten")) { Ruf->Server_FreiUmschalten(); }
			else if (Wort == TEXT("KernOeffnen")) { Ruf->Server_KernOeffnen(FernKern); }
			else if (Wort == TEXT("BonusWaehlen")) { Ruf->Server_BonusWaehlen(S->HasField(TEXT("nr")) ? static_cast<int32>(S->GetNumberField(TEXT("nr"))) : 0); }
			// 0.14 (E4): "Wege" (Wegvorschau), "TurmZielwahl" ("turm" = Turmart oder "*", "modus" 0..5), "TurmLevel" ("turm"),
			// "KorbKaufen" ("key", "anzahl")
			else if (Wort == TEXT("Wege")) { Ruf->Server_Wege(FernKern); }
			// 0.14 (E5): "DepotAbheben" ("art" 0 Coupons / 1 Festplatten, "anzahl", 0 = alles), "WelleErzwingen" (nur Host),
			// "TalentLernen" ("zweig" 0 Schuetze, 1 Kommandant, 2 Techniker, 3 Jaeger), "TalenteNeu"
			else if (Wort == TEXT("DepotAbheben"))
			{
				Ruf->Server_DepotAbheben(S->HasField(TEXT("art")) ? static_cast<int32>(S->GetNumberField(TEXT("art"))) : 0,
					S->HasField(TEXT("anzahl")) ? static_cast<int32>(S->GetNumberField(TEXT("anzahl"))) : 0);
			}
			else if (Wort == TEXT("WelleErzwingen")) { Ruf->Server_WelleErzwingen(); }
			else if (Wort == TEXT("TalentLernen")) { Ruf->Server_TalentLernen(S->HasField(TEXT("zweig")) ? static_cast<int32>(S->GetNumberField(TEXT("zweig"))) : 0); }
			else if (Wort == TEXT("TalenteNeu")) { Ruf->Server_TalenteNeu(); }
			// 02.12.2026 (Starthilfe): "an" true/false wie der Schalter im Kern-Menue
			else if (Wort == TEXT("Starthilfe")) { Ruf->Server_Starthilfe(!S->HasField(TEXT("an")) || S->GetBoolField(TEXT("an"))); }
			else if (Wort == TEXT("TurmZielwahl") || Wort == TEXT("TurmLevel"))
			{
				ATDTurretBase* FernTurm = TDTestTurm(World, S->HasField(TEXT("turm")) ? S->GetStringField(TEXT("turm")) : FString(TEXT("*")));
				bGesendet = FernTurm != nullptr;
				if (FernTurm && Wort == TEXT("TurmLevel")) { Ruf->Server_TurmLevel(FernTurm); }
				else if (FernTurm) { Ruf->Server_TurmZielwahl(FernTurm, S->HasField(TEXT("modus")) ? static_cast<int32>(S->GetNumberField(TEXT("modus"))) : 1, FString()); }
			}
			else if (Wort == TEXT("KorbKaufen"))
			{
				FTDKorbPosten Posten;
				Posten.Key = S->HasField(TEXT("key")) ? S->GetStringField(TEXT("key")) : FString(TEXT("Mauer"));
				Posten.Anzahl = S->HasField(TEXT("anzahl")) ? static_cast<int32>(S->GetNumberField(TEXT("anzahl"))) : 1;
				Ruf->Server_KorbKaufen({ Posten });
			}
			else { bGesendet = false; }
		}
		Ergebnis(TEXT("Fernruf"), Wort, bGesendet, !Ruf ? FString(TEXT("kein Fernruf fuer den Spieler")) : !bGesendet ? FString(TEXT("unbekannte Aktion"))
			: FString::Printf(TEXT("gesendet%s, Kern %s"), TDNetz::IstClient(World) ? TEXT(" vom Mitspieler") : TEXT(" vom Host"), FernKern ? TEXT("gefunden") : TEXT("fehlt")));
		return true;
	}
	if (S->TryGetStringField(TEXT("profil"), Wort))
	{
		// 0.14 (E2): Testprofil vorbereiten ("leeren", "alt" mit "werte", "kaputt") oder ein Lauf-Ende direkt melden ("melde" mit
		// "modus", "platz", "stufe", "wert", optional "spieler", "sieg", "neu" = erwarteter neuer Bestwert). Wirkt nur im Testprofil.
		UTDProfil* Profil = UTDProfil::Get(World);
		bool bOk = false;
		FString Ist;
		if (!Profil || !Profil->IstTestprofil())
		{
			Ist = TEXT("kein Testprofil");
		}
		else if (Wort == TEXT("leeren"))
		{
			bOk = Profil->TestLeere();
			Ist = Profil->Zustand();
		}
		else if (Wort == TEXT("alt"))
		{
			TMap<FString, int32> Werte;
			const TSharedPtr<FJsonObject>* AltWerte = nullptr;
			if (S->TryGetObjectField(TEXT("werte"), AltWerte))
			{
				for (const TPair<FString, TSharedPtr<FJsonValue>>& V : (*AltWerte)->Values)
				{
					Werte.Add(V.Key, static_cast<int32>(V.Value->AsNumber()));
				}
			}
			bOk = Profil->TestSchreibeAlt(Werte, S->HasField(TEXT("fremdesKonto")) && S->GetBoolField(TEXT("fremdesKonto")));   // 01.12. L9
			Ist = Profil->Zustand();
		}
		else if (Wort == TEXT("kaputt"))
		{
			bOk = Profil->TestBeschaedige();
			Ist = Profil->Zustand();
		}
		else if (Wort == TEXT("melde"))
		{
			FTDProfilEreignis E;
			E.Modus = S->GetStringField(TEXT("modus"));
			E.Platz = S->GetStringField(TEXT("platz"));
			E.Stufe = static_cast<int32>(S->GetNumberField(TEXT("stufe")));
			E.Spieler = S->HasField(TEXT("spieler")) ? static_cast<int32>(S->GetNumberField(TEXT("spieler"))) : 1;
			E.Wert = static_cast<int32>(S->GetNumberField(TEXT("wert")));
			E.bSieg = S->HasField(TEXT("sieg")) && S->GetBoolField(TEXT("sieg"));
			E.bHerausforderung = S->HasField(TEXT("herausforderung")) && S->GetBoolField(TEXT("herausforderung"));   // 08.12. K9
			const FTDProfilAntwort A = Profil->Melde(E);
			bOk = A.bGespeichert && (!S->HasField(TEXT("neu")) || S->GetBoolField(TEXT("neu")) == A.bNeuerBestwert);
			Ist = FString::Printf(TEXT("%s %s Stufe %d, %d Spieler: %d, vorher %d, %s, alle Orte %d"), *E.Modus, *E.Platz, E.Stufe, E.Spieler, E.Wert, A.Vorher,
				A.bNeuerBestwert ? TEXT("neuer Bestwert") : TEXT("kein neuer Bestwert"), A.AlleOrte);
		}
		else
		{
			Ist = TEXT("unbekannter Auftrag");
		}
		Ergebnis(TEXT("Profil"), Wort, bOk, Ist);
		return true;
	}
	const TSharedPtr<FJsonObject>* DepotWerte = nullptr;
	if (S->TryGetObjectField(TEXT("depot"), DepotWerte))
	{
		// 0.14 (E5): Depot am Kern auf feste Werte setzen ({ "coupons": 60, "festplatten": 4 }) - Ausgangslage fuer die
		// Depot-Pruefungen beider Plaene. Nur auf dem Server.
		const UTDEinsatzSubsystem* DepotEinsatz = World->GetSubsystem<UTDEinsatzSubsystem>();
		ATDDefenseCore* DepotKern = DepotEinsatz ? DepotEinsatz->GetKern() : nullptr;
		const bool bServer = !TDNetz::IstClient(World);
		if (DepotKern && bServer)
		{
			if ((*DepotWerte)->HasField(TEXT("coupons")))
			{
				DepotKern->mEinsatzPunkte = static_cast<int32>((*DepotWerte)->GetNumberField(TEXT("coupons")));
			}
			if ((*DepotWerte)->HasField(TEXT("festplatten")))
			{
				DepotKern->mFPOffen = static_cast<int32>((*DepotWerte)->GetNumberField(TEXT("festplatten")));
			}
		}
		Ergebnis(TEXT("Depot"), TEXT("gesetzt"), DepotKern && bServer,
			!bServer ? FString(TEXT("nur auf dem Server")) : DepotKern ? FString::Printf(TEXT("%d Coupons, %d Festplatten am Kern"), DepotKern->mEinsatzPunkte, DepotKern->mFPOffen) : FString(TEXT("kein Kern")));
		return true;
	}
	if (S->HasField(TEXT("talentpunkte")))
	{
		// 0.14 (E5): Talentpunkte des Trupps erhoehen (wie nach einer Bosswelle) - jeder Spieler verteilt sie fuer sich. Nur auf dem Server.
		const int32 Plus = static_cast<int32>(S->GetNumberField(TEXT("talentpunkte")));
		const UTDEinsatzSubsystem* PunkteEinsatz = World->GetSubsystem<UTDEinsatzSubsystem>();
		ATDDefenseCore* PunkteKern = PunkteEinsatz ? PunkteEinsatz->GetKern() : nullptr;
		const bool bServer = !TDNetz::IstClient(World);
		if (PunkteKern && bServer)
		{
			PunkteKern->mPionierBonusPunkte += Plus;
		}
		Ergebnis(TEXT("Talentpunkte"), FString::Printf(TEXT("+%d fuer den Trupp"), Plus), PunkteKern && bServer,
			!bServer ? FString(TEXT("nur auf dem Server")) : PunkteKern ? FString::Printf(TEXT("Bonuspunkte jetzt %d"), PunkteKern->mPionierBonusPunkte) : FString(TEXT("kein Kern")));
		return true;
	}
	const TSharedPtr<FJsonObject>* TalentWerte = nullptr;
	if (S->TryGetObjectField(TEXT("talente"), TalentWerte))
	{
		// 0.9.8 P3: Talentstufen direkt setzen (z. B. { "Kommandant": 4, "Techniker": 5 }), ohne Punkte
		UTDPionier* Pionier = UTDPionier::Get(World);
		TArray<FString> Gesetzt;
		for (const TPair<FString, TSharedPtr<FJsonValue>>& V : (*TalentWerte)->Values)
		{
			if (Pionier)
			{
				Pionier->SetzeStufe(V.Key, static_cast<int32>(V.Value->AsNumber()));
				Gesetzt.Add(FString::Printf(TEXT("%s %d"), *V.Key, static_cast<int32>(V.Value->AsNumber())));
			}
		}
		Ergebnis(TEXT("Spieler"), TEXT("Talente"), Pionier && Gesetzt.Num() > 0, FString::Join(Gesetzt, TEXT(", ")));
		return true;
	}
	if (S->TryGetStringField(TEXT("gib"), Wort))
	{
		// 0.9.8: Gegenstand ins Spielerinventar (Klassenpfad, "anzahl"), z. B. Eisenplatten fuer die Feldreparatur
		UClass* Klasse = LoadClass<UFGItemDescriptor>(nullptr, *Wort);
		APlayerController* PC = World->GetFirstPlayerController();
		AFGCharacterPlayer* Spieler = PC ? Cast<AFGCharacterPlayer>(PC->GetPawn()) : nullptr;
		const int32 Anzahl = S->HasField(TEXT("anzahl")) ? static_cast<int32>(S->GetNumberField(TEXT("anzahl"))) : 1;
		// 23.11. (Gegencheck 0.13): negative Anzahl nimmt weg (z. B. alle Coupons fuer "Festplatte abgeben ohne Coupons")
		if (Anzahl < 0 && Klasse && Spieler && Spieler->GetInventory())
		{
			UFGInventoryComponent* Inv = Spieler->GetInventory();
			const int32 Weg = FMath::Min(-Anzahl, Inv->GetNumItems(Klasse));
			if (Weg > 0)
			{
				Inv->Remove(Klasse, Weg);
			}
			Ergebnis(TEXT("Spieler"), FString::Printf(TEXT("nimm %d"), -Anzahl), true, FString::Printf(TEXT("%d x %s weg, %d bleiben"), Weg, *FPaths::GetBaseFilename(Wort), Inv->GetNumItems(Klasse)));
			return true;
		}
		const int32 Rein = Klasse && Spieler && Spieler->GetInventory() ? Spieler->GetInventory()->AddStack(FInventoryStack(Anzahl, Klasse), true) : 0;
		Ergebnis(TEXT("Spieler"), FString::Printf(TEXT("gib %d"), Anzahl), Rein > 0, FString::Printf(TEXT("%d x %s"), Rein, *FPaths::GetBaseFilename(Wort)));
		return true;
	}
	if (S->TryGetStringField(TEXT("schaue"), Wort))
	{
		// 0.10.1: Blick auf einen Turm ("*" = irgendeiner), damit Fotos die Faehigkeits-Effekte zeigen
		ATDTurretBase* Turm = TDTestTurm(World, Wort);
		APlayerController* PC = World->GetFirstPlayerController();
		const FVector Auge = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
		if (Turm && PC)
		{
			PC->SetControlRotation((Turm->GetActorLocation() + FVector(0.f, 0.f, 300.f) - Auge).Rotation());
		}
		Ergebnis(TEXT("Kamera"), FString::Printf(TEXT("schaue %s"), *Wort), Turm && PC,
			Turm ? FString::Printf(TEXT("%s in %.0f m"), *Turm->GetName(), FVector::Dist(Auge, Turm->GetActorLocation()) / 100.f) : FString(TEXT("kein Turm")));
		return true;
	}
	if (S->HasField(TEXT("warteGegner")))
	{
		// 18.11. (Fotos): warten, bis ein Wellengegner hoechstens "warteGegner" m vom Kern entfernt ist (hoechstens "max" s, Standard 120)
		const float Grenze = static_cast<float>(S->GetNumberField(TEXT("warteGegner"))) * 100.f;
		const UTDWaveSubsystem* Waves = World->GetSubsystem<UTDWaveSubsystem>();
		ATDDefenseCore* Kern = nullptr;
		for (TActorIterator<ATDDefenseCore> It(World); It && !Kern; ++It)
		{
			Kern = *It;
		}
		float Naechster = 1e9f;
		if (Waves && Kern)
		{
			for (const AFGCreature* G : Waves->GetLivingWaveCreatures())
			{
				Naechster = G ? FMath::Min(Naechster, FVector::Dist2D(G->GetActorLocation(), Kern->GetActorLocation())) : Naechster;
			}
		}
		const float Max = S->HasField(TEXT("max")) ? static_cast<float>(S->GetNumberField(TEXT("max"))) : 120.f;
		if (Naechster <= Grenze || mSchrittUhr > Max)
		{
			Ergebnis(TEXT("Warten"), FString::Printf(TEXT("Gegner naeher als %.0f m"), Grenze / 100.f), Naechster <= Grenze,
				FString::Printf(TEXT("naechster %.0f m nach %.0f s"), Naechster / 100.f, mSchrittUhr));
			return true;
		}
		return false;
	}
	if (S->TryGetStringField(TEXT("kamera"), Wort))
	{
		// 0.10.2 (Screenshots fuer Handbuch/Mod-Seite): Kamera des Spiels in dritter Person ("dritte") oder zurueck ("erste").
		// "drehen" (Grad) kreist die Kamera um die Figur, die Figur behaelt ihre Richtung - 180 = Pionier schaut in die Kamera.
		// (Test 15.11.: die Figur zu drehen half nicht, die Kamera der dritten Person folgt der Steuerrichtung.)
		APlayerController* PC = World->GetFirstPlayerController();
		AFGCharacterPlayer* Spieler = PC ? Cast<AFGCharacterPlayer>(PC->GetPawn()) : nullptr;
		static TWeakObjectPtr<ACameraActor> FrontKamera;
		if (Spieler && Wort == TEXT("front"))
		{
			// 0.10.2 (Test 15.11.): in dritter Person dreht das Spiel die Figur immer mit dem Ruecken zur Kamera. Fuer ein Bild von
			// vorn eine eigene Kamera vor die Figur stellen. "abstand" m (Standard 3.5), "hoehe" m ueber der Huefte (0.4), "seite" Grad (20)
			Spieler->SetCameraMode(ECameraMode::ECM_ThirdPerson);
			const float Abstand = (S->HasField(TEXT("abstand")) ? static_cast<float>(S->GetNumberField(TEXT("abstand"))) : 3.5f) * 100.f;
			const float Hoehe = (S->HasField(TEXT("hoehe")) ? static_cast<float>(S->GetNumberField(TEXT("hoehe"))) : 0.4f) * 100.f;
			const float Seite = S->HasField(TEXT("seite")) ? static_cast<float>(S->GetNumberField(TEXT("seite"))) : 20.f;
			// "drehen": Figur vorher um so viele Grad drehen (180 = Turm hinter der Figur, also im Bildhintergrund)
			const FRotator Figur(0.f, Spieler->GetActorRotation().Yaw + (S->HasField(TEXT("drehen")) ? static_cast<float>(S->GetNumberField(TEXT("drehen"))) : 0.f), 0.f);
			Spieler->SetActorRotation(Figur);
			PC->SetControlRotation(Figur);   // sonst dreht die dritte Person die Figur zur alten Blickrichtung zurueck
			const FVector Brust = Spieler->GetActorLocation() + FVector(0.f, 0.f, 40.f);
			const FVector Ort = Brust + FRotator(0.f, Figur.Yaw + Seite, 0.f).RotateVector(FVector(Abstand, 0.f, 0.f)) + FVector(0.f, 0.f, Hoehe);
			const FRotator Blick = (Brust - Ort).Rotation();
			if (!FrontKamera.IsValid())
			{
				FActorSpawnParameters Param;
				Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				FrontKamera = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), Ort, Blick, Param);
			}
			if (FrontKamera.IsValid())
			{
				FrontKamera->SetActorLocationAndRotation(Ort, Blick);
				if (UCameraComponent* Linse = FrontKamera->GetCameraComponent())
				{
					Linse->SetConstraintAspectRatio(false);
					Linse->SetFieldOfView(S->HasField(TEXT("fov")) ? static_cast<float>(S->GetNumberField(TEXT("fov"))) : 60.f);
				}
				PC->SetViewTarget(FrontKamera.Get());
			}
			Ergebnis(TEXT("Kamera"), TEXT("kamera front"), FrontKamera.IsValid(), FrontKamera.IsValid() ? TEXT("eigene Kamera vor der Figur") : TEXT("Kamera nicht erzeugt"));
			return true;
		}
		if (PC && Wort == TEXT("frei"))
		{
			// 18.11. (Marius: Bilder fuer Posts, Basis und anrollende Wellen): freie Kamera wie ein Fotomodus, ohne Figur im Bild.
			// Punkte: "kern", "front1".."front4", "gegner" (Mitte der lebenden Wellengegner), "spieler", "fabrik"/"tuerme" (Pruefstand-Bauten).
			// "ort" (Standard kern) + "richtung" (Grad, Welt) oder "richtungZu" (Punkt) * "abstand" m + "seite" m quer + "hoehe" m;
			// Blick auf "blick" (Standard ort) + "blickhoehe" m (3), "fov" (70). Bodenschutz: Kamera mind. 2 m ueber dem Gelaende.
			const UTDWaveSubsystem* Waves = World->GetSubsystem<UTDWaveSubsystem>();
			ATDDefenseCore* Kern = nullptr;
			for (TActorIterator<ATDDefenseCore> It(World); It && !Kern; ++It)
			{
				Kern = *It;
			}
			// Mitte der lebenden Wellengegner (fuer "gegner" und "zwischen")
			FVector GegnerMitte = FVector::ZeroVector;
			int32 GegnerZahl = 0;
			if (Waves)
			{
				for (const AFGCreature* G : Waves->GetLivingWaveCreatures())
				{
					if (G)
					{
						GegnerMitte += G->GetActorLocation();
						++GegnerZahl;
					}
				}
				GegnerMitte = GegnerZahl > 0 ? GegnerMitte / GegnerZahl : GegnerMitte;
			}
			auto Punkt = [&](const FString& Name, FVector& Out) -> bool
			{
				if (Name == TEXT("zwischen") && Kern && GegnerZahl > 0)
				{
					// Punkt auf der Linie Kern -> Gegnermitte, "anteil" 0..1 (Standard 0.5); Test 18.11.: nach 20 s ist die Welle 150 m weit
					const float Anteil = S->HasField(TEXT("anteil")) ? static_cast<float>(S->GetNumberField(TEXT("anteil"))) : 0.5f;
					Out = FMath::Lerp(Kern->GetActorLocation(), GegnerMitte, Anteil);
					return true;
				}
				if (Name == TEXT("kern") && Kern)
				{
					Out = Kern->GetActorLocation();
					return true;
				}
				if (Name == TEXT("manta") || Name == TEXT("vogel"))
				{
					// 25.11.: Luftgegner fotografieren (erster lebender seiner Art)
					UClass* Art = Name == TEXT("manta") ? ATDFliegerManta::StaticClass() : ATDFliegerVogel::StaticClass();
					for (TActorIterator<ATDFlieger> It(World); It; ++It)
					{
						if (It->IsA(Art) && !It->IstTot())
						{
							Out = It->GetActorLocation();
							return true;
						}
					}
					return false;
				}
				if (Name == TEXT("spieler") && PC->GetPawn())
				{
					Out = PC->GetPawn()->GetActorLocation();
					return true;
				}
				if (Name.StartsWith(TEXT("front")) && Waves)
				{
					const int32 i = FCString::Atoi(*Name.Mid(5)) - 1;
					if (Waves->GetFronten().IsValidIndex(i))
					{
						Out = Waves->GetFronten()[i].Ort;
						return true;
					}
					return false;
				}
				if (Name == TEXT("gegner") && GegnerZahl > 0)
				{
					Out = GegnerMitte;
					return true;
				}
				if (Name == TEXT("fabrik") || Name == TEXT("tuerme"))
				{
					// 18.11. (Marius: Bilder einer echten Partie mit Baendern): Mitte der vom Pruefstand gebauten Maschinen bzw. Tuerme
					const bool bTuerme = Name == TEXT("tuerme");
					FVector Summe = FVector::ZeroVector;
					int32 Zahl = 0;
					for (const TWeakObjectPtr<AFGBuildable>& B : mFabrik)
					{
						const FString Klasse = B.IsValid() ? B->GetClass()->GetName() : FString();
						const bool bTurm = Klasse.Contains(TEXT("Turret"));
						const bool bMaschine = Klasse.Contains(TEXT("Miner")) || Klasse.Contains(TEXT("Smelter")) || Klasse.Contains(TEXT("Constructor"));
						if (bTuerme ? bTurm : bMaschine)
						{
							Summe += B->GetActorLocation();
							++Zahl;
						}
					}
					if (Zahl > 0)
					{
						Out = Summe / Zahl;
						return true;
					}
					return false;
				}
				return false;
			};
			auto Text = [&](const TCHAR* Feld, const TCHAR* Standard) { FString W; return S->TryGetStringField(Feld, W) ? W : FString(Standard); };
			auto Wert = [&](const TCHAR* Feld, float Standard) { return S->HasField(Feld) ? static_cast<float>(S->GetNumberField(Feld)) : Standard; };
			FVector Ort, Ziel;
			const FString OrtName = Text(TEXT("ort"), TEXT("kern"));
			const FString BlickName = Text(TEXT("blick"), *OrtName);
			bool bOk = Punkt(OrtName, Ort) && Punkt(BlickName, Ziel);
			float Yaw = Wert(TEXT("richtung"), 0.f);
			FVector ZuPunkt;
			const FString ZuName = Text(TEXT("richtungZu"), TEXT(""));
			if (bOk && !ZuName.IsEmpty())
			{
				bOk = Punkt(ZuName, ZuPunkt);
				Yaw = bOk ? (ZuPunkt - Ort).GetSafeNormal2D().Rotation().Yaw + Wert(TEXT("richtung"), 0.f) : Yaw;
			}
			FString Info = TEXT("Punkt fehlt");
			if (bOk)
			{
				const FRotator Dir(0.f, Yaw, 0.f);
				FVector Kamera = Ort + Dir.RotateVector(FVector(Wert(TEXT("abstand"), 30.f) * 100.f, Wert(TEXT("seite"), 0.f) * 100.f, 0.f))
					+ FVector(0.f, 0.f, Wert(TEXT("hoehe"), 15.f) * 100.f);
				FHitResult Boden;
				FCollisionQueryParams Q(SCENE_QUERY_STAT(TDFotoBoden), false);
				if (World->LineTraceSingleByChannel(Boden, Kamera + FVector(0.f, 0.f, 20000.f), Kamera - FVector(0.f, 0.f, 20000.f), ECC_Visibility, Q)
					&& Kamera.Z < Boden.ImpactPoint.Z + 200.f)
				{
					Kamera.Z = Boden.ImpactPoint.Z + 200.f;
				}
				// Sichtschutz (Test 18.11.: Fels und Kernturm verdeckten das Bild): verdeckt etwas die Sicht zum Ziel (Treffer mehr als
				// 15 m vor dem Ziel), die Kamera in 5-m-Schritten anheben, hoechstens um "anheben" m (Standard 40)
				const FVector ZielPunkt = Ziel + FVector(0.f, 0.f, Wert(TEXT("blickhoehe"), 3.f) * 100.f);
				FCollisionQueryParams Sicht(SCENE_QUERY_STAT(TDFotoSicht), true);
				Sicht.AddIgnoredActor(PC->GetPawn());
				int32 Angehoben = 0;
				for (; Angehoben < FMath::RoundToInt(Wert(TEXT("anheben"), 40.f) / 5.f); ++Angehoben)
				{
					FHitResult Treffer;
					if (!World->LineTraceSingleByChannel(Treffer, Kamera, ZielPunkt, ECC_Visibility, Sicht)
						|| FVector::Dist(Treffer.ImpactPoint, ZielPunkt) < 1500.f)
					{
						break;
					}
					Kamera.Z += 500.f;
				}
				const FRotator Blick = (Ziel + FVector(0.f, 0.f, Wert(TEXT("blickhoehe"), 3.f) * 100.f) - Kamera).Rotation();
				static TWeakObjectPtr<ACameraActor> FreiKamera;
				if (!FreiKamera.IsValid())
				{
					FActorSpawnParameters Param;
					Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
					FreiKamera = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), Kamera, Blick, Param);
				}
				if (FreiKamera.IsValid())
				{
					FreiKamera->SetActorLocationAndRotation(Kamera, Blick);
					if (UCameraComponent* Linse = FreiKamera->GetCameraComponent())
					{
						// 16:9-Bildfeld (Test 18.11.: auf 32:9 gab der 16:9-Zuschnitt nur das halbe Sichtfeld); Seitenbalken schneidet der Zuschnitt weg
						Linse->SetConstraintAspectRatio(true);
						Linse->SetAspectRatio(16.f / 9.f);
						Linse->SetFieldOfView(Wert(TEXT("fov"), 70.f));
					}
					PC->SetViewTarget(FreiKamera.Get());
				}
				bOk = FreiKamera.IsValid();
				Info = FString::Printf(TEXT("%s -> %s, Kamera %.0f m vom Ziel, %.0f m hoch, %d x angehoben, %d Gegner"), *OrtName, *BlickName,
					FVector::Dist(Kamera, Ziel) / 100.f, (Kamera.Z - Ziel.Z) / 100.f, Angehoben, GegnerZahl);
			}
			Ergebnis(TEXT("Kamera"), TEXT("kamera frei"), bOk, Info);
			return true;
		}
		if (Spieler)
		{
			if (PC->GetViewTarget() != Spieler)
			{
				PC->SetViewTarget(Spieler);
			}
			Spieler->SetCameraMode(Wort == TEXT("dritte") ? ECameraMode::ECM_ThirdPerson : ECameraMode::ECM_FirstPerson);
			if (S->HasField(TEXT("drehen")))
			{
				const FRotator Figur(0.f, Spieler->GetActorRotation().Yaw, 0.f);
				FRotator Blick = PC->GetControlRotation();
				Blick.Yaw = Figur.Yaw + static_cast<float>(S->GetNumberField(TEXT("drehen")));
				PC->SetControlRotation(Blick);
				Spieler->SetActorRotation(Figur);
			}
			if (S->HasField(TEXT("neigung")))
			{
				FRotator Blick = PC->GetControlRotation();
				Blick.Pitch = static_cast<float>(S->GetNumberField(TEXT("neigung")));
				PC->SetControlRotation(Blick);
			}
		}
		Ergebnis(TEXT("Kamera"), FString::Printf(TEXT("kamera %s"), *Wort), Spieler != nullptr,
			Spieler ? FString::Printf(TEXT("Modus %d"), static_cast<int32>(Spieler->GetCameraMode())) : FString(TEXT("kein Spieler")));
		return true;
	}
	if (S->TryGetStringField(TEXT("ausruesten"), Wort))
	{
		// 0.10.2: Gegenstand (Klassenpfad) in den Handplatz legen und aktiv schalten, z. B. Gewehr fuer das Schuetzen-Foto
		UClass* Klasse = LoadClass<UFGItemDescriptor>(nullptr, *Wort);
		APlayerController* PC = World->GetFirstPlayerController();
		AFGCharacterPlayer* Spieler = PC ? Cast<AFGCharacterPlayer>(PC->GetPawn()) : nullptr;
		UFGInventoryComponentEquipment* Hand = Spieler ? Spieler->GetEquipmentSlot(EEquipmentSlot::ES_ARMS) : nullptr;
		bool bOk = false;
		bool bErsetzt = false;
		if (Klasse && Hand && Hand->GetSizeLinear() > 0)
		{
			// freier Platz, sonst der aktive Platz (Test 15.11.: im Spielstand waren alle Handplaetze belegt; nur Testkopie)
			int32 Platz = INDEX_NONE;
			for (int32 i = 0; i < Hand->GetSizeLinear() && Platz == INDEX_NONE; ++i)
			{
				if (Hand->IsIndexEmpty(i))
				{
					Platz = i;
				}
			}
			if (Platz == INDEX_NONE)
			{
				Platz = FMath::Clamp(Hand->GetActiveIndex(), 0, Hand->GetSizeLinear() - 1);
				Hand->RemoveAllFromIndex(Platz);
				bErsetzt = true;
			}
			bOk = Hand->AddStackToIndex(Platz, FInventoryStack(1, Klasse), true) > 0;
			Hand->SetActiveIndex(Platz);
		}
		Ergebnis(TEXT("Spieler"), FString::Printf(TEXT("ausruesten %s"), *FPaths::GetBaseFilename(Wort)), bOk,
			!Klasse ? FString(TEXT("Klasse fehlt")) : !Hand ? FString(TEXT("kein Handplatz")) : !bOk ? FString(TEXT("nicht eingelegt"))
			: bErsetzt ? FString(TEXT("in der Hand (aktiven Platz ersetzt)")) : FString(TEXT("in der Hand")));
		return true;
	}
	if (S->HasField(TEXT("zahle")))
	{
		// 0.10.0: Coupons ausgeben wie Turmlevel oder Talente (ZahleEP) - prueft, dass Coupon-Items abgebucht werden
		UTDEinsatzSubsystem* Einsatz = World->GetSubsystem<UTDEinsatzSubsystem>();
		const int32 Preis = static_cast<int32>(S->GetNumberField(TEXT("zahle")));
		const int32 Vorher = Einsatz ? Einsatz->Konto() : 0;
		const FString Fehler = Einsatz ? Einsatz->ZahleEP(Preis, TEXT("Autotest"), true) : FString(TEXT("kein Einsatz"));
		const int32 Nachher = Einsatz ? Einsatz->Konto() : 0;
		Ergebnis(TEXT("Coupons"), FString::Printf(TEXT("zahle %d"), Preis), Fehler.IsEmpty() && Vorher - Nachher == Preis,
			FString::Printf(TEXT("Konto %d -> %d%s"), Vorher, Nachher, Fehler.IsEmpty() ? TEXT("") : *(TEXT(", ") + Fehler)));
		return true;
	}
	if (S->TryGetStringField(TEXT("uebersteuere"), Wort))
	{
		// 0.9.8 P4: Uebersteuern wie der Knopf im Turmfenster ("*" = irgendein Turm)
		ATDTurretBase* Turm = TDTestTurm(World, Wort);
		UTDPionier* Pionier = UTDPionier::Get(World);
		const FString Antwort = Pionier && Turm ? Pionier->Uebersteuere(Turm) : FString(TEXT("kein Turm"));
		Ergebnis(TEXT("Spieler"), TEXT("Uebersteuern"), Turm && Turm->UebersteuernRest() > 0.f, Antwort);
		return true;
	}
	if (S->TryGetStringField(TEXT("spielbau"), Wort))
	{
		// 0.13 K1 (Fahrplan-0.13, Plaene KZ-*): Spielbauten als Ring um den Kern setzen, wie ein Spieler, der den Kern zubaut.
		// "Wand" (8 x 4 m, Lightweight), "Fundament" (8 x 4 m, Lightweight), "Konstruktor" (Maschine, Actor). "ring" = Radius in m
		// (Standard 40), "luecke": true laesst das Stueck im Osten (Winkel 0) frei. Kein Kontingent, kein Material (Testaufbau).
		struct FTDSpielbauArt { const TCHAR* Name; const TCHAR* Klasse; const TCHAR* Rezept; float Abstand; float Hoehe; float Drehung; };
		static const FTDSpielbauArt Arten[] = {
			{ TEXT("Wand"), TEXT("/Game/FactoryGame/Buildable/Building/Wall/Build_Wall_8x4_01.Build_Wall_8x4_01_C"),
				TEXT("/Game/FactoryGame/Recipes/Buildings/Walls/Recipe_Wall_8x4_01.Recipe_Wall_8x4_01_C"), 760.f, -50.f, 0.f },
			{ TEXT("Fundament"), TEXT("/Game/FactoryGame/Buildable/Building/Foundation/Build_Foundation_8x4_01.Build_Foundation_8x4_01_C"),
				TEXT("/Game/FactoryGame/Recipes/Buildings/Foundations/Recipe_Foundation_8x4_01.Recipe_Foundation_8x4_01_C"), 760.f, 150.f, 90.f },
			{ TEXT("Konstruktor"), TEXT("/Game/FactoryGame/Buildable/Factory/ConstructorMk1/Build_ConstructorMk1.Build_ConstructorMk1_C"),
				TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_ConstructorMk1.Recipe_ConstructorMk1_C"), 700.f, -20.f, 90.f },
			{ TEXT("TD-Mauer"), TEXT("/FicsitTD/Buildings/DefenseWall/Build_TD_DefenseWall.Build_TD_DefenseWall_C"),
				TEXT("/FicsitTD/Buildings/DefenseWall/Recipe_TD_DefenseWall.Recipe_TD_DefenseWall_C"), 760.f, -50.f, 0.f },
			{ TEXT("Bolzenturm"), TEXT("/FicsitTD/Buildings/BoltTurret/Build_TD_BoltTurret.Build_TD_BoltTurret_C"),
				TEXT("/FicsitTD/Buildings/BoltTurret/Recipe_TD_BoltTurret.Recipe_TD_BoltTurret_C"), 500.f, -20.f, 0.f } };
		const FTDSpielbauArt* Art = nullptr;
		for (const FTDSpielbauArt& A : Arten)
		{
			Art = Wort == A.Name ? &A : Art;
		}
		ATDDefenseCore* Kern = nullptr;
		for (TActorIterator<ATDDefenseCore> It(World); It && !Kern; ++It)
		{
			Kern = *It;
		}
		UClass* Klasse = Art ? LoadClass<AFGBuildable>(nullptr, Art->Klasse) : nullptr;
		UClass* Rezept = Art ? LoadClass<UFGRecipe>(nullptr, Art->Rezept) : nullptr;
		AFGBuildableSubsystem* Bau = AFGBuildableSubsystem::Get(World);
		const float Radius = (S->HasField(TEXT("ring")) ? static_cast<float>(S->GetNumberField(TEXT("ring"))) : 40.f) * 100.f;
		const bool bLuecke = S->HasField(TEXT("luecke")) && S->GetBoolField(TEXT("luecke"));
		// 23.11. (Gegencheck Konzept, Marius: "Schlangenlinien - dann muss die Wegfindung sauber laufen"): "lueckeWinkel" legt die
		// Luecke auf einen Winkel (0 = Osten, 180 = Westen). Mehrere Ringe mit wechselnder Luecke ergeben ein Labyrinth.
		const float LueckeWinkel = S->HasField(TEXT("lueckeWinkel")) ? static_cast<float>(S->GetNumberField(TEXT("lueckeWinkel"))) : 0.f;
		// 22.11. (Lauf Kern-Zugang-K1: per Code gesetzte Bauten erscheinen nicht im Navigationsnetz, nur in Kacheln, die aus anderem
		// Grund neu gebaut werden - wie die Kernplattform, TDKernplatz AddDirtyArea): "echt": true baut ueber das Hologramm wie der
		// Spieler (Construct), "netz": true erzeugt danach das Netz im Ring neu. Beides zusammen misst, ob echtes Bauen das Netz aktualisiert.
		const bool bEcht = S->HasField(TEXT("echt")) && S->GetBoolField(TEXT("echt"));
		const bool bNetz = S->HasField(TEXT("netzneu")) && S->GetBoolField(TEXT("netzneu"));
		APawn* SpielerFigur = World->GetFirstPlayerController() ? World->GetFirstPlayerController()->GetPawn() : nullptr;
		AFGCharacterPlayer* Spieler = Cast<AFGCharacterPlayer>(SpielerFigur);
		AActor* HoloBesitzer = Spieler && Spieler->GetBuildGun() ? static_cast<AActor*>(Spieler->GetBuildGun()) : static_cast<AActor*>(SpielerFigur);
		int32 Gesetzt = 0, Stuecke = 0, PerHologramm = 0;
		if (Art && Kern && Klasse && Bau)
		{
			const FVector Mitte = Kern->GetActorLocation();
			Stuecke = FMath::Max(6, FMath::CeilToInt(2.f * PI * Radius / Art->Abstand));
			for (int32 k = bLuecke ? 1 : 0; k < Stuecke; ++k)
			{
				const float Winkel = LueckeWinkel + 360.f * k / Stuecke;
				FVector Ort = Mitte + FRotator(0.f, Winkel, 0.f).Vector() * Radius;
				// Boden unter dem Platz (Gelaende und Bauten)
				FHitResult Boden;
				FCollisionObjectQueryParams Statisch(ECC_WorldStatic);
				if (World->LineTraceSingleByObjectType(Boden, Ort + FVector(0.f, 0.f, 4000.f), Ort - FVector(0.f, 0.f, 4000.f), Statisch))
				{
					Ort.Z = Boden.ImpactPoint.Z;
				}
				Ort.Z += Art->Hoehe;
				// lange Seite tangential, damit der Ring geschlossen ist (Drehung je Art, "drehung" im Plan ueberschreibt)
				const float Zusatz = S->HasField(TEXT("drehung")) ? static_cast<float>(S->GetNumberField(TEXT("drehung"))) : Art->Drehung;
				const FTransform T(FRotator(0.f, Winkel + Zusatz, 0.f), Ort);
				if (bEcht && Rezept && HoloBesitzer)
				{
					AFGHologram* Holo = AFGHologram::SpawnHologramFromRecipe(Rezept, HoloBesitzer, Ort, SpielerFigur);
					if (Holo)
					{
						Holo->SetActorLocationAndRotation(Ort, T.GetRotation());
						TArray<AActor*> Kinder;
						AActor* Neu = Holo->Construct(Kinder, Bau->GetNewNetConstructionID());
						Holo->Destroy();
						FTDSpielbau Eintrag;
						Eintrag.Klasse = Klasse->GetName();
						Eintrag.Lage = T;
						const AFGBuildable* NeuBau = Cast<AFGBuildable>(Neu);
						Eintrag.Actor = NeuBau && !NeuBau->GetIsLightweightTemporary() ? Neu : nullptr;
						mSpielbau.Add(Eintrag);
						++Gesetzt;
						++PerHologramm;
						continue;
					}
				}
				if (AFGBuildable* Neu = Bau->BeginSpawnBuildable(Klasse, T))
				{
					Neu->SetBuiltWithRecipe(Rezept);
					Neu->FinishSpawning(T);
					FTDSpielbau Eintrag;
					Eintrag.Klasse = Klasse->GetName();
					Eintrag.Lage = T;
					Eintrag.Actor = IsValid(Neu) && !Neu->GetIsLightweightTemporary() ? Neu : nullptr;
					mSpielbau.Add(Eintrag);
					++Gesetzt;
				}
			}
		}
		// 22.11. Messung (Lauf K1b: geschlossene Ringe aus Spielwaenden und Konstruktoren blieben auch nach Netzumbau "Frei"):
		// wirkt das zuletzt gesetzte Teil ueberhaupt aufs Navigationsnetz? Strahl quer durch das Teil, Treffer aufloesen.
		if (Kern && mSpielbau.Num() > 0)
		{
			const FTransform& Letzte = mSpielbau.Last().Lage;
			const FVector Aussen = (Letzte.GetLocation() - Kern->GetActorLocation()).GetSafeNormal2D();
			const FVector Hoch(0.f, 0.f, 150.f);
			TArray<FHitResult> Treffer;
			FCollisionObjectQueryParams Objekte;
			Objekte.AddObjectTypesToQuery(ECC_WorldStatic);
			Objekte.AddObjectTypesToQuery(ECC_WorldDynamic);
			World->LineTraceMultiByObjectType(Treffer, Letzte.GetLocation() + Aussen * 800.f + Hoch, Letzte.GetLocation() - Aussen * 800.f + Hoch, Objekte);
			FString Mess = TEXT("kein Treffer");
			for (const FHitResult& Hit : Treffer)
			{
				const UPrimitiveComponent* Teil = Hit.GetComponent();
				const AActor* Besitzer = Hit.GetActor();
				FInstanceHandle Handle;
				AAbstractInstanceManager* Manager = AAbstractInstanceManager::GetInstanceManager(World);
				if (Manager && Manager->ResolveHit(Hit, Handle) && Handle.GetOwner())
				{
					Besitzer = Handle.GetOwner();
				}
				if (!Besitzer || (!Besitzer->IsA<AFGBuildable>() && !Besitzer->IsA<AFGLightweightBuildableSubsystem>()))
				{
					continue;
				}
				int32 Netzwirksam = 0, Alle = 0;
				if (Besitzer && Besitzer->IsA<AFGBuildable>())
				{
					TArray<UPrimitiveComponent*> Teile;
					Besitzer->GetComponents<UPrimitiveComponent>(Teile);
					for (const UPrimitiveComponent* P : Teile)
					{
						++Alle;
						Netzwirksam += P && P->CanEverAffectNavigation() && P->IsNavigationRelevant() ? 1 : 0;
					}
				}
				Mess = FString::Printf(TEXT("Treffer %s / %s: Kollision CanEverAffectNavigation %d, IsNavigationRelevant %d, Profil %s; Besitzer %s, netzwirksame Komponenten %d von %d"),
					Teil ? *Teil->GetClass()->GetName() : TEXT("-"), Teil ? *Teil->GetName() : TEXT("-"), Teil && Teil->CanEverAffectNavigation() ? 1 : 0,
					Teil && Teil->IsNavigationRelevant() ? 1 : 0, Teil ? *Teil->GetCollisionProfileName().ToString() : TEXT("-"), Besitzer ? *Besitzer->GetClass()->GetName() : TEXT("-"), Netzwirksam, Alle);
				break;
			}
			UE_LOG(LogFicsitTD, Log, TEXT("Autotest: Spielbau-Messung %s: %s"), *Wort, *Mess);
		}
		if (bNetz && Kern)
		{
			if (UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World))
			{
				Nav->AddDirtyArea(FBox::BuildAABB(Kern->GetActorLocation(), FVector(Radius + 2000.f, Radius + 2000.f, 3000.f)), ENavigationDirtyFlag::All);
			}
		}
		UE_LOG(LogFicsitTD, Log, TEXT("Autotest: Spielbau %s als Ring %.0f m, %d von %d Stuecken gesetzt (%d per Hologramm)%s%s"), *Wort, Radius / 100.f, Gesetzt, Stuecke,
			PerHologramm, bLuecke ? TEXT(", Luecke im Osten") : TEXT(""), bNetz ? TEXT(", Netz im Ring neu erzeugt") : TEXT(""));
		Ergebnis(TEXT("Spielbau"), S->HasField(TEXT("text")) ? S->GetStringField(TEXT("text")) : Wort, Gesetzt > 0,
			!Art ? FString(TEXT("unbekannte Art (Wand, Fundament, Konstruktor)")) : !Kern ? FString(TEXT("kein Kern"))
			: FString::Printf(TEXT("%d von %d Stuecken, Ring %.0f m%s"), Gesetzt, Stuecke, Radius / 100.f, bLuecke ? TEXT(", Luecke im Osten") : TEXT("")));
		return true;
	}
	if (S->TryGetStringField(TEXT("hologramm"), Wort))
	{
		// 0.13 K4/K2: Hologramm aus dem Rezept (Klassenpfad) bei "winkel"/"abstand" (m) vom Kern, Platzpruefung wie die Bau-Pistole,
		// Ablehnungsgruende auslesen. "erwartet": Klassenname eines Grundes (z. B. TDCDKernAbriegelung) oder "" = keiner.
		UClass* Rezept = LoadClass<UFGRecipe>(nullptr, *Wort);
		ATDDefenseCore* KernH = nullptr;
		for (TActorIterator<ATDDefenseCore> It(World); It && !KernH; ++It) { KernH = *It; }
		APawn* FigurH = World->GetFirstPlayerController() ? World->GetFirstPlayerController()->GetPawn() : nullptr;
		AFGCharacterPlayer* SpielerH = Cast<AFGCharacterPlayer>(FigurH);
		AActor* BesitzerH = SpielerH && SpielerH->GetBuildGun() ? static_cast<AActor*>(SpielerH->GetBuildGun()) : static_cast<AActor*>(FigurH);
		TArray<FString> Gruende;
		bool bDa = false;
		if (Rezept && KernH && BesitzerH)
		{
			const float Winkel = S->HasField(TEXT("winkel")) ? static_cast<float>(S->GetNumberField(TEXT("winkel"))) : 0.f;
			const float Abstand = S->HasField(TEXT("abstand")) ? static_cast<float>(S->GetNumberField(TEXT("abstand"))) * 100.f : 0.f;
			FVector Ort = KernH->GetActorLocation() + FRotator(0.f, Winkel, 0.f).Vector() * Abstand;
			FHitResult Boden;
			if (World->LineTraceSingleByObjectType(Boden, Ort + FVector(0.f, 0.f, 4000.f), Ort - FVector(0.f, 0.f, 4000.f), FCollisionObjectQueryParams(ECC_WorldStatic)))
			{
				Ort.Z = Boden.ImpactPoint.Z;
			}
			const float Drehung = S->HasField(TEXT("drehung")) ? static_cast<float>(S->GetNumberField(TEXT("drehung"))) : Winkel + 90.f;
			// 05.12. (K6): "zelle": [x, y] der Karte (Mitte auf Blockhoehe), "versatz": [dx, dy] m daneben. "einrasten": true setzt das
			// Hologramm wie die Bau-Pistole ueber einen Bodentreffer und prueft danach, ob es auf der Platzmitte steht (90-Grad-Drehung).
			const TArray<TSharedPtr<FJsonValue>>* ZelleFeld = nullptr;
			const bool bZelle = S->TryGetArrayField(TEXT("zelle"), ZelleFeld) && ZelleFeld->Num() == 2;
			FIntPoint HZelle(0, 0);
			FVector Platzmitte = FVector::ZeroVector;
			if (bZelle)
			{
				HZelle = FIntPoint(int32((*ZelleFeld)[0]->AsNumber()), int32((*ZelleFeld)[1]->AsNumber()));
				Platzmitte = TDKartenPlaetze::Mitte(KernH, HZelle);
				Ort = Platzmitte;
				const TArray<TSharedPtr<FJsonValue>>* Versatz = nullptr;
				if (S->TryGetArrayField(TEXT("versatz"), Versatz) && Versatz->Num() == 2)
				{
					Ort += FVector((*Versatz)[0]->AsNumber() * 100.f, (*Versatz)[1]->AsNumber() * 100.f, 0.f);
				}
				Boden = FHitResult();
				if (World->LineTraceSingleByObjectType(Boden, Ort + FVector(0.f, 0.f, 3000.f), Ort - FVector(0.f, 0.f, 3000.f), FCollisionObjectQueryParams(ECC_WorldStatic)))
				{
					Ort.Z = Boden.ImpactPoint.Z;
				}
			}
			const bool bEinrasten = bZelle && S->HasField(TEXT("einrasten")) && S->GetBoolField(TEXT("einrasten"));
			if (AFGHologram* Holo = AFGHologram::SpawnHologramFromRecipe(Rezept, BesitzerH, Ort, FigurH))
			{
				Holo->SetActorLocationAndRotation(Ort, FRotator(0.f, Drehung, 0.f));
				if (bEinrasten && Boden.bBlockingHit)
				{
					Holo->SetHologramLocationAndRotation(Boden);
					const FVector Jetzt = Holo->GetActorLocation();
					const float Gier = FMath::Fmod(FMath::Abs(Holo->GetActorRotation().Yaw) + 0.5f, 90.f);
					const bool bMitte = FVector::Dist2D(Jetzt, Platzmitte) < 10.f && FMath::Abs(Jetzt.Z - Platzmitte.Z) < 10.f && Gier < 1.f;
					Gruende.Add(bMitte ? TEXT("eingerastet") : FString::Printf(TEXT("nicht eingerastet (%.0f cm von der Mitte, Drehung %.0f)"),
						FVector::Dist(Jetzt, Platzmitte), Holo->GetActorRotation().Yaw));
				}
				Holo->ValidatePlacementAndCost(SpielerH ? SpielerH->GetInventory() : nullptr);
				TArray<TSubclassOf<UFGConstructDisqualifier>> Liste;
				Holo->GetConstructDisqualifiers(Liste);
				for (const TSubclassOf<UFGConstructDisqualifier>& D : Liste)
				{
					Gruende.Add(GetNameSafe(D.Get()));
				}
				Holo->Destroy();
				bDa = true;
			}
		}
		const FString Erwartet = S->HasField(TEXT("erwartet")) ? S->GetStringField(TEXT("erwartet")) : FString();
		const FString Liste = FString::Join(Gruende, TEXT(", "));
		const bool bOk = bDa && (Erwartet.IsEmpty() ? !Liste.Contains(TEXT("TDCD")) : Liste.Contains(Erwartet)) && !Liste.Contains(TEXT("nicht eingerastet"));
		UE_LOG(LogFicsitTD, Log, TEXT("Autotest: Hologramm %s: Gruende [%s]"), *Wort, *Liste);
		Ergebnis(TEXT("Hologramm"), S->HasField(TEXT("text")) ? S->GetStringField(TEXT("text")) : Wort, bOk,
			!bDa ? FString(TEXT("kein Hologramm")) : Liste.IsEmpty() ? FString(TEXT("keine Gruende")) : Liste);
		return true;
	}
	if (S->HasField(TEXT("mitspielerNach")))
	{
		// 22.12. (K11, Host): den Mitspieler auf eine Kartenzelle stellen - {"mitspielerNach": [x, y]}; "gibRezept" (Klassenpfad) mit
		// "anzahl" legt ihm die Zutaten fuer so viele Bauten ins Inventar (nur der Server darf das)
		const TArray<TSharedPtr<FJsonValue>>* NZelle = nullptr;
		ATDDefenseCore* KernN = nullptr;
		for (TActorIterator<ATDDefenseCore> It(World); It && !KernN; ++It) { KernN = *It; }
		AFGCharacterPlayer* Anderer = nullptr;
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It && !Anderer; ++It)
		{
			const APlayerController* PCN = It->Get();
			Anderer = PCN && !PCN->IsLocalController() ? Cast<AFGCharacterPlayer>(PCN->GetPawn()) : nullptr;
		}
		bool bOk = false;
		FString Ist = !KernN ? TEXT("kein Kern") : TEXT("kein Mitspieler");
		if (KernN && Anderer && S->TryGetArrayField(TEXT("mitspielerNach"), NZelle) && NZelle->Num() == 2)
		{
			const FIntPoint Z(int32((*NZelle)[0]->AsNumber()), int32((*NZelle)[1]->AsNumber()));
			FVector Ort = TDKartenPlaetze::Mitte(KernN, Z);
			const TCHAR Art = TDKartenPlaetze::Art(KernN, Z);
			Ort.Z = (Art == TEXT('T') || Art == TEXT('#') ? KernN->mKarteBlockOben : KernN->mKarteWegOben) + 150.f;
			bOk = Anderer->TeleportTo(Ort, Anderer->GetActorRotation(), false, true);
			Ist = FString::Printf(TEXT("Zelle (%d, %d) %s, %s"), Z.X, Z.Y, *Ort.ToCompactString(), bOk ? TEXT("versetzt") : TEXT("Versetzen abgelehnt"));
			if (S->TryGetStringField(TEXT("gibRezept"), Wort))
			{
				UClass* RezeptN = LoadClass<UFGRecipe>(nullptr, *Wort);
				const int32 Mal = S->HasField(TEXT("anzahl")) ? int32(S->GetNumberField(TEXT("anzahl"))) : 1;
				int32 Arten = 0;
				if (RezeptN && Anderer->GetInventory())
				{
					for (const FItemAmount& Zutat : UFGRecipe::GetIngredients(World, TSubclassOf<UFGRecipe>(RezeptN)))
					{
						Arten += Anderer->GetInventory()->AddStack(FInventoryStack(Zutat.Amount * Mal, Zutat.ItemClass), true) > 0 ? 1 : 0;
					}
				}
				Ist += FString::Printf(TEXT(", Material fuer %d Bauten (%d Sorten)"), Mal, Arten);
				bOk = bOk && Arten > 0;
			}
		}
		Ergebnis(TEXT("Spieler"), TEXT("Mitspieler auf Kartenzelle"), bOk, Ist);
		return true;
	}
	if (S->TryGetStringField(TEXT("mitspielerBaut"), Wort))
	{
		// 22.12. (K11, Mitspieler): bauen wie von Hand - Bau-Pistole mit Rezept, Blick auf die Zielzelle, Abzug. Der Bau laeuft ueber
		// den Server. "von": [x, y] Standzelle, "zelle": [x, y] Ziel, "erwartet": Grund im Hologramm ("" = keiner), "gebaut": steht
		// danach ein Turm mehr auf der Zielzelle? "ohneRegel": true schaltet die Bauregeln dieses Rechners ab (nur der Server prueft).
		static int32 BPhase = 0;
		static float BSeit = 0.f, BLetzterSprung = -10.f;
		static int32 BVorher = 0;
		static FString BGruende;
		if (mSchrittUhr <= Dt + 0.01f)
		{
			BPhase = 0;
			BSeit = 0.f;
			BLetzterSprung = -10.f;
			BVorher = 0;
			BGruende.Reset();
		}
		UClass* RezeptB = LoadClass<UFGRecipe>(nullptr, *Wort);
		ATDDefenseCore* KernB = nullptr;
		for (TActorIterator<ATDDefenseCore> It(World); It && !KernB; ++It) { KernB = *It; }
		APlayerController* PCB = World->GetFirstPlayerController();
		AFGCharacterPlayer* Ich = PCB ? Cast<AFGCharacterPlayer>(PCB->GetPawn()) : nullptr;
		const TArray<TSharedPtr<FJsonValue>>* VonFeld = nullptr;
		const TArray<TSharedPtr<FJsonValue>>* ZielFeld = nullptr;
		const FString Titel = S->HasField(TEXT("text")) ? S->GetStringField(TEXT("text")) : Wort;
		auto Ende = [&](bool bOk, const FString& Ist)
		{
			GTDTestOhneBauregel = false;
			if (Ich && Ich->IsBuildGunEquipped())
			{
				Ich->UnequipBuildGun();
			}
			Ergebnis(TEXT("Bau-Pistole"), Titel, bOk, Ist);
			return true;
		};
		if (!RezeptB || !KernB || !KernB->IstKartenKern() || !Ich || !Ich->GetBuildGun() || !S->TryGetArrayField(TEXT("von"), VonFeld) || VonFeld->Num() != 2
			|| !S->TryGetArrayField(TEXT("zelle"), ZielFeld) || ZielFeld->Num() != 2)
		{
			return Ende(false, FString::Printf(TEXT("Rezept %d, Kern %d, Kartenkern %d, Figur %d"), RezeptB ? 1 : 0, KernB ? 1 : 0, KernB && KernB->IstKartenKern() ? 1 : 0, Ich ? 1 : 0));
		}
		auto OrtVon = [KernB](const FIntPoint& Z)
		{
			FVector O = TDKartenPlaetze::Mitte(KernB, Z);
			const TCHAR A = TDKartenPlaetze::Art(KernB, Z);
			O.Z = A == TEXT('T') || A == TEXT('#') ? KernB->mKarteBlockOben : KernB->mKarteWegOben;
			return O;
		};
		const FIntPoint BVon(int32((*VonFeld)[0]->AsNumber()), int32((*VonFeld)[1]->AsNumber()));
		const FIntPoint BZiel(int32((*ZielFeld)[0]->AsNumber()), int32((*ZielFeld)[1]->AsNumber()));
		auto ZaehleZiel = [&]()
		{
			int32 N = 0;
			for (TActorIterator<ATDTurretBase> It(World); It; ++It)
			{
				FIntPoint Z;
				N += TDKartenPlaetze::Zelle(KernB, It->GetActorLocation(), Z) && Z == BZiel ? 1 : 0;
			}
			return N;
		};
		if (BPhase == 0)
		{
			// Stand abwarten: der Host versetzt die Figur, dieser Rechner hilft alle 3 s nach
			const FVector Steh = OrtVon(BVon);
			const float Weg = FVector::Dist2D(Ich->GetActorLocation(), Steh);
			const bool bDa = Weg < 300.f && FMath::Abs(Ich->GetActorLocation().Z - Steh.Z) < 300.f;
			if (!bDa)
			{
				BSeit = mSchrittUhr;
				if (mSchrittUhr - BLetzterSprung >= 3.f)
				{
					BLetzterSprung = mSchrittUhr;
					Ich->TeleportTo(Steh + FVector(0.f, 0.f, 150.f), Ich->GetActorRotation(), false, true);
				}
				return mSchrittUhr < 60.f ? false : Ende(false, FString::Printf(TEXT("steht nach 60 s nicht auf der Standzelle, %.0f m entfernt"), Weg / 100.f));
			}
			if (mSchrittUhr - BSeit < 2.f)
			{
				return false;
			}
			GTDTestOhneBauregel = S->HasField(TEXT("ohneRegel")) && S->GetBoolField(TEXT("ohneRegel"));
			BVorher = ZaehleZiel();
			Ich->HotKeyRecipe(RezeptB);
			BPhase = 1;
			BSeit = mSchrittUhr;
			return false;
		}
		const UFGBuildGunStateBuild* BauZustand = Cast<UFGBuildGunStateBuild>(Ich->GetBuildGun()->GetBuildGunStateFor(EBuildGunState::BGS_BUILD));
		AFGHologram* HoloB = BauZustand ? BauZustand->GetHologram() : nullptr;
		if (BPhase == 1)
		{
			FVector Auge;
			FRotator Blick;
			PCB->GetPlayerViewPoint(Auge, Blick);
			PCB->SetControlRotation((OrtVon(BZiel) - Auge).Rotation());
			if (!HoloB || mSchrittUhr - BSeit < 4.f)
			{
				return mSchrittUhr - BSeit < 20.f ? false : Ende(false, FString::Printf(TEXT("kein Hologramm nach 20 s (Bau-Pistole in der Hand: %d)"), Ich->IsBuildGunEquipped() ? 1 : 0));
			}
			TArray<TSubclassOf<UFGConstructDisqualifier>> Liste;
			HoloB->GetConstructDisqualifiers(Liste);
			TArray<FString> Namen;
			for (const TSubclassOf<UFGConstructDisqualifier>& D : Liste)
			{
				Namen.Add(GetNameSafe(D.Get()));
			}
			BGruende = FString::Join(Namen, TEXT(", "));
			UE_LOG(LogFicsitTD, Log, TEXT("Autotest: Bau-Pistole, Ziel (%d, %d), Hologramm %.0f cm neben der Zellmitte, Gruende [%s]%s"), BZiel.X, BZiel.Y,
				FVector::Dist2D(HoloB->GetActorLocation(), OrtVon(BZiel)), *BGruende, GTDTestOhneBauregel ? TEXT(", Bauregeln hier aus") : TEXT(""));
			Ich->GetBuildGun()->OnPrimaryFirePressed();
			BPhase = 2;
			BSeit = mSchrittUhr;
			return false;
		}
		if (BPhase == 2)
		{
			Ich->GetBuildGun()->OnPrimaryFireReleased();
			BPhase = 3;
			return false;
		}
		if (mSchrittUhr - BSeit < 6.f)
		{
			return false;
		}
		const int32 Neu = ZaehleZiel() - BVorher;
		const FString Erwartet = S->HasField(TEXT("erwartet")) ? S->GetStringField(TEXT("erwartet")) : FString();
		const bool bSoll = S->HasField(TEXT("gebaut")) && S->GetBoolField(TEXT("gebaut"));
		// ohne erwarteten Grund muss das Hologramm ganz ohne Grund sein, sonst sagt "nicht gebaut" nichts ueber den Server
		const bool bGrundOk = Erwartet.IsEmpty() ? BGruende.IsEmpty() : BGruende.Contains(Erwartet);
		return Ende(bGrundOk && Neu == (bSoll ? 1 : 0), FString::Printf(TEXT("Gruende [%s], %d neue Tuerme auf Zelle (%d, %d)"), *BGruende, Neu, BZiel.X, BZiel.Y));
	}
	if (S->HasField(TEXT("netzunterbau")))
	{
		// 22.11. Messung: Navigationsnetz in der Grundflaeche jedes von "spielbau" gesetzten Teils (Projektion, 40 cm seitlich).
		// Netz am Boden unter dem Teil = das Teil wirkt nicht aufs Netz; Netz auf dem Dach = begehbar, aber Sperre
		UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
		int32 Boden = 0, Dach = 0, Ohne = 0;
		TArray<FString> MitNetz;
		for (const FTDSpielbau& E : mSpielbau)
		{
			const FVector P = E.Lage.GetLocation();
			FNavLocation Ort;
			if (Nav && Nav->ProjectPointToNavigation(P, Ort, FVector(40.f, 40.f, 1200.f)))
			{
				(Ort.Location.Z > P.Z + 250.f ? Dach : Boden) += 1;
				if (MitNetz.Num() < 6)
				{
					MitNetz.Add(FString::Printf(TEXT("%s (Netz %.0f cm hoeher, Gier %.0f)"), *P.ToCompactString(), Ort.Location.Z - P.Z, E.Lage.Rotator().Yaw));
				}
			}
			else
			{
				++Ohne;
			}
		}
		const FString Ist = FString::Printf(TEXT("%d Teile: Netz am Boden %d, auf dem Dach %d, ohne Netz %d (Netz im Umbau %d)"), mSpielbau.Num(), Boden, Dach, Ohne,
			Nav && Nav->IsNavigationBuildInProgress() ? 1 : 0);
		UE_LOG(LogFicsitTD, Log, TEXT("Autotest: Netz unter Spielbau: %s%s%s"), *Ist, MitNetz.Num() ? TEXT(" - mit Netz: ") : TEXT(""), *FString::Join(MitNetz, TEXT("; ")));
		Ergebnis(TEXT("Netz"), TEXT("unter Spielbau"), mSpielbau.Num() > 0, Ist);
		return true;
	}
	if (S->HasField(TEXT("netzauffrischen")))
	{
		// 22.11. (Kern-Zugang K1): Navigationsnetz im Umkreis (m) um den Kern neu erzeugen, wie TDKernplatz nach der Plattform
		const float Umkreis = static_cast<float>(S->GetNumberField(TEXT("netzauffrischen"))) * 100.f;
		ATDDefenseCore* NetzKern = nullptr;
		for (TActorIterator<ATDDefenseCore> It(World); It && !NetzKern; ++It)
		{
			NetzKern = *It;
		}
		UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
		if (Nav && NetzKern)
		{
			Nav->AddDirtyArea(FBox::BuildAABB(NetzKern->GetActorLocation(), FVector(Umkreis, Umkreis, 3000.f)), ENavigationDirtyFlag::All);
		}
		Ergebnis(TEXT("Netz"), FString::Printf(TEXT("neu erzeugen %.0f m"), Umkreis / 100.f), Nav && NetzKern, NetzKern ? TEXT("Kacheln angestossen") : TEXT("kein Kern"));
		return true;
	}
	if (S->HasField(TEXT("raeume")))
	{
		// 05.12. (K6): Turm auf dem Kartenplatz "raeume": [x, y] zerstoeren, wie wenn er im Kampf faellt (Platz wird frei)
		const TArray<TSharedPtr<FJsonValue>>* RZelle = nullptr;
		ATDDefenseCore* KernR = nullptr;
		for (TActorIterator<ATDDefenseCore> It(World); It && !KernR; ++It) { KernR = *It; }
		AFGBuildable* Turm = nullptr;
		if (KernR && S->TryGetArrayField(TEXT("raeume"), RZelle) && RZelle->Num() == 2)
		{
			TDKartenPlaetze::Veraltet();
			Turm = TDKartenPlaetze::TurmAuf(KernR, FIntPoint(int32((*RZelle)[0]->AsNumber()), int32((*RZelle)[1]->AsNumber())));
		}
		const FString Name = GetNameSafe(Turm);
		if (ATDTurretBase* TB = Cast<ATDTurretBase>(Turm))
		{
			TB->TurnOffAndDestroy();
		}
		else if (Turm)
		{
			Turm->Destroy();
		}
		TDKartenPlaetze::Veraltet();
		Ergebnis(TEXT("Pruefstand"), S->HasField(TEXT("text")) ? S->GetStringField(TEXT("text")) : FString(TEXT("Platz raeumen")), Turm != nullptr,
			Turm ? FString::Printf(TEXT("%s zerstoert"), *Name) : FString(TEXT("kein Turm auf dem Platz")));
		return true;
	}
	if (S->TryGetStringField(TEXT("entferne"), Wort))
	{
		// 0.13 K1: alles, was "spielbau" gesetzt hat, wieder entfernen (Lightweight ueber Klasse und Lage wie /td s0 abrissalle)
		int32 Entfernt = 0;
		const int32 Gesamt = mSpielbau.Num();
		TArray<FLightweightBuildableInstanceRef> Ziele;
		AFGLightweightBuildableSubsystem* Leicht = AFGLightweightBuildableSubsystem::Get(World);
		for (const FTDSpielbau& E : mSpielbau)
		{
			// Actor (Maschine) abreissen; zusaetzlich nach einer Lightweight-Instanz an derselben Stelle suchen, falls der Bau
			// nach FinishSpawning doch in eine Instanz umgewandelt wurde
			if (AActor* A = E.Actor.Get())
			{
				A->Destroy();
				++Entfernt;
			}
			if (!Leicht)
			{
				continue;
			}
			for (const TPair<TSubclassOf<AFGBuildable>, TArray<FRuntimeBuildableInstanceData>>& P : Leicht->GetAllLightweightBuildableInstances())
			{
				if (!P.Key || P.Key->GetName() != E.Klasse)
				{
					continue;
				}
				for (int32 i = 0; i < P.Value.Num(); ++i)
				{
					if (P.Value[i].IsValid() && P.Value[i].Transform.GetLocation().Equals(E.Lage.GetLocation(), 5.f))
					{
						FLightweightBuildableInstanceRef Ref;
						Ref.Initialize(Leicht, P.Key, i);
						Ziele.Add(Ref);
					}
				}
			}
		}
		// erst sammeln, dann entfernen - Remove() aendert die Tabelle
		for (FLightweightBuildableInstanceRef& Ref : Ziele)
		{
			Entfernt += Ref.IsValid() && Ref.Remove() ? 1 : 0;
		}
		Entfernt = FMath::Min(Entfernt, Gesamt);
		// Netz um den Kern neu erzeugen, damit die Luecken sofort begehbar sind (wie beim Setzen mit "netz")
		if (S->HasField(TEXT("netzneu")) && S->GetBoolField(TEXT("netzneu")) && Gesamt > 0)
		{
			UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
			FBox Kasten(ForceInit);
			for (const FTDSpielbau& E : mSpielbau)
			{
				Kasten += E.Lage.GetLocation();
			}
			if (Nav && Kasten.IsValid)
			{
				Nav->AddDirtyArea(Kasten.ExpandBy(FVector(1500.f, 1500.f, 1500.f)), ENavigationDirtyFlag::All);
			}
		}
		mSpielbau.Reset();
		UE_LOG(LogFicsitTD, Log, TEXT("Autotest: Spielbau entfernt, %d von %d Stuecken"), Entfernt, Gesamt);
		// 23.11. (Labyrinth-Nachtest: Gegner zerstoerten eine Mauer, "101 von 102"): "zerstoertErlaubt" laesst im Lauf zerstoerte Teile zu
		const bool bZerstoertOk = S->HasField(TEXT("zerstoertErlaubt")) && S->GetBoolField(TEXT("zerstoertErlaubt"));
		Ergebnis(TEXT("Spielbau"), TEXT("entferne"), Gesamt > 0 && (Entfernt == Gesamt || (bZerstoertOk && Entfernt > 0)),
			FString::Printf(TEXT("%d von %d entfernt%s"), Entfernt, Gesamt, bZerstoertOk && Entfernt < Gesamt ? TEXT(" (Rest im Lauf zerstoert)") : TEXT("")));
		return true;
	}
	if (S->HasField(TEXT("schadebau")))
	{
		// 0.9.8 P4: Turm beschaedigen (Anteil der Max-LP), fuer Feldreparatur und Bollwerk
		const float Anteil = S->GetNumberField(TEXT("schadebau"));
		ATDTurretBase* Turm = TDTestTurm(World, TEXT("*"));
		if (Turm)
		{
			Turm->ApplyTDDamage(Anteil * Turm->GetTDMaxHealth(), nullptr);
		}
		Ergebnis(TEXT("Bau"), FString::Printf(TEXT("Schaden %.0f %%"), Anteil * 100.f), Turm && Turm->IsTDIntact(),
			Turm ? FString::Printf(TEXT("%s %.0f / %.0f LP"), *Turm->GetName(), Turm->GetTDHealth(), Turm->GetTDMaxHealth()) : TEXT("kein Turm"));
		return true;
	}
	if (S->HasField(TEXT("markiere")))
	{
		// 0.9.7 P2: lebende Wellengegner markieren wie ein Spielertreffer (0 = alle) - prueft Turm-Zielwahl, Bonus und Assists
		const int32 Anzahl = static_cast<int32>(S->GetNumberField(TEXT("markiere")));
		UTDPionier* Pionier = UTDPionier::Get(World);
		const UTDWaveSubsystem* Waves = World->GetSubsystem<UTDWaveSubsystem>();
		int32 Markiert = 0;
		for (AFGCreature* C : Waves ? Waves->GetLivingWaveCreatures() : TArray<AFGCreature*>())
		{
			if (Pionier && (Anzahl <= 0 || Markiert < Anzahl))
			{
				Pionier->Markiere(C);
				++Markiert;
			}
		}
		Ergebnis(TEXT("Spieler"), FString::Printf(TEXT("markiere %d"), Anzahl), Markiert > 0, FString::Printf(TEXT("%d Gegner markiert"), Markiert));
		return true;
	}
	if (S->TryGetStringField(TEXT("pionier"), Wort))
	{
		// 0.9.7 P2: Wert der laufenden Wellenbilanz > 0 (Markiert, MarkBonus, Assists, Treffer, Schaden)
		const UTDPionier* Pionier = UTDPionier::Get(World);
		const UTDPionier::FSpielerBilanz B = Pionier ? Pionier->GetWellenBilanz() : UTDPionier::FSpielerBilanz();
		const TMap<FString, float> Werte = { { TEXT("Markiert"), float(B.Markiert) }, { TEXT("MarkBonus"), B.MarkBonus }, { TEXT("Assists"), float(B.Assists) },
			{ TEXT("Treffer"), float(B.Treffer) }, { TEXT("Repariert"), B.Repariert }, { TEXT("Uebersteuert"), float(B.Uebersteuert) }, { TEXT("Gerettet"), float(B.Gerettet) },
			{ TEXT("Nachschub"), float(B.Nachschub) }, { TEXT("JagdSchaden"), B.JagdSchaden }, { TEXT("Sammelbefehle"), float(B.Sammelbefehle) } };
		const float* Gefunden = Werte.Find(Wort);
		const float Wert = Gefunden ? *Gefunden : B.Schaden;
		Ergebnis(TEXT("Spieler"), FString::Printf(TEXT("Bilanz %s > 0"), *Wort), Wert > 0.f,
			FString::Printf(TEXT("%s = %.0f (Markiert %d, Markierungsbonus %.0f, Assists %d, Treffer %d, Schaden %.0f, repariert %.0f, gerettet %d)"), *Wort, Wert, B.Markiert, B.MarkBonus, B.Assists, B.Treffer, B.Schaden, B.Repariert, B.Gerettet));
		return true;
	}
	if (S->HasField(TEXT("kernfaellt")))
	{
		// 0.9.6: Niederlage nachstellen (Kern-Menue nach dem Ende pruefen)
		bool bGefallen = false;
		for (TActorIterator<ATDDefenseCore> It(World); It; ++It)
		{
			It->ApplyTDDamage(It->GetTDHealth() + 1.f, nullptr);
			bGefallen = !It->IsTDIntact();
		}
		Ergebnis(TEXT("Kern"), TEXT("faellt"), bGefallen);
		return true;
	}
	if (S->HasField(TEXT("endeknopf")))
	{
		// 0.9.6: "neustart" oder "beenden" wie die Knoepfe im Kern-Menue nach Sieg oder Niederlage
		UTDEinsatzSubsystem* Einsatz = World->GetSubsystem<UTDEinsatzSubsystem>();
		const FString Knopf = S->GetStringField(TEXT("endeknopf"));
		const int32 Vorher = Einsatz ? Einsatz->LaufEnde() : -1;
		APlayerController* PC = World->GetFirstPlayerController();
		const FString Antwort = !Einsatz ? FString(TEXT("kein Einsatz")) : Knopf == TEXT("neustart") ? Einsatz->StarteNeu(PC ? PC->GetPawn() : nullptr) : Einsatz->BeendeNachEnde();
		Ergebnis(TEXT("Ende"), FString::Printf(TEXT("%s (Ende vorher %d)"), *Knopf, Vorher), Vorher != 0, Antwort);
		return true;
	}
	if (S->TryGetStringField(TEXT("erforsche"), Wort))
	{
		// 0.75: Forschung direkt geben wie das MAM (Spiel-Delegate laeuft, stille Turm-Rezepte kommen mit); MAM-Sperren gelten hier nicht
		const FTDForschungKnoten* K = TDForschung::Finde(Wort);
		UClass* Klasse = K ? LoadClass<UFGSchematic>(nullptr, *K->Pfad) : nullptr;
		AFGSchematicManager* Schemata = AFGSchematicManager::Get(World);
		APlayerController* PC = World->GetFirstPlayerController();
		// 17.11. (P11, Marius: Forschung im Pruefstand mit echten Festplatten): "echt": true bezahlt wie das MAM aus dem Inventar
		// und beachtet Welle, Voraussetzungen und Gabelungen; ohne "echt" wie bisher direkt geschenkt
		if (K && Klasse && Schemata && S->HasField(TEXT("echt")) && S->GetBoolField(TEXT("echt")))
		{
			FString Status;
			const ETDForschungZustand Zustand = TDForschung::Zustand(World, *K);
			TDForschung::StatusTitel(World, *K, Status);
			AFGCharacterPlayer* Figur = PC ? Cast<AFGCharacterPlayer>(PC->GetPawn()) : nullptr;
			UFGInventoryComponent* Inventar = Figur ? Figur->GetInventory() : nullptr;
			UClass* Platte = LoadClass<UFGItemDescriptor>(nullptr, TEXT("/Game/FactoryGame/Resource/Environment/CrashSites/Desc_HardDrive.Desc_HardDrive_C"));
			const int32 Hat = (Inventar && Platte) ? Inventar->GetNumItems(Platte) : 0;
			if (Zustand != ETDForschungZustand::Moeglich || Hat < K->FP)
			{
				Ergebnis(TEXT("Forschung"), Wort + TEXT(" (echt)"), false, FString::Printf(TEXT("%s, Festplatten %d / %d"), *Status, Hat, K->FP));
				return true;
			}
			if (K->FP > 0)
			{
				Inventar->Remove(Platte, K->FP);
			}
			Schemata->GiveAccessToSchematic(Klasse, Figur);
			Ergebnis(TEXT("Forschung"), Wort + TEXT(" (echt)"), Schemata->IsSchematicPurchased(Klasse), FString::Printf(TEXT("%d Festplatten bezahlt, %d uebrig"), K->FP, Hat - K->FP));
			return true;
		}
		if (Klasse && Schemata)
		{
			Schemata->GiveAccessToSchematic(Klasse, PC ? Cast<AFGCharacterPlayer>(PC->GetPawn()) : nullptr);
		}
		Ergebnis(TEXT("Forschung"), Wort, Klasse && Schemata && Schemata->IsSchematicPurchased(Klasse), Klasse ? TEXT("gegeben") : TEXT("Knoten unbekannt"));
		return true;
	}
	if (S->TryGetStringField(TEXT("uebertakte"), Wort))
	{
		// 0.75: Energiesplitter in den ersten Turm des Typs legen und den Takt hochsetzen (wie im Maschinenfenster)
		ATDTurretBase* Turm = TDTestTurm(World, Wort);
		const int32 Anzahl = S->HasField(TEXT("splitter")) ? static_cast<int32>(S->GetNumberField(TEXT("splitter"))) : 1;
		UClass* Splitter = LoadClass<UFGItemDescriptor>(nullptr, TEXT("/Game/FactoryGame/Resource/Environment/Crystal/Desc_CrystalShard.Desc_CrystalShard_C"));
		UFGInventoryComponent* Platz = Turm ? Turm->GetPotentialInventory() : nullptr;
		if (!Turm || !Platz || !Splitter)
		{
			Ergebnis(TEXT("Uebertakten"), Wort, false, !Turm ? TEXT("kein Turm") : !Platz ? TEXT("keine Splitter-Plaetze") : TEXT("Splitter-Item fehlt"));
			return true;
		}
		const int32 Gelegt = Platz->AddStack(FInventoryStack(Anzahl, Splitter), true);
		const float Ziel = FMath::Min(Turm->GetCurrentMaxPotential(), 1.f + 0.5f * Gelegt);
		Turm->SetPendingPotential(Ziel);
		// Test 0.75: 0 Splitter angenommen -> Groesse, Erlaubnis und Filter des Inventars mitschreiben
		Ergebnis(TEXT("Uebertakten"), Wort, Gelegt == Anzahl, FString::Printf(TEXT("%d Splitter, Ziel %.0f %%, hoechstens %.0f %% | Inventar %d Plaetze, Splitter erlaubt %d, an Platz 0 %d"),
			Gelegt, Ziel * 100.f, Turm->GetCurrentMaxPotential() * 100.f, Platz->GetSizeLinear(), Platz->IsItemAllowed(Splitter) ? 1 : 0, Platz->IsItemAllowed(Splitter, 0) ? 1 : 0));
		return true;
	}
	if (S->TryGetStringField(TEXT("oeffne"), Wort))
	{
		// 0.75 (A4): Fenster fuer Fotos oeffnen - "MAM" oder ein Turmtyp (Maschinenfenster mit Turmwerten)
		APlayerController* PC = World->GetFirstPlayerController();
		AFGHUD* HUD = PC ? Cast<AFGHUD>(PC->GetHUD()) : nullptr;
		AFGBuildable* Ziel = nullptr;
		if (Wort == TEXT("MAM"))
		{
			for (TActorIterator<AFGBuildableMAM> It(World); It && !Ziel; ++It)
			{
				Ziel = *It;
			}
		}
		else if (Wort == TEXT("Shop"))
		{
			// 0.12 E1 (Shop-Prototyp): Fenster des AWESOME-Shops
			for (TActorIterator<AFGBuildableResourceSinkShop> It(World); It && !Ziel; ++It)
			{
				Ziel = *It;
			}
		}
		else if (Wort == TEXT("Kern"))
		{
			// 0.9.6: Kern-Menue (Laden mit Kategorien) fotografieren
			for (TActorIterator<ATDDefenseCore> It(World); It && !Ziel; ++It)
			{
				Ziel = *It;
			}
		}
		else
		{
			Ziel = TDTestTurm(World, Wort);
		}
		// GetInteractWidgetClass ist protected -> Feld mInteractWidgetSoftClass ueber die Reflexion lesen
		TSubclassOf<UFGInteractWidget> Fenster = nullptr;
		if (Ziel)
		{
			if (const FSoftClassProperty* Feld = FindFProperty<FSoftClassProperty>(AFGBuildable::StaticClass(), TEXT("mInteractWidgetSoftClass")))
			{
				Fenster = Cast<UClass>(Feld->GetPropertyValue_InContainer(Ziel).LoadSynchronous());
			}
		}
		if (HUD && Ziel && Fenster)
		{
			HUD->OpenInteractUI(Fenster, Ziel);
		}
		Ergebnis(TEXT("Fenster"), Wort, HUD && Ziel && Fenster, !Ziel ? TEXT("nicht gebaut") : !Fenster ? TEXT("kein Fenster") : TEXT("geoeffnet"));
		return true;
	}
	const TArray<TSharedPtr<FJsonValue>>* Ort = nullptr;
	if (S->TryGetArrayField(TEXT("klick"), Ort) && Ort->Num() == 2)
	{
		// 0.75 (A4): Mausklick an einer Stelle des Spielfensters (Anteil 0..1 von links oben), z. B. einen MAM-Baum waehlen.
		// Bewegen, druecken und erst nach 0,3 s loslassen (Test 0.75: alles im selben Bild hob den Eintrag nur hervor)
		TSharedPtr<SWindow> Fenster = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWindow() : nullptr;
		if (!Fenster.IsValid() || !FSlateApplication::IsInitialized())
		{
			Ergebnis(TEXT("Klick"), TEXT("kein Spielfenster"), false);
			return true;
		}
		const FVector2D Pos = Fenster->GetPositionInScreen() + Fenster->GetSizeInScreen() * FVector2D((*Ort)[0]->AsNumber(), (*Ort)[1]->AsNumber());
		FSlateApplication& App = FSlateApplication::Get();
		if (mSchrittUhr <= Dt + 0.01f)
		{
			App.SetCursorPos(Pos);
			App.ProcessMouseMoveEvent(FPointerEvent(0, Pos, Pos - FVector2D(1.f, 1.f), TSet<FKey>(), EKeys::Invalid, 0, FModifierKeysState()));
			return false;
		}
		if (!mKlickUnten)
		{
			App.ProcessMouseButtonDownEvent(nullptr, FPointerEvent(0, Pos, Pos, TSet<FKey>({ EKeys::LeftMouseButton }), EKeys::LeftMouseButton, 0, FModifierKeysState()));
			mKlickUnten = true;
			return false;
		}
		if (mSchrittUhr < 1.2f)
		{
			return false;
		}
		App.ProcessMouseButtonUpEvent(FPointerEvent(0, Pos, Pos, TSet<FKey>(), EKeys::LeftMouseButton, 0, FModifierKeysState()));
		mKlickUnten = false;
		Ergebnis(TEXT("Klick"), FString::Printf(TEXT("%.3f / %.3f"), (*Ort)[0]->AsNumber(), (*Ort)[1]->AsNumber()), true);
		return true;
	}
	if (S->HasField(TEXT("schliesse")))
	{
		APlayerController* PC = World->GetFirstPlayerController();
		AFGHUD* HUD = PC ? Cast<AFGHUD>(PC->GetHUD()) : nullptr;
		if (HUD && HUD->GetGameUI())
		{
			HUD->GetGameUI()->PopAllWidgets();
		}
		// 21.11. (C11): auch das Bonusfenster nach der Bosswelle ("spaeter waehlen")
		for (TObjectIterator<UTDBonusFenster> It; It; ++It)
		{
			if (It->GetWorld() == World && It->IsInViewport())
			{
				It->Waehle(-1);
			}
		}
		UTDAbschlussFenster::SchliesseAlle(World);   // 0.14 (E6)
		return true;
	}
	if (S->TryGetStringField(TEXT("foto"), Wort))
	{
		// ein Bild je Schritt; die Aufnahme kommt mit dem naechsten gezeichneten Bild, darum kurz warten
		if (!mFotoAngefordert)
		{
			// mit Oberflaeche (Test 0.75: ohne fehlten die Fenster); 0.10.2: "ohneHUD": true fuer Screenshots fuers Handbuch
			const bool bOhneHUD = S->HasField(TEXT("ohneHUD")) && S->GetBoolField(TEXT("ohneHUD"));
			bool bMitHUD = !bOhneHUD;
			// 13.12.2026 (Fix A, Absturz Fensterbild): ein Foto mit HUD laeuft ueber den Slate-Renderer und ist nur sicher, wenn
			// das Spielfenster gezeichnet wird. Sonst warten; nach FotoFensterFrist ohne HUD aufnehmen (eigener Weg ueber den
			// Viewport, ohne Slate-Zustand) und das als Warnung ausweisen.
			// Testschalter (Plan Foto-Fenster): "fensterFrist" verkuerzt die Frist, "fensterPruefung": false nimmt wie vor dem Fix
			// sofort auf - nur fuer den Nachweis, dass das Sicherheitsnetz (Fix B) den Absturz abfaengt.
			const float FotoFensterFrist = S->HasField(TEXT("fensterFrist")) ? S->GetNumberField(TEXT("fensterFrist")) : 30.f;
			const bool bFensterPruefung = !S->HasField(TEXT("fensterPruefung")) || S->GetBoolField(TEXT("fensterPruefung"));
			FString Grund;
			if (bMitHUD && bFensterPruefung && !TDSpielfensterWirdGezeichnet(&Grund))
			{
				if (mSchrittUhr < FotoFensterFrist)
				{
					if (mSchrittUhr <= Dt + 0.01f)
					{
						++mFotoGewartet;
						UE_LOG(LogFicsitTD, Log, TEXT("Fensterbild: Foto %s wartet auf das Spielfenster (%s)"), *Wort, *Grund);
					}
					return false;
				}
				bMitHUD = false;
				++mFotoOhneFenster;
				UE_LOG(LogFicsitTD, Warning, TEXT("Fensterbild: Foto %s ohne HUD - Spielfenster seit %.0f s nicht gezeichnet (%s)"), *Wort,
					mSchrittUhr, *Grund);
			}
			else if (bMitHUD && bFensterPruefung && mSchrittUhr > Dt + 0.01f)
			{
				UE_LOG(LogFicsitTD, Log, TEXT("Fensterbild: Foto %s - Spielfenster nach %.0f s wieder gezeichnet"), *Wort, mSchrittUhr);
			}
			const FString Pfad = FPaths::Combine(Ordner(), TEXT("Autotest"), TEXT("Bilder"), Wort + TEXT(".png"));
			IFileManager::Get().MakeDirectory(*FPaths::GetPath(Pfad), true);
			FScreenshotRequest::RequestScreenshot(Pfad, bMitHUD, false);
			mFotoAngefordert = true;
			mFotoUhr = mSchrittUhr;
			mFotoMitHUDOffen = bMitHUD;
			Ergebnis(TEXT("Foto"), Wort, true, bMitHUD || bOhneHUD ? Pfad : Pfad + TEXT(" (ohne HUD, Spielfenster nicht gezeichnet)"));
		}
		return mSchrittUhr >= mFotoUhr + 2.f;
	}
	if (S->TryGetStringField(TEXT("fenster"), Wort))
	{
		// 13.12.2026 (Plan Foto-Fenster): Spielfenster minimieren/wiederherstellen wie ein Spieler mit der Taskleiste
		const TSharedPtr<SWindow> Fenster = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWindow() : nullptr;
		if (mSchrittUhr <= Dt + 0.01f)
		{
			if (!Fenster.IsValid() || (Wort != TEXT("minimieren") && Wort != TEXT("wiederherstellen")))
			{
				Ergebnis(TEXT("Fenster"), Wort, false, TEXT("kein Spielfenster oder unbekannt (minimieren/wiederherstellen)"));
				return true;
			}
			Wort == TEXT("minimieren") ? Fenster->Minimize() : Fenster->Restore();
		}
		if (mSchrittUhr < 2.f)
		{
			return false;
		}
		FString Grund;
		const bool bGezeichnet = TDSpielfensterWirdGezeichnet(&Grund);
		const bool bOk = Wort == TEXT("minimieren") ? !bGezeichnet : bGezeichnet;
		Ergebnis(TEXT("Fenster"), Wort, bOk, bGezeichnet ? FString(TEXT("wird gezeichnet")) : Grund);
		return true;
	}
	Ergebnis(TEXT("Schritt"), TEXT("unbekannter Schritt"), false);
	return true;
}

bool UTDAutotest::Pruefe(UWorld* World, const TSharedPtr<FJsonObject>& S, FString& OutIst)
{
	const FString Name = S->GetStringField(TEXT("pruefe"));
	if (Name == TEXT("TestKnoepfe"))
	{
		// 16.11. (Spielersicht): sichtbare Entwickler-Knoepfe im offenen Kern-Menue; "soll" = erwartete Liste (Standard: keine)
		const FString Soll = S->HasField(TEXT("soll")) ? S->GetStringField(TEXT("soll")) : FString();
		bool bOffen = false;
		TArray<FString> Ist;
		for (TObjectIterator<UTDKernTerminal> It; It; ++It)
		{
			if (It->GetWorld() == World && It->GetCachedWidget().IsValid())
			{
				Ist = It->SichtbareTestKnoepfe();
				bOffen = true;
			}
		}
		OutIst = !bOffen ? FString(TEXT("Kern-Menue nicht offen")) : Ist.Num() ? FString::Join(Ist, TEXT(", ")) : FString(TEXT("keine"));
		return bOffen && FString::Join(Ist, TEXT(", ")) == Soll;
	}
	// 0.12 (C7): Plus-Knoepfe im Laden des offenen Kern-Menues - "soll": "frei" (mindestens einer bedienbar) oder "gesperrt" (keiner)
	if (Name == TEXT("LadenKnoepfe"))
	{
		bool bOffen = false;
		int32 Frei = 0, Alle = 0;
		for (TObjectIterator<UTDKernTerminal> It; It; ++It)
		{
			if (It->GetWorld() == World && It->GetCachedWidget().IsValid())
			{
				Frei = It->FreiePlusKnoepfe(Alle);
				bOffen = true;
			}
		}
		const UTDEinsatzSubsystem* EinsatzLaden = World->GetSubsystem<UTDEinsatzSubsystem>();
		OutIst = !bOffen ? FString(TEXT("Kern-Menue nicht offen"))
			: FString::Printf(TEXT("%d von %d Plus-Knoepfen frei, Konto %d"), Frei, Alle, EinsatzLaden ? EinsatzLaden->Konto() : -1);
		const FString Soll = S->HasField(TEXT("soll")) ? S->GetStringField(TEXT("soll")) : FString(TEXT("frei"));
		return bOffen && Alle > 0 && (Soll == TEXT("gesperrt") ? Frei == 0 : Frei > 0);
	}
	// 17.11. (P16/A12): darf der erste Turm des Typs abgerissen werden? "turm" (Standard Bolzenturm), "soll" true/false
	if (Name == TEXT("Abriss"))
	{
		ATDTurretBase* Turm = TDTestTurm(World, S->HasField(TEXT("turm")) ? S->GetStringField(TEXT("turm")) : TEXT("Bolzenturm"));
		if (!Turm)
		{
			OutIst = TEXT("kein Turm");
			return false;
		}
		const bool bDarf = IFGDismantleInterface::Execute_CanDismantle(Turm);
		TArray<TSubclassOf<UFGConstructDisqualifier>> Gruende;
		IFGDismantleInterface::Execute_GetDismantleDisqualifiers(Turm, Gruende, TArray<AActor*>());
		OutIst = FString::Printf(TEXT("%s, %d Gruende"), bDarf ? TEXT("abreissbar") : TEXT("gesperrt"), Gruende.Num());
		return !S->HasField(TEXT("soll")) || S->GetBoolField(TEXT("soll")) == bDarf;
	}
	// 17.11. (P16/A13): Welle, fuer die "ab Welle" freigibt; "soll" = erwartete Zahl
	if (Name == TEXT("FreigabeWelle"))
	{
		const UTDWaveSubsystem* Waves = World->GetSubsystem<UTDWaveSubsystem>();
		const int32 Ist = Waves ? Waves->GetFreigabeWelle() : -1;
		OutIst = FString::Printf(TEXT("%d (Welle %d, laeuft %d)"), Ist, Waves ? Waves->GetWelle() : -1, Waves && Waves->LaeuftWelle() ? 1 : 0);
		return !S->HasField(TEXT("soll")) || int32(S->GetNumberField(TEXT("soll"))) == Ist;
	}
	if (Name == TEXT("Bestwert"))
	{
		// 0.14 (E2): Bestwert im Profil - "modus", "platz" ("*" = alle Orte), "stufe", optional "spieler", "soll"
		UTDProfil* Profil = UTDProfil::Get(World);
		const int32 Wert = Profil ? Profil->Bestwert(S->GetStringField(TEXT("modus")), S->GetStringField(TEXT("platz")), static_cast<int32>(S->GetNumberField(TEXT("stufe"))),
			S->HasField(TEXT("spieler")) ? static_cast<int32>(S->GetNumberField(TEXT("spieler"))) : 1) : -1;
		OutIst = FString::FromInt(Wert);
		return Profil && (!S->HasField(TEXT("soll")) || Wert == static_cast<int32>(S->GetNumberField(TEXT("soll"))));
	}
	if (Name == TEXT("FreieStufe"))
	{
		// 0.14 (E6): hoechste freie Stufe (1 Normal, 2 Hart, 3 Albtraum) - "soll"
		// 08.12. (K9): "karten": true/false prueft die Sperre der Karten bzw. des Einsatzes, sonst die des laufenden Spielmodus
		bool bNotausgang = false;
		const int32 Frei = S->HasField(TEXT("karten")) ? UTDKernplatz::FreieStufeFuer(World, S->GetBoolField(TEXT("karten")), &bNotausgang)
			: UTDKernplatz::FreieStufe(World, &bNotausgang);
		OutIst = FString::Printf(TEXT("%d%s"), Frei, bNotausgang ? TEXT(" (Notausgang)") : TEXT(""));
		return !S->HasField(TEXT("soll")) || Frei == static_cast<int32>(S->GetNumberField(TEXT("soll")));
	}
	if (Name == TEXT("GewaehlteStufe"))
	{
		// 0.14 (E6): Stufe eines Laufs nach der Deckelung - "ort" = Stufe des Startorts (0..3), "soll"
		const int32 Ort = S->HasField(TEXT("ort")) ? static_cast<int32>(S->GetNumberField(TEXT("ort"))) : 0;
		const int32 Wunsch = UTDKernplatz::GewuenschteStufe(World, Ort);
		const int32 Stufe = UTDKernplatz::GewaehlteStufe(World, Ort);
		OutIst = FString::Printf(TEXT("%d (gewuenscht %d, frei bis %d)"), Stufe, Wunsch, UTDKernplatz::FreieStufe(World));
		return !S->HasField(TEXT("soll")) || Stufe == static_cast<int32>(S->GetNumberField(TEXT("soll")));
	}
	if (Name == TEXT("Medaillen"))
	{
		// 0.14 (E6): Eintrag der Laufbahn - "modus", "platz", "stufe", optional "spieler"; geprueft werden "welle" (genau),
		// "sieg" (bool), "siegkern" (mindestens), "eintraege" (Zahl aller Eintraege im Profil)
		UTDProfil* Profil = UTDProfil::Get(World);
		const TArray<FTDProfilEintrag> Alle = Profil ? Profil->Eintraege() : TArray<FTDProfilEintrag>();
		if (S->HasField(TEXT("eintraege")))
		{
			OutIst = FString::Printf(TEXT("%d Eintraege"), Alle.Num());
			return Alle.Num() == static_cast<int32>(S->GetNumberField(TEXT("eintraege")));
		}
		const FString Modus = S->GetStringField(TEXT("modus"));
		const FString Platz = S->GetStringField(TEXT("platz"));
		const int32 Stufe = static_cast<int32>(S->GetNumberField(TEXT("stufe")));
		const int32 Spieler = S->HasField(TEXT("spieler")) ? static_cast<int32>(S->GetNumberField(TEXT("spieler"))) : 1;
		const FTDProfilEintrag* E = Alle.FindByPredicate([&](const FTDProfilEintrag& X) { return X.Modus == Modus && X.Platz == Platz && X.Stufe == Stufe && X.Spieler == Spieler; });
		if (!E)
		{
			OutIst = TEXT("kein Eintrag");
			return false;
		}
		OutIst = FString::Printf(TEXT("Welle %d, %s, Kern %d %%, %d Laeufe%s"), E->Welle, E->bSieg ? TEXT("Sieg") : TEXT("kein Sieg"), E->SiegKern, E->Laeufe,
			E->bHerausforderung ? TEXT(", Kartenherausforderung") : TEXT(""));
		return (!S->HasField(TEXT("welle")) || E->Welle == static_cast<int32>(S->GetNumberField(TEXT("welle"))))
			&& (!S->HasField(TEXT("herausforderung")) || E->bHerausforderung == S->GetBoolField(TEXT("herausforderung")))   // 08.12. K9
			&& (!S->HasField(TEXT("sieg")) || E->bSieg == S->GetBoolField(TEXT("sieg")))
			&& (!S->HasField(TEXT("siegkern")) || E->SiegKern >= static_cast<int32>(S->GetNumberField(TEXT("siegkern"))));
	}
	if (Name == TEXT("Abschlussfenster"))
	{
		// 0.14 (E6): Zahl der offenen Abschlussfenster auf diesem Rechner - "soll" (Standard 1)
		int32 Offen = 0;
		for (TObjectIterator<UTDAbschlussFenster> It; It; ++It)
		{
			if (It->GetWorld() == World && It->IsInViewport())
			{
				++Offen;
			}
		}
		OutIst = FString::Printf(TEXT("%d offen"), Offen);
		return Offen == (S->HasField(TEXT("soll")) ? static_cast<int32>(S->GetNumberField(TEXT("soll"))) : 1);
	}
	if (Name == TEXT("ProfilPfad"))
	{
		// 0.14 (E2): Zustandszeile des Profils (Pfad, Konto, Eintraege, Herkunft) enthaelt "enthaelt" (Standard: Profil-Test)
		UTDProfil* Profil = UTDProfil::Get(World);
		OutIst = Profil ? Profil->Zustand() : FString(TEXT("kein Profil"));
		// "nicht": darf nicht vorkommen (z. B. "Konto lokal" - das Profil muss im Ordner des Plattformkontos liegen)
		return Profil && OutIst.Contains(S->HasField(TEXT("enthaelt")) ? S->GetStringField(TEXT("enthaelt")) : FString(TEXT("Profil-Test")))
			&& !(S->HasField(TEXT("nicht")) && OutIst.Contains(S->GetStringField(TEXT("nicht"))));
	}
	if (Name == TEXT("Version"))
	{
		const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("FicsitTD"));
		OutIst = Plugin.IsValid() ? Plugin->GetDescriptor().VersionName : TEXT("nicht geladen");
		return !S->HasField(TEXT("soll")) || OutIst == S->GetStringField(TEXT("soll"));
	}
	if (Name == TEXT("Optik"))
	{
		// Optik-Durchgang 16.11.2026 (P3): je Turm/Tor kein Original-Strommast oder -Statusmast als Teil, keine Nebelflaeche des
		// Spiel-Vorbilds im Umkreis von 6 m, Stromanschluss im eigenen Klarraum (sonst haengt das Kabel ausserhalb des Sockels)
		TArray<FString> Fehler;
		int32 Bauten = 0;
		TArray<const UInstancedStaticMeshComponent*> Nebel;
		for (TObjectIterator<UInstancedStaticMeshComponent> It; It; ++It)
		{
			if (It->GetWorld() == World && It->GetStaticMesh() && It->GetStaticMesh()->GetName().Contains(TEXT("FogPlane")))
			{
				Nebel.Add(*It);
			}
		}
		for (TActorIterator<AFGBuildable> It(World); It; ++It)
		{
			if (!Cast<ATDTurretBase>(*It) && !Cast<ATDGate>(*It))
			{
				continue;
			}
			++Bauten;
			const FString Wer = It->GetClass()->GetName().Replace(TEXT("Build_TD_"), TEXT("")).Replace(TEXT("_C"), TEXT(""));
			TInlineComponentArray<UStaticMeshComponent*> Teile(*It);
			for (const UStaticMeshComponent* T : Teile)
			{
				const FString M = T->GetStaticMesh() ? T->GetStaticMesh()->GetName() : FString();
				if (M == TEXT("SM_PowerPoleWall_MK1") || M == TEXT("SM_ProductionLight_01"))
				{
					Fehler.Add(FString::Printf(TEXT("%s: %s"), *Wer, *M));
				}
			}
			TArray<FFGClearanceData> Klar;
			IFGClearanceInterface::Execute_GetClearanceData(*It, Klar);
			const FBox Box = Klar.Num() ? Klar[0].ClearanceBox.ExpandBy(FVector(15.f, 15.f, 0.f)) : FBox(ForceInit);
			TInlineComponentArray<UFGPowerConnectionComponent*> Strom(*It);
			for (const UFGPowerConnectionComponent* P : Strom)
			{
				const FVector L = It->GetActorTransform().InverseTransformPosition(P->GetComponentLocation());
				if (Box.IsValid && (L.X < Box.Min.X || L.X > Box.Max.X || L.Y < Box.Min.Y || L.Y > Box.Max.Y))
				{
					Fehler.Add(FString::Printf(TEXT("%s: Stromanschluss %s ausserhalb des Klarraums"), *Wer, *L.ToCompactString()));
				}
			}
			for (const UInstancedStaticMeshComponent* N : Nebel)
			{
				for (int32 i = 0; i < N->GetInstanceCount(); ++i)
				{
					FTransform T;
					if (N->GetInstanceTransform(i, T, true) && FVector::Dist(T.GetLocation(), It->GetActorLocation()) < 600.f)
					{
						Fehler.Add(FString::Printf(TEXT("%s: Nebelflaeche"), *Wer));
						break;
					}
				}
			}
		}
		OutIst = FString::Printf(TEXT("%d Bauten, %d Befunde%s%s"), Bauten, Fehler.Num(), Fehler.Num() ? TEXT(": ") : TEXT(""),
			*FString::Join(TArray<FString>(Fehler.GetData(), FMath::Min(Fehler.Num(), 6)), TEXT("; ")));
		return Bauten > 0 && Fehler.Num() == 0;
	}
	if (Name == TEXT("KernLebt"))
	{
		for (TActorIterator<ATDDefenseCore> It(World); It; ++It)
		{
			const float Prozent = 100.f * It->GetTDHealth() / FMath::Max(1.f, It->GetTDMaxHealth());
			OutIst = FString::Printf(TEXT("%.0f %%"), Prozent);
			return Prozent >= (S->HasField(TEXT("min")) ? S->GetNumberField(TEXT("min")) : 1.0);
		}
		OutIst = TEXT("kein Kern");
		return false;
	}
	if (Name == TEXT("WelleAbgewehrt") || Name == TEXT("SchadenJeTurmart"))
	{
		const UTDWellenStatistik* Statistik = UTDWellenStatistik::Get(World);
		const UTDWaveSubsystem* Waves = World->GetSubsystem<UTDWaveSubsystem>();
		if (!Statistik || Statistik->Verlauf().Num() == 0)
		{
			OutIst = TEXT("keine Wellenstatistik");
			return false;
		}
		const FTDWellenStat& W = Statistik->Verlauf().Last();
		if (Name == TEXT("WelleAbgewehrt"))
		{
			OutIst = FString::Printf(TEXT("Welle %d, %d Gegner, %.0f s, Kern %.0f -> %.0f %%"), W.Welle, W.Gegner, W.Dauer, W.KernStart, W.KernEnde);
			// 0.14 (Befund Testfenster 2): mit "welle" muss es die Statistik genau dieser Welle sein - sonst bestand die Pruefung
			// mit der vorigen Welle, wenn der Kern in der laufenden gefallen war
			if (S->HasField(TEXT("welle")) && W.Welle != static_cast<int32>(S->GetNumberField(TEXT("welle"))))
			{
				OutIst += FString::Printf(TEXT(" (erwartet Welle %d)"), static_cast<int32>(S->GetNumberField(TEXT("welle"))));
				return false;
			}
			return W.KernEnde > 0.f && (!Waves || !Waves->LaeuftWelle());
		}
		TArray<FString> Teile;
		bool bAlle = W.Tuerme.Num() > 0;
		for (const FTDTurmStat& T : W.Tuerme)
		{
			Teile.Add(FString::Printf(TEXT("%s x%d: %.0f"), *T.Art, T.Anzahl, T.Schaden));
			bAlle &= T.Anzahl == 0 || T.Schaden > 0.f;
		}
		OutIst = Teile.Num() ? FString::Join(Teile, TEXT(", ")) : TEXT("keine Tuerme");
		return bAlle;
	}
	if (Name == TEXT("Forschung"))
	{
		const FString Knoten = S->GetStringField(TEXT("knoten"));
		const bool bHat = TDForschung::Hat(World, *Knoten);
		const bool bSoll = !S->HasField(TEXT("erwartet")) || S->GetBoolField(TEXT("erwartet"));
		OutIst = FString::Printf(TEXT("%s %s"), *Knoten, bHat ? TEXT("erforscht") : TEXT("nicht erforscht"));
		return bHat == bSoll;
	}
	if (Name == TEXT("TurmWert"))
	{
		// 0.75: Messwert am ersten Turm eines Typs gegen Soll (Toleranz absolut, Standard 0,01)
		const FString Typ = S->GetStringField(TEXT("turm"));
		const FString Wert = S->GetStringField(TEXT("wert"));
		const ATDTurretBase* Turm = TDTestTurm(World, Typ);
		if (!Turm)
		{
			OutIst = FString::Printf(TEXT("kein %s gebaut"), *Typ);
			return false;
		}
		float Ist = Turm->TestWert(Wert);
		FString Bereich = TEXT("");
		if (S->HasField(TEXT("summe")) && S->GetBoolField(TEXT("summe")))
		{
			// 0.13: Zaehler ueber alle Tuerme des Typs (Flieger kommen je Lauf aus anderer Richtung,
			// der erste Turm allein ist kein verlaesslicher Messpunkt)
			Ist = 0.f;
			int32 Anzahl = 0;
			for (TActorIterator<ATDTurretBase> It(World); It; ++It)
			{
				if (Typ == TEXT("*") || It->GetTurmName() == Typ)
				{
					const float W = It->TestWert(Wert);
					if (W >= 0.f)
					{
						Ist += W;
						++Anzahl;
					}
				}
			}
			Bereich = FString::Printf(TEXT(" (Summe ueber %d Tuerme)"), Anzahl);
		}
		const double Soll = S->GetNumberField(TEXT("soll"));
		const double Tol = S->HasField(TEXT("toleranz")) ? S->GetNumberField(TEXT("toleranz")) : 0.01;
		if (S->HasField(TEXT("min")))
		{
			// 0.83: Wirkung der Bauten nachweisen (mindestens so viel)
			const double Min = S->GetNumberField(TEXT("min"));
			OutIst = FString::Printf(TEXT("%s %s = %.3f%s (mindestens %.3f)"), *Typ, *Wert, Ist, *Bereich, Min);
			return Ist >= Min;
		}
		OutIst = FString::Printf(TEXT("%s %s = %.3f%s (Soll %.3f)"), *Typ, *Wert, Ist, *Bereich, Soll);
		return FMath::Abs(Ist - Soll) <= Tol;
	}
	if (Name == TEXT("Kombo"))
	{
		// 0.9.1: Kombination hat mindestens "min"-mal ausgeloest (Zaehler der Sitzung)
		const FString K = S->GetStringField(TEXT("kombo"));
		const int32 Ist = TDKombo::Anzahl(*K);
		const int32 Min = S->HasField(TEXT("min")) ? int32(S->GetNumberField(TEXT("min"))) : 1;
		OutIst = FString::Printf(TEXT("%s %d-mal (mindestens %d)"), *K, Ist, Min);
		return Ist >= Min;
	}
	if (Name == TEXT("Bausperre"))
	{
		// 0.9.1 (Review 09.11.): Sperrentscheidung des Einsatzes fuer eine Bauklasse an einem Ort ("kern" = 20 m neben dem Kern,
		// "fern" = 2 km entfernt). soll: "" (erlaubt), "Welle", "Sink" oder "Kontingent". Prueft die Logik von PruefeHologramm.
		UClass* Klasse = LoadClass<UObject>(nullptr, *S->GetStringField(TEXT("klasse")));
		UTDEinsatzSubsystem* Einsatz = World->GetSubsystem<UTDEinsatzSubsystem>();
		const ATDDefenseCore* Kern = nullptr;
		for (TActorIterator<ATDDefenseCore> It(World); It; ++It) { Kern = *It; break; }
		if (!Klasse || !Einsatz || !Kern)
		{
			OutIst = !Klasse ? TEXT("Klasse nicht gefunden") : !Einsatz ? TEXT("kein Einsatz-Subsystem") : TEXT("kein Kern");
			return false;
		}
		const bool bFern = S->HasField(TEXT("ort")) && S->GetStringField(TEXT("ort")) == TEXT("fern");
		// 0.13 K2: "abstand" in m vom Kern (Ring "instabiler Boden")
		const float Abstand = S->HasField(TEXT("abstand")) ? static_cast<float>(S->GetNumberField(TEXT("abstand"))) * 100.f : bFern ? 200000.f : 2000.f;
		const FVector Ort = Kern->GetActorLocation() + FVector(Abstand, 0.f, 0.f);
		const int32 Anzahl = S->HasField(TEXT("anzahl")) ? int32(S->GetNumberField(TEXT("anzahl"))) : 1;
		const FString Ist = Einsatz->SperrGrund(Klasse, Ort, Anzahl);
		const FString Soll = S->HasField(TEXT("soll")) ? S->GetStringField(TEXT("soll")) : FString();
		OutIst = FString::Printf(TEXT("%s %.0f m: %s"), *Klasse->GetName(), Abstand / 100.f, Ist.IsEmpty() ? TEXT("erlaubt") : *Ist);
		return Ist == Soll;
	}
	if (Name == TEXT("Inventar"))
	{
		// 0.10.0: Anzahl eines Items im Spielerinventar gegen "min"/"max" (Klassenpfad in "item")
		UClass* Klasse = LoadClass<UFGItemDescriptor>(nullptr, *S->GetStringField(TEXT("item")));
		const APlayerController* PC = World->GetFirstPlayerController();
		const AFGCharacterPlayer* Spieler = PC ? Cast<AFGCharacterPlayer>(PC->GetPawn()) : nullptr;
		const int32 Anzahl = Klasse && Spieler && Spieler->GetInventory() ? Spieler->GetInventory()->GetNumItems(Klasse) : -1;
		OutIst = Klasse ? FString::Printf(TEXT("%d x %s"), Anzahl, *Klasse->GetName()) : FString(TEXT("Item nicht gefunden"));
		return Klasse && Anzahl >= (S->HasField(TEXT("min")) ? int32(S->GetNumberField(TEXT("min"))) : 0)
			&& Anzahl <= (S->HasField(TEXT("max")) ? int32(S->GetNumberField(TEXT("max"))) : MAX_int32);
	}
	if (Name == TEXT("Konto"))
	{
		// 0.10.0: Coupon-Konto = Items im Inventar + am Kern wartende; "min" und optional "nurItems" (alles im Inventar)
		const UTDEinsatzSubsystem* Einsatz = World->GetSubsystem<UTDEinsatzSubsystem>();
		const ATDDefenseCore* Kern = Einsatz ? Einsatz->GetKern() : nullptr;
		const int32 Konto = Einsatz ? Einsatz->Konto() : -1;
		const int32 Wartend = Kern ? Kern->mEinsatzPunkte : -1;
		OutIst = FString::Printf(TEXT("Konto %d, davon %d am Kern wartend"), Konto, Wartend);
		const bool bNurItems = S->HasField(TEXT("nurItems")) && S->GetBoolField(TEXT("nurItems"));
		return Konto >= (S->HasField(TEXT("min")) ? int32(S->GetNumberField(TEXT("min"))) : 0) && (!bNurItems || Wartend == 0);
	}
	if (Name == TEXT("MAMKosten"))
	{
		// 0.10.0: Kosten eines FicsitTD-Knotens bestehen aus Festplatten (keine FICSIT-Kampfdaten mehr)
		const FTDForschungKnoten* K = TDForschung::Finde(S->GetStringField(TEXT("knoten")));
		UClass* Klasse = K ? LoadClass<UFGSchematic>(nullptr, *K->Pfad) : nullptr;
		if (!Klasse)
		{
			OutIst = TEXT("Knoten unbekannt");
			return false;
		}
		TArray<FString> Teile;
		bool bFestplatte = false, bAlt = false;
		for (const FItemAmount& Kosten : UFGSchematic::GetCost(Klasse))
		{
			Teile.Add(FString::Printf(TEXT("%d x %s"), Kosten.Amount, Kosten.ItemClass ? *Kosten.ItemClass->GetName() : TEXT("?")));
			bFestplatte |= Kosten.ItemClass == UTDEinsatzSubsystem::FPKlasse();
			bAlt |= Kosten.ItemClass && Kosten.ItemClass->GetName().Contains(TEXT("Kampfdaten"));
		}
		OutIst = FString::Join(Teile, TEXT(", "));
		// 0.12-dev: "coupons": true erwartet im Freien Spiel mit Abwehr Coupons statt Festplatten
		if (S->HasField(TEXT("coupons")) && S->GetBoolField(TEXT("coupons")))
		{
			bool bCoupon = false;
			for (const FItemAmount& Kosten : UFGSchematic::GetCost(Klasse))
			{
				bCoupon |= Kosten.ItemClass == UTDEinsatzSubsystem::CouponKlasse();
			}
			return bCoupon && !bFestplatte;
		}
		return bFestplatte && !bAlt;
	}
	if (Name == TEXT("ForschungStartbar"))
	{
		// 0.10.0: darf das MAM diese Forschung beginnen? (Hook CanResearchBeInitiated mit allen FicsitTD-Sperren)
		UClass* Klasse = LoadClass<UFGSchematic>(nullptr, *S->GetStringField(TEXT("schematic")));
		const AFGResearchManager* Forschung = AFGResearchManager::Get(World);
		const bool bSoll = !S->HasField(TEXT("erwartet")) || S->GetBoolField(TEXT("erwartet"));
		const bool bIst = Klasse && Forschung && Forschung->CanResearchBeInitiated(Klasse);
		OutIst = !Klasse ? FString(TEXT("Schematic nicht gefunden")) : FString::Printf(TEXT("%s %s"), *Klasse->GetName(), bIst ? TEXT("startbar") : TEXT("gesperrt"));
		return Klasse && bIst == bSoll;
	}
	if (Name == TEXT("KnotenFrei"))
	{
		// 23.11. (Gegencheck 0.13 F1): Abhaengigkeiten eines MAM-Knotens wie im MAM (grau oder nicht), "knoten", "erwartet"
		const FTDForschungKnoten* K = TDForschung::Finde(S->GetStringField(TEXT("knoten")));
		UClass* Klasse = K ? LoadClass<UFGSchematic>(nullptr, *K->Pfad) : nullptr;
		const bool bSoll = !S->HasField(TEXT("erwartet")) || S->GetBoolField(TEXT("erwartet"));
		const bool bIst = Klasse && UFGSchematic::AreSchematicDependenciesMet(Klasse, World);
		OutIst = !Klasse ? FString(TEXT("Knoten unbekannt")) : FString::Printf(TEXT("%s %s"), *K->Key, bIst ? TEXT("Abhaengigkeiten erfuellt") : TEXT("Abhaengigkeit fehlt (im MAM grau)"));
		return Klasse && bIst == bSoll;
	}
	if (Name == TEXT("BaumFrei"))
	{
		// 0.11 (Modus Aus): ist ein TD-Forschungsbaum freigeschaltet? "baum" = Industrie|Ballistik|Elementar|Festung, "erwartet"
		// Vorher UpdateUnlockedResearchTrees, damit die Modus-Bedingung frisch ausgewertet wird
		const FString Baum = S->GetStringField(TEXT("baum"));
		UClass* Klasse = LoadClass<UFGResearchTree>(nullptr, *FString::Printf(TEXT("/FicsitTD/Research/BPD_ResearchTree_TD_%s.BPD_ResearchTree_TD_%s_C"), *Baum, *Baum));
		AFGResearchManager* Forschung = AFGResearchManager::Get(World);
		if (Forschung)
		{
			Forschung->UpdateUnlockedResearchTrees();
		}
		const bool bSoll = !S->HasField(TEXT("erwartet")) || S->GetBoolField(TEXT("erwartet"));
		const bool bIst = Klasse && Forschung && Forschung->IsResesearchTreeUnlocked(Klasse);
		OutIst = !Klasse ? FString(TEXT("Baum nicht gefunden")) : FString::Printf(TEXT("%s %s"), *Baum, bIst ? TEXT("frei") : TEXT("gesperrt"));
		return Klasse && bIst == bSoll;
	}
	if (Name == TEXT("ForschungZustand"))
	{
		const FTDForschungKnoten* K = TDForschung::Finde(S->GetStringField(TEXT("knoten")));
		if (!K)
		{
			OutIst = TEXT("Knoten unbekannt");
			return false;
		}
		OutIst = FString::Printf(TEXT("%s: %s"), *K->Key, TDZustandName(TDForschung::Zustand(World, *K)));
		return OutIst.EndsWith(S->GetStringField(TEXT("soll")));
	}
	// 0.12 (F1, Rezeptprobe): Welche Bauteil-Rezepte des Spiels (Fundamente, Rampen, Waende, Laufstege, Saeulen ...) hat der Spieler?
	// Nach Code und Spieldaten im Einsatz und Endlos keine (Meilensteine gesperrt, Startrezepte ohne Bauteile) - "max" (Standard 0)
	// ist die erlaubte Zahl, "min" die verlangte. Eigene Bauten des Mods (/FicsitTD/) zaehlen nicht.
	if (Name == TEXT("BauteilRezepte"))
	{
		AFGRecipeManager* Rezepte = AFGRecipeManager::Get(World);
		TArray<FString> Namen;
		int32 Fundamente = 0, Waende = 0, Sonst = 0;
		if (Rezepte)
		{
			for (const TSubclassOf<UFGRecipe>& R : Rezepte->GetAllAvailableRecipes())
			{
				if (!R || R->GetPathName().StartsWith(TEXT("/FicsitTD/")))
				{
					continue;
				}
				for (const FItemAmount& P : UFGRecipe::GetProducts(R))
				{
					UClass* Beschreibung = P.ItemClass.Get();
					UClass* Bau = Beschreibung && Beschreibung->IsChildOf(UFGBuildDescriptor::StaticClass())
						? UFGBuildDescriptor::GetBuildClass(TSubclassOf<UFGBuildDescriptor>(Beschreibung)).Get() : nullptr;
					if (Bau && Bau->IsChildOf(AFGBuildableFactoryBuilding::StaticClass()))
					{
						(Bau->IsChildOf(AFGBuildableFoundation::StaticClass()) ? Fundamente : Bau->IsChildOf(AFGBuildableWall::StaticClass()) ? Waende : Sonst)++;
						Namen.Add(R->GetName());
						break;
					}
				}
			}
		}
		Namen.Sort();
		const int32 Anzahl = Namen.Num();
		const UTDWaveSubsystem* WellenModus = World->GetSubsystem<UTDWaveSubsystem>();
		const UTDEinsatzSubsystem* EinsatzModus = World->GetSubsystem<UTDEinsatzSubsystem>();
		UE_LOG(LogFicsitTD, Log, TEXT("Rezeptprobe: %d Bauteil-Rezepte des Spiels verfuegbar (Fundamente und Rampen %d, Waende %d, sonstige %d), Einsatz %s, Endlos %s"),
			Anzahl, Fundamente, Waende, Sonst, EinsatzModus && EinsatzModus->IstAktiv() ? TEXT("aktiv") : TEXT("aus"), WellenModus && WellenModus->IstEndlos() ? TEXT("ja") : TEXT("nein"));
		for (int32 i = 0; i < Namen.Num(); i += 12)
		{
			TArray<FString> Teil;
			for (int32 k = i; k < FMath::Min(i + 12, Namen.Num()); ++k)
			{
				Teil.Add(Namen[k]);
			}
			UE_LOG(LogFicsitTD, Log, TEXT("Rezeptprobe: %s"), *FString::Join(Teil, TEXT(", ")));
		}
		OutIst = !Rezepte ? FString(TEXT("keine Rezeptverwaltung")) : FString::Printf(TEXT("%d Bauteil-Rezepte (Fundamente und Rampen %d, Waende %d, sonstige %d)%s%s"),
			Anzahl, Fundamente, Waende, Sonst, Anzahl ? TEXT(": ") : TEXT(""), *FString::Join(TArray<FString>(Namen.GetData(), FMath::Min(8, Namen.Num())), TEXT(", ")));
		return Rezepte && Anzahl >= (S->HasField(TEXT("min")) ? int32(S->GetNumberField(TEXT("min"))) : 0)
			&& Anzahl <= (S->HasField(TEXT("max")) ? int32(S->GetNumberField(TEXT("max"))) : 0);
	}
	if (Name == TEXT("RezeptFrei"))
	{
		const FString Pfad = S->GetStringField(TEXT("rezept"));
		UClass* Rezept = LoadClass<UFGRecipe>(nullptr, *Pfad);
		AFGRecipeManager* Rezepte = AFGRecipeManager::Get(World);
		const bool bFrei = Rezept && Rezepte && Rezepte->IsRecipeAvailable(Rezept);
		const bool bSoll = !S->HasField(TEXT("erwartet")) || S->GetBoolField(TEXT("erwartet"));
		OutIst = !Rezept ? FString(TEXT("Rezept nicht gefunden")) : FString::Printf(TEXT("%s %s"), *Rezept->GetName(), bFrei ? TEXT("frei") : TEXT("nicht frei"));
		return Rezept && bFrei == bSoll;
	}
	if (Name == TEXT("Pumpen"))
	{
		// 02.12. (Marius): Pipeline-Pumpe Mk1/Mk2 als Logistik - Baurezept ohne Zutaten, kein Strombedarf (Klasse und jede Pumpe in
		// der Welt), kein Kontingent, im Ring baubar (das prueft "Bausperre"). "erwartet" true (Standard) = Einsatz-Regel,
		// false = Spielregel (Modus Aus: Kosten und Strom wie im Spiel)
		const bool bSoll = !S->HasField(TEXT("erwartet")) || S->GetBoolField(TEXT("erwartet"));
		static const TCHAR* Paare[][2] = {
			{ TEXT("/Game/FactoryGame/Buildable/Factory/PipePump/Build_PipelinePump.Build_PipelinePump_C"),
			  TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_PipelinePump.Recipe_PipelinePump_C") },
			{ TEXT("/Game/FactoryGame/Buildable/Factory/PipePumpMk2/Build_PipelinePumpMK2.Build_PipelinePumpMK2_C"),
			  TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_PipelinePumpMK2.Recipe_PipelinePumpMK2_C") },
		};
		TArray<FString> Teile;
		bool bOk = true;
		for (const auto& Paar : Paare)
		{
			UClass* Bau = LoadClass<AFGBuildable>(nullptr, Paar[0]);
			UClass* Rezept = LoadClass<UFGRecipe>(nullptr, Paar[1]);
			const AFGBuildableFactory* CDO = Bau ? Cast<AFGBuildableFactory>(Bau->GetDefaultObject()) : nullptr;
			if (!CDO || !Rezept)
			{
				Teile.Add(FString::Printf(TEXT("%s fehlt"), Paar[0]));
				bOk = false;
				continue;
			}
			const bool bOhneStrom = !CDO->RunsOnPower();
			const bool bGratis = UFGRecipe::GetIngredients(World, Rezept).Num() == 0;
			const bool bLogistik = UTDEinsatzSubsystem::IstLogistik(Bau);
			const bool bOhneKontingent = UTDEinsatzSubsystem::Schluessel(Bau).IsEmpty();
			Teile.Add(FString::Printf(TEXT("%s: Strom %s, Kosten %s, Logistik %s, Kontingent %s"), *Bau->GetName(),
				bOhneStrom ? TEXT("keiner") : TEXT("ja"), bGratis ? TEXT("keine") : TEXT("ja"), bLogistik ? TEXT("ja") : TEXT("nein"),
				bOhneKontingent ? TEXT("keins") : *UTDEinsatzSubsystem::Schluessel(Bau)));
			bOk &= bLogistik && bOhneKontingent && (bSoll ? (bOhneStrom && bGratis) : (!bOhneStrom && !bGratis));
		}
		int32 Pumpen = 0, MitStrom = 0;
		for (TActorIterator<AFGBuildablePipelinePump> It(World); It; ++It)
		{
			if (It->GetClass()->GetName().Contains(TEXT("PipelinePump")))
			{
				++Pumpen;
				MitStrom += It->RunsOnPower() ? 1 : 0;
			}
		}
		Teile.Add(FString::Printf(TEXT("%d Pumpen in der Welt, %d davon mit Strombedarf"), Pumpen, MitStrom));
		OutIst = FString::Join(Teile, TEXT("; "));
		return bOk && (bSoll ? MitStrom == 0 : MitStrom == Pumpen);
	}
	if (Name == TEXT("Bonus"))
	{
		// 02.12.2026 (Marius, Entscheidungen 9/10): Bonus nach dem Boss - offene Wahlen, festgeschriebenes Angebot, Gutschriften.
		// "offen" (Soll offene Wahlen), "angebote" (Soll Gruppen im Kern), "gutschriftLevel"/"gutschriftKontingent"/"schildBis" (mindestens),
		// "linie" (Turmlinie mit mindestens einer Stufe Linien-Schwerpunkt)
		const UTDEinsatzSubsystem* Einsatz = World->GetSubsystem<UTDEinsatzSubsystem>();
		const ATDDefenseCore* Kern = Einsatz ? Einsatz->GetKern() : nullptr;
		if (!Kern)
		{
			OutIst = TEXT("kein Kern");
			return false;
		}
		TArray<FString> Gruppen, Linien;
		for (int32 i = 0; i + 3 < Kern->mBonusAngebot.Num(); i += 4)
		{
			Gruppen.Add(FString::Printf(TEXT("W%d K%d A%d L%d"), Kern->mBonusAngebot[i], Kern->mBonusAngebot[i + 1], Kern->mBonusAngebot[i + 2], Kern->mBonusAngebot[i + 3]));
		}
		for (const TPair<FString, int32>& P : Kern->mLinienBonus)
		{
			Linien.Add(FString::Printf(TEXT("%s %d"), *P.Key, P.Value));
		}
		const FString Karten = Einsatz->EndlosBonusOffen() ? FString::Printf(TEXT("%s | %s | %s"), *Einsatz->BonusName(0), *Einsatz->BonusName(1), *Einsatz->BonusName(2)) : FString(TEXT("-"));
		OutIst = FString::Printf(TEXT("offen %d, Angebote %d [%s], Karten %s, Gutschrift Level %d, Kontingent %d, Schild bis W%d, Linien [%s], Kern-Stufen %d"),
			Kern->mBonusOffen, Gruppen.Num(), *FString::Join(Gruppen, TEXT(", ")), *Karten, Kern->mGutschriftLevel, Kern->mGutschriftKontingent,
			Kern->mBonusSchildBisWelle, *FString::Join(Linien, TEXT(", ")), Kern->mKernBonusStufen);
		bool bOk = true;
		if (S->HasField(TEXT("offen"))) { bOk &= Kern->mBonusOffen == int32(S->GetNumberField(TEXT("offen"))); }
		if (S->HasField(TEXT("angebote"))) { bOk &= Gruppen.Num() == int32(S->GetNumberField(TEXT("angebote"))); }
		if (S->HasField(TEXT("gutschriftLevel"))) { bOk &= Kern->mGutschriftLevel >= int32(S->GetNumberField(TEXT("gutschriftLevel"))); }
		if (S->HasField(TEXT("gutschriftKontingent"))) { bOk &= Kern->mGutschriftKontingent >= int32(S->GetNumberField(TEXT("gutschriftKontingent"))); }
		if (S->HasField(TEXT("schildBis"))) { bOk &= Kern->mBonusSchildBisWelle >= int32(S->GetNumberField(TEXT("schildBis"))); }
		if (S->HasField(TEXT("linie"))) { bOk &= Kern->mLinienBonus.FindRef(S->GetStringField(TEXT("linie"))) > 0; }
		return bOk;
	}
	if (Name == TEXT("Starthilfe"))
	{
		// 02.12.2026 (Marius, Entscheidungen 7/8): erledigte Schritte ("erledigt" mindestens), beendet ("ende" true/false),
		// steht sie in der HUD-Zeile ("zeile" true/false)
		const UTDEinsatzSubsystem* Einsatz = World->GetSubsystem<UTDEinsatzSubsystem>();
		const ATDDefenseCore* Kern = Einsatz ? Einsatz->GetKern() : nullptr;
		if (!Kern)
		{
			OutIst = TEXT("kein Kern");
			return false;
		}
		int32 Erledigt = 0;
		for (int32 i = 0; i < 11; ++i)
		{
			Erledigt += (Kern->mStarthilfe >> i) & 1;
		}
		const bool bZeile = Einsatz->GetHudZeileDe().Contains(TEXT("STARTHILFE"));
		OutIst = FString::Printf(TEXT("%d von 11 erledigt (Bits %d), beendet %d, aus %d, HUD-Zeile %s"), Erledigt, Kern->mStarthilfe, Kern->mStarthilfeEnde ? 1 : 0, Kern->mStarthilfeAus ? 1 : 0,
			*Einsatz->GetHudZeileDe().Replace(TEXT("\n"), TEXT(" / ")).Left(200));
		bool bOk = true;
		if (S->HasField(TEXT("erledigt"))) { bOk &= Erledigt >= int32(S->GetNumberField(TEXT("erledigt"))); }
		if (S->HasField(TEXT("ende"))) { bOk &= Kern->mStarthilfeEnde == S->GetBoolField(TEXT("ende")); }
		if (S->HasField(TEXT("zeile"))) { bOk &= bZeile == S->GetBoolField(TEXT("zeile")); }
		return bOk;
	}
	if (Name == TEXT("InventarPlaetze"))
	{
		// 02.12. (Marius: Inventar +30 ab Start): Inventarplaetze des Spiels (fuer jeden Spieler gleich, AFGUnlockSubsystem) und
		// die Groesse des Inventars des ersten Spielers gegen "min"/"max"; dazu der Merker am Kern (mInventarPlus)
		const AFGUnlockSubsystem* Freischaltung = AFGUnlockSubsystem::Get(World);
		const APlayerController* PC = World->GetFirstPlayerController();
		const AFGCharacterPlayer* Spieler = PC ? Cast<AFGCharacterPlayer>(PC->GetPawn()) : nullptr;
		const UTDEinsatzSubsystem* Einsatz = World->GetSubsystem<UTDEinsatzSubsystem>();
		const ATDDefenseCore* Kern = Einsatz ? Einsatz->GetKern() : nullptr;
		const int32 Plaetze = Freischaltung ? Freischaltung->GetNumTotalInventorySlots() : -1;
		const int32 Groesse = Spieler && Spieler->GetInventory() ? Spieler->GetInventory()->GetSizeLinear() : -1;
		OutIst = FString::Printf(TEXT("%d Plaetze (Spiel), Inventar des Spielers %d, vom Mod gegeben %d"), Plaetze, Groesse, Kern ? Kern->mInventarPlus : -1);
		const int32 Min = S->HasField(TEXT("min")) ? int32(S->GetNumberField(TEXT("min"))) : 0;
		const int32 Max = S->HasField(TEXT("max")) ? int32(S->GetNumberField(TEXT("max"))) : MAX_int32;
		const int32 PlusSoll = S->HasField(TEXT("plus")) ? int32(S->GetNumberField(TEXT("plus"))) : -1;
		return Plaetze >= Min && Plaetze <= Max && (PlusSoll < 0 || (Kern && Kern->mInventarPlus == PlusSoll));
	}
	if (Name == TEXT("LadenPosten"))
	{
		// 02.12.: steht ein Posten im Kern-Laden (LadenZeilen) bzw. im AWESOME-Shop (ShopSichtbar)? "schluessel", "erwartet" (Standard true)
		const UTDEinsatzSubsystem* Einsatz = World->GetSubsystem<UTDEinsatzSubsystem>();
		const FString Key = S->GetStringField(TEXT("schluessel"));
		const bool bSoll = !S->HasField(TEXT("erwartet")) || S->GetBoolField(TEXT("erwartet"));
		if (!Einsatz)
		{
			OutIst = TEXT("kein Einsatz-Subsystem");
			return false;
		}
		const bool bKern = Einsatz->LadenZeilen().ContainsByPredicate([&Key](const FTDLadenZeile& Z) { return Z.Key == Key; });
		const bool bShop = Einsatz->ShopSichtbar(Key);
		FString Grund;
		const bool bKauf = Einsatz->KaufErlaubt(Key, Grund);
		OutIst = FString::Printf(TEXT("%s: Kern-Laden %s, AWESOME-Shop %s, Kauf %s%s"), *Key, bKern ? TEXT("ja") : TEXT("nein"),
			bShop ? TEXT("ja") : TEXT("nein"), bKauf ? TEXT("erlaubt") : TEXT("abgelehnt"), Grund.IsEmpty() ? TEXT("") : *(TEXT(" (") + Grund + TEXT(")")));
		return bKern == bSoll && bShop == bSoll;
	}
	if (Name == TEXT("Sichtlinie"))
	{
		// 0.77: von jedem Turm 16 Richtungen in 20 m auf Bodenhoehe (+1 m) pruefen; Anteil freier Linien gegen "min"
		int32 Frei = 0, Alle = 0;
		TMap<FString, int32> Hindernisse;
		const float Abstand = (S->HasField(TEXT("abstand")) ? S->GetNumberField(TEXT("abstand")) : 20.0) * 100.f;
		for (TActorIterator<ATDTurretBase> It(World); It; ++It)
		{
			for (int32 k = 0; k < 16; ++k)
			{
				const FVector Richtung = FRotator(0.f, k * 22.5f, 0.f).Vector();
				FVector Punkt = It->GetActorLocation() + Richtung * Abstand;
				FHitResult Boden;
				if (World->LineTraceSingleByChannel(Boden, Punkt + FVector(0.f, 0.f, 3000.f), Punkt - FVector(0.f, 0.f, 3000.f), ECC_Visibility))
				{
					Punkt = Boden.ImpactPoint + FVector(0.f, 0.f, 100.f);
				}
				FString Hindernis;
				++Alle;
				if (It->FreieSichtZuPunkt(Punkt, Hindernis))
				{
					++Frei;
				}
				else
				{
					++Hindernisse.FindOrAdd(Hindernis);
				}
			}
		}
		TArray<FString> Teile;
		for (const TPair<FString, int32>& H : Hindernisse)
		{
			Teile.Add(FString::Printf(TEXT("%s %d"), *H.Key, H.Value));
		}
		const float Anteil = Alle ? float(Frei) / Alle : 0.f;
		OutIst = FString::Printf(TEXT("%d von %d Linien frei (%.0f %%)%s"), Frei, Alle, Anteil * 100.f, Teile.Num() ? *(TEXT("; verdeckt durch ") + FString::Join(Teile, TEXT(", "))) : TEXT(""));
		return Alle > 0 && Anteil >= (S->HasField(TEXT("min")) ? S->GetNumberField(TEXT("min")) : 0.75);
	}
	if (Name == TEXT("TuermeMitStrom"))
	{
		// Test 0.74: im T2-Spielstand hingen die Gewehrtuerme an keinem Netz ("kein Netz mit Generator") und schossen nie
		TArray<FString> Ohne;
		int32 Alle = 0;
		for (TActorIterator<ATDTurretBase> It(World); It; ++It)
		{
			++Alle;
			if (It->GetPowerInfo() && !It->HasPower())
			{
				Ohne.Add(It->GetName());
			}
		}
		OutIst = Ohne.Num() ? FString::Printf(TEXT("%d von %d ohne Strom: %s"), Ohne.Num(), Alle, *FString::Join(Ohne, TEXT(", "))) : FString::Printf(TEXT("alle %d mit Strom"), Alle);
		return Ohne.Num() == 0;
	}
	if (Name == TEXT("BandVerbindungen"))
	{
		// 0.78.3: kein Band- oder Lift-Ende offen, an dem ein passendes Gegenstueck liegt (nach dem Aufruesten)
		const int32 Offen = UTDBandUpgrade::VerbindeOffeneEnden(World, true, &OutIst);
		return Offen == 0;
	}
	if (Name == TEXT("Sicherheitsnetze"))
	{
		// 0.78.2: jede Ausloesung eines Sicherheitsnetzes ist ein Fehler mit Ursache (Ziel 0)
		int32 Summe = 0;
		OutIst = TDNetz::Text(&Summe);
		// 23.11. (Gegencheck Konzept R3): Hilfen mit ausweisen, ohne Einfluss auf das Ergebnis
		OutIst += FString::Printf(TEXT(" | Hilfen: %s"), *TDNetz::HilfenText());
		return Summe == 0;
	}
	if (Name == TEXT("PlattformAbriss"))
	{
		// 21.11. (Marius, A5 Nr. 6): Fundament 16 m neben dem Kern gesperrt, 100 m daneben frei (Logik ohne Bau-Pistole)
		UClass* Fundament = LoadClass<AActor>(nullptr, TEXT("/Game/FactoryGame/Buildable/Building/Foundation/Build_Foundation_8x4_01.Build_Foundation_8x4_01_C"));
		const UTDEinsatzSubsystem* EinsatzP = World->GetSubsystem<UTDEinsatzSubsystem>();
		const ATDDefenseCore* KernP = EinsatzP ? EinsatzP->GetKern() : nullptr;
		if (!Fundament || !KernP)
		{
			OutIst = TEXT("kein Kern oder keine Fundamentklasse");
			return false;
		}
		const bool bNah = TDPlattformAbrissGesperrtAn(World, Fundament, KernP->GetActorLocation() + FVector(1600.f, 0.f, 0.f));
		const bool bFern = TDPlattformAbrissGesperrtAn(World, Fundament, KernP->GetActorLocation() + FVector(10000.f, 0.f, 0.f));
		OutIst = FString::Printf(TEXT("16 m: %s, 100 m: %s"), bNah ? TEXT("gesperrt") : TEXT("frei"), bFern ? TEXT("gesperrt") : TEXT("frei"));
		return bNah && !bFern;
	}
	if (Name == TEXT("Ringsignale"))
	{
		// 0.13: Ringsignale "instabiler Boden" - "sichtbar" (true/false) und "min" Lampen
		const UTDWaveSubsystem* WavesR = World->GetSubsystem<UTDWaveSubsystem>();
		const int32 Zahl = WavesR ? WavesR->RingSignaleZahl() : 0;
		const bool bSichtbar = WavesR && WavesR->RingSignaleSichtbar();
		OutIst = FString::Printf(TEXT("%d Lampen, %s"), Zahl, bSichtbar ? TEXT("sichtbar") : TEXT("ausgeblendet"));
		const int32 Min = S->HasField(TEXT("min")) ? int32(S->GetNumberField(TEXT("min"))) : 1;
		return Zahl >= Min && (!S->HasField(TEXT("sichtbar")) || S->GetBoolField(TEXT("sichtbar")) == bSichtbar);
	}
	if (Name == TEXT("Turmplaetze"))
	{
		// 05.12. (K6): Turmplaetze der Karte - "belegt" (soll), "frei" = sichtbare Platzmarken (soll), "plaetze" (soll)
		const ATDDefenseCore* KernT = nullptr;
		for (TActorIterator<ATDDefenseCore> It(World); It && !KernT; ++It) { KernT = *It; }
		int32 Plaetze = 0, Belegt = 0;
		TDKartenPlaetze::Veraltet();
		TDKartenPlaetze::Zaehle(KernT, Plaetze, Belegt);
		const int32 Marken = TDKartenPlaetze::SichtbareMarken();
		OutIst = FString::Printf(TEXT("%d Plaetze, %d belegt, %d Platzmarken sichtbar"), Plaetze, Belegt, Marken);
		return Plaetze > 0 && (!S->HasField(TEXT("plaetze")) || int32(S->GetNumberField(TEXT("plaetze"))) == Plaetze)
			&& (!S->HasField(TEXT("belegt")) || int32(S->GetNumberField(TEXT("belegt"))) == Belegt)
			&& (!S->HasField(TEXT("frei")) || int32(S->GetNumberField(TEXT("frei"))) == Marken);
	}
	if (Name == TEXT("Wegpruefung"))
	{
		// 0.13 K4: wuerde ein Bau (Rechteck "breite" x "tiefe" m, quer zur Richtung) bei "winkel"/"abstand" vom Kern den letzten Weg schliessen?
		UTDWaveSubsystem* WavesW = World->GetSubsystem<UTDWaveSubsystem>();
		const ATDDefenseCore* KernW = nullptr;
		for (TActorIterator<ATDDefenseCore> It(World); It; ++It) { KernW = *It; break; }
		if (!WavesW || !KernW)
		{
			OutIst = TEXT("kein Kern");
			return false;
		}
		const float Winkel = S->HasField(TEXT("winkel")) ? static_cast<float>(S->GetNumberField(TEXT("winkel"))) : 0.f;
		const float Abstand = static_cast<float>(S->GetNumberField(TEXT("abstand"))) * 100.f;
		const float Breite = (S->HasField(TEXT("breite")) ? static_cast<float>(S->GetNumberField(TEXT("breite"))) : 8.f) * 50.f;
		const float Tiefe = (S->HasField(TEXT("tiefe")) ? static_cast<float>(S->GetNumberField(TEXT("tiefe"))) : 1.f) * 50.f;
		const FRotator R(0.f, Winkel, 0.f);
		const FVector Mitte = KernW->GetActorLocation() + R.Vector() * Abstand;
		FBox Kasten(ForceInit);
		for (const FVector2D& Ecke : { FVector2D(Tiefe, Breite), FVector2D(-Tiefe, Breite), FVector2D(Tiefe, -Breite), FVector2D(-Tiefe, -Breite) })
		{
			Kasten += Mitte + R.RotateVector(FVector(Ecke.X, Ecke.Y, 0.f));
		}
		Kasten = Kasten.ExpandBy(FVector(0.f, 0.f, 200.f));
		int32 Geschnitten = 0, Gueltig = 0;
		const bool bIst = WavesW->WuerdeAbriegeln(Kasten, &Geschnitten, &Gueltig);
		OutIst = FString::Printf(TEXT("%s (Lebensadern %d von %d geschnitten)"), bIst ? TEXT("wuerde abriegeln") : TEXT("frei"), Geschnitten, Gueltig);
		return !S->HasField(TEXT("soll")) || S->GetBoolField(TEXT("soll")) == bIst;
	}
	if (Name == TEXT("KernZugang"))
	{
		// 0.13 K1: Pruefung "Kern erreichbar" frisch rechnen. "soll": Frei, Durchbrechbar, Unpassierbar, NetzNichtBereit;
		// optional "bau": true/false (ein Bau des Spielers als Sperre erkannt), "sperre": Teil des Anzeigenamens
		UTDWaveSubsystem* WavesZ = World->GetSubsystem<UTDWaveSubsystem>();
		if (!WavesZ)
		{
			OutIst = TEXT("kein Wellensystem");
			return false;
		}
		const FTDKernZugang& Z = WavesZ->PruefeKernZugang(true);
		OutIst = FString::Printf(TEXT("%s, Bau %s, Sperre %s (%s), %d Wegsuchen, %.2f ms"), UTDWaveSubsystem::KernZugangName(Z.Zustand), Z.bBau ? TEXT("ja") : TEXT("nein"),
			Z.Sperre.IsEmpty() ? TEXT("-") : *Z.Sperre, *Z.SperreKlasse, Z.Wegsuchen, Z.Ms);
		bool bOk = !S->HasField(TEXT("soll")) || S->GetStringField(TEXT("soll")) == UTDWaveSubsystem::KernZugangName(Z.Zustand);
		if (S->HasField(TEXT("bau")))
		{
			bOk = bOk && S->GetBoolField(TEXT("bau")) == Z.bBau;
		}
		if (S->HasField(TEXT("sperre")))
		{
			bOk = bOk && (Z.Sperre.Contains(S->GetStringField(TEXT("sperre"))) || Z.SperreKlasse.Contains(S->GetStringField(TEXT("sperre"))));
		}
		return bOk;
	}
	if (Name == TEXT("WartetAufKernZugang"))
	{
		// 0.13 K1: haelt der Wellenstart gerade wegen Abriegelung? "soll": true/false (Standard true)
		const UTDWaveSubsystem* WavesW = World->GetSubsystem<UTDWaveSubsystem>();
		const bool bWartet = WavesW && WavesW->WartetAufKernZugang();
		const bool bSoll = !S->HasField(TEXT("soll")) || S->GetBoolField(TEXT("soll"));
		OutIst = bWartet ? (WavesW->GetKernZugang().Sperre.IsEmpty() ? FString(TEXT("wartet")) : TEXT("wartet, Sperre ") + WavesW->GetKernZugang().Sperre) : FString(TEXT("wartet nicht"));
		return bWartet == bSoll;
	}
	if (Name == TEXT("Chat"))
	{
		// 0.14 (E5): Chat dieses Rechners. "enthaelt" = eine Zeile mit diesem Text steht drin, "nicht" = keine Zeile mit diesem Text
		// (Nachweis: der Mitspieler liest die Zeilen des Servers in seiner Sprache, der Host in seiner)
		const AFGChatManager* Chat = AFGChatManager::Get(World);
		TArray<FChatMessageStruct> Zeilen;
		if (Chat)
		{
			Chat->GetReceivedChatMessages(Zeilen);
		}
		const FString Soll = S->HasField(TEXT("enthaelt")) ? S->GetStringField(TEXT("enthaelt")) : FString();
		const FString Nicht = S->HasField(TEXT("nicht")) ? S->GetStringField(TEXT("nicht")) : FString();
		int32 Treffer = 0, Verboten = 0;
		FString Beispiel;
		for (const FChatMessageStruct& Z : Zeilen)
		{
			const FString Text = Z.MessageText.ToString();
			if (!Soll.IsEmpty() && Text.Contains(Soll))
			{
				++Treffer;
				Beispiel = Text.Left(120);
			}
			if (!Nicht.IsEmpty() && Text.Contains(Nicht))
			{
				++Verboten;
				Beispiel = Beispiel.IsEmpty() ? Text.Left(120) : Beispiel;
			}
		}
		OutIst = FString::Printf(TEXT("%d Zeilen im Chat, %d mit \"%s\"%s%s%s"), Zeilen.Num(), Treffer, *Soll,
			Nicht.IsEmpty() ? TEXT("") : *FString::Printf(TEXT(", %d mit \"%s\""), Verboten, *Nicht), Beispiel.IsEmpty() ? TEXT("") : TEXT(": "), *Beispiel);
		return Chat && (Soll.IsEmpty() || Treffer > 0) && Verboten == 0;
	}
	if (Name == TEXT("FernAntwort"))
	{
		// 0.14 (E3): Antwort des Servers auf den letzten Schritt "fernruf": "aktion" (Name), optional "ok" (true/false), "enthaelt"
		OutIst = mFernAktion.IsEmpty() ? FString(TEXT("keine Antwort"))
			: FString::Printf(TEXT("%s: %s%s%s"), *mFernAktion, mFernOk ? TEXT("ok") : TEXT("ohne Wirkung"), mFernText.IsEmpty() ? TEXT("") : TEXT(" - "), *mFernText.Left(140));
		if (mFernAktion.IsEmpty() || (S->HasField(TEXT("aktion")) && S->GetStringField(TEXT("aktion")) != mFernAktion))
		{
			return false;
		}
		if (S->HasField(TEXT("ok")) && S->GetBoolField(TEXT("ok")) != mFernOk)
		{
			return false;
		}
		return !S->HasField(TEXT("enthaelt")) || mFernText.Contains(S->GetStringField(TEXT("enthaelt")));
	}
	if (Name == TEXT("Zustand"))
	{
		// 0.14 (E3): der replizierte Zustand, wie ihn dieser Rechner sieht (Host oder Mitspieler). "feld": Vorhanden, Client,
		// EinsatzAktiv, Lauf (0 aus, 1 Aufbau, 2 Welle), Welle, WellenGesamt, Kontingente, Spieler, Kern (1 = Kern-LP bekannt), Modus;
		// dazu "soll" oder "min"/"max"
		const ATDZustand* Zustand = ATDZustand::Get(World);
		const FString Feld = S->HasField(TEXT("feld")) ? S->GetStringField(TEXT("feld")) : FString(TEXT("Vorhanden"));
		OutIst = Zustand ? Zustand->Zeile() : FString(TEXT("kein Zustand auf diesem Rechner"));
		int32 Wert = 0;
		if (Feld == TEXT("Vorhanden")) { Wert = Zustand ? 1 : 0; }
		else if (Feld == TEXT("Client")) { Wert = TDNetz::IstClient(World) ? 1 : 0; }
		else if (!Zustand) { return false; }
		else if (Feld == TEXT("EinsatzAktiv")) { Wert = Zustand->mEinsatzAktiv ? 1 : 0; }
		else if (Feld == TEXT("Lauf")) { Wert = Zustand->mLauf; }
		else if (Feld == TEXT("Welle")) { Wert = Zustand->mWelle; }
		else if (Feld == TEXT("WellenGesamt")) { Wert = Zustand->mWellenGesamt; }
		else if (Feld == TEXT("Kontingente")) { Wert = Zustand->mKontingente.Num(); }
		else if (Feld == TEXT("Spieler")) { Wert = Zustand->mSpieler; }
		else if (Feld == TEXT("Kern")) { Wert = Zustand->mKern && Zustand->mKernMaxLP > 0.f ? 1 : 0; }
		else if (Feld == TEXT("Modus")) { Wert = Zustand->mModus; }
		else { OutIst = TEXT("unbekanntes Feld ") + Feld; return false; }
		OutIst = FString::Printf(TEXT("%s = %d (%s)"), *Feld, Wert, *OutIst);
		if (S->HasField(TEXT("soll")))
		{
			return Wert == static_cast<int32>(S->GetNumberField(TEXT("soll")));
		}
		const int32 Min = S->HasField(TEXT("min")) ? static_cast<int32>(S->GetNumberField(TEXT("min"))) : 1;
		const int32 Max = S->HasField(TEXT("max")) ? static_cast<int32>(S->GetNumberField(TEXT("max"))) : MAX_int32;
		return Wert >= Min && Wert <= Max;
	}
	if (Name == TEXT("Spiegel"))
	{
		// 0.14 (E4): was die Fenster dieses Rechners lesen - beim Host die Subsysteme selbst, beim Mitspieler der uebernommene
		// Zustand des Servers. "feld" mit "soll" oder "min"/"max"; Felder siehe unten. Die Zeile nennt den Wert im Klartext,
		// damit sich Host- und Mitspieler-Bericht nebeneinander lesen lassen.
		UTDWaveSubsystem* Waves = World->GetSubsystem<UTDWaveSubsystem>();
		UTDEinsatzSubsystem* Einsatz = World->GetSubsystem<UTDEinsatzSubsystem>();
		const UTDPionier* Pionier = UTDPionier::Get(World);
		const FString Feld = S->HasField(TEXT("feld")) ? S->GetStringField(TEXT("feld")) : FString();
		if (!Waves || !Einsatz)
		{
			OutIst = TEXT("Subsysteme fehlen");
			return false;
		}
		ATDDefenseCore* Kern = Einsatz->GetKern();
		int32 Wert = 0;
		FString Text;
		if (Feld == TEXT("Aktiv")) { Wert = Einsatz->IstAktiv() ? 1 : 0; }
		else if (Feld == TEXT("Kern")) { Wert = Kern ? 1 : 0; }
		else if (Feld == TEXT("KernProzent")) { Wert = Kern ? FMath::RoundToInt(100.f * Kern->GetTDHealth() / FMath::Max(1.f, Kern->GetTDMaxHealth())) : -1; }
		else if (Feld == TEXT("Welle")) { Wert = Waves->GetWelle(); }
		else if (Feld == TEXT("Lauf")) { Wert = Waves->LaeuftWelle() ? 2 : Waves->LaeuftKernVerteidigung() ? 1 : 0; Text = Waves->LaeuftWelle() ? Waves->GetLaufText() : Waves->GetBereitText(); }
		else if (Feld == TEXT("Fronten")) { Wert = Waves->GetFronten().Num(); Text = FString::Join(Waves->GetFrontenText(Kern), TEXT(" / ")); }
		else if (Feld == TEXT("VorschauGegner"))
		{
			const FTDWellenVorschau V = Waves->GetVorschau();
			Wert = V.bGueltig ? V.Gegner : -1;
			TArray<FString> Teile;
			for (const FTDPlanGruppe& G : V.Gruppen)
			{
				const FString Zusatz = G.bBoss ? FString(TEXT(" Boss")) : G.Elite > 0 ? FString::Printf(TEXT(" (%d Elite)"), G.Elite) : FString();
				Teile.Add(FString::Printf(TEXT("%s x%d%s"), *FPaths::GetBaseFilename(G.Pfad), G.Anzahl, *Zusatz));
			}
			Text = FString::Printf(TEXT("Welle %d: %s"), V.Welle, *FString::Join(Teile, TEXT(", ")));
		}
		else if (Feld == TEXT("PlanGleich")) { Wert = Waves->IstSpiegel() ? Waves->SpiegelPlanGleich() : 1; Text = Waves->IstSpiegel() ? TEXT("Vergleich mit dem Server") : TEXT("Host"); }
		else if (Feld == TEXT("StatusGegner") || Feld == TEXT("StatusLebend"))
		{
			const FTDWellenStatus St = Waves->GetWellenStatus();
			Wert = !St.bGueltig ? -1 : Feld == TEXT("StatusGegner") ? St.Groesse : St.Lebend;
			Text = FString::Printf(TEXT("%d Gegner, %d unterwegs, %d kommen noch, %d besiegt, %d Arten"), St.Groesse, St.Lebend, St.Offen, St.Besiegt, St.Arten.Num());
		}
		else if (Feld == TEXT("Kontingent"))
		{
			const FString Key = S->HasField(TEXT("key")) ? S->GetStringField(TEXT("key")) : FString(TEXT("Bolzenturm"));
			Wert = Einsatz->Grenze(Key);
			Text = FString::Printf(TEXT("%s %d von %d"), *Key, Einsatz->Belegt(Key), Wert);
		}
		else if (Feld == TEXT("KontingentBelegt")) { Wert = Einsatz->Belegt(S->HasField(TEXT("key")) ? S->GetStringField(TEXT("key")) : FString(TEXT("Bolzenturm"))); }
		// 06.12. (K7 Karten-Forschung): Preis des naechsten Kaufs eines Postens (mit Serienfertigung) und ob der Shop ihn zeigt
		else if (Feld == TEXT("LadenPreis") || Feld == TEXT("LadenSichtbar") || Feld == TEXT("LadenKauf"))
		{
			const FString Key = S->HasField(TEXT("key")) ? S->GetStringField(TEXT("key")) : FString(TEXT("Bolzenturm"));
			FString Grund;
			const bool bErlaubt = Einsatz->KaufErlaubt(Key, Grund);
			Wert = Feld == TEXT("LadenPreis") ? Einsatz->PreisFuer(Key, 1) : Feld == TEXT("LadenKauf") ? (bErlaubt ? 1 : 0) : (Einsatz->ShopSichtbar(Key) ? 1 : 0);
			Text = FString::Printf(TEXT("%s: Preis %d, Grundpreis %d, Shop %s, Kauf %s"), *Key, Einsatz->PreisFuer(Key, 1), UTDEinsatzSubsystem::GrundpreisFuer(Key),
				Einsatz->ShopSichtbar(Key) ? TEXT("zeigt") : TEXT("verbirgt"), bErlaubt ? TEXT("erlaubt") : *Grund);
		}
		else if (Feld == TEXT("LadenZeilen")) { Wert = Einsatz->LadenZeilen().Num(); }
		else if (Feld == TEXT("Konto")) { Wert = Einsatz->Konto(); }
		else if (Feld == TEXT("Rang")) { Wert = Pionier ? Pionier->GetRang() : -1; }
		// 30.11. (E8): XP des Laufs und Schwelle fuer Rang 16 (Rang-Kurve, Pionier.XPSchritt)
		else if (Feld == TEXT("XP")) { Wert = Pionier ? Pionier->GetXP() : -1; Text = FString::Printf(TEXT("%d XP, Rang %d"), Wert, Pionier ? Pionier->GetRang() : -1); }
		else if (Feld == TEXT("RangSchwelle16")) { Wert = UTDPionier::XPFuerRang(16); }
		// 0.14 (E5): Depot am Kern (Coupons / Festplatten), eigene Coupons und Festplatten im Inventar, Talente dieses Spielers
		// ("zweig" 0..3), freie Talentpunkte, Bereit-Meldungen, eigene Bereit-Meldung, Spielerzahl
		else if (Feld == TEXT("Depot")) { Wert = Kern ? Kern->mEinsatzPunkte : -1; Text = FString::Printf(TEXT("Depot %d Coupons, %d Festplatten; eigenes Inventar %d Coupons, %d Festplatten"), Kern ? Kern->mEinsatzPunkte : -1, Kern ? Kern->mFPOffen : -1, Einsatz->Konto() - (Kern ? Kern->mEinsatzPunkte : 0), Einsatz->FPImInventar()); }
		else if (Feld == TEXT("DepotFP")) { Wert = Kern ? Kern->mFPOffen : -1; }
		else if (Feld == TEXT("EigeneCoupons")) { Wert = Einsatz->Konto() - (Kern ? Kern->mEinsatzPunkte : 0); }
		else if (Feld == TEXT("EigeneFP")) { Wert = Einsatz->FPImInventar(); }
		else if (Feld == TEXT("TalentStufe"))
		{
			const int32 Zweig = S->HasField(TEXT("zweig")) ? static_cast<int32>(S->GetNumberField(TEXT("zweig"))) : 0;
			Wert = Pionier ? Pionier->GetStufe(Zweig) : -1;
			Text = Pionier ? FString::Printf(TEXT("Schuetze %d, Kommandant %d, Techniker %d, Jaeger %d, %d Punkte frei"), Pionier->GetStufe(0), Pionier->GetStufe(1), Pionier->GetStufe(2), Pionier->GetStufe(3), Pionier->FreiePunkte()) : FString();
		}
		else if (Feld == TEXT("TalentPunkte")) { Wert = Pionier ? Pionier->FreiePunkte() : -1; }
		else if (Feld == TEXT("TruppStufe")) { Wert = Pionier ? Pionier->TruppStufe(S->HasField(TEXT("zweig")) ? static_cast<int32>(S->GetNumberField(TEXT("zweig"))) : 0) : -1; }
		else if (Feld == TEXT("BereitZahl")) { const ATDZustand* BZ = ATDZustand::Get(World); Wert = BZ ? BZ->mBereitZahl : -1; }
		else if (Feld == TEXT("Bereit")) { const UTDFernruf* BR = UTDFernruf::Fuer(World->GetFirstPlayerController()); Wert = BR && BR->IstBereit() ? 1 : 0; }
		else if (Feld == TEXT("Spieler")) { Wert = TDNetz::SpielerZahl(World); }
		else if (Feld == TEXT("Statistik")) { const UTDWellenStatistik* St = UTDWellenStatistik::Get(World); Wert = St ? St->Verlauf().Num() : -1; }
		else if (Feld == TEXT("Tuerme") || Feld == TEXT("TuermeMitZiel") || Feld == TEXT("TurmLevelSumme") || Feld == TEXT("TurmZielModus"))
		{
			const FString Typ = S->HasField(TEXT("turm")) ? S->GetStringField(TEXT("turm")) : FString(TEXT("*"));
			int32 Alle = 0, MitZiel = 0, Level = 0, Modus = -1;
			for (TActorIterator<ATDTurretBase> It(World); It; ++It)
			{
				if (Typ != TEXT("*") && It->GetTurmName() != Typ) { continue; }
				++Alle;
				MitZiel += It->GetAktuellesZiel() ? 1 : 0;
				Level += It->GetTDHealth() > 0.f ? It->GetLevel() : 0;
				Modus = Modus < 0 ? It->GetZielModus() : Modus;
			}
			Wert = Feld == TEXT("Tuerme") ? Alle : Feld == TEXT("TuermeMitZiel") ? MitZiel : Feld == TEXT("TurmLevelSumme") ? Level : Modus;
			Text = FString::Printf(TEXT("%d Tuerme (%s), %d mit Ziel, Summe der Level %d, Zielwahl des ersten %d"), Alle, *Typ, MitZiel, Level, Modus);
		}
		else if (Feld == TEXT("Rollen"))
		{
			int32 Elite = 0, Boss = 0;
			for (TActorIterator<AFGCreature> It(World); It; ++It)
			{
				Elite += It->Tags.Contains(TEXT("FicsitTDElite")) ? 1 : 0;
				Boss += It->Tags.Contains(TEXT("FicsitTDBoss")) ? 1 : 0;
			}
			Wert = Elite + Boss;
			Text = FString::Printf(TEXT("%d Elite, %d Boss sichtbar gemacht"), Elite, Boss);
		}
		else if (Feld == TEXT("GratisZutaten"))
		{
			// Zutaten des Bau-Rezepts fuer das Foerderband Mk.1: im Einsatz 0 (Logistik kostenlos), sonst 1
			UClass* Rezept = LoadClass<UFGRecipe>(nullptr, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_ConveyorBeltMk1.Recipe_ConveyorBeltMk1_C"));
			Wert = Rezept ? UFGRecipe::GetIngredients(World, TSubclassOf<UFGRecipe>(Rezept)).Num() : -1;
		}
		else if (Feld == TEXT("Wege")) { Wert = Kern && Kern->ZeigtWege() ? 1 : 0; }
		else if (Feld == TEXT("Lebensadern")) { Wert = Waves->GetLebensadernZahl(); }
		else if (Feld == TEXT("Ringsignale")) { Wert = Waves->RingSignaleZahl(); }
		else if (Feld == TEXT("BauregelVerstoesse")) { Wert = Einsatz->BauregelVerstoesse(); }
		else { OutIst = TEXT("unbekanntes Feld ") + Feld; return false; }
		OutIst = FString::Printf(TEXT("%s = %d%s%s%s"), *Feld, Wert, Text.IsEmpty() ? TEXT("") : TEXT(" ("), *Text.Left(260), Text.IsEmpty() ? TEXT("") : TEXT(")"));
		if (S->HasField(TEXT("soll")))
		{
			return Wert == static_cast<int32>(S->GetNumberField(TEXT("soll")));
		}
		const int32 Min = S->HasField(TEXT("min")) ? static_cast<int32>(S->GetNumberField(TEXT("min"))) : 1;
		const int32 Max = S->HasField(TEXT("max")) ? static_cast<int32>(S->GetNumberField(TEXT("max"))) : MAX_int32;
		return Wert >= Min && Wert <= Max;
	}
	if (Name == TEXT("Karte"))
	{
		// 03.12.2026 (Fahrplan-0.15 K3): Messwert der Kartenprobe (/td karte vorschau, /td karte pruefe). "feld" z. B. Oberflaechen,
		// Plaetze, NullBereiche, Bruecken, Kern, NetzBereit, NetzSekunden, Wege, WegeTeil, WegAusserhalb, NetzAusserhalb,
		// NetzAufBlock, NetzAufBruecke, KapselHaenger, FlugHindernisse, GegnerAufBlock, GegnerAusserhalb; dazu "soll" oder "min"/"max"
		const FString Feld = S->GetStringField(TEXT("feld"));
		int32 Wert = 0;
		FString Grund;
		if (!TDKartenProbe::Feld(Feld, Wert, Grund))
		{
			OutIst = Grund;
			return false;
		}
		OutIst = FString::Printf(TEXT("%s = %d"), *Feld, Wert);
		if (S->HasField(TEXT("soll")))
		{
			return Wert == static_cast<int32>(S->GetNumberField(TEXT("soll")));
		}
		const int32 Min = S->HasField(TEXT("min")) ? static_cast<int32>(S->GetNumberField(TEXT("min"))) : MIN_int32;
		const int32 Max = S->HasField(TEXT("max")) ? static_cast<int32>(S->GetNumberField(TEXT("max"))) : MAX_int32;
		return Wert >= Min && Wert <= Max;
	}
	if (Name == TEXT("LogEnthaelt"))
	{
		// 0.10.1: kommt der Text im Log dieses Plans vor? "suche", "min" (Standard 1), optional "max"
		FString Erste;
		// 23.11.: "sucheEn" fuer Chattexte bei englischer Spielsprache (Logzeilen bleiben deutsch)
		FString Suche = S->GetStringField(TEXT("suche"));
		if (TDSprache::Englisch() && S->HasField(TEXT("sucheEn")))
		{
			Suche = S->GetStringField(TEXT("sucheEn"));
		}
		const int32 N = mLog ? mLog->Zaehle(Suche, Erste) : 0;
		const int32 Min = S->HasField(TEXT("min")) ? int32(S->GetNumberField(TEXT("min"))) : 1;
		const int32 Max = S->HasField(TEXT("max")) ? int32(S->GetNumberField(TEXT("max"))) : MAX_int32;
		OutIst = FString::Printf(TEXT("%d Zeilen%s"), N, Erste.IsEmpty() ? TEXT("") : *(TEXT(": ") + Erste.Left(160)));
		return N >= Min && N <= Max;
	}
	if (Name == TEXT("StromNetz"))
	{
		// 30.11. (Live-Test, Marius: "Kraftwerk mit neuer Kohle zeigt 100 MW, im Netz kommt erst nach Ab- und Anstecken der Leitung mehr
		// an"): fuer jedes laufende Brennstoff-Kraftwerk (optional "typ", Teil des Klassennamens) die Leistung im Fenster
		// (GetPowerProductionCapacity) gegen die Kapazitaet, mit der das Netz rechnet (Strom-Komponente); "soll" = erwartete MW.
		const FString Typ = S->HasField(TEXT("typ")) ? S->GetStringField(TEXT("typ")) : FString();
		const float Soll = S->HasField(TEXT("soll")) ? float(S->GetNumberField(TEXT("soll"))) : -1.f;
		const int32 Min = S->HasField(TEXT("min")) ? int32(S->GetNumberField(TEXT("min"))) : 1;
		int32 Laufen = 0, Falsch = 0;
		TArray<FString> Teile;
		for (TActorIterator<AFGBuildableGeneratorFuel> It(World); It; ++It)
		{
			UFGPowerInfoComponent* Info = It->GetPowerInfo();
			if (!Info || (!Typ.IsEmpty() && !It->GetClass()->GetName().Contains(Typ)))
			{
				continue;
			}
			// "starte": wie das Spiel beim Start der Stromproduktion die Kapazitaet setzen (Kraftwerk ohne Netz im Pruefstand)
			if (S->HasField(TEXT("starte")) && S->GetBoolField(TEXT("starte")) && It->GetCurrentFuelClass())
			{
				Info->SetDynamicProductionCapacity(It->GetPowerProductionCapacity());
			}
			const float Netz = FMath::Max(Info->GetDynamicProductionCapacity(), Info->GetBaseProduction());
			if (Netz <= 0.f)
			{
				continue;   // laeuft nicht (kein Brennstoff, kein Netz)
			}
			++Laufen;
			const float Fenster = It->GetPowerProductionCapacity();
			const bool bOk = FMath::Abs(Netz - Fenster) <= 0.5f && (Soll < 0.f || FMath::Abs(Fenster - Soll) <= 1.f);
			Falsch += bOk ? 0 : 1;
			Teile.Add(FString::Printf(TEXT("%s Fenster %.0f, Netz %.0f%s"), *It->GetName(), Fenster, Netz, bOk ? TEXT("") : TEXT(" FALSCH")));
		}
		OutIst = FString::Printf(TEXT("%d laufen, %d falsch: %s"), Laufen, Falsch, Teile.Num() ? *FString::Join(Teile, TEXT("; ")) : TEXT("-"));
		return Falsch == 0 && Laufen >= Min;
	}
	if (Name == TEXT("LevelKlicks"))
	{
		// 30.11. (Live-Test, Marius: "schnelles Klicken wertet auf, obwohl das naechste Level noch nicht freigeschaltet ist"): "klicks" Mal
		// im selben Bild den Level-Knopf des Turmfensters (derselbe Weg: Fernruf Server_TurmLevel). Bestanden, wenn der Turm danach
		// hoechstens auf dem erforschten Hoechstlevel steht und - mit "soll" - genau dort.
		const FString Typ = S->GetStringField(TEXT("turm"));
		const int32 Klicks = S->HasField(TEXT("klicks")) ? int32(S->GetNumberField(TEXT("klicks"))) : 10;
		ATDTurretBase* Turm = TDTestTurm(World, Typ);
		UTDFernruf* Ruf = UTDFernruf::Fuer(World->GetFirstPlayerController());
		if (!Turm || !Ruf)
		{
			OutIst = Turm ? TEXT("kein Fernruf") : FString::Printf(TEXT("kein %s gebaut"), *Typ);
			return false;
		}
		const int32 Vorher = Turm->GetLevel();
		const int32 Max = Turm->LevelMax();
		for (int32 i = 0; i < Klicks; ++i)
		{
			Ruf->Server_TurmLevel(Turm);
		}
		const int32 Nachher = Turm->GetLevel();
		const int32 Soll = S->HasField(TEXT("soll")) ? int32(S->GetNumberField(TEXT("soll"))) : -1;
		OutIst = FString::Printf(TEXT("%s: %d Klicks, Level %d -> %d, erforscht bis %d, Sperre jetzt \"%s\""), *Typ, Klicks, Vorher, Nachher, Max,
			*Turm->LevelSperre());
		return Nachher <= FMath::Max(Max, Vorher) && (Soll < 0 || Nachher == Soll);
	}
	if (Name == TEXT("ShopKorb"))
	{
		// 30.11. (Live-Test, Marius: der Warenkorb zeigt n x aktuellen Preis, abgezogen wird die Staffel): was das Spiel fuer "anzahl" Stueck
		// eines Postens im Warenkorb rechnet (GetCostOfSchematics, auch fuer "genug Coupons?") gegen die Staffel-Summe des Mods
		const FString Key = S->GetStringField(TEXT("posten"));
		const int32 Anzahl = S->HasField(TEXT("anzahl")) ? int32(S->GetNumberField(TEXT("anzahl"))) : 2;
		const UTDEinsatzSubsystem* Einsatz = World->GetSubsystem<UTDEinsatzSubsystem>();
		const AFGResourceSinkSubsystem* Sink = AFGResourceSinkSubsystem::Get(World);
		UClass* Posten = TDShop::Posten(Key);
		if (!Einsatz || !Sink || !Posten)
		{
			OutIst = TEXT("kein Einsatz, Sink oder Posten");
			return false;
		}
		TArray<TSubclassOf<UFGSchematic>> Korb;
		for (int32 i = 0; i < Anzahl; ++i)
		{
			Korb.Add(Posten);
		}
		const int32 Zeigt = Sink->GetCostOfSchematics(Korb);
		const int32 Soll = Einsatz->PreisFuer(Key, Anzahl);
		OutIst = FString::Printf(TEXT("%d x %s: Warenkorb %d, Staffel %d, ohne Staffel %d"), Anzahl, *Key, Zeigt, Soll, Anzahl * TDShop::LiesPreis(Posten));
		return Zeigt == Soll;
	}
	if (Name == TEXT("KnoepfeImBild"))
	{
		// 30.11. (GitHub #1, Live-Test A4, Marius: "die Oberflaechen gegen gaengige Aufloesungen pruefen"): jeder zu sehende Knopf in den
		// Fenstern des Mods (Widget-Klassen UTD...) liegt ganz im Spielbild. Knoepfe in einer Rollliste oder einem beschnittenen Feld zaehlen
		// ueber diese Liste bzw. dieses Feld (sie sind durch Rollen erreichbar). "min" = so viele Knoepfe mindestens (Standard 1).
		TSharedPtr<SWindow> Spielfenster = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWindow() : nullptr;
		if (!Spielfenster.IsValid())
		{
			OutIst = TEXT("kein Spielfenster");
			return false;
		}
		const FVector2D BildVon = Spielfenster->GetPositionInScreen();
		const FVector2D BildBis = BildVon + Spielfenster->GetSizeInScreen();
		TSet<const UWidget*> Gesehen;
		TArray<FString> Draussen;
		TSet<FString> Fenster;
		for (TObjectIterator<UButton> It; It; ++It)
		{
			const UButton* Knopf = *It;
			if (Knopf->HasAnyFlags(RF_ClassDefaultObject | RF_ArchetypeObject) || Knopf->GetWorld() != World || !Knopf->GetCachedWidget().IsValid())
			{
				continue;
			}
			// den Baum hinauf: alle Eltern sichtbar, in Umschaltern das aktive Kind, Besitzer ist ein Fenster des Mods
			const UUserWidget* ModFenster = nullptr;
			const UWidget* Pruefling = Knopf;
			bool bSichtbar = true;
			const UWidget* W = Knopf;
			for (int32 Tiefe = 0; W && Tiefe < 80; ++Tiefe)
			{
				if (!W->IsVisible())
				{
					bSichtbar = false;
					break;
				}
				const UUserWidget* Benutzer = Cast<UUserWidget>(W);
				if (Benutzer && !ModFenster && Benutzer->GetClass()->GetName().StartsWith(TEXT("TD")))
				{
					ModFenster = Benutzer;
				}
				if (Pruefling == Knopf && W != Knopf && (Cast<UScrollBox>(W) || W->GetClipping() == EWidgetClipping::ClipToBounds))
				{
					Pruefling = W;
				}
				UPanelWidget* Eltern = W->GetParent();
				if (const UWidgetSwitcher* Umschalter = Cast<UWidgetSwitcher>(Eltern))
				{
					if (Umschalter->GetActiveWidget() != W)
					{
						bSichtbar = false;
						break;
					}
				}
				if (Eltern)
				{
					W = Eltern;
					continue;
				}
				const UWidgetTree* Baum = Cast<UWidgetTree>(W->GetOuter());
				W = Baum ? Cast<UWidget>(Baum->GetOuter()) : nullptr;
			}
			if (!bSichtbar || !ModFenster || Gesehen.Contains(Pruefling))
			{
				continue;
			}
			const FGeometry& G = Pruefling->GetCachedGeometry();
			const FVector2D Von = G.GetAbsolutePosition();
			const FVector2D Bis = Von + G.GetAbsoluteSize();
			if (G.GetAbsoluteSize().X < 1.f || G.GetAbsoluteSize().Y < 1.f)
			{
				continue;   // noch nicht gezeichnet oder zusammengeklappt
			}
			Gesehen.Add(Pruefling);
			Fenster.Add(ModFenster->GetClass()->GetName());
			if (Von.X < BildVon.X - 1.f || Von.Y < BildVon.Y - 1.f || Bis.X > BildBis.X + 1.f || Bis.Y > BildBis.Y + 1.f)
			{
				Draussen.Add(FString::Printf(TEXT("%s/%s bei %.0f,%.0f bis %.0f,%.0f"), *ModFenster->GetClass()->GetName(), *Pruefling->GetName(),
					Von.X - BildVon.X, Von.Y - BildVon.Y, Bis.X - BildVon.X, Bis.Y - BildVon.Y));
			}
		}
		const int32 Min = S->HasField(TEXT("min")) ? int32(S->GetNumberField(TEXT("min"))) : 1;
		OutIst = FString::Printf(TEXT("Bild %.0f x %.0f, %d Knoepfe in %s, ausserhalb %d%s"), BildBis.X - BildVon.X, BildBis.Y - BildVon.Y, Gesehen.Num(),
			Fenster.Num() ? *FString::Join(Fenster.Array(), TEXT(", ")) : TEXT("keinem Mod-Fenster"), Draussen.Num(),
			Draussen.Num() ? *(TEXT(": ") + FString::Join(TArray<FString>(Draussen.GetData(), FMath::Min(6, Draussen.Num())), TEXT(" | "))) : TEXT(""));
		UE_LOG(LogFicsitTD, Log, TEXT("Autotest: Knoepfe im Bild: %s"), *OutIst);
		return Draussen.Num() == 0 && Gesehen.Num() >= Min;
	}
	if (Name == TEXT("AkkuStand"))
	{
		// 02.12.2026 (Marius, Entscheidung 11: Akku ruht in der Bauphase): Akkus der Welt pruefen. "setze": Ladung je Akku in MWh (Aufbau),
		// "merke": true merkt die Summe der Ladung, "ladung": "gleich" | "mehr" | "weniger" vergleicht mit dem Gemerkten (0,01 MWh),
		// "aktiv": true/false = alle bzw. kein Akku im Netz aktiv (UFGBatteryInfo::IsActive), "min": so viele Akkus mindestens (Standard 1)
		static float GTDAkkuGemerkt = -1.f;
		if (S->HasField(TEXT("setze")))
		{
			const float Soll = float(S->GetNumberField(TEXT("setze")));
			for (TActorIterator<AFGBuildablePowerStorage> It(World); It; ++It)
			{
				UFGPowerInfoComponent* Info = It->GetPowerInfo();
				if (UFGBatteryInfo* Akku = Info ? Info->GetBatteryInfo() : nullptr)
				{
					Akku->SetPowerStore(FMath::Clamp(Soll, 0.f, It->GetPowerStoreCapacity()));
				}
			}
		}
		int32 Zahl = 0, Aktiv = 0;
		float Speicher = 0.f;
		const FString Bericht = FTDStrom::AkkuBericht(World, &Zahl, &Aktiv, &Speicher);
		bool bOk = Zahl >= (S->HasField(TEXT("min")) ? int32(S->GetNumberField(TEXT("min"))) : 1);
		if (S->HasField(TEXT("aktiv")))
		{
			bOk &= S->GetBoolField(TEXT("aktiv")) ? Aktiv == Zahl : Aktiv == 0;
		}
		if (S->HasField(TEXT("ladung")))
		{
			const FString Soll = S->GetStringField(TEXT("ladung"));
			const float D = Speicher - GTDAkkuGemerkt;
			bOk &= GTDAkkuGemerkt >= 0.f && (Soll == TEXT("mehr") ? D > 0.01f : Soll == TEXT("weniger") ? D < -0.01f : FMath::Abs(D) <= 0.01f);
		}
		if (S->HasField(TEXT("merke")) && S->GetBoolField(TEXT("merke")))
		{
			GTDAkkuGemerkt = Speicher;
		}
		OutIst = FString::Printf(TEXT("%s, gemerkt %.3f MWh"), *Bericht, GTDAkkuGemerkt);
		UE_LOG(LogFicsitTD, Log, TEXT("Autotest: AkkuStand %s"), *OutIst);
		return bOk;
	}
	if (Name == TEXT("KeineWarnungen"))
	{
		const TArray<FString> Zeilen = mLog ? mLog->Zeilen() : TArray<FString>();
		OutIst = Zeilen.Num() == 0 ? FString(TEXT("keine")) : FString::Printf(TEXT("%d: %s"), Zeilen.Num(), *FString::Join(TArray<FString>(Zeilen.GetData(), FMath::Min(5, Zeilen.Num())), TEXT(" | ")));
		return Zeilen.Num() == 0;
	}
	OutIst = TEXT("unbekannte Pruefung");
	return false;
}

void UTDAutotest::FernAntwort(ETDAktion Aktion, const FString& Text, bool bOk)
{
	mFernAktion = UTDFernruf::Name(Aktion);
	mFernText = Text;
	mFernOk = bOk;
	++mFernAntworten;
}

void UTDAutotest::Ergebnis(const FString& Art, const FString& Text, bool bOk, const FString& Ist, const TArray<FString>& Antworten)
{
	TSharedPtr<FJsonObject> E = MakeShared<FJsonObject>();
	E->SetStringField(TEXT("Art"), Art);
	E->SetStringField(TEXT("Text"), Text);
	E->SetBoolField(TEXT("Ok"), bOk);
	E->SetStringField(TEXT("Ist"), Ist);
	E->SetNumberField(TEXT("Sekunde"), FMath::RoundToInt(mGesamt));
	TArray<TSharedPtr<FJsonValue>> A;
	for (const FString& Z : Antworten)
	{
		A.Add(MakeShared<FJsonValueString>(Z));
	}
	E->SetArrayField(TEXT("Antworten"), A);
	mErgebnisse.Add(MakeShared<FJsonValueObject>(E));
	mFehler += bOk ? 0 : 1;
	UE_LOG(LogFicsitTD, Log, TEXT("Autotest %s: %s %s%s"), bOk ? TEXT("OK") : TEXT("FEHLER"), *Art, *Text, Ist.IsEmpty() ? TEXT("") : *(TEXT(" = ") + Ist));
}

void UTDAutotest::MeldeNachzuegler(UWorld* World, const TArray<AFGCreature*>& Lebende, int32 Welle)
{
	if (Welle != mNachzueglerWelle)
	{
		mNachzueglerWelle = Welle;
		mNachzueglerMeldungen = 0;
	}
	if (++mNachzueglerMeldungen > 3)
	{
		return;
	}
	FVector Mitte = FVector::ZeroVector;
	for (TActorIterator<ATDDefenseCore> It(World); It; ++It)
	{
		Mitte = It->GetActorLocation();
	}
	TArray<FString> Teile;
	for (AFGCreature* C : Lebende)
	{
		if (!C)
		{
			continue;
		}
		FString Name = C->GetClass()->GetName();
		Name.RemoveFromStart(TEXT("Char_"));
		Name.RemoveFromEnd(TEXT("_C"));
		const UFGHealthComponent* Leben = C->GetHealthComponent();
		int32 Zielen = 0;
		FString Grund;
		for (TActorIterator<ATDTurretBase> It(World); It; ++It)
		{
			if (It->GetAktuellesZiel() == C)
			{
				++Zielen;
			}
			else if (Grund.IsEmpty())
			{
				Grund = It->GetTurmName() + TEXT(": ") + It->KeinZielGrund();
			}
		}
		const UTDGegnerHirn* Hirn = UTDGegnerHirn::Von(C);
		Teile.Add(FString::Printf(TEXT("%s LP %.2f/%.0f, %.0f m vom Kern (Hoehe %+.1f m), %d Tuerme zielen darauf%s | %s"), *Name,
			Leben ? Leben->GetCurrentHealth() : -1.f, Leben ? Leben->GetMaxHealth() : -1.f, FVector::Dist2D(C->GetActorLocation(), Mitte) / 100.f,
			(C->GetActorLocation().Z - Mitte.Z) / 100.f, Zielen, Grund.IsEmpty() ? TEXT("") : *(TEXT(", sonst ") + Grund), Hirn ? *Hirn->Diagnose() : TEXT("-")));
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Autotest Nachzuegler Welle %d: %s"), Welle, *FString::Join(Teile, TEXT(" || ")));
	Ergebnis(TEXT("Diagnose"), FString::Printf(TEXT("Nachzügler Welle %d"), Welle), true, FString::Join(Teile, TEXT(" || ")));
}

void UTDAutotest::Versorge(UWorld* World, float Dt)
{
	// Pruefstand: Munition je Turm und Minute in den Eingang legen (Zutat des gewaehlten Rezepts); Spielzeit mit Zeitraffer
	if (mVersorgung.Num() == 0)
	{
		return;
	}
	const float Spielzeit = Dt * UGameplayStatics::GetGlobalTimeDilation(World);
	for (TActorIterator<ATDTurretBase> It(World); It; ++It)
	{
		const float* Rate = mVersorgung.Find(It->GetTurmName());
		const TSubclassOf<UFGRecipe> Rezept = It->GetCurrentRecipe();
		UFGInventoryComponent* Eingang = It->GetInputInventory();
		if (!Rate || !Rezept || !Eingang)
		{
			continue;
		}
		const TArray<FItemAmount> Zutaten = UFGRecipe::GetIngredients(*It, Rezept);
		if (Zutaten.Num() == 0 || !Zutaten[0].ItemClass)
		{
			continue;
		}
		float& Rest = mVersorgtRest.FindOrAdd(*It);
		Rest += *Rate * Spielzeit / 60.f;
		const int32 Ganz = FMath::FloorToInt(Rest);
		if (Ganz > 0)
		{
			Rest -= Eingang->AddStack(FInventoryStack(Ganz, Zutaten[0].ItemClass), true);
			Rest = FMath::Min(Rest, 5.f);   // voller Eingang: nicht ansparen
		}
	}
}

void UTDAutotest::Beende(const FString& Grund)
{
	PlanFertig(Grund);
}

void UTDAutotest::PlanFertig(const FString& Grund)
{
	TSharedPtr<FJsonObject> P = MakeShared<FJsonObject>();
	P->SetStringField(TEXT("Plan"), mPlan.IsValid() ? mPlan->GetStringField(TEXT("Name")) : FString());
	P->SetStringField(TEXT("Ende"), Grund);
	P->SetNumberField(TEXT("Sekunden"), FMath::RoundToInt(mPlanZeit));
	P->SetNumberField(TEXT("Fehler"), mFehler);
	P->SetBoolField(TEXT("Bestanden"), mFehler == 0);
	// 13.12.2026 (Absturz Fensterbild): Fotos mit HUD, die auf das Spielfenster warteten, ohne HUD aufgenommen wurden oder das
	// Sicherheitsnetz brauchten (Ziel 0). Nur ausweisen, wenn etwas vorkam.
	if (mFotoGewartet + mFotoOhneFenster + mFotoSchutz > 0)
	{
		P->SetStringField(TEXT("Fotos"), FString::Printf(TEXT("gewartet %d, ohne HUD %d, Fotoschutz %d"), mFotoGewartet, mFotoOhneFenster, mFotoSchutz));
		UE_LOG(LogFicsitTD, Log, TEXT("Autotest: Fotos im Plan - gewartet %d, ohne HUD %d, Fotoschutz %d"), mFotoGewartet, mFotoOhneFenster, mFotoSchutz);
	}
	TArray<TSharedPtr<FJsonValue>> W;
	for (const FString& Z : mLog ? mLog->Zeilen() : TArray<FString>())
	{
		W.Add(MakeShared<FJsonValueString>(Z));
	}
	P->SetArrayField(TEXT("Warnungen"), W);
	P->SetArrayField(TEXT("Schritte"), mErgebnisse);
	mPlanErgebnisse.Add(MakeShared<FJsonValueObject>(P));
	UE_LOG(LogFicsitTD, Log, TEXT("Autotest: Plan %s fertig (%s): %d Fehler"), *P->GetStringField(TEXT("Plan")), *Grund, mFehler);
	++mPlanNr;
	if (mPlanNr < mPlaene.Num())
	{
		StartePlan();
		return;
	}
	PaketFertig();
}

void UTDAutotest::PaketFertig()
{
	int32 Fehler = 0;
	for (const TSharedPtr<FJsonValue>& P : mPlanErgebnisse)
	{
		Fehler += static_cast<int32>(P->AsObject()->GetNumberField(TEXT("Fehler")));
	}
	TSharedPtr<FJsonObject> Wurzel = MakeShared<FJsonObject>();
	Wurzel->SetStringField(TEXT("Paket"), mPaket.IsValid() ? mPaket->GetStringField(TEXT("Name")) : FString());
	Wurzel->SetNumberField(TEXT("Sekunden"), FMath::RoundToInt(mGesamt));
	Wurzel->SetNumberField(TEXT("Fehler"), Fehler);
	Wurzel->SetBoolField(TEXT("Bestanden"), Fehler == 0);
	Wurzel->SetArrayField(TEXT("Plaene"), mPlanErgebnisse);
	FString Text;
	FJsonSerializer::Serialize(Wurzel.ToSharedRef(), TJsonWriterFactory<>::Create(&Text));
	FFileHelper::SaveStringToFile(Text, *FPaths::Combine(Ordner(), TEXT("Autotest-Ergebnis.json")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	IFileManager::Get().Delete(*FPaths::Combine(Ordner(), TEXT("Autotest.laeuft.json")));
	const bool bBereit = mPaket.IsValid() && mPaket->HasField(TEXT("Bereitschaft")) && mPaket->GetBoolField(TEXT("Bereitschaft"));
	UE_LOG(LogFicsitTD, Log, TEXT("Autotest-Paket fertig: %d Plaene, %d Fehler%s"), mPlanErgebnisse.Num(), Fehler,
		bBereit ? TEXT(" - Bereitschaft, warte auf den naechsten Auftrag") : TEXT(", Spiel wird geschlossen"));
	if (bBereit)
	{
		mPhase = EPhase::Bereit;
		mUhr = 0.f;
		return;
	}
	mPhase = EPhase::Fertig;
	FPlatformMisc::RequestExit(false, TEXT("FicsitTD Autotest"));
}
