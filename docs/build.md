# Build and Packaging Flow

This document describes the full Windows flow from source to installer for VUPRS Client.

## Pipeline

```text
CMake configure
      |
      v
Compile and link  ->  build/vuprs_client.exe
      |
      v
Run tests         ->  vuprs_client_tests
      |
      v
windeployqt       ->  build-portable/VUPRS-Client/
      |
      v
Inno Setup        ->  dist/VUPRS-Client-<version>-x64-setup.exe
```

## Prerequisites

| Dependency | Notes |
| :--- | :--- |
| OS | Windows 10/11, 64-bit |
| Qt | 6.11 MinGW 64-bit (Core, Widgets, Network, Test, Svg) |
| MinGW | 13.1, bundled with Qt |
| CMake | 3.16 or newer |
| Shell | Git Bash or MSYS2 Bash for building |
| PowerShell | Windows PowerShell 5.1 or newer for packaging |
| Inno Setup | 6.5 or newer, only needed for the installer |

The default tools are expected at:

```text
QT_ROOT   = D:/QT6.11/6.11.0/mingw_64
MINGW_BIN = D:/QT6.11/Tools/mingw1310_64/bin
```

Set `QT_ROOT` and `MINGW_BIN` if Qt or MinGW is installed elsewhere.

## 1. Configure and Build

From the repository root in Git Bash:

```bash
./build.sh
```

`build.sh` performs the following:

1. Configures CMake in `build/`.
2. Reads the project version from `CMakeLists.txt` (currently `1.0.0`).
3. Generates `app_version.h`.
4. Configures the Windows resource with the executable icon and version information.
5. Builds `vuprs_client_core`, the bundled static FFTW3 library and `vuprs_client`.
6. Builds and runs `vuprs_client_tests`.

Build outputs:

```text
build/vuprs_client.exe
build/vuprs_client_tests.exe
```

Useful options:

```bash
./build.sh --clean      # remove build/ and configure from scratch
./build.sh --debug      # Debug build
./build.sh --no-tests   # skip tests
BUILD_TYPE=Release ./build.sh
```

`app_version.h` and the Windows `.rc` file are generated in the build directory; do not edit them there.

## 2. Run Tests

Tests run automatically at the end of `build.sh`. To run them again:

```bash
ctest --test-dir build --output-on-failure
```

## 3. Create the Portable Bundle

In PowerShell from the repository root:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/package_windows.ps1
```

The packaging script:

1. Builds `vuprs_client` (unless `-SkipBuild` is used).
2. Copies the executable to `build-portable/VUPRS-Client/`.
3. Runs `windeployqt` to deploy Qt DLLs and required plugins.
4. Copies any missing MinGW runtime DLLs.
5. Verifies that `vuprs_client.exe`, `Qt6Core.dll` and `platforms\qwindows.dll` exist.
6. Writes a portable README.
7. Creates `build-portable/VUPRS-Client-portable.zip`.

Outputs:

```text
build-portable/VUPRS-Client/              portable folder
build-portable/VUPRS-Client-portable.zip  portable archive
```

Useful options:

```powershell
-SkipBuild              # package the current executable
-BuildDir build         # alternate CMake build directory
-OutDir build-portable  # alternate output directory
-NoZip                  # skip the zip archive
```

## 4. Create the Windows Installer

Install Inno Setup 6.5 or newer:

```powershell
winget install JRSoftware.InnoSetup
```

Then run:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/build_installer.ps1
```

`build_installer.ps1` performs the following:

1. Reads the version from `CMakeLists.txt` unless `-Version` is supplied.
2. Finds `ISCC.exe` in `PATH`, `Program Files`, or `%LOCALAPPDATA%\Programs`.
3. Calls `package_windows.ps1` unless `-SkipPortable` is used.
4. Passes the version, portable staging directory and output directory to `installer/windows/vuprs_client.iss`.
5. Compiles the installer with Inno Setup.

Output:

```text
dist/VUPRS-Client-<version>-x64-setup.exe
```

Installer behavior:

- Per-user installation; no administrator prompt.
- Default location: `%LOCALAPPDATA%\Programs\VUPRS Client`.
- Chinese and English installer UI.
- Start menu shortcut and optional desktop shortcut.
- Optional `.vbf` and `.vscn` file associations:
  - `.vbf` opens with `--playback`.
  - `.vscn` opens with `--scan-playback`.
- Uninstall entry under Windows Apps & features.
- Uninstall removes program files and file associations but keeps user configuration and recordings.

Useful options:

```powershell
-SkipBuild                     # reuse the current executable
-SkipPortable                  # reuse build-portable/VUPRS-Client
-Version 1.0.0                 # override the version
-InnoSetupCompiler <path>      # explicit ISCC.exe path
```

## Artifacts

