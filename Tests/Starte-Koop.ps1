<#
  Startet zwei Instanzen von Satisfactory auf diesem Rechner, losgeloest von Steam: einen Host (Listen-Server) und einen Client,
  der ueber 127.0.0.1 beitritt. Fuer das Messfenster Koop (Fahrplan 0.14, Etappe E1) und spaetere Koop-Tests.
  Weg laut SML-Doku (Development/TestingResources.adoc, "Launch 2 game clients"): -EpicPortal -NoSteamClient, Spielstand im
  Unterordner "common" von SaveGames, Host mit ?listen?loadgame=..., Client mit -ExecCmds="open 127.0.0.1".

  STAND 25.11.2026: erster Lauf im Messfenster 1 - Host laedt als Listen-Server, eigene Logs je Instanz gehen. Ohne
  steam_appid.txt froren beide Instanzen ein (siehe unten); seitdem legt das Skript die Datei an.

  .\Starte-Koop.ps1 -Probe                       # nur zeigen, was gestartet wuerde
  .\Starte-Koop.ps1                              # Host mit FicsitTD_T2, Client tritt bei (SML prueft die Mod-Liste)
  .\Starte-Koop.ps1 -OhneModPruefung             # beide Seiten mit SML.SkipRemoteModListCheck 1
  .\Starte-Koop.ps1 -HostPlan Koop-M1-Host       # Host arbeitet einen Autotest-Plan ab (Plan ohne "NeuesSpiel" und ohne Laden)
  .\Starte-Koop.ps1 -NurHost / -NurClient        # eine Seite allein (z. B. Client neu starten)

  Wichtig:
  - Steam muss NICHT laufen. Das Spiel darf vorher nicht laufen (ausser bei -NurClient).
  - Beide Instanzen teilen sich %LOCALAPPDATA%\FactoryGame\Saved. Der Autotest liest Autotest.json beim Start und benennt sie
    sofort um; deshalb startet der Client erst, wenn der Host die Datei genommen hat. Der Client laeuft ohne Autotest.
  - Liegt Saved\FicsitTD\Entwickler.txt, sind BEIDE Instanzen im Entwicklermodus. Mit -Spielersicht wird die Datei beiseite
    gelegt (dann gehen keine Entwickler-Befehle, auch nicht im Host-Plan); zurueck mit -Aufraeumen oder beim naechsten Start.
  - Spieler-Kennungen sind auf diesem Weg zwischen zwei Starts nicht stabil (Doku). Fuer Daten je Spieler ungeeignet.
#>
param(
    [string] $Spielstand = "FicsitTD_T2",          # Dateiname ohne .sav aus dem Ordner der Testspielstaende
    [string] $HostPlan = "",
    [string] $ClientPlan = "",                      # Plan fuer den Client (laeuft im Client-Prozess, zeigt die Sicht des Mitspielers)                        # Plan aus Tests\Plaene fuer den Host (leer = Host ohne Autotest)
    [switch] $OhneModPruefung,
    [switch] $NurHost,
    [switch] $NurClient,
    [switch] $Spielersicht,
    [switch] $ClientSpielersicht,                   # nur der Client ohne Entwicklermodus: Entwickler.txt wird erst nach dem Host-Start beiseite gelegt
    [switch] $Aufraeumen,
    [switch] $Probe,
    [int]    $WartenAufHost = 240,                  # Sekunden, bis der Host als bereit gelten muss
    [string] $Sprache = "",                         # "en"/"de": Mod-Texte beider Instanzen (-TDSprache=)
    [string] $SpracheClient = "",                   # abweichende Sprache nur fuer den Client
    [string] $Spiel = "C:\Program Files (x86)\Steam\steamapps\common\Satisfactory",
    [string] $Testspielstaende = "D:\OneDrive\Claude\Claude Modding\Satisfactory\Testspielstaende"
)

