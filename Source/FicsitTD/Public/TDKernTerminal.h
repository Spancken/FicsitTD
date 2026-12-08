#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/FGInteractWidget.h"
#include "TDEinsatz.h"
#include "UI/FGOptionsValueController.h"
#include "TDKernTerminal.generated.h"

enum class ETDAktion : uint8;

class ATDDefenseCore;
class ATDTurretBase;
class UBorder;
class UButton;
class UTextBlock;
class UVerticalBox;
class UTDKernTerminal;
class UPanelWidget;
class UWidget;

/** +/- -Knopf einer Ladenzeile: merkt sich Schluessel und Schritt (dynamische Delegates tragen keine Parameter) */
UCLASS()
class FICSITTD_API UTDKaufKnopf : public UObject
{
	GENERATED_BODY()
public:
	FString Key;
	int32 Schritt = 1;
	TWeakObjectPtr<UTDKernTerminal> Menue;
	/** 0.12 (C7): der Knopf selbst, damit der Selbsttest lesen kann, ob er bedienbar ist */
	TWeakObjectPtr<UButton> Knopf;
	UFUNCTION()
	void Geklickt();
};

/** Pionier-Reiter: Talent eines Zweigs lernen */
UCLASS()
class FICSITTD_API UTDTalentKnopf : public UObject
{
	GENERATED_BODY()
public:
	int32 Zweig = 0;
	TWeakObjectPtr<UTDKernTerminal> Menue;
	UFUNCTION()
	void Geklickt();
};

/** T3: Klick in der Wellenvorschau (Gegnerkarte -> Steckbrief, Zeitleiste -> Welle) */
UCLASS()
class FICSITTD_API UTDVorschauKnopf : public UObject
{
	GENERATED_BODY()
public:
	FString Pfad;
	int32 Welle = -1;
	TWeakObjectPtr<UTDKernTerminal> Menue;
	UFUNCTION()
	void Geklickt();
};

/**
 * Menue des Abwehrkerns (E am Kern), Einsatz-Konzept: Uebersicht, Welle starten, Wegvorschau, freies Bauen,
 * Laden mit Kauf-Knoepfen und Kontingent-Uebersicht. Ganz in C++ aufgebaut (kein Widget-Blueprint), Optik an die
 * Maschinenfenster des Spiels angelehnt (Kopfleiste mit X, dunkle Felder, orange Beschriftung, Noto Sans).
 */
UCLASS()
class FICSITTD_API UTDKernTerminal : public UFGInteractWidget
{
	GENERATED_BODY()
public:
	UTDKernTerminal(const FObjectInitializer& ObjectInitializer);

	/** Aus UTDKaufKnopf: Warenkorb um Schritt aendern (nur Vorschau, gekauft wird erst mit "Bestaetigen") */
	void AendereKorb(const FString& Key, int32 Schritt);
	/** Aus UTDVorschauKnopf: Art (Steckbrief) bzw. Welle (Zeitleiste) in der Vorschau waehlen */
	void VorschauWahl(const FString& Pfad, int32 Welle);
	/** Aus UTDTalentKnopf: Talent lernen (Reiter Pionier) */
	void LerneTalent(int32 Zweig);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void BaueOberflaeche();
	/** Zahlen und Knopftexte (alle 0,5 s) */
	void Aktualisiere();
	/** Laden- und Kontingentlisten neu aufbauen (beim Oeffnen und nach Kaeufen) */
	void BaueListen();
	void Melde(const FString& Text);
	/** 0.14 (E3): Fernruf des Spielers, der das Fenster offen hat; haengt die Antwort des Servers an FernAntwort */
	class UTDFernruf* Fernruf();
	void FernAntwort(ETDAktion Aktion, const FString& Text, bool bOk);
	TWeakObjectPtr<class UTDFernruf> mFernruf;
	FDelegateHandle mFernHandle;
	ATDDefenseCore* Kern() const;

	UTextBlock* NeuerText(const FString& Text, int32 Groesse, const FLinearColor& Farbe, bool bFett = false);
	/** Knopf im Spielstil; bHaupt = orange (Hauptaktion), sonst grau */
	UButton* NeuerKnopf(const FString& Text, UTextBlock*& OutText, bool bHaupt = false);
	/** Dunkles Feld mit Innenabstand */
	UBorder* NeuesFeld(const FLinearColor& Farbe, const FMargin& Abstand);

