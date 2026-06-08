## Why

DivineMap currently only documents a manual portable `windeployqt` deployment directory. The release workflow needs a CMake-driven `PACKAGE` target, similar to Slicer-style packaging, that produces one Windows installer executable.

## What Changes

- Add a CMake `PACKAGE` target and NSIS installer script for DivineMap.
- Make the `PACKAGE` target produce a single NSIS setup executable.
- During packaging, deploy Qt runtime files with `windeployqt --release --webengine`.
- Configure the installer for current-user installation without administrator elevation.
- Create Start Menu and Desktop shortcuts for `DivineMap.exe`.
- Preserve user settings, databases, logs, backups, and exports on uninstall.
- Document the `PACKAGE` target workflow using the existing build directory `D:\c-DivineMap\DivineMap-release`.

## Capabilities

### New Capabilities

- `windows-installer`: CMake/NSIS based Windows installer packaging behavior.

### Modified Capabilities

- None.

## Impact

- Updates top-level `CMakeLists.txt`.
- Adds CMake packaging helper scripts and an NSIS template under `cmake/`.
- Updates `docs/deployment.md`.
- Requires NSIS `makensis.exe` on packaging machines.
- Continues to rely on Qt 5.15 `windeployqt` to collect Qt and Qt WebEngine runtime files.
