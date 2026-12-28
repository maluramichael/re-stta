# Kopflose Skripttests der Engine (Paket w9-zeitraffer, Entscheidungen 13.42 und 13.43, Handbuch 29).
#
#   pwsh -File tools/simtests.ps1 -Exe build/Release/restta.exe -Data <Spielordner> [-Only teil] [-TimeoutSec n] [-Jobs n]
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
# -Jobs: runs side by side, default RESTTA_JOBS or 3, 1 = one after another; the slowest scripts start first. Every run
# writes only into its own folder (--log), so several can also share one exe.
param(
    [string]$Exe = (Join-Path $PSScriptRoot '..\build\Release\restta.exe'),
    [string]$Data = $env:RESTTA_DATA,
    [string]$Only = '',
    [string]$Names = '',
    [int]$TimeoutSec = 900,
    [int]$Jobs = 0
)

$ErrorActionPreference = 'Stop'
if ($Jobs -lt 1) { $Jobs = if ($env:RESTTA_JOBS) { [Math]::Max(1, [int]$env:RESTTA_JOBS) } else { 3 } }
[Console]::OutputEncoding = [Text.Encoding]::UTF8
if (-not (Test-Path -LiteralPath $Exe)) { Write-Host "Exe fehlt: $Exe"; exit 1 }
if (-not $Data -or -not (Test-Path -LiteralPath $Data)) { Write-Host 'Spielordner fehlt (-Data oder RESTTA_DATA)'; exit 1 }
$Exe = (Resolve-Path -LiteralPath $Exe).Path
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

function Start-Run([IO.FileInfo]$script, $header, [string]$mode, [string]$dir) {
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
    $list = @('nomovies', '--data', $Data, '--settings', $ini, '--log', (Join-Path $dir 'restta.log'), '--background', '--nosound') +
        @($mode -split '\s+') + @($header.Args) + @('--script', $copy)
    foreach ($a in $list) { $psi.ArgumentList.Add($a) }

    $watch = [Diagnostics.Stopwatch]::StartNew()
    $process = [Diagnostics.Process]::Start($psi)
    try { $process.PriorityClass = 'BelowNormal' } catch {}  # whoever uses the machine comes first
    return @{ Process = $process; Watch = $watch; Dir = $dir }
}

