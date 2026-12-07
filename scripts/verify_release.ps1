<#
.SYNOPSIS
    Verify a release tag against the repository before a release is built.

.DESCRIPTION
    Checks that the tag matches the project version in CMakeLists.txt and that
    the release notes file docs/releases/<tag>.md exists. These are the checks
    the GitHub release workflow runs before building; scripts/release.ps1 calls
    this same script before pushing the tag, so the local preflight and CI
    cannot drift apart.

    The script throws on the first failed check, which fails the step in the
    workflow. Callers can catch the error and handle it themselves.

.PARAMETER Tag
    Release tag to verify, for example v1.1.0. Defaults to the GITHUB_REF_NAME
    environment variable, which the release workflow sets for tag pushes.

.EXAMPLE
    ./scripts/verify_release.ps1 -Tag v1.1.0

.EXAMPLE
    $env:GITHUB_REF_NAME = "v1.1.0"; ./scripts/verify_release.ps1
#>
[CmdletBinding()]
param(
    [string]$Tag = $env:GITHUB_REF_NAME
)

$ErrorActionPreference = "Stop"

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$rootDir = Split-Path -Parent $scriptDir

function Fail([string]$Message) {
    throw $Message
}

if ([string]::IsNullOrWhiteSpace($Tag)) {
    Fail "No tag was provided and GITHUB_REF_NAME is not set."
}

$cmake = Get-Content -LiteralPath (Join-Path $rootDir "CMakeLists.txt") -Raw
$match = [regex]::Match($cmake, 'project\s*\(\s*vuprs_client\s+VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)')
if (-not $match.Success) {
    Fail "Cannot read the project version from CMakeLists.txt"
}
$version = $match.Groups[1].Value
if ($Tag -ne "v$version") {
    Fail "Tag $Tag does not match project version v$version"
}

$notes = Join-Path (Join-Path $rootDir "docs/releases") "$Tag.md"
if (-not (Test-Path -LiteralPath $notes)) {
    Fail "Missing release notes: docs/releases/$Tag.md"
}

Write-Host "Verified $Tag against project version v$version and docs/releases/$Tag.md." -ForegroundColor Green
