# map-visualization Specification

## Purpose
TBD - created by archiving change create-map-poi-app. Update Purpose after archive.
## Requirements
### Requirement: Embedded online AMap view
The system SHALL display an online AMap map inside the Qt desktop application using `QWebEngineView`.

#### Scenario: Valid JS map credentials
- **WHEN** AMap JS API key and JS security code are configured
- **THEN** the system initializes the embedded map and displays standard map controls

#### Scenario: Missing JS map credentials
- **WHEN** AMap JS API key or JS security code is missing
- **THEN** the system leaves local data management available and shows a map configuration prompt instead of exiting

### Requirement: Resource-hosted map page
The system SHALL load the map page from application-controlled assets and SHALL communicate with it through `QWebChannel`.

#### Scenario: Map page ready
- **WHEN** the JavaScript map page finishes initializing
- **THEN** it notifies C++ that the map is ready for marker and viewport commands

#### Scenario: Map error
- **WHEN** the JavaScript map page encounters an initialization or runtime map error
- **THEN** it reports the error to C++ for user feedback and logging

### Requirement: Map marker rendering
The system SHALL render saved places as map markers using the place library/layer color as the marker's primary color.

#### Scenario: Filtered places updated
- **WHEN** C++ sends the current filtered place set to the map page
- **THEN** the map replaces stale markers with markers for that set

#### Scenario: Marker clicked
- **WHEN** the user clicks a place marker
- **THEN** the system selects that place in the list and shows its details

### Requirement: Marker clustering
The system SHALL cluster map markers on the JavaScript map side when multiple visible places overlap at the current zoom level.

#### Scenario: Cluster clicked
- **WHEN** the user clicks a cluster marker
- **THEN** the map zooms toward the clustered area before showing individual places where possible

#### Scenario: Max zoom cluster clicked
- **WHEN** the user clicks a cluster marker at or near maximum useful zoom
- **THEN** the system provides access to the places contained in that cluster

### Requirement: Pending marker adjustment
The system SHALL display a draggable pending marker for new place drafts and explicit position-adjustment edits.

#### Scenario: Pending marker moved
- **WHEN** the user drags the pending marker to a new location
- **THEN** JavaScript reports the updated longitude and latitude to C++

#### Scenario: Pending marker cleared
- **WHEN** the user cancels a draft or finishes saving
- **THEN** the system removes the pending marker from the map

### Requirement: Viewport tracking and linkage
The system SHALL track map bounds, center, and zoom, and SHALL link map, place list, and detail panel selections.

#### Scenario: Viewport changed
- **WHEN** the user pans or zooms the map
- **THEN** JavaScript reports the new bounds, center, and zoom to C++

#### Scenario: Place selected from list
- **WHEN** the user selects a place in the list
- **THEN** the map focuses that place and opens lightweight marker information

### Requirement: Map display options
The system SHALL provide basic map controls including zoom controls and scale display, and SHALL NOT provide current-location tracking in the first version.

#### Scenario: Map initialized
- **WHEN** the map initializes successfully
- **THEN** zoom and scale controls are visible and current-location tracking is unavailable

