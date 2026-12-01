#include "TDSprache.h"
#include "FicsitTDModule.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Internationalization/Internationalization.h"
#include "Internationalization/Culture.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/UObjectIterator.h"

namespace
{
	struct FTDTextPaar { const TCHAR* De; const TCHAR* En; };
	// erzeugt von Scripts/erzeuge_uebersetzung.py aus Scripts/uebersetzung_en.json
	static const FTDTextPaar GTDTexteEn[] = {
#include "TDTexteEn.inl"
		{ nullptr, nullptr }
	};

	const TMap<FString, const TCHAR*>& Tabelle()
	{
		static TMap<FString, const TCHAR*> Karte;
		if (Karte.Num() == 0)
		{
			for (const FTDTextPaar& P : GTDTexteEn)
			{
				if (P.De)
				{
					Karte.Add(FString(P.De), P.En);
				}
			}
		}
		return Karte;
	}

	const TSet<FString>& EnglischeWerte()
	{
		static TSet<FString> Werte;
		if (Werte.Num() == 0)
		{
			for (const auto& Paar : Tabelle())
			{
				Werte.Add(FString(Paar.Value));
			}
		}
		return Werte;
	}

	/** B21 (Marius 18.11.2026): deutsche Asset-Texte schreiben teils ae/oe/ue statt Umlaut. Die Assets selbst bleiben (ihre Texte sind
	 *  die Schluessel der englischen Tabelle); bei deutscher Sprache werden diese Woerter beim Start ersetzt. Nur ganze Woerter. */
	struct FTDWortPaar { const TCHAR* Alt; const TCHAR* Neu; };
	static const FTDWortPaar GTDUmlautWoerter[] = {
		{ TEXT("Aluminiumhuelse"), TEXT("Aluminiumhülse") },
		{ TEXT("Betaeubung"), TEXT("Betäubung") },
		{ TEXT("Duenenwueste"), TEXT("Dünenwüste") },
		{ TEXT("Faehigkeiten"), TEXT("Fähigkeiten") },
		{ TEXT("Faellt"), TEXT("Fällt") },
		{ TEXT("Flaeche"), TEXT("Fläche") },
		{ TEXT("Flaechenschaden"), TEXT("Flächenschaden") },
		{ TEXT("Foerderbaender"), TEXT("Förderbänder") },
		{ TEXT("Foerderband"), TEXT("Förderband") },
		{ TEXT("Fuer"), TEXT("Für") },
		{ TEXT("Gebaeude"), TEXT("Gebäude") },
		{ TEXT("Gebaeuden"), TEXT("Gebäuden") },
		{ TEXT("Gehaerteter"), TEXT("Gehärteter") },
		{ TEXT("Kupferstaeben"), TEXT("Kupferstäben") },
		{ TEXT("Laedt"), TEXT("Lädt") },
		{ TEXT("Laeufe"), TEXT("Läufe") },
		{ TEXT("Laeuft"), TEXT("Läuft") },
		{ TEXT("Mauerstueck"), TEXT("Mauerstück") },
		{ TEXT("Oeffnet"), TEXT("Öffnet") },
		{ TEXT("Oeffnung"), TEXT("Öffnung") },
		{ TEXT("Oel"), TEXT("Öl") },
		{ TEXT("Oelschlick"), TEXT("Ölschlick") },
		{ TEXT("Schwaerme"), TEXT("Schwärme") },
		{ TEXT("Schweroelrueckstand"), TEXT("Schwerölrückstand") },
		{ TEXT("Singularitaetswerfer"), TEXT("Singularitätswerfer") },
		{ TEXT("Stahltraegern"), TEXT("Stahlträgern") },
		{ TEXT("Stoerfeld"), TEXT("Störfeld") },
		{ TEXT("Stueck"), TEXT("Stück") },
		{ TEXT("Tuerme"), TEXT("Türme") },
		{ TEXT("Tuermen"), TEXT("Türmen") },
		{ TEXT("Ueber"), TEXT("Über") },
		{ TEXT("Waehrend"), TEXT("Während") },
		{ TEXT("Zeitzuender"), TEXT("Zeitzünder") },
		{ TEXT("Zerstoert"), TEXT("Zerstört") },
		{ TEXT("beschaedigte"), TEXT("beschädigte") },
		{ TEXT("beschaedigten"), TEXT("beschädigten") },
		{ TEXT("durchschlaegt"), TEXT("durchschlägt") },
		{ TEXT("entlaedt"), TEXT("entlädt") },
		{ TEXT("fuer"), TEXT("für") },
		{ TEXT("hoechstens"), TEXT("höchstens") },
		{ TEXT("laedt"), TEXT("lädt") },
		{ TEXT("moeglich"), TEXT("möglich") },
		{ TEXT("muessen"), TEXT("müssen") },
		{ TEXT("naechste"), TEXT("nächste") },
		{ TEXT("naechsten"), TEXT("nächsten") },
		{ TEXT("ueber"), TEXT("über") },
		{ TEXT("ueberspringt"), TEXT("überspringt") },
		{ TEXT("waehlen"), TEXT("wählen") },
		{ TEXT("waehrend"), TEXT("während") },
		{ TEXT("zerstoeren"), TEXT("zerstören") },
		{ TEXT("zerstoert"), TEXT("zerstört") },
		{ TEXT("zurueck"), TEXT("zurück") },
		{ nullptr, nullptr }
	};
	static bool GTDDeutschKorrektur = false;