$ErrorActionPreference = "Stop"
$hier = Split-Path -Parent $MyInvocation.MyCommand.Path
$saved = Join-Path $env:LOCALAPPDATA "FactoryGame\Saved"
$td = Join-Path $saved "FicsitTD"
$exe = Join-Path $Spiel "FactoryGameSteam.exe"
$prozessName = "FactoryGameSteam-Win64-Shipping"
$koopStand = "Koop_$Spielstand"
$hostLog = "Koop_Host.log"
$clientLog = "Koop_Client.log"

if ($NurHost -and $NurClient) { throw "-NurHost und -NurClient schliessen sich aus." }
if (-not (Test-Path $exe)) { throw "Spiel nicht gefunden: $exe" }

# Fensterlage: zwei Haelften des Hauptbildschirms (5120 x 1440 -> je 2560 x 1440, sonst halbe Breite)
Add-Type -AssemblyName System.Windows.Forms
$schirm = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
$breite = [int]($schirm.Width / 2)
$hoehe = [Math]::Min($schirm.Height, [int]($breite * 9 / 16))

# 23.12.2026 (Karte-Koop): "?loadgame=" uebergeht die Sitzungseinstellungen aus dem Kopf des Spielstands, der Host lief dann im
# Standardmodus 1. Den Spielmodus hier aus dem Kopf lesen und mitgeben (nur diesen Eintrag: Kommas trennen bei -ini die Werte).
$modusOption = ""
$standDatei = Join-Path $Testspielstaende "$Spielstand.sav"
if (Test-Path $standDatei) {
    $bytes = [IO.File]::ReadAllBytes($standDatei)
    $kopf = [Text.Encoding]::GetEncoding(28591).GetString($bytes, 0, [Math]::Min(8192, $bytes.Length))
    if ($kopf -match 'SessionSettings=[^?\x00]*?(FicsitTD\.ModusInt=[A-Za-z0-9+/]+=*)') { $modusOption = "?SessionSettings=$($Matches[1])" }
}

function Baue-Argumente([string] $Rolle) {
    $istHost = $Rolle -eq "Host"
    $x = if ($istHost) { 0 } else { $breite }
    $log = if ($istHost) { $hostLog } else { $clientLog }
    $a = @("-EpicPortal", "-NoSteamClient", "-Username=TD$Rolle", "-CustomConfig=", "-Multiprocess",
           "-windowed", "-WinX=$x", "-WinY=0", "-ResX=$breite", "-ResY=$hoehe", "-LOG=$log")
    $spr = if (-not $istHost -and $SpracheClient) { $SpracheClient } else { $Sprache }
    if ($spr) { $a += "-TDSprache=$spr" }
    $befehle = @()
    if ($OhneModPruefung) { $befehle += "SML.SkipRemoteModListCheck 1" }
    if ($istHost) {
        # wie das Startskript der SML-Doku (-loadLatestSave mit -multiplayer): direkt in den Spielstand, als Listen-Server
        $a += "-ini:Engine:[/Script/EngineSettings.GameMapsSettings]:GameDefaultMap=/Game/FactoryGame/Map/GameLevel01/Persistent_Level.Persistent_Level,[/Script/EngineSettings.GameMapsSettings]:LocalMapOptions=?skipOnboarding?listen?loadgame=$koopStand$modusOption"
    } else {
        $befehle += "open 127.0.0.1"
    }
    if ($befehle.Count) { $a += ('-ExecCmds="' + ($befehle -join ",") + '"') }
    return $a
}

$hostArgs = Baue-Argumente "Host"
$clientArgs = Baue-Argumente "Client"

