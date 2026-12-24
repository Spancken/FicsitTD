#include "TDEinsatz.h"
#include "TDNetz.h"
#include "TDSpielZugriff.h"
#include "FGGameState.h"
#include "TDSpielstand.h"
#include "TDKernplatz.h"
#include "TDKartenPlaetze.h"
#include "TDKarten.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonReader.h"
#include "Dom/JsonObject.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Hologram/FGBlueprintHologram.h"
#include "TDGate.h"
#include "TDDimensionalDepot.h"
#include "TDWellenStatistik.h"
#include "TDForschung.h"
#include "TDPionier.h"
#include "TDProfil.h"
#include "TDDienstakte.h"
#include "TDZustand.h"
#include "Misc/ScopeExit.h"
#include "TDLaufProtokoll.h"
#include "FicsitTDModule.h"
#include "TDBalance.h"
#include "TDSprache.h"
#include "TDChat.h"
#include "TDShop.h"
#include "TDAda.h"
#include "UObject/TextProperty.h"
#include "TDBarrier.h"
#include "TDDamageable.h"
#include "TDDefenseCore.h"
#include "TDDefenseWall.h"
#include "TDTestWall.h"
#include "TDTurretBase.h"
#include "TDWaveSubsystem.h"
#include "Buildables/FGBuildable.h"
#include "Buildables/FGBuildableGenerator.h"
#include "Buildables/FGBuildableManufacturer.h"
#include "Buildables/FGBuildablePipeReservoir.h"
#include "Buildables/FGBuildableResourceExtractor.h"
#include "Buildables/FGBuildableResourceExtractorBase.h"
#include "Resources/FGExtractableResourceInterface.h"
#include "FGFactoryConnectionComponent.h"
#include "Buildables/FGBuildableStorage.h"
#include "Buildables/FGBuildableConveyorBase.h"
#include "Buildables/FGBuildableConveyorAttachment.h"
#include "Buildables/FGBuildablePoleBase.h"
#include "Buildables/FGBuildablePowerPole.h"
#include "Buildables/FGBuildableWire.h"
#include "Buildables/FGBuildablePipeline.h"
#include "Buildables/FGBuildablePipelineJunction.h"
#include "Buildables/FGBuildablePipelineAttachment.h"
#include "Buildables/FGBuildablePipelinePump.h"
#include "FGPowerInfoComponent.h"
#include "UObject/UObjectIterator.h"
#include "Buildables/FGBuildableTradingPost.h"
#include "Buildables/FGBuildableMAM.h"
#include "Buildables/FGBuildableResourceSinkShop.h"
#include "Buildables/FGBuildableFoundation.h"
#include "Buildables/FGBuildableWall.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "FGCharacterPlayer.h"
#include "FGInventoryComponent.h"
#include "FGInventoryComponentEquipment.h"
#include "Equipment/FGEquipment.h"
#include "Hologram/FGHologram.h"
#include "Resources/FGItemDescriptor.h"
#include "Resources/FGBuildingDescriptor.h"
#include "Resources/FGResourceDescriptor.h"
#include "FGUnlockSubsystem.h"
#include "Unlocks/FGUnlockScannableResource.h"
#include "FGBuildableSubsystem.h"
#include "TDKernTerminal.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "FGSaveSystem.h"
#include "FGChatManager.h"
#include "FGRecipe.h"
#include "FGRecipeManager.h"
#include "Buildables/FGBuildablePowerStorage.h"
#include "FGResearchManager.h"
#include "FGResearchTree.h"
#include "FGSchematicManager.h"
#include "FGPlayerState.h"
#include "ShoppingList/FGShoppingListComponent.h"
#include "ShoppingList/FGShoppingListObject.h"

/** Startkontingent Stufe 1 (Einsatz-Konzept Abschnitt 3): genau die erste Kette Erz -> Barren -> Rohbolzen -> Bolzenturm */
static const TPair<const TCHAR*, int32> StartKontingent[] = {
	{ TEXT("Abwehrkern"), 1 },
	{ TEXT("Miner"), 1 },
	{ TEXT("Schmelzofen"), 1 },
	{ TEXT("Konstruktor"), 1 },
	{ TEXT("Biomassegenerator"), 1 },
	{ TEXT("Lager"), 0 },        // Marius 02.11.: Lager, Splitter, Verbinder nicht im Start, nur im Laden
	{ TEXT("Bolzenturm"), 1 },
	{ TEXT("Mauer"), 5 },
	{ TEXT("MAM"), 1 },          // Basis: HUB und MAM setzt der Spieler am Start selbst (kostenlos)
	{ TEXT("Splitter"), 0 },
	{ TEXT("Verbinder"), 0 },
	// 0.12 E4 (Marius 21.11.: Kontingent 1): das Rezept kommt erst nach Welle 2 (FreigabeShop)
	{ TEXT("AWESOME-Shop"), 1 },
};

/** Startressourcen zusaetzlich zum Baumaterial des Startkontingents (das wird aus den Rezepten berechnet, Marius 02.11.):
 *  nur Brennstoff fuer HUB-Brenner und Biomassegenerator */
static const TPair<const TCHAR*, int32> StartRessourcen[] = {
	{ TEXT("/Game/FactoryGame/Resource/Parts/GenericBiomass/Desc_Leaves.Desc_Leaves_C"), 200 },
	{ TEXT("/Game/FactoryGame/Resource/Parts/GenericBiomass/Desc_Wood.Desc_Wood_C"), 100 },
	{ TEXT("/Game/FactoryGame/Resource/Parts/GenericBiomass/Desc_GenericBiomass.Desc_GenericBiomass_C"), 300 },   // Test 0.27: Strom fuer HUB-Brenner (~30 min)
	// 18.11. (B23, Handspiel Marius: "wirkt am Anfang sehr langsam"): Klingenlaeufer von Anfang an; im Laden bleiben sie als Ersatz
	{ TEXT("/Game/FactoryGame/Resource/Equipment/JumpingStilts/BP_EquipmentDescriptorJumpingStilts.BP_EquipmentDescriptorJumpingStilts_C"), 1 },
};

/** Laden (Einsatz-Konzept Abschnitt 4): Preis = Grundpreis x (1 + Aufschlag x bisher gekauft); Paket = Gebaeude je Kauf;
 *  kaufbar erst, wenn das Bau-Rezept verfuegbar ist (Start oder MAM) */
