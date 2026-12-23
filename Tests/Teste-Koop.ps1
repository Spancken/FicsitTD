<#
.SYNOPSIS
  FicsitTD-Selbsttest im Koop: Paare aus Host- und Mitspieler-Plan nacheinander mit zwei Instanzen auf diesem Rechner
  (Starte-Koop.ps1), Logs und Fotos je Lauf ablegen, Sammelbericht schreiben. Pruefstufe G2 "Paket Koop" (Release-Prozess).
.EXAMPLE
  .\Teste-Koop.ps1                      # Paket Koop (Pakete\Koop.json)
  .\Teste-Koop.ps1 -Paket Koop -Nur 2   # nur das zweite Paar
.NOTES
  30.11.2026 aus dem Hilfsskript der Testfenster 3 bis 6 uebernommen. Das Spiel darf vorher nicht laufen, Steam muss laufen.
  Fertig ist ein Lauf, wenn der HOST seinen Plan beendet hat (Testfenster 4: der Mitspieler war zuerst fertig).
#>
param(
    [string] $Paket = "Koop",
    [int] $Nur = 0,
    [string] $Berichte = "D:\OneDrive\Claude\Claude Modding\Satisfactory\Testberichte"
)
$ErrorActionPreference = "Stop"
$hier = Split-Path -Parent $MyInvocation.MyCommand.Path
$saved = Join-Path $env:LOCALAPPDATA "FactoryGame\Saved"
$bilder = Join-Path $saved "FicsitTD\Autotest\Bilder"
$name = "FactoryGameSteam-Win64-Shipping"
if (Get-Process $name -ErrorAction SilentlyContinue) { throw "Das Spiel laeuft noch." }
$paketDaten = Get-Content (Join-Path $hier "Pakete\$Paket.json") -Raw -Encoding UTF8 | ConvertFrom-Json
$stempel = Get-Date -Format "yyyy-MM-dd_HHmm"
$ziel = Join-Path $Berichte "${stempel}_$Paket"
New-Item -ItemType Directory -Force (Join-Path $ziel "Logs") | Out-Null
$zeilen = @("# Koop-Testbericht $Paket", "", "Start $(Get-Date -Format 'dd.MM.yyyy HH:mm'), je Paar zwei Instanzen auf diesem Rechner (Starte-Koop.ps1).", "",
    "| Lauf | Host | Mitspieler | Sprache Mitspieler | Host OK/Fehler | Mitspieler OK/Fehler | Warnungen | Abstuerze |", "|---|---|---|---|---|---|---|---|")
