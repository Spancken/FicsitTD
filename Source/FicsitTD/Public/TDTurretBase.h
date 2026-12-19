#pragma once

#include <atomic>
#include "CoreMinimal.h"
#include "Buildables/FGBuildableManufacturer.h"
#include "FGClearanceData.h"
#include "TDDamageable.h"
#include "TDAbrissSperre.h"
#include "TDTurretBase.generated.h"

class AFGCreature;
class ATDDecoy;
class UMaterialInstanceDynamic;

/** Schadensart eines Turms (Spielkonzept S4: Resistenzen, damit sich eine Turm-Mischung lohnt) */
class AFGCreature;
class ATDTurretBase;

/** 0.84 Turmkombinationen (Konzept-Spezialisierung-und-Vielfalt Abschnitt F): Reaktionen mit Logik statt Prozentbonus.
 *  Modus Balance Kombo.Aktiv (Standard 0); jede Kombination wirkt erst, wenn ihre beiden Forschungen da sind. */
namespace TDKombo
{
	/** Kombination freigeschaltet? Name: Verpuffung, Blitzableiter, Hitzeriss */
	FICSITTD_API bool Aktiv(const UObject* Kontext, const TCHAR* Name);
	/** Bolzen steckt im Gegner (Blitzableiter), Dauer Kombo.Blitzableiter.Dauer */
	/** true, wenn der Gegner vorher keinen steckenden Bolzen hatte (dann zeigt der Bolzenturm einen) */
	FICSITTD_API bool MarkiereBolzen(const UObject* Kontext, AFGCreature* Ziel);
	FICSITTD_API bool HatBolzen(const UObject* Kontext, const AFGCreature* Ziel);
	/** Ausgeloeste Kombination zaehlen (Turmfenster, Log) */
	FICSITTD_API void Melde(const TCHAR* Name, const ATDTurretBase* Turm, float Schaden);
	/** Zeilen fuer das Turmfenster: "Name n× (+Schaden)" */
	FICSITTD_API FString Zeile(const ATDTurretBase* Turm);
	/** Selbsttest: wie oft eine Kombination in dieser Sitzung ausgeloest hat */
	FICSITTD_API int32 Anzahl(const TCHAR* Name);
	/** 0.9.6 (Gesamtreview 12.11.): Zaehler und Gegner-Zustaende leben prozessweit; beim ersten Aufruf in einer neuen Spielwelt leeren */
	FICSITTD_API void PruefeWelt(const UObject* Kontext);
}

enum class ETDSchadensart : uint8
{
	Durchschlag,   // Bolzen
	Kugel,         // Gewehr
	Feuer,         // Flammenwerfer
	Strom,         // Teslaspule
	Explosion,     // Nobelisk, Explosionsbolzen
	Gift           // 0.73: Gas-Nobelisk (keine Gegnerart geschuetzt)
};

/** Eine Zeile im Werte-Panel des Turm-Menues (UTDTurmInfo) */
struct FTDKennwert
{
	FString Name;
	FString Wert;
	/** Kampfwert: orange hervorheben */
	bool bHervor = false;
};

/**
 * Gemeinsamer Unterbau aller FicsitTD-Tuerme. Produktionsmaschine (Blueprint = Kopie des Konstruktors): Maschinen-Menue,
 * Rezepte, Standby, Uebertaktung und Strom kommen vom Spiel. Ein abgeschlossener Produktionszyklus wird auf dem Spiel-Thread
 * an Feuern() weitergereicht; produziert wird nur, solange BereitZumProduzieren() gilt (Ziel vorhanden, ausgerichtet ...).
 * Die Basis kuemmert sich um Zielsuche, Ausrichten von Drehteil (mYawMesh) und Kanzel (mHeadMesh), Turmlevel (Upgrades),
 * Lebenspunkte und Koeder, Statuslampe, Reichweitenkreis und Statustexte. Unterklassen setzen im Konstruktor die Masse
 * (m...-Konfiguration) und ueberschreiben Feuern()/Animieren().
 */
/** 0.9.3 Pfade der Original-Anschluesse (Spielinhalt, wird nicht mitgeliefert) */
namespace TDOriginal
{
	static constexpr const TCHAR* Eingang = TEXT("/Game/FactoryGame/Buildable/Factory/FactoryInputs/Mesh/SM_Input_01.SM_Input_01");
	static constexpr const TCHAR* Rohr = TEXT("/Game/FactoryGame/Buildable/Factory/FactoryInputs/Mesh/SM_Pipe_InPut_01.SM_Pipe_InPut_01");
	static constexpr const TCHAR* Strom = TEXT("/Game/FactoryGame/Buildable/Factory/PowerPoleWall/Mesh/SM_PowerPoleWall_MK1.SM_PowerPoleWall_MK1");
	static constexpr const TCHAR* Mast = TEXT("/Game/FactoryGame/Buildable/Factory/-Shared/ProductionIndicator/Mesh/SM_ProductionLight_01.SM_ProductionLight_01");
}

