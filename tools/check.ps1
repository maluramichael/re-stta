# Prüft den eigenen C++-Code: Format, Lint, Tests mit AddressSanitizer, Leckprüfung (HANDBUCH.md Abschnitt 26).
#   pwsh -File tools/check.ps1                 Format und Lint (geänderte Dateien), Tests mit ASan ohne Spieldaten (Pre-Push)
#   pwsh -File tools/check.ps1 -Full           dazu die Leckprüfung, Tests mit Spieldaten, wenn vorhanden (CI)
#   pwsh -File tools/check.ps1 -Fix            formatiert die Dateien, die der Schritt format beanstandet
#   pwsh -File tools/check.ps1 -Only format,tidy [-All]     einzelne Schritte; -All: alle Dateien, ohne Ausnahmen
#   -Base <ref>   womit "geändert" verglichen wird (Vorgabe origin/master)
# Alle Werkzeuge kommen aus Visual Studio 2022 (clang-format, clang-tidy, Ninja, v143 mit ASan), nichts aus dem PATH,
# damit lokal und auf GitHub dieselben Fassungen laufen. Prüf-Builds liegen in build/check-asan und build/check-leak
# (höchstens 4 Jobs).
# Vorlage: re-playbook/templates/tools/check.ps1, angepasst im Block "Projekt". Weitere Abweichungen:
# - AUSNAHME Format (Entscheidung 13.48, kein Massen-Neuformatieren): geprüft werden nur gegen -Base geänderte Dateien,
#   und davon nicht die, die schon am Stichtag $FormatSince nicht formatiert waren. Neue Dateien und Dateien, die am
#   Stichtag sauber waren, müssen formatiert sein. Mit dem späteren Commit "Format" (-Fix -All) entfällt die Ausnahme.
# - Die Tests bekommen den Spielordner über RESTTA_DATA, nicht als Argument (das Argument ist ein Namensfilter).
# - Gebaut wird nur das Testprogramm: ASan verträgt sich nicht mit dem Setup ohne C-Laufzeit unter src/setup.
# - clang-format und clang-tidy laufen mit 4 Prozessen nebeneinander.
param([string[]]$Only = @(), [switch]$Full, [switch]$Fix, [switch]$All, [string]$Base = "origin/master")
$ErrorActionPreference = "Stop"

# Projekt
$Arch = "x86"                          # Spiel und Engine sind 32 Bit (XP bis 11)
$Folders = "engine|src|tests|common"   # eigener Code
$TestExe = "restta_tests.exe"          # relativ zum Build-Ordner
$DataDir = if ($env:RESTTA_DATA) { $env:RESTTA_DATA } else { "D:/Games/stta/restta" }  # nur mit -Full
$BackgroundEnv = "RESTTA_BACKGROUND"   # Abschnitt 18
$CmakeArgs = @()
$BuildPrefix = "build/check-"          # build/check-asan, build/check-leak
$BuildTarget = "restta_tests"
$FormatSince = "109faa7"               # letzter Stand vor Einführung der Prüfung (Vorbereitung Welle 9)

$repo = Split-Path -Parent $PSScriptRoot
Set-Location $repo
# Drosselung: der Rechner wird nebenher benutzt.
(Get-Process -Id $PID).PriorityClass = 'BelowNormal'
$vs =& "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -version "[17.0,18.0)" -property installationPath
if (-not $vs) { throw "Visual Studio 2022 fehlt" }
$llvm = "$vs\VC\Tools\Llvm\x64\bin"
if (-not (Test-Path "$llvm\clang-tidy.exe")) { throw "clang-format/clang-tidy fehlen (Visual-Studio-Komponente 'C++ Clang tools for Windows')" }

$steps = if ($Fix) { @("format") } elseif ($Only.Count) { $Only -split "," } elseif ($Full) { @("format", "tidy", "asan", "leak") } else { @("format", "tidy", "asan") }
$sources = @(git ls-files --cached --others --exclude-standard | Where-Object { $_ -match "^($Folders)/.*\.(c|cpp|h)$" -and (Test-Path $_) })
if (-not $sources) { throw "keine Quelldateien unter $Folders" }

