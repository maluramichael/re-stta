# Prints a folder of this machine: the environment variable, else the line NAME=folder in .local/paths.env
# (git-ignored; this checkout first, then the main working tree of a worktree). Prints nothing when neither is set.
#   pwsh -File tools/local-path.ps1 RESTTA_DATA     game data for tests and the autopilot (only read)
#   pwsh -File tools/local-path.ps1 STTA_GAME_DIR   game folder the rebuild is installed into (tools/run.ps1)
param([Parameter(Mandatory)][string]$Name)
$value = [Environment]::GetEnvironmentVariable($Name)
if (-not $value) {
    $common = git -C $PSScriptRoot rev-parse --path-format=absolute --git-common-dir
    foreach ($root in @((Split-Path -Parent $PSScriptRoot), $(if ($common) { Split-Path -Parent $common }))) {
        if (-not $root) { continue }
        $file = Join-Path $root ".local/paths.env"
        if (-not (Test-Path -LiteralPath $file)) { continue }
        $line = Get-Content -LiteralPath $file | Where-Object { $_.StartsWith("$Name=") } | Select-Object -First 1
        if ($line) { $value = $line.Substring($Name.Length + 1).Trim(); break }
    }
}
if ($value) { $value }