	FString KorrigiereUmlaute(const FString& S)
	{
		// 30.11. (Gegencheck 0.14 F7): TMap<FString, ...> vergleicht ohne Gross/Klein - "fuer" ueberschrieb "Fuer" -> "Für", und
		// Satzanfaenge wurden klein ("lädt sich ..."). Jetzt je Schreibweise ohne Gross/Klein eine Liste, gewaehlt wird die genaue.
		static TMap<FString, TArray<TPair<FString, FString>>> Karte;
		if (Karte.Num() == 0)
		{
			for (const FTDWortPaar& P : GTDUmlautWoerter)
			{
				if (P.Alt)
				{
					Karte.FindOrAdd(P.Alt).Add(TPair<FString, FString>(P.Alt, P.Neu));
				}
			}
		}
		FString Aus;
		Aus.Reserve(S.Len() + 8);
		int32 i = 0;
		while (i < S.Len())
		{
			if (!FChar::IsAlpha(S[i]))
			{
				Aus.AppendChar(S[i++]);
				continue;
			}
			int32 j = i;
			while (j < S.Len() && FChar::IsAlpha(S[j]))
			{
				++j;
			}
			const FString Wort = S.Mid(i, j - i);
			const FString* Neu = nullptr;
			if (const TArray<TPair<FString, FString>>* Kandidaten = Karte.Find(Wort))
			{
				for (const TPair<FString, FString>& K : *Kandidaten)
				{
					if (K.Key.Equals(Wort, ESearchCase::CaseSensitive))
					{
						Neu = &K.Value;
						break;
					}
				}
			}
			Aus += Neu ? *Neu : Wort;
			i = j;
		}
		return Aus;
	}

	/** einen Text ersetzen; ohne Uebersetzung landet er in Fehlend */
	int32 ErsetzeText(FText& Text, TSet<FString>& Fehlend)
	{
		const FString S = Text.ToString();
		if (S.TrimStartAndEnd().IsEmpty())
		{
			return 0;
		}
		if (GTDDeutschKorrektur)
		{
			const FString K = TDSprache::SpielNamen(KorrigiereUmlaute(S));
			if (K.Equals(S, ESearchCase::CaseSensitive))
			{
				return 0;
			}
			Text = FText::FromString(K);
			return 1;
		}
		if (const TCHAR* En = TDSprache::Nachschlagen(S))
		{
			Text = FText::FromString(En);
			return 1;
		}
		if (!EnglischeWerte().Contains(S))
		{
			Fehlend.Add(S);
		}
		return 0;
	}

