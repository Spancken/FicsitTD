// 0.14 (Fahrplan E7, Marius 25.11. und 30.11.2026): Dienstakte - Katalog, Dienstgrade, Regeln, Meldeweg, Einblendung.
// Konzept: Satisfactory/Notizen/Konzept-Dienstakte-E7-2026-11-30.md. Kein Spielwert, nur Anzeige; nicht rueckwirkend.
#include "TDDienstakte.h"
#include "TDKarten.h"
#include "FicsitTDModule.h"
#include "TDSprache.h"
#include "TDBalance.h"
#include "TDProfil.h"
#include "TDZustand.h"
#include "TDChat.h"
#include "TDNetz.h"
#include "TDDefenseCore.h"
#include "TDWellenStatistik.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "TimerManager.h"

FString FTDAktenEintrag::Name() const
{
	return TDSprache::Englisch() ? NameEn : NameDe;
}

FString FTDAktenEintrag::Bedingung() const
{
	return TDSprache::Englisch() ? BedingungEn : BedingungDe;
}

namespace
{
	/** die fuenf Turmlinien der Meisterschaft: Turmname (wie in der Wellenstatistik), Titel DE/EN, Herkunft DE/EN */
	struct FTDLinie
	{
		const TCHAR* Turm;
		const TCHAR* TitelDe;
		const TCHAR* TitelEn;
		const TCHAR* AusDe;
		const TCHAR* AusEn;
	};
	const FTDLinie TDLinien[] = {
		{ TEXT("Bolzenturm"), TEXT("Bolzenmeister"), TEXT("Bolt Master"), TEXT("aus Bolzentürmen"), TEXT("from Bolt Turrets") },
		{ TEXT("Gewehrturm"), TEXT("Gewehrmeister"), TEXT("Rifle Master"), TEXT("aus Gewehrtürmen"), TEXT("from Rifle Turrets") },
		{ TEXT("Nobelisk-Werfer"), TEXT("Nobeliskmeister"), TEXT("Nobelisk Master"), TEXT("aus Nobelisk-Werfern"), TEXT("from Nobelisk Launchers") },
		{ TEXT("Teslaspule"), TEXT("Teslameister"), TEXT("Tesla Master"), TEXT("aus Teslaspulen"), TEXT("from Tesla Coils") },
		{ TEXT("Flammenwerfer"), TEXT("Flammenmeister"), TEXT("Flame Master"), TEXT("aus Flammenwerfern"), TEXT("from Flamethrowers") },
	};
	const TCHAR* const TDStufenZeichen[] = { TEXT("I"), TEXT("II"), TEXT("III") };

	struct FTDGrad
	{
		int32 Ab;
		const TCHAR* De;
		const TCHAR* En;
	};
	const FTDGrad TDGrade[] = {
		{ 0, TEXT("Anwärter"), TEXT("Recruit") },
		{ 3, TEXT("Pionier"), TEXT("Pioneer") },
		{ 8, TEXT("Vorarbeiter"), TEXT("Foreman") },
		{ 15, TEXT("Schichtleiter"), TEXT("Shift Supervisor") },
		{ 25, TEXT("Werksleiter"), TEXT("Plant Manager") },
		{ 38, TEXT("Abteilungsleiter"), TEXT("Division Head") },
		{ 50, TEXT("FICSIT-Direktor"), TEXT("FICSIT Director") },
	};

	int32 TDMeisterWelle(int32 Stufe)
	{
		static const int32 Standard[] = { 20, 35, 50 };
		return TDBalance::Ganz(FString::Printf(TEXT("Dienstakte.Meister.Welle%d"), Stufe + 1), Standard[FMath::Clamp(Stufe, 0, 2)]);
	}

	/** Schaden je Turmart ueber alle Wellen der Statistik bis einschliesslich Welle */
	TMap<FString, float> TDSchadenJeArt(const TArray<FTDWellenStat>& Statistik, int32 BisWelle, float& OutSumme)
	{
		TMap<FString, float> Je;
		OutSumme = 0.f;
		for (const FTDWellenStat& W : Statistik)
		{
			if (W.Welle > BisWelle)
			{
				continue;
			}
			for (const FTDTurmStat& T : W.Tuerme)
			{
				Je.FindOrAdd(T.Art) += FMath::Max(0.f, T.Schaden);
				OutSumme += FMath::Max(0.f, T.Schaden);
			}
		}
		return Je;
	}

