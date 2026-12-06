# GitHub automation

This directory contains repository automation and does not contain application
code.

- `workflows/windows-release.yml` - builds and tests the Windows application
  for `v*` tags, creates the portable package and installer, generates
  `SHA256SUMS.txt`, and publishes the files as a GitHub Release.

See [the build and packaging flow](../docs/build.md#automated-github-release)
for the release trigger, prerequisites and asset list.
