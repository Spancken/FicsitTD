#include "TDFernruf.h"
#include "TDBalance.h"
#include "FicsitTDModule.h"
#include "TDNetz.h"
#include "TDDefenseCore.h"
#include "TDEinsatz.h"
#include "TDKernplatz.h"
#include "TDLaufProtokoll.h"
#include "TDPionier.h"
#include "TDSpielstand.h"
#include "TDSprache.h"
#include "TDTurretBase.h"
#include "TDWaveSubsystem.h"
#include "TDZustand.h"
#include "FGPlayerController.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"

// 0.14 (Fahrplan E3, 26.11.2026): Befehlsweg Fenster -> Server. Beschreibung in TDFernruf.h.
// Die Server-Funktionen sind die frueheren Knopf-Funktionen von UTDKernTerminal und UTDTurmInfo; die Fenster zeigen nur noch die Antwort.

// 0.14 (E5): Kopf jedes Server-Aufrufs. Die Spiellogik darunter handelt im Auftrag dieses Spielers (sein Inventar, seine
// Talente: TDNetz::Akteur) und baut ihre Antwort in seiner Sprache (TDT/TDF). Zeilen an alle (TD_ZWEI) bleiben zweisprachig.
#define TD_FERNRUF_KOPF \
	TDNetz::FAkteur AkteurImAufruf(GetOwnerPlayerController()); \
	TDSprache::FErzwinge SpracheImAufruf(AntwortSprache());

const TCHAR* UTDFernruf::Name(ETDAktion Aktion)
{
	switch (Aktion)
	{
	case ETDAktion::KernOeffnen: return TEXT("KernOeffnen");
	case ETDAktion::EinsatzStarten: return TEXT("EinsatzStarten");
	case ETDAktion::WelleStarten: return TEXT("WelleStarten");
	case ETDAktion::KorbKaufen: return TEXT("KorbKaufen");
	case ETDAktion::BonusWaehlen: return TEXT("BonusWaehlen");
	case ETDAktion::Bohren: return TEXT("Bohren");
	case ETDAktion::BohrungAbbrechen: return TEXT("BohrungAbbrechen");
	case ETDAktion::EndeWiederholen: return TEXT("EndeWiederholen");
	case ETDAktion::EndeNeustart: return TEXT("EndeNeustart");
	case ETDAktion::EndeBeenden: return TEXT("EndeBeenden");
	case ETDAktion::FreiUmschalten: return TEXT("FreiUmschalten");
	case ETDAktion::Springen: return TEXT("Springen");
	case ETDAktion::TalentLernen: return TEXT("TalentLernen");
	case ETDAktion::TalenteNeu: return TEXT("TalenteNeu");
	case ETDAktion::TurmLevel: return TEXT("TurmLevel");
	case ETDAktion::TurmUebersteuern: return TEXT("TurmUebersteuern");
	case ETDAktion::TurmZielwahl: return TEXT("TurmZielwahl");
	case ETDAktion::Wege: return TEXT("Wege");
	case ETDAktion::BauAbgelehnt: return TEXT("BauAbgelehnt");
	case ETDAktion::DepotAbheben: return TEXT("DepotAbheben");
	case ETDAktion::WelleErzwingen: return TEXT("WelleErzwingen");
	case ETDAktion::Starthilfe: return TEXT("Starthilfe");
	case ETDAktion::TurmTakt: return TEXT("TurmTakt");
	}
	return TEXT("?");
}