	UFUNCTION()
	void WelleStarten();
	// 0.14 (E5): Koop - Host uebersteuert die Bereit-Abfrage; Coupons und Festplatten aus dem Depot am Kern abheben
	UFUNCTION()
	void WelleErzwingen();
	UFUNCTION()
	void CouponsAbheben();
	UFUNCTION()
	void FestplattenAbheben();
	UFUNCTION()
	void WegeUmschalten();
	UFUNCTION()
	void FreiUmschalten();
	UFUNCTION()
	void EinsatzStarten();
	/** 0.9.6 (Marius 12.11.): nach Sieg oder Niederlage - Welle wiederholen, neu starten, Einsatz beenden */
	UFUNCTION()
	void EndeWiederholen();
	UFUNCTION()
	void Bohre0();
	UFUNCTION()
	void Bohre1();
	UFUNCTION()
	void Bohre2();
	UFUNCTION()
	void BohrungAbbrechen();
	void Bohre(int32 Stufe);
	/** 02.12.2026 (Starthilfe): an/aus ueber den Fernruf (Kern-Stand, gilt fuer alle Spieler) */
	UFUNCTION()
	void StarthilfeUmschalten();
	UFUNCTION()
	void WaehleBonus0();
	UFUNCTION()
	void WaehleBonus1();
	UFUNCTION()
	void WaehleBonus2();
	void WaehleBonus(int32 Nr);
	UFUNCTION()
	void EndeNeustart();
	UFUNCTION()
	void EndeBeenden();
	/** Wellen-Progression: Einsatzlaenge Kurz 20 / Standard 30 / Lang 50 / Endlos */
	UFUNCTION()
	void LaengeWechseln();
	UFUNCTION()
	void Schliessen();
	UFUNCTION()
	void Bestaetigen();
	UFUNCTION()
	void Verwerfen();
	/** T3: zwischen Laden/Kontingent und Wellenvorschau umschalten */
	UFUNCTION()
	void VorschauUmschalten();
	/** 0.58: Reiter Forschung (alle MAM-Knoten mit Zustand) und Pionier (Rang, Talente) */
	UFUNCTION()
	void ForschungUmschalten();
	UFUNCTION()
	void PionierUmschalten();
	UFUNCTION()
	void TalenteNeu();
public:
	/** 0 Laden, 1 Wellenvorschau, 2 Forschung, 3 Pionier, 4 Statistik, 5 Fehler melden (0.9.6 oeffentlich fuer den Selbsttest) */
	void ZeigeAnsicht(int32 Ansicht);
	/** 16.11. (Selbsttest Spielersicht): sichtbare Entwickler-Knoepfe (FreiesBauen, NeuStarten, EinsatzStarten, Testsprung) */
	TArray<FString> SichtbareTestKnoepfe() const;
	/** 0.12 (C7, Selbsttest): bedienbare Plus-Knoepfe im Laden; OutAlle = alle Plus-Knoepfe der offenen Liste */
	int32 FreiePlusKnoepfe(int32& OutAlle) const;
private:
	void BaueForschung();
	void BauePionier();
	/** 0.60 (Skill satisfactory-design): Reiter in der Kopfleiste statt Knoepfen */
	UFUNCTION()
	void ReiterLaden();
	UFUNCTION()
	void ReiterVorschau();
	UFUNCTION()
	void ReiterForschung();
	UFUNCTION()
	void ReiterPionier();
	/** 0.66 (Marius: Verlauf je Welle fuer die Transparenz): Reiter Statistik */
	UFUNCTION()
	void ReiterStatistik();
	void BaueStatistik();
	/** 0.9.6 (Marius 12.11.): Fehler melden oder Aenderung vorschlagen - oeffnet ein vorausgefuelltes GitHub-Issue im Browser,
	 *  legt Meldung, Log und Bildschirmfoto in einen Ordner. Die Mod selbst sendet nichts. */
	UFUNCTION()
	void ReiterMelden();
	void BaueMelden();
	/** 0.14 (E6, Fahrplan Z8): Reiter Laufbahn - Raster Kernplatz x Stufe mit Medaillen je Spielerzahl, Endlos-Bestwerte,
	 *  Erstloehne der Bohrung in diesem Spielstand. Liest das Profil DIESES Rechners. Ansicht 6. */
	UFUNCTION()
	void ReiterLaufbahn();
	void BaueLaufbahn();
	UFUNCTION()
	void MeldeArtFehler();
	UFUNCTION()
	void MeldeArtIdee();
	UFUNCTION()
	void MeldungAbschicken();
	/** 0.9.6: Ko-fi-Seite im Browser oeffnen */
	UFUNCTION()
	void OeffneKofi();
	/** Gegenstands-Kachel wie im Spiel: hellgraues Feld mit Bild, unten rechts orange Mengen-Plakette (leer = keine) */
	UWidget* NeueKachel(class UTexture2D* Bild, float Kante, const FString& Plakette);
	/** Testphase (Balance Test.WellenSprung): zur in der Zeitleiste gewaehlten Welle springen */
	UFUNCTION()
	void Springen();
	/** Knopf ohne eigene Flaeche (Karten, Zeitleiste): leichtes Aufhellen beim Darueberfahren */
	UButton* NeueKlickflaeche(UWidget* Inhalt, const FString& Pfad, int32 Welle);
	/** Zeitleiste aller Wellen des Laufs */
	UWidget* NeueZeitleiste(int32 Gezeigt);
	/** T3: Wellenvorschau aufbauen (Kopf, neue Arten als Steckbrief, alle Arten als Karten, Boss) */
	void BaueVorschau();
	/** Steckbrief-Karte einer Art (gross, fuer NEU und Boss) */
	UWidget* NeuerSteckbrief(const struct FTDPlanGruppe& G, bool bZahlen);
	/** kleine Karte einer Art fuer die Uebersicht */
	UWidget* NeueGegnerKarte(const struct FTDPlanGruppe& G, bool bZahlen);
	/** Bild einer Kreatur (Spiel-Icon ueber den Kreatur-Deskriptor) mit optionalem Abzeichen oben links */
	UWidget* NeuesKreaturBild(const FString& Deskriptor, float Kante, const FString& Abzeichen, const FLinearColor& AbzeichenFarbe);
	/** Kosten des Warenkorbs (mit steigenden Preisen je weiterem Kauf) */
	int32 KorbSumme() const;
	/** Gebaeudesymbol 48 px (leer, wenn keins) */
	UWidget* NeuesSymbol(class UTexture2D* Bild, float Groesse);