| Path | Description |
| :--- | :--- |
| `build/vuprs_client.exe` | Release executable |
| `build/app_version.h` | Generated application version header |
| `build-portable/VUPRS-Client/` | Portable application folder |
| `build-portable/VUPRS-Client-portable.zip` | Portable archive |
| `dist/VUPRS-Client-<version>-x64-setup.exe` | Installer |

`build*` and `dist/` are ignored by Git.

## Versioning

The version is defined once in `CMakeLists.txt`:

```cmake
project(vuprs_client VERSION 1.0.0 LANGUAGES CXX)
```

It is used by:

- `app_version.h` and `vuprs_client.exe --version`;
- the Windows executable version resource;
- the portable package README;
- the installer file name and Add/Remove Programs entry.

For a new release, update this value and `docs/releases/`, then rebuild.

## Clean Rebuild

To rebuild everything from scratch:

```bash
./build.sh --clean
```

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/build_installer.ps1 -SkipBuild
```

If `build-portable` or `dist` contains stale output, delete those directories first or use `-SkipBuild`/`-SkipPortable` carefully.

## Automated GitHub Release

The workflow is defined in `.github/workflows/windows-release.yml`. It runs on a GitHub-hosted `windows-latest` runner, not on the developer's computer.

### Trigger

The only trigger is a pushed Git tag whose name starts with `v`:

```yaml
on:
  push:
    tags:
      - "v*"
```

A normal branch push, a pull request, or a commit to `main` does **not** start a release.

Release preconditions:

- The tag must be `v<version>` and match the version in `CMakeLists.txt`.
- The release notes file must exist at `docs/releases/<tag>.md`.

For example, version `1.0.0` requires tag `v1.0.0` and file `docs/releases/v1.0.0.md`.

CI pins Qt **6.8.3**, the latest 6.8 LTS patch available in Qt's online repository. Qt 6.8.5 is not currently published there, so the release runner cannot install it. The project only uses Qt modules and APIs available in 6.8.3; the CI build is the final compatibility check.

### Developer flow

```bash
# 1. Merge the release PR and update main
git checkout main
git pull --rebase

# 2. Create an annotated tag for the release commit
git tag -a v1.0.0 -m "VUPRS Client 1.0.0"

# 3. Push only this tag to trigger GitHub Actions
git push origin v1.0.0
```

A plain `git push` does not push tags. The tag push is the release trigger.

### GitHub Actions flow

```text
git push origin v1.0.0
        |
        v
GitHub receives the tag event
        |
        v
GitHub starts a windows-latest runner
        |
        v
Checkout the tagged commit
        |
        v
Check tag == v<CMake project version>
        |
        v
Check docs/releases/v1.0.0.md exists
        |
        v
Install Qt 6.8.3 MinGW 64-bit and MinGW tools
        |
        v
Run ./build.sh (build + tests)
        |
        v
Install Inno Setup
        |
        v
Run scripts/build_installer.ps1 -SkipBuild
        |
        v
Create dist/SHA256SUMS.txt
        |
        v
Upload installer, portable zip and checksums
        |
        v
Create/update the GitHub Release for v1.0.0
```

The workflow has `contents: write` permission and uses the temporary `GITHUB_TOKEN` to create the Release and upload assets. It does not need a personal access token.

Release assets:

- `VUPRS-Client-<version>-x64-setup.exe`
- `VUPRS-Client-portable.zip`
- `SHA256SUMS.txt`
- Release notes from `docs/releases/<tag>.md`

The same files are also uploaded as a GitHub Actions workflow artifact.

### Monitor and retry

- Open the repository's **Actions** tab to watch the run and inspect logs.
- Open the **Releases** page to see the published release and assets.
- If a transient failure occurs, use **Re-run jobs** in the Actions run. The tag does not need to be recreated.
- Do not move a tag after it has been published. If the source changes, create a new version and a new tag.
- The current workflow has no `workflow_dispatch` trigger; releases are started only by pushing a `v*` tag.

### Code signing

The workflow currently does not sign the executable or installer. Add a certificate-backed `signtool` step if code signing is required.

## Troubleshooting

- **Qt not found**: set `QT_ROOT` to the Qt `mingw_64` directory.
- **MinGW not found**: set `MINGW_BIN` to the Qt `Tools/mingw1310_64/bin` directory.
- **Link error: cannot open output file vuprs_client.exe**: close any running `vuprs_client.exe` instance.
- **ISCC.exe not found**: install Inno Setup 6.5+ or pass `-InnoSetupCompiler`.
- **Installer SmartScreen warning**: the current installer is unsigned; code signing requires a certificate and `signtool`.
- **Installation/upgrade file lock**: close the application before installing a newer version.

## Release Checklist

1. Update `project(... VERSION ...)` and release notes.
2. Run `./build.sh` and confirm tests pass.
3. Run `scripts/build_installer.ps1`.
4. Install on a clean Windows 10/11 x64 VM as a normal user.
5. Verify shortcuts, Chinese/English installer UI, `.vbf`/`.vscn` associations, playback and uninstall.
6. Optionally sign the installer and executable.
