#include "TDForschung.h"
#include "TDBalance.h"
#include "TDWaveSubsystem.h"
#include "FGSchematic.h"
#include "FGSchematicManager.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "Resources/FGItemDescriptor.h"
#include "Unlocks/FGUnlockInfoOnly.h"
#include "FicsitTDModule.h"
#include "TDSprache.h"
#include "TDKernplatz.h"

#include "TDForschungInfo.inl"

namespace TDForschung
{
	const TArray<FTDForschungKnoten>& Alle()
	{
		static TArray<FTDForschungKnoten> Liste;
		if (Liste.Num() == 0)
		{
			for (const FTDForschungInfoRoh& R : TDForschungInfoRoh)
			{
				FTDForschungKnoten K;
				K.Baum = R.Baum;
				K.BaumName = R.BaumName;
				K.Key = R.Key;
				K.Name = R.Name;
				K.Text = R.Text;
				K.Laden = R.Laden;
				K.Gegen = R.Gegen;
				K.FP = R.FP;
				K.StandardWelle = R.AbWelle;
				FString(R.Braucht).ParseIntoArray(K.Braucht, TEXT(","), true);
				K.Andere = R.Andere;
				K.Pfad = R.Pfad;
				Liste.Add(K);
			}
		}
		return Liste;
	}

	const FTDForschungKnoten* Finde(const FString& Key)
	{
		return Alle().FindByPredicate([&Key](const FTDForschungKnoten& K) { return K.Key == Key; });
	}

	static bool Erforscht(const UObject* WorldContext, const FString& Pfad)
	{
		// Klassen einmal laden und behalten (die Schematics sind ohnehin registriert)
		static TMap<FString, TWeakObjectPtr<UClass>> Klassen;
		TWeakObjectPtr<UClass>& Klasse = Klassen.FindOrAdd(Pfad);
		if (!Klasse.IsValid())
		{
			Klasse = LoadClass<UFGSchematic>(nullptr, *Pfad);
		}
		UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		AFGSchematicManager* Schemata = World ? AFGSchematicManager::Get(World) : nullptr;
		return Schemata && Klasse.IsValid() && Schemata->IsSchematicPurchased(Klasse.Get());
	}

	bool Hat(const UObject* WorldContext, const TCHAR* Key)
	{
		const FTDForschungKnoten* K = Finde(Key);
		return K && Erforscht(WorldContext, K->Pfad);
	}

	int32 AbWelle(const FTDForschungKnoten& K)
	{
		// 0.74 (Selbsttest: Warnung "Forschung.Kettenblitz.AbWelle fehlt"): eigene Welle nur, wenn der Knoten einen Schluessel hat,
		// sonst erbt er sie von Eltern und Voraussetzungen (wie eff_welle im Forschungsskript)
		const FString Schluessel = FString::Printf(TEXT("Forschung.%s.AbWelle"), *K.Key);
		int32 W = TDBalance::Hat(Schluessel) ? TDBalance::Ganz(Schluessel, 0) : 0;
		for (const FString& V : K.Braucht)
		{
			if (const FTDForschungKnoten* E = Finde(V))
			{
				W = FMath::Max(W, AbWelle(*E));
			}
		}
		return W;
	}

	FString GewaehlteAndere(const UObject* WorldContext, const FTDForschungKnoten& K)
	{
		// 0.73: Gabelung mit mehreren Seiten (Doktrin), Andere = Schluessel mit Komma
		TArray<FString> Seiten;
		K.Andere.ParseIntoArray(Seiten, TEXT(","), true);
		for (const FString& A : Seiten)
		{
			if (Hat(WorldContext, *A))
			{
				return A;
			}
		}
		return FString();
	}

