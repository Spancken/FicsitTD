#pragma once

#include "CoreMinimal.h"
#include "Buildables/FGBuildable.h"
#include "FGClearanceData.h"
#include "TDDamageable.h"
#include "TDWellenStatistik.h"
#include "UObject/ObjectKey.h"
#include "TDDefenseCore.generated.h"

class ATDDecoy;

/**
 * Abwehrkern (Spielkonzept S1): das Ziel der Wellen im Modus Kern-Verteidigung. Gebaeude mit Lebenspunkten und Koedern
 * (Blueprint = Kopie des Aussichtsturms, reines AFGBuildable). Faellt er auf 0, ist der Lauf verloren - das Gebaeude bleibt
 * stehen und wird beim naechsten Start wieder aufgeladen. Der Energiekristall dreht sich und pulsiert; bei Schaden flackert er.
 * Steuerung vorerst per Chat: /td kern start|weiter|stop|status.
 */
UCLASS()
class FICSITTD_API ATDDefenseCore : public AFGBuildable, public ITDDamageable
{
	GENERATED_BODY()
public:
	ATDDefenseCore();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	virtual void GetClearanceData_Implementation(TArray<FFGClearanceData>& out_data) const override;
	virtual FText GetLookAtDecription_Implementation(class AFGCharacterPlayer* byCharacter, const FUseState& state) const override;
	/** Im Einsatz oder laufender Kern-Verteidigung nicht abreissbar (Test 0.55) */
	virtual bool CanDismantle_Implementation() const override { return !mEinsatzAktiv && !mLaufAktiv && Super::CanDismantle_Implementation(); }

	// ITDDamageable
	virtual void ApplyTDDamage(float Amount, const AActor* Causer) override;
	virtual bool IsTDIntact() const override { return mHealth > 0.f; }
	virtual float GetTDHealth() const override { return mHealth; }
	/** mit Forschung Kern-Panzerung x1,3 */
	virtual float GetTDMaxHealth() const override;
	/** Reparatur: heilt bis zum Maximum, liefert die tatsaechlich geheilten Lebenspunkte */
	virtual float HealTD(float Amount) override
	{
		if (!IsTDIntact() || Amount <= 0.f) return 0.f;
		const float Alt = mHealth;
		mHealth = FMath::Min(GetTDMaxHealth(), mHealth + Amount);
		return mHealth - Alt;
	}

	/** Volle Lebenspunkte (Start eines Laufs) */
	void Aufladen();
	/** 0.14 (E4, TDSpiegel.cpp): Mitspieler - den vom Server uebertragenen Stand in diesen Kern schreiben (Lebenspunkte, Lauf,
	 *  Einsatz, gekaufte Kontingente, Talente, Statistik). Der Kern eines Mitspielers wird nie gespeichert. */
	void UebernimmNetz(const class ATDZustand& Z);

	/** 01.12. (Befund D): Null-Bereich unter der Kernplattform (TDSperrePlattformTasche), nicht gespeichert - nach dem Laden neu gesetzt */
	TWeakObjectPtr<AActor> mPlattformSperre;