	UPROPERTY()
	TObjectPtr<UTextBlock> mTitel;
	UPROPERTY()
	TObjectPtr<UTextBlock> mWelle;
	UPROPERTY()
	TObjectPtr<UTextBlock> mKernLP;
	UPROPERTY()
	TObjectPtr<UTextBlock> mKonto;
	UPROPERTY()
	TObjectPtr<UTextBlock> mFronten;
	UPROPERTY()
	TObjectPtr<UTextBlock> mMeldung;
	UPROPERTY()
	TObjectPtr<UTextBlock> mWelleText;
	UPROPERTY()
	TObjectPtr<UTextBlock> mWegeText;
	UPROPERTY()
	TObjectPtr<UTextBlock> mFreiText;
	UPROPERTY()
	TObjectPtr<UButton> mStartKnopf;
	UPROPERTY()
	TObjectPtr<UButton> mFreiKnopf;
	UPROPERTY()
	TObjectPtr<UButton> mWelleKnopf;
	/** 0.14 (E5): nur mit Mitspielern sichtbar */
	UPROPERTY()
	TObjectPtr<UButton> mSofortKnopf;
	UPROPERTY()
	TObjectPtr<UButton> mCouponKnopf;
	UPROPERTY()
	TObjectPtr<UTextBlock> mCouponText;
	UPROPERTY()
	TObjectPtr<UButton> mFPKnopf;
	/** eigene Zeile fuer die beiden Depot-Knoepfe (die Knopfzeile darueber ist voll) */
	UPROPERTY()
	TObjectPtr<class UHorizontalBox> mDepotReihe;
	/** Stand, mit dem Laden, Auswahl und Kontingent zuletzt gebaut wurden (Konto und Kaeufe): aendert er sich - Kauf eines
	 *  anderen Spielers, Lohn, verspaetet ankommender Stand beim Mitspieler -, werden die Listen neu gebaut */
	uint32 ListenStand() const;
	uint32 mListenStand = 0;
	UPROPERTY()
	TObjectPtr<UButton> mEndeWiederholen;
	UPROPERTY()
	TObjectPtr<UButton> mEndeNeustart;
	UPROPERTY()
	TObjectPtr<UButton> mEndeBeenden;
	/** 0.11 Endlos (Marius 15.11.): Bonuswahl nach der Bosswelle */
	UPROPERTY()
	TObjectPtr<UButton> mBonus0;
	UPROPERTY()
	TObjectPtr<UButton> mBonus1;
	UPROPERTY()
	TObjectPtr<UButton> mBonus2;
	/** 04.12.2026 (Marius, Testfenster 3): offene Bonuswahl als eigenes Feld unter der Kopfzeile statt drei Knoepfe in der Aktionsleiste */
	UPROPERTY()
	TObjectPtr<UBorder> mBonusFeld;
	UPROPERTY()
	TObjectPtr<UTextBlock> mBonusTitel;
	UPROPERTY()
	TObjectPtr<UTextBlock> mBonusInfo0;
	UPROPERTY()
	TObjectPtr<UTextBlock> mBonusInfo1;
	UPROPERTY()
	TObjectPtr<UTextBlock> mBonusInfo2;
	/** 02.12.2026 (Bonus B2): Beschriftung der drei Knoepfe - die Karten wechseln je Boss */
	UPROPERTY()
	TObjectPtr<UTextBlock> mBonusText0;
	UPROPERTY()
	TObjectPtr<UTextBlock> mBonusText1;
	UPROPERTY()
	TObjectPtr<UTextBlock> mBonusText2;
	/** 02.12.2026 (Starthilfe, Marius Entscheidungen 7/8): Schalter "Starthilfe an/aus", sichtbar solange sie laeuft */
	UPROPERTY()
	TObjectPtr<UButton> mStarthilfeKnopf;
	UPROPERTY()
	TObjectPtr<UTextBlock> mStarthilfeText;
	/** 0.12-dev Freies Spiel mit Abwehr: Bohrung am Kern */
	UPROPERTY()
	TObjectPtr<UTextBlock> mBohrInfo;
	UPROPERTY()
	TObjectPtr<UButton> mBohr0;
	UPROPERTY()
	TObjectPtr<UButton> mBohr1;
	UPROPERTY()
	TObjectPtr<UButton> mBohr2;
	UPROPERTY()
	TObjectPtr<UButton> mBohrAbbruch;
	float mBohrInfoUhr = 0.f;
	UPROPERTY()
	TObjectPtr<UVerticalBox> mLaden;
	UPROPERTY()
	TObjectPtr<UVerticalBox> mKontingent;
	UPROPERTY()
	TObjectPtr<UVerticalBox> mKorbListe;
	UPROPERTY()
	TObjectPtr<UTextBlock> mKorbSumme;
	UPROPERTY()
	TObjectPtr<UTextBlock> mKorbRest;
	UPROPERTY()
	TObjectPtr<UButton> mBestaetigen;
	UPROPERTY()
	TArray<TObjectPtr<UTDKaufKnopf>> mKaufKnoepfe;
	/** T3: Laden/Kontingent-Bereich und Vorschau-Bereich (gleiche Hoehe, einer sichtbar) */
	UPROPERTY()
	TObjectPtr<UWidget> mSpalten;
	UPROPERTY()
	TObjectPtr<UWidget> mVorschau;
	UPROPERTY()
	TObjectPtr<UVerticalBox> mVorschauInhalt;
	UPROPERTY()
	TObjectPtr<UTextBlock> mVorschauKnopfText;
	UPROPERTY()
	TObjectPtr<UTextBlock> mVorschauCountdown;
	bool mZeigtVorschau = false;
	int32 mAnsicht = 0;
	UPROPERTY()
	TArray<TObjectPtr<UButton>> mReiter;
	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> mReiterTexte;
	UPROPERTY()
	TObjectPtr<UWidget> mForschung;
	UPROPERTY()
	TObjectPtr<UVerticalBox> mForschungInhalt;
	UPROPERTY()
	TObjectPtr<UTextBlock> mForschungKnopfText;
	UPROPERTY()
	TObjectPtr<UWidget> mPionier;
	UPROPERTY()
	TObjectPtr<UVerticalBox> mPionierInhalt;
	UPROPERTY()
	TObjectPtr<UWidget> mStatistik;
	UPROPERTY()
	TObjectPtr<UVerticalBox> mStatistikInhalt;
	UPROPERTY()
	TObjectPtr<UWidget> mMelden;
	UPROPERTY()
	TObjectPtr<UWidget> mLaufbahn;
	UPROPERTY()
	TObjectPtr<UVerticalBox> mLaufbahnInhalt;
	UPROPERTY()
	TObjectPtr<UVerticalBox> mMeldenInhalt;
	UPROPERTY()
	TObjectPtr<class UMultiLineEditableTextBox> mMeldeText;
	/** 0 Fehler, 1 Vorschlag */
	int32 mMeldeArt = 0;
	UPROPERTY()
	TObjectPtr<UTextBlock> mPionierKnopfText;
	UPROPERTY()
	TArray<TObjectPtr<UTDTalentKnopf>> mTalentKnoepfe;
	int32 mLaenge = 2;   // 0.77: Standard 50 Wellen
	UPROPERTY()
	TObjectPtr<UTextBlock> mStartText;
	UPROPERTY()
	TObjectPtr<UButton> mLaengeKnopf;
	UPROPERTY()
	TObjectPtr<UTextBlock> mLaengeText;
	/** naechste bzw. laufende Welle beim letzten Aufbau (Wechsel -> neu aufbauen) */
	int32 mVorschauNaechste = -1;
	/** in der Zeitleiste gewaehlte Welle (-1 = naechste) und angeklickte Art */
	int32 mAuswahlWelle = -1;
	FString mAuswahlArt;
	UPROPERTY()
	TArray<TObjectPtr<UTDVorschauKnopf>> mVorschauKnoepfe;