	bool AufKartenGesperrt(const FString& Key)
	{
		// Konzept-Karten-Forschung Abschnitt 1 (Marius 03.12., F1): Mauern und Stuetzbauten ergeben auf Karten keinen Sinn
		static const TSet<FString> Liste = { TEXT("MauerMk2"), TEXT("Stachelmauer"), TEXT("Tor"), TEXT("Lockfeuer"), TEXT("Funkmast"),
			TEXT("Schildgenerator"), TEXT("Stoerfeld"), TEXT("Reparaturdrohnen"), TEXT("Kampfdrohnen"), TEXT("Elektrozaun"), TEXT("Oelschlick") };
		return Liste.Contains(Key);
	}

	bool NurAufKarten(const FString& Key)
	{
		// Konzept-Karten-Forschung Abschnitt 2 (F2): Ersatzknoten
		static const TSet<FString> Liste = { TEXT("Leitsender"), TEXT("Turmtakt1"), TEXT("Turmtakt2"), TEXT("Serienfertigung") };
		return Liste.Contains(Key);
	}

	FString ModusSperre(const UObject* WorldContext, const FString& Key)
	{
		const bool bKarte = UTDKernplatz::IstKarten(WorldContext);
		if (bKarte && AufKartenGesperrt(Key))
		{
			return TDT(TEXT("auf Karten gesperrt"), TEXT("locked on maps"));
		}
		if (!bKarte && NurAufKarten(Key))
		{
			return TDT(TEXT("nur auf Karten"), TEXT("maps only"));
		}
		return FString();
	}

	bool KartenKnotenAktiv(const UObject* WorldContext, const TCHAR* Key)
	{
		// Tuerme fragen das in Reichweite und Takt viele Male je Sekunde ab - je Welt und Knoten eine Sekunde zwischenspeichern
		// (nur auf dem Spiel-Thread; Forschung und Spielmodus aendern sich selten, eine Sekunde Verzug faellt nicht auf)
		UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		if (!World || !IsInGameThread())
		{
			return World && UTDKernplatz::IstKarten(WorldContext) && Hat(WorldContext, Key);
		}
		struct FEintrag
		{
			TWeakObjectPtr<UWorld> Welt;
			double Zeit = -1.0;
			bool bWert = false;
		};
		static TMap<FString, FEintrag> Speicher;
		FEintrag& E = Speicher.FindOrAdd(Key);
		const double Jetzt = World->GetRealTimeSeconds();
		if (E.Welt.Get() != World || E.Zeit < 0.0 || Jetzt < E.Zeit || Jetzt - E.Zeit > 1.0)
		{
			E.Welt = World;
			E.Zeit = Jetzt;
			E.bWert = UTDKernplatz::IstKarten(WorldContext) && Hat(WorldContext, Key);
		}
		return E.bWert;
	}

	ETDForschungZustand Zustand(const UObject* WorldContext, const FTDForschungKnoten& K)
	{
		if (Erforscht(WorldContext, K.Pfad))
		{
			return ETDForschungZustand::Erforscht;
		}
		if (!ModusSperre(WorldContext, K.Key).IsEmpty())
		{
			return ETDForschungZustand::ModusGesperrt;
		}
		// A6 Entscheidung 8: im Freien Spiel mit Abwehr kostet die Gegenseite doppelt, statt gesperrt zu sein
		if (!GewaehlteAndere(WorldContext, K).IsEmpty() && !UTDKernplatz::IstAbwehr(WorldContext))
		{
			return ETDForschungZustand::Ausgeschlossen;
		}
		for (const FString& V : K.Braucht)
		{
			if (!Hat(WorldContext, *V))
			{
				return ETDForschungZustand::Gesperrt;
			}
		}
		// 23.11. (Gegencheck 0.13 F2): im Freien Spiel mit Abwehr gibt es keine Freigabe "ab Welle" (wie UTDWellenAbhaengigkeit)
		if (UTDKernplatz::IstAbwehr(WorldContext))
		{
			return ETDForschungZustand::Moeglich;
		}
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const UTDWaveSubsystem* Waves = World ? World->GetSubsystem<UTDWaveSubsystem>() : nullptr;
		const int32 Naechste = Waves ? Waves->GetFreigabeWelle() : 1;
		return AbWelle(K) > Naechste ? ETDForschungZustand::ZuFrueh : ETDForschungZustand::Moeglich;
	}

