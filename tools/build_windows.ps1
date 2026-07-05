param(
    [ValidateSet("Debug", "Release")]
    [string]$Configuration = "Debug"
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot

Push-Location $Root
try {
    cmake -B build-win
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    cmake --build build-win --config $Configuration
    exit $LASTEXITCODE
}
finally {
    Pop-Location
}
