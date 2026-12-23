# Erzeugt alle Galerie-Bilder der Engine neu und schreibt die Galerie ins README.
#   pwsh -File tools/shots.ps1 [-Only name1,name2] [-Bin <ordner>] [-Data <spielordner>] [-Copy <ordner>]
#   pwsh -File tools/shots.ps1 -Check      nur prüfen: Galerie im README passt zu docs/images/shots.txt, Bilder da
# Vorlage: re-playbook/templates/tools/shots.ps1 (Handbuch 21).
#
# docs/images/shots.txt, je Zeile:  name | Bildunterschrift (englisch) | Argumente von restta
# Jede Aufnahme läuft kopflos (unsichtbares Fenster, ohne Ton, Hintergrundmodus) mit fester Saat und einer eigenen
# restta.ini (640x480) in einem Temp-Ordner. Das Bild kommt aus dem Bildspeicher der Engine: mit --shot-tick T das
# Bild nach Tick T, sonst schreibt das Skript hinter --script (aus tools/restta-scripts) "shot bild.png".
# Gespeichert wird es als JPEG nach docs/images/<name>.jpg; das Rohbild wandert als Beleg nach
# ~/.claude/screenshots/re-stta/galerie/<zeit>/. -Data ohne Angabe: RESTTA_DATA.
param([string[]]$Only = @(), [string]$Bin = "", [string]$Data = $env:RESTTA_DATA, [string]$Copy = "", [switch]$Check)
$ErrorActionPreference = "Stop"

# Projekt
$Exe = "restta.exe"                        # in build/Release
$BackgroundEnv = "RESTTA_BACKGROUND"       # Hintergrundmodus (Handbuch 18)
$Launcher = "restta-launcher.exe"          # Argumente "launcher ..." in shots.txt
$Fixed = @("--headless", "--nosound", "--seed", "1", "--res", "1920x1080")  # gilt für jede Aufnahme
# Die Spielfläche kommt aus --res, das (unsichtbare) Fenster bleibt 640x480.
$Settings = "[Display]`nWidth=640`nHeight=480`nFullscreen=0`n"
$Limit = 300                               # Sekunden je Aufnahme
$Width = 1280                              # Breite der JPEGs im Repo

$repo = Split-Path -Parent $PSScriptRoot
$images = Join-Path $repo "docs/images"
$list = Join-Path $images "shots.txt"
if (-not (Test-Path $list)) { throw "docs/images/shots.txt fehlt" }
$shots = @(Get-Content $list -Encoding utf8 | Where-Object { $_.Trim() -and -not $_.TrimStart().StartsWith("#") } | ForEach-Object {
	$name, $caption, $argLine = $_ -split "\|", 3 | ForEach-Object { $_.Trim() }
	if ($name -notmatch '^[a-z0-9-]+$') { throw "Name '$name' in shots.txt: nur a-z, 0-9 und -" }
	[pscustomobject]@{ Name = $name; Caption = $caption; Args = @(-split $argLine) }
})

function Get-Gallery {
	$rows = @("| | |", "|---|---|")
	for ($i = 0; $i -lt $shots.Count; $i += 2) {
		$cells = foreach ($s in $shots[$i..([Math]::Min($i + 1, $shots.Count - 1))]) { "![$($s.Caption)](docs/images/$($s.Name).jpg)<br>$($s.Caption)" }
		if (@($cells).Count -eq 1) { $cells = @($cells) + "" }
		$rows += "| $($cells -join ' | ') |"
	}
	return ($rows -join "`n")
}

function Set-Gallery([string]$text) {
	$block = "<!-- gallery:start -->`n$(Get-Gallery)`n<!-- gallery:end -->"
	if ($text -match "<!-- gallery:start -->") { return [regex]::Replace($text, "(?s)<!-- gallery:start -->.*?<!-- gallery:end -->", { param($m) $block }) }
	return $text.TrimEnd() + "`n`n## Screenshots`n`n$block`n"
}

$readmePath = Join-Path $repo "README.md"
$readme = (Get-Content $readmePath -Raw -Encoding utf8) -replace "`r`n", "`n"

if ($Check) {
	$missing = @($shots | Where-Object { -not (Test-Path (Join-Path $images "$($_.Name).jpg")) } | ForEach-Object { "docs/images/$($_.Name).jpg" })
	$stale = (Set-Gallery $readme) -cne $readme
	if ($missing.Count) { Write-Host "Bilder fehlen: $($missing -join ', ')" }
	if ($stale) { Write-Host "Galerie im README passt nicht zu docs/images/shots.txt: pwsh -File tools/shots.ps1" }
	if ($missing.Count -or $stale) { exit 1 }
	Write-Host "Galerie passt ($($shots.Count) Bilder)"
	exit 0
}