	/** Biom eines Kernplatzes: Praefix vor dem Bindestrich ("Gras-S8" -> "Gras") */
	FString TDBiom(const FString& Platz)
	{
		FString Links, Rechts;
		return Platz.Split(TEXT("-"), &Links, &Rechts) ? Links : Platz;
	}

	/** 08.12. (K9): Marke "Kartensieg auf dieser Karte" (danach Platz "Karte:<Id>") - kein Katalog-Eintrag */
	const TCHAR* TDAkteKartePrefixText() { return TEXT("KartenSieg:"); }

	/** Warteschlange der Karten dieses Rechners */
	TArray<TTuple<FString, int32, bool>> GTDKartenWarten;
	TWeakObjectPtr<UTDAktenKarte> GTDKarteJetzt;
	/** ADA-Begruessung einmal je geladener Welt */
	TWeakObjectPtr<const UWorld> GTDBegruesstIn;
}

const TArray<FTDAktenEintrag>& TDDienstakte::Katalog()
{
	static TArray<FTDAktenEintrag> Liste;
	if (Liste.Num() > 0)
	{
		return Liste;
	}
	auto Neu = [](const TCHAR* Key, const TCHAR* Gruppe, int32 Punkte, const FString& NameDe, const FString& NameEn, const FString& BedDe, const FString& BedEn)
	{
		FTDAktenEintrag E;
		E.Schluessel = Key;
		E.Gruppe = Gruppe;
		E.Punkte = Punkte;
		E.NameDe = NameDe;
		E.NameEn = NameEn;
		E.BedingungDe = BedDe;
		E.BedingungEn = BedEn;
		return E;
	};
	// Fortschritt
	Liste.Add(Neu(TEXT("Fortschritt.ErsteWelle"), TEXT("Fortschritt"), 1, TEXT("Erste Abwehr"), TEXT("First Defense"),
		TEXT("Im Einsatz die erste Welle abwehren."), TEXT("Hold off the first wave of an Operation.")));
	Liste.Add(Neu(TEXT("Fortschritt.ErsterBoss"), TEXT("Fortschritt"), 1, TEXT("Erster Boss"), TEXT("First Boss"),
		TEXT("Eine Bosswelle (Welle 10) abwehren."), TEXT("Clear a boss wave (wave 10).")));
	Liste.Add(Neu(TEXT("Fortschritt.Sieg"), TEXT("Fortschritt"), 3, TEXT("Einsatz erfüllt"), TEXT("Operation Complete"),
		TEXT("Einen Einsatz gewinnen."), TEXT("Win an Operation.")));
	Liste.Add(Neu(TEXT("Fortschritt.SiegHart"), TEXT("Fortschritt"), 4, TEXT("Härtetest"), TEXT("Hardened"),
		TEXT("Einen Einsatz auf Hart oder Albtraum gewinnen."), TEXT("Win an Operation on Hard or Nightmare.")));
	Liste.Add(Neu(TEXT("Fortschritt.SiegAlbtraum"), TEXT("Fortschritt"), 5, TEXT("Albtraum überstanden"), TEXT("Nightmare Survived"),
		TEXT("Einen Einsatz auf Albtraum gewinnen."), TEXT("Win an Operation on Nightmare.")));
	Liste.Add(Neu(TEXT("Fortschritt.Endlos50"), TEXT("Fortschritt"), 3, TEXT("Fünfzig ohne Ende"), TEXT("Fifty and Counting"),
		TEXT("Im Endlos-Modus Welle 50 abwehren."), TEXT("Clear wave 50 in Endless mode.")));
	// Meisterschaft je Turmlinie, drei Stufen
	const int32 Prozent = FMath::RoundToInt(100.f * TDBalance::Wert(TEXT("Dienstakte.Meister.Anteil"), 0.6f));
	for (const FTDLinie& L : TDLinien)
	{
		for (int32 Stufe = 0; Stufe < 3; ++Stufe)
		{
			const int32 Welle = TDMeisterWelle(Stufe);
			Liste.Add(Neu(*FString::Printf(TEXT("Meister.%s.%d"), L.Turm, Stufe + 1), TEXT("Meisterschaft"), Stufe + 1,
				FString::Printf(TEXT("%s %s"), L.TitelDe, TDStufenZeichen[Stufe]), FString::Printf(TEXT("%s %s"), L.TitelEn, TDStufenZeichen[Stufe]),
				FString::Printf(TEXT("Welle %d abwehren, mindestens %d %% des Schadens im Lauf %s."), Welle, Prozent, L.AusDe),
				FString::Printf(TEXT("Clear wave %d with at least %d %% of the run's damage %s."), Welle, Prozent, L.AusEn)));
		}
	}
	// Vielfalt, Herausforderung, Sammeln
	const int32 Linien = TDBalance::Ganz(TEXT("Dienstakte.Vielfalt.Linien"), 4);
	const int32 VielProzent = FMath::RoundToInt(100.f * TDBalance::Wert(TEXT("Dienstakte.Vielfalt.Anteil"), 0.15f));
	Liste.Add(Neu(TEXT("Vielfalt.Linien"), TEXT("Vielfalt"), 3, TEXT("Breit aufgestellt"), TEXT("Well Rounded"),
		FString::Printf(TEXT("Einen Einsatz gewinnen, mit mindestens %d Turmlinien zu je %d %% des Schadens."), Linien, VielProzent),
		FString::Printf(TEXT("Win an Operation with at least %d turret lines dealing %d %% of the damage each."), Linien, VielProzent)));
	Liste.Add(Neu(TEXT("Herausforderung.BossOhneSchaden"), TEXT("Herausforderung"), 2, TEXT("Unberührt"), TEXT("Untouched"),
		TEXT("Eine Bosswelle abwehren, ohne dass der Kern Schaden nimmt."), TEXT("Clear a boss wave without the Core taking damage.")));
	Liste.Add(Neu(TEXT("Sammeln.AlleBiome"), TEXT("Sammeln"), 3, TEXT("Weltreisender"), TEXT("World Traveller"),
		TEXT("In allen vier Biomen je einen Einsatz gewinnen (Grasland, Felsenwüste, Nordwald, Dünen)."),
		TEXT("Win an Operation in all four biomes (Grass Fields, Rocky Desert, Northern Forest, Dune Desert).")));
	// 08.12. (Fahrplan 0.15 K9, Marius per Auswahldialog): eigene Gruppe "Karten" mit drei Eintraegen. Welleneintraege (Erste Abwehr,
	// Erster Boss, Meisterschaft, Boss ohne Schaden) zaehlen auch auf Karten, die Sieg-Eintraege oben bleiben Einsaetzen vorbehalten.
	{
		TArray<FString> NamenDe, NamenEn;
		for (const FTDKartenDaten* K : TDKarten::Startkarten())
		{
			NamenDe.Add(K->NameDe);
			NamenEn.Add(K->NameEn);
		}
		Liste.Add(Neu(TEXT("Karten.ErsterSieg"), TEXT("Karten"), 3, TEXT("Karte gehalten"), TEXT("Map Held"),
			TEXT("Eine Karte gewinnen."), TEXT("Win a map.")));
		Liste.Add(Neu(TEXT("Karten.AlleKarten"), TEXT("Karten"), 3, TEXT("Kartograf"), TEXT("Cartographer"),
			FString::Printf(TEXT("Alle %d Karten gewinnen (%s)."), NamenDe.Num(), *FString::Join(NamenDe, TEXT(", "))),
			FString::Printf(TEXT("Win all %d maps (%s)."), NamenEn.Num(), *FString::Join(NamenEn, TEXT(", ")))));
		Liste.Add(Neu(TEXT("Karten.Herausforderung"), TEXT("Karten"), 2, TEXT("Sparsam gebaut"), TEXT("Lean Build"),
			TEXT("Eine Kartenherausforderung erfüllen: eine Karte gewinnen und dabei nie mehr Turmplätze belegen, als die Karte vorgibt."),
			TEXT("Complete a map challenge: win a map without ever using more turret slots than the map allows.")));
	}
	return Liste;
}

