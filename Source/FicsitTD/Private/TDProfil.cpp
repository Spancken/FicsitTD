#include "TDProfil.h"
#include "FicsitTDModule.h"
#include "TDAutotest.h"
#include "FGSaveSystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

/** 05.12. (K5): Karten-Laeufe werten wie Einsaetze (Welle x 1000 + Kern-Rest beim Sieg) */
static bool TDWieEinsatz(const FString& Modus)
{
	return Modus == TEXT("Einsatz") || Modus == TEXT("Karten");
}

// 0.14 (Fahrplan E2, 25.11.2026): Profil des Spielers ueber alle Spielstaende. Beschreibung in TDProfil.h.

namespace
{
	const int32 TDProfilFormat = 1;

	FString TDProfilModVersion()
	{
		const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("FicsitTD"));
		return Plugin.IsValid() ? Plugin->GetDescriptor().VersionName : FString(TEXT("?"));
	}

	FString TDProfilJetzt()
	{
		return FDateTime::Now().ToString(TEXT("%Y-%m-%dT%H:%M:%S"));
	}
}

void UTDProfil::Initialize(FSubsystemCollectionBase& Collection)
{
	// der Selbsttest entscheidet, ob das Testprofil gilt - er muss vorher stehen
	Collection.InitializeDependency<UTDAutotest>();
	Super::Initialize(Collection);
}

UTDProfil* UTDProfil::Get(const UObject* Kontext)
{
	const UWorld* World = Kontext ? Kontext->GetWorld() : nullptr;
	UGameInstance* Instanz = World ? World->GetGameInstance() : nullptr;
	return Instanz ? Instanz->GetSubsystem<UTDProfil>() : nullptr;
}

FString UTDProfil::Konto() const
{
	// Das Spiel legt die Spielstaende unter SaveGames/<Konto> ab (Steam-ID, Epic-ID oder "common"). Derselbe Name
	// trennt die Profile, wenn mehrere Konten an einem Rechner spielen.
	// Gemessen im Testfenster 2 (25.11.2026): GetSaveDirectoryPath() endet auf "SaveGames", ohne Konto. Den Kontoordner
	// liefert der Weg, den das Spiel fuer einen neuen Spielstand des angemeldeten Spielers waehlt.
	const UGameInstance* Instanz = GetGameInstance();
	const UWorld* World = Instanz ? Instanz->GetWorld() : nullptr;
	FString Pfad = World ? UFGSaveSystem::CreateAbsolutePath(World, TEXT("TDProfil"), false) : FString();
	FPaths::NormalizeFilename(Pfad);
	FString Name = Pfad.IsEmpty() ? FString() : FPaths::GetCleanFilename(FPaths::GetPath(Pfad));
	FString Sauber;
	for (const TCHAR C : Name)
	{
		if (FChar::IsAlnum(C) || C == TEXT('-') || C == TEXT('_'))
		{
			Sauber.AppendChar(C);
		}
	}
	if (Sauber.IsEmpty() || Sauber.Equals(TEXT("SaveGames"), ESearchCase::IgnoreCase) || Sauber.Equals(TEXT("Saved"), ESearchCase::IgnoreCase))
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Profil: kein Kontoordner aus dem Spielstand-Pfad \"%s\" - Konto \"lokal\""), *Pfad);
		return TEXT("lokal");
	}
	return Sauber;
}

bool UTDProfil::IstTestprofil() const
{
	const UGameInstance* Instanz = GetGameInstance();
	const UTDAutotest* Test = Instanz ? Instanz->GetSubsystem<UTDAutotest>() : nullptr;
	return Test && Test->IstAktiv();
}

FString UTDProfil::Wurzel() const
{
	const FString Basis = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("FicsitTD"));
	return IstTestprofil() ? FPaths::Combine(Basis, TEXT("Profil-Test")) : Basis;
}

FString UTDProfil::Datei() const
{
	return FPaths::Combine(Wurzel(), mKonto.IsEmpty() ? Konto() : mKonto, TEXT("Profil.json"));
}

FString UTDProfil::Schluessel(const FString& Modus, const FString& Platz, int32 Stufe, int32 Spieler)
{
	return FString::Printf(TEXT("%s|%s|%d|%d"), *Modus, Platz.IsEmpty() ? TEXT("Platz") : *Platz, FMath::Clamp(Stufe, 0, 3), FMath::Max(Spieler, 1));
}

