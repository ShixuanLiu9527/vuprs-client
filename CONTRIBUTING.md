# Contributing

VUPRS Client is developed on short-lived branches and merged through pull
requests targeting `main`. Normal development does not push directly to `main`.

## Before you start

- Windows 10/11 x64
- Qt 6.8.3 with the MinGW 64-bit kit and the matching MinGW toolchain
- CMake and Git for Windows (Git Bash for the shell scripts)
- GitHub CLI (`gh`) for Pre-checkin and pull-request commands

Build locally with:

```bash
./build.sh
```

See [docs/build.md](docs/build.md) for the full build, test and packaging
instructions, or [docs/build_cn.md](docs/build_cn.md) for the Chinese guide.

## Pull requests

1. Create a branch from `main`:

   ```bash
   git switch main
   git pull --rebase
   git switch -c <type>/<short-name>
   ```

2. Keep each pull request focused. Update tests and documentation when behavior
   or user-facing commands change.
3. Push the branch and open a pull request against `main`.
4. Trigger Pre-checkin for the latest commit:
   - comment `precheckin` on the pull request, or
   - run `./precheckin.sh` from the branch.
5. Wait for the `Pre-checkin` check to pass before merging.

Pre-checkin runs on demand. Every new commit invalidates the previous result, so
run it again after any push. Add `--package` only when packaging is needed;
`--docs-only` is only valid when the pull request changes files under `docs/`.
The `main` ruleset blocks merging until the latest commit has a successful
`Pre-checkin` status.

## Commit and repository hygiene

- Use short, imperative commit subjects such as `fix: ...`, `docs: ...` or
  `ci: ...`.
- Do not commit build directories, recordings, local configuration or generated
  release artifacts.
- Releases are created by maintainers with `./release.sh`; normal pull requests
  never publish a release.
