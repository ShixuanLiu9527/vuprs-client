# GitHub automation

This directory contains repository automation and does not contain application
code.

- `workflows/precheckin.yml` - builds, tests and packages a branch on demand
  with the same release scripts, without publishing a release. It can skip
  tests or skip the build for docs-only changes.
- `workflows/precheckin-command.yml` - dispatches the pre-checkin workflow from
  a `precheckin` pull-request comment.
- `workflows/windows-release.yml` - builds and tests the Windows application
  for `v*` tags, creates the portable package and installer, generates
  `SHA256SUMS.txt`, and publishes the files as a GitHub Release.

The build workflows use `scripts/package_release.sh`; the root
`precheckin.sh` triggers the pre-checkin workflow and waits for it. See
[the build and packaging flow](../docs/build.md#local-pre-checkin) for details.
