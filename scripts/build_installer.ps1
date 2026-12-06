<#
.SYNOPSIS
    Build the VUPRS Client portable bundle and Windows installer.

.DESCRIPTION
    Calls package_windows.ps1 to stage the Release build, then compiles
    installer/windows/vuprs_client.iss with Inno Setup.

.PARAMETER BuildDir
    CMake build directory. Default: build.

.PARAMETER PortableDir
    Directory for the staged portable bundle. Default: build-portable.

.PARAMETER OutDir
    Installer output directory. Default: dist.

.PARAMETER Version
    Installer version. Default: read from CMakeLists.txt.

.PARAMETER InnoSetupCompiler
    Full path to ISCC.exe. Auto-detected from PATH or the default install dirs.

.PARAMETER SkipBuild
    Package the existing executable instead of rebuilding.

.PARAMETER SkipPortable
    Reuse an existing build-portable\VUPRS-Client directory.
#>
[CmdletBinding()]
param(
    [string]$BuildDir = "build",
    [string]$PortableDir = "build-portable",
    [string]$OutDir = "dist",
    [string]$Version = "",
    [string]$InnoSetupCompiler = "",
    [switch]$SkipBuild,
    [switch]$SkipPortable
)

$ErrorActionPreference = "Stop"

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$rootDir = Split-Path -Parent $scriptDir
Set-Location $rootDir

function Fail([string]$Message) {
    Write-Host "ERROR: $Message" -ForegroundColor Red
    exit 1
}

if ([string]::IsNullOrWhiteSpace($Version)) {
    $cmake = Get-Content (Join-Path $rootDir "CMakeLists.txt") -Raw
    $match = [regex]::Match($cmake, "project\s*\(\s*vuprs_client\s+VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)")
    if ($match.Success) {
        $Version = $match.Groups[1].Value
    }
    else {
        $Version = "1.0.0"
    }
}

if ([string]::IsNullOrWhiteSpace($InnoSetupCompiler)) {
    $command = Get-Command ISCC.exe -ErrorAction SilentlyContinue
    if ($null -ne $command) {
        $InnoSetupCompiler = $command.Source
    }
    else {
        $candidates = @(
            "$env:ProgramFiles\Inno Setup 6\ISCC.exe",
            "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe",
            "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe"
        )
        foreach ($candidate in $candidates) {
            if (Test-Path $candidate) {
                $InnoSetupCompiler = $candidate
                break
            }
        }
    }
}

if ([string]::IsNullOrWhiteSpace($InnoSetupCompiler) -or -not (Test-Path $InnoSetupCompiler)) {
    Fail "ISCC.exe was not found. Install Inno Setup 6, add it to PATH, or pass -InnoSetupCompiler <path>."
}

$portableScript = Join-Path $scriptDir "package_windows.ps1"
if (-not $SkipPortable) {
    if ($SkipBuild) {
        & $portableScript -BuildDir $BuildDir -OutDir $PortableDir -SkipBuild
    }
    else {
        & $portableScript -BuildDir $BuildDir -OutDir $PortableDir
    }
    if ($LASTEXITCODE -ne 0) { Fail "Portable packaging failed." }
}

$stage = Join-Path (Join-Path $rootDir $PortableDir) "VUPRS-Client"
$exe = Join-Path $stage "vuprs_client.exe"
if (-not (Test-Path $exe)) {
    Fail "Portable staging directory is missing vuprs_client.exe: $stage"
}

$outPath = Join-Path $rootDir $OutDir
New-Item -ItemType Directory -Path $outPath -Force | Out-Null
$iss = Join-Path $rootDir "installer\windows\vuprs_client.iss"
if (-not (Test-Path $iss)) {
    Fail "Installer script was not found: $iss"
}

$defines = @(
    "/DAppVersion=$Version",
    "/DStageDir=$stage",
    "/DOutputDir=$outPath"
)
Write-Host "Building installer with Inno Setup..." -ForegroundColor Cyan
& $InnoSetupCompiler @defines $iss
if ($LASTEXITCODE -ne 0) { Fail "Inno Setup compilation failed." }

$installer = Join-Path $outPath "VUPRS-Client-$Version-x64-setup.exe"
if (-not (Test-Path $installer)) {
    Fail "Installer was not produced: $installer"
}
$info = Get-Item $installer
Write-Host ("Installer: {0} ({1:N1} MB)" -f $info.FullName, ($info.Length / 1MB)) -ForegroundColor Green