void UTDFernruf::Server_Wege_Implementation(ATDDefenseCore* Kern)
{
	TD_FERNRUF_KOPF
	// 0.14 (E4): die Wegsuche braucht das Navigationsnetz, das es nur auf dem Server gibt
	UWorld* World = GetWorld();
	UTDWaveSubsystem* Waves = World ? World->GetSubsystem<UTDWaveSubsystem>() : nullptr;
	if (!Waves || !Kern)
	{
		return;
	}
	FString Bericht;
	const TArray<TArray<FVector>> Wege = Waves->BerechneWege(Kern, Bericht);
	TArray<FVector> Punkte;
	TArray<int32> Laengen;
	for (const TArray<FVector>& Weg : Wege)
	{
		Laengen.Add(Weg.Num());
		Punkte.Append(Weg);
	}
	const AFGPlayerController* PC = GetOwnerPlayerController();
	UE_LOG(LogFicsitTD, Log, TEXT("Fernruf: Wege von %s -> %d Wege, %d Punkte: %s"), PC && PC->PlayerState ? *PC->PlayerState->GetPlayerName() : TEXT("?"),
		Laengen.Num(), Punkte.Num(), *Bericht);
	Client_Wege(Kern, Punkte, Laengen, Bericht);
}

void UTDFernruf::Client_Wege_Implementation(ATDDefenseCore* Kern, const TArray<FVector>& Punkte, const TArray<int32>& Laengen, const FString& Bericht)
{
	TArray<TArray<FVector>> Wege;
	int32 Start = 0;
	for (const int32 Laenge : Laengen)
	{
		if (Laenge < 0 || Start + Laenge > Punkte.Num())
		{
			break;
		}
		TArray<FVector>& Weg = Wege.AddDefaulted_GetRef();
		Weg.Append(&Punkte[Start], Laenge);
		Start += Laenge;
	}
	if (Kern)
	{
		Kern->ZeigeWege(Wege);
	}
	OnAntwort.Broadcast(ETDAktion::Wege, Bericht, Wege.Num() > 0);
}

UTDFernruf* UTDFernruf::Fuer(APlayerController* Spieler)
{
	AFGPlayerController* PC = Cast<AFGPlayerController>(Spieler);
	if (!PC)
	{
		return nullptr;
	}
	UTDFernruf* Ruf = PC->GetRemoteCallObjectOfClass<UTDFernruf>();
	if (!Ruf && PC->HasAuthority())
	{
		// Das Spiel legt die Objekte beim Anmelden des Spielers an. Fehlt es auf dem Server trotzdem, hier nachtragen -
		// sonst waeren im Einzelspieler alle Knoepfe tot. Die Warnung zeigt, dass der normale Weg nicht gegriffen hat.
		Ruf = Cast<UTDFernruf>(PC->RegisterRemoteCallObjectClass(UTDFernruf::StaticClass()));
		UE_LOG(LogFicsitTD, Warning, TEXT("Fernruf: fuer %s nicht angelegt - nachgetragen: %s"), *GetNameSafe(PC), Ruf ? TEXT("ok") : TEXT("FEHLGESCHLAGEN"));
	}
	return Ruf;
}

void UTDFernruf::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UTDFernruf, bDummy);
	DOREPLIFETIME(UTDFernruf, mEigeneTalente);
	DOREPLIFETIME(UTDFernruf, mBereit);
}

// ---------------- 0.14 (E5): Koop-Spielregeln ----------------

int32 UTDFernruf::AntwortSprache() const
{
	const AFGPlayerController* PC = GetOwnerPlayerController();
	return !PC || PC->IsLocalController() ? -1 : mSprache;
}

void UTDFernruf::SetzeEigenes(const TArray<int32>& Stufen, bool bBereit)
{
	// nur bei einer Aenderung zuweisen (Unreal vergleicht zwar selbst, das Feld soll aber nicht in jedem Takt neu entstehen)
	if (mEigeneTalente != Stufen)
	{
		mEigeneTalente = Stufen;
	}
	mBereit = bBereit;
}

bool UTDFernruf::IstBereit() const
{
	const AFGPlayerController* PC = GetOwnerPlayerController();
	if (PC && PC->HasAuthority())
	{
		const ATDZustand* Zustand = ATDZustand::Get(this);
		return Zustand && Zustand->IstBereit(PC);
	}
	return mBereit;
}