UCLASS(Abstract)
class FICSITTD_API ATDTurretBase : public AFGBuildableManufacturer, public ITDDamageable
{
	GENERATED_BODY()
public:
	// 17.11. (P16/A12, Marius: kein Abriss waehrend der Welle) - TDAbrissSperre.h
	virtual bool CanDismantle_Implementation() const override { return !TDAbrissInWelleGesperrt(this) && Super::CanDismantle_Implementation(); }
	virtual bool SupportsDismantleDisqualifiers_Implementation() const override { return true; }
	virtual void GetDismantleDisqualifiers_Implementation(TArray<TSubclassOf<UFGConstructDisqualifier>>& Out, const TArray<AActor*>& Alle) const override { TDAbrissSperreGruende(this, Out); }
private:
public:
	ATDTurretBase();

	/** 0.9.6 (Gesamtreview 12.11.): Reichweitenring der Bauvorschau auf mRange der Unterklasse setzen (der Konstruktor kennt nur 45 m) */
	virtual void PostInitProperties() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	/** Abriss im Einsatz: Abschuesse und Upgrades an den naechsten neuen Turm dieses Typs weitergeben */
	virtual void Dismantle_Implementation() override;
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	virtual void GetClearanceData_Implementation(TArray<FFGClearanceData>& out_data) const override;
	virtual FText GetLookAtDecription_Implementation(class AFGCharacterPlayer* byCharacter, const FUseState& state) const override;
	/** Feuerrate steigt mit der Stufe */
	virtual float GetProductionCycleTime() const override;

	// ITDDamageable
	virtual void ApplyTDDamage(float Amount, const AActor* Causer) override;
	virtual bool IsTDIntact() const override { return mHealth > 0.f; }
	virtual float GetTDHealth() const override { return mHealth; }
	virtual float GetTDMaxHealth() const override;
	/** Reparatur: heilt bis zum Maximum, liefert die tatsaechlich geheilten Lebenspunkte */
	virtual float HealTD(float Amount) override
	{
		if (!IsTDIntact() || Amount <= 0.f) return 0.f;
		const float Alt = mHealth;
		mHealth = FMath::Min(GetTDMaxHealth(), mHealth + Amount);
		return mHealth - Alt;
	}

	/** Munition im Eingang (Stueck bzw. bei Fluessigkeiten Liter) */
	virtual int32 GetAmmo() const;
	/** 17.11. (P12, Metriken): Anteil der Spielzeit, die der Fabrik-Takt seit Bilanzstart bekam (B20), und Munition im Eingang in Stueck */
	float FabrikTaktAnteil() const;
	int32 MunitionStueck() const;
	int32 GetShotsFired() const { return mSchuesse; }
	int32 GetKills() const { return mKills; }
	/** Turmlevel 1-5 (0.63, Marius 04.11.2026): nur per Upgrade im Turmfenster, sichtbar an den Anbauteilen _S<n> */
	static constexpr int32 TurmMaxLevel = 5;
	/** 0.9.6 (Gesamtreview 12.11.): hoechstes Level dieses Typs (Drohnenplatz 3, sonst TurmMaxLevel) */
	virtual int32 MaxLevel() const { return TurmMaxLevel; }
	int32 GetLevel() const { return FMath::Clamp(mLevel, 1, MaxLevel()); }
	/** Test (/td turmlevel): Level direkt setzen */
	void SetzeLevelTest(int32 Level);
	/** 18.12.2026 (Pruefstand): Rezept (Munition) wechseln wie ein Spieler, der die alte Munition herausnimmt. SetRecipe verweigert den
	 *  Wechsel, solange Munition im Eingang liegt - bis dahin schossen Bolzen- und Gewehrtuerme im Pruefstand nur ihr Standardrezept.
	 *  Leert den Eingang, setzt das Rezept, legt die Startmunition des neuen Rezepts ein. true = das Rezept ist jetzt aktiv. */
	bool WechsleRezeptTest(TSubclassOf<class UFGRecipe> Rezept);
	FString GetStromText() const;
	FString GetMunitionsName() const;
	/** Kurzstatus: warum feuert er (nicht)? */
	virtual FString GetZustandText() const;
	/** Ohne Ziel: naechster Wellen-Gegner mit Abstand und Grund (Reichweite, Sicht durch X verdeckt, Mindestabstand) */
	FString KeinZielGrund() const;
	/** Aktuelle Reichweite in cm (mit Stufenbonus) */
	float GetReichweite() const;
	/** Reichweitenkreis am fertigen Turm ein-/ausblenden (/td reichweite) */
	void ZeigeReichweite(bool bAn);
	FString GetTurmName() const { return mTurmName; }
	/** 0.85: Turmname in der Spielsprache (GetTurmName ist ein Schluessel) */
	FString GetTurmAnzeige() const;
	/** 0.9.8 P4 Uebersteuern: Dauer s mehr Takt, danach Pause s gesperrt; false = noch in der Pause */
	bool StarteUebersteuern(float Dauer, float Pause);
	/** Restzeit des Uebersteuerns (0 = aus) und bis zur naechsten Bereitschaft */
	float UebersteuernRest() const;
	float UebersteuernPause() const;
	/** 06.12. (K7 Karten-Forschung, Konzept F2): Turmtakt - Schalter im Turmfenster. Gewuenschte Stufe 0-2 ist gespeichert, wirksam
	 *  nur auf Karten und hoechstens bis zur erforschten Stufe (Turmtakt I/II): +25/+50 % Feuerrate bei 2-/3-fachem Strombedarf */
	int32 TurmtaktWunsch() const { return mTurmtakt; }
	int32 TurmtaktErforscht() const;
	int32 TurmtaktStufe() const { return FMath::Min<int32>(mTurmtakt, TurmtaktErforscht()); }
	/** Faktor auf den Strombedarf beim Feuern (1 = aus), vom Spiel-Thread fuer den Fabrik-Thread zwischengespeichert */
	float TurmtaktStrom() const { return mTurmtaktStromCache.load(); }
	/** Faktor der Stufe auf Feuerrate bzw. Strom aus der Balance (Karte.Turmtakt.Takt1/2, Strom1/2) */
	static float TurmtaktFaktor(int32 Stufe, bool bStrom);
	/** Server: naechste Stufe (aus -> I -> II -> aus, nur bis zur erforschten), Meldung fuers Turmfenster */
	FString SchalteTurmtakt();
	/** Turmtakt: Strombedarf beim Feuern mal TurmtaktStrom() (Teslaspule rechnet es in ihrer eigenen Fassung ein) */
	virtual float GetProducingPowerConsumptionBase() const override;
	/** Koeder des Gebaeudes (0.81: Lockfeuer zieht Gegner auf sie) */
	const TArray<TObjectPtr<class ATDDecoy>>& GetKoederListe() const { return mDecoys; }
	/** 0.78.1 Pruefstand-Diagnose: worauf zielt der Turm gerade */
	AFGCreature* GetAktuellesZiel() const { return mAktuellesZiel.Get(); }
	/** 0.75 Selbsttest (UTDAutotest, Pruefung TurmWert): SchadenBonus, TaktBonus, Uebertakt, NennDPS, LevelPreis, LevelMax, Level,
	 *  Doktrin (0/1), KannUebertakten (0/1), SplitterPlaetze, StromLaden (MW beim Aufladen/Produzieren); 02.12.: VerbrauchMin (Stueck
	 *  bzw. m3 pro Minute), TuermeJeBand (erforschte Band-/Rohrstufe), KettenFaktor, LetzteWelle, LetzteMenge, LinienFaktor; unbekannt = -1 */
	float TestWert(const FString& Name) const;
	/** 0.83 Selbsttest: Messwerte der Bauten (Geschluckt, Schlaege, Gebremst ...), -1 = unbekannt */
	virtual float ZusatzTestWert(const FString& Name) const { return -1.f; }
	/** 0.77 Selbsttest Sichtlinie: freie Sicht von der Muendung zu einem Punkt? OutHindernis = was blockiert */
	bool FreieSichtZuPunkt(const FVector& Nach, FString& OutHindernis) const;

