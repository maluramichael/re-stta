# Kopflose Skripttests der Engine (Paket w9-zeitraffer, Entscheidungen 13.42 und 13.43, Handbuch 29).
#
#   pwsh -File tools/simtests.ps1 -Exe build/Release/restta.exe -Data <Spielordner> [-Only teil] [-TimeoutSec n]
#
# Läuft: tools/restta-scripts/determinismus*.txt, gefecht-*.txt, kampagne-*-sieg.txt und c<K>m<E>*-sieg.txt, deren Kopf
# "--headless" nennt.
# With -Names a,b: exactly these scripts of the folder (tools/affected.py).
# Mit -Only: alle Skripte des Ordners, deren Name den Text enthält. Jeder Lauf ist unsichtbar bzw. im Hintergrund, ohne
# Ton, mit eigener restta.ini in einem frischen Ordner unter dem Temp-Ordner; shot-Pfade mit "~/" oder unter dem
# Benutzerordner zeigen ebenfalls dorthin, damit Prüfläufe keine vorhandenen Bilder überschreiben. Der Ordner bleibt
# stehen (Ausgabe, Log, Bilder).
#
# Kopfzeilen eines Skripts (Kommentare vor dem ersten Befehl):
#   # simtests: <Schalter>      Schalter dieses Skripts, z.B. --mission C1M2 --seed 1. Ohne die Zeile gelten --mission
#                               und --seed, wie sie irgendwo im Kopf stehen.
#   # entwurf: <Grund>          the script has never won its mission: without -Only it is listed as skipped.
#   # vergleich: <Schalter>     mehrfach: je Zeile ein Lauf mit diesen Schaltern (statt --headless --speed 0); alle
#                               Läufe müssen dieselbe Folge der simhash-Werte und ihrer Ticks ausgeben.
#   # auflösung: BxH            Auflösung in der restta.ini. Ohne die Zeile gilt "Width=B ... Height=H" aus dem Kopf,
#                               sonst 640x480 (Prüfläufe hängen nie an der Auflösung des Rechners).
# Exit-Code 0: alles gut; 1: ein Lauf oder Vergleich schlug fehl oder nichts zu tun.
# Nicht zwei Läufe derselben Exe gleichzeitig: restta.log liegt neben ihr.
param(
    [string]$Exe = (Join-Path $PSScriptRoot '..\build\Release\restta.exe'),
    [string]$Data = $env:RESTTA_DATA,
    [string]$Only = '',
    [string]$Names = '',
    [int]$TimeoutSec = 900
)

$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [Text.Encoding]::UTF8
if (-not (Test-Path -LiteralPath $Exe)) { Write-Host "Exe fehlt: $Exe"; exit 1 }
if (-not $Data -or -not (Test-Path -LiteralPath $Data)) { Write-Host 'Spielordner fehlt (-Data oder RESTTA_DATA)'; exit 1 }
$Exe = (Resolve-Path -LiteralPath $Exe).Path
$log = Join-Path (Split-Path -Parent $Exe) 'restta.log'
$scriptDir = Join-Path $PSScriptRoot 'restta-scripts'
$out = Join-Path ([IO.Path]::GetTempPath()) ('restta-simtests-' + (Get-Date -Format 'yyyyMMdd-HHmmss') + "-$PID")

function Get-ScriptHeader([string]$path) {
    $lines = @()
    foreach ($line in Get-Content -LiteralPath $path -Encoding utf8) {
        if ($line.Trim() -ne '' -and -not $line.TrimStart().StartsWith('#')) { break }
        $lines += $line
    }
    $header = @{ Args = $null; Compare = @(); Size = $null; Headless = $false; Draft = $null }
    foreach ($line in $lines) {
        if ($line -match '^#\s*entwurf:\s*(.+)$') { $header.Draft = $Matches[1].Trim() }
        elseif ($line -match '^#\s*simtests:\s*(.+)$') { $header.Args = @($Matches[1].Trim() -split '\s+') }
        elseif ($line -match '^#\s*vergleich:\s*(.+)$') { $header.Compare += $Matches[1].Trim() }
        elseif ($line -match '^#\s*auflösung:\s*(\d+)x(\d+)') { $header.Size = @($Matches[1], $Matches[2]) }
    }
    $text = $lines -join "`n"
    $header.Headless = $text -match '--headless'
    if ($null -eq $header.Size) {
        $header.Size = if ($text -match 'Width=(\d+).*?Height=(\d+)') { @($Matches[1], $Matches[2]) } else { @('640', '480') }
    }
    if ($null -eq $header.Args) {
        $header.Args = @()
        if ($text -match '--mission\s+([A-Za-z0-9_]+)') { $header.Args += '--mission', $Matches[1] }
        if ($text -match '--seed\s+(\d+)') { $header.Args += '--seed', $Matches[1] }
    }
    return $header
}