	int32 ErsetzeIn(const UStruct* Typ, void* Daten, int32 Tiefe, TSet<FString>& Fehlend)
	{
		if (!Typ || !Daten || Tiefe > 4)
		{
			return 0;
		}
		int32 Anzahl = 0;
		for (TFieldIterator<FProperty> It(Typ); It; ++It)
		{
			FProperty* P = *It;
			for (int32 i = 0; i < P->ArrayDim; ++i)
			{
				void* Wert = P->ContainerPtrToValuePtr<void>(Daten, i);
				if (CastField<FTextProperty>(P))
				{
					Anzahl += ErsetzeText(*reinterpret_cast<FText*>(Wert), Fehlend);
				}
				else if (FStructProperty* SP = CastField<FStructProperty>(P))
				{
					Anzahl += ErsetzeIn(SP->Struct, Wert, Tiefe + 1, Fehlend);
				}
				else if (FArrayProperty* AP = CastField<FArrayProperty>(P))
				{
					FScriptArrayHelper Feld(AP, Wert);
					if (CastField<FTextProperty>(AP->Inner))
					{
						for (int32 k = 0; k < Feld.Num(); ++k)
						{
							Anzahl += ErsetzeText(*reinterpret_cast<FText*>(Feld.GetRawPtr(k)), Fehlend);
						}
					}
					else if (FStructProperty* InnerStruct = CastField<FStructProperty>(AP->Inner))
					{
						for (int32 k = 0; k < Feld.Num(); ++k)
						{
							Anzahl += ErsetzeIn(InnerStruct->Struct, Feld.GetRawPtr(k), Tiefe + 1, Fehlend);
						}
					}
				}
			}
		}
		return Anzahl;
	}
}

// 0.14 (E5): erzwungene Sprache je Thread (TD_ZWEI, Antworten an Mitspieler); -1 = Sprache dieses Rechners
static thread_local int32 GTDSpracheErzwungen = -1;

TDSprache::FErzwinge::FErzwinge(int32 Sprache)
	: mAlt(GTDSpracheErzwungen)
{
	if (Sprache >= 0)
	{
		GTDSpracheErzwungen = Sprache > 0 ? 1 : 0;
	}
}

TDSprache::FErzwinge::~FErzwinge()
{
	GTDSpracheErzwungen = mAlt;
}

const FString& FTDZwei::Hier() const
{
	return TDSprache::EnglischHier() ? En : De;
}

bool TDSprache::Englisch()
{
	if (GTDSpracheErzwungen >= 0)
	{
		return GTDSpracheErzwungen == 1;
	}
	return EnglischHier();
}

bool TDSprache::EnglischHier()
{
	// Testschalter: -TDSprache=en oder -TDSprache=de auf der Kommandozeile
	static int32 Vorgabe = -1;
	if (Vorgabe < 0)
	{
		FString Wahl;
		Vorgabe = FParse::Value(FCommandLine::Get(), TEXT("TDSprache="), Wahl) ? (Wahl.StartsWith(TEXT("de")) ? 0 : 1) : 2;
	}
	if (Vorgabe < 2)
	{
		return Vorgabe == 1;
	}
	return !FInternationalization::Get().GetCurrentLanguage()->GetTwoLetterISOLanguageName().Equals(TEXT("de"), ESearchCase::IgnoreCase);
}

