## Context

DivineMap is a Qt 5.15 MSVC x64 desktop application that uses Qt WebEngine. The existing release build directory is `D:\c-DivineMap\DivineMap-release`, and the current deployment documentation manually copies `Release\DivineMap.exe` to a deploy directory before running `windeployqt --release --webengine`.

The desired workflow is to use a CMake `PACKAGE` target, like Slicer-style packaging, so building the `PACKAGE` target creates a single installer executable.

The reference project `D:\a-DB\repornaire` deploys Qt dependencies from CMake by finding `windeployqt` from `Qt5_DIR` and invoking it as part of the build flow. DivineMap will use the same source of truth for Qt deployment, but at install-staging time so that CPack packages the complete deployed tree.

## Goals / Non-Goals

**Goals:**

- `cmake --build D:\c-DivineMap\DivineMap-release --config Release --target PACKAGE` produces a DivineMap NSIS setup executable.
- The setup executable installs only for the current user.
- The default install path is under the current user's local app data programs directory.
- The installer creates Start Menu and Desktop shortcuts for `DivineMap.exe`.
- Uninstall removes installer-owned files and shortcuts but preserves user data.
- Qt WebEngine runtime files are included through `windeployqt`.

**Non-Goals:**

- Do not create a true single-file installed application.
- Do not add auto-update, code signing, MSI/WiX support, or all-users installation.
- Do not delete settings, SQLite databases, logs, exports, or backups on uninstall.
- Do not hand-maintain a Qt dependency list.

## Decisions

### Use a project-owned CMake `PACKAGE` target

CMake permits a project-defined target named `PACKAGE`. DivineMap will use that target name directly and invoke a project-owned CMake packaging script. The script prepares a clean staging directory, runs `windeployqt`, and calls `makensis` with a project-owned NSIS template.

This keeps the release command familiar while avoiding CPack's default NSIS template, which requests administrator execution in this CMake version and is not aligned with current-user-only installation.

Alternatives considered:

- CPack NSIS: provides a standard target, but its default template requests administrator execution in CMake 3.31.
- Inno Setup: previously considered, but the requested implementation is NSIS.
- ZIP-only portable package: easier, but does not create shortcuts or uninstall registration.

### Stage only the main executable, then run `windeployqt`

CMake builds `DivineMap.exe`. The packaging script copies that executable to `<build-dir>/package/<config>/DivineMap`, then calls `windeployqt --release --webengine --dir <stage> <stage>/DivineMap.exe`.

This keeps the build tree clean and lets CPack collect exactly the runtime files in its staging prefix.

### Configure shortcuts in NSIS

The NSIS template creates a current-user Start Menu folder, a Start Menu shortcut, and a Desktop shortcut for `DivineMap.exe`. It writes uninstall registration under HKCU.

### Configure current-user NSIS installation in the template

The NSIS template sets `RequestExecutionLevel user`, uses `$LOCALAPPDATA\\Programs\\DivineMap` as the default install path, and calls `SetShellVarContext current` for install and uninstall shortcut operations.

The uninstall process is limited to the package install tree and generated shortcuts. DivineMap's user data is stored outside the install tree by the application and is not referenced by uninstall commands.

## Risks / Trade-offs

- NSIS behavior varies by installed version. -> Keep the NSIS script minimal and verify it with the installed `makensis.exe`.
- `windeployqt` can fail if the Qt tool path is missing. -> Resolve it from `Qt5_DIR` and fail at install/package time with a clear CMake error.
- Qt WebEngine produces a large installer. -> Use NSIS solid LZMA compression while accepting the necessary runtime size.
- Per-user install behavior depends on NSIS shell context. -> Add explicit NSIS commands to use current-user shell variable context.
- Unsigned installers may show Windows SmartScreen warnings. -> Leave code signing as a later release-hardening task.

## Migration Plan

1. Add a CMake `PACKAGE` target and NSIS template.
2. Add a CMake helper script that deploys Qt runtime files through `windeployqt`.
3. Reconfigure the existing release build directory.
4. Build the `PACKAGE` target in Release configuration.
5. Verify the installer executable exists in `D:\c-DivineMap\DivineMap-release`.

Rollback is to remove the packaging CMake additions. Installed application rollback is handled by uninstalling the package or installing a prior package; user data remains untouched.

## Open Questions

- Code signing remains unresolved until a signing certificate is available.
