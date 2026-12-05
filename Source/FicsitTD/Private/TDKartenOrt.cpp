// FicsitTD 0.15 (Fahrplan-0.15 K4, Konzept-Karten-Modus 5 B): Orte fuer die Karten mit dem vorhandenen Scan suchen.
// Der Scan (TDKernplatz.cpp, 0.68) fliegt das Biom ab und misst ein 16-m-Raster (Boden, Fels, Wasser); hier wird jeder Rasterpunkt
// als Nordwest-Ecke jeder Karte bewertet: Kartenflaeche, Werkhof an echten Knoten (Eisen Pflicht), Rand 60 m, Nester, Weltrand.
// Nur Drehung 0 - die Probe baut die Karte achsparallel wie gezeichnet (+X Osten, +Y Sueden).
#include "TDKernplatz.h"
#include "TDKarten.h"
#include "TDBalance.h"
#include "FicsitTDModule.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

bool TDInnerhalbWeltrand(const FVector2D& P, float Abstand);   // TDKernplatz.cpp

namespace TDKartenOrtDetail
{
	static constexpr float Raster = 1600.f;   // wie TDScanRaster
	static constexpr float Zelle = 800.f;     // 8 m, ein Fundament
	static constexpr float Lage = 400.f;      // 4-m-Fundament

	struct FTreffer
	{
		FVector Mitte = FVector::ZeroVector;  // Mitte der Kartenflaeche, Z = hoechster Boden
		float Wert = 0.f;
		float HubKarte = 0.f;
		float HubWerkhof = 0.f;
		int32 FelsKarte = 0;
		int32 FelsWerkhof = 0;
		int32 Lagen = 0;
		int32 Eisen = 0, Kupfer = 0, Kalk = 0, Kohle = 0;
		int32 KupferNah = 0, KalkNah = 0, KohleNah = 0;
		int32 Rein = 0;
		int32 KnotenUnterKarte = 0;
		int32 Nester = 0;
		float RandWasser = 0.f;
		float RandFels = 0.f;
		FString Sonst;
	};

	/** Ergebnis der letzten Ortsuche je Karte (Id klein), Rang 1 = Index 0. Nur fuer diese Sitzung. */
	static TMap<FString, TArray<FTreffer>>& Ergebnisse()
	{
		static TMap<FString, TArray<FTreffer>> E;
		return E;
	}

	/** Rechteck in cm relativ zur Nordwest-Ecke der Karte */
	struct FRechteck { float X0, Y0, X1, Y1; };

	static FRechteck Werkhof(const FTDKartenDaten& K)
	{
		const float W = K.Breite * Zelle, H = K.Hoehe * Zelle, D = K.WerkhofZellen * Zelle;
		const FString Seite(K.WerkhofSeite);
		if (Seite == TEXT("Nord")) return { 0.f, -D, W, 0.f };
		if (Seite == TEXT("Ost")) return { W, 0.f, W + D, H };
		if (Seite == TEXT("West")) return { -D, 0.f, 0.f, H };
		return { 0.f, H, W, H + D };   // Sued
	}

	/** Rasterversaetze (ganze Rasterschritte ab der Ecke), deren Punkt im Rechteck liegt */
	static void Versaetze(const FRechteck& R, TArray<FIntPoint>& Out)
	{
		for (int32 dx = FMath::CeilToInt(R.X0 / Raster); dx * Raster < R.X1; ++dx)
		{
			for (int32 dy = FMath::CeilToInt(R.Y0 / Raster); dy * Raster < R.Y1; ++dy)
			{
				Out.Add(FIntPoint(dx, dy));
			}
		}
	}

	static bool Innen(const FRechteck& R, float X, float Y, float Rand = 0.f)
	{
		return X >= R.X0 - Rand && X < R.X1 + Rand && Y >= R.Y0 - Rand && Y < R.Y1 + Rand;
	}