# Auftrag fuer den Host: derselbe Aufbau wie in Teste-Mod.ps1, aber der Plan darf weder laden noch ein neues Spiel starten
$auftrag = $null
if ($HostPlan -and -not $NurClient) {
    $planDatei = Join-Path $hier "Plaene\$HostPlan.json"
    if (-not (Test-Path $planDatei)) { throw "Plan fehlt: $planDatei" }
    $plan = Get-Content $planDatei -Raw -Encoding UTF8 | ConvertFrom-Json
    if ($plan.PSObject.Properties.Name -contains "NeuesSpiel") { throw "Host-Plan darf kein 'NeuesSpiel' haben (der Host laedt ueber den Startparameter)." }
    $uplugin = Get-Content (Join-Path (Split-Path $hier -Parent) "FicsitTD.uplugin") -Raw | ConvertFrom-Json
    $text = (Get-Content $planDatei -Raw -Encoding UTF8).Replace("{VERSION}", $uplugin.VersionName)
    $auftrag = $text
}

if ($Probe) {
    Write-Host "== PROBE - es wird nichts gestartet und nichts kopiert"
    Write-Host "Spielstand : $(Join-Path $Testspielstaende "$Spielstand.sav") -> $(Join-Path $saved "SaveGames\common\$koopStand.sav") (vorhanden: $(Test-Path (Join-Path $Testspielstaende "$Spielstand.sav")))"
    Write-Host "Fenster    : je $breite x $hoehe, Host links, Client rechts"
    Write-Host "Entwickler : Entwickler.txt vorhanden = $(Test-Path (Join-Path $td 'Entwickler.txt')), -Spielersicht = $Spielersicht"
    Write-Host "Host-Plan  : $(if ($auftrag) { $HostPlan } else { '(keiner)' })"
    if (-not $NurClient) { Write-Host "`nHOST  : `"$exe`" $($hostArgs -join ' ')" }
    if (-not $NurHost)   { Write-Host "`nCLIENT: `"$exe`" $($clientArgs -join ' ')" }
    Write-Host "`nLogs: $(Join-Path $saved "Logs\$hostLog"), $(Join-Path $saved "Logs\$clientLog")"
    exit 0
}

$entwickler = Join-Path $td "Entwickler.txt"
$entwicklerWeg = Join-Path $td "Entwickler.txt.koop-pause"
if ((Test-Path $entwicklerWeg) -and -not $Spielersicht -and -not $NurClient) { Move-Item $entwicklerWeg $entwickler -Force; Write-Host "== Entwickler.txt zurueckgelegt" }
if ($Aufraeumen) { Write-Host "== aufgeraeumt"; exit 0 }
$laeuft = @(Get-Process $prozessName -ErrorAction SilentlyContinue)
if ($laeuft.Count -and -not $NurClient) { throw "Das Spiel laeuft schon ($($laeuft.Count) Prozess/e) - erst schliessen." }
if (-not $laeuft.Count -and $NurClient) { throw "Kein Host laeuft - ohne -NurClient starten." }

if ($Spielersicht -and (Test-Path $entwickler)) { Move-Item $entwickler $entwicklerWeg -Force; Write-Host "== Entwickler.txt beiseite gelegt (Spielersicht) - zurueck mit -Aufraeumen oder beim naechsten Start ohne -Spielersicht" }

