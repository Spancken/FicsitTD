#pragma once

#include "CoreMinimal.h"
#include "FGRemoteCallObject.h"
#include "TDFernruf.generated.h"

class ATDDefenseCore;
class ATDTurretBase;
class APlayerController;

/** Aktion eines Spielers im Kern-Menue oder Turmfenster; die Antwort des Servers nennt sie wieder */
UENUM()
enum class ETDAktion : uint8
{
	KernOeffnen,
	EinsatzStarten,
	WelleStarten,
	KorbKaufen,
	BonusWaehlen,
	Bohren,
	BohrungAbbrechen,
	EndeWiederholen,
	EndeNeustart,
	EndeBeenden,
	FreiUmschalten,
	Springen,
	TalentLernen,
	TalenteNeu,
	TurmLevel,
	TurmUebersteuern,
	TurmZielwahl,
	/** 0.14 (E4): Wegvorschau - die Wege rechnet der Server (Navigationsnetz), gezeigt werden sie beim Spieler */
	Wege,
	/** 0.14 (E4): der Server hat einen Bau dieses Spielers zurueckgenommen (Bauregel verletzt) */
	BauAbgelehnt,
};

/** Ein Posten des Warenkorbs (Unreal uebertraegt keine TMap) */
USTRUCT()
struct FICSITTD_API FTDKorbPosten
{
	GENERATED_BODY()
	UPROPERTY()
	FString Key;
	UPROPERTY()
	int32 Anzahl = 0;
};

DECLARE_MULTICAST_DELEGATE_ThreeParams(FTDFernAntwort, ETDAktion /*Aktion*/, const FString& /*Text*/, bool /*bOk*/);

/**
 * 0.14 (Fahrplan E3, Koop-Grundlage): der eine Weg einer Spieler-Eingabe zur Spiellogik.
 * Fenster rufen die Subsysteme nicht mehr selbst auf, sondern schicken die Aktion hierher. Der Server prueft jede Anfrage
 * neu (Rechte, Zustand) und antwortet dem Spieler mit einer Zeile fuer sein Fenster.
 * Im Einzelspieler und beim Host laufen Aufruf und Antwort sofort und im selben Aufruf durch - es ist derselbe Weg,
 * es gibt keinen zweiten nur fuer den Einzelspieler (Bericht B2, 3.1).
 * Je Spieler-Controller legt das Spiel ein Objekt an (eingetragen in UTDGameInstanceModule::RemoteCallObjects).
 * Kein NetMulticast hier (SML-Doku: stuerzt bei Mitspielern ab) - Nachrichten an alle gehen ueber ATDZustand.
 */
UCLASS()
class FICSITTD_API UTDFernruf : public UFGRemoteCallObject
{
	GENERATED_BODY()
public:
	/** Fernruf des Spielers; nullptr, solange das Spiel ihn noch nicht angelegt hat */
	static UTDFernruf* Fuer(APlayerController* Spieler);
	/** Name der Aktion fuer Log und Selbsttest */
	static const TCHAR* Name(ETDAktion Aktion);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// ---- Kern-Menue ----
	/** Menue geoeffnet: am Kern wartende Festplatten, Coupons und Baumaterial abholen */
	UFUNCTION(Server, Reliable)
	void Server_KernOeffnen(ATDDefenseCore* Kern);
	/** Laenge: 0 = 20, 1 = 30, 2 = 50 Wellen, 3 = Endlos. Nur der Host. */
	UFUNCTION(Server, Reliable)
	void Server_EinsatzStarten(ATDDefenseCore* Kern, int32 Laenge);
	UFUNCTION(Server, Reliable)
	void Server_WelleStarten();
	UFUNCTION(Server, Reliable)
	void Server_KorbKaufen(const TArray<FTDKorbPosten>& Korb);
	UFUNCTION(Server, Reliable)
	void Server_BonusWaehlen(int32 Nr);
	UFUNCTION(Server, Reliable)
	void Server_Bohren(ATDDefenseCore* Kern, int32 Stufe);
	UFUNCTION(Server, Reliable)
	void Server_BohrungAbbrechen();
	/** Nur der Host (Marius 25.11.) */
	UFUNCTION(Server, Reliable)
	void Server_EndeWiederholen();
	/** Nur Host im Entwicklermodus */
	UFUNCTION(Server, Reliable)
	void Server_EndeNeustart();
	/** Nur der Host */
	UFUNCTION(Server, Reliable)
	void Server_EndeBeenden();
	/** Nur Host im Entwicklermodus */
	UFUNCTION(Server, Reliable)
	void Server_FreiUmschalten();
	/** Nur Host im Entwicklermodus */
	UFUNCTION(Server, Reliable)
	void Server_Springen(int32 Welle);
	UFUNCTION(Server, Reliable)
	void Server_TalentLernen(int32 Zweig);
	UFUNCTION(Server, Reliable)
	void Server_TalenteNeu();
	/** 0.14 (E4): Wege der aktiven Fronten zum Kern berechnen; die Antwort (Client_Wege) zeigt sie beim Spieler an */
	UFUNCTION(Server, Reliable)
	void Server_Wege(ATDDefenseCore* Kern);
	/** Wege als ein Feld von Punkten und die Laenge jedes Wegs (Unreal uebertraegt keine Felder von Feldern) */
	UFUNCTION(Client, Reliable)
	void Client_Wege(ATDDefenseCore* Kern, const TArray<FVector>& Punkte, const TArray<int32>& Laengen, const FString& Bericht);
	/** 0.14 (E4): Zeile an genau diesen Spieler, ohne dass er etwas angefragt hat (z. B. Bau vom Server zurueckgenommen) */
	void Melde(ETDAktion Aktion, const FString& Text) { Antworte(Aktion, Text, false); }

	// ---- Turmfenster ----
	UFUNCTION(Server, Reliable)
	void Server_TurmLevel(ATDTurretBase* Turm);
	UFUNCTION(Server, Reliable)
	void Server_TurmUebersteuern(ATDTurretBase* Turm);
	UFUNCTION(Server, Reliable)
	void Server_TurmZielwahl(ATDTurretBase* Turm, int32 Modus, const FString& Familie);

	/** Antwort des Servers an genau diesen Spieler: Zeile fuer sein Fenster, bOk = die Aktion hat gewirkt */
	UFUNCTION(Client, Reliable)
	void Client_Antwort(ETDAktion Aktion, const FString& Text, bool bOk);

	/** Offene Fenster des Spielers haengen sich hier ein */
	FTDFernAntwort OnAntwort;

private:
	/** Antwort schicken und im Server-Log festhalten, wer was wollte */
	void Antworte(ETDAktion Aktion, const FString& Text, bool bOk);
	/** false = abgelehnt, die Antwort ist dann schon geschickt */
	bool NurHost(ETDAktion Aktion);
	bool NurEntwickler(ETDAktion Aktion);

	/** Pflichtfeld: ohne eine replizierte Eigenschaft uebertraegt Unreal das Objekt nicht (SML-Doku, Multiplayer) */
	UPROPERTY(Replicated)
	bool bDummy = true;
};