	/** Zielwahl je Turm (Marius 03.11.2026): Reihenfolge der Ziele und bevorzugte Gegnerfamilie, im Maschinenfenster unten */
	static constexpr int32 ZielModusAnzahl = 6;
	static const TCHAR* ZielModusName(int32 Modus);
	/** Familien fuer die Vorzugswahl; "" = alle */
	static const TArray<FString>& ZielFamilien();
	static FString FamilienName(const FString& Familie);
	/** Familie eines Gegners fuer die Zielwahl (Spucker aller Biome zusammen) */
	static FString FamilieVon(const AActor* Ziel);
	int32 GetZielModus() const { return mZielModus; }
	const FString& GetZielFamilie() const { return mZielFamilie; }
	void SetzeZielwahl(int32 Modus, const FString& Familie);

	/** Turmlevel kaufen (0.63): Level 2 mit dem MAM-Knoten des Turmtyps (Baum Turm-Upgrades), 3/4 mit Turmfertigung II/III,
	 *  5 = Meisterstufe (0.64). Bezahlt mit EP. Hat dieser Turmtyp Level (Reparaturstation nicht)? */
	bool HatUpgrades() const;
	bool UpgradeFreigeschaltet() const;
	/** Hoechstes Level, das die Forschung gerade erlaubt */
	int32 LevelMax() const;
	/** Preis des naechsten Levels in EP (0 = keins mehr); 0.9.6: virtuell, der Drohnenplatz hat eigene Preise */
	virtual int32 LevelPreis() const;
	/** Warum das naechste Level (noch) nicht geht; leer = kaufbar, wenn das Konto reicht */
	FString LevelSperre() const;
	/** Was ein Level bringt, z. B. "Feuerrate +30 %"; LevelSumme = alles bis zum jetzigen Level */
	FString LevelText(int32 Level) const { return LevelDiffText(Level - 1, Level); }
	FString LevelSumme() const { return LevelDiffText(1, GetLevel()); }
	/** Kauft das naechste Level; liefert die Meldung fuers Turmfenster */
	FString KaufeLevel();
	/** Summe eines Level-Werts bis zum jetzigen Level (Schaden, Takt, Reichweite, Magazin, Radius, Kegel, Nachbrennen als Anteil;
	 *  Durchschlag, Spruenge als Anzahl). Balance.json: Tuerme.Level.<Turm>.L<n>.<Wert> */
	float LevelWert(const TCHAR* Wert) const { return LevelWertBis(GetLevel(), Wert); }
	float LevelWertBis(int32 Level, const TCHAR* Wert) const;