function Invoke-Run([IO.FileInfo]$script, $header, [string]$mode, [string]$dir) {
    New-Item -ItemType Directory -Force -Path $dir | Out-Null
    # Kopie des Skripts: shot-Pfade unter dem Benutzerordner werden zu "~/" (also hierher), ihre Ordner angelegt.
    $homes = [regex]::Escape(($env:USERPROFILE -replace '\\', '/')).Replace('/', '[/\\]')
    $lines = foreach ($line in Get-Content -LiteralPath $script.FullName -Encoding utf8) {
        if ($line -match '^\s*shot\s') {
            $line = $line -replace "(?i)$homes(?=[/\\])", '~'
            if ($line -match '^\s*shot\s+"?~[/\\](.+?)"?\s*$') {
                New-Item -ItemType Directory -Force -Path (Split-Path -Parent (Join-Path $dir $Matches[1])) | Out-Null
            }
        }
        $line
    }
    $copy = Join-Path $dir $script.Name
    Set-Content -LiteralPath $copy -Encoding utf8NoBOM -Value $lines
    $ini = Join-Path $dir 'restta.ini'
    Set-Content -LiteralPath $ini -Encoding utf8NoBOM -Value @('[Display]', "Width=$($header.Size[0])", "Height=$($header.Size[1])")

    $psi = [Diagnostics.ProcessStartInfo]::new($Exe)
    $psi.UseShellExecute = $false
    $psi.WorkingDirectory = $dir
    $psi.Environment['USERPROFILE'] = $dir
    $list = @('nomovies', '--data', $Data, '--settings', $ini, '--background', '--nosound') +
        @($mode -split '\s+') + @($header.Args) + @('--script', $copy)
    foreach ($a in $list) { $psi.ArgumentList.Add($a) }

    if (Test-Path -LiteralPath $log) { Remove-Item -LiteralPath $log -Force }
    $watch = [Diagnostics.Stopwatch]::StartNew()
    $process = [Diagnostics.Process]::Start($psi)
    $result = @{ Exit = $null; Seconds = 0.0; Speed = ''; Hashes = @(); Error = '' }
    if (-not $process.WaitForExit($TimeoutSec * 1000)) {
        $process.Kill()
        $process.WaitForExit()
        $result.Error = "Abbruch nach $TimeoutSec s"
    }
    $result.Exit = $process.ExitCode
    $result.Seconds = [Math]::Round($watch.Elapsed.TotalSeconds, 1)
    if (Test-Path -LiteralPath $log) {
        Copy-Item -LiteralPath $log -Destination (Join-Path $dir 'restta.log')
        $line = Get-Content -LiteralPath $log -Encoding utf8 | Where-Object { $_ -match 'Spielzeit in' } | Select-Object -Last 1
        if ($line -match 'Speed-Modus:\s*(.+)$') { $result.Speed = $Matches[1] }
    }
    $debug = Join-Path $dir 'debug_out.txt'
    if (Test-Path -LiteralPath $debug) {
        $lines = @(Get-Content -LiteralPath $debug -Encoding utf8)
        $result.Hashes = @($lines | Where-Object { $_ -match '^(simhash: [0-9a-f]{16}|tick: \d+)$' })
        if (-not $result.Error) {
            $first = $lines | Where-Object { $_ -match '^FEHLER:' } | Select-Object -First 1
            if ($first) { $result.Error = $first -replace '^FEHLER:\s*', '' }
        }
    }
    return $result
}

# Ein Sieg-Skript kann mit Exit 0 enden, obwohl der Einsatz verloren ist (quit 0 am Ende, waitfor log trifft frühere
# Zeilen): es zählt nur, wenn im Log ein Einsatz gewonnen und keiner verloren wurde.
function Get-MissionFailure([string]$dir) {
    $outcomes = @(Get-Content -LiteralPath (Join-Path $dir 'restta.log') -Encoding utf8 | Where-Object { $_ -match 'Ausgang (gewonnen|verloren) \(' })
    $lost = $outcomes | Where-Object { $_ -match 'Ausgang verloren \((.+)\)' } | Select-Object -First 1
    if ($lost) { return "verloren ($($lost -replace '.*Ausgang verloren \((.+)\).*', '$1'))" }
    if ($outcomes.Count -eq 0) { return 'kein Einsatz gewonnen' }
}