	/** Auswahl im Laden: Schluessel -> Anzahl Kaeufe */
	TMap<FString, int32> mKorb;
	TArray<FTDLadenZeile> mLadenZeilen;
	/** 0.9.6: zugeklappte Laden-Abschnitte (Kategorie) */
	TSet<int32> mLadenZu;
	FTimerHandle mTimer;
	/** Mauszeiger selbst eingeschaltet (das Spiel hat es nicht getan) -> beim Schliessen zuruecksetzen */
	bool mZeigerSelbst = false;
};

/**
 * Werte-Panel im Maschinen-Menue eines Turms: liegt ueber dem (fuer Tuerme nutzlosen) Ausgabe-Feld des Spielfensters und
 * zeigt Stufe, Lebenspunkte, Schaden, Feuerrate, Schaden pro Sekunde, Munition usw. (ATDTurretBase::Kennwerte).
 */
class UTDTurmInfo;

/** Knopf der Zielwahl im Turm-Fenster: Modus (Familie leer lassen) oder Familie (Modus -1) */
UCLASS()
class FICSITTD_API UTDZielKnopf : public UObject
{
	GENERATED_BODY()
public:
	int32 Modus = -1;
	FString Familie;
	bool bFamilie = false;
	TWeakObjectPtr<UTDTurmInfo> Info;
	UFUNCTION()
	void Geklickt();
};

