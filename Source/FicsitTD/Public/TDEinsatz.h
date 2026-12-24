#pragma once

#include "CoreMinimal.h"
#include "FGConstructDisqualifier.h"
#include "Subsystems/WorldSubsystem.h"
#include "TDProfil.h"
#include "TDEinsatz.generated.h"

class AFGHologram;
class APawn;
class APlayerController;
class ATDDefenseCore;
struct FTDSpielerPosten;

/** Eine Zeile im Laden des Kern-Menues */
struct FTDLadenZeile
{
	FString Key;
	int32 Paket = 1;
	int32 Preis = 0;
	bool bVerfuegbar = false;
	float Grundpreis = 0.f;
	float Aufschlag = 0.f;
	int32 Gekauft = 0;
	class UTexture2D* Symbol = nullptr;
	/** Spieler-Posten: Text hinter der Menge ("Inventarplaetze", "Ausruestung"), leer = Gebaeude/Stueck */
	FString Einheit;
	/** Hoechstzahl an Kaeufen, 0 = unbegrenzt */
	int32 Max = 0;
	/** 0.9.6 (Marius 11.11.): Abschnitt im Laden - 0 Tuerme, 1 Verteidigung, 2 Produktion, 3 Strom, 4 Logistik, 5 Pionier und Kern */
	int32 Kategorie = 0;
	static constexpr int32 Kategorien = 6;
	static FString KategorieName(int32 Index);
	/** Preis des Kaufs Nummer (bisher gekauft + Extra), fuer die Vorschau im Warenkorb */
	int32 PreisNach(int32 Extra) const { return FMath::RoundToInt(Grundpreis * (1.f + Aufschlag * (Gekauft + Extra))); }
};

/** Eine Zeile der Kontingent-Uebersicht */
struct FTDKontingentZeile
{
	FString Key;
	int32 Belegt = 0;
	int32 Grenze = 0;
	class UTexture2D* Symbol = nullptr;
};

/** Bau abgelehnt: Kontingent dieses Gebaeudetyps ist voll (Einsatz-Konzept Abschnitt 3) */
UCLASS()
class FICSITTD_API UTDCDKontingent : public UFGConstructDisqualifier
{
	GENERATED_BODY()
public:
	UTDCDKontingent();
};

/** 0.9.6 Bau abgelehnt: Blaupausen sind im Einsatz gesperrt (Marius 12.11.: in der ersten Version keine Blaupausen) */
UCLASS()
class FICSITTD_API UTDCDBlaupause : public UFGConstructDisqualifier
{
	GENERATED_BODY()
public:
	UTDCDBlaupause();
};

/** 0.84.4 Bau abgelehnt: AWESOME-Sink im Einsatz gesperrt (Coupons kommen nur vom Kern, Marius 08.11.) */
UCLASS()
class FICSITTD_API UTDCDSinkGesperrt : public UFGConstructDisqualifier
{
	GENERATED_BODY()
public:
	UTDCDSinkGesperrt();
};

/** 17.11. (P16/A12): Abriss abgelehnt - im Verteidigungsfeld waehrend einer Welle */
UCLASS()
class FICSITTD_API UTDCDAbrissSperre : public UFGConstructDisqualifier
{
	GENERATED_BODY()
public:
	UTDCDAbrissSperre();
};

/** 21.11. (Marius, A5 Nr. 6): Abriss abgelehnt - Fundament oder Rampe der Kernplattform im Einsatz (ohne Rampen erreicht kein Gegner den Kern) */
UCLASS()
class FICSITTD_API UTDCDPlattform : public UFGConstructDisqualifier
{
	GENERATED_BODY()
public:
	UTDCDPlattform();
};

/** Fundament oder Rampe der Kernplattform bei aktivem Einsatz (Einsatz.Plattform.AbrissSperren) */
FICSITTD_API bool TDPlattformAbrissGesperrt(const AActor* Bau);
/** Zahl der eingerichteten Hooks der Abrisssperre (FicsitTDModule, 0 = keine, z. B. im Editor) */
extern FICSITTD_API int32 GTDAbrissHooks;
/** 22.12. (K11, nur Selbsttest "mitspielerBaut"): Bauregeln im Hologramm DIESES Rechners aus. So schickt der Mitspieler einen
 *  regelwidrigen Bau ab, und der Test zeigt, ob der Server ihn selbst ablehnt. Auf dem Server nie gesetzt. */