TSharedPtr<FJsonObject> UTDProfil::Bestwerte()
{
	StelleSicherGeladen();
	const TSharedPtr<FJsonObject>* Obj = nullptr;
	if (!mDaten->TryGetObjectField(TEXT("Bestwerte"), Obj) || !Obj || !Obj->IsValid())
	{
		mDaten->SetObjectField(TEXT("Bestwerte"), MakeShared<FJsonObject>());
		mDaten->TryGetObjectField(TEXT("Bestwerte"), Obj);
	}
	return *Obj;
}

bool UTDProfil::LiesDatei(const FString& Pfad, TSharedPtr<FJsonObject>& Out) const
{
	FString Text;
	TSharedPtr<FJsonObject> Obj;
	if (!FFileHelper::LoadFileToString(Text, *Pfad) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Obj) || !Obj.IsValid())
	{
		return false;
	}
	// ein Profil ohne Format-Feld ist keines (z. B. abgeschnittene Datei, die zufaellig noch gueltiges JSON ist)
	if (!Obj->HasField(TEXT("Format")))
	{
		return false;
	}
	Out = Obj;
	return true;
}

void UTDProfil::Verwirf()
{
	mDaten.Reset();
	mGeladen = false;
	mHauptdateiGut = false;
	mNurLesen = false;
	mHerkunft.Reset();
	mKonto.Reset();
}

