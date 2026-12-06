# Installer sources

This directory contains the Windows installer definition and message files.

- `windows/vuprs_client.iss` - Inno Setup script for the per-user installer,
  shortcuts and `.vbf` / `.vscn` file associations.
- `windows/ChineseSimplified.isl` - Simplified Chinese installer messages.

Build the installer with `scripts/build_installer.ps1`; see
[docs/build.md](../docs/build.md#4-create-the-windows-installer) for details.