	/** Trefferbilanz je Welle (G2-Auswertung im Log): zu Wellenbeginn zuruecksetzen, nach der Welle ausgeben */
	struct FBilanz
	{
		int32 Schuesse = 0;
		int32 Treffer = 0;
		float Schaden = 0.f;
		/** 16.12.2026 (zweite Front messen): Schaden an Gegnern je Front (Index 0-3, UTDWaveSubsystem::FrontVon) */
		float SchadenFront[4] = { 0.f, 0.f, 0.f, 0.f };
		/** Gegnerart -> (Schaden ohne Resistenz, Schaden mit Resistenz, Treffer) */
		TMap<FString, FVector> JeGegner;
		/** Messwerte (Recherche 3.8): Schaden ueber die Rest-LP hinaus, Treffer an anderen als dem Hauptziel
		 *  (Kette, Durchschlag, Flaeche, Kegel), Zeiten in s */
		float Overkill = 0.f;
		int32 Nebentreffer = 0;
		float Messzeit = 0.f;
		float ZeitMitZiel = 0.f;
		float ZeitOhneMunition = 0.f;
		/** Ziel da, aber keine Munition: die Fabrik kommt nicht nach */
		float ZeitHungrig = 0.f;
		float ZeitOhneStrom = 0.f;
		/** 17.11. (B20 Schrittweite): Ziel da, aber nicht ausgerichtet / freigegeben, aber das Spiel produziert nicht;
		 *  Aktionen ohne Ziel (verfallen); Bilder mit Turm-Takt und Spielzeit je Bild */
		float ZeitNichtAusgerichtet = 0.f;
		float ZeitBereitOhneProduktion = 0.f;
		int32 Fehlschuesse = 0;
		int32 Bilder = 0;
		uint64 LetztesBild = 0;
	};
	const FBilanz& GetBilanz() const { return mBilanz; }
	ETDSchadensart GetSchadensart() const { return mSchadensart; }
	/** Nenn-Schaden pro Sekunde gegen ein Einzelziel mit der eingelegten Munition (wie "Schaden/s" im Werte-Panel),
	 *  Grundlage der Abwehrkapazitaet K in der Druckquote Q */
	virtual float NennDPS() const { return 0.f; }
	void StarteBilanz() { mBilanz = FBilanz(); mBilanz.Schuesse = -mSchuesse; mDiagFabrikDt = 0.f; mDiagProduktionDt = 0.f; mDiagFabrikTicks = 0; mDiagZyklen = 0; }
	/** 02.12.2026 (Marius, Entscheidung 5: "letzte Welle gemessen"): am Wellenende verbrauchte Munition (Zyklen x Menge je Zyklus,
	 *  Fluessigkeit in m3), Zeit mit Ziel ohne Munition und Wellendauer merken - das Turmfenster zeigt sie bis zur naechsten Welle */
	void MerkeLetzteWelle(int32 Welle, float Sekunden);
	/** Messung der letzten Welle (Welle 0 = noch keine); Menge in Stueck bzw. m3 */
	int32 mLetzteWelle = 0;
	float mLetzteMenge = 0.f;
	float mLetzteHungrig = 0.f;
	float mLetzteSekunden = 0.f;
	bool mLetzteFluessig = false;
	/** 02.12.2026 (Transparenz): hoechste erforschte Bandstufe (Fluessigkeit: Rohrstufe) und was sie je Minute traegt */
	void TraegerStufe(bool bFluessig, int32& OutMk, float& OutJeMinute) const;
	/** Kette je Turm aus der erzeugten Tabelle (TDMunitionsketten.inl), auf den echten Verbrauch umgerechnet; leer = keine Zeile */
	FString KettenText(float VerbrauchEinheiten) const;
	/** Verhaeltnis echter Verbrauch / Tabellenwert (Level 1, Dauerfeuer); -1 = Rezept nicht in der Tabelle */
	float KettenFaktor() const;
	/** Eine Logzeile: Schuesse, Treffer, Schaden, Schaden/s, je Gegnerart mit wirksamem Faktor */
	FString BilanzText(float Sekunden) const;

	/** Schadens-Faktor einer Schadensart gegen eine Kreatur (nach Gegnerfamilie, siehe Spielkonzept S4) */
	static float Resistenz(ETDSchadensart Art, const AFGCreature* Ziel);
	static const TCHAR* SchadensartName(ETDSchadensart Art);

	/** Alle Werte fuer das Panel im Maschinen-Menue: Stufe, Lebenspunkte, Kampfwerte, Munition, Statistik */
	void Kennwerte(TArray<FTDKennwert>& Out) const;
	/** Maschinen-Menue auf/zu: Werte-Panel (UTDTurmInfo) ein- und ausblenden */
	virtual void RegisterInteractingPlayer_Implementation(class AFGCharacterPlayer* player) override;
	virtual void UnregisterInteractingPlayer_Implementation(class AFGCharacterPlayer* player) override;

