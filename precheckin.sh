#!/usr/bin/env bash
# Local pre-checkin: run the same Release build and packaging steps as the
# GitHub release workflow, including the unit tests executed by build.sh.
#
# The release workflow additionally requires Inno Setup. Locally the installer
# is built when ISCC.exe is available and skipped with a warning otherwise; pass
# --require-installer to make that a hard failure.
#
# Usage:
#   ./precheckin.sh
#   ./precheckin.sh --require-installer
#   ./precheckin.sh --clean
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "${ROOT_DIR}"

echo "Running local pre-checkin: Release build, tests, portable package and installer..."
bash "${ROOT_DIR}/scripts/package_release.sh" "$@"

echo ""
echo "Pre-checkin passed. Artifacts:"
echo "  ${ROOT_DIR}/build/vuprs_client.exe"
echo "  ${ROOT_DIR}/build-portable/VUPRS-Client-portable.zip"
if [ -f "${ROOT_DIR}/dist/SHA256SUMS.txt" ]; then
    echo "  ${ROOT_DIR}/dist/SHA256SUMS.txt"
fi
