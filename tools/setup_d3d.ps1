# Bereitet den Testordner für die eigene D3D.dll vor: prüft, dass dort die Original-D3D.dll des Nvidia-Stands
# liegt (SHA256), sichert sie als D3D.dll.original und legt sie als D3D_orig.dll ab (Ziel der Weiterleitungen).
# Läuft nur einmal etwas, danach meldet es den Stand. Rückweg: D3D.dll.original zurück nach D3D.dll kopieren.
#   pwsh tools/setup_d3d.ps1 [-Dir <game folder>]     without -Dir: STTA_GAME_DIR or .local/paths.env
param([string] $Dir = (& "$PSScriptRoot/local-path.ps1" STTA_GAME_DIR))
if (-not $Dir) { throw 'No game folder: pass -Dir, or set STTA_GAME_DIR or .local/paths.env' }
$want = '47DA49497BE2F0C0688411E01936E530BEEFC0E3284002C22ED639B109168FAA'
$orig = Join-Path $Dir 'D3D_orig.dll'
$backup = Join-Path $Dir 'D3D.dll.original'
$cur = Join-Path $Dir 'D3D.dll'
if (Test-Path $orig) {
    $h = (Get-FileHash $orig).Hash
    if ($h -ne $want) { throw "D3D_orig.dll hat SHA256 $h, erwartet $want" }
    "D3D_orig.dll vorhanden und geprüft"
    return
}
$h = (Get-FileHash $cur).Hash
if ($h -ne $want) { throw "D3D.dll in $Dir ist nicht das Nvidia-Original (SHA256 $h)" }
Copy-Item $cur $backup -ErrorAction Stop
Copy-Item $cur $orig -ErrorAction Stop
"Original gesichert: $backup, Weiterleitungsziel: $orig"