	// ---- 0.14 (E4) Koop: Stand des Turms fuer Mitspieler ----
	/** Server: Level, Lebenspunkte, Zielwahl, Ziel, Zaehler und Lampe in den Netz-Eintrag schreiben */
	void FuelleNetz(struct FTDNetzTurm& N, float ServerZeit) const;
	/** Mitspieler: den Stand des Servers uebernehmen. Drehen, Lampe, Stufenteile und Leuchtspur rechnet dieser Rechner selbst. */
	void UebernimmNetz(const struct FTDNetzTurm& N, float ServerZeit);

protected:
	/** Kampfwerte der eingelegten Munition (Schaden, Feuerrate, Schaden pro Sekunde ...) */
	virtual void Kampfwerte(TArray<FTDKennwert>& Out) const {}
	/** Sekunden je Produktionszyklus inkl. Stufenbonus und Uebertaktung, 0 ohne Rezept */
	float Zykluszeit() const;

	virtual bool CanProduce_Implementation() const override;
	virtual void Factory_ProductionCycleCompleted(float overProductionRate) override;
	/** 17.11. (B20 Schrittweite, Messung): Zeit, die der Fabrik-Takt dem Turm gibt, und Produktionszeit (Fabrik-Thread) */
	virtual void Factory_Tick(float dt) override;
	virtual void Factory_TickProducing(float dt) override;
	float mDiagFabrikDt = 0.f;
	float mDiagProduktionDt = 0.f;
	int32 mDiagFabrikTicks = 0;
	int32 mDiagZyklen = 0;

	/** Eine Aktion (Schuss, Wurf, Drohneneinsatz …; Spiel-Thread). Ziel kann nullptr sein, wenn es inzwischen verschwunden ist.
	 *  17.11. (P10 Munition je Item): ein Zyklus = eine Ladung = AktionenJeZyklus() Aktionen, verteilt ueber den Zyklus. */
	virtual void Feuern(AFGCreature* Ziel) {}
	/** Aktionen je Zyklus (= je verbrauchtem Item). Standard: SchussJeItem() der eingelegten Munition */
	virtual int32 AktionenJeZyklus() const { return SchussJeItem(); }
	/** Faktor auf die Rezeptdauer: so lange dauert eine Ladung. Standard: SchussJeItem() (Gewehr: Magazindauer) */
	virtual float ZyklusFaktor() const { return static_cast<float>(SchussJeItem()); }
	/** ~30 Mal pro Sekunde fuer Animationen und Dauereffekte */
	virtual void Animieren(float DeltaSeconds, AFGCreature* Ziel) {}
	/** Stufen-Optik (0.62): Komponente, an die die Anbauteile eines Teils gehaengt werden (Base, Yaw, Head; Unterklassen z. B. Barrels) */
	virtual USceneComponent* StufenZiel(const FString& Teil) const;
	/** Darf ein neuer Produktionszyklus beginnen? Standard: Ziel vorhanden und ausgerichtet */
	virtual bool BereitZumProduzieren(AFGCreature* Ziel) const;
	/** Kommt die Kreatur als Ziel in Frage (zusaetzlich zu Reichweite und freier Sicht)? */
	virtual bool ZielErlaubt(const AFGCreature* Ziel, float Abstand) const { return true; }
public:
	/** 17.11. (P10, Marius: Munition je Item): Aktionen je Item der eingelegten Munition, Balance `Munition.SchussJeItem.<Rezept>`
	 *  (Rezeptname ohne „Recipe_TD_“), Standard 1 */
	int32 SchussJeItem() const;
	/** Verbrauch der eingelegten Munition in Items pro Minute bei Dauerfeuer (Takt, Level, Uebertakten), 0 ohne Rezept */
	float VerbrauchProMinute() const;
	/** Hat der Turm Munition fuer den naechsten Zyklus? (Teslaspule: immer) */
	virtual bool HatMunition() const { return GetAmmo() > 0; }
	/** 02.12.2026 (Marius, Entscheidung 6: Strombedarf sichtbar): zieht der Bau seinen Strom nur in der Welle (Produktion nur mit
	 *  Ziel/Arbeit)? Dauer-Bauten (Funkmast, Schildgenerator) produzieren immer und ziehen ihn auch in der Bauphase. */
	virtual bool StromNurInWelle() const { return true; }
	/** 0.10.0 (Marius 14.11.: Rolle sichtbar machen): Pionier-Faehigkeit am Turm zeigen.
	 *  Art 0 = Feldreparatur (gruener Strahl von Von), 1 = Bollwerk (helles Aufblitzen). Uebersteuern und Sammelbefehl zeigt der Turm selbst. */
	void ZeigeFaehigkeit(int32 Art, const FVector& Von);
protected:
	/** 0.10.0: Takt fuer Uebersteuern-Puls und Sammelbefehl-Strahl */
	float mFaehigkeitPuls = 0.f;
	/** Direkt nach dem Spielstart der Maschine, bevor das Standardrezept gesetzt wird (z. B. Rohranschluss einhaengen) */
	virtual void NachMaschinenStart() {}
	/** 0.9.6 (Gesamtreview 12.11.): Dauer-Bauten (Schild, Funkmast, Stoerfeld, Lockfeuer, Oelschlick) laufen fest mit 100 % Takt.
	 *  Untertakten machte sie fast kostenlos (Wirkung haengt nur an IsProducing). Spielstaende mit anderem Takt werden zurueckgesetzt. */
	void SperreTakt();
	/** 0.9.6: Zusatztext fuer die Level-Vorschau (z. B. Drohnenplatz "+1 Drohne"), Level Von -> Bis */
	virtual void LevelZusatzText(int32 Von, int32 Bis, TArray<FString>& Teile) const {}
	/** Zusatzzeile fuer den Hinweistext */
	virtual FString ZusatzInfo() const { return FString(); }
	/** Munitionszeile im Werte-Panel (Fluessigkeiten in m3) */
	virtual FString MunitionsText() const;
	/** ZusatzInfo auch im Werte-Panel zeigen (nicht, wenn sie nur die Munition wiederholt) */
	virtual bool ZusatzImPanel() const { return true; }

