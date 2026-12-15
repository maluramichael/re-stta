# Baut stta.exe, stta-re.dll, D3D.dll, die eigene Engine und restta-setup.exe mit Versionsnummer und lässt alle Tests
# laufen, die ohne Spieldaten gehen. Derselbe Ablauf wie in .github/workflows/build.yml, damit lokal und auf GitHub
# dasselbe Setup entsteht.
#   pwsh -File tools/build-setup.ps1 [-Version 0.3.0]
# Vorlage: re-playbook/templates/tools/build-setup.ps1 (HANDBUCH.md Abschnitt 13). Angepasst: CMake direkt statt
# tools/build.ps1, Toolset v143 (der Hook-Weg braucht kein v141_xp, die XP-Thunks stecken in src/xp), Tests per ctest.
#
# Fremder Teil des Setups (docs/installer.md): DDraw.dll und D3DImm.dll aus dgVoodoo 2.87.6. Lokal aus dem Ordner der
# Community-Patch-Arbeit (nur lesen), sonst (GitHub) aus dem Release geladen und per SHA256 geprüft. Deltas und Spieltexte
# stecken seit #4031 nicht mehr im Setup: es nimmt nur den Nvidia-Stand des Spielers (docs/setup-inhalt.md).
# Spieldaten: re_tests und test_patchcore brauchen keine, die Engine-Tests überspringen ihre Datenfälle ohne
# RESTTA_DATA.
# Ohne -Version bleibt die zuletzt gesetzte Versionsnummer im CMake-Cache stehen.
param([string]$Version = "")
$ErrorActionPreference = "Stop"

# Projekt
$Setup = "build/src/setup/Release/restta-setup.exe"
$BackgroundEnv = "STTA_RE_BACKGROUND"
$Deps = @(
	@{ Var = "RESTTA_SETUP_DGVOODOO"; Local = "D:/development/projects/re/stta-community-patch/work/dgvoodoo/zip/MS/x86"; Probe = "DDraw.dll"
	   Url = "https://github.com/dege-diosg/dgVoodoo2/releases/download/2.87.6/dgVoodoo2_87_6.zip"
	   Sha = "9afa493396feec7108f42a2d97661eef96bbaac5addf0dfb5cfbc3001cd76a0a"; Sub = "MS/x86" }
)

$repo = Split-Path -Parent $PSScriptRoot
Push-Location $repo
try {
	$cfg = @("-S", ".", "-B", "build", "-G", "Visual Studio 17 2022", "-A", "Win32")
	if ($Version) { $cfg += "-DRESTTA_VERSION=$Version" }
	foreach ($d in $Deps) {
		$dir = $d.Local
		if (-not (Test-Path (Join-Path $dir $d.Probe))) {
			$cache = Join-Path $repo ".local/deps"
			$zip = Join-Path $cache (Split-Path -Leaf $d.Url)
			$out = $zip -replace '\.zip$', ''
			New-Item -ItemType Directory -Force $cache | Out-Null
			if (-not (Test-Path $zip)) { Invoke-WebRequest $d.Url -OutFile $zip }
			$sha = (Get-FileHash $zip -Algorithm SHA256).Hash.ToLower()
			if ($sha -ne $d.Sha) { Remove-Item $zip; throw "$($d.Url): SHA256 $sha statt $($d.Sha)" }
			if (-not (Test-Path $out)) { Expand-Archive $zip -DestinationPath $out }
			$dir = Join-Path $out $d.Sub
			if (-not (Test-Path (Join-Path $dir $d.Probe))) { throw "$($d.Probe) fehlt in $zip ($($d.Sub))" }
		}
		$cfg += "-D$($d.Var)=$($dir -replace '\\', '/')"
	}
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