extern FICSITTD_API bool GTDTestOhneBauregel;
/** Dieselbe Pruefung fuer Klasse und Ort (Selbsttest ohne Actor) */
FICSITTD_API bool TDPlattformAbrissGesperrtAn(UWorld* World, const UClass* Klasse, const FVector& Ort);

/** 0.13 K2 (Marius 21.11.): Bau abgelehnt - Fabrikgebaeude im Ring "instabiler Boden" um den Kern (Einsatz und Endlos) */
UCLASS()
class FICSITTD_API UTDCDBodenInstabil : public UFGConstructDisqualifier
{
	GENERATED_BODY()
public:
	UTDCDBodenInstabil();
};

/** 05.12. (Fahrplan 0.15 K5): Bau abgelehnt - Fabrikgebaeude im Kartengebiet (Spielmodus Karten, ersetzt dort den Ring) */
UCLASS()
class FICSITTD_API UTDCDKartengebiet : public UFGConstructDisqualifier
{
	GENERATED_BODY()
public:
	UTDCDKartengebiet();
};

/** 05.12. (Fahrplan 0.15 K6): Kampfturm auf einer Karte nicht ueber einem Turmplatz */
UCLASS()
class FICSITTD_API UTDCDNurTurmplatz : public UFGConstructDisqualifier
{
	GENERATED_BODY()
public:
	UTDCDNurTurmplatz();
};

/** 05.12. (K6): Turmplatz schon belegt (ein Turm je Platz) */
UCLASS()
class FICSITTD_API UTDCDPlatzBelegt : public UFGConstructDisqualifier
{
	GENERATED_BODY()
public:
	UTDCDPlatzBelegt();
};

/** 05.12. (K6, Konzept Entscheidung 6): Stuetzbau auf Karten vorerst gesperrt */
UCLASS()
class FICSITTD_API UTDCDKarteGesperrt : public UFGConstructDisqualifier
{
	GENERATED_BODY()
public:
	UTDCDKarteGesperrt();
};

/** 05.12. (K6): Mauer, Sperre, Tor oder Fundament im Kartengebiet (wuerde den Weg veraendern) */
UCLASS()
class FICSITTD_API UTDCDKarteNurTuerme : public UFGConstructDisqualifier
{
	GENERATED_BODY()
public:
	UTDCDKarteNurTuerme();
};

/** 23.11. (Gegencheck 0.13): MAM vor Einsatz.Mam.AbWelle (statt "Kontingent erschoepft") */
UCLASS()
class FICSITTD_API UTDCDMamFrueh : public UFGConstructDisqualifier
{
	GENERATED_BODY()
public:
	UTDCDMamFrueh();
};

/** 0.13 K4 (Marius 21.11.): Bau abgelehnt - er wuerde den letzten Weg der Gegner zum Kern schliessen */
UCLASS()
class FICSITTD_API UTDCDKernAbriegelung : public UFGConstructDisqualifier
{
	GENERATED_BODY()
public:
	UTDCDKernAbriegelung();
};

/** Bau abgelehnt: im Verteidigungsfeld waehrend einer Welle (Einsatz-Konzept Abschnitt 2) */
UCLASS()
class FICSITTD_API UTDCDWellenSperre : public UFGConstructDisqualifier
{
	GENERATED_BODY()
public:
	UTDCDWellenSperre();
};

/**
 * Einsatz-Modus, Stufe 1 (Einsatz-Konzept): Startkit, Kontingente fuer Produktions- und Verteidigungsgebaeude
 * (Logistik frei), Bausperre im Verteidigungsfeld waehrend einer Welle, Schalter "freies Bauen" fuer Tests.
 * Der Zustand liegt im Abwehrkern (SaveGame) und wird beim Laden von dort uebernommen.
 */