	/** Gespeicherter Stand eines laufenden Durchgangs (das Wellen-System schreibt ihn laufend, nach dem Laden setzt es fort) */
	UPROPERTY(SaveGame)
	bool mLaufAktiv = false;
	UPROPERTY(SaveGame)
	int32 mLaufWelle = 0;
	UPROPERTY(SaveGame)
	int32 mLaufWellenGesamt = 30;
	UPROPERTY(SaveGame)
	float mLaufCountdown = 0.f;
	/** 17.11. (P16/A9): Welle, die der Stand vom Wellenstart wiederholt - vor dem Speichern gesetzt, damit der Stand nicht von der
	 *  Reihenfolge Speichern/Hochzaehlen abhaengt (0 = keine Angabe, alte Staende) */
	UPROPERTY(SaveGame)
	int32 mLaufWiederholWelle = 0;
	UPROPERTY(SaveGame)
	float mLaufZwischen = 600.f;
	UPROPERTY(SaveGame)
	int32 mLaufStufe = 1;
	/** Wellen nur auf Befehl (Einsatz: Planung ohne Zeitdruck) */
	UPROPERTY(SaveGame)
	bool mLaufManuell = false;
	/** 0.11 (Gegencheck 15.11.): Lauf im Spielmodus Endlos-Wellen - am Kern gemerkt, damit ein spaeterer Moduswechsel ihn nicht kippt */
	UPROPERTY(SaveGame)
	bool mLaufEndlos = false;
	/** 0.11 (Marius 15.11.): nach einer Endlos-Bosswelle wartet eine Bonuswahl (Coupons, Kernreparatur, Festplatten) */
	UPROPERTY(SaveGame)
	bool mEndlosBonusOffen = false;
	/** 16.11. (Nachpruefung E5): Zahl der offenen Bonuswahlen - ein nicht abgeholter Bonus geht nicht mehr verloren */
	UPROPERTY(SaveGame)
	int32 mBonusOffen = 0;
	/** 16.11. (Nachpruefung E4, Marius): gewaehlte Boni "Kern" - je Wahl dauerhaft +10 % Kern-LP fuer diesen Lauf */
	UPROPERTY(SaveGame)
	int32 mKernBonusStufen = 0;
	/** 02.12.2026 (Marius, Entscheidungen 9 und 10): Angebot je offener Bonuswahl, je vier Zahlen [Welle, Kern-Karte, Ausbau-Karte,
	 *  Turmlinie der Karte Linien-Schwerpunkt (-1 = keine)]. Beim Boss festgelegt und gespeichert - Neuladen bringt kein neues
	 *  Angebot. Die erste Gruppe ist die Wahl, die gerade offen ist (UTDEinsatzSubsystem::BonusKarte). */
	UPROPERTY(SaveGame)
	TArray<int32> mBonusAngebot;
	/** 02.12.: Gutschriften aus der Ausbau-Karte - Coupons nur fuer Turmlevel bzw. nur fuer Kontingente */
	UPROPERTY(SaveGame)
	int32 mGutschriftLevel = 0;
	UPROPERTY(SaveGame)
	int32 mGutschriftKontingent = 0;
	/** 02.12.: Kern-Karte "Schild": Kern-Schild zu jedem Wellenstart bis einschliesslich dieser Welle (0 = keiner) */
	UPROPERTY(SaveGame)
	int32 mBonusSchildBisWelle = 0;
	/** 02.12.: Ausbau-Karte "Linien-Schwerpunkt": gewaehlte Stufen je Turmlinie (mTurmName), je Stufe Bonus.Linie.Schaden */
	UPROPERTY(SaveGame)
	TMap<FString, int32> mLinienBonus;
	/** 02.12.2026 (Marius, Entscheidungen 7 und 8): Starthilfe im HUD - erledigte Schritte (Bit N-1 = Schritt N), Ende gemeldet,
	 *  vom Spieler abgeschaltet. Ein erledigter Schritt bleibt erledigt. */
	UPROPERTY(SaveGame)
	int32 mStarthilfe = 0;
	UPROPERTY(SaveGame)
	bool mStarthilfeEnde = false;
	UPROPERTY(SaveGame)
	bool mStarthilfeAus = false;
	/** 0.12-dev Freies Spiel mit Abwehr: laeuft am Kern gerade eine Bohrung (wird nach dem Laden ohne Strafe beendet) */
	UPROPERTY(SaveGame)
	bool mLaufBohrung = false;
	/** 0.12-dev: ADA-Ansagen, die in diesem Lauf schon kamen (TDAda) */
	UPROPERTY(SaveGame)
	TArray<FString> mAdaGesagt;
	/** Erste Erfolge der Bohrung je Rohstoff und Stufe ("<Rohstoff-Klassenpfad>|<Stufe>") - Erstlohn nur einmal */
	UPROPERTY(SaveGame)
	TArray<FString> mBohrErfolge;
	/** Talentpunkte aus Erstlohn der Bohrung (zusaetzlich zu den Punkten aus dem Rang) */
	UPROPERTY(SaveGame)
	int32 mPionierBonusPunkte = 0;
	/** 0.9.6 (Gesamtreview 12.11.: nach Sieg oder Niederlage kein Ausweg): Ende des letzten Durchgangs - 0 offen, 1 Sieg, 2 Niederlage,
	 *  dazu die Welle. Das Kern-Menue bietet dann Welle wiederholen, neu starten oder Einsatz beenden. */
	UPROPERTY(SaveGame)
	int32 mLaufEnde = 0;
	UPROPERTY(SaveGame)
	int32 mLaufEndWelle = 0;
	/** 0.14 (E6): "Neuer Bestwert an diesem Kernplatz" wurde in diesem Lauf schon gemeldet (genau einmal, auch nach Neuladen) */
	UPROPERTY(SaveGame)
	bool mBestwertGemeldet = false;
	/** 0.11 (Gegencheck Einsatz, Marius 16.11.: Bestwert je Kernplatz und Stufe): Kernplatz des Laufs ("" bei alten Staenden) */
	UPROPERTY(SaveGame)
	FString mLaufPlatz;
	/** 05.12. (Fahrplan 0.15 K5, Spielmodus 4 Karten): Karte des Laufs ("" = Kernplatz-Lauf) und ihre Version beim Bau.
	 *  Laden baut nichts neu; Version und Lage dienen nur der Wiederherstellung der Null-Bereiche und der Kartengebiet-Regel. */
	UPROPERTY(SaveGame)
	FString mLaufKarte;
	UPROPERTY(SaveGame)
	int32 mLaufKarteVersion = 0;
	/** Ecke der Zelle (0,0) in X/Y, Z = Unterkante der Null-Bereiche (tiefster Boden - 5 m) */
	UPROPERTY(SaveGame)
	FVector mKarteUrsprung = FVector::ZeroVector;
	UPROPERTY(SaveGame)
	float mKarteWegOben = 0.f;
	UPROPERTY(SaveGame)
	float mKarteBlockOben = 0.f;
	/** Kern eines Karten-Laufs (Spielmodus 4) */
	bool IstKartenKern() const { return !mLaufKarte.IsEmpty(); }
	/** Kartengebiet in Weltkoordinaten (Raster der Karte, ohne Rand); ungueltig ohne Karte */
	FBox KartenGebiet() const;
	/** 30.11. (Gegencheck 0.14 F5, Dienstakte "nicht rueckwirkend"): 1 = Lauf unter 0.14 begonnen, die Dienstakte wertet die ganze
	 *  Laufstatistik. 0 = Lauf aus einem aelteren Stand - nur Ereignisse ab jetzt (diese Welle, dieser Sieg), keine Laufanteile. */
	UPROPERTY(SaveGame)
	int32 mAkteLauf = 0;
	/** Eingriffe in diesem Lauf (Testsprung, /gib, Freies Bauen ...): ein Lauf mit Eingriffen bekommt keinen Bestwert */
	UPROPERTY(SaveGame)
	int32 mLaufEingriffe = 0;
	/** 08.12. (Fahrplan 0.15 K9, O5): hoechste Zahl gleichzeitig belegter Turmplaetze in diesem Karten-Lauf, gemessen bei jedem
	 *  Wellenstart (gebaut wird zwischen den Wellen). -1 = nicht gemessen (Lauf vor K9 begonnen) - dann gilt die Herausforderung nie. */
	UPROPERTY(SaveGame)
	int32 mKartePlaetzeMax = -1;
	/** Einsatz-Modus (TDEinsatz.h): aktiv, freies Bauen (Test), Startkit schon ausgegeben */
	UPROPERTY(SaveGame)
	bool mEinsatzAktiv = false;
	UPROPERTY(SaveGame)
	bool mEinsatzFrei = false;
	UPROPERTY(SaveGame)
	bool mEinsatzStartkit = false;
	/** 02.12. (Marius: Inventar +30 ab Start): zusaetzliche Inventarplaetze, die FicsitTD in dieser Welt schon freigeschaltet hat
	 *  (Startausstattung plus frueher im Laden gekaufte). Bleibt ueber "Einsatz beenden" und Neustart, damit nichts doppelt kommt. */
	UPROPERTY(SaveGame)
	int32 mInventarPlus = 0;
	/** 0.84 (Marius 08.11.: gleiche Kernplaetze ergeben gleiche Wellen): Zufallszahl je Einsatz fuer den Wellenplan,
	 *  0 = keine Variation (Standard, Balance Wellen.VariationJeEinsatz = 0) */
	UPROPERTY(SaveGame)
	int32 mLaufSaat = 0;
	/** Gekaufte Kontingente je Schluessel (Anzahl Kaeufe). mEinsatzPunkte: bis 0.9.8 das ganze Konto; seit 0.10.0 nur die
	 *  FICSIT-Coupons, die noch am Kern warten (Inventar voll) - der Rest liegt als Item im Inventar. Alte Staende: das alte
	 *  Konto wartet am Kern und wandert beim naechsten Nachreichen als Coupons ins Inventar. */
	UPROPERTY(SaveGame)
	int32 mEinsatzPunkte = 0;
	UPROPERTY(SaveGame)
	TMap<FString, int32> mKontingentGekauft;
	/** 30.11. (Gegencheck 0.14 L3, Marius: "je Spieler"): Ausruestung mit Hoechstzahl (Gewehr, Jetpack ...), die ein Mitspieler gekauft
	 *  hat, unter "<Kennung>|<Posten>". mKontingentGekauft zaehlt weiter den ganzen Trupp; der Anteil des Hosts ist der Rest.
	 *  Beim Mitspieler selbst steht hier nur sein eigener Stand unter "Eigen|<Posten>" (TDSpiegel). */
	UPROPERTY(SaveGame)
	TMap<FString, int32> mGekauftMit;
	/** Forschungspunkte (seit 0.10.0 Festplatten), die nicht ins volle Inventar passten - werden spaeter nachgereicht */
	UPROPERTY(SaveGame)
	int32 mFPOffen = 0;
	/** 0.66: Statistik je abgeschlossener Welle (Kern-Menue, Reiter Statistik) */
	UPROPERTY(SaveGame)
	TArray<FTDWellenStat> mStatistik;
	/** Baumaterial aus Startkit/Kaeufen, das nicht ins volle Inventar passte (Item-Klassenpfad -> Anzahl) */
	UPROPERTY(SaveGame)
	TMap<FString, int32> mMaterialOffen;
	/** Balancing-Lauf (/td lauf balancing): Testsprung aus, Eingriffe werden vermerkt (UTDLaufProtokoll) */
	UPROPERTY(SaveGame)
	bool mBalancingLauf = false;
	/** Feste Fronten des Laufs (Ort, Richtung, Weglaenge; 0 = ungeprueft) */
	UPROPERTY(SaveGame)
	TArray<FVector> mLaufFrontOrte;
	UPROPERTY(SaveGame)
	TArray<float> mLaufFrontWinkel;
	UPROPERTY(SaveGame)
	TArray<float> mLaufFrontWeg;
	/** Erbe abgerissener Tuerme "Typ|Abschuesse|L<Level>" (UTDEinsatzSubsystem::MerkeTurmErbe, alt "Typ|K|R|F|S|Sp") */
	UPROPERTY(SaveGame)
	TArray<FString> mTurmErbe;
	/** Pionier-Rang (UTDPionier): Erfahrung und gelernte Talente je Zweig */
	UPROPERTY(SaveGame)
	int32 mPionierXP = 0;
	UPROPERTY(SaveGame)
	TMap<FString, int32> mTalente;
	/** 0.14 (E5, Marius 25.11.: "Talente je Spieler"): Talente der Mitspieler unter "<Spieler-Kennung>|<Zweig>". mTalente bleibt
	 *  der Satz des Hosts (Einzelspieler unveraendert). Bleibt erhalten, auch wenn der Spieler nicht verbunden ist. */
	UPROPERTY(SaveGame)
	TMap<FString, int32> mTalenteMit;
	/** Kern-Schild (Forschung KernSchild): Rest in dieser Welle, wird zum Wellenstart geladen */
	float mSchild = 0.f;
	void LadeSchild();

