#pragma once

#include "CoreMinimal.h"

class APlayerController;

/**
 * 0.14 (Fahrplan E3, Koop-Grundlage): die eine Pruefung "bin ich Client?" fuer alle Einstiege der Spiellogik.
 * Die Spiellogik laeuft nur auf dem Server (Einzelspieler, Host, Dedicated Server). Ein verbundener Mitspieler liest
 * replizierten Zustand (ATDZustand) und schickt Eingaben ueber das Remote Call Object (UTDFernruf). Gemessen im
 * Messfenster 1 (25.11.2026): ohne diese Pruefung startet ein Klick des Mitspielers einen Einsatz nur auf seinem Rechner.
 */
namespace TDNetz
{
	/** true auf dem Rechner eines verbundenen Mitspielers (NM_Client). Einzelspieler, Host und Dedicated Server: false */
	FICSITTD_API bool IstClient(const UObject* Kontext);
	/** Der Client-Schutz hat an dieser Stelle gegriffen: einmal je Stelle ins Log (Nachweis "kein Schatten-Einsatz") */
	FICSITTD_API void MeldeSperre(const UObject* Kontext, const TCHAR* Stelle);
	/** Spieler ist der Host (lokaler Controller auf dem Rechner mit Autoritaet) oder Server-Admin. Einzelspieler: immer true */
	FICSITTD_API bool IstHost(const APlayerController* Spieler);
	/** Zahl der verbundenen Spieler (mindestens 1) */
	FICSITTD_API int32 SpielerZahl(const UObject* Kontext);

	// ---- 0.14 (E5, Koop-Spielregeln): der handelnde Spieler ----
	/**
	 * Der Spieler, in dessen Auftrag die Spiellogik gerade laeuft (Kauf, Abheben, Talent, Treffer). Gesetzt mit FAkteur,
	 * z. B. in jedem Aufruf des Fernrufs. Ohne Auftrag (Wellenlohn, Takt): der erste Controller, also der Host -
	 * im Einzelspieler ist das immer derselbe Spieler wie bisher.
	 */
	FICSITTD_API APlayerController* Akteur(const UObject* Kontext);
	/** true, solange ein FAkteur aktiv ist */
	FICSITTD_API bool HatAkteur();
	struct FICSITTD_API FAkteur
	{
		explicit FAkteur(APlayerController* Spieler);
		~FAkteur();
	private:
		TWeakObjectPtr<APlayerController> mAlt;
		bool mAltGesetzt;
	};
	/** Dauerhafte Kennung eines Spielers fuer den Spielstand (Plattform-Kennung, sonst der Spielername) */
	FICSITTD_API FString Kennung(const APlayerController* Spieler);
	/** Anzeigename eines Spielers ("?" ohne Spielerstatus) */
	FICSITTD_API FString Name(const APlayerController* Spieler);
	/** Depot-Regel (Marius 25.11.): Mit mehr als einem Spieler bleibt der Lohn am Kern, jeder hebt ab, was er ausgeben will.
	 *  Allein wandert er wie bisher gleich ins Inventar. */
	FICSITTD_API bool DepotModus(const UObject* Kontext);
}

/** Am Anfang jeder Funktion, die Spielzustand aendert: auf einem Client nichts tun. Argument = Rueckgabewert (leer bei void) */
#define TD_NUR_SERVER(...) \
	if (TDNetz::IstClient(this)) \
	{ \
		TDNetz::MeldeSperre(this, ANSI_TO_TCHAR(__FUNCTION__)); \
		return __VA_ARGS__; \
	}
