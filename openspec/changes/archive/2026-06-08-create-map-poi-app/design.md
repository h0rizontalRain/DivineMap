## Context

This repository currently contains OpenSpec planning artifacts but no application code. The change will create the first version of DivineMap as a personal Windows desktop application for saving and browsing places of interest on an online map.

The application will be built with Qt 5.15, CMake, MSVC x64, and C++17. It will use Qt Widgets for the desktop management UI, `QWebEngineView` for an embedded AMap JavaScript map, `QWebChannel` for C++/JavaScript communication, Qt Network for AMap Web Service calls, Qt Sql for SQLite persistence, and `QSettings` in INI format for local configuration.

The user owns and stores only their confirmed place records locally. Map rendering and external place discovery remain online AMap features; offline map storage is explicitly excluded from the first version.

## Goals / Non-Goals

**Goals:**

- Create a from-zero Qt 5.15/CMake Windows desktop application scaffold that can be built and deployed as a portable EXE directory.
- Provide a clear separation between desktop business logic, local persistence, online AMap service calls, and embedded map rendering.
- Store place data in a local SQLite database with schema versioning and deterministic migrations.
- Store runtime configuration in a user-directory INI file through `QSettings::IniFormat`.
- Support partial functionality when one of the AMap credentials is missing or invalid: existing local data remains manageable even if online map or search is unavailable.
- Keep the first implementation modular enough for future import, provider switching, and offline enhancements without building those features now.

**Non-Goals:**

- No cloud sync, accounts, multi-user permissions, or server backend.
- No offline map tile packages or local caching of provider map data beyond browser/runtime behavior.
- No route planning, navigation, current-location tracking, custom drawn regions, heatmaps, or GIS analysis.
- No import workflow, batch editing, installer, auto-update system, or full UI automation in the first version.
- No complete multi-provider implementation; only AMap is implemented while provider boundaries are kept explicit.

## Decisions

### Use Qt Widgets with an embedded WebEngine map

The desktop shell will use Qt Widgets and Qt Designer `.ui` files. The map surface will be a `QWebEngineView` loading a resource-embedded HTML/JavaScript page.

Alternatives considered:

- Qt Quick/QML: good for modern visual UI, but unnecessary for a management-heavy desktop tool and less aligned with the requested Qt 5.15 Widgets preference.
- Qt Location: more native to Qt, but less direct for AMap JS integration and Chinese POI workflows.
- Custom `QGraphicsView` map: avoids WebEngine size but would require custom map tiles, projection, controls, and clustering.

### Split AMap responsibilities between JS API and Web Service API

The AMap Web JS API key and security code are used only by the embedded map page for rendering, markers, map controls, clustering, viewport events, and draggable pending markers. A separate AMap Web Service key is used by C++/Qt Network for keyword search, optional input suggestions, geocoding-related lookup, and reverse geocoding.

This keeps the search workflow in C++ where the desktop UI, validation, candidate selection, logging, and persistence already live, while keeping map rendering in JavaScript where the AMap map SDK is strongest.

### Keep C++ as the source of truth for place state

JavaScript provides map interactions and coordinate updates, but the authoritative draft/current place state remains in C++. Saving a place uses the Qt form state, validation services, duplicate detection, and a SQLite transaction.

Core bridge calls:

- C++ to JS: initialize map, set places, focus place, show/clear pending place, set visible/filter-adjusted markers.
- JS to C++: map ready, marker clicked, viewport changed, pending marker moved, map center requested, map error.

### Use one SQLite file with multiple logical libraries/layers

The application uses one SQLite database file. "Libraries" or "layers" are business groupings stored in `place_libraries`, not separate database files.

Initial schema version 1:

- `app_metadata(key TEXT PRIMARY KEY, value TEXT NOT NULL)`
- `place_libraries(id INTEGER PRIMARY KEY, name TEXT NOT NULL, color TEXT NOT NULL, visible INTEGER NOT NULL, sort_order INTEGER NOT NULL, created_at TEXT NOT NULL, updated_at TEXT NOT NULL, deleted_at TEXT)`
- `categories(id INTEGER PRIMARY KEY, name TEXT NOT NULL, color TEXT, sort_order INTEGER NOT NULL, is_builtin INTEGER NOT NULL, created_at TEXT NOT NULL, updated_at TEXT NOT NULL, deleted_at TEXT)`
- `places(id INTEGER PRIMARY KEY, library_id INTEGER NOT NULL, category_id INTEGER NOT NULL, name TEXT NOT NULL, address TEXT, longitude REAL NOT NULL, latitude REAL NOT NULL, coordinate_system TEXT NOT NULL, provider TEXT NOT NULL, provider_poi_id TEXT, status TEXT NOT NULL, note TEXT, created_at TEXT NOT NULL, updated_at TEXT NOT NULL, deleted_at TEXT)`

Default data is inserted only when a new database is initialized:

- Default library: "默认地点库" with a blue color and visible state.
- Default categories: "未分类", "餐饮", "景点", "工作", "住宿", "交通", "其他".
- Fixed status values in code: `new`, `planned`, `visited`, `confirmed`, `discarded`.

### Add migrations from the start