const FTDAktenEintrag* TDDienstakte::Finde(const FString& Schluessel)
{
	return Katalog().FindByPredicate([&Schluessel](const FTDAktenEintrag& E) { return E.Schluessel == Schluessel; });
}

int32 TDDienstakte::Punkte(const TArray<FString>& Erreicht)
{
	int32 Summe = 0;
	for (const FString& K : Erreicht)
	{
		if (const FTDAktenEintrag* E = Finde(K))
		{
			Summe += E->Punkte;
		}
	}
	return Summe;
}

int32 TDDienstakte::GradZahl()
{
	return UE_ARRAY_COUNT(TDGrade);
}

int32 TDDienstakte::Grad(int32 Punkte)
{
	int32 Index = 0;
	for (int32 i = 0; i < GradZahl(); ++i)
	{
		if (Punkte >= TDGrade[i].Ab)
		{
			Index = i;
		}
	}
	return Index;
}

FString TDDienstakte::GradName(int32 Index)
{
	const FTDGrad& G = TDGrade[FMath::Clamp(Index, 0, GradZahl() - 1)];
	return TDSprache::Englisch() ? G.En : G.De;
}

int32 TDDienstakte::GradAb(int32 Index)
{
	return TDGrade[FMath::Clamp(Index, 0, GradZahl() - 1)].Ab;
}

