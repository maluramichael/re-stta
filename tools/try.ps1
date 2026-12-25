# Frisch Gebautes gezielt anspielen (Handbuch 29, Karte #3753): startet die Engine direkt an der Stelle, die gemeint ist.
#   pwsh -File tools/try.ps1                    Liste der Stellen
#   pwsh -File tools/try.ps1 c1m7               Fenster, Einsatz C1M7 (nimmt den Fokus wie ein normaler Start)
#   pwsh -File tools/try.ps1 c1m7 -Shot 600     unsichtbar (Hintergrund), Bild nach 600 Bildern unter work/try/
#   pwsh -File tools/try.ps1 alle -Shot 300     jede Stelle der Reihe nach, je ein Bild
#   pwsh -File tools/try.ps1 c1m2 -Seed 5       feste Saat des Zufalls
# Pro neuem Merkmal eine Zeile in $stellen: Name, Argumente der Engine. Spieldaten: -Data, RESTTA_DATA oder .local/paths.env.
param(
	[Parameter(Position = 0)][string]$Was = '',
	[string]$Exe = (Join-Path $PSScriptRoot '..\build\Release\restta.exe'),
	[string]$Data = (& (Join-Path $PSScriptRoot 'local-path.ps1') RESTTA_DATA),
	[int]$Shot = 0,
	[int]$Seed = 0,
	[string]$Out = (Join-Path $PSScriptRoot '..\work\try')
)
$ErrorActionPreference = 'Stop'
$skripte = Join-Path $PSScriptRoot 'restta-scripts'
$stellen = [ordered]@{
	'menue'    = @()
	'c1m1a'    = @('--mission', 'C1M1A')
	'c1m2'     = @('--mission', 'C1M2')
	'c1m3'     = @('--mission', 'C1M3')
	'c1m4'     = @('--mission', 'C1M4')
	'c1m5'     = @('--mission', 'C1M5')
	'c1m6'     = @('--mission', 'C1M6')
	'c1m7'     = @('--mission', 'C1M7')
	'c2m1'     = @('--mission', 'C2M1')
	'c2m2'     = @('--mission', 'C2M2')
	'c2m3'     = @('--mission', 'C2M3')
	'kampagne' = @('--script', (Join-Path $skripte 'kampagne-c1.txt'))
}
if (-not $Was -or ($Was -ne 'alle' -and -not $stellen.Contains($Was))) {
	if ($Was) { Write-Host "Unbekannte Stelle '$Was'." }
	Write-Host ('Stellen: ' + (($stellen.Keys + 'alle') -join ', '))
	exit ([int][bool]$Was)
}
if (-not $Data) { throw 'No game folder: pass -Data, or set RESTTA_DATA or .local/paths.env' }
$namen = if ($Was -eq 'alle') { @($stellen.Keys) } else { @($Was) }
New-Item -ItemType Directory -Force $Out | Out-Null
foreach ($n in $namen) {
	$a = @('--data', $Data, '--settings', (Join-Path $Out 'restta.ini')) + $stellen[$n]
	if ($Seed) { $a += @('--seed', $Seed) }
	if ($Shot) {
		# Das Bild landet als restta_shot_<BILD>.png neben der Exe (app/screenshot.h), danach geht es nach $Out.
		$a += @('--background', '--nosound', '--frames', ($Shot + 2), '--shot', $Shot)
	}
	Write-Host "== $n"
	if ($Shot) {
		$p = Start-Process -FilePath $Exe -ArgumentList $a -WorkingDirectory $Data -PassThru -NoNewWindow
		if (-not $p.WaitForExit(120000)) { $p.Kill(); Write-Host 'Zeitgrenze (120 s), beendet' }
		$roh = Join-Path (Split-Path $Exe) "restta_shot_$Shot.png"
		if (Test-Path $roh) { Move-Item $roh (Join-Path $Out "$n.png") -Force; Write-Host (Join-Path $Out "$n.png") }
		else { Write-Host 'kein Bild entstanden' }
	}
	else {
		& $Exe @a
	}
}
