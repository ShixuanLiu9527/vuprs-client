# <img src="docs/images/logo.svg" alt="VUPRS logo" width="40" height="40" align="middle" /> VUPRS Client

**Vehicle Underbody Positioning and Recognition System - Client**

<img src="https://img.shields.io/badge/C%2B%2B-17-00599C.svg?style=flat-square" alt="C++17" /> <img src="https://img.shields.io/badge/Qt-6%20Widgets-064F8C.svg?style=flat-square" alt="Qt 6" /> <img src="https://img.shields.io/badge/platform-Windows%2010%2F11-lightgrey.svg?style=flat-square" alt="Platform" />

<b>English</b> &nbsp;|&nbsp; <a href="./docs/README_cn.md">简体中文</a>

VUPRS desktop client, a Windows application built with Qt 6 Widgets. It connects to the board-side server over a single TCP link, renders beamforming waveforms and the spatial scan heat map in real time, and supports inference display, `.vbf`/`.vscn` recording and playback, and CSV export. Part of the [VUPRS](https://github.com/ShixuanLiu9527/vuprs) project.

## Features

- **Single TCP link** - JSON control commands plus real-time BF, scan and inference frames from the board or the local mock.
- **Beam control** - algorithm selection (DCRCB/MVDR/CBF/No BF), parameter editing, pointing, start/stop/reset.
- **BF waveform & spectrum** - auto-follow/freeze, zoom/pan and Y-axis modes; optional FFT spectrum with rectangular/Hann/Hamming/Blackman windows, DC removal and playback resampling.
- **STFT analysis** - time-frequency heat map with adjustable window, DC removal and frame interval.
- **Spatial scan** - 2D heat map and interactive 3D hemisphere, power (dB) / linear modes and inference bars.
- **Recording & playback** - `.vbf`/`.vscn` recording, time-range playback, CSV export, spectrum CSV and STFT PNG export.
- **Interface** - Chinese/English UI, light/dark themes and configurable board/mock connection.

## Software Interface

<div align="center">
  <img src="docs/images/real_scan.png" alt="VUPRS client spatial scan heat map" style="width:44%; height:auto;" />
  <img src="docs/images/real_bf.png" alt="VUPRS client BF waveform playback" style="width:44%; height:auto;" />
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
| [Build and packaging](./docs/build.md) | Windows build, portable package, installer and GitHub release pipeline |
| [Config template](./docs/client_config.json) | Default client configuration |
| [Release note](./docs/releases/v1.0.0.md) | Latest release features and changes |

## Requirements

| Dependency | Notes |
| :--- | :--- |
| OS | Windows 10/11 |
| Qt | 6.11 MinGW 64-bit (Core, Widgets, Network, Test) |
| MinGW | 13.1 (bundled with Qt) |
| CMake | >= 3.16 |
| Shell | Git Bash or MSYS2 Bash |

---

_Shixuan Liu 2025_