void UTDProfil::StelleSicherGeladen()
{
	if (mGeladen && mDaten.IsValid())
	{
		return;
	}
	mKonto = Konto();
	const FString Haupt = Datei();
	const FString Sicherung = FPaths::Combine(FPaths::GetPath(Haupt), TEXT("Profil.bak.json"));
	mHauptdateiGut = false;
	if (LiesDatei(Haupt, mDaten))
	{
		mHauptdateiGut = true;
		mHerkunft = TEXT("Profil.json");
	}
	else if (LiesDatei(Sicherung, mDaten))
	{
		mHerkunft = TEXT("Sicherung");
		// die kaputte Hauptdatei aufheben statt sie stumm zu ueberschreiben
		if (FPaths::FileExists(Haupt))
		{
			const FString Kaputt = FPaths::Combine(FPaths::GetPath(Haupt), FString::Printf(TEXT("Profil.kaputt-%s.json"), *FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"))));
			IFileManager::Get().Move(*Kaputt, *Haupt, true);
			UE_LOG(LogFicsitTD, Warning, TEXT("Profil: %s war nicht lesbar - Sicherung geladen, kaputte Datei liegt als %s"), *Haupt, *FPaths::GetCleanFilename(Kaputt));
		}
		else
		{
			UE_LOG(LogFicsitTD, Warning, TEXT("Profil: %s fehlt - Sicherung geladen"), *Haupt);
		}
	}
	else
	{
		const bool bKaputt = FPaths::FileExists(Haupt);
		if (bKaputt)
		{
			const FString Kaputt = FPaths::Combine(FPaths::GetPath(Haupt), FString::Printf(TEXT("Profil.kaputt-%s.json"), *FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"))));
			IFileManager::Get().Move(*Kaputt, *Haupt, true);
			UE_LOG(LogFicsitTD, Warning, TEXT("Profil: %s und die Sicherung waren nicht lesbar - neues Profil, kaputte Datei liegt als %s"), *Haupt, *FPaths::GetCleanFilename(Kaputt));
		}
		mDaten = MakeShared<FJsonObject>();
		mDaten->SetNumberField(TEXT("Format"), TDProfilFormat);
		mDaten->SetStringField(TEXT("Konto"), mKonto);
		mDaten->SetStringField(TEXT("Angelegt"), TDProfilJetzt());
		mDaten->SetObjectField(TEXT("Bestwerte"), MakeShared<FJsonObject>());
		mHerkunft = TEXT("neu");
	}
	mGeladen = true;
	// 30.11. (Gegencheck 0.14 L8): Format und Konto der gelesenen Datei pruefen. Ein Profil aus einer neueren Mod-Version wuerde
	// beim Speichern auf das alte Format zurueckgesetzt und verloere Felder - es bleibt dann unangetastet.
	mNurLesen = static_cast<int32>(mDaten->GetNumberField(TEXT("Format"))) > TDProfilFormat;
	if (mNurLesen)
	{
		UE_LOG(LogFicsitTD, Warning, TEXT("Profil: Format %d ist neuer als diese Mod-Version (%d) - nur lesen, keine Aenderungen speichern"),
			static_cast<int32>(mDaten->GetNumberField(TEXT("Format"))), TDProfilFormat);
	}
	FString DateiKonto;
	if (mDaten->TryGetStringField(TEXT("Konto"), DateiKonto) && !DateiKonto.IsEmpty() && DateiKonto != mKonto)
	{
		// kopierte Datei eines anderen Kontos: behalten (der Spieler hat sie selbst dorthin gelegt), aber dem Konto zuordnen
		UE_LOG(LogFicsitTD, Warning, TEXT("Profil: Datei gehoerte einem anderen Konto - wird ab jetzt diesem Konto zugeordnet"));
		mDaten->SetStringField(TEXT("Konto"), mKonto);
	}
	if (!mDaten->HasField(TEXT("AltUebernommen")))
	{
		UebernimmAlt();
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Profil: %s"), *Zustand());
}

void UTDProfil::UebernimmAlt()
{
	// Bestwerte.json bis 0.13: flache Tabelle "Einsatz.<Platz>.Stufe<n>": Wertung und "Endlos.Stufe<n>": Welle.
	// Der Endlos-Wert galt fuer alle Orte (Code gegen die Entscheidung vom 15.11.); er wird als Platz "*" uebernommen
	// (Marius 25.11.: "der alte Wert wird als 'alle Orte' uebernommen"). Die alte Datei bleibt liegen.
	const FString Alt = FPaths::Combine(Wurzel(), TEXT("Bestwerte.json"));
	// 01.12. L9 (Gegencheck 0.14, Marius: "nur erstes Konto"): die alte Datei galt fuer den ganzen Rechner. Sie geht nur an das erste
	// Konto, das 0.14 startet; die Marke daneben nennt es. Weitere Konten fangen leer an (sonst erbte ein zweites Konto Siege und "Hart").
	const FString Marke = FPaths::Combine(Wurzel(), TEXT("Bestwerte.uebernommen.txt"));
	FString Erstes;
	if (FFileHelper::LoadFileToString(Erstes, *Marke) && !Erstes.TrimStartAndEnd().IsEmpty() && Erstes.TrimStartAndEnd() != mKonto)
	{
		mDaten->SetBoolField(TEXT("AltUebernommen"), true);
		UE_LOG(LogFicsitTD, Log, TEXT("Profil: alte Bestwerte.json gehoert schon einem anderen Konto dieses Rechners - dieses Konto beginnt leer"));
		Speichere();
		return;
	}
	FString Text;
	TSharedPtr<FJsonObject> Obj;
	int32 Uebernommen = 0;
	if (FFileHelper::LoadFileToString(Text, *Alt) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Obj) && Obj.IsValid())
	{
		FFileHelper::SaveStringToFile(mKonto, *Marke, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		const FString Datum = IFileManager::Get().GetTimeStamp(*Alt).ToString(TEXT("%Y-%m-%dT%H:%M:%S"));
		const TSharedPtr<FJsonObject> Ziel = Bestwerte();
		for (const TPair<FString, TSharedPtr<FJsonValue>>& P : Obj->Values)
		{
			double Zahl = 0.0;
			if (!P.Value.IsValid() || !P.Value->TryGetNumber(Zahl) || Zahl <= 0.0)
			{
				continue;
			}
			int32 Punkt = INDEX_NONE;
			if (!P.Key.FindLastChar(TEXT('.'), Punkt) || !P.Key.Mid(Punkt + 1).StartsWith(TEXT("Stufe")))
			{
				continue;
			}
			const int32 Stufe = FCString::Atoi(*P.Key.Mid(Punkt + 6));
			const FString Vorn = P.Key.Left(Punkt);
			FString Modus, Platz;
			if (Vorn == TEXT("Endlos"))
			{
				Modus = TEXT("Endlos");
				Platz = AlleOrte();
			}
			else if (Vorn.StartsWith(TEXT("Einsatz.")))
			{
				Modus = TEXT("Einsatz");
				Platz = Vorn.Mid(8);
			}
			else
			{
				continue;
			}
			const FString S = Schluessel(Modus, Platz, Stufe, 1);
			if (Ziel->HasField(S))
			{
				continue;
			}
			const TSharedPtr<FJsonObject> Eintrag = MakeShared<FJsonObject>();
			Eintrag->SetNumberField(TEXT("Wert"), FMath::RoundToInt(Zahl));
			Eintrag->SetStringField(TEXT("Mod"), TEXT("vor 0.14"));
			Eintrag->SetStringField(TEXT("Datum"), Datum);
			Eintrag->SetBoolField(TEXT("Uebernommen"), true);
			Ziel->SetObjectField(S, Eintrag);
			++Uebernommen;
		}
	}
	mDaten->SetBoolField(TEXT("AltUebernommen"), true);
	if (Uebernommen > 0)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Profil: %d Bestwerte aus %s uebernommen (die alte Datei bleibt liegen)"), Uebernommen, *Alt);
		Speichere();
	}
}

bool UTDProfil::Speichere()
{
	if (!mDaten.IsValid())
	{
		return false;
	}
	if (mNurLesen)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Profil: nicht gespeichert (Datei aus einer neueren Mod-Version)"));
		return false;
	}
	mDaten->SetNumberField(TEXT("Format"), TDProfilFormat);
	mDaten->SetStringField(TEXT("ModVersion"), TDProfilModVersion());
	mDaten->SetStringField(TEXT("Geaendert"), TDProfilJetzt());
	FString Text;
	const TSharedRef<TJsonWriter<>> Schreiber = TJsonWriterFactory<>::Create(&Text);
	if (!FJsonSerializer::Serialize(mDaten.ToSharedRef(), Schreiber))
	{
		UE_LOG(LogFicsitTD, Error, TEXT("Profil: nicht gespeichert - JSON liess sich nicht erzeugen"));
		return false;
	}
	const FString Haupt = Datei();
	const FString Ordner = FPaths::GetPath(Haupt);
	const FString Neu = FPaths::Combine(Ordner, TEXT("Profil.neu.json"));
	const FString Sicherung = FPaths::Combine(Ordner, TEXT("Profil.bak.json"));
	IFileManager& Dateien = IFileManager::Get();
	Dateien.MakeDirectory(*Ordner, true);
	// 1. vollstaendig in eine Zwischendatei schreiben  2. den letzten guten Stand zur Sicherung machen  3. umbenennen
	if (!FFileHelper::SaveStringToFile(Text, *Neu, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		UE_LOG(LogFicsitTD, Error, TEXT("Profil: nicht gespeichert - %s liess sich nicht schreiben"), *Neu);
		return false;
	}
	if (mHauptdateiGut && FPaths::FileExists(Haupt))
	{
		Dateien.Copy(*Sicherung, *Haupt, true);
	}
	if (!Dateien.Move(*Haupt, *Neu, true))
	{
		UE_LOG(LogFicsitTD, Error, TEXT("Profil: nicht gespeichert - %s liess sich nicht nach %s umbenennen"), *Neu, *Haupt);
		return false;
	}
	mHauptdateiGut = true;
	return true;
}

int32 UTDProfil::Bestwert(const FString& Modus, const FString& Platz, int32 Stufe, int32 Spieler)
{
	const TSharedPtr<FJsonObject>* Eintrag = nullptr;
	double Wert = 0.0;
	if (Bestwerte()->TryGetObjectField(Schluessel(Modus, Platz, Stufe, Spieler), Eintrag) && Eintrag && Eintrag->IsValid())
	{
		(*Eintrag)->TryGetNumberField(TEXT("Wert"), Wert);
	}
	return FMath::RoundToInt(Wert);
}

FTDProfilAntwort UTDProfil::Melde(const FTDProfilEreignis& E)
{
	FTDProfilAntwort Antwort;
	if (E.Art == TEXT("Dienstakte"))
	{
		// 0.14 (E7): ein Eintrag der Dienstakte, je Konto genau einmal (Marius 30.11.: nicht rueckwirkend, nur neue Laeufe).
		// bNeuerBestwert = der Eintrag ist neu; ein zweites Melden (Neuladen, zweiter Lauf) aendert nichts.
		if (E.Schluessel.IsEmpty())
		{
			return Antwort;
		}
		StelleSicherGeladen();
		const TSharedPtr<FJsonObject>* AkteObj = nullptr;
		if (!mDaten->TryGetObjectField(TEXT("Dienstakte"), AkteObj) || !AkteObj || !AkteObj->IsValid())
		{
			mDaten->SetObjectField(TEXT("Dienstakte"), MakeShared<FJsonObject>());
			mDaten->TryGetObjectField(TEXT("Dienstakte"), AkteObj);
		}
		if ((*AkteObj)->HasField(E.Schluessel))
		{
			return Antwort;
		}
		TSharedPtr<FJsonObject> Neu = MakeShared<FJsonObject>();
		Neu->SetStringField(TEXT("Datum"), TDProfilJetzt());
		Neu->SetNumberField(TEXT("Spieler"), FMath::Max(1, E.Spieler));
		Neu->SetStringField(TEXT("Mod"), TDProfilModVersion());
		Neu->SetNumberField(TEXT("Nr"), (*AkteObj)->Values.Num() + 1);
		(*AkteObj)->SetObjectField(E.Schluessel, Neu);
		Antwort.bNeuerBestwert = true;
		Antwort.bGespeichert = Speichere();
		UE_LOG(LogFicsitTD, Log, TEXT("Profil: Dienstakte %s neu (%d Spieler) -> %s%s"), *E.Schluessel, FMath::Max(1, E.Spieler), *Datei(),
			Antwort.bGespeichert ? TEXT("") : TEXT(" NICHT GESPEICHERT"));
		return Antwort;
	}
	if (E.Art != TEXT("LaufEnde"))
	{
		UE_LOG(LogFicsitTD, Warning, TEXT("Profil: unbekannte Ereignisart %s - nicht verarbeitet"), *E.Art);
		return Antwort;
	}
	// 27.11. (Marius): "Bohrung" = eine geschaffte Bohrung; Platz ist der Rohstoff (Klassenpfad), Stufe 0 Leicht bis 2 Schwer, Wert 1.
	// Die Zahl der Erfolge steht in "Laeufe" und "Siege". Fuer die Stufen-Sperre zaehlen nur Einsatz-Siege (HatSieg).
	// 05.12. (K5): "Karten" = Lauf im Spielmodus Karten, Platz "Karte:<Id>" (Medaillen und Laufbahn-Abschnitt folgen mit K9)
	if (E.Modus != TEXT("Einsatz") && E.Modus != TEXT("Endlos") && E.Modus != TEXT("Bohrung") && E.Modus != TEXT("Karten"))
	{
		UE_LOG(LogFicsitTD, Warning, TEXT("Profil: LaufEnde mit unbekanntem Modus %s - nicht verarbeitet"), *E.Modus);
		return Antwort;
	}
	const TSharedPtr<FJsonObject> Tabelle = Bestwerte();
	const FString S = Schluessel(E.Modus, E.Platz, E.Stufe, E.Spieler);
	Antwort.Vorher = Bestwert(E.Modus, E.Platz, E.Stufe, E.Spieler);
	Antwort.AlleOrte = Bestwert(E.Modus, AlleOrte(), E.Stufe, E.Spieler);
	Antwort.bNeuerBestwert = E.Wert > Antwort.Vorher;
	Antwort.FreiVorher = HoechsteFreieStufe(E.Modus == TEXT("Karten") ? TEXT("Karten") : TEXT("Einsatz"));

	TSharedPtr<FJsonObject> Eintrag;
	const TSharedPtr<FJsonObject>* Vorhanden = nullptr;
	if (Tabelle->TryGetObjectField(S, Vorhanden) && Vorhanden && Vorhanden->IsValid())
	{
		Eintrag = *Vorhanden;
	}
	else
	{
		Eintrag = MakeShared<FJsonObject>();
		Tabelle->SetObjectField(S, Eintrag);
	}
	double Laeufe = 0.0;
	Eintrag->TryGetNumberField(TEXT("Laeufe"), Laeufe);
	Eintrag->SetNumberField(TEXT("Laeufe"), FMath::RoundToInt(Laeufe) + 1);
	// 0.14 (E6): der Sieg bleibt am Eintrag stehen. Bis E5 stand er nur im Feld "Sieg" des Bestwerts - eine spaetere Niederlage
	// mit mehr Wellen (laengerer Einsatz) haette ihn ueberschrieben und die Stufe wieder gesperrt.
	{
		double Siege = 0.0, SiegKern = 0.0, AltWert = 0.0;
		bool bAltSieg = false;
		Eintrag->TryGetNumberField(TEXT("Siege"), Siege);
		Eintrag->TryGetNumberField(TEXT("SiegKern"), SiegKern);
		Eintrag->TryGetNumberField(TEXT("Wert"), AltWert);
		Eintrag->TryGetBoolField(TEXT("Sieg"), bAltSieg);
		const bool bAltWertSieg = TDWieEinsatz(E.Modus) && FMath::RoundToInt(AltWert) % 1000 > 0;
		Antwort.bSiegVorher = Siege > 0.0 || bAltSieg || bAltWertSieg;
		Antwort.SiegKernVorher = FMath::RoundToInt(SiegKern > 0.0 ? SiegKern : (Antwort.bSiegVorher && TDWieEinsatz(E.Modus) ? FMath::Fmod(AltWert, 1000.0) : 0.0));
		// 08.12. (K9, O5): Kartenherausforderung - Zahl der gewonnenen Laeufe, die sie erfuellt haben (nur mit Sieg)
		double Herausforderung = 0.0;
		Eintrag->TryGetNumberField(TEXT("Herausforderung"), Herausforderung);
		Antwort.bHerausforderungVorher = Herausforderung > 0.0;
		if (E.bSieg && E.bHerausforderung)
		{
			Eintrag->SetNumberField(TEXT("Herausforderung"), FMath::RoundToInt(Herausforderung) + 1);
		}
		if (E.bSieg)
		{
			Eintrag->SetNumberField(TEXT("Siege"), FMath::RoundToInt(Siege) + 1);
			Eintrag->SetNumberField(TEXT("SiegKern"), FMath::Max(Antwort.SiegKernVorher, TDWieEinsatz(E.Modus) ? E.Wert % 1000 : 0));
		}
	}
	if (Antwort.bNeuerBestwert)
	{
		Eintrag->SetNumberField(TEXT("Wert"), E.Wert);
		Eintrag->SetBoolField(TEXT("Sieg"), E.bSieg);
		// Versionsstempel je Eintrag: nach einer Balance-Aenderung bleiben alte Bestwerte stehen und sind als alt erkennbar
		Eintrag->SetStringField(TEXT("Mod"), TDProfilModVersion());
		Eintrag->SetStringField(TEXT("Datum"), TDProfilJetzt());
		Eintrag->RemoveField(TEXT("Uebernommen"));
	}
	else if (!Eintrag->HasField(TEXT("Wert")))
	{
		Eintrag->SetNumberField(TEXT("Wert"), 0);
	}
	Antwort.bGespeichert = Speichere();
	UE_LOG(LogFicsitTD, Log, TEXT("Profil: LaufEnde %s %s Stufe %d, %d Spieler: %d (vorher %d%s%s%s) -> %s%s"), *E.Modus, E.Platz.IsEmpty() ? TEXT("Platz") : *E.Platz, E.Stufe,
		FMath::Max(E.Spieler, 1), E.Wert, Antwort.Vorher, Antwort.bNeuerBestwert ? TEXT(", neuer Bestwert") : TEXT(""),
		E.bSieg && E.bHerausforderung ? TEXT(", Kartenherausforderung erfuellt") : TEXT(""),
		Antwort.AlleOrte > 0 ? *FString::Printf(TEXT(", alle Orte %d"), Antwort.AlleOrte) : TEXT(""), *Datei(), Antwort.bGespeichert ? TEXT("") : TEXT(" NICHT GESPEICHERT"));
	return Antwort;
}

// ---------------------------------------------------------------------------------------------------------------
// 0.14 (E7): Dienstakte

TArray<FString> UTDProfil::Akte()
{
	StelleSicherGeladen();
	TArray<TPair<int32, FString>> Liste;
	const TSharedPtr<FJsonObject>* AkteObj = nullptr;
	if (mDaten.IsValid() && mDaten->TryGetObjectField(TEXT("Dienstakte"), AkteObj) && AkteObj && AkteObj->IsValid())
	{
		for (const TPair<FString, TSharedPtr<FJsonValue>>& P : (*AkteObj)->Values)
		{
			const TSharedPtr<FJsonObject>* Obj = nullptr;
			double Nr = 0.0;
			if (P.Value.IsValid() && P.Value->TryGetObject(Obj) && Obj && Obj->IsValid())
			{
				(*Obj)->TryGetNumberField(TEXT("Nr"), Nr);
			}
			Liste.Add(TPair<int32, FString>(FMath::RoundToInt(Nr), P.Key));
		}
	}
	Liste.Sort([](const TPair<int32, FString>& A, const TPair<int32, FString>& B) { return A.Key < B.Key; });
	TArray<FString> Aus;
	for (const TPair<int32, FString>& P : Liste)
	{
		Aus.Add(P.Value);
	}
	return Aus;
}

FString UTDProfil::AkteDatum(const FString& Schluessel)
{
	StelleSicherGeladen();
	const TSharedPtr<FJsonObject>* AkteObj = nullptr;
	const TSharedPtr<FJsonObject>* Obj = nullptr;
	FString Datum;
	if (mDaten.IsValid() && mDaten->TryGetObjectField(TEXT("Dienstakte"), AkteObj) && AkteObj && AkteObj->IsValid()
		&& (*AkteObj)->TryGetObjectField(Schluessel, Obj) && Obj && Obj->IsValid())
	{
		(*Obj)->TryGetStringField(TEXT("Datum"), Datum);
	}
	return Datum;
}

// ---------------------------------------------------------------------------------------------------------------
// 0.14 (E6): Laufbahn und Stufen-Sperre lesen dieselbe Tabelle

TArray<FTDProfilEintrag> UTDProfil::Eintraege()
{
	TArray<FTDProfilEintrag> Liste;
	for (const TPair<FString, TSharedPtr<FJsonValue>>& P : Bestwerte()->Values)
	{
		const TSharedPtr<FJsonObject>* Obj = nullptr;
		TArray<FString> Teile;
		P.Key.ParseIntoArray(Teile, TEXT("|"), false);
		if (Teile.Num() != 4 || !P.Value.IsValid() || !P.Value->TryGetObject(Obj) || !Obj || !Obj->IsValid())
		{
			continue;
		}
		FTDProfilEintrag E;
		E.Modus = Teile[0];
		E.Platz = Teile[1];
		E.Stufe = FMath::Clamp(FCString::Atoi(*Teile[2]), 0, 3);
		E.Spieler = FMath::Max(1, FCString::Atoi(*Teile[3]));
		double Wert = 0.0, Laeufe = 0.0, Siege = 0.0, SiegKern = 0.0;
		bool bSiegAlt = false;
		(*Obj)->TryGetNumberField(TEXT("Wert"), Wert);
		(*Obj)->TryGetNumberField(TEXT("Laeufe"), Laeufe);
		(*Obj)->TryGetNumberField(TEXT("Siege"), Siege);
		(*Obj)->TryGetNumberField(TEXT("SiegKern"), SiegKern);
		(*Obj)->TryGetBoolField(TEXT("Sieg"), bSiegAlt);
		(*Obj)->TryGetStringField(TEXT("Mod"), E.Mod);
		E.Wert = FMath::RoundToInt(Wert);
		E.Laeufe = FMath::RoundToInt(Laeufe);
		const bool bEinsatz = TDWieEinsatz(E.Modus);
		E.Welle = bEinsatz ? E.Wert / 1000 : E.Wert;
		// ein Einsatz-Bestwert mit Kern-Rest in den letzten drei Stellen ist ein Sieg - so zaehlen auch uebernommene Werte von vor 0.14
		E.bSieg = Siege > 0.0 || bSiegAlt || (bEinsatz && E.Wert % 1000 > 0);
		// Eintraege von vor E6 kennen "SiegKern" nicht: dort steht der Kern-Rest in den letzten drei Stellen des Bestwerts
		E.SiegKern = SiegKern > 0.0 ? FMath::RoundToInt(SiegKern) : (E.bSieg && bEinsatz ? E.Wert % 1000 : 0);
		double Herausforderung = 0.0;
		(*Obj)->TryGetNumberField(TEXT("Herausforderung"), Herausforderung);
		E.bHerausforderung = Herausforderung > 0.0;
		Liste.Add(E);
	}
	Liste.Sort([](const FTDProfilEintrag& A, const FTDProfilEintrag& B)
	{
		if (A.Modus != B.Modus) { return A.Modus < B.Modus; }
		if (A.Spieler != B.Spieler) { return A.Spieler < B.Spieler; }
		if (A.Platz != B.Platz) { return A.Platz < B.Platz; }
		return A.Stufe < B.Stufe;
	});
	return Liste;
}

int32 UTDProfil::BesteWelle(const FString& Modus, const FString& Platz, int32 Stufe, int32 Spieler)
{
	const bool bEinsatz = TDWieEinsatz(Modus);
	int32 Wert = Bestwert(Modus, Platz, Stufe, Spieler);
	if (Wert <= 0 && !bEinsatz)
	{
		Wert = Bestwert(Modus, AlleOrte(), Stufe, Spieler);
	}
	return bEinsatz ? Wert / 1000 : Wert;
}

bool UTDProfil::HatSieg(int32 AbStufe, const TCHAR* Modus)
{
	for (const FTDProfilEintrag& E : Eintraege())
	{
		if (E.Modus == Modus && E.bSieg && E.Stufe >= AbStufe)
		{
			return true;
		}
	}
	return false;
}

int32 UTDProfil::HoechsteFreieStufe(const TCHAR* Modus)
{
	// 05.12. (K5, Entscheidung 11a): "Karten" hat eine eigene Sperre - Kartensiege schalten den Einsatz nicht frei und umgekehrt
	return HatSieg(2, Modus) ? 3 : (HatSieg(1, Modus) ? 2 : 1);
}

FString UTDProfil::Zustand()
{
	StelleSicherGeladen();
	const TSharedPtr<FJsonObject>* Tabelle = nullptr;
	const int32 Zahl = mDaten->TryGetObjectField(TEXT("Bestwerte"), Tabelle) && Tabelle && Tabelle->IsValid() ? (*Tabelle)->Values.Num() : 0;
	return FString::Printf(TEXT("%s, Konto %s, %d Bestwerte, geladen aus: %s%s"), *Datei(), *mKonto, Zahl, *mHerkunft, IstTestprofil() ? TEXT(" (Testprofil)") : TEXT(""));
}

bool UTDProfil::TestLeere()
{
	if (!IstTestprofil())
	{
		return false;
	}
	Verwirf();
	const FString Ordner = FPaths::GetPath(Datei());
	IFileManager& Dateien = IFileManager::Get();
	TArray<FString> Gefunden;
	Dateien.FindFiles(Gefunden, *FPaths::Combine(Ordner, TEXT("Profil*.json")), true, false);
	for (const FString& Name : Gefunden)
	{
		Dateien.Delete(*FPaths::Combine(Ordner, Name), false, true, true);
	}
	Dateien.Delete(*FPaths::Combine(Wurzel(), TEXT("Bestwerte.json")), false, true, true);
	Dateien.Delete(*FPaths::Combine(Wurzel(), TEXT("Bestwerte.uebernommen.txt")), false, true, true);   // 01.12. L9
	return true;
}

bool UTDProfil::TestSchreibeAlt(const TMap<FString, int32>& Werte, bool bFremdeMarke)
{
	if (!TestLeere())
	{
		return false;
	}
	const TSharedPtr<FJsonObject> Obj = MakeShared<FJsonObject>();
	for (const TPair<FString, int32>& P : Werte)
	{
		Obj->SetNumberField(P.Key, P.Value);
	}
	FString Text;
	FJsonSerializer::Serialize(Obj.ToSharedRef(), TJsonWriterFactory<>::Create(&Text));
	IFileManager::Get().MakeDirectory(*Wurzel(), true);
	// wie bis 0.13 geschrieben: UTF-8 mit BOM
	const bool bOk = FFileHelper::SaveStringToFile(Text, *FPaths::Combine(Wurzel(), TEXT("Bestwerte.json")), FFileHelper::EEncodingOptions::ForceUTF8);
	if (bFremdeMarke)
	{
		// 01.12. L9: so, als haette ein anderes Konto dieses Rechners die alte Datei schon uebernommen
		FFileHelper::SaveStringToFile(FString(TEXT("Fremdes-Konto-Test")), *FPaths::Combine(Wurzel(), TEXT("Bestwerte.uebernommen.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}
	StelleSicherGeladen();
	return bOk;
}

bool UTDProfil::TestBeschaedige()
{
	if (!IstTestprofil())
	{
		return false;
	}
	StelleSicherGeladen();
	const FString Haupt = Datei();
	Verwirf();
	const bool bOk = FFileHelper::SaveStringToFile(TEXT("{ \"Format\": 1, \"Bestwerte\": { \"Einsatz|abgeschnitten"), *Haupt, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	StelleSicherGeladen();
	return bOk;
}