$gesamtFehler = 0
$nr = 0
foreach ($paar in $paketDaten.Paare) {
    $nr++
    if ($Nur -gt 0 -and $Nur -ne $nr) { continue }
    $start = Get-Date
    $arg = @{ OhneModPruefung = $true; HostPlan = $paar.Host; ClientPlan = $paar.Client }
    if ($paar.SpracheClient) { $arg.SpracheClient = $paar.SpracheClient }
    if ($paar.Spielstand) { $arg.Spielstand = $paar.Spielstand }   # 22.12.: eigener Testspielstand je Paar (Karte-Koop)
    Write-Host "==== Lauf ${nr}: $($paar.Host) / $($paar.Client) $(if ($paar.SpracheClient) { "(Mitspieler $($paar.SpracheClient))" })"
    & (Join-Path $hier "Starte-Koop.ps1") @arg | Out-Host
    $max = if ($paar.MaxMinuten) { [int]$paar.MaxMinuten } else { 30 }
    $gesehen = $false
    while (((Get-Date) - $start).TotalMinutes -lt $max) {
        Start-Sleep 10
        $n = @(Get-Process $name -ErrorAction SilentlyContinue).Count
        if ($n -ge 2) { $gesehen = $true }
        $hostLog = Join-Path $saved "Logs\Koop_Host.log"
        $hostFertig = (Test-Path $hostLog) -and [bool](Select-String -Path $hostLog -Pattern "Autotest-Paket fertig|Fatal error|Critical error" -Quiet)
        if ($gesehen -and ($n -eq 0 -or $hostFertig)) { break }
        if (-not $gesehen -and $n -eq 0 -and ((Get-Date) - $start).TotalMinutes -gt 3) { break }
    }
    Write-Host "== Wartezeit $([int]((Get-Date) - $start).TotalSeconds) s, beide Instanzen gesehen: $gesehen"
    Start-Sleep 40
    $rest = @(Get-Process $name -ErrorAction SilentlyContinue)
    if ($rest.Count) { Write-Host "== beende $($rest.Count) uebrige Instanz(en)"; $rest | Stop-Process -Force; Start-Sleep 5 }
    $werte = @{}
    $warnSumme = 0
    $absturzSumme = 0
    foreach ($seite in "Host", "Client") {
        $quelle = Join-Path $saved "Logs\Koop_$seite.log"
        $ablage = Join-Path $ziel "Logs\Lauf${nr}_$seite.log"
        if (-not (Test-Path $quelle)) { $werte[$seite] = "Log fehlt"; $gesamtFehler++; continue }
        Copy-Item $quelle $ablage -Force
        $log = Get-Content $ablage -Encoding UTF8
        $ok = @($log | Where-Object { $_ -match "LogFicsitTD: Autotest OK:" }).Count
        $fehler = @($log | Where-Object { $_ -match "LogFicsitTD: Autotest FEHLER" })
        $fertig = [bool]($log | Where-Object { $_ -match "Autotest-Paket fertig" })
        $warnSumme += @($log | Where-Object { $_ -match "LogFicsitTD: (Warning|Error):" }).Count
        $absturzSumme += @($log | Where-Object { $_ -match "Fatal error|Unhandled Exception|Assertion failed" }).Count
        $werte[$seite] = "$ok / $($fehler.Count)$(if (-not $fertig) { ' (nicht fertig)' })"
        if ($fehler.Count -gt 0 -or -not $fertig) { $gesamtFehler++ }
        $fehler | Select-Object -First 5 | ForEach-Object { $t = "   " + ($_ -replace "^\[[^\]]*\]\[[^\]]*\]LogFicsitTD: ", ""); Write-Host $t.Substring(0, [Math]::Min(300, $t.Length)) }
    }
    $gesamtFehler += $absturzSumme
    $zeilen += "| $nr | $($paar.Host) | $($paar.Client) | $(if ($paar.SpracheClient) { $paar.SpracheClient } else { 'wie Host' }) | $($werte['Host']) | $($werte['Client']) | $warnSumme | $absturzSumme |"
    Write-Host "== Lauf ${nr}: Host $($werte['Host']), Mitspieler $($werte['Client']), Warnungen $warnSumme, Abstuerze $absturzSumme"
    # Fotos dieses Laufs als JPG
    Add-Type -AssemblyName System.Drawing
    if (Test-Path $bilder) {
        Get-ChildItem $bilder -Filter *.png | Where-Object { $_.LastWriteTime -ge $start } | ForEach-Object {
            $bild = [System.Drawing.Image]::FromFile($_.FullName)
            try { $bild.Save((Join-Path $ziel ("Lauf${nr}_" + $_.BaseName + ".jpg")), [System.Drawing.Imaging.ImageFormat]::Jpeg) } finally { $bild.Dispose() }
        }
    }
    Start-Sleep 10
}
$ergebnis = if ($gesamtFehler -eq 0) { "**Ergebnis: alles bestanden**" } else { "**Ergebnis: $gesamtFehler Fehler** (Logs je Lauf im Ordner)" }
$zeilen = $zeilen[0..3] + @($ergebnis, "") + $zeilen[4..($zeilen.Count - 1)]
$bericht = "$ziel.md"
[IO.File]::WriteAllLines($bericht, $zeilen, (New-Object Text.UTF8Encoding $true))
Write-Host "== Bericht: $bericht"
Write-Host $ergebnis
exit $(if ($gesamtFehler -eq 0) { 0 } else { 1 })