UCLASS()
class FICSITTD_API UTDEinsatzSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()
public:
	/** Kontingent-Schluessel eines Gebaeudes ("Konstruktor", "Bolzenturm", ...); leer = nicht begrenzt (Logistik u. a.) */
	static FString Schluessel(const UClass* BauKlasse);
	/** Baender, Lifte, Masten, Stromleitungen, Rohre, Splitter/Verbinder */
	static bool IstLogistik(const UClass* BauKlasse);
	/** 0.13 K2: Fabrikgebaeude des Spiels (Maschinen, Lager, Generatoren, MAM, Shop, HUB) - keine Logistik, keine Fundamente/Waende,
	 *  keine Bauten des Mods (Tuerme, Mauern, Stuetzbauten stehen in der Lore auf Tiefankern) */
	static bool IstFabrikgebaeude(const UClass* BauKlasse);
	/** Im Einsatz ohne Materialkosten (und ohne Rueckerstattung beim Abriss): Logistik sowie HUB und MAM (Marius 02.11.) */
	bool Kostenlos(const UClass* BauKlasse) const;
	/** Rezepte der kostenlosen Gebaeude (Logistik, HUB, MAM) ohne Zutaten: Bauen kostet nichts, Abriss gibt nichts zurueck
	 *  (Test 0.27.0: die Hooks auf Kosten/Rueckerstattung allein liessen Abriss weiter Material bringen). Ohne Einsatz: Originale zurueck. */
	void AktualisiereGratisRezepte();
	static void StelleRezepteWiederHer();
	/** Ressourcenscanner (V): jeder Rohstoff, den ein verfuegbares Rezept braucht, wird suchbar; Kohle auch mit dem Kohlekraftwerk
	 *  (Marius 02.11.: im Einsatz fehlen die HUB-Meilensteine, die das sonst freischalten) */
	void SchalteScannerFrei();
	/** Ballistik erscheint erst nach Produktion -> Assembler (Baum-Abhaengigkeit im Asset). Absicherung: Pruefung anstossen
	 *  und den Baum notfalls selbst freischalten */
	void PruefeForschungsbaeume();
	virtual void Deinitialize() override;

	/** Startet einen Einsatz am Kern (fehlt er, wird er 10 m vor den Spieler gesetzt): Startgebaeude freischalten,
	 *  Startkit ins Inventar (einmal je Einsatz), Kontingente an, Wellen ohne Countdown */
	void Starte(ATDDefenseCore* Kern, int32 Stufe, int32 Wellen, APawn* Spieler, TArray<FString>& Meldungen);
	void Beende();
	/** Nach dem Laden eines Spielstands (Kern-BeginPlay) */
	void Lade(ATDDefenseCore* Kern);
	void SetzeFrei(bool bFrei);
	bool IstAktiv() const { return mAktiv; }
	bool IstFrei() const { return mFrei; }

	int32 Grenze(const FString& Key) const;
	/** Nach jeder Welle: Einsatzpunkte gutschreiben (Einsatz-Konzept Abschnitt 4) */
	void WelleBeendet(int32 Welle, float KernAnteil);
	TArray<FTDLadenZeile> LadenZeilen() const;
	TArray<FTDKontingentZeile> KontingentZeilen();
	/** 0.10.0: FICSIT-Coupons sind echte Items (Desc_ResourceSinkCoupon). Konto = Coupons im Inventar + am Kern wartende */
	int32 Konto() const;
	/** EP ausserhalb der Wellenabrechnung gutschreiben (Beute) */
	void GibEP(int32 Punkte, const TCHAR* Grund);
	/** EP fuer etwas anderes als den Laden ausgeben (Turm-Upgrades): nur im Einsatz, ohne bAuchInWelle nur in der Bauphase. Leer = bezahlt, sonst Grund */
	FString ZahleEP(int32 Preis, const FString& Posten, bool bAuchInWelle = false, bool bTurmlevel = false);
	/** 02.12.2026 (Bonus-Karte Ausbau): Level-Gutschrift am Kern, zahlt Turmlevel vor den Coupons (ZahleEP mit bTurmlevel) */
	int32 LevelGutschrift() const;
	/** Coupon-Item des Spiels (auch die Waehrung des AWESOME-Shops) */
	static UClass* CouponKlasse();
	/** Am Kern wartende Coupons (Kern->mEinsatzPunkte) ins Inventar legen; Rueckgabe: wie viele es geschafft haben */
	/** 0.14 (E5, Depot): Mit Mitspielern bleibt der Lohn am Kern - dann gibt nur ein ausdrueckliches Abheben (bAbheben, aus
	 *  UTDFernruf::Server_DepotAbheben) etwas aus, hoechstens Hoechstens Stueck, an den handelnden Spieler (TDNetz::Akteur). */
	int32 GibOffeneCoupons(int32 Hoechstens = MAX_int32, bool bAbheben = false);
	/** 0.10.0: Spielstaende vor 0.10 - FICSIT-Kampfdaten im Inventar werden zu Festplatten. Rueckgabe: getauschte Anzahl */
	int32 TauscheAlteKampfdaten();
	/** Abgerissener Turm: Abschuesse und Upgrades gehen an den naechsten neu gebauten Turm desselben Typs (Marius 03.11.2026) */
	void MerkeTurmErbe(const FString& Turm, int32 Kills, int32 Level);
	bool HoleTurmErbe(const FString& Turm, int32& Kills, int32& Level);
	/** Spieler-Posten (Inventar, Handplatz, Ausruestung): kein Kontingent, wirkt sofort */
	static bool IstSpielerPosten(const FString& Key);
	/** 30.11. (Gegencheck 0.14 L3): Ausruestung, deren Hoechstzahl je Spieler gilt (Art 0 mit Hoechstzahl; Inventar- und Handplaetze
	 *  schaltet das Spiel fuer alle frei, die bleiben beim Trupp) */
	static TArray<FString> PostenJeSpieler();
	/** gekaufte Stueck dieses Postens fuer einen Spieler (nullptr = Host). Posten ohne Hoechstzahl je Spieler: der ganze Trupp. */
	static int32 GekauftVon(const class ATDDefenseCore* Kern, const APlayerController* Spieler, const FString& Key);
	/** wie GekauftVon fuer den gerade handelnden Spieler (TDNetz::FAkteur), beim Mitspieler fuer ihn selbst */
	int32 GekauftKaeufer(const FString& Key) const;
	/** 0.9.6: Anzeigename eines Laden-/Kontingent-Schluessels in der Spielsprache (Schluessel selbst bleiben intern) */
	static FString Anzeige(const FString& Key);
	/** Forschungspunkte (0.10.0: Festplatte des Spiels, Desc_HardDrive) im Inventar des lokalen Spielers */
	int32 FPImInventar() const;
	/** Offene FP (Inventar war voll) ins Inventar legen; Rueckgabe: wie viele es geschafft haben */
	int32 GibOffeneFP(int32 Hoechstens = MAX_int32, bool bAbheben = false);
	/** Wartendes Baumaterial nachreichen; Rueckgabe: Anzahl Teile */
	int32 GibOffenesMaterial();
	/** Von Gegnern zerstoert (Marius 02.11.): Baumaterial zurueck ins Inventar (sonst an den Kern), Meldung gesammelt nach der Welle */
	void GebaeudeZerstoert(const UClass* BauKlasse);
	static UClass* FPKlasse();
	/** Items ins Inventar des lokalen Spielers; was nicht passt, merkt sich der Kern (mMaterialOffen). Rueckgabe: Text fuer den Chat */
	/** OutZwei: derselbe Text in beiden Sprachen fuer Meldungen an alle (Namen der Items bleiben in der Sprache des Servers) */
	FString GibMaterial(const TMap<UClass*, int32>& Items, struct FTDZwei* OutZwei = nullptr);
	/** Baukosten (Rezeptzutaten) von Anzahl Gebaeuden eines Kontingent-Schluessels sammeln */
	void SammleBaumaterial(const FString& Key, int32 Anzahl, TMap<UClass*, int32>& Out) const;
	ATDDefenseCore* GetKern() const { return mKern.Get(); }
	/** 0.12-dev Freies Spiel mit Abwehr: Kern der Bohrung fuer Material/Festplatten am Kern (nur ohne laufenden Einsatz) */
	void SetzeAbwehrKern(ATDDefenseCore* Kern);
	/** /td laden: Konto, kaufbare Kontingente mit Preis */
	TArray<FString> LadenText() const;
	/** 0.12 (C7): die eine Regel "Laden zu" - in der Welle geschlossen, im Endlos-Modus immer offen. Kaufe, KaufeKorb und das Kern-Menue fragen hier */
	bool LadenInWelleZu() const;
	/** /td kaufe <Name> [Anzahl]: Antwortzeile */
	FString Kaufe(const FString& Name, int32 Anzahl);
	/** 0.12 E4: alle Schluessel der Ladenliste, die einen Shop-Posten haben (ohne Panzersperre) */
	static TArray<FString> LadenSchluessel();
	/** 0.12 E4: Grundpreis eines Postens (Balance), ohne Kaeufe */
	static int32 GrundpreisFuer(const FString& Key);
	/** 0.12 E4: Posten im AWESOME-Shop zeigen? Einsatz aktiv, Rezept da, Hoechstzahl nicht erreicht, Sonderregeln (nicht die Welle) */
	bool ShopSichtbar(const FString& Key) const;
	/** 0.12 E4: Einsatz aktiv und ein AWESOME-Shop steht -> der Kern verkauft nicht mehr (Einsatz.Shop.KernBisShop) */
	bool KernVerkauftNicht() const;
	/** 0.12 E4.1: darf der Posten jetzt gekauft werden (Einsatz, Welle, Forschung, Hoechstzahl, Sonderregeln)? Sonst Grund */
	/** 30.11. (Gegencheck 0.14 L2): Stueck = Anzahl im selben Korb; die Hoechstzahl gilt fuer "bisher + Stueck" wie im Kern-Menue */
	bool KaufErlaubt(const FString& Key, FString& OutGrund, int32 Stueck = 1) const;
	/** 0.12 E4.1: Summe der naechsten Anzahl Kaeufe nach der Preisstaffel */
	int32 PreisFuer(const FString& Key, int32 Anzahl) const;
	/** 0.12 E4.1: Wirkung eines bezahlten Kaufs (Zaehler, Laufprotokoll, Kontingent mit Material oder Ausruestung); Antwortzeile */
	/** 23.12.2026: zweisprachig - der AWESOME-Shop meldet den Kauf an alle, jeder Rechner zeigt seine Fassung */
	FTDZwei WirkeKauf(const FString& Key, int32 Gekauft, int32 Kosten);
	/** Warenkorb aus dem Kern-Menue: alles oder nichts (Summe muss ins Konto passen) */
	FString KaufeKorb(const TMap<FString, int32>& Korb);
	/** Gebaeudesymbol zum Kontingent-Schluessel (aus dem Bau-Rezept) */
	static class UTexture2D* Symbol(const FString& Key);
	/** 02.12.2026 (Strombedarf sichtbar): Gebaeudeklasse zum Laden-Schluessel (aus dem Bau-Rezept), nullptr fuer Spieler-Posten;
	 *  OutBeschreibung: Gebaeude-Beschreibung (Desc_*, Produkt des Bau-Rezepts) */
	static UClass* BauKlasseFuer(const FString& Key, UClass** OutBeschreibung = nullptr);
	/** Paketgroesse je Kauf (Mauer 5 ...) */
	static int32 Paket(const FString& Key);
	int32 Belegt(const FString& Key);
	TArray<FString> StatusText();

	/** Aus dem Hook auf AFGHologram::ValidatePlacementAndCost: Kontingent und Wellensperre pruefen */
	void PruefeHologramm(AFGHologram* Hologramm);
	/** 0.9.1: Entscheidung von PruefeHologramm ohne Hologramm (Selbsttest "Bausperre"). Leer = erlaubt, sonst
	 *  "Welle", "Sink" oder "Kontingent". */
	FString SperrGrund(UClass* BauKlasse, const FVector& Ort, int32 Anzahl = 1);
	/** To-do-Liste des Spiels: offene Kontingente als Bau-Rezepte in die Einkaufsliste, Einsatz-Block in die private Notiz
	 *  (eigener Text des Spielers bleibt). Alle 3 s, solange ein Einsatz laeuft; beim Ende wird alles entfernt. */
	void AktualisiereToDo();
	/** 21.11. (C15): zweite Zeile der HUD-Statusleiste ("Noch baubar: ..." oder Aufgabe AWESOME-Shop), alle 3 s neu */
	const FString& GetHudZeile() const { return mHudZeile; }
	/** 30.11. (Gegencheck 0.14 L20): dieselbe Zeile je Sprache, fuer den Zustandstraeger (jeder Rechner zeigt seine Fassung) */
	const FString& GetHudZeileDe() const { return mHudZeileDe; }
	const FString& GetHudZeileEn() const { return mHudZeileEn; }
	/** Mitspieler: Zeile vom Server in der Sprache dieses Rechners setzen (TDSpiegel) */
	void SetzeHudZeile(const FString& Zeile) { mHudZeile = Zeile; }
	/** 0.12 E4/E5: Rezept des AWESOME-Shops geben, sobald Welle Einsatz.Shop.AbWelle geschafft ist (auch alte Spielstaende) */
	void FreigabeShop();
	/** 0.14 (E3): Statuszeile auf dem Rechner eines Mitspielers ein- oder ausblenden (ATDZustand ruft das aus dem uebertragenen Zustand) */
	void SetzeHudFuerMitspieler(bool bAn);
	/** 0.14 (E4, TDSpiegel.cpp): Mitspieler - Einsatz, Kern, freies Bauen und belegte Kontingente vom Server uebernehmen.
	 *  Laden, Kontingente, Bauregeln und Kosten rechnen danach auf diesem Rechner mit denselben Funktionen wie beim Host. */
	void UebernimmNetz(const class ATDZustand& Z);
	/** Zu Beginn jeder Welle: alle Verteidigungsanlagen auf 100 % (Marius: kein Reparieren waehrend der Welle) */
	void HeileVerteidigung();

