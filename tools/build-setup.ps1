# Baut den Nachbau (Referenz), die eigene Engine und restta-setup.exe mit Versionsnummer und lässt alle Tests
# laufen, die ohne Spieldaten gehen. Derselbe Ablauf wie in .github/workflows/build.yml, damit lokal und auf GitHub
# dasselbe Setup entsteht.
#   pwsh -File tools/build-setup.ps1 [-Version 0.3.0]
# Vorlage: re-playbook/templates/tools/build-setup.ps1 (HANDBUCH.md Abschnitt 13). Angepasst: CMake direkt statt
# tools/build.ps1, Toolset v143 (kein v141_xp, die XP-Thunks stecken in src/xp), Tests per ctest.
#
# Das Setup enthält nur eigenen Code (Engine, Launcher, Lizenz): keine Spieldaten und nichts Fremdes (#4031, #5470).
# Spieldaten: re_tests und test_patchcore brauchen keine, die Engine-Tests überspringen ihre Datenfälle ohne
# RESTTA_DATA.
# Ohne -Version bleibt die zuletzt gesetzte Versionsnummer im CMake-Cache stehen.
param([string]$Version = "")
$ErrorActionPreference = "Stop"

# Projekt
$Setup = "build/src/setup/Release/restta-setup.exe"
$BackgroundEnv = "STTA_RE_BACKGROUND"
$repo = Split-Path -Parent $PSScriptRoot
Push-Location $repo
try {
	$cfg = @("-S", ".", "-B", "build", "-G", "Visual Studio 17 2022", "-A", "Win32")
	if ($Version) { $cfg += "-DRESTTA_VERSION=$Version" }
	cmake @cfg
	if ($LASTEXITCODE -ne 0) { throw "cmake (Konfiguration) fehlgeschlagen" }
	cmake --build build --config Release -- /m /v:minimal
	if ($LASTEXITCODE -ne 0) { throw "cmake --build fehlgeschlagen" }
	if (-not (Test-Path $Setup)) { throw "Setup fehlt: $Setup" }

	# Tests im Hintergrundmodus: kein Fenster im Vordergrund, kein Ton (HANDBUCH.md Abschnitte 18 und 22).
	Set-Item "Env:$BackgroundEnv" "1"
	ctest --test-dir build -C Release --output-on-failure
	if ($LASTEXITCODE -ne 0) { throw "Tests fehlgeschlagen" }

	$hash = (Get-FileHash $Setup -Algorithm SHA256).Hash.ToLower()
	Write-Host "Setup $(if ($Version) { $Version } else { '(Version aus dem CMake-Cache)' }): $(Resolve-Path $Setup)"
	Write-Host "SHA256 $hash"
}
finally { Pop-Location }