struct FTDLadenEintrag
{
	const TCHAR* Key;
	int32 Grundpreis;
	float Aufschlag;
	int32 Paket;
	const TCHAR* Rezept;
};
static const FTDLadenEintrag LadenListe[] = {
	{ TEXT("Miner"), 6, 0.5f, 1, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_MinerMk1.Recipe_MinerMk1_C") },
	{ TEXT("Schmelzofen"), 4, 0.3f, 1, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_SmelterBasicMk1.Recipe_SmelterBasicMk1_C") },
	{ TEXT("Konstruktor"), 4, 0.3f, 1, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_ConstructorMk1.Recipe_ConstructorMk1_C") },
	{ TEXT("Assembler"), 8, 0.4f, 1, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_AssemblerMk1.Recipe_AssemblerMk1_C") },
	{ TEXT("Giesserei"), 8, 0.4f, 1, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_SmelterMk1.Recipe_SmelterMk1_C") },   // Rezept der Giesserei heisst so
	{ TEXT("Biomassegenerator"), 6, 0.4f, 1, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_GeneratorBiomass_Automated.Recipe_GeneratorBiomass_Automated_C") },
	{ TEXT("Kohlekraftwerk"), 14, 0.6f, 1, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_GeneratorCoal.Recipe_GeneratorCoal_C") },
	{ TEXT("Wasserpumpe"), 4, 0.3f, 1, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_WaterPump.Recipe_WaterPump_C") },
	// 17.11. (P11, Marius: Akku ins Laden-Sortiment): Stromspeicher gegen Lastspitzen, mit der Forschung Kohlekraft
	{ TEXT("Akku"), 10, 0.4f, 1, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_PowerStorageMk1.Recipe_PowerStorageMk1_C") },
	{ TEXT("Lager"), 4, 0.5f, 1, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_StorageContainerMk1.Recipe_StorageContainerMk1_C") },
	{ TEXT("Bolzenturm"), 5, 0.3f, 1, TEXT("/FicsitTD/Buildings/BoltTurret/Recipe_TD_BoltTurret.Recipe_TD_BoltTurret_C") },
	{ TEXT("Gewehrturm"), 8, 0.3f, 1, TEXT("/FicsitTD/Buildings/GunTurret/Recipe_TD_GunTurret.Recipe_TD_GunTurret_C") },
	{ TEXT("Teslaspule"), 10, 0.4f, 1, TEXT("/FicsitTD/Buildings/TeslaCoil/Recipe_TD_TeslaCoil.Recipe_TD_TeslaCoil_C") },
	{ TEXT("Mauer"), 3, 0.2f, 5, TEXT("/FicsitTD/Buildings/DefenseWall/Recipe_TD_DefenseWall.Recipe_TD_DefenseWall_C") },
	{ TEXT("Panzersperre"), 3, 0.2f, 5, TEXT("/FicsitTD/Buildings/Barrier/Recipe_TD_Barrier.Recipe_TD_Barrier_C") },
	// 0.9.3: Reparaturstation durch den Drohnenplatz ersetzt (Marius 09.11.2026)
	{ TEXT("Drohnenplatz"), 14, 0.5f, 1, TEXT("/FicsitTD/Buildings/DronePort/Recipe_TD_DronePort.Recipe_TD_DronePort_C") },
	// 0.81 passive Bauten P1 (Konzept-Rohstoffe-Tuerme-Bauten-2026-11-07): Tor ab Mauern Mk2, Lockfeuer, Oelschlick-Feld ab Raffinerie
	{ TEXT("Tor"), 4, 0.3f, 1, TEXT("/FicsitTD/Buildings/Gate/Recipe_TD_Gate.Recipe_TD_Gate_C") },
	{ TEXT("Lockfeuer"), 4, 0.4f, 1, TEXT("/FicsitTD/Buildings/LureBeacon/Recipe_TD_LureBeacon.Recipe_TD_LureBeacon_C") },
	{ TEXT("Oelschlick"), 4, 0.3f, 1, TEXT("/FicsitTD/Buildings/SlickPlate/Recipe_TD_SlickPlate.Recipe_TD_SlickPlate_C") },
	// 0.83 Bauten P2/P3 (Konzept-Rohstoffe-Tuerme-Bauten-2026-11-07)
	{ TEXT("Elektrozaun"), 5, 0.3f, 1, TEXT("/FicsitTD/Buildings/ConductorWall/Recipe_TD_ConductorWall.Recipe_TD_ConductorWall_C") },
	{ TEXT("Funkmast"), 8, 0.5f, 1, TEXT("/FicsitTD/Buildings/RadioMast/Recipe_TD_RadioMast.Recipe_TD_RadioMast_C") },
	{ TEXT("Schildgenerator"), 12, 0.5f, 1, TEXT("/FicsitTD/Buildings/ShieldGenerator/Recipe_TD_ShieldGenerator.Recipe_TD_ShieldGenerator_C") },
	{ TEXT("Himmelsturm"), 10, 0.4f, 1, TEXT("/FicsitTD/Buildings/FlakTurret/Recipe_TD_FlakTurret.Recipe_TD_FlakTurret_C") },
	{ TEXT("Stoerfeld"), 14, 0.5f, 1, TEXT("/FicsitTD/Buildings/FieldProjector/Recipe_TD_FieldProjector.Recipe_TD_FieldProjector_C") },
	{ TEXT("Singularitaet"), 20, 0.6f, 1, TEXT("/FicsitTD/Buildings/SingularityLauncher/Recipe_TD_SingularityLauncher.Recipe_TD_SingularityLauncher_C") },
	// 0.9.3: Dimensionslager gestrichen (Marius 09.11.2026)
	// Wellen-Progression P2: Leiter L4 (Feuer, Chemie, Raffinerie)
	{ TEXT("Flammenturm"), 8, 0.3f, 1, TEXT("/FicsitTD/Buildings/FlameTurret/Recipe_TD_FlameTurret.Recipe_TD_FlameTurret_C") },
	{ TEXT("Nobelisk-Werfer"), 10, 0.3f, 1, TEXT("/FicsitTD/Buildings/NobeliskLauncher/Recipe_TD_NobeliskLauncher.Recipe_TD_NobeliskLauncher_C") },
	{ TEXT("Oelpumpe"), 6, 0.4f, 1, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_OilPump.Recipe_OilPump_C") },
	{ TEXT("Raffinerie"), 8, 0.4f, 1, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_OilRefinery.Recipe_OilRefinery_C") },
	{ TEXT("Treibstoffkraftwerk"), 8, 0.4f, 1, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_GeneratorFuel.Recipe_GeneratorFuel_C") },
	// 23.11. (Marius, Stromzweig): Kernkraft in den Ueberstunden (Baum Energie, Kernkraft ab W51, Plutonium ab W56)
	{ TEXT("Atomkraftwerk"), 40, 0.6f, 1, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_GeneratorNuclear.Recipe_GeneratorNuclear_C") },
	{ TEXT("Teilchenbeschleuniger"), 40, 0.6f, 1, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_HadronCollider.Recipe_HadronCollider_C") },
	// 0.9.1 Endgame-Konzept (Marius 09.11.2026): spaete Maschinen. Ohne sie waren Schild, Himmelsturm, Stoerfeld nicht herstellbar.
	{ TEXT("Fluessigkeitspuffer"), 3, 0.3f, 1, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_PipeStorageTank.Recipe_PipeStorageTank_C") },
	{ TEXT("Fertiger"), 14, 0.5f, 1, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_ManufacturerMk1.Recipe_ManufacturerMk1_C") },
	{ TEXT("Mischer"), 10, 0.5f, 1, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_Blender.Recipe_Blender_C") },
	{ TEXT("Abfueller"), 8, 0.4f, 1, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_Packager.Recipe_Packager_C") },
	{ TEXT("Foerderanlage"), 6, 0.4f, 3, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_FrackingExtractor.Recipe_FrackingExtractor_C") },
	{ TEXT("Splitter"), 2, 0.2f, 2, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_ConveyorAttachmentSplitter.Recipe_ConveyorAttachmentSplitter_C") },
	{ TEXT("Verbinder"), 2, 0.2f, 2, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_ConveyorAttachmentMerger.Recipe_ConveyorAttachmentMerger_C") },
	// Spieler aufbessern (Marius 03.11.2026, 0.56): EP-Ausgaben ohne neue Technik; Rezept = ab wann kaufbar
	{ TEXT("Inventarplätze"), 6, 0.5f, 5, TEXT("/FicsitTD/Buildings/BoltTurret/Recipe_TD_BoltTurret.Recipe_TD_BoltTurret_C") },
	{ TEXT("Handplatz"), 8, 0.5f, 1, TEXT("/FicsitTD/Buildings/BoltTurret/Recipe_TD_BoltTurret.Recipe_TD_BoltTurret_C") },
	{ TEXT("Armierpistole"), 6, 0.f, 1, TEXT("/FicsitTD/Buildings/BoltTurret/Recipe_TD_BoltTurret.Recipe_TD_BoltTurret_C") },
	{ TEXT("Klingenläufer"), 8, 0.f, 1, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_AssemblerMk1.Recipe_AssemblerMk1_C") },
	{ TEXT("Gewehr"), 10, 0.f, 1, TEXT("/FicsitTD/Buildings/GunTurret/Recipe_TD_GunTurret.Recipe_TD_GunTurret_C") },
	// 21.11. (C14, Handspiel Marius 20.11.: Caterium unter einem Felsen, Zuender erst mit dem Nobelisk-Werfer): Zuender und Nobelisken
	// ab der Forschung Caterium, damit verschuettete Vorkommen ohne fremde Turmlinie und Stahl-/Pulverkette frei zu sprengen sind
	{ TEXT("Nobelisken-Zünder"), 12, 0.f, 1, TEXT("/Game/FactoryGame/Recipes/Smelter/Recipe_IngotCaterium.Recipe_IngotCaterium_C") },
	{ TEXT("Nobelisken"), 5, 0.2f, 5, TEXT("/Game/FactoryGame/Recipes/Smelter/Recipe_IngotCaterium.Recipe_IngotCaterium_C") },
	// 0.12 E4 (Marius 14./15.11.: Festplatten im Shop, 40 Coupons, jede weitere 10 teurer): nur im AWESOME-Shop, nicht am Kern
	{ TEXT("Festplatte"), 40, 0.25f, 1, TEXT("/FicsitTD/Buildings/BoltTurret/Recipe_TD_BoltTurret.Recipe_TD_BoltTurret_C") },
	// A6 E7 (Marius 22.11., Bericht-A6-Forschungsbaum 5.6): Senke fuer uebrige Festplatten. Preis 0 (der Shop zeigt mindestens 1 Coupon,
	// den erstattet TDShopNachKauf), Lohn Einsatz.Laden.Festplatte.Rueckgabe Coupons je Stueck. Nur im AWESOME-Shop, nur Einsatz und Endlos.
	{ TEXT("Festplattenabgabe"), 0, 0.f, 1, TEXT("/FicsitTD/Buildings/BoltTurret/Recipe_TD_BoltTurret.Recipe_TD_BoltTurret_C") },
	// 18.11. (Marius: Bewegung spaeter kaufen): Jetpack erst mit Oel (Raffinerie im MAM, der Jetpack fliegt mit Treibstoff), danach das
	// Hover-Pack mit dem Fertiger (spaetes Spiel, braucht Stromleitungen in der Naehe)
	{ TEXT("Jetpack"), 16, 0.f, 1, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_OilRefinery.Recipe_OilRefinery_C") },
	{ TEXT("Hover-Pack"), 24, 0.f, 1, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_ManufacturerMk1.Recipe_ManufacturerMk1_C") },
	// Kern reparieren (Marius 03.11.2026, 0.57): teuer und mit jedem Kauf teurer; Paket = Prozent der Kern-LP
	{ TEXT("Kernreparatur"), 15, 0.5f, 25, TEXT("/FicsitTD/Buildings/DefenseCore/Recipe_TD_DefenseCore.Recipe_TD_DefenseCore_C") },
};

/** Spieler-Posten: Wirkung statt Kontingent. Art 0 = Ausruestung ins Inventar, 1 = Inventarplaetze, 2 = Handplatz, 3 = Kern heilen (Prozent),
 *  4 = Festplatte abgeben (Item aus dem Inventar gegen Coupons).
 *  Max 0 = unbegrenzt */
struct FTDSpielerPosten
{
	const TCHAR* Key;
	int32 Art;
	int32 Max;
	/** Ausruestung (Art 0) bzw. nur Symbol */
	const TCHAR* Item;
	/** 21.11. (C14): Beigabe zum ersten Kauf (Art 0), Menge aus Einsatz.Laden.<Key>.Beigabe */
	const TCHAR* Beigabe = nullptr;
	int32 BeigabeMenge = 0;
};
static const FTDSpielerPosten SpielerPosten[] = {
	{ TEXT("Inventarplätze"), 1, 6, TEXT("/Game/FactoryGame/Buildable/Factory/StorageContainerMk1/Desc_StorageContainerMk1.Desc_StorageContainerMk1_C") },
	{ TEXT("Handplatz"), 2, 3, TEXT("/Game/FactoryGame/Resource/Parts/ModularFrame/Desc_ModularFrame.Desc_ModularFrame_C") },
	{ TEXT("Armierpistole"), 0, 1, TEXT("/Game/FactoryGame/Resource/Equipment/NailGun/Desc_RebarGunProjectile.Desc_RebarGunProjectile_C") },
	{ TEXT("Klingenläufer"), 0, 1, TEXT("/Game/FactoryGame/Resource/Equipment/JumpingStilts/BP_EquipmentDescriptorJumpingStilts.BP_EquipmentDescriptorJumpingStilts_C") },
	{ TEXT("Gewehr"), 0, 1, TEXT("/Game/FactoryGame/Resource/Equipment/Rifle/BP_EquipmentDescriptorRifle.BP_EquipmentDescriptorRifle_C") },
	{ TEXT("Nobelisken-Zünder"), 0, 1, TEXT("/Game/FactoryGame/Resource/Equipment/NobeliskDetonator/BP_EquipmentDescriptorNobeliskDetonator.BP_EquipmentDescriptorNobeliskDetonator_C"),
		TEXT("/Game/FactoryGame/Resource/Parts/NobeliskExplosive/Desc_NobeliskExplosive.Desc_NobeliskExplosive_C"), 10 },
	{ TEXT("Nobelisken"), 0, 0, TEXT("/Game/FactoryGame/Resource/Parts/NobeliskExplosive/Desc_NobeliskExplosive.Desc_NobeliskExplosive_C") },
	{ TEXT("Festplatte"), 0, 0, TEXT("/Game/FactoryGame/Resource/Environment/CrashSites/Desc_HardDrive.Desc_HardDrive_C") },
	{ TEXT("Festplattenabgabe"), 4, 0, TEXT("/Game/FactoryGame/Resource/Environment/CrashSites/Desc_HardDrive.Desc_HardDrive_C") },
	{ TEXT("Jetpack"), 0, 1, TEXT("/Game/FactoryGame/Resource/Equipment/JetPack/BP_EquipmentDescriptorJetPack.BP_EquipmentDescriptorJetPack_C") },
	{ TEXT("Hover-Pack"), 0, 1, TEXT("/Game/FactoryGame/Resource/Equipment/HoverPack/BP_EquipmentDescriptorHoverPack.BP_EquipmentDescriptorHoverPack_C") },
	{ TEXT("Kernreparatur"), 3, 0, TEXT("/Game/FactoryGame/Resource/Parts/IronPlateReinforced/Desc_IronPlateReinforced.Desc_IronPlateReinforced_C") },
};
static const FTDSpielerPosten* SpielerFuer(const FString& Key)
{
	for (const FTDSpielerPosten& P : SpielerPosten)
	{
		if (Key == P.Key)
		{
			return &P;
		}
	}
	return nullptr;
}
static int32 SpielerMax(const FTDSpielerPosten& P)
{
	return TDBalance::Ganz(FString::Printf(TEXT("Einsatz.Laden.%s.Max"), P.Key), P.Max);
}
/** 30.11. (Gegencheck 0.14 L3, Marius: Hoechstzahl "je Spieler"): Ausruestung (Art 0) mit Hoechstzahl */
static bool TDJeSpieler(const FTDSpielerPosten& P)
{
	return P.Art == 0 && SpielerMax(P) > 0;
}

TArray<FString> UTDEinsatzSubsystem::PostenJeSpieler()
{
	TArray<FString> Keys;
	for (const FTDSpielerPosten& P : SpielerPosten)
	{
		if (TDJeSpieler(P))
		{
			Keys.Add(P.Key);
		}
	}
	return Keys;
}

int32 UTDEinsatzSubsystem::GekauftVon(const ATDDefenseCore* Kern, const APlayerController* Spieler, const FString& Key)
{
	if (!Kern)
	{
		return 0;
	}
	const int32 Trupp = Kern->mKontingentGekauft.FindRef(Key);
	const FTDSpielerPosten* SP = SpielerFuer(Key);
	if (!SP || !TDJeSpieler(*SP))
	{
		return Trupp;
	}
	if (TDNetz::IstClient(Kern))
	{
		return Kern->mGekauftMit.FindRef(TEXT("Eigen|") + Key);
	}
	if (Spieler && !Spieler->IsLocalController())
	{
		return Kern->mGekauftMit.FindRef(TDNetz::Kennung(Spieler) + TEXT("|") + Key);
	}
	// Host (oder kein bestimmter Spieler): der Trupp ohne die Mitspieler - so zaehlen Kaeufe aus Staenden vor 0.14 als die des Hosts
	int32 Andere = 0;
	const FString Ende = TEXT("|") + Key;
	for (const TPair<FString, int32>& P : Kern->mGekauftMit)
	{
		if (P.Key.EndsWith(Ende, ESearchCase::CaseSensitive))
		{
			Andere += P.Value;
		}
	}
	return FMath::Max(0, Trupp - Andere);
}

int32 UTDEinsatzSubsystem::GekauftKaeufer(const FString& Key) const
{
	const APlayerController* Spieler = !TDNetz::IstClient(this) && TDNetz::HatAkteur() ? TDNetz::Akteur(this) : nullptr;
	return GekauftVon(mKern.Get(), Spieler, Key);
}

/** ShopSichtbar: ein Posten je Spieler verschwindet aus dem AWESOME-Shop erst, wenn jeder Spieler seine Hoechstzahl hat */
static bool TDAlleHabenMax(const UWorld* World, const ATDDefenseCore* Kern, const FTDSpielerPosten& SP)
{
	if (!World || !TDNetz::DepotModus(World))
	{
		return UTDEinsatzSubsystem::GekauftVon(Kern, nullptr, SP.Key) >= SpielerMax(SP);
	}
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		if (const APlayerController* PC = It->Get())
		{
			if (UTDEinsatzSubsystem::GekauftVon(Kern, PC, SP.Key) < SpielerMax(SP))
			{
				return false;
			}
		}
	}
	return true;
}

static FString TDAnzeige(const FString& Key);
FString UTDEinsatzSubsystem::Anzeige(const FString& Key)
{
	return TDAnzeige(Key);
}

bool UTDEinsatzSubsystem::IstSpielerPosten(const FString& Key)
{
	return SpielerFuer(Key) != nullptr;
}

static const FTDLadenEintrag* LadenFuer(const FString& Key)
{
	for (const FTDLadenEintrag& E : LadenListe)
	{
		if (Key == E.Key)
		{
			return &E;
		}
	}
	return nullptr;
}

/** Laden-Abschnitte Tuerme und Verteidigung (auch fuer K7: Serienfertigung, Karten-Sperre) */
static const TCHAR* TDLadenTuerme[] = { TEXT("Bolzenturm"), TEXT("Gewehrturm"), TEXT("Teslaspule"), TEXT("Himmelsturm"), TEXT("Flammenturm"), TEXT("Nobelisk-Werfer"), TEXT("Singularitaet") };
static const TCHAR* TDLadenAbwehr[] = { TEXT("Mauer"), TEXT("Panzersperre"), TEXT("Tor"), TEXT("Lockfeuer"), TEXT("Oelschlick"), TEXT("Elektrozaun"), TEXT("Funkmast"), TEXT("Schildgenerator"), TEXT("Stoerfeld"), TEXT("Drohnenplatz") };
static bool IstLadenTurm(const FString& Key) { for (const TCHAR* K : TDLadenTuerme) { if (Key == K) return true; } return false; }
static bool IstLadenAbwehr(const FString& Key) { for (const TCHAR* K : TDLadenAbwehr) { if (Key == K) return true; } return false; }
/** 06.12. (K7, Konzept-Karten-Forschung F4): auf Karten gibt es den ganzen Abschnitt Verteidigung nicht (Mauern, Tor, Stuetzbauten) */
static bool LadenAufKartenGesperrt(const UObject* Welt, const FString& Key) { return Welt && IstLadenAbwehr(Key) && UTDKernplatz::IstKarten(Welt); }

/** Ladenwerte aus der Balance-Datei (Einsatz.Laden.<Key>.*); die Tabelle oben ist der Standard */
static float LadenGrundpreis(const UObject* Welt, const FTDLadenEintrag& E)
{
	float Preis = TDBalance::Wert(FString::Printf(TEXT("Einsatz.Laden.%s.Grundpreis"), E.Key), E.Grundpreis);
	// 06.12. (K7, F2 Serienfertigung): auf Karten senkt der Knoten den Grundpreis der Turmkontingente; Aufschlag und Kaufzaehler bleiben
	if (Welt && IstLadenTurm(E.Key) && TDForschung::KartenKnotenAktiv(Welt, TEXT("Serienfertigung")))
	{
		Preis *= FMath::Clamp(1.f - TDBalance::Wert(TEXT("Karte.Serienfertigung.Rabatt"), 0.25f), 0.f, 1.f);
	}
	return Preis;
}
static float LadenAufschlag(const FTDLadenEintrag& E) { return TDBalance::Wert(FString::Printf(TEXT("Einsatz.Laden.%s.Aufschlag"), E.Key), E.Aufschlag); }
static int32 LadenPaket(const FTDLadenEintrag& E) { return FMath::Max(1, TDBalance::Ganz(FString::Printf(TEXT("Einsatz.Laden.%s.Paket"), E.Key), E.Paket)); }
static int32 LadenPreis(const UObject* Welt, const FTDLadenEintrag& E, int32 Bisher) { return FMath::RoundToInt(LadenGrundpreis(Welt, E) * (1.f + LadenAufschlag(E) * Bisher)); }
/** Startkontingent aus der Balance-Datei (Einsatz.Start.<Key>); 06.12. (K7): auf Karten keine Startmauern */
static int32 StartMenge(const UObject* Welt, const TCHAR* Key, int32 Standard)
{
	return LadenAufKartenGesperrt(Welt, Key) ? 0 : TDBalance::Ganz(FString::Printf(TEXT("Einsatz.Start.%s"), Key), Standard);
}
/** 02.12. (Marius): zusaetzliche Inventarplaetze ab Start (Einsatz und Endlos), ersetzt den Laden-Posten "Inventarplätze" */
static int32 StartInventarPlaetze() { return FMath::Max(0, TDBalance::Ganz(TEXT("Einsatz.Inventar.Start"), 30)); }

/** Gebaeude und Rezepte, die Stufe 1 braucht - im neuen Spiel sonst erst ueber den HUB */
static const TCHAR* StartRezepte[] = {
	TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_MinerMk1.Recipe_MinerMk1_C"),
	TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_SmelterBasicMk1.Recipe_SmelterBasicMk1_C"),
	TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_ConstructorMk1.Recipe_ConstructorMk1_C"),
	TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_GeneratorBiomass_Automated.Recipe_GeneratorBiomass_Automated_C"),
	TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_StorageContainerMk1.Recipe_StorageContainerMk1_C"),
	TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_ConveyorBeltMk1.Recipe_ConveyorBeltMk1_C"),
	TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_ConveyorPole.Recipe_ConveyorPole_C"),
	TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_ConveyorAttachmentSplitter.Recipe_ConveyorAttachmentSplitter_C"),
	TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_ConveyorAttachmentMerger.Recipe_ConveyorAttachmentMerger_C"),
	TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_PowerPoleMk1.Recipe_PowerPoleMk1_C"),
	TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_PowerLine.Recipe_PowerLine_C"),
	TEXT("/Game/FactoryGame/Recipes/Smelter/Recipe_IngotIron.Recipe_IngotIron_C"),
	TEXT("/Game/FactoryGame/Recipes/Constructor/Recipe_IronRod.Recipe_IronRod_C"),
	// 22.11. (Handspiel H2): das MAM-Rezept kommt erst nach Welle 2 (FreigabeMam, Einsatz.Mam.AbWelle)
	TEXT("/Game/FactoryGame/Recipes/Constructor/Recipe_Biomass_Leaves.Recipe_Biomass_Leaves_C"),
	TEXT("/Game/FactoryGame/Recipes/Constructor/Recipe_Biomass_Wood.Recipe_Biomass_Wood_C"),
	TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_TradingPost.Recipe_TradingPost_C"),
};
static const TCHAR* KernKlassePfad = TEXT("/FicsitTD/Buildings/DefenseCore/Build_TD_DefenseCore.Build_TD_DefenseCore_C");
static const TCHAR* KernRezeptPfad = TEXT("/FicsitTD/Buildings/DefenseCore/Recipe_TD_DefenseCore.Recipe_TD_DefenseCore_C");

/** Verteidigungsfeld um den Kern, in dem waehrend einer Welle nicht gebaut werden darf (cm) */
static constexpr float EinsatzFeldRadius = 12000.f;

/** 0.85 (L1): Anzeigename eines Kontingent- bzw. Laden-Schluessels. Die Schluessel selbst bleiben deutsch
 *  (Vergleiche, Balance-Datei, Spielstand mKontingentGekauft, Laufprotokoll) - nur die Ausgabe an den Spieler wird uebersetzt. */
static FString TDAnzeige(const FString& Key)
{
	if (!TDSprache::Englisch())
	{
		// 0.9.6 (Gesamtreview 12.11.: Kern-Menue zeigte "Oelschlick", "Giesserei"): Schluessel ohne Umlaute bekommen ihren Spielnamen
		static const TMap<FString, FString> De = {
			{ TEXT("Giesserei"), TEXT("Gießerei") }, { TEXT("Oelschlick"), TEXT("Ölschlick-Feld") }, { TEXT("Stoerfeld"), TEXT("Störfeld") },
			{ TEXT("Singularitaet"), TEXT("Singularitätswerfer") }, { TEXT("Oelpumpe"), TEXT("Ölpumpe") }, { TEXT("Abfueller"), TEXT("Umfüllanlage") },
			{ TEXT("Foerderanlage"), TEXT("Quellenextraktor") }, { TEXT("Fluessigkeitspuffer"), TEXT("Flüssigkeitsspeicher") },
			// 30.11. (Live-Test, Marius: Namen wie im deutschen Spiel, CommunityResources/Docs/de.json)
			{ TEXT("Assembler"), TEXT("Fabrikator") }, { TEXT("Fertiger"), TEXT("Manufaktor") }, { TEXT("Mischer"), TEXT("Mixer") },
			{ TEXT("Kohlekraftwerk"), TEXT("Kohlegenerator") }, { TEXT("Treibstoffkraftwerk"), TEXT("Treibstoffgenerator") },
			{ TEXT("Akku"), TEXT("Energiespeicher") }, { TEXT("Lager"), TEXT("Lagercontainer") }, { TEXT("Verbinder"), TEXT("Förderband-Fusionator") },
			{ TEXT("Flammenturm"), TEXT("Flammenwerfer") }, { TEXT("Splitter"), TEXT("Förderbandsplitter") }, { TEXT("Wasserpumpe"), TEXT("Wasserextraktor") },
			{ TEXT("Festplattenabgabe"), TEXT("Festplatte abgeben") },
			// 30.11. (Gegencheck 0.14 L17): Spielname laut de.json (Build_ResourceSink)
			{ TEXT("AWESOME-Sink"), TEXT("AWESOME-Schredder") },
		};
		const FString* Name = De.Find(Key);
		return Name ? *Name : Key;
	}
	static const TMap<FString, FString> En = {
		{ TEXT("Abwehrkern"), TEXT("Defense Core") }, { TEXT("Miner"), TEXT("Miner") }, { TEXT("Schmelzofen"), TEXT("Smelter") },
		{ TEXT("Konstruktor"), TEXT("Constructor") }, { TEXT("Biomassegenerator"), TEXT("Biomass Burner") }, { TEXT("Lager"), TEXT("Storage Container") },
		{ TEXT("Bolzenturm"), TEXT("Bolt Turret") }, { TEXT("Mauer"), TEXT("Wall") }, { TEXT("MAM"), TEXT("MAM") },
		{ TEXT("Splitter"), TEXT("Conveyor Splitter") }, { TEXT("Verbinder"), TEXT("Conveyor Merger") }, { TEXT("AWESOME-Sink"), TEXT("AWESOME Sink") },
		{ TEXT("Panzersperre"), TEXT("Barrier") }, { TEXT("Tor"), TEXT("Gate") }, { TEXT("Dimensionslager"), TEXT("Dimensional Storage") },
		{ TEXT("Elektrozaun"), TEXT("Electric Fence") }, { TEXT("Funkmast"), TEXT("Radio Mast") }, { TEXT("Schildgenerator"), TEXT("Shield Generator") },
		{ TEXT("Himmelsturm"), TEXT("Sky Tower") }, { TEXT("Stoerfeld"), TEXT("Jammer Projector") }, { TEXT("Singularitaet"), TEXT("Singularity Launcher") },
		{ TEXT("Gewehrturm"), TEXT("Rifle Turret") }, { TEXT("Flammenturm"), TEXT("Flamethrower") }, { TEXT("Flammenwerfer"), TEXT("Flamethrower") },
		{ TEXT("Fertiger"), TEXT("Manufacturer") }, { TEXT("Mischer"), TEXT("Blender") }, { TEXT("Abfueller"), TEXT("Packager") },
		{ TEXT("Foerderanlage"), TEXT("Resource Well Extractor") }, { TEXT("Fluessigkeitspuffer"), TEXT("Fluid Buffer") },
		{ TEXT("Teslaspule"), TEXT("Tesla Coil") }, { TEXT("Nobelisk-Werfer"), TEXT("Nobelisk Launcher") }, { TEXT("Reparaturstation"), TEXT("Repair Station") }, { TEXT("Drohnenplatz"), TEXT("Drone Pad") },
		{ TEXT("Lockfeuer"), TEXT("Lure Fire") }, { TEXT("Oelschlick"), TEXT("Oil Slick Field") }, { TEXT("Wasserpumpe"), TEXT("Water Extractor") }, { TEXT("Akku"), TEXT("Power Storage") },
		{ TEXT("Oelpumpe"), TEXT("Oil Extractor") }, { TEXT("Kohlekraftwerk"), TEXT("Coal-Powered Generator") },
		{ TEXT("Treibstoffkraftwerk"), TEXT("Fuel-Powered Generator") }, { TEXT("Atomkraftwerk"), TEXT("Nuclear Power Plant") }, { TEXT("Teilchenbeschleuniger"), TEXT("Particle Accelerator") }, { TEXT("Kraftwerk"), TEXT("Power Generator") },
		{ TEXT("Giesserei"), TEXT("Foundry") }, { TEXT("Assembler"), TEXT("Assembler") }, { TEXT("Fertiger"), TEXT("Manufacturer") },
		{ TEXT("Raffinerie"), TEXT("Refinery") }, { TEXT("Abfueller"), TEXT("Packager") }, { TEXT("Mischer"), TEXT("Blender") },
		{ TEXT("Fabrik"), TEXT("Factory") }, { TEXT("Fluessigkeitspuffer"), TEXT("Fluid Buffer") }, { TEXT("Inventarplätze"), TEXT("Inventory Slots") },
		{ TEXT("Handplatz"), TEXT("Hand Slot") }, { TEXT("Armierpistole"), TEXT("Rebar Gun") }, { TEXT("Klingenläufer"), TEXT("Blade Runners") },
		{ TEXT("Gewehr"), TEXT("Rifle") }, { TEXT("Nobelisken-Zünder"), TEXT("Nobelisk Detonator") }, { TEXT("Nobelisken"), TEXT("Nobelisks") }, { TEXT("Festplatte"), TEXT("Hard Drive") }, { TEXT("Festplattenabgabe"), TEXT("Return Hard Drive") }, { TEXT("AWESOME-Shop"), TEXT("AWESOME Shop") }, { TEXT("Kernreparatur"), TEXT("Core Repair") },
		{ TEXT("Jetpack"), TEXT("Jetpack") }, { TEXT("Hover-Pack"), TEXT("Hover Pack") },
	};
	const FString* Gefunden = En.Find(Key);
	return Gefunden ? *Gefunden : Key;
}

/** Sperrtexte der Bau-Hologramme: stehen am CDO. Im Konstruktor ist die Spielsprache evtl. noch nicht die endgueltige,
 *  deshalb setzt PruefeHologramm sie bei Bedarf neu (TDAktualisiereSperrTexte) */
// 23.11. (Gegencheck Konzept R5): Grund und Ausweg statt nur des Verbots
static FText TDTextKontingent() { return TDTX(TEXT("Kontingent erschöpft: Weitere gibt es im AWESOME-Shop (vor dem Shop am Kern)."), TEXT("Quota used up: buy more in the AWESOME Shop (before the Shop: at the Core).")); }
static FText TDTextSinkGesperrt() { return TDTX(TEXT("Im Einsatz gesperrt: FICSIT-Coupons gibt es nur vom Abwehrkern"), TEXT("Locked during an operation: FICSIT Coupons only come from the Defense Core")); }
static FText TDTextBlaupause() { return TDTX(TEXT("Im Einsatz gesperrt: Blaupausen würden die Kontingente umgehen."), TEXT("Locked during an operation: blueprints would bypass the quotas.")); }
static FText TDTextWellenSperre() { return TDTX(TEXT("Während der Welle ist Bauen am Kern gesperrt: Die Abwehr steht, wenn die Gegner kommen. Zwischen den Wellen geht es wieder."), TEXT("Building near the Core is locked during a wave: your defense stands when the enemies arrive. It opens again between waves.")); }
// 0.13 K2 (Marius 21.11.: Lore - der Boden um den Bohrer ist nicht stabil genug fuer Fabriken)
static FText TDTextBodenInstabil()
{
	const int32 Meter = FMath::RoundToInt(TDBalance::Wert(TEXT("Einsatz.Ring.Radius"), 60.f));
	return TDFX(TEXT("Boden instabil: Das Bohrbeben des Abwehrkerns trägt hier keine Fabrik. Fabrikgebäude erst ab %d m vom Kern, Abwehrbauten gehen."),
		TEXT("Unstable ground: the Defense Core's drilling tremors cannot carry a factory here. Factory buildings only from %d m away, defenses are fine."), Meter);
}

UTDCDBodenInstabil::UTDCDBodenInstabil()
{
	mDisqfualifyingText = TDTextBodenInstabil();
}

// 05.12. (Fahrplan 0.15 K5, Konzept-Karten-Modus 8): auf einer Karte ersetzt das Kartengebiet den Ring - Fabrik daneben im Werkhof
static FText TDTextKartengebiet()
{
	return TDTX(TEXT("Im Kartengebiet stehen keine Fabrikgebäude: Die Fabrik gehört in den Werkhof neben der Karte. Bänder und Türme gehen."),
		TEXT("No factory buildings inside the map area: the factory belongs in the yard next to the map. Belts and turrets are fine."));
}

UTDCDKartengebiet::UTDCDKartengebiet()
{
	mDisqfualifyingText = TDTextKartengebiet();
}

// 05.12. (Fahrplan 0.15 K6, Konzept-Karten-Modus Entscheidungen 5 und 6): Turmplaetze
static FText TDTextNurTurmplatz()
{
	return TDTX(TEXT("Türme stehen auf Karten nur auf Turmplätzen: Im Baumodus leuchten die freien Plätze grün."),
		TEXT("On maps, turrets only go on turret spots: free spots glow green in build mode."));
}
static FText TDTextPlatzBelegt()
{
	return TDTX(TEXT("Auf diesem Turmplatz steht schon ein Turm: ein Turm je Platz. Aufwerten geht im Turmfenster."),
		TEXT("This turret spot is taken: one turret per spot. Upgrade it in the turret window."));
}
static FText TDTextKarteGesperrt()
{
	return TDTX(TEXT("Auf Karten vorerst gesperrt: Hier zählen Türme, Fabrik und Strom."),
		TEXT("Locked on maps for now: here it is about turrets, factory and power."));
}
static FText TDTextKarteNurTuerme()
{
	return TDTX(TEXT("Im Kartengebiet nur Türme auf Turmplätzen und Logistik: Mauern, Sperren, Tore und Fundamente würden den Weg verändern."),
		TEXT("Inside the map area only turrets on spots and logistics: walls, barriers, gates and foundations would change the path."));
}

UTDCDNurTurmplatz::UTDCDNurTurmplatz()
{
	mDisqfualifyingText = TDTextNurTurmplatz();
}

UTDCDPlatzBelegt::UTDCDPlatzBelegt()
{
	mDisqfualifyingText = TDTextPlatzBelegt();
}

UTDCDKarteGesperrt::UTDCDKarteGesperrt()
{
	mDisqfualifyingText = TDTextKarteGesperrt();
}

UTDCDKarteNurTuerme::UTDCDKarteNurTuerme()
{
	mDisqfualifyingText = TDTextKarteNurTuerme();
}

/** 05.12. (K5): Liegt der Kasten (Hologramm oder Gebaeude) im gesperrten Gebiet um den Kern? Kartenkern: Kartengebiet plus
 *  Karte.GebietRand; sonst der Ring "instabiler Boden" (naechster Punkt des Kastens naeher als Einsatz.Ring.Radius am Kern). */
static bool TDImSperrgebiet(const ATDDefenseCore* Kern, const FBox& Kasten)
{
	if (!Kern || !Kasten.IsValid)
	{
		return false;
	}
	if (Kern->IstKartenKern())
	{
		const FBox Gebiet = Kern->KartenGebiet();
		const float Rand = TDBalance::Wert(TEXT("Karte.GebietRand"), 4.f) * 100.f;
		return Gebiet.IsValid && Kasten.Max.X > Gebiet.Min.X - Rand && Kasten.Min.X < Gebiet.Max.X + Rand
			&& Kasten.Max.Y > Gebiet.Min.Y - Rand && Kasten.Min.Y < Gebiet.Max.Y + Rand;
	}
	const FVector KernOrt = Kern->GetActorLocation();
	const FVector Naechster = Kasten.GetClosestPointTo(FVector(KernOrt.X, KernOrt.Y, Kasten.GetCenter().Z));
	return FVector::Dist2D(Naechster, KernOrt) < TDBalance::Wert(TEXT("Einsatz.Ring.Radius"), 60.f) * 100.f;
}

// 23.11. (Gegencheck 0.13): MAM vor Welle 2
static FText TDTextMamFrueh()
{
	return TDFX(TEXT("Das MAM kommt nach Welle %d: Dann gibt es die ersten Festplatten für neue Technik."),
		TEXT("The MAM comes after wave %d: that is when the first Hard Drives for new technology arrive."), TDBalance::Ganz(TEXT("Einsatz.Mam.AbWelle"), 2));
}

UTDCDMamFrueh::UTDCDMamFrueh()
{
	mDisqfualifyingText = TDTextMamFrueh();
}

// 0.13 K4
static FText TDTextKernAbriegelung()
{
	return TDTX(TEXT("Würde den letzten Weg zum Kern schließen. Lass eine Lücke oder sperre mit einer Abwehrmauer."),
		TEXT("Would close the last path to the Core. Leave a gap or block it with a defense wall."));
}

UTDCDKernAbriegelung::UTDCDKernAbriegelung()
{
	mDisqfualifyingText = TDTextKernAbriegelung();
}

UTDCDBlaupause::UTDCDBlaupause()
{
	mDisqfualifyingText = TDTextBlaupause();
}

UTDCDKontingent::UTDCDKontingent()
{
	mDisqfualifyingText = TDTextKontingent();
}

UTDCDSinkGesperrt::UTDCDSinkGesperrt()
{
	mDisqfualifyingText = TDTextSinkGesperrt();
}

static FText TDTextAbrissSperre() { return TDTX(TEXT("Während der Welle ist Abreißen am Kern gesperrt"), TEXT("Dismantling near the Core is locked during a wave")); }

UTDCDAbrissSperre::UTDCDAbrissSperre()
{
	mDisqfualifyingText = TDTextAbrissSperre();
}

bool TDAbrissInWelleGesperrt(const AActor* Bau)
{
	UWorld* World = Bau ? Bau->GetWorld() : nullptr;
	UTDEinsatzSubsystem* Einsatz = World ? World->GetSubsystem<UTDEinsatzSubsystem>() : nullptr;
	return Einsatz && Einsatz->SperrGrund(Bau->GetClass(), Bau->GetActorLocation(), 0) == TEXT("Welle");
}

void TDAbrissSperreGruende(const AActor* Bau, TArray<TSubclassOf<UFGConstructDisqualifier>>& Out)
{
	if (TDAbrissInWelleGesperrt(Bau))
	{
		Out.AddUnique(UTDCDAbrissSperre::StaticClass());
	}
}

static FText TDTextPlattform() { return TDTX(TEXT("Die Kernplattform lässt sich im Einsatz nicht abreißen"), TEXT("The Core platform cannot be dismantled during an operation")); }

UTDCDPlattform::UTDCDPlattform()
{
	mDisqfualifyingText = TDTextPlattform();
}

bool TDPlattformAbrissGesperrt(const AActor* Bau)
{
	// 21.11. (Marius, A5 Nr. 6; Fenster 1: ohne die 28 Rampen 0 von 16 Richtungen begehbar). Die Plattform besteht aus
	// Spiel-Fundamenten und -Rampen (Lightweight); zum Abreissen erzeugt das Spiel kurz einen Actor dieser Klasse an ihrem Ort.
	return Bau && TDPlattformAbrissGesperrtAn(Bau->GetWorld(), Bau->GetClass(), Bau->GetActorLocation());
}

int32 GTDAbrissHooks = 0;
bool GTDTestOhneBauregel = false;   // 22.12. (K11), siehe TDEinsatz.h

bool TDPlattformAbrissGesperrtAn(UWorld* World, const UClass* Klasse, const FVector& Ort)
{
	const UTDEinsatzSubsystem* Einsatz = World ? World->GetSubsystem<UTDEinsatzSubsystem>() : nullptr;
	const ATDDefenseCore* Kern = Einsatz && Einsatz->IstAktiv() ? Einsatz->GetKern() : nullptr;
	// 22.11. (Handspiel H1: Fundamente liessen sich abreissen, solange der Kernplatz noch auf das Netz wartete): auch den wartenden Kern
	if (!Kern)
	{
		const UTDKernplatz* Platz = World ? UTDKernplatz::Get(World) : nullptr;
		Kern = Platz ? Platz->GetWartenderKern() : nullptr;
	}
	// 09.12. (K10): auf Karten auch die Mauern der Torboegen (im Kartengebiet koennen Spieler keine Mauern bauen, jede Mauer dort gehoert zur Karte)
	const bool bKartenMauer = Kern && Kern->IstKartenKern() && Klasse && Klasse->IsChildOf(AFGBuildableWall::StaticClass());
	if (!Kern || !Klasse || (!Klasse->IsChildOf(AFGBuildableFoundation::StaticClass()) && !bKartenMauer) || TDBalance::Wert(TEXT("Einsatz.Plattform.AbrissSperren"), 1.f) < 1.f)
	{
		return false;
	}
	// 05.12. (K5): auf einer Karte das ganze Kartengebiet (Fundamente bis zum Boden, Bloecke, Weg)
	if (Kern->IstKartenKern())
	{
		const FBox Gebiet = Kern->KartenGebiet();
		return Gebiet.IsValid && Gebiet.ExpandBy(FVector(100.f, 100.f, 0.f)).IsInsideOrOn(Ort);
	}
	// 6 x 6 Fundamente (48 m) plus Rampenring und Ecken: bis 36 m von der Kernmitte, hoechstens 12 m Hoehenunterschied
	const FVector D = Ort - Kern->GetActorLocation();
	return FVector2D(D.X, D.Y).Size() <= TDBalance::Wert(TEXT("Einsatz.Plattform.Radius"), 3600.f) && FMath::Abs(D.Z) <= 1200.f;
}

UTDCDWellenSperre::UTDCDWellenSperre()
{
	mDisqfualifyingText = TDTextWellenSperre();
}

static void TDAktualisiereSperrTexte()
{
	static int32 Stand = -1;
	const int32 Jetzt = TDSprache::Englisch() ? 1 : 0;
	if (Stand == Jetzt)
	{
		return;
	}
	FTextProperty* Feld = FindFProperty<FTextProperty>(UFGConstructDisqualifier::StaticClass(), TEXT("mDisqfualifyingText"));
	if (!Feld)
	{
		return;
	}
	Stand = Jetzt;
	Feld->SetPropertyValue_InContainer(GetMutableDefault<UTDCDKontingent>(), TDTextKontingent());
	Feld->SetPropertyValue_InContainer(GetMutableDefault<UTDCDSinkGesperrt>(), TDTextSinkGesperrt());
	Feld->SetPropertyValue_InContainer(GetMutableDefault<UTDCDWellenSperre>(), TDTextWellenSperre());
	Feld->SetPropertyValue_InContainer(GetMutableDefault<UTDCDAbrissSperre>(), TDTextAbrissSperre());
	Feld->SetPropertyValue_InContainer(GetMutableDefault<UTDCDBlaupause>(), TDTextBlaupause());
	Feld->SetPropertyValue_InContainer(GetMutableDefault<UTDCDPlattform>(), TDTextPlattform());
	Feld->SetPropertyValue_InContainer(GetMutableDefault<UTDCDBodenInstabil>(), TDTextBodenInstabil());
	Feld->SetPropertyValue_InContainer(GetMutableDefault<UTDCDKartengebiet>(), TDTextKartengebiet());
	Feld->SetPropertyValue_InContainer(GetMutableDefault<UTDCDNurTurmplatz>(), TDTextNurTurmplatz());
	Feld->SetPropertyValue_InContainer(GetMutableDefault<UTDCDPlatzBelegt>(), TDTextPlatzBelegt());
	Feld->SetPropertyValue_InContainer(GetMutableDefault<UTDCDKarteGesperrt>(), TDTextKarteGesperrt());
	Feld->SetPropertyValue_InContainer(GetMutableDefault<UTDCDKarteNurTuerme>(), TDTextKarteNurTuerme());
	Feld->SetPropertyValue_InContainer(GetMutableDefault<UTDCDMamFrueh>(), TDTextMamFrueh());
	Feld->SetPropertyValue_InContainer(GetMutableDefault<UTDCDKernAbriegelung>(), TDTextKernAbriegelung());
}

bool UTDEinsatzSubsystem::IstFabrikgebaeude(const UClass* BauKlasse)
{
	return BauKlasse && BauKlasse->IsChildOf(AFGBuildable::StaticClass()) && !BauKlasse->IsChildOf(AFGBuildableFactoryBuilding::StaticClass())
		&& !IstLogistik(BauKlasse) && !BauKlasse->GetPathName().StartsWith(TEXT("/FicsitTD/"));
}

bool UTDEinsatzSubsystem::IstLogistik(const UClass* BauKlasse)
{
	return BauKlasse && (BauKlasse->IsChildOf(AFGBuildableConveyorBase::StaticClass()) || BauKlasse->IsChildOf(AFGBuildableConveyorAttachment::StaticClass())
		|| BauKlasse->IsChildOf(AFGBuildablePoleBase::StaticClass()) || BauKlasse->IsChildOf(AFGBuildablePowerPole::StaticClass())
		|| BauKlasse->IsChildOf(AFGBuildableWire::StaticClass()) || BauKlasse->IsChildOf(AFGBuildablePipeline::StaticClass())
		|| BauKlasse->IsChildOf(AFGBuildablePipelineJunction::StaticClass())
		// 02.12. (Marius, Konzept-Livetest-Punkte 1.8): Pipeline-Pumpen Mk1/Mk2 und Ventil sind Teil der Leitung - Logistik wie
		// die Kreuzung (gemeinsame Basisklasse): kostenlos, kein Kontingent, im Ring erlaubt, keine Sperrflaeche
		|| BauKlasse->IsChildOf(AFGBuildablePipelineAttachment::StaticClass()));
}

bool UTDEinsatzSubsystem::Kostenlos(const UClass* BauKlasse) const
{
	return mAktiv && BauKlasse && (IstLogistik(BauKlasse) || BauKlasse->IsChildOf(AFGBuildableTradingPost::StaticClass())
		|| BauKlasse->IsChildOf(AFGBuildableMAM::StaticClass()) || BauKlasse->IsChildOf(AFGBuildableResourceSinkShop::StaticClass()));
}

/** Originalzutaten der kostenlos gemachten Rezepte (prozessweit, die Rezept-CDOs leben laenger als eine Welt) */
static TMap<TWeakObjectPtr<UClass>, TArray<FItemAmount>>& GratisOriginale()
{
	static TMap<TWeakObjectPtr<UClass>, TArray<FItemAmount>> Originale;
	return Originale;
}

static TArray<FItemAmount>* RezeptZutaten(UClass* Rezept)
{
	static FArrayProperty* Feld = FindFProperty<FArrayProperty>(UFGRecipe::StaticClass(), TEXT("mIngredients"));
	UObject* CDO = Rezept ? Rezept->GetDefaultObject() : nullptr;
	return Feld && CDO ? Feld->ContainerPtrToValuePtr<TArray<FItemAmount>>(CDO) : nullptr;
}

/**
 * 02.12. (Marius, Konzept-Livetest-Punkte 1.8: Pumpen "kostenlos und ohne Stromverbrauch"): Leistungsbedarf der Pipeline-Pumpen
 * im Einsatz auf 0. Das Spiel fragt RunsOnPower() = mPowerConsumption > 0 (FGBuildableFactory.h); ohne Bedarf ist die Pumpe kein
 * Verbraucher im Netz und braucht keinen Anschluss - wie das Ventil, das dieselbe Klasse AFGBuildablePipelinePump mit
 * mPowerConsumption 0 ist (Spieldaten de.json). Kein Hook: gesetzt wird der Wert am CDO (neue Pumpen) und an jeder vorhandenen
 * Pumpe (Instanzwert, steht nicht im Spielstand und kommt beim Laden vom CDO - deshalb bei jedem Abgleich nachziehen).
 * Originalwerte prozessweit wie bei den Gratis-Rezepten, StelleRezepteWiederHer stellt sie zurueck (Modus Aus, Einsatz-Ende).
 */
static TMap<TWeakObjectPtr<UClass>, float>& PumpenOriginale()
{
	static TMap<TWeakObjectPtr<UClass>, float> Originale;
	return Originale;
}

static FFloatProperty* TDPumpenStromFeld()
{
	static FFloatProperty* Feld = FindFProperty<FFloatProperty>(AFGBuildableFactory::StaticClass(), TEXT("mPowerConsumption"));
	return Feld;
}

static void TDPumpenOhneStrom(UWorld* World)
{
	static const TCHAR* Klassen[] = {
		TEXT("/Game/FactoryGame/Buildable/Factory/PipePump/Build_PipelinePump.Build_PipelinePump_C"),
		TEXT("/Game/FactoryGame/Buildable/Factory/PipePumpMk2/Build_PipelinePumpMK2.Build_PipelinePumpMK2_C"),
	};
	FFloatProperty* Feld = TDPumpenStromFeld();
	if (!Feld || !World)
	{
		return;
	}
	int32 Neu = 0;
	for (const TCHAR* Pfad : Klassen)
	{
		UClass* Klasse = LoadClass<AFGBuildablePipelinePump>(nullptr, Pfad);
		UObject* CDO = Klasse ? Klasse->GetDefaultObject() : nullptr;
		if (!CDO || PumpenOriginale().Contains(Klasse))
		{
			continue;
		}
		const float Alt = Feld->GetPropertyValue_InContainer(CDO);
		if (Alt > 0.f)
		{
			PumpenOriginale().Add(Klasse, Alt);
			Feld->SetPropertyValue_InContainer(CDO, 0.f);
			++Neu;
		}
	}
	int32 Instanzen = 0;
	for (TActorIterator<AFGBuildablePipelinePump> It(World); It; ++It)
	{
		if (PumpenOriginale().Contains(It->GetClass()) && Feld->GetPropertyValue_InContainer(*It) > 0.f)
		{
			Feld->SetPropertyValue_InContainer(*It, 0.f);
			if (UFGPowerInfoComponent* Info = It->GetPowerInfo())
			{
				Info->SetTargetConsumption(0.f);
			}
			++Instanzen;
		}
	}
	if (Neu > 0 || Instanzen > 0)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: Pipeline-Pumpen ohne Strom - %d Klassen umgestellt (zusammen %d), %d Pumpen in der Welt"),
			Neu, PumpenOriginale().Num(), Instanzen);
	}
}

static void TDPumpenStromZurueck()
{
	FFloatProperty* Feld = TDPumpenStromFeld();
	if (!Feld || PumpenOriginale().Num() == 0)
	{
		return;
	}
	int32 Instanzen = 0;
	for (TObjectIterator<AFGBuildablePipelinePump> It; It; ++It)
	{
		const float* Alt = PumpenOriginale().Find(It->GetClass());
		if (Alt && !It->HasAnyFlags(RF_ClassDefaultObject | RF_ArchetypeObject))
		{
			Feld->SetPropertyValue_InContainer(*It, *Alt);
			++Instanzen;
		}
	}
	for (const TPair<TWeakObjectPtr<UClass>, float>& Eintrag : PumpenOriginale())
	{
		if (UClass* Klasse = Eintrag.Key.Get())
		{
			Feld->SetPropertyValue_InContainer(Klasse->GetDefaultObject(), Eintrag.Value);
		}
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: Strombedarf von %d Pumpenklassen und %d Pumpen wiederhergestellt"), PumpenOriginale().Num(), Instanzen);
	PumpenOriginale().Reset();
}

void UTDEinsatzSubsystem::AktualisiereGratisRezepte()
{
	if (!mAktiv)
	{
		StelleRezepteWiederHer();
		return;
	}
	TDPumpenOhneStrom(GetWorld());
	AFGRecipeManager* Rezepte = AFGRecipeManager::Get(GetWorld());
	if (!Rezepte)
	{
		return;
	}
	int32 Neu = 0;
	for (const TSubclassOf<UFGRecipe>& Rezept : Rezepte->GetAllAvailableRecipes())
	{
		if (!Rezept || GratisOriginale().Contains(Rezept.Get()))
		{
			continue;
		}
		const TArray<FItemAmount> Produkte = UFGRecipe::GetProducts(Rezept);
		UClass* Produkt = Produkte.Num() > 0 ? Produkte[0].ItemClass.Get() : nullptr;
		UClass* Gebaeude = Produkt && Produkt->IsChildOf(UFGBuildingDescriptor::StaticClass()) ? UFGBuildingDescriptor::GetBuildableClass(Produkt).Get() : nullptr;
		TArray<FItemAmount>* Zutaten = Kostenlos(Gebaeude) ? RezeptZutaten(Rezept) : nullptr;
		if (Zutaten)
		{
			GratisOriginale().Add(Rezept.Get(), *Zutaten);
			Zutaten->Reset();
			++Neu;
		}
	}
	if (Neu > 0)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: %d Rezepte kostenlos gemacht (Logistik, HUB, MAM), insgesamt %d"), Neu, GratisOriginale().Num());
	}
}

void UTDEinsatzSubsystem::SchalteScannerFrei()
{
	TD_NUR_SERVER()
	AFGRecipeManager* Rezepte = AFGRecipeManager::Get(GetWorld());
	AFGUnlockSubsystem* Freischaltung = AFGUnlockSubsystem::Get(GetWorld());
	if (!mAktiv || !Rezepte || !Freischaltung)
	{
		return;
	}
	TSet<UClass*> Brauche;
	for (const TSubclassOf<UFGRecipe>& Rezept : Rezepte->GetAllAvailableRecipes())
	{
		if (!Rezept)
		{
			continue;
		}
		for (const FItemAmount& Zutat : UFGRecipe::GetIngredients(GetWorld(), Rezept))
		{
			if (Zutat.ItemClass && Zutat.ItemClass->IsChildOf(UFGResourceDescriptor::StaticClass()))
			{
				Brauche.Add(Zutat.ItemClass.Get());
			}
		}
		// Kraftwerke verbrauchen ihren Brennstoff nicht ueber ein Rezept
		if (Rezept->GetName().Contains(TEXT("GeneratorCoal")))
		{
			if (UClass* Kohle = LoadClass<UFGResourceDescriptor>(nullptr, TEXT("/Game/FactoryGame/Resource/RawResources/Coal/Desc_Coal.Desc_Coal_C")))
			{
				Brauche.Add(Kohle);
			}
		}
	}
	const TArray<TSubclassOf<UFGResourceDescriptor>> Schon = Freischaltung->GetScannableResources();
	TArray<FString> Neu;
	for (UClass* Rohstoff : Brauche)
	{
		if (!Schon.Contains(Rohstoff))
		{
			Freischaltung->UnlockScannableResource(FScannableResourcePair(Rohstoff));
			Neu.Add(UFGItemDescriptor::GetItemName(Rohstoff).ToString());
		}
	}
	if (Neu.Num() > 0)
	{
		Melde(TD_ZWEI(TDF(TEXT("Ressourcenscanner (V): jetzt suchbar - %s"), TEXT("Resource Scanner (V): now scannable - %s"), *FString::Join(Neu, TEXT(", ")))));
	}
}

void UTDEinsatzSubsystem::PruefeForschungsbaeume()
{
	TD_NUR_SERVER()
	// 0.83.1 (Marius 07.11.: eine neue Seite wie Ballistik erschien erst nach Schliessen und Oeffnen des MAM): das offene MAM baut
	// die Liste der Baeume nicht neu auf. Deshalb sind alle vier Baeume ab Start freigeschaltet (create_research.py ohne
	// Baum-Voraussetzung); ihre Wurzeln bleiben grau, bis die Voraussetzung erforscht ist. Hier nur noch fuer alte Spielstaende,
	// in denen Ballistik oder Elementar noch gesperrt sind - vor dem ersten Oeffnen des MAM, ohne Meldung.
	AFGResearchManager* Forschung = AFGResearchManager::Get(GetWorld());
	if (!Forschung)
	{
		return;
	}
	static const TCHAR* Baeume[] = {
		TEXT("/FicsitTD/Research/BPD_ResearchTree_TD_Industrie.BPD_ResearchTree_TD_Industrie_C"),
		TEXT("/FicsitTD/Research/BPD_ResearchTree_TD_Energie.BPD_ResearchTree_TD_Energie_C"),   // 23.11. Stromzweig
		TEXT("/FicsitTD/Research/BPD_ResearchTree_TD_Ballistik.BPD_ResearchTree_TD_Ballistik_C"),
		TEXT("/FicsitTD/Research/BPD_ResearchTree_TD_Elementar.BPD_ResearchTree_TD_Elementar_C"),
		TEXT("/FicsitTD/Research/BPD_ResearchTree_TD_Festung.BPD_ResearchTree_TD_Festung_C"),
	};
	for (const TCHAR* Pfad : Baeume)
	{
		UClass* Baum = LoadClass<UFGResearchTree>(nullptr, Pfad);
		if (!Baum || Forschung->IsResesearchTreeUnlocked(Baum))
		{
			continue;
		}
		Forschung->UpdateUnlockedResearchTrees();
		if (!Forschung->IsResesearchTreeUnlocked(Baum))
		{
			Forschung->UnlockResearchTree(Baum);
		}
		UE_LOG(LogFicsitTD, Log, TEXT("MAM: Baum %s freigeschaltet (%s)"), *Baum->GetName(), Forschung->IsResesearchTreeUnlocked(Baum) ? TEXT("ok") : TEXT("FEHLGESCHLAGEN"));
	}
}

void UTDEinsatzSubsystem::StelleRezepteWiederHer()
{
	TDPumpenStromZurueck();   // 02.12.: Pumpen brauchen ausserhalb des Einsatzes wieder Strom
	int32 Zurueck = 0;
	for (const TPair<TWeakObjectPtr<UClass>, TArray<FItemAmount>>& Eintrag : GratisOriginale())
	{
		if (TArray<FItemAmount>* Zutaten = RezeptZutaten(Eintrag.Key.Get()))
		{
			*Zutaten = Eintrag.Value;
			++Zurueck;
		}
	}
	if (Zurueck > 0)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: Kosten von %d Rezepten wiederhergestellt"), Zurueck);
	}
	GratisOriginale().Reset();
}

void UTDEinsatzSubsystem::Deinitialize()
{
	StelleRezepteWiederHer();
	Super::Deinitialize();
}

FString UTDEinsatzSubsystem::Schluessel(const UClass* BauKlasse)
{
	if (!BauKlasse)
	{
		return FString();
	}
	const FString Name = BauKlasse->GetName();
	// Fest eingebaute Teile des HUB (Biomasse-Brenner, Lager) zaehlen nicht (Test 0.19.1: "Biomassegenerator 2/1")
	if (Name.Contains(TEXT("Integrated")) || Name.Contains(TEXT("Hub")) || Name.Contains(TEXT("TradingPost")))
	{
		return FString();
	}
	// 0.84.4 Coupons (Marius 08.11.): der Kern zahlt FICSIT-Coupons statt EP; der AWESOME-Sink ist im Einsatz gesperrt, sonst gaebe
	// er eine zweite Coupon-Quelle. Kein Start- und kein Ladenkontingent -> Grenze 0 -> nicht baubar (Shop bleibt erlaubt)
	if (Name.Contains(TEXT("ResourceSink")) && !Name.Contains(TEXT("Shop"))) return TEXT("AWESOME-Sink");
	if (Name.Contains(TEXT("ResourceSinkShop"))) return TEXT("AWESOME-Shop");   // 0.12 E4: Kontingent 1, kostenlos
	if (BauKlasse->IsChildOf(ATDDefenseCore::StaticClass())) return TEXT("Abwehrkern");
	if (BauKlasse->IsChildOf(AFGBuildableMAM::StaticClass())) return TEXT("MAM");
	// Band-Splitter (auch Smart/Programmierbar/Lift) und Verbinder: Kontingent wie Gebaeude
	if (Name.Contains(TEXT("ConveyorAttachmentSplitter"))) return TEXT("Splitter");
	if (Name.Contains(TEXT("ConveyorAttachmentMerger"))) return TEXT("Verbinder");
	if (BauKlasse->IsChildOf(ATDDefenseWall::StaticClass())) return TEXT("Mauer");
	if (BauKlasse->IsChildOf(ATDBarrier::StaticClass())) return TEXT("Panzersperre");
	if (BauKlasse->IsChildOf(ATDGate::StaticClass())) return TEXT("Tor");
	if (BauKlasse->IsChildOf(ATDDimensionalDepot::StaticClass())) return TEXT("Dimensionslager");   // vor dem allgemeinen Lager
	if (BauKlasse->IsChildOf(ATDTurretBase::StaticClass()))
	{
		// 0.83 Bauten P2/P3 zuerst (FlakTurret enthaelt sonst nichts Passendes, aber sicher ist sicher)
		if (Name.Contains(TEXT("ConductorWall"))) return TEXT("Elektrozaun");
		if (Name.Contains(TEXT("RadioMast"))) return TEXT("Funkmast");
		if (Name.Contains(TEXT("ShieldGenerator"))) return TEXT("Schildgenerator");
		if (Name.Contains(TEXT("FlakTurret"))) return TEXT("Himmelsturm");
		if (Name.Contains(TEXT("FieldProjector"))) return TEXT("Stoerfeld");
		if (Name.Contains(TEXT("SingularityLauncher"))) return TEXT("Singularitaet");
		if (Name.Contains(TEXT("Bolt"))) return TEXT("Bolzenturm");
		if (Name.Contains(TEXT("Gun"))) return TEXT("Gewehrturm");
		if (Name.Contains(TEXT("Flame"))) return TEXT("Flammenturm");
		if (Name.Contains(TEXT("Tesla"))) return TEXT("Teslaspule");
		if (Name.Contains(TEXT("Nobelisk"))) return TEXT("Nobelisk-Werfer");
		if (Name.Contains(TEXT("DronePort"))) return TEXT("Drohnenplatz");
		if (Name.Contains(TEXT("Repair"))) return TEXT("Reparaturstation");
		if (Name.Contains(TEXT("Lure"))) return TEXT("Lockfeuer");
		if (Name.Contains(TEXT("Slick"))) return TEXT("Oelschlick");
		return Name;
	}
	if (BauKlasse->IsChildOf(AFGBuildableResourceExtractor::StaticClass()))
	{
		if (Name.Contains(TEXT("Miner"))) return TEXT("Miner");
		if (Name.Contains(TEXT("Water"))) return TEXT("Wasserpumpe");
		if (Name.Contains(TEXT("Oil"))) return TEXT("Oelpumpe");
		return TEXT("Foerderanlage");
	}
	if (BauKlasse->IsChildOf(AFGBuildableGenerator::StaticClass()))
	{
		if (Name.Contains(TEXT("Biomass"))) return TEXT("Biomassegenerator");
		if (Name.Contains(TEXT("Coal"))) return TEXT("Kohlekraftwerk");
		if (Name.Contains(TEXT("Fuel"))) return TEXT("Treibstoffkraftwerk");
		if (Name.Contains(TEXT("Nuclear"))) return TEXT("Atomkraftwerk");
		return TEXT("Kraftwerk");
	}
	if (BauKlasse->IsChildOf(AFGBuildableManufacturer::StaticClass()))
	{
		if (Name.Contains(TEXT("Smelter"))) return TEXT("Schmelzofen");
		if (Name.Contains(TEXT("Constructor"))) return TEXT("Konstruktor");
		if (Name.Contains(TEXT("Foundry"))) return TEXT("Giesserei");
		if (Name.Contains(TEXT("Assembler"))) return TEXT("Assembler");
		if (Name.Contains(TEXT("Manufacturer"))) return TEXT("Fertiger");
		if (Name.Contains(TEXT("Refinery"))) return TEXT("Raffinerie");
		if (Name.Contains(TEXT("Packager"))) return TEXT("Abfueller");
		if (Name.Contains(TEXT("Blender"))) return TEXT("Mischer");
		if (Name.Contains(TEXT("HadronCollider"))) return TEXT("Teilchenbeschleuniger");   // 23.11. Stromzweig (Plutonium)
		return TEXT("Fabrik");
	}
	if (BauKlasse->IsChildOf(AFGBuildableStorage::StaticClass())) return TEXT("Lager");
	if (BauKlasse->IsChildOf(AFGBuildablePipeReservoir::StaticClass())) return TEXT("Fluessigkeitspuffer");
	if (BauKlasse->IsChildOf(AFGBuildablePowerStorage::StaticClass())) return TEXT("Akku");
	return FString();   // Logistik, Fundamente, Mauern des Spiels, MAM ...: frei
}

int32 UTDEinsatzSubsystem::Grenze(const FString& Key) const
{
	int32 Start = 0;   // nicht im Startkontingent = erst nach Kauf im Laden
	for (const TPair<const TCHAR*, int32>& Eintrag : StartKontingent)
	{
		if (Key == Eintrag.Key)
		{
			Start = StartMenge(GetWorld(), Eintrag.Key, Eintrag.Value);
		}
	}
	const ATDDefenseCore* Kern = mKern.Get();
	// 22.11. (Handspiel H2: MAM liess sich sofort bauen): vor Einsatz.Mam.AbWelle kein MAM, auch wenn die HUB-Stufen das Rezept geben
	if (Key == TEXT("MAM"))
	{
		const UTDWaveSubsystem* MamWaves = GetWorld()->GetSubsystem<UTDWaveSubsystem>();
		const int32 Geschafft = MamWaves ? (MamWaves->LaeuftWelle() ? MamWaves->GetWelle() - 1 : MamWaves->GetWelle()) : 0;
		if (Geschafft < TDBalance::Ganz(TEXT("Einsatz.Mam.AbWelle"), 2))
		{
			return 0;
		}
	}
	const FTDLadenEintrag* Laden = LadenFuer(Key);
	const int32* Gekauft = Kern ? Kern->mKontingentGekauft.Find(Key) : nullptr;
	int32 Geschenk = 0;
	// 0.9.1 (Simulation 09.11.): die Raketen-Kette war zu teuer - die Forschung Raketentreibstoff schenkt Foerderanlagen fuer den Stickstoff
	if (Key == TEXT("Foerderanlage") && TDForschung::Hat(this, TEXT("Raketentreibstoff")))
	{
		Geschenk = TDBalance::Ganz(TEXT("Einsatz.Geschenk.Raketentreibstoff.Foerderanlage"), 3);
	}
	return Start + Geschenk + (Gekauft && Laden ? *Gekauft * LadenPaket(*Laden) : 0);
}

void UTDEinsatzSubsystem::WelleBeendet(int32 Welle, float KernAnteil)
{
	TD_NUR_SERVER()
	ATDDefenseCore* Kern = mKern.Get();
	if (!mAktiv || !Kern)
	{
		return;
	}
	const UTDWaveSubsystem* AbrechnungWaves = GetWorld()->GetSubsystem<UTDWaveSubsystem>();
	PruefeBestwertUeberschritten(Welle);   // 0.14 (E6)
	// 17.11. (Marius: Chatflut reduzieren - nur das Wichtigste + ADA, Details im Kern-Menue): Sammelzeile auch im Einsatz
	const bool bSammelzeile = AbrechnungWaves && AbrechnungWaves->Sammelzeile();
	int32 ZerstoertZahl = 0;
	for (const TPair<FString, int32>& Z : mZerstoert)
	{
		ZerstoertZahl += Z.Value;
	}
	mStill = bSammelzeile;
	// EP = Grundwert + Welle x Steigerung + Kernbonus; Bosswelle doppelt (Stellschrauben, spaeter Balance-Datei)
	int32 Punkte = TDBalance::Ganz(TEXT("Einsatz.EP.Grund"), 8) + FMath::RoundToInt(TDBalance::Wert(TEXT("Einsatz.EP.JeWelle"), 2.f) * Welle)
		+ (KernAnteil >= 99.5f ? TDBalance::Ganz(TEXT("Einsatz.EP.KernVoll"), 5) : KernAnteil >= 75.f ? TDBalance::Ganz(TEXT("Einsatz.EP.KernAb75"), 2) : 0);
	if (Welle % 10 == 0)
	{
		// Bosswelle (Marius 02.11.): doppelt plus Extra-EP fuer die neue Front danach
		Punkte = FMath::RoundToInt(Punkte * TDBalance::Wert(TEXT("Einsatz.EP.BossFaktor"), 2.f)) + TDBalance::Ganz(TEXT("Einsatz.EP.BossBonus"), 20);
	}
	Kern->mEinsatzPunkte += Punkte;
	GibOffeneCoupons();
	if (mZerstoert.Num() > 0)
	{
		TArray<FString> Teile;
		for (const TPair<FString, int32>& Z : mZerstoert)
		{
			Teile.Add(FString::Printf(TEXT("%d %s"), Z.Value, *TDAnzeige(Z.Key)));
		}
		Melde(TD_ZWEI(TDF(TEXT("Zerstört in dieser Welle: %s. Das Baumaterial liegt im Inventar (oder wartet am Kern) - Kontingent ist wieder frei."),
			TEXT("Destroyed this wave: %s. The building materials are in your inventory (or waiting at the Core) - the quota is free again."), *FString::Join(Teile, TEXT(", ")))));
		mZerstoert.Reset();
	}
	const bool bDepot = TDNetz::DepotModus(this);
	if (bDepot)
	{
		Melde(TD_ZWEI(TDF(TEXT("+%d FICSIT-Coupons%s ins Depot am Kern (jetzt %d). Ausgeben oder abheben im Kern-Menü (E am Kern)."),
			TEXT("+%d FICSIT Coupons%s to the depot at the Core (now %d). Spend or withdraw them in the Core Menu (E at the Core)."), Punkte,
			Welle % 10 == 0 ? *TDT(TEXT(" inkl. Boss-Bonus"), TEXT(" incl. boss bonus")) : TEXT(""), Kern->mEinsatzPunkte)));
	}
	else
	{
	Melde(TD_ZWEI(TDF(TEXT("+%d FICSIT-Coupons%s (Konto %d Coupons%s). Ausgeben im Kern-Menü (E am Kern)."),
		TEXT("+%d FICSIT Coupons%s (balance %d Coupons%s). Spend them in the Core Menu (E at the Core)."), Punkte,
		Welle % 10 == 0 ? *TDT(TEXT(" inkl. Boss-Bonus"), TEXT(" incl. boss bonus")) : TEXT(""), Konto(),
		Kern->mEinsatzPunkte > 0 ? *TDF(TEXT(", %d warten am Kern, Inventar voll"), TEXT(", %d waiting at the Core, inventory full"), Kern->mEinsatzPunkte) : TEXT(""))));
	}

	// Biomasse je Welle fuer den Anfangsstrom (bis Kohle laeuft); 0 = aus
	if (const int32 Bio = TDBalance::Ganz(TEXT("Einsatz.Biomasse.JeWelle"), 100))
	{
		const APlayerController* PC = GetWorld()->GetFirstPlayerController();
		const AFGCharacterPlayer* Pioneer = PC ? Cast<AFGCharacterPlayer>(PC->GetPawn()) : nullptr;
		UFGInventoryComponent* Inventar = Pioneer ? Pioneer->GetInventory() : nullptr;
		UClass* Biomasse = LoadClass<UFGItemDescriptor>(nullptr, TEXT("/Game/FactoryGame/Resource/Parts/GenericBiomass/Desc_GenericBiomass.Desc_GenericBiomass_C"));
		if (Inventar && Biomasse)
		{
			// Test 0.53: bei vollem Inventar verfiel die Biomasse, danach fehlte der Strom - jetzt wartet der Rest am Kern
			FTDZwei Text;
			GibMaterial({ { Biomasse, Bio } }, &Text);
			Melde(TD_ZWEI(TDF(TEXT("Biomasse für die Brenner: %s."), TEXT("Biomass for the burners: %s."), *Text.Jetzt())));
		}
	}
	// Forschungspunkte (Schritt B): je Welle, Bonus bei gutem Kern und nach dem Boss; als Item ins Inventar (MAM-Kosten)
	const int32 FP = TDBalance::Ganz(TEXT("Einsatz.FP.JeWelle"), 1) + (KernAnteil >= 75.f ? TDBalance::Ganz(TEXT("Einsatz.FP.KernAb75"), 1) : 0)
		+ (Welle % 10 == 0 ? TDBalance::Ganz(TEXT("Einsatz.FP.Boss"), 3) : 0);
	Kern->mFPOffen += FMath::Max(0, FP);
	const int32 Gegeben = GibOffeneFP();
	if (bDepot)
	{
		Melde(TD_ZWEI(TDF(TEXT("+%d Festplatten ins Depot am Kern (jetzt %d). Abheben im Kern-Menü, im MAM für die Forschung einsetzen."),
			TEXT("+%d Hard Drives to the depot at the Core (now %d). Withdraw them in the Core Menu, use them for research in the MAM."), FP, Kern->mFPOffen)));
	}
	else
	{
	Melde(TD_ZWEI(TDF(TEXT("+%d Festplatten, jetzt %d im Inventar%s. Im MAM für die Forschung einsetzen."),
		TEXT("+%d Hard Drives, now %d in your inventory%s. Use them for research in the MAM."), FP, FPImInventar(),
		Kern->mFPOffen > 0 ? *TDF(TEXT(" - %d warten, Inventar voll"), TEXT(" - %d waiting, inventory full"), Kern->mFPOffen) : TEXT(""))));
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: Welle %d -> %d FP (%d ins Inventar, %d offen)"), Welle, FP, Gegeben, Kern->mFPOffen);
	// 0.65 (Lauf 04.11.: Kern fiel ohne Gegenmittel von 82 % auf 10 %): Grundreparatur nach jeder Welle
	{
		const float Grund = Kern->HealTD(Kern->GetTDMaxHealth() * TDBalance::Wert(TEXT("Kern.Grundreparatur"), 0.05f));
		if (Grund > 0.f)
		{
			Melde(TD_ZWEI(TDF(TEXT("Kern repariert sich nach der Welle: +%.0f LP."), TEXT("The Core repairs itself after the wave: +%.0f HP."), Grund)));
		}
	}
	// Forschung Notreparatur: der Kern heilt sich nach jeder Welle um 10 %
	if (TDForschung::Hat(this, TEXT("KernNotrep")))
	{
		const float Geheilt = Kern->HealTD(Kern->GetTDMaxHealth() * TDBalance::Wert(TEXT("Forschung.KernNotrep.Anteil"), 0.1f));
		if (Geheilt > 0.f)
		{
			Melde(TD_ZWEI(TDF(TEXT("Notreparatur: Kern +%.0f LP."), TEXT("Emergency repair: Core +%.0f HP."), Geheilt)));
		}
	}
	if (bSammelzeile)
	{
		mStill = false;
		if (bDepot)
		{
			// 0.14 (E5): der Lohn liegt im Depot am Kern; die Bilanz des Pioniers zaehlt den ganzen Trupp
			Melde(TD_ZWEI(TDF(TEXT("Welle %d geschafft: +%d Coupons (Depot %d), +%d Festplatten (Depot %d), Kern %.0f %%.%s%s Details: Kern-Menü, Statistik."),
				TEXT("Wave %d done: +%d Coupons (depot %d), +%d Hard Drives (depot %d), Core %.0f %%.%s%s Details: Core Menu, Statistics."),
				Welle, Punkte, Kern->mEinsatzPunkte, FP, Kern->mFPOffen, 100.f * Kern->GetTDHealth() / FMath::Max(Kern->GetTDMaxHealth(), 1.f),
				ZerstoertZahl > 0 ? *TDF(TEXT(" %d Bauten zerstört, Material am Kern."), TEXT(" %d buildings destroyed, materials at the Core."), ZerstoertZahl) : TEXT(""),
				!AbrechnungWaves || AbrechnungWaves->GetLetzteWellenZeile().IsEmpty() ? TEXT("") : *(TEXT(" ") + AbrechnungWaves->GetLetzteWellenZeile()))));
		}
		else
		{
		Melde(TD_ZWEI(TDF(TEXT("Welle %d geschafft: +%d Coupons (Konto %d), +%d Festplatten, Kern %.0f %%.%s%s Details: Kern-Menü, Statistik."),
			TEXT("Wave %d done: +%d Coupons (balance %d), +%d Hard Drives, Core %.0f %%.%s%s Details: Core Menu, Statistics."),
			Welle, Punkte, Konto(), FP, 100.f * Kern->GetTDHealth() / FMath::Max(Kern->GetTDMaxHealth(), 1.f),
			ZerstoertZahl > 0 ? *TDF(TEXT(" %d Bauten zerstört, Material im Inventar."), TEXT(" %d buildings destroyed, materials in your inventory."), ZerstoertZahl) : TEXT(""),
			!AbrechnungWaves || AbrechnungWaves->GetLetzteWellenZeile().IsEmpty() ? TEXT("") : *(TEXT(" ") + AbrechnungWaves->GetLetzteWellenZeile()))));
		}
	}
	// Warnung: der Kern ist knapp (Marius hat die Kernreparatur im Laden nicht gefunden)
	if (KernAnteil < TDBalance::Wert(TEXT("Kern.Warnung"), 50.f))
	{
		Melde(TD_ZWEI(TDF(TEXT("ACHTUNG: Kern nur noch bei %.0f %%. Kernreparatur im Kern-Menü (Laden), Notreparatur im MAM (Kern-Ausbau) - und mehr oder stärkere Türme."),
			TEXT("WARNING: Core only at %.0f %%. Core Repair in the Core Menu (Shop), Emergency Repair in the MAM (Core upgrades) - and more or stronger turrets."), KernAnteil)));
	}
	if (UTDPionier* Pionier = UTDPionier::Get(this))
	{
		Pionier->WelleBeendet(Welle, KernAnteil);
	}
	if (UTDLaufProtokoll* Lauf = UTDLaufProtokoll::Get(this))
	{
		Lauf->WellenEnde(Welle, Punkte, FP, KernAnteil);
	}
	if (UTDWellenStatistik* Statistik = UTDWellenStatistik::Get(this))
	{
		Statistik->WellenEnde(Welle, Punkte, FP, KernAnteil);
		// 0.14 (E7): Dienstakte nach der Welle (die Statistik dieser Welle steht jetzt am Kern). Gewertet wie der Bestwert:
		// keine Eingriffe, kein Kreativ, keine Bohrung.
		const AFGGameState* SpielAkte = GetWorld()->GetGameState<AFGGameState>();
		const bool bGewertetAkte = Kern->mLaufEingriffe == 0 && !(SpielAkte && TDKreativModusAn(SpielAkte)) && !(AbrechnungWaves && AbrechnungWaves->IstBohrung());
		TDDienstakte::NachWelle(this, Kern, Welle, AbrechnungWaves && AbrechnungWaves->IstEndlos(), bGewertetAkte);
	}
}

/** Inventar des handelnden Spielers (Definition weiter unten) */
static UFGInventoryComponent* SpielerInventar(const UWorld* World);

void UTDEinsatzSubsystem::SammleBaumaterial(const FString& Key, int32 Anzahl, TMap<UClass*, int32>& Out) const
{
	const FTDLadenEintrag* E = LadenFuer(Key);
	UClass* Rezept = E ? LoadClass<UFGRecipe>(nullptr, E->Rezept) : nullptr;
	// 17.11. (P10, Marius: Miner-Stufen wie im Spiel): das Kontingent Miner liefert das Material der hoechsten freigeschalteten Stufe
	if (Key == TEXT("Miner"))
	{
		if (AFGRecipeManager* Rezepte = AFGRecipeManager::Get(GetWorld()))
		{
			for (const TCHAR* Pfad : { TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_MinerMk3.Recipe_MinerMk3_C"), TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_MinerMk2.Recipe_MinerMk2_C") })
			{
				UClass* Hoeher = LoadClass<UFGRecipe>(nullptr, Pfad);
				if (Hoeher && Rezepte->IsRecipeAvailable(Hoeher))
				{
					Rezept = Hoeher;
					break;
				}
			}
		}
	}
	if (!Rezept || Anzahl <= 0)
	{
		return;
	}
	for (const FItemAmount& Zutat : UFGRecipe::GetIngredients(GetWorld(), Rezept))
	{
		if (Zutat.ItemClass)
		{
			Out.FindOrAdd(Zutat.ItemClass.Get()) += Zutat.Amount * Anzahl;
		}
	}
}

FString UTDEinsatzSubsystem::GibMaterial(const TMap<UClass*, int32>& Items, FTDZwei* OutZwei)
{
	TD_NUR_SERVER(FString())
	ATDDefenseCore* Kern = mKern.Get();
	// 0.14 (E5): der handelnde Spieler bekommt das Material (Kauf). Ohne Auftrag (Wellenlohn, zerstoerter Bau) bleibt es
	// mit Mitspielern am Kern - wer das Kern-Menue oeffnet, holt es.
	const bool bInsDepot = Kern && TDNetz::DepotModus(this) && !TDNetz::HatAkteur();
	UFGInventoryComponent* Inventar = bInsDepot ? nullptr : SpielerInventar(GetWorld());
	TArray<FString> Teile;
	int32 Wartet = 0;
	for (const TPair<UClass*, int32>& Item : Items)
	{
		if (!Item.Key || Item.Value <= 0)
		{
			continue;
		}
		const int32 Rein = Inventar ? Inventar->AddStack(FInventoryStack(Item.Value, Item.Key), true) : 0;
		Teile.Add(FString::Printf(TEXT("%d %s"), Item.Value, *UFGItemDescriptor::GetItemName(Item.Key).ToString()));
		if (Rein < Item.Value && Kern)
		{
			Kern->mMaterialOffen.FindOrAdd(Item.Key->GetPathName()) += Item.Value - Rein;
			Wartet += Item.Value - Rein;
		}
	}
	FTDZwei Text(FString::Join(Teile, TEXT(", ")));
	if (Wartet > 0)
	{
		Text += TD_ZWEI(bInsDepot ? TDF(TEXT(" (%d Teile liegen am Kern: E am Kern holt sie)"), TEXT(" (%d items are at the Core: press E at the Core to collect them)"), Wartet)
			: TDF(TEXT(" (%d Teile warten am Kern, Inventar voll: E am Kern holt sie)"), TEXT(" (%d items waiting at the Core, inventory full: press E at the Core to collect them)"), Wartet));
	}
	if (OutZwei)
	{
		*OutZwei = Text;
	}
	return Text.Jetzt();
}

int32 UTDEinsatzSubsystem::GibOffenesMaterial()
{
	TD_NUR_SERVER(0)
	ATDDefenseCore* Kern = mKern.Get();
	UFGInventoryComponent* Inventar = SpielerInventar(GetWorld());   // 0.14 (E5): wer das Kern-Menue oeffnet
	if (!Kern || !Inventar)
	{
		return 0;
	}
	int32 Gesamt = 0;
	for (auto It = Kern->mMaterialOffen.CreateIterator(); It; ++It)
	{
		UClass* Klasse = LoadClass<UFGItemDescriptor>(nullptr, *It->Key);
		const int32 Rein = Klasse && It->Value > 0 ? Inventar->AddStack(FInventoryStack(It->Value, Klasse), true) : 0;
		It->Value -= Rein;
		Gesamt += Rein;
		if (!Klasse || It->Value <= 0)
		{
			It.RemoveCurrent();
		}
	}
	return Gesamt;
}

void UTDEinsatzSubsystem::GebaeudeZerstoert(const UClass* BauKlasse)
{
	TD_NUR_SERVER()
	const FString Key = Schluessel(BauKlasse);
	// 16.11. (Nachpruefung F2): auch in der Bohrung (Freies Spiel mit Abwehr) - wer verliert, verliert nur den Ertrag
	const UTDWaveSubsystem* WavesZ = GetWorld()->GetSubsystem<UTDWaveSubsystem>();
	const bool bBohrung = WavesZ && WavesZ->IstBohrung();
	if ((!mAktiv && !bBohrung) || Key.IsEmpty())
	{
		return;
	}
	TMap<UClass*, int32> Material;
	SammleBaumaterial(Key, 1, Material);
	const FString Text = Material.Num() ? GibMaterial(Material) : FString();
	++mZerstoert.FindOrAdd(Key);
	mBelegtZeit = -1.f;
	UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: %s zerstoert, Material zurueck: %s"), *Key, *Text);
}

/** Inventar des handelnden Spielers (0.14 E5: TDNetz::Akteur - der Spieler des Fernrufs, sonst der erste Controller.
 *  Im Einzelspieler und beim Mitspieler selbst ist das der lokale Spieler) */
static UFGInventoryComponent* SpielerInventar(const UWorld* World)
{
	const APlayerController* PC = TDNetz::Akteur(World);
	const AFGCharacterPlayer* Pioneer = PC ? Cast<AFGCharacterPlayer>(PC->GetPawn()) : nullptr;
	return Pioneer ? Pioneer->GetInventory() : nullptr;
}

UClass* UTDEinsatzSubsystem::FPKlasse()
{
	// 0.10.0 (Marius 14.11.): Forschung mit der Festplatte des Spiels statt eigener FICSIT-Kampfdaten (passt zum MAM)
	static TWeakObjectPtr<UClass> Klasse;
	if (!Klasse.IsValid())
	{
		Klasse = LoadClass<UFGItemDescriptor>(nullptr, TEXT("/Game/FactoryGame/Resource/Environment/CrashSites/Desc_HardDrive.Desc_HardDrive_C"));
	}
	return Klasse.Get();
}

UClass* UTDEinsatzSubsystem::CouponKlasse()
{
	// 0.10.0 (Marius 14.11.): Coupons als Item des Spiels, damit der AWESOME-Shop mit ihnen bezahlt
	static TWeakObjectPtr<UClass> Klasse;
	if (!Klasse.IsValid())
	{
		Klasse = LoadClass<UFGItemDescriptor>(nullptr, TEXT("/Game/FactoryGame/Resource/Parts/ResourceSinkCoupon/Desc_ResourceSinkCoupon.Desc_ResourceSinkCoupon_C"));
	}
	return Klasse.Get();
}

int32 UTDEinsatzSubsystem::FPImInventar() const
{
	const UFGInventoryComponent* Inventar = SpielerInventar(GetWorld());
	UClass* FP = FPKlasse();
	return Inventar && FP ? Inventar->GetNumItems(FP) : 0;
}

int32 UTDEinsatzSubsystem::GibOffeneFP(int32 Hoechstens, bool bAbheben)
{
	TD_NUR_SERVER(0)
	// 0.14 (E5, Marius 25.11.: "Depot am Kern, jeder hebt ab"): mit Mitspielern bleibt der Lohn am Kern, bis jemand abhebt
	if (TDNetz::DepotModus(this) && !bAbheben)
	{
		return 0;
	}
	ATDDefenseCore* Kern = mKern.Get();
	UFGInventoryComponent* Inventar = SpielerInventar(GetWorld());
	UClass* FP = FPKlasse();
	const int32 Menge = Kern ? FMath::Min(Kern->mFPOffen, Hoechstens) : 0;
	if (!Kern || !Inventar || !FP || Menge <= 0)
	{
		return 0;
	}
	const int32 Gegeben = Inventar->AddStack(FInventoryStack(Menge, FP), true);
	Kern->mFPOffen -= Gegeben;
	if (bAbheben)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Depot: %s hebt %d Festplatten ab, %d bleiben am Kern"), *TDNetz::Name(TDNetz::Akteur(this)), Gegeben, Kern->mFPOffen);
	}
	return Gegeben;
}

int32 UTDEinsatzSubsystem::GibOffeneCoupons(int32 Hoechstens, bool bAbheben)
{
	TD_NUR_SERVER(0)
	if (TDNetz::DepotModus(this) && !bAbheben)
	{
		return 0;
	}
	ATDDefenseCore* Kern = mKern.Get();
	UFGInventoryComponent* Inventar = SpielerInventar(GetWorld());
	UClass* Coupon = CouponKlasse();
	const int32 Menge = Kern ? FMath::Min(Kern->mEinsatzPunkte, Hoechstens) : 0;
	if (!Kern || !Inventar || !Coupon || Menge <= 0)
	{
		return 0;
	}
	const int32 Gegeben = Inventar->AddStack(FInventoryStack(Menge, Coupon), true);
	Kern->mEinsatzPunkte -= Gegeben;
	if (bAbheben)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Depot: %s hebt %d Coupons ab, %d bleiben am Kern"), *TDNetz::Name(TDNetz::Akteur(this)), Gegeben, Kern->mEinsatzPunkte);
	}
	else if (Gegeben > 0)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Coupons: %d ins Inventar, %d warten am Kern, Konto %d"), Gegeben, Kern->mEinsatzPunkte, Konto());
	}
	return Gegeben;
}

int32 UTDEinsatzSubsystem::TauscheAlteKampfdaten()
{
	TD_NUR_SERVER(0)
	ATDDefenseCore* Kern = mKern.Get();
	UFGInventoryComponent* Inventar = SpielerInventar(GetWorld());
	UClass* Alt = LoadClass<UFGItemDescriptor>(nullptr, TEXT("/FicsitTD/Items/Desc_TD_Kampfdaten.Desc_TD_Kampfdaten_C"));
	const int32 Anzahl = Inventar && Alt ? Inventar->GetNumItems(Alt) : 0;
	if (!Kern || Anzahl <= 0)
	{
		return 0;
	}
	Inventar->Remove(Alt, Anzahl);
	Kern->mFPOffen += Anzahl;
	GibOffeneFP();
	UE_LOG(LogFicsitTD, Log, TEXT("Umstellung 0.10: %d FICSIT-Kampfdaten gegen Festplatten getauscht (%d im Inventar, %d warten)"), Anzahl, FPImInventar(), Kern->mFPOffen);
	Melde(TD_ZWEI(TDF(TEXT("Umstellung: %d FICSIT-Kampfdaten sind jetzt Festplatten."), TEXT("Conversion: %d FICSIT Combat Data are now Hard Drives."), Anzahl)));
	return Anzahl;
}

/** Coupons abbuchen: zuerst aus dem Inventar, Rest von den am Kern wartenden. Vorher Konto() pruefen */
static void NimmCoupons(const UWorld* World, ATDDefenseCore* Kern, int32 Preis)
{
	UFGInventoryComponent* Inventar = SpielerInventar(World);
	UClass* Coupon = UTDEinsatzSubsystem::CouponKlasse();
	// 0.14 (E5, Marius 26.11. abends): auch mit Mitspielern zahlt zuerst das eigene Inventar des Kaeufers (was er abgehoben
	// hat), der Rest kommt aus dem Depot am Kern. Dieselbe Reihenfolge wie allein (dort: Inventar, dann die wartenden Coupons).
	const int32 AusInventar = Inventar && Coupon ? FMath::Min(Preis, Inventar->GetNumItems(Coupon)) : 0;
	if (AusInventar > 0)
	{
		Inventar->Remove(Coupon, AusInventar);
	}
	const int32 AusKern = Kern ? FMath::Min(Preis - AusInventar, Kern->mEinsatzPunkte) : 0;
	if (Kern)
	{
		Kern->mEinsatzPunkte -= AusKern;
	}
	if (Kern && TDNetz::DepotModus(World))
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Depot: %s zahlt %d Coupons, davon %d aus dem eigenen Inventar und %d aus dem Depot (%d bleiben am Kern)"),
			*TDNetz::Name(TDNetz::Akteur(World)), Preis, AusInventar, AusKern, Kern->mEinsatzPunkte);
	}
}

static bool RezeptVerfuegbar(UWorld* World, const TCHAR* Pfad)
{
	AFGRecipeManager* Rezepte = AFGRecipeManager::Get(World);
	UClass* Rezept = LoadClass<UFGRecipe>(nullptr, Pfad);
	return Rezepte && Rezept && Rezepte->IsRecipeAvailable(Rezept);
}

void UTDEinsatzSubsystem::GibEP(int32 Punkte, const TCHAR* Grund)
{
	TD_NUR_SERVER()
	ATDDefenseCore* Kern = mKern.Get();
	if (!mAktiv || !Kern || Punkte <= 0)
	{
		return;
	}
	Kern->mEinsatzPunkte += Punkte;
	GibOffeneCoupons();
	UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: +%d EP (%s), Konto %d EP"), Punkte, Grund, Konto());
}

int32 UTDEinsatzSubsystem::Konto() const
{
	const ATDDefenseCore* Kern = mKern.Get();
	const UFGInventoryComponent* Inventar = SpielerInventar(GetWorld());
	UClass* Coupon = CouponKlasse();
	return (Kern ? Kern->mEinsatzPunkte : 0) + (Inventar && Coupon ? Inventar->GetNumItems(Coupon) : 0);
}

int32 UTDEinsatzSubsystem::LevelGutschrift() const
{
	const ATDDefenseCore* Kern = mKern.Get();
	return mAktiv && Kern ? FMath::Max(0, Kern->mGutschriftLevel) : 0;
}

FString UTDEinsatzSubsystem::ZahleEP(int32 Preis, const FString& Posten, bool bAuchInWelle, bool bTurmlevel)
{
	TD_NUR_SERVER(FString(TEXT("Client")))
	ATDDefenseCore* Kern = mKern.Get();
	// 0.12-dev (Marius 15.11.): im Freien Spiel mit Abwehr bezahlt man Turmlevel mit Coupons aus dem AWESOME-Sink
	const bool bAbwehr = !mAktiv && UTDKernplatz::IstAbwehr(this);
	if (!bAbwehr && (!mAktiv || !Kern))
	{
		return TDT(TEXT("Nur im Einsatz."), TEXT("Only during an operation."));
	}
	const UTDWaveSubsystem* Waves = GetWorld()->GetSubsystem<UTDWaveSubsystem>();
	// 16.11. (Nachpruefung, Marius): im Endlos-Modus gibt es keine Bausperre - Turmlevel auch in der Welle
	if (!bAuchInWelle && Waves && Waves->LaeuftWelle() && !Waves->IstEndlos())
	{
		return TDT(TEXT("Nur in der Bauphase."), TEXT("Only in the build phase."));
	}
	// 02.12.2026 (Bonus-Karte Ausbau): eine Level-Gutschrift zahlt Turmlevel zuerst, der Rest kommt aus den Coupons
	const int32 Gutschrift = bTurmlevel && Kern && mAktiv ? FMath::Clamp(Kern->mGutschriftLevel, 0, Preis) : 0;
	if (Konto() < Preis - Gutschrift)
	{
		return TDF(TEXT("Zu wenig FICSIT-Coupons: %d Coupons nötig, Konto %d Coupons."), TEXT("Not enough FICSIT Coupons: %d Coupons needed, balance %d Coupons."), Preis - Gutschrift, Konto());
	}
	if (Gutschrift > 0)
	{
		Kern->mGutschriftLevel -= Gutschrift;
		UE_LOG(LogFicsitTD, Log, TEXT("Bonus: Level-Gutschrift zahlt %d von %d Coupons (%s), Rest der Gutschrift %d"), Gutschrift, Preis, *Posten, Kern->mGutschriftLevel);
	}
	NimmCoupons(GetWorld(), Kern, Preis - Gutschrift);
	if (UTDLaufProtokoll* Lauf = UTDLaufProtokoll::Get(this))
	{
		Lauf->Kauf(Posten, Preis);
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: %s fuer %d EP, Konto %d EP"), *Posten, Preis, Konto());
	return FString();
}

void UTDEinsatzSubsystem::MerkeTurmErbe(const FString& Turm, int32 Kills, int32 Level)
{
	ATDDefenseCore* Kern = mKern.Get();
	if (!mAktiv || !Kern)
	{
		return;
	}
	// 0.63: "Typ|Abschuesse|L<Level>" (vorher "Typ|Abschuesse|R|F|S|Sp")
	Kern->mTurmErbe.Add(FString::Printf(TEXT("%s|%d|L%d"), *Turm, Kills, Level));
	UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: %s abgerissen, Level %d fuer den naechsten gemerkt (%d Abschuesse)"), *Turm, Level, Kills);
	Melde(TD_ZWEI(TDF(TEXT("%s abgerissen: Der nächste neu gebaute %s übernimmt sein Level %d."), TEXT("%s dismantled: the next %s you build inherits its level %d."),
		*TDAnzeige(Turm), *TDAnzeige(Turm), Level)));
}

/** Level aus einem Erbe-Eintrag; alte Eintraege (R|F|S) wie beim Laden umrechnen: hoechste Stufe + 1 */
static int32 ErbeLevel(const TArray<FString>& Teile)
{
	if (Teile.Num() >= 3 && Teile[2].StartsWith(TEXT("L")))
	{
		return FMath::Clamp(FCString::Atoi(*Teile[2].Mid(1)), 1, 5);
	}
	if (Teile.Num() >= 5)
	{
		return FMath::Clamp(1 + FMath::Max3(FCString::Atoi(*Teile[2]), FCString::Atoi(*Teile[3]), FCString::Atoi(*Teile[4])), 1, 4);
	}
	return 1;
}

bool UTDEinsatzSubsystem::HoleTurmErbe(const FString& Turm, int32& Kills, int32& Level)
{
	ATDDefenseCore* Kern = mKern.Get();
	if (!mAktiv || !Kern)
	{
		return false;
	}
	// das wertvollste Erbe dieses Typs zuerst
	int32 Bester = INDEX_NONE, BestWert = -1;
	for (int32 i = 0; i < Kern->mTurmErbe.Num(); ++i)
	{
		TArray<FString> Teile;
		Kern->mTurmErbe[i].ParseIntoArray(Teile, TEXT("|"), false);
		if (Teile.Num() >= 3 && Teile[0] == Turm)
		{
			const int32 Wert = FCString::Atoi(*Teile[1]) + 100000 * ErbeLevel(Teile);
			if (Wert > BestWert)
			{
				BestWert = Wert;
				Bester = i;
			}
		}
	}
	if (Bester == INDEX_NONE)
	{
		return false;
	}
	TArray<FString> Teile;
	Kern->mTurmErbe[Bester].ParseIntoArray(Teile, TEXT("|"), false);
	Kills = FCString::Atoi(*Teile[1]);
	Level = ErbeLevel(Teile);
	Kern->mTurmErbe.RemoveAt(Bester);
	return true;
}

FTDZwei UTDEinsatzSubsystem::SpielerWirkung(const FTDSpielerPosten& P, int32 Menge)
{
	// A6 E7: Festplatten aus dem Inventar gegen Coupons (nie mehr als vorhanden)
	if (P.Art == 4)
	{
		UFGInventoryComponent* Inventar = SpielerInventar(GetWorld());
		UClass* FP = FPKlasse();
		const int32 Weg = Inventar && FP ? FMath::Min(Menge, Inventar->GetNumItems(FP)) : 0;
		const int32 Lohn = Weg * FMath::Max(0, TDBalance::Ganz(TEXT("Einsatz.Laden.Festplatte.Rueckgabe"), 12));
		if (Weg > 0)
		{
			Inventar->Remove(FP, Weg);
			GibEP(Lohn, TEXT("Festplatte abgegeben"));
		}
		UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: Festplattenabgabe %d von %d Stueck, +%d Coupons, Festplatten im Inventar %d"), Weg, Menge, Lohn, FPImInventar());
		return Weg > 0
			? TD_ZWEI(TDF(TEXT("Abgegeben: %d Festplatte(n), +%d Coupons."), TEXT("Returned: %d Hard Drive(s), +%d Coupons."), Weg, Lohn))
			: TD_ZWEI(TDT(TEXT("Keine Festplatte im Inventar, nichts abgegeben."), TEXT("No Hard Drive in your inventory, nothing returned.")));
	}
	if (P.Art == 3)
	{
		ATDDefenseCore* Kern = mKern.Get();
		if (!Kern)
		{
			return FTDZwei();
		}
		const float Geheilt = Kern->HealTD(Kern->GetTDMaxHealth() * Menge / 100.f);
		UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: Kern repariert +%.0f LP, jetzt %.0f/%.0f"), Geheilt, Kern->GetTDHealth(), Kern->GetTDMaxHealth());
		return TD_ZWEI(TDF(TEXT("Kern +%.0f LP, jetzt %.0f %%."), TEXT("Core +%.0f HP, now %.0f %%."), Geheilt, 100.f * Kern->GetTDHealth() / FMath::Max(Kern->GetTDMaxHealth(), 1.f)));
	}
	if (P.Art == 1 || P.Art == 2)
	{
		AFGUnlockSubsystem* Freischaltung = AFGUnlockSubsystem::Get(GetWorld());
		if (!Freischaltung)
		{
			return TD_ZWEI(TDT(TEXT("(Freischaltung nicht erreichbar)"), TEXT("(unlocks not available)")));
		}
		if (P.Art == 1)
		{
			Freischaltung->UnlockInventorySlots(Menge);
			return TD_ZWEI(TDF(TEXT("+%d Inventarplätze, jetzt %d."), TEXT("+%d inventory slots, now %d."), Menge, Freischaltung->GetNumTotalInventorySlots()));
		}
		Freischaltung->UnlockArmEquipmentSlots(Menge);
		return TD_ZWEI(TDF(TEXT("+%d Handplatz, jetzt %d."), TEXT("+%d hand slot, now %d."), Menge, Freischaltung->GetNumTotalArmEquipmentSlots()));
	}
	TMap<UClass*, int32> Item;
	if (UClass* Klasse = LoadClass<UFGItemDescriptor>(nullptr, P.Item))
	{
		Item.Add(Klasse, Menge);
	}
	// 21.11. (C14): der Zuender kam ohne Nobelisken - ohne Werfer-Forschung und Stahl-/Pulverkette gab es keine
	const int32 Beigabe = P.Beigabe ? TDBalance::Ganz(FString::Printf(TEXT("Einsatz.Laden.%s.Beigabe"), P.Key), P.BeigabeMenge) : 0;
	if (Beigabe > 0)
	{
		if (UClass* Klasse = LoadClass<UFGItemDescriptor>(nullptr, P.Beigabe))
		{
			Item.FindOrAdd(Klasse) += Beigabe;
		}
	}
	if (!Item.Num())
	{
		return TD_ZWEI(TDT(TEXT("(Ausrüstung nicht gefunden)"), TEXT("(equipment not found)")));
	}
	FTDZwei Erhalten;
	GibMaterial(Item, &Erhalten);
	return TD_ZWEI(TDT(TEXT("Erhalten: "), TEXT("Received: ")) + Erhalten.Jetzt() + TEXT("."));
}

bool UTDEinsatzSubsystem::SpielerPostenSichtbar(const FTDSpielerPosten& P) const
{
	// 02.12. (Marius): Inventarplaetze weder im Kern-Laden noch im AWESOME-Shop - jeder Einsatz startet mit +30 (GibStartInventar).
	// Eintrag und Balance-Schluessel bleiben fuer alte Spielstaende (Kaufzaehler mKontingentGekauft).
	if (P.Art == 1)
	{
		return false;
	}
	// Nobelisken nur mit dem Zuender (sonst lassen sie sich nicht werfen)
	if (FCString::Strcmp(P.Key, TEXT("Nobelisken")) == 0)
	{
		const ATDDefenseCore* Kern = mKern.Get();
		const int32* Zuender = Kern ? Kern->mKontingentGekauft.Find(TEXT("Nobelisken-Zünder")) : nullptr;
		return Zuender && *Zuender > 0;
	}
	// Klingenlaeufer stehen seit 18.11. im Startkit; der Laden bietet sie nur als Ersatz an, wenn der Spieler keine mehr hat
	if (FCString::Strcmp(P.Key, TEXT("Klingenläufer")) == 0)
	{
		const UWorld* World = GetWorld();
		const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		const AFGCharacterPlayer* Spieler = PC ? Cast<AFGCharacterPlayer>(PC->GetPawn()) : nullptr;
		UClass* Laeufer = LoadClass<UFGItemDescriptor>(nullptr, P.Item);
		if (!Spieler || !Laeufer)
		{
			return true;
		}
		if (Spieler->GetInventory() && Spieler->GetInventory()->HasItems(Laeufer, 1))
		{
			return false;
		}
		for (uint8 Platz = uint8(EEquipmentSlot::ES_ARMS); Platz < uint8(EEquipmentSlot::ES_MAX); ++Platz)
		{
			const UFGInventoryComponentEquipment* Ausruestung = Spieler->GetEquipmentSlot(EEquipmentSlot(Platz));
			if (Ausruestung && Ausruestung->HasItems(Laeufer, 1))
			{
				return false;
			}
		}
	}
	return true;
}

FString FTDLadenZeile::KategorieName(int32 Index)
{
	switch (Index)
	{
	case 0:  return TDT(TEXT("Türme"), TEXT("Turrets"));
	case 1:  return TDT(TEXT("Verteidigung"), TEXT("Defense"));
	case 2:  return TDT(TEXT("Produktion"), TEXT("Production"));
	case 3:  return TDT(TEXT("Strom"), TEXT("Power"));
	case 4:  return TDT(TEXT("Logistik"), TEXT("Logistics"));
	default: return TDT(TEXT("Pionier und Kern"), TEXT("Pioneer and Core"));
	}
}

/** 0.9.6 (Marius 11.11.: "je mehr Gebaeude, umso unstrukturierter"): Abschnitt je Laden-Eintrag */
static int32 LadenKategorie(const FString& Key)
{
	static const TCHAR* Strom[] = { TEXT("Biomassegenerator"), TEXT("Kohlekraftwerk"), TEXT("Treibstoffkraftwerk"), TEXT("Atomkraftwerk") };
	static const TCHAR* Logistik[] = { TEXT("Lager"), TEXT("Splitter"), TEXT("Verbinder"), TEXT("Fluessigkeitspuffer") };
	if (IstLadenTurm(Key))   return 0;
	if (IstLadenAbwehr(Key)) return 1;
	for (const TCHAR* K : Strom)    { if (Key == K) return 3; }
	for (const TCHAR* K : Logistik) { if (Key == K) return 4; }
	return SpielerFuer(Key) ? 5 : 2;   // Spieler-Posten, sonst Produktion (Miner, Oefen, Maschinen, Pumpen)
}

TArray<FTDLadenZeile> UTDEinsatzSubsystem::LadenZeilen() const
{
	TArray<FTDLadenZeile> Zeilen;
	const ATDDefenseCore* Kern = mKern.Get();
	for (const FTDLadenEintrag& E : LadenListe)
	{
		// 0.72.1: Panzersperre entfernt (Eintrag bleibt fuer das Kontingent gebauter Sperren alter Spielstaende)
		// 0.12 E4: Festplatte nur im AWESOME-Shop
		if (FCString::Strcmp(E.Key, TEXT("Panzersperre")) == 0 || FCString::Strcmp(E.Key, TEXT("Festplatte")) == 0 || FCString::Strcmp(E.Key, TEXT("Festplattenabgabe")) == 0
			|| LadenAufKartenGesperrt(GetWorld(), E.Key))   // 06.12. (K7): auf Karten kein Abschnitt Verteidigung
		{
			continue;
		}
		FTDLadenZeile Z;
		Z.Key = E.Key;
		Z.Paket = LadenPaket(E);
		Z.bVerfuegbar = RezeptVerfuegbar(GetWorld(), E.Rezept);
		Z.Grundpreis = LadenGrundpreis(GetWorld(), E);
		Z.Aufschlag = LadenAufschlag(E);
		Z.Gekauft = Kern ? GekauftKaeufer(E.Key) : 0;   // 30.11. L3: Ausruestung je Spieler
		Z.Preis = Z.PreisNach(0);
		Z.Symbol = Symbol(E.Key);
		Z.Kategorie = LadenKategorie(E.Key);
		if (const FTDSpielerPosten* SP = SpielerFuer(E.Key))
		{
			Z.Einheit = SP->Art == 1 ? TDT(TEXT("Inventarplätze"), TEXT("inventory slots")) : SP->Art == 2 ? TDT(TEXT("Handplatz"), TEXT("hand slot"))
				: SP->Art == 3 ? TDT(TEXT("% Kern-LP"), TEXT("% Core HP")) : SP->Art == 4 ? TDT(TEXT("Festplatte"), TEXT("Hard Drive")) : SP->Max == 0 ? TDT(TEXT("Stück"), TEXT("pcs")) : TDT(TEXT("Ausrüstung"), TEXT("equipment"));
			Z.Max = SpielerMax(*SP);
			// Marius 03.11.2026: eine gekaufte Waffe noch einmal anzubieten ergibt keinen Sinn
			if (Z.Max > 0 && Z.Gekauft >= Z.Max)
			{
				continue;
			}
			if (SP->Art == 3 && (!Kern || Kern->GetTDHealth() >= Kern->GetTDMaxHealth() - 1.f))
			{
				continue;
			}
			if (!SpielerPostenSichtbar(*SP))
			{
				continue;
			}
		}
		Zeilen.Add(Z);
	}
	// Erforschtes zuerst
	Zeilen.StableSort([](const FTDLadenZeile& A, const FTDLadenZeile& B) { return A.bVerfuegbar && !B.bVerfuegbar; });
	return Zeilen;
}

TArray<FTDKontingentZeile> UTDEinsatzSubsystem::KontingentZeilen()
{
	TArray<FTDKontingentZeile> Zeilen;
	if (!TDNetz::IstClient(this))   // 0.14 (E4): beim Mitspieler zaehlt der Server
	{
		ZaehleNeu();
	}
	TSet<FString> Gezeigt;
	auto Neu = [&](const FString& Key)
	{
		if (Gezeigt.Contains(Key) || SpielerFuer(Key))
		{
			return;
		}
		Gezeigt.Add(Key);
		FTDKontingentZeile Z;
		Z.Key = Key;
		Z.Belegt = Belegt(Key);
		Z.Grenze = Grenze(Key);
		Z.Symbol = Symbol(Key);
		if (Z.Grenze > 0 || Z.Belegt > 0)
		{
			Zeilen.Add(Z);
		}
	};
	for (const TPair<const TCHAR*, int32>& Eintrag : StartKontingent)
	{
		Neu(Eintrag.Key);
	}
	if (const ATDDefenseCore* Kern = mKern.Get())
	{
		for (const TPair<FString, int32>& Kauf : Kern->mKontingentGekauft)
		{
			Neu(Kauf.Key);
		}
	}
	return Zeilen;
}

void UTDEinsatzSubsystem::ZeigeHud()
{
	if (mHud && mHud->IsInViewport())
	{
		return;
	}
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !PC->IsLocalController())
	{
		// Beim Laden steht der Spieler-Controller noch nicht: kurz spaeter erneut
		FTimerHandle Handle;
		GetWorld()->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateUObject(this, &UTDEinsatzSubsystem::ZeigeHud), 2.f, false);
		return;
	}
	GetWorld()->GetTimerManager().SetTimer(mToDoTimer, FTimerDelegate::CreateUObject(this, &UTDEinsatzSubsystem::AktualisiereToDo), 3.f, true, 0.5f);
	if (AFGPlayerState* PS = PC->GetPlayerState<AFGPlayerState>())
	{
		// To-do-Liste mit Notiz und Rezepten einblenden
		FShoppingListSettings Anzeige = PS->GetShoppingListSettings();
		if (!Anzeige.PrivateTodoListVisibilty || !Anzeige.RecipeListVisibilty)
		{
			Anzeige.PrivateTodoListVisibilty = true;
			Anzeige.RecipeListVisibilty = true;
			PS->SetShoppingListSettings(Anzeige);
		}
	}
	mHud = CreateWidget<UTDHud>(PC, UTDHud::StaticClass());
	if (mHud)
	{
		mHud->AddToViewport(-10);
		// 0.14 (E7): ADA begruesst nach dem Laden einmal mit dem Dienstgrad (jeder Rechner aus seinem eigenen Profil)
		FTimerHandle Gruss;
		TWeakObjectPtr<UTDEinsatzSubsystem> WeakGruss = this;
		GetWorld()->GetTimerManager().SetTimer(Gruss, FTimerDelegate::CreateLambda([WeakGruss]()
		{
			if (UTDEinsatzSubsystem* S = WeakGruss.Get())
			{
				TDDienstakte::Begruesse(S);
			}
		}), 10.f, false);
	}
}

void UTDEinsatzSubsystem::SetzeAbwehrKern(ATDDefenseCore* Kern)
{
	// 0.14 (E3): aus dem Header hierher - dort war ATDDefenseCore je nach Include-Reihenfolge unvollstaendig
	if (!mAktiv)
	{
		mKern = Kern;
	}
}

void UTDEinsatzSubsystem::SetzeHudFuerMitspieler(bool bAn)
{
	// nur fuer Mitspieler: dort gibt es keinen To-do-Takt und keine Einkaufsliste des Einsatzes, nur die Statuszeile
	if (!TDNetz::IstClient(this))
	{
		return;
	}
	const bool bDa = mHud && mHud->IsInViewport();
	if (bAn && !bDa)
	{
		APlayerController* PC = GetWorld()->GetFirstPlayerController();
		if (PC && PC->IsLocalController())
		{
			mHud = CreateWidget<UTDHud>(PC, UTDHud::StaticClass());
			if (mHud)
			{
				mHud->AddToViewport(-10);
				UE_LOG(LogFicsitTD, Log, TEXT("HUD (Mitspieler): Statuszeile eingeblendet"));
				// 0.14 (E7): ADA begruesst nach dem Laden einmal mit dem Dienstgrad (jeder Rechner aus seinem eigenen Profil)
				FTimerHandle Gruss;
				TWeakObjectPtr<UTDEinsatzSubsystem> WeakGruss = this;
				GetWorld()->GetTimerManager().SetTimer(Gruss, FTimerDelegate::CreateLambda([WeakGruss]()
				{
					if (UTDEinsatzSubsystem* S = WeakGruss.Get())
					{
						TDDienstakte::Begruesse(S);
					}
				}), 10.f, false);
			}
		}
	}
	else if (!bAn && mHud)
	{
		mHud->RemoveFromParent();
		mHud = nullptr;
	}
}

void UTDEinsatzSubsystem::VersteckeHud()
{
	GetWorld()->GetTimerManager().ClearTimer(mToDoTimer);
	if (mHud)
	{
		mHud->RemoveFromParent();
		mHud = nullptr;
	}
}

TArray<FString> UTDEinsatzSubsystem::LadenText() const
{
	TArray<FString> Zeilen;
	const ATDDefenseCore* Kern = mKern.Get();
	if (!mAktiv || !Kern)
	{
		Zeilen.Add(TDT(TEXT("Kein Einsatz aktiv."), TEXT("No operation active.")));
		return Zeilen;
	}
	Zeilen.Add(TDF(TEXT("Laden - Konto: %d Coupons"), TEXT("Shop - balance: %d Coupons"), Konto()));
	TArray<FString> Kaufbar, Gesperrt;
	for (const FTDLadenEintrag& E : LadenListe)
	{
		// gestrichen seit 0.72.1, wie in LadenZeilen ausblenden; 02.12.: Inventarplaetze ebenso (Start +30)
		const FTDSpielerPosten* Posten = SpielerFuer(E.Key);
		if (FCString::Strcmp(E.Key, TEXT("Panzersperre")) == 0 || (Posten && Posten->Art == 1) || LadenAufKartenGesperrt(GetWorld(), E.Key))
		{
			continue;
		}
		if (!RezeptVerfuegbar(GetWorld(), E.Rezept))
		{
			Gesperrt.Add(TDAnzeige(E.Key));
			continue;
		}
		const int32 Preis = LadenPreis(GetWorld(), E, GekauftKaeufer(E.Key));
		Kaufbar.Add(FString::Printf(TEXT("%s +%d: %d Coupons"), *TDAnzeige(E.Key), LadenPaket(E), Preis));
	}
	Zeilen.Add(FString::Join(Kaufbar, TEXT(", ")));
	if (Gesperrt.Num() > 0)
	{
		Zeilen.Add(TDT(TEXT("Erst im MAM erforschen: "), TEXT("Research in the MAM first: ")) + FString::Join(Gesperrt, TEXT(", ")));
	}
	return Zeilen;
}

bool UTDEinsatzSubsystem::LadenInWelleZu() const
{
	// 16.11. (Nachpruefung, Marius): im Endlos-Modus ist der Laden auch in der Welle offen.
	// 0.12 (C7): Das Kern-Menue fragte nur "laeuft eine Welle" und sperrte die Knoepfe auch im Endlos.
	const UTDWaveSubsystem* Waves = GetWorld() ? GetWorld()->GetSubsystem<UTDWaveSubsystem>() : nullptr;
	return Waves && Waves->LaeuftWelle() && !Waves->IstEndlos();
}

FString UTDEinsatzSubsystem::Kaufe(const FString& Name, int32 Anzahl)
{
	TD_NUR_SERVER(FString())
	ATDDefenseCore* Kern = mKern.Get();
	if (!mAktiv || !Kern)
	{
		return TDT(TEXT("Kein Einsatz aktiv."), TEXT("No operation active."));
	}
	if (LadenInWelleZu())
	{
		return TDT(TEXT("Während der Welle ist der Laden geschlossen."), TEXT("The shop is closed during a wave."));
	}
	// erst der genaue Name, dann der Anfang (Test 0.56: "Gewehr" traf zuerst "Gewehrturm" - drei Gewehrtuerme statt der Waffe)
	const FTDLadenEintrag* E = nullptr;
	for (const FTDLadenEintrag& Kandidat : LadenListe)
	{
		if (Name.Equals(Kandidat.Key, ESearchCase::IgnoreCase))
		{
			E = &Kandidat;
			break;
		}
	}
	for (const FTDLadenEintrag& Kandidat : LadenListe)
	{
		if (!E && FString(Kandidat.Key).StartsWith(Name, ESearchCase::IgnoreCase))
		{
			E = &Kandidat;
			break;
		}
	}
	if (!E)
	{
		return TDF(TEXT("Unbekannt: %s (Liste: /td laden)"), TEXT("Unknown: %s (list: /td laden)"), *Name);
	}
	// 0.12 E4.1: Pruefen, Preis und Wirkung getrennt - der AWESOME-Shop nutzt dieselben Funktionen (TDShop.cpp)
	if (FCString::Strcmp(E->Key, TEXT("Festplatte")) == 0 || FCString::Strcmp(E->Key, TEXT("Festplattenabgabe")) == 0)
	{
		return TDT(TEXT("Festplatten gibt es nur im AWESOME-Shop, dort lassen sie sich auch abgeben."), TEXT("Hard Drives are traded only in the AWESOME Shop, where you can also return them."));
	}
	if (KernVerkauftNicht())
	{
		return TDT(TEXT("Der Kern verkauft nicht mehr - gekauft wird im AWESOME-Shop."), TEXT("The Core no longer sells - buy in the AWESOME Shop."));
	}
	FString Grund;
	if (!KaufErlaubt(E->Key, Grund))
	{
		return Grund;
	}
	const int32 Bisher = GekauftKaeufer(E->Key);   // 30.11. L3: Ausruestung je Spieler
	const FTDSpielerPosten* SP = SpielerFuer(E->Key);
	int32 Gekauft = 0, Kosten = 0;
	for (int32 i = 0; i < FMath::Max(1, Anzahl); ++i)
	{
		if (SP && SpielerMax(*SP) > 0 && Bisher + Gekauft >= SpielerMax(*SP))
		{
			break;
		}
		const int32 Preis = LadenPreis(GetWorld(), *E, Bisher + Gekauft);
		if (Konto() < Kosten + Preis)
		{
			break;
		}
		Kosten += Preis;
		++Gekauft;
	}
	if (Gekauft == 0)
	{
		return TDF(TEXT("Zu wenig FICSIT-Coupons (Konto %d Coupons)."), TEXT("Not enough FICSIT Coupons (balance %d Coupons)."), Konto());
	}
	NimmCoupons(GetWorld(), Kern, Kosten);
	return WirkeKauf(E->Key, Gekauft, Kosten).Jetzt();
}

bool UTDEinsatzSubsystem::KernVerkauftNicht() const
{
	return mAktiv && TDBalance::Wert(TEXT("Einsatz.Shop.KernBisShop"), 1.f) >= 1.f && TDShop::ShopSteht(this);
}

bool UTDEinsatzSubsystem::KaufErlaubt(const FString& Key, FString& OutGrund, int32 Stueck) const
{
	ATDDefenseCore* Kern = mKern.Get();
	const FTDLadenEintrag* E = LadenFuer(Key);
	if (!mAktiv || !Kern)
	{
		OutGrund = TDT(TEXT("Kein Einsatz aktiv."), TEXT("No operation active."));
		return false;
	}
	if (!E)
	{
		OutGrund = TDF(TEXT("Unbekannt: %s (Liste: /td laden)"), TEXT("Unknown: %s (list: /td laden)"), *Key);
		return false;
	}
	// 02.12. (Marius): Inventarplaetze nicht mehr im Laden, jeder Einsatz startet mit mehr Plaetzen (GibStartInventar)
	if (const FTDSpielerPosten* Platz = SpielerFuer(E->Key); Platz && Platz->Art == 1)
	{
		OutGrund = TDF(TEXT("Inventarplätze gibt es nicht mehr im Laden: Jeder Spieler startet mit %d zusätzlichen Plätzen."),
			TEXT("Inventory slots are no longer sold: every player starts with %d extra slots."), StartInventarPlaetze());
		return false;
	}
	if (LadenInWelleZu())
	{
		OutGrund = TDT(TEXT("Während der Welle ist der Laden geschlossen."), TEXT("The shop is closed during a wave."));
		return false;
	}
	// 06.12. (K7, F4): auch Fernruf und alte Warenkoerbe - auf Karten keine Mauern und keine Stuetzbauten
	if (LadenAufKartenGesperrt(GetWorld(), E->Key))
	{
		OutGrund = TDF(TEXT("%s gibt es auf Karten nicht (Mauern und Stützbauten sind dort gesperrt)."), TEXT("%s is not available on maps (walls and support buildings are locked there)."), *TDAnzeige(E->Key));
		return false;
	}
	if (!RezeptVerfuegbar(GetWorld(), E->Rezept))
	{
		OutGrund = TDF(TEXT("%s ist noch nicht erforscht (MAM)."), TEXT("%s is not researched yet (MAM)."), *TDAnzeige(E->Key));
		return false;
	}
	const int32 Bisher = GekauftKaeufer(E->Key);   // 30.11. L3: Ausruestung je Spieler
	const FTDSpielerPosten* SP = SpielerFuer(E->Key);
	if (SP && SpielerMax(*SP) > 0 && Bisher >= SpielerMax(*SP))
	{
		OutGrund = TDF(TEXT("%s: schon %d von %d gekauft."), TEXT("%s: already bought %d of %d."), *TDAnzeige(E->Key), Bisher, SpielerMax(*SP));
		return false;
	}
	// 30.11. (Gegencheck 0.14 L2): der AWESOME-Shop fragte nur "schon voll?" - zwei Jetpacks im selben Korb gingen bei Hoechstzahl 1 durch
	if (SP && SpielerMax(*SP) > 0 && Bisher + FMath::Max(1, Stueck) > SpielerMax(*SP))
	{
		OutGrund = TDF(TEXT("%s: höchstens %d Stück, %d im Korb, schon %d gekauft."), TEXT("%s: at most %d, %d in the cart, %d already bought."),
			*TDAnzeige(E->Key), SpielerMax(*SP), Stueck, Bisher);
		return false;
	}
	// 21.11. (C9, C14): Klingenlaeufer nur als Ersatz, Nobelisken erst mit dem Zuender
	if (SP && !SpielerPostenSichtbar(*SP))
	{
		OutGrund = FCString::Strcmp(SP->Key, TEXT("Nobelisken")) == 0
			? TDT(TEXT("Nobelisken gibt es im Laden erst mit dem Nobelisken-Zünder."), TEXT("Nobelisks are sold only once you have the Nobelisk Detonator."))
			: TDF(TEXT("%s hast du schon."), TEXT("You already have %s."), *TDAnzeige(E->Key));
		return false;
	}
	// A6 E7: Abgabe nur mit einer Festplatte im Inventar
	if (SP && SP->Art == 4 && FPImInventar() < 1)
	{
		OutGrund = TDT(TEXT("Keine Festplatte im Inventar."), TEXT("No Hard Drive in your inventory."));
		return false;
	}
	// 0.11 (Gegencheck Einsatz A7): nach der Niederlage kostete die Reparatur Coupons und heilte nichts
	if (SP && SP->Art == 3 && (Kern->mLaufEnde != 0 || Kern->GetTDHealth() <= 0.f))
	{
		OutGrund = TDT(TEXT("Der Lauf ist vorbei - der Kern lässt sich nicht mehr reparieren."), TEXT("The run is over - the Core can no longer be repaired."));
		return false;
	}
	if (SP && SP->Art == 3 && Kern->GetTDHealth() >= Kern->GetTDMaxHealth() - 1.f)
	{
		OutGrund = TDT(TEXT("Der Kern ist unbeschädigt."), TEXT("The Core is undamaged."));
		return false;
	}
	return true;
}

TArray<FString> UTDEinsatzSubsystem::LadenSchluessel()
{
	TArray<FString> Keys;
	for (const FTDLadenEintrag& E : LadenListe)
	{
		if (FCString::Strcmp(E.Key, TEXT("Panzersperre")) != 0)
		{
			Keys.Add(E.Key);
		}
	}
	return Keys;
}

int32 UTDEinsatzSubsystem::GrundpreisFuer(const FString& Key)
{
	const FTDLadenEintrag* E = LadenFuer(Key);
	return E ? LadenPreis(nullptr, *E, 0) : 0;
}

bool UTDEinsatzSubsystem::ShopSichtbar(const FString& Key) const
{
	const ATDDefenseCore* Kern = mKern.Get();
	const FTDLadenEintrag* E = LadenFuer(Key);
	if (!mAktiv || !Kern || !E || FCString::Strcmp(E->Key, TEXT("Panzersperre")) == 0 || !RezeptVerfuegbar(GetWorld(), E->Rezept) || LadenAufKartenGesperrt(GetWorld(), E->Key))
	{
		return false;
	}
	if (const FTDSpielerPosten* SP = SpielerFuer(E->Key))
	{
		if (SpielerMax(*SP) > 0 && (TDJeSpieler(*SP) ? TDAlleHabenMax(GetWorld(), Kern, *SP) : Kern->mKontingentGekauft.FindRef(E->Key) >= SpielerMax(*SP)))
		{
			return false;
		}
		if (SP->Art == 3 && (Kern->mLaufEnde != 0 || Kern->GetTDHealth() >= Kern->GetTDMaxHealth() - 1.f))
		{
			return false;
		}
		return SpielerPostenSichtbar(*SP);
	}
	return true;
}

int32 UTDEinsatzSubsystem::PreisFuer(const FString& Key, int32 Anzahl) const
{
	const ATDDefenseCore* Kern = mKern.Get();
	const FTDLadenEintrag* E = LadenFuer(Key);
	if (!E)
	{
		return 0;
	}
	const int32 Bisher = Kern ? GekauftKaeufer(E->Key) : 0;   // 30.11. L3: Ausruestung je Spieler
	int32 Summe = 0;
	for (int32 i = 0; i < FMath::Max(1, Anzahl); ++i)
	{
		Summe += LadenPreis(GetWorld(), *E, Bisher + i);
	}
	return Summe;
}

FTDZwei UTDEinsatzSubsystem::WirkeKauf(const FString& Key, int32 Gekauft, int32 Kosten)
{
	TD_NUR_SERVER(FTDZwei())
	ATDDefenseCore* Kern = mKern.Get();
	const FTDLadenEintrag* E = LadenFuer(Key);
	if (!Kern || !E || Gekauft <= 0)
	{
		return FTDZwei();
	}
	// 23.11. (Gegencheck 0.13): Festplatte abgeben zaehlt nur Stuecke, die wirklich im Inventar lagen (keine Scheinkaeufe im Laufprotokoll)
	if (FCString::Strcmp(E->Key, TEXT("Festplattenabgabe")) == 0)
	{
		Gekauft = FMath::Min(Gekauft, FPImInventar());
		if (Gekauft <= 0)
		{
			return TD_ZWEI(TDT(TEXT("Keine Festplatte im Inventar, nichts abgegeben."), TEXT("No Hard Drive in your inventory, nothing returned.")));
		}
	}
	// 30.11. (Gegencheck 0.14 L3): Ausruestung je Spieler - der Preis folgt dem Stand des Kaeufers, ein Mitspieler zaehlt zusaetzlich unter seiner Kennung
	const FTDSpielerPosten* SPJe = SpielerFuer(E->Key);
	const bool bJeSpieler = SPJe && TDJeSpieler(*SPJe);
	const int32 VorKaeufer = GekauftKaeufer(E->Key);
	int32& Bisher = Kern->mKontingentGekauft.FindOrAdd(E->Key);
	for (int32 i = 0; i < Gekauft; ++i)
	{
		if (UTDLaufProtokoll* Lauf = UTDLaufProtokoll::Get(this))
		{
			Lauf->Kauf(E->Key, LadenPreis(GetWorld(), *E, bJeSpieler ? VorKaeufer + i : Bisher));
		}
		++Bisher;
	}
	if (bJeSpieler && TDNetz::HatAkteur())
	{
		const APlayerController* Kaeufer = TDNetz::Akteur(this);
		if (Kaeufer && !Kaeufer->IsLocalController())
		{
			Kern->mGekauftMit.FindOrAdd(TDNetz::Kennung(Kaeufer) + TEXT("|") + E->Key) += Gekauft;
			UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: %s kauft %s (je Spieler, jetzt %d von %d, Trupp %d)"), *TDNetz::Name(Kaeufer), E->Key,
				VorKaeufer + Gekauft, SpielerMax(*SPJe), Bisher);
		}
	}
	mBelegtZeit = -1.f;
	// 0.12 E4: naechster Preis auch im AWESOME-Shop (Kauf am Kern oder im Shop)
	TDShop::SetzePreise(this);
	if (const FTDSpielerPosten* SP = SpielerFuer(E->Key))
	{
		const FTDZwei Wirkung = SpielerWirkung(*SP, Gekauft * LadenPaket(*E));   // einmal ausfuehren, dann nur noch lesen (TD_ZWEI)
		if (SP->Art == 4)
		{
			return TD_ZWEI(TDF(TEXT("%s Konto %d Coupons."), TEXT("%s Balance %d Coupons."), *Wirkung.Jetzt(), Konto()));
		}
		return TD_ZWEI(TDF(TEXT("Gekauft: %s für %d Coupons. %s Konto %d Coupons."), TEXT("Bought: %s for %d Coupons. %s Balance %d Coupons."),
			*TDAnzeige(E->Key), Kosten, *Wirkung.Jetzt(), Konto()));
	}
	// Mit dem Kontingent kommt das Baumaterial (Marius 02.11.: sonst fehlte es z. B. fuer Mauern und Miner)
	TMap<UClass*, int32> Material;
	SammleBaumaterial(E->Key, Gekauft * LadenPaket(*E), Material);
	FTDZwei MaterialText;
	if (Material.Num())
	{
		GibMaterial(Material, &MaterialText);
	}
	// 02.12.2026 (Bonus-Karte Ausbau "Kontingent-Gutschrift"): Kontingent-Kaeufe werden aus der Gutschrift erstattet - gleich fuer
	// Kern-Menue, /td kaufe und AWESOME-Shop (alle gehen hier durch). Erstattet wird ins Depot bzw. Inventar wie jeder Lohn.
	FTDZwei Erstattet;
	const bool bKontingent = !FString(E->Key).StartsWith(TEXT("Festplatte"));
	if (bKontingent && Kosten > 0 && Kern->mGutschriftKontingent > 0)
	{
		const int32 Zurueck = FMath::Min(Kosten, Kern->mGutschriftKontingent);
		Kern->mGutschriftKontingent -= Zurueck;
		Kern->mEinsatzPunkte += Zurueck;
		GibOffeneCoupons();
		UE_LOG(LogFicsitTD, Log, TEXT("Bonus: Kontingent-Gutschrift erstattet %d von %d Coupons (%s), Rest der Gutschrift %d"), Zurueck, Kosten, E->Key, Kern->mGutschriftKontingent);
		Erstattet = TD_ZWEI(TDF(TEXT(" Kontingent-Gutschrift: %d Coupons erstattet (Rest %d)."), TEXT(" Quota credit: %d Coupons refunded (%d left)."), Zurueck, Kern->mGutschriftKontingent));
	}
	return TD_ZWEI(TDF(TEXT("Gekauft: %s +%d für %d Coupons. Jetzt %d/%d, Konto %d Coupons.%s%s"), TEXT("Bought: %s +%d for %d Coupons. Now %d/%d, balance %d Coupons.%s%s"),
		*TDAnzeige(E->Key), Gekauft * LadenPaket(*E), Kosten,
		Belegt(E->Key), Grenze(E->Key), Konto(), MaterialText.De.IsEmpty() ? TEXT("") : *(TDT(TEXT(" Material: "), TEXT(" Materials: ")) + MaterialText.Jetzt()), *Erstattet.Jetzt()));
}

FString UTDEinsatzSubsystem::KaufeKorb(const TMap<FString, int32>& Korb)
{
	TD_NUR_SERVER(FString())
	ATDDefenseCore* Kern = mKern.Get();
	if (!mAktiv || !Kern)
	{
		return TDT(TEXT("Kein Einsatz aktiv."), TEXT("No operation active."));
	}
	if (KernVerkauftNicht())
	{
		return TDT(TEXT("Der Kern verkauft nicht mehr - gekauft wird im AWESOME-Shop."), TEXT("The Core no longer sells - buy in the AWESOME Shop."));
	}
	if (LadenInWelleZu())
	{
		return TDT(TEXT("Während der Welle ist der Laden geschlossen."), TEXT("The shop is closed during a wave."));
	}
	int32 Summe = 0;
	TArray<FString> Teile;
	for (const TPair<FString, int32>& Posten : Korb)
	{
		const FTDLadenEintrag* E = LadenFuer(Posten.Key);
		if (!E || Posten.Value <= 0)
		{
			continue;
		}
		if (!RezeptVerfuegbar(GetWorld(), E->Rezept))
		{
			return TDF(TEXT("%s ist noch nicht erforscht (MAM)."), TEXT("%s is not researched yet (MAM)."), *TDAnzeige(E->Key));
		}
		const int32 Gekauft = GekauftKaeufer(E->Key);   // 30.11. L3: Ausruestung je Spieler
		if (const FTDSpielerPosten* SP = SpielerFuer(E->Key))
		{
			if (SpielerMax(*SP) > 0 && Gekauft + Posten.Value > SpielerMax(*SP))
			{
				return TDF(TEXT("%s: höchstens %d (schon %d gekauft)."), TEXT("%s: at most %d (already bought %d)."), *TDAnzeige(E->Key), SpielerMax(*SP), Gekauft);
			}
		}
		for (int32 i = 0; i < Posten.Value; ++i)
		{
			Summe += LadenPreis(GetWorld(), *E, Gekauft + i);
		}
		Teile.Add(FString::Printf(TEXT("%s +%d"), *TDAnzeige(E->Key), Posten.Value * LadenPaket(*E)));
	}
	if (Teile.Num() == 0)
	{
		return TDT(TEXT("Der Warenkorb ist leer."), TEXT("The cart is empty."));
	}
	if (Summe > Konto())
	{
		return TDF(TEXT("Zu wenig FICSIT-Coupons: %d Coupons nötig, Konto %d Coupons."), TEXT("Not enough FICSIT Coupons: %d Coupons needed, balance %d Coupons."), Summe, Konto());
	}
	auto Offen = [Kern]() { int32 N = 0; for (const auto& P : Kern->mMaterialOffen) { N += P.Value; } return N; };
	const int32 OffenVorher = Offen();
	for (const TPair<FString, int32>& Posten : Korb)
	{
		if (Posten.Value > 0 && LadenFuer(Posten.Key))
		{
			Kaufe(Posten.Key, Posten.Value);
		}
	}
	mBelegtZeit = -1.f;
	// Test 0.53: bei vollem Inventar wartete das Baumaterial am Kern, ohne dass das Kern-Menue es sagte
	const int32 Wartet = Offen() - OffenVorher;
	return TDF(TEXT("Gekauft: %s für %d Coupons. Konto %d Coupons.%s"), TEXT("Bought: %s for %d Coupons. Balance %d Coupons.%s"), *FString::Join(Teile, TEXT(", ")), Summe, Konto(),
		Wartet > 0 ? *TDF(TEXT(" Inventar voll: %d Teile Baumaterial warten am Kern, E am Kern holt sie."), TEXT(" Inventory full: %d building materials are waiting at the Core, press E at the Core to collect them."), Wartet) : TEXT(""));
}

static UClass* BauRezeptFuer(const FString& Key)
{
	const FTDLadenEintrag* E = LadenFuer(Key);
	const TCHAR* Pfad = E ? E->Rezept : Key == TEXT("Abwehrkern") ? KernRezeptPfad : nullptr;
	return Pfad ? LoadClass<UFGRecipe>(nullptr, Pfad) : nullptr;
}

UClass* UTDEinsatzSubsystem::BauKlasseFuer(const FString& Key, UClass** OutBeschreibung)
{
	// 02.12.2026 (Strombedarf sichtbar): Spieler-Posten tragen nur ein "ab wann"-Rezept (z. B. Bolzenturm), kein Gebaeude
	if (SpielerFuer(Key))
	{
		return nullptr;
	}
	UClass* Rezept = BauRezeptFuer(Key);
	if (!Rezept)
	{
		return nullptr;
	}
	if (OutBeschreibung)
	{
		const TArray<FItemAmount> Produkte = UFGRecipe::GetProducts(Rezept);
		*OutBeschreibung = Produkte.Num() > 0 ? Produkte[0].ItemClass.Get() : nullptr;
	}
	return AFGBuildable::GetBuildableClassFromRecipe(Rezept).Get();
}

void UTDEinsatzSubsystem::SetzeEinkauf(UFGShoppingListComponent* Liste, UClass* Rezept, int32 Soll)
{
	bool bGefunden = false;
	if (UFGShoppingListObject* Eintrag = Liste->GetShoppingListObjectFromClass(Rezept, bGefunden))
	{
		if (Eintrag->GetAmount() != Soll)
		{
			if (Soll > 0)
			{
				Eintrag->SetAmount(Soll);
			}
			else
			{
				Eintrag->ClearAmount();
			}
		}
		return;
	}
	if (Soll <= 0)
	{
		return;
	}
	// Noch kein Eintrag: die (private) Datenliste ergaenzen und wie nach der Replikation neu aufbauen lassen
	static bool bGemeldet = false;
	FArrayProperty* Daten = FindFProperty<FArrayProperty>(UFGShoppingListComponent::StaticClass(), TEXT("mShoppingListClassEntries"));
	UFunction* Neuaufbau = Liste->FindFunction(TEXT("OnRep_ShoppingListClassEntries"));
	if (Daten && Neuaufbau)
	{
		Daten->ContainerPtrToValuePtr<TArray<FShoppingListClassEntry>>(Liste)->Add(FShoppingListClassEntry(Rezept, Soll));
		Liste->ProcessEvent(Neuaufbau, nullptr);
	}
	if (!bGemeldet)
	{
		bGemeldet = true;
		UE_LOG(LogFicsitTD, Log, TEXT("To-do: Eintrag %s ueber %s angelegt"), *Rezept->GetName(),
			Daten && Neuaufbau ? TEXT("Datenliste + OnRep") : TEXT("NICHTS (Feld/Funktion fehlt)"));
	}
}

static FString TDBauortHinweis(bool bKarte);   // 05.12.2026 (K5), unten bei der Starthilfe

void UTDEinsatzSubsystem::FreigabeShop()
{
	TD_NUR_SERVER()
	// 0.12 E4/E5 (Marius 14.11.: nach Welle 2 der Shop; 0.13, Marius 22.11.: nach Welle 1 - Einsatz.Shop.AbWelle): Rezept geben,
	// sobald die Welle geschafft ist - auch in alten Spielstaenden
	if (!mAktiv)
	{
		return;
	}
	const UTDWaveSubsystem* Waves = GetWorld()->GetSubsystem<UTDWaveSubsystem>();
	const int32 Geschafft = Waves ? (Waves->LaeuftWelle() ? Waves->GetWelle() - 1 : Waves->GetWelle()) : 0;
	AFGRecipeManager* Rezepte = AFGRecipeManager::Get(GetWorld());
	UClass* Rezept = LoadClass<UFGRecipe>(nullptr, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_ResourceSinkShop.Recipe_ResourceSinkShop_C"));
	if (!Rezepte || !Rezept || Geschafft < TDBalance::Ganz(TEXT("Einsatz.Shop.AbWelle"), 1) || Rezepte->IsRecipeAvailable(Rezept))
	{
		return;
	}
	Rezepte->AddAvailableRecipe(Rezept);
	UE_LOG(LogFicsitTD, Log, TEXT("Einstieg: AWESOME-Shop freigegeben nach Welle %d"), Geschafft);
	TDAda::Sage(this, mKern.Get(), TEXT("AufgabeShop"));   // 0.12 E5: ADA mit Stimme, einmal je Kern (mAdaGesagt)
	const bool bKarte = mKern.IsValid() && mKern->IstKartenKern();
	Melde(TD_ZWEI(TDF(TEXT("AUFGABE: Baue den AWESOME-Shop (kostenlos, Baumenü Spezial, %s). Dort kaufst du ab jetzt Kontingente, Ausrüstung und Festplatten. Der Kern verkauft nur noch, bis dein Shop steht."),
		TEXT("TASK: Build the AWESOME Shop (free, build menu Special, %s). From now on you buy quotas, gear and Hard Drives there. The Core only sells until your Shop is built."), *TDBauortHinweis(bKarte))));
}

void UTDEinsatzSubsystem::FreigabeMam()
{
	TD_NUR_SERVER()
	// 22.11. (Handspiel H2): MAM-Rezept nach Einsatz.Mam.AbWelle geben (vorher Startrezept) - auch in alten Spielstaenden
	if (!mAktiv)
	{
		return;
	}
	const UTDWaveSubsystem* Waves = GetWorld()->GetSubsystem<UTDWaveSubsystem>();
	const int32 Geschafft = Waves ? (Waves->LaeuftWelle() ? Waves->GetWelle() - 1 : Waves->GetWelle()) : 0;
	AFGRecipeManager* Rezepte = AFGRecipeManager::Get(GetWorld());
	UClass* Rezept = LoadClass<UFGRecipe>(nullptr, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_Mam.Recipe_Mam_C"));
	if (!Rezepte || !Rezept || Geschafft < TDBalance::Ganz(TEXT("Einsatz.Mam.AbWelle"), 2) || Rezepte->IsRecipeAvailable(Rezept))
	{
		return;
	}
	Rezepte->AddAvailableRecipe(Rezept);
	UE_LOG(LogFicsitTD, Log, TEXT("Einstieg: MAM freigegeben nach Welle %d"), Geschafft);
}

void UTDEinsatzSubsystem::GibStartInventar(TArray<FString>* Meldungen)
{
	TD_NUR_SERVER()
	// 02.12. (Marius, "Inventar +30 ab Start, Inventarplaetze raus aus dem Shop"). Das Spiel fuehrt die Zahl der Inventarplaetze
	// einmal je Welt (AFGUnlockSubsystem, wie die HUB-Meilensteine) und gibt sie jedem Spieler, auch spaeter beitretenden.
	// Gezaehlt wird, was FicsitTD hier schon gegeben hat (mInventarPlus) und was alte Staende im Laden gekauft haben
	// (mKontingentGekauft, Kaeufe x Paket): zusammen hoechstens Einsatz.Inventar.Start, nie weniger als vorher.
	ATDDefenseCore* Kern = mKern.Get();
	AFGUnlockSubsystem* Freischaltung = AFGUnlockSubsystem::Get(GetWorld());
	const FTDLadenEintrag* E = LadenFuer(TEXT("Inventarplätze"));
	if (!mAktiv || !Kern || !Freischaltung)
	{
		return;
	}
	const int32 Gekauft = E ? Kern->mKontingentGekauft.FindRef(E->Key) * LadenPaket(*E) : 0;
	const int32 Bekannt = FMath::Max(Kern->mInventarPlus, Gekauft);
	const int32 Neu = FMath::Max(0, StartInventarPlaetze() - Bekannt);
	Kern->mInventarPlus = Bekannt + Neu;
	if (Neu > 0)
	{
		Freischaltung->UnlockInventorySlots(Neu);
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: Startinventar +%d Plaetze (Ziel %d, frueher gekauft %d, schon gegeben %d), jetzt %d Plaetze je Spieler"),
		Neu, StartInventarPlaetze(), Gekauft, Bekannt, Freischaltung->GetNumTotalInventorySlots());
	if (Neu <= 0)
	{
		return;
	}
	if (Meldungen)
	{
		Meldungen->Add(TDF(TEXT("Startausstattung: +%d Inventarplätze für jeden Spieler (jetzt %d)."),
			TEXT("Starting gear: +%d inventory slots for every player (now %d)."), Neu, Freischaltung->GetNumTotalInventorySlots()));
	}
	else
	{
		Melde(TD_ZWEI(TDF(TEXT("Inventarplätze gibt es nicht mehr im Laden. Dafür startet jeder Spieler mit %d zusätzlichen Plätzen: +%d jetzt dazu."),
			TEXT("Inventory slots are no longer sold. Instead every player starts with %d extra slots: +%d added now."), StartInventarPlaetze(), Neu)));
	}
}

// ---------------------------------------------------------------------------------------------------------------
// 02.12.2026 (Marius, Entscheidungen 7 und 8; Konzept-Livetest-Punkte Abschnitt 4, Option T1): Starthilfe als Schrittliste in der
// zweiten Zeile der Statusleiste, in jedem neuen Einsatz bis Welle Einsatz.Starthilfe.BisWelle. Jeder Schritt hakt sich am
// Weltzustand selbst ab und bleibt erledigt. Der Host wertet aus, die Zeile kommt beim Mitspieler mit der HUD-Zeile an (beide
// Sprachen). Abschaltbar: Kern-Menue "Starthilfe: an/aus", /td starthilfe aus, Balance Einsatz.Starthilfe 0 (fuer alle).
// ---------------------------------------------------------------------------------------------------------------

static const int32 TDStarthilfeSchritte = 11;

/** 05.12.2026 (K5): wo HUB, Shop und MAM stehen duerfen - im Einsatz ausserhalb des Rings, auf einer Karte neben der Karte */
static FString TDBauortHinweis(bool bKarte)
{
	return bKarte ? TDT(TEXT("neben der Karte"), TEXT("next to the map")) : TDT(TEXT("mindestens 60 m vom Kern"), TEXT("at least 60 m from the Core"));
}

/** Text eines Schritts (1..11) in der gerade geltenden Sprache */
static FString TDStarthilfeText(int32 Schritt, bool bKarte)
{
	switch (Schritt)
	{
	case 1: return TDF(TEXT("HUB bauen (Baumenü Spezial, kostenlos, %s)"), TEXT("Build the HUB (build menu Special, free, %s)"), *TDBauortHinweis(bKarte));
	case 2: return TDT(TEXT("Miner auf ein Eisenerz-Vorkommen setzen"), TEXT("Place a Miner on an Iron Ore node"));
	case 3: return TDT(TEXT("Schmelzofen bauen und Eisenbarren wählen"), TEXT("Build a Smelter and select Iron Ingot"));
	case 4: return TDT(TEXT("Konstruktor bauen und Rohbolzen wählen (macht Armierungsbolzen)"), TEXT("Build a Constructor and select Crude Bolt (makes Rebar Bolts)"));
	case 5: return TDT(TEXT("Bolzenturm per Förderband mit dem Konstruktor verbinden"), TEXT("Connect the Bolt Turret to the Constructor with a conveyor belt"));
	case 6: return TDT(TEXT("Strom an den Bolzenturm (Biomasse-Brenner der HUB oder Generator)"), TEXT("Connect power to the Bolt Turret (HUB biomass burners or a generator)"));
	case 7: return TDT(TEXT("Welle starten: E am Kern, „Welle starten“"), TEXT("Start the wave: E at the Core, \"Start wave\""));
	case 8: return TDF(TEXT("AWESOME-Shop bauen (kostenlos, %s)"), TEXT("Build the AWESOME Shop (free, %s)"), *TDBauortHinweis(bKarte));
	case 9: return TDT(TEXT("Im Shop einen zweiten Bolzenturm oder Miner kaufen"), TEXT("Buy a second Bolt Turret or Miner in the Shop"));
	case 10: return TDF(TEXT("MAM bauen (kostenlos, %s)"), TEXT("Build the MAM (free, %s)"), *TDBauortHinweis(bKarte));
	default: return TDT(TEXT("Erste Forschung im MAM (z. B. Kohlekraftwerk, Durchschlagbolzen oder Teslaspule)"), TEXT("First research in the MAM (e.g. Coal Power, Piercing Bolts or Tesla Coil)"));
	}
}

/** ab wie vielen geschafften Wellen ein Schritt dran ist (Shop nach Welle 1, MAM nach Welle 2, Forschung ab Welle 3) */
static int32 TDStarthilfeAb(int32 Schritt)
{
	return Schritt <= 7 ? 0 : Schritt <= 9 ? TDBalance::Ganz(TEXT("Einsatz.Shop.AbWelle"), 1) : TDBalance::Ganz(TEXT("Einsatz.Mam.AbWelle"), 2);
}

static bool TDProduziert(const AFGBuildableManufacturer* M, const TCHAR* Produkt)
{
	const TSubclassOf<UFGRecipe> Rezept = M ? M->GetCurrentRecipe() : nullptr;
	if (!Rezept)
	{
		return false;
	}
	for (const FItemAmount& P : UFGRecipe::GetProducts(Rezept))
	{
		if (P.ItemClass && P.ItemClass->GetName() == Produkt)
		{
			return true;
		}
	}
	return false;
}

bool UTDEinsatzSubsystem::StarthilfeLaeuft() const
{
	const ATDDefenseCore* Kern = mKern.Get();
	return mAktiv && !mFrei && Kern && !Kern->mStarthilfeEnde && !Kern->mStarthilfeAus && TDBalance::Wert(TEXT("Einsatz.Starthilfe"), 1.f) >= 1.f;
}

FString UTDEinsatzSubsystem::SchalteStarthilfe(bool bAn)
{
	TD_NUR_SERVER(FString())
	ATDDefenseCore* Kern = mKern.Get();
	if (!mAktiv || !Kern)
	{
		return TDT(TEXT("Kein Einsatz aktiv."), TEXT("No operation active."));
	}
	Kern->mStarthilfeAus = !bAn;
	mStarthilfeGemeldet = -1;
	UE_LOG(LogFicsitTD, Log, TEXT("Starthilfe: vom Spieler %s"), bAn ? TEXT("eingeschaltet") : TEXT("ausgeschaltet"));
	if (Kern->mStarthilfeEnde)
	{
		return TDT(TEXT("Die Starthilfe ist in diesem Einsatz schon vorbei."), TEXT("Getting started is already over in this operation."));
	}
	return bAn ? TDT(TEXT("Starthilfe an: Die Statusleiste zeigt wieder die nächsten Schritte."), TEXT("Getting started on: the status bar shows the next steps again."))
		: TDT(TEXT("Starthilfe aus. Wieder an: Kern-Menü oder /td starthilfe an."), TEXT("Getting started off. Turn it back on in the Core Menu or with /td starthilfe an."));
}

FTDZwei UTDEinsatzSubsystem::StarthilfeZeile(int32 Geschafft)
{
	ATDDefenseCore* Kern = mKern.Get();
	if (!Kern || !mAktiv || mFrei || Kern->mStarthilfeEnde || TDBalance::Wert(TEXT("Einsatz.Starthilfe"), 1.f) < 1.f)
	{
		return FTDZwei();
	}
	const int32 BisWelle = TDBalance::Ganz(TEXT("Einsatz.Starthilfe.BisWelle"), 3);
	const bool bKarte = Kern->IstKartenKern();   // 05.12.2026 (K5): Bauort-Hinweis auf Karten
	if (Kern->mStarthilfeAus)
	{
		// abgeschaltet: nichts abhaken, keine Zeile - endet trotzdem nach BisWelle (dann verschwindet auch der Schalter)
		if (Geschafft >= BisWelle)
		{
			Kern->mStarthilfeEnde = true;
			UE_LOG(LogFicsitTD, Log, TEXT("Starthilfe beendet nach Welle %d (abgeschaltet)"), Geschafft);
		}
		return FTDZwei();
	}
	UWorld* World = GetWorld();
	const UTDWaveSubsystem* Waves = World->GetSubsystem<UTDWaveSubsystem>();
	// Weltzustand (frueh im Einsatz stehen nur wenige Bauten - die Iteratoren kosten hier nichts)
	bool Erfuellt[TDStarthilfeSchritte + 1] = {};
	for (TActorIterator<AFGBuildableTradingPost> It(World); It && !Erfuellt[1]; ++It)
	{
		Erfuellt[1] = true;
	}
	for (TActorIterator<AFGBuildableResourceExtractorBase> It(World); It; ++It)
	{
		const TScriptInterface<IFGExtractableResourceInterface> Quelle = It->GetExtractableResource();
		const TSubclassOf<UFGResourceDescriptor> Rohstoff = Quelle.GetObject() ? Quelle->GetResourceClass() : nullptr;
		Erfuellt[2] |= Rohstoff && Rohstoff->GetName() == TEXT("Desc_OreIron_C");
	}
	for (TActorIterator<AFGBuildableManufacturer> It(World); It; ++It)
	{
		Erfuellt[3] |= TDProduziert(*It, TEXT("Desc_IronIngot_C"));
		Erfuellt[4] |= TDProduziert(*It, TEXT("Desc_SpikedRebar_C"));
	}
	for (TActorIterator<ATDTurretBase> It(World); It; ++It)
	{
		if (It->GetTurmName() != TEXT("Bolzenturm"))
		{
			continue;
		}
		TArray<UFGFactoryConnectionComponent*> Anschluesse;
		It->GetComponents<UFGFactoryConnectionComponent>(Anschluesse);
		for (const UFGFactoryConnectionComponent* A : Anschluesse)
		{
			Erfuellt[5] |= A && A->GetDirection() == EFactoryConnectionDirection::FCD_INPUT && A->IsConnected();
		}
		Erfuellt[6] |= It->HasPower();
	}
	Erfuellt[7] = Waves && Waves->GetWelle() >= 1;
	Erfuellt[8] = TDShop::ShopSteht(this);
	Erfuellt[9] = Kern->mKontingentGekauft.FindRef(TEXT("Bolzenturm")) + Kern->mKontingentGekauft.FindRef(TEXT("Miner")) > 0;
	for (TActorIterator<AFGBuildableMAM> It(World); It && !Erfuellt[10]; ++It)
	{
		Erfuellt[10] = true;
	}
	for (const FTDForschungKnoten& K : TDForschung::Alle())
	{
		if (!Erfuellt[11] && TDForschung::Zustand(this, K) == ETDForschungZustand::Erforscht)
		{
			Erfuellt[11] = true;
		}
	}
	int32 Erledigt = 0;
	for (int32 Schritt = 1; Schritt <= TDStarthilfeSchritte; ++Schritt)
	{
		const int32 Bit = 1 << (Schritt - 1);
		if (Erfuellt[Schritt] && !(Kern->mStarthilfe & Bit))
		{
			Kern->mStarthilfe |= Bit;
			UE_LOG(LogFicsitTD, Log, TEXT("Starthilfe: Schritt %d erledigt (%s)"), Schritt, *TDStarthilfeText(Schritt, mKern.IsValid() && mKern->IstKartenKern()));
		}
		Erledigt += (Kern->mStarthilfe & Bit) ? 1 : 0;
	}
	if (Geschafft >= BisWelle || Erledigt >= TDStarthilfeSchritte)
	{
		Kern->mStarthilfeEnde = true;
		UE_LOG(LogFicsitTD, Log, TEXT("Starthilfe beendet: %d von %d Schritten erledigt, %d Wellen geschafft"), Erledigt, TDStarthilfeSchritte, Geschafft);
		Melde(TD_ZWEI(TDF(TEXT("Starthilfe beendet (%d von %d Schritten). Das Handbuch und die Spielregeln erklären den Rest."),
			TEXT("Getting started is over (%d of %d steps). The manual explains the rest."), Erledigt, TDStarthilfeSchritte)));
		return FTDZwei();
	}
	int32 Offen = 0, Danach = 0;
	for (int32 Schritt = 1; Schritt <= TDStarthilfeSchritte; ++Schritt)
	{
		if (!(Kern->mStarthilfe & (1 << (Schritt - 1))))
		{
			if (!Offen)
			{
				Offen = Schritt;
			}
			else if (!Danach)
			{
				Danach = Schritt;
			}
		}
	}
	if (Offen != mStarthilfeGemeldet)
	{
		mStarthilfeGemeldet = Offen;
		UE_LOG(LogFicsitTD, Log, TEXT("Starthilfe: Schritt %d offen (%d/%d erledigt)"), Offen, Erledigt, TDStarthilfeSchritte);
	}
	const int32 Ab = TDStarthilfeAb(Offen);
	// nur lesen (TD_ZWEI wertet zweimal aus)
	return TD_ZWEI(Geschafft < Ab
		? TDF(TEXT("STARTHILFE %d/%d: Wehre Welle %d ab - danach: %s"), TEXT("GETTING STARTED %d/%d: Clear wave %d - then: %s"), Erledigt, TDStarthilfeSchritte, Ab,
			*TDStarthilfeText(Offen, bKarte))
		: Danach
		? TDF(TEXT("STARTHILFE %d/%d: %s  ·  danach: %s"), TEXT("GETTING STARTED %d/%d: %s  ·  next: %s"), Erledigt, TDStarthilfeSchritte, *TDStarthilfeText(Offen, bKarte),
			*TDStarthilfeText(Danach, bKarte))
		: TDF(TEXT("STARTHILFE %d/%d: %s"), TEXT("GETTING STARTED %d/%d: %s"), Erledigt, TDStarthilfeSchritte, *TDStarthilfeText(Offen, bKarte)));
}

void UTDEinsatzSubsystem::AktualisiereToDo()
{
	TD_NUR_SERVER()
	// 01.12. L7 (Gegencheck 0.14, Marius: "sofort zum Host"): geht der letzte Mitspieler, endet das Depot. Was am Kern liegt, geht
	// gleich ins Inventar des Hosts - vorher erst beim naechsten Lohn, und bis dahin sah der AWESOME-Shop die Coupons nicht.
	const bool bDepotJetzt = TDNetz::DepotModus(this);
	if (mDepotVorher && !bDepotJetzt && mKern.IsValid())
	{
		const int32 FPGegeben = GibOffeneFP();
		const int32 CouponsGegeben = GibOffeneCoupons();
		UE_LOG(LogFicsitTD, Log, TEXT("Depot: kein Mitspieler mehr - %d Coupons und %d Festplatten an den Host, %d Coupons und %d Festplatten warten am Kern (Inventar voll)"),
			CouponsGegeben, FPGegeben, mKern->mEinsatzPunkte, mKern->mFPOffen);
		if (CouponsGegeben > 0 || FPGegeben > 0)
		{
			Melde(TD_ZWEI(TDF(TEXT("Kein Mitspieler mehr: Das Depot am Kern geht an dich (%d Coupons, %d Festplatten)."),
				TEXT("No co-op partner left: the depot at the Core goes to you (%d Coupons, %d Hard Drives)."), CouponsGegeben, FPGegeben)));
		}
	}
	mDepotVorher = bDepotJetzt;
	FreigabeShop();
	FreigabeMam();
	// neu freigeschaltete Logistik-Rezepte (z. B. Band Mk2 aus dem MAM) ebenfalls kostenlos machen
	AktualisiereGratisRezepte();
	SchalteScannerFrei();
	PruefeForschungsbaeume();
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !PC->IsLocalController())
	{
		return;
	}
	const UTDWaveSubsystem* Waves = GetWorld()->GetSubsystem<UTDWaveSubsystem>();
	const ATDDefenseCore* Kern = mKern.Get();
	const bool bAn = mAktiv && Kern;

	// 1) Einkaufsliste: was das Kontingent noch erlaubt (bei freiem Bauen nichts)
	TMap<FString, int32> Offen;
	TArray<FString> OffenText;
	TArray<TPair<FString, int32>> OffenListe;   // 30.11. (Gegencheck 0.14 L20): fuer die HUD-Zeile in beiden Sprachen
	if (bAn)
	{
		for (const FTDKontingentZeile& Z : KontingentZeilen())
		{
			if (Z.Grenze > Z.Belegt)
			{
				Offen.Add(Z.Key, Z.Grenze - Z.Belegt);
				OffenText.Add(FString::Printf(TEXT("%s %d"), *TDAnzeige(Z.Key), Z.Grenze - Z.Belegt));
				OffenListe.Add(TPair<FString, int32>(Z.Key, Z.Grenze - Z.Belegt));
			}
		}
	}
	if (UFGShoppingListComponent* Liste = UFGShoppingListComponent::GetShoppingListComponent(PC))
	{
		TSet<FString> Schluessel = mToDoGesetzt;
		for (const TPair<FString, int32>& P : Offen)
		{
			Schluessel.Add(P.Key);
		}
		for (const FString& Key : Schluessel)
		{
			UClass* Rezept = BauRezeptFuer(Key);
			if (!Rezept)
			{
				continue;
			}
			const int32 Soll = mFrei ? 0 : Offen.FindRef(Key);
			SetzeEinkauf(Liste, Rezept, Soll);
			if (Soll > 0)
			{
				mToDoGesetzt.Add(Key);
			}
			else
			{
				mToDoGesetzt.Remove(Key);
			}
		}
	}

	// 2) Private Notiz: eigener Block oben, Text des Spielers bleibt darunter
	AFGPlayerState* PS = PC->GetPlayerState<AFGPlayerState>();
	if (!PS)
	{
		return;
	}
	static const FString Anfang = TEXT("=== FICSIT TD ===");
	static const FString Ende = TEXT("=== Ende TD ===");
	const FString Bisher = PS->GetPrivateTodoList();
	FString Eigen = Bisher;
	const int32 A = Eigen.Find(Anfang, ESearchCase::CaseSensitive);
	if (A != INDEX_NONE)
	{
		const int32 E = Eigen.Find(Ende, ESearchCase::CaseSensitive, ESearchDir::FromStart, A);
		Eigen = Eigen.Left(A) + (E != INDEX_NONE ? Eigen.Mid(E + Ende.Len()) : FString());
		Eigen.TrimStartAndEndInline();
	}
	FString Neu = Eigen;
	if (bAn)
	{
		FString Welle = TDT(TEXT("kein Lauf"), TEXT("no run"));
		if (Waves && Waves->LaeuftWelle())
		{
			Welle = Waves->GetLaufText();
		}
		else if (Waves && Waves->LaeuftKernVerteidigung())
		{
			Welle = Waves->GetBereitText(true);
		}
		TArray<FString> Block;
		Block.Add(Anfang);
		Block.Add(Welle);
		Block.Add(TDF(TEXT("Kern %.0f %%  |  Konto %d Coupons"), TEXT("Core %.0f %%  |  Balance %d Coupons"), 100.f * Kern->GetTDHealth() / FMath::Max(Kern->GetTDMaxHealth(), 1.f), Konto()));
		Block.Add(mFrei ? TDT(TEXT("Freies Bauen: keine Kontingente"), TEXT("Free Build: no quotas"))
			: OffenText.Num() ? TDT(TEXT("Noch baubar: "), TEXT("Still buildable: ")) + FString::Join(OffenText, TEXT(", "))
			: TDT(TEXT("Kontingent ausgeschöpft - mehr im Laden"), TEXT("Quota used up - more in the Shop")));
		Block.Add(TDT(TEXT("Laden und Welle: E am Abwehrkern"), TEXT("Shop and wave: E at the Defense Core")));
		Block.Add(Ende);
		Neu = FString::Join(Block, TEXT("\n")) + (Eigen.IsEmpty() ? FString() : FString(TEXT("\n\n")) + Eigen);
		// 21.11. (Marius, C15): zweite Zeile der HUD-Statusleiste statt Notizblock - das Spiel liest die private To-do-Liste nur
		// beim Laden (FGPlayerState.h), der Block blieb dort alt und in der alten Sprache stehen
		AFGRecipeManager* RezeptVerwaltung = AFGRecipeManager::Get(GetWorld());
		UClass* ShopRezept = LoadClass<UFGRecipe>(nullptr, TEXT("/Game/FactoryGame/Recipes/Buildings/Recipe_ResourceSinkShop.Recipe_ResourceSinkShop_C"));
		const bool bShopAufgabe = !mFrei && !TDShop::ShopSteht(this) && RezeptVerwaltung && ShopRezept && RezeptVerwaltung->IsRecipeAvailable(ShopRezept);
		// 0.13 (Marius 22.11.: Einstieg HUB -> Shop -> MAM, "dann baut sich alles logisch auf"): zu Beginn die HUB (Strom aus den
		// Biomasse-Brennern, Wiedereinstiegspunkt), nach Welle 1 der Shop (Kontingente), nach Welle 2 das MAM (Festplatten)
		const int32 Geschafft = Waves ? (Waves->LaeuftWelle() ? Waves->GetWelle() - 1 : Waves->GetWelle()) : 0;
		bool bHubSteht = false;
		for (TActorIterator<AFGBuildableTradingPost> It(GetWorld()); It; ++It)
		{
			bHubSteht = true;
			break;
		}
		const bool bHubAufgabe = !mFrei && !bHubSteht;
		const bool bKarteOrt = mKern.IsValid() && mKern->IstKartenKern();   // 05.12.2026 (K5): Bauort-Hinweis auf Karten
		if (bHubAufgabe && !mHubGemeldet)
		{
			mHubGemeldet = true;
			UE_LOG(LogFicsitTD, Log, TEXT("Einstieg: Aufgabe HUB zu Beginn (Welle %d geschafft)"), Geschafft);
			TDAda::Sage(this, mKern.Get(), TEXT("AufgabeHub"));
			Melde(TD_ZWEI(TDF(TEXT("AUFGABE: Baue die HUB (kostenlos, Baumenü Spezial, %s). Ihre Biomasse-Brenner liefern Strom, und sie ist dein Wiedereinstiegspunkt."),
				TEXT("TASK: Build the HUB (free, build menu Special, %s). Its biomass burners provide power, and it is your respawn point."), *TDBauortHinweis(bKarteOrt))));
		}
		bool bMamSteht = false;
		for (TActorIterator<AFGBuildableMAM> It(GetWorld()); It; ++It)
		{
			bMamSteht = true;
			break;
		}
		const bool bMamAufgabe = !mFrei && !bMamSteht && Geschafft >= TDBalance::Ganz(TEXT("Einsatz.Mam.AbWelle"), 2);
		if (bMamAufgabe && !mMamGemeldet)
		{
			mMamGemeldet = true;
			UE_LOG(LogFicsitTD, Log, TEXT("Einstieg: Aufgabe MAM nach Welle %d"), Geschafft);
			TDAda::Sage(this, mKern.Get(), TEXT("AufgabeMam"));
			Melde(TD_ZWEI(TDF(TEXT("AUFGABE: Baue das MAM (kostenlos, Baumenü Spezial, %s). Dort setzt du Festplatten für neue Technik ein."),
				TEXT("TASK: Build the MAM (free, build menu Special, %s). Spend Hard Drives there on new technology."), *TDBauortHinweis(bKarteOrt))));
		}
		// 30.11. (Live-Test, Marius: "gekauftes Material landet bei vollem Inventar unbemerkt im Kern, man kann nicht weiterbauen"): solange
		// Baumaterial am Kern liegt, steht es vorn in der zweiten Statuszeile. Die Chatzeile beim Kauf ging im Shop-Fenster unter.
		int32 MaterialAmKern = 0;
		if (const ATDDefenseCore* KernMaterial = mKern.Get())
		{
			for (const TPair<FString, int32>& P : KernMaterial->mMaterialOffen)
			{
				MaterialAmKern += FMath::Max(0, P.Value);
			}
		}
		const bool bDepot = TDNetz::DepotModus(this);
		// 02.12.2026 (Starthilfe): Schritte abhaken (veraendert den Kern - deshalb vor TD_ZWEI), Zeile in beiden Sprachen
		const FTDZwei Starthilfe = StarthilfeZeile(Geschafft);
		// 30.11. (Gegencheck 0.14 L20): die Zeile entsteht in beiden Sprachen - der Mitspieler sah sie in der Sprache des Hosts.
		// Nur lesen (TD_ZWEI wertet zweimal aus).
		auto BaueHudZeile = [&]() -> FString
		{
			// 23.11. (Gegencheck 0.13): ohne gebaute HUB verdeckte die HUB-Aufgabe Shop und MAM - mehrere offene Aufgaben in einer Zeile
			TArray<FString> Aufgaben;
			if (bHubAufgabe) { Aufgaben.Add(TDT(TEXT("HUB"), TEXT("HUB"))); }
			if (bShopAufgabe) { Aufgaben.Add(TDT(TEXT("AWESOME-Shop"), TEXT("AWESOME Shop"))); }
			if (bMamAufgabe) { Aufgaben.Add(TDT(TEXT("MAM"), TEXT("MAM"))); }
			TArray<FString> OffenNamen;
			for (const TPair<FString, int32>& P : OffenListe)
			{
				OffenNamen.Add(FString::Printf(TEXT("%s %d"), *TDAnzeige(P.Key), P.Value));
			}
			const FString Kontingent = mFrei ? TDT(TEXT("Freies Bauen: keine Kontingente"), TEXT("Free Build: no quotas"))
				: OffenNamen.Num() ? TDT(TEXT("Noch baubar: "), TEXT("Still buildable: ")) + FString::Join(OffenNamen, TEXT(", "))
				: TDT(TEXT("Kontingent ausgeschöpft - mehr im Laden"), TEXT("Quota used up - more in the Shop"));
			FString Zeile = Aufgaben.Num() > 1 ? TDF(TEXT("AUFGABEN: Baue %s (kostenlos, %s)"), TEXT("TASKS: Build %s (free, %s)"), *FString::Join(Aufgaben, TEXT(", ")), *TDBauortHinweis(bKarteOrt))
				: bHubAufgabe ? TDT(TEXT("AUFGABE: Baue die HUB (kostenlos) - Strom und Wiedereinstieg"), TEXT("TASK: Build the HUB (free) - power and respawn point"))
				: bShopAufgabe ? TDT(TEXT("AUFGABE: Baue den AWESOME-Shop (kostenlos) - dort kaufst du ab jetzt"), TEXT("TASK: Build the AWESOME Shop (free) - buy there from now on"))
				: bMamAufgabe ? TDT(TEXT("AUFGABE: Baue das MAM (kostenlos) - dort setzt du Festplatten ein"), TEXT("TASK: Build the MAM (free) - spend Hard Drives there"))
				: Kontingent;
			if (MaterialAmKern > 0)
			{
				// 30.11. (Gegencheck 0.14 F9): im Koop liegt Material ohne volles Inventar am Kern (Wellenlohn, Bauten ohne Kaeufer)
				const FString Hinweis = bDepot
					? TDF(TEXT("BAUMATERIAL AM KERN: %d Teile - E am Kern holt sie"), TEXT("BUILDING MATERIALS AT THE CORE: %d items - press E at the Core to collect them"), MaterialAmKern)
					: TDF(TEXT("BAUMATERIAL AM KERN: %d Teile (Inventar war voll) - E am Kern holt sie"),
						TEXT("BUILDING MATERIALS AT THE CORE: %d items (inventory was full) - press E at the Core to collect them"), MaterialAmKern);
				Zeile = Zeile.IsEmpty() ? Hinweis : Hinweis + TEXT("  ·  ") + Zeile;
			}
			// 02.12.2026 (Starthilfe, Konzept T1): eigene Zeile ueber der Aufgabe bzw. "Noch baubar"
			if (!Starthilfe.Jetzt().IsEmpty())
			{
				Zeile = Zeile.IsEmpty() ? Starthilfe.Jetzt() : Starthilfe.Jetzt() + TEXT("\n") + Zeile;
			}
			return Zeile;
		};
		const FTDZwei Hud = TD_ZWEI(BaueHudZeile());
		mHudZeile = Hud.Hier();
		mHudZeileDe = Hud.De;
		mHudZeileEn = Hud.En;
		if (MaterialAmKern != mMaterialAmKernGemeldet)
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: Statuszeile zeigt %d Teile Baumaterial am Kern"), MaterialAmKern);
		}
		mMaterialAmKernGemeldet = MaterialAmKern;
	}
	else
	{
		mHudZeile.Reset();
		mHudZeileDe.Reset();
		mHudZeileEn.Reset();
	}
	// 21.11. (C15): Block nur noch auf Wunsch (Einsatz.ToDo.Block = 1); sonst wird ein alter Block aus der Liste entfernt
	if (TDBalance::Wert(TEXT("Einsatz.ToDo.Block"), 0.f) < 1.f)
	{
		Neu = Eigen;
	}
	if (Neu != Bisher)
	{
		PS->SetPrivateTodoList(Neu);
	}
}

UTexture2D* UTDEinsatzSubsystem::Symbol(const FString& Key)
{
	static TMap<FString, TWeakObjectPtr<UTexture2D>> Zwischenspeicher;
	if (const TWeakObjectPtr<UTexture2D>* Gefunden = Zwischenspeicher.Find(Key))
	{
		if (Gefunden->IsValid())
		{
			return Gefunden->Get();
		}
	}
	UTexture2D* Bild = nullptr;
	if (const FTDSpielerPosten* SP = SpielerFuer(Key))
	{
		if (UClass* Item = LoadClass<UFGItemDescriptor>(nullptr, SP->Item))
		{
			Bild = UFGItemDescriptor::GetBigIcon(Item);
		}
	}
	else if (UClass* Rezept = BauRezeptFuer(Key))
	{
		const TArray<FItemAmount> Produkte = UFGRecipe::GetProducts(Rezept);
		if (Produkte.Num() > 0 && Produkte[0].ItemClass)
		{
			Bild = UFGItemDescriptor::GetBigIcon(Produkte[0].ItemClass);
		}
	}
	Zwischenspeicher.Add(Key, Bild);
	return Bild;
}

int32 UTDEinsatzSubsystem::Paket(const FString& Key)
{
	const FTDLadenEintrag* E = LadenFuer(Key);
	return E ? LadenPaket(*E) : 1;
}

void UTDEinsatzSubsystem::ZaehleNeu()
{
	mBelegt.Reset();
	const ATDDefenseCore* Kern = mKern.Get();
	for (TActorIterator<AFGBuildable> It(GetWorld()); It; ++It)
	{
		// Kontingente gelten auf der ganzen Karte (0.56; vorher nur 400 m um den Kern)
		const FString Key = Schluessel(It->GetClass());
		if (!Key.IsEmpty())
		{
			mBelegt.FindOrAdd(Key)++;
		}
	}
	mBelegtZeit = GetWorld()->GetTimeSeconds();
}

int32 UTDEinsatzSubsystem::Belegt(const FString& Key)
{
	// 0.14 (E4): Mitspieler - die Zaehlung kommt vom Server (UebernimmNetz), entfernte Gebaeude sind hier nicht immer geladen
	if (TDNetz::IstClient(this))
	{
		const int32* Vom = mBelegt.Find(Key);
		return Vom ? *Vom : 0;
	}
	// Hologramme pruefen jedes Bild - Zaehlung hoechstens alle 0,5 s
	if (mBelegtZeit < 0.f || GetWorld()->GetTimeSeconds() - mBelegtZeit > 0.5f)
	{
		ZaehleNeu();
	}
	const int32* Anzahl = mBelegt.Find(Key);
	return Anzahl ? *Anzahl : 0;
}

void UTDEinsatzSubsystem::PruefeHologramm(AFGHologram* Hologramm)
{
	if (!mAktiv || mFrei || !Hologramm)
	{
		return;
	}
	TDAktualisiereSperrTexte();
	// 0.9.6 (Gesamtreview 12.11.: Blaupausen gingen an Kontingent und Sink-Sperre vorbei; Marius: in der ersten Version keine)
	if (Hologramm->IsA<AFGBlueprintHologram>())
	{
		Hologramm->AddConstructDisqualifier(UTDCDBlaupause::StaticClass());
		return;
	}
	// Mehrere auf einmal (Mauern ziehen): alle muessen ins Kontingent passen (Test 0.19.1: "Mauer 6/5")
	FString Grund = SperrGrund(Hologramm->GetBuildClass(), Hologramm->GetActorLocation(), FMath::Max(1, Hologramm->GetBaseCostMultiplier()));
	// 23.11. (Gegencheck 0.13): Ring am Umriss des Gebaeudes, nicht nur am Mittelpunkt (sichtbare Modellteile wie bei der Wegpruefung)
	if (Grund != TEXT("Boden") && !mFrei && mKern.IsValid() && TDBalance::Wert(TEXT("Einsatz.Ring.Aktiv"), 1.f) > 0.f && IstFabrikgebaeude(Hologramm->GetBuildClass()))
	{
		if (TDImSperrgebiet(mKern.Get(), UTDWaveSubsystem::HologrammKasten(Hologramm)))
		{
			Grund = TEXT("Boden");
		}
	}
	// 0.14 (E4): dieselbe Pruefung laeuft auf jedem Rechner mit dem Zustand des Servers (beim Mitspieler aus dem Spiegel).
	// Nachweis fuer das Zwei-Instanzen-Fenster: lehnt der Server das Hologramm eines Mitspielers ab, steht es hier im Log.
	if (!Grund.IsEmpty() && !TDNetz::IstClient(this))
	{
		const APawn* Bauherr = Hologramm->GetConstructionInstigator();
		if (Bauherr && !Bauherr->IsLocallyControlled())
		{
			static double Zuletzt = -100.0;
			if (FPlatformTime::Seconds() - Zuletzt > 2.0)
			{
				Zuletzt = FPlatformTime::Seconds();
				UE_LOG(LogFicsitTD, Log, TEXT("Bauregel (Server): Hologramm %s eines Mitspielers abgelehnt (%s)"), *GetNameSafe(Hologramm->GetBuildClass()), *Grund);
			}
		}
	}
	if (Grund == TEXT("Welle"))
	{
		Hologramm->AddConstructDisqualifier(UTDCDWellenSperre::StaticClass());
	}
	else if (Grund == TEXT("Boden") && mKern.IsValid() && mKern->IstKartenKern())
	{
		Hologramm->AddConstructDisqualifier(UTDCDKartengebiet::StaticClass());
	}
	else if (Grund == TEXT("Boden"))
	{
		Hologramm->AddConstructDisqualifier(UTDCDBodenInstabil::StaticClass());
		// 0.13 (Marius 22.11.): ADA beim ersten Versuch, im Ring zu bauen (Stimme einmal je Kern).
		// 0.14 (E4): nur auf dem Server - ADA fuer Mitspieler in ihrer Sprache kommt mit E5
		if (!TDNetz::IstClient(this))
		{
			TDAda::Sage(this, mKern.Get(), TEXT("RingInstabil"));
		}
	}
	else if (Grund == TEXT("NurPlatz"))
	{
		Hologramm->AddConstructDisqualifier(UTDCDNurTurmplatz::StaticClass());
	}
	else if (Grund == TEXT("PlatzBelegt"))
	{
		Hologramm->AddConstructDisqualifier(UTDCDPlatzBelegt::StaticClass());
	}
	else if (Grund == TEXT("KarteGesperrt"))
	{
		Hologramm->AddConstructDisqualifier(UTDCDKarteGesperrt::StaticClass());
	}
	else if (Grund == TEXT("KarteNurTuerme"))
	{
		Hologramm->AddConstructDisqualifier(UTDCDKarteNurTuerme::StaticClass());
	}
	else if (Grund == TEXT("Sink"))
	{
		Hologramm->AddConstructDisqualifier(UTDCDSinkGesperrt::StaticClass());
	}
	else if (Grund == TEXT("MamFrueh"))
	{
		Hologramm->AddConstructDisqualifier(UTDCDMamFrueh::StaticClass());
	}
	else if (Grund == TEXT("Kontingent"))
	{
		Hologramm->AddConstructDisqualifier(UTDCDKontingent::StaticClass());
	}
}

FString UTDEinsatzSubsystem::SperrGrund(UClass* BauKlasse, const FVector& Ort, int32 Anzahl)
{
	if (!mAktiv || mFrei || !BauKlasse)
	{
		return FString();
	}
	// 0.13 K2 (Marius 21.11.): Ring "instabiler Boden" - Fabrikgebaeude nicht naeher als Einsatz.Ring.Radius am Kern (Einsatz und
	// Endlos; Bestand bleibt stehen, gesperrt ist nur der Neubau). Vor dem Kontingent, weil nicht jedes Fabrikgebaeude einen Schluessel hat.
	if (const ATDDefenseCore* RingKern = mKern.Get(); RingKern && TDBalance::Wert(TEXT("Einsatz.Ring.Aktiv"), 1.f) > 0.f && IstFabrikgebaeude(BauKlasse)
		&& TDImSperrgebiet(RingKern, FBox(Ort, Ort)))
	{
		return TEXT("Boden");
	}
	// 05.12. (Fahrplan 0.15 K6): auf einer Karte Turmplaetze (Kampfturm nur auf freiem Platz), Stuetzbauten gesperrt,
	// Mauern/Sperren/Tore/Fundamente nicht im Kartengebiet. Vor dem Kontingent: der Platz ist der erste Grund, den der Spieler sieht.
	if (const ATDDefenseCore* KartenKern = mKern.Get(); KartenKern && KartenKern->IstKartenKern())
	{
		const FString KartenGrund = TDKartenPlaetze::Grund(KartenKern, BauKlasse, Ort);
		if (!KartenGrund.IsEmpty())
		{
			return KartenGrund;
		}
	}
	const FString Key = Schluessel(BauKlasse);
	if (Key.IsEmpty())
	{
		return FString();
	}
	// 23.11. (Gegencheck 0.13): MAM vor Einsatz.Mam.AbWelle (z. B. ueber ein HUB-Rezept) - eigener Grund statt "Kontingent erschoepft"
	if (Key == TEXT("MAM"))
	{
		const UTDWaveSubsystem* MamWaves = GetWorld() ? GetWorld()->GetSubsystem<UTDWaveSubsystem>() : nullptr;
		const int32 Geschafft = MamWaves ? (MamWaves->LaeuftWelle() ? MamWaves->GetWelle() - 1 : MamWaves->GetWelle()) : 0;
		if (Geschafft < TDBalance::Ganz(TEXT("Einsatz.Mam.AbWelle"), 2))
		{
			return TEXT("MamFrueh");
		}
	}
	// Bausperre im Verteidigungsfeld waehrend einer Welle
	const ATDDefenseCore* Kern = mKern.Get();
	const UTDWaveSubsystem* Waves = GetWorld()->GetSubsystem<UTDWaveSubsystem>();
	// 0.11 (Marius 15.11.): im Endlos-Modus gibt es keine Bausperre - die Uhr laeuft ohnehin weiter
	if (Waves && Waves->LaeuftWelle() && !Waves->IstEndlos() && Kern && FVector::Dist2D(Ort, Kern->GetActorLocation()) < EinsatzFeldRadius)
	{
		return TEXT("Welle");
	}
	if (Key == TEXT("AWESOME-Sink"))
	{
		return TEXT("Sink");
	}
	return Belegt(Key) + Anzahl > Grenze(Key) ? TEXT("Kontingent") : FString();
}

void UTDEinsatzSubsystem::Melde(const FString& Text) const
{
	Melde(FTDZwei(Text));
}

void UTDEinsatzSubsystem::Melde(const FTDZwei& Text) const
{
	// 0.14 (E5): beide Sprachfassungen an alle, jeder Rechner zeigt seine (TDChat). Das Log bleibt in der Sprache dieses Rechners.
	UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: %s"), *Text.Hier());
	if (mStill)
	{
		return;
	}
	TDChat::AnAlle(this, Text, FTDZwei(TEXT("Einsatz"), TEXT("Operation")), FLinearColor(0.2f, 0.7f, 1.f));
}

void UTDEinsatzSubsystem::Verbinde()
{
	if (AFGBuildableSubsystem* Bau = AFGBuildableSubsystem::Get(GetWorld()))
	{
		Bau->BuildableConstructedGlobalDelegate.AddUniqueDynamic(this, &UTDEinsatzSubsystem::GebaeudeGebaut);
	}
}

void UTDEinsatzSubsystem::GebaeudeGebaut(AFGBuildable* Gebaeude)
{
	TD_NUR_SERVER()
	const ATDDefenseCore* Kern = mKern.Get();
	if (!mAktiv || mFrei || !Gebaeude || !Kern)
	{
		return;
	}
	const FString Key = Schluessel(Gebaeude->GetClass());
	// 0.14 (E4): Nachpruefung auf dem Server. Die Bauregeln stehen im Hologramm (jeder Rechner prueft dort mit dem Zustand
	// des Servers). Steht trotzdem ein Bau, den eine Regel verbietet, zaehlt diese Zeile mit - Ziel sind 0 Zeilen.
	// Sie zeigt im Zwei-Instanzen-Fenster, ob das Spiel das Hologramm eines Mitspielers auf dem Server noch einmal prueft.
	{
		const UTDWaveSubsystem* Waves = GetWorld()->GetSubsystem<UTDWaveSubsystem>();
		const float Abstand = FVector::Dist2D(Gebaeude->GetActorLocation(), Kern->GetActorLocation());
		FString Verstoss;
		if (TDBalance::Wert(TEXT("Einsatz.Ring.Aktiv"), 1.f) > 0.f && IstFabrikgebaeude(Gebaeude->GetClass())
			&& TDImSperrgebiet(Kern, FBox(Gebaeude->GetActorLocation(), Gebaeude->GetActorLocation())))
		{
			Verstoss = TEXT("Boden");
		}
		else if (!Key.IsEmpty() && Waves && Waves->LaeuftWelle() && !Waves->IstEndlos() && Abstand < EinsatzFeldRadius)
		{
			Verstoss = TEXT("Welle");
		}
		else if (Kern->IstKartenKern())
		{
			// 05.12. (K6): Platzregel auf dem Server nachpruefen (der neue Bau belegt seinen eigenen Platz nicht)
			TDKartenPlaetze::Veraltet();
			Verstoss = TDKartenPlaetze::Grund(Kern, Gebaeude->GetClass(), Gebaeude->GetActorLocation(), Gebaeude);
		}
		if (!Verstoss.IsEmpty())
		{
			++mBauregelVerstoesse;
			UE_LOG(LogFicsitTD, Log, TEXT("Bauregel-Nachpruefung (Server): %s steht trotz Regel %s, %.0f m vom Kern (Nr. %d in dieser Sitzung)"),
				*Gebaeude->GetClass()->GetName(), *Verstoss, Abstand / 100.f, mBauregelVerstoesse);
		}
	}
	if (Key.IsEmpty())
	{
		return;
	}
	ZaehleNeu();
	const int32 Jetzt = Belegt(Key), Max = Grenze(Key);
	if (Jetzt > Max)
	{
		++mBauregelVerstoesse;
		UE_LOG(LogFicsitTD, Log, TEXT("Bauregel-Nachpruefung (Server): %s steht trotz Regel Kontingent, %d von %d (Nr. %d in dieser Sitzung)"),
			*Gebaeude->GetClass()->GetName(), Jetzt, Max, mBauregelVerstoesse);
	}
	Melde(TD_ZWEI(FString::Printf(TEXT("%s %d/%d%s"), *TDAnzeige(Key), Jetzt, Max, Jetzt >= Max ? *TDT(TEXT(" - Kontingent voll"), TEXT(" - quota full")) : TEXT(""))));
}

ATDDefenseCore* UTDEinsatzSubsystem::SetzeKern(APawn* Spieler)
{
	UClass* Klasse = LoadClass<AFGBuildable>(nullptr, KernKlassePfad);
	AFGBuildableSubsystem* Bau = AFGBuildableSubsystem::Get(GetWorld());
	if (!Spieler || !Klasse || !Bau)
	{
		return nullptr;
	}
	// 10 m vor den Spieler auf den Boden, Blickrichtung zum Spieler
	const FVector Vorne = Spieler->GetActorForwardVector().GetSafeNormal2D();
	FVector Ort = Spieler->GetActorLocation() + Vorne * 1000.f;
	FHitResult Hit;
	FCollisionQueryParams Query(TEXT("TDEinsatzKern"), false, Spieler);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Ort + FVector(0, 0, 5000.f), Ort - FVector(0, 0, 20000.f), ECC_Visibility, Query))
	{
		Ort = Hit.ImpactPoint;
	}
	const FTransform Transform(FRotator(0.f, (-Vorne).Rotation().Yaw, 0.f), Ort);
	AFGBuildable* Gebaut = Bau->BeginSpawnBuildable(Klasse, Transform);
	if (!Gebaut)
	{
		return nullptr;
	}
	Gebaut->SetBuiltWithRecipe(LoadClass<UFGRecipe>(nullptr, KernRezeptPfad));
	Gebaut->FinishSpawning(Transform);
	UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: Abwehrkern gesetzt bei %s"), *Ort.ToCompactString());
	return Cast<ATDDefenseCore>(Gebaut);
}

void UTDEinsatzSubsystem::SchalteStartFrei()
{
	AFGRecipeManager* Rezepte = AFGRecipeManager::Get(GetWorld());
	if (!Rezepte)
	{
		return;
	}
	for (const TCHAR* Pfad : StartRezepte)
	{
		if (UClass* Rezept = LoadClass<UFGRecipe>(nullptr, Pfad))
		{
			Rezepte->AddAvailableRecipe(Rezept);
		}
		else
		{
			UE_LOG(LogFicsitTD, Warning, TEXT("Einsatz: Rezept fehlt %s"), Pfad);
		}
	}
}

void UTDEinsatzSubsystem::Starte(ATDDefenseCore* Kern, int32 Stufe, int32 Wellen, APawn* Spieler, TArray<FString>& Meldungen)
{
	TD_NUR_SERVER()
	if (!Kern)
	{
		Kern = SetzeKern(Spieler);
		if (!Kern)
		{
			Meldungen.Add(TDT(TEXT("Abwehrkern konnte nicht gesetzt werden."), TEXT("Could not place the Defense Core.")));
			return;
		}
		Meldungen.Add(TDT(TEXT("Abwehrkern 10 m vor dir gesetzt."), TEXT("Defense Core placed 10 m in front of you.")));
	}
	SchalteStartFrei();
	Verbinde();
	mKern = Kern;
	mAktiv = true;
	// 21.11. (Fenster 2): die Hooks entstehen beim Modulstart, vor jedem Selbsttest-Plan - deshalb hier je Einsatz melden
	UE_LOG(LogFicsitTD, Log, TEXT("Abriss: Sperre der Kernplattform %s (%d Hooks, Einsatz.Plattform.AbrissSperren %.0f)"),
		GTDAbrissHooks > 0 ? TEXT("aktiv") : TEXT("FEHLT"), GTDAbrissHooks, TDBalance::Wert(TEXT("Einsatz.Plattform.AbrissSperren"), 1.f));
	mFrei = false;
	Kern->mEinsatzAktiv = true;
	Kern->mEinsatzFrei = false;
	GibStartInventar(&Meldungen);   // 02.12.: +30 Inventarplaetze statt Laden-Posten (Einsatz und Endlos)
	// Startkit nur einmal je Einsatz (sonst liesse es sich durch Neustart beliebig oft holen)
	const bool bErsterStart = !Kern->mEinsatzStartkit;   // 24.11.: auch fuer das Startkapital
	if (bErsterStart)
	{
		Kern->mAkteLauf = 1;   // 30.11. (F5): neuer Lauf, die Dienstakte darf die ganze Laufstatistik werten
	}
	if (!Kern->mEinsatzStartkit)
	{
		// Startkit = Baumaterial fuer das ganze Startkontingent (aus den Rezepten) + Brennstoff
		TMap<UClass*, int32> Kit;
		for (const TPair<const TCHAR*, int32>& Eintrag : StartKontingent)
		{
			const FString Key = Eintrag.Key;
			if (Key != TEXT("Abwehrkern") && Key != TEXT("MAM"))   // Kern setzt der Einsatz, MAM ist kostenlos
			{
				SammleBaumaterial(Key, StartMenge(GetWorld(), Eintrag.Key, Eintrag.Value), Kit);
			}
		}
		for (const TPair<const TCHAR*, int32>& R : StartRessourcen)
		{
			if (UClass* Klasse = LoadClass<UFGItemDescriptor>(nullptr, R.Key))
			{
				Kit.FindOrAdd(Klasse) += R.Value;
			}
		}
		Kern->mEinsatzStartkit = true;
		Meldungen.Add(TDT(TEXT("Startkit: "), TEXT("Starter kit: ")) + GibMaterial(Kit));
		// 0.84: Wellen je Einsatz verschieden (Option, Standard aus); einmal je Einsatz gewuerfelt und im Kern gespeichert
		Kern->mLaufSaat = TDBalance::Wert(TEXT("Wellen.VariationJeEinsatz"), 0.f) > 0.f ? (FMath::Rand() | 1) : 0;
		Kern->mLaufEingriffe = 0;   // 0.11: neuer Lauf, neue Wertung
		Kern->mKartePlaetzeMax = Kern->IstKartenKern() ? 0 : -1;   // 08.12. (K9): Hoechststand belegter Plaetze je Lauf
		// 30.11. (Gegencheck 0.14 L10, Marius: "zaehlt voll"): ein Lauf ueber der im Profil freien Stufe (Notausgang "Alle Stufen")
		// zaehlt wie jeder andere - der Notausgang ist fuer ein verlorenes Profil da, kein Eingriff.
		Kern->mBestwertGemeldet = false;   // 0.14 (E6): neuer Lauf, die Bestwert-Meldung darf wieder kommen
		Kern->mKernBonusStufen = 0;
		Kern->mBonusOffen = 0;
		Kern->mEndlosBonusOffen = false;
		// 02.12.2026: Bonus-Karten und Starthilfe gelten je Lauf (der Abschalter der Starthilfe bleibt, wie der Spieler ihn gestellt hat)
		Kern->mBonusAngebot.Reset();
		Kern->mGutschriftLevel = 0;
		Kern->mGutschriftKontingent = 0;
		Kern->mBonusSchildBisWelle = 0;
		Kern->mLinienBonus.Reset();
		Kern->mStarthilfe = 0;
		Kern->mStarthilfeEnde = false;
		UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: Wellensaat %d (%s)"), Kern->mLaufSaat, Kern->mLaufSaat ? TEXT("Wellen je Einsatz verschieden") : TEXT("Wellen je Kernplatz fest"));
	}
	if (UTDWaveSubsystem* Waves = GetWorld()->GetSubsystem<UTDWaveSubsystem>())
	{
		// 0.11 (Marius 15.11.): Endlos-Wellen - Wellen kommen auf Zeit (kein Anhalten), ohne Ende, aus einer Front
		const bool bEndlos = UTDKernplatz::IstEndlos(this);
		Waves->SetManuell(!bEndlos);
		Waves->SetEndlos(bEndlos);
		Kern->mEndlosBonusOffen = false;
		// Gegencheck 15.11. (Marius: Abstand je Stufe): Erkundung 600/240, Normal 480/180, Hart 420/165, Albtraum 360/150 s
		static const TCHAR* EndlosStufen[] = { TEXT("Erkundung"), TEXT("Normal"), TEXT("Hart"), TEXT("Albtraum") };
		static const float ErsteStandard[] = { 600.f, 480.f, 420.f, 360.f };
		static const float AbstandStandard[] = { 240.f, 220.f, 165.f, 150.f };   // 16.11. (P2): Normal 180 -> 220
		const int32 Si = FMath::Clamp(Stufe, 0, 3);
		const float Erster = bEndlos ? TDBalance::Wert(*FString::Printf(TEXT("Endlos.%s.ErsteWelle"), EndlosStufen[Si]), ErsteStandard[Si]) : -1.f;
		const float Abstand = bEndlos ? TDBalance::Wert(*FString::Printf(TEXT("Endlos.%s.Abstand"), EndlosStufen[Si]), AbstandStandard[Si]) : -1.f;
		if (!Waves->StarteKernVerteidigung(Kern, bEndlos ? 0 : Wellen, Erster, Abstand, Stufe))
		{
			Meldungen.Add(TDT(TEXT("Es läuft schon eine Kern-Verteidigung - erst /td kern stop."), TEXT("A Core defense is already running - use /td kern stop first.")));
		}
	}
	mBelegtZeit = -1.f;
	AktualisiereGratisRezepte();
	ZeigeHud();
	Meldungen.Append(StatusText());
	UE_LOG(LogFicsitTD, Log, TEXT("Einsatz gestartet (Stufe %d, %d Wellen)"), Stufe, Wellen);
	// 23.11. (Gegencheck Konzept R5, Marius: "keine Fundamente im Einsatz" bleibt): einmal je Einsatz erklaeren, warum
	// 23.12.: auf Karten sind auch Abwehrmauern und Tore gesperrt, dort nicht auf den Shop verweisen
	const bool bAufKarte = Kern && Kern->IstKartenKern();
	Melde(TD_ZWEI(bAufKarte
		? TDT(TEXT("Hinweis: Auf Karten gibt es keine Fundamente, Wände, Rampen, Abwehrmauern und Tore. Die Karte gibt den Weg vor."),
			TEXT("Note: on maps there are no foundations, walls, ramps, defense walls or gates. The map sets the path."))
		: TDT(TEXT("Hinweis: Im Einsatz gibt es keine Fundamente, Wände und Rampen des Spiels. Sie würden den Gegnern jeden Weg versperren. Abwehrmauern und Tore gibt es im Shop."),
			TEXT("Note: during an operation there are no foundations, walls or ramps from the base game. They would block every enemy path. Defense walls and gates are in the Shop."))));
	// 24.11. (Marius: frueh entschaerfen; kalibrierter Simulator: ohne Startkapital scheiterte jeder zweite Lauf bis W8, mit 20-30
	// Coupons keiner): Startkapital fuer die ersten Tuerme, einmal je Einsatz (wie das Startkit), Endlos-Wellen bleiben beim Alten
	const int32 StartCoupons = TDBalance::Ganz(TEXT("Einsatz.Start.Coupons"), 40);
	if (Kern && StartCoupons > 0 && bErsterStart && !UTDKernplatz::IstEndlos(this))
	{
		Kern->mEinsatzPunkte += StartCoupons;
		const int32 Gegeben = GibOffeneCoupons();
		UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: Startkapital %d Coupons (%d ins Inventar)"), StartCoupons, Gegeben);
		Melde(TD_ZWEI(TDF(TEXT("Startkapital: %d FICSIT-Coupons für deine ersten Türme (AWESOME-Shop, Kontingente)."),
			TEXT("Starting funds: %d FICSIT Coupons for your first turrets (AWESOME Shop, quotas)."), StartCoupons)));
	}
	// 23.11. (Marius: Oel bleibt fern, Option D "so lassen, aber sagen"): einmal je Einsatz sagen, wo das naechste Rohoel liegt
	if (Kern)
	{
		const FString Oel = UTDKernplatz::OelHinweis(GetWorld(), Kern->GetActorLocation());
		if (!Oel.IsEmpty())
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: Oel-Hinweis: %s"), *Oel);
			Melde(TD_ZWEI(UTDKernplatz::OelHinweis(GetWorld(), Kern->GetActorLocation())));
		}
	}
	// 0.12 E4: Shop-Preise aus den Kaufzaehlern (ohne Einsatz Grundpreise)
	TDShop::SetzePreise(this);
}

void UTDEinsatzSubsystem::Beende()
{
	TD_NUR_SERVER()
	VersteckeHud();
	mAktiv = false;
	mFrei = false;
	if (ATDDefenseCore* Kern = mKern.Get())
	{
		Kern->mEinsatzAktiv = false;
		Kern->mEinsatzFrei = false;
		// 0.11 (Gegencheck Einsatz A5): Startkit-Merkmal bleibt - "beenden" und "starten" gab es sonst erneut.
		// Zugleich das Zeichen "an diesem Kern lief schon ein Einsatz" fuer den Start von Hand (Kern-Menue).
		Kern->mEinsatzPunkte = 0;
		Kern->mKontingentGekauft.Reset();
		Kern->mGekauftMit.Reset();
	}
	if (UTDWaveSubsystem* Waves = GetWorld()->GetSubsystem<UTDWaveSubsystem>())
	{
		Waves->SetManuell(false);
		Waves->StoppeLauf(TD_ZWEI(TDT(TEXT("Einsatz beendet."), TEXT("Operation ended."))));
		Waves->SetEndlos(false);
	}
	AktualisiereToDo();
	StelleRezepteWiederHer();
	// 0.12 E4: Shop-Preise aus den Kaufzaehlern (ohne Einsatz Grundpreise)
	TDShop::SetzePreise(this);
}

int32 UTDEinsatzSubsystem::LaufEnde() const
{
	const ATDDefenseCore* Kern = mKern.Get();
	return mAktiv && Kern ? Kern->mLaufEnde : 0;
}

FString UTDEinsatzSubsystem::WiederholeWelle(APlayerController* Spieler)
{
	TD_NUR_SERVER(FString())
	const ATDDefenseCore* Kern = mKern.Get();
	if (!Kern || Kern->mLaufEnde != 2)
	{
		return TDT(TEXT("Wiederholen geht nur nach einer Niederlage."), TEXT("Retry is only possible after a defeat."));
	}
	if (Kern->mLaufEndlos)
	{
		return TDT(TEXT("Ein Endlos-Lauf endet mit dem Kern - der nächste Lauf ist ein neues Spiel."), TEXT("An endless run ends with the Core - the next run is a new game."));
	}
	// 17.11. (P16/A10, Marius: Sitzungsname im Spielstandsnamen): nur Staende dieses Spiels, nie die eines anderen Spiels
	const FString Name = UTDLaufProtokoll::StandName(this, Kern->mLaufEndWelle, true);
	UFGSaveSystem* Speicher = UFGSaveSystem::Get(GetWorld());
	FSaveHeader Kopf;
	const AFGGameState* Zustand = GetWorld()->GetGameState<AFGGameState>();
	if (!Speicher || !Speicher->LoadSaveGameHeaderSync(Name, Kopf) || (Zustand && Kopf.SessionName != TDSitzungsName(Zustand)))
	{
		return TDF(TEXT("Kein Spielstand dieses Spiels vom Start der Welle %d gefunden (%s)."), TEXT("No save of this game from the start of wave %d found (%s)."), Kern->mLaufEndWelle, *Name);
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: Welle %d wiederholen, lade %s"), Kern->mLaufEndWelle, *Name);
	FLoadSaveFileParameters Parameter;
	Parameter.bEnableAdvancedGameSettings = Kopf.IsCreativeModeEnabled;
	Speicher->LoadSaveFile(Kopf, Parameter, Spieler);
	return TDF(TEXT("Lade den Stand vom Start der Welle %d ..."), TEXT("Loading the state from the start of wave %d ..."), Kern->mLaufEndWelle);
}

FString UTDEinsatzSubsystem::StarteNeu(APawn* Spieler)
{
	TD_NUR_SERVER(FString())
	ATDDefenseCore* Kern = mKern.Get();
	UTDWaveSubsystem* Waves = GetWorld()->GetSubsystem<UTDWaveSubsystem>();
	if (!Kern || !Waves)
	{
		return TDT(TEXT("Kein Abwehrkern."), TEXT("No Defense Core."));
	}
	const int32 Stufe = Waves->GetLaufStufe();
	const int32 Wellen = Waves->mWellenGesamt;
	// Startkit nur einmal je Einsatz, auch ueber den Neustart hinweg (sonst Material durch Verlieren)
	const bool bKit = Kern->mEinsatzStartkit;
	Beende();
	Kern->Aufladen();
	Kern->mEinsatzStartkit = bKit;
	TArray<FString> Meldungen;
	Starte(Kern, Stufe, Wellen, Spieler, Meldungen);
	UE_LOG(LogFicsitTD, Log, TEXT("Einsatz neu gestartet (Stufe %d, %d Wellen): %s"), Stufe, Wellen, *FString::Join(Meldungen, TEXT(" | ")));
	return TDT(TEXT("Neuer Durchgang ab Welle 1. Fabrik und Türme bleiben stehen, Coupons und Käufe beginnen von vorn."),
		TEXT("New run from wave 1. Factory and turrets stay, Coupons and purchases start over."));
}

FString UTDEinsatzSubsystem::BeendeNachEnde()
{
	TD_NUR_SERVER(FString())
	ATDDefenseCore* Kern = mKern.Get();
	Beende();
	if (ATDSpielstand* Stand = ATDSpielstand::Get(this))
	{
		Stand->mEinsatzBeendet = true;   // 16.11. (Nachpruefung E1): kein neuer Einsatz in diesem Spielstand
		UE_LOG(LogFicsitTD, Log, TEXT("Einsatz beendet: Spielstand frei, kein neuer Einsatz"));
	}
	if (Kern)
	{
		Kern->Aufladen();
		Kern->mLaufEnde = 0;
	}
	return TDT(TEXT("Einsatz beendet: keine Kontingente und Sperren mehr, die Welt bleibt frei zum Weiterbauen. Der Kern lässt sich abreißen, ein neuer Einsatz beginnt mit einem neuen Spiel."),
		TEXT("Operation ended: no more quotas or locks, the world stays free to keep building. The Core can be dismantled, a new operation starts with a new game."));
}

void UTDEinsatzSubsystem::Lade(ATDDefenseCore* Kern)
{
	TD_NUR_SERVER()
	mKern = Kern;
	mAktiv = Kern && Kern->mEinsatzAktiv;
	mFrei = Kern && Kern->mEinsatzFrei;
	// 0.11 (Gegencheck Einsatz A3, Marius 16.11.): Freies Bauen nur im Entwicklermodus - alte Staende schalten es ab
	if (mFrei && !UTDKernplatz::Entwicklermodus())
	{
		SetzeFrei(false);
		UE_LOG(LogFicsitTD, Log, TEXT("Einsatz geladen: Freies Bauen war an, ohne Entwicklermodus abgeschaltet"));
	}
	mBelegtZeit = -1.f;
	if (mAktiv)
	{
		Verbinde();
		// Auch beim Laden: Spielstaende aus aelteren Versionen bekommen neu hinzugekommene Startgebaeude (Test 0.20.0: MAM fehlte)
		SchalteStartFrei();
		AktualisiereGratisRezepte();
		GibStartInventar();   // 02.12.: alte Staende bekommen die Startplaetze (ohne doppelt zu zaehlen, was gekauft war)
		ZeigeHud();
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Einsatz geladen: aktiv %d, freies Bauen %d, Konto %d EP, gekauft %d Posten"), mAktiv, mFrei,
		Konto(), Kern ? Kern->mKontingentGekauft.Num() : 0);
	if (mAktiv)
	{
		// G3: Kontingente nach dem Laden (Zaehlung braucht die geladenen Gebaeude, deshalb kurz spaeter)
		FTimerHandle Handle;
		GetWorld()->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			TArray<FString> Teile;
			for (const FTDKontingentZeile& Z : KontingentZeilen())
			{
				Teile.Add(FString::Printf(TEXT("%s %d/%d"), *Z.Key, Z.Belegt, Z.Grenze));
			}
			UE_LOG(LogFicsitTD, Log, TEXT("Einsatz nach dem Laden: %s"), *FString::Join(Teile, TEXT(", ")));
		}), 5.f, false);
		// 0.10.0: Umstellung alter Staende, sobald das Spielerinventar da ist (Test 14.11.: der Spieler kam erst ~20 s nach dem Laden)
		mUmstellVersuche = 0;
		GetWorld()->GetTimerManager().SetTimer(mUmstellTimer, FTimerDelegate::CreateUObject(this, &UTDEinsatzSubsystem::UmstellungNachLaden), 2.f, true, 2.f);
	}
	// 0.12 E4: Shop-Preise aus den Kaufzaehlern (ohne Einsatz Grundpreise)
	TDShop::SetzePreise(this);
}

void UTDEinsatzSubsystem::UmstellungNachLaden()
{
	TD_NUR_SERVER()
	if (!SpielerInventar(GetWorld()) && ++mUmstellVersuche < 90)
	{
		return;   // noch kein Spieler: bis zu 3 min weiter warten
	}
	GetWorld()->GetTimerManager().ClearTimer(mUmstellTimer);
	if (!SpielerInventar(GetWorld()))
	{
		UE_LOG(LogFicsitTD, Warning, TEXT("Umstellung 0.10: nach 3 min kein Spielerinventar - Kampfdaten und wartende Coupons bleiben bis zum naechsten Nachreichen"));
		return;
	}
	const int32 Kampfdaten = TauscheAlteKampfdaten();
	const int32 Festplatten = GibOffeneFP();
	const int32 Coupons = GibOffeneCoupons();
	UE_LOG(LogFicsitTD, Log, TEXT("Umstellung 0.10 nach dem Laden (nach %d s): %d Kampfdaten getauscht, %d Festplatten und %d Coupons ins Inventar, Konto %d"),
		2 * (mUmstellVersuche + 1), Kampfdaten, Festplatten, Coupons, Konto());
}

void UTDEinsatzSubsystem::SetzeFrei(bool bFrei)
{
	TD_NUR_SERVER()
	mFrei = bFrei;
	if (ATDDefenseCore* Kern = mKern.Get())
	{
		Kern->mEinsatzFrei = bFrei;
	}
}

TArray<FString> UTDEinsatzSubsystem::StatusText()
{
	TArray<FString> Zeilen;
	if (!mAktiv)
	{
		Zeilen.Add(TDT(TEXT("Kein Einsatz aktiv (/td einsatz start [stufe] [wellen])."), TEXT("No operation active (/td einsatz start [stufe] [wellen]).")));
		return Zeilen;
	}
	Zeilen.Add(mFrei ? TDT(TEXT("Einsatz aktiv - FREIES BAUEN (Kontingente und Bausperre aus, /td einsatz frei aus)"),
			TEXT("Operation active - FREE BUILD (quotas and build lock off, /td einsatz frei aus)"))
		: TDT(TEXT("Einsatz aktiv - Kontingente gelten, Bauen während der Welle gesperrt (/td einsatz frei an)"),
			TEXT("Operation active - quotas apply, building is locked during a wave (/td einsatz frei an)")));
	ZaehleNeu();
	TArray<FString> Teile;
	TSet<FString> Gezeigt;
	for (const TPair<const TCHAR*, int32>& Eintrag : StartKontingent)
	{
		Teile.Add(FString::Printf(TEXT("%s %d/%d"), *TDAnzeige(Eintrag.Key), Belegt(Eintrag.Key), Grenze(Eintrag.Key)));
		Gezeigt.Add(Eintrag.Key);
	}
	if (const ATDDefenseCore* Kern = mKern.Get())
	{
		for (const TPair<FString, int32>& Kauf : Kern->mKontingentGekauft)
		{
			if (!Gezeigt.Contains(Kauf.Key))
			{
				Teile.Add(FString::Printf(TEXT("%s %d/%d"), *TDAnzeige(Kauf.Key), Belegt(Kauf.Key), Grenze(Kauf.Key)));
			}
		}
		Zeilen.Add(TDF(TEXT("Konto: %d Coupons"), TEXT("Balance: %d Coupons"), Konto()));
	}
	Zeilen.Add(TDT(TEXT("Kontingent: "), TEXT("Quota: ")) + FString::Join(Teile, TEXT(", ")));
	return Zeilen;
}

void UTDEinsatzSubsystem::HeileVerteidigung()
{
	TD_NUR_SERVER()
	// 16.11. (Nachpruefung F2): auch zu Beginn jeder Bohrwelle
	const UTDWaveSubsystem* WavesH = GetWorld()->GetSubsystem<UTDWaveSubsystem>();
	if (!mAktiv && !(WavesH && WavesH->IstBohrung()))
	{
		return;
	}
	if (ATDDefenseCore* Kern = mKern.Get())
	{
		Kern->LadeSchild();
	}
	if (UTDPionier* Pionier = UTDPionier::Get(this))
	{
		Pionier->WellenStart();
	}
	int32 Geheilt = 0;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		ITDDamageable* Ziel = Cast<ITDDamageable>(*It);
		if (Ziel && !It->IsA<ATDDefenseCore>() && Ziel->IsTDIntact() && Ziel->GetTDHealth() < Ziel->GetTDMaxHealth())
		{
			Ziel->HealTD(Ziel->GetTDMaxHealth());
			++Geheilt;
		}
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: %d Verteidigungsanlagen zu Wellenbeginn auf 100 %%"), Geheilt);
}

// ---- 0.11 Endlos-Wellen (Marius 15.11. nach dem Gegencheck) ----

void UTDEinsatzSubsystem::GibEndlosCoupons(int32 Anzahl, const FTDZwei& Grund)
{
	TD_NUR_SERVER()
	ATDDefenseCore* Kern = mKern.Get();
	if (!mAktiv || !Kern || Anzahl <= 0)
	{
		return;
	}
	Kern->mEinsatzPunkte += Anzahl;
	GibOffeneCoupons();
	Melde(TD_ZWEI(TDF(TEXT("%s: +%d Coupons (Konto %d)."), TEXT("%s: +%d Coupons (balance %d)."), *Grund.Jetzt(), Anzahl, Konto())));
}

void UTDEinsatzSubsystem::BieteEndlosBonusAn(int32 Welle)
{
	TD_NUR_SERVER()
	ATDDefenseCore* Kern = mKern.Get();
	if (!mAktiv || !Kern)
	{
		return;
	}
	Kern->mEndlosBonusOffen = false;
	// 02.12.2026 (Marius, Entscheidungen 9/10): alte Staende mit offener Wahl ohne Angebot bekommen erst ein festes Angebot fuer
	// die alten Wahlen (Kern-Karte 0, Festplatten), damit die Reihenfolge der Gruppen zu den offenen Wahlen passt
	for (int32 Alt = Kern->mBonusAngebot.Num() / 4; Alt < FMath::Max(0, Kern->mBonusOffen); ++Alt)
	{
		Kern->mBonusAngebot.Append({ Welle, 0, 4, -1 });
	}
	Kern->mBonusOffen = FMath::Max(0, Kern->mBonusOffen) + 1;   // 16.11. (E5): offene Wahlen sammeln sich
	LegeBonusAngebotFest(Kern, Welle);
	const UTDWaveSubsystem* Waves = GetWorld()->GetSubsystem<UTDWaveSubsystem>();
	const bool bEndlos = Waves && Waves->IstEndlos();
	UE_LOG(LogFicsitTD, Log, TEXT("%s: Bonuswahl nach Bosswelle %d angeboten"), bEndlos ? TEXT("Endlos") : TEXT("Einsatz"), Welle);
	// 21.11. (Marius, C10 "1 je Boss"): jede geschaffte Bosswelle bringt Talentpunkte, Rang nur noch Boni
	UTDPionier::BossGeschafft(this, Welle);
	// 21.11. (Marius, C11): eigenes Fenster mit Bericht und drei Karten (die Knoepfe im Kern-Menue bleiben fuer "spaeter")
	UTDBonusFenster::Zeige(this, Welle, bEndlos);
	// Die Zeile nennt die Karten der gerade offenen Wahl (bei mehreren offenen die aelteste - die kommt zuerst dran)
	Melde(TD_ZWEI(bEndlos ? TDF(TEXT("Bosswelle %d geschafft! Lange Pause - wähle im Kern-Menü (E am Kern) einen Bonus: %s, %s oder %s."),
		TEXT("Boss wave %d done! Long break - pick a bonus in the Core Menu (E at the Core): %s, %s or %s."), Welle,
		*BonusName(0), *BonusName(1), *BonusName(2))
		: TDF(TEXT("Phase geschafft! Wähle im Kern-Menü (E am Kern) einen Bonus: %s, %s oder %s."),
		TEXT("Phase complete! Pick a bonus in the Core Menu (E at the Core): %s, %s or %s."),
		*BonusName(0), *BonusName(1), *BonusName(2))));
}

bool UTDEinsatzSubsystem::EndlosBonusOffen() const
{
	const ATDDefenseCore* Kern = mKern.Get();
	return mAktiv && Kern && (Kern->mBonusOffen > 0 || Kern->mEndlosBonusOffen);
}

// ---------------------------------------------------------------------------------------------------------------
// 02.12.2026 (Marius, Entscheidungen 9 und 10; Konzept-Livetest-Punkte 5.3 Option B2): drei Karten aus drei Kategorien.
// Karte 0 Coupons (steigend mit der Phase), Karte 1 aus dem Kern-Pool, Karte 2 aus dem Ausbau-Pool. Karten mit festem Zweck
// (Gutschrift fuer Turmlevel bzw. Kontingente) sind Bonus.Zweckfaktor x die Coupon-Karte wert. Das Angebot wird beim Boss
// gewuerfelt (Startwert aus Kernplatz, Wellensaat, Ort und Welle) und im Kern gespeichert - Neuladen bringt kein neues.
// Koop: der Kern-Stand kommt beim Mitspieler ueber ATDZustand an, alle sehen dieselben Karten; wer zuerst klickt, waehlt.
// Werte vorlaeufig (Simulator-Abgleich offen).
// ---------------------------------------------------------------------------------------------------------------

/** Turmlinien der Karte Linien-Schwerpunkt (Index steht im Angebot) */
static const TCHAR* const TDBonusLinien[] = { TEXT("Bolzenturm"), TEXT("Gewehrturm"), TEXT("Teslaspule"), TEXT("Flammenwerfer"), TEXT("Nobelisk-Werfer") };
static constexpr int32 TDBonusLinienZahl = 5;

int32 UTDEinsatzSubsystem::BonusCoupons(int32 Welle)
{
	const int32 Phase = FMath::Max(1, Welle / 10);
	return FMath::Max(0, FMath::RoundToInt(TDBalance::Wert(TEXT("Bonus.Coupons.Basis"), 60.f) + TDBalance::Wert(TEXT("Bonus.Coupons.JePhase"), 20.f) * Phase));
}

/** Wert einer zweckgebundenen Gutschrift: Zweckfaktor x Coupon-Karte */
static int32 TDBonusGutschrift(int32 Welle)
{
	return FMath::RoundToInt(TDBalance::Wert(TEXT("Bonus.Zweckfaktor"), 1.5f) * UTDEinsatzSubsystem::BonusCoupons(Welle));
}

/** Schadensanteil je Linie: alle Stufen zusammen hoechstens Bonus.Linie.Max je Lauf */
static float TDLinienSumme(const ATDDefenseCore* Kern)
{
	int32 Stufen = 0;
	for (const TPair<FString, int32>& P : Kern->mLinienBonus)
	{
		Stufen += FMath::Max(0, P.Value);
	}
	return Stufen * TDBalance::Wert(TEXT("Bonus.Linie.Schaden"), 0.1f);
}

FString UTDEinsatzSubsystem::StaerksteLinie(const ATDDefenseCore* Kern, int32 Von, int32 Bis) const
{
	if (!Kern)
	{
		return FString();
	}
	TMap<FString, float> Schaden;
	for (const FTDWellenStat& W : Kern->mStatistik)
	{
		if (W.Welle < Von || W.Welle > Bis)
		{
			continue;
		}
		for (const FTDTurmStat& T : W.Tuerme)
		{
			Schaden.FindOrAdd(T.Art) += FMath::Max(0.f, T.Schaden);
		}
	}
	FString Beste;
	float Hoechster = 0.f;
	for (const TCHAR* Linie : TDBonusLinien)
	{
		const float S = Schaden.FindRef(Linie);
		if (S > Hoechster)
		{
			Hoechster = S;
			Beste = Linie;
		}
	}
	return Beste;
}

bool UTDEinsatzSubsystem::FestplattenSinnvoll() const
{
	const ATDDefenseCore* Kern = mKern.Get();
	const int32 Hat = FPImInventar() + (Kern ? Kern->mFPOffen : 0);
	for (const FTDForschungKnoten& K : TDForschung::Alle())
	{
		if (TDForschung::Zustand(this, K) == ETDForschungZustand::Moeglich && K.FP > Hat)
		{
			return true;
		}
	}
	return false;
}

void UTDEinsatzSubsystem::LegeBonusAngebotFest(ATDDefenseCore* Kern, int32 Welle)
{
	if (!Kern)
	{
		return;
	}
	uint32 Saat = HashCombine(GetTypeHash(Kern->mLaufPlatz), GetTypeHash(Welle));
	Saat = HashCombine(Saat, GetTypeHash(Kern->mLaufSaat));
	Saat = HashCombine(Saat, GetTypeHash(FIntVector(FMath::RoundToInt(Kern->GetActorLocation().X / 100.f), FMath::RoundToInt(Kern->GetActorLocation().Y / 100.f), FMath::RoundToInt(Kern->GetActorLocation().Z / 100.f))));
	FRandomStream Zufall(static_cast<int32>(Saat));
	// Kern-Pool: 0 voll heilen + Maximum, 1 Schild bis zum naechsten Boss (nur ohne Forschung Kern-Schild)
	TArray<int32> KernPool = { 0 };
	if (!TDForschung::Hat(this, TEXT("KernSchild")))
	{
		KernPool.Add(1);
	}
	// Ausbau-Pool: 0 Level-Gutschrift, 1 Kontingent-Gutschrift, 2 Energie-Splitter, 3 Linien-Schwerpunkt (staerkste Linie der Phase,
	// solange der Lauf unter Bonus.Linie.Max liegt), 4 Festplatten (nur wenn ein erforschbarer Knoten mehr kostet, als man hat)
	TArray<int32> AusbauPool = { 0, 1, 2 };
	FString Linie = StaerksteLinie(Kern, Welle - 9, Welle);
	if (!Linie.IsEmpty() && TDLinienSumme(Kern) + TDBalance::Wert(TEXT("Bonus.Linie.Schaden"), 0.1f) <= TDBalance::Wert(TEXT("Bonus.Linie.Max"), 0.2f) + 0.001f)
	{
		AusbauPool.Add(3);
	}
	if (FestplattenSinnvoll())
	{
		AusbauPool.Add(4);
	}
	int32 KernKarte = KernPool[Zufall.RandRange(0, KernPool.Num() - 1)];
	int32 AusbauKarte = AusbauPool[Zufall.RandRange(0, AusbauPool.Num() - 1)];
	// Selbsttest: Karte erzwingen (Test.Bonus.Kern / Test.Bonus.Ausbau, -1 = Zufall)
	const int32 TestKern = TDBalance::Ganz(TEXT("Test.Bonus.Kern"), -1);
	const int32 TestAusbau = TDBalance::Ganz(TEXT("Test.Bonus.Ausbau"), -1);
	if (TestKern >= 0 && TestKern <= 1)
	{
		KernKarte = TestKern;
	}
	if (TestAusbau >= 0 && TestAusbau <= 4)
	{
		AusbauKarte = TestAusbau;
		if (AusbauKarte == 3 && Linie.IsEmpty())
		{
			Linie = TDBonusLinien[0];
		}
	}
	int32 LinieNr = -1;
	for (int32 i = 0; i < TDBonusLinienZahl; ++i)
	{
		if (AusbauKarte == 3 && Linie == TDBonusLinien[i])
		{
			LinieNr = i;
		}
	}
	Kern->mBonusAngebot.Append({ Welle, KernKarte, AusbauKarte, LinieNr });
	UE_LOG(LogFicsitTD, Log, TEXT("Bonusangebot W%d: Karten Coupons %d, Kern %d, Ausbau %d (Linie %s), %d offene Wahl(en), festgeschrieben"), Welle,
		BonusCoupons(Welle), KernKarte, AusbauKarte, LinieNr >= 0 ? TDBonusLinien[LinieNr] : TEXT("-"), Kern->mBonusOffen);
}

// 04.12.2026 (Testfenster 3, Marius' Bild bei W21): offene Wahlen sammeln sich, die aelteste steht vorn. Ein Schild aus dem Angebot von
// W10, gewaehlt vor W21, galt nur "bis Welle 20" - schon vorbei, die Karte war wertlos. Der Schild zaehlt deshalb ab der Welle, in der
// gewaehlt wird: bis zur naechsten Bosswelle nach max(Angebotswelle, aktuelle Welle).
static int32 TDSchildBisWelle(const UWorld* Welt, int32 AngebotWelle)
{
	const UTDWaveSubsystem* Waves = Welt ? Welt->GetSubsystem<UTDWaveSubsystem>() : nullptr;
	const int32 Ab = FMath::Max(AngebotWelle, Waves ? Waves->GetWelle() : 0);
	return (Ab / 10 + 1) * 10;
}

int32 UTDEinsatzSubsystem::BonusWahlWelle() const
{
	int32 A[4];
	AktuellesAngebot(A);
	return A[0];
}

int32 UTDEinsatzSubsystem::BonusWahlenOffen() const
{
	const ATDDefenseCore* Kern = mKern.Get();
	return Kern ? FMath::Max(Kern->mBonusOffen, Kern->mEndlosBonusOffen ? 1 : 0) : 0;
}

void UTDEinsatzSubsystem::AktuellesAngebot(int32 Out[4]) const
{
	const ATDDefenseCore* Kern = mKern.Get();
	const UTDWaveSubsystem* Waves = GetWorld() ? GetWorld()->GetSubsystem<UTDWaveSubsystem>() : nullptr;
	if (Kern && Kern->mBonusAngebot.Num() >= 4)
	{
		for (int32 i = 0; i < 4; ++i)
		{
			Out[i] = Kern->mBonusAngebot[i];
		}
		return;
	}
	// alter Stand ohne festes Angebot: wie bisher Kern-LP und Festplatten, Coupons nach der letzten Bosswelle
	const int32 Welle = Waves ? FMath::Max(10, Waves->GetWelle() / 10 * 10) : 10;
	Out[0] = Welle;
	Out[1] = 0;
	Out[2] = 4;
	Out[3] = -1;
}

FString UTDEinsatzSubsystem::BonusName(int32 Nr) const
{
	int32 A[4];
	AktuellesAngebot(A);
	const int32 Welle = A[0];
	if (Nr <= 0)
	{
		return TDF(TEXT("+%d Coupons"), TEXT("+%d Coupons"), BonusCoupons(Welle));
	}
	if (Nr == 1)
	{
		if (A[1] == 1)
		{
			return TDF(TEXT("Kern-Schild %.0f bis Welle %d"), TEXT("Core shield %.0f until wave %d"), TDBalance::Wert(TEXT("Bonus.Kern.Schild"), 2000.f), TDSchildBisWelle(GetWorld(), Welle));
		}
		return TDF(TEXT("Kern voll heilen, Maximum +%.0f %%"), TEXT("Fully heal the Core, maximum +%.0f %%"), 100.f * TDBalance::Wert(TEXT("Einsatz.Bonus.KernMax"), 0.15f));
	}
	switch (A[2])
	{
	case 0: return TDF(TEXT("Level-Gutschrift %d Coupons"), TEXT("Level credit %d Coupons"), TDBonusGutschrift(Welle));
	case 1: return TDF(TEXT("Kontingent-Gutschrift %d Coupons"), TEXT("Quota credit %d Coupons"), TDBonusGutschrift(Welle));
	case 2: return TDF(TEXT("%d Energie-Splitter"), TEXT("%d Power Shards"), TDBalance::Ganz(TEXT("Bonus.Splitter"), 3));
	case 3: return TDF(TEXT("%s: Schaden +%.0f %%"), TEXT("%s: damage +%.0f %%"), *Anzeige(TDBonusLinien[FMath::Clamp(A[3], 0, TDBonusLinienZahl - 1)]),
		100.f * TDBalance::Wert(TEXT("Bonus.Linie.Schaden"), 0.1f));
	default: return TDF(TEXT("+%d Festplatten"), TEXT("+%d Hard Drives"), TDBalance::Ganz(TEXT("Bonus.Festplatten"), 5));
	}
}

FString UTDEinsatzSubsystem::BonusText(int32 Nr) const
{
	int32 A[4];
	AktuellesAngebot(A);
	const float Zweck = TDBalance::Wert(TEXT("Bonus.Zweckfaktor"), 1.5f);
	if (Nr <= 0)
	{
		return TDF(TEXT("Sofort mehr Geld für Kontingente und Ausrüstung. Wächst mit jeder Phase (jetzt Phase %d)."),
			TEXT("More money right away for quotas and gear. Grows with every phase (now phase %d)."), FMath::Max(1, A[0] / 10));
	}
	if (Nr == 1)
	{
		return A[1] == 1
			? TDT(TEXT("Zu jedem Wellenstart bis zum nächsten Boss bekommt der Kern einen Schild, der zuerst den Schaden schluckt."),
				TEXT("At every wave start until the next boss the Core gets a shield that absorbs damage first."))
			: TDT(TEXT("Heilt den Kern ganz und hebt sein Maximum für den Rest des Laufs."), TEXT("Fully heals the Core and raises its maximum for the rest of the run."));
	}
	switch (A[2])
	{
	case 0: return TDF(TEXT("Zahlt Turmlevel im Turmfenster, bevor deine Coupons dran sind. Nur für Turmlevel, deshalb %.1f-mal so viel wie die Coupon-Karte."),
		TEXT("Pays for turret levels in the turret window before your Coupons. Turret levels only, so it is worth %.1f times the Coupon card."), Zweck);
	case 1: return TDF(TEXT("Erstattet deine nächsten Kontingent-Käufe (Kern-Menü oder AWESOME-Shop) bis zu diesem Betrag. Nur für Kontingente, deshalb %.1f-mal so viel wie die Coupon-Karte."),
		TEXT("Refunds your next quota purchases (Core Menu or AWESOME Shop) up to this amount. Quotas only, so it is worth %.1f times the Coupon card."), Zweck);
	case 2: return TDT(TEXT("Zum Übertakten von Türmen und Maschinen."), TEXT("For overclocking turrets and machines."));
	case 3: return TDF(TEXT("Deine stärkste Turmlinie dieser Phase trifft für den Rest des Laufs härter (alle Schwerpunkte zusammen höchstens +%.0f %% je Lauf)."),
		TEXT("Your strongest turret line of this phase hits harder for the rest of the run (all focus cards together at most +%.0f %% per run)."),
		100.f * TDBalance::Wert(TEXT("Bonus.Linie.Max"), 0.2f));
	default: return TDT(TEXT("Mehr Forschung im MAM - ein erforschbarer Knoten kostet gerade mehr, als du hast."), TEXT("More research in the MAM - a node you can research costs more than you have."));
	}
}

float UTDEinsatzSubsystem::LinienFaktor(const FString& Turm) const
{
	const ATDDefenseCore* Kern = mKern.Get();
	const int32 Stufen = Kern && mAktiv ? Kern->mLinienBonus.FindRef(Turm) : 0;
	return Stufen > 0 ? 1.f + Stufen * TDBalance::Wert(TEXT("Bonus.Linie.Schaden"), 0.1f) : 1.f;
}

FString UTDEinsatzSubsystem::WaehleEndlosBonus(int32 Nr)
{
	TD_NUR_SERVER(FString())
	ATDDefenseCore* Kern = mKern.Get();
	if (!EndlosBonusOffen() || !Kern)
	{
		return TDT(TEXT("Gerade ist kein Bonus offen."), TEXT("No bonus available right now."));
	}
	// 16.11. (Nachpruefung E4): nicht mitten in der Welle (sonst Notheilung, obwohl der Laden zu ist)
	const UTDWaveSubsystem* WavesB = GetWorld()->GetSubsystem<UTDWaveSubsystem>();
	if (WavesB && WavesB->LaeuftWelle())
	{
		return TDT(TEXT("Den Bonus wählst du zwischen den Wellen - er bleibt offen."), TEXT("Pick the bonus between waves - it stays available."));
	}
	if (Kern->mEndlosBonusOffen && Kern->mBonusOffen <= 0)
	{
		Kern->mBonusOffen = 1;   // alter Stand mit Ja/Nein-Merkmal
	}
	// Angebot dieser Wahl merken, bevor es aus dem Kern verschwindet
	int32 A[4];
	AktuellesAngebot(A);
	const int32 Welle = A[0];
	const FTDZwei Karte = TD_ZWEI(BonusName(Nr));
	Kern->mEndlosBonusOffen = false;
	Kern->mBonusOffen = FMath::Max(0, Kern->mBonusOffen - 1);
	if (Kern->mBonusAngebot.Num() >= 4)
	{
		Kern->mBonusAngebot.RemoveAt(0, 4);
	}
	FString Text;
	FTDZwei Zeile;   // 0.14 (E5): dieselbe Zeile fuer den Chat an alle, in beiden Sprachen
	const bool bDepot = TDNetz::DepotModus(this);
	if (Nr == 0)
	{
		const int32 N = BonusCoupons(Welle);
		Kern->mEinsatzPunkte += N;
		GibOffeneCoupons();
		// Befund Testfenster 4: mit Mitspielern liegt der Bonus im Depot - "Konto" waere Depot plus Inventar dessen, der geklickt hat
		Zeile = TD_ZWEI(bDepot ? TDF(TEXT("Bonus: +%d Coupons ins Depot am Kern (jetzt %d)."), TEXT("Bonus: +%d Coupons to the depot at the Core (now %d)."), N, Kern->mEinsatzPunkte)
			: TDF(TEXT("Bonus: +%d Coupons (Konto %d)."), TEXT("Bonus: +%d Coupons (balance %d)."), N, Konto()));
	}
	else if (Nr == 1 && A[1] == 1)
	{
		// Schild zu jedem Wellenstart bis einschliesslich der naechsten Bosswelle
		const int32 Bis = TDSchildBisWelle(GetWorld(), Welle);
		Kern->mBonusSchildBisWelle = FMath::Max(Kern->mBonusSchildBisWelle, Bis);
		const float Menge = TDBalance::Wert(TEXT("Bonus.Kern.Schild"), 2000.f);
		Zeile = TD_ZWEI(TDF(TEXT("Bonus: Kern-Schild %.0f zu jedem Wellenstart bis Welle %d."), TEXT("Bonus: Core shield %.0f at every wave start until wave %d."), Menge, Bis));
	}
	else if (Nr == 1)
	{
		// 16.11. (Nachpruefung E4, Marius): dauerhaft mehr Kern-LP; 02.12.: dazu voll heilen (Konzept 5.3 "Kern voll heilen und +15 %")
		++Kern->mKernBonusStufen;
		const float Geheilt = Kern->HealTD(Kern->GetTDMaxHealth());
		Zeile = TD_ZWEI(TDF(TEXT("Bonus: Kern voll geheilt (+%.0f LP), Maximum dauerhaft %.0f LP."), TEXT("Bonus: Core fully healed (+%.0f HP), maximum now %.0f HP."),
			Geheilt, Kern->GetTDMaxHealth()));
	}
	else
	{
		switch (A[2])
		{
		case 0:
		{
			const int32 G = TDBonusGutschrift(Welle);
			Kern->mGutschriftLevel += G;
			Zeile = TD_ZWEI(TDF(TEXT("Bonus: Level-Gutschrift %d Coupons (jetzt %d) - zahlt Turmlevel im Turmfenster zuerst."),
				TEXT("Bonus: level credit %d Coupons (now %d) - pays for turret levels in the turret window first."), G, Kern->mGutschriftLevel));
			break;
		}
		case 1:
		{
			const int32 G = TDBonusGutschrift(Welle);
			Kern->mGutschriftKontingent += G;
			Zeile = TD_ZWEI(TDF(TEXT("Bonus: Kontingent-Gutschrift %d Coupons (jetzt %d) - Kontingent-Käufe werden bis dahin erstattet."),
				TEXT("Bonus: quota credit %d Coupons (now %d) - quota purchases are refunded up to that amount."), G, Kern->mGutschriftKontingent));
			break;
		}
		case 2:
		{
			const int32 N = TDBalance::Ganz(TEXT("Bonus.Splitter"), 3);
			TMap<UClass*, int32> Splitter;
			if (UClass* Klasse = LoadClass<UFGItemDescriptor>(nullptr, TEXT("/Game/FactoryGame/Resource/Environment/Crystal/Desc_CrystalShard.Desc_CrystalShard_C")))
			{
				Splitter.Add(Klasse, N);
			}
			if (Splitter.Num())
			{
				GibMaterial(Splitter);   // ins Inventar, bei vollem Inventar wartet es am Kern (Statuszeile)
			}
			Zeile = TD_ZWEI(TDF(TEXT("Bonus: %d Energie-Splitter (Inventar, bei vollem Inventar am Kern)."), TEXT("Bonus: %d Power Shards (inventory, or at the Core if it is full)."), N));
			break;
		}
		case 3:
		{
			const FString Linie = TDBonusLinien[FMath::Clamp(A[3], 0, TDBonusLinienZahl - 1)];
			++Kern->mLinienBonus.FindOrAdd(Linie);
			Zeile = TD_ZWEI(TDF(TEXT("Bonus: %s macht für den Rest des Laufs +%.0f %% Schaden (Schwerpunkte zusammen +%.0f %%)."),
				TEXT("Bonus: %s deals +%.0f %% damage for the rest of the run (focus cards together +%.0f %%)."), *Anzeige(Linie),
				100.f * (LinienFaktor(Linie) - 1.f), 100.f * TDLinienSumme(Kern)));
			break;
		}
		default:
		{
			const int32 N = TDBalance::Ganz(TEXT("Bonus.Festplatten"), 5);
			Kern->mFPOffen += N;
			GibOffeneFP();
			Zeile = TD_ZWEI(bDepot ? TDF(TEXT("Bonus: +%d Festplatten ins Depot am Kern (jetzt %d)."), TEXT("Bonus: +%d Hard Drives to the depot at the Core (now %d)."), N, Kern->mFPOffen)
				: TDF(TEXT("Bonus: +%d Festplatten, jetzt %d im Inventar."), TEXT("Bonus: +%d Hard Drives, now %d in your inventory."), N, FPImInventar()));
			break;
		}
		}
	}
	Text = Zeile.Jetzt();   // Antwort in der Sprache dessen, der gewaehlt hat (UTDFernruf erzwingt sie)
	UE_LOG(LogFicsitTD, Log, TEXT("Bonus %d gewaehlt: %s (Bosswelle %d, Kern-Karte %d, Ausbau-Karte %d, noch %d offen)"), Nr, *Karte.De, Welle, A[1], A[2], Kern->mBonusOffen);
	Melde(Zeile);
	return Text;
}

// 0.14 (Fahrplan E2, Marius 25.11.2026): Bestwerte liegen im Profil des Spielers (UTDProfil, Saved/FicsitTD/<Konto>/Profil.json).
// Spielerzahl fuer die Wertung: bis Koop steht immer 1 (eigene Wertung je Spielerzahl ist entschieden, das Feld gibt es schon).
// 0.14 (E6): eigene Wertung je Spielerzahl - es zaehlen die beim Ende verbundenen Spieler.
/** 05.12. (K5): Modus-Schluessel im Profil - Endlos, Karten (Kern eines Karten-Laufs) oder Einsatz */
static const TCHAR* TDLaufModus(const UTDEinsatzSubsystem* Einsatz, bool bEndlos)
{
	const ATDDefenseCore* Kern = Einsatz ? Einsatz->GetKern() : nullptr;
	return bEndlos ? TEXT("Endlos") : (Kern && Kern->IstKartenKern()) ? TEXT("Karten") : TEXT("Einsatz");
}

static int32 TDWertungSpieler(const UObject* Kontext)
{
	return FMath::Max(1, TDNetz::SpielerZahl(Kontext));
}

int32 UTDEinsatzSubsystem::EndlosBestwert(const UObject* Kontext, const FString& Platz, int32 Stufe)
{
	UTDProfil* Profil = UTDProfil::Get(Kontext);
	if (!Profil)
	{
		return 0;
	}
	const int32 Hier = Profil->Bestwert(TEXT("Endlos"), Platz, Stufe, TDWertungSpieler(Kontext));
	return Hier > 0 ? Hier : Profil->Bestwert(TEXT("Endlos"), UTDProfil::AlleOrte(), Stufe, TDWertungSpieler(Kontext));
}

FTDZwei UTDEinsatzSubsystem::WerteEndlosAus(int32 ErreichteWelle, int32 Stufe)
{
	TD_NUR_SERVER(FTDZwei())
	// 0.14 (E6): jedes Ende geht an alle Rechner (Abschlussfenster, eigenes Profil der Mitspieler) - auch ohne Wertung
	mLetzteAntwort = FTDProfilAntwort();
	bool bGewertetE6 = false;
	const FString PlatzE6 = mKern.IsValid() && !mKern->mLaufPlatz.IsEmpty() ? mKern->mLaufPlatz : FString(TEXT("Platz"));
	ON_SCOPE_EXIT { SendeLaufEnde(TEXT("Endlos"), PlatzE6, FMath::Clamp(Stufe, 0, 3), ErreichteWelle, 0, false, bGewertetE6); };
	if (mKern.IsValid())
	{
		TDAda::Sage(this, mKern.Get(), TEXT("EndlosEnde"));
	}
	// 16.11. (Nachpruefung E8): wie im Einsatz - Eingriffe und erweiterte Spieleinstellungen: ohne Wertung
	const ATDDefenseCore* KernW = mKern.Get();
	const AFGGameState* SpielW = GetWorld()->GetGameState<AFGGameState>();
	if ((KernW && KernW->mLaufEingriffe > 0) || (SpielW && TDKreativModusAn(SpielW)))
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Endlos: Lauf beendet, %d Wellen, ohne Wertung (Eingriffe oder erweiterte Spieleinstellungen)"), ErreichteWelle);
		return TD_ZWEI(TDF(TEXT("%d Wellen geschafft - ohne Wertung (Eingriffe oder erweiterte Spieleinstellungen)."), TEXT("%d waves done - not ranked (interventions or advanced game settings)."), ErreichteWelle));
	}
	// 0.14 (Marius 25.11.): Bestwert je Kernplatz und Stufe (bis 0.13 im Code nur je Stufe, entschieden war am 15.11. "je Startgebiet")
	FTDProfilEreignis E;
	E.Modus = TEXT("Endlos");
	E.Platz = KernW && !KernW->mLaufPlatz.IsEmpty() ? KernW->mLaufPlatz : FString(TEXT("Platz"));
	E.Stufe = FMath::Clamp(Stufe, 0, 3);
	E.Spieler = TDWertungSpieler(this);
	E.Wert = ErreichteWelle;
	FTDProfilAntwort A;
	if (UTDProfil* Profil = UTDProfil::Get(this))
	{
		A = Profil->Melde(E);
	}
	bGewertetE6 = true;
	mLetzteAntwort = A;
	UE_LOG(LogFicsitTD, Log, TEXT("Endlos: Lauf beendet, %d Wellen geschafft (%s Stufe %d, Bestwert vorher %d%s, alle Orte %d)"), ErreichteWelle, *E.Platz, Stufe, A.Vorher,
		A.bNeuerBestwert ? TEXT(", neuer Bestwert") : TEXT(""), A.AlleOrte);
	if (A.bNeuerBestwert && A.Vorher > 0)
	{
		return TD_ZWEI(TDF(TEXT("%d Wellen geschafft - NEUER BESTWERT an diesem Kernplatz (vorher %d)!"), TEXT("%d waves done - NEW BEST at this core site (before %d)!"), ErreichteWelle, A.Vorher));
	}
	if (A.bNeuerBestwert && A.AlleOrte > 0)
	{
		return TD_ZWEI(TDF(TEXT("%d Wellen geschafft - erster Bestwert an diesem Kernplatz (bisher an allen Orten: %d)."), TEXT("%d waves done - first best at this core site (so far at all sites: %d)."), ErreichteWelle, A.AlleOrte));
	}
	return TD_ZWEI(A.bNeuerBestwert ? TDF(TEXT("%d Wellen geschafft - erster Bestwert an diesem Kernplatz."), TEXT("%d waves done - first best at this core site."), ErreichteWelle)
		: TDF(TEXT("%d Wellen geschafft, Bestwert an diesem Kernplatz %d."), TEXT("%d waves done, best at this core site %d."), ErreichteWelle, A.Vorher));
}

// ---------------------------------------------------------------------------------------------------------------
// 0.14 (E6): Lauf-Ende an alle Rechner, Bestwert als Ziel

void UTDEinsatzSubsystem::SendeLaufEnde(const FString& Modus, const FString& Platz, int32 Stufe, int32 Welle, int32 KernProzent, bool bSieg, bool bGewertet, int32 PlaetzeMax)
{
	const UTDWaveSubsystem* Waves = GetWorld()->GetSubsystem<UTDWaveSubsystem>();
	const int32 Spieler = TDWertungSpieler(this);
	const int32 Gesamt = Waves ? Waves->GetWellenGesamt() : 0;
	UE_LOG(LogFicsitTD, Log, TEXT("Lauf-Ende an alle Rechner: %s %s Stufe %d, %d Spieler, Welle %d von %d, Kern %d %%, %s, %s%s"), *Modus, *Platz, Stufe, Spieler, Welle, Gesamt,
		KernProzent, bSieg ? TEXT("Sieg") : TEXT("kein Sieg"), bGewertet ? TEXT("gewertet") : TEXT("ohne Wertung"),
		PlaetzeMax >= 0 ? *FString::Printf(TEXT(", hoechstens %d Plaetze gleichzeitig belegt"), PlaetzeMax) : TEXT(""));
	if (ATDZustand* Zustand = ATDZustand::Get(this))
	{
		Zustand->Multi_LaufEnde(Modus, Platz, Stufe, Spieler, Welle, Gesamt, KernProzent, bSieg, bGewertet, PlaetzeMax);
	}
	else
	{
		UE_LOG(LogFicsitTD, Warning, TEXT("Lauf-Ende: kein Zustandstraeger - Abschlussfenster und Profile der Mitspieler bleiben aus"));
	}
	// 0.14 (E7): Dienstakte am Laufende (Sieg, Sieg je Stufe, Vielfalt, alle Biome) - nach dem Bestwert, der schon im Profil steht
	TDDienstakte::NachLauf(this, mKern.Get(), Modus, Stufe, bSieg, bGewertet);
}

FString UTDEinsatzSubsystem::BestwertHierText() const
{
	const UWorld* World = GetWorld();
	const ATDDefenseCore* Kern = mKern.Get();
	const UTDWaveSubsystem* Waves = World ? World->GetSubsystem<UTDWaveSubsystem>() : nullptr;
	UTDProfil* Profil = UTDProfil::Get(this);
	if (!Kern || !Waves || !Profil || !Waves->LaeuftKernVerteidigung() || Waves->IstBohrung())
	{
		return FString();
	}
	const bool bEndlos = Waves->IstEndlos();
	const FString Platz = Kern->mLaufPlatz.IsEmpty() ? FString(TEXT("Platz")) : Kern->mLaufPlatz;
	const int32 Best = Profil->BesteWelle(TDLaufModus(this, bEndlos), Platz, FMath::Clamp(Waves->GetLaufStufe(), 0, 3), TDWertungSpieler(this));
	return Best > 0 ? TDF(TEXT("Bestwert hier: Welle %d"), TEXT("Best here: wave %d"), Best) : FString();
}

void UTDEinsatzSubsystem::PruefeBestwertUeberschritten(int32 GeschaffteWelle)
{
	TD_NUR_SERVER()
	ATDDefenseCore* Kern = mKern.Get();
	const UTDWaveSubsystem* Waves = GetWorld()->GetSubsystem<UTDWaveSubsystem>();
	UTDProfil* Profil = UTDProfil::Get(this);
	if (!Kern || !Waves || !Profil || Kern->mBestwertGemeldet || Waves->IstBohrung() || Kern->mLaufEingriffe > 0)
	{
		return;
	}
	if (const AFGGameState* Spiel = GetWorld()->GetGameState<AFGGameState>(); Spiel && TDKreativModusAn(Spiel))
	{
		return;   // Lauf ohne Wertung: kein Bestwert
	}
	const bool bEndlos = Waves->IstEndlos();
	const FString Platz = Kern->mLaufPlatz.IsEmpty() ? FString(TEXT("Platz")) : Kern->mLaufPlatz;
	const int32 Vorher = Profil->BesteWelle(TDLaufModus(this, bEndlos), Platz, FMath::Clamp(Waves->GetLaufStufe(), 0, 3), TDWertungSpieler(this));
	if (Vorher <= 0 || GeschaffteWelle <= Vorher)
	{
		return;
	}
	Kern->mBestwertGemeldet = true;
	UE_LOG(LogFicsitTD, Log, TEXT("Bestwert ueberschritten: %s %s, Welle %d geschafft (bisher %d) - einmalige Meldung"), TDLaufModus(this, bEndlos), *Platz, GeschaffteWelle, Vorher);
	Melde(TD_ZWEI(TDF(TEXT("NEUER BESTWERT an diesem Kernplatz: Welle %d geschafft (bisher %d)."), TEXT("NEW BEST at this core site: wave %d cleared (before %d)."), GeschaffteWelle, Vorher)));
	TDAda::Sage(this, Kern, TEXT("Bestwert"));
}

// ---------------------------------------------------------------------------------------------------------------
// 0.11 (Gegencheck Einsatz, Marius 16.11.): Phasenabschluss alle 10 Wellen, Abschlussbericht und Bestwert je Kernplatz und Stufe

TArray<FString> UTDEinsatzSubsystem::PhasenBericht(int32 Von, int32 Bis) const
{
	TArray<FString> Zeilen;
	const ATDDefenseCore* Kern = mKern.Get();
	if (!Kern)
	{
		return Zeilen;
	}
	float Tief = 100.f;
	int32 Gegner = 0, Coupons = 0, Platten = 0, Wellen = 0;
	TMap<FString, float> Schaden;
	for (const FTDWellenStat& W : Kern->mStatistik)
	{
		if (W.Welle < Von || W.Welle > Bis)
		{
			continue;
		}
		++Wellen;
		Tief = FMath::Min(Tief, W.KernEnde);
		Gegner += W.Gegner;
		Coupons += W.EP;
		Platten += W.FP;
		for (const FTDTurmStat& T : W.Tuerme)
		{
			Schaden.FindOrAdd(T.Art) += T.Schaden;
		}
	}
	if (Wellen == 0)
	{
		return Zeilen;
	}
	Zeilen.Add(TDF(TEXT("Wellen %d–%d: %d Gegner abgewehrt, tiefster Kernstand %.0f %%, %d Coupons, %d Festplatten."),
		TEXT("Waves %d–%d: %d enemies repelled, lowest Core %.0f %%, %d Coupons, %d Hard Drives."), Von, Bis, Gegner, Tief, Coupons, Platten));
	float Summe = 0.f;
	for (const TPair<FString, float>& P : Schaden)
	{
		Summe += P.Value;
	}
	if (Summe > 0.f)
	{
		Schaden.ValueSort([](float A, float B) { return A > B; });
		TArray<FString> Teile;
		for (const TPair<FString, float>& P : Schaden)
		{
			if (Teile.Num() >= 4)
			{
				break;
			}
			Teile.Add(FString::Printf(TEXT("%s %.0f %%"), *TDAnzeige(P.Key), 100.f * P.Value / Summe));
		}
		Zeilen.Add(TDF(TEXT("Schaden je Turmart: %s."), TEXT("Damage by turret type: %s."), *FString::Join(Teile, TEXT(", "))));
	}
	return Zeilen;
}

TArray<FTDZwei> UTDEinsatzSubsystem::PhasenBerichtZwei(int32 Von, int32 Bis) const
{
	// 27.11. (Befund F, Testfenster 5: der englische Mitspieler las Phasen- und Abschlussbericht auf Deutsch): PhasenBericht liest
	// nur, deshalb je Sprache einmal bauen. Gleiche Daten, gleiche Zeilenzahl.
	TArray<FString> De, En;
	{
		TDSprache::FErzwinge Sprache(0);
		De = PhasenBericht(Von, Bis);
	}
	{
		TDSprache::FErzwinge Sprache(1);
		En = PhasenBericht(Von, Bis);
	}
	TArray<FTDZwei> Zeilen;
	for (int32 i = 0; i < De.Num(); ++i)
	{
		Zeilen.Add(FTDZwei(De[i], En.IsValidIndex(i) ? En[i] : De[i]));
	}
	return Zeilen;
}

void UTDEinsatzSubsystem::Phasenabschluss(int32 Welle)
{
	TD_NUR_SERVER()
	if (!mAktiv || !mKern.IsValid())
	{
		return;
	}
	const int32 Phase = Welle / 10;
	Melde(TD_ZWEI(TDF(TEXT("PHASE %d ABGESCHLOSSEN"), TEXT("PHASE %d COMPLETE"), Phase)));
	for (const FTDZwei& Z : PhasenBerichtZwei(Welle - 9, Welle))
	{
		Melde(Z);
		UE_LOG(LogFicsitTD, Log, TEXT("Phasenabschluss %d: %s"), Phase, *Z.Hier());
	}
	BieteEndlosBonusAn(Welle);
}

FTDZwei UTDEinsatzSubsystem::WerteEinsatzAus(bool bSieg, int32 Welle, float KernAnteil)
{
	TD_NUR_SERVER(FTDZwei())
	ATDDefenseCore* Kern = mKern.Get();
	const UTDWaveSubsystem* Waves = GetWorld()->GetSubsystem<UTDWaveSubsystem>();
	if (!Kern || !Waves)
	{
		return FTDZwei();
	}
	const int32 Stufe = FMath::Clamp(Waves->GetLaufStufe(), 0, 3);
	const FString Platz = Kern->mLaufPlatz.IsEmpty() ? FString(TEXT("Platz")) : Kern->mLaufPlatz;
	// Abschlussbericht: der ganze Lauf aus der Wellenstatistik
	Melde(TD_ZWEI(bSieg ? TDT(TEXT("ABSCHLUSSBERICHT – Sieg"), TEXT("FINAL REPORT – Victory")) : TDT(TEXT("ABSCHLUSSBERICHT – Niederlage"), TEXT("FINAL REPORT – Defeat"))));
	for (const FTDZwei& Z : PhasenBerichtZwei(1, Welle))
	{
		Melde(Z);
		UE_LOG(LogFicsitTD, Log, TEXT("Abschlussbericht: %s"), *Z.Hier());
	}
	const int32 Erreicht = bSieg ? Welle : FMath::Max(0, Welle - 1);
	const int32 Wertung = Erreicht * 1000 + (bSieg ? FMath::Clamp(FMath::RoundToInt(KernAnteil), 1, 100) : 0);
	// 0.14 (E6): jedes Ende geht an alle Rechner (Abschlussfenster, eigenes Profil der Mitspieler) - auch ohne Wertung
	mLetzteAntwort = FTDProfilAntwort();
	bool bGewertetE6 = false;
	// 08.12. (K9, O5): Kartenherausforderung "hoechstens N Plaetze gleichzeitig belegt" - nur mit Sieg
	const FTDKartenDaten* LaufKarte = Kern->IstKartenKern() ? TDKarten::Finde(Kern->mLaufKarte) : nullptr;
	const int32 PlaetzeMax = LaufKarte ? Kern->mKartePlaetzeMax : -1;
	const bool bHerausforderung = LaufKarte && bSieg && TDKarten::HerausforderungErfuellt(*LaufKarte, PlaetzeMax);
	if (LaufKarte)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Karte: Lauf %s endet mit hoechstens %d Plaetzen gleichzeitig belegt, Herausforderung %d -> %s"), *Platz, PlaetzeMax,
			TDKarten::HerausforderungPlaetze(*LaufKarte), bHerausforderung ? TEXT("erfuellt") : bSieg ? TEXT("nicht erfuellt") : TEXT("ohne Sieg nicht gewertet"));
	}
	ON_SCOPE_EXIT { SendeLaufEnde(TDLaufModus(this, false), Platz, Stufe, Erreicht, bSieg ? FMath::Clamp(FMath::RoundToInt(KernAnteil), 1, 100) : 0, bSieg, bGewertetE6, PlaetzeMax); };
	TDAda::Sage(this, Kern, bSieg ? TEXT("Sieg") : TEXT("Niederlage"));
	// 16.11. (Nachpruefung E3, Marius): erweiterte Spieleinstellungen des Spiels machen den Lauf zum Lauf ohne Wertung
	if (const AFGGameState* Spiel = GetWorld()->GetGameState<AFGGameState>())
	{
		if (TDKreativModusAn(Spiel))
		{
			UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: Lauf %s Stufe %d ohne Wertung (erweiterte Spieleinstellungen)"), *Platz, Stufe);
			return TD_ZWEI(TDT(TEXT("Ohne Wertung: erweiterte Spieleinstellungen sind an."), TEXT("Not ranked: advanced game settings are on.")));
		}
	}
	if (Kern->mLaufEingriffe > 0)
	{
		UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: Lauf %s Stufe %d ohne Wertung (%d Eingriffe)"), *Platz, Stufe, Kern->mLaufEingriffe);
		return TD_ZWEI(TDF(TEXT("Ohne Wertung: %d Eingriffe in diesem Lauf."), TEXT("Not ranked: %d interventions in this run."), Kern->mLaufEingriffe));
	}
	// 0.14 (E2): ins Profil melden statt in Saved/FicsitTD/Bestwerte.json zu schreiben
	FTDProfilEreignis E;
	E.Modus = TDLaufModus(this, false);
	E.Platz = Platz;
	E.Stufe = Stufe;
	E.Spieler = TDWertungSpieler(this);
	E.Wert = Wertung;
	E.bSieg = bSieg;
	E.bHerausforderung = bHerausforderung;
	FTDProfilAntwort A;
	if (UTDProfil* Profil = UTDProfil::Get(this))
	{
		A = Profil->Melde(E);
	}
	bGewertetE6 = true;
	mLetzteAntwort = A;
	const int32 Alt = A.Vorher;
	// Sieg traegt den Kern-Rest (1..100) in den letzten drei Stellen, eine Niederlage 0
	auto Text = [](int32 W) -> FString
	{
		return W % 1000 > 0 ? TDF(TEXT("Sieg mit Kern %d %%"), TEXT("victory with Core %d %%"), W % 1000)
			: TDF(TEXT("%d Wellen"), TEXT("%d waves"), W / 1000);
	};
	const bool bNeu = A.bNeuerBestwert;
	UE_LOG(LogFicsitTD, Log, TEXT("Einsatz: Lauf %s Stufe %d gewertet %d (vorher %d%s)"), *Platz, Stufe, Wertung, Alt, bNeu ? TEXT(", neuer Bestwert") : TEXT(""));
	if (bNeu && Alt > 0)
	{
		return TD_ZWEI(TDF(TEXT("NEUER BESTWERT an diesem Kernplatz: %s (vorher %s)."), TEXT("NEW BEST at this core site: %s (before %s)."), *Text(Wertung), *Text(Alt)));
	}
	return TD_ZWEI(bNeu ? TDF(TEXT("Erster Bestwert an diesem Kernplatz: %s."), TEXT("First best at this core site: %s."), *Text(Wertung))
		: TDF(TEXT("Bestwert an diesem Kernplatz: %s."), TEXT("Best at this core site: %s."), *Text(Alt)));
}