Database initialization uses `schema_version` in `app_metadata`. Version 1 creates the initial tables and default data. Future migrations run sequentially. If the database version is newer than the application supports, the app opens in a protected mode or refuses writes with a clear message.

This avoids hard-coding ad hoc `CREATE TABLE IF NOT EXISTS` behavior that becomes hard to evolve after real user data exists.

### Use user directories for settings and data

`QSettings::IniFormat` stores settings under the user's config location. The SQLite file defaults to the user's app data location, with a settings option to change the database path.

Recommended INI groups:

```ini
[Map]
Provider=amap
DefaultCity=北京
DefaultZoom=12
RestoreLastViewport=true
LastLongitude=
LastLatitude=
LastZoom=

[Amap]
JsApiKey=
JsSecurityCode=
WebServiceKey=

[Database]
Path=

[Ui]
LastLibraryId=
ShowOnlyViewportPlaces=true

[Search]
LastKeyword=
```

The JS API key/security code and Web Service key are checked separately so map display and search can fail independently without blocking all local data management.

### Build a three-pane interaction model

The main window uses a stable three-pane layout:

- Left: external AMap search, search candidates, library/layer controls, filters, local place search, and place list.
- Center: online AMap map.
- Right: fixed place details panel with view/edit states.

New places can be created from a selected AMap search result, manual longitude/latitude entry, or the current map center. New drafts enter edit mode directly and show a draggable pending marker. Existing places use a separate view mode and edit mode; coordinate changes happen through an explicit "adjust position" mode.

### Keep filtering semantics explicit

Map markers are affected by business filters: visible libraries, category, status, local search keyword, and soft-delete state. The left list is affected by those same filters plus the optional "current viewport only" mode.

When current viewport mode is enabled, list rows are sorted by distance from the map center, then by updated time. In all-place mode, rows sort by updated time descending.

### Handle duplicate places as warnings, not hard failures

Duplicate detection is scoped to the same library/layer:

- Strong duplicate: same non-empty AMap provider POI id.
- Suspected duplicate: coordinate distance within 50 meters.

The user can cancel, open the existing place, or continue saving. This avoids blocking valid nearby places such as multiple shops in one building.

### Export without import in the first version

CSV export covers the current selected/screened place set. JSON export covers complete backup data including schema version, export timestamp, libraries, categories, and places. Import is intentionally deferred because it requires field mapping, duplicate handling, and error recovery rules.

### Test core logic, not WebEngine UI

Qt Test will cover database migrations, repository operations, validation, duplicate detection, settings defaults, and export formatting. WebEngine map behavior and full UI automation are not automated in the first version; they are validated through manual smoke tests and a minimal technical spike.

### Implement a map integration spike first

Before building the full UI, create a minimal vertical slice that verifies:

- `QWebEngineView` can load a resource-embedded map page.
- AMap JS API works with `qrc:/` or the chosen local page origin.
- JS security code injection works.
- C++ can call JavaScript to add/focus markers.
- JavaScript can call C++ through `QWebChannel`.

If `qrc:/` has provider or security issues, the fallback is loading a local `file://` page or serving the map page from a small local HTTP endpoint, chosen only after the spike proves the need.

## Risks / Trade-offs

- AMap credential binding or security policy may not work reliably from a Qt WebEngine `qrc:/` page. -> Mitigate with an early spike and keep fallback loading strategies available.
- Qt WebEngine increases the deployed application size and packaging complexity. -> Use `windeployqt`, test portable directory deployment early, and avoid unnecessary Qt modules.
- AMap quota or terms may change. -> Keep keys user-configured, avoid storing/caching provider map data, and keep provider boundaries explicit for future replacement.
- Mixing JS API map rendering with C++ Web Service search introduces two AMap credentials. -> Separate INI fields, separate settings validation, and partial feature availability messaging.
- SQLite schema mistakes are expensive once real user data exists. -> Use migrations, version checks, repository tests, and JSON backup export from the first version.
- Frequent map viewport updates can cause noisy UI refreshes and excessive INI writes. -> Debounce local searches and throttle viewport persistence.
- WebEngine and Qt Network failures may be difficult to diagnose. -> Add local logs with sensitive values redacted and user-facing error categories.

## Migration Plan

This is a greenfield application, so migration starts with schema version 1.

1. Create the Qt/CMake source tree and build a minimal executable.
2. Complete the WebEngine/AMap/WebChannel spike before committing to full UI behavior.
3. Add settings and database initialization using user config/data directories.
4. Add schema version 1 and repository tests.
5. Add the main three-pane UI, then connect search, map, details, filters, and export incrementally.
6. Use `windeployqt` to produce a portable Windows directory once the app runs locally.

Rollback for this first version is manual: close the app, keep or restore the SQLite file from JSON backup or filesystem backup, and revert to the previous portable directory if one exists.

## Open Questions

- Exact Qt 5.15 patch version and installed MSVC kit path need to be confirmed on the implementation machine.
- AMap JS API behavior from `qrc:/map/index.html` must be validated before full map implementation.
- The final UI layout details and column widths can be decided during implementation, as long as the three-pane model and required fields remain intact.