void UTDFernruf::Server_Sprache_Implementation(bool bEnglisch)
{
	mSprache = bEnglisch ? 1 : 0;
	UE_LOG(LogFicsitTD, Log, TEXT("Fernruf: %s spielt auf %s - Antworten an ihn in dieser Sprache"), *TDNetz::Name(GetOwnerPlayerController()), bEnglisch ? TEXT("Englisch") : TEXT("Deutsch"));
}

void UTDFernruf::Server_DepotAbheben_Implementation(int32 Art, int32 Anzahl)
{
	TD_FERNRUF_KOPF
	UWorld* World = GetWorld();
	UTDEinsatzSubsystem* Einsatz = World ? World->GetSubsystem<UTDEinsatzSubsystem>() : nullptr;
	if (!Einsatz)
	{
		return;
	}
	// 30.11. (Gegencheck 0.14, Entscheidung E5 (2): Coupons in Schritten von 25): der Server deckelt je Aufruf, der Mitspieler-Rechner
	// konnte sonst beliebig viel auf einmal verlangen. Festplatten weiter alle auf einmal.
	const int32 Schritt = FMath::Max(1, TDBalance::Ganz(TEXT("Depot.CouponSchritt"), 25));
	const int32 Hoechstens = Art == 1 ? (Anzahl > 0 ? Anzahl : MAX_int32) : FMath::Clamp(Anzahl > 0 ? Anzahl : Schritt, 1, Schritt);
	const int32 Gegeben = Art == 1 ? Einsatz->GibOffeneFP(Hoechstens, true) : Einsatz->GibOffeneCoupons(Hoechstens, true);
	const ATDDefenseCore* Kern = Einsatz->GetKern();
	const int32 Rest = Kern ? (Art == 1 ? Kern->mFPOffen : Kern->mEinsatzPunkte) : 0;
	FString Text;
	if (Gegeben <= 0)
	{
		Text = Rest > 0 ? TDT(TEXT("Dein Inventar ist voll."), TEXT("Your inventory is full."))
			: Art == 1 ? TDT(TEXT("Im Depot liegen keine Festplatten."), TEXT("There are no Hard Drives in the depot."))
			: TDT(TEXT("Im Depot liegen keine Coupons."), TEXT("There are no Coupons in the depot."));
	}
	else
	{
		Text = Art == 1 ? TDF(TEXT("%d Festplatten aus dem Depot ins Inventar (%d bleiben)."), TEXT("%d Hard Drives moved from the depot to your inventory (%d left)."), Gegeben, Rest)
			: TDF(TEXT("%d Coupons aus dem Depot ins Inventar (%d bleiben)."), TEXT("%d Coupons moved from the depot to your inventory (%d left)."), Gegeben, Rest);
	}
	Antworte(ETDAktion::DepotAbheben, Text, Gegeben > 0);
}

void UTDFernruf::Server_WelleErzwingen_Implementation()
{
	TD_FERNRUF_KOPF
	UWorld* World = GetWorld();
	UTDWaveSubsystem* Waves = World ? World->GetSubsystem<UTDWaveSubsystem>() : nullptr;
	if (!NurHost(ETDAktion::WelleErzwingen))
	{
		return;
	}
	if (!Waves || !Waves->LaeuftKernVerteidigung())
	{
		Antworte(ETDAktion::WelleErzwingen, TDT(TEXT("Es läuft kein Einsatz - zuerst \"Einsatz starten\"."), TEXT("No operation running - first \"Start operation\".")), false);
		return;
	}
	const bool bOk = Waves->NaechsteWelleJetzt();
	if (bOk)
	{
		if (ATDZustand* Zustand = ATDZustand::Get(this))
		{
			Zustand->LeereBereit();
		}
		if (const UTDEinsatzSubsystem* Einsatz = World->GetSubsystem<UTDEinsatzSubsystem>())
		{
			if (TDNetz::SpielerZahl(this) > 1)
			{
				Einsatz->Melde(TD_ZWEI(TDT(TEXT("Der Host startet die Welle sofort."), TEXT("The host starts the wave right away."))));
			}
		}
	}
	Antworte(ETDAktion::WelleErzwingen, bOk ? TDT(TEXT("Welle gestartet."), TEXT("Wave started.")) : TDT(TEXT("Die Welle läuft bereits."), TEXT("The wave is already running.")), bOk);
}

