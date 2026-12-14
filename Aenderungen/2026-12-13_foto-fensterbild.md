---
titel: Selbsttest – Foto mit HUD nur bei gezeichnetem Spielfenster (Absturz Fensterbild)
typ: intern
modi: alle
sichtbar: nein
doku: nicht-noetig
simulation: nicht-noetig
tests: Foto-Fenster
experiment:
---

**Was:** Ursache der Abstürze vom 02.12. 17:07 (Release) und 09.12. 06:52 (Spur-S-Messung) behoben. Beide trugen die Signatur `EXCEPTION_ACCESS_VIOLATION` in `FMallocBinned2::ReallocExternal` ← `FD3D11DynamicRHI::RHIReadSurfaceData` ← Slate-Readback. Bericht mit Belegen: `Satisfactory/Notizen/Absturz-Fensterbild-2026-12-09.md`.

- **Fix A, Ursache:** Der Schritt `foto` nimmt mit HUD nur auf, wenn Slate das Spielfenster zeichnet: sichtbar, nicht minimiert, Viewport größer 0, kein anderes modales Fenster. Das prüft `TDSpielfensterWirdGezeichnet` mit denselben Bedingungen wie UE 5.6.1. Wird das Fenster nicht gezeichnet, wartet der Schritt; die Logzeile beginnt mit „Fensterbild: Foto X wartet auf das Spielfenster (Grund)“. Nach 30 s nimmt er ohne HUD auf, über den Viewport und ohne Slate-Zustand, und schreibt eine Warnung.
- **Fix B, Sicherheitsnetz mit Zähler, Ziel 0:** `UTDAutotest::NachFoto` hängt an `FScreenshotRequest::OnScreenshotRequestProcessed`. Wurde das Fenster beim Foto mit HUD dennoch nicht gezeichnet, lenkt NachFoto den Screenshot-Zustand des Renderers nach `FlushRenderingCommands` ins Leere um: `PrepareToTakeScreenshot(FIntRect(), &GTDFotoLeer, nullptr)`. Dazu schreibt es die Warnung „Fensterbild: Fotoschutz – …“.
- **Ergebnisfeld je Plan:** `Fotos`, z. B. „gewartet 1, ohne HUD 1, Fotoschutz 0“. Es erscheint nur, wenn eines davon vorkam.
- **Neue Testmittel:**
  - Schritt `{"fenster": "minimieren"|"wiederherstellen"}`.
  - Am Schritt `foto` die Testschalter `fensterFrist` (Sekunden) und `fensterPruefung: false`. Mit `fensterPruefung: false` nimmt der Schritt sofort auf, wie vor dem Fix; das dient nur als Gegenprobe für B.

**Warum:** Der Absturz stammt aus der Engine, ausgelöst durch unseren Selbsttest. `UGameViewportClient::ProcessScreenShots` reicht ein lokales `TArray<FColor> Bitmap` an `FSlateApplication::TakeScreenshot` weiter. Der Slate-Renderer setzt seinen Screenshot-Zustand nur zurück, wenn er das Fenster im selben Durchgang zeichnet. Sonst zeigt der Zustand auf den toten Stack, und das nächste gezeichnete Bild schreibt beim Readback dorthin. Beide Minidumps belegen das: R15 zeigt in den Stack des Spiel-Threads, Num=Max=5120×1440, der Datenzeiger ist Müll. Spieler sind nicht betroffen: Der Melden-Knopf nimmt ohne HUD auf, und andere Aufnahmen mit HUD fordert der Mod nicht an.

**Tests:** Plan `Foto-Fenster` (T2-Spielstand, etwa 2 min):
- Foto bei offenem Fenster, ohne Logzeile „Fensterbild:“.
- Fenster minimieren: Fix A wartet und nimmt nach 6 s ohne HUD auf.
- Gegenprobe ohne Fensterprüfung: Fix B fängt genau einmal ab.
- Wiederherstellen, weiterlaufen, Foto mit HUD.

Fängt der Fotoschutz in der Gegenprobe nichts ab, verarbeitet das Spiel bei minimiertem Fenster gar kein Foto. Dann war Minimieren nicht der Auslöser der beiden Abstürze, und die Suche geht weiter.

**Ergebnis 13.12.:** Build grün: Prüfungen 0 Fehler, Editor und Paket ohne Compiler-Warnungen, ins Spiel kopiert. 

**Lauf 1, 13.12. 07:07** (`Testberichte/2026-12-13_0707_Foto-Fenster.md`): 12 von 13 Schritten grün, Bildrate im Mittel 52.
- Foto mit HUD bei offenem Fenster: keine Logzeile „Fensterbild:“.
- Minimiert: Fix A wartet und nimmt nach 6 s ohne HUD auf.
- Gegenprobe auf dem Weg vor dem Fix: Das Spiel verarbeitet das Foto im nächsten Bild, obwohl das Fenster minimiert ist (Bild 307 → 308). Der Fotoschutz greift genau einmal.
- Nach dem Wiederherstellen läuft das Spiel weiter, Kern 99 %, kein Absturz.
- Ergebnisfeld: „gewartet 1, ohne HUD 1, Fotoschutz 1“.

Damit ist der Mechanismus der Abstürze im Spiel nachgestellt, und der Minimieren-Auslöser ist bestätigt.

Der eine rote Schritt (11) war ein Fehler im Test, nicht im Fix: Beim Umbenennen fiel das Leerzeichen in „Fotoschutz -Screenshot“ weg, und der Suchtext im Plan verlangte den vollen Satz. Behoben:
- Suchtext im Plan auf „Fensterbild: Fotoschutz“ gekürzt; er passt auch zum gebauten Stand.
- Logtext im Code lautet jetzt „Fotoschutz, Screenshot-Zustand …“, aber noch **nicht gebaut**: Das Spiel war ab 07:10 durch das Messpaket der Hauptsession belegt.

**Lauf 2, 13.12. 07:39** (`Testberichte/2026-12-13_0739_Foto-Fenster.md`): **13 von 13 grün**, gleiches Bild wie Lauf 1. Fotoschutz genau 1, kein Absturz nach dem Wiederherstellen, Bildrate im Mittel 55. Lauf mit dem Build vom 13.12. ohne Neubau.

Das Messpaket `Einsatz-Nachmessung` der Hauptsession lief mit Fix A und B (`Testberichte/2026-12-13_0735_Einsatz-Nachmessung.md`) und hatte 0 Zeilen „Fensterbild“.

**Offen:** Der korrigierte Logtext („Fotoschutz, Screenshot-Zustand …“) ist im Code, aber noch nicht gebaut. Er kommt mit dem nächsten regulären Build. Ich habe nicht neu gebaut, weil ein Build alle offenen Quelländerungen im Arbeitsbaum mit ins Spiel kopiert.

**Changelog EN:** –

**Changelog DE:** –
