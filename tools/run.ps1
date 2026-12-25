# Startet das Spiel über stta.exe (Nachbauten aktiv), macht Screenshots nur vom Spielfenster und beendet es.
#   pwsh tools/run.ps1 -Name locale -Shots '10,20' [-GameArgs 'nomovies'] [-Off all] [-Original]
# -Off setzt STTA_RE_OFF (Komma-Liste, all oder @datei für lange Listen), -Original startet StarshipTroopers.exe direkt ohne Nachbauten.
# Voraussetzungen: Spielordner wie in docs/testaufbau.md, ISO eingebunden (Laufwerk "Troopers") nur für -Original und -Off, der Nachbau startet ohne CD (#3247).
param(
    [Parameter(Mandatory)] [string] $Name,
    [string] $Dir = (& "$PSScriptRoot/local-path.ps1" STTA_GAME_DIR),
    [string] $Launcher = 'stta.exe',  # nach dem Setup (docs/archiv/installer-hook-nachbau.md): StarshipTroopers.exe, das Spiel läuft dann als StarshipTroopers.orig.exe
    [string] $Shots = '10',
    [string] $GameArgs = 'nomovies',
    [string] $Off = '',
    [switch] $Original,
    [switch] $Close,                 # am Ende WM_CLOSE schicken und auf sauberes Ende warten statt hart beenden
    [switch] $Focus,                 # Spielfenster vorn halten statt Hintergrund-Modus (nimmt dem Benutzer den Fokus)
    [switch] $Mission,               # Testklicks bis in den ersten Trainingseinsatz (setzt STTA_RE_CLICK)
    [string] $Poison = '',           # STTA_RE_POISON: Rumpfliste (wie work/bodies.txt), Rümpfe ersetzter Funktionen mit 0xCC füllen
    [switch] $Image,               # eigenes Image erzwingen (STTA_IMAGE=1). Ohne Schalter: Image, wenn stta-image.bin da ist (stta.exe --make-image)
    [switch] $Hook,                # Hook-Betrieb in der Original-Exe erzwingen (STTA_IMAGE=0), -Off und -Poison tun das von selbst
    [string] $Mouse = '',           # STTA_RE_MOUSE: Rohbewegung einspeisen, dx,dy,frame,frames[,tasten] (src/re/game/input.cpp, #3316)
    [string] $Keys = '',            # STTA_RE_KEYS: Tasten im Hintergrund drücken, dik,frame[,frames][;...] (src/re/game/input.cpp)
    [string] $Resize = '',          # 'Sekunde=BxH': Fenster dort von außen ohne Aktivierung auf diese Außengröße setzen (#3311)
    [string] $AltTab = '',         # Sekunden (Komma-Liste): dort echtes Alt+Tab (Tastendrücke), nach 3 s Fokus zurück, braucht -Focus
    [string] $OutDir = "$HOME\.claude\screenshots\re-stta"
)
if (-not $Dir) { throw 'No game folder: pass -Dir, or set STTA_GAME_DIR or .local/paths.env' }
Add-Type -AssemblyName System.Drawing
Add-Type @'
using System; using System.Text; using System.Runtime.InteropServices;
public static class W {
  public delegate bool EnumProc(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc p, IntPtr l);
  [DllImport("user32.dll")] public static extern int GetWindowThreadProcessId(IntPtr h, out int pid);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] public static extern int GetClassName(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint f);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
  [StructLayout(LayoutKind.Sequential)] public struct PT { public int X, Y; }
  [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref PT p);
  [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, IntPtr after, int x, int y, int cx, int cy, uint f);
  [DllImport("user32.dll")] public static extern bool LockSetForegroundWindow(uint code);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  // Windows lässt nur den Vordergrundprozess den Fokus wechseln; ein simulierter Alt-Tastendruck hebt die Sperre auf.
  public static void Front(IntPtr h) {
    if (h == IntPtr.Zero || GetForegroundWindow() == h) return;
    keybd_event(0x12, 0, 0, UIntPtr.Zero); keybd_event(0x12, 0, 2, UIntPtr.Zero);
    SetForegroundWindow(h); }
  // Alt+Tab wie von Hand: Alt halten, Tab tippen, Alt los (das Spiel sieht die Tasten über DirectInput)
  public static void AltTab() {
    keybd_event(0x12, 0x38, 0, UIntPtr.Zero); System.Threading.Thread.Sleep(150);
    keybd_event(0x09, 0x0f, 0, UIntPtr.Zero); System.Threading.Thread.Sleep(150);
    keybd_event(0x09, 0x0f, 2, UIntPtr.Zero); System.Threading.Thread.Sleep(300);
    keybd_event(0x12, 0x38, 2, UIntPtr.Zero); }
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
  public static IntPtr Find(int pid) {
    IntPtr found = IntPtr.Zero;
    EnumWindows((h, l) => { int p; GetWindowThreadProcessId(h, out p);
      var c = new StringBuilder(64); GetClassName(h, c, 64);
      if (p == pid && IsWindowVisible(h) && c.ToString() == "Starship Troopers") { found = h; return false; }
      return true; }, IntPtr.Zero);
    return found; }
}
'@
[void][W]::SetProcessDPIAware()  # sonst misst das Skript bei 150 % nur 2/3 des (DPI-bewussten) Spielfensters
# Bilder sind Belege: jeder Lauf schreibt in einen neuen Unterordner und überschreibt nichts.
$OutDir = Join-Path $OutDir ("lauf-" + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Force $OutDir | Out-Null
if (($Original -or $Off) -and -not (Get-Volume | Where-Object FileSystemLabel -eq 'Troopers')) { throw 'ISO nicht eingebunden (Laufwerk "Troopers" fehlt)' }

$env:STTA_RE_OFF = $Off
# Bilder schreibt das Spiel selbst aus seinem Rückpuffer (src/d3d/frame_dump.h, re-playbook Abschnitt 24).
$env:STTA_RE_SHOTS = $Shots
$env:STTA_RE_SHOT_PATH = Join-Path $OutDir $Name
$env:STTA_IMAGE = if ($Hook -or $Off -or $Poison) { '0' } elseif ($Image) { '1' } else { '' }
$env:STTA_RE_POISON = if ($Poison) { (Resolve-Path $Poison).Path } else { '' }
# Klickfolge Hauptmenü > Training > Physical Fitness > Besprechung > Start > Laufbefehl (docs/eingabe.md): Einsatz ab etwa 60 s, Trooper läuft ab etwa 72 s
$env:STTA_RE_KEYS = $Keys
$env:STTA_RE_MOUSE = $Mouse
if ($Mission) { $env:STTA_RE_CLICK = if ($env:STTA_RE_CLICK_MISSION) { $env:STTA_RE_CLICK_MISSION } else { '380,445,400;112,318,1100;563,458,1700;156,474,2400;300,300,4000' } }
# Standard: Hintergrund-Modus (Fenster ohne Aktivierung, Spiel gilt als aktiv), damit kein Fokus gestohlen wird
$env:STTA_RE_BACKGROUND = if ($Focus) { '' } else { '1' }
Remove-Item "$Dir\stta-re.log", "$Dir\btlog.log" -ErrorAction SilentlyContinue
$start = Get-Date
$exe = if ($Original) { "$Dir\StarshipTroopers.exe" } else { "$Dir\$Launcher" }
# Spielprozess: nach dem Setup StarshipTroopers.orig (StarshipTroopers ist dann der Starter ohne Fenster)
function Get-Game {
    # Image-Betrieb (-Image): Spielprozess ist der Wirt, eine zweite stta.exe neben dem Starter
    Get-Process StarshipTroopers.orig, StarshipTroopers, stta -ErrorAction SilentlyContinue |
        Where-Object { $_.StartTime -ge $start.AddSeconds(-1) -and $_.Id -ne $launcher.Id } |
        Sort-Object { [W]::Find($_.Id) -eq [IntPtr]::Zero }, { $_.ProcessName -ne 'StarshipTroopers.orig' } | Select-Object -First 1
}
# Hintergrund-Modus: anderen Prozessen den Fokuswechsel sperren (Windows hebt die Sperre bei Alt oder Klick selbst auf)
if (-not $Focus) { [void][W]::LockSetForegroundWindow(1) }
$launcher = Start-Process -FilePath $exe -ArgumentList $GameArgs -WorkingDirectory $Dir -PassThru
$game = $null
$resizeAt = if ($Resize) { [int]($Resize -split '=')[0] } else { 0 }
$altLeft = @($AltTab -split ',' | Where-Object { $_ } | ForEach-Object { [int]$_ })
foreach ($sec in ($Shots -split ',' | ForEach-Object { [int]$_ })) {
    # Spielfenster vorn halten: Ohne Fokus zeichnet das Spiel nach einem Bildschirmwechsel nicht weiter
    # (Optionsmenü per Testklick blieb dann schwarz, #3159).
    while (((Get-Date) - $start).TotalSeconds -lt $sec) {
        $p = Get-Game
        if ($altLeft -and ((Get-Date) - $start).TotalSeconds -ge $altLeft[0]) {
            "Alt-Tab nach $($altLeft[0]) s: Fokus 3 s weg"; [W]::AltTab(); Start-Sleep 3
            $altLeft = @($altLeft | Select-Object -Skip 1)
        }
        if ($resizeAt -and $p -and ((Get-Date) - $start).TotalSeconds -ge $resizeAt) {
            $wh = ($Resize -split '=')[1] -split 'x'; $hw = [W]::Find($p.Id)
            [void][W]::SetWindowPos($hw, [IntPtr]::Zero, 0, 0, [int]$wh[0], [int]$wh[1], 0x16)  # NOMOVE|NOZORDER|NOACTIVATE
            "Fenster nach $resizeAt s auf $($wh -join 'x') gesetzt"; $resizeAt = 0
        }
        if ($p -and $Focus) { [W]::Front([W]::Find($p.Id)) }
        if ($p -and -not $Focus -and [W]::GetForegroundWindow() -eq [W]::Find($p.Id) -and -not $stole) {
            $stole = $true; "WARNUNG: Spielfenster hat den Fokus bekommen (nach $([int]((Get-Date) - $start).TotalSeconds) s)"
        }
        Start-Sleep -Milliseconds 250
    }
    $game = Get-Game
    if (-not $game) { "nach ${sec}s: kein Spielprozess (Launcher-Exitcode: $($launcher.ExitCode))"; break }
    $h = [W]::Find($game.Id)
    if ($h -eq [IntPtr]::Zero) { "nach ${sec}s: kein Spielfenster"; continue }
    $r = [W+RECT]::new(); [void][W]::GetWindowRect($h, [ref]$r)
    # Nie vom Bildschirm und nie vom Fenster aufnehmen: Das Bild kommt aus dem Spiel selbst (re-playbook Abschnitt 24).
    $bmpPath = Join-Path $OutDir "$Name-${sec}s.bmp"
    for ($i = 0; $i -lt 20 -and -not (Test-Path $bmpPath); $i++) { Start-Sleep -Milliseconds 250 }
    if ((Test-Path $bmpPath) -and (Get-Item $bmpPath).LastWriteTime -ge $start) {
        Start-Sleep -Milliseconds 200
        $path = Join-Path $OutDir "$Name-${sec}s.png"
        $img = [System.Drawing.Image]::FromFile($bmpPath); $img.Save($path, [System.Drawing.Imaging.ImageFormat]::Png); $img.Dispose()
        Remove-Item $bmpPath  # dasselbe Bild liegt verlustfrei als PNG daneben
        "screenshot $path"
    } else { "nach ${sec}s: kein Bild vom Spiel" }
    $c = [W+RECT]::new(); [void][W]::GetClientRect($h, [ref]$c); $o = [W+PT]::new(); [void][W]::ClientToScreen($h, [ref]$o)
    "fenster $($r.L) $($r.T) $($r.R) $($r.B) client $($o.X - $r.L) $($o.Y - $r.T) $($c.R) $($c.B) nach ${sec}s"  # Client relativ zum Bild
}
if ($Close -and $game -and -not $game.HasExited) {
    $h = [W]::Find($game.Id)
    [void][W]::PostMessage($h, 0x10, [IntPtr]::Zero, [IntPtr]::Zero)   # WM_CLOSE
    if ($game.WaitForExit(15000)) { "sauber beendet, Exitcode $($game.ExitCode)" } else { "WM_CLOSE: nach 15 s nicht beendet" }
}
if ($game -and -not $game.HasExited) { Stop-Process -Id $game.Id -Force }
if (-not $Focus) { [void][W]::LockSetForegroundWindow(2) }
Start-Sleep -Milliseconds 500
foreach ($f in 'stta-re.log', 'btlog.log') { if (Test-Path "$Dir\$f") { "--- $f"; Get-Content "$Dir\$f" } }
