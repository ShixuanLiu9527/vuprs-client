<#
.SYNOPSIS
    Tag the current main branch and push the tag to trigger the GitHub release.

.DESCRIPTION
    Checks that the current branch is main, updates it with git pull --rebase,
    then creates an annotated vX.Y.Z tag and pushes only that tag. Pushing the
    tag starts .github/workflows/windows-release.yml, which builds the Windows
    packages and publishes the GitHub release.

    The tag must match the project version in CMakeLists.txt and the file
    docs/releases/<tag>.md must exist, otherwise the workflow would fail.
    Those preconditions are checked by scripts/verify_release.ps1, the same
    script the workflow runs, before the tag is created.

    By default an existing tag is never moved. Use -Force to delete an
    existing local and/or remote tag and recreate it for the same version.

.PARAMETER Tag
    Release tag to create and push, in the form v<major>.<minor>.<patch>,
    for example v1.1.0.

.PARAMETER Force
    Overwrite an existing local/remote tag and the GitHub release built from
    it. Published tags should normally be immutable; use this only when a
    version must be rebuilt.

.EXAMPLE
    powershell -NoProfile -ExecutionPolicy Bypass -File scripts/release.ps1 v1.1.0

.EXAMPLE
    powershell -NoProfile -ExecutionPolicy Bypass -File scripts/release.ps1 v1.0.0 -Force
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true, Position = 0)]
    [string]$Tag,

    [switch]$Force
)

$ErrorActionPreference = "Stop"

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$rootDir = Split-Path -Parent $scriptDir
Set-Location $rootDir

function Fail([string]$Message) {
    Write-Host "ERROR: $Message" -ForegroundColor Red
    exit 1
}

if ($Tag -notmatch '^v([0-9]+)\.([0-9]+)\.([0-9]+)$') {
    Fail "Invalid tag '$Tag'. Expected the form v<major>.<minor>.<patch>, for example v1.1.0."
}
$version = $Tag.Substring(1)

# 1. Require the main branch and update it.
$branch = & git rev-parse --abbrev-ref HEAD
if ($LASTEXITCODE -ne 0) {
    Fail "Unable to determine the current branch. Is this a Git repository?"
}
$branch = $branch.Trim()
if ($branch -ne "main") {
    Fail "Current branch is '$branch'. Switch to main before releasing."
}

$status = & git status --porcelain
if ($LASTEXITCODE -ne 0) {
    Fail "git status failed."
}
if ($status) {
    Fail "The working tree has uncommitted changes. Commit or stash them before releasing."
}

Write-Host "Updating main with git pull --rebase..."
& git pull --rebase
if ($LASTEXITCODE -ne 0) {
    Fail "git pull --rebase failed. Resolve the problem and run the script again."
}

# 2. Run the same repository checks as the GitHub release workflow.
Write-Host "Verifying release prerequisites for $Tag..."
try {
    & (Join-Path $scriptDir "verify_release.ps1") -Tag $Tag
}
catch {
    Fail "Release check failed: $($_.Exception.Message)"
}

# 3. Create and push the tag. Existing tags are only moved with -Force.
& git rev-parse --quiet --verify "refs/tags/$Tag" | Out-Null
$localExists = $LASTEXITCODE -eq 0

$remoteTag = & git ls-remote --tags origin "refs/tags/$Tag"
if ($LASTEXITCODE -ne 0) {
    Fail "Unable to query tags on origin."
}
$remoteExists = -not [string]::IsNullOrWhiteSpace(($remoteTag -join ""))

if (($localExists -or $remoteExists) -and -not $Force) {
    Fail "Tag $Tag already exists. Published tags must not be moved; choose a new version or pass -Force to overwrite it."
}

if ($Force -and ($localExists -or $remoteExists)) {
    Write-Host "Overwriting existing tag $Tag (-Force)..." -ForegroundColor Yellow
    if ($localExists) {
        & git tag -d $Tag | Out-Null
        if ($LASTEXITCODE -ne 0) {
            Fail "Failed to delete local tag $Tag."
        }
    }
    if ($remoteExists) {
        & git push origin ":refs/tags/$Tag"
        if ($LASTEXITCODE -ne 0) {
            Fail "Failed to delete remote tag $Tag. The remote tag was left unchanged."
        }
    }
}

Write-Host "Creating annotated tag $Tag..."
& git tag -a $Tag -m "VUPRS Client $version"
if ($LASTEXITCODE -ne 0) {
    Fail "Failed to create tag $Tag."
}

Write-Host "Pushing tag $Tag to origin..."
& git push origin $Tag
if ($LASTEXITCODE -ne 0) {
    & git tag -d $Tag | Out-Null
    Fail "Failed to push tag $Tag. The local tag was deleted; run the script again after fixing the problem."
}

Write-Host ""
Write-Host "Pushed $Tag. GitHub Actions will build and publish the release." -ForegroundColor Green
Write-Host "Open the repository's Actions tab to monitor the workflow."
