# Scale benchmark of the engine (docs/engine/scale.md): builds restta_simbench and prints its table.
#
#   pwsh -File tools/simbench.ps1                                  idle, march, fight with 100 to 5000 units
#   pwsh -File tools/simbench.ps1 -Draw -Scenes fight -Units 1000  also the time of a drawn frame (hidden window)
#
# The game folder comes from -Data, else RESTTA_DATA (tools/local-path.ps1). Run it on an idle machine.
param(
    [string]$Data,
    [string]$Scenes = 'idle,march,fight',
    [string]$Units = '100,500,1000,2000,5000',
    [switch]$Draw,
    [string]$Out,
    [int]$TimeoutMin = 60
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root 'build'
if (-not $Data) { $Data = & (Join-Path $PSScriptRoot 'local-path.ps1') RESTTA_DATA }
if (-not $Data) { Write-Host 'Game folder missing (-Data or RESTTA_DATA)'; exit 1 }
if (-not $Out) { $Out = Join-Path $build 'simbench.md' }

if (-not (Test-Path (Join-Path $build 'CMakeCache.txt'))) {
    cmake -S $root -B $build -G 'Visual Studio 17 2022' -A Win32
    if ($LASTEXITCODE) { exit 1 }
}
cmake --build $build --config Release --parallel 4 --target restta_simbench
if ($LASTEXITCODE) { exit 1 }

$env:RESTTA_BACKGROUND = '1'
$arguments = @('--data', "`"$Data`"", '--out', "`"$Out`"", '--scenes', $Scenes, '--units', $Units)
if ($Draw) { $arguments += '--draw' }
$process = Start-Process -FilePath (Join-Path $build 'Release/restta_simbench.exe') -ArgumentList $arguments -PassThru
if (-not $process.WaitForExit($TimeoutMin * 60000)) {
    $process.Kill()
    Write-Host "No result after $TimeoutMin minutes, stopped."
    exit 1
}
Get-Content -LiteralPath $Out
exit $process.ExitCode