	FVector GetMuzzleLocation() const;
	bool IstAusgerichtet(const AActor* Ziel) const;
	void SammleFeinde(TArray<AFGCreature*>& OutFeinde) const;
	/** Schaden (nach Verzoegerung, z. B. Flugzeit) mit Abschusszaehlung; Betaeubung in Sekunden */
	void Treffer(AFGCreature* Ziel, float Schaden, const FVector& Richtung, float Betaeubung, float Verzoegerung = 0.f);
	/** Wie Treffer, aber mit eigener Schadensart (z. B. Explosionsbolzen am Bolzenturm) */
	void TrefferArt(AFGCreature* Ziel, float Schaden, const FVector& Richtung, float Betaeubung, float Verzoegerung, ETDSchadensart Art);
	TSubclassOf<class UFGItemDescriptor> AktuelleMunition() const;
	/** Level-Boni (0.63): 1 + Summe der Level-Werte Schaden bzw. Takt */
	float SchadenBonus() const;
	float TaktBonus() const;
	/** 0.73 Doktrin (Konzept-Spezialisierung 4): ist dieser Turmtyp die gewaehlte Hauptlinie? */
	bool HatDoktrin() const;
	/** 0.73 Energiesplitter: Uebertaktung des Spiels (1 = 100 %), fuer Tuerme, deren Feuertakt nicht am Produktionszyklus haengt */
	float Uebertakt() const { return FMath::Max(GetCurrentPotential(), 0.1f); }
	/** Schluessel-Anfang in der Balance-Datei: "Tuerme.<Turmname>." */
	FString BalanceTurm() const { return TEXT("Tuerme.") + mTurmName + TEXT("."); }
	/** Effekte (0.64, Marius: Munition sichtbar am Effekt): farbige Spur von-nach (Leuchtspur, Splitter, Feldblitz; Dicke 1 = Blitz)
	 *  und Leuchtpunkt (Einschlag, Wolke, Brand; Groesse 1 = 0,6 m Stern). Verzoegerung in s (Flugzeit), Puls = langsam pulsierend */
	void ZeigeSpur(const FVector& Von, const FVector& Nach, const FLinearColor& Farbe, float Dauer = 0.06f, float Dicke = 1.f, float Verzoegerung = 0.f);
	void ZeigeLeuchten(const FVector& Ort, const FLinearColor& Farbe, float Groesse, float Dauer, float Verzoegerung = 0.f, bool bPuls = false, float Staerke = 25.f);
	/** Laedt Modell in die Komponente, falls die Blueprint keins gesetzt hat */
	static void SetzeModell(UStaticMeshComponent* Teil, const FString& Pfad);

	// ---- Konfiguration (im Konstruktor der Unterklasse setzen) ----
	FString mTurmName = TEXT("Turm");
	ETDSchadensart mSchadensart = ETDSchadensart::Durchschlag;
	/** Drehteil auf dem Deck (relativ zum Turm) */
	FVector mDrehpunkt = FVector(0.f, 0.f, 225.f);
	/** Neigeachse der Kanzel (relativ zum Drehteil) */
	FVector mNeigeachse = FVector(5.f, 0.f, 190.f);
	/** Muendung im Kanzel-Raum */
	FVector mMuendung = FVector(385.f, 0.f, 5.f);
	/** Halbmasse des Sockels (Koeder) */
	FVector mHalbmasse = FVector(180.f, 180.f, 112.f);
	/** Ort der Statuslampe am Sockel (Unterklassen mit anderem Sockel setzen ihn im Konstruktor) */
	FVector mLampenOrt = FVector(150.f, -150.f, 225.f);
	/** Freiraum-Hoehe in cm */
	float mKlarraumHoehe = 560.f;
	/** Halbe Grundflaeche des Freiraums in cm (0.81: Lockfeuer 2 x 2 m, Oelschlick 8 x 8 m); Rueckfall ohne Eintrag in TDAnbauten.inl */
	FVector2D mKlarraumHalb = FVector2D(205.f, 205.f);
	/** Optik-Durchgang 16.11.2026: Werte aus TDAnbauten.inl (Blender-Modell, Modelle/td_anbauten.py) - Klarraum asymmetrisch
	 *  (nur die Seite mit dem Original-Eingang waechst), Stromanschluss am Anschlusskasten im Sockel. Gesetzt in PostInitProperties. */
	bool mHatAnbauDaten = false;
	FVector2D mKlarraumMin = FVector2D(-205.f, -205.f);
	FVector2D mKlarraumMax = FVector2D(205.f, 205.f);
	FVector mStromOrt = FVector::ZeroVector;
	/** Lampe, Stromort und Klarraum aus der Tabelle TDAnbauten.inl nach mTurmName uebernehmen */
	void UebernimmAnbauDaten();
	/** Stromanschluss-Komponente(n) an den Anschlusskasten setzen (BeginPlay) */
	void SetzeStromAnschluss();
	float mNeigungMin = -30.f;   // 0.64.1: vorher -10, Tuerme auf Felsen kamen nicht an Gegner direkt darunter
	float mNeigungMax = 40.f;
	/** false = feststehender Turm (Teslaspule): kein Drehen/Neigen, immer ausgerichtet */
	bool mDreht = true;
	/** Ausrichtungs-Toleranz in Grad */
	float mZielToleranz = 8.f;
	FString mYawModell;
	FString mHeadModell;
	/** Rezept, das ein frisch gebauter Turm bekommt */
	FString mStandardRezept;

