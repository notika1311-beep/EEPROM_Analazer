param(
    [switch]$NoConsole = $true
)

$ErrorActionPreference = "Stop"

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$repoRoot = Split-Path -Parent $scriptDir
$srcDir = Join-Path $repoRoot "00_src"
$deployDir = Join-Path $repoRoot "06_deploy"
$workDir = Join-Path $scriptDir "_build_tmp"
$iconPath = Join-Path $scriptDir "icon.ico"
$versionFile = Join-Path $srcDir "version.py"
$targetScript = Join-Path $srcDir "EEPROM_Reader-lite.py"

if (!(Test-Path $versionFile)) { throw "version.py not found: $versionFile" }
if (!(Test-Path $targetScript)) { throw "Target script not found: $targetScript" }
if (!(Test-Path $iconPath)) { throw "Icon not found: $iconPath" }

$versionText = Get-Content $versionFile -Raw
$match = [regex]::Match($versionText, "APP_VERSION\s*=\s*['""]([^'""]+)['""]")
if (!$match.Success) { throw "APP_VERSION not found in $versionFile" }
$version = $match.Groups[1].Value

$exeName = "EEPROM_Reader-lite_v$version"
$consoleFlag = if ($NoConsole) { "--noconsole" } else { "" }

Push-Location $srcDir
try {
    python -m PyInstaller `
        $consoleFlag `
        --onefile `
        --exclude-module pandas `
        --exclude-module numpy `
        --exclude-module matplotlib `
        --icon "$iconPath" `
        --name "$exeName" `
        --distpath "$deployDir" `
        --workpath "$workDir" `
        --specpath "$scriptDir" `
        "EEPROM_Reader-lite.py"
}
finally {
    Pop-Location
}

Write-Host "Build complete: $deployDir\$exeName.exe"

