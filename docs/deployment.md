# DivineMap Deployment

Build with Qt 5.15 MSVC x64 and deploy a portable directory with `windeployqt`.

Recommended local configure command:

```powershell
cmake -S D:\c-DivineMap\DivineMap -B D:\c-DivineMap\DivineMap-debug -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH=C:\Qt\5.15.2\msvc2019_64
```

Recommended local build command:

```powershell
cmake --build D:\c-DivineMap\DivineMap-debug --config Debug
```

Portable deployment after a successful Release build:

```powershell
cmake --build D:\c-DivineMap\DivineMap-debug --config Release --target DivineMap
New-Item -ItemType Directory -Force D:\c-DivineMap\DivineMap-debug\deploy | Out-Null
Copy-Item D:\c-DivineMap\DivineMap-debug\Release\DivineMap.exe D:\c-DivineMap\DivineMap-debug\deploy\
C:\Qt\5.15.2\msvc2019_64\bin\windeployqt.exe --release --webengine D:\c-DivineMap\DivineMap-debug\deploy\DivineMap.exe
```

The application stores user settings and data under the user's config and app data directories by default, not beside the executable.

## NSIS Installer

The project provides a CMake `PACKAGE` target that creates a single NSIS setup executable.

Prerequisites:

- Qt 5.15 MSVC x64 with `windeployqt.exe`.
- NSIS with `makensis.exe`, default path `C:\Program Files (x86)\NSIS\makensis.exe`.
- A configured release build directory, for example `D:\c-DivineMap\DivineMap-release`.

Configure or refresh the release build directory:

```powershell
cmake -S D:\c-DivineMap\DivineMap -B D:\c-DivineMap\DivineMap-release -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH=C:\Qt\5.15.2\msvc2019_64
```

Build the installer:

```powershell
cmake --build D:\c-DivineMap\DivineMap-release --config Release --target PACKAGE
```

Expected output:

```text
D:\c-DivineMap\DivineMap-release\DivineMap-0.1.0-Setup.exe
```

The `PACKAGE` target builds `DivineMap.exe`, stages it under the build directory, runs `windeployqt --release --webengine`, and invokes NSIS to generate the setup executable.

Installer behavior:

- Installs for the current user only.
- Uses `%LOCALAPPDATA%\Programs\DivineMap` as the default install directory.
- Creates Start Menu and Desktop shortcuts for `DivineMap.exe`.
- Registers uninstall information under the current user.
- Uninstall removes installer-owned files and shortcuts.
- Uninstall preserves user settings, SQLite databases, logs, backups, and exports stored in user data/config directories.

This is a single executable installer, not a single-file installed application. The installed directory still contains `DivineMap.exe` plus Qt and Qt WebEngine runtime files.
