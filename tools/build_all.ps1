param(
    [ValidateSet("Debug", "Release")]
    [string]$Configuration = "Debug",
    [switch]$SkipEsp32
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot

Push-Location $Root
try {
    Write-Host "=== Windows Simulator ===" -ForegroundColor Cyan
    & "$Root\tools\build_windows.ps1" -Configuration $Configuration
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    if (-not $SkipEsp32) {
        Write-Host "=== ESP32-P4 Firmware ===" -ForegroundColor Cyan
        & "$Root\tools\build_esp32.ps1"
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }

    Write-Host "All requested builds succeeded." -ForegroundColor Green
}
finally {
    Pop-Location
}