FString TDSprache::SpielNamen(const FString& De)
{
	// Namen aus CommunityResources/Docs/de.json (30.11.2026, Spiel 1.2.5.1). Zuerst Wendungen mit anderem Artikel, dann ganze Woerter.
	static const TCHAR* const Wendungen[][2] = {
		{ TEXT("Fabrikator (Assembler)"), TEXT("Fabrikator") },
		{ TEXT("braucht das Kohlekraftwerk"), TEXT("braucht den Kohlegenerator") },
		{ TEXT("brauchen das Kohlekraftwerk"), TEXT("brauchen den Kohlegenerator") },
		{ TEXT("ein Treibstoffkraftwerk einplanen"), TEXT("einen Treibstoffgenerator einplanen") },
		// 30.11. (Gegencheck 0.14 L17): Namen, die in Shop-Assets und Hinweisen noch alt standen
		{ TEXT("AWESOME-Sink"), TEXT("AWESOME-Schredder") },
		{ TEXT("den Druckregler"), TEXT("den Quellenkompressor") },
		{ TEXT("der Druckregler"), TEXT("der Quellenkompressor") },
	};
	static TMap<FString, FString> Woerter;
	if (Woerter.Num() == 0)
	{
		const TCHAR* const Paare[][2] = {
			{ TEXT("Assembler"), TEXT("Fabrikator") }, { TEXT("Assemblers"), TEXT("Fabrikators") }, { TEXT("Assemblern"), TEXT("Fabrikatoren") },
			{ TEXT("Fertiger"), TEXT("Manufaktor") }, { TEXT("Fertigers"), TEXT("Manufaktors") }, { TEXT("Fertigern"), TEXT("Manufaktoren") },
			{ TEXT("Mischer"), TEXT("Mixer") }, { TEXT("Mischers"), TEXT("Mixers") }, { TEXT("Mischern"), TEXT("Mixern") },
			{ TEXT("Abfüller"), TEXT("Umfüllanlage") }, { TEXT("Abfueller"), TEXT("Umfüllanlage") },
			{ TEXT("Kohlekraftwerk"), TEXT("Kohlegenerator") }, { TEXT("Kohlekraftwerks"), TEXT("Kohlegenerators") },
			{ TEXT("Kohlekraftwerke"), TEXT("Kohlegeneratoren") }, { TEXT("Kohlekraftwerken"), TEXT("Kohlegeneratoren") },
			{ TEXT("Treibstoffkraftwerk"), TEXT("Treibstoffgenerator") }, { TEXT("Treibstoffkraftwerks"), TEXT("Treibstoffgenerators") },
			{ TEXT("Treibstoffkraftwerke"), TEXT("Treibstoffgeneratoren") }, { TEXT("Treibstoffkraftwerken"), TEXT("Treibstoffgeneratoren") },
			{ TEXT("Flüssigkeitspuffer"), TEXT("Flüssigkeitsspeicher") }, { TEXT("Akku"), TEXT("Energiespeicher") }, { TEXT("Akkus"), TEXT("Energiespeicher") },
			{ TEXT("Wasserpumpe"), TEXT("Wasserextraktor") }, { TEXT("Wasserpumpen"), TEXT("Wasserextraktoren") },
			{ TEXT("Förderanlage"), TEXT("Quellenextraktor") }, { TEXT("Förderanlagen"), TEXT("Quellenextraktoren") },
			// 30.11. (Gegencheck 0.14 L17): AWESOME-Shop sagte weiter "Lager" und "Verbinder" (Assets aus 0.13), dazu Oel-Begriffe
			{ TEXT("Lager"), TEXT("Lagercontainer") }, { TEXT("Lagers"), TEXT("Lagercontainers") },
			{ TEXT("Verbinder"), TEXT("Förderband-Fusionator") }, { TEXT("Verbindern"), TEXT("Förderband-Fusionatoren") },
			{ TEXT("Ressourcenbrunnen"), TEXT("Rohstoffquelle") }, { TEXT("Druckerzeuger"), TEXT("Quellenkompressor") },
			{ TEXT("Druckregler"), TEXT("Quellenkompressor") },
		};
		for (const auto& P : Paare)
		{
			Woerter.Add(P[0], P[1]);
		}
	}
	FString S = De;
	for (const auto& W : Wendungen)
	{
		S.ReplaceInline(W[0], W[1], ESearchCase::CaseSensitive);
	}
	FString Aus;
	Aus.Reserve(S.Len() + 16);
	int32 i = 0;
	while (i < S.Len())
	{
		if (!FChar::IsAlpha(S[i]))
		{
			Aus.AppendChar(S[i++]);
			continue;
		}
		int32 j = i;
		while (j < S.Len() && FChar::IsAlpha(S[j]))
		{
			++j;
		}
		const FString Wort = S.Mid(i, j - i);
		// nur ganze Woerter, nicht in Pfaden oder Klassennamen (Research_TD_Assembler, Desc_..._C)
		const bool bTeilVonName = (i > 0 && (S[i - 1] == TCHAR('_') || S[i - 1] == TCHAR('/'))) || (j < S.Len() && S[j] == TCHAR('_'));
		// 30.11. (Gegencheck 0.14 F7): TMap vergleicht ohne Gross/Klein - die Namen sind Hauptwoerter, also nur gross geschrieben ersetzen
		const FString* Neu = bTeilVonName || !FChar::IsUpper(Wort[0]) ? nullptr : Woerter.Find(Wort);
		Aus += Neu ? *Neu : Wort;
		i = j;
	}
	return Aus;
}

