# Saat-Messung des Autopiloten (Handbuch 30, docs/autopilot.md Abschnitt 10): dieselbe Route mit mehreren Saaten, je im
# Hintergrund und kopflos, mit Zeitgrenze; Tabelle mit Siegen, Exit-Codes und Hilfen je Saat. Die Arbeit macht
# tools/autopilot.py (Standardbibliothek, Tests: tools/test_autopilot.py).
#   pwsh -File tools/autopilot.ps1 -Data <Spielordner> -Seeds 1..8
#   pwsh -File tools/autopilot.ps1 -Seed 5                     eine Saat (wie -Seeds 5)
#   pwsh -File tools/autopilot.ps1 -Seeds 1,2,5 -From 02 -To 03 -Ticks 200000
#   pwsh -File tools/autopilot.ps1 -Seeds 1..3 -DryRun        nur die Kommandozeilen zeigen
#   pwsh -File tools/autopilot.ps1 -Seed 1 -ViaLauncher       Programmstart über restta-launcher.exe -play (neben -Exe)
# -Seeds: "1..8", "1-8", "1,2,5" oder gemischt. -Ticks ist die Grenze je Lauf (Logikticks), -TimeoutSec nur eine Wache
# gegen Hänger. -Jobs Saaten laufen nebeneinander
# (Vorgabe RESTTA_JOBS oder 3). Ausgaben unter -Out (Vorgabe work/autopilot).
# Exitcode 0: jede Saat läuft durch oder endet an einer bekannten Lücke (Zeile gap); sonst 1.
param(
	[string]$Exe = (Join-Path $PSScriptRoot '..\build\Release\restta.exe'),
	[string]$Data = $env:RESTTA_DATA,
	[string]$Script = (Join-Path $PSScriptRoot '..\tests\playthrough'),
	[string]$Seeds = '1-8',
	[int]$Seed = 0,
	[int]$Ticks = 300000,
	[int]$TimeoutSec = 3600,
	[int]$Jobs = 0,
	[string]$From = '',
	[string]$To = '',
	[switch]$ProbeGaps,
	[switch]$ViaLauncher,
	[string]$Out = (Join-Path $PSScriptRoot '..\work\autopilot'),
	[switch]$DryRun
)
$ErrorActionPreference = 'Stop'
if ($Seed -gt 0) { $Seeds = "$Seed" }
$list = @('--exe', $Exe, '--script', $Script, '--seeds', ($Seeds -replace '\.\.', '-'), '--ticks', "$Ticks",
	'--timeout-s', "$TimeoutSec", '--out', $Out)
if ($Data) { $list += @('--data', $Data) }
if ($From) { $list += @('--from', $From) }
if ($To) { $list += @('--to', $To) }
if ($ProbeGaps) { $list += '--probe-gaps' }
if ($ViaLauncher) { $list += '--via-launcher' }
if ($DryRun) { $list += '--dry-run' }
if ($Jobs -gt 0) { $list += @('--jobs', "$Jobs") }
& uv run --no-project python -I (Join-Path $PSScriptRoot 'autopilot.py') @list
exit $LASTEXITCODE