	/** 0.85 (L1): Knoten- und Baumname in der Spielsprache. Die Knotentabelle ist deutsch (Schluessel, Vergleiche);
	 *  englisch kommen die Baumnamen von hier, die Knotennamen aus der Asset-Uebersetzung (TDSprache::Nachschlagen) */
	FString Anzeige(const FString& De)
	{
		if (!TDSprache::Englisch())
		{
			return TDSprache::SpielNamen(De);   // 30.11.: Gebaeudenamen wie im deutschen Spiel
		}
		if (De == TEXT("Industrie")) return TEXT("Industry");
		if (De == TEXT("Energie")) return TEXT("Power");
		if (De == TEXT("Ballistik")) return TEXT("Ballistics");
		if (De == TEXT("Elementar")) return TEXT("Elemental");
		if (De == TEXT("Festung")) return TEXT("Fortress");
		const TCHAR* En = TDSprache::Nachschlagen(De);
		return En ? FString(En) : De;
	}

	static FString NameVon(const FString& Key, const FString& EigenerBaum)
	{
		const FTDForschungKnoten* V = Finde(Key);
		if (!V)
		{
			return Key;
		}
		return V->Baum == EigenerBaum ? Anzeige(V->Name) : FString::Printf(TEXT("%s (%s)"), *Anzeige(V->Name), *Anzeige(V->BaumName));
	}

