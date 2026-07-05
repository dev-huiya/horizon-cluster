param(
    [string]$IdfPath = $env:IDF_PATH
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot

if (-not $IdfPath) {
    Write-Error "IDF_PATH is not set. Run ESP-IDF export.ps1 first."
}

$ExportScript = Join-Path $IdfPath "export.ps1"
if (-not (Test-Path $ExportScript)) {
    Write-Error "ESP-IDF export script not found: $ExportScript"
}

Push-Location $Root
try {
    . $ExportScript

    idf.py set-target esp32p4
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    idf.py build
    exit $LASTEXITCODE
}
finally {
    Pop-Location
}
