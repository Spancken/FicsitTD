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
}

/** Am Anfang jeder Funktion, die Spielzustand aendert: auf einem Client nichts tun. Argument = Rueckgabewert (leer bei void) */
#define TD_NUR_SERVER(...) \
	if (TDNetz::IstClient(this)) \
	{ \
		TDNetz::MeldeSperre(this, ANSI_TO_TCHAR(__FUNCTION__)); \
		return __VA_ARGS__; \
	}