	/** Maximale LP je nach Schwierigkeit (wird mit dem Spielstand gesichert) */
	void SetzeMaxLP(float LP) { mMaxHealth = FMath::Max(1000.f, LP); }

	/** Wegvorschau ein-/ausschalten: Leuchtringe entlang der Wege von den Fronten zum Kern */
	void ZeigeWege(const TArray<TArray<FVector>>& Wege);
	void VersteckeWege();
	bool ZeigtWege() const { return mWegMarker.Num() > 0; }

protected:
	UPROPERTY(EditDefaultsOnly, SaveGame, Category = "Tower Defense")
	float mMaxHealth = 20000.f;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> mWegMarker;

	/** Feste Aufbauten (Saeulen, Kaefig, Mast) */
	UPROPERTY(VisibleAnywhere, Category = "Tower Defense")
	TObjectPtr<UStaticMeshComponent> mAufbau;

	/** Energiekristall (dreht sich) - seit 0.61 ohne Modell (Tiefbohrer) */
	UPROPERTY(VisibleAnywhere, Category = "Tower Defense")
	TObjectPtr<UStaticMeshComponent> mKristall;

	/** Tiefbohrer (0.61, Satisfactory\Modelle\TD_DefenseCore_Bohrer.blend): alle Teile im Ursprung des Gebaeudes modelliert */
	UPROPERTY(VisibleAnywhere, Category = "Tower Defense")
	TObjectPtr<UStaticMeshComponent> mBohrer;      // Stange und Schnecke: dreht, faehrt auf und ab
	UPROPERTY(VisibleAnywhere, Category = "Tower Defense")
	TObjectPtr<UStaticMeshComponent> mHub;         // Querhaupt und Kolben: faehrt mit, dreht nicht
	UPROPERTY(VisibleAnywhere, Category = "Tower Defense")
	TObjectPtr<UStaticMeshComponent> mZahnkranz;   // dreht gegenlaeufig
	UPROPERTY(VisibleAnywhere, Category = "Tower Defense")
	TObjectPtr<UStaticMeshComponent> mLeuchtring;  // Zustand: Farbe nach Kern-LP

private:
	void Animieren();
	/** Kern-Geschuetz (Forschung KernGeschuetz): alle 1,5 s ein Bolzen auf den naechsten Gegner */
	void Geschuetz();
	FTimerHandle mGeschuetzTimer;

