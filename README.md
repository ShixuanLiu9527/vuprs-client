<p align="center">
  <img src="ui/icons/app_icon.svg" alt="VUPRS Client icon" width="120" height="120" />
</p>

<h1 align="center">VUPRS Client</h1>

<p align="center"><strong>Vehicle Underbody Positioning and Recognition System — Client</strong></p>

<p align="center">
  <img src="https://img.shields.io/badge/C%2B%2B-17-00599C.svg?style=flat-square" alt="C++17" />
  <img src="https://img.shields.io/badge/Qt-6%20Widgets-064F8C.svg?style=flat-square" alt="Qt 6" />
  <img src="https://img.shields.io/badge/platform-Windows%2010%2F11-lightgrey.svg?style=flat-square" alt="Platform" />
  <img src="https://img.shields.io/badge/license-MIT-green.svg?style=flat-square" alt="MIT License" />
  <img src="https://img.shields.io/github/v/release/ShixuanLiu9527/vuprs-client?style=flat-square&amp;label=release" alt="Latest release" />
</p>

<p align="center"><b>English</b> &nbsp;|&nbsp; <a href="./docs/README_cn.md">简体中文</a></p>

VUPRS desktop client, a Windows application built with Qt 6 Widgets. It connects to the board-side server over a single TCP link, renders beamforming waveforms and the spatial scan heat map in real time, and supports inference display, `.vbf`/`.vscn` recording and playback, and CSV export. Part of the [VUPRS](https://github.com/ShixuanLiu9527/vuprs) project.

## Features

- **Single TCP link** - JSON control commands plus binary BF / scan / inference frames pushed by the server.
- **Board link & mock** - board address/port are configurable in Settings and saved to `client_config.json` (default `192.168.50.10:8080`); use `vuprs_mock_server` when no board is available.
- **Beam control** - read and modify parameters, switch beamforming algorithms, adjust the pointing direction, start, stop and reset.
- **BF waveform** - real-time plotting with auto-follow, freeze, zoom/pan, cursor readout, per-pixel min/max downsampling, scientific Y labels and adaptive/fixed/zero-centered Y modes.
- **Spatial scan** - selectable MVDR-DL / CBF scan, 2D heat map or draggable 3D hemisphere view, interpolated 1 degree scan data on the left and horizontal inference bars on the right; power (dB) / linear (a.u.) display.
- **Interface** - Chinese / English UI, light and dark themes, and a Microsoft YaHei / Noto Sans font stack.
- **Inference** - per-frame normalized Q31 tensor display with an argmax marker.
- **Recording & playback** - self-describing `.vbf` BF recording with selectable 16-bit symmetric quantization (default) or 32-bit samples, time-range playback, plus `.vscn` scan power recording/playback and three-column `alt,az,power_db` CSV export.

## Software Interface

<div align="center">
  <img src="docs/images/real_scan.png" alt="VUPRS client spatial scan heat map" width="44%" />
  <img src="docs/images/real_bf.png" alt="VUPRS client BF waveform playback" width="44%" />
  <br/>
  <em>VUPRS client: spatial scan heat map (left) and BF waveform playback (right)</em>
</div>


## Documentation

| Document | Content |
| :--- | :--- |
| [Usage](./docs/usage.md) | Connection, control, display, recording, playback, settings and FAQ |
| [`.vbf` format](./docs/vbf_format.md) | Byte-level file layout, data types and read rules |
| [`.vscn` format](./docs/scan_format.md) | Scan power recording layout and CSV columns |
| [Reading recordings](./docs/read_recordings.md) | Python (list) and MATLAB (matrix) reader examples for `.vbf` and `.vscn` |
| [Network protocol](./docs/protocol_cmd.md) | Control commands, error codes and frame layouts |
| [Config template](./docs/client_config.json) | Default client configuration |
| [Release notes v1.0.0](./docs/releases/v1.0.0.md) | English feature release notes |

## Requirements

| Dependency | Notes |
| :--- | :--- |
| OS | Windows 10/11 |
| Qt | 6.11 MinGW 64-bit (Core, Widgets, Network, Test) |
| MinGW | 13.1 (bundled with Qt) |
| CMake | >= 3.16 |
| Shell | Git Bash or MSYS2 Bash |

## Build

Run in Git Bash:

```bash
./build.sh
```

Release build by default; tests run after the build and the output is `build/vuprs_client.exe`. Override the Qt/MinGW paths with `QT_ROOT` and `MINGW_BIN`.

See [Build and packaging flow](docs/build.md) for the complete Windows pipeline from CMake to installer.

## Package

Build a portable Windows folder and zip (Qt DLLs, platform plugins and the MinGW runtime included):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/package_windows.ps1
```

The result is `build-portable/VUPRS-Client/` and `build-portable/VUPRS-Client-portable.zip`. Copy or unzip the whole folder on the target PC; Qt does not need to be installed. Use `-SkipBuild` to package the current executable, and `-BuildDir`, `-OutDir` or `-NoZip` to override the defaults.

To build a per-user Windows installer, install Inno Setup 6.5 or newer, then run:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/build_installer.ps1
```

The installer is written to `dist/VUPRS-Client-<version>-x64-setup.exe`. It creates a Start menu shortcut, offers an optional desktop shortcut, and can register `.vbf` and `.vscn` file associations. Uninstalling removes the application and associations while leaving user configuration and recordings in place. Use `-SkipBuild`, `-SkipPortable` or `-InnoSetupCompiler` to control the build.

Tagged releases are built and published automatically by GitHub Actions. See [Automated GitHub Release](docs/build.md#automated-github-release).

## Run

```bash
# Board
./build/vuprs_client.exe --connect --host 192.168.50.10 --port 8080

# Local mock
./build/vuprs_client.exe --connect --host 127.0.0.1 --port 18080

# BF playback
./build/vuprs_client.exe --playback recordings/xxx.vbf

# Scan playback
./build/vuprs_client.exe --scan-playback recordings/xxx.vscn
```

See [Usage](./docs/usage.md) for details.

## Repository Layout

| Path | Content |
| :--- | :--- |
| `app/` | Application entry point |
| `core/` | Frame codec, Fibonacci grid, waveform ring buffer, configuration |
| `net/` | TCP control/data client and command queue |
| `record/` | `.vbf`/`.vscn` read/write, CSV export and recording threads |
| `ui/` | Main window, theme, application icon and resources |
| `ui/widgets/` | Waveform, spectrum, hemisphere and inference widgets |
| `ui/dialogs/` | Settings and time-range dialogs |
| `3rdparty/fftw3/` | Vendored FFTW source used by the spectrum panel |
| `tests/` | Protocol, grid, buffer, configuration, recording and playback tests |
| `scripts/` | Packaging scripts |
| `docs/` | Usage, protocol and file-format documents |
| `build.sh` | Build script |
| `CMakeLists.txt` | Build definition |

## License

Released under the [MIT License](./LICENSE).

---

_Shixuan Liu 2025–2026_
