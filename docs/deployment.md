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