/** Level-Knopf im Turm-Fenster (0.63: nur Art 0 = naechstes Level kaufen) */
UCLASS()
class FICSITTD_API UTDUpgradeKnopf : public UObject
{
	GENERATED_BODY()
public:
	int32 Art = 0;
	TWeakObjectPtr<UTDTurmInfo> Info;
	UFUNCTION()
	void Geklickt();
};

UCLASS()
class FICSITTD_API UTDTurmInfo : public UUserWidget
{
	GENERATED_BODY()
public:
	void SetzeTurm(ATDTurretBase* Turm) { mTurm = Turm; }
	/** Zielwahl am Turm setzen (Knopf), Anzeige sofort nachziehen */
	void WaehleZiel(int32 Modus, const FString& Familie, bool bFamilie);
	void KaufeUpgrade(int32 Art);
	/** 0.14 (E3): Fernruf des Spielers, der das Fenster offen hat; haengt die Antwort des Servers an FernAntwort */
	class UTDFernruf* Fernruf();
	void FernAntwort(ETDAktion Aktion, const FString& Text, bool bOk);
	TWeakObjectPtr<class UTDFernruf> mFernruf;
	FDelegateHandle mFernHandle;
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
private:
	void Fuelle();
	/** Ueber das Ausgabe-Feld des Maschinenfensters legen; die Zielwahl ueber die beiden gesperrten Felder unten */
	void Platziere(const FGeometry& Eigene);
	void SetzeFeld(UWidget* Panel, const FGeometry& Eigene, const FGeometry& Bezug, const FVector2D& Von, const FVector2D& Bis);
	UBorder* NeuesZielPanel(UPanelWidget* Flaeche, const TCHAR* Titel, class UPanelWidget*& OutInhalt);
	void FuelleZielwahl();
	void FuelleUpgrades();

	TWeakObjectPtr<ATDTurretBase> mTurm;
	TWeakObjectPtr<UUserWidget> mFenster;
	UPROPERTY()
	TObjectPtr<UBorder> mPanel;
	UPROPERTY()
	TObjectPtr<UTextBlock> mKopf;
	UPROPERTY()
	TObjectPtr<UVerticalBox> mListe;
	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> mNamen;
	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> mWerte;
	UPROPERTY()
	TObjectPtr<UBorder> mModusPanel;
	/** 0.78.5: Seitenfeld links neben dem Maschinenfenster (Kopfleiste und Koerper wie ein Spielfenster) */
	UPROPERTY()
	TObjectPtr<UBorder> mSeite;
	/** 30.11. (Live-Test A4, Marius: "Fenster zum Auf- und Zuklappen, damit es passt; sie koennen sich ueberlagern, muss aber ordentlich
	 *  aussehen"): Kopfleiste der Turmsteuerung als Klappknopf (UTDUpgradeKnopf Art 30), Zeichen "–"/"+", Schatten beim Ueberlagern */
	UPROPERTY()
	TObjectPtr<UWidget> mSeiteKopf;
	UPROPERTY()
	TObjectPtr<UTextBlock> mSeiteZeichen;
	UPROPERTY()
	TObjectPtr<UTDUpgradeKnopf> mSeiteObjekt;
	UPROPERTY()
	TObjectPtr<UBorder> mSeiteSchatten;
	bool mSeiteOffen = true;
	bool mSeiteEng = false;
	bool mSeiteGeprueft = false;
	void SchalteSeite();
	void ZeigeSeite();
	UPROPERTY()
	TObjectPtr<UBorder> mFamilienPanel;
	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> mModusTexte;
	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> mFamilienTexte;
	UPROPERTY()
	TArray<TObjectPtr<UTDZielKnopf>> mZielKnoepfe;
	/** Auswahlpunkte der Zielwahl (gezeichnet: die Spielschrift hat keine Kreiszeichen, Test 0.56 zeigte "?") */
	UPROPERTY()
	TArray<TObjectPtr<UBorder>> mModusPunkte;
	UPROPERTY()
	TArray<TObjectPtr<UBorder>> mFamilienPunkte;
	/** Level-Zeile (0.63): Kaestchen je Level und Vorschau des naechsten Levels */
	UPROPERTY()
	TArray<TObjectPtr<UBorder>> mUpgradeStufen;
	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> mUpgradeWirkung;
	int32 mUpgradeStufenMax = 0;
	UPROPERTY()
	TObjectPtr<UWidget> mUpgradeReihe;
	UPROPERTY()
	TArray<TObjectPtr<UButton>> mUpgradeKnoepfe;
	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> mUpgradeTexte;
	UPROPERTY()
	TArray<TObjectPtr<UTDUpgradeKnopf>> mUpgradeObjekte;
	UPROPERTY()
	TObjectPtr<UTextBlock> mUpgradeHinweis;
	/** Turm-Spezialisierung (0.58): Hinweis und zwei Knoepfe (UTDUpgradeKnopf Art 10/11) */
	UPROPERTY()
	TObjectPtr<UTextBlock> mSpezHinweis;
	UPROPERTY()
	TObjectPtr<UWidget> mSpezReihe;
	UPROPERTY()
	TArray<TObjectPtr<UButton>> mSpezKnoepfe;
	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> mSpezTexte;
	/** 0.9.8 P4: Knopf Uebersteuern unter der Zielwahl (UTDUpgradeKnopf Art 20), sichtbar mit Techniker 3 oder Kommandant 5 */
	UPROPERTY()
	TObjectPtr<UButton> mUeberKnopf;
	UPROPERTY()
	TObjectPtr<UTextBlock> mUeberText;
	UPROPERTY()
	TObjectPtr<UTDUpgradeKnopf> mUeberObjekt;
	/** 06.12. (K7): Schalter Turmtakt unter Uebersteuern (UTDUpgradeKnopf Art 21), sichtbar auf Karten mit Turmtakt I */
	UPROPERTY()
	TObjectPtr<UButton> mTaktKnopf;
	UPROPERTY()
	TObjectPtr<UTextBlock> mTaktText;
	UPROPERTY()
	TObjectPtr<UTDUpgradeKnopf> mTaktObjekt;
	FString mUpgradeMeldung;
	float mUpgradeMeldungZeit = 0.f;
	float mTakt = 0.f;
	bool mGemeldet = false;
	/** 0.64.2 (Marius: Turmwerte lagen ueber der Rezeptauswahl): ist im Maschinenfenster der Reiter "Rezept auswaehlen" offen? */
	bool RezeptAuswahlOffen();
	float mVerdecktTakt = 0.f;
	bool mVerdeckt = false;
	FString mFensterKlassen;
};