FString TDDienstakte::GruppenName(const FString& Gruppe)
{
	if (Gruppe == TEXT("Fortschritt")) return TDT(TEXT("Fortschritt"), TEXT("Progress"));
	if (Gruppe == TEXT("Meisterschaft")) return TDT(TEXT("Meisterschaft je Turmlinie"), TEXT("Mastery per turret line"));
	if (Gruppe == TEXT("Vielfalt")) return TDT(TEXT("Vielfalt"), TEXT("Variety"));
	if (Gruppe == TEXT("Herausforderung")) return TDT(TEXT("Herausforderung"), TEXT("Challenge"));
	if (Gruppe == TEXT("Sammeln")) return TDT(TEXT("Sammeln"), TEXT("Collection"));
	if (Gruppe == TEXT("Karten")) return TDT(TEXT("Karten"), TEXT("Maps"));
	return Gruppe;
}

const TArray<FString>& TDDienstakte::Biome()
{
	static const TArray<FString> Liste = { TEXT("Gras"), TEXT("Fels"), TEXT("Wald"), TEXT("Duene") };
	return Liste;
}

TArray<FString> TDDienstakte::PruefeWelle(const TArray<FTDWellenStat>& Statistik, int32 Welle, bool bEndlos, bool bNurDieseWelle)
{
	TArray<FString> Aus;
	if (Welle <= 0)
	{
		return Aus;
	}
	if (!bEndlos && Welle >= 1)
	{
		Aus.Add(TEXT("Fortschritt.ErsteWelle"));
	}
	// 30.11. (F5): ein Lauf aus einem alten Stand bekommt "Erster Boss" nur fuer eine jetzt geschlagene Bosswelle, "Endlos 50" nur bei Welle 50
	if (bNurDieseWelle ? Welle % 10 == 0 : Welle >= 10)
	{
		Aus.Add(TEXT("Fortschritt.ErsterBoss"));
	}
	if (bEndlos && (bNurDieseWelle ? Welle == 50 : Welle >= 50))
	{
		Aus.Add(TEXT("Fortschritt.Endlos50"));
	}
	// Meisterschaft: Anteil der Linie am Schaden des Laufs bis zu dieser Welle (nicht fuer Laeufe aus alten Staenden)
	float Summe = 0.f;
	const TMap<FString, float> Je = TDSchadenJeArt(Statistik, Welle, Summe);
	const float Anteil = TDBalance::Wert(TEXT("Dienstakte.Meister.Anteil"), 0.6f);
	if (Summe > 0.f && !bNurDieseWelle)
	{
		for (const FTDLinie& L : TDLinien)
		{
			const float Teil = Je.FindRef(L.Turm) / Summe;
			for (int32 Stufe = 0; Stufe < 3; ++Stufe)
			{
				if (Welle >= TDMeisterWelle(Stufe) && Teil >= Anteil)
				{
					Aus.Add(FString::Printf(TEXT("Meister.%s.%d"), L.Turm, Stufe + 1));
				}
			}
		}
	}
	// Herausforderung: diese Bosswelle ohne Kernschaden
	if (Welle % 10 == 0)
	{
		const FTDWellenStat* Diese = Statistik.FindByPredicate([Welle](const FTDWellenStat& W) { return W.Welle == Welle; });
		if (Diese && Diese->KernEnde >= Diese->KernStart - 0.01f && Diese->KernStart > 0.f)
		{
			Aus.Add(TEXT("Herausforderung.BossOhneSchaden"));
		}
	}
	return Aus;
}

