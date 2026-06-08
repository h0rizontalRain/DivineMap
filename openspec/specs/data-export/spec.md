# data-export Specification

## Purpose
TBD - created by archiving change create-map-poi-app. Update Purpose after archive.
## Requirements
### Requirement: CSV export
The system SHALL export the current selected or filtered place set to CSV.

#### Scenario: Export filtered places
- **WHEN** the user exports CSV with active filters
- **THEN** the CSV contains only the places included by the current export scope

#### Scenario: CSV fields
- **WHEN** CSV export completes
- **THEN** the CSV includes library name, place name, address, longitude, latitude, category, status, note, provider, provider POI id, created time, and updated time

### Requirement: JSON backup export
The system SHALL export a complete JSON backup containing schema version, export timestamp, libraries, categories, and places.

#### Scenario: Export full backup
- **WHEN** the user exports JSON backup
- **THEN** the JSON contains complete active local data needed for future migration support

#### Scenario: Soft-deleted records
- **WHEN** JSON backup is exported in the first version
- **THEN** normal export output excludes soft-deleted places unless a future explicit recovery export mode is added

### Requirement: Export destination handling
The system SHALL let users choose export file destinations and SHALL report success or failure clearly.

#### Scenario: Export succeeds
- **WHEN** the user chooses a writable destination and export completes
- **THEN** the system reports success with the destination path

#### Scenario: Export fails
- **WHEN** the destination is not writable or serialization fails
- **THEN** the system reports a concise error and logs the detailed failure

### Requirement: No import in first version
The system SHALL NOT provide a data import workflow in the first version.

#### Scenario: User looks for import
- **WHEN** the first version is delivered
- **THEN** no CSV, JSON, Excel, KML, or GPX import command is available