/** T4: Lebensbalken der Bosse oben in der Mitte (Name, LP aller Bosse der Welle, lebend/gesamt), solange ein Boss lebt */
UCLASS()
class FICSITTD_API UTDBossBalken : public UUserWidget
{
	GENERATED_BODY()
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
private:
	UPROPERTY()
	TObjectPtr<UTextBlock> mName;
	UPROPERTY()
	TObjectPtr<UTextBlock> mWerte;
	/** 0.9.8 P3 Jaeger 4: Resistenzen des Bosses und Anteil des Spielers */
	UPROPERTY()
	TObjectPtr<UTextBlock> mJagd;
	UPROPERTY()
	TObjectPtr<class UProgressBar> mBalken;
	float mTakt = 0.f;
};

/** Seitenleiste rechts waehrend einer Welle: Fortschritt (besiegt / gesamt), lebend und noch kommend, je Gegnerart mit Bild */
UCLASS()
class FICSITTD_API UTDWellenLeiste : public UUserWidget
{
	GENERATED_BODY()
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
private:
	void Fuelle();
	UPROPERTY()
	TObjectPtr<UTextBlock> mKopf;
	UPROPERTY()
	TObjectPtr<UTextBlock> mZahlen;
	UPROPERTY()
	TObjectPtr<class UProgressBar> mBalken;
	UPROPERTY()
	TObjectPtr<UVerticalBox> mListe;
	/** Zeilen je Art: Text "lebend / noch" (Reihenfolge wie mArten) */
	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> mZeilen;
	TArray<FString> mArten;
	/** 0.11 (Marius 17.11.: Leiste lief bei grossen Wellen aus dem Bild): Index in FTDWellenStatus::Arten je Zeile */
	TArray<int32> mSichtbar;
	float mTakt = 0.f;
	/** 0.66 (Marius: welche Tuerme machen in der Welle welchen Schaden): Schaden je Turmart live */
	void FuelleSchaden();
	UPROPERTY()
	TObjectPtr<UVerticalBox> mSchadenListe;
	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> mSchadenTexte;
	UPROPERTY()
	TArray<TObjectPtr<class UProgressBar>> mSchadenBalken;
	TArray<FString> mSchadenArten;
};

/** Kleine Statuszeile unten rechts (Welle, Kern, Konto), solange ein Einsatz laeuft */
UCLASS()
class FICSITTD_API UTDHud : public UUserWidget
{
	GENERATED_BODY()
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
private:
	void Aktualisiere();
	UPROPERTY()
	TObjectPtr<UTextBlock> mText;
	/** 0.10.0: Rollenabzeichen (Symbol der staerksten Pionier-Rolle) links neben der Statuszeile */
	UPROPERTY()
	TObjectPtr<class UImage> mRolle;
	int32 mRolleZweig = -2;
	FTimerHandle mTimer;
};