# Gegen $Base geänderte und neue Dateien aus $sources; ohne -Base im Klon alle.
function Get-ChangedSources {
	$from = git merge-base HEAD $Base 2>$null
	if (-not $from) { Write-Host "Basis '$Base' nicht gefunden, prüfe alle Dateien"; return $sources }
	# Reine Format-Commits (.git-blame-ignore-revs, volle Hashes) zählen nicht als Änderung, sonst wäre nach dem Commit
	# "Format" jede Datei neu und jeder alte Lint-Fund Pflicht.
	$skip = @(if (Test-Path .git-blame-ignore-revs) { Get-Content .git-blame-ignore-revs | Where-Object { $_ -match '^[0-9a-f]{40}$' } })
	$changed = @(git rev-list "$from..HEAD" | Where-Object { $skip -notcontains $_ } | ForEach-Object { git diff-tree --no-commit-id --name-only -r --diff-filter=ACMR $_ })
	# 2>$null: git warnt bei core.autocrlf für jede frisch geschriebene LF-Datei.
	$changed += @(git diff --name-only --diff-filter=ACMR HEAD 2>$null) + @(git ls-files --others --exclude-standard)
	return @($sources | Where-Object { $changed -contains $_ })
}

function Import-VcEnv {
	if ($script:vcLoaded) { return }
	$lines = cmd.exe /c "call `"$vs\VC\Auxiliary\Build\vcvarsall.bat`" $Arch >nul 2>&1 && set"
	if ($LASTEXITCODE -ne 0) { throw "vcvarsall $Arch fehlgeschlagen" }
	foreach ($l in $lines) { if ($l -match '^([^=]+)=(.*)$') { Set-Item "env:$($Matches[1])" $Matches[2] } }
	$script:vcLoaded = $true
}

function Initialize-Build([string]$mode) {
	Import-VcEnv
	$dir = "$BuildPrefix$mode"
	$type = if ($mode -eq "leak") { "Debug" } else { "RelWithDebInfo" }
	$cmake = (Get-Command cmake -ErrorAction SilentlyContinue).Source
	if (-not $cmake) { $cmake = "$vs\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" }
	$ninja = "$vs\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
	# cl ausdrücklich: liegt ein MinGW im PATH, nimmt CMake mit Ninja sonst g++.
	& $cmake -S . -B $dir -G Ninja "-DCMAKE_MAKE_PROGRAM=$ninja" -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl "-DCMAKE_BUILD_TYPE=$type" "-DRE_CHECK=$mode" @CmakeArgs | Out-Host
	if ($LASTEXITCODE -ne 0) { throw "cmake ($mode) fehlgeschlagen" }
	$script:cmakeExe = $cmake
	return $dir
}

function Invoke-Tests([string]$mode) {
	$dir = Initialize-Build $mode
	# Höchstens zwei schwere Builds gleichzeitig auf dem Rechner (HANDBUCH.md Abschnitt 1).
	$gate = [System.Threading.Semaphore]::new(2, 2, "re-build")
	$null = $gate.WaitOne()
	# -k 0: alle Fehler eines Laufs zeigen, nicht nur den ersten.
	try { & $script:cmakeExe --build $dir --target $BuildTarget -j 4 -- -k 0 | Out-Host; $built = $LASTEXITCODE }
	finally { $null = $gate.Release(); $gate.Dispose() }
	if ($built -ne 0) { throw "Build ($mode) fehlgeschlagen" }
	Set-Item "env:$BackgroundEnv" "1"
	# Kleine Quarantäne, damit der ganze Lauf auch mit Spieldaten unter 1 GB bleibt (der Auftraggeber spielt nebenher).
	# ASAN_OPTIONS wird absichtlich überschrieben: mit continue_on_error endet der Lauf trotz Funden mit Exitcode 0.
	# Alle Funde auf einmal zeigt build/check-asan/restta_tests.exe mit ASAN_OPTIONS=continue_on_error=1, direkt
	# aufgerufen (clang_rt.asan_dynamic-i386.dll aus VC/Tools/MSVC/<version>/bin/Hostx86/x86 im PATH).
	if ($mode -eq "asan") { $env:ASAN_OPTIONS = "quarantine_size_mb=32" }
	# Ohne -Full (Pre-Push) ohne Spieldaten: die Daten-Fälle unter ASan wären bei jedem Push zu viel Last.
	if ($Full -and (Test-Path $DataDir)) { $env:RESTTA_DATA = $DataDir }
	else { Remove-Item env:RESTTA_DATA -ErrorAction SilentlyContinue }
	& "$dir/$TestExe" | Out-Host
	if ($LASTEXITCODE -ne 0) { throw "Tests ($mode) fehlgeschlagen, Exitcode $LASTEXITCODE" }
}

# True, wenn die Datei schon am Stichtag vom Format abwich.
function Test-OldFormat([string]$file) {
	git cat-file -e "${FormatSince}:$file" 2>$null
	if ($LASTEXITCODE -ne 0) { return $false }  # damals nicht vorhanden oder Stichtag nicht im Klon
	# Über cmd, damit die Bytes unverändert durch die Pipe gehen.
	cmd.exe /c "git show ${FormatSince}:$file | `"$llvm\clang-format.exe`" --assume-filename=$file --dry-run --Werror >nul 2>&1"
	return $LASTEXITCODE -ne 0
}