	UPROPERTY(SaveGame)
	float mHealth = -1.f;
	/** 0.14 (E4): Mitspieler - Hoechstwert vom Server (0 = selbst rechnen) */
	float mNetzMaxLP = 0.f;

	UPROPERTY()
	TArray<TObjectPtr<ATDDecoy>> mDecoys;

	UPROPERTY(Transient)
	TArray<TObjectPtr<class UMaterialInstanceDynamic>> mGluehen;

	FTimerHandle mAnimTimer;
	float mZeit = 0.f;
	float mTrefferBlitz = 0.f;
public:
	/** 24.11.2026 (Simulator: Verlust je Gegnerart eichen): Kernschaden der laufenden Welle je Gegnerfamilie, Treffer und Angreifer.
	 *  Setzt UTDWaveSubsystem zu Wellenbeginn zurueck und schreibt es zu Wellenende in den Log ("Kernschaden Welle N"). */
	struct FTDKernTreffer { float Schaden = 0.f; int32 Treffer = 0; TSet<FObjectKey> Angreifer; };
	mutable TMap<FString, FTDKernTreffer> mMessTreffer;   // mutable: reine Messung, die Welle setzt sie auch ueber einen const-Zeiger zurueck
	/** 17.12.2026 (Konzept Balance ohne Dauertest, Baustein B): Kernschaden der laufenden Welle nach dem Schild, also was das Leben
	 *  gekostet hat oder im Messlauf gekostet haette. Setzt UTDWaveSubsystem zu Wellenbeginn zurueck. */
	mutable float mMessSchadenNachSchild = 0.f;
	/** 17.12.2026: Welle, in der der Kern im Messlauf (Test.KernMesslauf) rechnerisch gefallen waere, 0 = nicht */
	int32 mMessFallWelle = 0;
private:
	/** Hoehe des Bohrers ueber der Bohrstellung (cm): in der Bauphase oben, in der Welle unten */
	float mBohrHoehe = 150.f;
	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInstanceDynamic> mRingMaterial;
};