/** 18.11. (Marius: im Menue "Neues Spiel" war die Auswahl ein schmaler Streifen, fuer Tester schwer zu finden): eigene Auswahl fuer
 *  "Spielmodus" und "Stufe" - jede Moeglichkeit als gut lesbare Zeile mit Namen und einem Satz Beschreibung, die gewaehlte orange.
 *  Wird als CustomValueSelectorWidget der beiden Sitzungseinstellungen gesetzt (UTDGameInstanceModule). */
UCLASS()
class FICSITTD_API UTDAuswahlKarten : public UFGOptionsValueController
{
	GENERATED_BODY()
public:
	void Waehle(int32 Wert);
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
private:
	void Fuelle();
	int32 AktuellerWert() const;
	UPROPERTY()
	TObjectPtr<class UHorizontalBox> mReihe;
	UPROPERTY()
	TArray<TObjectPtr<class UBorder>> mFelder;
	UPROPERTY()
	TArray<TObjectPtr<class UTextBlock>> mNamen;
	UPROPERTY()
	TArray<TObjectPtr<class UTDAuswahlKlick>> mKlicks;
	TArray<int32> mWerte;
	int32 mGezeigt = INDEX_NONE;
	float mTakt = 0.f;
};

/** Klick auf eine Zeile von UTDAuswahlKarten (UButton::OnClicked kennt keinen Parameter) */
UCLASS()
class FICSITTD_API UTDAuswahlKlick : public UObject
{
	GENERATED_BODY()
public:
	UPROPERTY()
	TObjectPtr<UTDAuswahlKarten> mAuswahl;
	int32 mWert = 0;
	UFUNCTION()
	void Klick() { if (mAuswahl) { mAuswahl->Waehle(mWert); } }
};

/** 18.11. (Marius: die Modus-Wahl im Menue "Neues Spiel" ist ein Mini-Fenster, fuer Tester kaum zu finden): eigenes Startfenster
 *  nach der Landung - vier Modus-Karten, darunter die Stufe, unten "Los geht's". Oeffnet UTDKernplatz::PruefeTDStart. */
UCLASS()
class FICSITTD_API UTDStartfenster : public UUserWidget
{
	GENERATED_BODY()
public:
	UPROPERTY()
	TObjectPtr<class UTDKernplatz> mKernplatz;
	void Waehle(int32 Art, int32 Wert);
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
private:
	void Zeige();
	int32 mModus = 1;
	int32 mStufe = 0;
	/** 05.12. (K5): gewaehlte Karte im Modus Karten (Id), leer = erste spielbare */
	FString mKarte;
	/** spielbare Karten in der Reihenfolge der Knoepfe */
	TArray<FString> mKartenIds;
	UPROPERTY()
	TArray<TObjectPtr<class UBorder>> mKartenFelder;
	UPROPERTY()
	TArray<TObjectPtr<class UTextBlock>> mKartenNamen;
	UPROPERTY()
	TObjectPtr<class UTextBlock> mKartenText;
	UPROPERTY()
	TObjectPtr<class UWidget> mKartenBereich;
	UPROPERTY()
	TArray<TObjectPtr<class UBorder>> mModusFelder;
	UPROPERTY()
	TArray<TObjectPtr<class UTextBlock>> mModusNamen;
	UPROPERTY()
	TArray<TObjectPtr<class UBorder>> mStufenFelder;
	UPROPERTY()
	TArray<TObjectPtr<class UTextBlock>> mStufenNamen;
	UPROPERTY()
	TObjectPtr<class UTextBlock> mStufenText;
	UPROPERTY()
	TObjectPtr<class UWidget> mStufenBereich;
	UPROPERTY()
	TArray<TObjectPtr<class UTDStartKlick>> mKlicks;
};

/**
 * 21.11. (Marius, C11): eigenes Fenster nach der Bosswelle - Kurzbericht der Phase und drei Bonus-Karten. Vorher gab es nur drei
 * unauffaellige Knoepfe im Kern-Menue. "Spaeter waehlen" schliesst; die Wahl bleibt offen (Kern-Menue).
 */
UCLASS()
class FICSITTD_API UTDBonusFenster : public UUserWidget
{
	GENERATED_BODY()
public:
	/** Welle der Bosswelle (fuer Kopfzeile und Bericht) */
	int32 mWelle = 0;
	bool mEndlos = false;
	void Waehle(int32 Nr);
	/** Fenster fuer den ersten Spieler oeffnen (Einsatz.Bonus.Fenster = 1) */
	static void Zeige(UObject* Kontext, int32 Welle, bool bEndlos);
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	/** 0.14 (E5, "wer zuerst klickt"): hat ein anderer Spieler gewaehlt, schliesst das Fenster von selbst */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	float mOffenSeit = 0.f;
private:
	UPROPERTY()
	TArray<TObjectPtr<class UTDBonusKlick>> mKlicks;
};

/** Klick im Bonusfenster: Nr 0..2 = Bonus, -1 = spaeter */
UCLASS()
class FICSITTD_API UTDBonusKlick : public UObject
{
	GENERATED_BODY()
public:
	UPROPERTY()
	TObjectPtr<UTDBonusFenster> mFenster;
	int32 mNr = 0;
	UFUNCTION()
	void Klick() { if (mFenster) { mFenster->Waehle(mNr); } }
};

