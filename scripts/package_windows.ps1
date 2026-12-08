<#
.SYNOPSIS
    Build and package VUPRS Client as a portable Windows folder and zip.

.DESCRIPTION
    Builds the Release executable in an existing CMake build directory, then
    uses Qt's windeployqt to collect the Qt DLLs and platform plugins. The
    matching MinGW runtime DLLs are deployed as well, so the resulting folder
    does not depend on Qt or Git/MinGW being installed on the target PC.

    The output is:
        <OutDir>\VUPRS-Client\               portable folder
        <OutDir>\VUPRS-Client-portable.zip   zip of that folder

.PARAMETER BuildDir
    Existing CMake build directory. It must contain CMakeCache.txt.
    Default: build

.PARAMETER OutDir
    Output directory for the portable folder and zip.
    Default: build-portable

.PARAMETER WinDeployQt
    Full path to windeployqt.exe. Detected from PATH or CMakeCache.txt by default.

.PARAMETER SkipBuild
    Package the current executable without rebuilding.

.PARAMETER NoZip
    Create only the portable folder, not the zip archive.

.EXAMPLE
    powershell -NoProfile -ExecutionPolicy Bypass -File scripts\package_windows.ps1

.EXAMPLE
    powershell -NoProfile -ExecutionPolicy Bypass -File scripts\package_windows.ps1 -BuildDir build -OutDir build-portable -SkipBuild
#>
[CmdletBinding()]
param(
    [string]$BuildDir = "build",
    [string]$OutDir = "build-portable",
    [string]$WinDeployQt = "",
    [switch]$SkipBuild,
    [switch]$NoZip
)

$ErrorActionPreference = "Stop"

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$rootDir = Split-Path -Parent $scriptDir
Set-Location $rootDir

function Fail([string]$Message) {
    Write-Host "ERROR: $Message" -ForegroundColor Red
    exit 1
}

function Get-CacheValue([string]$Name) {
    $cachePath = Join-Path $BuildDir "CMakeCache.txt"
    if (-not (Test-Path $cachePath)) { return "" }
    $match = Select-String -Path $cachePath -Pattern "^$Name(?::[^=]*)?=(.*)$" |
        Select-Object -First 1
    if ($null -eq $match) { return "" }
    return $match.Matches[0].Groups[1].Value.Trim()
}

function Find-ClientExe {
    $rootExe = Join-Path $BuildDir "vuprs_client.exe"
    if (Test-Path $rootExe) { return Get-Item $rootExe }
    $releaseExe = Join-Path $BuildDir "Release\vuprs_client.exe"
    if (Test-Path $releaseExe) { return Get-Item $releaseExe }
    return Get-ChildItem -Path $BuildDir -Filter "vuprs_client.exe" -File -Recurse -ErrorAction SilentlyContinue |
        Select-Object -First 1
}

if (-not (Test-Path (Join-Path $BuildDir "CMakeCache.txt"))) {
    Fail "Build directory '$BuildDir' is not configured. Run cmake -S . -B $BuildDir first, or pass -BuildDir."
}

$exe = Find-ClientExe

if (-not $SkipBuild) {
    Write-Host "Building vuprs_client (Release)..." -ForegroundColor Cyan
    & cmake --build $BuildDir --target vuprs_client --config Release --parallel
    if ($LASTEXITCODE -ne 0) { Fail "Build failed." }
    $exe = Find-ClientExe
}

if ($null -eq $exe) {
    Fail "vuprs_client.exe was not found in '$BuildDir'. Build it first or pass -SkipBuild only if it exists."
}

if ([string]::IsNullOrWhiteSpace($WinDeployQt)) {
    $command = Get-Command windeployqt.exe -ErrorAction SilentlyContinue
    if ($null -ne $command) {
        $WinDeployQt = $command.Source
    }
}

