# app-configuration Specification

## Purpose
TBD - created by archiving change create-map-poi-app. Update Purpose after archive.
## Requirements
### Requirement: INI settings storage
The system SHALL store runtime configuration using `QSettings::IniFormat` in the user's configuration directory.

#### Scenario: First startup
- **WHEN** the application starts with no settings INI
- **THEN** the system creates or uses default settings without requiring write access to the application install directory

#### Scenario: Settings changed
- **WHEN** the user changes settings in the settings dialog
- **THEN** the system persists the values to the INI file

### Requirement: AMap credential configuration
The system SHALL store separate AMap JS API key, JS security code, and Web Service key values in settings and SHALL validate their presence independently.

#### Scenario: JS credentials missing
- **WHEN** JS API key or JS security code is empty
- **THEN** the map feature is marked unavailable and the user is prompted to configure map credentials

#### Scenario: Web Service key missing
- **WHEN** Web Service key is empty
- **THEN** external search is marked unavailable and the user is prompted to configure search credentials

### Requirement: Manual credential test
The system SHALL provide a settings action to test the AMap Web Service key without requiring a test on every application startup.

#### Scenario: Test succeeds
- **WHEN** the user runs the credential test and AMap returns a valid response
- **THEN** the system reports that the Web Service key appears valid

#### Scenario: Test fails
- **WHEN** the user runs the credential test and AMap reports an error or the network fails
- **THEN** the system shows a user-friendly failure reason

### Requirement: Database path configuration
The system SHALL default the SQLite database path to the user's application data directory and SHALL allow the user to choose a custom database path.

#### Scenario: Default database path
- **WHEN** no database path is configured
- **THEN** the system uses the default user app data database path

#### Scenario: Custom database path
- **WHEN** the user chooses a custom database path
- **THEN** the system persists the path and uses it on subsequent startup after required confirmation

### Requirement: Map startup preferences
The system SHALL support default city, default zoom, restore-last-viewport, last longitude, last latitude, and last zoom settings.

#### Scenario: Restore last viewport enabled
- **WHEN** restore-last-viewport is enabled and previous viewport values exist
- **THEN** the map opens at the previous viewport

#### Scenario: Restore last viewport unavailable
- **WHEN** restore-last-viewport is disabled or previous viewport values are missing
- **THEN** the map opens using default city and default zoom

### Requirement: Throttled viewport persistence
The system SHALL throttle writes of map viewport changes to settings.

#### Scenario: Viewport changes rapidly
- **WHEN** the user pans or zooms the map repeatedly
- **THEN** the system writes the final viewport after a delay rather than writing every event

### Requirement: Diagnostics and logging
The system SHALL write local log files with sensitive values redacted and SHALL retain only a bounded number of recent logs.

#### Scenario: Error logged
- **WHEN** a database, configuration, WebEngine, export, or AMap Web Service error occurs
- **THEN** the system logs diagnostic details without writing API keys, security codes, full notes, or long-term raw search histories

#### Scenario: Log retention
- **WHEN** the number of log files exceeds the configured retention limit
- **THEN** the system removes older logs and keeps the most recent logs

### Requirement: Basic UI preferences
The system SHALL store basic UI preferences such as show-only-viewport-places and last selected library, but SHALL NOT restore full filter combinations on startup.

#### Scenario: Startup filter state
- **WHEN** the application starts
- **THEN** it restores basic UI preferences while leaving category, status, and local search filters clear by default

