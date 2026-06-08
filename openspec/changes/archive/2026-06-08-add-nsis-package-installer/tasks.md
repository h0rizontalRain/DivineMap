## 1. OpenSpec Artifacts

- [x] 1.1 Create proposal, design, windows-installer spec, and implementation tasks.

## 2. CMake Packaging

- [x] 2.1 Add a CMake packaging helper script that stages `DivineMap.exe`, runs `windeployqt --release --webengine`, and invokes NSIS.
- [x] 2.2 Add an NSIS template for current-user install, shortcuts, uninstall registration, and data-preserving uninstall.
- [x] 2.3 Add a CMake `PACKAGE` target that depends on `DivineMap` and runs the packaging helper.

## 3. Documentation

- [x] 3.1 Update deployment documentation with the `PACKAGE` target workflow and uninstall data-preservation behavior.

## 4. Verification

- [x] 4.1 Validate the OpenSpec change artifacts.
- [x] 4.2 Reconfigure `D:\c-DivineMap\DivineMap-release`.
- [x] 4.3 Build the Release `PACKAGE` target and verify a setup executable is generated.