function Complete-Run($run) {
    $process = $run.Process
    $dir = $run.Dir
    $result = @{ Exit = $null; Seconds = 0.0; Speed = ''; Hashes = @(); Error = '' }
    if (-not $process.HasExited) {
        $process.Kill()
        $result.Error = "Abbruch nach $TimeoutSec s"
    }
    $process.WaitForExit()
    $result.Exit = $process.ExitCode
    $result.Seconds = [Math]::Round(($process.ExitTime - $process.StartTime).TotalSeconds, 1)
    $log = Join-Path $dir 'restta.log'
    if (Test-Path -LiteralPath $log) {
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

$clock = [Diagnostics.Stopwatch]::StartNew()
$rows = [ordered]@{}  # script name (and run) -> table row, in the order of the scripts
$runs = @()
$failed = 0
function Add-Row($name, $mode, $exit, $seconds, $speed, $verdict) {
    $rows["$name|$mode"] = [pscustomobject]@{ Skript = $name; Lauf = $mode; Exit = $exit; Sekunden = $seconds; Spielzeit = $speed; Ergebnis = $verdict }
}
foreach ($script in $scripts) {
    $header = Get-ScriptHeader $script.FullName
    if (-not $Only -and $script.Name -match '-sieg\.txt$' -and -not $header.Headless) {
        Add-Row $script.BaseName '-' '-' '-' '' 'übersprungen: Kopf nennt --headless nicht'
        continue
    }
    if (-not $Only -and $header.Draft) {
        Add-Row $script.BaseName '-' '-' '-' '' "übersprungen: Entwurf, $($header.Draft)"
        continue
    }
    if ($header.Args -contains '--dev') {
        Add-Row $script.BaseName '-' '-' '-' '' 'FEHLER: --dev ist in Prüfläufen nicht erlaubt'
        $failed++
        continue
    }
    $modes = if ($header.Compare.Count -gt 0) { $header.Compare } else { @('--headless --speed 0') }
    $index = 0
    foreach ($mode in $modes) {
        $index++
        Add-Row $script.BaseName $mode '' '' '' ''
        $runs += @{ Script = $script; Header = $header; Mode = $mode; Dir = (Join-Path $out "$($script.BaseName)-$index") }
    }
}

# The longest first: otherwise it starts last and the others wait for it. Measured, the rest is short and alike.
$slowest = @('kampagne-c1-sieg', 'determinismus-c1m2')
$queue = [Collections.Generic.Queue[object]]::new()
$runs | Sort-Object -Stable { $at = $slowest.IndexOf($_.Script.BaseName); if ($at -lt 0) { $slowest.Count } else { $at } } |
    ForEach-Object { $queue.Enqueue($_) }

$active = [Collections.Generic.List[object]]::new()
while ($queue.Count -gt 0 -or $active.Count -gt 0) {
    while ($queue.Count -gt 0 -and $active.Count -lt $Jobs) {
        $next = $queue.Dequeue()
        $next.Run = Start-Run $next.Script $next.Header $next.Mode $next.Dir
        $active.Add($next)
    }
    Start-Sleep -Milliseconds 100
    foreach ($done in @($active | Where-Object { $_.Run.Process.HasExited -or $_.Run.Watch.Elapsed.TotalSeconds -gt $TimeoutSec })) {
        $done.Result = Complete-Run $done.Run
        [void]$active.Remove($done)
    }
}

# Judged in the order of the scripts: the first run of a comparison is the reference of the others.
$reference = @{}
foreach ($run in $runs) {
    $script = $run.Script
    $header = $run.Header
    $result = $run.Result
    $verdict = 'ok'
    if ($result.Exit -ne 0 -or $result.Error) {
        $verdict = "FEHLER: Exit $($result.Exit) $($result.Error)".TrimEnd()
    }
    elseif ($script.BaseName -like '*-sieg' -and ($outcome = Get-MissionFailure $run.Dir)) {
        $verdict = "FEHLER: $outcome"
    }
    elseif ($header.Compare.Count -gt 0) {
        $values = @($result.Hashes | Where-Object { $_ -like 'simhash:*' })
        $first = $reference[$script.BaseName]
        if ($values.Count -eq 0 -or $values -contains 'simhash: 0000000000000000') {
            $verdict = 'FEHLER: keine simhash-Werte'
        }
        elseif ($null -eq $first) {
            $reference[$script.BaseName] = $result.Hashes
            $verdict = "ok, $($values.Count) simhash-Werte"
        }
        elseif (($first -join "`n") -ne ($result.Hashes -join "`n")) {
            $at = 0
            while ($at -lt [Math]::Min($first.Count, $result.Hashes.Count) -and $first[$at] -eq $result.Hashes[$at]) { $at++ }
            $verdict = "FEHLER: weicht ab (Zeile $($at + 1): '$($first[$at])' gegen '$($result.Hashes[$at])')"
        }
        else { $verdict = "ok, gleich wie Lauf 1 ($($values.Count) Werte)" }
    }
    if ($verdict.StartsWith('FEHLER')) { $failed++ }
    Add-Row $script.BaseName $run.Mode $result.Exit $result.Seconds $result.Speed $verdict
}

$rows.Values | Format-Table -AutoSize -Wrap | Out-String -Width 220 | Write-Host
Write-Host "Ausgaben: $out"
Write-Host "$($runs.Count) Läufe, $Jobs nebeneinander: $([Math]::Round($clock.Elapsed.TotalSeconds)) s"
if ($runs.Count -eq 0) { Write-Host 'Kein Skript gelaufen'; exit 1 }
if ($failed -gt 0) { Write-Host "$failed Fehler"; exit 1 }
Write-Host "$($runs.Count) Läufe ok"
exit 0
