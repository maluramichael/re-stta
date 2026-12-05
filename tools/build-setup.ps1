# Baut stta.exe, stta-re.dll, D3D.dll, die eigene Engine und restta-setup.exe mit Versionsnummer und lässt alle Tests
# laufen, die ohne Spieldaten gehen. Derselbe Ablauf wie in .github/workflows/build.yml, damit lokal und auf GitHub
# dasselbe Setup entsteht.
#   pwsh -File tools/build-setup.ps1 [-Version 0.3.0]
# Vorlage: re-playbook/templates/tools/build-setup.ps1 (HANDBUCH.md Abschnitt 13). Angepasst: CMake direkt statt
# tools/build.ps1, Toolset v143 (der Hook-Weg braucht kein v141_xp, die XP-Thunks stecken in src/xp), Tests per ctest.
#
# Fremde Teile des Setups (docs/installer.md): die Deltas des Community-Patches auf den Nvidia-Stand und DDraw.dll und
# D3DImm.dll aus dgVoodoo 2.87.6. Lokal aus den Ordnern der Community-Patch-Arbeit (nur lesen), sonst (GitHub) aus den
# Releases geladen und per SHA256 geprüft; beide Zips sind byte-gleich mit den lokalen Dateien (geprüft 05.12.2026).
# Spieldaten: re_tests und test_patchcore brauchen keine, die Engine-Tests überspringen ihre Datenfälle ohne
# RESTTA_DATA. Die Zusatztexte liest das Setup beim Installieren aus der Exe des Spielers (setup.c locale_file).
# Ohne -Version bleibt die zuletzt gesetzte Versionsnummer im CMake-Cache stehen.
param([string]$Version = "")
$ErrorActionPreference = "Stop"

# Projekt
$Setup = "build/src/setup/Release/restta-setup.exe"
$BackgroundEnv = "STTA_RE_BACKGROUND"
$Deps = @(
	@{ Var = "RESTTA_SETUP_DELTAS"; Local = "D:/development/projects/re/stta-community-patch/build/package/data"; Probe = "11-StarshipTroopers.exe.dlt"
	   Url = "https://github.com/maluramichael/stta-community-patch/releases/download/v0.2.0/sttafix-0.2.0.zip"
	   Sha = "463eff2b55f546dbf2b5055910731075cf50a6a8fa3073671f411d1762e01dd5"; Sub = "data" },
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
	# Zusatztexte (docs/locale.md): auf GitHub aus dem Secret RESTTA_LOCALE_B64 (Base64 von stta-re-locale.txt, nicht
	# im Repo, Entscheidung Michael 05.12.2026), lokal aus dem Spielordner (Standard von RESTTA_SETUP_LOCALE).
	if ($env:RESTTA_LOCALE_B64) {
		$locale = Join-Path $repo ".local/stta-re-locale.txt"
		New-Item -ItemType Directory -Force (Split-Path $locale) | Out-Null
		[IO.File]::WriteAllBytes($locale, [Convert]::FromBase64String($env:RESTTA_LOCALE_B64))
		$cfg += "-DRESTTA_SETUP_LOCALE=$($locale -replace '\\', '/')"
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