/** Klick im Startfenster: Art 0 = Modus, 1 = Stufe, 2 = Los, 3 = Karte (Wert = Index in mKartenIds) */
UCLASS()
class FICSITTD_API UTDStartKlick : public UObject
{
	GENERATED_BODY()
public:
	UPROPERTY()
	TObjectPtr<UTDStartfenster> mFenster;
	int32 mArt = 0;
	int32 mWert = 0;
	UFUNCTION()
	void Klick() { if (mFenster) { mFenster->Waehle(mArt, mWert); } }
};

/** 18.11. (Marius: nach der Landung und nach der Modus-Wahl passiert lange sichtbar nichts): Fortschritt der Vorbereitung oben
 *  in der Mitte - vier Schritte mit Sekunden, der laufende orange, erledigte gruen, am Ende "Bereit!". Steuert UTDKernplatz::Fortschritt. */
UCLASS()
class FICSITTD_API UTDVorbereitung : public UUserWidget
{
	GENERATED_BODY()
public:
	void SetzeSchritt(int32 Schritt);
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
private:
	void Zeige();
	UPROPERTY()
	TArray<TObjectPtr<class UTextBlock>> mZeilen;
	UPROPERTY()
	TObjectPtr<class UTextBlock> mTitel;
	int32 mSchritt = 0;
	float mSekunden = 0.f;
	float mGesamt = 0.f;
	float mTakt = 0.f;
};

/** 0.14 (E6): ein beendeter Lauf, wie ihn der Server an alle Rechner meldet, dazu die Antwort des Profils dieses Rechners */
struct FICSITTD_API FTDLaufEndeDaten
{
	/** "Einsatz" oder "Endlos" */
	FString Modus;
	FString Platz;
	int32 Stufe = 0;
	int32 Spieler = 1;
	/** geschaffte Wellen */
	int32 Welle = 0;
	int32 WellenGesamt = 0;
	/** Kern-Rest bei Sieg */
	int32 KernProzent = 0;
	bool bSieg = false;
	bool bGewertet = false;
	bool bNeuerBestwert = false;
	/** beste Welle an diesem Kernplatz vor diesem Lauf (0 = keine) */
	int32 WelleVorher = 0;
	bool bSiegVorher = false;
	int32 SiegKernVorher = 0;
	/** hoechste freie Stufe vor und nach dem Lauf (1 Normal, 2 Hart, 3 Albtraum) */
	int32 FreiVorher = 1;
	int32 FreiJetzt = 1;
	/** 08.12. (K9, O5): nur Karten - Hoechststand gleichzeitig belegter Turmplaetze (-1 = nicht gemessen), Herausforderung in
	 *  diesem Lauf erfuellt (nur mit Sieg) und schon vorher an diesem Eintrag erfuellt */
	int32 PlaetzeMax = -1;
	bool bHerausforderung = false;
	bool bHerausforderungVorher = false;
	/** 27.11. (Marius: Abschlussfenster nach jeder Bohrung): Modus "Bohrung" - Platz ist dann der Rohstoff (Klassenpfad), Stufe 0 Leicht
	 *  bis 2 Schwer, bSieg = geschafft, bNeuerBestwert = zum ersten Mal im Profil dieses Rechners. Lohn dieser Bohrung: */
	int32 Erz = 0;
	int32 Festplatten = 0;
	int32 Talentpunkte = 0;
	int32 XP = 0;
};

/**
 * 0.14 (E6, Marius 25.11.: "eigenes Abschlussfenster, fuer beide"): Fenster nach Sieg und Niederlage, nach dem Muster des
 * Bonusfensters. Zeigt Kernplatz, Stufe, Wellen, Kern, Bestwert, Medaillen und eine neu freigeschaltete Stufe. Jeder Rechner
 * zeigt sein eigenes (ATDZustand::Multi_LaufEnde). Balance Einsatz.Abschluss.Fenster: 0 nie, 1 im Spiel (nicht im Selbsttest),
 * 2 auch im Selbsttest.
 */
UCLASS()
class FICSITTD_API UTDAbschlussFenster : public UUserWidget
{
	GENERATED_BODY()
public:
	static void Zeige(UObject* Kontext, const FTDLaufEndeDaten& Daten);
	/** Medaillen dieses Laufs, die es vorher an diesem Kernplatz nicht gab (Anzeigenamen in der Spielsprache) */
	static TArray<FString> NeueMedaillen(const FTDLaufEndeDaten& Daten);
	/** alle offenen Abschlussfenster dieser Welt schliessen (Selbsttest "schliesse"); gibt die Zahl zurueck */
	static int32 SchliesseAlle(const UObject* Kontext);
	UFUNCTION()
	void Schliesse();
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
private:
	FTDLaufEndeDaten mDaten;
};
