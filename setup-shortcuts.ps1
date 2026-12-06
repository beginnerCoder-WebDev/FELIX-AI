# One-time setup for Windows: makes the short command `felix` work in every new PowerShell or
# Command Prompt window, in any folder. (It also makes `godot` work if it finds Godot 4.7.)
#
# Run it ONCE from the FELIX-AI folder (building felix_agent can come before or after):
#
#   powershell -ExecutionPolicy Bypass -File .\setup-shortcuts.ps1
#
# "-ExecutionPolicy Bypass" only lets this one script run; it changes no Windows setting.
# Option: -GodotPath "C:\...\Godot_v4.7.2-stable_win64_console.exe"  if Godot isn't found by itself.
#
# What it does: adds the FELIX-AI\bin folder (it holds felix.cmd) to YOUR user's PATH, once.
# To undo: remove FELIX-AI\bin from Path in "Edit environment variables for your account".

param([string]$GodotPath = "")
$ErrorActionPreference = "Stop"
$bin = Join-Path $PSScriptRoot "bin"

# 1. Optional: a `godot` command too (the console version of Godot 4.7, so results show here).
if (-not $GodotPath) {
    $found = Get-ChildItem -Path "$HOME\Downloads", "$HOME\Desktop", "$HOME\Documents", "C:\Godot" `
        -Filter "Godot_v4.7*_win64_console.exe" -Recurse -Depth 3 -ErrorAction SilentlyContinue |
        Select-Object -First 1
    if ($found) { $GodotPath = $found.FullName }
}
$GodotPath = $GodotPath.Trim().Trim('"')
if ($GodotPath -and (Test-Path $GodotPath)) {
    Set-Content -Path (Join-Path $bin "godot.cmd") -Value ('@"' + $GodotPath + '" %*') -Encoding Default
    Write-Host "godot command: $GodotPath"
} else {
    Write-Host "Godot 4.7 not found, so no godot command (felix still works). To add it later, run this" -ForegroundColor Yellow
    Write-Host "again with: -GodotPath ""C:\...\Godot_v4.7.2-stable_win64_console.exe""" -ForegroundColor Yellow
}

# 2. Add FELIX-AI\bin to this user's PATH, once.
$userPath = [Environment]::GetEnvironmentVariable("Path", "User")
if (-not $userPath) { $userPath = "" }
# @( ) keeps this a list even when PATH has only one entry.
$parts = @($userPath -split ";" | Where-Object { $_ -ne "" })
if ($parts -notcontains $bin) {
    [Environment]::SetEnvironmentVariable("Path", (($parts + $bin) -join ";"), "User")
    Write-Host "Added $bin to your PATH."
} else {
    Write-Host "$bin is already on your PATH."
}

Write-Host ""
Write-Host "Done. Close this window, open a new PowerShell window, and try:" -ForegroundColor Green
Write-Host "  felix --help"