private:
	void ZaehleNeu();
	/** Abwehrkern kostenlos 10 m vor den Spieler setzen (Einstieg im normalen Spiel, bis es feste Einsatzkarten gibt) */
	ATDDefenseCore* SetzeKern(APawn* Spieler);
	/** Gebaeude und Rezepte des Startkontingents freischalten (neuer Spielstand ohne HUB-Fortschritt) */
	void SchalteStartFrei();
	/** Nach jedem Bau: Kontingent dieses Typs in den Chat */
	UFUNCTION()
	void GebaeudeGebaut(class AFGBuildable* Gebaeude);
public:
	/** Chat-Meldung des Einsatzes (0.9.6 oeffentlich: Meilenstein-Sperre im Modul) */
	void Melde(const FString& Text) const;
	/** 0.14 (E5): Chatzeile in beiden Sprachen (TD_ZWEI) - jeder Spieler liest sie in seiner */
	void Melde(const struct FTDZwei& Text) const;
	/** 0.11 Endlos (Gegencheck: Chat wird voll): waehrend der Wellenabrechnung nur ins Log, danach eine Sammelzeile */
	mutable bool mStill = false;
	/** 0.9.6 (Marius 12.11.): nach Sieg oder Niederlage - Ende des Durchgangs (0 offen, 1 Sieg, 2 Niederlage) und die drei Wege */
	int32 LaufEnde() const;
	/** Welle der Niederlage noch einmal: laedt den Spielstand vom Start dieser Welle (FicsitTD_Wxx_Start) */
	FString WiederholeWelle(APlayerController* Spieler);
	/** Neuer Durchgang am selben Ort ab Welle 1, Fabrik bleibt, Kern voll */
	FString StarteNeu(APawn* Spieler);
	/** Einsatz beenden: Kontingente und Sperren fallen weg, Kern voll und abreissbar */
	FString BeendeNachEnde();
	/** 0.11 Endlos-Wellen (Marius 15.11.): Coupons ausserhalb der Wellenabrechnung (Vorzieh-Bonus) mit einer Chatzeile */
	void GibEndlosCoupons(int32 Anzahl, const struct FTDZwei& Grund);
	/** Nach einer Endlos-Bosswelle: Bonuswahl anbieten (Kern-Menue, drei Knoepfe) */
	void BieteEndlosBonusAn(int32 Welle);
	bool EndlosBonusOffen() const;
	/** 02.12.2026 (Marius, Entscheidungen 9/10): Karte 0 Coupons, 1 Kern-Karte, 2 Ausbau-Karte der gerade offenen Wahl; Rueckgabe: Meldung */
	FString WaehleEndlosBonus(int32 Nr);
	/** Name und Beschreibung der Karte Nr (0..2) der gerade offenen Wahl, in der Sprache dieses Rechners (auch beim Mitspieler) */
	FString BonusName(int32 Nr) const;
	FString BonusText(int32 Nr) const;
	/** 04.12.2026: Bosswelle der gerade offenen (aeltesten) Wahl und Zahl der offenen Wahlen (0 = unbekannt, z. B. beim Mitspieler) */
	int32 BonusWahlWelle() const;
	int32 BonusWahlenOffen() const;
	/** Wert der Coupon-Karte nach der Bosswelle Welle: Bonus.Coupons.Basis + JePhase x Phase (Phase = Welle / 10, mindestens 1) */
	static int32 BonusCoupons(int32 Welle);
	/** 02.12.: Schadensfaktor der Bonus-Karte Linien-Schwerpunkt fuer eine Turmlinie (1 = kein Bonus) */
	float LinienFaktor(const FString& Turm) const;
	/** 02.12.2026 (Marius, Entscheidungen 7/8): Starthilfe vom Spieler an- oder ausschalten (Kern-Menue, /td starthilfe); Rueckgabe: Meldung */
	FString SchalteStarthilfe(bool bAn);
	/** Laeuft die Starthilfe in diesem Einsatz noch (an, nicht beendet)? */
	bool StarthilfeLaeuft() const;
	/** Ende eines Endlos-Laufs: Bestwert je Kernplatz und Stufe ins Profil melden (UTDProfil, 0.14); Rueckgabe: Satz fuer die Ansage */
	struct FTDZwei WerteEndlosAus(int32 ErreichteWelle, int32 Stufe);
	/** 0.14 (Marius 25.11.): Bestwert (erreichte Welle) je Kernplatz und Stufe; gibt es an diesem Platz keinen, der Wert "alle Orte"
	 *  aus der Zeit vor 0.14. 0 = noch keiner */
	static int32 EndlosBestwert(const UObject* Kontext, const FString& Platz, int32 Stufe);
	/** 0.11 (Gegencheck Einsatz, Marius 16.11.): nach jeder zehnten Welle Kurzbericht der Phase und Bonuswahl wie im Endlos-Modus */
	void Phasenabschluss(int32 Welle);
	/** Kurzbericht der Wellen Von..Bis aus der Wellenstatistik am Kern (Kern-Tief, Coupons, Festplatten, Schaden je Turmart) */
	TArray<FString> PhasenBericht(int32 Von, int32 Bis) const;
	/** 27.11. (Befund F): derselbe Bericht in beiden Sprachen, fuer die Chatzeilen an alle */
	TArray<struct FTDZwei> PhasenBerichtZwei(int32 Von, int32 Bis) const;
	/** Sieg oder Niederlage im Einsatz: Abschlussbericht und Bestwert je Kernplatz und Stufe ins Profil (UTDProfil, 0.14).
	 *  Wertung = Welle * 1000 + Kern-Rest in Prozent; ein Lauf mit Eingriffen zaehlt nicht. Rueckgabe: Satz fuer die Ansage */
	struct FTDZwei WerteEinsatzAus(bool bSieg, int32 Welle, float KernAnteil);
	// --- 0.14 (E6): Bestwert als Ziel, Lauf-Ende an alle Rechner ---
	/** "Bestwert hier: Welle N" aus dem Profil DIESES Rechners fuer den laufenden Einsatz oder Endlos-Lauf (leer ohne Bestwert) */
	FString BestwertHierText() const;
	/** Antwort des Profils auf das letzte Lauf-Ende (nur Server; Standardwerte bei einem Lauf ohne Wertung) */
	const FTDProfilAntwort& LetzteProfilAntwort() const { return mLetzteAntwort; }
	/** nach jeder geschafften Welle: genau einmal je Lauf melden, wenn der Bestwert an diesem Kernplatz ueberschritten ist */
	void PruefeBestwertUeberschritten(int32 GeschaffteWelle);