	UPROPERTY(EditDefaultsOnly, Category = "Tower Defense")
	float mBaseMaxHealth = 3000.f;

	/** Reichweite in cm (Stufe 0) */
	UPROPERTY(EditDefaultsOnly, Category = "Tower Defense")
	float mRange = 4500.f;

	/** Drehgeschwindigkeit von Drehteil und Kanzel in Grad/s */
	UPROPERTY(EditDefaultsOnly, Category = "Tower Defense")
	float mTurnSpeed = 160.f;

	UPROPERTY(VisibleAnywhere, Category = "Tower Defense")
	TObjectPtr<UStaticMeshComponent> mYawMesh;

	UPROPERTY(VisibleAnywhere, Category = "Tower Defense")
	TObjectPtr<UStaticMeshComponent> mHeadMesh;

	/** Reichweitenkreis (Modell Radius 1 m, auf die Reichweite skaliert). Sichtbar im Hologramm, am fertigen Turm nur per /td reichweite */
	UPROPERTY(VisibleAnywhere, Category = "Tower Defense")
	TObjectPtr<UStaticMeshComponent> mRangeRing;

	/** Eigene Statuslampe (ersetzt BP_ProductionIndicatorInstanced, dessen Schild am Turm schwarz war) */
	UPROPERTY(VisibleAnywhere, Category = "Tower Defense")
	TObjectPtr<UStaticMeshComponent> mStatusLampe;

	TWeakObjectPtr<AFGCreature> mAktuellesZiel;
	int32 mSchuesse = 0;
	FBilanz mBilanz;

private:
	UPROPERTY(Transient)
	TObjectPtr<class UTDTurmInfo> mInfo;

	void Spielschritt();
	void Zielen();
	/** Drehteil und Kanzel einen Schritt auf das Ziel drehen (Server in Zielen, Mitspieler in ZielenBeimMitspieler) */
	void DreheZu(const AFGCreature* Ziel);
	/** Farbe und Leuchtkraft der Statuslampe setzen (0 aus, 1 rot, 2 gelb, 3 gruen, 4 hellgruen) */
	void SetzeLampe(int32 Zustand);
	/** 0.14 (E4): Takt des Turms beim Mitspieler - nur Anzeige: drehen, Lampe, Stufenteile, Leuchtspur je uebertragenem Schuss */
	void ZielenBeimMitspieler();
	/** Mitspieler: seit dem letzten Bild sind Schuesse dazugekommen; Lampenzustand des Servers */
	int32 mNetzSchuesseOffen = 0;
	bool mNetzSchuesseBekannt = false;
	int32 mNetzLampe = -1;
	AFGCreature* SucheZiel(const FVector& Achse) const;
	bool FreieSicht(const FVector& Von, const AActor* Ziel) const;
	void SetzeErkennungsfarbe();
	void AktualisiereLampe();
	/** Schwarze Flaechen (Test 0.9.1): einmalig alles Sichtbare im Umkreis von 6 m mit Lage im Turm-Raum ins Log */
	void DiagnoseUmgebung();

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> mLampenMaterial;
	int32 mLampenZustand = -1;
	FTimerHandle mDiagnoseTimer;

	UPROPERTY(SaveGame)
	float mHealth = -1.f;

	UPROPERTY(SaveGame)
	bool mFarbeGesetzt = false;

	/** Abschuesse dieses Turms (bleiben bis zur Zerstoerung) */
	UPROPERTY(SaveGame)
	int32 mKills = 0;

	/** Zielwahl: 0 naechster zum Turm, 1 naechster zum Kern, 2 wenigste LP, 3 meiste LP, 4 Elite und Boss zuerst, 5 vom Spieler markierte zuerst (0.9.7) */
	UPROPERTY(SaveGame)
	int32 mZielModus = 0;
	/** Bevorzugte Gegnerfamilie (FamilieVon), leer = alle gleich */
	UPROPERTY(SaveGame)
	FString mZielFamilie;

