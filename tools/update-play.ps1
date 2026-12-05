# Bringt die per Setup installierte Spielfassung (Apps-Eintrag "Starship Troopers re-stta", Desktop-Verknüpfung zum
# Launcher) auf den frischen Build: restta-setup.exe /install /quiet über den Ordner, das Setup entfernt erst die
# alte Installation (docs/installer.md). Läuft am Ende von cmake --install, ohne Installation tut es nichts.
#   pwsh tools/update-play.ps1 [-Setup build/src/setup/Release/restta-setup.exe]
# RESTTA_NO_UPDATE_PLAY=1 setzt das aus (Änderungen, die Michael erst lokal sehen soll, bevor sie in seine Installation gehen).
param([string] $Setup = "$PSScriptRoot/../build/src/setup/Release/restta-setup.exe")
if ($env:RESTTA_NO_UPDATE_PLAY) { Write-Host 'update-play: ausgesetzt (RESTTA_NO_UPDATE_PLAY)'; exit 0 }

$keys = 'HKCU:/Software/Microsoft/Windows/CurrentVersion/Uninstall/*', 'HKLM:/Software/WOW6432Node/Microsoft/Windows/CurrentVersion/Uninstall/*'
$dir = Get-ItemProperty $keys -ErrorAction SilentlyContinue | Where-Object DisplayName -eq 'Starship Troopers re-stta' |
    Select-Object -ExpandProperty InstallLocation -First 1
if (-not $dir -or -not (Test-Path "$dir/restta-launcher.exe")) { Write-Host 'update-play: keine Setup-Installation, nichts zu tun'; exit 0 }
if (-not (Test-Path $Setup)) { Write-Warning "update-play: $Setup fehlt"; exit 0 }
$running = Get-Process StarshipTroopers, StarshipTroopers.orig, restta-launcher -ErrorAction SilentlyContinue |
    Where-Object { $_.Path -and $_.Path.StartsWith($dir, 'OrdinalIgnoreCase') }
if ($running) { Write-Warning "update-play: Spiel oder Launcher läuft in $dir, nicht aktualisiert"; exit 0 }
$p = Start-Process -FilePath (Resolve-Path $Setup) -ArgumentList '/install', '/quiet', "`"$dir`"" -Wait -PassThru
if ($p.ExitCode -ne 0) { Write-Warning "update-play: Setup endete mit $($p.ExitCode), Log in $env:TEMP\restta-setup.log"; exit 0 }
Write-Host "update-play: $dir auf dem Stand von $((Get-Item $Setup).LastWriteTime)"