const TCHAR* TDSprache::Nachschlagen(const FString& Deutsch)
{
	if (Deutsch.IsEmpty())
	{
		return nullptr;
	}
	const TCHAR* const* En = Tabelle().Find(Deutsch);
	return En ? *En : nullptr;
}

int32 TDSprache::UebersetzeAssets()
{
	if (!Englisch())
	{
		// B21: bei Deutsch nur die Umlaut-Woerter der Asset-Texte richtigstellen
		IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
		TArray<FAssetData> Assets;
		Registry.GetAssetsByPath(FName(TEXT("/FicsitTD")), Assets, true);
		for (const FAssetData& A : Assets)
		{
			A.GetAsset();
		}
		GTDDeutschKorrektur = true;
		int32 Korrigiert = 0;
		TSet<FString> Leer;
		for (TObjectIterator<UObject> It(RF_NoFlags); It; ++It)
		{
			UObject* O = *It;
			if (O && !O->IsA<UClass>() && !O->IsA<UPackage>() && O->GetPathName().StartsWith(TEXT("/FicsitTD/")))
			{
				Korrigiert += ErsetzeIn(O->GetClass(), O, 0, Leer);
			}
		}
		GTDDeutschKorrektur = false;
		UE_LOG(LogFicsitTD, Log, TEXT("Sprache: Deutsch, %d Asset-Texte auf Umlaute und Gebaeudenamen des Spiels korrigiert (Assembler -> %s)"), Korrigiert,
			*SpielNamen(TEXT("Assembler")));
		return Korrigiert;
	}
	// alle Mod-Assets laden, damit auch erst spaeter benutzte Klassen (Gegenstaende, Gebaeude) ersetzt sind
	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	TArray<FAssetData> Assets;
	Registry.GetAssetsByPath(FName(TEXT("/FicsitTD")), Assets, true);
	for (const FAssetData& A : Assets)
	{
		A.GetAsset();
	}
	int32 Ersetzt = 0, Objekte = 0;
	TSet<FString> Fehlend;
	for (TObjectIterator<UObject> It(RF_NoFlags); It; ++It)   // ohne RF_NoFlags fehlen die CDOs mit den Namen
	{
		UObject* O = *It;
		if (!O || O->IsA<UClass>() || O->IsA<UPackage>() || !O->GetPathName().StartsWith(TEXT("/FicsitTD/")))
		{
			continue;
		}
		++Objekte;
		Ersetzt += ErsetzeIn(O->GetClass(), O, 0, Fehlend);
	}
	// Liste der fehlenden Uebersetzungen fuer Scripts/erzeuge_uebersetzung.py
	TArray<FString> Liste = Fehlend.Array();
	Liste.Sort();
	FString Json = TEXT("[\n");
	for (int32 i = 0; i < Liste.Num(); ++i)
	{
		FString S = Liste[i];
		S.ReplaceInline(TEXT("\\"), TEXT("\\\\"));
		S.ReplaceInline(TEXT("\""), TEXT("\\\""));
		S.ReplaceInline(TEXT("\r"), TEXT("\\r"));
		S.ReplaceInline(TEXT("\n"), TEXT("\\n"));
		S.ReplaceInline(TEXT("\t"), TEXT("\\t"));
		Json += FString::Printf(TEXT("  \"%s\"%s\n"), *S, i + 1 < Liste.Num() ? TEXT(",") : TEXT(""));
	}
	Json += TEXT("]\n");
	FFileHelper::SaveStringToFile(Json, *(FPaths::ProjectSavedDir() / TEXT("FicsitTD/Uebersetzung-fehlt.json")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	UE_LOG(LogFicsitTD, Log, TEXT("Sprache: Englisch, %d Assets, %d Objekte, %d Texte ersetzt, %d ohne Uebersetzung (Saved/FicsitTD/Uebersetzung-fehlt.json), Tabelle %d"),
		Assets.Num(), Objekte, Ersetzt, Liste.Num(), Tabelle().Num());
	return Ersetzt;
}