	/** Turmlevel (0 = neu oder Spielstand vor 0.63: BeginPlay setzt es) */
	UPROPERTY(SaveGame)
	int32 mLevel = 0;
	/** Nur Spielstaende vor 0.63 (Einzel-Upgrades, Spezialisierung): werden beim Laden in mLevel umgerechnet */
	UPROPERTY(SaveGame)
	int32 mUpgReichweite = 0;
	UPROPERTY(SaveGame)
	int32 mUpgTakt = 0;
	UPROPERTY(SaveGame)
	int32 mUpgSchaden = 0;
	UPROPERTY(SaveGame)
	int32 mSpezial = 0;
	/** 06.12. (K7): gewuenschte Turmtakt-Stufe 0-2 (Schalter im Turmfenster) */
	UPROPERTY(SaveGame)
	uint8 mTurmtakt = 0;
	/** Munitionspuffer: fuer welche Munition der Eingang vergroessert wurde */
	TWeakObjectPtr<UClass> mPufferFuer;

	UPROPERTY()
	TArray<TObjectPtr<ATDDecoy>> mDecoys;

	/** Vom Spiel-Thread gesetzt, vom Fabrik-Thread in CanProduce gelesen */
	std::atomic<bool> mBereit{ false };
	/** Abgeschlossene Zyklen (Fabrik-Thread) -> Feuern() auf dem Spiel-Thread */
	std::atomic<int32> mOffeneZyklen{ 0 };
	/** 0.9.6 (Gesamtreview 12.11., Abschnitt C): TaktBonus vom Spiel-Thread (Spielschritt), GetProductionCycleTime liest nur das.
	 *  Vorher lief TDBalance::Wert (ohne Sperre) auf dem Fabrik-Thread, parallel zu /td balance neu. */
	std::atomic<float> mTaktBonusCache{ 1.f };
	/** 06.12. (K7): Strom-Faktor des Turmtakts, vom Spiel-Thread gesetzt (GetProducingPowerConsumptionBase liest nur das) */
	std::atomic<float> mTurmtaktStromCache{ 1.f };
	/** 17.11. (P10): Faktor auf die Rezeptdauer (Ladung = N Aktionen), vom Spiel-Thread gesetzt */
	std::atomic<float> mZyklusFaktorCache{ 1.f };
	/** Aktionen je Zyklus und davon im laufenden Zyklus schon ausgefuehrt (Spiel-Thread) */
	int32 mAktionenCache = 1;
	int32 mAktionenFreigegeben = 0;
	/** 0.9.8 P4 Uebersteuern (Weltzeit; nicht gespeichert, gilt nur fuer die laufende Sitzung) */
	float mUebersteuernBis = -1.f;
	float mUebersteuernPauseBis = -1.f;
	FTimerHandle mSpielTimer;
	/** 16.11.: Abschirmung des Munitionslagers (Strahlungsquellen je Sekunde entfernen) */
	float mAbschirmUhr = 0.f;
	FTimerHandle mZielTimer;
	/** T2f: seit der letzten Drehung vergangene Zeit (Drehtakt) */
	float mDrehZeit = 0.f;
	FTimerHandle mFarbTimer;
	FString LevelDiffText(int32 Von, int32 Bis) const;
	struct FTDEffekt
	{
		TWeakObjectPtr<UStaticMeshComponent> K;
		TWeakObjectPtr<UMaterialInstanceDynamic> M;
		float Warten = 0.f;
		float Rest = 0.f;
		float Dauer = 0.1f;
		float Staerke = 25.f;
		bool bPuls = false;
		bool bSpur = false;
	};
	TArray<FTDEffekt> mEffekte;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UObject>> mEffektObjekte;
	FTDEffekt* HoleEffekt(bool bSpur);
	void TickeEffekte(float DeltaSeconds);
private:
	/** Stufen-Optik (Marius 04.11.2026: Level am Turm sichtbar): Anbauteile SM_TD_<Turm>_<Teil>_S<n>, sichtbar ab Level n */
	void BaueStufenTeile();
protected:
	/** 0.9.3 Original-Anschluesse des Spiels (Bandeingang, Rohreingang): per Pfad geladen, nicht mitgeliefert.
	 *  Seit dem Optik-Durchgang 16.11.2026 keine Wand-Strommasten und Statusmasten mehr (Anschlusskasten und Lampenkonsole im Sockel). */
	void BaueOriginalTeile();
	void OriginalTeil(const TCHAR* Modell, const FVector& Ort, float Gier) { mOriginalTeile.Add({ Modell, Ort, Gier }); }
	struct FTDOriginalTeil { FString Modell; FVector Ort; float Gier = 0.f; };
	TArray<FTDOriginalTeil> mOriginalTeile;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> mOriginalKomponenten;
private:
	void ZeigeStufenTeile();
	/** Lack (Primitivdaten) des Drehteils auf die Anbauteile uebertragen */
	void GleicheLackAb();
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> mStufenTeile;
	TArray<int32> mStufenTeilStufe;
	int32 mGezeigteStufe = -1;
	FTimerHandle mLackTimer;
};