	FString StatusTitel(const UObject* WorldContext, const FTDForschungKnoten& K, FString& OutText)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const UTDWaveSubsystem* Waves = World ? World->GetSubsystem<UTDWaveSubsystem>() : nullptr;
		const int32 Naechste = Waves ? Waves->GetFreigabeWelle() : 1;
		switch (Zustand(WorldContext, K))
		{
		case ETDForschungZustand::Erforscht:
			OutText = TDT(TEXT("Dieser Knoten ist erforscht."), TEXT("This node is researched."));
			return TDT(TEXT("Erforscht"), TEXT("Researched"));
		case ETDForschungZustand::Ausgeschlossen:
			OutText = TDF(TEXT("Abzweigung: In diesem Einsatz ist schon %s erforscht. Nur eine Seite ist möglich."),
				TEXT("Branch: %s is already researched in this operation. Only one side is possible."), *NameVon(GewaehlteAndere(WorldContext, K), K.Baum));
			return TDF(TEXT("Ausgeschlossen: %s gewählt"), TEXT("Excluded: %s chosen"), *NameVon(GewaehlteAndere(WorldContext, K), K.Baum));
		case ETDForschungZustand::Gesperrt:
		{
			TArray<FString> Fehlt;
			for (const FString& V : K.Braucht)
			{
				if (!Hat(WorldContext, *V))
				{
					Fehlt.Add(NameVon(V, K.Baum));
				}
			}
			OutText = TDF(TEXT("Zuerst im MAM erforschen: %s."), TEXT("Research in the MAM first: %s."), *FString::Join(Fehlt, TEXT(", ")));
			return TDF(TEXT("Gesperrt: zuerst %s"), TEXT("Locked: first %s"), Fehlt.Num() ? *Fehlt[0] : *TDT(TEXT("Voraussetzung"), TEXT("prerequisite")));
		}
		case ETDForschungZustand::ModusGesperrt:
			OutText = UTDKernplatz::IstKarten(WorldContext)
				? TDT(TEXT("Auf Karten gibt es keine Mauern und vorerst keine Stützbauten: Die Karte gibt den Weg vor, gebaut werden Türme auf Turmplätzen. Dieser Knoten ist hier nicht erforschbar."),
					TEXT("Maps have no walls and, for now, no support buildings: the map sets the path, you build turrets on turret spots. This node cannot be researched here."))
				: TDT(TEXT("Ersatzknoten für den Karten-Modus. In diesem Spielmodus nicht erforschbar."),
					TEXT("Replacement node for Map mode. Not researchable in this game mode."));
			return TDF(TEXT("Gesperrt: %s"), TEXT("Locked: %s"), *ModusSperre(WorldContext, K.Key));
		case ETDForschungZustand::ZuFrueh:
		{
			const int32 Ab = AbWelle(K);
			const int32 Noch = FMath::Max(1, Ab - Naechste);
			OutText = TDF(TEXT("Freigabe ab Welle %d. Nächste Welle: %d, also noch %d %s."), TEXT("Unlocks from wave %d. Next wave: %d, so %d more %s."), Ab, Naechste, Noch,
				Noch == 1 ? *TDT(TEXT("Welle"), TEXT("wave")) : *TDT(TEXT("Wellen"), TEXT("waves")));
			return TDF(TEXT("Gesperrt: ab Welle %d"), TEXT("Locked: from wave %d"), Ab);
		}
		default:
			// 23.11. (Gegencheck 0.13 F2): im Freien Spiel mit Abwehr kostet die Forschung Coupons, die Gegenseite einer Gabel doppelt
			if (UTDKernplatz::IstAbwehr(WorldContext))
			{
				const bool bGegenseite = !GewaehlteAndere(WorldContext, K).IsEmpty();
				const int32 Coupons = FMath::RoundToInt(K.FP * FMath::Max(1, TDBalance::Ganz(TEXT("Abwehr.CouponsJeFestplatte"), 10))
					* (bGegenseite ? FMath::Max(1.f, TDBalance::Wert(TEXT("Abwehr.GabelFaktor"), 2.f)) : 1.f));
				OutText = bGegenseite
					? TDF(TEXT("Gegenseite einer Gabelung (%s gewählt): im Freien Spiel erlaubt, zum doppelten Preis. Kosten: %d Coupons."),
						TEXT("Other side of a branch (%s chosen): allowed in Free play, at double price. Cost: %d Coupons."), *NameVon(GewaehlteAndere(WorldContext, K), K.Baum), Coupons)
					: TDF(TEXT("Alle Voraussetzungen erfüllt. Kosten: %d Coupons."), TEXT("All prerequisites met. Cost: %d Coupons."), Coupons);
				return bGegenseite ? TDT(TEXT("Erforschbar: doppelter Preis"), TEXT("Researchable: double price")) : TDT(TEXT("Jetzt erforschbar"), TEXT("Researchable now"));
			}
			OutText = TDF(TEXT("Alle Voraussetzungen erfüllt. Kosten: %d Festplatten."), TEXT("All prerequisites met. Cost: %d Hard Drives."), K.FP);
			return TDT(TEXT("Jetzt erforschbar"), TEXT("Researchable now"));
		}
	}

	FString Basisname(const UClass* Schematic)
	{
		if (!Schematic)
		{
			return FString();
		}
		const FString Pfad = Schematic->GetPathName();
		for (const FTDForschungKnoten& K : Alle())
		{
			if (K.Pfad == Pfad)
			{
				return Anzeige(K.Name);
			}
		}
		return UFGSchematic::GetSchematicDisplayName(TSubclassOf<UFGSchematic>(const_cast<UClass*>(Schematic))).ToString();
	}

	/** 0.9.6: besseres Symbol je Knoten (Beschreibungsklasse, deren grosses Icon genommen wird); leer = Symbol aus create_research.py */
	static UTexture2D* BesseresSymbol(const FString& Key)
	{
		static const TMap<FString, FString> Desc = [] {
			const FString F = TEXT("/Game/FactoryGame/Buildable/Factory/");
			const FString T = TEXT("/FicsitTD/Buildings/");
			auto Spiel = [&F](const TCHAR* N) { return FString::Printf(TEXT("%s%s/Desc_%s.Desc_%s_C"), *F, N, N, N); };
			auto Turm = [&T](const TCHAR* Ordner, const TCHAR* N) { return FString::Printf(TEXT("%s%s/Desc_TD_%s.Desc_TD_%s_C"), *T, Ordner, N, N); };
			TMap<FString, FString> M;
			// Industrie: Maschinen und Baender
			M.Add(TEXT("Kohlekraft"), Spiel(TEXT("GeneratorCoal")));
			M.Add(TEXT("Assembler"), Spiel(TEXT("AssemblerMk1")));
			M.Add(TEXT("Giesserei"), Spiel(TEXT("SmelterMk1")));
			M.Add(TEXT("Raffinerie"), Spiel(TEXT("OilRefinery")));
			M.Add(TEXT("Treibstoffkraft"), Spiel(TEXT("GeneratorFuel")));
			M.Add(TEXT("Schwerindustrie"), Spiel(TEXT("ManufacturerMk1")));
			M.Add(TEXT("Mischtechnik"), Spiel(TEXT("Blender")));
			M.Add(TEXT("BandMk2"), Spiel(TEXT("ConveyorBeltMk2")));
			M.Add(TEXT("BandMk3"), Spiel(TEXT("ConveyorBeltMk3")));
			// neue Tuerme und Bauten: das Gebaeude selbst
			M.Add(TEXT("Gewehrturm"), Turm(TEXT("GunTurret"), TEXT("GunTurret")));
			M.Add(TEXT("NobeliskWerfer"), Turm(TEXT("NobeliskLauncher"), TEXT("NobeliskLauncher")));
			M.Add(TEXT("Himmelsturm"), Turm(TEXT("FlakTurret"), TEXT("FlakTurret")));
			M.Add(TEXT("Singularitaet"), Turm(TEXT("SingularityLauncher"), TEXT("SingularityLauncher")));
			M.Add(TEXT("Teslaspule"), Turm(TEXT("TeslaCoil"), TEXT("TeslaCoil")));
			M.Add(TEXT("Flammenwerfer"), Turm(TEXT("FlameTurret"), TEXT("FlameTurret")));
			M.Add(TEXT("Oelschlick"), Turm(TEXT("SlickPlate"), TEXT("SlickPlate")));
			M.Add(TEXT("Elektrozaun"), Turm(TEXT("ConductorWall"), TEXT("ConductorWall")));
			M.Add(TEXT("Reparaturdrohnen"), Turm(TEXT("DronePort"), TEXT("DronePort")));
			M.Add(TEXT("Kampfdrohnen"), Turm(TEXT("DronePort"), TEXT("DronePort")));
			M.Add(TEXT("Tor"), Turm(TEXT("Gate"), TEXT("Gate")));
			M.Add(TEXT("Lockfeuer"), Turm(TEXT("LureBeacon"), TEXT("LureBeacon")));
			M.Add(TEXT("Funkmast"), Turm(TEXT("RadioMast"), TEXT("RadioMast")));
			M.Add(TEXT("Schildgenerator"), Turm(TEXT("ShieldGenerator"), TEXT("ShieldGenerator")));
			M.Add(TEXT("Stoerfeld"), Turm(TEXT("FieldProjector"), TEXT("FieldProjector")));
			M.Add(TEXT("MauerMk2"), Turm(TEXT("DefenseWall"), TEXT("DefenseWall")));
			M.Add(TEXT("Stachelmauer"), Turm(TEXT("DefenseWall"), TEXT("DefenseWall")));
			// Kern-Faehigkeiten: der Kern
			for (const TCHAR* K : { TEXT("KernPanzer"), TEXT("KernNotrep"), TEXT("KernSchild"), TEXT("KernGeschuetz") })
			{
				M.Add(K, Turm(TEXT("DefenseCore"), TEXT("DefenseCore")));
			}
			// Doktrinen: der Turm der Linie
			M.Add(TEXT("DoktrinBolzen"), Turm(TEXT("BoltTurret"), TEXT("BoltTurret")));
			M.Add(TEXT("DoktrinGewehr"), Turm(TEXT("GunTurret"), TEXT("GunTurret")));
			M.Add(TEXT("DoktrinNobelisk"), Turm(TEXT("NobeliskLauncher"), TEXT("NobeliskLauncher")));
			M.Add(TEXT("DoktrinTesla"), Turm(TEXT("TeslaCoil"), TEXT("TeslaCoil")));
			M.Add(TEXT("DoktrinFlamme"), Turm(TEXT("FlameTurret"), TEXT("FlameTurret")));
			// Tesla-Faehigkeiten: Sprung = Spule, Ueberlast = Energie-Splitter, Puffer = Batterie
			M.Add(TEXT("Kettenblitz"), Turm(TEXT("TeslaCoil"), TEXT("TeslaCoil")));
			M.Add(TEXT("Ueberlast"), TEXT("/Game/FactoryGame/Resource/Environment/Crystal/Desc_CrystalShard.Desc_CrystalShard_C"));
			M.Add(TEXT("Akkubank"), TEXT("/Game/FactoryGame/Resource/Parts/Battery/Desc_Battery.Desc_Battery_C"));
			M.Add(TEXT("Munitionspuffer"), Spiel(TEXT("StorageContainerMk1")));
			// 06.12. (K7): Ersatzknoten der Karten
			M.Add(TEXT("Leitsender"), Turm(TEXT("RadioMast"), TEXT("RadioMast")));
			M.Add(TEXT("Serienfertigung"), Turm(TEXT("BoltTurret"), TEXT("BoltTurret")));
			M.Add(TEXT("Turmtakt1"), TEXT("/Game/FactoryGame/Resource/Parts/Battery/Desc_Battery.Desc_Battery_C"));
			M.Add(TEXT("Turmtakt2"), TEXT("/Game/FactoryGame/Resource/Parts/Battery/Desc_Battery.Desc_Battery_C"));
			return M;
		}();
		const FString* Pfad = Desc.Find(Key);
		UClass* Klasse = Pfad ? LoadClass<UFGItemDescriptor>(nullptr, **Pfad) : nullptr;
		return Klasse ? UFGItemDescriptor::GetBigIcon(TSubclassOf<UFGItemDescriptor>(Klasse)) : nullptr;
	}

	void AktualisiereMamKarten(const UObject* WorldContext)
	{
		static FTextProperty* NameProp = FindFProperty<FTextProperty>(UFGSchematic::StaticClass(), TEXT("mDisplayName"));
		static TMap<FString, FString> Zuletzt;
		static bool bGemeldet = false;
		if (!NameProp)
		{
			return;
		}
		int32 Knoten = 0;
		for (const FTDForschungKnoten& K : Alle())
		{
			UClass* Klasse = LoadClass<UFGSchematic>(nullptr, *K.Pfad);
			UObject* CDO = Klasse ? Klasse->GetDefaultObject() : nullptr;
			if (!CDO)
			{
				continue;
			}
			++Knoten;
			const FString Name = Anzeige(K.Name);
			FString Titel = Name;
			switch (Zustand(WorldContext, K))
			{
			case ETDForschungZustand::ZuFrueh:
				Titel = TDF(TEXT("%s (ab Welle %d)"), TEXT("%s (from wave %d)"), *Name, AbWelle(K));
				break;
			case ETDForschungZustand::ModusGesperrt:
				Titel = FString::Printf(TEXT("%s (%s)"), *Name, *ModusSperre(WorldContext, K.Key));
				break;
			case ETDForschungZustand::Gesperrt:
				for (const FString& V : K.Braucht)
				{
					if (!Hat(WorldContext, *V))
					{
						Titel = TDF(TEXT("%s (zuerst %s)"), TEXT("%s (first %s)"), *Name, *NameVon(V, K.Baum));
						break;
					}
				}
				break;
			case ETDForschungZustand::Ausgeschlossen:
				Titel = TDF(TEXT("%s (ausgeschlossen: %s gewählt)"), TEXT("%s (excluded: %s chosen)"), *Name, *NameVon(GewaehlteAndere(WorldContext, K), K.Baum));
				break;
			// 0.78.3 (Marius 05.11.: "immer noch nicht transparent, was kann ich schon und was nicht"): jeder Zustand steht im Titel,
			// auch erforscht und jetzt erforschbar (vorher nur der blanke Name)
			case ETDForschungZustand::Erforscht:
				Titel = TDF(TEXT("%s (erforscht)"), TEXT("%s (researched)"), *Name);
				break;
			case ETDForschungZustand::Moeglich:
				Titel = TDF(TEXT("%s (jetzt erforschbar)"), TEXT("%s (researchable now)"), *Name);
				break;
			default:
				break;
			}
			// 0.9.6 (Marius 12.11.: "bei alternativen Knoten nicht sichtbar, dass der andere nicht mehr erforscht werden kann"):
			// der ausgeschlossene Knoten zeigt im Baum ein rotes X (Spielsymbol TXUI_MIcon_Stop_X) statt seines Bildes
			{
				static FStructProperty* IconProp = FindFProperty<FStructProperty>(UFGSchematic::StaticClass(), TEXT("mSchematicIcon"));
				static TMap<FString, FSlateBrush> Original;
				static UTexture2D* Kreuz = LoadObject<UTexture2D>(nullptr, TEXT("/Game/FactoryGame/Interface/UI/Assets/MonochromeIcons/TXUI_MIcon_Stop_X.TXUI_MIcon_Stop_X"));
				if (IconProp && Kreuz)
				{
					FSlateBrush* Icon = IconProp->ContainerPtrToValuePtr<FSlateBrush>(CDO);
					if (!Original.Contains(K.Key))
					{
						// 0.9.6 (Marius 12.11.: "komische Symbole fuer das, was sie sagen"): Knoten mit neuem Gebaeude zeigen das
						// Gebaeude, Faehigkeiten ein passenderes Teil (vorher oft Draht, Kupferblech, Kabel)
						FSlateBrush Besser = *Icon;
						if (UTexture2D* Symbol = BesseresSymbol(K.Key))
						{
							Besser.SetResourceObject(Symbol);
							*Icon = Besser;
						}
						Original.Add(K.Key, Besser);
					}
					// 06.12. (K7): auch im Spielmodus gesperrte Knoten (auf Karten gesperrt, nur auf Karten) zeigen das X
					const ETDForschungZustand Z = Zustand(WorldContext, K);
					if (Z == ETDForschungZustand::Ausgeschlossen || Z == ETDForschungZustand::ModusGesperrt)
					{
						if (Icon->GetResourceObject() != Kreuz)
						{
							FSlateBrush Gesperrt = Original[K.Key];
							Gesperrt.SetResourceObject(Kreuz);
							Gesperrt.TintColor = FSlateColor(FLinearColor(0.83f, 0.10f, 0.06f));
							*Icon = Gesperrt;
						}
					}
					else if (Icon->GetResourceObject() == Kreuz)
					{
						*Icon = Original[K.Key];
					}
				}
			}
			FString& Alt = Zuletzt.FindOrAdd(K.Key);
			if (Alt == Titel)
			{
				continue;
			}
			Alt = Titel;
			NameProp->SetPropertyValue_InContainer(CDO, FText::FromString(Titel));
		}
		if (!bGemeldet)
		{
			bGemeldet = true;
			UE_LOG(LogFicsitTD, Log, TEXT("MAM-Statustitel: %d von %d Knoten"), Knoten, Alle().Num());
		}
	}
}
