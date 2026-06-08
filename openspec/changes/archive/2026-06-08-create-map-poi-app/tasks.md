## 1. Project Scaffold

- [x] 1.1 Create the Qt 5.15 CMake project structure with `src/`, `ui/`, `resources/`, `tests/`, and top-level `CMakeLists.txt`.
- [x] 1.2 Configure CMake for C++17, `AUTOMOC`, `AUTOUIC`, `AUTORCC`, and Qt5 modules Widgets, WebEngineWidgets, WebChannel, Sql, Network, and Test.
- [x] 1.3 Add a minimal `main.cpp`, `MainWindow` class, and `MainWindow.ui` that build into `DivineMap.exe`.
- [x] 1.4 Add a portable deployment note or script stub documenting the expected `windeployqt` workflow.

## 2. Map Integration Spike

- [x] 2.1 Add embedded map resources `resources/map/index.html`, `map.js`, `map.css`, and `resources.qrc`.
- [x] 2.2 Implement a minimal `MapBridge` QObject exposed through `QWebChannel`.
- [x] 2.3 Load the embedded map page in `QWebEngineView` and inject configured AMap JS API credentials.
- [x] 2.4 Verify C++ can call JavaScript to add/focus a test marker.
- [x] 2.5 Verify JavaScript can notify C++ of map readiness, viewport changes, marker clicks, and pending marker movement.
- [x] 2.6 Document or implement a fallback if `qrc:/` loading is incompatible with AMap JS API credentials.

## 3. Settings And Logging

- [x] 3.1 Implement `Settings` using `QSettings::IniFormat` in the user configuration directory.
- [x] 3.2 Add defaults for map provider, default city, default zoom, restore-last-viewport, database path, UI preferences, and last search keyword.
- [x] 3.3 Store and read separate AMap `JsApiKey`, `JsSecurityCode`, and `WebServiceKey` values.
- [x] 3.4 Implement partial feature availability checks for map credentials and Web Service credentials.
- [x] 3.5 Implement local log file creation in the user app data directory with sensitive value redaction.
- [x] 3.6 Implement log retention for the most recent 10 log files.

## 4. Database And Models

- [x] 4.1 Add model classes or structs for `Place`, `PlaceLibrary`, `Category`, search candidates, filters, and duplicate results.
- [x] 4.2 Implement `Database` connection setup using the configured or default SQLite path.
- [x] 4.3 Implement schema version handling through `app_metadata`.
- [x] 4.4 Implement version 1 migration creating `app_metadata`, `place_libraries`, `categories`, and `places`.
- [x] 4.5 Insert default library and categories only when initializing a new database.
- [x] 4.6 Handle newer-than-supported database versions by preventing writes and reporting compatibility status.

## 5. Repositories And Validation

- [x] 5.1 Implement CRUD repository methods for active place libraries with name uniqueness, color, visibility, sort order, and empty-library deletion rules.
- [x] 5.2 Implement CRUD repository methods for categories with name uniqueness, undeletable "未分类", and delete-to-uncategorized migration.
- [x] 5.3 Implement place creation, update, query, and soft deletion repository methods.
- [x] 5.4 Implement place validation for required name, library, category, status, longitude, and latitude.
- [x] 5.5 Implement duplicate detection for same library, same provider POI id, and 50-meter coordinate proximity.
- [x] 5.6 Implement filtered place queries for visible libraries, category, status, local search keyword, and soft-delete exclusion.

## 6. AMap Web Service Client

- [x] 6.1 Implement an `AmapServiceClient` using Qt Network and the configured Web Service key.
- [x] 6.2 Implement keyword place search and parse candidate name, address, longitude, latitude, provider, and provider POI id.
- [x] 6.3 Implement optional input suggestion support or leave the UI hook disabled with a clear first-version fallback.
- [x] 6.4 Implement reverse geocoding for explicit address refresh.
- [x] 6.5 Map AMap and network failures into user-facing categories and detailed redacted log entries.
- [x] 6.6 Add a settings action to manually test the Web Service key.

## 7. Main Window UI

- [x] 7.1 Build the three-pane main layout with left search/list controls, central map, and right details panel.
- [x] 7.2 Add left-side external search input, candidate list, library visibility controls, category/status filters, local search box, and place list.
- [x] 7.3 Add right-side place details view mode and edit mode with save, cancel, edit, delete, locate, adjust position, and refresh address actions.
- [x] 7.4 Add toolbar/menu actions for manual coordinate add, add from map center, export CSV, export JSON, settings, refresh, and common shortcuts.
- [x] 7.5 Add settings, library management, and category management dialogs using Qt Designer `.ui` files.
- [x] 7.6 Add user-friendly empty/error states for missing map credentials, missing search credentials, network failure, and no search results.

## 8. Map, List, And Detail Coordination

- [x] 8.1 Send filtered places from C++ to JavaScript and render markers using library colors.
- [x] 8.2 Implement JavaScript-side marker clustering and cluster click behavior.
- [x] 8.3 Link marker clicks to list selection and detail panel updates.
- [x] 8.4 Link list selection to map focus and marker info display.
- [x] 8.5 Track viewport bounds, center, and zoom from JavaScript and throttle persistence to INI.
- [x] 8.6 Implement current-viewport-only list mode with distance-to-center sorting while keeping map markers independent of that list-only constraint.
- [x] 8.7 Debounce local saved-place search by approximately 300 ms and refresh list/map filtering.

## 9. Place Creation And Editing Workflows

- [x] 9.1 Implement search-candidate-to-draft creation with default library, "未分类", and `new` status.
- [x] 9.2 Implement manual longitude/latitude draft creation and validation.
- [x] 9.3 Implement add-from-map-center draft creation through the map bridge.
- [x] 9.4 Show draggable pending markers for new drafts and explicit position adjustment.
- [x] 9.5 Update draft coordinates from pending marker movement without automatically overwriting address text.
- [x] 9.6 Implement explicit reverse-geocode address refresh.
- [x] 9.7 Enable save only when required draft fields are valid.
- [x] 9.8 Show duplicate warnings with cancel, open existing, and continue-save choices.
- [x] 9.9 Implement soft delete with confirmation for places.

## 10. Export

- [x] 10.1 Implement CSV export for the current selected or filtered place set.
- [x] 10.2 Implement JSON full backup export with schema version, export timestamp, libraries, categories, and active places.
- [x] 10.3 Add destination selection, success messages, failure messages, and detailed export error logging.
- [x] 10.4 Confirm no import actions are exposed in the first-version UI.

## 11. Tests

- [x] 11.1 Add Qt Test targets for settings defaults and credential availability checks.
- [x] 11.2 Add Qt Test coverage for database version 1 initialization and default data insertion.
- [x] 11.3 Add Qt Test coverage for repository CRUD, soft deletion, and category delete-to-uncategorized behavior.
- [x] 11.4 Add Qt Test coverage for place validation and duplicate detection.
- [x] 11.5 Add Qt Test coverage for CSV and JSON export formatting.
- [x] 11.6 Add a manual smoke test checklist for WebEngine map loading, AMap credentials, WebChannel events, search, marker adjustment, and deployment.

## 12. Build And Deployment Verification

- [x] 12.1 Configure and build the application with Qt 5.15 MSVC x64.
- [x] 12.2 Run the non-UI Qt Test suite.
- [x] 12.3 Run the manual WebEngine/AMap smoke test with user-provided keys.
- [x] 12.4 Generate a portable deployment directory with `windeployqt`.
- [x] 12.5 Launch the deployed executable and verify settings, database, WebEngine resources, and Web Service requests work outside the build tree.
