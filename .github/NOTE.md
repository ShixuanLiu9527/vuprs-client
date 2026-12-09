# GitHub automation

This directory contains repository automation and does not contain application
code.

- `workflows/precheckin.yml` - builds, tests and packages a pull request with
  the same release scripts, without publishing a release.
- `workflows/windows-release.yml` - builds and tests the Windows application
  for `v*` tags, creates the portable package and installer, generates
  `SHA256SUMS.txt`, and publishes the files as a GitHub Release.

Both workflows use `scripts/package_release.sh`, which is also used by the
local root `precheckin.sh`. See
[the build and packaging flow](../docs/build.md#local-pre-checkin) for details.