void UTDFernruf::Antworte(ETDAktion Aktion, const FString& Text, bool bOk)
{
	const AFGPlayerController* PC = GetOwnerPlayerController();
	const APlayerState* Wer = PC ? PC->PlayerState : nullptr;
	UE_LOG(LogFicsitTD, Log, TEXT("Fernruf: %s von %s%s -> %s%s%s"), Name(Aktion), Wer ? *Wer->GetPlayerName() : TEXT("?"),
		PC && PC->IsLocalController() ? TEXT(" (Host)") : TEXT(" (Mitspieler)"), bOk ? TEXT("ok") : TEXT("ohne Wirkung"),
		Text.IsEmpty() ? TEXT("") : TEXT(": "), *Text.Replace(TEXT("\n"), TEXT(" | ")));
	Client_Antwort(Aktion, Text, bOk);
}

bool UTDFernruf::NurHost(ETDAktion Aktion)
{
	if (TDNetz::IstHost(GetOwnerPlayerController()))
	{
		return true;
	}
	Antworte(Aktion, TDT(TEXT("Das kann nur der Host."), TEXT("Only the host can do this.")), false);
	return false;
}

bool UTDFernruf::NurEntwickler(ETDAktion Aktion)
{
	if (!UTDKernplatz::Entwicklermodus())
	{
		Antworte(Aktion, FString(), false);
		return false;
	}
	return NurHost(Aktion);
}

void UTDFernruf::Client_Antwort_Implementation(ETDAktion Aktion, const FString& Text, bool bOk)
{
	OnAntwort.Broadcast(Aktion, Text, bOk);
}

// ---------------- Kern-Menue ----------------

void UTDFernruf::Server_KernOeffnen_Implementation(ATDDefenseCore* Kern)
{
	TD_FERNRUF_KOPF
	UWorld* World = GetWorld();
	UTDEinsatzSubsystem* Einsatz = World ? World->GetSubsystem<UTDEinsatzSubsystem>() : nullptr;
	if (!Einsatz)
	{
		return;
	}
	// 16.11. (Nachpruefung F4): ohne Einsatz (Freies Spiel mit Abwehr, nach dem Laden) holt das Menue ueber diesen Kern ab
	Einsatz->SetzeAbwehrKern(Kern);
	TArray<FString> Zeilen;
	// 0.14 (E5): mit Mitspielern bleiben Coupons und Festplatten im Depot (GibOffene... gibt dann nichts aus) - abgehoben
	// wird ueber Server_DepotAbheben. Baumaterial holt, wer das Menue oeffnet.
	if (const int32 Nach = Einsatz->GibOffeneFP())
	{
		Zeilen.Add(TDF(TEXT("%d Festplatten ins Inventar nachgereicht."), TEXT("%d Hard Drives added to your inventory."), Nach));
	}
	if (const int32 Coupons = Einsatz->GibOffeneCoupons())
	{
		Zeilen.Add(TDF(TEXT("%d FICSIT-Coupons vom Kern ins Inventar geholt."), TEXT("%d FICSIT Coupons moved from the Core to your inventory."), Coupons));
	}
	if (const int32 Teile = Einsatz->GibOffenesMaterial())
	{
		Zeilen.Add(TDF(TEXT("%d Teile Baumaterial vom Kern ins Inventar geholt."), TEXT("%d building materials moved from the Core to your inventory."), Teile));
	}
	if (Zeilen.Num() > 0)
	{
		// wie bisher: die letzte Zeile steht im Menue
		Antworte(ETDAktion::KernOeffnen, Zeilen.Last(), true);
	}
}

