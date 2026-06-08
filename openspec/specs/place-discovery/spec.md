# place-discovery Specification

## Purpose
TBD - created by archiving change create-map-poi-app. Update Purpose after archive.
## Requirements
### Requirement: AMap Web Service credential usage
The system SHALL use the configured AMap Web Service key for external place search and geocoding-related HTTP requests from C++.

#### Scenario: Missing Web Service key
- **WHEN** the Web Service key is missing
- **THEN** the system disables external search while keeping existing local data and map display available where possible

#### Scenario: Web Service request failure
- **WHEN** AMap Web Service returns an error or the network request fails
- **THEN** the system shows a user-friendly error category and writes detailed redacted diagnostics to the log

### Requirement: Keyword place search
The system SHALL allow users to search external AMap place data by keyword and SHALL display selectable candidate results.

#### Scenario: Search returns candidates
- **WHEN** the user enters a keyword and starts search
- **THEN** the system calls AMap Web Service and displays candidate names, addresses, and coordinates

#### Scenario: Search returns no results
- **WHEN** AMap returns no candidate results
- **THEN** the system tells the user to try a different keyword or city

### Requirement: Candidate-based place creation
The system SHALL create a new editable place draft when the user selects an external search candidate.

#### Scenario: Candidate selected
- **WHEN** the user selects a search candidate
- **THEN** the system populates a place draft with candidate name, address, longitude, latitude, provider, provider POI id when available, default library, default category, and default status

#### Scenario: Candidate position adjusted
- **WHEN** the candidate draft's pending marker is dragged
- **THEN** the draft longitude and latitude update while the user-editable address remains unchanged until the user refreshes it

### Requirement: Manual coordinate creation
The system SHALL allow users to create a place draft by manually entering longitude and latitude.

#### Scenario: Valid manual coordinates
- **WHEN** the user enters valid longitude and latitude
- **THEN** the system creates a place draft and displays a draggable pending marker

#### Scenario: Invalid manual coordinates
- **WHEN** the user enters invalid longitude or latitude
- **THEN** the system refuses to create or save the draft and explains the coordinate validation error

### Requirement: Map center creation
The system SHALL allow users to create a new place draft from the current map center.

#### Scenario: Add from map center
- **WHEN** the user chooses to add a place from the map center
- **THEN** the system obtains the current map center and creates a draft at that longitude and latitude

### Requirement: Reverse geocoding
The system SHALL support reverse geocoding for manually positioned places through an explicit user action.

#### Scenario: Refresh address
- **WHEN** the user clicks refresh address for a draft or edited position
- **THEN** the system calls AMap reverse geocoding and updates the editable address field with the returned address

#### Scenario: Marker dragged
- **WHEN** the user drags a pending marker
- **THEN** the system does not automatically overwrite the address field without user action

### Requirement: Local place search
The system SHALL provide a local search filter over saved place name, address, and note fields.

#### Scenario: Local keyword entered
- **WHEN** the user enters a local search keyword
- **THEN** the system filters the saved place list and map marker set after a short debounce

#### Scenario: Local keyword cleared
- **WHEN** the user clears the local search keyword
- **THEN** the system restores other active filters without the local keyword constraint

