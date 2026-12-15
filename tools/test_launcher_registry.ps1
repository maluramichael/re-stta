# Prüft, dass der Launcher beim Speichern alle Video-Werte des Konfigurationsprogramms in den VirtualStore schreibt
# (#4024): ohne sie startet das Spiel beim ersten Mal das Original-Setup (Video-Konfigurator) und danach nicht.
#   pwsh -File tools/test_launcher_registry.ps1 -Dir D:/Games/stta/restta-inst11 [-Setup build/src/setup/Release/restta-setup.exe]
# -Dir: installierte Testkopie (restta-launcher.exe darin wird ersetzt, nie den Ordner mit dem eigenen Spielstand nehmen).
# Ablauf: BTS-Zweig im VirtualStore sichern, SPPD darin löschen, Launcher starten und per WM_COMMAND IDCANCEL schließen
# (das speichert, startet aber kein Spiel), Werte prüfen, Zweig zurückspielen. Windows ab Vista, 64 Bit (WOW6432Node).
param(
    [Parameter(Mandatory)] [string] $Dir,
    [string] $Setup = 'build/src/setup/Release/restta-setup.exe'
)
$ErrorActionPreference = 'Stop'
$vs = 'HKCU:\Software\Classes\VirtualStore\MACHINE\SOFTWARE\WOW6432Node\BTS'
$vsReg = $vs -replace '^HKCU:', 'HKCU'
$backup = Join-Path $env:TEMP 'restta-launcher-registry-test.reg'
Add-Type @'
using System; using System.Text; using System.Runtime.InteropServices;
public static class LauncherWin {
  public delegate bool EP(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] static extern bool EnumWindows(EP p, IntPtr l);
  [DllImport("user32.dll")] static extern int GetWindowThreadProcessId(IntPtr h, out int pid);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] static extern int GetClassName(IntPtr h, StringBuilder s, int n);
  public static IntPtr Dialog(int pid) {
    IntPtr found = IntPtr.Zero;
    EnumWindows((h, l) => { int p; GetWindowThreadProcessId(h, out p); var sb = new StringBuilder(64); GetClassName(h, sb, 64);
      if (p == pid && sb.ToString() == "#32770") { found = h; return false; } return true; }, IntPtr.Zero);
    return found; } }
'@

$setupExe = if ([IO.Path]::IsPathRooted($Setup)) { $Setup } else { Join-Path (Split-Path -Parent $PSScriptRoot) $Setup }
if (-not (Test-Path $setupExe)) { throw "Setup fehlt: $setupExe (pwsh tools/build-setup.ps1)" }
if (-not (Test-Path (Join-Path $Dir 'restta-launcher.exe'))) { throw "$Dir ist keine installierte re-stta-Kopie (restta-launcher.exe fehlt)" }

$hadBranch = Test-Path $vs
if ($hadBranch) { reg export $vsReg $backup /y | Out-Null }
try {
    Copy-Item $setupExe (Join-Path $Dir 'restta-launcher.exe') -Force
    if (Test-Path "$vs\SPPD") { Remove-Item "$vs\SPPD" -Recurse -Force }
    $p = Start-Process (Join-Path $Dir 'restta-launcher.exe') -WorkingDirectory $Dir -PassThru
    $h = [IntPtr]::Zero
    for ($i = 0; $i -lt 60 -and $h -eq [IntPtr]::Zero; $i++) { Start-Sleep -Milliseconds 250; $h = [LauncherWin]::Dialog($p.Id) }
    if ($h -eq [IntPtr]::Zero) { throw 'Launcher-Fenster nicht gefunden' }
    [LauncherWin]::PostMessage($h, 0x111, [IntPtr]2, [IntPtr]::Zero) | Out-Null
    if (-not $p.WaitForExit(15000)) { $p.Kill(); throw 'Launcher beendet sich nicht' }

    $guid = '{5D81DC88-A7D2-4BFE-AF63-9CA4C08B4BEE}'
    $disp = "$vs\SPPD\v1.00.000\Display"
    $want = @(
        @("$disp\General", 'Driver', $guid),
        @("$disp\$guid\Preferences", 'DirectDraw', '{246C510F-1813-11D3-A1CE-000001219738}'),
        @("$disp\$guid\Preferences", 'D3D Driver', '{84E63DE0-46AA-11CF-816F-0000C020156E}'),
        @("$disp\$guid\Preferences", 'Z Depth', 16),
        @("$disp\$guid\Preferences", 'Palette', 0),
        @("$disp\$guid\Preferences", 'AutoMipMap', 1)
    )
    $bad = 0
    foreach ($w in $want) {
        $key, $name, $expect = $w
        $got = if (Test-Path $key) { (Get-ItemProperty $key -Name $name -ErrorAction SilentlyContinue).$name } else { $null }
        if ("$got" -ne "$expect") { "FEHLER: $key\$name = '$got', erwartet '$expect'"; $bad++ }
    }
    foreach ($n in 'Width', 'Height', 'BPP', 'TBPP', 'Full Screen') {
        if ($null -eq (Get-ItemProperty "$disp\$guid\Preferences" -Name $n -ErrorAction SilentlyContinue).$n) { "FEHLER: Preferences\$n fehlt"; $bad++ }
    }
    if ($bad) { exit 1 }
    'ok: General\Driver und alle Preferences-Werte im VirtualStore'
}
finally {
    if (Test-Path "$vs\SPPD") { Remove-Item "$vs\SPPD" -Recurse -Force }
    if ($hadBranch) { reg import $backup 2>&1 | Out-Null }
}