void UTDFernruf::Server_EinsatzStarten_Implementation(ATDDefenseCore* Kern, int32 Laenge)
{
	TD_FERNRUF_KOPF
	UWorld* World = GetWorld();
	UTDEinsatzSubsystem* Einsatz = World ? World->GetSubsystem<UTDEinsatzSubsystem>() : nullptr;
	AFGPlayerController* PC = GetOwnerPlayerController();
	if (!Einsatz || !NurHost(ETDAktion::EinsatzStarten))
	{
		return;
	}
	const ATDSpielstand* Stand = ATDSpielstand::Get(this);
	if (!UTDKernplatz::Entwicklermodus() && ((Kern && Kern->mEinsatzStartkit) || (Stand && Stand->mEinsatzBeendet)))
	{
		Antworte(ETDAktion::EinsatzStarten, TDT(TEXT("An diesem Kern lief schon ein Einsatz. Ein neuer Lauf beginnt mit einem neuen Spiel."),
			TEXT("This Core already ran an operation. A new run starts with a new game.")), false);
		return;
	}
	TArray<FString> Meldungen;
	static const int32 Wellen[] = { 20, 30, 50, 0 };
	Einsatz->Starte(Kern, 1, Wellen[FMath::Clamp(Laenge, 0, 3)], PC ? PC->GetPawn() : nullptr, Meldungen);
	Antworte(ETDAktion::EinsatzStarten, FString::Join(Meldungen, TEXT("\n")), Einsatz->IstAktiv());
}

void UTDFernruf::Server_WelleStarten_Implementation()
{
	TD_FERNRUF_KOPF
	UWorld* World = GetWorld();
	UTDWaveSubsystem* Waves = World ? World->GetSubsystem<UTDWaveSubsystem>() : nullptr;
	if (!Waves || !Waves->LaeuftKernVerteidigung())
	{
		Antworte(ETDAktion::WelleStarten, TDT(TEXT("Es läuft kein Einsatz - zuerst \"Einsatz starten\"."), TEXT("No operation running - first \"Start operation\".")), false);
		return;
	}
	// 0.14 (E5, Marius 25.11.): mit Mitspielern ist der Knopf die Bereit-Meldung - die Welle startet, wenn alle bereit sind.
	// Der Host kann mit "Sofort starten" uebersteuern (Server_WelleErzwingen). Allein startet der Knopf wie bisher.
	ATDZustand* Zustand = ATDZustand::Get(this);
	if (Zustand && TDNetz::SpielerZahl(this) > 1 && !Waves->LaeuftWelle())
	{
		// der Start ist schon ausgeloest und haelt nur noch (Wegpruefung): keine neue Bereit-Runde
		if (Waves->GetCountdown() <= 0.f)
		{
			Antworte(ETDAktion::WelleStarten, TDT(TEXT("Die Welle startet bereits."), TEXT("The wave is already starting.")), false);
			return;
		}
		bool bGestartet = false;
		const FString Text = Zustand->MeldeBereit(GetOwnerPlayerController(), bGestartet);
		Antworte(ETDAktion::WelleStarten, Text, true);
		return;
	}
	const bool bOk = Waves->NaechsteWelleJetzt();
	Antworte(ETDAktion::WelleStarten, bOk ? TDT(TEXT("Welle gestartet."), TEXT("Wave started.")) : TDT(TEXT("Die Welle läuft bereits."), TEXT("The wave is already running.")), bOk);
}

