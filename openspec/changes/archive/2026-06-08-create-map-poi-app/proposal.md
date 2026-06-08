## Why

The project needs a personal Windows desktop tool for collecting and managing places of interest on an interactive map. The first version should let a single user search external map data, save confirmed places locally, and visually inspect which saved places exist in a map area without introducing cloud sync, multi-user workflows, or offline map storage.

## What Changes

- Add a Qt 5.15 desktop EXE built with CMake, targeting Windows with an MSVC x64 toolchain and C++17.
- Provide an interactive online map using Qt Widgets plus `QWebEngineView`, with AMap JS API handling map rendering, markers, marker clustering, map controls, and pending marker adjustment.
- Use AMap Web Service APIs from C++/Qt Network for keyword place search, optional input suggestions, geocoding-related lookup, and reverse geocoding.
- Store user-owned place data locally in SQLite, including place libraries/layers, global categories, fixed place statuses, coordinates, notes, timestamps, and soft deletion state.
- Store user configuration in a `QSettings` INI file, including separate AMap JS API key, JS security code, Web Service key, default map behavior, database path, and basic UI preferences.
- Provide a three-pane desktop workflow: search and library/list controls on the left, map in the center, and place details/editing on the right.
- Support adding places from search results, manual coordinates, or the current map center; allow pending markers to be dragged before saving.
- Support filtering and browsing saved places by visible library/layer, category, status, local search keyword, and current map viewport list mode.
- Support CSV export for the current selected/screened place set and JSON export for full local backup.
- Add local logging and user-friendly error handling for database, configuration, map loading, and AMap Web Service failures.
- Add focused Qt Test coverage for non-UI core logic such as database migration, repository behavior, validation, duplicate detection, settings defaults, and export output.
- Do not add commercial workflows, cloud storage, multi-user support, route planning, offline map packages, batch editing, import, custom regions, or full UI automation in the first version.

## Capabilities

### New Capabilities

- `place-data-management`: Local SQLite storage and management of saved places, libraries/layers, categories, statuses, validation, soft deletion, timestamps, and duplicate detection.
- `map-visualization`: Interactive AMap-backed map display, marker rendering, marker clustering, viewport tracking, map/list/detail selection linkage, and pending marker position adjustment.
- `place-discovery`: AMap Web Service based keyword search, input suggestion support, candidate selection, reverse geocoding for manually positioned places, and add-from-search/manual/center workflows.
- `app-configuration`: QSettings INI based configuration for map defaults, AMap credentials, database path, UI preferences, startup behavior, partial feature availability, diagnostics, and logging.
- `data-export`: CSV export of the current place set and JSON export of complete local data for backup and migration readiness.

### Modified Capabilities

- None.

## Impact

- New CMake/Qt 5.15 desktop application structure with Qt Widgets, WebEngineWidgets, WebChannel, Sql, and Network dependencies.
- New Qt Designer `.ui` files for main window, settings, library management, and category management dialogs.
- New embedded Qt Resource map page assets for the AMap JS API based map surface.
- New SQLite schema and migration layer for `app_metadata`, `place_libraries`, `categories`, and `places`.
- New C++ services/repositories for settings, database access, place persistence, AMap Web Service calls, map bridge communication, validation, duplicate detection, export, and logging.
- New local deployment workflow using `windeployqt` to produce a portable Windows application directory.