	static FString ArtKurz(const FString& Klasse)
	{
		if (Klasse.Contains(TEXT("OreIron"))) return TEXT("Eisen");
		if (Klasse.Contains(TEXT("OreCopper"))) return TEXT("Kupfer");
		if (Klasse.Contains(TEXT("Stone"))) return TEXT("Kalk");
		if (Klasse.Contains(TEXT("Coal"))) return TEXT("Kohle");
		FString Kurz = Klasse;
		Kurz.RemoveFromStart(TEXT("Desc_"));
		Kurz.RemoveFromEnd(TEXT("_C"));
		return Kurz;
	}
}

void UTDKernplatz::ScanBewertenKarten()
{
	namespace D = TDKartenOrtDetail;
	const float HubKarteMax = TDBalance::Wert(TEXT("Karte.OrtHubMax"), 16.f) * 100.f;
	const float HubWerkhofMax = TDBalance::Wert(TEXT("Karte.WerkhofHubMax"), 12.f) * 100.f;
	const float Rand = TDBalance::Wert(TEXT("Karte.OrtRand"), 60.f) * 100.f;
	const float Graben = TDBalance::Wert(TEXT("Karte.GrabenTiefe"), 5.f) * 100.f;
	const int32 MaxLagen = FMath::Max(1, TDBalance::Ganz(TEXT("Karte.MaxLagen"), 10));
	const float Ladequelle = 35000.f;   // Kern-Ladequelle 350 m (Konzept 5)
	const double Minuten = (FPlatformTime::Seconds() - mScanStart) / 60.0;
	int32 Wasserpunkte = 0;
	for (const TPair<FIntPoint, FScanPunkt>& E : mScanKarte)
	{
		Wasserpunkte += E.Value.bWasser ? 1 : 0;
	}
	Melde(FString::Printf(TEXT("Karten-Ortsuche %s: %d Messpunkte in %.0f min (%d im Wasser), %d Knoten, %d Nester gesammelt"), *mScanBiom, mScanKarte.Num(), Minuten,
		Wasserpunkte, mScanKnoten.Num(), mScanNester.Num()));

	FString Csv = TEXT("Karte;Rang;MitteX;MitteY;Z;Wert;Karte_Hub_m;Lagen;Karte_Fels;Werkhof_Hub_m;Werkhof_Fels;Eisen;Kupfer;Kalk;Kohle;Kupfer_nah;Kalk_nah;Kohle_nah;Rein;Knoten_unter_Karte;Nester;Rand_Wasser;Rand_Fels;Sonst\n");
	int32 KartenMitOrt = 0, KartenGesamt = 0;
	for (int32 k = 0; k < TDKarten::Anzahl(); ++k)
	{
		const FTDKartenDaten& K = *TDKarten::Nach(k);
		if (FString(K.Id).Equals(TEXT("Probe"), ESearchCase::IgnoreCase))
		{
			continue;   // Probekarte braucht keinen Ort
		}
		++KartenGesamt;
		const D::FRechteck Karte{ 0.f, 0.f, K.Breite * D::Zelle, K.Hoehe * D::Zelle };
		const D::FRechteck Hof = D::Werkhof(K);
		const D::FRechteck Ganz{ FMath::Min(Karte.X0, Hof.X0), FMath::Min(Karte.Y0, Hof.Y0), FMath::Max(Karte.X1, Hof.X1), FMath::Max(Karte.Y1, Hof.Y1) };
		const D::FRechteck Aussen{ Ganz.X0 - Rand, Ganz.Y0 - Rand, Ganz.X1 + Rand, Ganz.Y1 + Rand };
		TArray<FIntPoint> InKarte, InHof, ImRand;
		D::Versaetze(Karte, InKarte);
		D::Versaetze(Hof, InHof);
		{
			TArray<FIntPoint> Alle;
			D::Versaetze(Aussen, Alle);
			for (const FIntPoint& V : Alle)
			{
				if (!D::Innen(Ganz, V.X * D::Raster, V.Y * D::Raster))
				{
					ImRand.Add(V);
				}
			}
		}
		// Ladequelle: deckt die Kern-Ladequelle (Mitte Kernfeld) Karte und Werkhof ab?
		const FVector2D Kern(0.5f * (K.Kernfeld.Min.X + K.Kernfeld.Max.X) * D::Zelle, 0.5f * (K.Kernfeld.Min.Y + K.Kernfeld.Max.Y) * D::Zelle);
		float Weiteste = 0.f;
		for (const FVector2D& Ecke : { FVector2D(Ganz.X0, Ganz.Y0), FVector2D(Ganz.X1, Ganz.Y0), FVector2D(Ganz.X0, Ganz.Y1), FVector2D(Ganz.X1, Ganz.Y1) })
		{
			Weiteste = FMath::Max(Weiteste, FVector2D::Distance(Ecke, Kern));
		}
		if (Weiteste > Ladequelle)
		{
			Melde(FString::Printf(TEXT("Karten-Ortsuche %s: Ladequelle 350 m deckt Karte und Werkhof nicht (weiteste Ecke %.0f m vom Kernfeld)"), K.Id, Weiteste / 100.f));
		}

		TArray<D::FTreffer> Alle;
		int32 Geprueft = 0;
		TMap<FString, int32> Abgelehnt;
		for (const TPair<FIntPoint, FScanPunkt>& E : mScanKarte)
		{
			const FIntPoint O = E.Key;
			const float OX = O.X * D::Raster, OY = O.Y * D::Raster;
			++Geprueft;
			// Weltrand: das ganze Gebiet mit Rand mindestens 100 m innen
			if (!TDInnerhalbWeltrand(FVector2D(OX + Aussen.X0, OY + Aussen.Y0), 10000.f) || !TDInnerhalbWeltrand(FVector2D(OX + Aussen.X1, OY + Aussen.Y0), 10000.f)
				|| !TDInnerhalbWeltrand(FVector2D(OX + Aussen.X0, OY + Aussen.Y1), 10000.f) || !TDInnerhalbWeltrand(FVector2D(OX + Aussen.X1, OY + Aussen.Y1), 10000.f))
			{
				++Abgelehnt.FindOrAdd(TEXT("Weltrand"));
				continue;
			}
			// 1) Kartenflaeche: ganz gemessen, trocken, Hub begrenzt, Stapel reichen bis zum Boden
			D::FTreffer T;
			float ZMin = TNumericLimits<float>::Max(), ZMax = -TNumericLimits<float>::Max();
			const TCHAR* Grund = nullptr;
			for (const FIntPoint& V : InKarte)
			{
				const FScanPunkt* P = mScanKarte.Find(O + V);
				if (!P) { Grund = TEXT("Karte nicht gemessen"); break; }
				if (P->bWasser) { Grund = TEXT("Wasser in der Karte"); break; }
				ZMin = FMath::Min(ZMin, P->Z);
				ZMax = FMath::Max(ZMax, P->Z);
				T.FelsKarte += P->bFest ? 1 : 0;
			}
			if (!Grund && ZMax - ZMin > HubKarteMax) { Grund = TEXT("Karte zu uneben"); }
			if (!Grund)
			{
				// wie die Probe: Weg 50 cm ueber dem hoechsten Boden, Bloecke Graben hoeher, Stapel aus 4-m-Lagen bis zum tiefsten Punkt
				T.Lagen = FMath::CeilToInt((ZMax + 50.f + Graben - ZMin) / D::Lage);
				if (T.Lagen > MaxLagen) { Grund = TEXT("Stapel zu tief"); }
			}
			if (Grund)
			{
				++Abgelehnt.FindOrAdd(Grund);
				continue;
			}
			T.HubKarte = (ZMax - ZMin) / 100.f;
			T.Mitte = FVector(OX + 0.5f * Karte.X1, OY + 0.5f * Karte.Y1, ZMax);
			// 2) Werkhof: ganz gemessen, hoechstens ein Zehntel Wasser, Hub begrenzt (Fundamente sind im Spiel nicht baubar)
			float HMin = TNumericLimits<float>::Max(), HMax = -TNumericLimits<float>::Max();
			int32 Wasser = 0;
			for (const FIntPoint& V : InHof)
			{
				const FScanPunkt* P = mScanKarte.Find(O + V);
				if (!P) { Grund = TEXT("Werkhof nicht gemessen"); break; }
				if (P->bWasser) { ++Wasser; continue; }
				HMin = FMath::Min(HMin, P->Z);
				HMax = FMath::Max(HMax, P->Z);
				T.FelsWerkhof += P->bFest ? 1 : 0;
			}
			if (!Grund && Wasser * 10 > InHof.Num()) { Grund = TEXT("Wasser im Werkhof"); }
			if (!Grund && HMax - HMin > HubWerkhofMax) { Grund = TEXT("Werkhof zu uneben"); }
			if (Grund)
			{
				++Abgelehnt.FindOrAdd(Grund);
				continue;
			}
			T.HubWerkhof = (HMax - HMin) / 100.f;
			// 3) Knoten: im Werkhof (20 m Spiel) zaehlen voll, bis 250 m um die Kartenmitte als "nah"; Knoten unter der Karte sind verloren
			TSet<FString> SonstArten;
			for (const TPair<FString, FScanKnoten>& N : mScanKnoten)
			{
				const float X = N.Value.Ort.X - OX, Y = N.Value.Ort.Y - OY;
				const FString Art = D::ArtKurz(N.Value.Art);
				if (D::Innen(Karte, X, Y))
				{
					++T.KnotenUnterKarte;
					continue;
				}
				if (D::Innen(Hof, X, Y, 2000.f))
				{
					T.Eisen += Art == TEXT("Eisen") ? 1 : 0;
					T.Kupfer += Art == TEXT("Kupfer") ? 1 : 0;
					T.Kalk += Art == TEXT("Kalk") ? 1 : 0;
					T.Kohle += Art == TEXT("Kohle") ? 1 : 0;
					T.Rein += N.Value.bRein ? 1 : 0;
					if (Art != TEXT("Eisen") && Art != TEXT("Kupfer") && Art != TEXT("Kalk") && Art != TEXT("Kohle"))
					{
						SonstArten.Add(Art);
					}
				}
				else if (FVector2D::Distance(FVector2D(N.Value.Ort), FVector2D(T.Mitte)) <= 25000.f)
				{
					T.KupferNah += Art == TEXT("Kupfer") ? 1 : 0;
					T.KalkNah += Art == TEXT("Kalk") ? 1 : 0;
					T.KohleNah += Art == TEXT("Kohle") ? 1 : 0;
				}
			}
			if (T.Eisen == 0)
			{
				++Abgelehnt.FindOrAdd(TEXT("kein Eisen im Werkhof"));
				continue;
			}
			T.Sonst = FString::Join(SonstArten.Array(), TEXT(" "));
			// 4) Nester im Gebiet mit Rand und 40 m darueber hinaus
			for (const TPair<FString, FVector>& N : mScanNester)
			{
				T.Nester += D::Innen(Aussen, N.Value.X - OX, N.Value.Y - OY, 4000.f) ? 1 : 0;
			}
			// 5) Rand 60 m: Wasser und Fels als Anteil der gemessenen Punkte
			int32 RandPunkte = 0, RandWasser = 0, RandFels = 0;
			for (const FIntPoint& V : ImRand)
			{
				if (const FScanPunkt* P = mScanKarte.Find(O + V))
				{
					++RandPunkte;
					RandWasser += P->bWasser ? 1 : 0;
					RandFels += P->bFest ? 1 : 0;
				}
			}
			T.RandWasser = RandPunkte ? float(RandWasser) / RandPunkte : 0.f;
			T.RandFels = RandPunkte ? float(RandFels) / RandPunkte : 0.f;
			// Wert: ebene, felsfreie Karte zaehlt am meisten, dann ein Werkhof mit Kupfer und Kalk; Nester und Wasser ziehen ab
			T.Wert = 100.f - 2.f * T.HubKarte - 1.f * T.HubWerkhof - 6.f * T.FelsKarte - 1.f * T.FelsWerkhof - 10.f * T.KnotenUnterKarte - 8.f * T.Nester
				- 30.f * T.RandWasser - 10.f * T.RandFels
				+ 10.f * FMath::Min(T.Eisen, 2) + (T.Kupfer ? 15.f : (T.KupferNah ? 5.f : 0.f)) + (T.Kalk ? 10.f : (T.KalkNah ? 3.f : 0.f)) + (T.Kohle ? 5.f : (T.KohleNah ? 3.f : 0.f));
			Alle.Add(T);
		}
		Alle.Sort([](const D::FTreffer& A, const D::FTreffer& B) { return A.Wert > B.Wert; });
		TArray<D::FTreffer>& Beste = D::Ergebnisse().FindOrAdd(FString(K.Id).ToLower());
		Beste.Reset();
		for (const D::FTreffer& T : Alle)
		{
			if (Beste.Num() >= 5)
			{
				break;
			}
			if (!Beste.ContainsByPredicate([&T](const D::FTreffer& O) { return FVector::Dist2D(O.Mitte, T.Mitte) < 30000.f; }))
			{
				Beste.Add(T);
			}
		}
		Abgelehnt.ValueSort([](int32 A, int32 B) { return A > B; });
		TArray<FString> Gruende;
		for (const TPair<FString, int32>& G : Abgelehnt)
		{
			Gruende.Add(FString::Printf(TEXT("%s %d"), *G.Key, G.Value));
		}
		Melde(FString::Printf(TEXT("Karten-Ortsuche %s %s (%d x %d m, Werkhof %s): %d von %d Ecken moeglich, abgelehnt: %s"), *mScanBiom, K.Id,
			FMath::RoundToInt(K.Breite * D::Zelle / 100.f), FMath::RoundToInt(K.Hoehe * D::Zelle / 100.f), K.WerkhofSeite, Alle.Num(), Geprueft,
			Gruende.Num() ? *FString::Join(Gruende, TEXT(", ")) : TEXT("keine")));
		KartenMitOrt += Beste.Num() > 0 ? 1 : 0;
		for (int32 i = 0; i < Beste.Num(); ++i)
		{
			const D::FTreffer& T = Beste[i];
			Melde(FString::Printf(TEXT("Karten-Ortsuche %s %s O%d: Mitte x %.0f / y %.0f, Wert %.0f - Karte %.1f m Hub, %d Lagen, %d Fels; Werkhof %.1f m Hub, %d Fels, Eisen %d, Kupfer %d (nah %d), Kalk %d (nah %d), Kohle %d (nah %d)%s; %d Knoten unter der Karte, %d Nester, Rand %.0f %% Wasser, %.0f %% Fels"),
				*mScanBiom, K.Id, i + 1, T.Mitte.X, T.Mitte.Y, T.Wert, T.HubKarte, T.Lagen, T.FelsKarte, T.HubWerkhof, T.FelsWerkhof, T.Eisen, T.Kupfer, T.KupferNah,
				T.Kalk, T.KalkNah, T.Kohle, T.KohleNah, T.Sonst.IsEmpty() ? TEXT("") : *FString::Printf(TEXT(", sonst %s"), *T.Sonst), T.KnotenUnterKarte, T.Nester,
				100.f * T.RandWasser, 100.f * T.RandFels));
			Csv += FString::Printf(TEXT("%s;O%d;%.0f;%.0f;%.0f;%.1f;%.1f;%d;%d;%.1f;%d;%d;%d;%d;%d;%d;%d;%d;%d;%d;%d;%.2f;%.2f;%s\n"), K.Id, i + 1, T.Mitte.X, T.Mitte.Y, T.Mitte.Z,
				T.Wert, T.HubKarte, T.Lagen, T.FelsKarte, T.HubWerkhof, T.FelsWerkhof, T.Eisen, T.Kupfer, T.Kalk, T.Kohle, T.KupferNah, T.KalkNah, T.KohleNah, T.Rein,
				T.KnotenUnterKarte, T.Nester, T.RandWasser, T.RandFels, *T.Sonst);
		}
	}
	const FString Datei = FPaths::ProjectSavedDir() / FString::Printf(TEXT("FicsitTD/Karten-Ortsuche-%s.csv"), *mScanBiom.Replace(TEXT(" "), TEXT("")));
	FFileHelper::SaveStringToFile(Csv, *Datei, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);

	// Scan beenden, Spieler zurueck an den Ausgangsort (nicht am letzten Messpunkt aus 80 m fallen lassen)
	mScanLaeuft = false;
	mScanPhase = 0;
	mScanKarten = false;
	if (APawn* Spieler = mSpieler.Get())
	{
		Zurueck(Spieler);
	}
	Schuetze(false);
	Melde(FString::Printf(TEXT("Karten-Ortsuche %s fertig: %d von %d Karten mit Ort, Ergebnis in Saved/FicsitTD/Karten-Ortsuche-%s.csv. Ansehen: /td karte ort <Karte> <1-5>"),
		*mScanBiom, KartenMitOrt, KartenGesamt, *mScanBiom.Replace(TEXT(" "), TEXT(""))));
}

