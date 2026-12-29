// Erzeugt von Scripts/erzeuge_karten.py aus Karten/*.json (Fahrplan-0.15 K2). Nicht von Hand aendern.
// Strukturen in Public/TDKarten.h, Zugriff ueber TDKarten:: in TDKarten.cpp.
#pragma once

static const FTDKartenEingang TDKartenEingaenge[] = {
	{ TEXT('S'), 1, 27 },
	{ TEXT('N'), 11, 28 },
	{ TEXT('S'), 1, 30 },
	{ TEXT('S'), 1, 53 },
	{ TEXT('S'), 1, 39 },
	{ TEXT(' '), 0, 0 }   // Ende
};

static const FIntRect TDKartenBruecken[] = {
	FIntRect(4, 2, 4, 4),
	FIntRect(0, 0, 0, 0)   // Ende
};

static const FTDKartenDaten TDKartenTabelle[] = {
	{
		TEXT("Gabelung"), 1, false,
		TEXT("Gabelung"), TEXT("Fork"),
		TEXT("Zwei Eingänge, ab Welle 11 kommt der zweite dazu. Beide Wege treffen sich vor dem Kern an einer Engstelle."),
		TEXT("Two entrances, the second one opens from wave 11. Both roads meet at a choke point in front of the core."),
		20, 12, TEXT("#T#T#T#T#####T#T#T##S.......T###.......N#T#T#T#.###T.T#T#T##T.......T###.......##.#T#T#T#T#T#T#T#T.TT..................##T#T#T#T#.#T#T#T#T##########KKKKT##############TKKKK################KKKKT##############TKKKK################T#T#########"),
		50, 2, 1, 12.0f, 1.00f, 1.15f,
		TEXT("Sued"), 12, TEXT("maxPlaetze"), 14.0f,
		true, FVector(-257600.0f, -54400.0f, 149.0f), 0.0f,
		41, 69, 130, FIntRect(8, 7, 12, 11),
		0, 2, 0, 0
	},
	{
		TEXT("Probe"), 1, true,
		TEXT("Probekarte"), TEXT("Test map"),
		TEXT("Kleine Karte für die Probe im Entwicklermodus: engste Kurve, Kernfeld 4 × 4, eine Bandbrücke über dem Graben."),
		TEXT("Small map for the developer probe: tightest bend, 4 × 4 core field, one conveyor bridge over the trench."),
		14, 10, TEXT("##T##T##T##T##S...........###T#T#T#T#T#.T##...........###.#T#T#T#T#T###.....KKKK######T##TKKKKT########TKKKKT########TKKKKT#################"),
		50, 1, 1, 12.0f, 1.00f, 1.00f,
		TEXT("Sued"), 8, TEXT("maxPlaetze"), 12.0f,
		false, FVector(0.0f, 0.0f, 0.0f), 0.0f,
		22, 46, 72, FIntRect(6, 5, 10, 9),
		2, 1, 0, 1
	},
	{
		TEXT("Serpentine"), 1, false,
		TEXT("Serpentine"), TEXT("Switchback"),
		TEXT("Ein Eingang, ein langer Weg in drei Schleifen. Die Plätze zwischen zwei Bahnen sehen den Weg doppelt."),
		TEXT("One entrance, one long road in three loops. Slots between two lanes see the road twice."),
		18, 12, TEXT("#T#T#T#T#T#T#T#T##S...............T##T#T#T#T#T#T#T#.##T...............T##.#T#T#T#T#T#T#T##T...............T##T#T#T#T#T#T#T#.##########KKKK....T########TKKKK#T#T##########KKKKT############TKKKK##############T#T#######"),
		50, 1, 1, 12.0f, 1.00f, 2.50f,
		TEXT("Sued"), 12, TEXT("maxPlaetze"), 12.0f,
		true, FVector(-88800.0f, 195200.0f, 2372.0f), 0.0f,
		42, 69, 105, FIntRect(8, 7, 12, 11),
		3, 1, 1, 0
	},
	{
		TEXT("Spirale"), 1, false,
		TEXT("Spirale"), TEXT("Spiral"),
		TEXT("Der Weg läuft einmal um das Kernfeld herum und dann hinein. Die inneren Plätze sehen Weg und Kern, sind aber nur über den Weg hinweg zu beliefern."),
		TEXT("The road circles the core field once, then turns in. Inner slots see road and core but can only be supplied across the road."),
		12, 12, TEXT("#T#T#T#T#T##S..........##T#T#T#T#T.TT...T#T###.##.#.KKKK#T.TT.T#KKKKT#.##.#TKKKK#T.TT.T#KKKKT#.##.###T#T#T.TT.T#T#T#T#.##..........T##T#T#T#T#T#"),
		50, 3, 1, 12.0f, 1.00f, 2.25f,
		TEXT("Ost"), 12, TEXT("maxPlaetze"), 10.0f,
		true, FVector(281600.0f, -134400.0f, 4967.0f), 0.0f,
		40, 55, 49, FIntRect(4, 4, 8, 8),
		4, 1, 1, 0
	},
};