void UTDFernruf::Server_KorbKaufen_Implementation(const TArray<FTDKorbPosten>& Korb)
{
	TD_FERNRUF_KOPF
	UWorld* World = GetWorld();
	UTDEinsatzSubsystem* Einsatz = World ? World->GetSubsystem<UTDEinsatzSubsystem>() : nullptr;
	if (!Einsatz)
	{
		return;
	}
	TMap<FString, int32> Tabelle;
	for (const FTDKorbPosten& P : Korb)
	{
		if (!P.Key.IsEmpty() && P.Anzahl > 0)
		{
			Tabelle.FindOrAdd(P.Key) += P.Anzahl;
		}
	}
	const int32 Vorher = Einsatz->Konto();
	const FString Text = Einsatz->KaufeKorb(Tabelle);
	const bool bOk = Einsatz->Konto() != Vorher;
	if (bOk)
	{
		Einsatz->AktualisiereToDo();
	}
	Antworte(ETDAktion::KorbKaufen, Text, bOk);
}

void UTDFernruf::Server_BonusWaehlen_Implementation(int32 Nr)
{
	TD_FERNRUF_KOPF
	UWorld* World = GetWorld();
	if (UTDEinsatzSubsystem* Einsatz = World ? World->GetSubsystem<UTDEinsatzSubsystem>() : nullptr)
	{
		// 0.14 (Befund Testfenster 3): "hat gewirkt" = eine offene Wahl wurde eingeloest. Vorher galt "danach ist keine mehr
		// offen" - mit zwei offenen Wahlen (nicht abgeholter Bonus) kam die Wahl an, die Antwort sagte aber "ohne Wirkung".
		const ATDDefenseCore* BonusKern = Einsatz->GetKern();
		const bool bOffen = Einsatz->EndlosBonusOffen();
		const int32 Vorher = BonusKern ? BonusKern->mBonusOffen : 0;
		const FString Text = Einsatz->WaehleEndlosBonus(Nr);
		const bool bEingeloest = bOffen && (!Einsatz->EndlosBonusOffen() || (BonusKern && BonusKern->mBonusOffen < Vorher));
		// 0.14 (E5, Marius 25.11.: "wer zuerst klickt, mit Chatzeile"): alle erfahren, wer gewaehlt hat
		if (bEingeloest && TDNetz::SpielerZahl(this) > 1)
		{
			const FString Wer = TDNetz::Name(GetOwnerPlayerController());
			Einsatz->Melde(TD_ZWEI(TDF(TEXT("%s hat den Bonus gewählt."), TEXT("%s picked the bonus."), *Wer)));
		}
		else if (!bEingeloest && !bOffen && TDNetz::SpielerZahl(this) > 1)
		{
			Antworte(ETDAktion::BonusWaehlen, TDT(TEXT("Ein anderer Spieler hat den Bonus schon gewählt."), TEXT("Another player already picked the bonus.")), false);
			return;
		}
		Antworte(ETDAktion::BonusWaehlen, Text, bEingeloest);
	}
}

void UTDFernruf::Server_Starthilfe_Implementation(bool bAn)
{
	TD_FERNRUF_KOPF
	UWorld* World = GetWorld();
	if (UTDEinsatzSubsystem* Einsatz = World ? World->GetSubsystem<UTDEinsatzSubsystem>() : nullptr)
	{
		const FString Text = Einsatz->SchalteStarthilfe(bAn);
		Einsatz->AktualisiereToDo();
		Antworte(ETDAktion::Starthilfe, Text, true);
	}
}

void UTDFernruf::Server_Bohren_Implementation(ATDDefenseCore* Kern, int32 Stufe)
{
	TD_FERNRUF_KOPF
	// 30.11. (Gegencheck 0.14 L4): der Chatbefehl war schon Host-only, der Fernruf nicht
	if (!NurHost(ETDAktion::Bohren))
	{
		return;
	}
	UWorld* World = GetWorld();
	UTDWaveSubsystem* Waves = World ? World->GetSubsystem<UTDWaveSubsystem>() : nullptr;
	UTDEinsatzSubsystem* Einsatz = World ? World->GetSubsystem<UTDEinsatzSubsystem>() : nullptr;
	if (!Waves || !Kern)
	{
		return;
	}
	FString Meldung;
	const bool bOk = Waves->StarteBohrung(Kern, Stufe, Meldung);
	if (Einsatz)
	{
		// 30.11. (Gegencheck 0.14 F6): die Startmeldung ging in der Sprache des Aufrufers an alle
		Einsatz->Melde(bOk ? FTDZwei(Waves->mBohrStartDe, Waves->mBohrStartEn) : FTDZwei(Meldung));
	}
	Antworte(ETDAktion::Bohren, Meldung, bOk);
}

