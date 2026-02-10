param (
    [string]$BuildDir = "..\..\..\..\out\build\x64-release",
    [string]$WiXBin = "C:\Program Files (x86)\WiX Toolset v3.11\bin",
    [string]$Version = "1.0.1"
)

$ErrorActionPreference = "Stop"

# Helper function to check exit codes
function Check-ExitCode {
    if ($LASTEXITCODE -ne 0) {
        Write-Error "Build step failed with exit code $LASTEXITCODE"
        exit $LASTEXITCODE
    }
}

Write-Host "Starting VianaEdge Installer Build ($Version)..." -ForegroundColor Cyan

# 1. Paths
$ScriptPath = $PSScriptRoot
$WixSource = Join-Path $ScriptPath "..\WiX"
$GeneratedFile = Join-Path $WixSource "HarvestedFiles.wxs"
$ObjDir = Join-Path $ScriptPath "..\obj"
$OutputDir = Join-Path $ScriptPath "..\bin"

# Validate Paths
if (-not (Test-Path $BuildDir)) {
    Write-Error "Build Directory not found at: $BuildDir"
    exit 1
}

# Ensure directories exist
New-Item -ItemType Directory -Force -Path $ObjDir | Out-Null
New-Item -ItemType Directory -Force -Path $OutputDir | Out-Null

# 2. HARVEST (Heat.exe)
Write-Host "Harvesting files from: $BuildDir"
& "$WiXBin\heat.exe" dir "$BuildDir" `
    -dr INSTALLFOLDER `
    -cg AutoHarvestedComponents `
    -ag -srd -sreg `
    -var "var.SourceDir" `
    -t "$WixSource\Filter.xsl" `
    -out "$GeneratedFile"
Check-ExitCode # <--- CHECKS IF HEAT FAILED

# 3. COMPILE (Candle.exe)
Write-Host "Compiling WiX sources..."
& "$WiXBin\candle.exe" `
    -arch x64 `
    -dSourceDir="$BuildDir" `
    -dVersion="$Version" `
    -ext WixUtilExtension `
    -out "$ObjDir\" `
    "$WixSource\Product.wxs" "$GeneratedFile"
Check-ExitCode # <--- CHECKS IF CANDLE FAILED

# 4. LINK (Light.exe)
Write-Host "Linking MSI..."
& "$WiXBin\light.exe" `
    -b "$BuildDir" `
    -ext WixUtilExtension -ext WixUIExtension `
    -out "$OutputDir\VianaEdge_$Version.msi" `
    "$ObjDir\Product.wixobj" "$ObjDir\HarvestedFiles.wixobj"
Check-ExitCode # <--- CHECKS IF LIGHT FAILED

Write-Host "SUCCESS: Installer created at $OutputDir\VianaEdge_$Version.msi" -ForegroundColor Green