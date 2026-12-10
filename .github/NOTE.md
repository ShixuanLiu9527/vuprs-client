# GitHub automation

This directory contains repository automation and does not contain application
code.

- `workflows/precheckin.yml` - builds and tests a branch on demand, without
  publishing a release. It publishes a `Pre-checkin` commit status and a
  `Pre-checkin (details)` check run on the tested commit. Packaging is opt-in;
  it can also skip tests or skip the build for docs-only changes.
- `workflows/precheckin-command.yml` - dispatches the pre-checkin workflow from
  a `precheckin` pull-request comment.
- `workflows/windows-release.yml` - builds and tests the Windows application
  for `v*` tags, creates the portable package and installer, generates
  `SHA256SUMS.txt`, and publishes the files as a GitHub Release.

The release workflow uses `scripts/package_release.sh`; pre-checkin uses it
only with the `package` option. The root `precheckin.sh` triggers the
pre-checkin workflow and waits for it.

The active repository ruleset `Require Pre-checkin` requires the
`Pre-checkin` status on `main` before a pull request can merge. Because runs
are on demand, every new commit needs a fresh pre-checkin run; until then the
pull request remains blocked. See
[the build and packaging flow](../docs/build.md#pre-checkin) for details.