TArray<FString> TDDienstakte::PruefeKartenLauf(const FString& Platz, bool bSieg, int32 PlaetzeMax)
{
	TArray<FString> Aus;
	const FTDKartenDaten* Karte = TDKarten::AusPlatz(Platz);
	if (!bSieg || !Karte)
	{
		return Aus;
	}
	Aus.Add(TEXT("Karten.ErsterSieg"));
	if (TDKarten::HerausforderungErfuellt(*Karte, PlaetzeMax))
	{
		Aus.Add(TEXT("Karten.Herausforderung"));
	}
	Aus.Add(FString(TDAkteKartePrefixText()) + Platz);
	return Aus;
}

TArray<FString> TDDienstakte::PruefeLauf(const TArray<FTDWellenStat>& Statistik, const FString& Modus, int32 Stufe, bool bSieg, const TSet<FString>& SiegeJeBiom, bool bNurSieg)
{
	TArray<FString> Aus;
	if (Modus != TEXT("Einsatz") || !bSieg)
	{
		return Aus;
	}
	Aus.Add(TEXT("Fortschritt.Sieg"));
	if (Stufe >= 2)
	{
		Aus.Add(TEXT("Fortschritt.SiegHart"));
	}
	if (Stufe >= 3)
	{
		Aus.Add(TEXT("Fortschritt.SiegAlbtraum"));
	}
	float Summe = 0.f;
	const TMap<FString, float> Je = TDSchadenJeArt(Statistik, MAX_int32, Summe);
	const float Mindest = TDBalance::Wert(TEXT("Dienstakte.Vielfalt.Anteil"), 0.15f);
	int32 Linien = 0;
	for (const FTDLinie& L : TDLinien)
	{
		Linien += Summe > 0.f && Je.FindRef(L.Turm) / Summe >= Mindest ? 1 : 0;
	}
	if (!bNurSieg && Linien >= TDBalance::Ganz(TEXT("Dienstakte.Vielfalt.Linien"), 4))
	{
		Aus.Add(TEXT("Vielfalt.Linien"));
	}
	bool bAlle = true;
	for (const FString& Biom : Biome())
	{
		bAlle &= SiegeJeBiom.Contains(Biom);
	}
	if (bAlle)
	{
		Aus.Add(TEXT("Sammeln.AlleBiome"));
	}
	return Aus;
}

/** 30.11. (F4): Marke "Einsatz-Sieg in diesem Biom" - kein Katalog-Eintrag, wertet jeder Rechner in Empfange aus */
static const TCHAR* const TDAkteBiomPrefix = TEXT("Biom:");
/** 08.12. (K9): "alle Karten" prueft jeder Rechner gegen sein eigenes Profil */
static const TCHAR* const TDAkteKartePrefix = TDAkteKartePrefixText();