function Invoke-Format {
	$files = if ($All) { $sources } else { @(Get-ChangedSources) }
	$tool = "$llvm\clang-format.exe"
	& $tool --version | Out-Host   # lokal und auf GitHub muss dieselbe Fassung stehen
	$bad = @($files | ForEach-Object -ThrottleLimit 4 -Parallel {
			& $using:tool --dry-run --Werror $_ 2>$null
			if ($LASTEXITCODE -ne 0) { $_ }
		} | Sort-Object)
	if (-not $All) {
		$old = @($bad | Where-Object { Test-OldFormat $_ })
		if ($old) {
			Write-Host "Altbestand: $($old.Count) geänderte Dateien wichen schon am Stichtag $FormatSince ab (ausgenommen bis zum Commit 'Format', -All prüft alles)"
			$bad = @($bad | Where-Object { $old -notcontains $_ })
		}
	}
	Write-Host "geprüft: $($files.Count) Dateien, abweichend: $($bad.Count)"
	if ($Fix) {
		# common/ ist eine Kopie aus dem Playbook und wird hier nie geändert.
		$targets = @($bad | Where-Object { $_ -notlike "common/*" })
		for ($i = 0; $i -lt $targets.Count; $i += 50) {
			$batch = $targets[$i..([Math]::Min($i + 49, $targets.Count - 1))]
			# Zweimal: nachgestellte Kommentare hinter aufgebrochenen Einzeilern sitzen erst beim zweiten Mal richtig.
			& $tool -i @batch
			if ($LASTEXITCODE -ne 0) { throw "clang-format -i fehlgeschlagen" }
			& $tool -i @batch
		}
		Write-Host "formatiert: $($targets.Count) Dateien"
		return
	}
	if ($bad) {
		$bad | ForEach-Object { Write-Host "  $_" }
		throw "Format weicht ab: pwsh -File tools/check.ps1 -Fix"
	}
	# Gemeinsamer Code (Abschnitt 27) darf im Projekt nicht abweichen.
	if (Test-Path common/MANIFEST) {
		pwsh -NoProfile -File "$PSScriptRoot/sync-common.ps1" -Check | Out-Host
		if ($LASTEXITCODE -ne 0) { throw "common/ weicht vom Playbook ab: pwsh -File tools/sync-common.ps1" }
	}
}

function Invoke-Tidy {
	$files = if ($All) { $sources } else { @(Get-ChangedSources) }
	# ponytail: Header werden nur über eine geprüfte .cpp mitgeprüft; reine Header-Änderungen fängt -All.
	# Ohne die Nachbauten selbst (Entscheidung 13.69): sie lesen und rechnen wie das Original, auch mit unbelegten Werten;
	# ein "behobener" Fund änderte ihr Verhalten. Für sie bleiben /W4 /WX und der Vergleich im Spiel.
	$files = @($files | Where-Object { $_ -match '\.(c|cpp)$' -and $_ -notmatch '^src/(re|d3d)/game/' })
	if (-not $files) { Write-Host "keine geänderten .cpp"; return }
	$dir = Initialize-Build "asan"
	$db = @((Get-Content "$dir/compile_commands.json" -Raw | ConvertFrom-Json).file | ForEach-Object { [IO.Path]::GetFullPath($_) })
	$files = @($files | Where-Object { $db -contains [IO.Path]::GetFullPath((Join-Path $repo $_)) })
	if (-not $files) { Write-Host "geänderte Dateien gehören zu keinem Ziel"; return }
	$m = if ($Arch -eq "x86") { "--extra-arg=-m32" } else { "--extra-arg=-m64" }
	$tool = "$llvm\clang-tidy.exe"
	Write-Host "clang-tidy über $($files.Count) Dateien"
	$failed = @($files | ForEach-Object -ThrottleLimit 4 -Parallel {
			$out = & $using:tool -p $using:dir --quiet $using:m $_ 2>&1
			if ($LASTEXITCODE -ne 0) {
				Write-Host (($out | ForEach-Object { "$_" }) -join "`n")
				$_
			}
		})
	if ($failed) { throw "clang-tidy hat Funde in $($failed.Count) Dateien" }
}

foreach ($step in $steps) {
	Write-Host "== check: $step"
	switch ($step) {
		"format" { Invoke-Format }
		"tidy" { Invoke-Tidy }
		"asan" { Invoke-Tests "asan" }
		"leak" { Invoke-Tests "leak" }  # gezählt wird in engine/tests/main.cpp (re/leak_check.h)
		default { throw "unbekannter Schritt '$step' (format, tidy, asan, leak)" }
	}
}
Write-Host "check: alles in Ordnung"