$all = @(Get-ChildItem -LiteralPath $scriptDir -Filter '*.txt' | Sort-Object Name)
if ($Only) { $scripts = @($all | Where-Object { $_.BaseName -like "*$Only*" }) }
elseif ($Names) {
    $wanted = @($Names -split ',')
    $scripts = @($all | Where-Object { $wanted -contains $_.BaseName })
    if ($scripts.Count -ne $wanted.Count) { Write-Host "Skript fehlt: $Names"; exit 1 }
}
else { $scripts = @($all | Where-Object { $_.Name -match '^(determinismus.*|gefecht-.*|kampagne-.*-sieg|c\dm\d[a-z]?.*-sieg)\.txt$' }) }

$rows = @()
$failed = 0
$ran = 0
foreach ($script in $scripts) {
    $header = Get-ScriptHeader $script.FullName
    if (-not $Only -and $script.Name -match '-sieg\.txt$' -and -not $header.Headless) {
        $rows += [pscustomobject]@{ Skript = $script.BaseName; Lauf = '-'; Exit = '-'; Sekunden = '-'; Spielzeit = ''; Ergebnis = 'übersprungen: Kopf nennt --headless nicht' }
        continue
    }
    if (-not $Only -and $header.Draft) {
        $rows += [pscustomobject]@{ Skript = $script.BaseName; Lauf = '-'; Exit = '-'; Sekunden = '-'; Spielzeit = ''; Ergebnis = "übersprungen: Entwurf, $($header.Draft)" }
        continue
    }
    if ($header.Args -contains '--dev') {
        $rows += [pscustomobject]@{ Skript = $script.BaseName; Lauf = '-'; Exit = '-'; Sekunden = '-'; Spielzeit = ''; Ergebnis = 'FEHLER: --dev ist in Prüfläufen nicht erlaubt' }
        $failed++
        continue
    }
    $modes = if ($header.Compare.Count -gt 0) { $header.Compare } else { @('--headless --speed 0') }
    $reference = $null
    $index = 0
    foreach ($mode in $modes) {
        $index++
        $ran++
        $result = Invoke-Run $script $header $mode (Join-Path $out "$($script.BaseName)-$index")
        $verdict = 'ok'
        if ($result.Exit -ne 0 -or $result.Error) {
            $verdict = "FEHLER: Exit $($result.Exit) $($result.Error)".TrimEnd()
        }
        elseif ($script.BaseName -like '*-sieg' -and ($outcome = Get-MissionFailure (Join-Path $out "$($script.BaseName)-$index"))) {
            $verdict = "FEHLER: $outcome"
        }
        elseif ($header.Compare.Count -gt 0) {
            $values = @($result.Hashes | Where-Object { $_ -like 'simhash:*' })
            if ($values.Count -eq 0 -or $values -contains 'simhash: 0000000000000000') {
                $verdict = 'FEHLER: keine simhash-Werte'
            }
            elseif ($null -eq $reference) {
                $reference = $result.Hashes
                $verdict = "ok, $($values.Count) simhash-Werte"
            }
            elseif (($reference -join "`n") -ne ($result.Hashes -join "`n")) {
                $at = 0
                while ($at -lt [Math]::Min($reference.Count, $result.Hashes.Count) -and $reference[$at] -eq $result.Hashes[$at]) { $at++ }
                $verdict = "FEHLER: weicht ab (Zeile $($at + 1): '$($reference[$at])' gegen '$($result.Hashes[$at])')"
            }
            else { $verdict = "ok, gleich wie Lauf 1 ($($values.Count) Werte)" }
        }
        if ($verdict.StartsWith('FEHLER')) { $failed++ }
        $rows += [pscustomobject]@{ Skript = $script.BaseName; Lauf = $mode; Exit = $result.Exit; Sekunden = $result.Seconds; Spielzeit = $result.Speed; Ergebnis = $verdict }
    }
}

$rows | Format-Table -AutoSize -Wrap | Out-String -Width 220 | Write-Host
Write-Host "Ausgaben: $out"
if ($ran -eq 0) { Write-Host 'Kein Skript gelaufen'; exit 1 }
if ($failed -gt 0) { Write-Host "$failed Fehler"; exit 1 }
Write-Host "$ran Läufe ok"
exit 0