/** Server: neue Schluessel an alle Rechner (auch an sich selbst - der Host schreibt sein Profil im selben Aufruf) */
static void TDAkteSende(const UObject* Kontext, const TArray<FString>& Kandidaten, const TCHAR* Anlass)
{
	if (Kandidaten.Num() == 0)
	{
		return;
	}
	// nur Schluessel, die der Host noch nicht hat, ueber das Netz schicken; Mitspieler pruefen selbst gegen ihr Profil
	// (ohne diesen Filter ginge jede Welle "Erste Abwehr" erneut an alle - harmlos, aber laut im Log)
	UTDProfil* Profil = UTDProfil::Get(Kontext);
	const TArray<FString> Hat = Profil ? Profil->Akte() : TArray<FString>();
	const int32 Spieler = FMath::Max(1, TDNetz::SpielerZahl(Kontext));
	TArray<FString> Senden;
	for (const FString& K : Kandidaten)
	{
		if (!Hat.Contains(K) || Spieler > 1)
		{
			Senden.AddUnique(K);
		}
	}
	if (Senden.Num() == 0)
	{
		return;
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Dienstakte: %s ergibt %s"), Anlass, *FString::Join(Senden, TEXT(", ")));
	if (ATDZustand* Zustand = ATDZustand::Get(Kontext))
	{
		Zustand->Multi_Dienstakte(Senden, Spieler);
	}
	else
	{
		UE_LOG(LogFicsitTD, Warning, TEXT("Dienstakte: kein Zustandstraeger - nur dieser Rechner bekommt die Eintraege"));
		TDDienstakte::Empfange(Kontext, Senden, Spieler);
	}
}

void TDDienstakte::NachWelle(const UObject* Kontext, const ATDDefenseCore* Kern, int32 Welle, bool bEndlos, bool bGewertet)
{
	if (!Kern || !bGewertet)
	{
		return;
	}
	const bool bAlterLauf = Kern->mAkteLauf == 0;
	TDAkteSende(Kontext, PruefeWelle(Kern->mStatistik, Welle, bEndlos, bAlterLauf),
		*FString::Printf(TEXT("Welle %d (%s%s)"), Welle, bEndlos ? TEXT("Endlos") : TEXT("Einsatz"), bAlterLauf ? TEXT(", Lauf aus altem Stand: nur diese Welle") : TEXT("")));
}

void TDDienstakte::NachLauf(const UObject* Kontext, const ATDDefenseCore* Kern, const FString& Modus, int32 Stufe, bool bSieg, bool bGewertet)
{
	if (!Kern || !bGewertet || !bSieg)
	{
		return;
	}
	// 30.11. (Gegencheck 0.14 F4): "Weltreisender" kam aus dem Profil des Hosts. Jetzt schickt der Server nur das Biom dieses Siegs
	// ("Biom:<Name>"), und jeder Rechner prueft in Empfange gegen sein eigenes Profil.
	TArray<FString> Senden = PruefeLauf(Kern->mStatistik, Modus, Stufe, bSieg, TSet<FString>(), Kern->mAkteLauf == 0);
	if (Modus == TEXT("Einsatz"))
	{
		Senden.Add(TDAkteBiomPrefix + TDBiom(Kern->mLaufPlatz));
	}
	// 08.12. (K9): Kartensieg - erste Karte, Herausforderung, Marke fuer "alle Karten"
	if (Modus == TEXT("Karten"))
	{
		Senden.Append(PruefeKartenLauf(Kern->mLaufPlatz, bSieg, Kern->mKartePlaetzeMax));
	}
	TDAkteSende(Kontext, Senden, *FString::Printf(TEXT("Laufende %s Stufe %d"), *Modus, Stufe));
}

TArray<FString> TDDienstakte::Empfange(const UObject* Kontext, const TArray<FString>& Schluessel, int32 Spieler)
{
	TArray<FString> Neu;
	UTDProfil* Profil = UTDProfil::Get(Kontext);
	if (!Profil)
	{
		return Neu;
	}
	const int32 PunkteVorher = Punkte(Profil->Akte());
	// 30.11. (F4): "Biom:<Name>" = Einsatz-Sieg in diesem Biom; "alle Biome" prueft jeder Rechner gegen sein eigenes Profil
	TArray<FString> Liste;
	for (const FString& K : Schluessel)
	{
		// 08.12. (K9): "KartenSieg:Karte:<Id>" - alle Startkarten gewonnen (eigenes Profil, der Lauf steht dort schon)
		if (K.StartsWith(TDAkteKartePrefix))
		{
			TSet<FString> Gewonnen = { K.Mid(FCString::Strlen(TDAkteKartePrefix)) };
			for (const FTDProfilEintrag& E : Profil->Eintraege())
			{
				if (E.Modus == TEXT("Karten") && E.bSieg)
				{
					Gewonnen.Add(E.Platz);
				}
			}
			int32 Treffer = 0;
			const TArray<const FTDKartenDaten*> Karten = TDKarten::Startkarten();
			for (const FTDKartenDaten* Karte : Karten)
			{
				Treffer += Gewonnen.Contains(FString(TEXT("Karte:")) + Karte->Id) ? 1 : 0;
			}
			UE_LOG(LogFicsitTD, Log, TEXT("Dienstakte: Kartensiege auf %d von %d Karten (eigenes Profil)"), Treffer, Karten.Num());
			if (Karten.Num() > 0 && Treffer == Karten.Num())
			{
				Liste.AddUnique(TEXT("Karten.AlleKarten"));
			}
			continue;
		}
		if (!K.StartsWith(TDAkteBiomPrefix))
		{
			Liste.Add(K);
			continue;
		}
		TSet<FString> Eigene = { K.Mid(FCString::Strlen(TDAkteBiomPrefix)) };
		for (const FTDProfilEintrag& E : Profil->Eintraege())
		{
			if (E.Modus == TEXT("Einsatz") && E.bSieg)
			{
				Eigene.Add(TDBiom(E.Platz));
			}
		}
		bool bAlle = true;
		for (const FString& Biom : Biome())
		{
			bAlle &= Eigene.Contains(Biom);
		}
		UE_LOG(LogFicsitTD, Log, TEXT("Dienstakte: Einsatz-Siege in %d von %d Biomen (eigenes Profil)"), Eigene.Num(), Biome().Num());
		if (bAlle)
		{
			Liste.AddUnique(TEXT("Sammeln.AlleBiome"));
		}
	}
	for (const FString& K : Liste)
	{
		if (!Finde(K))
		{
			UE_LOG(LogFicsitTD, Warning, TEXT("Dienstakte: unbekannter Eintrag %s - nicht gespeichert"), *K);
			continue;
		}
		FTDProfilEreignis E;
		E.Art = TEXT("Dienstakte");
		E.Schluessel = K;
		E.Spieler = Spieler;
		if (Profil->Melde(E).bNeuerBestwert)
		{
			Neu.Add(K);
		}
	}
	if (Neu.Num() == 0)
	{
		return Neu;
	}
	const int32 PunkteJetzt = Punkte(Profil->Akte());
	const bool bAufstieg = Grad(PunkteJetzt) > Grad(PunkteVorher);
	for (int32 i = 0; i < Neu.Num(); ++i)
	{
		const FTDAktenEintrag* E = Finde(Neu[i]);
		TDChat::Lokal(Kontext, TDF(TEXT("Dienstakte: %s – %s (+%d)"), TEXT("Service record: %s – %s (+%d)"), *E->Name(), *E->Bedingung(), E->Punkte),
			TDT(TEXT("FICSIT"), TEXT("FICSIT")), FLinearColor(FColor(250, 149, 73)));
		UTDAktenKarte::Zeige(Kontext, Neu[i], PunkteJetzt, bAufstieg && i == Neu.Num() - 1);
	}
	if (bAufstieg)
	{
		TDChat::Lokal(Kontext, TDF(TEXT("Neuer Dienstgrad: %s (%d Punkte)."), TEXT("New rank: %s (%d points)."), *GradName(Grad(PunkteJetzt)), PunkteJetzt),
			TDT(TEXT("FICSIT"), TEXT("FICSIT")), FLinearColor(FColor(250, 149, 73)));
	}
	// Logs bleiben deutsch (TDSprache.h): Dienstgrad aus der Tabelle, nicht in der Spielsprache
	UE_LOG(LogFicsitTD, Log, TEXT("Dienstakte: %d neu (%s), %d Punkte, Dienstgrad %s%s"), Neu.Num(), *FString::Join(Neu, TEXT(", ")), PunkteJetzt,
		TDGrade[Grad(PunkteJetzt)].De, bAufstieg ? TEXT(" (Aufstieg)") : TEXT(""));
	return Neu;
}

void TDDienstakte::Begruesse(const UObject* Kontext)
{
	const UWorld* World = Kontext ? Kontext->GetWorld() : nullptr;
	UTDProfil* Profil = UTDProfil::Get(Kontext);
	if (!World || !Profil || GTDBegruesstIn.Get() == World)
	{
		return;
	}
	GTDBegruesstIn = World;
	const int32 P = Punkte(Profil->Akte());
	const FString Grad = GradName(TDDienstakte::Grad(P));
	TDChat::Lokal(Kontext, P == 1
		? TDF(TEXT("Willkommen zurück, %s. Ihre Dienstakte: %d Punkt (Kern-Menü, Laufbahn)."), TEXT("Welcome back, %s. Your service record: %d point (Core Menu, Career)."), *Grad, P)
		: P > 0
		? TDF(TEXT("Willkommen zurück, %s. Ihre Dienstakte: %d Punkte (Kern-Menü, Laufbahn)."), TEXT("Welcome back, %s. Your service record: %d points (Core Menu, Career)."), *Grad, P)
		: TDF(TEXT("Willkommen, %s. Ihre Dienstakte ist noch leer (Kern-Menü, Laufbahn)."), TEXT("Welcome, %s. Your service record is still empty (Core Menu, Career)."), *Grad),
		TEXT("ADA"), FLinearColor(FColor(250, 149, 73)));
	UE_LOG(LogFicsitTD, Log, TEXT("Dienstakte: ADA begruesst mit %s (%d Punkte)"), TDGrade[TDDienstakte::Grad(P)].De, P);
}

// ---------------------------------------------------------------------------------------------------------------
// Einblendung

void UTDAktenKarte::Zeige(const UObject* Kontext, const FString& Schluessel, int32 PunkteJetzt, bool bAufstieg)
{
	UWorld* World = Kontext ? Kontext->GetWorld() : nullptr;
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC || !PC->IsLocalController() || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	GTDKartenWarten.Add(MakeTuple(Schluessel, PunkteJetzt, bAufstieg));
	if (GTDKarteJetzt.IsValid() && GTDKarteJetzt->IsInViewport())
	{
		return;   // die laufende Karte holt die naechste, wenn sie geht
	}
	UTDAktenKarte* Karte = CreateWidget<UTDAktenKarte>(PC, UTDAktenKarte::StaticClass());
	if (!Karte)
	{
		return;
	}
	GTDKarteJetzt = Karte;
	Karte->Fuelle();
	Karte->AddToViewport(65);
}

// 27.12.2026: eine Quelle fuer die Fusszeile (stand doppelt, hier und in RebuildWidget - eine Stelle zeigte weiter "+1 points")
FString UTDAktenKarte::FussText() const
{
	const FTDAktenEintrag* E = TDDienstakte::Finde(mSchluessel);
	const FString Grad = TDDienstakte::GradName(TDDienstakte::Grad(mPunkte));
	const int32 Plus = E ? E->Punkte : 0;
	const FString PlusText = Plus == 1 ? TDF(TEXT("+%d Punkt"), TEXT("+%d point"), Plus) : TDF(TEXT("+%d Punkte"), TEXT("+%d points"), Plus);
	return mAufstieg
		? TDF(TEXT("%s · NEUER DIENSTGRAD: %s"), TEXT("%s · NEW RANK: %s"), *PlusText, *Grad.ToUpper())
		: TDF(TEXT("%s · %d gesamt · %s"), TEXT("%s · %d total · %s"), *PlusText, mPunkte, *Grad);
}

void UTDAktenKarte::Fuelle()
{
	if (GTDKartenWarten.Num() == 0)
	{
		return;
	}
	const TTuple<FString, int32, bool> Naechste = GTDKartenWarten[0];
	GTDKartenWarten.RemoveAt(0);
	mSchluessel = Naechste.Get<0>();
	mPunkte = Naechste.Get<1>();
	mAufstieg = Naechste.Get<2>();
	mRest = 6.f;
	if (mTitel && mText && mFuss)
	{
		const FTDAktenEintrag* E = TDDienstakte::Finde(mSchluessel);
		mTitel->SetText(FText::FromString(E ? E->Name() : mSchluessel));
		mText->SetText(FText::FromString(E ? E->Bedingung() : FString()));
		mFuss->SetText(FText::FromString(FussText()));
	}
	UE_LOG(LogFicsitTD, Log, TEXT("Dienstakte: Karte %s%s"), *mSchluessel, mAufstieg ? TEXT(" (Aufstieg)") : TEXT(""));
}

// RebuildWidget steht in TDKernTerminal.cpp (Schrift und Farben aus TDUI)

void UTDAktenKarte::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	mRest -= InDeltaTime;
	if (mRest > 0.f)
	{
		return;
	}
	if (GTDKartenWarten.Num() > 0)
	{
		Fuelle();   // naechster Eintrag in derselben Karte
		return;
	}
	RemoveFromParent();
	if (GTDKarteJetzt.Get() == this)
	{
		GTDKarteJetzt.Reset();
	}
}