void UTDFernruf::Server_BohrungAbbrechen_Implementation()
{
	TD_FERNRUF_KOPF
	if (!NurHost(ETDAktion::BohrungAbbrechen))   // 30.11. (L4)
	{
		return;
	}
	UWorld* World = GetWorld();
	if (UTDWaveSubsystem* Waves = World ? World->GetSubsystem<UTDWaveSubsystem>() : nullptr)
	{
		Antworte(ETDAktion::BohrungAbbrechen, Waves->BrecheBohrungAb(), true);
	}
}

void UTDFernruf::Server_EndeWiederholen_Implementation()
{
	TD_FERNRUF_KOPF
	UWorld* World = GetWorld();
	UTDEinsatzSubsystem* Einsatz = World ? World->GetSubsystem<UTDEinsatzSubsystem>() : nullptr;
	if (Einsatz && NurHost(ETDAktion::EndeWiederholen))
	{
		Antworte(ETDAktion::EndeWiederholen, Einsatz->WiederholeWelle(GetOwnerPlayerController()), true);
	}
}

void UTDFernruf::Server_EndeNeustart_Implementation()
{
	TD_FERNRUF_KOPF
	UWorld* World = GetWorld();
	UTDEinsatzSubsystem* Einsatz = World ? World->GetSubsystem<UTDEinsatzSubsystem>() : nullptr;
	if (Einsatz && NurEntwickler(ETDAktion::EndeNeustart))
	{
		const AFGPlayerController* PC = GetOwnerPlayerController();
		Antworte(ETDAktion::EndeNeustart, Einsatz->StarteNeu(PC ? PC->GetPawn() : nullptr), true);
	}
}

void UTDFernruf::Server_EndeBeenden_Implementation()
{
	TD_FERNRUF_KOPF
	UWorld* World = GetWorld();
	UTDEinsatzSubsystem* Einsatz = World ? World->GetSubsystem<UTDEinsatzSubsystem>() : nullptr;
	if (Einsatz && NurHost(ETDAktion::EndeBeenden))
	{
		Antworte(ETDAktion::EndeBeenden, Einsatz->BeendeNachEnde(), true);
	}
}

void UTDFernruf::Server_FreiUmschalten_Implementation()
{
	TD_FERNRUF_KOPF
	UWorld* World = GetWorld();
	UTDEinsatzSubsystem* Einsatz = World ? World->GetSubsystem<UTDEinsatzSubsystem>() : nullptr;
	if (!NurEntwickler(ETDAktion::FreiUmschalten))
	{
		return;
	}
	if (!Einsatz || !Einsatz->IstAktiv())
	{
		Antworte(ETDAktion::FreiUmschalten, TDT(TEXT("Freies Bauen gibt es nur im Einsatz."), TEXT("Free Build is only available in an operation.")), false);
		return;
	}
	const bool bAn = !Einsatz->IstFrei();
	if (bAn && UTDLaufProtokoll::bBalancing)
	{
		Antworte(ETDAktion::FreiUmschalten, TDT(TEXT("Im Balancing-Lauf ist Freies Bauen gesperrt (/td lauf balancing aus)."), TEXT("Free Build is locked in a balancing run (/td lauf balancing aus).")), false);
		return;
	}
	Einsatz->SetzeFrei(bAn);
	if (bAn)
	{
		if (UTDLaufProtokoll* Lauf = UTDLaufProtokoll::Get(this))
		{
			Lauf->Eingriff(TEXT("Freies Bauen"));
		}
	}
	Antworte(ETDAktion::FreiUmschalten, bAn ? TDT(TEXT("Freies Bauen AN: keine Kontingente, keine Bausperre. Forschung bleibt wie sie ist."), TEXT("Free Build ON: no quotas, no build lock. Research stays as it is."))
		: TDT(TEXT("Freies Bauen aus: Kontingente gelten wieder."), TEXT("Free Build off: quotas apply again.")), true);
}