if (-not $Bin) { $Bin = Join-Path $repo "build/Release" }
$engine = Join-Path (Resolve-Path $Bin) $Exe
if (-not (Test-Path $engine)) { throw "$engine fehlt: erst bauen oder -Bin angeben" }
if (-not $Data -or -not (Test-Path $Data)) { throw "Spielordner fehlt: -Data <ordner> oder RESTTA_DATA setzen" }
Add-Type -AssemblyName System.Drawing
Set-Item "Env:$BackgroundEnv" "1"
$jpeg = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object { $_.MimeType -eq "image/jpeg" }
$quality = [System.Drawing.Imaging.EncoderParameters]::new(1)
$quality.Param[0] = [System.Drawing.Imaging.EncoderParameter]::new([System.Drawing.Imaging.Encoder]::Quality, [long]88)
$stamp = Get-Date -Format "yyyyMMdd-HHmmss"
$tmp = Join-Path ([System.IO.Path]::GetTempPath()) "restta-shots-$stamp-$PID"
$keep = Join-Path $HOME ".claude/screenshots/re-stta/galerie/$stamp"
$failed = @()
foreach ($s in $shots) {
	if ($Only.Count -and $Only -notcontains $s.Name) { continue }
	$work = Join-Path $tmp $s.Name
	New-Item -ItemType Directory -Force $work | Out-Null
	$ini = Join-Path $work "restta.ini"
	[System.IO.File]::WriteAllText($ini, $Settings)
	# Lua-Beispielmod für "--mods mods".
	New-Item -ItemType Directory -Force (Join-Path $work "mods") | Out-Null
	Copy-Item -Recurse -Force (Join-Path $repo "docs/examples/health-bars") (Join-Path $work "mods")
	[System.IO.File]::WriteAllText((Join-Path $work "mods/load_order.txt"), "health-bars`n")
	$png = Join-Path $work "bild.png"
	$program = $engine
	if ($s.Args[0] -eq "launcher") {
		# Nur relative Pfade: der Dialog zeigt sie an, und lokale Pfade gehören nicht ins Bild.
		$program = Join-Path (Split-Path -Parent $engine) $Launcher
		# Ein leerer Ordner mit den drei Namen gilt als Spielordner; ohne Spieldaten steht das eingebaute Bild auf dem Karton.
		foreach ($d in "Locale", "units", "missions") { New-Item -ItemType Directory -Force (Join-Path $work "Starship Troopers/$d") | Out-Null }
		$argv = @("-background", "--data", "Starship Troopers", "--settings", "Starship Troopers/restta.ini") + @($s.Args | Select-Object -Skip 1) + @("-shot", $png, "-quit")
	} else {
		$argv = @("--data", $Data, "--settings", $ini) + $Fixed + $s.Args
	}
	for ($i = 0; $i -lt $argv.Count - 1; $i++) {
		if ($argv[$i] -eq "--script") {
			# Kopie im Arbeitsordner: relative Pfade eines Skripts gelten ab seinem Ordner.
			$script = Join-Path $work $argv[$i + 1]
			Copy-Item (Join-Path $repo "tools/restta-scripts/$($argv[$i + 1])") $script
			$argv[$i + 1] = $script
		}
		if ($argv[$i] -eq "--shot-tick") {
			$png = Join-Path (Split-Path -Parent $engine) "restta_shot_t$($argv[$i + 1]).png"
			if (Test-Path $png) { Remove-Item -LiteralPath $png }
		}
	}
	$quoted = $argv | ForEach-Object { if ($_ -match "\s") { "`"$_`"" } else { $_ } }
	$p = Start-Process -FilePath $program -ArgumentList $quoted -WorkingDirectory $work -PassThru
	$null = $p.Handle  # sonst bleibt ExitCode leer
	if (-not $p.WaitForExit($Limit * 1000)) { $p.Kill(); $p.WaitForExit(); Write-Host "$($s.Name): Zeitgrenze" }
	if ($p.ExitCode -ne 0 -or -not (Test-Path $png)) {
		Write-Host "$($s.Name): kein Bild (Exit $($p.ExitCode), Ausgaben in $work)"
		$failed += $s.Name
		continue
	}
	$src = [System.Drawing.Image]::FromFile($png)
	$h = [int][Math]::Round($src.Height * $Width / $src.Width)
	$dst = [System.Drawing.Bitmap]::new($Width, $h)
	$g = [System.Drawing.Graphics]::FromImage($dst)
	$g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
	$g.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
	$wrap = [System.Drawing.Imaging.ImageAttributes]::new()
	$wrap.SetWrapMode([System.Drawing.Drawing2D.WrapMode]::TileFlipXY)  # sonst heller Saum am Rand
	$g.DrawImage($src, [System.Drawing.Rectangle]::new(0, 0, $Width, $h), 0, 0, $src.Width, $src.Height, [System.Drawing.GraphicsUnit]::Pixel, $wrap)
	$g.Dispose(); $wrap.Dispose(); $src.Dispose()
	$out = Join-Path $images "$($s.Name).jpg"
	$dst.Save($out, $jpeg, $quality)
	$dst.Dispose()
	# Aufnahmen werden nie gelöscht: das Rohbild wandert als Beleg weg.
	New-Item -ItemType Directory -Force $keep | Out-Null
	Move-Item -LiteralPath $png (Join-Path $keep "$($s.Name).png")
	if ($Copy) {
		New-Item -ItemType Directory -Force $Copy | Out-Null
		Copy-Item $out (Join-Path $Copy "$stamp-$($s.Name).jpg")
	}
	Write-Host "$($s.Name): $out"
}
[System.IO.File]::WriteAllText($readmePath, (Set-Gallery $readme), [System.Text.UTF8Encoding]::new($false))
Write-Host "Galerie im README aktualisiert ($($shots.Count) Bilder), Rohbilder in $keep"
if ($failed.Count) { throw "ohne Bild: $($failed -join ', ')" }
if (Test-Path -LiteralPath $tmp) { Remove-Item -LiteralPath $tmp -Recurse -Force }