if ([string]::IsNullOrWhiteSpace($WinDeployQt)) {
    $prefix = (Get-CacheValue "CMAKE_PREFIX_PATH") -split ";" | Select-Object -First 1
    if (-not [string]::IsNullOrWhiteSpace($prefix)) {
        $candidate = Join-Path $prefix "bin\windeployqt.exe"
        if (Test-Path $candidate) { $WinDeployQt = $candidate }
    }
}

if ([string]::IsNullOrWhiteSpace($WinDeployQt) -or -not (Test-Path $WinDeployQt)) {
    Fail "windeployqt.exe was not found. Add Qt's bin directory to PATH or pass -WinDeployQt <path>."
}

Write-Host "Executable: $($exe.FullName)" -ForegroundColor Gray
Write-Host "windeployqt: $WinDeployQt" -ForegroundColor Gray

$stage = Join-Path $OutDir "VUPRS-Client"
if (Test-Path $stage) {
    Write-Host "Cleaning $stage..."
    Remove-Item $stage -Recurse -Force
}
New-Item -ItemType Directory -Path $stage -Force | Out-Null
Copy-Item $exe.FullName (Join-Path $stage "vuprs_client.exe")
foreach ($icon in @("file_vbf.ico", "file_vscn.ico")) {
    Copy-Item (Join-Path $rootDir "ui\icons\$icon") (Join-Path $stage $icon)
}

Write-Host "Deploying Qt runtime..." -ForegroundColor Cyan
& $WinDeployQt --release --compiler-runtime --no-translations --no-opengl-sw --no-system-d3d-compiler --dir $stage (Join-Path $stage "vuprs_client.exe")
if ($LASTEXITCODE -ne 0) { Fail "windeployqt failed." }

# windeployqt normally copies the compiler runtime; fall back to the compiler
# directory from CMakeCache.txt if any runtime DLL is still missing.
$compiler = Get-CacheValue "CMAKE_CXX_COMPILER"
if (-not [string]::IsNullOrWhiteSpace($compiler)) {
    $compilerDir = Split-Path -Parent $compiler
    foreach ($dll in @("libstdc++-6.dll", "libgcc_s_seh-1.dll", "libwinpthread-1.dll")) {
        $target = Join-Path $stage $dll
        if (-not (Test-Path $target)) {
            $source = Join-Path $compilerDir $dll
            if (Test-Path $source) { Copy-Item $source $target }
        }
    }
}

$required = @("vuprs_client.exe", "Qt6Core.dll", "platforms\qwindows.dll")
foreach ($item in $required) {
    if (-not (Test-Path (Join-Path $stage $item))) {
        Fail "Deployment is incomplete: missing $item"
    }
}

$readme = @"
VUPRS Client - portable Windows build

Requirements:
- Windows 10/11, 64-bit (x64)
- A desktop session and network access to the VUPRS board

Run vuprs_client.exe. Keep this whole folder together: the Qt DLLs,
platforms\qwindows.dll and the MinGW runtime DLLs are required.

Configuration is written to %LOCALAPPDATA%\VUPRS\VUPRS Client.
Recordings are written to the folder configured in Settings.

Packed: $(Get-Date -Format "yyyy-MM-dd HH:mm:ss")
"@
Set-Content -Path (Join-Path $stage "README.txt") -Value $readme -Encoding UTF8

if (-not $NoZip) {
    $zip = Join-Path $OutDir "VUPRS-Client-portable.zip"
    if (Test-Path $zip) { Remove-Item $zip -Force }
    Write-Host "Creating $zip..." -ForegroundColor Cyan
    Compress-Archive -Path $stage -DestinationPath $zip -CompressionLevel Optimal
    $zipInfo = Get-Item $zip
    Write-Host ("Portable zip: {0} ({1:N1} MB)" -f $zipInfo.FullName, ($zipInfo.Length / 1MB)) -ForegroundColor Green
}

$folderSize = (Get-ChildItem $stage -Recurse -File | Measure-Object Length -Sum).Sum
Write-Host ("Portable folder: {0} ({1:N1} MB)" -f (Resolve-Path $stage).Path, ($folderSize / 1MB)) -ForegroundColor Green
