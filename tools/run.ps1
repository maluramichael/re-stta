# Startet das Spiel über stta.exe (Nachbauten aktiv), macht Screenshots nur vom Spielfenster und beendet es.
#   pwsh tools/run.ps1 -Name locale -Shots '10,20' [-GameArgs 'nomovies'] [-Off all] [-Original]
# -Off setzt STTA_RE_OFF (Komma-Liste oder all), -Original startet StarshipTroopers.exe direkt ohne Nachbauten.
# Voraussetzungen: Spielordner wie in docs/testaufbau.md, ISO eingebunden (Laufwerk "Troopers").
param(
    [Parameter(Mandatory)] [string] $Name,
    [string] $Dir = 'D:\Games\stta\restta',
    [string] $Shots = '10',
    [string] $GameArgs = 'nomovies',
    [string] $Off = '',
    [switch] $Original,
    [switch] $Close,                 # am Ende WM_CLOSE schicken und auf sauberes Ende warten statt hart beenden
    [string] $OutDir = "$HOME\.claude\screenshots\re-stta"
)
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
New-Item -ItemType Directory -Force $OutDir | Out-Null
if (-not (Get-Volume | Where-Object FileSystemLabel -eq 'Troopers')) { throw 'ISO nicht eingebunden (Laufwerk "Troopers" fehlt)' }

$env:STTA_RE_OFF = $Off
Remove-Item "$Dir\stta-re.log", "$Dir\btlog.log" -ErrorAction SilentlyContinue
$start = Get-Date
$exe = if ($Original) { "$Dir\StarshipTroopers.exe" } else { "$Dir\stta.exe" }
$launcher = Start-Process -FilePath $exe -ArgumentList $GameArgs -WorkingDirectory $Dir -PassThru
$game = $null
foreach ($sec in ($Shots -split ',' | ForEach-Object { [int]$_ })) {
    while (((Get-Date) - $start).TotalSeconds -lt $sec) { Start-Sleep -Milliseconds 250 }
    $game = Get-Process StarshipTroopers -ErrorAction SilentlyContinue | Where-Object StartTime -ge $start.AddSeconds(-1) | Select-Object -First 1
    if (-not $game) { "nach ${sec}s: kein Spielprozess (Launcher-Exitcode: $($launcher.ExitCode))"; break }
    $h = [W]::Find($game.Id)
    if ($h -eq [IntPtr]::Zero) { "nach ${sec}s: kein Spielfenster"; continue }
    $r = [W+RECT]::new(); [void][W]::GetWindowRect($h, [ref]$r)
    $bmp = [System.Drawing.Bitmap]::new([Math]::Max(1, $r.R - $r.L), [Math]::Max(1, $r.B - $r.T))
    $g = [System.Drawing.Graphics]::FromImage($bmp); $dc = $g.GetHdc(); [void][W]::PrintWindow($h, $dc, 2); $g.ReleaseHdc($dc)
    $path = Join-Path $OutDir "$Name-${sec}s.png"; $bmp.Save($path); $g.Dispose(); $bmp.Dispose()
    "screenshot $path"
}
if ($Close -and $game -and -not $game.HasExited) {
    $h = [W]::Find($game.Id)
    [void][W]::PostMessage($h, 0x10, [IntPtr]::Zero, [IntPtr]::Zero)   # WM_CLOSE
    if ($game.WaitForExit(15000)) { "sauber beendet, Exitcode $($game.ExitCode)" } else { "WM_CLOSE: nach 15 s nicht beendet" }
}
if ($game -and -not $game.HasExited) { Stop-Process -Id $game.Id -Force }
Start-Sleep -Milliseconds 500
foreach ($f in 'stta-re.log', 'btlog.log') { if (Test-Path "$Dir\$f") { "--- $f"; Get-Content "$Dir\$f" } }