private:
	/** PlaetzeMax: nur Karten (08.12. K9) - Hoechststand gleichzeitig belegter Turmplaetze, -1 = keiner */
	void SendeLaufEnde(const FString& Modus, const FString& Platz, int32 Stufe, int32 Welle, int32 KernProzent, bool bSieg, bool bGewertet, int32 PlaetzeMax = -1);
	FTDProfilAntwort mLetzteAntwort;
public:
private:
	FTDZwei SpielerWirkung(const FTDSpielerPosten& P, int32 Menge);
	/** 21.11. (C9, C14): Klingenlaeufer nur zeigen, wenn der Spieler keine besitzt (Ersatz); Nobelisken erst mit dem Zuender */
	bool SpielerPostenSichtbar(const FTDSpielerPosten& P) const;
	void Verbinde();
	/** 0.10.0: nach dem Laden auf das Spielerinventar warten, dann Kampfdaten -> Festplatten und wartende Coupons ins Inventar */
	void UmstellungNachLaden();
	FTimerHandle mUmstellTimer;
	int32 mUmstellVersuche = 0;
	/** Statuszeile unten rechts fuer den lokalen Spieler (UTDHud) */
	void ZeigeHud();
	void VersteckeHud();
	UPROPERTY()
	TObjectPtr<class UTDHud> mHud;

	/** Einen Bau-Rezept-Eintrag der Einkaufsliste auf Soll setzen (0 = entfernen) */
	void SetzeEinkauf(class UFGShoppingListComponent* Liste, UClass* Rezept, int32 Soll);
	/** Von uns gesetzte Einkaufslisten-Eintraege (Kontingent-Schluessel) */
	TSet<FString> mToDoGesetzt;
	/** In dieser Welle zerstoert: Kontingent-Schluessel -> Anzahl */
	TMap<FString, int32> mZerstoert;
	FTimerHandle mToDoTimer;
	/** 01.12. L7 (Marius: Depot sofort zum Host): war beim letzten Takt das Depot aktiv (Mitspieler da)? */
	bool mDepotVorher = false;

	TWeakObjectPtr<ATDDefenseCore> mKern;
	/** 21.11. (C15): zweite HUD-Zeile, gesetzt in AktualisiereToDo */
	FString mHudZeile;
	FString mHudZeileDe;
	FString mHudZeileEn;
	/** 30.11. (Live-Test): zuletzt in der Statuszeile gemeldete Teile Baumaterial am Kern (nur fuer die Logzeile bei Aenderung) */
	int32 mMaterialAmKernGemeldet = 0;
	/** 0.12 E5: Aufgabe MAM einmal je Sitzung im Chat */
	bool mMamGemeldet = false;
	/** 0.13: Aufgabe HUB schon gemeldet (je Spielsitzung; die Stimme sagt TDAda nur einmal je Kern) */
	bool mHubGemeldet = false;
	/** 02.12.2026 (Bonus B2): Angebot fuer eine neue offene Wahl festlegen und im Kern speichern */
	void LegeBonusAngebotFest(ATDDefenseCore* Kern, int32 Welle);
	/** Die vier Zahlen der gerade offenen Wahl [Welle, Kern-Karte, Ausbau-Karte, Linie]; alte Staende ohne Angebot: Kern 0, Festplatten */
	void AktuellesAngebot(int32 Out[4]) const;
	/** Turmlinie mit dem hoechsten Schadensanteil der Wellen Von..Bis (leer = keine) */
	FString StaerksteLinie(const ATDDefenseCore* Kern, int32 Von, int32 Bis) const;
	/** gibt es einen erforschbaren MAM-Knoten, der mehr Festplatten kostet, als der Spieler hat? (Ausbau-Karte Festplatten) */
	bool FestplattenSinnvoll() const;
	/** 02.12.2026 (Starthilfe): Schritte am Weltzustand abhaken, Zeile fuer die HUD (leer = keine Starthilfe) */
	struct FTDZwei StarthilfeZeile(int32 Geschafft);
	/** zuletzt ins Log geschriebener offener Schritt (nur fuer die Logzeile bei Aenderung) */
	int32 mStarthilfeGemeldet = -1;
	/** 22.11. (H2): MAM-Rezept nach Einsatz.Mam.AbWelle */
	void FreigabeMam();
	/** 02.12. (Marius): +Einsatz.Inventar.Start Inventarplaetze ab Start (statt Laden-Posten). Zaehlt frueher gekaufte Plaetze mit,
	 *  gibt nie doppelt und nimmt nichts weg (ATDDefenseCore::mInventarPlus). Meldungen: Startmeldung, sonst Chat. */
	void GibStartInventar(TArray<FString>* Meldungen = nullptr);
	bool mAktiv = false;
	bool mFrei = false;
	TMap<FString, int32> mBelegt;
	float mBelegtZeit = -1.f;
	/** 0.14 (E4): Mitspieler - Takt fuer das Nachziehen der kostenlosen Rezepte */
	int32 mSpiegelTakt = 0;
	/** 0.14 (E4): Server - Bauten, die trotz Bauregel entstanden sind (Nachpruefung nach dem Bau, Ziel 0) */
	int32 mBauregelVerstoesse = 0;
public:
	int32 BauregelVerstoesse() const { return mBauregelVerstoesse; }
};