void UTDFernruf::Server_Springen_Implementation(int32 Welle)
{
	TD_FERNRUF_KOPF
	UWorld* World = GetWorld();
	UTDWaveSubsystem* Waves = World ? World->GetSubsystem<UTDWaveSubsystem>() : nullptr;
	if (!Waves || Welle <= 0 || !NurEntwickler(ETDAktion::Springen))
	{
		return;
	}
	const bool bOk = Waves->SpringeZuWelle(Welle);
	if (bOk)
	{
		if (UTDLaufProtokoll* Lauf = UTDLaufProtokoll::Get(this))
		{
			Lauf->Eingriff(FString::Printf(TEXT("Testsprung zu Welle %d"), Welle));
		}
	}
	Antworte(ETDAktion::Springen, bOk ? TDF(TEXT("Test: nächste Welle ist jetzt %d."), TEXT("Test: next wave is now %d."), Welle)
		: TDT(TEXT("Springen geht nur in der Bauphase."), TEXT("Jumping only works in the build phase.")), bOk);
}

void UTDFernruf::Server_TalentLernen_Implementation(int32 Zweig)
{
	TD_FERNRUF_KOPF
	if (UTDPionier* Pionier = UTDPionier::Get(this))
	{
		Antworte(ETDAktion::TalentLernen, Pionier->Lerne(Zweig), true);
	}
}

void UTDFernruf::Server_TalenteNeu_Implementation()
{
	TD_FERNRUF_KOPF
	if (UTDPionier* Pionier = UTDPionier::Get(this))
	{
		Antworte(ETDAktion::TalenteNeu, Pionier->NeuVerteilen(), true);
	}
}

// ---------------- Turmfenster ----------------

void UTDFernruf::Server_TurmLevel_Implementation(ATDTurretBase* Turm)
{
	TD_FERNRUF_KOPF
	if (Turm)
	{
		const int32 Vorher = Turm->GetLevel();
		const FString Text = Turm->KaufeLevel();
		Antworte(ETDAktion::TurmLevel, Text, Turm->GetLevel() != Vorher);
	}
}

void UTDFernruf::Server_TurmUebersteuern_Implementation(ATDTurretBase* Turm)
{
	TD_FERNRUF_KOPF
	UTDPionier* Pionier = Turm ? UTDPionier::Get(Turm) : nullptr;
	if (Pionier)
	{
		Antworte(ETDAktion::TurmUebersteuern, Pionier->Uebersteuere(Turm), true);
	}
}

void UTDFernruf::Server_TurmZielwahl_Implementation(ATDTurretBase* Turm, int32 Modus, const FString& Familie)
{
	TD_FERNRUF_KOPF
	if (Turm)
	{
		Turm->SetzeZielwahl(Modus, Familie);
		Antworte(ETDAktion::TurmZielwahl, FString(), true);
	}
}

void UTDFernruf::Server_TurmTakt_Implementation(ATDTurretBase* Turm)
{
	TD_FERNRUF_KOPF
	if (Turm)
	{
		const int32 Vorher = Turm->TurmtaktWunsch();
		const FString Text = Turm->SchalteTurmtakt();
		Antworte(ETDAktion::TurmTakt, Text, Turm->TurmtaktWunsch() != Vorher);
	}
}