if (-not $NurClient) {
    # 25.11.2026 (erster Lauf): ohne steam_appid.txt haengen BEIDE Instanzen nach Sekunden in steam_api64 ->
    # steamclient64 (Aufruf UFGGameUserSettings::IsRunningOnSteamDeckOrConsole). Das Startskript der SML-Doku legt die
    # Datei an ("Required to launch steam copies"). Sie bleibt liegen; beim Start ueber Steam stoert sie nicht.
    $appid = Join-Path $Spiel "Engine\Binaries\Win64\steam_appid.txt"
    if (-not (Test-Path $appid)) { [IO.File]::WriteAllText($appid, "526870"); Write-Host "== steam_appid.txt angelegt ($appid)" }
    # Spielstand in den Ordner "common": losgeloest von Steam sieht das Spiel die Konto-Ordner nicht
    $common = Join-Path $saved "SaveGames\common"
    New-Item -ItemType Directory -Force $common | Out-Null
    Copy-Item (Join-Path $Testspielstaende "$Spielstand.sav") (Join-Path $common "$koopStand.sav") -Force
    # Sicherung der echten Bestwerte (der Selbsttest hat keinen eigenen Pfad, Stand 0.13.0)
    $best = Join-Path $td "Bestwerte.json"
    if (Test-Path $best) { Copy-Item $best (Join-Path $td ("Bestwerte.vor-Koop-{0:yyyy-MM-dd_HHmm}.json" -f (Get-Date))) -Force }

    New-Item -ItemType Directory -Force $td | Out-Null
    Remove-Item (Join-Path $td "Autotest.json"), (Join-Path $td "Autotest.laeuft.json") -ErrorAction SilentlyContinue
    if ($auftrag) {
        Remove-Item (Join-Path $td "Autotest-Ergebnis.json") -ErrorAction SilentlyContinue
        [IO.File]::WriteAllText((Join-Path $td "Autotest.json"), $auftrag, (New-Object Text.UTF8Encoding $true))
    }

    Write-Host "== Starte HOST ($koopStand$(if ($auftrag) { ", Plan $HostPlan" }))"
    $h = Start-Process -FilePath $exe -ArgumentList $hostArgs -PassThru
    $start = Get-Date
    $bereit = $false
    while (((Get-Date) - $start).TotalSeconds -lt $WartenAufHost) {
        Start-Sleep 5
        $autotestGenommen = -not $auftrag -or -not (Test-Path (Join-Path $td "Autotest.json"))
        # bereit = Autotest-Auftrag genommen UND der Listen-Server lauscht (UDP 7777 gehoert dem Host-Prozess)
        $weltSteht = [bool](Get-NetUDPEndpoint -LocalPort 7777 -ErrorAction SilentlyContinue)
        if ($autotestGenommen -and $weltSteht) { $bereit = $true; break }
    }
    if (-not $bereit) { Write-Warning "Host lauscht nach $WartenAufHost s nicht auf UDP 7777 (Log des Hosts pruefen). Client wird trotzdem gestartet." }
    else { Write-Host "== Host bereit nach $([int]((Get-Date) - $start).TotalSeconds) s" }
}

if (-not $NurHost) {
    # Der Entwicklermodus wird je Prozess beim Modstart festgelegt: der Host hat ihn schon, der Client bekommt ihn nicht
    if ($ClientSpielersicht -and (Test-Path $entwickler)) { Move-Item $entwickler $entwicklerWeg -Force; Write-Host "== Entwickler.txt beiseite gelegt (nur Client in Spielersicht) - zurueck mit -Aufraeumen" }
    if (Test-Path (Join-Path $td "Autotest.json")) { throw "Autotest.json liegt noch da - der Client wuerde sie nehmen. Abbruch." }
    if ($ClientPlan) {
        $cDatei = Join-Path $hier "Plaene\$ClientPlan.json"
        if (-not (Test-Path $cDatei)) { throw "Plan fehlt: $cDatei" }
        $up = Get-Content (Join-Path (Split-Path $hier -Parent) "FicsitTD.uplugin") -Raw | ConvertFrom-Json
        $cText = (Get-Content $cDatei -Raw -Encoding UTF8).Replace("{VERSION}", $up.VersionName)
        [IO.File]::WriteAllText((Join-Path $td "Autotest.json"), $cText, (New-Object Text.UTF8Encoding $true))
        Write-Host "== Client-Plan $ClientPlan hinterlegt"
    }
    Write-Host "== Starte CLIENT (open 127.0.0.1$(if ($OhneModPruefung) { ', ohne Mod-Pruefung' }))"
    Start-Process -FilePath $exe -ArgumentList $clientArgs | Out-Null
}

Write-Host ""
Write-Host "Logs  : $(Join-Path $saved "Logs\$hostLog")"
Write-Host "        $(Join-Path $saved "Logs\$clientLog")"
Write-Host "Ende  : beide Fenster schliessen.$(if ($Spielersicht) { ' Danach .\Starte-Koop.ps1 -Aufraeumen (legt Entwickler.txt zurueck).' })"