bool UTDKernplatz::KartenOrt(const FString& KarteId, int32 Rang, FVector& OutMitte)
{
	const TArray<TDKartenOrtDetail::FTreffer>* Liste = TDKartenOrtDetail::Ergebnisse().Find(KarteId.ToLower());
	if (!Liste || Rang < 1 || Rang > Liste->Num())
	{
		return false;
	}
	OutMitte = (*Liste)[Rang - 1].Mitte;
	return true;
}

FString UTDKernplatz::ZeigeKartenOrt(const FString& KarteId, int32 Rang, APawn* Spieler)
{
	FVector Mitte;
	if (!Spieler)
	{
		return TEXT("Nur als Spieler.");
	}
	if (!KartenOrt(KarteId, Rang, Mitte))
	{
		return FString::Printf(TEXT("Kein Ort %s O%d - erst /td karte ortsuche <Biom>."), *KarteId, Rang);
	}
	if (mScanLaeuft)
	{
		return TEXT("Erst den Scan abwarten oder abbrechen.");
	}
	if (!mHatRueckweg)
	{
		mHatRueckweg = true;
		mRueckweg = Spieler->GetActorLocation();
	}
	mSpieler = Spieler;
	// 40 m ueber dem hoechsten Boden schweben, damit die Probe darunter bauen kann und das Gelaende geladen wird
	Spieler->TeleportTo(Mitte + FVector(0.f, 0.f, 4000.f), Spieler->GetActorRotation(), false, true);
	if (ACharacter* Figur = Cast<ACharacter>(Spieler))
	{
		Figur->GetCharacterMovement()->StopMovementImmediately();
		Figur->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
	}
	Schuetze(true);
	const FString Text = FString::Printf(TEXT("Karten-Ortsuche: ueber %s O%d (x %.0f / y %.0f). Bauen: /td karte vorschau %s bei ort %d, zurueck: /td platz zurueck"),
		*KarteId, Rang, Mitte.X, Mitte.Y, *KarteId, Rang);
	UE_LOG(LogFicsitTD, Log, TEXT("%s"), *Text);
	return Text;
}
